vec3 zi_sun_disk(vec3 dir, vec3 to_sun, vec3 scatter_tint, float intensity)
{
    float mu = dot(dir, to_sun);
    float disk = smoothstep(0.999762, 0.999877, mu); // cos(1.25°), cos(0.90°)
    vec3 core = mix(scatter_tint, vec3(1.0, 0.995, 0.98), 0.80);
    return core * (2.15 * intensity * disk * smoothstep(-0.04, 0.03, dir.y));
}

vec3 zi_az_el(float az, float el)
{
    return vec3(sin(az)*cos(el), sin(el), cos(az)*cos(el));
}

float zi_moon_noise(vec2 p, float seed)
{
    vec2 i = floor(p), f = fract(p);
    f = f*f*(3.0-2.0*f);
    float a = sky_star_hash(vec3(i, seed));
    float b = sky_star_hash(vec3(i+vec2(1.0,0.0), seed));
    float c = sky_star_hash(vec3(i+vec2(0.0,1.0), seed));
    float d = sky_star_hash(vec3(i+vec2(1.0,1.0), seed));
    return mix(mix(a,b,f.x), mix(c,d,f.x), f.y);
}

float zi_moon_albedo(vec2 q, float seed)
{
    float mare = smoothstep(0.36, 0.64, zi_moon_noise(q*2.8, seed));
    float a = 0.86 - 0.18*mare + 0.10*(zi_moon_noise(q*11.0, seed+11.0)-0.5);
    for (int i = 0; i < 6; ++i) {
        float k = float(i);
        vec2 p = vec2(sky_star_hash(vec3(k,seed,13.0)),
                      sky_star_hash(vec3(k,seed,29.0)))*1.42-0.71;
        float r = mix(0.055, 0.19, sky_star_hash(vec3(k,seed,61.0)));
        float d = length(q-p)/r;
        float bowl = 1.0-smoothstep(0.70, 1.00, d);
        float rim = smoothstep(0.80, 0.97, d)*(1.0-smoothstep(1.02, 1.20, d));
        a += 0.14*rim-0.16*bowl;
    }
    return clamp(a, 0.45, 1.05);
}

vec4 zi_moon(vec3 dir, vec3 center, vec3 to_sun, float radius,
             vec3 tint, float seed, float gain)
{
    float mu = dot(dir, center);
    float edge = cos(radius);
#ifdef SKY_CACHE_BAKE
    // Neighbouring fragments in a phased bake are several cache texels apart.
    float aa = sin(radius) * 3.14159265 / cl.cache_size.x;
#else
    float aa = clamp(0.70*fwidth(mu), 0.000001, (1.0-edge)*0.40);
#endif
    if (mu < min(cos(2.2*radius), edge-aa))
        return vec4(0.0);
    float horizon = smoothstep(0.0, 0.09, dir.y);
    vec3 right = normalize(cross(vec3(0.0,1.0,0.0), center));
    vec3 up = cross(center, right);
    vec2 q = vec2(dot(dir,right), dot(dir,up)) / sin(radius);
    float rr = dot(q,q);
    float mask = smoothstep(edge-aa, edge+aa, mu);
    float phase = clamp(0.5*(1.0-dot(center,to_sun)), 0.0, 1.0);
    float halo = 0.035*phase*exp(-2.2*max(rr-1.0,0.0))*
                 (1.0-smoothstep(2.4,4.5,rr))*(1.0-mask);
    vec3 rgb = tint*halo;
    if (mask > 0.0) {
        vec2 p = q / max(sqrt(rr),1.0);
        vec3 n = p.x*right + p.y*up - sqrt(max(1.0-dot(p,p),0.0))*center;
        float nl = dot(n,to_sun);
        float lit = mix(0.0, sqrt(max(nl,0.0)),
                        smoothstep(-0.025,0.050,nl));
        rgb += tint * (mask*zi_moon_albedo(p,seed)*(0.025+gain*lit));
    }
    return vec4(rgb*horizon, mask*horizon);
}

// Post-catastrophe pair. Share apparent size, albedo and surface seeds
// across the day bake and the full-resolution night pass.
vec4 zi_ae(vec3 dir, vec3 center, vec3 sun, float gain)
{
    return zi_moon(dir,center,sun,radians(3.6),vec3(1.0,0.32,0.23),43.0,gain);
}

vec4 zi_se(vec3 dir, vec3 center, vec3 sun)
{
    return zi_moon(dir,center,sun,radians(1.65),vec3(0.27,0.60,1.0),17.0,0.94);
}

// Daylight silhouettes are part of the sky bake. Both moons share the
// actual solar direction, so the bright limbs face the sun.
vec3 zi_day_moons(vec3 dir, vec3 sun, vec3 sky_color)
{
#ifdef SKY_CACHE_BAKE
    if (dir.y < 0.03 || dir.y > 0.43) return vec3(0.0);
#endif
    float az = dot(sun.xz,sun.xz) > 1e-6 ? atan(sun.x,sun.z) : 0.0;
    vec3 large = zi_az_el(az-radians(58.0), radians(10.5));
    vec3 small = zi_az_el(az-radians(76.0), radians(19.0));
    vec4 a = zi_ae(dir,large,sun,0.75);
    vec4 b = zi_se(dir,small,sun);
    float luma = dot(sky_color,vec3(0.2126,0.7152,0.0722));
    float contrast = 1.0 - smoothstep(0.38,0.96,luma);
    float dusk = 1.0 - smoothstep(0.18,0.58,sun.y);
    return (a.rgb+b.rgb) * contrast * mix(0.52,0.94,dusk);
}

// Artistic trace of De, the shattered inner moon.
// All fragment coordinates are world fixed, including during cache refreshes.
vec3 zi_debris(vec3 dir, vec3 light, bool night)
{
    if (dir.y < 0.06 || dir.y > 0.66) return vec3(0.0);
    float az = atan(light.x,light.z) + radians(night ? 14.0 : -65.0);
    vec3 center = zi_az_el(az,radians(28.0));
    float facing = dot(dir,center);
    if (facing < 0.60) return vec3(0.0);
    vec3 tangent = vec3(cos(az),0.0,-sin(az));
    vec2 p = vec2(dot(dir,tangent),dot(dir,cross(center,tangent))) / facing;
    p.y -= 0.22*p.x - 0.10*p.x*p.x;
    if (abs(p.y) > 0.09) return vec3(0.0);
    float spread = 1.0-smoothstep(0.18,1.1,abs(p.x));
    float grain = zi_moon_noise(p*vec2(32.0,175.0),81.0);
    float dust = exp(-abs(p.y)*91.0)*grain*0.11;
    vec3 color = vec3(0.62,0.50,0.20)*dust;
    for (int i=0;i<3;++i) {
        float layer = float(i);
        float cells = 16.0*exp2(layer);
        float id = floor(p.x*cells);
        vec3 key = vec3(id,layer,29.0);
        float seed = sky_star_hash(key);
        vec2 q = vec2(fract(p.x*cells)-0.5, (p.y+(seed-0.5)*(0.052+layer*0.035))*cells);
        float size = mix(0.055,0.22,pow(sky_star_hash(key+7.0),3.0));
        q.x += (sky_star_hash(key+3.4)-0.5)*(0.72-1.9*size);
        float angle = 6.28318*sky_star_hash(key+8.1);
        vec2 axis = vec2(cos(angle),sin(angle));
        vec2 local = vec2(dot(q,axis),dot(q,vec2(-axis.y,axis.x)));
        float d = max(abs(local.x)+0.4*abs(local.y),abs(local.y)-0.22*local.x)-size;
        float aa = 0.0016*cells;
        float rock = 1.0-smoothstep(-aa,aa,d);
        float rim = smoothstep(-size,0.0,d)*smoothstep(-size,size,q.x-q.y);
        color += rock*(vec3(0.105,0.095,0.065)+vec3(0.50,0.37,0.10)*rim)*(1.0-0.24*layer);
    }
    return color*spread;
}

vec4 zi_moons(vec3 dir, vec3 primary, float fill_az)
{
    // At night the unused dust channel carries the remaining twilight fade.
    // Static night skies leave it at zero and keep the original framing.
    float visibility = smoothstep(0.0, 1.0, 1.0 + sky.zi.y);
    vec3 to_sun = zi_az_el(fill_az+radians(93.0), radians(-24.0));
    vec3 secondary = zi_az_el(fill_az,radians(mix(-5.0,16.0,visibility)));
    vec4 a = zi_ae(dir,primary,to_sun,1.08);
    vec4 b = zi_se(dir,secondary,to_sun);
    return (a + b*(1.0-a.a)) * visibility;
}

// Project a distant discharge onto a vertical plane fixed in world space.
// Evaluate it after the cloud cache so each flash lasts only its own frames.
float zi_bolt_path(float t, float seed)
{
    float x = 0.0;
    float amplitude = 0.016;
    float p = t * 2.8 + seed;
    for (int i = 0; i < 6; ++i) {
        float f = fract(p);
        vec2 g = fract((floor(p) + vec2(0, 1)) * 0.1031);
        g *= g + 19.19;
        g = 2.0 * fract(g * g) - 1.0;
        float w = f*f*f*(f*(6.0*f-15.0)+10.0);
        x += amplitude * mix(g.x*f, g.y*(f-1.0), w);
        amplitude *= 0.54;
        p = p * 2.08 + 3.7;
    }
    return x;
}

vec3 zi_lightning(vec3 dir, vec4 strike, float transmission)
{
    vec2 axis = vec2(sin(strike.y), cos(strike.y));
    float depth = dot(dir.xz, axis);
    if (depth < 0.85 || dir.y < 0.0) return vec3(0);
    vec2 p = vec2(dot(dir.xz, vec2(axis.y, -axis.x)), dir.y) / depth;
    vec2 q = (p - vec2(0.0, 0.255)) * vec2(10.0, 17.0);
    float cloud = exp(-dot(q,q)) * (0.10 + 0.19*(1.0-transmission));
    if (cloud > 0.001) {
        float detail = zi_moon_noise(p*31.0, strike.w) + 0.5*zi_moon_noise(p*76.0, strike.w);
        cloud *= 0.65 + 0.5*detail;
    }
    vec3 radiance = vec3(0.58,0.80,1.0)*cloud;
    if (abs(p.x) < 0.20 && strike.z > 0.0) {
        float top = 0.244;
        float t = clamp(1.0-p.y/top, 0.0, strike.z);
        float x = zi_bolt_path(t, strike.w) + 0.012*t*sin(strike.w);
        float d = length(p - vec2(x, top*(1.0-t)));
        // A narrow plasma core and two scattering lengths in the rain.
        float core = exp(-d*d / 0.0000018);
        float inner = exp(-d*158.0);
        float mist = exp(-d*24.0);
        float fade = 1.0 - smoothstep(0.231, 0.258, p.y);
        radiance += fade * (vec3(4.0)*core + vec3(0.66,0.88,1.00)*inner
                          + vec3(0.245,0.335,0.43)*mist);
    }
    return strike.x * radiance;
}
