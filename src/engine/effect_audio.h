#ifndef ENGINE_EFFECT_AUDIO_H
#define ENGINE_EFFECT_AUDIO_H
#include <stdint.h>

enum { SOUND_RATE = 32000, CLIP_CAPACITY = 153*SOUND_RATE/60 };
typedef enum { CUE_SILENT, CUE_MOVE, CUE_CONFIRM, CUE_RESCUE,
               CUE_SHOCK_CHARGE = 7, CUE_SHOCK_HIT = 8, CUE_STOP = 128 } SoundCue;
typedef struct {
  int16_t pcm[CLIP_CAPACITY];
  unsigned frames;
} SoundClip;

/* Render a centered effect, before master volume and echo. */
void render_sound(SoundClip *clip, unsigned bank, SoundCue cue);
#endif
