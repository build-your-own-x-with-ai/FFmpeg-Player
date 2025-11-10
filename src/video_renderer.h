#ifndef VIDEO_RENDERER_H
#define VIDEO_RENDERER_H

#include <SDL2/SDL.h>
#include "frame_visualizer.h"

typedef struct {
    SDL_Window *window;
    SDL_Renderer *renderer;
    SDL_Texture *texture;
    int width;
    int height;
    int video_height;    // 实际视频区域高度
    int window_height;   // 窗口总高度（包含可视化区域）
    
    FrameVisualizer *visualizer;  // 帧可视化器
} VideoRenderer;

// 初始化渲染器和窗口
int video_renderer_init(VideoRenderer *vr, int width, int height, const char *title);

// 设置帧可视化器
void video_renderer_set_visualizer(VideoRenderer *vr, FrameVisualizer *visualizer);

// 渲染一帧（包含可视化）
int video_renderer_render_frame(VideoRenderer *vr, uint8_t *rgb_data, int linesize,
                                int current_frame, double current_time);

// 清理渲染器
void video_renderer_close(VideoRenderer *vr);

#endif // VIDEO_RENDERER_H
