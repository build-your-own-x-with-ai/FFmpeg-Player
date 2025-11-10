# 帧分析功能使用指南

## 概述

FFmpeg Player 现在支持类似 StreamEye 的帧分析功能，可以实时显示视频的 IPB 帧信息，并支持逐帧播放。

## 功能特性

### 1. IPB 帧类型显示

播放器会实时识别并显示每一帧的类型：

- **I 帧（Intra Frame）**: 关键帧，独立编码，不依赖其他帧
- **P 帧（Predicted Frame）**: 预测帧，依赖前面的 I 或 P 帧
- **B 帧（Bi-directional Frame）**: 双向预测帧，依赖前后的 I 或 P 帧

### 2. 帧信息显示

每一帧会显示以下信息：

```
[FRAME] Frame #123 | Type: I [KEY] | PTS: 5.123 | Delay: 40.000ms
```

- **Frame #**: 帧编号（从 1 开始）
- **Type**: 帧类型（I/P/B）
- **[KEY]**: 关键帧标记（仅 I 帧显示）
- **PTS**: 显示时间戳（秒）
- **Delay**: 帧间延迟（毫秒）

### 3. 逐帧播放

支持暂停后逐帧查看视频内容：

1. 按 **空格键** 暂停播放
2. 按 **右箭头键** 前进到下一帧
3. 每次按键会解码并显示一帧，然后自动暂停
4. 按 **空格键** 恢复正常播放

## 使用场景

### 场景 1: 分析视频编码结构

```bash
./ffmpeg-player video.mp4
```

观察终端输出，可以看到视频的 GOP（Group of Pictures）结构：

```
[FRAME] Frame #1 | Type: I [KEY] | PTS: 0.000 | Delay: 40.000ms
[FRAME] Frame #2 | Type: P | PTS: 0.040 | Delay: 40.000ms
[FRAME] Frame #3 | Type: B | PTS: 0.080 | Delay: 40.000ms
[FRAME] Frame #4 | Type: B | PTS: 0.120 | Delay: 40.000ms
[FRAME] Frame #5 | Type: P | PTS: 0.160 | Delay: 40.000ms
...
```

### 场景 2: 检查关键帧位置

关键帧（I 帧）对于视频 seek 操作很重要。通过帧信息可以快速定位关键帧位置。

### 场景 3: 逐帧分析视频内容

1. 播放到感兴趣的位置
2. 按空格键暂停
3. 使用右箭头键逐帧查看
4. 观察每一帧的类型和时间戳

## 快捷键总结

| 快捷键 | 功能 | 说明 |
|--------|------|------|
| 空格键 | 播放/暂停 | 切换播放状态 |
| 右箭头 | 下一帧 | 暂停时前进一帧 |
| 左箭头 | 上一帧 | 需要 seek 支持（未实现） |
| ESC | 退出 | 关闭播放器 |

## 技术实现

### 帧类型检测

使用 FFmpeg 的 `AVFrame->pict_type` 字段识别帧类型：

```c
switch (frame->pict_type) {
    case AV_PICTURE_TYPE_I: // I 帧
    case AV_PICTURE_TYPE_P: // P 帧
    case AV_PICTURE_TYPE_B: // B 帧
}
```

### 关键帧检测

使用 `AV_FRAME_FLAG_KEY` 标志检测关键帧：

```c
if (frame->flags & AV_FRAME_FLAG_KEY) {
    // 这是一个关键帧
}
```

### 逐帧播放实现

通过状态机实现：

1. `STATE_PLAYING`: 正常播放
2. `STATE_PAUSED`: 暂停状态
3. `STATE_STEP_FORWARD`: 单步前进（解码一帧后自动暂停）

## 与 StreamEye 的对比

| 功能 | FFmpeg Player | StreamEye |
|------|---------------|-----------|
| IPB 帧显示 | ✅ 终端+标题栏 | ✅ 图形界面 |
| 逐帧播放 | ✅ 前进 | ✅ 前进/后退 |
| 帧信息可视化 | ✅ 文本 | ✅ 图形化 |
| 码率分析 | ❌ | ✅ |
| GOP 结构图 | ❌ | ✅ |

## 未来改进

1. **图形化帧信息显示**: 在视频窗口上叠加帧信息
2. **GOP 结构可视化**: 显示 GOP 结构图
3. **帧大小统计**: 显示每帧的字节数
4. **码率曲线**: 实时显示码率变化
5. **支持后退**: 实现 seek 功能以支持上一帧
6. **帧导出**: 支持导出当前帧为图片

## 示例输出

```
[INFO] Starting playback...
[INFO] Controls:
  SPACE     = pause/play
  RIGHT     = next frame (when paused)
  LEFT      = previous frame (seek back, when paused)
  ESC       = quit

[FRAME] Frame #1 | Type: I [KEY] | PTS: 0.000 | Delay: 41.667ms
[FRAME] Frame #2 | Type: P | PTS: 0.042 | Delay: 41.667ms
[FRAME] Frame #3 | Type: B | PTS: 0.083 | Delay: 41.667ms
[FRAME] Frame #4 | Type: B | PTS: 0.125 | Delay: 41.667ms
[INFO] Playback paused
[INFO] Stepping to next frame...
[FRAME] Frame #5 | Type: P | PTS: 0.167 | Delay: 41.667ms
[INFO] Stepped to next frame (paused)
```

## 故障排除

### 帧类型显示为 '?'

某些视频编码可能不提供帧类型信息，这种情况下会显示 '?' 作为未知类型。

### 逐帧播放不流畅

逐帧播放时，每次按键需要解码一帧，解码时间取决于视频编码复杂度和硬件性能。

### 关键帧标记不显示

某些编码格式可能不正确设置关键帧标志，这是编码器的问题，不是播放器的问题。
