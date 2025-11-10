#include "audio_player.h"
#include "player_error.h"
#include <stdio.h>
#include <string.h>

// SDL 音频回调函数
static void audio_callback(void *userdata, Uint8 *stream, int len) {
    AudioPlayer *ap = (AudioPlayer *)userdata;
    
    SDL_LockMutex(ap->mutex);
    
    // 清空输出流
    SDL_memset(stream, 0, len);
    
    // 如果缓冲区没有足够的数据，返回静音
    if (ap->buffer_size <= 0) {
        SDL_UnlockMutex(ap->mutex);
        return;
    }
    
    // 计算可以复制的数据量
    int copy_len = (len > ap->buffer_size) ? ap->buffer_size : len;
    
    // 复制数据到输出流
    SDL_MixAudio(stream, ap->audio_buffer + ap->buffer_index, copy_len, SDL_MIX_MAXVOLUME);
    
    // 更新缓冲区索引和大小
    ap->buffer_index += copy_len;
    ap->buffer_size -= copy_len;
    
    // 如果缓冲区已经读完，重置索引
    if (ap->buffer_size <= 0) {
        ap->buffer_index = 0;
        ap->buffer_size = 0;
    }
    
    // 更新音频时钟
    ap->audio_clock += (double)copy_len / (ap->audio_spec.freq * ap->audio_spec.channels * 2);
    
    SDL_UnlockMutex(ap->mutex);
}

int audio_player_init(AudioPlayer *ap, int sample_rate, int channels) {
    // 初始化结构体
    memset(ap, 0, sizeof(AudioPlayer));
    
    // 创建互斥锁
    ap->mutex = SDL_CreateMutex();
    if (!ap->mutex) {
        fprintf(stderr, "[ERROR] Could not create mutex: %s\n", SDL_GetError());
        return PLAYER_ERROR_SDL;
    }
    
    // 配置音频规格
    SDL_AudioSpec wanted_spec;
    wanted_spec.freq = sample_rate;
    wanted_spec.format = AUDIO_S16SYS;
    wanted_spec.channels = channels;
    wanted_spec.silence = 0;
    wanted_spec.samples = 1024;
    wanted_spec.callback = audio_callback;
    wanted_spec.userdata = ap;
    
    // 打开音频设备
    ap->device_id = SDL_OpenAudioDevice(NULL, 0, &wanted_spec, &ap->audio_spec, 0);
    if (ap->device_id == 0) {
        fprintf(stderr, "[ERROR] Could not open audio device: %s\n", SDL_GetError());
        SDL_DestroyMutex(ap->mutex);
        return PLAYER_ERROR_SDL;
    }
    
    // 开始播放
    SDL_PauseAudioDevice(ap->device_id, 0);
    
    printf("[INFO] Audio player initialized: %d Hz, %d channels\n", 
           ap->audio_spec.freq, ap->audio_spec.channels);
    
    return 0;
}

int audio_player_write(AudioPlayer *ap, uint8_t *data, int size) {
    SDL_LockMutex(ap->mutex);
    
    // 检查缓冲区是否有足够空间
    if (ap->buffer_size + size > AUDIO_BUFFER_SIZE) {
        SDL_UnlockMutex(ap->mutex);
        return -1;  // 缓冲区满
    }
    
    // 如果缓冲区已经读完，重置索引
    if (ap->buffer_size == 0) {
        ap->buffer_index = 0;
    }
    
    // 复制数据到缓冲区
    memcpy(ap->audio_buffer + ap->buffer_index + ap->buffer_size, data, size);
    ap->buffer_size += size;
    
    SDL_UnlockMutex(ap->mutex);
    
    return 0;
}

void audio_player_pause(AudioPlayer *ap, int pause) {
    SDL_PauseAudioDevice(ap->device_id, pause);
}

double audio_player_get_clock(AudioPlayer *ap) {
    double clock;
    SDL_LockMutex(ap->mutex);
    clock = ap->audio_clock;
    SDL_UnlockMutex(ap->mutex);
    return clock;
}

void audio_player_close(AudioPlayer *ap) {
    if (ap->device_id) {
        SDL_CloseAudioDevice(ap->device_id);
        ap->device_id = 0;
    }
    
    if (ap->mutex) {
        SDL_DestroyMutex(ap->mutex);
        ap->mutex = NULL;
    }
}
