#ifndef ENGINE_MUSIC_AUDIO_H
#define ENGINE_MUSIC_AUDIO_H
#include "music.h"

typedef struct {
  SongVoice voice;
  unsigned next, wait, duration, gate, velocity;
  unsigned instrument, pan, volume, tuning;
  unsigned fadeStart, fadeTarget, fadeLength, fadeAge;
  int note, bendStart, bendTarget;
  unsigned bendDelay, bendTicks, bendAge;
  unsigned vibratoDelay, vibratoRate, vibratoDepth, vibratoFade, age;
  unsigned phase, step, release, envelope;
  int left, right;
  const Instrument *sample;
  bool noise;
} MusicChannel;

typedef struct {
  SongCursor cursor;
  MusicChannel channels[MUSIC_VOICES];
  unsigned bank, tempo, clock, master, drumBase, noiseClock, noise;
  bool finished;
} MusicPlayer;

/* One-based track numbers within each bank. Render at 32 kHz. */
bool start_music(MusicPlayer *player, unsigned bank, unsigned track);
size_t render_music(MusicPlayer *player, int16_t (*stereo)[2], size_t frames);
#endif
