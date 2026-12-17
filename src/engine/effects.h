#ifndef ENGINE_EFFECTS_H
#define ENGINE_EFFECTS_H
#include <stddef.h>
#include <stdint.h>
#include "samples.h"

extern const uint8_t noise_rates[16];
extern const uint16_t effect_scale[13];
extern const uint8_t effect_pan[22], note_velocity[16];
unsigned effect_level(unsigned volume, unsigned velocity, unsigned pan);

typedef enum {
  SOUND_NOTE, SOUND_DRUM, SOUND_TIE, SOUND_REST, SOUND_TICKS, SOUND_BEAT,
  SOUND_INSTRUMENT, SOUND_PAN, SOUND_VOLUME, SOUND_FADE, SOUND_TUNE,
  SOUND_VIBRATO, SOUND_VIBRATO_OFF, SOUND_TREMOLO, SOUND_SLIDE,
  SOUND_STOP, SOUND_LOOP, SOUND_MASTER_VOLUME, SOUND_TEMPO, SOUND_VIBRATO_FADE,
  SOUND_BEND_IN, SOUND_ECHO, SOUND_ECHO_DELAY, SOUND_DRUM_BASE, SOUND_END_PHRASE
} SoundAction;

/* Notes and slide targets count semitones from the driver's lowest note.
 * Beat sets ticks, gate and velocity. Ticks alone keeps gate and velocity.
 * Loop points to an event in this part. Stop records trailing padding. */
typedef struct {
  SoundAction action;
  uint8_t a, b, c;
} SoundEvent;

typedef struct {
  unsigned cue;
  const SoundEvent *events;
  size_t count;
} SoundPart;

typedef struct {
  const SoundPart *parts;
  size_t count;
  unsigned lastCue;
} SoundBank;

extern const SoundBank effect_banks[SAMPLE_BANKS];
unsigned effect_score(unsigned bank, unsigned cue);
enum { EFFECT_VOICES = 3 };
/* Cues start at one. Query every voice, including after a silent slot. */
const SoundPart *effect_part(unsigned bank, unsigned cue, unsigned voice);

typedef struct {
  const SoundPart *part;
  size_t next;
  uint32_t tick;
  uint8_t duration, gate, velocity;
} EffectCursor;

/* Initialize with {.part = effect_part(...)}. Returns the next musical
 * event and its start tick. Beat and loop directives are handled here. */
const SoundEvent *next_effect_event(EffectCursor *cursor, uint32_t *start);
#endif
