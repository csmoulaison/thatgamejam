#version 300 es

// TODO(now): REFACTOR
// For loops for each primitive type create branches, which
// seems needlessly costly.
// 
// Instead, we will

precision highp float; 

in vec2 frag_pos;
out vec4 frag_color;

struct PrimitiveGroup {
    int sphere_count;
    int box_count;
    int pad1;
    int pad2;
};

// TODO: I think we will need to have a more compressed
// format for static objects, including floor tiles. We
// can have a header here which lists how many tiles are
// on each y value (up to some limit) and then 
layout(std140) uniform Uniform {
    ivec4          groups_len;
    PrimitiveGroup groups[64];
    vec4           primitive_data[256];
};

float smin(float a, float b, float k) {
    float h = clamp(0.5 + 0.5 * (b - a) / k, 0.0, 1.0);
    return mix(b, a, h) - k * h * (1.0 - h);
}

float sd_box(vec3 p, vec3 b, float r) {
    vec3 q = abs(p) - b + r;
    return length(max(q,0.0)) + min(max(q.x,max(q.y,q.z)),0.0) - r;
}

float sd_sphere(vec3 p, float r) {
    return length(p) - r;
}

float sd_world(in vec3 pos) {
    // VSIZE = how many vec4 primitive data elements needed.
    const int SPHERE_VSIZE = 1; 
    const int BOX_VSIZE    = 1; 

    float total_min = 100000.0;
    int prim_index = 0;
    for(int gi = 0; gi < groups_len.x; gi++) {
        PrimitiveGroup group = groups[gi];
        float gmin = 100000.0;
        for(int si = 0; si < group.sphere_count; si++) {
            vec4 primitive = primitive_data[prim_index];
            gmin = smin(gmin, sd_sphere(pos-primitive.xyz, primitive.w), 0.5);
            prim_index += SPHERE_VSIZE;
        }
        for(int bi = 0; bi < group.box_count; bi++) {
            vec4 primitive = primitive_data[prim_index];
            gmin = smin(gmin, sd_box(pos-primitive.xyz, vec3(1.0), primitive.w), 0.5);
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
        float closest_distance = sd_world(pos);
        if(closest_distance < MIN_DISTANCE) {
            break;
        }
        if(distance_marched > MAX_DISTANCE) {
            break;
        }
        distance_marched += closest_distance;
    }

    return (vec3(1.1) - vec3(distance_marched * 0.2)) * vec3(0.7, 0.8, 1.0);
}

// Taken from https://www.shadertoy.com/view/Xds3zN
mat3 set_camera( in vec3 ro, in vec3 rt, float cr ) {
	vec3 cw = normalize(rt-ro);
	vec3 cp = vec3(sin(cr), cos(cr),0.0);
	vec3 cu = normalize( cross(cw,cp) );
	vec3 cv =          ( cross(cu,cw) );
    return mat3( cu, cv, cw );
}

void main() {
    const vec2 screen_size = vec2(480.0, 480.0);

    // cam
    vec3 ro = vec3(2.5, 2.5, 2.5);
    vec3 rt = vec3(ro.x - 2.5, 0.0, ro.z - 2.5);
    mat3 cm = set_camera(ro, rt, 0.0);
    // if doing AA, we do a for loop here and add offsets to uv
    vec2 uv = (gl_FragCoord.xy * 2.0 - screen_size.xy) / screen_size.y;
    const float fl = 2.5; // focal length
    vec3 rd = cm * normalize(vec3(uv, fl));

    vec3 shaded_color = march(ro, rd);
    shaded_color = pow(shaded_color, vec3(0.4545) );
    frag_color = vec4(shaded_color, 1.0);
}
