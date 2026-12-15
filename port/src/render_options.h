#pragma once

/* CONFIG posts one coherent request. The render thread publishes the new
   atmosphere settings only after all replacement textures are ready. */
typedef struct {
    float scale, aspect;
    int atlas, cloud_quality, fog_divisor;
} PortRenderOptions;

void port_gfx_request_options(PortRenderOptions options);
void port_config_apply_atmosphere(int cloud_quality, int fog_divisor);
