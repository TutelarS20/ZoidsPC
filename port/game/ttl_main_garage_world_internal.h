#ifndef ZOIDS_TTL_MAIN_GARAGE_WORLD_INTERNAL_H
#define ZOIDS_TTL_MAIN_GARAGE_WORLD_INTERNAL_H

#ifdef ZOIDS_PORT64
extern "C" {
extern void __assert(const char *file, s32 line, const char *expr);
extern int g_garage_scene;
extern const void *g_garage_archive;
extern unsigned g_garage_asset_epoch;

class GarageSceneScope {
public:
    explicit GarageSceneScope(bool on) : active(on)
    {
        if (active) {
#ifndef NDEBUG
            if (g_garage_scene != 0)
                __assert(__FILE__, __LINE__, "g_garage_scene == 0");
#endif
            g_garage_scene = 1;
        }
    }
    void end()
    {
        if (active) {
            g_garage_scene = 0;
            active = false;
        }
    }
    ~GarageSceneScope() { end(); }
private:
    bool active;
};

typedef struct PortGarageView {
    float projection[7], viewport[6], widen;
    float view[3][4], inv_view[3][4];
    int active, valid, depth_valid;
} PortGarageView;
typedef struct HSD_CObj HSD_CObj;
extern "C" {
void GXGetProjectionv(f32 *ptr);
void GXGetViewportv(f32 *ptr);
float port_gx_garage_widen(void);
void port_garage_read_cached_view(HSD_CObj *cobj, f32 out[3][4]);
void port_gfx_publish_garage(const PortGarageView *view);
void port_gx_set_garage_world(int on);
void port_gx_flush(void);
}
extern s32 HSD_CObjGetProjectionType(HSD_CObj *cobj);
extern f32 HSD_CObjGetFov(HSD_CObj *cobj);
constexpr int PORT_PROJ_PERSPECTIVE = 1; /* include/cobj.h */
extern f32 farm_back_pad_cached;
extern int farm_back_pad_cached_valid;
PortGarageView garage_read_view(HSD_CObj *cobj);
int garage_same_view(const PortGarageView *a, const PortGarageView *b);
void garage_log_view_diff(int stage, const PortGarageView *a, const PortGarageView *b);
int garage_view_matches(HSD_CObj *cobj, const PortGarageView *view);
int garage_view_matches_logged(HSD_CObj *cobj, const PortGarageView *view, int stage);
bool garage_should_begin(void);
void menu_sDispBattleFarmCameraPrepare_vs3(void);
#ifndef ZOIDS_TTL_MAIN_GARAGE_WORLD_IMPLEMENTATION
void garage_draw_menu_world(bool draw_weapon, bool weapon_before_zoid = false,
                                   void (*preview)(ZoidState *) = 0, ZoidState *temp = 0);
#endif
void garage_probe_after_world(MenuArchive *back);
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
void garage_shadow_after_world(MenuArchive *back, const PortGarageView &v);
#endif
}
#endif

#endif
