#ifndef ZOIDS_MUSYX_MACRO_INTERNAL_H
#define ZOIDS_MUSYX_MACRO_INTERNAL_H

#include "musyx_synth.h"

extern void macHandleActive(SYNTH_VOICE *voice);
extern u64 macRealTime;
extern void macMakeActive(SYNTH_VOICE *voice);
extern void macMakeInactive(SYNTH_VOICE *voice, s32 state);
extern u16 sndRand(void);
extern void sndConvertMs(u32 *time);
extern void sndConvertTicks(u32 *time, void *voice);
typedef struct MSTEP { u32 para[2]; } MSTEP;
extern signed long varGet32(SYNTH_VOICE *voice, u32 type, u8 variable);
extern void varSet32(SYNTH_VOICE *voice, u32 type, u8 variable, s32 value);
extern void *dataGetMacro(u16 id);
extern void vidRemoveVoiceReferences(SYNTH_VOICE *voice);
extern void voiceFree(SYNTH_VOICE *voice);
extern void voiceSetPriority(SYNTH_VOICE *voice, u8 priority);

void macSetExternalKeyoff(SYNTH_VOICE *voice);
u32 mcmdWait(SYNTH_VOICE *voice, const u32 *step);
void DoPanningSetup(SYNTH_VOICE *voice, const u32 *step, u8 lane);
void mcmdLoop(SYNTH_VOICE *voice, const u32 *step);
void mcmdPortamento(SYNTH_VOICE *voice, const u32 *step);
void mcmdVibrato(SYNTH_VOICE *voice, const u32 *step);

#ifdef ZOIDS_PORT64
extern void port_log(const char *, ...);
int port_watch_id(void);
struct SAMPLE_RESULT;
int musyx_trace_sample_enabled(void);
void musyx_trace_sample(s32 found, u16 smp, struct SAMPLE_RESULT newsmp);
void musyx_trace_step(SYNTH_VOICE *svoice, MSTEP cstep);
#endif

#endif
