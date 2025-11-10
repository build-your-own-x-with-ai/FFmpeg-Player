#include "frame_visualizer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int frame_visualizer_init(FrameVisualizer *fv, int capacity) {
    memset(fv, 0, sizeof(FrameVisualizer));
    
    fv->capacity = capacity;
    fv->frames = (FrameInfo *)malloc(sizeof(FrameInfo) * capacity);
    if (!fv->frames) {
        fprintf(stderr, "[ERROR] Could not allocate frame info array\n");
        return -1;
    }
    
    fv->frame_count = 0;
    fv->duration = 0;
    fv->viz_height = 80;      // 顶部可视化区域高度
    fv->progress_height = 30; // 底部进度条高度
    
    printf("[INFO] Frame visualizer initialized (capacity: %d)\n", capacity);
    
    return 0;
}

int frame_visualizer_add_frame(FrameVisualizer *fv, char type, int64_t pts, int size, int is_key) {
    if (fv->frame_count >= fv->capacity) {
        fprintf(stderr, "[WARNING] Frame visualizer capacity reached\n");
        return -1;
    }
    
    FrameInfo *frame = &fv->frames[fv->frame_count];
    frame->type = type;
    frame->pts = pts;
    frame->size = size;
    frame->is_key = is_key;
    
    fv->frame_count++;
    
    return 0;
}

static void get_frame_color(char type, SDL_Color *color) {
    switch (type) {
        case 'I':
            // I 帧 - 红色/橙色
            color->r = 255;
            color->g = 100;
            color->b = 0;
            color->a = 255;
            break;
        case 'P':
            // P 帧 - 绿色
            color->r = 0;
            color->g = 200;
            color->b = 0;
            color->a = 255;
            break;
        case 'B':
            // B 帧 - 蓝色/青色
            color->r = 0;
            color->g = 150;
            color->b = 255;
            color->a = 255;
            break;
        default:
            // 未知 - 灰色
            color->r = 128;
            color->g = 128;
            color->b = 128;
            color->a = 255;
            break;
    }
}

void frame_visualizer_render_timeline(FrameVisualizer *fv, SDL_Renderer *renderer,
                                      int window_width, int current_frame) {
    if (fv->frame_count == 0) {
        return;
    }
    
    // 绘制背景
    SDL_SetRenderDrawColor(renderer, 40, 40, 40, 255);
    SDL_Rect bg_rect = {0, 0, window_width, fv->viz_height};
    SDL_RenderFillRect(renderer, &bg_rect);
    
    // 首先找出最大帧大小，用于归一化
    int max_frame_size = 0;
    for (int i = 0; i < fv->frame_count; i++) {
        if (fv->frames[i].size > max_frame_size) {
            max_frame_size = fv->frames[i].size;
        }
    }
    
    // 如果没有大小信息，使用默认值
    if (max_frame_size == 0) {
        max_frame_size = 100000; // 100KB 默认
    }
    
    // 计算每帧的宽度
    float frame_width = (float)window_width / fv->frame_count;
    
    // 如果帧太多，每个像素可能代表多帧
    if (frame_width < 1.0f) {
        frame_width = 1.0f;
    }
    
    // 可用的最大高度
    int max_height = fv->viz_height - 5;
    int min_height = 3; // 最小高度，确保所有帧都可见
    
    // 绘制每一帧
    for (int i = 0; i < fv->frame_count; i++) {
        FrameInfo *frame = &fv->frames[i];
        SDL_Color color;
        get_frame_color(frame->type, &color);
        
        // 根据帧大小计算高度（线性映射）
        int bar_height = min_height;
        if (frame->size > 0 && max_frame_size > 0) {
            // 将帧大小映射到高度范围 [min_height, max_height]
            float size_ratio = (float)frame->size / max_frame_size;
            bar_height = min_height + (int)((max_height - min_height) * size_ratio);
            
            // 确保在范围内
            if (bar_height < min_height) bar_height = min_height;
            if (bar_height > max_height) bar_height = max_height;
        } else {
            // 没有大小信息时，根据帧类型使用默认高度
            switch (frame->type) {
                case 'I':
                    bar_height = max_height; // I 帧最高
                    break;
                case 'P':
                    bar_height = max_height / 2; // P 帧中等
                    break;
                case 'B':
                    bar_height = max_height / 4; // B 帧较低
                    break;
                default:
                    bar_height = min_height;
                    break;
            }
        }
        
        int x = (int)(i * frame_width);
        int y = fv->viz_height - bar_height;
        int w = (int)frame_width + 1; // +1 避免间隙
        
        SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
        SDL_Rect rect = {x, y, w, bar_height};
        SDL_RenderFillRect(renderer, &rect);
    }
    
    // 绘制当前播放位置指示器（白色竖线）
    if (current_frame >= 0 && current_frame < fv->frame_count) {
        int indicator_x = (int)(current_frame * frame_width);
        
        // 绘制竖线
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        SDL_RenderDrawLine(renderer, indicator_x, 0, indicator_x, fv->viz_height);
        
        // 绘制顶部三角形指示器
        SDL_Point triangle[4] = {
            {indicator_x - 5, 0},
            {indicator_x + 5, 0},
            {indicator_x, 8},
            {indicator_x - 5, 0}
        };
        SDL_RenderDrawLines(renderer, triangle, 4);
    }
    
    // 绘制底部分隔线
    SDL_SetRenderDrawColor(renderer, 100, 100, 100, 255);
    SDL_RenderDrawLine(renderer, 0, fv->viz_height, window_width, fv->viz_height);
}

void frame_visualizer_render_progress(FrameVisualizer *fv, SDL_Renderer *renderer,
                                      int window_width, int window_height,
                                      double current_time) {
    int progress_y = window_height - fv->progress_height;
    
    // 绘制进度条背景
    SDL_SetRenderDrawColor(renderer, 40, 40, 40, 255);
    SDL_Rect bg_rect = {0, progress_y, window_width, fv->progress_height};
    SDL_RenderFillRect(renderer, &bg_rect);
    
    // 绘制进度条
    if (fv->duration > 0) {
        double progress = current_time / fv->duration;
        if (progress > 1.0) progress = 1.0;
        if (progress < 0.0) progress = 0.0;
        
        int progress_width = (int)(window_width * progress);
        
        // 已播放部分 - 蓝色
        SDL_SetRenderDrawColor(renderer, 0, 120, 215, 255);
        SDL_Rect progress_rect = {0, progress_y + 5, progress_width, fv->progress_height - 10};
        SDL_RenderFillRect(renderer, &progress_rect);
        
        // 未播放部分 - 深灰色
        SDL_SetRenderDrawColor(renderer, 80, 80, 80, 255);
        SDL_Rect remaining_rect = {progress_width, progress_y + 5, 
                                   window_width - progress_width, fv->progress_height - 10};
        SDL_RenderFillRect(renderer, &remaining_rect);
        
        // 绘制当前位置指示器
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        SDL_RenderDrawLine(renderer, progress_width, progress_y, 
                          progress_width, progress_y + fv->progress_height);
    }
    
    // 绘制顶部分隔线
    SDL_SetRenderDrawColor(renderer, 100, 100, 100, 255);
    SDL_RenderDrawLine(renderer, 0, progress_y, window_width, progress_y);
}

void frame_visualizer_close(FrameVisualizer *fv) {
    if (fv->frames) {
        free(fv->frames);
        fv->frames = NULL;
    }
    fv->frame_count = 0;
    fv->capacity = 0;
}
