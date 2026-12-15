#ifndef ZOIDS_GFX_PRESENT_INTERNAL_H
#define ZOIDS_GFX_PRESENT_INTERNAL_H

#include "gfx_state.h"

#define NSLOTS 4
#define TICKS_PER_SEC 40500000ll
#define FRAME_TICKS (TICKS_PER_SEC * 1001 / 60000)
extern Frame slots[NSLOTS];
extern const Frame *ui_frame;
void flush_retired(void);
extern long frame_serial;
extern int threaded;
extern long long latency;
extern long long retrace_ticks;
extern Frame *shown;
int render_submit_done(int submitted);
void present_disp(GfxCmd *cmd, GfxTexture *target, unsigned w, unsigned h, int valid);

#endif
