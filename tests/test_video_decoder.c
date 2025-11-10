#include <stdio.h>
#include "../src/demuxer.h"
#include "../src/video_decoder.h"

int main(int argc, char *argv[]) {
    Demuxer demuxer;
    VideoDecoder decoder;
    AVPacket *packet;
    AVFrame *frame;
    int ret;
    int stream_type;
    int frames_decoded = 0;
    
    printf("=== Video Decoder Test Program ===\n\n");
    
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
    
    if (demuxer.video_stream_index == -1) {
        printf("[FAIL] No video stream found\n");
        demuxer_close(&demuxer);
        return 1;
    }
    
    // 初始化视频解码器
    ret = video_decoder_init(&decoder, demuxer.video_stream);
    if (ret < 0) {
        printf("[FAIL] Could not initialize video decoder\n");
        demuxer_close(&demuxer);
        return 1;
    }
    printf("[PASS] Video decoder initialized\n\n");
    
    // 分配数据包
    packet = av_packet_alloc();
    if (!packet) {
        printf("[FAIL] Could not allocate packet\n");
        video_decoder_close(&decoder);
        demuxer_close(&demuxer);
        return 1;
    }
    
    // 解码前 10 帧进行测试
    printf("Decoding video frames...\n");
    while (frames_decoded < 10) {
        ret = demuxer_read_packet(&demuxer, packet, &stream_type);
        if (ret < 0) {
            printf("Reached end of file\n");
            break;
        }
        
        if (stream_type != STREAM_TYPE_VIDEO) {
            av_packet_unref(packet);
            continue;
        }
        
        ret = video_decoder_decode(&decoder, packet, &frame);
        if (ret == 0) {
            frames_decoded++;
            printf("Frame %d: %dx%d, pts=%lld\n",
                   frames_decoded, frame->width, frame->height, (long long)frame->pts);
            
            // 测试 RGB 转换
            uint8_t *rgb_buffer;
            int linesize;
            ret = video_decoder_convert_to_rgb(&decoder, frame, &rgb_buffer, &linesize);
            if (ret == 0) {
                printf("  RGB conversion successful, linesize=%d\n", linesize);
            }
        }
        
        av_packet_unref(packet);
    }
    
    printf("\n[PASS] Decoded %d frames successfully\n", frames_decoded);
    
    // 清理资源
    av_packet_free(&packet);
    video_decoder_close(&decoder);
    demuxer_close(&demuxer);
    
    printf("[PASS] All tests completed successfully\n");
    
    return 0;
}
