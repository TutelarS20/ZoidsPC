#include <SDL3/SDL.h>
#include <string.h>
#include "../port.h"
#include "mod_loader.h"
#include "mod_lua.h"
#include "port_game_cmd.h"
#include "port_debug_menu_bridge.h"
#include "lua.h"
#include "lauxlib.h"
#include "lualib.h"

#define MOD_LUA_MAX_SCRIPTS 16
#define MOD_LUA_MEMORY_LIMIT (16u * 1024u * 1024u)

typedef struct ScriptMod {
    char folder[64];
    char name[64];
    char dir[512];
    lua_State *L;
    int dead;
    size_t mem_used;
    long budget_left;
} ScriptMod;

static ScriptMod g_mods[MOD_LUA_MAX_SCRIPTS];
static size_t g_mod_count;
static ScriptMod *g_current;
static PortDbgSnapshot g_snap;
static int g_cmds_this_call;
typedef struct PrevZoid {
    int valid;
    int hp;
    int ammo[PORT_DBG_MAX_MOUNTED_WEAPONS];
} PrevZoid;
static struct {
    PrevZoid zoids[PORT_DBG_MAX_ZOIDS];
    int have_prev;
    unsigned int seq;
} g_prev;

int port_lua_active(void)
{
    for (size_t i = 0; i < g_mod_count; ++i)
        if (g_mods[i].L && !g_mods[i].dead)
            return 1;
    return 0;
}

static void refresh_snap(void)
{
    port_game_snapshot_read(&g_snap);
}

static int checked_zoid_index(lua_State *L, int arg)
{
    lua_Integer i = luaL_checkinteger(L, arg);
    luaL_argcheck(L, i >= 0 && i < PORT_DBG_MAX_ZOIDS, arg, "zoid index out of range");
    return (int)i;
}

static int push_command(lua_State *L, PortGameCmd *cmd)
{
    if (++g_cmds_this_call > 64)
        return luaL_error(L, "command limit exceeded");
    if (!port_game_cmd_push(cmd))
        return 0;
    return 0;
}

static int zoids_is_vs3(lua_State *L)
{
    refresh_snap();
    lua_pushboolean(L, g_snap.is_vs3);
    return 1;
}

static int zoids_in_battle(lua_State *L)
{
    refresh_snap();
    lua_pushboolean(L, g_snap.in_battle);
    return 1;
}

static int zoids_zoid(lua_State *L)
{
    int i = checked_zoid_index(L, 1);
    PortDbgZoidSnap *z;
    int m;
    const char *weapon = "";
    refresh_snap();
    z = &g_snap.zoids[i];
    if (!z->active) {
        lua_pushnil(L);
        return 1;
    }
    for (m = 0; m < z->mounted_count && m < PORT_DBG_MAX_MOUNTED_WEAPONS; ++m) {
        if (z->mounted[m].is_selected) {
            weapon = z->mounted[m].name;
            break;
        }
    }
    lua_newtable(L);
#define ZOID_INT_FIELD(key, value) do { lua_pushinteger(L, (lua_Integer)(value)); lua_setfield(L, -2, key); } while (0)
#define ZOID_NUM_FIELD(key, value) do { lua_pushnumber(L, (lua_Number)(value)); lua_setfield(L, -2, key); } while (0)
    ZOID_INT_FIELD("index", z->index);
    ZOID_INT_FIELD("type", z->type);
    ZOID_INT_FIELD("person", z->person);
    ZOID_INT_FIELD("team", z->team_slot);
    ZOID_INT_FIELD("hp", z->health);
    ZOID_INT_FIELD("hp_max", z->max_health);
    ZOID_INT_FIELD("energy", z->option_energy);
    ZOID_INT_FIELD("energy_max", z->option_energy_max);
    ZOID_INT_FIELD("armor", z->armor);
    ZOID_INT_FIELD("speed", z->speed);
    ZOID_INT_FIELD("turn", z->turn);
    ZOID_NUM_FIELD("x", z->pos[0]);
    ZOID_NUM_FIELD("y", z->pos[1]);
    ZOID_NUM_FIELD("z", z->pos[2]);
    ZOID_NUM_FIELD("heading", z->heading);
    ZOID_INT_FIELD("action", z->action);
    lua_pushstring(L, z->name); lua_setfield(L, -2, "name");
    lua_pushstring(L, weapon); lua_setfield(L, -2, "weapon");
#undef ZOID_INT_FIELD
#undef ZOID_NUM_FIELD
    return 1;
}

static int zoids_zoid_count(lua_State *L)
{
    refresh_snap();
    lua_pushinteger(L, g_snap.active_zoid_count);
    return 1;
}

static int set_stat(lua_State *L, int kind)
{
    PortGameCmd cmd = {0};
    cmd.kind = kind;
    cmd.zoid_idx = checked_zoid_index(L, 1);
    lua_Integer value = luaL_checkinteger(L, 2);
    if (value < 0) value = 0;
    if (value > 99999) value = 99999;
    cmd.i0 = (int)value;
    return push_command(L, &cmd);
}

static int zoids_set_health(lua_State *L) { return set_stat(L, PORT_GAME_CMD_SET_HEALTH); }
static int zoids_set_energy(lua_State *L) { return set_stat(L, PORT_GAME_CMD_SET_ENERGY); }

static int zoids_teleport(lua_State *L)
{
    PortGameCmd cmd = {0};
    cmd.kind = PORT_GAME_CMD_TELEPORT_P1;
    cmd.f[0] = (float)luaL_checknumber(L, 1);
    cmd.f[1] = (float)luaL_checknumber(L, 2);
    cmd.f[2] = (float)luaL_checknumber(L, 3);
    cmd.i0 = 0;
    return push_command(L, &cmd);
}

static int zoids_spawn_effect(lua_State *L)
{
    PortGameCmd cmd = {0};
    cmd.kind = PORT_GAME_CMD_EFFECT_SPAWN;
    cmd.i0 = (int)luaL_checkinteger(L, 1);
    luaL_argcheck(L, cmd.i0 >= 1 && cmd.i0 <= 135, 1, "effect id out of range");
    cmd.i1 = (int)luaL_checkinteger(L, 2);
    /* place_mode: 1 attaches to the Zoid; 2 uses freecam position when active; otherwise ahead of P1. */
    cmd.f[0] = (float)luaL_optnumber(L, 3, 0.0);
    return push_command(L, &cmd);
}

static int zoids_spawn_effect_at(lua_State *L)
{
    PortGameCmd cmd = {0};
    cmd.kind = PORT_GAME_CMD_EFFECT_SPAWN_AT;
    cmd.i0 = (int)luaL_checkinteger(L, 1);
    luaL_argcheck(L, cmd.i0 >= 1 && cmd.i0 <= 135, 1, "effect id out of range");
    for (int i = 0; i < 3; ++i) {
        lua_Number value = luaL_checknumber(L, i + 2);
        luaL_argcheck(L, value == value && value >= -1000000.0 && value <= 1000000.0,
                      i + 2, "coordinate must be finite and within +/-1000000");
        cmd.f[i] = (float)value;
    }
    return push_command(L, &cmd);
}

static int zoids_play_sfx(lua_State *L)
{
    PortGameCmd cmd = {0};
    cmd.kind = PORT_GAME_CMD_SFX_PLAY;
    cmd.i0 = (int)luaL_checkinteger(L, 1);
    luaL_argcheck(L, cmd.i0 >= 0 && cmd.i0 <= 356, 1, "SFX id out of range");
    return push_command(L, &cmd);
}

static int zoids_play_bgm(lua_State *L)
{
    PortGameCmd cmd = {0};
    cmd.kind = PORT_GAME_CMD_BGM_PLAY;
    cmd.i0 = (int)luaL_checkinteger(L, 1);
    luaL_argcheck(L, cmd.i0 >= 0, 1, "BGM id must be nonnegative");
    return push_command(L, &cmd);
}

static int zoids_stop_bgm(lua_State *L)
{
    PortGameCmd cmd = {0};
    cmd.kind = PORT_GAME_CMD_BGM_STOP;
    return push_command(L, &cmd);
}

static int zoids_voice(lua_State *L)
{
    PortGameCmd cmd = {0};
    cmd.kind = PORT_GAME_CMD_VOICE_PLAY;
    cmd.i0 = (int)luaL_checkinteger(L, 1);
    cmd.i1 = (int)luaL_checkinteger(L, 2);
    luaL_argcheck(L, cmd.i0 >= 0 && cmd.i0 <= 255, 1, "voice character out of range");
    luaL_argcheck(L, cmd.i1 >= 0 && cmd.i1 <= 99, 2, "voice id out of range");
    return push_command(L, &cmd);
}

static void *mod_alloc(void *ud, void *ptr, size_t old_size, size_t new_size)
{
    ScriptMod *sm = (ScriptMod *)ud;
    size_t used = sm->mem_used;
    (void)old_size;
    if (new_size == 0) {
        if (ptr) {
            if (used >= old_size)
                used -= old_size;
            else
                used = 0;
            sm->mem_used = used;
        }
        SDL_free(ptr);
        return NULL;
    }
    if (ptr && used >= old_size)
        used -= old_size;
    if (new_size > MOD_LUA_MEMORY_LIMIT || used > MOD_LUA_MEMORY_LIMIT - new_size)
        return NULL;
    void *next = SDL_realloc(ptr, new_size);
    if (next) {
        sm->mem_used = used + new_size;
    }
    return next;
}

static void hook(lua_State *L, lua_Debug *ar)
{
    (void)ar;
    if (g_current && (g_current->budget_left -= 1000) < 0)
        luaL_error(L, "instruction budget exceeded");
}

static int log_values(lua_State *L, const char *folder)
{
    int n = lua_gettop(L);
    char line[2048];
    size_t used = (size_t)SDL_snprintf(line, sizeof(line), "mod %s: ", folder);
    for (int i = 1; i <= n && used < sizeof(line) - 1; ++i) {
        size_t len;
        const char *s = luaL_tolstring(L, i, &len);
        size_t copy = len;
        if (i > 1 && used < sizeof(line) - 1)
            line[used++] = '\t';
        if (copy > sizeof(line) - 1 - used)
            copy = sizeof(line) - 1 - used;
        SDL_memcpy(line + used, s, copy);
        used += copy;
        line[used] = '\0';
        lua_pop(L, 1);
    }
    port_log("%s\n", line);
    return 0;
}

static int mod_print(lua_State *L)
{
    const char *folder = (const char *)lua_touserdata(L, lua_upvalueindex(1));
    return log_values(L, folder ? folder : "?");
}

static int require_mod(lua_State *L)
{
    ScriptMod *sm = (ScriptMod *)lua_touserdata(L, lua_upvalueindex(1));
    size_t len;
    const char *name = luaL_checklstring(L, 1, &len);
    if (!len || SDL_strstr(name, ".."))
        return luaL_error(L, "invalid module name");
    for (size_t i = 0; i < len; ++i) {
        unsigned char c = (unsigned char)name[i];
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '_' || c == '.'))
            return luaL_error(L, "invalid module name");
    }
    lua_getfield(L, LUA_REGISTRYINDEX, "mod_lua_loaded");
    lua_getfield(L, -1, name);
    if (!lua_isnil(L, -1)) {
        lua_remove(L, -2);
        return 1;
    }
    lua_pop(L, 1);

    char rel[512], path[1024];
    SDL_strlcpy(rel, name, sizeof(rel));
    for (char *p = rel; *p; ++p)
        if (*p == '.')
            *p = '/';
    SDL_snprintf(rel + SDL_strlen(rel), sizeof(rel) - SDL_strlen(rel), ".lua");
    SDL_snprintf(path, sizeof(path), "%s/%s", sm->dir, rel);
    size_t size = 0;
    void *data = SDL_LoadFile(path, &size);
    if (!data) {
        lua_pop(L, 1);
        return luaL_error(L, "cannot load module %s: %s", name, SDL_GetError());
    }
    int status = luaL_loadbufferx(L, (const char *)data, size, rel, "t");
    SDL_free(data);
    if (status != LUA_OK) {
        lua_remove(L, -2);
        return lua_error(L);
    }
    lua_call(L, 0, 1);
    if (lua_isnil(L, -1)) {
        lua_pop(L, 1);
        lua_pushboolean(L, 1);
    }
    lua_pushvalue(L, -1);
    lua_setfield(L, -3, name);
    lua_remove(L, -2);
    return 1;
}

static lua_State *make_state(ScriptMod *sm)
{
    lua_State *L = lua_newstate(mod_alloc, sm);
    if (!L)
        return NULL;
    luaL_requiref(L, "_G", luaopen_base, 1); lua_pop(L, 1);
    luaL_requiref(L, LUA_TABLIBNAME, luaopen_table, 1); lua_pop(L, 1);
    luaL_requiref(L, LUA_STRLIBNAME, luaopen_string, 1); lua_pop(L, 1);
    luaL_requiref(L, LUA_MATHLIBNAME, luaopen_math, 1); lua_pop(L, 1);
    luaL_requiref(L, LUA_UTF8LIBNAME, luaopen_utf8, 1); lua_pop(L, 1);
    luaL_requiref(L, LUA_COLIBNAME, luaopen_coroutine, 1); lua_pop(L, 1);
    const char *blocked[] = {"dofile", "loadfile", "load", "loadstring",
                             "collectgarbage", "print", NULL};
    for (int i = 0; blocked[i]; ++i) {
        lua_pushnil(L);
        lua_setglobal(L, blocked[i]);
    }
    lua_newtable(L);
    lua_setfield(L, LUA_REGISTRYINDEX, "mod_lua_loaded");

    lua_pushlightuserdata(L, sm);
    lua_pushcclosure(L, mod_print, 1);
    lua_setglobal(L, "print");
    lua_pushlightuserdata(L, sm);
    lua_pushcclosure(L, require_mod, 1);
    lua_setglobal(L, "require");
    lua_newtable(L);
    lua_pushlightuserdata(L, sm);
    lua_pushcclosure(L, mod_print, 1);
    lua_setfield(L, -2, "log");
    lua_pushcfunction(L, zoids_is_vs3); lua_setfield(L, -2, "is_vs3");
    lua_pushcfunction(L, zoids_in_battle); lua_setfield(L, -2, "in_battle");
    lua_pushcfunction(L, zoids_zoid); lua_setfield(L, -2, "zoid");
    lua_pushcfunction(L, zoids_zoid_count); lua_setfield(L, -2, "zoid_count");
    lua_pushcfunction(L, zoids_set_health); lua_setfield(L, -2, "set_health");
    lua_pushcfunction(L, zoids_set_energy); lua_setfield(L, -2, "set_energy");
    lua_pushcfunction(L, zoids_teleport); lua_setfield(L, -2, "teleport");
    lua_pushcfunction(L, zoids_spawn_effect); lua_setfield(L, -2, "spawn_effect");
    lua_pushcfunction(L, zoids_spawn_effect_at); lua_setfield(L, -2, "spawn_effect_at");
    lua_pushcfunction(L, zoids_play_sfx); lua_setfield(L, -2, "play_sfx");
    lua_pushcfunction(L, zoids_play_bgm); lua_setfield(L, -2, "play_bgm");
    lua_pushcfunction(L, zoids_stop_bgm); lua_setfield(L, -2, "stop_bgm");
    lua_pushcfunction(L, zoids_voice); lua_setfield(L, -2, "voice");
    lua_setglobal(L, "zoids");
    lua_sethook(L, hook, LUA_MASKCOUNT, 1000);
    return L;
}

static void fail_script(ScriptMod *sm, const char *message)
{
    port_log("mod %s: %s\n", sm->folder, message ? message : "Lua error");
    port_mod_script_failed(sm->folder, message ? message : "Lua error");
    sm->dead = 1;
    if (sm->L) {
        lua_close(sm->L);
        sm->L = NULL;
    }
}

static void call_event3(ScriptMod *sm, const char *name, int nargs, double a, double b, double c)
{
    if (sm->dead || !sm->L)
        return;
    lua_State *L = sm->L;
    lua_getglobal(L, name);
    if (!lua_isfunction(L, -1)) {
        lua_pop(L, 1);
        return;
    }
    if (nargs > 0) lua_pushnumber(L, a);
    if (nargs > 1) lua_pushnumber(L, b);
    if (nargs > 2) lua_pushnumber(L, c);
    sm->budget_left = 500000;
    g_cmds_this_call = 0;
    g_current = sm;
    int status = lua_pcall(L, nargs, 0, 0);
    g_current = NULL;
    if (status != LUA_OK) {
        const char *message = lua_tostring(L, -1);
        fail_script(sm, message);
    }
}

static void call_event(ScriptMod *sm, const char *name, int nargs, double a, double b)
{
    call_event3(sm, name, nargs, a, b, 0);
}

/* Attacker attribution is best effort (-1 when unknown); weapons with unlimited
   ammo do not raise on_weapon_fire because their ammo count never decreases. */
static void detect_events(void)
{
    int i, j;
    refresh_snap();
    if (g_prev.have_prev && g_snap.seq == g_prev.seq)
        return;
    if (!g_snap.in_battle) {
        g_prev.have_prev = 0;
        return;
    }
    if (g_prev.have_prev) {
        for (i = 0; i < PORT_DBG_MAX_ZOIDS; ++i) {
            PortDbgZoidSnap *z = &g_snap.zoids[i];
            PrevZoid *prev = &g_prev.zoids[i];
            if (!z->active || !prev->valid)
                continue;
            if (z->health < prev->hp) {
                int attacker = -1;
                for (j = 0; j < g_snap.active_weapon_count && j < PORT_DBG_MAX_WEAPONS; ++j) {
                    int owner = g_snap.weapons[j].owner_zoid;
                    if (owner >= 0 && owner < PORT_DBG_MAX_ZOIDS && owner != i &&
                        g_snap.zoids[owner].active) {
                        if (attacker < 0)
                            attacker = owner;
                        if (g_snap.zoids[owner].team_slot != z->team_slot) {
                            attacker = owner;
                            break;
                        }
                    }
                }
                for (j = 0; j < g_mod_count; ++j)
                    call_event3(&g_mods[j], "on_hit", 3, attacker, i, prev->hp - z->health);
            }
            for (j = 0; j < z->mounted_count && j < PORT_DBG_MAX_MOUNTED_WEAPONS; ++j) {
                if (prev->ammo[j] >= 0 && z->mounted[j].ammo < prev->ammo[j]) {
                    int m;
                    for (m = 0; m < g_mod_count; ++m)
                        call_event3(&g_mods[m], "on_weapon_fire", 2, i, z->mounted[j].mount_index, 0);
                }
            }
        }
    }
    for (i = 0; i < PORT_DBG_MAX_ZOIDS; ++i) {
        PortDbgZoidSnap *z = &g_snap.zoids[i];
        PrevZoid *prev = &g_prev.zoids[i];
        prev->valid = z->active;
        if (z->active) {
            prev->hp = z->health;
            for (j = 0; j < PORT_DBG_MAX_MOUNTED_WEAPONS; ++j)
                prev->ammo[j] = j < z->mounted_count ? z->mounted[j].ammo : -1;
        }
    }
    g_prev.seq = g_snap.seq;
    g_prev.have_prev = 1;
}

static void load_script(const char *folder, const char *name, const char *script_path, void *user)
{
    (void)user;
    if (g_mod_count >= MOD_LUA_MAX_SCRIPTS) {
        port_log("mods: script table full; skipping %s\n", folder);
        return;
    }
    ScriptMod *sm = &g_mods[g_mod_count++];
    SDL_memset(sm, 0, sizeof(*sm));
    SDL_strlcpy(sm->folder, folder, sizeof(sm->folder));
    SDL_strlcpy(sm->name, name, sizeof(sm->name));
    SDL_strlcpy(sm->dir, script_path, sizeof(sm->dir));
    char *slash = SDL_strrchr(sm->dir, '/');
    char *backslash = SDL_strrchr(sm->dir, '\\');
    if (backslash && (!slash || backslash > slash))
        slash = backslash;
    if (slash)
        *slash = '\0';
    sm->L = make_state(sm);
    if (!sm->L) {
        fail_script(sm, "unable to create Lua state (memory limit)");
        return;
    }
    char path[1024];
    SDL_snprintf(path, sizeof(path), "%s/main.lua", sm->dir);
    size_t size = 0;
    void *data = SDL_LoadFile(path, &size);
    if (!data) {
        fail_script(sm, SDL_GetError());
        return;
    }
    int status = luaL_loadbufferx(sm->L, (const char *)data, size, "main.lua", "t");
    SDL_free(data);
    if (status == LUA_OK) {
        sm->budget_left = 5000000;
        g_cmds_this_call = 0;
        g_current = sm;
        status = lua_pcall(sm->L, 0, 0, 0);
        g_current = NULL;
    }
    if (status != LUA_OK)
        fail_script(sm, lua_tostring(sm->L, -1));
}

void port_lua_battle_start(void)
{
    SDL_memset(&g_prev, 0, sizeof(g_prev));
    port_lua_shutdown();
    port_mod_visit_scripts(load_script, NULL);
    for (size_t i = 0; i < g_mod_count; ++i)
        call_event(&g_mods[i], "on_battle_start", 0, 0, 0);
}

void port_lua_frame(float dt)
{
    detect_events();
    for (size_t i = 0; i < g_mod_count; ++i)
        call_event(&g_mods[i], "on_frame", 1, dt, 0);
}

void port_lua_battle_end(int result)
{
    for (size_t i = 0; i < g_mod_count; ++i)
        call_event(&g_mods[i], "on_battle_end", 1, result, 0);
    port_lua_shutdown();
    SDL_memset(&g_prev, 0, sizeof(g_prev));
}

void port_lua_shutdown(void)
{
    g_current = NULL;
    for (size_t i = 0; i < g_mod_count; ++i) {
        if (g_mods[i].L)
            lua_close(g_mods[i].L);
        SDL_memset(&g_mods[i], 0, sizeof(g_mods[i]));
    }
    g_mod_count = 0;
}
