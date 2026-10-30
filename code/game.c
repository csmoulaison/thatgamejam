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
    f64      t;
    v2       cam_position;
    bool     u, d, l, r;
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

    const float speed = 0.10;
    for(i32 i = 0; i < platform->events_len; i++) {
        WindowEvent* event = &platform->events[i];
        if(event->type == WINDOW_KEY_DOWN) {
            if(event->keycode == KEYCODE_W) game->u = true;
            if(event->keycode == KEYCODE_A) game->l = true;
            if(event->keycode == KEYCODE_S) game->d = true;
            if(event->keycode == KEYCODE_D) game->r = true;
        }
        if(event->type == WINDOW_KEY_UP) {
            if(event->keycode == KEYCODE_W) game->u = false;
            if(event->keycode == KEYCODE_A) game->l = false;
            if(event->keycode == KEYCODE_S) game->d = false;
            if(event->keycode == KEYCODE_D) game->r = false;
        }
    }

    v2 input_dir = v2_new(game->r - game->l, game->d - game->u);
    game->cam_position = v2_new(
        game->cam_position.x + input_dir.x * speed, 
        game->cam_position.y + input_dir.y * speed);
    printf("cam %f %f\n", game->cam_position.x, game->cam_position.y);

    // Render
    RenderList list = {};
    list.clear_color = v4_new(0.8, 0.8, 0.9, 1.0);
    list.t = game->t;
    list.raymarch.cam_position = game->cam_position;
    render_update(&game->renderer, &list, platform->window_size);
}

GAME_AUDIO_CALLBACK(game_audio_callback) {
    Game* game = (Game*)game_buffer->bytes;
    for(i32 i = 0; i < samples_len; i++) {
        samples[i] = 0.0;
    }
}
