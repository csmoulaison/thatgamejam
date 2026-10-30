#version 300 es

precision highp float; 

// TODO(now): soft shadows

in vec2 frag_pos;
out vec4 frag_color;

const int MAX_BOXES   = 8;
const int AA_BOUNDS_X = 16;
const int AA_BOUNDS_Y = 8;
const int AA_BOUNDS_Z = 16;
const int VOXEL_COUNT = AA_BOUNDS_X * AA_BOUNDS_Y * AA_BOUNDS_Z;
const ivec3 GRID_SIZE = ivec3(AA_BOUNDS_X, AA_BOUNDS_Y, AA_BOUNDS_Z);

struct Box {
    // x, y, z, size
    vec4 pos_size;
    vec4 pitch_yaw_radius_glow;
    vec2 color;
    int  group;
};

layout(std140) uniform Uniform {
    vec2  cam_position;
    float t;
    Box   boxes[MAX_BOXES];
    int   boxes_len;
    // 1 bit per box: on or off
    uvec4 voxels[VOXEL_COUNT / 128];
};

float smin(float a, float b, float k) {
    float h = clamp(0.5 + 0.5 * (b - a) / k, 0.0, 1.0);
    return mix(b, a, h) - k * h * (1.0 - h);
}

vec3 hash(vec3 p) {                      
	p = vec3( dot(p,vec3(127.1,311.7, 74.7)),
			  dot(p,vec3(269.5,183.3,246.1)),
			  dot(p,vec3(113.5,271.9,124.6)));
	return -1.0 + 2.0*fract(sin(p)*43758.5453123);
}

float noise( in vec3 x ) {
    // grid
    vec3 i = floor(x);
    vec3 f = fract(x);
    
    // quintic interpolant
    vec3 u = f*f*f*(f*(f*6.0-15.0)+10.0);
    
    // gradients
    vec3 ga = hash( i+vec3(0.0,0.0,0.0) );
    vec3 gb = hash( i+vec3(1.0,0.0,0.0) );
    vec3 gc = hash( i+vec3(0.0,1.0,0.0) );
    vec3 gd = hash( i+vec3(1.0,1.0,0.0) );
    vec3 ge = hash( i+vec3(0.0,0.0,1.0) );
    vec3 gf = hash( i+vec3(1.0,0.0,1.0) );
    vec3 gg = hash( i+vec3(0.0,1.0,1.0) );
    vec3 gh = hash( i+vec3(1.0,1.0,1.0) );
    
    // projections
    float va = dot( ga, f-vec3(0.0,0.0,0.0) );
    float vb = dot( gb, f-vec3(1.0,0.0,0.0) );
    float vc = dot( gc, f-vec3(0.0,1.0,0.0) );
    float vd = dot( gd, f-vec3(1.0,1.0,0.0) );
    float ve = dot( ge, f-vec3(0.0,0.0,1.0) );
    float vf = dot( gf, f-vec3(1.0,0.0,1.0) );
    float vg = dot( gg, f-vec3(0.0,1.0,1.0) );
    float vh = dot( gh, f-vec3(1.0,1.0,1.0) );
	
    // interpolation
    return va + 
           u.x*(vb-va) + 
           u.y*(vc-va) + 
           u.z*(ve-va) + 
           u.x*u.y*(va-vb-vc+vd) + 
           u.y*u.z*(va-vc-ve+vg) + 
           u.z*u.x*(va-vb-ve+vf) + 
           u.x*u.y*u.z*(-va+vb+vc-vd+ve-vf-vg+vh);
}

float sd_plane(vec3 p) {
    const float MAX_DISP = 0.61;
    float above = (p.y - MAX_DISP) * 0.75;
    if(above > 0.5) {
        return above;
    }

    vec3 dp = p;
    dp.y = t * 1.0;
    float displacement = noise(dp * 0.4) * 0.5;
    dp.y += 100.0;
    displacement += noise(dp * 1.6) * 0.10;
    dp.y += 100.0;
    displacement += noise(dp * 3.2) * 0.010;
    float plane = p.y - displacement;
    return plane * 0.75; 
}

// box plane

// Computes the distance to just the wireframe edges of a box.
float sd_box_frame( vec3 p, vec3 b, float e ) {
    p = abs(p)  - b;
    vec3 q = abs(p + e) - e;
    return min(min(
        length(max(vec3(p.x, q.y, q.z), 0.0)) + min(max(p.x, max(q.y, q.z)), 0.0),
        length(max(vec3(q.x, p.y, q.z), 0.0)) + min(max(q.x, max(p.y, q.z)), 0.0)),
        length(max(vec3(q.x, q.y, p.z), 0.0)) + min(max(q.x, max(q.y, p.z)), 0.0));
}

// 2. Infinite Domain Repetition
// Tiles space across 3 dimensions using a given spacing 's'.
vec3 op_repitition(vec3 p, vec3 s) {
    return p - s * round(p / s);
}

float sd_box(vec3 p, vec3 b, float r) {
    vec3 q = abs(p) - b + r;
    return length(max(q,0.0)) + min(max(q.x,max(q.y,q.z)),0.0) - r;
}

float sd_box_2d(vec2 p, vec2 b) {
    vec2 q = abs(p) - b;
    return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0);
}

// THIS IS THE ONE WE ARE USING FOR GRID
float sd_tube_grid(vec3 p, float th, float noise_normal) {
    p += vec3(0.5);
    vec2 spacing = vec2(1.0);
    vec2 local_p = p.xz - spacing * round(p.xz / spacing);
    vec2 box_size = vec2(0.5);

    float thickness = max(0.0, th - noise_normal * th * 1.5);
    float r = noise_normal * 0.1;
    return abs(sd_box_2d(local_p, box_size - r) - r) - thickness;
}

float sd_box_shell_grid(vec3 p, float th, float noise_normal) {
    p += vec3(0.5);
    vec3 spacing = vec3(1.0);
    vec3 local_p = op_repitition(p, spacing);
    vec3 box_size = vec3(0.5);

    float thickness = max(0.0, th - noise_normal * th * 1.5);
    return abs(sd_box(local_p, box_size, 0.0)) - thickness;
}

float sd_frame_grid(vec3 p, float nt, float th) {
    p += vec3(0.5);
    vec3 spacing = vec3(1.0);
    vec3 local_p = op_repitition(p, spacing);
    vec3 frame_size = vec3(0.5);

    vec3 dp = p;
    dp.y = nt * 0.1;
    float thickness = max(th - (1.0 + (noise(dp * 0.8)) * 2.00), 0.0);
    return sd_box_frame(local_p, frame_size, thickness);
}

// box and more

bool voxel(ivec3 c) {
    if(any(lessThan(c, ivec3(0))) || any(greaterThanEqual(c, GRID_SIZE))) {
        return false;
    }
    int i = c.x + GRID_SIZE.x * (c.y + GRID_SIZE.y * c.z);
    uint w = voxels[i >> 7][(i >> 5) & 3];
    return ((w >> uint(i & 31)) & 1u) != 0u;
}

float sd_voxels(vec3 p) {
    const float GAP = 0.001; 
    const float RADIUS = 0.0;

    vec3 half_size = vec3(GRID_SIZE) * 0.5;
    float d_bounds = sd_box(p - half_size, half_size, 0.0);
    if(d_bounds > 0.0) {
        return d_bounds + GAP;
    }

    vec3 cell = floor(p);
    vec3 local = p - cell - 0.5;
    float d = max(0.5 - max(abs(local.x), max(abs(local.y), abs(local.z))), GAP);
    if(voxel(ivec3(cell))) {
        d = min(d, sd_box(local, vec3(0.5 - GAP), RADIUS));
    }
    return d;
}

float sd_hex_prism(vec3 p, vec2 h) {
    const vec3 k = vec3(-0.8660254, 0.5, 0.57735);
    p = abs(p);
    p.xy -= 2.0*min(dot(k.xy, p.xy), 0.0)*k.xy;
    vec2 d = vec2(
         length(p.xy-vec2(clamp(p.x,-k.z*h.x,k.z*h.x), h.x))*sign(p.y-h.x),
         p.z-h.y );
    return min(max(d.x,d.y),0.0) + length(max(d,0.0));
}

float sd_boxes(vec3 p) {
    vec3 half_size = vec3(GRID_SIZE) * 0.5;
    float d_bounds = sd_box(p - half_size, half_size, 0.0);
    //float d_bounds = sd_hex_prism(p - half_size, vec2(1.5));
    if(d_bounds > 0.5) {
        return d_bounds;
    }

    vec3 corner = round(p);
    vec3 r = p - corner;
    float bound = 1.0 - max(abs(r.x), max(abs(r.y), abs(r.z)));
    float d_solid = bound;
    float d_empty = bound;

    //float d = 1.0 - max(abs(r.x), max(abs(r.y), abs(r.z)));

    for(int i = 0; i < 8; i++) {
        vec3 cell = corner + vec3(i & 1, (i >> 1) & 1, (i >> 2) & 1) - 1.0;
        float d = sd_box(p - cell - 0.5, vec3(0.5), 0.0);
        if(voxel(ivec3(cell))) {
            d_solid = min(d_solid, d);
            //d = min(d, sd_box(p - cell - 0.5, vec3(0.5), 0.0));
        } else {
            d_empty = min(d_empty, d);
        }
    }
    return d_solid > 0.0 ? d_solid : -d_empty;
}

float sd_sphere(vec3 p, float r) {
    return length(p) - r;
}

// vec4: r, g, b, distance
vec4 min_map(vec4 a, vec4 b) {
    return (a.w < b.w) ? a : b;
}

vec4 smin_map(vec4 a, vec4 b, float k) {
    k *= 1.0;
    float h = max(k - abs(a.w - b.w), 0.0) / k;
    float m = h * h * h * 0.5;
    float s = m * k * (1.0 / 3.0);
    return (a.w < b.w)
        ? vec4(mix(a.xyz, b.xyz, m), a.w - s) 
        : vec4(mix(b.xyz, a.xyz, m), b.w - s);
}

float smax(float a, float b, float k) {
    return -smin(-a, -b, k);
}

vec4 map(in vec3 pos) {
    vec4 res = vec4(1.0, 1.0, 1.0, 1000000.0);
    vec4 voxels = vec4(0.2, 0.2, 0.2, sd_boxes(pos - vec3(0.0, -4.0, 0.0)));
    //for(int i = 0; i < boxes_len; i++) {
    //    Box box      = boxes[i];
    //    vec3 box_pos = box.pos_size.xyz;
    //    float size   = box.pos_size.w;
    //    float radius = box.pitch_yaw_radius_glow.z;
    //    res          = min_map(
    //        res, 
    //        vec4(0.9, 0.9, 0.9, sd_box(pos-box_pos, vec3(size), radius))
    //    );
    //}

    res = smin_map(voxels, res, 0.1);

    vec3 dp = pos;
    dp.y = t * 0.33;
    float noise_normal = noise(dp * 1.4) * 0.5 + 0.5;
    
    res.w = smax(res.w, -sd_tube_grid(pos, 0.100, noise_normal), noise_normal * 0.10);

    vec4 plane = vec4(0.2, 0.2, 0.2, sd_plane(pos-vec3(0.0, 0.25, 0.0)));
    res = smin_map(plane, res, 0.15);
    //res = min_map(plane, res);
    //res.w = min(res.w, sd_frame_grid(pos, t, 0.025));
    //res = smin_map(res, vec4(0.2, 0.0, 0.0, sd_sphere(pos-vec3(4.0, 0.0, 4.0), 4.0)), 0.1);
    return res;
}

// https://iquilezles.org/articles/nvscene2008/rwwtt.pdf
float calc_ao(vec3 pos, vec3 nor) {
	float occ = 0.0;
    float sca = 1.0;
    for(int i=0; i<5; i++) {
        float h = 0.01 + 0.12*float(i)/4.0;
        float d = map(pos + h*nor).w;
        occ += max(h - d, 0.0) * sca;
        sca *= 0.95;
        if( occ>0.35 ) break;
    }
    return clamp( 1.0 - 3.0*occ, 0.0, 1.0 ) * (0.5+0.5*nor.y);
}

vec3 calc_normal(in vec3 p) {
    const float h = 0.00005;
    vec3 n = vec3(0.0);
    for(int i=0; i<4; i++) {
        vec3 e = 0.5773*(2.0*vec3((((i+3)>>1)&1),((i>>1)&1),(i&1))-1.0);
        n += e*map(p+e*h).w;
    }
    return normalize(n);
}

vec3 march(in vec3 ro, in vec3 rd) {
    const int MAX_ITERATIONS = 100;
    const float MIN_DISTANCE = 0.0002;
    const float MAX_DISTANCE = 1000.0;

    float distance_marched = 10.0;
    vec4 res = vec4(0.0);
    bool hit = false;
    for(int i = 0; i < MAX_ITERATIONS; i++) {
        vec3 pos = ro + distance_marched * rd;
        res = map(pos);
        if(abs(res.w) < MIN_DISTANCE * distance_marched) {
            hit = true;
            break;
        }
        if(distance_marched > MAX_DISTANCE) {
            return vec3(0.8);
        }
        distance_marched += res.w * 0.9;
    }
    if(!hit) return vec3(0.8);

    // lighting
    const vec3 light_pos = vec3(25.0, 100.0, 10.0);
    const vec3 light_color = vec3(3.0, 3.0, 3.0);
    const vec3 ambient = vec3(0.05, 0.05, 0.05);
    const float spec_strength = 0.05;

    vec3 pos = ro + rd * distance_marched;
    vec3 normal = calc_normal(pos);
    vec3 light_dir = normalize(light_pos - pos);

    vec3 diffuse = vec3(max(dot(normal, light_dir), 0.35) * res.rgb);
    diffuse *= light_color;
    vec3 reflect_dir = reflect(-light_dir, normal);
    float spec = pow(max(dot(light_dir, reflect_dir), 0.0), 32.0);
    vec3 specular = spec_strength * spec * light_color;

    vec3 light = ambient + diffuse + specular;
    light *= mix(0.20, 1.0, calc_ao(pos, normal));

    //return normal * 0.5 + 0.5;

    return light;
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
    const vec2 screen_size   = vec2(360.0, 360.0);
    const float cam_distance = 10.0;

    // cam
    vec3 ro = vec3(cam_distance, cam_distance, cam_distance);
    ro.x += cam_position.x;
    ro.z += cam_position.y;
    vec3 rt = vec3(ro.x - cam_distance, 0.0, ro.z - cam_distance);
    mat3 cm = set_camera(ro, rt, 0.0);
    // if doing AA, we do a for loop here and add offsets to uv
    vec2 uv = (gl_FragCoord.xy * 2.0 - screen_size.xy) / screen_size.y;
    const float fl = 5.0; // focal length
    vec3 rd = cm * normalize(vec3(uv, fl));

    vec3 shaded_color = march(ro, rd);
    shaded_color = pow(shaded_color, vec3(0.4545)); // gamma
    //float dist_from_center = distance(gl_FragCoord.x, 180.0);
    //float tcurve = clamp(pow(dist_from_center * 0.006, 3.0), 0.0, 1.0);
    //vec3 color = mix(shaded_color, vec3(0.8), tcurve);
    vec3 color = clamp(shaded_color, vec3(0.0), vec3(0.8));
    frag_color = vec4(color, 1.0);
}
