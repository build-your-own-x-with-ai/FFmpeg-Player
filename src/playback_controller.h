#ifndef PLAYBACK_CONTROLLER_H
#define PLAYBACK_CONTROLLER_H

#include "demuxer.h"
#include "video_decoder.h"
#include "audio_decoder.h"
#include "video_renderer.h"
#include "audio_player.h"

typedef enum {
    STATE_STOPPED,
    STATE_PLAYING,
    STATE_PAUSED,
    STATE_STEP_FORWARD  // 单步前进模式
} PlaybackState;

typedef struct {
    Demuxer demuxer;
    VideoDecoder video_decoder;
    AudioDecoder audio_decoder;
    VideoRenderer video_renderer;
    AudioPlayer audio_player;
    FrameVisualizer frame_visualizer;
    
    PlaybackState state;
    double video_clock;
    double audio_clock;
    double frame_timer;
    double frame_last_pts;
    double frame_last_delay;
    
    int has_audio;
    int quit;
    int current_frame_index;  // 当前播放的帧索引
} PlaybackController;

// 初始化播放控制器
int playback_controller_init(PlaybackController *pc, const char *filename);

// 主播放循环
int playback_controller_run(PlaybackController *pc);

// 播放控制
void playback_controller_play(PlaybackController *pc);
void playback_controller_pause(PlaybackController *pc);
void playback_controller_stop(PlaybackController *pc);
void playback_controller_step_forward(PlaybackController *pc);  // 前进一帧

// 清理资源
void playback_controller_close(PlaybackController *pc);

#endif // PLAYBACK_CONTROLLER_H
