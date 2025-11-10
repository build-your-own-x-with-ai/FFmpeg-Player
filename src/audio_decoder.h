#ifndef AUDIO_DECODER_H
#define AUDIO_DECODER_H

#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libswresample/swresample.h>

typedef struct {
    AVCodecContext *codec_ctx;
    const AVCodec *codec;
    struct SwrContext *swr_ctx;
    AVFrame *frame;
    int sample_rate;
    int channels;
    enum AVSampleFormat sample_fmt;
} AudioDecoder;

// 初始化音频解码器
int audio_decoder_init(AudioDecoder *decoder, AVStream *stream);

// 解码音频包
int audio_decoder_decode(AudioDecoder *decoder, AVPacket *packet, AVFrame **out_frame);

// 重采样音频数据
int audio_decoder_resample(AudioDecoder *decoder, AVFrame *frame, uint8_t **audio_buffer, int *buffer_size);

// 释放解码器资源
void audio_decoder_close(AudioDecoder *decoder);

#endif // AUDIO_DECODER_H
