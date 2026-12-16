extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "zoid_internal.h"
#ifdef ZOIDS_PORT64
#include "../../port/src/mod/mod_api.h"
#endif
#undef lit_485
#define lit_485 "jobj.h"
#undef lit_486
#define lit_486 "jobj"

#define Zoid ((ZoidState *)Zoid)
extern "C" s32 port_menu_scene_active(void);
extern void *searchMObj(HSD_JObj *jobj);
void ZoidPrologue(void)
{
    s32 i;

    for (i = 0; i < 16; i++) {
        ZeroMemory(&Zoid[i], sizeof(ZoidState));
        Zoid[i].index = i;
    }
    steMobj = 0;
    if (steFile == (void *)0) {
        steFile = LoadArc2("zoid/stels_mat.dat");
        if (steFile != 0) {
            steMobj = searchMObj(steFile->models[0]);
        }
    }
    sdTest = LoadArc2("debug/c_.dat");
}
#undef Zoid
#undef lit_387
#define lit_387 "zoid/stels_mat.dat"
#undef lit_388
#define lit_388 "debug/c_.dat"
#define Zoid ((ZoidState *)Zoid)
extern void sWeaponUnMountAll(ZoidState *zoid);
extern void ZoidCopyMatReset(ZoidState *zoid);
extern void stStJobjUnref(JointPose *pose);
extern void jobjUnrefAll(HSD_JObj *joint);
extern void sArchivePurge(struct HSD_Archive *archive);
void ZoidPurge(ZoidState *zoid)
{
    s32 i;

#ifdef ZOIDS_PORT64
    port_gx_dl_cache_clear(); /* Zoid heap allocations may be reused. */
#endif
    if (zoid == (void *)0)
        return;
    if (zoid->name[0] == 0)
        return;
    OSReport("zoid purge! [%s] \n", zoid);
    zoid->field_1E9A = 0;
    sWeaponUnMountAll(zoid);
    ZoidCopyMatReset(zoid);
    if (zoid->pose != 0) {
        stStJobjUnref(zoid->pose);
        zoid->pose = 0;
    }
    if (zoid->field_0038 != 0) {
        PurgeArc2((ModelArchive *)zoid->field_0038);
        zoid->field_0038 = 0;
    }
    if (zoid->joint != 0) {
        jobjUnrefAll(zoid->joint);
        zoid->joint = 0;
    }
    if (zoid->ai != 0) {
        free(zoid->ai);
        zoid->ai = 0;
    }
    if (zoid->anim_data != 0) {
        free(zoid->anim_data);
        zoid->anim_data = 0;
    }
    if (zoid->slider_info != 0) {
        free(zoid->slider_info);
        zoid->slider_info = 0;
    }
    if (zoid->field_2090 != 0) {
        free(zoid->field_2090);
        zoid->field_2090 = 0;
    }
    if (zoid->archive != 0) {
        sArchivePurge(zoid->archive);
        zoid->archive = 0;
    }
    if (zoid->field_0028 != 0)
        free(zoid->field_0028);
    zoid->field_0028 = 0;
    if (zoid->field_003C != 0)
        free(zoid->field_003C);
    zoid->field_003C = 0;
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3 && zoid_vs3(zoid)) ZeroMemory(zoid_vs3(zoid), sizeof(ZoidVs3Ext));
#endif
    ZeroMemory(zoid, sizeof(ZoidState));
    for (i = 0; i < 16; i++) {
        if (zoid == &Zoid[i]) {
            zoid->index = i;
        }
    }
}
#undef Zoid
#undef lit_424
#define lit_424 "zoid purge! [%s] \n"
#pragma force_active on
static const char lit_464[32] = "joint error [%s] \n ============";
extern const char lit_586[12] = "zoid/%s.dat";
#pragma force_active off
#define Zoid ((ZoidState *)Zoid)
void ZoidPurgeAll(void)
{
    s32 i;
#ifdef ZOIDS_PORT64
    port_gx_dl_cache_clear(); /* All zoid display-list allocations are released. */
#endif
    for (i = 0; i < 16; i++) {
        ZoidPurge(&Zoid[i]);
    }
}
#undef Zoid
extern void sWeaponPurge(s32 weapon);
void ZoidWeaponPurge(ZoidState *zoid)
{
    s32 i;
    s32 weapon;
    for (i = 0; i < 30; i++) {
        weapon = zoid->weapon_slots[i].weapon;
        if (weapon != -1)
            sWeaponPurge(weapon);
    }
}

void searchJointFoot(ZoidState *zoid, FootJoint *foot, const char *part)
{
    foot->joint = searchJoint(zoid, part);
    if (foot->joint != (void *)0) {
        zoid->foot_count++;
        foot->offset = foot->joint->translation.y;
    }
}
#pragma force_active on
static const char lit_463[6] = "%s_%s";
#pragma force_active off

extern f64 __frsqrte(f64);

#pragma push
#pragma dont_inline off

static inline f32 sjGetScaleX(HSD_JObj *jobj)
{
    jobj ? (void)0 : __assert("jobj.h", 899, "jobj");
    return jobj->scale.x;
}

static inline f32 sjGetScaleY(HSD_JObj *jobj)
{
    jobj ? (void)0 : __assert("jobj.h", 911, "jobj");
    return jobj->scale.y;
}

static inline f32 sjGetScaleZ(HSD_JObj *jobj)
{
    jobj ? (void)0 : __assert("jobj.h", 923, "jobj");
    return jobj->scale.z;
}

void searchJointCoObj(ZoidState *zoid, void *coobj, const char *part, HSD_JObj *base_joint)
{
#define object ((CoObj3 *)coobj)
    HSD_JObj *joint;
    f32 y;
    f32 z;
    f32 x;
    f32 minimum;
    f32 maximum;

    object->health = 0;
    object->maximum_health = 0;
    joint = searchJoint(zoid, part);
    object->joint = joint;
    if (joint != (void *)0) {
        object->maximum_health = 100;
#ifdef ZOIDS_PORT64
        if (PORT_IS_VS3) {
            const PortVsVariant *v = port_vs_variant(zoid->type);
            if (v && v->part_health) object->maximum_health = v->part_health;
        }
#endif
        object->health = object->maximum_health;
        x = sjGetScaleX(joint);
        y = sjGetScaleY(joint);
        z = sjGetScaleZ(joint);
        minimum = x;
        maximum = x;
        if (maximum < y)
            maximum = y;
        if (maximum < z)
            maximum = z;
        if (minimum > y)
            minimum = y;
        if (minimum > z)
            minimum = z;
        object->minimum_scale = minimum;
        object->maximum_scale = maximum;
        object->radius = sjSqrtf(x * x + y * y + z * z) / 2.0f;
        object->base_joint = base_joint;
    }
}
#undef object
#pragma pop

void ZoidInitParam(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ZoidInitParam_vs3(zoid); return; }
#endif
    s32 type;

    if (zoid == 0) {
        return;
    }
    if (zoid->joint == 0) {
        return;
    }
    type = zoid->type;
    zoid->health = Tea_zoiddat[type].health;
    *(s32 *)((u8 *)zoid + ZS_0148) = zoid->health;
    zoid->max_health = zoid->health;
    zoid->field_1E54 = 0x384;
    zdCalcCoDmg(zoid);
    zoid->requested_action = 0;
    zoid->action = 0;
    zoid->jump_phase = 0;
    zoid->death_pending = 0;
    zoid->death_started = 0;
    zoid->field_1E5C = 0;
    zoid->field_1E74 = 0;
}
typedef struct Param {
    s32 f00;
    s32 f04;
    s32 f08;
    s32 f0C;
    s32 arr10[8];
    s32 f30[2];
    s32 f38;
    s32 f3C;
    s32 f40;
    s32 f44;
    s32 f48;
    s32 f4C;
    s32 f50;
    u8 pad_54[0x98 - 0x54];
    s32 f98;
    s32 f9C;
    s32 fA0;
    s32 fA4;
    s32 fA8;
    s32 fAC;
    s32 fB0;
    s32 fB4;
    s32 fB8;
    s32 fBC;
    s32 fC0;
    s32 fC4;
    s32 fC8;
    s32 fCC;
    s32 fD0;
    u8 pad_D4[0xE8 - 0xD4];
    f32 fE8;
    f32 fEC;
    f32 fF0;
    s32 fF4;
    u8 pad_F8[0xFC - 0xF8];
    s32 fFC;
    u8 pad_100[0x190 - 0x100];
    s32 f190;
} Param;


#define p ((Param *)control)
void paramInit(void *control)
{
    s32 i;

    p->f00 = 1;
    p->f04 = 1;
    p->f08 = 2;
    p->f0C = 2;
    for (i = 0; i < 8; i++) {
        p->arr10[i] = 1;
    }
    p->f38 = 1;
    p->f40 = 1;
    p->f48 = 1;
    p->f50 = 1;
    p->f98 = 0;
    p->fA0 = 10;
    p->fA4 = 15;
    p->fE8 = 0.0f;
    p->fF0 = 25.0f;
    p->fEC = 7.0f;
    p->f9C = 0x78;
    p->fA8 = 9;
    p->fAC = 0x28;
    p->fB0 = 10;
    p->fB4 = 0x1F;
    p->fB8 = 0x12;
    p->fBC = 0x47;
    p->fC0 = 12;
    p->fC4 = 0x190;
    p->fF4 = 4;
    p->fC8 = 0x28;
    p->fCC = 0x14;
    p->fFC = 3;
    p->fD0 = 0x28;
    p->f190 = 4;
}
#undef p
#pragma dont_inline off
f32 HSD_JObjGetTranslationY(HSD_JObj *jobj)
{
    jobj ? (void)0 : __assert(lit_485, 1021, lit_486);
    return jobj->translation.y;
}

f32 HSD_JObjGetTranslationZ(HSD_JObj *jobj)
{
    jobj ? (void)0 : __assert(lit_485, 1033, lit_486);
    return jobj->translation.z;
}



s32 ZoidInit_(ZoidState *zoid, s32 type, s32 usb)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return ZoidInit__vs3(zoid, type, usb);
#endif
    char path[120];
    u8 *ai;
    void *data;
    HSD_JObj *look;
    ZoidControlData *control;
    ModelAnimationTable *scene;
    HSD_Archive *archive;
    s32 j;
    s32 i;
    CameraMountInfo *entry;
    u8 *buf2;
    u8 *cam;
    u8 *slider;

    if (usbForce != 0) {
        usb = 1;
    }
    HSD_JObj *look2;
    ZoidPurge(zoid);
    zoid->field_1E9A = 0;
    ZS32(ZS_1D94) = 0;
    data = 0;
    if (sZoidHG != 0) {
        sprintf(path, "zoid/HG/%s.dat", Tea_zoiddat[type].model_name);
        if (fexistU(path, usb) == 0) {
            sZoidHG = 0;
        }
    }
    if (sZoidHG == 0) {
        sprintf(path, lit_586, Tea_zoiddat[type].model_name);
    }
    OSReport("%s\n", path);
    if (fexistU(path, usb) == 0) {
        return 0;
    }
    if (usb != 0) {
        archive = TEA_USBFileArchiveLoad(path, &data);
    } else {
        archive = sLoad(path, &data);
    }
    zoid->archive = archive;
    zoid->type = type;
    if (archive == (void *)0) {
        return 0;
    }
    HSD_ArchiveLoadDepends(archive, 0, 0, 0);
    HSD_ArchiveResolveReference(archive, 0);
    zoid->field_003C = (void *)data;
    scene = (ModelAnimationTable *)HSD_ArchiveGetPublicAddress(archive, "scene_data");
    zoid->animations = scene;
    if (scene == (void *)0) {
        ZoidPurge(zoid);
        return 0;
    }
    strcpy(zoid->name, Tea_zoiddat[type].model_name);
    Str2Lows(zoid->name);
    sprintf(path, "zoid/%s_b.dat", Tea_zoiddat[type].model_name);
    if (usb != 0) {
        zoid->field_0038 = LoadArc2USB(path);
    } else {
        zoid->field_0038 = LoadArc2(path);
    }
    if (zoid->field_0038 == 0) {
        ZoidPurge(zoid);
        return 0;
    }
    if (scene->models != 0) {
        zoid->joint = HSD_JObjLoadJoint(scene->models[0]->joint);
        HSD_JObjAddAnimAll(zoid->joint,
                           scene->models[0]->joint_animations != 0 ? scene->models[0]->joint_animations[0] : (void *)0,
                           scene->models[0]->material_animations != 0 ? scene->models[0]->material_animations[0] : (void *)0,
                           scene->models[0]->shape_animations != 0 ? scene->models[0]->shape_animations[0] : (void *)0);
    }
    jobjAnim(zoid->joint);
    sMakeMatrix(zoid->joint);
    zoid->pose = makeJobj();
    stCopyObj(zoid->joint, zoid->pose);
    stCopyMatMobj(zoid->joint, zoid->pose);
    ZoidCopyAnim(zoid);
    char *names[28] = {
        "mtp_0_joint", "mtp_1_joint", "mtp_2_joint", "mtp_3_joint", "mtp_4_joint", "mtp_5_joint", "mtp_6_joint",
        "mtp_7_joint", "mtp_8_joint", "mtp_9_joint", "BUST1_joint", "HIP1_joint", "L_ARM1_joint", "R_ARM1_joint",
        "L_ARM2_joint", "R_ARM2_joint", "L_HAND_joint", "R_HAND_joint", "NECK1_joint", "HEAD1_joint", "L_LEG1_joint",
        "L_LEG2_joint", "R_LEG1_joint", "R_LEG2_joint", "L_FOOT_joint", "R_FOOT_joint", "TEAL1_joint", 0
    };
    for (i = 0; i < 30; i++) {
        zoid->weapon_slots[i].joint = 0;
    }
    for (i = 0; names[i] != 0; i++) {
        zoid->weapon_slots[i].joint = searchJoint(zoid, names[i]);
    }
    ZJ(P64SZ(0x1B44, 0x1DB8)) = searchJoint(zoid, "scope_joint");
    zoid->f_base_joint = searchJoint(zoid, "f_base_joint");
    zoid->b_base_joint = searchJoint(zoid, "b_base_joint");
    if (zoid->f_base_joint == 0) {
        zoid->f_base_joint = searchJoint(zoid, "base_joint");
    }
    if (zoid->b_base_joint == 0) {
        zoid->b_base_joint = searchJoint(zoid, "base_joint");
    }
    zoid->foot_count = 0;
    searchJointFoot(zoid, &zoid->feet[0], "R_glove_joint");
    searchJointFoot(zoid, &zoid->feet[1], "L_glove_joint");
    searchJointFoot(zoid, &zoid->feet[2], "R_shoe_joint");
    searchJointFoot(zoid, &zoid->feet[3], "L_shoe_joint");
    zoid->field_1ACC = searchJoint(zoid, "senter_joint");
    if (zoid->field_1ACC != 0) {
        zoid->senter_translation_y = HSD_JObjGetTranslationY(zoid->field_1ACC);
        zoid->senter_translation_z = HSD_JObjGetTranslationZ(zoid->field_1ACC);
    }
    ZJ(P64SZ(0x1260, 0x13D0)) = searchJoint(zoid, "berut1_joint");
    ZJ(P64SZ(0x1264, 0x13D8)) = searchJoint(zoid, "cap_joint");
    ZJ(P64SZ(0x1268, 0x13E0)) = searchJoint(zoid, "collar_joint");
    ZJ(P64SZ(0x126C, 0x13E8)) = searchJoint(zoid, "jacket_joint");
    ZJ(P64SZ(0x1270, 0x13F0)) = searchJoint(zoid, "berut1_joint");
    zoid->tail_base_joints[0] = searchJoint(zoid, "fly_joint");
    for (i = 1; i < 8; i++) {
        zoid->tail_base_joints[i] = zoid->tail_base_joints[0];
    }
    ZJ(P64SZ(0x80, 0xA8)) = searchJoint(zoid, "to_fly_joint");
    ZJ(P64SZ(0x9C, 0xC8)) = searchJoint(zoid, "to_to_fly_joint");
    ZJ(P64SZ(0xB8, 0xE8)) = searchJoint(zoid, "to_to_to_fly_joint");
    ZJ(P64SZ(0xD4, 0x108)) = searchJoint(zoid, "to_to_to_to_fly_joint");
    ZJ(P64SZ(0xF0, 0x128)) = searchJoint(zoid, "to_to_to_to_to_fly_joint");
    ZJ(P64SZ(0x10C, 0x148)) = searchJoint(zoid, "to_to_to_to_to_to_fly_joint");
    ZJ(P64SZ(0x128, 0x168)) = searchJoint(zoid, "to_to_to_to_to_to_to_fly_joint");
    ZJ(P64SZ(0x144, 0x188)) = zoid->tail_base_joints[0];
    zoid->buckle_joint = searchJoint(zoid, "buckle_joint");
    ZJ(P64SZ(0x1A34, 0x1C80)) = searchJoint(zoid, "berut1_joint");
    ZJ(P64SZ(0x1A38, 0x1C88)) = searchJoint(zoid, "jacket_joint");
    ZJ(P64SZ(0x1A3C, 0x1C90)) = searchJoint(zoid, "collar_joint");
    ZJ(P64SZ(0x1A40, 0x1C98)) = searchJoint(zoid, "NAVEL_joint");
    searchJointCoObj(zoid, zoid->body_coobj, "c_BODY_joint", ZJ(P64SZ(0x1260, 0x13D0)));
    searchJointCoObj(zoid, zoid->head_coobj, "c_head_joint", ZJ(P64SZ(0x1264, 0x13D8)));
    searchJointCoObj(zoid, zoid->neck_coobj, "c_neck_joint", ZJ(P64SZ(0x1268, 0x13E0)));
    searchJointCoObj(zoid, zoid->bust_coobj, "c_bust_joint", ZJ(P64SZ(0x126C, 0x13E8)));
    searchJointCoObj(zoid, zoid->hip_coobj, "c_hip_joint", ZJ(P64SZ(0x1270, 0x13F0)));
    searchJointCoObj(zoid, zoid->tail_coobjs[0], "c_tail_joint", zoid->tail_base_joints[0]);
    char tail[200];
    for (i = 1; i < 8; i++) {
        sprintf(tail, "c_tail%d_joint", i);
        searchJointCoObj(zoid, zoid->tail_coobjs[i], tail, zoid->tail_base_joints[i]);
    }
    searchJointCoObj(zoid, zoid->l_arm1_coobj, "c_l_arm1_joint", zoid->feet[1].joint);
    searchJointCoObj(zoid, zoid->l_arm2_coobj, "c_l_arm2_joint", zoid->feet[1].joint);
    searchJointCoObj(zoid, zoid->r_arm1_coobj, "c_r_arm1_joint", zoid->feet[0].joint);
    searchJointCoObj(zoid, zoid->r_arm2_coobj, "c_r_arm2_joint", zoid->feet[0].joint);
    searchJointCoObj(zoid, zoid->l_leg1_coobj, "c_l_leg1_joint", zoid->feet[3].joint);
    searchJointCoObj(zoid, zoid->l_leg2_coobj, "c_l_leg2_joint", zoid->feet[3].joint);
    searchJointCoObj(zoid, zoid->r_leg1_coobj, "c_r_leg1_joint", zoid->feet[2].joint);
    searchJointCoObj(zoid, zoid->r_leg2_coobj, "c_r_leg2_joint", zoid->feet[2].joint);
    searchJointCoObj(zoid, zoid->l_foot_coobj, "c_l_foot_joint", zoid->feet[3].joint);
    searchJointCoObj(zoid, zoid->r_foot_coobj, "c_r_foot_joint", zoid->feet[2].joint);
    zdCalcCoDmg(zoid);
    static char *tbl[6] = { "L_spip_joint", "R_spip_joint", "L_spik_joint", "R_spik_joint", "up_WP_joint", "att_E_joint" };
    for (i = 0; i < 6; i++) {
        zoid->spik_joints[i] = searchJoint(zoid, tbl[i]);
        OSReport("joint spik [%s] is %s \n", tbl[i], zoid->spik_joints[i] != 0 ? "on " : "off");
    }
    char attack[200];
    for (i = 0; i < 10; i++) {
        sprintf(attack, "a_%1d_joint", i);
        zoid->attack_objects[i].joint = searchJoint(zoid, attack);
        HiddenParts(zoid->attack_objects[i].joint, 1);
    }
    OSReport("atack... read ! ok \n");
    if (zoid->joint != 0) {
        zoid->aobj = (HSD_AObj *)getAnimAobj(zoid->joint->child);
    }
    *(f32 *)((u8 *)zoid + ZS_1B40) = 1.0f + zoid->senter_translation_y;
    ZS32(ZS_1D90) = 2;
    zoid->field_1EF8 = Tea_zoiddat[type].radar_range;
    ZoidInitParam(zoid);

    s32 length;
    sprintf(path, "zoid/idp/zoid_%03d.prm", type);
#ifdef ZOIDS_PORT64
    s32 control_size = PORT_IS_VS3 ? 0x750 : 0x710;
    buf2 = (u8 *)malloc2(control_size);
#else
    buf2 = (u8 *)malloc2(0x710);
#endif
    control = (ZoidControlData *)buf2;
    zoid->anim_data = control;
    if (control != 0) {
#ifdef ZOIDS_PORT64
        ZeroMemory(buf2, control_size);
#else
        ZeroMemory(buf2, 0x710);
#endif
        paramInit(control);
        buf2 = sReadFileLenU(path, usb, &length);
        if (buf2 == 0) {
            sprintf(path, "zoid/%s.prm", Tea_zoiddat[type].model_name);
            buf2 = sReadFileLenU(path, usb, &length);
        }
        if (buf2 != 0) {
            MemCpy(buf2, (u8 *)control, length);
            free(buf2);
        }
        if (CS32(control, 0x190) == 0) {
            CS32(control, 0x190) = 4;
        }
        if (CS32(control, 0xD0) == 0) {
            CS32(control, 0xD0) = 40;
        }
        if (CS32(control, 0xD4) == 0) {
            CS32(control, 0xD4) = 150;
        }
        if (CS32(control, 0xD8) == 0) {
            CS32(control, 0xD8) = 150;
        }
        if (CS32(control, 0xE4) == 0) {
            CS32(control, 0xE4) = 15;
        }
        if (CS32(control, 0x308) == 0) {
            CS32(control, 0x308) = 250;
        }
#ifdef ZOIDS_PORT64
        if (PORT_IS_VS3)
            ZoidInitControlDefaults_vs3(control);
        if (PORT_IS_VS3) { *zoid_vs3(zoid) = {}; zoid_vs3(zoid)->ground_object_1eb8 = -1; }
#endif
        for (i = 4; i < 10; i++) {
            control->field_0140[i] = 0;
        }
    }
    zoid->weapon_mount = -1;
    zoid->selected_weapon_mount = 1;
    ai = (u8 *)malloc2(0xA0);
    if (ai != 0) {
        ZeroMemory(ai, 0xA0);
        zoid->ai = (ZoidAIState *)ai;
    }
    u8 *data2;
    s32 length2;
    sprintf(path, "zoid/mdp/%s.cam", Tea_zoiddat[type].model_name);
    zoid->field_2090 = malloc2(0x164);
    if (zoid->field_2090 != 0) {
        cam = (u8 *)zoid->field_2090;
        ZeroMemory(cam, 0x164);
        if (CS32(cam, 0x158) == 0) {
            CS32(cam, 0x158) = 60;
        }
        if (CS32(cam, 0x15C) == 0) {
            CS32(cam, 0x15C) = 90;
        }
        if (CS32(cam, 0x160) == 0) {
            CS32(cam, 0x160) = 120;
        }
        data2 = sReadFileLenU(path, usb, &length2);
        if (data2 != 0) {
            MemCpy(data2, (u8 *)zoid->field_2090, length2);
            free(data2);
        }
    }
    if (zoid->field_2090 != 0) {
        for (i = 0; i < 20; i++) {
            s32 angles[20] = { 180, 172, 171, 204, 180, 205, 153, 180, 180, 158, 214, 153, 221, 157, 221, 148, 220, 230, 140, 180 };
            s32 distances[20] = { 32, 17, 14, 27, 34, 20, 15, 23, 1, 14, 32, 36, 21, 41, 68, 41, 91, 22, 25, 6 };
            s32 heights[20] = { 39, 28, 27, 30, 41, 35, 30, 43, 35, 24, 38, 40, 46, 50, 65, 63, 85, 30, 30, 40 };
            entry = (CameraMountInfo *)((sptr)zoid->field_2090 + i * 16);
            if (entry->height == 0 || zoid->weapon_slots[entry->joint_slot].joint == 0) {
                entry->angle = angles[i];
                entry->height = heights[i];
                entry->distance = distances[i];
                if (*(void **)((u8 *)zoid + ZS_1948) != 0) {
                    entry->joint_slot = 19;
                } else {
                    for (j = 0; j < 27; j++) {
                        if (zoid->weapon_slots[j].joint != 0) {
                            entry->joint_slot = j;
                            break;
                        }
                    }
                }
            }
            if (entry->angle == 0) {
                entry->angle = 180;
            }
            if (entry->height == 0) {
                entry->height = 30;
            }
            if (entry->distance == 0) {
                entry->distance = 10;
            }
        }
        if (CS32(zoid->field_2090, 0x154) == 0) {
            CS32(zoid->field_2090, 0x154) = 90;
        }
    }
    for (i = 0; i < 20; i++) {
        zoid->slider_positions[i] = 0;
    }
    s32 length3;
    sprintf(path, "zoid/mdp/%s.p_a", Tea_zoiddat[type].model_name);
#ifdef ZOIDS_PORT64
    s32 slider_size = PORT_IS_VS3 ? 0x752 : 0x732;
    slider = (u8 *)malloc2(slider_size);
#else
    slider = (u8 *)malloc2(0x732);
#endif
    zoid->slider_info = (u16 *)slider;
    if (slider != 0) {
#ifdef ZOIDS_PORT64
        ZeroMemory(slider, slider_size);
#else
        ZeroMemory(slider, 0x732);
#endif
        for (i = 0; i < 200; i++) {
            *(u16 *)((u8 *)zoid->slider_info + 0x142 + i * 2) = i;
            *((u8 *)zoid->slider_info + 0x2D2 + i) = 0;
            *((u8 *)zoid->slider_info + 0x39A + i) = 0;
            if (zdsMotTBL[i] & 0x20) {
                *((u8 *)zoid->slider_info + 0x2D2 + i) |= 8;
            }
            if (zdsMotTBL[i] & 0x10) {
                *((u8 *)zoid->slider_info + 0x2D2 + i) |= 4;
            }
            if (zdsMotTBL[i] & 0x40) {
                *((u8 *)zoid->slider_info + 0x2D2 + i) |= 2;
            }
            if (zdsMotTBL[i] & 0x4) {
                *((u8 *)zoid->slider_info + 0x2D2 + i) |= 1;
            }
            if (zdsMotTBL[i] & 0x8) {
                *((u8 *)zoid->slider_info + 0x2D2 + i) |= 0xF0;
            }
            if (zdsMotTBL[i] & 0x1) {
                *((u8 *)zoid->slider_info + 0x39A + i) |= 2;
            }
            if (zdsMotTBL[i] & 0x2) {
                *((u8 *)zoid->slider_info + 0x39A + i) |= 1;
            }
        }
        if (*(u16 *)((u8 *)zoid->slider_info + 0x702) == 0) {
            *(u16 *)((u8 *)zoid->slider_info + 0x702) = 18;
        }
        if (*(u16 *)((u8 *)zoid->slider_info + 0x706) == 0) {
            *(u16 *)((u8 *)zoid->slider_info + 0x706) = 18;
        }
        if (*(u16 *)((u8 *)zoid->slider_info + 0x704) == 0) {
            *(u16 *)((u8 *)zoid->slider_info + 0x704) = 30;
        }
        if (*(u16 *)((u8 *)zoid->slider_info + 0x708) == 0) {
            *(u16 *)((u8 *)zoid->slider_info + 0x708) = 30;
        }
    }
    if (zoid->slider_info != 0) {
        slider = sReadFileLenU(path, usb, &length3);
        if (slider != 0) {
            MemCpy(slider, (u8 *)zoid->slider_info, length3);
            free(slider);
        }
    }
    if (CS32(zoid->anim_data, 0xF4) != 2) {
        ZS32(ZS_1B34) = zoid->foot_count;
    } else {
        ZS32(ZS_1B34) = 2;
    }
    for (i = 0; i < 30; i++) {
        zoid->weapon_slots[i].weapon = -1;
    }
    for (i = 0; i < 20; i++) {
        zoid->weapon_mounts[i].active = 0;
        for (j = 0; j < 4; j++) {
            zoid->weapon_mounts[i].entries[j].slot = -1;
            zoid->weapon_mounts[i].entries[j].active = 0;
        }
        zoid->mount_extra[i].slot = -1;
        zoid->mount_extra[i].active = 0;
    }
    for (i = 0; i < 3; i++) {
        zoid->additional_parts[i] = -1;
    }
    HSD_JObj *buckle;
    buckle = zoid->buckle_joint;
    sMakeMatrix(zoid->joint);
    if (buckle != 0) {
        *(f32 *)((u8 *)zoid + ZS_1B50) = buckle->matrix[1][3] - zoid->joint->matrix[1][3];
    }
    look = 0;
    if (look == 0) look = *(HSD_JObj **)zoid->bust_coobj;
    if (look == 0) look = *(HSD_JObj **)zoid->hip_coobj;
    if (look == 0) look = *(HSD_JObj **)zoid->neck_coobj;
    if (look == 0) look = *(HSD_JObj **)zoid->head_coobj;
    if (look == 0) look = ZJ(P64SZ(0x1A34, 0x1C80));
    if (look == 0) look = ZJ(P64SZ(0x1A38, 0x1C88));
    if (look == 0) look = ZJ(P64SZ(0x1A3C, 0x1C90));
    if (look == 0) look = ZJ(P64SZ(0x1A30, 0x1C78));
    if (look == 0) look = ZJ(P64SZ(0x1A38, 0x1C88));
    if (look == 0) OSReport("jobjLook error \n");
    if (look == 0) look = zoid->joint;
    ZJ(P64SZ(0x19C4, 0x1BE0)) = look;
    ZoidControlData *ctrl2;
    ctrl2 = (ZoidControlData *)zoid->anim_data;
    switch (CS32(ctrl2, 0xFC)) {
    case 0:
        look2 = ZJ(P64SZ(0x1A40, 0x1C98));
        break;
    case 1:
        look2 = 0;
        break;
    case 2:
        look2 = ZJ(P64SZ(0x1A3C, 0x1C90));
        break;
    case 3:
        look2 = ZJ(P64SZ(0x1A38, 0x1C88));
        break;
    case 4:
        look2 = ZJ(P64SZ(0x1A34, 0x1C80));
        break;
    case 5:
        look2 = ZJ(P64SZ(0x1A30, 0x1C78));
        break;
    default:
        look2 = 0;
        break;
    }
    ZJ(P64SZ(0x19E8, 0x1C08)) = look2;
    ZS32(ZS_1CC4) = -1;
    ZS32(ZS_1CC8) = 0;
    OSReport("===================zoid OK============\n");
    return 1;
}
#pragma dont_inline on
#undef lit_657
#define lit_657 "mtp_0_joint"
#undef lit_658
#define lit_658 "mtp_1_joint"
#undef lit_659
#define lit_659 "mtp_2_joint"
#undef lit_660
#define lit_660 "mtp_3_joint"
#undef lit_661
#define lit_661 "mtp_4_joint"
#undef lit_662
#define lit_662 "mtp_5_joint"
#undef lit_663
#define lit_663 "mtp_6_joint"
#undef lit_664
#define lit_664 "mtp_7_joint"
#undef lit_665
#define lit_665 "mtp_8_joint"
#undef lit_666
#define lit_666 "mtp_9_joint"
#undef lit_667
#define lit_667 "BUST1_joint"
#undef lit_668
#define lit_668 "HIP1_joint"
#undef lit_669
#define lit_669 "L_ARM1_joint"
#undef lit_670
#define lit_670 "R_ARM1_joint"
#undef lit_671
#define lit_671 "L_ARM2_joint"
#undef lit_672
#define lit_672 "R_ARM2_joint"
#undef lit_673
#define lit_673 "L_HAND_joint"
#undef lit_674
#define lit_674 "R_HAND_joint"
#undef lit_675
#define lit_675 "NECK1_joint"
#undef lit_676
#define lit_676 "HEAD1_joint"
#undef lit_677
#define lit_677 "L_LEG1_joint"
#undef lit_678
#define lit_678 "L_LEG2_joint"
#undef lit_679
#define lit_679 "R_LEG1_joint"
#undef lit_680
#define lit_680 "R_LEG2_joint"
#undef lit_681
#define lit_681 "L_FOOT_joint"
#undef lit_682
#define lit_682 "R_FOOT_joint"
#undef lit_683
#define lit_683 "TEAL1_joint"
#undef lit_716
#define lit_716 "L_spip_joint"
#undef lit_717
#define lit_717 "R_spip_joint"
#undef lit_718
#define lit_718 "L_spik_joint"
#undef lit_719
#define lit_719 "R_spik_joint"
#undef lit_720
#define lit_720 "up_WP_joint"
#undef lit_721
#define lit_721 "att_E_joint"
#undef lit_892
#define lit_892 "zoid/HG/%s.dat"
#undef lit_893
#define lit_893 "%s\n"
#undef lit_894
#define lit_894 "scene_data"
#undef lit_895
#define lit_895 "zoid/%s_b.dat"
#undef lit_896
#define lit_896 "scope_joint"
#undef lit_897
#define lit_897 "f_base_joint"
#undef lit_898
#define lit_898 "b_base_joint"
#undef lit_899
#define lit_899 "base_joint"
#undef lit_900
#define lit_900 "R_glove_joint"
#undef lit_901
#define lit_901 "L_glove_joint"
#undef lit_902
#define lit_902 "R_shoe_joint"
#undef lit_903
#define lit_903 "L_shoe_joint"
#undef lit_904
#define lit_904 "senter_joint"
#undef lit_905
#define lit_905 "berut1_joint"
#undef lit_906
#define lit_906 "cap_joint"
#undef lit_907
#define lit_907 "collar_joint"
#undef lit_908
#define lit_908 "jacket_joint"
#undef lit_909
#define lit_909 "fly_joint"
#undef lit_910
#define lit_910 "to_fly_joint"
#undef lit_911
#define lit_911 "to_to_fly_joint"
#undef lit_912
#define lit_912 "to_to_to_fly_joint"
#undef lit_913
#define lit_913 "to_to_to_to_fly_joint"
#undef lit_914
#define lit_914 "to_to_to_to_to_fly_joint"
#undef lit_915
#define lit_915 "to_to_to_to_to_to_fly_joint"
#undef lit_916
#define lit_916 "to_to_to_to_to_to_to_fly_joint"
#undef lit_917
#define lit_917 "buckle_joint"
#undef lit_918
#define lit_918 "NAVEL_joint"
#undef lit_919
#define lit_919 "c_BODY_joint"
#undef lit_920
#define lit_920 "c_head_joint"
#undef lit_921
#define lit_921 "c_neck_joint"
#undef lit_922
#define lit_922 "c_bust_joint"
#undef lit_923
#define lit_923 "c_hip_joint"
#undef lit_924
#define lit_924 "c_tail_joint"
#undef lit_925
#define lit_925 "c_tail%d_joint"
#undef lit_926
#define lit_926 "c_l_arm1_joint"
#undef lit_927
#define lit_927 "c_l_arm2_joint"
#undef lit_928
#define lit_928 "c_r_arm1_joint"
#undef lit_929
#define lit_929 "c_r_arm2_joint"
#undef lit_930
#define lit_930 "c_l_leg1_joint"
#undef lit_931
#define lit_931 "c_l_leg2_joint"
#undef lit_932
#define lit_932 "c_r_leg1_joint"
#undef lit_933
#define lit_933 "c_r_leg2_joint"
#undef lit_934
#define lit_934 "c_l_foot_joint"
#undef lit_935
#define lit_935 "c_r_foot_joint"
#undef lit_936
#define lit_936 "joint spik [%s] is %s \n"
#undef lit_937
#define lit_937 "on "
#undef lit_938
#define lit_938 "off"
#undef lit_939
#define lit_939 "a_%1d_joint"
#undef lit_940
#define lit_940 "atack... read ! ok \n"
#undef lit_942
#define lit_942 "zoid/idp/zoid_%03d.prm"
#undef lit_943
#define lit_943 "zoid/%s.prm"
#undef lit_944
#define lit_944 "zoid/mdp/%s.cam"
#undef lit_945
#define lit_945 "zoid/mdp/%s.p_a"
#undef lit_946
#define lit_946 "jobjLook error \n"
#undef lit_947
#define lit_947 "===================zoid OK============\n"

s32 ZoidInit(ZoidState *zoid, s32 type)
{
    return ZoidInit_(zoid, type, 0);
}

s32 ZoidInitC(ZoidState *zoid, s32 type, s32 color)
{
    s32 ok = ZoidInit_(zoid, type, 0);
    if (ok == 0) {
        return 0;
    }
    ZoidSetAnim(zoid, 103);
    jobjAnim(zoid->joint);
    OSReport("zd color =%d \n", color);
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3 && !color)
        if (const PortVsVariant *v = port_vs_variant(type)) color = v->default_color;
#endif
    return ZoidColor(zoid, color, 0);
}
#undef lit_954
#define lit_954 "zd color =%d \n"
#define Zoid ((ZoidState *)Zoid)


}
