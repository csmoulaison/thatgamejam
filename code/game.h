#pragma once

typedef struct {
    u64          time_ns;
    WindowEvent* events;
    i32          events_len;
    iv2          window_size;
} PlatformInfo;

#define GAME_INIT(name) void name(Buffer* game_buffer)
typedef GAME_INIT(GameInitFunction);
GAME_INIT(game_init_stub) {}

#define GAME_UPDATE(name) void name(Buffer* game_buffer, PlatformInfo* platform)
typedef GAME_UPDATE(GameUpdateFunction);
GAME_UPDATE(game_update_stub) {}

#define GAME_AUDIO_CALLBACK(name) void name(Buffer* game_buffer, f32* samples, i32 samples_len)
typedef GAME_AUDIO_CALLBACK(GameAudioCallbackFunction);
GAME_AUDIO_CALLBACK(game_audio_callback_stub) {}
