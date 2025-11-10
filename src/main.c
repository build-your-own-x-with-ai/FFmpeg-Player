#include <stdio.h>
#include <libavformat/avformat.h>
#include "playback_controller.h"
#include "player_log.h"

// 全局日志级别
LogLevel g_log_level = LOG_LEVEL_INFO;

int main(int argc, char *argv[]) {
    PlaybackController pc;
    int ret;
    
    LOG_INFO("=== FFmpeg Player ===");
    LOG_INFO("FFmpeg version: %s", av_version_info());
    
    // 检查命令行参数
    if (argc < 2) {
        LOG_ERROR("Usage: %s <video_file>", argv[0]);
        printf("\nExample:\n");
        printf("  %s video.mp4\n", argv[0]);
        return 1;
    }
    
    LOG_INFO("Opening file: %s", argv[1]);
    
    // 初始化播放控制器
    ret = playback_controller_init(&pc, argv[1]);
    if (ret < 0) {
        LOG_ERROR("Failed to initialize playback controller (error code: %d)", ret);
        return 1;
    }
    
    // 运行播放循环
    ret = playback_controller_run(&pc);
    
    // 清理资源
    playback_controller_close(&pc);
    
    LOG_INFO("Thank you for using FFmpeg Player!");
    
    return ret;
}
