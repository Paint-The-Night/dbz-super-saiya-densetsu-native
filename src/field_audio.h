#ifndef FIELD_AUDIO_H
#define FIELD_AUDIO_H
#include "field_game.h"
#include "engine/music_audio.h"

enum { AUDIO_BLOCK = (SOUND_RATE+59)/60 };
typedef struct {
  MusicPlayer music;
  SoundPlayer effects;
  unsigned track, frame, fraction, effectOffset;
  int16_t pcm[AUDIO_BLOCK][2];
  unsigned frames;
  bool loopEffect;
} FieldAudio;

/* Keep playback outside the simulation and save data. Generate one
 * interleaved stereo block after each successful 60 Hz game update. */
void mix_field_audio(FieldAudio *audio, const FieldGame *game);
#endif
