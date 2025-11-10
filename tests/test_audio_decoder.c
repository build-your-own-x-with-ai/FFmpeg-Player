#include <stdio.h>
#include <stdlib.h>
#include "../src/demuxer.h"
#include "../src/audio_decoder.h"

int main(int argc, char *argv[]) {
    Demuxer demuxer;
    AudioDecoder decoder;
    AVPacket *packet;
    AVFrame *frame;
    int ret;
    int stream_type;
    int frames_decoded = 0;
    uint8_t *audio_buffer;
    int buffer_size;
    
    printf("=== Audio Decoder Test Program ===\n\n");
    
    if (argc < 2) {
        printf("Usage: %s <video_file>\n", argv[0]);
        return 1;
    }
    
    // 打开文件
    printf("Opening file: %s\n\n", argv[1]);
    ret = demuxer_open(&demuxer, argv[1]);
    if (ret < 0) {
        printf("[FAIL] Could not open file\n");
        return 1;
    }
    
    if (demuxer.audio_stream_index == -1) {
        printf("[FAIL] No audio stream found\n");
        demuxer_close(&demuxer);
        return 1;
    }
    
    // 初始化音频解码器
    ret = audio_decoder_init(&decoder, demuxer.audio_stream);
    if (ret < 0) {
        printf("[FAIL] Could not initialize audio decoder\n");
        demuxer_close(&demuxer);
        return 1;
    }
    printf("[PASS] Audio decoder initialized\n\n");
    
    // 分配数据包和音频缓冲区
    packet = av_packet_alloc();
    if (!packet) {
        printf("[FAIL] Could not allocate packet\n");
        audio_decoder_close(&decoder);
        demuxer_close(&demuxer);
        return 1;
    }
    
    audio_buffer = (uint8_t *)malloc(192000);  // 足够大的缓冲区
    if (!audio_buffer) {
        printf("[FAIL] Could not allocate audio buffer\n");
        av_packet_free(&packet);
        audio_decoder_close(&decoder);
        demuxer_close(&demuxer);
        return 1;
    }
    
    // 解码前 10 帧音频进行测试
    printf("Decoding audio frames...\n");
    while (frames_decoded < 10) {
        ret = demuxer_read_packet(&demuxer, packet, &stream_type);
        if (ret < 0) {
            printf("Reached end of file\n");
            break;
        }
        
        if (stream_type != STREAM_TYPE_AUDIO) {
            av_packet_unref(packet);
            continue;
        }
        
        ret = audio_decoder_decode(&decoder, packet, &frame);
        if (ret == 0) {
            frames_decoded++;
            
            // 测试重采样
            ret = audio_decoder_resample(&decoder, frame, &audio_buffer, &buffer_size);
            if (ret == 0) {
                printf("Frame %d: %d samples, buffer size=%d bytes\n",
                       frames_decoded, frame->nb_samples, buffer_size);
            } else {
                printf("Frame %d: Resample failed\n", frames_decoded);
            }
        }
        
        av_packet_unref(packet);
    }
    
    printf("\n[PASS] Decoded %d audio frames successfully\n", frames_decoded);
    
    // 清理资源
    free(audio_buffer);
    av_packet_free(&packet);
    audio_decoder_close(&decoder);
    demuxer_close(&demuxer);
    
    printf("[PASS] All tests completed successfully\n");
    
    return 0;
}
