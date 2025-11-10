#include "audio_decoder.h"
#include "player_error.h"
#include <stdio.h>
#include <string.h>

int audio_decoder_init(AudioDecoder *decoder, AVStream *stream) {
    int ret;
    
    // 初始化结构体
    memset(decoder, 0, sizeof(AudioDecoder));
    
    // 查找解码器
    decoder->codec = avcodec_find_decoder(stream->codecpar->codec_id);
    if (!decoder->codec) {
        fprintf(stderr, "[ERROR] Audio codec not found\n");
        return PLAYER_ERROR_CODEC;
    }
    
    // 创建解码器上下文
    decoder->codec_ctx = avcodec_alloc_context3(decoder->codec);
    if (!decoder->codec_ctx) {
        fprintf(stderr, "[ERROR] Could not allocate audio codec context\n");
        return PLAYER_ERROR_MEMORY;
    }
    
    // 复制编解码器参数
    ret = avcodec_parameters_to_context(decoder->codec_ctx, stream->codecpar);
    if (ret < 0) {
        fprintf(stderr, "[ERROR] Could not copy audio codec parameters\n");
        avcodec_free_context(&decoder->codec_ctx);
        return PLAYER_ERROR_CODEC;
    }
    
    // 打开解码器
    ret = avcodec_open2(decoder->codec_ctx, decoder->codec, NULL);
    if (ret < 0) {
        fprintf(stderr, "[ERROR] Could not open audio codec\n");
        avcodec_free_context(&decoder->codec_ctx);
        return PLAYER_ERROR_CODEC;
    }
    
    // 保存音频参数
    decoder->sample_rate = decoder->codec_ctx->sample_rate;
    decoder->channels = decoder->codec_ctx->ch_layout.nb_channels;
    decoder->sample_fmt = decoder->codec_ctx->sample_fmt;
    
    // 分配帧
    decoder->frame = av_frame_alloc();
    if (!decoder->frame) {
        fprintf(stderr, "[ERROR] Could not allocate audio frame\n");
        audio_decoder_close(decoder);
        return PLAYER_ERROR_MEMORY;
    }
    
    // 初始化重采样上下文（转换为 S16 格式，SDL 使用）
    ret = swr_alloc_set_opts2(
        &decoder->swr_ctx,
        &decoder->codec_ctx->ch_layout,
        AV_SAMPLE_FMT_S16,
        decoder->sample_rate,
        &decoder->codec_ctx->ch_layout,
        decoder->codec_ctx->sample_fmt,
        decoder->sample_rate,
        0,
        NULL
    );
    
    if (ret < 0 || !decoder->swr_ctx) {
        fprintf(stderr, "[ERROR] Could not allocate resampler context\n");
        audio_decoder_close(decoder);
        return PLAYER_ERROR_MEMORY;
    }
    
    ret = swr_init(decoder->swr_ctx);
    if (ret < 0) {
        fprintf(stderr, "[ERROR] Could not initialize resampler\n");
        audio_decoder_close(decoder);
        return PLAYER_ERROR_CODEC;
    }
    
    printf("[INFO] Audio decoder initialized: %d Hz, %d channels, codec: %s\n",
           decoder->sample_rate, decoder->channels, decoder->codec->name);
    
    return 0;
}

int audio_decoder_decode(AudioDecoder *decoder, AVPacket *packet, AVFrame **out_frame) {
    int ret;
    
    // 发送数据包到解码器
    ret = avcodec_send_packet(decoder->codec_ctx, packet);
    if (ret < 0) {
        fprintf(stderr, "[ERROR] Error sending packet to audio decoder\n");
        return ret;
    }
    
    // 接收解码后的帧
    ret = avcodec_receive_frame(decoder->codec_ctx, decoder->frame);
    if (ret == AVERROR(EAGAIN) || ret == AVERROR_EOF) {
        return ret;
    } else if (ret < 0) {
        fprintf(stderr, "[ERROR] Error receiving frame from audio decoder\n");
        return ret;
    }
    
    *out_frame = decoder->frame;
    return 0;
}

int audio_decoder_resample(AudioDecoder *decoder, AVFrame *frame, uint8_t **audio_buffer, int *buffer_size) {
    int ret;
    static uint8_t resample_buffer[192000];  // 足够大的缓冲区
    
    // 计算输出样本数
    int out_samples = swr_get_out_samples(decoder->swr_ctx, frame->nb_samples);
    
    uint8_t *out_buf = resample_buffer;
    
    // 重采样
    ret = swr_convert(
        decoder->swr_ctx,
        &out_buf,
        out_samples,
        (const uint8_t **)frame->data,
        frame->nb_samples
    );
    
    if (ret < 0) {
        fprintf(stderr, "[ERROR] Error resampling audio\n");
        return ret;
    }
    
    // 计算输出缓冲区大小（S16 格式，每个样本 2 字节）
    *buffer_size = ret * decoder->channels * 2;
    *audio_buffer = resample_buffer;
    
    return 0;
}

void audio_decoder_close(AudioDecoder *decoder) {
    if (decoder->swr_ctx) {
        swr_free(&decoder->swr_ctx);
    }
    
    if (decoder->frame) {
        av_frame_free(&decoder->frame);
    }
    
    if (decoder->codec_ctx) {
        avcodec_free_context(&decoder->codec_ctx);
    }
}
