#include "video_decoder.h"
#include "player_error.h"
#include <stdio.h>
#include <string.h>
#include <libavutil/imgutils.h>

int video_decoder_init(VideoDecoder *decoder, AVStream *stream) {
    int ret;
    
    // 初始化结构体
    memset(decoder, 0, sizeof(VideoDecoder));
    decoder->frame_number = 0;
    decoder->frame_type = '?';
    
    // 查找解码器
    decoder->codec = avcodec_find_decoder(stream->codecpar->codec_id);
    if (!decoder->codec) {
        fprintf(stderr, "[ERROR] Video codec not found\n");
        return PLAYER_ERROR_CODEC;
    }
    
    // 创建解码器上下文
    decoder->codec_ctx = avcodec_alloc_context3(decoder->codec);
    if (!decoder->codec_ctx) {
        fprintf(stderr, "[ERROR] Could not allocate video codec context\n");
        return PLAYER_ERROR_MEMORY;
    }
    
    // 复制编解码器参数
    ret = avcodec_parameters_to_context(decoder->codec_ctx, stream->codecpar);
    if (ret < 0) {
        fprintf(stderr, "[ERROR] Could not copy codec parameters\n");
        avcodec_free_context(&decoder->codec_ctx);
        return PLAYER_ERROR_CODEC;
    }
    
    // 打开解码器
    ret = avcodec_open2(decoder->codec_ctx, decoder->codec, NULL);
    if (ret < 0) {
        fprintf(stderr, "[ERROR] Could not open video codec\n");
        avcodec_free_context(&decoder->codec_ctx);
        return PLAYER_ERROR_CODEC;
    }
    
    // 保存视频参数
    decoder->width = decoder->codec_ctx->width;
    decoder->height = decoder->codec_ctx->height;
    decoder->pix_fmt = decoder->codec_ctx->pix_fmt;
    
    // 分配帧
    decoder->frame = av_frame_alloc();
    decoder->frame_rgb = av_frame_alloc();
    if (!decoder->frame || !decoder->frame_rgb) {
        fprintf(stderr, "[ERROR] Could not allocate frames\n");
        video_decoder_close(decoder);
        return -1;
    }
    
    // 为 RGB 帧分配缓冲区
    int numBytes = av_image_get_buffer_size(AV_PIX_FMT_RGB24, decoder->width, decoder->height, 1);
    decoder->buffer = (uint8_t *)av_malloc(numBytes * sizeof(uint8_t));
    if (!decoder->buffer) {
        fprintf(stderr, "[ERROR] Could not allocate buffer\n");
        video_decoder_close(decoder);
        return -1;
    }
    
    av_image_fill_arrays(decoder->frame_rgb->data, decoder->frame_rgb->linesize,
                        decoder->buffer, AV_PIX_FMT_RGB24, decoder->width, decoder->height, 1);
    
    // 初始化像素格式转换上下文
    decoder->sws_ctx = sws_getContext(
        decoder->width, decoder->height, decoder->pix_fmt,
        decoder->width, decoder->height, AV_PIX_FMT_RGB24,
        SWS_BILINEAR, NULL, NULL, NULL
    );
    
    if (!decoder->sws_ctx) {
        fprintf(stderr, "[ERROR] Could not initialize sws context\n");
        video_decoder_close(decoder);
        return -1;
    }
    
    printf("[INFO] Video decoder initialized: %dx%d, codec: %s\n",
           decoder->width, decoder->height, decoder->codec->name);
    
    return 0;
}

int video_decoder_decode(VideoDecoder *decoder, AVPacket *packet, AVFrame **out_frame) {
    int ret;
    
    // 发送数据包到解码器
    ret = avcodec_send_packet(decoder->codec_ctx, packet);
    if (ret < 0) {
        fprintf(stderr, "[ERROR] Error sending packet to video decoder\n");
        return ret;
    }
    
    // 接收解码后的帧
    ret = avcodec_receive_frame(decoder->codec_ctx, decoder->frame);
    if (ret == AVERROR(EAGAIN) || ret == AVERROR_EOF) {
        return ret;
    } else if (ret < 0) {
        fprintf(stderr, "[ERROR] Error receiving frame from video decoder\n");
        return ret;
    }
    
    // 更新帧信息
    decoder->frame_number++;
    
    // 获取帧类型
    switch (decoder->frame->pict_type) {
        case AV_PICTURE_TYPE_I:
            decoder->frame_type = 'I';
            break;
        case AV_PICTURE_TYPE_P:
            decoder->frame_type = 'P';
            break;
        case AV_PICTURE_TYPE_B:
            decoder->frame_type = 'B';
            break;
        default:
            decoder->frame_type = '?';
            break;
    }
    
    *out_frame = decoder->frame;
    return 0;
}

int video_decoder_convert_to_rgb(VideoDecoder *decoder, AVFrame *frame, uint8_t **rgb_buffer, int *linesize) {
    // 转换像素格式
    sws_scale(
        decoder->sws_ctx,
        (const uint8_t * const *)frame->data,
        frame->linesize,
        0,
        decoder->height,
        decoder->frame_rgb->data,
        decoder->frame_rgb->linesize
    );
    
    *rgb_buffer = decoder->frame_rgb->data[0];
    *linesize = decoder->frame_rgb->linesize[0];
    
    return 0;
}

const char* video_decoder_get_frame_type_string(VideoDecoder *decoder) {
    static char frame_info[128];
    const char *key_frame_str = (decoder->frame && (decoder->frame->flags & AV_FRAME_FLAG_KEY)) ? " [KEY]" : "";
    
    snprintf(frame_info, sizeof(frame_info), 
             "Frame #%lld | Type: %c%s", 
             decoder->frame_number, 
             decoder->frame_type,
             key_frame_str);
    
    return frame_info;
}

void video_decoder_close(VideoDecoder *decoder) {
    if (decoder->sws_ctx) {
        sws_freeContext(decoder->sws_ctx);
        decoder->sws_ctx = NULL;
    }
    
    if (decoder->buffer) {
        av_free(decoder->buffer);
        decoder->buffer = NULL;
    }
    
    if (decoder->frame_rgb) {
        av_frame_free(&decoder->frame_rgb);
    }
    
    if (decoder->frame) {
        av_frame_free(&decoder->frame);
    }
    
    if (decoder->codec_ctx) {
        avcodec_free_context(&decoder->codec_ctx);
    }
}
