#version 450
struct Burst { vec4 origin; vec4 motion; vec4 dust; };
layout(std140,set=1,binding=0) uniform Drift {
    vec4 clip[4];
    vec4 wide;
    vec4 view[3];
    vec4 params; // viewport dimensions, interpolation offset, reserved
    Burst bursts[48];
} fx;
layout(location=0) out vec2 uv;
layout(location=1) out vec4 color;
layout(location=2) flat out float kind;
layout(location=3) flat out float distanceCode;

float hash(float x) { return fract(sin(x)*43758.5453); }
vec4 project(vec3 p) {
    vec4 w = vec4(p,1);
    vec4 v = vec4(dot(fx.view[0],w),dot(fx.view[1],w),dot(fx.view[2],w),1);
    vec4 q = vec4(dot(fx.clip[0],v),dot(fx.clip[1],v),dot(fx.clip[2],v),dot(fx.clip[3],v));
    q.x = q.x / max(1.0,fx.wide.x) + fx.wide.y*q.w;
    return q;
}
void main() {
    Burst b = fx.bursts[gl_InstanceIndex / 32];
    int id = gl_InstanceIndex % 32;
    bool stepDust = b.dust.w == 1.0;
    bool impact = b.dust.w == 2.0;
    bool skid = !stepDust && !impact;
    if (stepDust && id >= 8) { gl_Position=vec4(0,0,2,1); return; }
    float seed = dot(b.origin.xyz,vec3(5.13,7.47,17.3)) + float(id)*37.0;
    vec3 h = vec3(hash(seed),hash(seed+2.8),hash(seed+5.7));
    float t = max(0.0,b.origin.w-fx.params.z);
    float speed = clamp(length(b.motion.xy),0.08,1.6);
    vec2 dir = b.motion.xy / max(0.001, length(b.motion.xy));
    vec2 side = vec2(-dir.y,dir.x);
    int surface = int(b.motion.z);
    // Order matches DriftSurface. The same material drives every contact.
    const vec3 palette[7] = vec3[7](
        vec3(0.37,0.39,0.43), vec3(0.75,0.55,0.34), vec3(0.39,0.22,0.11),
        vec3(0.83,0.92,1.0), vec3(0.43,0.37,0.32), vec3(0.33,0.40,0.16),
        vec3(0.49,0.56,0.62));
    const int sparks[7] = int[7](22,1,1,0,9,0,27);
    const float opacity[7] = float[7](0.10,0.18,0.16,0.16,0.13,0.07,0.045);
    bool sand = surface == 1;
    bool snow = surface == 3;
    bool grass = surface == 5;
    bool metal = surface == 6;
    bool hard = surface == 0 || metal;
    float wet = clamp(b.motion.w,0.0,1.0);
    bool spray = h.z < wet && !snow;
    bool spark = skid && !spray && id < sparks[surface];
    bool puff = stepDust || id >= (impact ? 12 : hard ? 28 : 23);
    vec3 dust = palette[surface];
    if (spray) dust = vec3(0.66,0.79,0.87);
    else if (grass && !puff) dust = mix(vec3(0.23,0.19,0.08),vec3(0.46,0.55,0.21),h.z);
    vec3 velocity;
    velocity.xz = side*((h.x-0.5)*17.0) - dir*(2.0+h.y*13.0);
    velocity.y = 2.0 + h.z*(spark ? 10.0 : 7.0);
    velocity *= 0.45+0.65*speed;
    if (impact && !puff) {
        float angle = h.x * 6.283185;
        float spread = (9.0+12.0*h.y)*(0.7+speed*0.6);
        velocity.xz = vec2(cos(angle),sin(angle))*spread;
        velocity.y = (2.0+6.0*h.z)*speed;
    }
    vec3 p = b.origin.xyz + vec3(0,0.14,0);
    float size;
    float energy = min(speed*1.4,1.0);
    if (impact) energy = 0.65 + 0.55*speed;
    if (stepDust) {
        // Effect 56: a compact, grainy cloud left at each touchdown.
        float run = smoothstep(0.16,0.95,speed);
        float age = t/(0.27+0.06*run+0.05*h.y);
        float spread = 1.0-exp(-8.0*t);
        float angle = (float(id)+h.x)*0.785398;
        p.xz += vec2(cos(angle),sin(angle))*(0.28+spread*(0.5+h.y));
        p.xz -= dir*run*spread*1.2;
        p.y += 0.42+spread*(0.45+h.z*0.95);
        size = (1.05+spread*1.9)*(0.8+0.4*h.z)*(0.88+0.25*run);
        if (grass || metal) size *= 0.72;
        if (!spray && !snow)
            dust = mix(dust,vec3(0.92,0.86,0.67),surface == 0 ? 0.64*(1.0-wet) : 0.25);
        float density = spray ? 0.17 : opacity[surface]*2.45;
        kind = -1.0-h.x*10.0;
        color = vec4(dust*b.dust.rgb,density*(0.86+0.35*run)*(1.0-smoothstep(0.10,1.0,age)));
    } else if (impact && puff) {
        // The original jump bursts out in a low, hollow ring. Distribute the
        // twenty existing puffs around it so one side never goes missing.
        float angle = (float(id-12) + 0.55*h.x) * (6.283185/20.0);
        float age = t/(0.48+0.22*h.y);
        float expansion = 1.0-exp(-4.0*t);
        float radius = (2.6+10.0*expansion)*(0.88+0.18*h.y)*(0.9+0.12*speed);
        p.xz += vec2(cos(angle),sin(angle))*radius;
        p.y += 0.65 + expansion*(0.65+0.85*h.z);
        size = (2.1+3.3*expansion)*(0.85+0.3*h.z);
        if (grass || metal) size *= 0.76;
        float dryRoad = surface == 0 ? 1.0-smoothstep(0.0,0.45,wet) : 0.0;
        float density = spray ? 0.30 : opacity[surface]*3.3+0.24*dryRoad;
        if (!spray) dust = mix(dust,vec3(0.98,0.96,0.90),0.21+0.56*dryRoad);
        kind = -1.0-h.x*10.0;
        color = vec4(dust*b.dust.rgb,min(0.88,energy*density)*(1.0-smoothstep(0.12,1.0,age)));
    } else if (puff) {
        kind = 3.0 + h.x*10.0; // Unique noise offset for each puff
        float age = t/(0.36+h.y*0.38);
        p += velocity * (1.0-exp(-t*4.0))*0.19;
        p.y += 0.3+t*(sand ? 3.6 : 1.7);
        size = (0.52+age*(sand ? 2.9 : 2.15))*(0.8+h.z*0.6);
        float density = spray ? 0.13 : opacity[surface];
        if (grass || metal) size *= 0.68;
        color = vec4(dust*b.dust.rgb,energy*density*(1.0-smoothstep(0.0,1.0,age)));
    } else {
        kind = spark ? 1.0 : 0.0;
        p += velocity*t;
        p.y -= 16.0*t*t;
        float age = t/(0.21+0.28*h.y);
        size = spark ? 0.044 : (sand || snow ? 0.09 : 0.13);
        vec3 hot = mix(vec3(1.0,0.23,0.025),vec3(1.0,0.89,0.46),h.x);
        if (metal) hot = mix(hot,vec3(1.0,0.97,0.90),0.52);
        color = vec4(spark ? hot : dust*b.dust.rgb,energy*(1.0-smoothstep(0.14,1.0,age)));
        if (p.y < b.origin.y) color.a = 0.0;
    }
    if (color.a < 0.003) { gl_Position=vec4(0,0,2,1); return; }
    const vec2 corners[6] = vec2[6](vec2(-1,-1),vec2(1,-1),vec2(1,1),vec2(-1,-1),vec2(1,1),vec2(-1,1));
    uv = corners[gl_VertexIndex%6];
    vec4 center = vec4(p,1.0);
    vec3 viewPos = vec3(dot(fx.view[0],center),dot(fx.view[1],center),dot(fx.view[2],center));
    distanceCode = log2(1.0+length(viewPos))/log2(4001.0);
    vec4 q = project(p);
    vec2 aspect = vec2(fx.params.y/fx.params.x,1.0);
    float radius = max(size*abs(fx.clip[1].y),1.6*q.w/fx.params.y);
    if (spark) {
        velocity.y -= 32.0*t;
        vec4 tip = project(p-velocity*0.035);
        vec2 line = (q.xy*tip.w-tip.xy*q.w)/aspect;
        vec2 axis = line/max(length(line),0.0001);
        q = mix(q,tip,0.5-0.5*uv.x);
        q.xy += vec2(-axis.y,axis.x)*aspect*radius*uv.y;
    } else {
        // Short torn blades tumble in the wake. Keep spray and dust round.
        vec2 offset = uv;
        if (impact && puff) offset.y *= 0.66;
        if (grass && !spray && !puff) {
            float angle = 6.283185*h.y + t*(h.x-0.5)*18.0;
            vec2 axis = vec2(cos(angle),sin(angle));
            offset = axis*uv.x*(0.6+h.z) + vec2(-axis.y,axis.x)*uv.y*0.28;
        }
        q.xy += offset*aspect*radius;
    }
    gl_Position = q;
}
