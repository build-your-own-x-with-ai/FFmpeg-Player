#include "playback_controller.h"
#include "player_error.h"
#include "frame_visualizer.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <SDL2/SDL.h>

// 预扫描视频获取所有帧信息
static int prescan_video_frames(PlaybackController *pc) {
    printf("[INFO] Pre-scanning video frames for visualization...\n");
    
    AVPacket *packet = av_packet_alloc();
    if (!packet) {
        fprintf(stderr, "[ERROR] Could not allocate packet for pre-scan\n");
        return -1;
    }
    
    int frame_count = 0;
    int ret;
    
    // 临时解码器用于预扫描
    VideoDecoder temp_decoder;
    ret = video_decoder_init(&temp_decoder, pc->demuxer.video_stream);
    if (ret < 0) {
        av_packet_free(&packet);
        return ret;
    }
    
    // 读取所有视频帧
    while (frame_count < MAX_FRAMES) {
        int stream_type;
        ret = demuxer_read_packet(&pc->demuxer, packet, &stream_type);
        if (ret < 0) {
            break; // 文件结束
        }
        
        if (stream_type != STREAM_TYPE_VIDEO) {
            av_packet_unref(packet);
            continue;
        }
        
        // 解码帧以获取类型信息
        AVFrame *frame;
        ret = video_decoder_decode(&temp_decoder, packet, &frame);
        if (ret == 0) {
            // 添加帧信息到可视化器
            int is_key = (frame->flags & AV_FRAME_FLAG_KEY) ? 1 : 0;
            frame_visualizer_add_frame(&pc->frame_visualizer, 
                                      temp_decoder.frame_type,
                                      frame->pts,
                                      packet->size,
                                      is_key);
            frame_count++;
        }
        
        av_packet_unref(packet);
    }
    
    // 设置视频总时长
    if (pc->demuxer.format_ctx->duration != AV_NOPTS_VALUE) {
        pc->frame_visualizer.duration = pc->demuxer.format_ctx->duration / (double)AV_TIME_BASE;
    } else if (pc->demuxer.video_stream->duration != AV_NOPTS_VALUE) {
        pc->frame_visualizer.duration = pc->demuxer.video_stream->duration * 
                                       av_q2d(pc->demuxer.video_stream->time_base);
    }
    
    printf("[INFO] Pre-scan complete: %d frames, duration: %.2f seconds\n", 
           frame_count, pc->frame_visualizer.duration);
    
    // 清理临时解码器
    video_decoder_close(&temp_decoder);
    av_packet_free(&packet);
    
    // 重新定位到文件开始
    av_seek_frame(pc->demuxer.format_ctx, pc->demuxer.video_stream_index, 
                  0, AVSEEK_FLAG_BACKWARD);
    avcodec_flush_buffers(pc->video_decoder.codec_ctx);
    
    return 0;
}

static double get_audio_clock(PlaybackController *pc) {
    if (!pc->has_audio) {
        return 0;
    }
    return audio_player_get_clock(&pc->audio_player);
}

static double calculate_delay(double pts, double last_pts) {
    double delay = pts - last_pts;
    
    // 如果延迟不合理，使用上一帧的延迟
    if (delay <= 0 || delay >= 1.0) {
        delay = 0.04;  // 默认 25fps
    }
    
    return delay;
}

static double synchronize_video(PlaybackController *pc, AVFrame *frame, double pts) {
    double frame_delay;
    
    if (pts != 0) {
        pc->video_clock = pts;
    } else {
        pts = pc->video_clock;
    }
    
    // 计算帧延迟
    frame_delay = av_q2d(pc->video_decoder.codec_ctx->time_base);
    frame_delay += frame->repeat_pict * (frame_delay * 0.5);
    
    pc->video_clock += frame_delay;
    
    return pts;
}

static double compute_target_delay(double delay, PlaybackController *pc) {
    double sync_threshold, diff;
    
    // 如果有音频，同步到音频时钟
    if (pc->has_audio) {
        diff = pc->video_clock - get_audio_clock(pc);
        
        // 设置同步阈值
        sync_threshold = (delay > 0.01) ? delay : 0.01;
        
        // 如果差异在阈值范围内，不调整
        if (fabs(diff) < 10.0) {
            if (diff <= -sync_threshold) {
                // 视频慢了，减少延迟
                delay = 0;
            } else if (diff >= sync_threshold) {
                // 视频快了，增加延迟
                delay = 2 * delay;
            }
        }
    }
    
    return delay;
}

int playback_controller_init(PlaybackController *pc, const char *filename) {
    int ret;
    
    // 初始化结构体
    memset(pc, 0, sizeof(PlaybackController));
    pc->state = STATE_STOPPED;
    pc->quit = 0;
    pc->frame_last_delay = 0.04;
    pc->current_frame_index = 0;
    
    // 打开媒体文件
    ret = demuxer_open(&pc->demuxer, filename);
    if (ret < 0) {
        fprintf(stderr, "[ERROR] Could not open file\n");
        return ret;
    }
    
    // 检查是否有视频流
    if (pc->demuxer.video_stream_index == -1) {
        fprintf(stderr, "[ERROR] No video stream found\n");
        demuxer_close(&pc->demuxer);
        return -1;
    }
    
    // 初始化视频解码器
    ret = video_decoder_init(&pc->video_decoder, pc->demuxer.video_stream);
    if (ret < 0) {
        fprintf(stderr, "[ERROR] Could not initialize video decoder\n");
        demuxer_close(&pc->demuxer);
        return ret;
    }
    
    // 初始化帧可视化器
    ret = frame_visualizer_init(&pc->frame_visualizer, MAX_FRAMES);
    if (ret < 0) {
        fprintf(stderr, "[ERROR] Could not initialize frame visualizer\n");
        video_decoder_close(&pc->video_decoder);
        demuxer_close(&pc->demuxer);
        return ret;
    }
    
    // 预扫描视频帧
    ret = prescan_video_frames(pc);
    if (ret < 0) {
        fprintf(stderr, "[WARNING] Could not pre-scan video frames\n");
        // 继续执行，不中断播放
    }
    
    // 初始化视频渲染器
    ret = video_renderer_init(&pc->video_renderer, 
                             pc->video_decoder.width,
                             pc->video_decoder.height,
                             "FFmpeg Player");
    if (ret < 0) {
        fprintf(stderr, "[ERROR] Could not initialize video renderer\n");
        frame_visualizer_close(&pc->frame_visualizer);
        video_decoder_close(&pc->video_decoder);
        demuxer_close(&pc->demuxer);
        return ret;
    }
    
    // 设置可视化器到渲染器
    video_renderer_set_visualizer(&pc->video_renderer, &pc->frame_visualizer);
    
    // 检查并初始化音频流
    pc->has_audio = 0;
    if (pc->demuxer.audio_stream_index != -1) {
        ret = audio_decoder_init(&pc->audio_decoder, pc->demuxer.audio_stream);
        if (ret < 0) {
            fprintf(stderr, "[WARNING] Could not initialize audio decoder, continuing without audio\n");
        } else {
            ret = audio_player_init(&pc->audio_player, 
                                   pc->audio_decoder.sample_rate,
                                   pc->audio_decoder.channels);
            if (ret < 0) {
                fprintf(stderr, "[WARNING] Could not initialize audio player, continuing without audio\n");
                audio_decoder_close(&pc->audio_decoder);
            } else {
                pc->has_audio = 1;
                printf("[INFO] Audio initialized: %d Hz, %d channels\n", 
                       pc->audio_decoder.sample_rate, pc->audio_decoder.channels);
            }
        }
    } else {
        printf("[INFO] No audio stream found, video only\n");
    }
    
    pc->state = STATE_PLAYING;
    pc->frame_timer = (double)SDL_GetTicks() / 1000.0;
    
    printf("[INFO] Playback controller initialized\n");
    
    return 0;
}

int playback_controller_run(PlaybackController *pc) {
    AVPacket *packet;
    AVFrame *frame;
    int ret;
    int stream_type;
    SDL_Event event;
    
    packet = av_packet_alloc();
    if (!packet) {
        fprintf(stderr, "[ERROR] Could not allocate packet\n");
        return -1;
    }
    
    printf("[INFO] Starting playback...\n");
    printf("[INFO] Controls:\n");
    printf("  SPACE     = pause/play\n");
    printf("  RIGHT     = next frame (when paused)\n");
    printf("  LEFT      = previous frame (seek back, when paused)\n");
    printf("  ESC       = quit\n\n");
    
    while (!pc->quit) {
        // 处理 SDL 事件
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                pc->quit = 1;
            } else if (event.type == SDL_KEYDOWN) {
                switch (event.key.keysym.sym) {
                    case SDLK_ESCAPE:
                        pc->quit = 1;
                        break;
                    case SDLK_SPACE:
                        if (pc->state == STATE_PLAYING) {
                            playback_controller_pause(pc);
                        } else if (pc->state == STATE_PAUSED || pc->state == STATE_STEP_FORWARD) {
                            playback_controller_play(pc);
                        }
                        break;
                    case SDLK_RIGHT:
                        // 下一帧（仅在暂停时）
                        if (pc->state == STATE_PAUSED || pc->state == STATE_STEP_FORWARD) {
                            playback_controller_step_forward(pc);
                        }
                        break;
                    case SDLK_LEFT:
                        // 上一帧（需要 seek 支持，暂时提示）
                        if (pc->state == STATE_PAUSED || pc->state == STATE_STEP_FORWARD) {
                            printf("[INFO] Previous frame (LEFT key) requires seek support - not yet implemented\n");
                        }
                        break;
                }
            }
        }
        
        // 如果暂停，继续处理事件但不解码
        if (pc->state == STATE_PAUSED) {
            SDL_Delay(10);
            continue;
        }
        
        // 如果是单步前进模式，解码一帧后暂停
        int should_pause_after_frame = (pc->state == STATE_STEP_FORWARD);
        
        // 读取数据包
        ret = demuxer_read_packet(&pc->demuxer, packet, &stream_type);
        if (ret < 0) {
            printf("[INFO] End of file reached\n");
            break;
        }
        
        // 处理音频包
        if (stream_type == STREAM_TYPE_AUDIO && pc->has_audio) {
            ret = audio_decoder_decode(&pc->audio_decoder, packet, &frame);
            if (ret == 0) {
                uint8_t *audio_buffer;
                int buffer_size;
                ret = audio_decoder_resample(&pc->audio_decoder, frame, &audio_buffer, &buffer_size);
                if (ret == 0 && buffer_size > 0) {
                    audio_player_write(&pc->audio_player, audio_buffer, buffer_size);
                }
            }
            av_packet_unref(packet);
            continue;
        }
        
        // 处理视频包
        if (stream_type != STREAM_TYPE_VIDEO) {
            av_packet_unref(packet);
            continue;
        }
        
        // 解码视频帧
        ret = video_decoder_decode(&pc->video_decoder, packet, &frame);
        if (ret == 0) {
            // 计算 PTS 并同步视频
            double pts = 0;
            if (frame->pts != AV_NOPTS_VALUE) {
                pts = frame->pts * av_q2d(pc->demuxer.video_stream->time_base);
            }
            
            // 同步视频到音频（如果有音频）
            pts = synchronize_video(pc, frame, pts);
            
            // 计算帧延迟
            double delay = calculate_delay(pts, pc->frame_last_pts);
            pc->frame_last_pts = pts;
            
            // 根据音视频时钟差异调整延迟
            delay = compute_target_delay(delay, pc);
            pc->frame_last_delay = delay;
            
            // 计算实际延迟时间
            double current_time = (double)SDL_GetTicks() / 1000.0;
            double actual_delay = pc->frame_timer + delay - current_time;
            
            if (actual_delay > 0 && actual_delay < 1.0) {
                SDL_Delay((Uint32)(actual_delay * 1000));
            }
            
            pc->frame_timer = current_time + actual_delay;
            
            // 转换并渲染帧（包含可视化）
            uint8_t *rgb_buffer;
            int linesize;
            video_decoder_convert_to_rgb(&pc->video_decoder, frame, &rgb_buffer, &linesize);
            
            // 渲染帧（包含时间轴和进度条）
            video_renderer_render_frame(&pc->video_renderer, rgb_buffer, linesize,
                                       pc->current_frame_index, pts);
            
            // 更新当前帧索引
            pc->current_frame_index++;
            
            // 显示帧信息
            const char *frame_info = video_decoder_get_frame_type_string(&pc->video_decoder);
            printf("[FRAME] %s | PTS: %.3f | Delay: %.3fms\n", 
                   frame_info, pts, delay * 1000);
            
            // 更新窗口标题显示帧信息
            char window_title[256];
            snprintf(window_title, sizeof(window_title), 
                     "FFmpeg Player - %s | Time: %.2f/%.2f", 
                     frame_info, pts, pc->frame_visualizer.duration);
            SDL_SetWindowTitle(pc->video_renderer.window, window_title);
            
            // 如果是单步模式，显示完一帧后暂停
            if (should_pause_after_frame) {
                pc->state = STATE_PAUSED;
                printf("[INFO] Stepped to next frame (paused)\n");
            }
        }
        
        av_packet_unref(packet);
    }
    
    av_packet_free(&packet);
    
    printf("[INFO] Playback stopped\n");
    
    return 0;
}

void playback_controller_play(PlaybackController *pc) {
    if (pc->state == STATE_PAUSED) {
        pc->state = STATE_PLAYING;
        pc->frame_timer = (double)SDL_GetTicks() / 1000.0;
        
        // 恢复音频播放
        if (pc->has_audio) {
            audio_player_pause(&pc->audio_player, 0);
        }
        
        printf("[INFO] Playback resumed\n");
    }
}

void playback_controller_pause(PlaybackController *pc) {
    if (pc->state == STATE_PLAYING) {
        pc->state = STATE_PAUSED;
        
        // 暂停音频播放
        if (pc->has_audio) {
            audio_player_pause(&pc->audio_player, 1);
        }
        
        printf("[INFO] Playback paused\n");
    }
}

void playback_controller_stop(PlaybackController *pc) {
    pc->state = STATE_STOPPED;
    pc->quit = 1;
}

void playback_controller_step_forward(PlaybackController *pc) {
    // 设置为单步前进模式，下一帧解码后会自动暂停
    pc->state = STATE_STEP_FORWARD;
    printf("[INFO] Stepping to next frame...\n");
}

void playback_controller_close(PlaybackController *pc) {
    // 关闭音频组件
    if (pc->has_audio) {
        audio_player_close(&pc->audio_player);
        audio_decoder_close(&pc->audio_decoder);
    }
    
    // 关闭视频组件
    frame_visualizer_close(&pc->frame_visualizer);
    video_renderer_close(&pc->video_renderer);
    video_decoder_close(&pc->video_decoder);
    demuxer_close(&pc->demuxer);
    
    printf("[INFO] Playback controller closed\n");
}
