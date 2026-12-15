extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "types.h"
#include "game_save.h"
#include "../ai/ai_trace.h"
#ifdef ZOIDS_PORT64
#include "../../port/src/port_game.h"
#include "../../port/include/port_host.h"
void port_paint_set_instance_ex(int id, const char *model, int owner, float hp_ratio);
void port_paint_clear_instance(void);
#include "zoid_vs3.h"
#if defined(ENABLE_DEBUG_MENU) || defined(PORT_GAME_API)
#include "../../port/include/port_debug_menu_bridge.h"
#endif
#endif
#define ZoidState ZoidStateV3
#define ZoidStateSizeCheck ZoidStateSizeCheckV3
#define FootJoint FootJointV3
#define FootJointSizeCheck FootJointSizeCheckV3
#define Zoid ZoidV3
#define CoObj CoObjV3
#define CoObjSizeCheck CoObjSizeCheckV3
#include "zoid3.h"
/* port64: the coobj views in this file keep the GameCube offsets with joint and base_joint
   widened: a field at 32-bit offset X (X >= 8) sits at X + 8 */
#define CO_OFF(x) P64SZ((x), (x) + 8)
#undef ZoidState
#undef ZoidStateSizeCheck
#undef FootJoint
#undef FootJointSizeCheck
#undef Zoid
#undef CoObj
#undef CoObjSizeCheck
typedef struct CoObj {
    HSD_JObj *joint, *base_joint;
    f32 minimum_scale, maximum_scale;
    s32 object_contact;
    u8 pad_14[4];
    s32 ground_contact;
    u8 reserved_1C[8];
    u16 ground_polygon_index;
    u8 reserved_26[0xE];
    f32 inverse[3][4];
    u32 field_64;
    s32 health, maximum_health;
    f32 position[3];
    f32 base_position[3];
    f32 movement[3];
    f32 ground_y;
    f32 field_9C;
} CoObj;
#include "aobj.h"
#include "archive.h"
#include "class.h"
typedef f32 Mtx[3][4];
typedef struct HSD_Shadow HSD_Shadow;
#include "game_zoid_data.h"

typedef struct FootJoint {
    HSD_JObj *joint;
    f32 offset;
    f32 ground;
    f32 height;
    f32 depth;
    f32 field_14;
    f32 field_18;
    f32 rot_z;
    f32 rot_x;
    u32 flags;
    s32 no_contact_frames;
    f32 field_2C;
    u16 ground_polygon_index;
    u8 reserved_32[2];
} FootJoint;

typedef char FootJointSizeCheck[sizeof(FootJoint) == 0x38 ? 1 : -1];

typedef struct ZoidState {
    char name[0x20];
    s32 type;
    s32 person;
    void *field_0028;
    void *camera;
    struct HSD_Archive *archive;
    ModelAnimationTable *animations;
    void *field_0038;
    void *field_003C;
    HSD_JObj *joint;
    JointPose *pose;
    struct HSD_AObj *aobj;
    u8 pad_004C[0x38];
    HSD_JObj *field_0080;
    u8 pad_0084[0x18];
    HSD_JObj *field_009C;
    u8 pad_00A0[0x18];
    HSD_JObj *field_00B8;
    u8 pad_00BC[0x18];
    HSD_JObj *field_00D4;
    u8 pad_00D8[0x18];
    HSD_JObj *field_00F0;
    u8 pad_00F4[0x18];
    HSD_JObj *field_010C;
    u8 pad_0110[0x18];
    HSD_JObj *field_0128;
    u8 pad_012C[0x18];
    HSD_JObj *field_0144;
    u8 pad_0148[4];
    s32 health;
    s32 max_health;
    s16 option_type;
    s8 option_use_state;
    s8 option_use_previous;
    s16 option_energy_max;
    s16 option_energy;
    s16 option_start_cost;
    s16 option_hold_cost;
    s16 option_recharge;
    s16 booster_on;
    s16 additional_parts[3];
    u8 pad_016A[2];
    CoDamage damages[6];
    u8 zp_gap_01B4[0x4];
    ZoidAttackObject attack_objects[0xA];
    u8 body_coobj[0xA8];
    u8 head_coobj[0xA8];
    u8 neck_coobj[0xA8];
    u8 bust_coobj[0xA8];
    u8 hip_coobj[0xA8];
    u8 tail_coobjs[8][0xA8];
    u8 l_arm1_coobj[0xA8];
    u8 l_arm2_coobj[0xA8];
    u8 r_arm1_coobj[0xA8];
    u8 r_arm2_coobj[0xA8];
    u8 l_leg1_coobj[0xA8];
    u8 l_leg2_coobj[0xA8];
    u8 r_leg1_coobj[0xA8];
    u8 r_leg2_coobj[0xA8];
    u8 l_foot_coobj[0x9C];
    u8 r_foot_coobj[0x9C];
    HSD_JObj *body_base_joint;
    HSD_JObj *head_base_joint;
    HSD_JObj *neck_base_joint;
    HSD_JObj *bust_base_joint;
    HSD_JObj *hip_base_joint;
    HSD_JObj *tail_base_joints[8];
    s32 super_attack_enabled;
    s32 super_attack_cooldown;
    s32 super_attack_input;
    s32 face_lock;
    s32 mount_has_weapon[0x14];
    s32 field_1360;
    s32 field_1364;
    s32 weapon_mount;
    s32 weapon_mount_count;
    s32 selected_weapon_mount;
    s32 field_1374;
    WeaponMount weapon_mounts[0x14];
    WeaponMountEntry mount_extra[0x14];
    WeaponSlot weapon_slots[0x1E];
    HSD_JObj *camera_joint;
    f32 clip_point[3];
    f32 field_1A40[3];
    s32 ground_turn;
    f32 field_1A78;
    HSD_JObj *field_1A7C;
    f32 field_1A80[3];
    s32 field_1A98;
    f32 field_1A9C[3];
    f32 field_1AA8;
    HSD_JObj *spik_joints[6];
    HSD_JObj *f_base_joint;
    HSD_JObj *b_base_joint;
    HSD_JObj *field_1ACC;
    HSD_JObj *buckle_joint;
    HSD_JObj *field_1AD4;
    HSD_JObj *field_1AD8;
    HSD_JObj *field_1ADC;
    HSD_JObj *field_1AE0;
    f32 senter_translation_y;
    f32 senter_translation_z;
    u8 pad_1A4C[4];
    u8 zp_gap_1A50[0x4];
    FootJoint feet[4];
    f32 ground_normal_sum[3];
    s32 ground_normal_count;
    s32 foot_count;
    s32 field_1B34;
    s32 death_pending;
    s32 field_1BE4;
    f32 field_1BE8;
    u8 zp_gap_1B44[0x4];
    HSD_JObj *field_1BEC;
    f32 ground_height;
    f32 field_19FC;
    f32 field_1BF8;
    s32 field_1BFC;
    s32 foot_contacts;
    s32 grounded;
    s32 grounded_frames;
    f32 max_ground_depth;
    f32 position[3];
    f32 field_1C24[3];
    f32 height_offset;
    s32 field_1C34;
    f32 height_offset_speed;
    f32 child_translation_y;
    s32 field_1C40;
    s32 movement_flags;
    s32 field_1C48;
    u8 pad_1B9C[4];
    f32 step_heading;
    u8 pad_1BA4[0x1C];
    f32 heading;
    f32 high_angle;
    f32 field_1C84;
    u8 pad_1BCC[4];
    f32 field_1C8C;
    f32 field_1C90[3];
    u8 pad_1BE0[4];
    f32 steer;
    u8 pad_1BE8[4];
    f32 face_yaw;
    f32 face_pitch;
    f32 ground_rx;
    f32 ground_rz;
    f32 f_base_rx;
    f32 f_base_rz;
    u8 pad_1C04[0x1C];
    f32 launch_velocity[3];
    u8 us_pad_1C2C[0xC];
    f32 knockback[3];
    f32 field_1D20[3];
    f32 field_1D2C;
    f32 displacement[3];
    u8 pad_1C54[0x58];
    s32 field_1DA0;
    s32 requested_action;
    s32 action;
    s32 field_1DAC;
    s32 field_1DB0;
    s32 action_phase;
    s32 gene_frames;
    u8 pad_1CC8[4];
    s32 jump_phase;
    s32 jump_attack_phase;
    f32 velocity[3];
    s32 field_1DD4;
    s32 current_animation;
    u8 pad_1CE8[8];
    s32 attack_index;
    s32 field_1DF8;
    f32 child_matrix[3][4];
    f32 heading_delta;
    s32 anim1_frames;
    f32 animation_end_frame;
    s32 animation_stopped;
    s32 animation_looped;
    f32 anim_current_frame;
    s32 animation_frame;
    u8 pad_1D44[2];
    u16 enemy_smoke_timer;
    s32 field_1E50;
    s32 field_1E54;
    s32 health_bar_timer;
    s32 field_1E5C;
    s32 field_1E60;
    s32 field_1E64;
    s32 field_1E68;
    s32 death_started;
    s32 lock_frames;
    s32 field_1E74;
    s32 field_1E78;
    s32 field_1E7C;
    s32 rumble_timer;
    u8 index;
    u8 slot;
    u8 target_pending;
    u8 target_slot;
    u8 pad_1D80[2];
    u8 field_1E9A;
    u8 pad_1D83[1];
    s32 field_1E9C;
    s32 field_1EA0;
    u8 pad_1D8C[8];
    u16 field_1EAE;
    u16 field_1EB0;
    u16 field_1EB2;
    u16 ground_polygon;
    u8 pad_1D9C[4];
    u8 zp_gap_1DAC[0x4];
    struct GroundMask *ground_material;
    f32 *ground_normal;
    s32 option_active;
    s32 stel_state;
    s32 previous_stel_state;
    u8 pad_1DB4[8];
    s32 interpolation_remaining;
    s32 interpolation_duration;
    s32 kills;
    s32 field_1EF0;
    s32 field_1EF4;
    f32 field_1EF8;
    f32 search_range;
    s32 armor;
    s32 field_1F04;
    f32 distances[0x10];
    u8 contact[0x10];
    u8 attack_in_range[0x10];
    u8 target_visibility[0x10];
    f32 target_angles[0x10];
    f32 field_1FF8[0x18];
    f32 field_2058;
    f32 field_205C;
    s32 field_2060;
    u8 zp_gap_1F08[0x4];
    u16 *slider_info;
    u16 slider_positions[0x14];
    void *field_2090;
    void *anim_data;
    struct ZoidAIState *ai;
    s32 ai_active;
    s32 field_20A0;
    s32 gene_x;
    s32 gene_z;
    s32 field_20B4;
    s32 field_20B8;
    s32 field_20BC;
    s32 field_20C0;
    s32 field_20C4;
    s32 radar_range_bonus;
    s32 search_range_bonus;
    u8 pad_1F60[4];
    s32 armor_bonus;
    s32 field_20D8;
    s32 speed_bonus;
    s32 bullet_power_bonus;
    s32 melee_power_bonus;
    s32 turn_bonus;
    s32 field_20EC;
    u8 pad_1F80[4];
    s32 field_20F4;
    s32 field_20F8;
} ZoidState;

extern void zoid_footstep_push_xyz(const float *pos, float vx, float vz);
#ifdef ZOIDS_PORT64
HSD_JObj *zoid_rt_gallery_center(void *zoid) { return ((ZoidState *)zoid)->field_1ACC; }
f32 zoid_rt_body_radius(void *zoid) { return *(f32 *)((u8 *)((ZoidState *)zoid)->body_coobj + CO_OFF(0x10)); }
f32 *zoid_rt_position(void *zoid) { return ((ZoidState *)zoid)->position; }
s32 *zoid_rt_current_animation(void *zoid) { return &((ZoidState *)zoid)->current_animation; }
#if defined(ENABLE_DEBUG_MENU) || defined(PORT_GAME_API)
extern u64 Zoid[16 * sizeof(ZoidState) / sizeof(u64)];
extern f32 zdColPosY(f32 *point, u16 *selector);
extern void zdCoStartPos(ZoidState *zoid);
extern s32 sCameraPt2d(void *camera, Vec3 *position, s32 *screen_point);
extern s32 sprintf(char *buf, const char *fmt, ...);
extern void sEffectSet(s32 type, s32 mode, f32 *position, HSD_JObj *source, struct ZoidState *zoid);
extern f32 sinf(f32 x);
extern f32 cosf(f32 x);

int zoid_rt_index_of(const void *ptr)
{
    const u8 *base = (const u8 *)Zoid;
    const u8 *p = (const u8 *)ptr;
    uptr diff;
    if (!p || p < base || p >= base + 16 * sizeof(ZoidState))
        return -1;
    diff = (uptr)(p - base);
    if (diff % sizeof(ZoidState) != 0)
        return -1;
    return (int)(diff / sizeof(ZoidState));
}

#ifdef ENABLE_DEBUG_MENU
int zoid_rt_is_invincible(const void *ptr)
{
    if (!port_dbg_menu_invincible_flag() || !ptr)
        return 0;
    return zoid_rt_index_of(ptr) == 0 ? 1 : 0;
}

void zoid_rt_apply_invincible(void)
{
    ZoidState *z = &((ZoidState *)Zoid)[0];
    if (z->joint != 0 && z->death_started == 0 && z->max_health > 0)
        z->health = z->max_health;
}
#endif

void zoid_rt_set_health(int zoid_idx, int hp)
{
    ZoidState *z;
    if (zoid_idx < 0 || zoid_idx >= PORT_DBG_MAX_ZOIDS)
        return;
    z = &((ZoidState *)Zoid)[zoid_idx];
    if (z->joint == 0)
        return;
    if (hp < 0)
        hp = 0;
    if (z->max_health > 0 && hp > z->max_health)
        hp = z->max_health;
    z->health = hp;
}

void zoid_rt_set_energy(int zoid_idx, int energy)
{
    ZoidState *z;
    if (zoid_idx < 0 || zoid_idx >= PORT_DBG_MAX_ZOIDS)
        return;
    z = &((ZoidState *)Zoid)[zoid_idx];
    if (z->joint == 0)
        return;
    if (energy < 0)
        energy = 0;
    if (z->option_energy_max > 0 && energy > (int)z->option_energy_max)
        energy = (int)z->option_energy_max;
    z->option_energy = (s16)energy;
}

void zoid_rt_teleport_p1(float x, float y, float z_pos, int snap_to_ground)
{
    ZoidState *z = &((ZoidState *)Zoid)[0];
    if (z->joint == 0)
        return;
    if (!(x == x) || !(y == y) || !(z_pos == z_pos))
        return;
    if (x > 1e6f || x < -1e6f || y > 1e6f || y < -1e6f || z_pos > 1e6f || z_pos < -1e6f)
        return;
    z->position[0] = x;
    z->position[1] = y;
    z->position[2] = z_pos;
    if (snap_to_ground) {
        u16 selector = 0xFFFF;
        f32 gy = zdColPosY(z->position, &selector);
        if (selector != 0xFFFF)
            z->position[1] = gy + 1.0f;
    }
    z->velocity[0] = z->velocity[1] = z->velocity[2] = 0.0f;
    z->knockback[0] = z->knockback[1] = z->knockback[2] = 0.0f;
    z->displacement[0] = z->displacement[1] = z->displacement[2] = 0.0f;
    zdCoStartPos(z);
}

void zoid_rt_spawn_effect(int effect_id, int place_mode, float dist)
{
    ZoidState *z = &((ZoidState *)Zoid)[0];
    f32 pos[3];
    if (!effect_rt_is_loaded(effect_id))
        return;
    if (z->joint == 0)
        return;
    if (!(dist == dist) || dist < 0.0f)
        dist = 0.0f;
    if (dist > 300.0f)
        dist = 300.0f;

    if (place_mode == 1) {
        sEffectSet(effect_id, 1, z->position, z->joint, z);
        return;
    }
    if (place_mode == 2) {
        int fc_on = 0;
        float eye[3] = {0.0f, 0.0f, 0.0f};
        float yaw = 0.0f, pitch = 0.0f, fov = 60.0f;
        camera_rt_freecam_read(&fc_on, eye, &yaw, &pitch, &fov);
        if (fc_on) {
            f32 cp = cosf(pitch);
            pos[0] = eye[0] + sinf(yaw) * cp * dist;
            pos[1] = eye[1] + sinf(pitch) * dist;
            pos[2] = eye[2] + cosf(yaw) * cp * dist;
            sEffectSet(effect_id, 0, pos, z->joint, z);
            return;
        }
    }
    pos[0] = z->position[0] + sinf(z->heading) * dist;
    pos[1] = z->position[1] + 8.0f;
    pos[2] = z->position[2] + cosf(z->heading) * dist;
    sEffectSet(effect_id, 0, pos, z->joint, z);
}

void zoid_rt_spawn_effect_at(int effect_id, float x, float y, float z_pos)
{
    ZoidState *owner = &((ZoidState *)Zoid)[0];
    f32 position[3];
    if (!effect_rt_is_loaded(effect_id))
        return;
    if (owner->joint == 0)
        return;
    if (x != x || y != y || z_pos != z_pos ||
        x < -1000000.0f || x > 1000000.0f ||
        y < -1000000.0f || y > 1000000.0f ||
        z_pos < -1000000.0f || z_pos > 1000000.0f)
        return;
    position[0] = x;
    position[1] = y;
    position[2] = z_pos;
    sEffectSet(effect_id, 0, position, owner->joint, owner);
}

void zoid_rt_spawn_effect_offset(int effect_id, float forward_dist, float ox, float oy, float oz, int use_freecam)
{
    ZoidState *z = &((ZoidState *)Zoid)[0];
    f32 pos[3];
    if (!effect_rt_is_loaded(effect_id))
        return;
    if (z->joint == 0)
        return;
    if (use_freecam) {
        int fc_on = 0;
        float eye[3] = {0.0f, 0.0f, 0.0f};
        float yaw = 0.0f, pitch = 0.0f, fov = 60.0f;
        camera_rt_freecam_read(&fc_on, eye, &yaw, &pitch, &fov);
        if (fc_on) {
            f32 cp = cosf(pitch);
            pos[0] = eye[0] + sinf(yaw) * cp * forward_dist + ox;
            pos[1] = eye[1] + sinf(pitch) * forward_dist + oy;
            pos[2] = eye[2] + cosf(yaw) * cp * forward_dist + oz;
            sEffectSet(effect_id, 0, pos, z->joint, z);
            return;
        }
    }
    pos[0] = z->position[0] + sinf(z->heading) * forward_dist + ox;
    pos[1] = z->position[1] + 10.0f + oy;
    pos[2] = z->position[2] + cosf(z->heading) * forward_dist + oz;
    sEffectSet(effect_id, 0, pos, z->joint, z);
}

/* Deterministic footstep probe for ZOIDS_VFX_FOOT_TEST: place a foot contact
   under/around player Zoid 0 and feed the same two consumers a real touchdown
   feeds (the game's effect 56 puff and the port's dust simulation event), so a
   capture can A/B the GPU cost of one against the other. Always built. */
void zoid_rt_test_footstep(float forward_dist, float ox, float oz)
{
    ZoidState *z = &((ZoidState *)Zoid)[0];
    f32 pos[3];

    if (z->joint == 0)
        return;
    pos[0] = z->position[0] + sinf(z->heading) * forward_dist + ox;
    pos[1] = z->position[1];
    pos[2] = z->position[2] + cosf(z->heading) * forward_dist + oz;
    if (port_footstep_mode() == FOOTSTEP_NATIVE && effect_rt_is_loaded(56))
        sEffectSet(56, 0, pos, z->joint, z);
    /* The event is recorded either way; a non-zero horizontal velocity keeps
       the dust simulation from treating it as a standing foot. */
    zoid_footstep_push_xyz(pos, 1.0f, 0.0f);
}

#ifdef ENABLE_DEBUG_MENU
static void dbg_ov_add_line(PortDbgOverlay2D *ov, float x0, float y0, float x1, float y1,
                            unsigned int color, float thickness)
{
    if (!ov || ov->line_count >= PORT_DBG_MAX_LINES)
        return;
    if (x0 < -4000.0f || x0 > 4000.0f || y0 < -4000.0f || y0 > 4000.0f ||
        x1 < -4000.0f || x1 > 4000.0f || y1 < -4000.0f || y1 > 4000.0f)
        return;
    PortDbgLine2D *ln = &ov->lines[ov->line_count++];
    ln->x0 = x0;
    ln->y0 = y0;
    ln->x1 = x1;
    ln->y1 = y1;
    ln->color = color;
    ln->thickness = thickness;
}

static void dbg_ov_add_marker(PortDbgOverlay2D *ov, float x, float y, unsigned int color, const char *label)
{
    s32 i;
    if (!ov || ov->marker_count >= PORT_DBG_MAX_MARKERS)
        return;
    if (x < -4000.0f || x > 4000.0f || y < -4000.0f || y > 4000.0f)
        return;
    PortDbgMarker2D *mk = &ov->markers[ov->marker_count++];
    mk->x = x;
    mk->y = y;
    mk->color = color;
    for (i = 0; label && i < 23 && label[i] != '\0'; i++)
        mk->label[i] = label[i];
    mk->label[i] = '\0';
}

static void dbg_ov_project_jobj_box(void *cam, PortDbgOverlay2D *ov, const HSD_JObj *j,
                                    unsigned int color, float thickness)
{
    static const f32 corners[8][3] = {
        {-0.5f, -0.5f, -0.5f}, {-0.5f,  0.5f, -0.5f},
        { 0.5f, -0.5f, -0.5f}, { 0.5f,  0.5f, -0.5f},
        {-0.5f, -0.5f,  0.5f}, {-0.5f,  0.5f,  0.5f},
        { 0.5f, -0.5f,  0.5f}, { 0.5f,  0.5f,  0.5f}
    };
    static const int edges[12][2] = {
        {0, 1}, {0, 2}, {1, 3}, {2, 3},
        {4, 5}, {4, 6}, {5, 7}, {6, 7},
        {0, 4}, {1, 5}, {2, 6}, {3, 7}
    };
    s32 pt[8][3];
    s32 vis[8];
    s32 c;
    s32 e;

    if (!j || !ov || ov->line_count + 12 > PORT_DBG_MAX_LINES)
        return;

    for (c = 0; c < 8; c++) {
        Vec3 wp;
        f32 lx = corners[c][0], ly = corners[c][1], lz = corners[c][2];
        wp.x = j->matrix[0][0] * lx + j->matrix[0][1] * ly + j->matrix[0][2] * lz + j->matrix[0][3];
        wp.y = j->matrix[1][0] * lx + j->matrix[1][1] * ly + j->matrix[1][2] * lz + j->matrix[1][3];
        wp.z = j->matrix[2][0] * lx + j->matrix[2][1] * ly + j->matrix[2][2] * lz + j->matrix[2][3];
        vis[c] = sCameraPt2d(cam, &wp, pt[c]);
    }
    for (e = 0; e < 12; e++) {
        int a = edges[e][0], b = edges[e][1];
        if (vis[a] && vis[b]) {
            dbg_ov_add_line(ov, (float)pt[a][0], (float)pt[a][1],
                            (float)pt[b][0], (float)pt[b][1], color, thickness);
        }
    }
}

void zoid_rt_project_debug_overlay(void *cam, PortDbgOverlay2D *ov,
                                   int show_hitboxes, int show_part_hitboxes,
                                   int show_target_lines)
{
    const ZoidState *zoids = (const ZoidState *)Zoid;
    u8 p1_team = zoids[0].joint ? zoids[0].slot : 0;
    s32 i;

    if (!cam || !ov)
        return;

    if (show_hitboxes) {
        for (i = 0; i < PORT_DBG_MAX_ZOIDS; i++) {
            const ZoidState *z = &zoids[i];
            unsigned int body_col;
            unsigned int part_col;
            if (!z->joint)
                continue;
            if (z->death_started) {
                body_col = 0xAA808080u;
                part_col = 0x66808080u;
            } else if (i == 0) {
                body_col = 0xEEFFFF00u; /* cyan (ABGR) */
                part_col = 0x99CCAA00u;
            } else if (z->slot == p1_team) {
                body_col = 0xEE44FF44u; /* green */
                part_col = 0x9933BB33u;
            } else {
                body_col = 0xEE3355FFu; /* orange-red */
                part_col = 0x992244CCu;
            }
            dbg_ov_project_jobj_box(cam, ov, ((const CoObj *)z->body_coobj)->joint, body_col, 2.0f);
            if (show_part_hitboxes) {
                const CoObj *parts[12];
                s32 p;
                parts[0]  = (const CoObj *)z->head_coobj;
                parts[1]  = (const CoObj *)z->neck_coobj;
                parts[2]  = (const CoObj *)z->bust_coobj;
                parts[3]  = (const CoObj *)z->hip_coobj;
                parts[4]  = (const CoObj *)z->l_arm1_coobj;
                parts[5]  = (const CoObj *)z->l_arm2_coobj;
                parts[6]  = (const CoObj *)z->r_arm1_coobj;
                parts[7]  = (const CoObj *)z->r_arm2_coobj;
                parts[8]  = (const CoObj *)z->l_leg1_coobj;
                parts[9]  = (const CoObj *)z->l_leg2_coobj;
                parts[10] = (const CoObj *)z->r_leg1_coobj;
                parts[11] = (const CoObj *)z->r_leg2_coobj;
                for (p = 0; p < 12; p++) {
                    if (parts[p]->joint)
                        dbg_ov_project_jobj_box(cam, ov, parts[p]->joint, part_col, 1.25f);
                }
            }
            if (z->attack_index >= 0) {
                s32 a;
                for (a = 0; a < 10; a++) {
                    if (z->attack_objects[a].joint)
                        dbg_ov_project_jobj_box(cam, ov, z->attack_objects[a].joint, 0xFF00FFFFu, 2.0f);
                }
            }
        }
    }

    if (show_target_lines) {
        for (i = 0; i < PORT_DBG_MAX_ZOIDS; i++) {
            const ZoidState *z = &zoids[i];
            Vec3 p0, p1;
            s32 s0[3], s1[3];
            if (!z->joint || z->death_started)
                continue;
            if (z->camera_joint) {
                p0.x = z->camera_joint->matrix[0][3];
                p0.y = z->camera_joint->matrix[1][3];
                p0.z = z->camera_joint->matrix[2][3];
            } else {
                p0.x = z->position[0];
                p0.y = z->position[1] + 5.0f;
                p0.z = z->position[2];
            }
            if (z->target_pending != 0 && z->target_slot < PORT_DBG_MAX_ZOIDS &&
                z->target_slot != (u8)i && zoids[z->target_slot].joint != 0) {
                const ZoidState *t = &zoids[z->target_slot];
                unsigned int col = (i == 0) ? 0xFF44FF44u
                                 : (z->slot == p1_team) ? 0xDDFFCC33u
                                                        : 0xDDFF33FFu;
                if (t->camera_joint) {
                    p1.x = t->camera_joint->matrix[0][3];
                    p1.y = t->camera_joint->matrix[1][3];
                    p1.z = t->camera_joint->matrix[2][3];
                } else {
                    p1.x = t->position[0];
                    p1.y = t->position[1] + 5.0f;
                    p1.z = t->position[2];
                }
                if (sCameraPt2d(cam, &p0, s0) && sCameraPt2d(cam, &p1, s1)) {
                    char lbl[24];
                    dbg_ov_add_line(ov, (float)s0[0], (float)s0[1],
                                    (float)s1[0], (float)s1[1], col, i == 0 ? 2.5f : 1.5f);
                    sprintf(lbl, "#%d->#%d (%.0f)", (int)i, (int)z->target_slot, z->distances[z->target_slot]);
                    dbg_ov_add_marker(ov, (float)s1[0], (float)s1[1], col, lbl);
                }
            }
            if (i == 0) {
                s32 k;
                for (k = 1; k < PORT_DBG_MAX_ZOIDS; k++) {
                    const ZoidState *e = &zoids[k];
                    if (!e->joint || e->death_started || e->slot == z->slot)
                        continue;
                    if (z->attack_in_range[k] != 1)
                        continue;
                    if (z->target_pending != 0 && z->target_slot == (u8)k)
                        continue;
                    if (e->camera_joint) {
                        p1.x = e->camera_joint->matrix[0][3];
                        p1.y = e->camera_joint->matrix[1][3];
                        p1.z = e->camera_joint->matrix[2][3];
                    } else {
                        p1.x = e->position[0];
                        p1.y = e->position[1] + 5.0f;
                        p1.z = e->position[2];
                    }
                    if (sCameraPt2d(cam, &p0, s0) && sCameraPt2d(cam, &p1, s1)) {
                        dbg_ov_add_line(ov, (float)s0[0], (float)s0[1],
                                        (float)s1[0], (float)s1[1], 0x8800DDFFu, 1.25f);
                    }
                }
            }
        }
    }
}
#endif

void zoid_rt_fill_debug_zoids(PortDbgSnapshot *snap)
{
    const ZoidState *zoids = (const ZoidState *)Zoid;
    s32 active_count = 0;
    s32 i;

    if (!snap)
        return;

    for (i = 0; i < PORT_DBG_MAX_ZOIDS; i++) {
        const ZoidState *z = &zoids[i];
        PortDbgZoidSnap *dst = &snap->zoids[i];
        s32 j;
        s32 m;

        dst->index = i;
        dst->active = (z->joint != 0) ? 1 : 0;
        if (!dst->active)
            continue;

        active_count++;
        dst->type = z->type;
        dst->person = z->person;
        dst->team_slot = (int)z->slot;
        dst->health = z->health;
        dst->max_health = z->max_health;
        dst->option_energy = (int)z->option_energy;
        dst->option_energy_max = (int)z->option_energy_max;
        dst->armor = z->armor;
        dst->speed = z->field_1F04;
        dst->turn = z->field_20EC;
        dst->radar_range = z->field_1EF8;
        dst->search_range = z->search_range;
        dst->pos[0] = z->position[0];
        dst->pos[1] = z->position[1];
        dst->pos[2] = z->position[2];
        dst->heading = z->heading;
        dst->current_animation = z->current_animation;
        dst->action = z->action;
        dst->animation_frame = z->animation_frame;
        dst->ai_active = z->ai_active;
        dst->has_ai = (z->ai != 0) ? 1 : 0;
        dst->death_started = z->death_started;
        dst->selected_weapon_mount = z->selected_weapon_mount;
        dst->weapon_mount_count = z->weapon_mount_count;

        for (j = 0; j < 15 && z->name[j] != '\0'; j++) {
            unsigned char c = (unsigned char)z->name[j];
            if (c < 0x20 || c > 0x7E)
                break;
            dst->model_name[j] = (char)c;
        }
        dst->model_name[j] = '\0';
        zoid_rt_copy_name(z->type, dst->model_name, dst->name, PORT_DBG_NAME_LEN);

        dst->mounted_count = 0;
        for (m = 0; m < 20 && dst->mounted_count < PORT_DBG_MAX_MOUNTED_WEAPONS; m++) {
            const WeaponMount *wm = &z->weapon_mounts[m];
            PortDbgMountedWeapon *mw;
            s32 e;
            s32 sub = 0;
            if (wm->active == 0)
                continue;
            mw = &dst->mounted[dst->mounted_count];
            mw->mount_index = m;
            mw->is_selected = (m == z->selected_weapon_mount) ? 1 : 0;
            mw->weapon_type = -1;
            mw->ammo = 0;
            mw->name[0] = '\0';
            for (e = 0; e < 4; e++) {
                s32 slot = wm->entries[e].slot;
                if (wm->entries[e].active != 0 && slot >= 0 && slot < 30) {
                    s32 widx = z->weapon_slots[slot].weapon;
                    if (widx >= 0 && widx < 100) {
                        mw->weapon_indices[sub++] = widx;
                    }
                }
            }
            if (sub > 0) {
                mw->sub_count = sub;
                dst->mounted_count++;
            }
        }
    }
    snap->active_zoid_count = active_count;
}

/* Sample both sets of anchors on the game thread. Respawning removes the
   smoke source immediately, independently of the short-lived explosion. */
void port_zoid_ground_positions(PortZoidGroundFrame *frame, int include_wrecks)
{
    const ZoidState *zoids = (const ZoidState *)Zoid;
    int wrecks = 0;
    for (int i = 0; i < PORT_DBG_MAX_ZOIDS && i < PORT_ZOID_GROUND_MAX; ++i) {
        const ZoidState *z = &zoids[i];
        if (!z->joint) continue;
        if (!z->death_started) {
            float *pos = frame->xyz[frame->count++];
            for (int j = 0; j < 3; ++j) pos[j] = z->position[j];
        } else if (include_wrecks) {
            const HSD_JObj *anchor = z->buckle_joint ? z->buckle_joint : z->bust_base_joint;
            if (!anchor) anchor = z->joint;
            float *pos = frame->wrecks[wrecks++];
            for (int j = 0; j < 3; ++j) pos[j] = anchor->matrix[j][3];
            pos[3] = (float)(i + 1);
        }
    }
}
#endif
#endif
}
