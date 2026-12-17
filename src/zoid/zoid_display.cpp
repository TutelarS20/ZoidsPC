extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "zoid_internal.h"
#include "game_mode.h"
#include "ground_collision.h"
#ifdef ZOIDS_PORT64
#include "../../port/game/net_zoids_armament.h"
#include "../../port/src/net_zoids.h"
#include "../../port/src/net_internal.h"
#endif

#pragma force_active on
namespace { __declspec(section ".sdata2") extern const f32 lit_1885[1] = { 30.0f }; }
#pragma force_active off

extern void stSetFlag(HSD_JObj *joint, JointPose *pose, f32 alpha);
extern void sWeaponSetPer(ZoidState *zoid, f32 alpha);

void zdTrans1(ZoidState *zoid)
{
    stSetFlag(zoid->joint, zoid->pose, *(f32 *)((u8 *)zoid + ZS_1DC4));
    sWeaponSetPer(zoid, *(f32 *)((u8 *)zoid + ZS_1DC4));
    if (lit_2740[0] == *(f32 *)((u8 *)zoid + ZS_1DC4))
        *(s32 *)((u8 *)zoid + ZS_1DC0) &= ~1;
    else
        *(s32 *)((u8 *)zoid + ZS_1DC0) |= 1;
}
void ZoidTrans(ZoidState *zoid, f32 transformation)
{
    *(f32 *)((u8 *)zoid + ZS_1DC4) = transformation;
}

void zdSetMatStel(ZoidState *zoid)
{
    if (zoid != (ZoidState *)0 && zoid->joint != (HSD_JObj *)0) {
        ZoidCopyMatSet(zoid, steMobj);
    }
}

void zdSetMatStelOFF(ZoidState *zoid)
{
    if (zoid != (ZoidState *)0 && zoid->joint != (HSD_JObj *)0) {
        ZoidCopyMatRet(zoid);
    }
}
#pragma force_active on
__declspec(section ".sdata2") extern const f64 lit_2740[1] = { 1.0 };
#pragma force_active off
void zdStelON(ZoidState *zoid)
{
    s32 state;
    f32 t;

    if (zoid == (void *)0) {
        return;
    }
    if (zoid->joint == (void *)0) {
        return;
    }
    state = zoid->stel_state;
    if (state == ZOID_STEL_OFF) {
        ZoidTrans(zoid, 1.0f);
        zoid->stel_state = ZOID_STEL_FADING;
    } else if (state == ZOID_STEL_FADING) {
        t = *(f32 *)((u8 *)zoid + ZS_1DC4);
        t -= 0.04;
        if (t < 0.0f) {
            t = 0.0f;
            zoid->stel_state = ZOID_STEL_ON;
        }
        ZoidTrans(zoid, t);
    }
}

void zdStelOFF(ZoidState *zoid)
{
    s32 state;
    f32 t;

    if (zoid == (void *)0) {
        return;
    }
    if (zoid->joint == (void *)0) {
        return;
    }
    state = zoid->stel_state;
    if (state == ZOID_STEL_ON) {
        ZoidTrans(zoid, 0.0f);
        zoid->stel_state = ZOID_STEL_FADING;
    } else if (state == ZOID_STEL_FADING) {
        t = *(f32 *)((u8 *)zoid + ZS_1DC4);
        t += 0.02;
        if (t > lit_2740[0]) {
            t = 1.0f;
            zoid->stel_state = ZOID_STEL_OFF;
        }
        ZoidTrans(zoid, t);
    }
}
extern void HSD_JObjSetFlags(HSD_JObj *joint, u32 flags);

void zdCoSmallDisp(u8 *co)
{
    HSD_JObj *joint;

    if (co == (void *)0) {
        return;
    }
    joint = *(HSD_JObj **)co;
    if (joint == (void *)0) {
        return;
    }
    HSD_JObjClearFlags(joint, 0x10);
    HSD_JObjDisp(joint, 0, 7, 0);
    HSD_JObjSetFlags(joint, 0x10);
}
#define Zoid ((ZoidState *)Zoid)
extern void zdCoSmallDisp(u8 *co);

void ZoidSmallDisp(ZoidState *zoid)
{
    s32 i;

    if (zoid == (void *)0) {
        return;
    }
    if (zoid->joint == (void *)0) {
        return;
    }
    zdCoSmallDisp(zoid->head_coobj);
    zdCoSmallDisp(zoid->neck_coobj);
    zdCoSmallDisp(zoid->bust_coobj);
    zdCoSmallDisp(zoid->hip_coobj);
    for (i = 0; i < 8; i++) {
        zdCoSmallDisp(zoid->tail_coobjs[i]);
    }
    zdCoSmallDisp(zoid->l_arm1_coobj);
    zdCoSmallDisp(zoid->l_arm2_coobj);
    zdCoSmallDisp(zoid->r_arm1_coobj);
    zdCoSmallDisp(zoid->r_arm2_coobj);
    zdCoSmallDisp(zoid->l_leg1_coobj);
    zdCoSmallDisp(zoid->l_leg2_coobj);
    zdCoSmallDisp(zoid->r_leg1_coobj);
    zdCoSmallDisp(zoid->r_leg2_coobj);
    zdCoSmallDisp(zoid->l_foot_coobj);
    zdCoSmallDisp(zoid->r_foot_coobj);
}
#undef Zoid
#define Zoid ((ZoidState *)Zoid)
extern void zdStelON(ZoidState *zoid);
extern void zdStelOFF(ZoidState *zoid);
extern void zdTrans1(ZoidState *zoid);
extern void ZoidTrans(ZoidState *zoid, f32 alpha);

#ifdef ZOIDS_PORT64
// In online fights the fade is gameplay state. Advance once per host tick.
void zb_step_cloak(void)
{
    for (int i = 0; i < 16; ++i) {
        auto &z = Zoid[i];
        if (!z.joint) continue;
        if (z.option_active) zdStelON(&z);
        else zdStelOFF(&z);
    }
}

unsigned zb_ally_smoke(int slot)
{
    return *(const u16 *)((const u8 *)&Zoid[slot] + ZS_1D50);
}

void zb_present_ally_smoke(int slot, unsigned timer)
{
    *(u16 *)((u8 *)&Zoid[slot] + ZS_1D50) = timer;
}

unsigned zb_cloak_alpha(int slot)
{
    const float alpha = *(const f32 *)((const u8 *)&Zoid[slot] + ZS_1DC4);
    return alpha >= 1 ? 255 : alpha > 0 ? (u8)(alpha * 255 + .5f) : 0;
}

void zb_capture_equipment(ZbArmament *out)
{
    for (int i = 0; i < 16; ++i) {
        const auto &z = Zoid[i];
        if (!z.joint) continue;
        auto &u = out->units[i];
        u.energy = z.option_energy > 0 ? z.option_energy : 0;
        const int mount = z.weapon_mount >= 0 && z.weapon_mount < 20 ? z.weapon_mount + 1 : 0;
        u.mount_flags = mount | (!!z.option_use_state << 5) | (!!z.booster_on << 6) |
                        (!!z.super_attack_input << 7);
        u.enemy_smoke = z.enemy_smoke_timer;
        u.alpha = zb_cloak_alpha(i);
        u.cloak_target = (z.stel_state << 6) |
                         (z.target_pending && (unsigned)z.target_slot < 16 ? z.target_slot + 1 : 0);
    }
}

void zb_present_equipment(const ZbArmament *in)
{
    for (int i = 0; i < 16; ++i) {
        auto &z = Zoid[i];
        if (!z.joint) continue;
        const auto &u = in->units[i];
        z.option_energy = u.energy;
        z.weapon_mount = (u.mount_flags & 31) - 1;
        z.option_use_state = (u.mount_flags >> 5) & 1;
        z.booster_on = (u.mount_flags >> 6) & 1;
        z.super_attack_input = u.mount_flags >> 7;
        z.stel_state = u.cloak();
        z.enemy_smoke_timer = u.enemy_smoke;
        ZoidTrans(&z, u.alpha / 255.f);
    }
}
#endif

void ZoidTransMode(void)
{
    ZoidState *zoid;
    s32 i;

    for (i = 0; i < 16; i++) {
        zoid = &Zoid[i];
        if (zoid->joint != (void *)0) {
            s32 state;
            s32 previous;

            // Replicas apply the transmitted fade and only update materials here.
#ifdef ZOIDS_PORT64
            if (!net_zoids_arena_active() && !(net_story_role() && net_role()) &&
                zoids_lobby_state() != ZOIDS_STATE_RESULT)
#endif
            {
                if (zoid->option_active != 0) zdStelON(zoid);
                else zdStelOFF(zoid);
            }
            state = zoid->stel_state;
            previous = zoid->previous_stel_state;
            if (previous == state) {
                if (state == ZOID_STEL_FADING) {
                    zdTrans1(zoid);
                }
            } else {
                if (previous == ZOID_STEL_ON) {
                    zdSetMatStelOFF(zoid);
                }
                if (previous == ZOID_STEL_FADING) {
                    ZoidTrans(zoid, 1.0f);
                }
                ZoidCopyMatRet(zoid);
                if (state == ZOID_STEL_FADING) {
                    zdTrans1(zoid);
                }
                if (state == ZOID_STEL_ON) {
                    zdSetMatStel(zoid);
                }
                zoid->previous_stel_state = state;
            }
        }
    }
}
#undef Zoid
extern void PSMTXMultVec(f32 matrix[3][4], Vec3 *source, Vec3 *destination);
extern s32 sCamNN;
namespace { extern const f32 lit_1885[1]; extern const f32 lit_2857[1]; extern const f32 lit_2858[1]; }

#define Zoid ((ZoidState *)Zoid)

s32 zdClip(s32 flag, f32 matrix[3][4], ZoidState *zoid, Vec3 *out)
{
    f32 scale;
    f32 limit;
    f32 height;
    s32 i;

    height = *(f32 *)((u8 *)zoid->body_coobj + CO_OFF(0x10));
    scale = 0.0f;
    limit = lit_2857[0];
    if (height > lit_1885[0]) {
        scale = 1.0f;
        limit += height;
    }
    for (i = 0; i < 3; i++) {
        zoid->clip_point[i] = ((HSD_JObj *)zoid->camera_joint)->matrix[i][3];
    }
    PSMTXMultVec(matrix, (Vec3 *)zoid->clip_point, out);
    if (out->z >= height * scale + lit_2857[0]) {
        return 1;
    }
    f32 far = lit_2858[0];
#ifdef ZOIDS_PORT64
    far *= port_draw_distance_scale();
#endif
    if (flag == 0 && out->z < far) {
        return 1;
    }
    if (sCamNN == 1) {
        if (out->x + out->z >= limit) {
            return 1;
        }
        if (out->x - out->z <= -limit) {
            return 1;
        }
    }
    return 0;
}
#undef Zoid
extern void *HSD_CObjGetViewingMtxPtr(void *cobj);
extern void HSD_JObjDispAll(HSD_JObj *joint, void *a, s32 b, s32 c);
extern void angLimit(f32 *angle);
extern u32 dbgZoidColi;
extern s32 zdClip(s32 lod, f32 (*view)[4], ZoidState *zoid, Vec3 *point);
extern void ZoidSmallDisp(ZoidState *zoid);
#ifdef ZOIDS_PORT64

int port_net_paint_owner(int slot);
int port_paint_battle_owner(int pilot);

/* Use the battle's human pad slots (see ZoidAI and ZoidAI_vs3). ai_active
   alone is initially zero even for NPCs and can be cleared by debug tools. */
int port_paint_owner(int slot, const ZoidState *zoid)
{
    const int online = port_net_paint_owner(slot);
    if (online >= 0) return online;
    if (port_menu_scene_active()) return 2;
    if (GameMode.game_type == 9) return 2;
    int humans = sCamNN == 1 ? 1 : 2;
    if (PORT_IS_VS3 && (sCamNN == 4 || GameMode.game_type == 5)) humans = 4;
    if (PORT_IS_VS3 && GameMode.game_type == 1 && (slot == 0 || slot == 2) && !zoid->slot)
        return port_paint_battle_owner(slot == 2);
    if (slot >= humans || zoid->ai_active) return 2;
    return slot < 2 ? slot : -1; /* No rule names for pads 3 and 4. */
}
#define PORT_PAINT_OWNER(i, z) port_paint_owner((i), (z))
#define PORT_PAINT_BEGIN(i, z) port_paint_set_instance_ex((i), (z)->name, PORT_PAINT_OWNER((i), (z)), (z)->max_health > 0 ? (float)(z)->health/(z)->max_health : 1.f)
#define PORT_PAINT_END() port_paint_clear_instance()
#else

#define PORT_PAINT_BEGIN(i, z)
#define PORT_PAINT_END()
#endif

#define Zoid ((ZoidState *)Zoid)


void ZoidAllDisp3(void)
{
    PORT_ZOID_KIND_BEGIN();
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ZoidAllDisp3_vs3(); PORT_ZOID_KIND_END(); return; }
#endif
    s32 i;
    f32 (*view)[4];
    Vec3 point;
    s32 lod;
    ZoidState *zoid;
    ZoidControlData *control;
    s32 flag;
    s32 stealth;

    view = (f32 (*)[4])HSD_CObjGetViewingMtxPtr(camTmp->cobj);
    for (i = 0; i < 16; i++) {
        stealth = 0;
        if ((zoid = &Zoid[i])->joint != (void *)0) {
            lod = camTmp->lod_flag;
            control = (ZoidControlData *)zoid->anim_data;
            if (zoid->stel_state == 2) {
                stealth = 1;
            }
            if (stealth == 0) {
                continue;
            }
            if (zdClip(lod, view, &Zoid[i], &point) != 0) {
                continue;
            }
            angLimit(&Zoid[i].heading);
            zdSetXYZ(zoid);
            flag = camTmp->zoid_distance[i] < (f32)control->detail_distance;
            if (flag) {
                flag = !dbgZoidColi;
            }
            if (lod != 0) {
                flag = 1;
            }
            PORT_PAINT_BEGIN(i, zoid);
            if (flag) {
                ZoidCoObjOFF(zoid);
                HSD_JObjDispAll(Zoid[i].joint, 0, 7, 0);
            } else {
                ZoidSmallDisp(&Zoid[i]);
            }
            PORT_PAINT_END();
            zoid = zoid;
            stealth = stealth;
        }
    }
    PORT_ZOID_KIND_END();
}
#undef Zoid
extern void zdDispCursor(void);

#define Zoid ((ZoidState *)Zoid)


void ZoidAllDisp(void)
{
    PORT_ZOID_KIND_BEGIN();
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ZoidAllDisp_vs3(); PORT_ZOID_KIND_END(); return; }
#endif
    s32 i;
    f32 (*view)[4];
    Vec3 point;
    s32 lod;
    ZoidState *zoid;
    ZoidControlData *control;
    s32 flag;

    view = (f32 (*)[4])HSD_CObjGetViewingMtxPtr(camTmp->cobj);
    for (i = 0; i < 16; i++) {
        zoid = &Zoid[i];
        if (Zoid[i].joint != (void *)0) {
            lod = camTmp->lod_flag;
            control = (ZoidControlData *)zoid->anim_data;
            if (zoid->stel_state != 0) {
                continue;
            }
            if (zdClip(lod, view, &Zoid[i], &point) != 0) {
                continue;
            }
            angLimit(&Zoid[i].heading);
            flag = camTmp->zoid_distance[i] < (f32)control->detail_distance;
            if (flag) {
                flag = !dbgZoidColi;
            }
            if (lod != 0) {
                flag = 1;
            }
            PORT_PAINT_BEGIN(i, zoid);
            if (flag) {
                ZoidCoObjOFF(zoid);
                HSD_JObjDispAll(Zoid[i].joint, 0, 7, 0);
            } else {
                ZoidSmallDisp(&Zoid[i]);
            }
            PORT_PAINT_END();
        }
    }
    zdDispCursor();
    PORT_ZOID_KIND_END();
}
#undef Zoid
#define Zoid ((ZoidState *)Zoid)


void ZoidAllDispXLU(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ZoidAllDispXLU_vs3(); return; }
#endif
    s32 i;
    f32 (*view)[4];
    Vec3 point;
    s32 lod;
    ZoidState *zoid;
    ZoidControlData *control;
    s32 flag;

    view = (f32 (*)[4])HSD_CObjGetViewingMtxPtr(camTmp->cobj);
    for (i = 0; i < 16; i++) {
        if ((zoid = &Zoid[i])->joint != (void *)0) {
            lod = camTmp->lod_flag;
            control = (ZoidControlData *)zoid->anim_data;
            if (zoid->stel_state != 1) {
                continue;
            }
            if (zdClip(lod, view, &Zoid[i], &point) != 0) {
                continue;
            }
            flag = camTmp->zoid_distance[i] < (f32)control->detail_distance;
            if (flag) {
                flag = !dbgZoidColi;
            }
            if (lod != 0) {
                flag = 1;
            }
            PORT_PAINT_BEGIN(i, zoid);
            if (flag) {
                ZoidCoObjOFF(zoid);
                HSD_JObjDispAll(Zoid[i].joint, 0, 7, 0);
            } else {
                ZoidSmallDisp(zoid);
            }
            PORT_PAINT_END();
        }
    }
}
#undef Zoid

void ZoidAllDBG(void)
{
}

#pragma force_active on
namespace { __declspec(section ".sdata2") extern const f32 lit_2857[1] = { 20.0f }; }
namespace { __declspec(section ".sdata2") extern const f32 lit_2858[1] = { -600.0f }; }
#pragma force_active off

void zDispCursorPrologue(void)
{
    csrFile = LoadArc2("debug/mtp_grid.dat");
}
#undef lit_6045
#define lit_6045 "debug/mtp_grid.dat"

void zDispCursorEpilogue(void)
{
    PurgeArc2(csrFile);
    csrFile = 0;
}
extern void SetAnimArc2(ModelArchive *archive, s32 model, s32 animation);

#pragma push
#pragma dont_inline off
void zdDispCursorSet(ZoidState *zoid, s32 slot, s32 unused)
{
    f32 matrix[3][4];
    f32 (*source)[4];
    s32 i;
    s32 j;
    WeaponSlot *weapon;

    if (csrFile != (void *)0 && zoid != (void *)0 && zoid->joint != (void *)0) {
        csrDispON = 0;
        if (slot >= 0) {
            weapon = &zoid->weapon_slots[slot];
            if (weapon->joint != (void *)0) {
                csrDispON = 1;
                source = weapon->joint->matrix;
                slot = 0;
                if (csrNum != slot) {
                    SetAnimArc2(csrFile, 0, slot);
                    csrNum = slot;
                }
                jobjAnim(csrFile->models[0]);
                for (i = 0; i < 3; i++) {
                    for (j = 0; j < 4; j++) {
                        matrix[i][j] = source[i][j];
                        csrFile->models[0]->matrix[i][j] = source[i][j];
                    }
                }
                sGlobal2Local(csrFile->models[0]);
                HSD_JObjSetTranslateX(csrFile->models[0], matrix[0][3]);
                HSD_JObjSetTranslateY(csrFile->models[0], matrix[1][3]);
                HSD_JObjSetTranslateZ(csrFile->models[0], matrix[2][3]);
                sMakeMatrix(csrFile->models[0]);
            }
        }
    }
    unused = unused;
}
#pragma pop

void zdDispCursor(void)
{
    if (csrFile != (ModelArchive *)0 && csrDispON != 0)
        jobjDispAll(csrFile->models[0]);
}
#define Zoid ((ZoidState *)Zoid)

u8 *skipPicData(u8 *data)
{
    s32 alpha;
    u8 chained;
    s32 run;
    s32 i;
    s32 x;
    u16 width;
    u32 magic;
    u16 height;
    s32 y;

    magic = *(u32 *)data;
    data += 4;
    if (magic != 0x5380F634) {
        return 0;
    }
    width = *(u16 *)(data + 88);
    height = *(u16 *)(data + 90);
    data += 100;
    alpha = 0;
    do {
        chained = data[0];
        alpha |= data[3];
        data += 4;
    } while (chained != 0);
    for (y = 0; y < height; y++) {
        for (x = 0; x < width; x += run) {
            run = *data++;
            if (run == 128) {
                run = *(u16 *)data;
                data += 5;
            } else if (run > 127) {
                run -= 127;
                data += 3;
            } else {
                run++;
                for (i = 0; i < run; i++) {
                    data += 3;
                }
            }
        }
        if (alpha & 0x10) {
            for (x = 0; x < width; x += run) {
                run = *data++;
                if (run == 128) {
                    run = *(u16 *)data;
                    data += 3;
                } else if (run > 127) {
                    run -= 127;
                    data += 1;
                } else {
                    run++;
                    for (i = 0; i < run; i++) {
                        data += 1;
                    }
                }
            }
        }
    }
    return data;
}
#undef Zoid
typedef struct PicHeader {
    u8 reserved_00[0x10];
    s32 format;
    u8 reserved_14[4];
    s32 width;
    s32 height;
    u8 reserved_20[0x2C];
    u16 colors;
} PicHeader;
extern s32 calc_doltexture_size(u32 format, s32 width, s32 height);
extern void putErr(char *s);
extern void DCFlushRange(void *memory, u32 size);
extern void GXInvalidateTexAll(void);

#define Zoid ((ZoidState *)Zoid)

s32 zdSetTex(u8 *data, u8 *texture, u32 size)
{
    PicHeader *pic;
    PicHeader *hdr;
    s32 colors;
    u8 *image;
    u32 tsize;

    pic = (PicHeader *)skipPicData(data);
    hdr = pic;
    if (hdr->format != 10) {
        colors = 256;
    } else {
        colors = hdr->colors;
        if (colors > 1024) {
            putErr("tex-size  large      >1024");
            return 0;
        }
    }
    image = (u8 *)pic + 744 + (colors - 256) * 2;
    tsize = calc_doltexture_size(hdr->format, hdr->width, hdr->height);
    tsize = tsize;
    if (tsize != size) {
        putErr("tex size \201\202 file-tex-size");
        OSReport("tex size=%d(%d,%d,[%d])    != tsize=%d \n", tsize, hdr->width, hdr->height, hdr->format, size);
        if (hdr->format != 14) {
            putErr("tex size \201\202 file-tex-size    file-tex not CMPR");
            OSReport("file -tex   not CMPR\n");
        }
        return 0;
    }
    OSReport("headsize=%d    size = %d \n", 744, tsize);
    MemCpy(image, texture, tsize);
    DCFlushRange(image, tsize);
    DCFlushRange(texture, tsize);
    GXInvalidateTexAll();
    return 1;
}
#undef Zoid
#undef lit_6148
#define lit_6148 "tex-size  large      >1024"
#undef lit_6149
#define lit_6149 "tex size \x81\x82 file-tex-size"
#undef lit_6150
#define lit_6150 "tex size=%d(%d,%d,[%d])    != tsize=%d \n"
#undef lit_6151
#define lit_6151 "tex size \x81\x82 file-tex-size    file-tex not CMPR"
#undef lit_6152
#define lit_6152 "file -tex   not CMPR\n"
#undef lit_6153
#define lit_6153 "headsize=%d    size = %d \n"
namespace { extern const char lit_6185[6]; extern const char lit_6187[5]; }
typedef struct ColorImageDesc {
    u8 *image;
    u16 width;
    u16 height;
    s32 format;
} ColorImageDesc;
typedef struct ColorTObj {
    u8 reserved_00[P64SZ(0x58, 0x68)];
    ColorImageDesc *imagedesc;
} ColorTObj;
extern s32 SetTex2(void *data, void *dest, s32 size);
extern void putErr(char *s);
extern void *sReadFileU(char *name, s32 usb);
extern s32 calc_doltexture_size(u32 format, s32 width, s32 height);
extern ColorTObj *searchTObj(void *obj);
extern s32 zdSetTex(u8 *data, u8 *texture, u32 size);

s32 ZoidColor(ZoidState *zoid, s32 color, s32 mode)
{
    char path[256];
    ColorImageDesc *desc;
    u8 *image;
    ColorTObj *tobj;
    u8 *data;
    HSD_JObj *joint;
    u32 tsize;

    if (color < 0)
        return 0;
    if (zoid == (void *)0)
        return 0;
    if (zoid->joint == (void *)0)
        return 0;
    if (zoid->field_1E9A == color)
        return 1;
    joint = *(HSD_JObj **)zoid->body_coobj;
    if (joint == (void *)0) {
        putErr("zoidColor : Zoid.coBody not found.");
        return 0;
    }
    tobj = searchTObj(joint);
    if (tobj == (void *)0) {
        putErr("zoidColor : tobj not found.");
        return 0;
    }
    desc = tobj->imagedesc;
    if (desc == (void *)0) {
        putErr("zoidColor : imagedesc(tobj) not found.");
        return 0;
    }
    data = data;
    data = data;
    tsize = calc_doltexture_size(desc->format, desc->width, desc->height);
    image = desc->image;
    sprintf(path, "zoid/all_tex/%s_%c.tpl", zoid, color + 'A');
    if ((data = (u8 *)sReadFileU(path, mode))) {
        if (SetTex2(data, image, tsize) != 0) {
            zoid->field_1E9A = color;
            free(data);
            OSReport(lit_6185);
            return 1;
        }
    } else {
        sprintf(path, "zoid/all_tex/%s_%c.pic", zoid, color + 'A');
        if ((data = (u8 *)sReadFileU(path, mode)) && zdSetTex(data, image, tsize) != 0) {
            zoid->field_1E9A = color;
            free(data);
            OSReport(lit_6187);
            return 1;
        }
    }
    if (data == (void *)0) {
        putErr("zoidColor : file not found.");
        return 0;
    }
    OSReport("text set. error   zd-tex (%d,%d,[%d])\n", desc->width, desc->height, desc->format);
    if (desc->format != 14) {
        putErr("zoidColor : set Tex  error    zoid-tex not CMPR");
        OSReport("zoid -tex   not CMPR\n");
    }
    free(data);
    return 0;
}

#undef lit_6181
#define lit_6181 "zoidColor : Zoid.coBody not found."
#undef lit_6182
#define lit_6182 "zoidColor : tobj not found."
#undef lit_6183
#define lit_6183 "zoidColor : imagedesc(tobj) not found."
#undef lit_6184
#define lit_6184 "zoid/all_tex/%s_%c.tpl"
#undef lit_6186
#define lit_6186 "zoid/all_tex/%s_%c.pic"
#undef lit_6188
#define lit_6188 "zoidColor : file not found."
#undef lit_6189
#define lit_6189 "text set. error   zd-tex (%d,%d,[%d])\n"
#undef lit_6190
#define lit_6190 "zoidColor : set Tex  error    zoid-tex not CMPR"
#undef lit_6191
#define lit_6191 "zoid -tex   not CMPR\n"
#include "gx_tev.h"
extern GXColor SkyAmbient;
extern void jobjAmbient(HSD_JObj *joint, GXColor color);

void zdAmbientSetSky(ZoidState *zoid)
{
    if (zoid != (void *)0 && zoid->joint != (void *)0) {
        GXColor ambient = SkyAmbient;
#ifdef ZOIDS_PORT64
        float gain = port_game_zoid_ambient_gain();
        ambient.r = (u8)(ambient.r * gain < 255.0f ? ambient.r * gain + 0.5f : 255.0f);
        ambient.g = (u8)(ambient.g * gain < 255.0f ? ambient.g * gain + 0.5f : 255.0f);
        ambient.b = (u8)(ambient.b * gain < 255.0f ? ambient.b * gain + 0.5f : 255.0f);
#endif
        jobjAmbient(zoid->joint, ambient);
        OSReport("set ambient[%s] ", zoid->name);
    }
}
#undef lit_6208
#define lit_6208 "set ambient[%s] "
#pragma force_active on
static const u32 lit_6474[252] = {
    0x43BB8000, 0xC3BB8000, 0x00000000, 0x43BB8000, 0x433B0000, 0x00000000, 0x433B0000, 0xC33B0000, 
    0x00000000, 0x00000000, 0x433B0000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x433B0000, 0xC3BB8000, 0x00000000, 0x433B0000, 
    0xC46A4000, 0x00000000, 0x00000000, 0xC3BB8000, 0x00000000, 0x00000000, 0xC46A4000, 0x00000000, 
    0x433B0000, 0x43BB8000, 0x00000000, 0x440C8000, 0x440C8000, 0x00000000, 0x433B0000, 0x440C8000, 
    0x00000000, 0x440C8000, 0x443B8000, 0x00000000, 0x43BB8000, 0xC3BB8000, 0x00000000, 0x43BB8000, 
    0x433B0000, 0x00000000, 0x433B0000, 0xC33B0000, 0x00000000, 0x00000000, 0x433B0000, 0x00000000, 
    0xC3BB8000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0xC3BB8000, 0x433B0000, 
    0x00000000, 0x00000000, 0x433B0000, 0x00000000, 0xC3BB8000, 0x00000000, 0x00000000, 0x00000000, 
    0x00000000, 0x00000000, 0xC3BB8000, 0x433B0000, 0x00000000, 0x00000000, 0x433B0000, 0x00000000, 
    0xC33B0000, 0xC33B0000, 0x00000000, 0x433B0000, 0x433B0000, 0x00000000, 0x433B0000, 0xC33B0000, 
    0x00000000, 0xC33B0000, 0x433B0000, 0x00000000, 0xC33B0000, 0xC33B0000, 0x00000000, 0x433B0000, 
    0x433B0000, 0x00000000, 0x433B0000, 0xC33B0000, 0x00000000, 0xC33B0000, 0x433B0000, 0x00000000, 
    0xC3BB8000, 0x00000000, 0x00000000, 0xC3BB8000, 0x43BB8000, 0x00000000, 0xC33B0000, 0x00000000, 
    0x00000000, 0xC33B0000, 0x43BB8000, 0x00000000, 0xC3BB8000, 0x00000000, 0x00000000, 0xC3BB8000, 
    0x43BB8000, 0x00000000, 0xC33B0000, 0x00000000, 0x00000000, 0xC33B0000, 0x43BB8000, 0x00000000, 
    0xC33B0000, 0xC33B0000, 0x00000000, 0x433B0000, 0x433B0000, 0x00000000, 0x433B0000, 0xC33B0000, 
    0x00000000, 0xC33B0000, 0x433B0000, 0x00000000, 0xC33B0000, 0xC33B0000, 0x00000000, 0x433B0000, 
    0x433B0000, 0x00000000, 0x433B0000, 0xC33B0000, 0x00000000, 0xC33B0000, 0x433B0000, 0x00000000, 
    0xC4048000, 0x43FA0000, 0x00000000, 0x443B8000, 0xC4020000, 0x00000000, 0x43340000, 0xC3EB0000, 
    0x00000000, 0x41200000, 0xC3E60000, 0x00000000, 0xC4048000, 0x43FA0000, 0x00000000, 0x443B8000, 
    0xC4020000, 0x00000000, 0x43340000, 0xC3EB0000, 0x00000000, 0x41200000, 0xC3E60000, 0x00000000, 
    0xC4048000, 0x444A8000, 0x00000000, 0x44610000, 0xC4020000, 0x00000000, 0x43340000, 0xC3EB0000, 
    0x00000000, 0x41200000, 0xC3E60000, 0x00000000, 0xC33B0000, 0xC33B0000, 0x00000000, 0x433B0000, 
    0x433B0000, 0x00000000, 0x433B0000, 0xC33B0000, 0x00000000, 0xC33B0000, 0x433B0000, 0x00000000, 
    0xC33B0000, 0xC33B0000, 0x00000000, 0x433B0000, 0x433B0000, 0x00000000, 0x433B0000, 0xC33B0000, 
    0x00000000, 0xC33B0000, 0x433B0000, 0x00000000, 0xC33B0000, 0xC33B0000, 0x00000000, 0x433B0000, 
    0x433B0000, 0x00000000, 0x433B0000, 0xC33B0000, 0x00000000, 0xC33B0000, 0x433B0000, 0x00000000, 
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 
};
#pragma force_active off
extern void zdAmbientSetSky(ZoidState *zoid);

#define Zoid ((ZoidState *)Zoid)
void ZoidAmbientSetSkyAll(void)
{
    s32 i;
    for (i = 0; i < 16; i++) {
        zdAmbientSetSky(&Zoid[i]);
    }
}
#undef Zoid

#pragma force_active on
namespace { __declspec(section ".sdata2") extern const char lit_6185[6] = "tex2\n"; }
namespace { __declspec(section ".sdata2") extern const char lit_6187[5] = "tex\n"; }
#pragma force_active off

}
