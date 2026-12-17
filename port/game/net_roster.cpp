extern "C" {
#include "../../src/zoid/zoid_internal.h"
#include "../../src/game/battle_control.h"
#include "../src/net_internal.h"
#include "../src/net_rules.h"
#include "../src/paint_style.h"
#include "../src/net_zoids_party.h"
#include "../src/net_squad_garage.h"
#include "net_battle_internal.h"
#include "../src/net_zoids_wire.h"
typedef struct MissionZoidInfo {
    s32 type;
    s16 additional_parts[3];
    s16 health_bonus;
    u8 reserved_0C[0xC];
    s16 weapon_slots[10];
    s16 weapon_parts[10];
    s8 weapon_colors[10];
} MissionZoidInfo;
static const int mission_players[2] = { 0, 1 };
static ZoidsOwnership ownership;
static int zoids_controller_by_slot[ZOIDS_NET_MAX_SLOTS];

static void zoids_fill_entry(GameZoidV2 &entry, const ZoidsNetLoadout &loadout)
{
    entry = {};
    entry.type = (s16)loadout.zoid_id;
    entry.person = (s16)loadout.pilot_id;
    entry.color = (s8)loadout.color;
    entry.option = loadout.option_id == ZOIDS_NET_NO_OPTION ? -1 : (s16)loadout.option_id;
    for (int w = 0; w < 28; ++w) {
        entry.weapons[w] = -1;
        entry.weapon_colors[w] = -1;
    }
    for (int m = 0; m < loadout.mount_count; ++m) {
        entry.weapons[m] = loadout.mounts[m].part_id;
        entry.weapon_colors[m] = (s8)loadout.mounts[m].color_id;
    }
    for (int i = 0; i < 3; ++i) entry.additional_parts[i] = loadout.additional[i];
}

static GameZoidV2 saved_partner;

void story_restore_roster(void) { GameZoid[1] = saved_partner; }

/* Preserve native even ally slots and odd enemy slots. Use the existing
   validated battle loadout codec instead of sending game memory. */
int story_encode_roster(u8 *out, int capacity, unsigned attempt, const ZoidsNetLoadout &guest)
{
    if (capacity < 17 || GameZoid[0].type < 0) return 0;
    saved_partner = GameZoid[1];
    zoids_fill_entry(GameZoid[1], guest);
    int n = 17;
    for (int i = 0; i < 17; ++i) out[i] = !!mgI.units[i].enabled;
    for (int i = 0; i < 5; ++i) {
        if (n >= capacity) return 0;
        const GameZoidV2 &entry = GameZoid[i];
        if (entry.type < 0) { out[n++] = 0; continue; }
        ZoidsNetProposal proposal = {};
        auto &l = proposal.loadout;
        l.zoid_id = entry.type;
        l.pilot_id = entry.person < 0 ? 0 : entry.person;
        l.color = entry.color < 0 ? 0 : entry.color;
        l.option_id = entry.option < 0 ? ZOIDS_NET_NO_OPTION : entry.option;
        l.mount_count = 28;
        for (int j = 0; j < 28; ++j) {
            l.mounts[j].part_id = entry.weapons[j];
            l.mounts[j].color_id = entry.weapon_colors[j];
        }
        for (int j = 0; j < 3; ++j) l.additional[j] = entry.additional_parts[j];
        int size = (int)zoids_proposal_encode(&proposal, attempt, out + n + 1, capacity - n - 1);
        if (!size || size > 255) return 0;
        out[n++] = (u8)size;
        n += size;
    }
    return n;
}

int story_decode_roster(const u8 *in, int length, unsigned attempt)
{
    int n = 17;
    for (int i = 0; i < 16; ++i) GameZoid[i].type = -1;
    for (int i = 0; i < 5; ++i) {
        if (n >= length) return 0;
        int size = in[n++];
        if (!size && i >= 2) continue;
        ZoidsNetProposal proposal = {};
        unsigned generation;
        if (size > length - n || !zoids_proposal_decode(&proposal, &generation, in + n, size) ||
            generation != attempt || proposal.loadout.mount_count != 28) return 0;
        zoids_fill_entry(GameZoid[i], proposal.loadout);
        n += size;
    }
    for (int i = 0; i < 17; ++i)
        if (mgI.units[i].kind == 1) mgI.units[i].enabled = !!in[i];
    return n == length;
}

int zoids_roster_identity_for_slot(unsigned slot)
{
    return slot < ZOIDS_NET_MAX_SLOTS ? ownership.player[slot] : -1;
}

/* Remote humans may be AI-driven replicas. Resolve ownership before the
   offline camera/pad heuristics, including when this machine joined as P2. */
int port_net_paint_owner(int slot)
{
    if (squad_campaign_active() && zoids_lobby_state() == ZOIDS_STATE_LOBBY)
        return PAINT_OWNER_REMOTE + zoids_lobby_player();
    if (zoids_lobby_attempt(nullptr, nullptr)) {
        const int player = zoids_roster_identity_for_slot(slot);
        if (player < 0) return ZOIDS_CPU;
        if (squad_campaign_active()) return PAINT_OWNER_REMOTE + player;
        return player == zoids_lobby_player() ? 0 : PAINT_OWNER_REMOTE;
    }
    if (net_role() != NET_OFF)
        return slot == port_net_mission_player_zoid(net_role()) ? 0 : ZOIDS_CPU;
    return -1;
}

int zoids_roster_slot_for_identity(unsigned identity)
{
    return identity < ZOIDS_PARTY_CAPACITY
        ? ownership.slot[identity] : -1;
}

int zoids_roster_controller_for_slot(unsigned slot)
{
    return slot < ZOIDS_NET_MAX_SLOTS ? zoids_controller_by_slot[slot] : -1;
}

int zoids_prepare_roster(const BattleConfig *config)
{
    if ((zoids_lobby_state() != ZOIDS_STATE_PREPARING &&
         !net_zoids_arena_active()) || !zoids_config_validate(config))
        return 0;

    ZoidsOwnership next;
    zoids_ownership_reset(&next);
    for (unsigned i = 0; i < config->roster_count; ++i) {
        const auto &entry = config->roster[i];
        if (i < zoids_config_players(config) && !zoids_ownership_bind(&next, i, entry.slot))
            return 0;
    }
    ownership = next;
    for (int i = 0; i < ZOIDS_NET_MAX_SLOTS; ++i) {
        GameZoidV2 &entry = GameZoid[i];
        entry = {};
        entry.type = -1;
        zoids_controller_by_slot[i] = -1;
    }

    for (unsigned i = 0; i < config->roster_count; ++i) {
        const ZoidsNetRosterEntry &source = config->roster[i];
        zoids_controller_by_slot[source.slot] = source.controller;
        if (source.spawn_kind != ZOIDS_SPAWN_MAP)
            zoids_fill_entry(GameZoid[source.slot], source.loadout);
        if (source.controller == ZOIDS_CPU) continue;
        const unsigned identity = ownership.player[source.slot];
        GameZoidV2 &entry = GameZoid[source.slot];
        OSReport("ZOIDS BATTLE: roster slot=%u identity=%u model=%d pilot=%d "
                 "weapons=%d/%d color=%d option=%d additional=%d/%d/%d\n",
                 source.slot, identity, entry.type, entry.person, entry.weapons[0],
                 entry.weapons[1], entry.color, entry.option, entry.additional_parts[0],
                 entry.additional_parts[1], entry.additional_parts[2]);
    }
    return 1;
}

int port_net_mission_player_zoid(int role)
{
    if (net_story_role() && role == NET_JOIN) return 2;
    return role == NET_HOST ? mission_players[0] :
           role == NET_JOIN ? mission_players[1] : -1;
}
void net_prepare_roster(void)
{
    static_assert(sizeof(GameZoidV2)==0x66, "VS III runtime roster stride");
    for (int i = 0; i < 16; ++i) GameZoid[i].type = -1;
    /* M021's first local player is the GameZoid lead; the second is its
       enabled type-1 MapUnit. Two GameZoid entries duplicate the mission unit. */
    const int count = net_mission() ? 1 : net_coop() ? 4 : 2;
    for (int i = 0; i < count; ++i) {
        GameZoidV2 &entry = GameZoid[net_mission() || net_coop() ? i : i * 5];
        entry = {};
        entry.type = net_mission() ? 63 : NET_FIGHTER;
        entry.person = i;
        for (int i = 0; i < 28; ++i) entry.weapons[i] = -1;
        if (net_mission() && i == 0) {
            /* The campaign MapUnit loadout is the authoritative BL loadout.
               Mirror its slot/part pairs into the GameZoid lead record. */
            MissionZoidInfo *info = (MissionZoidInfo *)&mgI.units[2].info;
            int copied = 0;
            for (int j = 0; j < 10; ++j) {
                int slot = info->weapon_slots[j];
                if (slot >= 0 && slot < 28 && info->weapon_parts[j] > 0) {
                    entry.weapons[slot] = info->weapon_parts[j];
                    entry.weapon_colors[slot] = info->weapon_colors[j];
                    ++copied;
                }
            }
            OSReport("LAN: M021 GameZoid[0] loadout source=MapUnit[2] count=%d "
                     "slots0..5=%d/%d/%d/%d/%d/%d\n",
                     copied, entry.weapons[0], entry.weapons[1],
                     entry.weapons[2], entry.weapons[3],
                     entry.weapons[4], entry.weapons[5]);
        }
        if (!net_mission()) {
            entry.weapons[0] = NET_CANNON;
            entry.weapons[1] = NET_MISSILE;
        }
        const bool rival = !net_mission() && net_coop() && i >= 2;
        *(s16 *)entry.pad_5A = rival ? 1 : 0;
        if (!net_mission() && net_coop()) battle_set_cpu_seat(i, rival);
        entry.option = -1;
        for (int i = 0; i < 3; ++i) entry.additional_parts[i] = -1;
    }
    if (net_mission())
        OSReport("LAN: mission roster ready: one GameZoid lead plus MapUnit co-op human\n");
    else if (net_coop())
        OSReport("LAN: coop roster ready: active=4, Shield Liger=4, cannon/missile=4, human=2 (team 0), AI=2 (team 1)\n");
}
}
