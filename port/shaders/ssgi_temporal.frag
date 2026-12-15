#version 450
// Motion is current minus previous UV. Alpha holds positive view distance.
layout(set=2,binding=0) uniform sampler2D currentGI;
layout(set=2,binding=1) uniform sampler2D historyGI;
layout(set=2,binding=2) uniform sampler2D velocity;
layout(std140,set=3,binding=0) uniform Resolve {
    vec4 camera[4];
    vec4 sizes;
    vec4 temporal;
} gi;
layout(location=0) out vec4 result;

void main() {
    ivec2 p = ivec2(gl_FragCoord.xy);
    ivec2 last = ivec2(gi.sizes.zw) - 1;
    vec4 center = texelFetch(currentGI, p, 0);
    result = center;
    if (center.a <= 0.0) return;

    // Reject other surfaces before estimating the local color distribution.
    float tolerance = max(0.32, 0.02 * center.a);
    vec3 sum = vec3(0), squares = vec3(0);
    float weight = 0.0;
    for (int y=-1; y<=1; ++y) for (int x=-1; x<=1; ++x) {
        ivec2 q = clamp(p + ivec2(x,y), ivec2(0), last);
        vec4 sampleGI = texelFetch(currentGI, q, 0);
        float w = max(0.0, 1.0 - abs(sampleGI.a - center.a) / tolerance);
        sum += w * sampleGI.rgb;
        squares += w * sampleGI.rgb * sampleGI.rgb;
        weight += w;
    }
    vec3 mean = sum / weight;
    result.rgb = mix(center.rgb, mean, 0.65);
    if (gi.temporal.y < 0.5) return;

    vec2 uv = gl_FragCoord.xy / gi.sizes.zw;
    vec2 motion = texelFetch(velocity, ivec2(uv * gi.sizes.xy), 0).rg;
    vec2 prev = uv - motion;
    if (any(lessThanEqual(prev, vec2(0))) || any(greaterThanEqual(prev, vec2(1)))) return;
    vec4 old = textureLod(historyGI, prev, 0.0);
    float confidence = 1.0 - smoothstep(0.25, 1.0, abs(old.a - center.a) / tolerance);
    vec3 sigma = sqrt(max(squares / weight - mean * mean, vec3(0)));
    vec3 bounds = 1.65 * sigma + 0.006;
    vec3 clipped = clamp(old.rgb, mean - bounds, mean + bounds);
    float stability = 0.88 * exp(-9.0 * length(motion));
    result.rgb = mix(result.rgb, clipped, confidence * stability);
}
