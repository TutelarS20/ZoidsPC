#version 450
struct RainLight {
    vec4 source;
    vec4 color;
    vec4 cone;
};
layout(std140, set = 1, binding = 0) uniform Rain {
    vec4 clip[4];
    vec4 wide;
    vec4 eye;
    vec4 forward;
    vec4 right;
    vec4 up;
    vec4 params; /* EFB width, height, time, intensity */
    vec4 tint;
    vec4 ground; /* ground Y, player velocity XZ, speed response */
    vec4 view[3]; /* GX row-major world-to-view rows */
    vec4 layer; /* layer index, accumulated extra fall time, light count */
    vec4 sun;   /* world direction, intensity */
    vec4 radiance; /* directional colour, ambient scale */
    RainLight lights[4];
} rain;
layout(location = 0) out vec2 v_uv;
layout(location = 1) out vec4 v_color;
layout(location = 2) flat out float v_shape;

float hash(float n) { return fract(sin(n) * 43758.5453123); }
vec4 project(vec3 p) {
    vec4 wp = vec4(p, 1.0);
    vec3 v = vec3(dot(rain.view[0], wp), dot(rain.view[1], wp), dot(rain.view[2], wp));
    vec4 q = vec4(dot(rain.clip[0], vec4(v, 1.0)), dot(rain.clip[1], vec4(v, 1.0)),
                  dot(rain.clip[2], vec4(v, 1.0)), dot(rain.clip[3], vec4(v, 1.0)));
    q.x = q.x / (rain.wide.x > 0.0 ? rain.wide.x : 1.0) + rain.wide.y * q.w;
    return q;
}
vec3 drop_light(vec3 p, vec3 relative) {
    vec3 ray = p - rain.eye.xyz;
    ray *= inversesqrt(max(dot(ray, ray), 0.001));
    vec3 axis = normalize(relative);
    float alignment = dot(rain.sun.xyz - ray, axis);
    float glint = exp2(-10.0 * alignment * alignment);
    float backlit = pow(max(0.0, dot(ray, rain.sun.xyz)), 8.0);
    vec3 light = rain.tint.rgb * 0.44 * rain.radiance.w;
    light += rain.radiance.rgb * rain.sun.w * (0.16 + 0.43 * glint + 0.85 * backlit);
    for (int i = 0; i < int(rain.layer.z); ++i) {
        RainLight l = rain.lights[i];
        vec3 delta = p - l.source.xyz;
        float d2 = max(dot(delta,delta), 0.001);
        float r2 = d2 * l.source.w;
        if (r2 >= 9.0) continue;
        vec3 incident = delta * inversesqrt(d2);
        float falloff = (1.0 - smoothstep(4.0, 9.0, r2)) / (1.0 + r2);
        if (l.cone.w > -1.0)
            falloff *= smoothstep(l.cone.w - 0.08, l.cone.w, dot(incident, l.cone.xyz));
        float spec = dot(incident + ray, axis);
        light += l.color.rgb * falloff * (1.25 + 2.5 * exp2(-8.0 * spec * spec));
    }
    return light;
}

void main() {
    float id = float(gl_InstanceIndex);
    if (rain.tint.w > 1.5) {
        int layer = int(rain.layer.x + 0.5);
        float seed = float(layer) * 577.0 + 13.0;
        vec3 h = vec3(hash(id + 1.0 + seed), hash(id + 19.7 + seed), hash(id + 43.1 + seed));
        vec3 box = layer == 0 ? vec3(60.0, 40.0, 60.0) :
                   layer == 1 ? vec3(180.0, 100.0, 180.0) :
                                vec3(520.0, 220.0, 520.0);
        float world_r = layer == 0 ? 0.09 : layer == 1 ? 0.18 : 0.45;
        float alpha_scale = layer == 0 ? 1.0 : layer == 1 ? 0.75 : 0.55;
        float t = rain.params.z * (0.75 + 0.5 * hash(id + 7.3 + seed));
        vec3 fall = vec3(0.8, -2.6, 0.4);
        vec3 anchor = rain.eye.xyz - vec3(0.0, box.y * 0.12, 0.0);
        vec3 p = anchor + (fract(h + (fall * t - anchor) / box) - 0.5) * box;
        float sway = 0.35 * (layer == 0 ? 1.0 : layer == 1 ? 1.6 : 3.0);
        p.x += sin(rain.params.z * 1.3 + h.x * 40.0) * sway;
        p.z += cos(rain.params.z * 1.1 + h.z * 40.0) * sway;
        vec4 q = project(p);
        const vec2 corners[6] = vec2[6](vec2(-1,-1), vec2(1,-1), vec2(1,1),
                                         vec2(-1,-1), vec2(1,1), vec2(-1,1));
        vec2 uv = corners[gl_VertexIndex % 6];
        float px = clamp(world_r * abs(rain.clip[1].y) / max(abs(q.w), 0.01) * rain.params.y * 0.5, 1.0, 9.0);
        q.xy += uv * vec2(2.0 * px / rain.params.x, 2.0 * px / rain.params.y) * q.w;
        gl_Position = q;
        float dist = length(p - rain.eye.xyz);
        float near_fade = layer == 0 ? smoothstep(1.5, 3.0, dist) :
                          layer == 1 ? smoothstep(22.0, 34.0, dist) :
                                       smoothstep(110.0, 150.0, dist);
        float far_fade = layer == 0 ? 1.0 - smoothstep(24.0, 36.0, dist) :
                         layer == 1 ? 1.0 - smoothstep(120.0, 170.0, dist) :
                                      1.0 - smoothstep(380.0, 500.0, dist);
        v_uv = uv;
        v_color = vec4(rain.tint.rgb, 0.85 * alpha_scale * rain.params.w * near_fade * far_fade);
        v_shape = 2.0;
        return;
    }
    if (rain.tint.w > 0.5) {
        vec3 h = vec3(hash(id + 1.0), hash(id + 19.7), hash(id + 43.1));
        float period = mix(0.45, 1.1, hash(id + 63.7));
        float phase = mod(rain.params.z + hash(id + 31.1) * period, period);
        vec2 splash_box = vec2(50.0);
        vec2 xz = rain.eye.xz + (fract(h.xz - rain.eye.xz / splash_box) - 0.5) * splash_box;
        vec3 p = vec3(xz.x, rain.ground.x + 0.035, xz.y);
        vec4 q = project(p);
        const vec2 corners[6] = vec2[6](vec2(-1,-1), vec2(1,-1), vec2(1,1),
                                         vec2(-1,-1), vec2(1,1), vec2(-1,1));
        vec2 uv = corners[gl_VertexIndex % 6];
        float radius = 1.2 + 3.0 * clamp(phase / 0.25, 0.0, 1.0);
        q.xy += uv * vec2(2.0 * radius / rain.params.x, 2.0 * radius / rain.params.y) * q.w;
        gl_Position = q;
        float life = phase < 0.25 ? 1.0 - phase / 0.25 : 0.0;
        float near_fade = 1.0 - smoothstep(20.0, 25.0, length(xz - rain.eye.xz));
        v_uv = uv;
        v_color = vec4(rain.tint.rgb, 0.38 * rain.params.w * life * near_fade);
        v_shape = 1.0;
        return;
    }
    v_shape = 0.0;
    int layer = int(rain.layer.x + 0.5);
    float seed = float(layer) * 971.0;
    vec3 h = vec3(hash(id + 1.0 + seed), hash(id + 19.7 + seed),
                  hash(id + 43.1 + seed));
    vec3 box = layer == 0 ? vec3(72.0, 48.0, 72.0) :
               layer == 1 ? vec3(220.0, 120.0, 220.0) :
                            vec3(600.0, 260.0, 600.0);
    float scale = layer == 0 ? 1.0 : layer == 1 ? 1.6 : 3.0;
    float alpha_scale = layer == 0 ? 1.0 : layer == 1 ? 0.6 : 0.4;
    vec3 wind = vec3(2.5, -19.0, 1.2);
    vec3 anchor = rain.eye.xyz - vec3(0.0, box.y * 0.12, 0.0);
    // The drops are world anchored. Movement already produces parallax.
    // Use relative velocity for the streak and accelerate the near field.
    float weight = layer == 0 ? 1.0 : layer == 1 ? 0.45 : 0.12;
    float rush = rain.ground.w * weight;
    vec3 offset = wind * rain.params.z;
    offset.y += wind.y * rain.layer.y * (0.55 * weight);
    vec3 p = anchor + (fract(h + (offset - anchor) / box) - 0.5) * box;
    vec3 relative = wind;
    relative.y *= 1.0 + 0.55 * rush;
    vec2 velocity = rain.ground.yz;
    relative.xz -= velocity * (weight * min(1.0, 90.0 / max(length(velocity), 1.0)));
    float life = 0.18 * scale * (1.0 + 0.20 * rush);
    vec3 tail = p - relative * life;
    vec4 a = project(p), b = project(tail);
    // Reverse motion can send the tail through the eye plane.
    if (a.w <= 0.01) {
        gl_Position = vec4(0.0, 0.0, 2.0, 1.0);
        return;
    }
    if (b.w < a.w * 0.55)
        b = mix(a, b, (a.w * 0.45) / (a.w - b.w));
    vec2 an = a.xy / max(a.w, 0.0001), bn = b.xy / max(b.w, 0.0001);
    vec2 dpx = (an - bn) * rain.params.xy * 0.5;
    // Limit close passes to a quarter of the screen height.
    float fraction = min(1.0, 0.25 * rain.params.y / max(length(dpx), 1.0));
    b = mix(a, b, fraction * a.w / mix(b.w, a.w, fraction));
    vec2 side = normalize(vec2(-dpx.y, dpx.x) + vec2(0.00001)) * (2.4 / rain.params.xy);
    int corner = gl_VertexIndex % 6;
    const int ends[6] = int[6](0, 1, 1, 0, 1, 0);
    const float sides[6] = float[6](-1.0, -1.0, 1.0, -1.0, 1.0, 1.0);
    int end = ends[corner];
    vec4 q = end == 0 ? a : b;
    q.xy += side * sides[corner] * q.w;
    gl_Position = q;
    float dist = length(p - rain.eye.xyz);
    float near_fade = layer == 0 ? smoothstep(2.0, 5.0, dist) :
                      layer == 1 ? smoothstep(30.0, 45.0, dist) :
                                   smoothstep(140.0, 190.0, dist);
    float far_fade = layer == 0 ? 1.0 - smoothstep(30.0, 43.0, dist) :
                     layer == 1 ? 1.0 - smoothstep(140.0, 200.0, dist) :
                                  1.0 - smoothstep(420.0, 560.0, dist);
    v_uv = vec2(end == 0 ? 1.0 : 0.0, sides[corner]);
    float exposure = 1.0 / (1.0 + 0.55 * rush);
    v_color = vec4(drop_light(p, relative), 0.20 * exposure * alpha_scale * rain.params.w * near_fade * far_fade);
}
