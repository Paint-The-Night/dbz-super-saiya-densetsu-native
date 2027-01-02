#ifndef ENGINE_EFFECT_AUDIO_H
#define ENGINE_EFFECT_AUDIO_H
#include <stdint.h>
#include <stdbool.h>

enum { SOUND_RATE = 32000, CLIP_CAPACITY = 6*SOUND_RATE };
enum { APE_ROAR_FRAMES = 138 };
typedef enum { CUE_SILENT, CUE_MOVE, CUE_CONFIRM, CUE_RESCUE, CUE_DODGE, CUE_FORM_CHANGE,
               CUE_SHOCK_CHARGE = 7, CUE_SHOCK_HIT = 8,
               CUE_RADAR = 10, CUE_AWAKENING = 11, CUE_RADAR_ZOOM = 12,
               CUE_FIELD_BURST = 14, CUE_RUSH = 14, CUE_POD_PASS = 16, CUE_DIVE = 17, CUE_MACHINE = 17, CUE_END_MACHINE = 145,
               CUE_SWITCH = 18, CUE_END_SWITCH = 146,
               CUE_BARRAGE_FLIGHT = 18, CUE_DEFLECT = 20,
               CUE_BARRAGE_CAST = 21, CUE_ARMOR_BREAK = 22, CUE_SOLAR_FLARE = 24,
               CUE_APE_ROAR = 27, CUE_STRIKE = 28, CUE_HEAVY_STRIKE = 29,
               CUE_BEAM_HIT = 30, CUE_CRASH = 31,
               CUE_SCAN = 37, CUE_DENIED = 38, CUE_OVERLOAD = 43, CUE_BEAM_ORB = 46, CUE_FINAL_BLAST = 47, CUE_BEAM_FLIGHT = 49,
               CUE_STOP = 128, CUE_END_AWAKENING = 128+CUE_AWAKENING, CUE_END_RUSH = 128+CUE_RUSH } SoundCue;
typedef struct {
  int16_t pcm[CLIP_CAPACITY];
  unsigned frames;
} SoundClip;

/* Render a centered effect, before master volume and echo. */
void render_sound(SoundClip *clip, unsigned bank, SoundCue cue);
typedef struct {
  SoundClip output, foreground;
  unsigned started;
  bool rushing;
} SoundPlayer;

/* Zero-initialize once. The returned buffer lasts until the next command. */
const SoundClip *play_sound(SoundPlayer *player, unsigned bank, SoundCue cue, unsigned frame);
#endif
