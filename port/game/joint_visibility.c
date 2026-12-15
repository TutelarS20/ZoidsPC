#include "../../src/sdk/joint/joint_internal.h"

#ifdef ZOIDS_PORT64
/* port64: joints the port's interface draws (ttl_main.cpp's port_buttons_hide and the
   save / load screen): HSD_JObjDispAll and HSD_JObjDisp (src/sdk/joint/displayfunc.c) skip
   them and their subtrees, so the game's 3D buttons do not show under the interface's 2D
   ones. Each entry keeps whether the game tried to draw it since it was suppressed
   (port_jobj_drawn): the game simply does not call the draw for what is not on screen,
   so the interface publishes only those. */
static HSD_JObj *port_hidden[64];
static s32 port_hidden_n;
static s32 port_drawn[64];

void port_jobj_suppress(HSD_JObj *j)
{
    s32 i;

    if (j == NULL)
        return;
    for (i = 0; i < port_hidden_n; i++) { /* already listed: reset its drawn flag */
        if (port_hidden[i] == j) {
            port_drawn[i] = 0;
            return;
        }
    }
    if (port_hidden_n < 64) {
        port_hidden[port_hidden_n] = j;
        port_drawn[port_hidden_n] = 0;
        port_hidden_n++;
    }
}

void port_jobj_suppress_clear(void)
{
    port_hidden_n = 0;
}

s32 port_jobj_suppressed(HSD_JObj *j)
{
    s32 i;

    if (port_hidden_n == 0) /* fast out: the list is empty most of the time */
        return 0;
    for (i = 0; i < port_hidden_n; i++) {
        if (port_hidden[i] == j) {
            port_drawn[i] = 1; /* the game tried to draw it this frame */
            return 1;
        }
    }
    return 0;
}

s32 port_jobj_drawn(HSD_JObj *j)
{
    s32 i;

    for (i = 0; i < port_hidden_n; i++) {
        if (port_hidden[i] == j)
            return port_drawn[i];
    }
    return 0;
}
#endif
