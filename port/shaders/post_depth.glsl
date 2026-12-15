// Shared GX perspective unprojection. View rays have z=-1 (not unit length).
float linear_view_depth(float depth, vec4 projection1, vec4 viewport1) {
    float denom = (depth - viewport1.y) / (viewport1.y - viewport1.x) + projection1.y;
    if (abs(denom) < 0.000001) denom = denom < 0.0 ? -0.000001 : 0.000001;
    return projection1.z / denom;
}

vec2 view_xy_per_texel(vec4 projection0, vec4 viewport0, vec4 viewport1) {
    return vec2(viewport1.z, -1.0) * 2.0 / (viewport0.zw * projection0.yw);
}

vec3 view_ray(vec2 pixel, vec4 projection0, vec4 projection1, vec4 viewport0, vec4 viewport1) {
    vec2 xy = (pixel - viewport0.xy - viewport0.zw * 0.5) *
              view_xy_per_texel(projection0, viewport0, viewport1);
    xy += vec2(projection0.z, projection1.x) / projection0.yw;
    return vec3(xy, -1.0);
}
