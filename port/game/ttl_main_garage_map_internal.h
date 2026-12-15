#ifndef ZOIDS_TTL_MAIN_GARAGE_MAP_INTERNAL_H
#define ZOIDS_TTL_MAIN_GARAGE_MAP_INTERNAL_H

#ifdef ZOIDS_PORT64
extern "C" {
#ifndef ZOIDS_TTL_MAIN_GARAGE_MAP_IMPLEMENTATION
void port_map_draw(HSD_JObj *j, f32 dp, bool children = true, bool hide_surface = false);
#endif
bool port_map_description(PortMapInfo &map, const char *source);
}
#endif

#endif
