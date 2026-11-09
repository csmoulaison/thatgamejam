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

#define HEX_GRID_W       64
#define HEX_GRID_H       64
#define HEX_GRID_LEN     (HEX_GRID_W * HEX_GRID_H)

#define CAM_DISTANCE     15.0
#define CAM_FOCAL_LENGTH 6.0

#define DT               0.01
#define SQRT_3           1.73205080757

typedef struct {
    f32 height_actual;
    f32 height_offset;
    f32 height_visual;
    v4  color;
} HexTile;

typedef struct {
    // input
    bool     u, d, l, r;
    v2       mouse_position;

    // world
    f64      t;
    v3       root_position;
    v3       cam_target;
    HexTile  hex_grid[HEX_GRID_LEN];

    // subsystems
    Renderer renderer;
} Game;

// Rederived each frame
typedef struct {
    v3 origin;
    v3 basis_u;
    v3 basis_v;
    v3 basis_w;
} CamInfo;

#include "raycast.c"

v2 hex_pos_from_index(i32 i) {
    f32 q = i % HEX_GRID_W;
    f32 r = i / HEX_GRID_W;
    return v2_new(3.0 / 2.0 * q, SQRT_3 / 2.0 * q + SQRT_3 * r);
}

GAME_INIT(game_init) {
    Game* game = buffer_bump_type(game_buffer, Game);
    game->t = 0.0;

    render_init(&game->renderer);

    for(i32 x = 0; x < 6; x++) {
        for(i32 y = 0; y < 6; y++) {
            HexTile* tile = &game->hex_grid[y * HEX_GRID_W + x];
            tile->height_actual = 1.0;
            tile->height_offset = 1.0;
            tile->height_visual = 1.0;
            tile->color  = v4_new(0.2, 0.2, 0.2, 1.0);
        }
    }
}

GAME_UPDATE(game_update) {
    buffer_reset_head(game_buffer);
    Game* game = buffer_bump_type(game_buffer, Game);
    game->t = platform->time_ns / (f64)1000;

    // Calculate camera basis vectors and origin
    CamInfo* cam = buffer_bump_type(game_buffer, CamInfo);
    v3 up = v3_new(0.0, 1.0, 0.0);
    cam->origin = v3_add(game->cam_target, v3_fill(CAM_DISTANCE));
    cam->basis_w = v3_normalize(v3_sub(game->cam_target, cam->origin));
    cam->basis_u = v3_normalize(v3_cross(up, cam->basis_w));
    cam->basis_v = v3_cross(cam->basis_w, cam->basis_u);

    // Process input events
    for(i32 i = 0; i < platform->events_len; i++) {
        WindowEvent* event = &platform->events[i];
        if(event->type == WINDOW_KEY_DOWN) {
            if(event->keycode == KEYCODE_W) game->u = true;
            if(event->keycode == KEYCODE_A) game->l = true;
            if(event->keycode == KEYCODE_S) game->d = true;
            if(event->keycode == KEYCODE_D) game->r = true;
        } else if(event->type == WINDOW_KEY_UP) {
            if(event->keycode == KEYCODE_W) game->u = false;
            if(event->keycode == KEYCODE_A) game->l = false;
            if(event->keycode == KEYCODE_S) game->d = false;
            if(event->keycode == KEYCODE_D) game->r = false;
        } else if(event->type == WINDOW_MOUSE_MOTION) {
            // TODO: should check if mouse is still on screen
            game->mouse_position = event->mouse_position;
        }
    }

    // Move camera
    const float speed = 20.0;
    v3 move_vector = v3_cross(up, cam->basis_u);
    move_vector    = v3_scale(move_vector, game->d - game->u);
    move_vector    = v3_add(move_vector, v3_scale(cam->basis_u, game->l - game->r));
    move_vector    = v3_normalize(move_vector);
    move_vector    = v3_scale(move_vector, speed * DT);
    game->root_position = v3_add(game->root_position, move_vector);
    game->cam_target = v3_lerp(game->cam_target, game->root_position, 15.0 * DT);

    // Reset hex height offsets
    for(i32 i = 0; i < HEX_GRID_LEN; i++) {
        HexTile* tile = &game->hex_grid[i];
        tile->height_offset = 0.0;
    }

    // Raycast/world intersection from mouse position
    v2 screen_size = v2_from_iv2(platform->window_size);
    v2 viewport_uv = v2_scale(v2_sub(v2_scale(game->mouse_position, 2.0), screen_size), 1.0 / screen_size.y);
    v3 ray_direction = v3_scale(cam->basis_w, CAM_FOCAL_LENGTH);
    ray_direction    = v3_add(ray_direction, v3_scale(cam->basis_u, -viewport_uv.x));
    ray_direction    = v3_add(ray_direction, v3_scale(cam->basis_v, -viewport_uv.y));
    ray_direction    = v3_normalize(ray_direction);

    // TODO(now): moved up here for debug sphere
    RenderList list = {};

    i32 closest_hex_id = -1;
    f32 closest_t      = 99999.0;
    for(i32 i = 0; i < HEX_GRID_LEN; i++) {
        HexTile* tile = &game->hex_grid[i];
        if(tile->height_actual <= 0.0) {
            continue;
        }
        v2 pos2 = hex_pos_from_index(i);
        v3 pos = v3_new(pos2.x, 0.0, pos2.y);
        RayIntersect hit = ray_intersect_hex_prism(cam->origin, ray_direction, pos, 0.8666, 1.0);
        if(hit.t > 0.0 && hit.t < closest_t) {
            closest_hex_id = i;
            closest_t      = hit.t;
            //tile->height_offset = 0.5;
        }
    }
    if(closest_hex_id != -1) {
        game->hex_grid[closest_hex_id].height_offset = 0.25;
    }

    // Update hex grid visual height
    for(i32 i = 0; i < HEX_GRID_LEN; i++) {
        HexTile* tile = &game->hex_grid[i];
        tile->height_visual = lerp(tile->height_visual, tile->height_actual + tile->height_offset, 10.0 * DT);
    }

    // Render
    list.clear_color = v4_new(0.8, 0.8, 0.9, 1.0);
    list.t = game->t;
    list.raymarch.focal_length = CAM_FOCAL_LENGTH;
    list.raymarch.cam_origin = cam->origin;
    list.raymarch.cam_target = game->cam_target;
    for(i32 i = 0; i < HEX_GRID_LEN; i++) {
        HexTile* tile = &game->hex_grid[i];
        if(tile->height_visual > 0.0) {
            v2 pos = hex_pos_from_index(i);
            render_draw_hex(&list, pos, tile->height_visual, tile->color);
        }
    }
    render_update(&game->renderer, &list, platform->window_size);
}

GAME_AUDIO_CALLBACK(game_audio_callback) {
    Game* game = (Game*)game_buffer->bytes;
    for(i32 i = 0; i < samples_len; i++) {
        samples[i] = 0.0;
    }
}
