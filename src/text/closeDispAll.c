#include "model_archive.h"
#include "cobj.h"
#include "lobj.h"
#include "video.h"
#ifdef ZOIDS_PORT64
#include "../../port/src/port_game.h"
#include "../../port/src/port_ui_game.h"
#endif

extern ModelArchive *ending;
extern ModelArchive *textPos;
extern ModelArchive *dspFilter;
extern s32 cOn, fOn;
extern void HSD_SetZSortMode(s32 a, s32 b);
extern void HSD_StartRender(int pass);
extern void HSD_EndRender(void);
extern void HSD_VISetXFBDrawDone(void);
extern void VIWaitForRetrace(void);
extern void jobjDispAll(HSD_JObj *joint);
extern void closeDisp(void);
extern void closeDispC(void);
extern void dispAscii(void);

#ifdef ZOIDS_PORT64
static void closeDispAll_vs3(void)
{
    HSD_SetZSortMode(0, 0);
    HSD_StartRender(HSD_RP_SCREEN);
    if (HSD_CObjSetCurrent(ending->camera) != 0) {
        HSD_LObjSetCurrentAll(ending->lights);
        HSD_LObjSetupInit(ending->camera);
        if (cOn == 0)
            closeDisp();
        HSD_CObjEndCurrent();
    }
    if (HSD_CObjSetCurrent(textPos->camera) != 0) {
        dispAscii();
        if (cOn != 0)
            closeDispC();
        if (fOn != 0)
            jobjDispAll(dspFilter->models[0]);
        HSD_CObjEndCurrent();
    }
    HSD_EndRender();
    HSD_VICopyXFB(HSD_RP_SCREEN);
    HSD_VISetXFBDrawDone();
    VIWaitForRetrace();
}
#endif

void closeDispAll(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { closeDispAll_vs3(); return; }
#endif
    HSD_StartRender(HSD_RP_SCREEN);
    if (HSD_CObjSetCurrent(ending->camera) != 0) {
        HSD_LObjSetCurrentAll(ending->lights);
        HSD_LObjSetupInit(ending->camera);
        if (cOn == 0)
            closeDisp();
        HSD_CObjEndCurrent();
    }
    if (HSD_CObjSetCurrent(textPos->camera) != 0) {
#ifdef ZOIDS_PORT64
        port_gfx_set_menu_ui("credits");
#endif
        dispAscii();
        if (cOn != 0)
            closeDispC();
        if (fOn != 0)
            jobjDispAll(dspFilter->models[0]);
        HSD_CObjEndCurrent();
#ifdef ZOIDS_PORT64
        port_gfx_set_menu_ui(0);
#endif
    }
    HSD_EndRender();
    HSD_VICopyXFB(HSD_RP_SCREEN);
    HSD_VISetXFBDrawDone();
    VIWaitForRetrace();
}
