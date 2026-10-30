// NOTE: must match screen_size in sdf.frag:main()
#define RENDER_W 360
#define RENDER_H 360

// NOTE: must match ubo array sizes in sdf.frag
#define MAX_BOXES     8
#define GRID_BOUNDS_X 16
#define GRID_BOUNDS_Y 8
#define GRID_BOUNDS_Z 16
#define VOXEL_COUNT   (GRID_BOUNDS_X * GRID_BOUNDS_Y * GRID_BOUNDS_Z)

// NOTE: must match sdf.frag structures
typedef struct {
    v3  pos;
    f32 size;
    f32 pitch;
    f32 yaw;
    f32 radius;
    f32 glow;
    v2  color;
    i32 group;
    i32 pad;
} RaymarchBox;

// TODO(now): Switch to hexagons (hexagons?) for spaces, and
// pack in 4 bits rather than 1, that way you can encode a
// height. When drawing, it's now just 1 shape per 2D slot.
// 
// Now we don't encode a 3d grid, it's a 2d hex grid.
//
// When drawing, we can still slice it if we want or color
// it based on height or whatever.
//
// TODO: On design - Starts out about supplying resources to
// humans. Then it's about packing people together. Then
// it's about putting like people together. Then conduits
// allow for resource distribution while also diffusing
// culture (r,g,b). More saturated people are more fulfilled
// but in a conduit world, saturation leads to agitation, or
// just diffusion, which is bad for them. You then get tools
// for spreading a certain color purposefully.
//
// Choose an action in cycles of 4 (8?). Hexagons have 6
// sides, so the sequencing isn't perfect. Interstiatial
// human levels are in 3/4 time music, a different beat from
// the machines.
//
// Humans choose a random direction to walk in from the six
// options every so often. One could imagine that they're
// biased to move away from unlikes and toward likes, and
// needing to move away from unlikes lowers their score.
//
// 

// NOTE: this too
typedef struct {
    v2          cam_position;
    //u32         pad1[2];
    f32         t;
    u32         pad2[3];
    RaymarchBox boxes[MAX_BOXES];
    i32         boxes_len;
    i32         pad3[3];
    u32         voxels[VOXEL_COUNT / 32];
} RaymarchUbo;

typedef struct {
    u32 paddd;
} TextUbo;

typedef struct {
    f32           t;
    v4            clear_color;
    RaymarchUbo   raymarch;
    TextUbo       text;
} RenderList;

typedef struct {
    u32 quad_vao;
    u32 quad_ebo;
    u32 fbo;
    u32 fbo_texture;

    u32 raymarch_program;
    u32 raymarch_ubo;

    u32 text_program;
    u32 text_ubo;

    u32 screen_program;
} Renderer;

u32 gl_compile_shader(const char* src, i32 src_len, GLenum type) {
	u32 shader = glCreateShader(type);
	glShaderSource(shader, 1, &src, &src_len);
	glCompileShader(shader);

	i32 success;
	char info[256];
	glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
	if(success == false) {
		glGetShaderInfoLog(shader, 256, NULL, info);
		printf(info);
	} else {
    	//printf("shader success!\n");
	}
	return shader;
}

u32 gl_create_program(unsigned char* vert_src, i32 vert_src_len, unsigned char* frag_src, i32 frag_src_len) {
    u32 vert_shader = gl_compile_shader((const char*)vert_src, vert_src_len, GL_VERTEX_SHADER);
    u32 frag_shader = gl_compile_shader((const char*)frag_src, frag_src_len, GL_FRAGMENT_SHADER);

    u32 program = glCreateProgram();
    glAttachShader(program, vert_shader);
    glAttachShader(program, frag_shader);
    glLinkProgram(program);

    i32 success;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if(!success) {
        i32 len = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &len);
        char log[len];
        glGetProgramInfoLog(program, len, &len, log);
        printf("Shader program linking failed: %s\n", log);
    }

    glDeleteShader(vert_shader);
    glDeleteShader(frag_shader);
    return program;
}

void render_init(Renderer* gl) {
    ASSERT(sizeof(RaymarchUbo) < 16000, "RaymarchUbo too big for OpenGL 3.0 constraints.");

    // Framebuffer
    glGenFramebuffers(1, &gl->fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, gl->fbo);

    glGenTextures(1, &gl->fbo_texture);
    glBindTexture(GL_TEXTURE_2D, gl->fbo_texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, RENDER_W, RENDER_H, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glBindTexture(GL_TEXTURE_2D, 0);

    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, gl->fbo_texture, 0);
    ASSERT(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE, "Couldn't create framebuffer.");

    // Programs
    gl->raymarch_program = gl_create_program(code_shaders_sdf_vert, code_shaders_sdf_vert_len, code_shaders_sdf_frag, code_shaders_sdf_frag_len);
    gl->screen_program   = gl_create_program(code_shaders_screen_vert, code_shaders_screen_vert_len, code_shaders_screen_frag, code_shaders_screen_frag_len);

    // Quad Verts and Indices
    f32 vertices[8] = {
         1.0,  1.0,
         1.0, -1.0,
        -1.0, -1.0,
        -1.0,  1.0
    };
    u32 indices[6] = { 0, 1, 3, 1, 2, 3 };
    glGenVertexArrays(1, &gl->quad_vao);
    glBindVertexArray(gl->quad_vao);

    u32 vbo = 0;
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glGenBuffers(1, &gl->quad_ebo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, gl->quad_ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(f32), (void*)0);
    glEnableVertexAttribArray(0);

    // Uniform Buffer
    u32 block_index = glGetUniformBlockIndex(gl->raymarch_program, "Uniform");
    glUniformBlockBinding(gl->raymarch_program, block_index, 1);
    
    glGenBuffers(1, &gl->raymarch_ubo);
    glBindBuffer(GL_UNIFORM_BUFFER, gl->raymarch_ubo);
    glBufferData(GL_UNIFORM_BUFFER, sizeof(RaymarchUbo), NULL, GL_DYNAMIC_DRAW);
    glBindBuffer(GL_UNIFORM_BUFFER, 0);
}

void add_box(RaymarchUbo* ubo, v3 pos, float size) {
    ubo->boxes[ubo->boxes_len] = (RaymarchBox) {
        .pos    = pos,
        .size   = 0.52 + size * 0.0,
        .pitch  = 0.0,
        .yaw    = 0.0,
        .radius = 0.10 + 0.0 * size,
        .glow   = 0.0,
        .color  = v2_new(1.0, 1.0),
        .group  = 0
    };
    ubo->boxes_len++;
}

void add_voxel(RaymarchUbo* ubo, iv3 pos) {
	//u32 i = (pos.x * GRID_BOUNDS_X * GRID_BOUNDS_Y) + (pos.y * GRID_BOUNDS_Y) + pos.z;
    i32 i = pos.x + GRID_BOUNDS_X * (pos.y + GRID_BOUNDS_Y * pos.z);
    ubo->voxels[i >> 5] |= 1u << (i & 31);
}

void render_update(Renderer* gl, RenderList* list, iv2 screen_size) {
    glViewport(0, 0, screen_size.x, screen_size.y);
    glClearColor(0.8, 0.8, 0.8, 1.0);
    glClear(GL_COLOR_BUFFER_BIT);

    // Set framebuffer
    glBindFramebuffer(GL_FRAMEBUFFER, gl->fbo);
    glViewport(0, 0, RENDER_W, RENDER_H);

    // Raymarching
    glUseProgram(gl->raymarch_program);
    glBindVertexArray(gl->quad_vao);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, gl->quad_ebo);

    RaymarchUbo* ubo = &list->raymarch;
    ubo->t = list->t;
    for(i32 x = 0; x < 8; x++) {
        for(i32 z = 0; z < 8; z++) {
            //add_box(&ubo, v3_new(-3.0 + x, 0.0, -3.0 + z), 0.5 + sin(list->t + (x * 8 + z) * 0.05) * 0.5);
            add_voxel(ubo, iv3_new(x, 0, z));
        }
    }
    add_voxel(ubo, iv3_new(2, 1, 2));
    add_voxel(ubo, iv3_new(2, 1, 3));
    add_voxel(ubo, iv3_new(2, 1, 4));
    add_voxel(ubo, iv3_new(3, 1, 4));

	glBindBufferBase(GL_UNIFORM_BUFFER, 1, gl->raymarch_ubo);
    glBindBuffer(GL_UNIFORM_BUFFER, gl->raymarch_ubo);
    glBufferData(GL_UNIFORM_BUFFER, sizeof(RaymarchUbo), ubo, GL_DYNAMIC_DRAW);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

    // Text
    // TODO: text

    // Render framebuffer to quad
    i32 view_length   = 0;
    i32 view_buffer_x = 0;
    i32 view_buffer_y = 0;
    if(screen_size.x > screen_size.y) {
        view_length = screen_size.y;
        view_buffer_x = (screen_size.x - screen_size.y) / 2;
    } else {
        view_length = screen_size.x;
        view_buffer_y = (screen_size.y - screen_size.x) / 2;
    }
	glViewport(view_buffer_x, view_buffer_y, view_length, view_length);
	//glViewport(0, 0, screen_size.x, screen_size.y);

	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	glUseProgram(gl->screen_program);
	glBindVertexArray(gl->quad_vao);
    glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, gl->fbo_texture);
	glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
}
