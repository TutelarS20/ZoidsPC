#pragma once

// Block 1 has no private HUD. Its 696-byte tail holds all combatants and
// up to 100 native weapons, addressed by owner and hardpoint, never pointers.
struct ZbEquipment {
    unsigned short energy;
    unsigned char mount_flags; // mount + 1 (5 bits), option active, booster, EX
    unsigned char enemy_smoke;
    unsigned char alpha;
    unsigned char cloak_target; // high two bits for cloak, low six for slot + 1
    unsigned target() const { return cloak_target & 63; }
    unsigned cloak() const { return cloak_target >> 6; }
};

struct ZbWeaponPose {
    unsigned short address; // (owner * 32 + hardpoint) * 8 + animation
    unsigned short part;
    unsigned short frame16; // sixteenths of a frame
    unsigned owner() const { return address >> 8; }
    unsigned point() const { return (address >> 3) & 31; }
    unsigned clip() const { return address & 7; }
};

struct ZbArmament {
    ZbEquipment units[16];
    ZbWeaponPose weapons[100];

    bool valid() const {
        for (const auto &u : units)
            if (u.energy > 32767 || (u.mount_flags & 31) > 20 ||
                u.cloak() > 2 || u.enemy_smoke > 180 || u.target() > 16)
                return false;
        unsigned seen[16] = {};
        for (const auto &w : weapons) {
            if (!w.part) {
                if (w.address || w.frame16) return false;
                continue;
            }
            if (w.owner() >= 16 || w.point() >= 30 || w.clip() > 4 || w.part >= 450 ||
                (seen[w.owner()] & (1u << w.point()))) return false;
            seen[w.owner()] |= 1u << w.point();
        }
        return true;
    }
};
static_assert(sizeof(ZbArmament) == 696);

unsigned zb_ally_smoke(int slot);
void zb_present_ally_smoke(int slot, unsigned timer);
void zb_capture_equipment(ZbArmament *out);
void zb_present_equipment(const ZbArmament *in);
// Shape in world axes relative to the animated head. No native pointers.
struct ZbRibbon {
    unsigned short address, part;
    short delta[12][3];
    bool valid() const { return address < 16 * 30 && part && part < 450; }
};
static_assert(sizeof(ZbRibbon) == 76);

struct ZbRibbons {
    unsigned tick, count;
    ZbRibbon rows[100];
    bool valid() const {
        if (count > 100) return false;
        for (unsigned j = 0; j < count; ++j)
            if (!rows[j].valid() || (j && rows[j-1].address >= rows[j].address)) return false;
        return true;
    }
};
void zb_capture_weapons(ZbArmament *out, ZbRibbons *trails);
void zb_present_weapons(const ZbArmament *in, const ZbRibbons *trails);
