extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "s_weapon_internal.h"
void sWeaponSight(WeaponState3 *weapon)
{
    WeaponMarker3 *marker;
    s32 i;
    s32 k;
    Missile2 *source;
    ZoidState *target;
    f32 delta[3];
    f32 goal;
    f32 length;

    if (weapon == (void *)0)
        return;
    if (weapon->active == 0)
        return;
    if (weapon->bullet_kind != 1)
        return;
    for (i = 0; i < 20; i++) {
        marker = &weapon->markers[i];
        if (marker->joint == (void *)0)
            continue;
        source = (Missile2 *)marker->source;
        if (source != 0 && (source->joint == 0 || source->purge_timer != 0 || source->hit != 0)) {
            marker->joint = 0;
            marker->source = 0;
            marker->target = 0;
            marker->object_index = -1;
            continue;
        }
        target = marker->target;
        if (target != 0 && (target->death_started != 0 || target->stel_state == 2)) {
            marker->joint = 0;
            marker->target = 0;
            marker->source = 0;
            marker->object_index = -1;
            continue;
        }
        for (k = 0; k < 3; k++) {
            goal = marker->joint->matrix[k][3];
            (&marker->position[0])[k] = sLiner(goal, (&marker->position[0])[k], weapon->rate);
            delta[k] = goal - (&marker->position[0])[k];
        }
        length = sLenPoint3dR(delta);
        if (length < lit_755[0])
            marker->locked = 1;
        if (marker->locked != 0) {
            for (k = 0; k < 3; k++) {
                (&marker->position[0])[k] = marker->joint->matrix[k][3];
            }

            length = sLenJobj(marker->joint, weapon->owner->joint);
            if (length > weapon->range)
                marker->joint = 0;
        }
    }
}
#ifdef ZOIDS_PORT64
extern void port_gx_flush(void);
int port_paint_mount_part(const ZoidState *zoid, int mount)
{
    if (!zoid || (unsigned)mount >= 30) return -1;
    int id = zoid->weapon_slots[mount].weapon;
    if ((unsigned)id >= 100 || !sWeapon[id].active || sWeapon[id].owner != zoid) return -1;
    return sWeapon[id].type;
}
extern int port_paint_owner(int, const ZoidState *);
extern void port_paint_equipment_begin(int, const char *, int, int);
extern void port_paint_equipment_end(void);
#endif
void sWeaponDisp(WeaponState3 *weapon)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) {
        if (!weapon || !weapon->owner) { sWeaponDisp_vs3(weapon); return; }
        int slot = -1;
        for (int i = 0; i < 16; ++i)
            if (weapon->owner == &Zoid[i]) { slot = i; break; }
        int mount = 0;
        for (; mount < 30; ++mount) {
            const int id = weapon->owner->weapon_slots[mount].weapon;
            if ((unsigned)id < 100 && weapon == &sWeapon[id]) break;
        }
        port_gx_flush();
        port_paint_equipment_begin(slot, weapon->owner->name,
            slot >= 0 ? port_paint_owner(slot, weapon->owner) : -1, mount);
        sWeaponDisp_vs3(weapon);
        port_gx_flush();
        port_paint_equipment_end();
        return;
    }
#endif
    HSD_JObj *joint;
    s32 model;

    if (weapon != (void *)0 && (weapon->flags & 1) == 0) {
        model = weapon->model;
        joint = weapon->archive->models[model];
        if (joint != (void *)0) {
            HSD_JObjDispAll(joint, 0, 7, 0);
        }
    }
}
void sWeaponDispAllExcept(struct ZoidState *exclude)
{
    register s32 use_fog = 1;
    WeaponState3 *weapon;
    s32 index;
    s32 flag = 1;

    for (index = 0; index < 100; index++) {
        weapon = &sWeapon[index];
        if (weapon->active != 0) {
            if (exclude && exclude->name[0]) {
                s32 i;
                for (i = 0; i < 28; ++i)
                    if (exclude->weapon_slots[i].weapon == index)
                        break;
                if (i < 28)
                    continue;
            }
            s32 type = weapon->type;

            if ((Tea_partsdat[type].flags & 0x80) != 0) {
                use_fog = 0;
            } else {
                use_fog = 1;
            }
            if (fogG != 0) {
                HSD_FogSet(use_fog != 0 ? fogG : 0);
            }
            sWeaponDisp(weapon);
            flag = 0;
        }
    }
    if (fogG != 0) {
        HSD_FogSet(fogG);
    }
}
void sWeaponDispAll(void) { sWeaponDispAllExcept(0); }
s32 sWpSearchSight1z(WeaponState3 *weapon, ZoidState *zoid, ZoidState *target)
{
    s32 i;
    s32 count;
    WeaponMarker3 *marker;
    s32 pt[3];
    f32 range;

    if (target == (void *)0)
        return 0;
    if (target->joint == (void *)0)
        return 0;
    count = weapon->marker_count;
    if (count < 1)
        return 1;
    for (i = 0; i < count; i++) {
        marker = &weapon->markers[i];
        if (marker->joint != (void *)0 && marker->target == target)
            return 0;
    }
    for (i = 0; i < count; i++) {
        marker = &weapon->markers[i];
        if (marker->joint == (void *)0)
            break;
    }
    if (i == count)
        return 1;
    range = weapon->range;
    if (range < zoid->distances[target->index])
        return 0;
    if (zoid != 0 && zoid->camera != 0 && sCameraPt2d(zoid->camera, (Vec3 *)target->position, pt) == 0)
        return 0;
    marker->target = target;
    marker->locked = 0;
    marker->joint = (HSD_JObj *)target->camera_joint;
    marker->source = 0;
    marker->object_index = -1;
    for (i = 0; i < 3; i++) {
        if (zoid != 0)
            marker->position[i] = ((HSD_JObj *)zoid->camera_joint)->matrix[i][3];
        else
            marker->position[i] = ((HSD_JObj *)target->camera_joint)->matrix[i][3];
    }

    marker->position[1] -= 100.0f;
    return 0;
}
s32 sWpSearchSight1g(WeaponState3 *weapon, ZoidState *zoid, s32 index)
{
    s32 i;
    s32 count;
    WeaponMarker3 *marker;
    HSD_JObj *joint;
    s32 pt[3];
    f32 range;
    f32 distance;

    if (index < 0)
        return 0;
    if (grdObjAliveN(index) == 0)
        return 0;
    if (zoid->slot == grdObjGetGrp(index))
        return 0;
    count = weapon->marker_count;
    if (count < 1)
        return 1;
    for (i = 0; i < count; i++) {
        marker = &weapon->markers[i];
        if (marker->joint != (void *)0 && marker->object_index == index)
            return 0;
    }
    for (i = 0; i < count; i++) {
        marker = &weapon->markers[i];
        if (marker->joint == (void *)0)
            break;
    }
    if (i == count)
        return 1;
    range = weapon->range;
    joint = grdObjGetJObj(index);
    if (joint == 0)
        return 0;
    distance = sLenJobj(zoid->joint, joint);
    if (range < distance)
        return 0;
    if (zoid->camera != 0 && sCameraJobjPt2d(zoid->camera, joint, pt) == 0)
        return 0;
    marker->target = 0;
    marker->locked = 0;
    marker->joint = joint;
    marker->source = 0;
    marker->object_index = index;
    for (i = 0; i < 3; i++) {
        marker->position[i] = joint->matrix[i][3];
    }

    marker->position[1] -= 50.0f;
    return 0;
}
void sWeaponSearchSightClear(WeaponState3 *weapon)
{
    s32 i;

    for (i = 0; i < 20; i++) {
        weapon->markers[i].joint = 0;
    }
}
void sWeaponSearchSightCam(WeaponState3 *weapon, ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { sWeaponSearchSightCam_vs3(weapon, zoid); return; }
#endif
    s32 index;
    s32 i;
    s32 slot;
    s32 max;
    s32 pt[2];
    WeaponMarker3 *marker;
    ZoidState *target;
    Missile2 *missile;
    HSD_JObj *joint;

    for (i = 0; i < 20; i++) {
        marker = &weapon->markers[i];
        if (marker->joint == 0)
            continue;
        target = marker->target;
        missile = (Missile2 *)marker->source;
        if (marker->locked != 0) {
            if (target != 0 && target->death_started == 0) {
                if (((s32)(s64)vsyncN & 0x1E0) != 0)
                    continue;
                if (zoid->camera != 0 &&
                    sCameraPt2d(zoid->camera, (Vec3 *)target->position, pt) != 0)
                    continue;
                marker->joint = 0;
                continue;
            }
            if (marker->object_index != 0 && grdObjAliveN(marker->object_index) != 0) {
                if (((s32)(s64)vsyncN & 0x1E0) != 0)
                    continue;
                if (zoid->camera != 0) {
                    joint = grdObjGetJObj(marker->object_index);
                    if (sCameraJobjPt2d(zoid->camera, joint, pt) != 0)
                        continue;
                }
                marker->joint = 0;
                continue;
            }
            if (missile != 0 && missile->purge_timer == 0)
                continue;
            marker->joint = 0;
        } else {
            if (((s32)(s64)vsyncN & 0x3E0) != 0)
                continue;
            marker->joint = 0;
        }
    }
    slot = zoid->slot;
    index = 0;
    if (zoid->target_pending != 0)
        index = zoid->target_slot;
    for (i = 0; i < 16; i++, index++) {
        if (index < 0)
            index = 0;
        if (index >= 16)
            index = 0;
        target = &Zoid[index];
        if (target != zoid && target->joint != (void *)0 &&
            target->death_started == 0 && slot != target->slot) {
            if (sWpSearchSight1z(weapon, zoid, target) != 0)
                return;
        }
    }
    max = grdObjGetMax();
    for (i = 0; i < max; i++) {
        if (sWpSearchSight1g(weapon, zoid, i) != 0)
            return;
    }
    missile = missileStart;
    for (i = 0; i < 200; i++, missile++) {
        if (missile == (void *)0)
            break;
        if (missile->purge_timer == 0) {
            if (missile->joint != (void *)0) {
                (void)0;
            }
        }
    }
}
void sWeaponSearchSight(WeaponState3 *weapon)
{
    ZoidState *zoid = weapon->owner;

    if (zoid != (void *)0 && zoid->joint != (void *)0) {
        // Target acquisition affects combat. Paused frames must not shift its slot.
#ifdef ZOIDS_PORT64
        extern u32 battle_sim_tick;
        const u32 tick = PORT_IS_VS3 ? battle_sim_tick : (u32)vsyncN;
#else
        const u32 tick = (u32)vsyncN;
#endif
        if ((tick & 31) == zoid->index && zoid->enemy_smoke_timer == 0) {
            sWeaponSearchSightCam(weapon, zoid);
        }
    }
}
void sLsrEpilogue(void)
{
    s32 i;
    ModelArchive *archive;

    for (i = 0; i < 11; i++) {
        archive = (ModelArchive *)sLsr[i].archive;
        if (archive != (void *)0) {
            PurgeArc(archive);
            sLsr[i].archive = 0;
            sLsr[i].source = 0;
        }
    }
}
void sLsrSet(HSD_JObj *source, ModelArchive *archive)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { sLsrSet_vs3(source, archive); return; }
#endif
    s32 i;
    s32 r;
    s32 c;
    Lsr2 *lsr;

    if (source == (void *)0) {
        return;
    }
    if (archive == (void *)0) {
        return;
    }
    for (i = 0; i < 11; i++) {
        lsr = &sLsr[i];
        if (lsr->archive == 0) {
            lsr->source = source;
            for (r = 0; r < 3; r++) {
                for (c = 0; c < 4; c++) {
                    lsr->start[r][c] = source->matrix[r][c];
                    lsr->end[r][c] = source->matrix[r][c];
                }
            }
            lsr->archive = archive;
            return;
        }
    }
}
#pragma dont_inline off
static inline void HSD_JObjCopyMtx(HSD_JObj *jobj, f32 mtx[3][4])
{
    jobj ? (void)0 : __assert(lit_689, 1173, lit_690);
    mtx ? (void)0 : __assert(lit_689, 1174, "mtx");
    PSMTXCopy(mtx, jobj->matrix);
    jobj->flags |= 0x03800000;
    HSD_JObjSetMtxDirty(jobj);
}

void sLsrMove(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) {
        sLsrMove_vs3();
        return;
    }
#endif
    s32 i;
    s32 r;
    s32 c;
    Lsr2 *lsr;
    Lsr1_3 *beam;

    for (i = 0; i < 11; i++) {
        lsr = &sLsr[i];
        if (lsr->archive != (void *)0) {
            for (r = 0; r < 3; r++) {
                for (c = 0; c < 4; c++) {
                    lsr->end[r][c] = lsr->start[r][c];
                    lsr->start[r][c] = lsr->source->matrix[r][c];
                }
            }
            sLsr1Set(lsr);
        }
    }
    for (i = 0; i < 400; i++) {
        beam = &sLsr1[i];
        if (beam->joint != (void *)0) {
            HSD_JObjAnimAll(beam->joint);
            if (getEndF(beam->joint) != 0) {
                sLsr1Purge(beam);
            } else {
                HSD_JObjCopyMtx(beam->joint, beam->start);
                HSD_JObjCopyMtx(beam->start_joint, beam->start);
                HSD_JObjCopyMtx(beam->end_joint, beam->end);
            }
        }
    }
}
#pragma dont_inline on
}
