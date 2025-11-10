#ifndef AUDIO_PLAYER_H
#define AUDIO_PLAYER_H

#include <SDL2/SDL.h>
#include <stdint.h>

#define AUDIO_BUFFER_SIZE (1024 * 64)

typedef struct {
    SDL_AudioDeviceID device_id;
    SDL_AudioSpec audio_spec;
    uint8_t audio_buffer[AUDIO_BUFFER_SIZE];
    int buffer_size;
    int buffer_index;
    SDL_mutex *mutex;
    double audio_clock;
} AudioPlayer;

// 初始化音频播放器
int audio_player_init(AudioPlayer *ap, int sample_rate, int channels);

// 向音频缓冲区写入数据
int audio_player_write(AudioPlayer *ap, uint8_t *data, int size);

// 暂停/恢复音频
void audio_player_pause(AudioPlayer *ap, int pause);

// 获取音频时钟
double audio_player_get_clock(AudioPlayer *ap);

// 清理音频播放器
void audio_player_close(AudioPlayer *ap);

#endif // AUDIO_PLAYER_H
