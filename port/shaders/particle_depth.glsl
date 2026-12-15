// Final-resolution particles still intersect the original world depth.
// The visible area excludes overscan at the bottom of the EFB.
layout(set=2,binding=0) uniform sampler2D worldDepth;
layout(std140,set=3,binding=0) uniform ParticleDepth { vec4 scale; } depthMap;
bool behindWorld() {
    return gl_FragCoord.z > textureLod(worldDepth, gl_FragCoord.xy*depthMap.scale.xy, 0.0).r;
}
