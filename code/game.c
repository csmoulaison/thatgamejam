// TODO: includes in dynamic linking version.
#if 0
#define HANDRAIL_IMPLEMENTATION
#include "core.h"
#endif

#include <math.h>
#include "generated/sdf_vert_shader.c"
#include "generated/sdf_frag_shader.c"
#include "generated/screen_vert_shader.c"
#include "generated/screen_frag_shader.c"
#include "game.h"
#include "gl.c"

typedef struct {
    f64 t;
    Renderer renderer;
} Game;

GAME_INIT(game_init) {
    Game* game = buffer_bump_type(game_buffer, Game);
    game->t = 0.0;

    render_init(&game->renderer);
}

GAME_UPDATE(game_update) {
    buffer_reset_head(game_buffer);
    Game* game = buffer_bump_type(game_buffer, Game);
    game->t = platform->time_ns / (f64)1000;

    // Render
    RenderList list = {};
    list.clear_color = v4_new(0.8, 0.8, 0.9, 1.0);
    list.t = game->t;
    render_update(&game->renderer, &list, platform->window_size);
}

GAME_AUDIO_CALLBACK(game_audio_callback) {
    Game* game = (Game*)game_buffer->bytes;
    for(i32 i = 0; i < samples_len; i++) {
        samples[i] = 0.0;
    }
}
