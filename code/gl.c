// NOTE: must match screen_size in sdf.frag:main()
#define RENDER_W 480
#define RENDER_H 480

// NOTE: must match ubo array sizes in sdf.frag
#define MAX_GROUPS         64
#define MAX_PRIMITIVE_DATA 512

// NOTE: must match sdf.frag structures
typedef struct {
    i32 sphere_count;
    i32 box_count;
    i32 pad[2];
} PrimitiveGroup;

// NOTE: this too
typedef struct {
    i32            groups_len;
    i32            pad[3];
    PrimitiveGroup groups[MAX_GROUPS];
    v4             primitive_data[MAX_PRIMITIVE_DATA];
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
    glBufferData(GL_UNIFORM_BUFFER, sizeof(gl->raymarch_ubo), NULL, GL_DYNAMIC_DRAW);
    glBindBuffer(GL_UNIFORM_BUFFER, 0);
}

void render_update(Renderer* gl, RenderList* list, iv2 screen_size) {
    glViewport(0, 0, screen_size.x, screen_size.y);
    glClearColor(0.0, 0.0, 0.0, 1.0);
    glClear(GL_COLOR_BUFFER_BIT);

    // Set framebuffer
    glBindFramebuffer(GL_FRAMEBUFFER, gl->fbo);
    glViewport(0, 0, RENDER_W, RENDER_H);

    // Raymarching
    glUseProgram(gl->raymarch_program);
    glBindVertexArray(gl->quad_vao);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, gl->quad_ebo);

    RaymarchUbo uniform = {};
    uniform.groups_len = 1;
    uniform.groups[0].sphere_count = 2;
    uniform.groups[0].box_count = 1;
    uniform.primitive_data[0] = v4_new(100.0, 0.0, 0.0, 0.9 + sin(list->t) * 0.1);
    uniform.primitive_data[1] = v4_new(-1.0 + sin(list->t * 0.5) * 3.0, 0.0, 0.0, 1.1 - sin(list->t) * 0.1);
    uniform.primitive_data[2] = v4_new(0.0, 0.0, 0.0, 0.5 + sin(list->t) * 0.5);

	glBindBufferBase(GL_UNIFORM_BUFFER, 1, gl->raymarch_ubo);
    glBindBuffer(GL_UNIFORM_BUFFER, gl->raymarch_ubo);
    glBufferData(GL_UNIFORM_BUFFER, sizeof(RaymarchUbo), &uniform, GL_DYNAMIC_DRAW);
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

	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	glUseProgram(gl->screen_program);
	glBindVertexArray(gl->quad_vao);
    glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, gl->fbo_texture);
	glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
}
