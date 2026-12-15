// Point stars shared by the procedural sky and the cached sky (full resolution).
float sky_star_hash(vec3 p)
{
    p = fract(p * 0.1031);
    p += dot(p, p.yzx + 33.33);
    return fract((p.x + p.y) * p.z);
}

vec3 star_points(vec3 dir, float time)
{
    vec3 col = vec3(0.0);
    vec3 grid = dir * 145.0;
    vec3 cell = floor(grid);
    vec3 local = fract(grid) - 0.5;
    float h = sky_star_hash(cell);
    if (h > 0.968) {
        vec3 jitter = vec3(sky_star_hash(cell + 1.1), sky_star_hash(cell + 2.3), sky_star_hash(cell + 3.7)) - 0.5;
        float dist = length(local - jitter * 0.55);
        float bright = (1.0 - smoothstep(0.0, 0.17, dist));
        float twinkle = 0.78 + 0.22 * sin(time * (1.8 + h * 4.0) + h * 62.83);
        float temp = sky_star_hash(cell + 7.9);
        vec3 star_tint = mix(vec3(0.76, 0.86, 1.0), vec3(1.0, 0.88, 0.72), temp);
        col += star_tint * bright * bright * twinkle * (0.55 + 1.15 * smoothstep(0.968, 0.999, h));
    }
    return col;
}
