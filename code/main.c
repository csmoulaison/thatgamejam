#define HANDRAIL_IMPLEMENTATION
#include "core.h"
// TODO: just game.h in dynamic linking version
#include "game.c"

typedef struct {
	GameInitFunction*          init;
	GameUpdateFunction*        update;
	GameAudioCallbackFunction* audio_callback;
} GameLibrary;

typedef enum {
    CONTEXT_LOOP_CONTINUE,
    CONTEXT_LOOP_EXIT
} ContextLoopResult;

typedef struct {
    Buffer       root_buffer;
    Buffer       scratch_buffer;
    Buffer       game_buffer;

    Window       window;
    AudioDevice  audio;
    GameLibrary  game_library;
    PlatformInfo platform;

    u64          time_initial_ns;
} Context;

#define SCRATCH_MEM_SIZE (SIZE_MB * 4)
#define GAME_MEM_SIZE    (SIZE_MB * 4)
#define ROOT_MEM_SIZE    (sizeof(Context) + SCRATCH_MEM_SIZE + GAME_MEM_SIZE)
u8 root_memory[ROOT_MEM_SIZE];

// TODO: init and update same function? see what's better.
void init_game_library(GameLibrary* lib, ProgramEntryContext entry_context, Buffer* scratch) {
    // TODO: dynamic version

    lib->init = game_init;
    lib->update = game_update;
    lib->audio_callback = game_audio_callback;
    ASSERT(lib->init != NULL, "game_init uninitialized");
    ASSERT(lib->update != NULL, "game_update uninitialized");
    ASSERT(lib->audio_callback != NULL, "game_audio_callback uninitialized");
}

void update_game_library(GameLibrary* lib) {
    // TODO: Update
}

Context* context_init(ProgramEntryContext entry_context) {
    Buffer root_buffer      = buffer_map(root_memory, sizeof(root_memory));
    Context* context        = buffer_bump_type(&root_buffer, Context);
    context->root_buffer    = root_buffer;
    context->scratch_buffer = buffer_bump_buffer(&context->root_buffer, SCRATCH_MEM_SIZE);
    context->game_buffer    = buffer_bump_buffer(&context->root_buffer, GAME_MEM_SIZE);

    window_init(&context->window, entry_context, &context->scratch_buffer);
    audio_device_init(&context->audio, entry_context, &context->scratch_buffer);
    init_game_library(&context->game_library, entry_context, &context->scratch_buffer);
    context->game_library.init(&context->game_buffer);
    context->time_initial_ns = time_nanoseconds();
    return context;
}

ContextLoopResult context_loop(Context* context) {
    window_pump_all_events(&context->window, &context->platform.events, &context->platform.events_len, &context->scratch_buffer);
    if(context->window.exit_requested == true) {
        return CONTEXT_LOOP_EXIT;
    }
    context->platform.window_size = context->window.size_pixels;
    context->platform.time_ns = time_nanoseconds() - context->time_initial_ns;
    context->game_library.update(&context->game_buffer, &context->platform);

    i32 audio_frames_len = audio_device_frame_count(&context->audio);
    if(audio_frames_len > 0) {
        f32* audio_frames = buffer_bump_array(&context->scratch_buffer, f32, audio_frames_len);
        context->game_library.audio_callback(&context->game_buffer, audio_frames, audio_frames_len);
        audio_device_write_frames(&context->audio, audio_frames, audio_frames_len);
    }

    //update_game_library(&context->game_library);
    glClearColor(1.0, 0.0, 0.0, 1.0);
    window_swap_buffers(&context->window);
    buffer_reset_head(&context->scratch_buffer);
    context->window.exit_requested = false;
    return CONTEXT_LOOP_CONTINUE;
}

#if PLATFORM == PLATFORM_WINDOWS

i32 WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    ProgramEntryContext entry_context = {};
    entry_context.hInstance     = hInstance
    entry_context.hPrevInstance = hPrevInstance;
    entry_context.lpCmdLine     = lpCmdLine;
    entry_context.nCmdShow      = nCmdShow;

    Context* context = context_init(entry_context)
    while(context_loop(&context) != CONTEXT_LOOP_EXIT);
    return 0;
}

#elif PLATFORM == PLATFORM_LINUX

i32 main(void) {
    Context* context = context_init((ProgramEntryContext){});
    while(context_loop(context) != CONTEXT_LOOP_EXIT);
    return 0;
}

#elif PLATFORM == PLATFORM_WEB

void main_loop(void* context_memory) {
    context_loop((Context*)context_memory);
}

i32 main(void) {
    Context* context = context_init((ProgramEntryContext){});
    emscripten_set_main_loop_arg(main_loop, context, 0, 1);
    return 0;
}

#endif
