#ifndef VIDEO_DECODER_H
#define VIDEO_DECODER_H

#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libswscale/swscale.h>

typedef struct {
    AVCodecContext *codec_ctx;
    const AVCodec *codec;
    struct SwsContext *sws_ctx;
    AVFrame *frame;
    AVFrame *frame_rgb;
    uint8_t *buffer;
    int width;
    int height;
    enum AVPixelFormat pix_fmt;
    
    // 帧信息
    int64_t frame_number;
    char frame_type;  // 'I', 'P', 'B', '?'
} VideoDecoder;

// 初始化视频解码器
int video_decoder_init(VideoDecoder *decoder, AVStream *stream);

// 解码视频包
int video_decoder_decode(VideoDecoder *decoder, AVPacket *packet, AVFrame **out_frame);

// 转换像素格式为 RGB
int video_decoder_convert_to_rgb(VideoDecoder *decoder, AVFrame *frame, uint8_t **rgb_buffer, int *linesize);

// 获取帧类型字符串
const char* video_decoder_get_frame_type_string(VideoDecoder *decoder);

// 释放解码器资源
void video_decoder_close(VideoDecoder *decoder);

#endif // VIDEO_DECODER_H
