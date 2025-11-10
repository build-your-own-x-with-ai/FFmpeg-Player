cmake_minimum_required(VERSION 3.10)
project(ffmpeg-player C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wall -Wextra")

# Find FFmpeg
find_path(AVCODEC_INCLUDE_DIR libavcodec/avcodec.h)
find_library(AVCODEC_LIBRARY avcodec)
find_path(AVFORMAT_INCLUDE_DIR libavformat/avformat.h)
find_library(AVFORMAT_LIBRARY avformat)
find_path(AVUTIL_INCLUDE_DIR libavutil/avutil.h)
find_library(AVUTIL_LIBRARY avutil)
find_path(SWSCALE_INCLUDE_DIR libswscale/swscale.h)
find_library(SWSCALE_LIBRARY swscale)
find_path(SWRESAMPLE_INCLUDE_DIR libswresample/swresample.h)
find_library(SWRESAMPLE_LIBRARY swresample)

# Find SDL2
find_package(SDL2 REQUIRED)

include_directories(
    ${AVCODEC_INCLUDE_DIR}
    ${AVFORMAT_INCLUDE_DIR}
    ${AVUTIL_INCLUDE_DIR}
    ${SWSCALE_INCLUDE_DIR}
    ${SWRESAMPLE_INCLUDE_DIR}
    ${SDL2_INCLUDE_DIRS}
    ${CMAKE_SOURCE_DIR}/src
)

# Source files
set(SOURCES
    src/main.c
    src/demuxer.c
    src/video_decoder.c
    src/audio_decoder.c
    src/video_renderer.c
    src/audio_player.c
    src/playback_controller.c
    src/frame_visualizer.c
)

# Main executable
add_executable(ffmpeg-player ${SOURCES})

target_link_libraries(ffmpeg-player
    ${AVCODEC_LIBRARY}
    ${AVFORMAT_LIBRARY}
    ${AVUTIL_LIBRARY}
    ${SWSCALE_LIBRARY}
    ${SWRESAMPLE_LIBRARY}
    ${SDL2_LIBRARIES}
)

# Test executables
add_executable(test_demuxer tests/test_demuxer.c src/demuxer.c)
target_link_libraries(test_demuxer
    ${AVCODEC_LIBRARY}
    ${AVFORMAT_LIBRARY}
    ${AVUTIL_LIBRARY}
)

add_executable(test_video_decoder tests/test_video_decoder.c src/video_decoder.c src/demuxer.c)
target_link_libraries(test_video_decoder
    ${AVCODEC_LIBRARY}
    ${AVFORMAT_LIBRARY}
    ${AVUTIL_LIBRARY}
    ${SWSCALE_LIBRARY}
)

add_executable(test_audio_decoder tests/test_audio_decoder.c src/audio_decoder.c src/demuxer.c)
target_link_libraries(test_audio_decoder
    ${AVCODEC_LIBRARY}
    ${AVFORMAT_LIBRARY}
    ${AVUTIL_LIBRARY}
    ${SWRESAMPLE_LIBRARY}
)
