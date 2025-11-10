#include "demuxer.h"
#include "player_error.h"
#include <stdio.h>
#include <string.h>

int demuxer_open(Demuxer *demuxer, const char *filename) {
    int ret;
    
    // 初始化结构体
    memset(demuxer, 0, sizeof(Demuxer));
    demuxer->video_stream_index = -1;
    demuxer->audio_stream_index = -1;
    
    // 打开输入文件
    ret = avformat_open_input(&demuxer->format_ctx, filename, NULL, NULL);
    if (ret < 0) {
        fprintf(stderr, "[ERROR] Could not open file: %s\n", filename);
        return PLAYER_ERROR_OPEN_FILE;
    }
    
    // 读取流信息
    ret = avformat_find_stream_info(demuxer->format_ctx, NULL);
    if (ret < 0) {
        fprintf(stderr, "[ERROR] Could not find stream information\n");
        avformat_close_input(&demuxer->format_ctx);
        return PLAYER_ERROR_NO_STREAM;
    }
    
    // 查找视频流和音频流
    for (unsigned int i = 0; i < demuxer->format_ctx->nb_streams; i++) {
        AVStream *stream = demuxer->format_ctx->streams[i];
        AVCodecParameters *codecpar = stream->codecpar;
        
        if (codecpar->codec_type == AVMEDIA_TYPE_VIDEO && demuxer->video_stream_index == -1) {
            demuxer->video_stream_index = i;
            demuxer->video_stream = stream;
            printf("[INFO] Found video stream at index %d\n", i);
            printf("[INFO] Video codec: %s, resolution: %dx%d\n",
                   avcodec_get_name(codecpar->codec_id),
                   codecpar->width, codecpar->height);
        } else if (codecpar->codec_type == AVMEDIA_TYPE_AUDIO && demuxer->audio_stream_index == -1) {
            demuxer->audio_stream_index = i;
            demuxer->audio_stream = stream;
            printf("[INFO] Found audio stream at index %d\n", i);
            printf("[INFO] Audio codec: %s, sample rate: %d, channels: %d\n",
                   avcodec_get_name(codecpar->codec_id),
                   codecpar->sample_rate, codecpar->ch_layout.nb_channels);
        }
    }
    
    if (demuxer->video_stream_index == -1 && demuxer->audio_stream_index == -1) {
        fprintf(stderr, "[ERROR] Could not find video or audio stream\n");
        avformat_close_input(&demuxer->format_ctx);
        return PLAYER_ERROR_NO_STREAM;
    }
    
    // 打印文件信息
    printf("[INFO] Duration: %.2f seconds\n", 
           (double)demuxer->format_ctx->duration / AV_TIME_BASE);
    
    return 0;
}

int demuxer_read_packet(Demuxer *demuxer, AVPacket *packet, int *stream_type) {
    int ret;
    
    ret = av_read_frame(demuxer->format_ctx, packet);
    if (ret < 0) {
        return ret;  // EOF or error
    }
    
    // 识别流类型
    if (packet->stream_index == demuxer->video_stream_index) {
        *stream_type = STREAM_TYPE_VIDEO;
    } else if (packet->stream_index == demuxer->audio_stream_index) {
        *stream_type = STREAM_TYPE_AUDIO;
    } else {
        *stream_type = STREAM_TYPE_UNKNOWN;
    }
    
    return 0;
}

int demuxer_seek(Demuxer *demuxer, int64_t timestamp) {
    int ret;
    
    ret = av_seek_frame(demuxer->format_ctx, -1, timestamp, AVSEEK_FLAG_BACKWARD);
    if (ret < 0) {
        fprintf(stderr, "[ERROR] Seek failed\n");
        return ret;
    }
    
    return 0;
}

void demuxer_close(Demuxer *demuxer) {
    if (demuxer->format_ctx) {
        avformat_close_input(&demuxer->format_ctx);
        demuxer->format_ctx = NULL;
    }
    
    demuxer->video_stream_index = -1;
    demuxer->audio_stream_index = -1;
    demuxer->video_stream = NULL;
    demuxer->audio_stream = NULL;
}
