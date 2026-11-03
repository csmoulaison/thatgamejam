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

