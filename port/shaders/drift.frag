#version 450
#extension GL_GOOGLE_include_directive : require
#include "particle_depth.glsl"
layout(location=0) in vec2 uv;
layout(location=1) in vec4 color;
layout(location=2) flat in float kind;
layout(location=3) flat in float distanceCode;
layout(set=2,binding=1) uniform sampler2D coverage;
layout(set=2,binding=2) uniform sampler2D effects;

// Match geom.frag's opacity-weighted distance. Additive beams can have
// zero alpha, so preserve their visible core even without a depth sample.
float contactVisibility() {
    vec2 coord = gl_FragCoord.xy*depthMap.scale.xy;
    vec2 gb = textureLod(coverage,coord,0.0).gb;
    if (gb.y > 0.04 && gb.x > (distanceCode+0.008)*gb.y)
        return 1.0;
    vec3 light = textureLod(effects,coord,0.0).rgb;
    float core = smoothstep(0.05,0.55,max(light.r,max(light.g,light.b)));
    return 1.0-max(core,gb.y);
}
layout(location=0) out vec4 scene;
float dustNoise(vec2 p) {
    vec2 cell = floor(p);
    vec2 f = smoothstep(vec2(0),vec2(1),fract(p));
    vec4 n = dot(cell,vec2(1,57)) + vec4(0,1,57,58);
    vec4 v = fract(sin(n)*43758.5453);
    return mix(mix(v.x,v.y,f.x),mix(v.z,v.w,f.x),f.y);
}
void main() {
    if (behindWorld()) discard;
    float r2 = dot(uv,uv);
    bool spark = kind == 1.0;
    float mask;
    if (spark) {
        mask = (1.0-abs(uv.y))*(0.60+0.40*uv.x);
    } else if (kind < 0.0) {
        // Foot and jump plumes keep a ragged edge as they expand.
        float grain = mix(dustNoise(uv*4.0+kind),dustNoise(uv*13.0-kind),0.36);
        mask = (1.0-smoothstep(0.04,0.42+0.58*grain,r2))*(0.44+0.98*grain);
    } else if (kind >= 3.0) {
        float grain = dustNoise(uv*3.0+kind);
        mask = (1.0-smoothstep(0.02,0.60+grain*0.39,r2))*(0.4+0.85*grain);
    } else {
        mask = 1.0-smoothstep(0.0,1.0,r2);
    }
    float a = color.a*mask;
    if (a < 0.002) discard;
    a *= contactVisibility();
    scene = vec4(color.rgb*a,spark ? 0.0 : a);
}
