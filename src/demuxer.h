#ifndef DEMUXER_H
#define DEMUXER_H

#include <libavformat/avformat.h>

#define STREAM_TYPE_VIDEO 0
#define STREAM_TYPE_AUDIO 1
#define STREAM_TYPE_UNKNOWN -1

typedef struct {
    AVFormatContext *format_ctx;
    int video_stream_index;
    int audio_stream_index;
    AVStream *video_stream;
    AVStream *audio_stream;
} Demuxer;

// 初始化并打开媒体文件
int demuxer_open(Demuxer *demuxer, const char *filename);

// 读取下一个数据包
int demuxer_read_packet(Demuxer *demuxer, AVPacket *packet, int *stream_type);

// 查找指定位置（用于 seek 操作）
int demuxer_seek(Demuxer *demuxer, int64_t timestamp);

// 关闭并释放资源
void demuxer_close(Demuxer *demuxer);

#endif // DEMUXER_H
