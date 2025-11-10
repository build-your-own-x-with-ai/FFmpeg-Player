#ifndef FRAME_VISUALIZER_H
#define FRAME_VISUALIZER_H

#include <SDL2/SDL.h>
#include <libavformat/avformat.h>

#define MAX_FRAMES 10000  // 最多支持 10000 帧的可视化

typedef struct {
    char type;           // 'I', 'P', 'B', '?'
    int64_t pts;         // 显示时间戳
    int size;            // 帧大小（字节）
    int is_key;          // 是否为关键帧
} FrameInfo;

typedef struct {
    FrameInfo *frames;
    int frame_count;
    int capacity;
    double duration;     // 视频总时长（秒）
    
    // 可视化参数
    int viz_height;      // 可视化区域高度
    int progress_height; // 进度条高度
} FrameVisualizer;

// 初始化帧可视化器
int frame_visualizer_init(FrameVisualizer *fv, int capacity);

// 添加帧信息
int frame_visualizer_add_frame(FrameVisualizer *fv, char type, int64_t pts, int size, int is_key);

// 渲染帧可视化（顶部条形图）
void frame_visualizer_render_timeline(FrameVisualizer *fv, SDL_Renderer *renderer, 
                                      int window_width, int current_frame);

// 渲染进度条（底部）
void frame_visualizer_render_progress(FrameVisualizer *fv, SDL_Renderer *renderer,
                                      int window_width, int window_height, 
                                      double current_time);

// 清理资源
void frame_visualizer_close(FrameVisualizer *fv);

#endif // FRAME_VISUALIZER_H
