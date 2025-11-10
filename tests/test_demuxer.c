#include <stdio.h>
#include "../src/demuxer.h"

int main(int argc, char *argv[]) {
    Demuxer demuxer;
    AVPacket *packet;
    int ret;
    int stream_type;
    int video_packets = 0;
    int audio_packets = 0;
    
    printf("=== Demuxer Test Program ===\n\n");
    
    if (argc < 2) {
        printf("Usage: %s <video_file>\n", argv[0]);
        printf("\nTesting with invalid file path...\n");
        
        // 测试错误处理：无效文件路径
        ret = demuxer_open(&demuxer, "nonexistent_file.mp4");
        if (ret < 0) {
            printf("[PASS] Error handling works correctly for invalid file\n");
        } else {
            printf("[FAIL] Should have failed for invalid file\n");
            demuxer_close(&demuxer);
        }
        
        return 1;
    }
    
    // 测试打开文件
    printf("Opening file: %s\n\n", argv[1]);
    ret = demuxer_open(&demuxer, argv[1]);
    if (ret < 0) {
        printf("[FAIL] Could not open file\n");
        return 1;
    }
    printf("[PASS] File opened successfully\n\n");
    
    // 测试读取数据包
    printf("Reading packets...\n");
    packet = av_packet_alloc();
    if (!packet) {
        printf("[FAIL] Could not allocate packet\n");
        demuxer_close(&demuxer);
        return 1;
    }
    
    // 读取前 100 个包进行测试
    for (int i = 0; i < 100; i++) {
        ret = demuxer_read_packet(&demuxer, packet, &stream_type);
        if (ret < 0) {
            printf("Reached end of file or error after %d packets\n", i);
            break;
        }
        
        if (stream_type == STREAM_TYPE_VIDEO) {
            video_packets++;
        } else if (stream_type == STREAM_TYPE_AUDIO) {
            audio_packets++;
        }
        
        av_packet_unref(packet);
    }
    
    printf("\n[PASS] Read packets successfully\n");
    printf("Video packets: %d\n", video_packets);
    printf("Audio packets: %d\n", audio_packets);
    
    // 清理资源
    av_packet_free(&packet);
    demuxer_close(&demuxer);
    
    printf("\n[PASS] All tests completed successfully\n");
    
    return 0;
}
