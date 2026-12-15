#ifndef ZOIDS_TTL_MAIN_PAINT_WORKSHOP_INTERNAL_H
#define ZOIDS_TTL_MAIN_PAINT_WORKSHOP_INTERNAL_H

#ifdef ZOIDS_PORT64
extern "C" {
extern "C" int port_paint_gpu(void);
extern "C" void port_paint_set_instance_ex(int, const char *, int, float);
extern "C" void port_paint_clear_instance(void);
static constexpr s16 port_setting_paint_row = 4;
bool port_setting_can_paint();
bool port_setting_paint_selected();
void port_paint_shop_run(bool pad_confirm = false);
}
#endif

#endif
