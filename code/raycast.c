typedef struct {
    f32 t;
    v3  normal;
} RayIntersect;

// TODO(now): this has vec4 return, needs to be RayIntersection
// Also, still some glsl only stuff in here atm.
//
// tN should be replaced with hit
RayIntersect ray_intersect_hex_prism(v3 ray_origin, v3 ray_dir, f32 ra, f32 he) {
#if 0
    f32 ks3 = 0.866025;
    v3 norm1 = v3_new( 1.0, 0.0, 0.0);
    v3 norm2 = v3_new( 0.5, 0.0, ks3);
    v3 norm3 = v3_new(-0.5, 0.0, ks3);
    v3 norm4 = v3_new( 0.0, 1.0, 0.0);

    // slabs intersections
    v3 t1 = v3_new((v2_new(ra, -ra) - v3_dot(ro, norm1)) / v3_dot(rd, norm1), 1.0);
    v3 t2 = v3_new((v2_new(ra, -ra) - v3_dot(ro, norm2)) / v3_dot(rd, norm2), 1.0);
    v3 t3 = v3_new((v2_new(ra, -ra) - v3_dot(ro, norm3)) / v3_dot(rd, norm3), 1.0);
    v3 t4 = v3_new((v2_new(he, -he) - v3_dot(ro, norm4)) / v3_dot(rd, norm4), 1.0);
    
    // inetsection selection
    if(t1.y < t1.x) t1 = vec3(t1.yx, -1.0);
    if(t2.y < t2.x) t2 = vec3(t2.yx, -1.0);
    if(t3.y < t3.x) t3 = vec3(t3.yx, -1.0);
    if(t4.y < t4.x) t4 = vec3(t4.yx, -1.0);

    // tN is really hit, and tN.x is hit.t, while tN.normal is hit.normal
    RayIntersect hit = {};
    hit.t = t1.x;
    v4 tN              = v4_new(t1.x, t1.z * n1);
    if(t2.x > tN.x) tN = v4_new(t2.x, t2.z * n2);
    if(t3.x > tN.x) tN = v4_new(t3.x, t3.z * n3);
    if(t4.x > tN.x) tN = v4_new(t4.x, t4.z * n4);
    
    f32 tF = min(min(t1.y, t2.y), min(t3.y, t4.y));
    
    // no intersection
    if(tN.x > tF || tF < 0.0) {
        return vec4(-1.0);
    }

    return tN;
#endif

    return (RayIntersect){};
}
