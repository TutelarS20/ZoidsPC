#include "musyx_macro_internal.h"
#include "musyx_midictrl.h"
#include "musyx_hardware.h"


extern SYNTH_VOICE *macActiveMacroRoot;
extern SYNTH_VOICE *macTimeQueueRoot;
extern void synthForceLowPrecisionUpdate(SYNTH_VOICE *voice);
extern void synthInitPortamento(SYNTH_VOICE *voice);

void macSetExternalKeyoff(SYNTH_VOICE *voice)
{
    voice->cFlags |= CFLAG_EXTERNAL_KEYOFF;
    if (voice->macro != 0) {
        if (!(voice->cFlags & CFLAG_PEDAL)) {
            u32 trapped;
            if (voice->trapEnabled[0] && voice->trapMacro[0]) {
                voice->macroStep = voice->trapStep[0];
                voice->macro = voice->trapMacro[0];
                voice->trapMacro[0] = 0;
                macMakeActive(voice);
                trapped = 1;
            } else {
                trapped = 0;
            }
            if (!trapped && (voice->cFlags & CFLAG_WAIT_KEYOFF))
                macMakeActive(voice);
        } else {
            voice->cFlags |= CFLAG_DEFERRED_KEYOFF;
        }
    }
}
void macSetPedalState(SYNTH_VOICE *voice, u32 state)
{
    if (state) {
        voice->cFlags |= CFLAG_PEDAL;
    } else {
        if (voice->macro && (voice->cFlags & CFLAG_DEFERRED_KEYOFF)) {
            u32 trapped;
            if (voice->trapEnabled[0] && voice->trapMacro[0]) {
                voice->macroStep = voice->trapStep[0];
                voice->macro = voice->trapMacro[0];
                voice->trapMacro[0] = 0;
                macMakeActive(voice);
                trapped = 1;
            } else {
                trapped = 0;
            }
            if (!trapped && (voice->cFlags & CFLAG_WAIT_KEYOFF))
                macMakeActive(voice);
        }
        voice->cFlags &= ~(CFLAG_DEFERRED_KEYOFF | CFLAG_PEDAL);
    }
}

void macInit(void)
{
    u32 index;
    macActiveMacroRoot = 0;
    macTimeQueueRoot = 0;
    macRealTime = 0;
    for (index = 0; index < synthInfo.voice_count; index++) {
        synthVoice[index].macro = 0;
        synthVoice[index].macroState = 2;
        synthVoice[index].loop = 0;
    }
}
void macSampleEndNotify(SYNTH_VOICE *voice)
{
    if (voice->macroState == 1) {
        u32 trapped;
        if (voice->trapEnabled[0] && voice->trapMacro[1]) {
            voice->macroStep = voice->trapStep[1];
            voice->macro = voice->trapMacro[1];
            voice->trapMacro[1] = 0;
            macMakeActive(voice);
            trapped = 1;
        } else {
            trapped = 0;
        }
        if (!trapped && (voice->cFlags & CFLAG_WAIT_SAMPLE_END))
            macMakeActive(voice);
    }
}
#pragma force_active on

static void TimeQueueAdd(SYNTH_VOICE *voice)
{
    SYNTH_VOICE *next = macTimeQueueRoot;
    SYNTH_VOICE *prev = 0;
    while (next && next->waitTime < voice->waitTime) {
        prev = next;
        next = next->timeNext;
    }
    if (!next) {
        if (!prev) {
            macTimeQueueRoot = voice;
            voice->timeNext = 0;
            voice->timePrev = 0;
        } else {
            prev->timeNext = voice;
            voice->timePrev = prev;
            voice->timeNext = 0;
        }
    } else {
        voice->timeNext = next;
        if ((voice->timePrev = next->timePrev) != 0)
            next->timePrev->timeNext = voice;
        else
            macTimeQueueRoot = voice;
        next->timePrev = voice;
    }
}
#pragma force_active reset

void macHandle(u32 delta)
{
    SYNTH_VOICE *voice = macTimeQueueRoot;
    while (voice != 0 && voice->waitTime <= macRealTime) {
        u64 time = voice->waitTime;
        SYNTH_VOICE *next = voice->timeNext;
        macMakeActive(voice);
        voice->macroTime = time;
        voice = next;
    }
    voice = macActiveMacroRoot;
    while (voice != 0) {
        u32 enabled = voice->trapEnabled[0] ? voice->trapMacro[1] != 0 : 0;
        if (enabled && !(voice->cFlags & CFLAG_HW_START_PENDING) && !hwIsActive((u8)voice->id)) {
            if (voice->trapEnabled[0] && voice->trapMacro[1]) {
                voice->macroStep = voice->trapStep[1];
                voice->macro = voice->trapMacro[1];
                voice->trapMacro[1] = 0;
                macMakeActive(voice);
            }
        }
#ifdef ZOIDS_PORT64
        if (voice->macroState != 0 && port_watch_id() >= 0)
            port_log("mac: STALE voice %d id %d state %d step %d\n", (int)(voice->id & 0xFF), voice->macroId, voice->macroState, (int)(voice->macroStep - voice->macro));
#endif
        macHandleActive(voice);
        voice = voice->macroNext;
    }
    macRealTime += delta;
}

u32 mcmdWait(SYNTH_VOICE *voice, const u32 *step)
{
    u32 time;
    if ((time = step[1] >> 16) != 0) {
        u32 milliseconds;
        if ((step[0] >> 8) & 1) {
            if (voice->cFlags & CFLAG_EXTERNAL_KEYOFF) {
                if (!(voice->cFlags & CFLAG_PEDAL))
                    return 0;
                voice->cFlags |= CFLAG_DEFERRED_KEYOFF;
            }
            voice->cFlags |= CFLAG_WAIT_KEYOFF;
        } else {
            voice->cFlags &= ~CFLAG_WAIT_KEYOFF;
        }
        if ((step[0] >> 24) & 1) {
            if (!(voice->cFlags & CFLAG_HW_START_PENDING) && !hwIsActive((u8)voice->id))
                return 0;
            voice->cFlags |= CFLAG_WAIT_SAMPLE_END;
        } else {
            voice->cFlags &= ~CFLAG_WAIT_SAMPLE_END;
        }
        if ((step[0] >> 16) & 1)
            time = sndRand() % time;
        if (time != 0xFFFF) {
            if ((milliseconds = ((step[1] >> 8) & 1) != 0) != 0)
                sndConvertMs((u32 *)&time);
            else
                sndConvertTicks(&time, voice);
            if (milliseconds) {
                if (step[1] & 1)
                    voice->waitTime = voice->macStartTime + time;
                else
                    voice->waitTime = macRealTime + time;
            } else {
                if (step[1] & 1)
                    voice->waitTime = time;
                else
                    voice->waitTime = voice->macroTime + time;
            }
            if (voice->waitTime <= macRealTime) {
                voice->macroTime = voice->waitTime;
                voice->waitTime = 0;
            }
        } else {
            voice->waitTime = 0xFFFFFFFFFFFFFFFFULL;
        }
        if (voice->waitTime != 0) {
            if (voice->waitTime != 0xFFFFFFFFFFFFFFFFULL)
                TimeQueueAdd(voice);
            macMakeInactive(voice, 1);
            return 1;
        }
    }
    return 0;
}

void DoPanningSetup(SYNTH_VOICE *voice, const u32 *step, u8 lane)
{
    s32 time = step[0] >> 16;
    s32 change;
    voice->panTime[lane] = time;
    sndConvertMs(&voice->panTime[lane]);
    change = (s8)step[1] * 0x10000;
    voice->panCurrent[lane] = ((step[0] >> 8) & 0xFF) << 16;
    voice->panTarget[lane] = voice->panCurrent[lane] + change;
    if (voice->panTime[lane])
        voice->panDelta[lane] = change / time;
    else
        voice->panDelta[lane] = change;
    voice->cFlags |= CFLAG_PAN_UPDATE;
}

void mcmdLoop(SYNTH_VOICE *voice, const u32 *step)
{
    if (voice->loop == 0) {
        if ((step[0] >> 16) & 1)
            voice->loop = sndRand() % (s32)(step[1] >> 16);
        else
            voice->loop = step[1] >> 16;
        if (voice->loop != 0xFFFF)
            voice->loop++;
        else
            goto repeat;
    } else if (voice->loop == 0xFFFF) {
        goto repeat;
    }
    if (--voice->loop == 0)
        return;
repeat:
    if (((step[0] >> 8) & 1) && (voice->cFlags & (CFLAG_PEDAL | CFLAG_EXTERNAL_KEYOFF)) == CFLAG_EXTERNAL_KEYOFF) {
        voice->loop = 0;
        return;
    }
    if (((step[0] >> 24) & 1) && !(voice->cFlags & CFLAG_HW_START_PENDING) && !hwIsActive((u8)voice->id)) {
        voice->loop = 0;
        return;
    }
    voice->macroStep = (MSTEP *)voice->macro + (step[1] & 0xFFFF);
}

void mcmdPortamento(SYNTH_VOICE *voice, const u32 *step)
{
    u32 time;
    voice->portamento_type = step[0] >> 16;
    time = step[1] >> 16;
    if ((step[1] >> 8) & 1)
        sndConvertMs((u32 *)&time);
    else
        sndConvertTicks(&time, voice);
    voice->portDuration = time;
    switch ((step[0] >> 8) & 0xFF) {
    case 0:
        if (voice->midi != 0xFF)
            inpSetMidiCtrl(SND_MIDICTRL_PORTAMENTO, voice->midi, voice->midiSet, 0);
        voice->cFlags &= ~CFLAG_PORTAMENTO;
        break;
    case 1:
        if (voice->midi != 0xFF)
            inpSetMidiCtrl(SND_MIDICTRL_PORTAMENTO, voice->midi, voice->midiSet, 127);
    enable:
        if (!(voice->cFlags & CFLAG_PORTAMENTO))
            synthInitPortamento(voice);
        voice->cFlags |= CFLAG_PORTAMENTO;
        break;
    case 2:
        if (voice->midi != 0xFF && inpGetMidiCtrl(SND_MIDICTRL_PORTAMENTO, voice->midi, voice->midiSet) > 0x1F80)
            goto enable;
        break;
    }
}

void mcmdVibrato(SYNTH_VOICE *voice, const u32 *step)
{
    u32 time;
    s8 key;
    s8 cents;
    if ((step[0] >> 24) & 3)
        voice->cFlags |= CFLAG_VIBRATO_MODWHEEL;
    else
        voice->cFlags &= ~CFLAG_VIBRATO_MODWHEEL;
    time = step[1] >> 16;
    if ((step[1] >> 8) & 1)
        sndConvertMs((u32 *)&time);
    else
        sndConvertTicks(&time, voice);
    if (time) {
        voice->cFlags |= CFLAG_VIBRATO;
        voice->vibratoPeriod = time;
        key = step[0] >> 8;
        cents = step[0] >> 16;
        if (key < 0) {
            if (cents < 0)
                voice->vibratoCentRange = -cents;
            else
                voice->vibratoCentRange = cents;
            voice->vibratoKeyRange = -key;
            voice->vibratoTime = voice->vibratoPeriod >> 1;
        } else {
            if (cents < 0) {
                if (key == 0) {
                    voice->vibratoCentRange = -cents;
                    voice->vibratoTime = voice->vibratoPeriod >> 1;
                } else {
                    voice->vibratoCentRange = 100 - cents;
                    voice->vibratoTime = 0;
                    key--;
                }
            } else {
                voice->vibratoCentRange = cents;
                voice->vibratoTime = 0;
            }
            voice->vibratoKeyRange = key;
        }
    } else {
        voice->cFlags &= ~CFLAG_VIBRATO;
    }
}

#define NULL 0
#define MAC_STATE_RUNNABLE 0
#define MAC_STATE_STOPPED 2
#pragma auto_inline on
#pragma force_active on
static void UnYieldMacro(SYNTH_VOICE *voice, u32 noUpdate) {
  if (voice->waitTime != 0) {
    if (voice->waitTime != -1) {
      if (voice->timePrev == NULL) {
        macTimeQueueRoot = voice->timeNext;
      } else {
        voice->timePrev->timeNext = voice->timeNext;
      }
      if (voice->timeNext) {
        voice->timeNext->timePrev = voice->timePrev;
      }
    }
    if (!noUpdate) {
      synthForceLowPrecisionUpdate(voice);
    }
    voice->waitTime = 0;
    voice->macroTime = macRealTime;
    voice->cFlags &= ~(CFLAG_WAIT_SAMPLE_END | CFLAG_WAIT_KEYOFF);
  }
}

#ifdef ZOIDS_PORT64
__attribute__((noinline))
#endif
inline void macMakeActive(SYNTH_VOICE *voice) {
#ifdef ZOIDS_PORT64
  if (port_watch_id() >= 0 && (int)voice->macroId == port_watch_id() && voice->macroState != MAC_STATE_RUNNABLE)
    port_log("mac: wake id %d voice %d step %d from %p\n", voice->macroId, (int)(voice->id & 0xFF), (int)(voice->macroStep - voice->macro), __builtin_return_address(0));
#endif
  if (voice->macroState == MAC_STATE_RUNNABLE) {
    return;
  }
  UnYieldMacro(voice, 0);
  if ((voice->macroNext = macActiveMacroRoot)) {
    macActiveMacroRoot->macroPrev = voice;
  }
  voice->macroPrev = NULL;
  macActiveMacroRoot = voice;
  voice->macroState = MAC_STATE_RUNNABLE;
}

inline void macMakeInactive(SYNTH_VOICE *voice, s32 newState) {
  if (voice->macroState == newState) {
    return;
  }
  if (voice->macroState == MAC_STATE_RUNNABLE) {
    if (voice->macroPrev == NULL) {
      macActiveMacroRoot = voice->macroNext;
    } else {
      voice->macroPrev->macroNext = voice->macroNext;
    }
    if (voice->macroNext != NULL) {
      voice->macroNext->macroPrev = voice->macroPrev;
    }
  }
  if (newState == MAC_STATE_STOPPED) {
    UnYieldMacro(voice, 1);
  }
  voice->macroState = newState;
}
#pragma force_active reset
/* Reference: https://github.com/AxioDL/musyx/blob/main/src/musyx/runtime/synthmacros.c (CC0-1.0). */
#define NULL 0
#define MAC_STATE_STOPPED 2
extern u16 seqGetMIDIPriority(u8 set, u8 midi);
extern u32 voiceAllocate(u8 priority, u8 maxVoices, u16 allocationId, u8 isFX);
extern void inpResetMidiCtrl(u8 midi, u8 set, u32 coldReset);
extern void inpResetChannelDefaults(u8 midi, u8 set);
extern u32 vidMakeNew(SYNTH_VOICE *voice, u32 master);
#pragma auto_inline on
u32 macStart(u16 macid, u8 priority, u8 maxVoices,
             u16 allocId,
             u8 key, u8 vol, u8 panning, u8 midi, u8 midiSet, u8 section, u16 step, u16 trackid,
             u8 new_vid, u8 vGroup, u8 studio, u32 itd) {
  u32 voice;
  u32 vid;
  MSTEP *addr;
  SYNTH_VOICE *svoice;
  u16 seqPrio;
  if ((addr = dataGetMacro(macid))) {
    if (!(key & 0x80) && (seqPrio = seqGetMIDIPriority(midiSet, midi)) != 0xFFFF) {
      priority = seqPrio;
    }
    if ((voice = voiceAllocate(priority, maxVoices, allocId, (key & 0x80) ? 1 : 0)) != -1) {
      svoice = &synthVoice[voice];
      vidRemoveVoiceReferences(svoice);
      macMakeInactive(svoice, MAC_STATE_STOPPED);
      svoice->cFlags = (svoice->cFlags & CFLAG_HW_KEYON) | CFLAG_STARTING;
      if (hwIsActive(voice)) {
        svoice->cFlags |= CFLAG_HW_BREAK;
      }
      svoice->waitTime = 0;
      if ((key & 0x80) != 0) {
        svoice->isFX = 01;
        key &= 0x7f;
        inpResetMidiCtrl(voice, 0xff, 1);
        inpResetChannelDefaults(voice, 0xff);
        svoice->setupMidi = voice;
        svoice->setupMidiSet = 0xff;
        svoice->setupSection = 0;
      } else {
        svoice->isFX = 0;
        svoice->setupMidi = midi;
        svoice->setupMidiSet = midiSet;
        svoice->setupSection = section;
      }
      svoice->macroId = macid;
      svoice->allocId = allocId;
      svoice->priorityTime = 0x75300000;
      svoice->ageSpeed = 0x400;
      svoice->macro = addr;
      svoice->macroStep = addr + step;
      svoice->orgNote = key;
      svoice->curNote = key;
      svoice->curDetune = 0;
      svoice->setupVolume = vol;
      svoice->setupPan = panning;
      svoice->setupTrack = trackid;
      svoice->callStackEntryNum = 0;
      svoice->callStackIndex = 0;
      svoice->nextID = -1;
      svoice->prevID = -1;
      svoice->lastVID = -1;
      svoice->setupVGroup = vGroup;
      svoice->setupStudio = studio;
      svoice->setupITD = itd != 0 ? 0 : 1;
      svoice->messageCount = svoice->messageRead = svoice->messageWrite = 0;
      svoice->id = voice | ((macid << 16) | (key << 8));
      voiceSetPriority(svoice, priority);
      if ((vid = vidMakeNew(svoice, new_vid)) != -1) {
        macMakeActive(svoice);
        return vid;
      }
      if (hwIsActive(voice)) {
        hwBreak(voice);
      }
      voiceFree(svoice);
    }
  }
  return -1;
}
