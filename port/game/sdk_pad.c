/* Dolphin PAD replacement: controller state comes from the host (keyboard / gamepads). */
#include "types.h"
#include "pad.h"
#include "../include/port_host.h"
#include "net_battle_internal.h"

s32 PADInit() { return 1; }
int PADReset(u32 mask) { (void)mask; return 1; }
void PADControlMotor(s32 chan, u32 command) { port_pad_rumble((int)chan, (int)command); }

u32 PADRead(struct PADStatus *status)
{
    u32 connected = 0;
    s32 chan;
    for (chan = 0; chan < 4; chan++) {
        PortPad p;
        PADStatus *s = &status[chan];
        if (!net_step_pad(chan, &p) && !port_pad_read(chan, &p)) {
            s->button = 0;
            s->stickX = s->stickY = s->substickX = s->substickY = 0;
            s->triggerLeft = s->triggerRight = s->analogA = s->analogB = 0;
            s->err = PAD_ERR_NO_CONTROLLER;
            continue;
        }
        s->button = p.buttons;
        s->stickX = p.stick_x;
        s->stickY = p.stick_y;
        s->substickX = p.substick_x;
        s->substickY = p.substick_y;
        s->triggerLeft = p.trigger_l;
        s->triggerRight = p.trigger_r;
        s->analogA = (p.buttons & 0x0100) ? 0xFF : 0;
        s->analogB = (p.buttons & 0x0200) ? 0xFF : 0;
        s->err = PAD_ERR_NONE;
        connected |= 0x80000000u >> chan;
    }
    return connected;
}
