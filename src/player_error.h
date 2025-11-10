#ifndef PLAYER_ERROR_H
#define PLAYER_ERROR_H

// 错误码定义
#define PLAYER_SUCCESS           0
#define PLAYER_ERROR_OPEN_FILE  -1
#define PLAYER_ERROR_NO_STREAM  -2
#define PLAYER_ERROR_CODEC      -3
#define PLAYER_ERROR_MEMORY     -4
#define PLAYER_ERROR_SDL        -5
#define PLAYER_ERROR_DECODE     -6
#define PLAYER_ERROR_INVALID    -7

// 错误信息映射
static inline const char* player_error_string(int error_code) {
    switch (error_code) {
        case PLAYER_SUCCESS:
            return "Success";
        case PLAYER_ERROR_OPEN_FILE:
            return "Failed to open file";
        case PLAYER_ERROR_NO_STREAM:
            return "No valid stream found";
        case PLAYER_ERROR_CODEC:
            return "Codec error";
        case PLAYER_ERROR_MEMORY:
            return "Memory allocation failed";
        case PLAYER_ERROR_SDL:
            return "SDL error";
        case PLAYER_ERROR_DECODE:
            return "Decode error";
        case PLAYER_ERROR_INVALID:
            return "Invalid parameter";
        default:
            return "Unknown error";
    }
}

#endif // PLAYER_ERROR_H
