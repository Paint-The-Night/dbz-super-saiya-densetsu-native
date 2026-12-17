#include "music.h"
#include "score.h"

#define MasterVolume(level) {SOUND_MASTER_VOLUME,level,0,0}
#define Tempo(rate) {SOUND_TEMPO,rate,0,0}
#define VibratoFade(ticks) {SOUND_VIBRATO_FADE,ticks,0,0}
#define BendIn(delay,ticks,depth) {SOUND_BEND_IN,delay,ticks,depth}
#define Echo(voices,left,right) {SOUND_ECHO,voices,left,right}
#define EchoDelay(delay,feedback,filter) {SOUND_ECHO_DELAY,delay,feedback,filter}
#define DrumBase(slot) {SOUND_DRUM_BASE,slot,0,0}
#define EndPhrase {SOUND_END_PHRASE,0,0,0}

#define Play(id) {id,0,0}
#define Repeat(repeats,step) {0,repeats,step}
#define Voice(...) { (const SoundEvent[]){__VA_ARGS__}, \
                     sizeof((const SoundEvent[]){__VA_ARGS__})/sizeof(SoundEvent) }

/* Each phrase lists the active voices by channel. The lead voice
 * ends the phrase for everyone. Durations carry across notes, and
 * ties sustain the preceding note without a new attack. */
#include "music_a.inc"
#include "music_b.inc"

#define COUNT(a) (sizeof(a)/sizeof(*(a)))
#define SongEntry(id) {order##id,COUNT(order##id),phrases##id,COUNT(phrases##id)}
static const Song field[] = {
  SongEntry(A01), SongEntry(A02), SongEntry(A03), SongEntry(A04),
  SongEntry(A05), SongEntry(A06), SongEntry(A07), SongEntry(A08),
  SongEntry(A09), SongEntry(A10), SongEntry(A11), SongEntry(A12),
  SongEntry(A13), SongEntry(A14)
};
static const Song battle[] = {
  SongEntry(B01), SongEntry(B02), SongEntry(B03), SongEntry(B04),
  SongEntry(B05), SongEntry(B06), SongEntry(B07), SongEntry(B08)
};
const MusicBank music_banks[SAMPLE_BANKS] = {
  {field,COUNT(field)}, {battle,COUNT(battle)}
};

const Phrase *next_phrase(SongCursor *cursor) {
  const Song *song = cursor->song;
  if(!song) return NULL;
  for(size_t n = 0; n < song->steps && cursor->next < song->steps; n++) {
    SongStep step = song->order[cursor->next++];
    if(!step.repeats)
      return step.phrase < song->count ? song->phrases+step.phrase : NULL;
    /* SPC $0CA4 decrements before testing the sign. A negative
     * counter reloads the repeat operand, so $ff loops forever. */
    if(!cursor->remaining || cursor->remaining > 128) cursor->remaining = step.repeats;
    else cursor->remaining--;
    if(cursor->remaining) cursor->next = step.target;
  }
  return NULL;
}
