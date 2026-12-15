// Shared equirectangular sky-cache mapping (bake: sky_impl.glsl, lookup: sky_cached.frag).
// The cache stores the upper hemisphere plus a thin band below the horizon, which
// keeps the cloud resolution high where it is actually visible.
#ifndef SKY_CACHE_MAP_GLSL
#define SKY_CACHE_MAP_GLSL

// Lowest latitude stored by the cache, in radians (-10 degrees).
#define SKY_CACHE_LAT_MIN (-0.17453293)

vec2 sky_cache_uv(vec3 dir)
{
    const float PI = 3.141592653589793;
    return vec2(atan(dir.x, dir.z) / (2.0 * PI) + 0.5,
                (0.5 * PI - asin(clamp(dir.y, -1.0, 1.0))) / (0.5 * PI - SKY_CACHE_LAT_MIN));
}

#endif
