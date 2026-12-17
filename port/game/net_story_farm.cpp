extern "C" {
#include "net_story_farm.h"
#include "../src/net_internal.h"
#include "../src/net_zoids_native.h"
#include "../src/port_game.h"
#include "../include/port_host.h"
#include "../../src/ui/ttl_internal.h"

extern GameSaveRecord IveSave[9];
extern void OSReport(const char *, ...);

// A mission grants equipment through its script. Never send a card image,
// settings or a Battle shop catalog. Each PC edits its own working inventory.
}
namespace {
enum { FARM = 0x74, READY = 0x75, STATUS = 0x76, PER_PAGE = 15, PAGES = 3 };
struct Header {
    u32 attempt;
    u8 tag, page, campaign, stage;
};
struct Unit {
    s16 model, parts[10], option, extra[3];
    s8 color, colors[28];
};
struct Hangar { Header header; Unit units[PER_PAGE]; };
struct Stock {
    Header header;
    s32 money;
    s16 pilot, count, parts[450];
    u8 country, slot, models, pilots;
    s8 persons[120];
    s8 flags[50];
};
struct Status { Header header; s16 pilot, model; u32 sequence, ready; };
struct Selection { Header header; s16 pilot, slot; Unit unit; };
static_assert(sizeof(Stock) <= ZOIDS_NET_MAX_PAYLOAD && sizeof(Hangar) <= ZOIDS_NET_MAX_PAYLOAD,
              "Farm page must fit a single datagram");
struct Farm {
    Stock stock;
    Hangar hangar[2];
    unsigned pages, frames;
    Status peer;
    bool open, ready;
    unsigned invalid_until;
    Unit &unit(int index) { return hangar[index / PER_PAGE].units[index % PER_PAGE]; }
};
Farm farm;
Selection previous;
unsigned generation = 1;

template<class T> void send_page(const T &page)
{
    net_send((const u8 *)&page, sizeof page);
}

Unit capture(const GameSaveRecord &s, int slot)
{
    Unit u = {};
    u.model = s.owned_zoids[slot];
    u.color = s.zoid_color[slot];
    u.option = s.zoid_field_119E[slot];
    __builtin_memcpy(u.parts, s.zoid_parts[slot], sizeof u.parts);
    __builtin_memcpy(u.extra, s.zoid_field_11DA[slot], sizeof u.extra);
    __builtin_memcpy(u.colors, s.part_colors[slot], sizeof u.colors);
    return u;
}

bool install(GameSaveRecord &s, int slot, const Unit &u)
{
    if (u.model < 0 || u.model >= 300) return false;
    s.owned_zoids[slot] = u.model;
    s.zoid_color[slot] = u.color;
    s.zoid_field_119E[slot] = u.option;
    __builtin_memcpy(s.zoid_parts[slot], u.parts, sizeof u.parts);
    __builtin_memcpy(s.zoid_field_11DA[slot], u.extra, sizeof u.extra);
    __builtin_memcpy(s.part_colors[slot], u.colors, sizeof u.colors);
    return zoids_native_valid_build(&s, slot);
}

bool project(GameSaveRecord &s)
{
    const Stock &p = farm.stock;
    if (!p.models || p.models > 30 || p.slot >= p.models || !p.pilots ||
        p.pilots > 120 || p.count < 0 || p.count > 450 || p.country > 2 ||
        p.pilot < 0 || p.pilot >= 120) return false;
    s = {};
    s.has_data = 1;
    s.field_1C8C = 4;
    s.stage = s.next_stage = p.header.stage;
    s.country = p.country;
    s.money = p.money;
    s.partner_slot = s.field_15FA = s.field_1602 = -1;
    s.owned_zoid_count = p.models;
    s.owned_part_count = p.count;
    s.person_count = s.field_1688 = s.field_1689 = p.pilots;
    __builtin_memcpy(s.system_flags, p.flags, sizeof p.flags);
    __builtin_memset(s.persons, -1, sizeof s.persons);
    __builtin_memset(s.owned_zoids, -1, sizeof s.owned_zoids);
    __builtin_memset(s.owned_parts, -1, sizeof s.owned_parts);
    __builtin_memset(s.zoid_parts, -1, sizeof s.zoid_parts);
    for (int i = 0; i < p.pilots; ++i) {
        const int id = p.persons[i];
        if (id < 0 || id >= 120) return false;
        s.persons[i] = id;
        s.person_got[id] = 1;
    }
    for (int i = 0; i < p.count; ++i) {
        if (p.parts[i] < 0 || p.parts[i] >= 450) return false;
        s.owned_parts[i] = p.parts[i];
    }
    for (int i = 0; i < p.models; ++i) {
        if (!install(s, i, farm.unit(i))) return false;
        s.zoid_got[s.owned_zoids[i]] = 1;
    }
    s.zoid_slot = p.slot;
    s.field_15F4 = s.owned_zoids[p.slot];
    s.field_1600 = p.pilot;
    return s.person_got[p.pilot] != 0;
}

// Replay changes against the original allocation, using Battle's native
// compatibility and stock checks. Never trust a peer's inventory counts.
bool select_build(GameSaveRecord &s, const Selection &pick)
{
    const int slot = pick.slot;
    if (pick.unit.color < 0) return false;
    if (slot < 0 || slot >= s.owned_zoid_count || pick.pilot < 0 ||
        pick.pilot >= 120 || !s.person_got[pick.pilot] ||
        s.owned_zoids[slot] != pick.unit.model) return false;
    s.zoid_slot = slot;
    s.field_15F4 = pick.unit.model;
    s.field_1600 = pick.pilot;
    const auto &u = pick.unit;
    // Return displaced parts before mounting any replacements so swaps
    // between two compatible points do not depend on traversal order.
    const Unit original = capture(s, slot);
    auto part = [](const Unit &unit, int point) {
        if (point < 8) return unit.parts[point];
        if (point == 8) return unit.option;
        return unit.extra[point - 9];
    };
    for (int i = 0; i < 12; ++i)
        if (part(original, i) > 0 && part(original, i) != part(u, i) &&
            !zoids_native_equip(&s, 0, i, -1)) return false;
    for (int i = 0; i < 12; ++i)
        if (part(u, i) > 0 && part(original, i) != part(u, i) &&
            !zoids_native_equip(&s, 0, i, part(u, i))) return false;
    s.zoid_color[slot] = u.color;
    __builtin_memcpy(s.part_colors[slot], u.colors, sizeof u.colors);
    return zoids_native_valid_build(&s, slot);
}
}

extern "C" {
void story_farm_open(void)
{
    if (net_story_role() != NET_HOST || farm.open) return;
    const auto &s = IveSave[0];
    auto &p = farm.stock;
    p.header = {generation, FARM, 0, (u8)PORT_IS_BL_CAMPAIGN, (u8)s.stage};
    p.country = s.country;
    p.money = s.money;
    p.pilot = s.field_1600;
    p.slot = s.zoid_slot;
    p.models = s.owned_zoid_count;
    p.pilots = s.person_count;
    p.count = s.owned_part_count;
    __builtin_memcpy(p.flags, s.system_flags, sizeof p.flags);
    __builtin_memcpy(p.persons, s.persons, sizeof p.persons);
    __builtin_memcpy(p.parts, s.owned_parts, sizeof p.parts);
    for (int i = 0; i < 2; ++i) {
        farm.hangar[i].header = p.header;
        farm.hangar[i].header.page = i + 1;
    }
    for (int i = 0; i < p.models && i < 30; ++i) farm.unit(i) = capture(s, i);
    farm.open = true;
    OSReport("STORY FARM: host stage=%d models=%d pilots=%d parts=%d pilot=%d country=%d\n",
             s.stage, p.models, p.pilots, p.count, p.pilot, p.country);
    story_farm_publish(false);
}

// A status doubles as receipt for the inventory. Stop sending pages once
// the other Farm is open, including while either side edits a loadout.
void story_farm_publish(bool ready)
{
    if (!farm.open || farm.frames++ % 8) return;
    if (net_story_role() == NET_HOST && !farm.peer.header.attempt) {
        send_page(farm.stock);
        for (auto &page : farm.hangar) send_page(page);
    }
    const auto &s = IveSave[0];
    Status status = {farm.stock.header, s.field_1600, s.field_15F4};
    status.header.tag = STATUS;
    status.sequence = farm.frames;
    status.ready = ready;
    send_page(status);
}

bool story_farm_tick(void)
{
    if (!farm.open) return true;
    story_farm_publish(farm.ready);
    for (int i = 0; i < 16; ++i) {
        u8 data[ZOIDS_NET_MAX_PAYLOAD];
        const int n = net_receive(data, sizeof data);
        if (!n) break;
        if (net_story_peer_left(data, n)) {
            net_story_close_room();
            return false;
        }
        if (n != sizeof(Status)) continue;
        Status peer;
        __builtin_memcpy(&peer, data, sizeof peer);
        if (peer.header.tag == STATUS && peer.header.attempt == generation &&
            peer.header.stage == farm.stock.header.stage && peer.header.campaign == port_campaign &&
            peer.sequence > farm.peer.sequence && peer.ready <= 1 &&
            peer.pilot >= 0 && peer.pilot < 120 && peer.model >= 0 && peer.model < 300)
            farm.peer = peer;
    }
    return true;
}

bool story_farm_set_ready(bool ready)
{
    if (ready && net_story_role() == NET_JOIN) {
        const auto &s = IveSave[0];
        if (s.zoid_slot < 0 || s.zoid_slot >= farm.stock.models) return false;
        Selection pick = {farm.stock.header, s.field_1600, s.zoid_slot, capture(s, s.zoid_slot)};
        pick.header.tag = READY;
        GameSaveRecord draft;
        ZoidsNetLoadout checked;
        if (!project(draft) || !select_build(draft, pick) || !zoids_native_loadout(&draft, 0, &checked)) {
            farm.invalid_until = farm.frames + 180;
            return false;
        }
        previous = pick;
    }
    farm.invalid_until = 0;
    farm.ready = ready;
    // Send the change immediately, then keep repeating the current state.
    farm.frames = (farm.frames + 7) & ~7u;
    story_farm_publish(ready);
    return true;
}

bool story_farm_peer_ready(void) { return farm.peer.ready; }

void port_zoid_name(char *dst, int capacity, int id);
void story_farm_view(PortOnlineFarmState *view)
{
    if (farm.invalid_until > farm.frames) {
        static const char warning[] = "CHECK MISSION EQUIPMENT";
        __builtin_memcpy(view->message, warning, sizeof warning);
    }
    view->local_ready = farm.ready;
    view->player_count = 2;
    view->player = net_story_role() == NET_JOIN;
    const auto &s = IveSave[0];
    for (int i = 0; i < 2; ++i) {
        auto &member = view->members[i];
        const bool local = i == view->player;
        member.ready = local ? farm.ready : farm.peer.ready;
        const char *role = i ? "GUEST" : "HOST";
        __builtin_memcpy(member.name, role, i ? 6 : 5);
        if (!local && !farm.peer.header.attempt) {
            member.pilot_id = -1;
            continue;
        }
        member.pilot_id = local ? s.field_1600 : farm.peer.pilot;
        port_zoid_name(member.model, sizeof member.model, local ? s.field_15F4 : farm.peer.model);
    }
}

bool story_farm_receive(const u8 *data, int length)
{
    Header h;
    if (length < (int)sizeof h) return false;
    __builtin_memcpy(&h, data, sizeof h);
    if (h.attempt != generation || h.tag != FARM || h.page >= PAGES ||
        h.stage >= 100 || h.campaign > 1) return false;
    if (!h.page && length == sizeof(Stock))
        __builtin_memcpy(&farm.stock, data, sizeof(Stock));
    else if (h.page && length == sizeof(Hangar))
        __builtin_memcpy(&farm.hangar[h.page - 1], data, sizeof(Hangar));
    else return false;
    farm.pages |= 1u << h.page;
    if (farm.pages != (1u << PAGES) - 1) return false;
    for (auto &page : farm.hangar)
        if (page.header.stage != farm.stock.header.stage ||
            page.header.campaign != farm.stock.header.campaign) return false;
    port_campaign = h.campaign;
    if (h.campaign && !port_bl_available) port_fatal("Mission Mode: Battle Legends data required");
    GameSaveRecord draft;
    if (!project(draft)) port_fatal("Mission Mode: invalid Farm data");
    if (previous.header.attempt && previous.header.campaign == h.campaign) {
        GameSaveRecord restored = draft;
        if (select_build(restored, previous)) draft = restored;
    }
    IveSave[0] = IveSave[4] = draft;
    farm.open = true;
    OSReport("STORY FARM: join stage=%d models=%d pilots=%d parts=%d\n",
             draft.stage, draft.owned_zoid_count, draft.person_count, draft.owned_part_count);
    return true;
}

int story_guest_country(void) { return farm.stock.country; }

void story_farm_ready(void)
{
    story_farm_publish(true);
    send_page(previous);
}

bool story_farm_accept(const u8 *data, int length, ZoidsNetLoadout *partner)
{
    if (length != sizeof(Selection)) return false;
    Selection pick;
    __builtin_memcpy(&pick, data, sizeof pick);
    if (pick.header.tag != READY || pick.header.attempt != generation ||
        pick.header.campaign != farm.stock.header.campaign ||
        pick.header.stage != farm.stock.header.stage) return false;
    GameSaveRecord draft;
    if (!project(draft) || !select_build(draft, pick) || !zoids_native_loadout(&draft, 0, partner))
        port_fatal("Mission Mode: invalid guest selection");
    OSReport("STORY FARM: accepted pilot=%d model=%d\n", partner->pilot_id, partner->zoid_id);
    return true;
}

void story_farm_reset(void)
{
    farm = {};
    previous = {};
    generation = 1;
}

void story_farm_close(void)
{
    farm = {};
    ++generation;
}
}
