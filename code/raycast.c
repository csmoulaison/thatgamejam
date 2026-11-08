#define CAM_DISTANCE     15.0
#define CAM_FOCAL_LENGTH 6.0

typedef enum {
    HIT_NONE,
    HIT_HEX,
    HIT_TYPE_COUNT,
} HitType;

typedef struct {
    HitType type;
    union {
        struct {
            i32 id;
        } hex;
    };
} RayHit;

typedef struct {
    f32 t;
    v3  normal;
} RayIntersection;

// returns t and normal
RayHit raycast_from_screen_position(Game* game, CamInfo* cam, v2 screen_pixel_pos, v2 screen_pixel_size) {
    // NOTE: The details here need to match the calculations
    // made in sdf.frag.

    // If I'm not mistaken, this is correcting for screen
    // aspect ratio as is due to dividing both these only by
    // screen_size.y

    v2 viewport_uv = v2_scale(v2_sub(v2_scale(screen_pixel_pos, 2.0), screen_pixel_size), 1.0 / screen_pixel_size.y);
    v3 ray_direction = v3_scale(cam->basis_w, CAM_FOCAL_LENGTH);
    ray_direction    = v3_add(ray_direction, v3_scale(cam->basis_u, viewport_uv.x));
    ray_direction    = v3_add(ray_direction, v3_scale(cam->basis_v, -viewport_uv.y));

    return (RayHit){};
}

#if 0
// TODO(now): this has vec4 return, needs to be RayIntersection
// Also, still some glsl only stuff in here atm.
RayIntersection intersect_hex_prism(in vec3  ro, in vec3  rd, in f32 ra, in f32 he) {
    f32 ks3 = 0.866025;

    // normals
    const v3 n1 = vec3( 1.0,0.0,0.0);
    const v3 n2 = vec3( 0.5,0.0,ks3);
    const v3 n3 = vec3(-0.5,0.0,ks3);
    const v3 n4 = vec3( 0.0,1.0,0.0);

    // slabs intersections
    v3 t1 = v3((v2(ra,-ra) - dot(ro, n1))/dot(rd,n1), 1.0);
    v3 t2 = v3((v2(ra,-ra) - dot(ro, n2))/dot(rd,n2), 1.0);
    v3 t3 = v3((v2(ra,-ra) - dot(ro, n3))/dot(rd,n3), 1.0);
    v3 t4 = v3((v2(he,-he) - dot(ro, n4))/dot(rd,n4), 1.0);
    
    // inetsection selection
    if(t1.y<t1.x) t1=vec3(t1.yx,-1.0);
    if(t2.y<t2.x) t2=vec3(t2.yx,-1.0);
    if(t3.y<t3.x) t3=vec3(t3.yx,-1.0);
    if(t4.y<t4.x) t4=vec3(t4.yx,-1.0);
   
    v4            tN=vec4(t1.x,t1.z*n1);
    if(t2.x>tN.x) tN=vec4(t2.x,t2.z*n2);
    if(t3.x>tN.x) tN=vec4(t3.x,t3.z*n3);
    if(t4.x>tN.x) tN=vec4(t4.x,t4.z*n4);
    
    f32 tF = min(min(t1.y,t2.y),min(t3.y,t4.y));
    
    // no intersection
    if( tN.x>tF || tF<0.0) return vec4(-1.0);

    return tN;
}
#endif
