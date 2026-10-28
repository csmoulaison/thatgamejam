#version 300 es

precision highp float; 

in vec2 frag_pos;
out vec4 frag_color;

struct PrimitiveGroup {
    int sphere_count;
    int box_count;
    int pad1;
    int pad2;
};

layout(std140) uniform Uniform {
    ivec4          groups_len;
    PrimitiveGroup groups[64];
    vec4           primitive_data[256];
};

float smin(float a, float b, float k) {
    float h = clamp(0.5 + 0.5 * (b - a) / k, 0.0, 1.0);
    return mix(b, a, h) - k * h * (1.0 - h);
}

float sd_sphere(in vec3 p, in vec3 c, float r) {
    return length(p - c) - r;
}

float map(in vec3 pos) {
    // VSIZE = how many vec4 primitive data elements needed.
    const int SPHERE_VSIZE = 1; 

    float total_min = 100000.0;
    int prim_index = 0;
    for(int gi = 0; gi < groups_len.x; gi++) {
        PrimitiveGroup group = groups[gi];
        float gmin = 100000.0;
        for(int si = 0; si < group.sphere_count; si++) {
            vec4 primitive = primitive_data[prim_index];
            gmin = smin(gmin, sd_sphere(pos, primitive.xyz, primitive.w), 0.5);
            prim_index += SPHERE_VSIZE;
        }
        total_min = min(total_min, gmin);
    }
    return total_min;
}

vec3 march(in vec3 ro, in vec3 rd) {
    const int MAX_ITERATIONS = 64;
    const float MIN_DISTANCE = 0.001;
    const float MAX_DISTANCE = 1000.0;

    float distance_marched = 0.0;
    for(int i = 0; i < MAX_ITERATIONS; i++) {
        vec3 pos = ro + distance_marched * rd;
        float closest_distance = map(pos);
        if(closest_distance < MIN_DISTANCE) {
            break;
        }
        if(distance_marched > MAX_DISTANCE) {
            break;
        }
        distance_marched += closest_distance;
    }

    if(distance_marched > MAX_DISTANCE) {
        return vec3(0.8);
    }
    return (vec3(1.1) - vec3(distance_marched * 0.2)) * vec3(0.7, 0.8, 1.0);
}

void main() {
    const vec2 screen_size = vec2(480.0, 480.0);
    vec2 uv = (gl_FragCoord.xy * 2.0 - screen_size.xy) / screen_size.y;
    vec3 ro = vec3(0.0, 0.0, -3.0);
    vec3 rd = vec3(uv, 1.0);
    vec3 shaded_color = march(ro, rd);
    shaded_color = clamp(shaded_color, vec3(0.4), vec3(0.8));
    frag_color = vec4(shaded_color, 1.0);
    //frag_color = vec4(1.0, 0.5, 0.5, 1.0);
}
