#include <SDL3/SDL.h>
#include <string.h>
#include "port.h"
#include "port_host.h"
#include "config_file.h"
#include "net_internal.h"
#include "net_zoids_wire.h"
#include "net_zoids_native.h"
#include "net_squad_profile.h"
#include "net_zoids_pilots.h"
#include "net_squad_stock.h"
#include "../../include/zoids_battle_starters.h"

_Static_assert((int)SQUAD_NAME_BYTES == (int)ZOIDS_WIRE_SQUAD_NAME, "squad nickname wire size");

// Only pre-v6 saves and old INI files used indices into a curated list.
unsigned squad_legacy_model(unsigned index)
{
    static const uint16_t legacy[] = {VS3_STARTING_ZOIDS, 44, 64, 63, 18, 23, 27, 34, 52, 56, 59, 65, 68, 74, 86};
    return index < SDL_arraysize(legacy) ? legacy[index] : STOCK_MODELS;
}

static const struct {
    const char *name;
    uint8_t rgb[3];
} finishes[] = {{"WORKSHOP", {0}},          {"FACTORY", {0}},          {"CRIMSON", {185, 28, 38}},
                {"COBALT", {31, 90, 190}},  {"JADE", {18, 146, 106}},  {"GOLD", {222, 153, 53}},
                {"GRAPHITE", {59, 62, 70}}, {"IVORY", {224, 221, 202}}};
const char *squad_finish(unsigned i) { return finishes[i].name; }

static int valid_name(const char *s)
{
    if (!*s || !memchr(s, 0, SQUAD_NAME_BYTES)) return 0;
    int visible = 0;
    for (; *s; ++s) {
        if ((unsigned char)*s < 32 || strchr("[]=;#%", *s)) return 0;
        if (*s != ' ') visible = 1;
    }
    return visible;
}

static void preference(const char *key, const char *value, void *ptr)
{
    SquadProfile *p = ptr;
    if (!strcmp(key, "name") && SDL_strlen(value) < sizeof p->name && valid_name(value))
        SDL_strlcpy(p->name, value, sizeof p->name);
    if (!strcmp(key, "pilot_id") && zoids_pilot_allowed(squad_catalog(), SDL_atoi(value)))
        p->pilot = SDL_atoi(value);
    if (!strcmp(key, "model")) {
        static const uint8_t legacy[] = {4, 5, 6, 2, 0, 1, 3};
        unsigned index = SDL_atoi(value);
        p->model = squad_legacy_model(index < SDL_arraysize(legacy) ? legacy[index] : index);
    }
    if (!strcmp(key, "model_id")) {
        unsigned index = SDL_atoi(value);
        if (index < STOCK_MODELS) p->model = index;
    }
    if (!strcmp(key, "finish") && (unsigned)SDL_atoi(value) < SDL_arraysize(finishes))
        p->finish = SDL_atoi(value);
}

static void save_preferences(const SquadProfile *p)
{
    char model[12], finish[12], pilot[12];
    SDL_snprintf(pilot, sizeof pilot, "%u", p->pilot);
    SDL_snprintf(model, sizeof model, "%d", p->model);
    SDL_snprintf(finish, sizeof finish, "%u", p->finish);
    const PortIniEntry entries[] = {{"name", p->name}, {"model_id", model}, {"finish", finish},
                                    {"pilot_id", pilot}};
    port_ini_save_section(port_config_ini_path(), "[squad]", entries, SDL_arraysize(entries), port_log);
}

static void paint(SquadProfile *p)
{
    PaintStyle *style = &p->style;
    memset(style, 0, sizeof *style);
    if (p->finish == 1) return;
    port_paint_export(port_paint_model_for_type(p->model), style);
    if (!p->finish) return;
    port_paint_base(port_paint_model_for_type(p->model), p->build.loadout.color, style);
    if (!style->enabled) return;
    for (int i = 0; i < 2; ++i) {
        for (int c = 0; c < 3; ++c)
            style->color[i][c] = finishes[p->finish].rgb[c] * (i ? 3 : 4) / 4;
        style->color[i][3] = 60;
        style->rough[i] = 115;
    }
}

static int install(SquadProfile *dst, unsigned seat, SquadProfile *p)
{
    if (p->model >= STOCK_MODELS || p->finish >= SDL_arraysize(finishes) || !valid_name(p->name) ||
        p->style.enabled > 1 || p->style.visor_mode > 2)
        return 0;
    const int id = p->model;
    if (!zoids_pilot_allowed(squad_catalog(), p->pilot) ||
        !zoids_factory_loadout(id, p->pilot, &p->build.loadout)) return 0;
    if (seat == (unsigned)zoids_lobby_player()) paint(p);
    *dst = *p;
    squad_sync_build(seat);
    port_paint_seat(seat, port_paint_model_for_type(id), &p->style);
    port_log("SQUAD: seat=%u name=%s model=%d paint=%s enabled=%d gen=%u pilot=%u\n", seat, p->name, id,
             squad_finish(p->finish), p->style.enabled, p->generation, p->pilot);
    return 1;
}

void squad_profile_refresh_paint(SquadProfile *p, unsigned seat)
{
    if (!p->generation) return;
    if (seat == (unsigned)zoids_lobby_player()) {
        PaintStyle before = p->style;
        paint(p);
        if (memcmp(&before, &p->style, sizeof before)) {
            ++p->generation;
            squad_sync_build(seat);
        }
    }
    port_paint_seat(seat, port_paint_model_for_type(p->model), &p->style);
}

int squad_profile_edit(SquadProfile *p, unsigned seat, SquadEdit edit, unsigned item)
{
    SquadProfile next = *p;
    if (edit == SQUAD_INITIALIZE) {
        next.model = stock_starter(seat);
        next.pilot = zoids_pilot_for_seat(seat);
        SDL_snprintf(next.name, sizeof next.name, "PLAYER %u", seat + 1);
        port_ini_load_section(port_config_ini_path(), "[squad]", preference, &next);
        if (!squad_available(next.model)) next.model = stock_starter(seat);
    } else {
        switch (edit) {
        case SQUAD_WORKSHOP:
            next.finish = 0;
            break;
        case SQUAD_COLOR:
            if (item / 128 >= SQUAD_COLOR_POINTS || item % 128 >= 26) return 0;
            next.colors[item / 128] = 1 + item % 128;
            if (item / 128 == 8) next.finish = 1;
            break;
        case SQUAD_SELECT:
            if (!squad_available(item)) return 0;
            next.model = item;
            break;
        case SQUAD_PILOT:
            if (!zoids_pilot_allowed(squad_catalog(), item)) return 0;
            next.pilot = item;
            break;
        default:
            return 0;
        }
    }
    if (next.model != p->model) memset(next.colors, 0, sizeof next.colors);
    ++next.generation;
    if (!install(p, seat, &next)) return 0;
    if (edit != SQUAD_INITIALIZE) save_preferences(p);
    return 1;
}

// Profiles select the base model. The host publishes purchased equipment separately.
void squad_profile_send(const SquadProfile *p, unsigned seat)
{
    uint8_t wire[SQUAD_PROFILE_BYTES] = {seat, 0, p->finish, p->pilot};
    zoids_put16(wire + SQUAD_PROFILE_MODEL, p->model);
    zoids_put32(wire + 4, p->generation);
    memcpy(wire + 8, p->name, sizeof p->name);
    memcpy(wire + 8 + sizeof p->name, &p->style, sizeof p->style);
    memcpy(wire + SQUAD_PROFILE_MODEL - sizeof p->colors, p->colors, sizeof p->colors);
    net_menu_session_send(wire, sizeof wire, ZOIDS_MSG_SQUAD_PROFILE);
}

int squad_profile_receive(SquadProfile *dst, unsigned seat, const uint8_t *wire)
{
    uint32_t generation = zoids_get32(wire + 4);
    if (!generation || generation <= dst->generation) return 0;
    SquadProfile p = {.generation = generation, .model = zoids_get16(wire + SQUAD_PROFILE_MODEL), .finish = wire[2], .pilot = wire[3]};
    memcpy(p.name, wire + 8, sizeof p.name);
    memcpy(&p.style, wire + 8 + sizeof p.name, sizeof p.style);
    memcpy(p.colors, wire + SQUAD_PROFILE_MODEL - sizeof p.colors, sizeof p.colors);
    for (unsigned i = 0; i < SQUAD_COLOR_POINTS; ++i)
        if (p.colors[i] > 26) return 0;
    return install(dst, seat, &p);
}
