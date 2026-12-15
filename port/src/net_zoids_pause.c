#include "net_zoids_pause.h"
#include "port_host.h"
#include "port_ui_game.h"

/* Reuse this sample in the simulation. Scripted input advances on every read. */
static PortPad battle_pad;
static unsigned blocked;

void zoids_pause_pad(PortPad *out)
{
    *out = battle_pad;
}

void zoids_pause_poll(ZoidsPause *p, unsigned player, unsigned players)
{
    PortPad pad = {0};
    port_pad_read(0, &pad);
    if (p->previous == 0xffff) blocked = 0;
    blocked &= pad.buttons;
    if (zoids_pause_active(p)) blocked |= pad.buttons & 0x700;
    battle_pad = pad;
    battle_pad.buttons &= ~blocked;
    unsigned held = pad.buttons;
    if (pad.stick_y > 48) held |= 8;
    if (pad.stick_y < -48) held |= 4;
    unsigned pressed = held & ~p->previous;
    p->previous = held;
    unsigned action = 0;
    if (pressed & 0x1000) action = PAUSE_TOGGLE;
    else if (zoids_pause_active(p)) {
        if (pressed & 12) p->selection = port_pause_move(p->selection, pressed & 8, 1);
        if (pressed & 0x200) action = PAUSE_TOGGLE;
        else if (pressed & 0x400) action = PAUSE_RETRY;
        else if (pressed & 0x100) {
            if (p->selection == PORT_PAUSE_REPORT) port_pause_report();
            else action = p->selection == PORT_PAUSE_EXIT_OR_RETRY ? PAUSE_RETRY : PAUSE_TOGGLE;
        }
    }
    if (player != ZOIDS_HOST && action) {
        if (p->request != PAUSE_TOGGLE) p->request = action;
        if (action == PAUSE_RETRY) zoids_pause_action(p, player, action);
    } else if (player == ZOIDS_HOST) zoids_pause_action(p, player, action);

    if (zoids_pause_active(p)) {
        const unsigned local = 1u << player;
        const unsigned others = zoids_party_mask(players) & ~local;
        struct PortPause view = {p->selection, 1, !!(p->votes & local),
                                 (p->votes & others) == others};
        port_ui_pause(&view);
    }
}
