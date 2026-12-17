/* Shared notation for the effect and music scores. */
#ifndef ENGINE_SCORE_H
#define ENGINE_SCORE_H
#include "effects.h"
#define Note(n) {SOUND_NOTE,n,0,0}
#define Drum(n) {SOUND_DRUM,n,0,0}
#define Tie {SOUND_TIE,0,0,0}
#define Rest {SOUND_REST,0,0,0}
#define Beat(ticks,gate,velocity) {SOUND_BEAT,ticks,gate,velocity}
#define Ticks(n) {SOUND_TICKS,n,0,0}
#define InstrumentSlot(n) {SOUND_INSTRUMENT,n,0,0}
#define Pan(n) {SOUND_PAN,n,0,0}
#define Volume(n) {SOUND_VOLUME,n,0,0}
#define Fade(ticks,target) {SOUND_FADE,ticks,target,0}
#define Tune(n) {SOUND_TUNE,n,0,0}
#define Vibrato(delay,rate,depth) {SOUND_VIBRATO,delay,rate,depth}
#define VibratoOff {SOUND_VIBRATO_OFF,0,0,0}
#define Tremolo(delay,rate,depth) {SOUND_TREMOLO,delay,rate,depth}
#define Slide(delay,ticks,target) {SOUND_SLIDE,delay,ticks,target}
#endif
