#include "video_renderer.h"
#include "player_error.h"
#include <stdio.h>
#include <string.h>

int video_renderer_init(VideoRenderer *vr, int width, int height, const char *title) {
    // 初始化结构体
    memset(vr, 0, sizeof(VideoRenderer));
    vr->width = width;
    vr->video_height = height;
    
    // 计算窗口总高度（视频 + 顶部可视化 + 底部进度条）
    int viz_height = 80;
    int progress_height = 30;
    vr->window_height = viz_height + height + progress_height;
    vr->height = vr->window_height;
    
    // 初始化 SDL
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        fprintf(stderr, "[ERROR] Could not initialize SDL: %s\n", SDL_GetError());
        return PLAYER_ERROR_SDL;
    }
    
    // 创建窗口（包含可视化区域）
    vr->window = SDL_CreateWindow(
        title,
        SDL_WINDOWPOS_UNDEFINED,
        SDL_WINDOWPOS_UNDEFINED,
        width, vr->window_height,
        SDL_WINDOW_SHOWN
    );
    
    if (!vr->window) {
        fprintf(stderr, "[ERROR] Could not create window: %s\n", SDL_GetError());
        SDL_Quit();
        return PLAYER_ERROR_SDL;
    }
    
    // 创建渲染器
    vr->renderer = SDL_CreateRenderer(vr->window, -1, SDL_RENDERER_ACCELERATED);
    if (!vr->renderer) {
        fprintf(stderr, "[ERROR] Could not create renderer: %s\n", SDL_GetError());
        SDL_DestroyWindow(vr->window);
        SDL_Quit();
        return PLAYER_ERROR_SDL;
    }
    
    // 创建纹理（仅视频部分）
    vr->texture = SDL_CreateTexture(
        vr->renderer,
        SDL_PIXELFORMAT_RGB24,
        SDL_TEXTUREACCESS_STREAMING,
        width, vr->video_height
    );
    
    if (!vr->texture) {
        fprintf(stderr, "[ERROR] Could not create texture: %s\n", SDL_GetError());
        SDL_DestroyRenderer(vr->renderer);
        SDL_DestroyWindow(vr->window);
        SDL_Quit();
        return PLAYER_ERROR_SDL;
    }
    
    printf("[INFO] Video renderer initialized: %dx%d\n", width, height);
    
    return 0;
}

void video_renderer_set_visualizer(VideoRenderer *vr, FrameVisualizer *visualizer) {
    vr->visualizer = visualizer;
}

int video_renderer_render_frame(VideoRenderer *vr, uint8_t *rgb_data, int linesize,
                                int current_frame, double current_time) {
    // 更新纹理
    int ret = SDL_UpdateTexture(vr->texture, NULL, rgb_data, linesize);
    if (ret < 0) {
        fprintf(stderr, "[ERROR] Could not update texture: %s\n", SDL_GetError());
        return -1;
    }
    
    // 清空渲染器（黑色背景）
    SDL_SetRenderDrawColor(vr->renderer, 0, 0, 0, 255);
    SDL_RenderClear(vr->renderer);
    
    // 渲染顶部帧可视化时间轴
    if (vr->visualizer) {
        frame_visualizer_render_timeline(vr->visualizer, vr->renderer, 
                                        vr->width, current_frame);
    }
    
    // 渲染视频帧（在可视化区域下方）
    int viz_height = vr->visualizer ? vr->visualizer->viz_height : 0;
    SDL_Rect video_rect = {0, viz_height, vr->width, vr->video_height};
    SDL_RenderCopy(vr->renderer, vr->texture, NULL, &video_rect);
    
    // 渲染底部进度条
    if (vr->visualizer) {
        frame_visualizer_render_progress(vr->visualizer, vr->renderer,
                                        vr->width, vr->window_height, current_time);
    }
    
    // 显示渲染结果
    SDL_RenderPresent(vr->renderer);
    
    return 0;
}

void video_renderer_close(VideoRenderer *vr) {
    if (vr->texture) {
        SDL_DestroyTexture(vr->texture);
        vr->texture = NULL;
    }
    
    if (vr->renderer) {
        SDL_DestroyRenderer(vr->renderer);
        vr->renderer = NULL;
    }
    
    if (vr->window) {
        SDL_DestroyWindow(vr->window);
        vr->window = NULL;
    }
    
    SDL_Quit();
}
