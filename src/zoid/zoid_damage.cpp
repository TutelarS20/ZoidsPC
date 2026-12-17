extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "zoid_internal.h"
#include "ground_collision.h"
#ifdef ZOIDS_PORT64
#include "../../port/src/port_debug.h"
extern void port_log(const char *, ...);
#endif

void setCoDmg2(CoObj *first, CoObj *second, CoDamage *damage)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { setCoDmg2_vs3(first, second, damage); return; }
#endif
    f32 first_ratio;
    f32 second_ratio;
    (void)0.5f;
    damage->maximum_health = 0;
    damage->health = 0;
    if (first->maximum_health != 0) {
        first_ratio = (f32)(first->health / first->maximum_health);
        damage->health = first->health;
        damage->maximum_health = first->maximum_health;
    } else {
        first_ratio = 1000.f;
    }
    if (second->maximum_health != 0) {
        second_ratio = (f32)(second->health / second->maximum_health);
    } else {
        second_ratio = 1000.f;
    }
    if (first_ratio > second_ratio) {
        damage->health = second->health;
        damage->maximum_health = second->maximum_health;
    }
    if (damage->health < 0) {
        damage->health = 0;
    }
}
extern u32 sZoidEx;

#define Zoid ((ZoidState *)Zoid)

void zdCalcCoDmg(ZoidState *zoid)
{
    f32 ratio;

    setCoDmg2((CoObj *)zoid->head_coobj, (CoObj *)zoid->neck_coobj, &zoid->damages[0]);
    setCoDmg2((CoObj *)zoid->bust_coobj, (CoObj *)zoid->hip_coobj, &zoid->damages[1]);
    setCoDmg2((CoObj *)zoid->l_arm1_coobj, (CoObj *)zoid->l_arm2_coobj, &zoid->damages[2]);
    setCoDmg2((CoObj *)zoid->r_arm1_coobj, (CoObj *)zoid->r_arm2_coobj, &zoid->damages[3]);
    setCoDmg2((CoObj *)zoid->l_leg1_coobj, (CoObj *)zoid->l_leg2_coobj, &zoid->damages[4]);
    setCoDmg2((CoObj *)zoid->r_leg1_coobj, (CoObj *)zoid->r_leg2_coobj, &zoid->damages[5]);
    if (zoid->max_health <= 0) {
        zoid->max_health = 0;
        zoid->super_attack_enabled = 0;
    } else {
        ratio = (f32)zoid->health / (f32)zoid->max_health;
        zoid->super_attack_enabled = ratio < 0.3333333;
    }
    if ((s32)sZoidEx != 0) {
        zoid->super_attack_enabled = 1;
        if (zoid->super_attack_cooldown > 60) {
            zoid->super_attack_cooldown = 60;
        }
    }
}
#undef Zoid

extern s32 sChkCubeInSphere(f32 (*matrix)[4], f32 (*inverse)[4]);

#define Zoid ((ZoidState *)Zoid)

s32 zdZdCoAtk(CoObj *co, ZoidAttackObject *attack, s32 effect, s32 damage)
{
    s32 hit;
    f32 position[3];
    s32 i;
    f32 (*inverse)[4];

    if (co == (void *)0) {
        return 0;
    }
    if (co->joint == (void *)0) {
        return 0;
    }
    if (attack == (void *)0) {
        return 0;
    }
    inverse = attack->inverse;
    hit = sChkCubeInSphere(co->joint->matrix, inverse);
    if (hit == 0) {
        return 0;
    }
    if (effect != -1) {
        for (i = 0; i < 3; i++) {
            position[i] = (co->joint->matrix[i][3] + attack->joint->matrix[i][3]) / 2.0f;
        }
        sEffectSet(effect, 0, position, 0, 0);
    }
    co->health -= damage;
    if (co->health < 0) {
        co->health = 0;
    }
    co->field_64 = 1;
    return hit;
}
#undef Zoid
extern s32 sTouchCube(HSD_JObj *a, HSD_JObj *b);
extern s32 zdZdCoAtk(CoObj *co, ZoidAttackObject *attack, s32 effect, s32 damage);

s32 ZoidZdCoAtack(void *atk, ZoidState *zoid, s32 effect, s32 flags)
{
#define attack ((ZoidAttackObject *)atk)
    s32 i;

    if (attack == (void *)0) {
        return 0;
    }
    if (attack->joint == (void *)0) {
        return 0;
    }
    if (zoid == (void *)0) {
        return 0;
    }
    if (zoid->joint == (void *)0) {
        return 0;
    }
    if (sTouchCube(*(HSD_JObj **)zoid->body_coobj, attack->joint) == 0) {
        return 0;
    }
    if (zdZdCoAtk((CoObj *)&zoid->head_coobj, attack, effect, flags) != 0) {
        return 1;
    }
    if (zdZdCoAtk((CoObj *)&zoid->neck_coobj, attack, effect, flags) != 0) {
        return 1;
    }
    if (zdZdCoAtk((CoObj *)&zoid->bust_coobj, attack, effect, flags) != 0) {
        return 1;
    }
    if (zdZdCoAtk((CoObj *)&zoid->hip_coobj, attack, effect, flags) != 0) {
        return 1;
    }
    for (i = 0; i < 8; i++) {
        if (zdZdCoAtk((CoObj *)&zoid->tail_coobjs[i], attack, effect, flags) != 0) {
            return 2;
        }
    }
    if (zdZdCoAtk((CoObj *)&zoid->l_arm1_coobj, attack, effect, flags) != 0) {
        return 2;
    }
    if (zdZdCoAtk((CoObj *)&zoid->r_arm1_coobj, attack, effect, flags) != 0) {
        return 2;
    }
    if (zdZdCoAtk((CoObj *)&zoid->l_leg1_coobj, attack, effect, flags) != 0) {
        return 2;
    }
    if (zdZdCoAtk((CoObj *)&zoid->r_leg1_coobj, attack, effect, flags) != 0) {
        return 2;
    }
    return 0;
#undef attack
}
s32 hitCalc(ZoidState *attacker, s32 damage, ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return hitCalc_vs3(attacker, damage, zoid);
#endif
    if (attacker == 0)
        return damage;
    if (zoid == 0)
        return damage;
    if (attacker->joint == 0)
        return damage;
    if (zoid->joint == 0)
        return damage;
    damage += attacker->melee_power_bonus;
    damage -= zoid->armor;
    if (damage < 10)
        damage = 10;
    return damage;
}
s32 hitCalc2(ZoidState *attacker, s32 damage, ZoidState *target)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return hitCalc2_vs3(attacker, damage, target);
#endif
    if (attacker == 0)
        return damage;
    if (target == 0)
        return damage;
    if (attacker->joint == 0)
        return damage;
    if (target->joint == 0)
        return damage;
    damage -= target->armor;
    if (damage < 10)
        damage = 10;
    return damage;
}

void setDmg123(ZoidState *src, ZoidState *dst, s32 index, s32 mode)
{
    s32 kind;
    u8 *p;
    s32 a;
    s32 b;
    u16 *slider;
    s32 flag;
    s32 type;
    s32 prev_type;

    if (src == 0)
        return;
    if (dst == 0)
        return;
    if (src->joint == 0)
        return;
    if (dst->joint == 0)
        return;
    if (index < 0)
        return;
    if (index > 11)
        return;
    slider = src->slider_info;
    if (slider == 0)
        return;
    a = src->field_20C0;
    b = dst->field_20C0;
    type = src->type;
    p = (u8 *)slider + index * 6 + 0x6ba;
    prev_type = dst->type;
    if (a * 2 < b) {
        if (mode != 0)
            kind = (s8)p[2];
        else
            kind = (s8)p[5];
    } else if (a / 2 > b) {
        if (mode != 0)
            kind = (s8)p[0];
        else
            kind = (s8)p[3];
    } else {
        if (mode != 0)
            kind = (s8)p[1];
        else
            kind = (s8)p[4];
    }
    if (kind == 0)
        return;
    dst->field_1E64 = type;
    dst->field_1E68 = src->person;
    flag = 1;
    if (!(dst->field_1E5C & 4) && kind == 1)
        flag = 0;
    if (dst->health == 0)
        dst->field_1E5C |= 4;
    if (kind == 1)
        dst->field_1E5C |= 2;
    if (kind == 2)
        dst->field_1E5C |= 4;
    if (flag != 0)
        dst->field_1E60 = src->index;
}
s32 zdAtkZdZdDmgHp(ZoidState *zoid)
{
    s32 idx;
    s32 dmg;
    s32 type;

    dmg = 5;
    idx = zoid->action - 13;
    type = zoid->type;
    if (zoid->current_animation == 65) {
        (void)0;
    }
    if (zoid->current_animation == 66) {
        (void)0;
    }
    if (zoid->current_animation == 62) {
        (void)0;
    }
    idx = zoid->attack_index;
    if (idx >= 0 && idx <= 11) {
        dmg = *(s16 *)((u8 *)Tea_zoiddat + type * 0x7FC + idx * 2 + 0x756);
    } else {
        dmg = 10;
    }
    return dmg;
}
extern f32 sLenPoint3dR(f32 *point);
extern s32 hitCalc(ZoidState *attacker, s32 damage, ZoidState *zoid);
extern void setDmg123(ZoidState *attacker, ZoidState *zoid, s32 index, s32 flag);
extern void zdVoiceScG(ZoidState *zoid, s32 voice);

#define Zoid ((ZoidState *)Zoid)

void ZoidCoAtackDmg(ZoidState *attacker, void *attack, ZoidState *zoid, s32 flag)
{
    s32 type;
    s32 index;
    s32 damage;
    s32 health;
    s32 i;
    f32 length;
    f32 scale;
    f32 delta[3];

    if (attacker == 0) {
        return;
    }
    if (zoid == 0) {
        return;
    }
    type = attacker->type;
    if (zoid->field_1E50 != 0) {
        return;
    }
    i = damage * index - index;
    i = (zoid->rumble_timer = 15);
    for (i = 0; i < 3; i++) {
        delta[i] = zoid->position[i] - ((ZoidAttackObject *)attack)->joint->matrix[i][3];
    }
    length = sLenPoint3dR(delta);
    if (0.0f == length) {
        for (i = 0; i < 3; i++) {
            delta[i] = zoid->position[i] - attacker->position[i];
        }
        length = sLenPoint3dR(delta);
    }
    if (0.0f == length) {
        for (i = 0; i < 3; i++) {
            delta[i] = attacker->joint->matrix[i][0];
        }
        length = sLenPoint3dR(delta);
    }
    if (0.0f == length) {
        return;
    }
    if (attacker->current_animation == 65) {
        i = i;
    }
    if (attacker->current_animation == 66) {
        i = i;
    }
    if (attacker->current_animation == 62) {
        i = i;
    }
    index = attacker->attack_index;
    if (index >= 0 && index <= 11) {
        damage = Tea_zoiddat[type].attack_damage[index];
    } else {
        damage = 10;
        index = 11;
    }
    setDmg123(attacker, zoid, index, flag == 1);
    damage = hitCalc(attacker, damage, zoid);
    scale = (f32)damage / length;
    if (damage > 0) {
        zoid->health_bar_timer = 60;
    }
    if (zoid->field_1E5C != 0) {
        for (i = 0; i < 3; i++) {
            zoid->knockback[i] += scale * delta[i];
            zoid->field_1D20[i] = zoid->knockback[i];
        }
    }
    if (attacker->slot == zoid->slot && attacker->slot == Zoid[0].slot && zoid->health != 0) {
        zdVoiceScG(zoid, 14);
    }
    health = zoid->health;
#ifdef ENABLE_DEBUG_MENU
    if (zoid_rt_is_invincible(zoid)) damage = 0;
#endif
    zoid->health = zoid->health - damage;
    if (zoid->health < 0) {
        zoid->health = 0;
    }
#ifdef ZOIDS_PORT64
    if (port_dbg_int("sim_trace") >= 3)
    {
        if (attacker->action == 52)
            port_log("SIM aerial %d %d %.9g %.9g %d %d\n", attacker->index, zoid->index,
                     attacker->position[1], zoid->position[1], health, zoid->health);
        port_log("SIM contact melee %d %d %d\n", zoid->index, health, zoid->health);
    }
#endif
    if (zoid->health == 0 && health != 0 && attacker->slot != zoid->slot) {
        attacker->kills++;
        attacker->field_1EF0 += zoid->max_health;
        if (attacker->weapon_mount == 19) {
            attacker->field_1EF4 += zoid->max_health;
        }
    }
}
#undef Zoid

extern s32 sChkCubeInSphere(f32 (*matrix)[4], f32 (*inverse)[4]);

#define object ((CoObj3 *)coobj)
#define target ((ZoidAttackObject *)attack)
s32 zdWpCoAtk(u8 *coobj, void *attack, s32 kind, s32 damage)
{
    s32 hit;
    f32 position[3];
    s32 i;

    if (object == (void *)0) {
        return 0;
    }
    if (object->joint == (void *)0) {
        return 0;
    }
    if (target == (void *)0) {
        return 0;
    }
    if (target->joint == 0) {
        return 0;
    }
    {
        f32 (*inverse)[4] = target->inverse;
        hit = sChkCubeInSphere(object->joint->matrix, inverse);
    }
    if (hit == 0) {
        return 0;
    }
    if (kind != -1) {
        for (i = 0; i < 3; i++) {
            position[i] = (object->joint->matrix[i][3] + target->joint->matrix[i][3]) / 2.0f;
        }
        sEffectSet(kind, 0, position, 0, 0);
    }
    object->health -= damage;
    if (object->health < 0) {
        object->health = 0;
    }
    *(s32 *)((u8 *)object + CO_OFF(0x64)) = 1;
    return hit;
}
#undef object
#undef target
extern s32 zdWpCoAtk(u8 *coobj, void *attack, s32 effect, s32 amount);
extern s32 sTouchCube(HSD_JObj *a, HSD_JObj *b);


s32 ZoidWpCoAtk(void *attack, ZoidState *zoid, s32 effect, s32 damage)
{
    s32 i;
    s32 amount;
    f32 ratio;

    if (attack == (void *)0)
        return 0;
    if (((ZoidAttackObject *)attack)->joint == (void *)0)
        return 0;
    if (zoid == (void *)0)
        return 0;
    if (zoid->joint == (void *)0)
        return 0;
    if (sTouchCube(*(HSD_JObj **)zoid->body_coobj, ((ZoidAttackObject *)attack)->joint) == 0)
        return 0;
    if (zoid->armor < 1)
        zoid->armor = 1;
    ratio = 10.0 * (f32)damage / (f32)zoid->armor;
    amount = ratio;
    if (zdWpCoAtk(zoid->head_coobj, attack, effect, amount) != 0)
        return 1;
    if (zdWpCoAtk(zoid->neck_coobj, attack, effect, amount) != 0)
        return 1;
    if (zdWpCoAtk(zoid->bust_coobj, attack, effect, amount) != 0)
        return 1;
    if (zdWpCoAtk(zoid->hip_coobj, attack, effect, amount) != 0)
        return 1;
    for (i = 0; i < 8; i++) {
        if (zdWpCoAtk(zoid->tail_coobjs[i], attack, effect, amount) != 0)
            return 1;
    }
    if (zdWpCoAtk(zoid->l_arm1_coobj, attack, effect, amount) != 0)
        return 1;
    if (zdWpCoAtk(zoid->r_arm1_coobj, attack, effect, amount) != 0)
        return 1;
    if (zdWpCoAtk(zoid->l_leg1_coobj, attack, effect, amount) != 0)
        return 1;
    if (zdWpCoAtk(zoid->r_leg1_coobj, attack, effect, amount) != 0)
        return 1;
    return 0;
}
#define Zoid ((ZoidState *)Zoid)

void ZoidCoWpAtackDmg(Weapon3 *weapon, void *co, ZoidState *zoid)
{
    s32 part_damage;
    f32 length;
    s32 health;
    f32 scale;
    s32 damage;
    ZoidState *owner;
    s32 i;
    f32 delta[3];

    if (weapon != (void *)0 && zoid->field_1E50 == 0) {
        owner = weapon->owner;
        zoid->rumble_timer = 15;
        for (i = 0; i < 3; i++) {
            delta[i] = zoid->position[i] - (*(HSD_JObj **)co)->matrix[i][3];
        }
        length = sLenPoint3dR(delta);
        if (0.0f != length) {
            for (i = 0; i < 3; i++) {
                delta[i] = delta[i] / length;
            }
            part_damage = Tea_partsdat[weapon->type].hit_a;
            damage = hitCalc(owner, part_damage, zoid);
            scale = 1.0f;
            if (part_damage & 1) {
                scale = 0.2f;
            }
            if (damage > 0) {
                zoid->health_bar_timer = 60;
                for (i = 0; i < 3; i++) {
                    zoid->knockback[i] += scale * delta[i];
                }
            }
            if (owner != 0 && owner->slot == zoid->slot && (u8)owner->slot == Zoid[0].slot && zoid->health != 0) {
                zdVoiceScG(zoid, 14);
            }
            health = zoid->health;
#ifdef ENABLE_DEBUG_MENU
            if (zoid_rt_is_invincible(zoid)) damage = 0;
#endif
            zoid->health = zoid->health - damage;
            if (zoid->health < 0) {
                zoid->health = 0;
            }
#ifdef ZOIDS_PORT64
            if (port_dbg_int("sim_trace") >= 3)
                port_log("SIM contact mount %d %d %d\n", zoid->index, health, zoid->health);
#endif
            if (health != 0 && zoid->health == 0 && owner != 0 && owner->slot != zoid->slot) {
                owner->kills++;
                owner->field_1EF0 += zoid->max_health;
                if (owner->weapon_mount == 19) {
                    owner->field_1EF4 += zoid->max_health;
                }
            }
            if (owner != 0 && weapon->drain != 0 && owner->option_type == 1) {
                owner->option_energy -= 900;
                if (owner->option_energy < 0) {
                    owner->option_energy = 0;
                }
            }
        }
    }
    part_damage = part_damage;
}
#undef Zoid

}
