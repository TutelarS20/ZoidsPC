/* Map the HDR sky into the LDR world target. Roll off the peak with a
 * unit-slope shoulder and scale RGB together to preserve the cloud tint. */
vec3 sky_tonemap(vec3 color, float golden_sunset)
{
    const float knee = 0.74;
    float peak = max(max(color.r, color.g), color.b);
    float excess = max(peak - knee, 0.0);
    float compressed = peak - excess * excess / (excess + (1.0 - knee));
    vec3 soft = color * (compressed / max(peak, 1e-5));
    // The sunset retains the punch of the original sky highlight response.
    vec3 bright = color / (1.0 + max(color - vec3(0.84), vec3(0.0)) * 0.35);
    return mix(soft, bright, 0.78 * golden_sunset);
}
