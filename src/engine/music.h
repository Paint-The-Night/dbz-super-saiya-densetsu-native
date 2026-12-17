#ifndef ENGINE_MUSIC_H
#define ENGINE_MUSIC_H
#include "effects.h"

enum { MUSIC_VOICES = 8 };
typedef struct {
  const SoundEvent *events;
  size_t count;
} SongVoice;

typedef SongVoice Phrase[MUSIC_VOICES];

/* A play step selects a phrase. A repeat step jumps to an earlier
 * step in the order, so it can repeat several phrases as a unit. */
typedef struct { unsigned phrase, repeats, target; } SongStep;
typedef struct {
  const SongStep *order;
  size_t steps;
  const Phrase *phrases;
  size_t count;
} Song;

typedef struct {
  const Song *songs;
  size_t count;
} MusicBank;

extern const MusicBank music_banks[SAMPLE_BANKS];

typedef struct {
  const Song *song;
  size_t next;
  unsigned remaining;
} SongCursor;

/* Start at {.song = song}. Returns NULL at the end of the order. */
const Phrase *next_phrase(SongCursor *cursor);
#endif
