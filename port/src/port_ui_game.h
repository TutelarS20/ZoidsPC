/* What the game's menus publish to the port's interface (port/ui): plain C types only, so the
   game's sources (built freestanding) and the interface share it. */
#ifndef PORT_UI_GAME_H
#define PORT_UI_GAME_H
#include "../include/port_tev.h"
#include "port_online_farm_state.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Campaign illustrations cover the screen. Their foreground shares a centered 4:3 canvas. */
enum { PORT_GX_VN_OFF, PORT_GX_VN_BACKGROUND, PORT_GX_VN_FOREGROUND, PORT_GX_VN_DIALOG_FRAME };
void port_gx_set_vn_layout(int layout);
void port_gx_set_hud_full_width(int enabled);
/* Perspective menu scenes: full-width draws stretch to the picture, edge draws anchor to their side. */
void port_gx_set_edge_fill(int enabled);

/* ZOIDS BATTLE's pilot entry (ttl_main.cpp menu_sDispBattleHumanEntry), every frame it is up */
enum PortPictureGroup { PIC_ENTRY, PIC_HELP, PIC_INVENTORY, PIC_EQUIPMENT, PIC_DETAIL, PIC_SUBTREE };
enum PortPictureLayer { PIC_UNDERLAY, PIC_OVERLAY, PIC_BACKGROUND };
enum { PIC_STRETCH = 4 };
#ifdef ZOIDS_PORT64
struct HSD_JObj;
void port_ui_publish_subtree(struct HSD_JObj *root,const char *group,int anchor,int layer);
int port_text_model_digit(struct HSD_JObj *glyph, struct HSD_JObj *reference, int digit);
#endif
enum { PORT_TEXT_STORY = 4 };
struct PortTextRect {
    char text[320];
    float x0, y0, x1, y1;
    unsigned rgba, shadow_rgba;
    float height, leading, clip[4];
    int font; /* model face 0..4, PORT_FONT_BODY, or PORT_FONT_LABEL */
    int mode; /* 0 left, 1 centre each line, 2 right, 3 centre the block */
    int anchor;
};
enum { PORT_FONT_BODY = -1, PORT_FONT_LABEL = 5 }; /* static labels always use Orbitron */
struct PortPicture {
    float xy[4][2], uv[4][2], clip[4];
    unsigned label_tint; /* native TEV modulation in ImGui RGBA order */
    void *texture, *sampler;
    unsigned long long source_hash; /* original GX content, independent of replacement packs */
    unsigned long long portrait_hash; /* cached 512x512 portrait for this Zoid row, if any */
    void *extra_texture[2], *extra_sampler[2]; /* mission operator's animated material */
    float mission_uv[3][4];
    int group, side, row;
    int vertices, primitive, cull; /* original GX mesh topology and face selection */
    float mesh[32][4]; /* x,y,u,v in original draw order */
    unsigned mesh_color[32];
    unsigned corner[4];
    int layer, additive, generic;
    struct PortTextRect rect; /* ordered generic font call, otherwise empty */
    PortGfxTev tev; /* full-material mesh: GX material evaluated on ImGui vertices */
    unsigned raster[4]; /* constant second raster input: channel+1 and packed RGBA */
    int blend_key;
    char owner[48], name[112];
};
void port_picture_scope(const char *group, const char *path, int anchor, int layer);
int port_menu_group_begin(void);
void port_menu_group_end(void);
int port_menu_native_text_begin(const char *owner, int side);
void port_menu_native_text_end(void);
int port_native_text_begin(void);
int port_native_rect_begin(float x0, float x1);
void port_native_text_end(int group);
int port_menu_capture_on(void);
int port_menu_rigid_pass(void);
/* A named rigid panel uses one anchor for every capture transaction. */
enum { PORT_MENU_SCREEN_PASS = 2 };
int port_menu_panel_anchor(const char *owner);
int port_menu_renderer_ready(void);
int port_window_threaded(void);
int port_ui_offscreen_ready(void);
static inline int port_ui_game_ready(void)
{
    return port_window_threaded() || port_ui_offscreen_ready();
}
int port_menu_capture_rect(const struct PortTextRect *r);
int port_gfx_text_enqueue(const struct PortTextRect *r);
int port_text_enabled(void);
int port_text_collect(struct PortTextRect *r, const char *text);
/* Coordinates are in the active GX position matrix; an optional world matrix
   (camera view) replaces it for the joint-model font. */
int port_gx_text_point(const float (*view)[4], float x, float y, float z,
                       float *sx, float *sy);
void port_gx_text_state(struct PortTextRect *r, int os_font);
void port_gx_text_probe(struct PortTextRect *r);
int port_gx_text_probing(void);
void port_gfx_set_menu_ui(const char *owner);
const char *port_menu_ui_owner(void);
void port_picture_parent(int group,int row);
void port_picture_frame_begin(void);
void port_picture_frame_end(void);
void port_picture_frame_rect(float x, float y, float w, float h);
void port_picture_portrait_hash(unsigned long long hash);
void port_picture_occlude(void);
int port_frame_is_battle(void);
#ifdef __ANDROID__
void port_android_mark_hud(void);
int port_frame_native_hud(void);
#endif
int port_frame_is_loading(void);
const struct PortPicture *port_frame_pictures(int *count);
enum { PORT_SHOP_BUY_ROWS = 5 };
enum PortShopBuyCategory {
    PORT_SHOP_ZOIDS, PORT_SHOP_WEAPON, PORT_SHOP_OPTION, PORT_SHOP_SUB_PARTS
};
struct PortTerminalPrompt {
    int on, buttons, yes;
    char text[512];
};
struct PortShopInventory {
    int page, pages, count;
    struct {
        int quantity;
        char name[56];
    } rows[13];
};
struct PortShopBuy {
    int count, selected, start, total, price, balance;
    int category, selling, choose_zoid, owned, equipped;
    int home, categories, empty, preview;
    float reveal;
    char featured_zoid[56];
    unsigned long long featured_hash;
    char compatible_zoid[56];
    struct PortTerminalPrompt prompt;
    struct PortShopInventory inventory;
    struct {
        char name[56];
        unsigned long long portrait_hash;
    } rows[PORT_SHOP_BUY_ROWS];
};
void port_shop_buy_publish(const struct PortShopBuy *shop);
void port_shop_buy_fallback(const struct PortShopBuy *shop);
const struct PortShopBuy *port_frame_shop_buy(void);

struct PortSaveTerminal {
    int on, loading, card, selected, mission, bl_campaign;
    struct {
        int number, occupied, year, month, day, seconds, zoids, balance, stage, farm;
        char pilot[48], partner[48];
    } rows[4];
    struct PortTerminalPrompt prompt;
};
void port_save_terminal_publish(const struct PortSaveTerminal *save);
const struct PortSaveTerminal *port_frame_save_terminal(void);

struct PortEntryCard {
    char pilot[32], zoid[56];
    int stat[3], zoid_stat[3];
    unsigned long long portrait_hash;
};
struct PortZoidListRow {
    char name[56];
    int owner, face;
    unsigned long long portrait_hash;
};
struct PortEntryHud {
    int mode, partner, has_partner, action, count, selected, first, total;
    int guide[6], online;
    struct PortZoidListRow rows[8];
    struct PortEntryCard team[2];
};
void port_entry_hud_publish(const struct PortEntryHud *entry);
const struct PortEntryHud *port_frame_entry_hud(void);

struct PortSettingZoids {
    int count, selected, first, total;
    int museum;
    struct PortZoidListRow rows[8];
};
void port_setting_zoids_publish(const struct PortSettingZoids *list);
const struct PortSettingZoids *port_frame_setting_zoids(void);

struct PortDetailComment {
    float x0, y0, x1, y1;
    int source_id;
    char text[400];
};
struct PortDetailParameter {
    float x, y, width;
    int row;
};
struct PortDetailHud {
    int kind, count, parameters_count;
    struct PortDetailComment comments[2];
    struct PortDetailParameter parameters[9];
};
void port_detail_hud_publish(int kind);
int port_detail_comment_publish(const struct PortDetailComment *comment);
int port_detail_parameter_publish(const struct PortDetailParameter *parameter);
const struct PortDetailHud *port_frame_detail_hud(void);
struct PortPictureDebug {
    int generic_count;
    unsigned ordered_text, picture_text;
    struct { char owner[48]; int groups, anchors[3]; } generic[12];
    int game2d, skipped, sources;
    char skipped_names[10][144];
    struct { char name[64]; int count; } source[12];
};
int port_debug_pictures(struct PortPicture *out, int cap, struct PortPictureDebug *debug);

struct PortBattleEntry {
    int online, ready[2], taken_row;
    int route, routes;
    int mode;            /* the game's menumode: 2 the panels and EXIT, 5 / 6 a pilots' list */
    int cursor;          /* with mode 2: 0 player, 1 partner, 2 EXIT */
    int has_partner;     /* 0: the partner reads NO ENTRY and has no numbers */
    char name[2][32];    /* player, partner */
    int stat[2][3];      /* COMBAT, ARMS, TURNING */
    int list_count;      /* rows shown by the list (up to 8) */
    int list_sel;        /* the cursor's row */
    char list[8][32];
    int guide[6]; /* menutitleguide[1..6] (the button guides), -1 none */
};
void port_ui_battle_entry(const struct PortBattleEntry *entry);

/* the MESSAGE yes/no dialog (ttl_main.cpp menu_sDispYesNoMenu), every frame it is up */
struct PortMessage {
    int kind;      /* the game's layout: 2 normally, 1 when only the first string is set */
    int buttons;   /* 1: the YES / NO buttons are shown */
    int yes;       /* 1: YES is selected (menudispyesnopoint), 0: NO */
    char text[512];/* may hold '\n' and leading spaces (the game's indent) */
};
void port_ui_message(const struct PortMessage *m);

/* the battle HUD's timer, the player's HP bar (sDisp1pA) and the weapon panel's text
   (s1pWeapon) in src/ui/s_disp.cpp, every frame of the battle */
struct PortHud {
    int timer;     /* seconds left (gameTime / 60), or -1 when the battle has no time limit (gameTime <= 0) */
    int warn;      /* 1 when gameTime <= 1800 (last 30 seconds) */
    int hp, hp_max;/* the player's zoid->health and zoid->max_health (max_health <= 0 means 100, like s1pZdHP) */
    int paused;    /* the game's `pause` variable != 0 */
    int weapon;          /* 1 when s1pWeapon showed the selected weapon this frame */
    int ammo;            /* bullets of the selected mount, 0..999 */
    int lock;            /* camera->target_marker_count, 0..99 */
    char weapon_name[32];/* Tea_partsdat[num].english_name, "" when none */
    int part_hp[6], part_hp_max[6]; /* CoDamage current/max, native order */
    int option_type, option_energy, option_energy_max, option_ready;
    int weapon_count, weapon_index;
    int vector;
};
void port_ui_hud(const struct PortHud *hud);
void port_ui_threat(int direction);

/* the end-of-battle message (sDispMessageMe in src/ui/s_disp.cpp), every frame the game draws
   it (the function's early returns skip the drawing, so the interface keeps the message up) */
struct PortResult {
    int pick;   /* 0 YOU WIN, 1 YOU LOSE, 2 DRAW GAME */
    int phase;  /* the function's bJa (1..5): 1-2 shown, 3+ closing */
};
void port_ui_result(const struct PortResult *r);

/* the battle PAUSE menu (sDispPause in src/ui/s_disp.cpp), every frame it is up */
enum { PORT_PAUSE_RESUME, PORT_PAUSE_EXIT_OR_RETRY, PORT_PAUSE_REPORT, PORT_PAUSE_COUNT };
static inline int port_pause_move(int selection, int up, int enhanced)
{
    const int rows = enhanced ? PORT_PAUSE_COUNT : 2;
    return (selection + (up ? rows-1 : 1)) % rows;
}
void port_pause_report(void);
struct PortPause {
    int sel;
    int online, ready, peer_ready;
};
/* NULL dismisses the overlay immediately on a shared resume. */
void port_ui_pause(const struct PortPause *p);

/* the FARM hub's menu buttons and names (ttl_main.cpp menu_sDispBattleFarm), every frame
   the menu is up (the game draws the zoid, the portraits and the frames; the interface
   draws the title plate, the guides, the buttons and the names) */
struct PortFarm {
    int online;
    int item[10];      /* menufarmanm[0..9]: 1 ENTRY, 2 SETTING, 3 SHOP, 4 MAP INFO, 5 SYSTEM,
                          6 BATTLE !, 7 CHANGE, 8 PLAYER, 9 PARTNER */
    int sl[3];         /* SAVE / LOAD / TITLE: menudispslwindow[i].anim, -1 when .active == 0 */
    unsigned system_tick;
    float system_from;
    int system_open;
    int system_action, native_room;
    char room_message[64];
    int has_partner;   /* menuZoidBattleModeSingleTeam == 1 */
    int mission;       /* campaign garage rather than Zoids Battle */
    char name[4][32];  /* player pilot, player zoid, partner pilot, partner zoid */
    int title;         /* menutitleguide[0]: 0 FARM, 1 ENTRY, 2 SETTING, 3 SHOP, 4 MAP INFO, 5 SYSTEM */
    unsigned plate_tick, title_tick;
    float plate_from;
    int previous_title;
    int title_on;      /* 1 while menutitleanm[0].mode != 0 (the title plate is up) */
    int guide[6];      /* menutitleguide[1..6] (the button guides), -1 none */
    int previous_guide[6];
    unsigned guide_tick[6];
    int slot_on;
    char socket_label[24];
    float slot[2];     /* projected mount point, in 4:3 design coordinates */
    char palette_label[48];
    unsigned char palette_rgb[8][3];
    int paint_shop_entry; /* SETTING accepts requests to open the paint workshop */
    /* each joint's origin on screen, dp in the 4:3 area (0..1440 x 0..1080), so the
       interface follows the game's slide animations (port_joint_screen, ttl_main.cpp):
       1..9 the items, 10..12 the SAVE / LOAD / TITLE tabs, 13 the title plate,
       0 and 14..15 unused */
    float pos[16][2];
    int pos_ok[16];    /* 0: no joint for the index, or it is behind the camera */
    int overlay;       /* 1 while the game's R parts list / Z detail windows cover the hub */
    int screen;        /* 0 FARM hub, 1 SETTING, 2 SHOP, 3 ZOIDS SAVE / LOAD, 4 MAP INFO, 5 mission hub, 6 ENTRY:
                          other screens only use the title plate and guides */
    float box[4][2];   /* name-box source joint origins, dp */
    int box_on[4];
    float help[2];     /* selected country thumbnail centre, dp */
    int help_on;
    float help_alpha;
    int entry_focus;
    struct PortOnlineFarmState online_state;
};
void port_ui_farm(const struct PortFarm *f);
enum { PORT_FARM_HEADER_ONLY = 7, PORT_FARM_HIDDEN = 8 };
enum { PORT_TITLE_ENTRY = 1, PORT_TITLE_SETUP = 11, PORT_TITLE_GALLERY };
enum { PORT_GUIDE_VARIANT = 10 };
void port_menu_header(int title);

enum { PAINT_SHOP_SELECT = 1, PAINT_SHOP_PRESET, PAINT_SHOP_COLORS, PAINT_SHOP_SAVE, PAINT_SHOP_CLOSE,
       PAINT_SHOP_LENS, PAINT_SHOP_PALETTE, PAINT_SHOP_MODE };
typedef struct PortPaintShopCommand {
    int action, selected;
    unsigned gear[30];
    char name[32];
    float rgb[8][3];
    float visor[4];
    int lens_on;
    float lens_rgb[3];
} PortPaintShopCommand;
typedef struct PortPaintShopView {
    int active, count, selected, ready;
    unsigned revision;
    char zoids[30][64];
    char presets[48][32];
    int preset_count;
    unsigned gear[30];
    char mounts[30][48];
    char palettes[26][32];
    int palette_count, palette_index, palette_mode;
    char message[128];
    float rgb[8][3];
    int has_visor;
    float visor[4];
} PortPaintShopView;
int port_ui_paint_shop_requested(void);
int port_ui_paint_shop_take(PortPaintShopCommand *command);
void port_ui_paint_shop_publish(const PortPaintShopView *view);

/* FARM > MAP INFO panel origins in 4:3 dp, following their animated joints. */
struct PortMapInfo {
    float o1[2], o3[2], o4[2];
    int on;
    float alpha;
    float panel_alpha[3];
    int has_preview, stage_preview;
    struct PortZoidListRow member;
    char description[884];
};
void port_ui_mapinfo(const struct PortMapInfo *m);

/* VS SETUP / VS ENTRY menu state. Published as a copied, bounded snapshot. */
enum PortVsMenuScreen { PORT_VS_MENU_NONE, PORT_VS_MENU_SETUP, PORT_VS_MENU_ENTRY };
enum { PORT_VS_MENU_GUIDES = 6, PORT_VS_MENU_ROWS = 4 };
struct PortVsMenuRow { int id; char name[32]; };
struct PortVsMenuList {
    int open, kind, cursor, first, total, row_count;
    struct PortVsMenuRow row[PORT_VS_MENU_ROWS];
};
struct PortVsMenuSide {
    int pilot_id, zoid_id, variant; /* variant distinguishes human P2 / CPU */
    char pilot_name[32], zoid_name[32];
    int stat[3], total_bp;
    int cursor, ready;
    struct PortVsMenuList list;
    int load_a, load_b;
};
struct PortVsMenu {
    int screen, header, guides[PORT_VS_MENU_GUIDES];
    struct PortVsMenuSide side[2];
    int button_visible[3], button_highlight[3]; /* ENTRY, STAGE, BATTLE */
    int stage_id;
    char stage_name[64], stage_description[192];
    int exit_visible, exit_highlight;
};
void port_ui_vs_menu(const struct PortVsMenu *menu);

/* Garage-specific layout bindings and synthesized buttons. */
#ifdef ZOIDS_PORT64
void port_text_begin(void);   /* start collecting this frame's texts (garage screens) */
void port_text_end(void);     /* publish what was collected (up to 160 texts) */
int port_text_collecting(void);
void port_text_occlude(void); /* discard earlier garage publications and hide garage UI this frame */

/* the garage screens' buttons (menu joints the interface draws): a screen hides its button
   joints and, every frame they are up, publishes each one's projected centre, material
   colour, alpha and style (port_buttons_hide / port_buttons_publish, ttl_main.cpp). Collected with
   the texts (same tick and document), shown as the .b divs of text.rml. */
struct PortButton {
    char label[24];  /* the text, cut at 23 chars */
    float x, y;      /* the button's centre, dp in the 4:3 area (bare labels: left-centre) */
    float w, h;      /* its size, dp */
    unsigned rgba;   /* 0xRRGGBBAA, AA = the material's diffuse.a * mat->alpha */
    int align;       /* 0 left, 1 centre, 2 right */
    float fs;        /* font size, dp */
    int style;       /* 0 button box, 1 bare label, 2 small tab */
};
void port_button_add(const struct PortButton *b);
void port_setting_append_paint(int rows, int selected);
int port_setting_take_pointer(int *confirm);

/* the ZOIDS SAVE / LOAD screen's data window (ttl_main.cpp menu_sDispSaveLoad), published
   every frame of the screen (fresh tick like the others; the interface shows it while it
   is fresh and on). The SLOT bar and the 4 slot frames are drawn by ImGui;
   the game keeps drawing its own texts and the country / stage
   icons. */
struct PortSaveSlot {
    float x, y;   /* the slot frame joint's projected origin, dp */
    int no;       /* data number, 1-based */
    int has_data; /* menu_SlotDataOn[no] == 1 */
    int selected; /* menuSLPos[0] == slot */
};
struct PortSaveLoad {
    int on;             /* the data window is up */
    int slot_letter;    /* 0 = SLOT A, 1 = SLOT B */
    float bar_x, bar_y; /* the SLOT bar joint's projected origin, dp */
    int bar_ok;         /* 0: the bar joint is not projectable */
    struct PortSaveSlot s[4];
    int n;              /* slots collected this frame (the rest stay hidden) */
    int battle_badges;  /* BATTLE and FARM captions come from the native slot art */
    int mission_slots;  /* native mission slot model captured as one layout */
};
void port_ui_saveload(const struct PortSaveLoad *s);
#endif

#ifdef __cplusplus
}
#endif

#endif
