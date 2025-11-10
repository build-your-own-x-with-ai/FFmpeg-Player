#ifndef PLAYER_LOG_H
#define PLAYER_LOG_H

#include <stdio.h>

// 日志级别
typedef enum {
    LOG_LEVEL_ERROR,
    LOG_LEVEL_WARNING,
    LOG_LEVEL_INFO,
    LOG_LEVEL_DEBUG
} LogLevel;

// 全局日志级别（默认为 INFO）
extern LogLevel g_log_level;

// 日志宏
#define LOG_ERROR(fmt, ...) \
    do { \
        if (g_log_level >= LOG_LEVEL_ERROR) { \
            fprintf(stderr, "[ERROR] %s:%d: " fmt "\n", __FILE__, __LINE__, ##__VA_ARGS__); \
        } \
    } while(0)

#define LOG_WARNING(fmt, ...) \
    do { \
        if (g_log_level >= LOG_LEVEL_WARNING) { \
            fprintf(stderr, "[WARNING] " fmt "\n", ##__VA_ARGS__); \
        } \
    } while(0)

#define LOG_INFO(fmt, ...) \
    do { \
        if (g_log_level >= LOG_LEVEL_INFO) { \
            fprintf(stdout, "[INFO] " fmt "\n", ##__VA_ARGS__); \
        } \
    } while(0)

#define LOG_DEBUG(fmt, ...) \
    do { \
        if (g_log_level >= LOG_LEVEL_DEBUG) { \
            fprintf(stdout, "[DEBUG] %s:%d: " fmt "\n", __FILE__, __LINE__, ##__VA_ARGS__); \
        } \
    } while(0)

// 设置日志级别
static inline void set_log_level(LogLevel level) {
    g_log_level = level;
}

#endif // PLAYER_LOG_H
