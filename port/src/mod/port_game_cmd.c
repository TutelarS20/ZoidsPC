#include <SDL3/SDL.h>
#include "port_game_cmd.h"

#define GAME_CMD_QUEUE_CAP 64

static SDL_Mutex *g_cmd_lock;
static SDL_AtomicInt g_cmd_count;
static PortGameCmd g_cmd_ring[GAME_CMD_QUEUE_CAP];
static int g_cmd_head;
static int g_cmd_tail;

static SDL_Mutex *cmd_mutex(void)
{
    SDL_Mutex *m = (SDL_Mutex *)SDL_GetAtomicPointer((void **)&g_cmd_lock);
    if (m)
        return m;
    m = SDL_CreateMutex();
    if (!m)
        return NULL;
    if (!SDL_CompareAndSwapAtomicPointer((void **)&g_cmd_lock, NULL, m)) {
        SDL_DestroyMutex(m);
        m = (SDL_Mutex *)SDL_GetAtomicPointer((void **)&g_cmd_lock);
    }
    return m;
}

int port_game_cmd_push(const PortGameCmd *cmd)
{
    SDL_Mutex *m;
    int ok = 0;
    if (!cmd || cmd->kind == PORT_GAME_CMD_NONE || !(m = cmd_mutex()))
        return 0;
    SDL_LockMutex(m);
    if ((g_cmd_tail + 1) % GAME_CMD_QUEUE_CAP != g_cmd_head) {
        g_cmd_ring[g_cmd_tail] = *cmd;
        g_cmd_tail = (g_cmd_tail + 1) % GAME_CMD_QUEUE_CAP;
        SDL_AddAtomicInt(&g_cmd_count, 1);
        ok = 1;
    }
    SDL_UnlockMutex(m);
    return ok;
}

int port_game_cmd_pop(PortGameCmd *out)
{
    SDL_Mutex *m;
    int ok = 0;
    if (!out || SDL_GetAtomicInt(&g_cmd_count) <= 0 || !(m = cmd_mutex()))
        return 0;
    SDL_LockMutex(m);
    if (g_cmd_head != g_cmd_tail) {
        *out = g_cmd_ring[g_cmd_head];
        g_cmd_head = (g_cmd_head + 1) % GAME_CMD_QUEUE_CAP;
        SDL_AddAtomicInt(&g_cmd_count, -1);
        ok = 1;
    }
    SDL_UnlockMutex(m);
    return ok;
}

int port_game_cmd_pending(void)
{
    return SDL_GetAtomicInt(&g_cmd_count) > 0;
}

static int pop_kind(PortGameCmd *out, int kind)
{
    SDL_Mutex *m;
    int ok = 0;
    if (!out || !port_game_cmd_pending() || !(m = cmd_mutex()))
        return 0;
    SDL_LockMutex(m);
    for (int i = g_cmd_head; i != g_cmd_tail; i = (i + 1) % GAME_CMD_QUEUE_CAP) {
        if (g_cmd_ring[i].kind != kind)
            continue;
        *out = g_cmd_ring[i];
        /* Leave debug and other frame commands in their original FIFO order. */
        for (int next = (i + 1) % GAME_CMD_QUEUE_CAP; next != g_cmd_tail;
             i = next, next = (next + 1) % GAME_CMD_QUEUE_CAP)
            g_cmd_ring[i] = g_cmd_ring[next];
        g_cmd_tail = i;
        SDL_AddAtomicInt(&g_cmd_count, -1);
        ok = 1;
        break;
    }
    SDL_UnlockMutex(m);
    return ok;
}

int port_game_cmd_pop_battle_loadout(PortGameCmd *out)
{
    return pop_kind(out, PORT_GAME_CMD_BATTLE_LOADOUT);
}

int port_game_cmd_pop_battle_stat(PortGameCmd *out)
{
    return pop_kind(out, PORT_GAME_CMD_BATTLE_STAT);
}
