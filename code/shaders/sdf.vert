#version 300 es
layout (location = 0) in vec2 pos;

out vec2 frag_pos;

void main() {
    frag_pos = vec2((pos.x + 1.0) * 0.5, 1.0 - (pos.y + 1.0) * 0.5);
    gl_Position = vec4(pos, 0.0, 1.0);
}

