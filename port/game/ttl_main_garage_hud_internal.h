#ifndef ZOIDS_TTL_MAIN_GARAGE_HUD_INTERNAL_H
#define ZOIDS_TTL_MAIN_GARAGE_HUD_INTERNAL_H

#ifdef ZOIDS_PORT64
extern "C" {
#ifndef ZOIDS_TTL_MAIN_GARAGE_HUD_IMPLEMENTATION
extern
#endif
struct {
    f32 box[4][2];
    s32 box_on[4];
    f32 help[2];
    s32 help_on;
    f32 help_alpha;
} port_farm_parts;
/* debug dump of a menu archive's joint tree (defined with the farm interface code);
   the farm screens pass menu1p, the save / load screen its own menu_saveloadp */
void port_jdump(void *archivep);
/* a garage screen's menu buttons: per screen a table of (joint, child) pairs the interface
   draws as buttons (defined with the farm interface code) */
struct PortBtnDef {
    s16 joint; /* ((MenuArchive *)menu1p)->joints[] index */
    s16 child; /* child of that joint: the button, its origin is its centre */
    const char *label;
    f32 w, h;  /* the button's size, dp */
    s16 align; /* 0 left, 1 centre, 2 right */
    f32 fs;    /* font size, dp */
    s16 style; /* 0 button box, 1 bare label, 2 small tab */
    s16 sub;   /* 0: the child itself; N: its child N-1 (one level deeper) */
};
void port_buttons_hide(const struct PortBtnDef *defs, s32 n);
void port_buttons_publish(const struct PortBtnDef *defs, s32 n);
struct HSD_CObj; /* cobj.h not yet included: tag matches typedef struct HSD_CObj HSD_CObj */
extern s32 port_joint_screen(HSD_JObj *j, HSD_CObj *cobj, f32 *x, f32 *y);
void port_farm_publish_screen(s32 screen);
extern struct PortSaveLoad port_sl;
extern bool port_shop_terminal_overlay;
extern PortShopInventory port_shop_inventory;
extern "C" const char *port_ui_text_owner(const char *);
void port_gx_set_anchor(int anchor);
void port_text_frame_begin(void);
void port_text_frame_end(void);
bool port_garage_hud_ready();
PortTerminalPrompt port_terminal_prompt();
void port_publish_entry_hud();
extern bool port_setting;
extern bool port_setting_slot_on;
extern float port_setting_slot[2];
extern MenuArchive *csrFile;
extern s32 csrDispON;
void port_farm_cursor();
void port_setting_draw(HSD_JObj *j,const char *group,int index,int side,bool tree);
extern bool port_detail_pictures;
struct PortDetailPictureScope {
    PortDetailPictureScope() { port_detail_pictures=true; }
    ~PortDetailPictureScope() { port_detail_pictures=false; }
};
void port_picture_frame(HSD_JObj *j);
void port_picture_draw(HSD_JObj *root, const char *name, int group, int row);
}
#define SET_TREE(j,g,i,a) port_setting_draw(j,g,i,a,true)
#define SET_FACE(j,g,i,a) port_setting_draw(j,g,i,a,false)
#define SET_ROW(j,g,i) (port_setting ? port_setting_draw(j,g,i,-1,false) : port_picture_frame(j))
#define PICTURE_DRAW(j,name,group,row) port_picture_draw(j,name,group,row)
#define PICTURE_FRAME(j) port_picture_frame(j)
#else
#define SET_TREE(j,g,i,a) jobjDispAll(j)
#define SET_FACE(j,g,i,a) HSD_JObjDisp(j,0,7,0)
#define SET_ROW(j,g,i) HSD_JObjDisp(j,0,7,0)
#define PICTURE_DRAW(j,name,group,row) jobjDispAll(j)
#define PICTURE_FRAME(j) HSD_JObjDisp(j,0,7,0)
#endif

#endif
