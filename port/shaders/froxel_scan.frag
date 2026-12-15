#version 450
/*
 * Radix-8 front-to-back prefix scan over the froxel slice column, two passes
 * of a log8(FZ) scan. A froxel holds in-scatter S and transmittance T of the
 * slice range that ends at its own slice; offsets 1 and 8 cover 8 and then 64
 * slices, so a 64-slice volume is fully integrated.
 *
 * The atlas is laid out as column blocks: the 64 slices of one column (x, y)
 * are the 8x8 block at (x*8, y*8), slice s at (s % 8, s / 8). Every read of
 * one scan stays inside that block, so the passes stream through the cache
 * instead of jumping between tiles 160x90 texels apart.
 *
 * This is split out of post.frag as its own tiny pipeline: the post uber-shader
 * allocates nine samplers and 148 fragment uniforms, and the scan needs one
 * texelFetch source and 32 bytes, so running the atlas through it costs most of
 * the fog time in descriptor/bandwidth setup.
 *
 * The fragment stage sees every atlas texel once (the viewport is the full
 * atlas). Blocks outside the FX x FY grid write the identity element.
 */
layout(set = 2, binding = 0) uniform sampler2D u_source;
layout(std140, set = 3, binding = 0) uniform FroxelScan {
    vec4 grid; /* FX, FY, FZ, slice-block side (8) */
    vec4 scan; /* offset (1, 8), reserved */
} fs;
layout(location = 0) out vec4 o_color;

/* Column-block atlas address of froxel (x, y, s): the 64 slices of a column
   are one 8x8 block, slice s at (s % 8, s / 8) inside the block. */
ivec2 froxel_texel(int x, int y, int s) {
    return ivec2(x, y) * 8 + ivec2(s % 8, s / 8);
}

/* front composed over back; front is the nearer slice range. */
vec4 scan_combine(vec4 front, vec4 back) {
    return vec4(front.rgb + front.a * back.rgb, front.a * back.a);
}

void main() {
    const vec4 identity = vec4(0.0, 0.0, 0.0, 1.0);
    int fx = int(fs.grid.x), fy = int(fs.grid.y);
    int fz = int(fs.grid.z), tiles = int(fs.grid.w);
    int offset = int(fs.scan.x);
    if (fx <= 0 || fy <= 0 || fz != 64 || tiles != 8 || offset <= 0) {
        o_color = identity;
        return;
    }
    ivec2 px = ivec2(gl_FragCoord.xy);
    int x = px.x / 8, y = px.y / 8;
    int slice = (px.y % 8) * 8 + (px.x % 8);
    if (x >= fx || y >= fy || slice >= fz) {
        o_color = identity;
        return;
    }
    /* Farthest candidate first: slices - 7*offset .. -offset, then 0. Each tap
       is the block a previous segment ended at; descending order keeps the
       composition front-to-back. Addresses below slice 0 are skipped; the
       identity absorbs them. */
    vec4 acc = identity;
    for (int j = 7; j >= 1; --j) {
        int s = slice - j * offset;
        if (s < 0) continue;
        acc = scan_combine(acc, texelFetch(u_source, froxel_texel(x, y, s), 0));
    }
    acc = scan_combine(acc, texelFetch(u_source, froxel_texel(x, y, slice), 0));
    o_color = acc;
}
