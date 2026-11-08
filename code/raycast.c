typedef struct {
    f32 t;
    v3  normal;
} RayIntersect;

// TODO(now): this has vec4 return, needs to be RayIntersection
// Also, still some glsl only stuff in here atm.
//
// tN should be replaced with hit
RayIntersect ray_intersect_hex_prism(v3 ray_origin, v3 ray_dir, v3 pos, f32 apothem, f32 height) {
    ray_origin = v3_sub(ray_origin, pos);
    f32 ks3 = 0.866025; // cos(30 degrees)

    // project ray origin and direction onto each normal
    v3 n1 = v3_new( 0.0, 0.0, 1.0); // sides
    v3 n2 = v3_new( ks3, 0.0, 0.5); // ...
    v3 n3 = v3_new(-ks3, 0.0, 0.5);
    v3 n4 = v3_new( 0.0, 1.0, 0.0); // cap

    f32 o1 = v3_dot(ray_origin, n1);
    f32 o2 = v3_dot(ray_origin, n2);
    f32 o3 = v3_dot(ray_origin, n3);
    f32 o4 = v3_dot(ray_origin, n4);

    f32 d1 = v3_dot(ray_dir, n1);
    f32 d2 = v3_dot(ray_dir, n2);
    f32 d3 = v3_dot(ray_dir, n3);
    f32 d4 = v3_dot(ray_dir, n4);

    // slab intersection: x = t at +extent plane, y = t at -extent plane
    v2 s1 = v2_new((apothem - o1) / d1, (-apothem - o1) / d1);
    v2 s2 = v2_new((apothem - o2) / d2, (-apothem - o2) / d2);
    v2 s3 = v2_new((apothem - o3) / d3, (-apothem - o3) / d3);
    v2 s4 = v2_new((height - o4) / d4, (-height - o4) / d4);

    // sign of normals
    f32 ns1 = 1.0;
    f32 ns2 = 1.0;
    f32 ns3 = 1.0;
    f32 ns4 = 1.0;

    // select correct intersection, make x near and y far and flip normal as needed
    if(s1.y < s1.x) { s1 = v2_new(s1.y, s1.x); ns1 = -1.0; }
    if(s2.y < s2.x) { s2 = v2_new(s2.y, s2.x); ns2 = -1.0; }
    if(s3.y < s3.x) { s3 = v2_new(s3.y, s3.x); ns3 = -1.0; }
    if(s4.y < s4.x) { s4 = v2_new(s4.y, s4.x); ns4 = -1.0; }
    
    // tN is really hit, and tN.x is hit.t, while tN.normal is hit.normal
    RayIntersect hit =                   { s1.x, v3_scale(n1, ns1) };
    if(s2.x > hit.t) hit = (RayIntersect){ s2.x, v3_scale(n2, ns2) };
    if(s3.x > hit.t) hit = (RayIntersect){ s3.x, v3_scale(n3, ns3) };
    if(s4.x > hit.t) hit = (RayIntersect){ s4.x, v3_scale(n4, ns4) };

    f32 t_exit = min(min(s1.y, s2.y), min(s3.y, s4.y));
    if(hit.t > t_exit || t_exit < 0.0) {
        return (RayIntersect){ .t = -1.0 };
    }
    return hit;
}
