/* GX synchronization. The port's GPU work completes when submitted, so "draw done" is
   signalled immediately: HSD sets a waiting flag, calls GXDrawDone and waits for the
   callback registered with GXSetDrawDoneCallback to clear it (on the GameCube that callback
   runs from the GPU's finish interrupt). */
#include "types.h"
#include "gx_misc.h"
#include "gx_attr.h"
#include "gx_texture.h"

static GXDrawDoneCallback drawdone_cb;

GXDrawDoneCallback GXSetDrawDoneCallback(GXDrawDoneCallback cb)
{
    GXDrawDoneCallback old = drawdone_cb;
    drawdone_cb = cb;
    return old;
}

void GXSetDrawDone(void)
{
    if (drawdone_cb)
        drawdone_cb();
}

void GXDrawDone(void) { GXSetDrawDone(); }
void GXWaitDrawDone(void) {}
void GXPixModeSync(void) {}
void GXInvalidateVtxCache(void) {}
