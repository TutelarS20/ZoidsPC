#include "../../src/sdk/musyx/musyx_macro_internal.h"
#include "musyx_sample.h"

#ifdef ZOIDS_PORT64
#define NULL 0
extern char *getenv(const char *);
extern int atoi(const char *);
extern u8 *port_aram(void);

static int port_macro_watch = -2;
int port_watch_id(void)
{
    if (port_macro_watch == -2) {
        char *env = getenv("ZOIDS_MACRO_WATCH");
        port_macro_watch = (env != 0) ? atoi(env) : -1;
    }
    return port_macro_watch;
}

int musyx_trace_sample_enabled(void)
{
  static int sfxLog = -1;
  char *sfxLogEnv;
  if (sfxLog < 0) {
    sfxLogEnv = getenv("ZOIDS_SFX_LOG");
    sfxLog = (sfxLogEnv != NULL && atoi(sfxLogEnv) != 0);
  }
  return sfxLog;
}

void musyx_trace_sample(s32 found, u16 smp, SAMPLE_RESULT newsmp)
{
    u32 sum = 0;
    u32 i;
    if (found == 0 && newsmp.address + 2200 < 0x1000000) {
      for (i = 0; i < 2200; i++) sum = sum * 31 + port_aram()[newsmp.address + i];
    }
    port_log("macro: sample %d %s addr 0x%x len %d type %d sum 0x%08x\n", smp, found == 0 ? "ok" : "MISSING",
             newsmp.address, newsmp.length, newsmp.compType, sum);
}

void musyx_trace_step(SYNTH_VOICE *svoice, MSTEP cstep)
{
  static int macroWatch = -2;
    if (macroWatch == -2) {
      char *macroWatchEnv = getenv("ZOIDS_MACRO_WATCH");
      macroWatch = (macroWatchEnv != NULL) ? atoi(macroWatchEnv) : -1;
    }
    if (macroWatch >= 0 && (int)svoice->macroId == macroWatch) {
      port_log("mac: id %d voice %d step %d cmd 0x%02x p0 0x%08x p1 0x%08x cflags 0x%x\n",
               svoice->macroId, (int)(svoice->id & 0xFF),
               (int)(svoice->macroStep - svoice->macro),
               (unsigned)(cstep.para[0] & 0x7f), (unsigned)cstep.para[0],
               (unsigned)cstep.para[1], (unsigned)svoice->cFlags);
    }
}
#endif
