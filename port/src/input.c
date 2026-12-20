/* Host input: GameCube controllers 1-4.
   - Controller 1: keyboard + the first gamepad + scripted presses (--input), merged.
   - Controllers 2-4: further gamepads, in the order they are connected.
   Without a window (--headless) only controller 1 exists, with the scripted presses.

   Keyboard (physical key positions, any layout; the defaults below):
     stick W A S D    C-stick I J K L    D-pad arrows
     A Space   B Left Shift   X R   Y T   Z F   L Q   R E   START Enter
   Gamepads (SDL's Xbox-style names, like Dolphin's defaults): south A, west B, east X,
   north Y, right shoulder Z, left shoulder Z, triggers L / R (analog; digital past 85%),
   start START, d-pad, sticks.

   The eight actions (A B X Y Z L R START) are configurable: the OPTION screen's CONTROLS
   section takes one press per action, and zoids_pc.ini's [controls] holds the same bindings
   plus the button icons' style (auto = the controller in use, xbox, playstation, switch,
   gamecube, keyboard). The d-pad and the sticks stay fixed.

   --input "A@300,START@600+10,DOWN@700": press a button at a frame (counted in controller-1
   reads, about one per game frame) for 4 frames, or for +N frames; /P repeats the press every P
   reads from then on ("A@300/120": A at 300, 420, 540, ...). Buttons: A B X Y Z L R
   START UP DOWN LEFT RIGHT. STICK_UP holds the analog stick forward;
   CSTICK_RIGHT holds the C-stick right. */
#ifdef __ANDROID__
#include "../ui/android_touch.h"
#endif
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL3/SDL.h>

#include "port.h"
#include "port_debug.h"
#include "port_game.h"
#include "port_main_menu.h"
#include "port_host.h"
#ifdef ENABLE_DEBUG_MENU
#include "port_debug_menu_bridge.h"
#endif

typedef struct ScriptPress {
    unsigned short buttons;
    signed char stick_y, substick_x;
    long frame, length, period;
} ScriptPress;

static ScriptPress presses[256];
static int press_count;
static int parsed;
static long reads;

/* ---- debug-server input (port/src/debug_server.c) --------------------------------------
   Presses queued at the current read cover reads start..start+frames-1; the held buttons and
   the held stick override keyboard/gamepad. Shared with the server thread: its own mutex. */
typedef struct DebugPress {
    unsigned short buttons;
    long start; /* the read it first applies at */
    int frames; /* how many reads it lasts (0: empty slot) */
} DebugPress;

typedef struct {
    unsigned short buttons;
    int has_stick;
    signed char x, y;
    int has_cstick;
    signed char cx, cy;
} DebugHold;

#define DEBUG_PRESS_SLOTS 16
static DebugPress dbg_presses[DEBUG_PRESS_SLOTS];
static int dbg_press_next;
static DebugHold dbg_hold;
static SDL_Mutex *dbg_lock;

static SDL_Mutex *debug_lock(void)
{
    SDL_Mutex *m = (SDL_Mutex *)SDL_GetAtomicPointer((void **)&dbg_lock);
    if (m)
        return m;
    m = SDL_CreateMutex();
    if (!m)
        return NULL;
    if (!SDL_CompareAndSwapAtomicPointer((void **)&dbg_lock, NULL, m)) {
        SDL_DestroyMutex(m);
        m = (SDL_Mutex *)SDL_GetAtomicPointer((void **)&dbg_lock);
    }
    return m;
}

static unsigned short button_bits(const char *name, size_t n)
{
    static const struct { const char *name; unsigned short bits; } table[] = {
        {"LEFT", 0x1}, {"RIGHT", 0x2}, {"DOWN", 0x4}, {"UP", 0x8}, {"Z", 0x10}, {"R", 0x20}, {"L", 0x40},
        {"A", 0x100}, {"B", 0x200}, {"X", 0x400}, {"Y", 0x800}, {"START", 0x1000}};
    for (size_t i = 0; i < sizeof table / sizeof table[0]; i++)
        if (strlen(table[i].name) == n && !strncmp(table[i].name, name, n))
            return table[i].bits;
    port_log("input: unknown button '%.*s'\n", (int)n, name);
    return 0;
}

/* for the debug server: the button bits of one name, and the controller-1 read count */
unsigned short port_input_button_bits(const char *name, size_t n) { return button_bits(name, n); }
long port_input_reads(void) { return reads; }

static void parse_script(void)
{
    parsed = 1;
    const char *s = g_port.input_script;
    while (s && *s && press_count < (int)(sizeof presses / sizeof presses[0])) {
        const char *at = strchr(s, '@');
        if (!at)
            break;
        ScriptPress *p = &presses[press_count++];
        if (at - s == sizeof "STICK_UP" - 1 && !strncmp(s, "STICK_UP", sizeof "STICK_UP" - 1))
            p->stick_y = 80;
        else if (at - s == sizeof "CSTICK_RIGHT" - 1 && !strncmp(s, "CSTICK_RIGHT", sizeof "CSTICK_RIGHT" - 1))
            p->substick_x = 80;
        else
            p->buttons = button_bits(s, (size_t)(at - s));
        char *end;
        p->frame = strtol(at + 1, &end, 10);
        p->length = 4;
        p->period = 0;
        for (;;) {
            if (*end == '+')
                p->length = strtol(end + 1, &end, 10);
            else if (*end == '/')
                p->period = strtol(end + 1, &end, 10);
            else
                break;
        }
        s = (*end == ',') ? end + 1 : NULL;
    }
}

/* ---- the bindings ------------------------------------------------------------------------ */
/* One entry per action (0 A, 1 B, 2 X, 3 Y, 4 Z, 5 L, 6 R, 7 START): an SDL_GamepadButton,
   PORT_PAD_LT / PORT_PAD_RT for the analog triggers, or -1 none; an SDL_Scancode, or 0 none.
   The defaults below are the classic layout; zoids_pc.ini [controls] and the OPTION screen's
   CONTROLS section change them. The interface thread reads the tables: a small lock. */
static int pad_bind[8] = {
    SDL_GAMEPAD_BUTTON_SOUTH, SDL_GAMEPAD_BUTTON_WEST,        SDL_GAMEPAD_BUTTON_EAST,
    SDL_GAMEPAD_BUTTON_NORTH, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, PORT_PAD_LT,
    PORT_PAD_RT,              SDL_GAMEPAD_BUTTON_START};
static int key_bind[8] = {
    SDL_SCANCODE_SPACE, SDL_SCANCODE_LSHIFT, SDL_SCANCODE_R, SDL_SCANCODE_T,
    SDL_SCANCODE_F,     SDL_SCANCODE_Q,      SDL_SCANCODE_E, SDL_SCANCODE_RETURN};

static SDL_Mutex *binds_lock;

/* what controller 1 was last used with, for the auto icon style */
#define DEVICE_PAD 0
#define DEVICE_KEYBOARD 1
static int last_device = DEVICE_PAD;
static SDL_AtomicInt last_pad_tick;

int port_pad_recent(void)
{
    const Uint32 last = (Uint32)SDL_GetAtomicInt(&last_pad_tick);
    return last && (Uint32)SDL_GetTicks() - last < 500;
}

static SDL_Mutex *bind_lock(void)
{
    SDL_Mutex *m = (SDL_Mutex *)SDL_GetAtomicPointer((void **)&binds_lock);
    if (m)
        return m;
    m = SDL_CreateMutex();
    if (!m)
        return NULL;
    if (!SDL_CompareAndSwapAtomicPointer((void **)&binds_lock, NULL, m)) {
        SDL_DestroyMutex(m);
        m = (SDL_Mutex *)SDL_GetAtomicPointer((void **)&binds_lock);
    }
    return m;
}

/* ---- gamepads ---------------------------------------------------------------------------- */
static SDL_Gamepad *pads[4]; /* by GameCube controller number */

static int sdl_input(void) { return !g_port.headless; }

static SDL_AtomicInt debug_kill_key;
static SDL_AtomicInt preview_held;

int port_input_preview_held(void)
{
    return SDL_GetAtomicInt(&preview_held);
}

int port_debug_take_kill_key(void)
{
    return SDL_SetAtomicInt(&debug_kill_key, 0);
}

/* controllers are opened and closed by the window (main thread) and read by the game's
   thread: both hold SDL's joystick lock */
static void input_event(const SDL_Event *ev);

void port_input_event(const void *event)
{
    SDL_LockJoysticks();
    input_event(event);
    SDL_UnlockJoysticks();
}

static void input_event(const SDL_Event *ev)
{
    if (ev->type == SDL_EVENT_KEY_DOWN && !ev->key.repeat &&
        ev->key.scancode == SDL_SCANCODE_F8 && port_debug_kill_key_enabled &&
        port_input_listening() < 0) {
        SDL_SetAtomicInt(&debug_kill_key, 1);
    } else if (ev->type == SDL_EVENT_GAMEPAD_ADDED) {
        for (int i = 0; i < 4; i++)
            if (pads[i] && SDL_GetGamepadID(pads[i]) == ev->gdevice.which)
                return;
        for (int i = 0; i < 4; i++)
            if (!pads[i]) {
                pads[i] = SDL_OpenGamepad(ev->gdevice.which);
                if (pads[i])
                    port_log("input: controller %d is %s\n", i + 1, SDL_GetGamepadName(pads[i]));
                return;
            }
    } else if (ev->type == SDL_EVENT_GAMEPAD_REMOVED) {
        for (int i = 0; i < 4; i++)
            if (pads[i] && SDL_GetGamepadID(pads[i]) == ev->gdevice.which) {
                port_log("input: controller %d disconnected\n", i + 1);
                SDL_CloseGamepad(pads[i]);
                pads[i] = NULL;
            }
    }
}

/* SDL axis (-32768..32767, y down) to a GameCube stick value (about -100..100, y up) */
static signed char stick(Sint16 v, int flip)
{
    int x = flip ? -(int)v : v;
    if (x > -4000 && x < 4000) /* dead zone */
        return 0;
    x = x * 100 / 32767;
    return (signed char)(x < -100 ? -100 : x > 100 ? 100 : x);
}

static void read_gamepad(SDL_Gamepad *g, PortPad *pad, int track)
{
    /* the actions' GameCube buttons, in the tables' order */
    static const unsigned short bits[8] = {0x100, 0x200, 0x400, 0x800, 0x10, 0x40, 0x20, 0x1000};
    static const struct { SDL_GamepadButton b; unsigned short bits; } dpad[] = {
        {SDL_GAMEPAD_BUTTON_DPAD_LEFT, 0x1}, {SDL_GAMEPAD_BUTTON_DPAD_RIGHT, 0x2},
        {SDL_GAMEPAD_BUTTON_DPAD_DOWN, 0x4}, {SDL_GAMEPAD_BUTTON_DPAD_UP, 0x8},
    };
    SDL_Mutex *m = bind_lock();
    if (m)
        SDL_LockMutex(m);
    int shoulder_z = 1; /* left shoulder was also Z before the bindings existed */
    for (int i = 0; i < 8; i++) {
        int b = pad_bind[i];
        if (b == SDL_GAMEPAD_BUTTON_LEFT_SHOULDER)
            shoulder_z = 0;
        if (track && port_menu_scene_active() &&
            (b == SDL_GAMEPAD_BUTTON_LEFT_SHOULDER || b == SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER))
            continue; /* scene shoulders are tab navigation, not rebound actions */
        if (b < 0 || b == PORT_PAD_LT || b == PORT_PAD_RT)
            continue; /* none, or the analog trigger handled below */
        if (SDL_GetGamepadButton(g, (SDL_GamepadButton)b)) {
            pad->buttons |= bits[i];
            if (i == 5) /* L on a button: it pulls fully */
                pad->trigger_l = 255;
            if (i == 6)
                pad->trigger_r = 255;
        }
    }
    if (shoulder_z && !(track && port_menu_scene_active()) && SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER))
        pad->buttons |= 0x10;
    if (pad_bind[5] == PORT_PAD_LT) { /* the analog trigger, digital past 85% */
        int l = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) * 255 / 32767;
        if (l > pad->trigger_l)
            pad->trigger_l = (unsigned char)l;
        if (l > 216)
            pad->buttons |= 0x40;
    }
    if (pad_bind[6] == PORT_PAD_RT) {
        int r = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) * 255 / 32767;
        if (r > pad->trigger_r)
            pad->trigger_r = (unsigned char)r;
        if (r > 216)
            pad->buttons |= 0x20;
    }
    if (track) { /* controller 1 was used with the pad: the auto icons follow it */
        int used = 0;
        for (int i = 0; i < SDL_GAMEPAD_BUTTON_COUNT && !used; i++)
            used = SDL_GetGamepadButton(g, (SDL_GamepadButton)i);
        if (SDL_abs(SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFTX)) > 4000 ||
            SDL_abs(SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFTY)) > 4000 ||
            SDL_abs(SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_RIGHTX)) > 4000 ||
            SDL_abs(SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_RIGHTY)) > 4000 ||
            SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > 16384 ||
            SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) > 16384)
            used = 1;
        if (used) {
            last_device = DEVICE_PAD;
            SDL_SetAtomicInt(&last_pad_tick, (int)SDL_GetTicks());
        }
    }
    if (m)
        SDL_UnlockMutex(m);
    for (size_t i = 0; i < sizeof dpad / sizeof dpad[0]; i++)
        if (SDL_GetGamepadButton(g, dpad[i].b))
            pad->buttons |= dpad[i].bits;
    signed char v;
    if ((v = stick(SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFTX), 0)))
        pad->stick_x = v;
    if ((v = stick(SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFTY), 1)))
        pad->stick_y = v;
    if ((v = stick(SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_RIGHTX), 0)))
        pad->substick_x = v;
    if ((v = stick(SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_RIGHTY), 1)))
        pad->substick_y = v;
}

/* ---- keyboard ---------------------------------------------------------------------------- */
static void read_keyboard(PortPad *pad)
{
    /* the actions' GameCube buttons, in the tables' order */
    static const unsigned short bits[8] = {0x100, 0x200, 0x400, 0x800, 0x10, 0x40, 0x20, 0x1000};
    const bool *keys = SDL_GetKeyboardState(NULL);
    if (keys[SDL_SCANCODE_LALT] || keys[SDL_SCANCODE_RALT])
        return; /* Alt+Enter is fullscreen, not START */
    SDL_Mutex *lock = bind_lock(); /* m below is the stick's deflection */
    if (lock)
        SDL_LockMutex(lock);
    for (int i = 0; i < 8; i++)
        if (key_bind[i] && keys[key_bind[i]] &&
            !(port_menu_scene_active() && (key_bind[i] == SDL_SCANCODE_Q || key_bind[i] == SDL_SCANCODE_E)))
            pad->buttons |= bits[i];
    if (pad->buttons & 0x40)
        pad->trigger_l = 255;
    if (pad->buttons & 0x20)
        pad->trigger_r = 255;
    if (keys[SDL_SCANCODE_LEFT] || keys[SDL_SCANCODE_RIGHT] || keys[SDL_SCANCODE_DOWN] ||
        keys[SDL_SCANCODE_UP] || keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_A] ||
        keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_I] ||
        keys[SDL_SCANCODE_J] || keys[SDL_SCANCODE_K] || keys[SDL_SCANCODE_L])
        last_device = DEVICE_KEYBOARD; /* the auto icons follow the keyboard */
    for (int i = 0; i < 8; i++)
        if (key_bind[i] && keys[key_bind[i]])
            last_device = DEVICE_KEYBOARD;
    if (lock)
        SDL_UnlockMutex(lock);
    /* digital stick: full deflection, diagonals on the GameCube's octagonal gate */
    int x = keys[SDL_SCANCODE_D] - keys[SDL_SCANCODE_A], y = keys[SDL_SCANCODE_W] - keys[SDL_SCANCODE_S];
    int m = (x && y) ? 72 : 100;
    if (x || y)
        pad->stick_x = (signed char)(x * m), pad->stick_y = (signed char)(y * m);
    x = keys[SDL_SCANCODE_L] - keys[SDL_SCANCODE_J], y = keys[SDL_SCANCODE_I] - keys[SDL_SCANCODE_K];
    m = (x && y) ? 72 : 100;
    if (x || y)
        pad->substick_x = (signed char)(x * m), pad->substick_y = (signed char)(y * m);
}

/* ---- binding capture ---------------------------------------------------------------------- */
/* The OPTION screen's CONTROLS section asks for one press per action: port_input_listen starts
   it, controller 1's reads then give the game nothing (the press must not act in the menu),
   everything has to go up once, and the first key or pad input down afterwards is the new
   binding. When the capture ends (or is cancelled) controller 1 stays blank until every key,
   pad button and trigger is up again, so the press that was captured does not reach the menu.
   Escape cancels, 8 seconds without input cancel too. The interface thread starts and polls
   this: the tables' lock covers it all. */

static int listen_action = -1; /* the action waiting for a press, -1 none */
static int listen_released;    /* every input was up once since it started */
static Uint32 listen_deadline; /* the 8-second limit */
static int listen_drain;       /* a capture just ended: controller 1 stays blank until all is up */

void port_input_listen(int action)
{
    SDL_Mutex *m = bind_lock();
    if (m)
        SDL_LockMutex(m);
    if (action >= 0 && action < 8) {
        listen_action = action;
        listen_released = 0;
        listen_deadline = SDL_GetTicks() + 8000;
    }
    if (m)
        SDL_UnlockMutex(m);
}

int port_input_listening(void)
{
    SDL_Mutex *m = bind_lock();
    if (m)
        SDL_LockMutex(m);
    int action = listen_action;
    if (m)
        SDL_UnlockMutex(m);
    return action;
}

/* the new input in, the action's previous one out to whoever had it (a swap) */
static void listen_bind(int action, int input, int pad)
{
    int *bind = pad ? &pad_bind[action] : &key_bind[action];
    int old = *bind;
    for (int i = 0; i < 8; i++) {
        int *other = pad ? &pad_bind[i] : &key_bind[i];
        if (i != action && *other == input)
            *other = old;
    }
    *bind = input;
}

/* any key, pad button or trigger of controller 1 down (for the drain after a capture) */
static int listen_any_down(void)
{
    const bool *keys = SDL_GetKeyboardState(NULL);
    SDL_Gamepad *g = pads[0];

    if (keys)
        for (int s = 0; s < SDL_SCANCODE_COUNT; s++)
            if (keys[s])
                return 1;
    if (g) {
        for (int i = 0; i < SDL_GAMEPAD_BUTTON_COUNT; i++)
            if (SDL_GetGamepadButton(g, (SDL_GamepadButton)i))
                return 1;
        if (SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > 16384 ||
            SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) > 16384)
            return 1;
    }
    return 0;
}

/* from controller 1's read; 1 when the read belongs to the capture (the game sees nothing) */
static int listen_update(void)
{
    const bool *keys;
    SDL_Gamepad *g;
    SDL_Mutex *m;
    int action, key = -1, pb = -1;

    m = bind_lock();
    if (m)
        SDL_LockMutex(m);
    action = listen_action;
    if (action >= 0 && sdl_input()) {
        if (SDL_GetTicks() > listen_deadline) {
            listen_action = -1; /* nothing for 8 seconds */
            listen_drain = 1;
        } else if (SDL_GetKeyboardState(NULL)[SDL_SCANCODE_ESCAPE]) {
            listen_action = -1; /* Escape cancels */
            listen_drain = 1;
        } else {
            keys = SDL_GetKeyboardState(NULL);
            for (int s = 0; s < SDL_SCANCODE_COUNT && key < 0; s++)
                if (keys[s])
                    key = s;
            g = pads[0];
            if (g) {
                for (int i = 0; i < SDL_GAMEPAD_BUTTON_COUNT && pb < 0; i++)
                    if (SDL_GetGamepadButton(g, (SDL_GamepadButton)i))
                        pb = i;
                if (pb < 0 && SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > 16384)
                    pb = PORT_PAD_LT; /* half a pull is a press here */
                if (pb < 0 && SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) > 16384)
                    pb = PORT_PAD_RT;
            }
            if (key >= 0 || pb >= 0) {
                listen_deadline = SDL_GetTicks() + 8000; /* held: not idle */
                if (listen_released) {
                    if (key >= 0)
                        listen_bind(action, key, 0);
                    else
                        listen_bind(action, pb, 1);
                    listen_action = -1;
                    listen_drain = 1; /* the captured press stays away from the menu */
                }
            } else
                listen_released = 1; /* everything up once */
        }
    } else if (action < 0 && listen_drain && sdl_input() && !listen_any_down()) {
        listen_drain = 0; /* everything released: the game has controller 1 back */
    }
    if (m)
        SDL_UnlockMutex(m);
    return action >= 0 || listen_drain;
}

/* the defaults back (the CONTROLS section's reset) */
void port_input_reset_bindings(void)
{
    /* the same lists as the tables' initializers above */
    const int pad[8] = {SDL_GAMEPAD_BUTTON_SOUTH, SDL_GAMEPAD_BUTTON_WEST,       SDL_GAMEPAD_BUTTON_EAST,
                        SDL_GAMEPAD_BUTTON_NORTH, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, PORT_PAD_LT,
                        PORT_PAD_RT,              SDL_GAMEPAD_BUTTON_START};
    const int key[8] = {SDL_SCANCODE_SPACE, SDL_SCANCODE_LSHIFT, SDL_SCANCODE_R, SDL_SCANCODE_T,
                        SDL_SCANCODE_F,     SDL_SCANCODE_Q,      SDL_SCANCODE_E, SDL_SCANCODE_RETURN};
    SDL_Mutex *m = bind_lock();
    if (m)
        SDL_LockMutex(m);
    for (int i = 0; i < 8; i++) {
        pad_bind[i] = pad[i];
        key_bind[i] = key[i];
    }
    if (m)
        SDL_UnlockMutex(m);
}

/* ---- PAD ------------------------------------------------------------------------------- */
static int pad_read(int chan, PortPad *pad);

int port_pad_read(int chan, PortPad *pad)
{
    SDL_LockJoysticks();
    int r = pad_read(chan, pad);
    SDL_UnlockJoysticks();
    return r;
}

static int pad_read(int chan, PortPad *pad)
{
    memset(pad, 0, sizeof *pad);
    if (chan < 0 || chan > 3)
        return 0;
    if (chan > 0) {
#ifdef ENABLE_DEBUG_MENU
        if (port_dbg_menu_captures_input())
            return sdl_input() && pads[chan] ? 1 : 0;
#endif
        return sdl_input() && pads[chan] ? (read_gamepad(pads[chan], pad, 0), 1) : 0;
    }
    if (!parsed)
        parse_script();
    signed char scripted_y = 0, scripted_cx = 0;
    for (int i = 0; i < press_count; i++) {
        long rel = reads - presses[i].frame;
        if (rel >= 0 && presses[i].period > 0)
            rel %= presses[i].period;
        if (rel >= 0 && rel < presses[i].length) {
            pad->buttons |= presses[i].buttons;
            if (presses[i].stick_y) scripted_y = presses[i].stick_y;
            if (presses[i].substick_x) scripted_cx = presses[i].substick_x;
            if (rel == 0 && presses[i].period == 0 && presses[i].buttons)
                port_log("[input] frame %ld: buttons 0x%04X\n", reads, presses[i].buttons);
        }
    }
    /* the debug server's presses and held buttons/stick, at this read (before reads++) */
    unsigned short dbg_buttons = 0;
    int dbg_stick = 0;
    signed char dbg_x = 0, dbg_y = 0;
    SDL_Mutex *m = debug_lock();
    if (m)
        SDL_LockMutex(m);
    for (int i = 0; i < DEBUG_PRESS_SLOTS; i++) {
        long rel = reads - dbg_presses[i].start;
        if (rel >= 0 && rel < dbg_presses[i].frames)
            dbg_buttons |= dbg_presses[i].buttons;
    }
    dbg_buttons |= dbg_hold.buttons;
    dbg_stick = dbg_hold.has_stick;
    dbg_x = dbg_hold.x;
    dbg_y = dbg_hold.y;
    int dbg_cstick = dbg_hold.has_cstick;
    signed char dbg_cx = dbg_hold.cx, dbg_cy = dbg_hold.cy;
    if (m)
        SDL_UnlockMutex(m);
    reads++;
    if (sdl_input()
#ifdef ENABLE_DEBUG_MENU
        && !port_dbg_menu_captures_input()
#endif
    ) {
        /* Enter saves the name via SDL events. Don't reopen the editor with the same press. */
        static bool wait_for_enter_release;
        const bool editing = port_main_menu_editing_name();
        wait_for_enter_release = (editing || wait_for_enter_release) &&
                                 SDL_GetKeyboardState(NULL)[SDL_SCANCODE_RETURN];
        if (!editing && !wait_for_enter_release) read_keyboard(pad);
        if (pads[0])
            read_gamepad(pads[0], pad, 1);
#ifdef __ANDROID__
        android_touch_merge(pad);
#endif
    }
    pad->buttons |= dbg_buttons;
    if (scripted_y) pad->stick_y = scripted_y;
    if (scripted_cx) pad->substick_x = scripted_cx;
    /* Menu navigation is physical, independent of the player's combat bindings.
       Keyboard state reaches here through SDL's window event pump/read_keyboard.
       Scope Q/E and the shoulder aliases to the live scene, not ordinary battles. */
    const int scene = port_menu_scene_active();
    int preview = scene && (pad->buttons & 0x800); /* Y */
    if (scene && sdl_input() && !port_main_menu_editing_name()) {
        const bool *keys = SDL_GetKeyboardState(NULL);
        preview |= keys[SDL_SCANCODE_TAB];
        if (keys[SDL_SCANCODE_Q] || (pads[0] && SDL_GetGamepadButton(pads[0], SDL_GAMEPAD_BUTTON_LEFT_SHOULDER)))
            pad->buttons |= 0x40;
        if (keys[SDL_SCANCODE_E] || (pads[0] && SDL_GetGamepadButton(pads[0], SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER)))
            pad->buttons |= 0x20;
    }
    SDL_SetAtomicInt(&preview_held, preview);
    if (dbg_stick) {
        pad->stick_x = dbg_x;
        pad->stick_y = dbg_y;
    }
    if (dbg_cstick) {
        pad->substick_x = dbg_cx;
        pad->substick_y = dbg_cy;
    }
    if (listen_update()) /* this read waits for a press for the CONTROLS section */
        memset(pad, 0, sizeof *pad); /* the game sees no buttons and centred sticks */
    return 1;
}

/* queue a press on controller 1 for `frames` reads, starting at the next one */
void port_input_debug_press(unsigned short buttons, int frames)
{
    SDL_Mutex *m = debug_lock();
    if (m)
        SDL_LockMutex(m);
    DebugPress *p = &dbg_presses[dbg_press_next++];
    if (dbg_press_next >= DEBUG_PRESS_SLOTS)
        dbg_press_next = 0;
    p->buttons = buttons;
    p->start = reads;
    p->frames = frames < 1 ? 1 : frames;
    if (m)
        SDL_UnlockMutex(m);
}

/* held buttons and stick until the next hold/release (release = hold(0, 0, 0, 0)) */
void port_input_debug_hold(unsigned short buttons, int has_stick, signed char x, signed char y)
{
    SDL_Mutex *m = debug_lock();
    if (m)
        SDL_LockMutex(m);
    dbg_hold.buttons = buttons;
    dbg_hold.has_stick = has_stick;
    dbg_hold.x = x;
    dbg_hold.y = y;
    if (m)
        SDL_UnlockMutex(m);
}

void port_input_debug_cstick(int active, signed char x, signed char y)
{
    SDL_Mutex *m = debug_lock();
    if (m) SDL_LockMutex(m);
    dbg_hold.has_cstick = active;
    dbg_hold.cx = x;
    dbg_hold.cy = y;
    if (m) SDL_UnlockMutex(m);
}

/* PAD_MOTOR_STOP 0, PAD_MOTOR_RUMBLE 1, PAD_MOTOR_STOP_HARD 2 */
void port_pad_rumble(int chan, int command)
{
    if (!sdl_input() || chan < 0 || chan > 3)
        return;
    SDL_LockJoysticks();
    if (pads[chan] && command == 1)
        SDL_RumbleGamepad(pads[chan], 0x6000, 0xC000, 10000); /* until told to stop */
    else if (pads[chan])
        SDL_RumbleGamepad(pads[chan], 0, 0, 0);
    SDL_UnlockJoysticks();
}

/* ---- button icons ------------------------------------------------------------------------ */
/* The CONTROLS section and the HUD show an action's button as a picture from the ui folder's
   glyphs/<xbox|ps|switch|gc> (port/assets/ui), or as its key's name. Auto follows what
   controller 1 was last used with and the kind of the first pad. */

enum { ICONS_AUTO, ICONS_XBOX, ICONS_PLAYSTATION, ICONS_SWITCH, ICONS_GAMECUBE, ICONS_KEYBOARD };
static int icon_style = ICONS_AUTO;

int port_input_icons(void) { return icon_style; }

void port_input_set_icons(int style)
{
    if (style >= ICONS_AUTO && style <= ICONS_KEYBOARD)
        icon_style = style;
}

const char *port_input_icons_name(int style)
{
    static const char *const names[] = {"AUTO", "XBOX", "PLAYSTATION", "SWITCH", "GAMECUBE", "KEYBOARD"};
    return style >= ICONS_AUTO && style <= ICONS_KEYBOARD ? names[style] : "";
}

/* the style in use (the joysticks' and the tables' lock held) */
static int icon_resolved(void)
{
    if (icon_style != ICONS_AUTO)
        return icon_style;
    if (last_device == DEVICE_KEYBOARD || !pads[0])
        return ICONS_KEYBOARD;
    switch (SDL_GetGamepadType(pads[0])) {
    case SDL_GAMEPAD_TYPE_PS3:
    case SDL_GAMEPAD_TYPE_PS4:
    case SDL_GAMEPAD_TYPE_PS5:
        return ICONS_PLAYSTATION;
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO:
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_LEFT:
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT:
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_PAIR:
        return ICONS_SWITCH;
    case SDL_GAMEPAD_TYPE_GAMECUBE:
        return ICONS_GAMECUBE;
    default: /* unknown, standard, the Xbox family */
        return ICONS_XBOX;
    }
}

int port_input_icon_style_resolved(void)
{
    SDL_LockJoysticks();
    SDL_Mutex *m = bind_lock();
    if (m)
        SDL_LockMutex(m);
    int style = icon_resolved();
    if (m)
        SDL_UnlockMutex(m);
    SDL_UnlockJoysticks();
    return style;
}

/* the picture's file name in glyphs/<dir>, NULL when there is none for the input */
static const char *glyph_file(int b)
{
    switch (b) {
    case SDL_GAMEPAD_BUTTON_SOUTH: return "s";
    case SDL_GAMEPAD_BUTTON_EAST: return "e";
    case SDL_GAMEPAD_BUTTON_WEST: return "w";
    case SDL_GAMEPAD_BUTTON_NORTH: return "n";
    case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER: return "leftshoulder";
    case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER: return "rightshoulder";
    case PORT_PAD_LT: return "lefttrigger";
    case PORT_PAD_RT: return "righttrigger";
    case SDL_GAMEPAD_BUTTON_START: return "start";
    case SDL_GAMEPAD_BUTTON_BACK: return "back";
    case SDL_GAMEPAD_BUTTON_DPAD_UP: return "dpup";
    case SDL_GAMEPAD_BUTTON_DPAD_DOWN: return "dpdown";
    case SDL_GAMEPAD_BUTTON_DPAD_LEFT: return "dpleft";
    case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: return "dpright";
    case SDL_GAMEPAD_BUTTON_LEFT_STICK: return "leftstick";
    case SDL_GAMEPAD_BUTTON_RIGHT_STICK: return "rightstick";
    }
    return NULL;
}

/* "Left Shift" -> "LEFT SHIFT" */
static void upper_text(char *out, int size, const char *s)
{
    int i = 0;
    if (!s)
        s = "-";
    for (; s[i] && i < size - 1; i++)
        out[i] = (char)toupper((unsigned char)s[i]);
    out[i] = 0;
}

/* the action's icon for one style (1 xbox .. 5 keyboard, not the resolved one): 1 = *label holds
   a picture path in the ui folder, 0 = the short text */
int port_input_glyph_style(int action, int style, char *label, int size)
{
    static const char *const dirs[] = {"", "xbox", "ps", "switch", "gc", ""};
    int b, key;

    if (action < 0 || action > 7 || !label || size <= 0)
        return 0;
    label[0] = 0;
    SDL_Mutex *m = bind_lock();
    if (m)
        SDL_LockMutex(m);
    b = pad_bind[action];
    key = key_bind[action];
    if (m)
        SDL_UnlockMutex(m);

    if (style < ICONS_XBOX || style > ICONS_KEYBOARD)
        return 0;
    if (style == ICONS_KEYBOARD) {
        upper_text(label, size, key ? SDL_GetScancodeName((SDL_Scancode)key) : "-");
        return 0;
    }
    const char *file = glyph_file(b);
    /* the GameCube folder has no left shoulder and no back picture */
    int gc_missing = style == ICONS_GAMECUBE &&
                     (b == SDL_GAMEPAD_BUTTON_LEFT_SHOULDER || b == SDL_GAMEPAD_BUTTON_BACK);
    if (file && !gc_missing) {
        snprintf(label, size, "glyphs/%s/%s.png", dirs[style], file);
        return 1;
    }
    if (b < 0)
        snprintf(label, size, "-");
    else if (b == SDL_GAMEPAD_BUTTON_LEFT_SHOULDER)
        snprintf(label, size, "LB");
    else if (b == SDL_GAMEPAD_BUTTON_BACK)
        snprintf(label, size, "SELECT");
    else if (b == PORT_PAD_LT)
        snprintf(label, size, "LT");
    else if (b == PORT_PAD_RT)
        snprintf(label, size, "RT");
    else
        upper_text(label, size, SDL_GetGamepadStringForButton((SDL_GamepadButton)b));
    return 0;
}

/* the action's icon in the style in use */
int port_input_glyph(int action, char *label, int size)
{
    return port_input_glyph_style(action, port_input_icon_style_resolved(), label, size);
}

/* the action's binding as text for the options rows: the pad button (pad 1) or the key (pad 0),
   in upper case; 1 when bound */
int port_input_binding_text(int action, int pad, char *out, int size)
{
    int b, k;

    if (action < 0 || action > 7 || !out || size <= 0)
        return 0;
    out[0] = 0;
    SDL_Mutex *m = bind_lock();
    if (m)
        SDL_LockMutex(m);
    b = pad_bind[action];
    k = key_bind[action];
    if (m)
        SDL_UnlockMutex(m);
    if (pad) {
        if (b == PORT_PAD_LT)
            upper_text(out, size, "left trigger");
        else if (b == PORT_PAD_RT)
            upper_text(out, size, "right trigger");
        else if (b >= 0)
            upper_text(out, size, SDL_GetGamepadStringForButton((SDL_GamepadButton)b));
        else {
            snprintf(out, size, "-");
            return 0;
        }
        return 1;
    }
    if (!k) {
        snprintf(out, size, "-");
        return 0;
    }
    upper_text(out, size, SDL_GetScancodeName((SDL_Scancode)k));
    return 1;
}

/* ---- zoids_pc.ini [controls] (config.c reads and writes these through here) --------------- */

static const char *const action_names[8] = {"a", "b", "x", "y", "z", "l", "r", "start"};

/* the pad input of an ini value: a button name, lefttrigger / righttrigger, or none */
static int pad_input_of(const char *value)
{
    SDL_GamepadButton b;
    if (!SDL_strcasecmp(value, "none"))
        return -1;
    if (!SDL_strcasecmp(value, "lefttrigger"))
        return PORT_PAD_LT;
    if (!SDL_strcasecmp(value, "righttrigger"))
        return PORT_PAD_RT;
    b = SDL_GetGamepadButtonFromString(value);
    if (b == SDL_GAMEPAD_BUTTON_INVALID) {
        port_log("input: unknown gamepad button '%s'\n", value);
        return -1;
    }
    return b;
}

/* the key of an ini value: SDL's scancode names, or none */
static int key_input_of(const char *value)
{
    SDL_Scancode s;
    if (!SDL_strcasecmp(value, "none"))
        return 0;
    s = SDL_GetScancodeFromName(value);
    if (s == SDL_SCANCODE_UNKNOWN) {
        port_log("input: unknown key name '%s'\n", value);
        return 0;
    }
    return s;
}

/* 1 when the key is one of the [controls] ones (config.c's set_key calls this first) */
int port_input_config_set(const char *key, const char *value)
{
    char name[16];
    int action;

    if (!key || !value)
        return 0;
    if (!SDL_strcasecmp(key, "icons")) {
        static const char *const names[] = {"auto", "xbox", "playstation", "switch", "gamecube", "keyboard"};
        for (int i = ICONS_AUTO; i <= ICONS_KEYBOARD; i++)
            if (!SDL_strcasecmp(value, names[i])) {
                icon_style = i;
                return 1;
            }
        port_log("input: unknown icon style '%s' (auto, xbox, playstation, switch, gamecube, keyboard)\n", value);
        return 1;
    }
    action = -1;
    for (int i = 0; i < 8; i++) {
        snprintf(name, sizeof name, "pad_%s", action_names[i]);
        if (!SDL_strcasecmp(key, name))
            action = i;
    }
    if (action >= 0) {
        pad_bind[action] = pad_input_of(value);
        return 1;
    }
    for (int i = 0; i < 8; i++) {
        snprintf(name, sizeof name, "key_%s", action_names[i]);
        if (!SDL_strcasecmp(key, name))
            action = i;
    }
    if (action >= 0) {
        key_bind[action] = key_input_of(value);
        return 1;
    }
    return 0;
}

int port_input_config_count(void) { return PORT_INPUT_CONFIG_KEYS; }

/* the i-th [controls] entry's key and current value: icons, then the pad and key bindings */
void port_input_config_get(int i, char *key, int ksize, char *value, int vsize)
{
    static const char *const icon_names[] = {"auto", "xbox", "playstation", "switch", "gamecube", "keyboard"};
    int b = -1, k = 0;

    if (!key || ksize <= 0 || !value || vsize <= 0)
        return;
    key[0] = value[0] = 0;
    SDL_Mutex *m = bind_lock();
    if (m)
        SDL_LockMutex(m);
    if (i >= 1 && i <= 8)
        b = pad_bind[i - 1];
    else if (i >= 9 && i < PORT_INPUT_CONFIG_KEYS)
        k = key_bind[i - 9];
    if (m)
        SDL_UnlockMutex(m);
    if (i == 0) {
        snprintf(key, ksize, "icons");
        snprintf(value, vsize, "%s", icon_names[icon_style >= ICONS_AUTO && icon_style <= ICONS_KEYBOARD ? icon_style : 0]);
    } else if (i >= 1 && i <= 8) {
        snprintf(key, ksize, "pad_%s", action_names[i - 1]);
        if (b == PORT_PAD_LT)
            snprintf(value, vsize, "lefttrigger");
        else if (b == PORT_PAD_RT)
            snprintf(value, vsize, "righttrigger");
        else if (b < 0)
            snprintf(value, vsize, "none");
        else {
            const char *s = SDL_GetGamepadStringForButton((SDL_GamepadButton)b);
            snprintf(value, vsize, "%s", s ? s : "none");
        }
    } else if (i >= 9 && i < PORT_INPUT_CONFIG_KEYS) {
        snprintf(key, ksize, "key_%s", action_names[i - 9]);
        snprintf(value, vsize, "%s", k ? SDL_GetScancodeName((SDL_Scancode)k) : "none");
    }
}
