#include "engine/music_audio.h"
#include <stdio.h>
#include <string.h>

#define CHECK(x) do { if(!(x)) { fprintf(stderr,"Line %d failed: %s\n",__LINE__,#x); return 1; } } while(0)

int main(void) {
  MusicPlayer player;
  CHECK(!start_music(&player,2,1) && !start_music(&player,1,9) && !start_music(&player,0,0));
  CHECK(music_banks[0].count == 14 && music_banks[1].count == 8);
  unsigned phrases = 0, voices = 0;
  int16_t block[1024][2];
  for(unsigned b = 0; b < SAMPLE_BANKS; b++) {
    const MusicBank *bank = music_banks+b;
    for(unsigned n = 0; n < bank->count; n++) {
      const Song *song = bank->songs+n;
      for(unsigned p = 0; p < song->count; p++) {
        phrases++;
        unsigned length = 0;
        for(unsigned v = 0; v < MUSIC_VOICES; v++) {
          SongVoice voice = song->phrases[p][v];
          if(!voice.count) continue;
          voices++;
          unsigned duration = 0, ticks = 0;
          for(unsigned i = 0; i < voice.count; i++) {
            SoundEvent event = voice.events[i];
            if(event.action == SOUND_BEAT || event.action == SOUND_TICKS) duration = event.a;
            if(event.action <= SOUND_REST) {
              CHECK(duration);
              ticks += duration;
            }
            if(event.action == SOUND_END_PHRASE) CHECK(i+1 == voice.count);
          }
          if(!v) length = ticks;
          CHECK(ticks && ticks == length);
        }
      }
      CHECK(start_music(&player,b,n+1));
      bool heard = false;
      for(unsigned i = 0; i < 64; i++) {
        size_t frames = render_music(&player,block,1024);
        for(size_t j = 0; j < frames; j++) heard |= block[j][0] || block[j][1];
      }
      CHECK(heard);
    }
  }
  CHECK(phrases == 99 && voices == 686);

  /* B08 repeats its opening twice, then loops the last phrase. */
  const Song *song = music_banks[1].songs+7;
  SongCursor cursor = {.song=song};
  for(unsigned i = 0; i < 39; i++)
    CHECK(next_phrase(&cursor) == song->phrases+song->order[i%13].phrase);
  for(unsigned i = 14; i < 21; i++)
    CHECK(next_phrase(&cursor) == song->phrases+song->order[i].phrase);
  for(unsigned i = 0; i < 300; i++) CHECK(next_phrase(&cursor) == song->phrases+13);

  /* B02 has 96 ticks at tempo 33. Rendering in different block sizes
   * must leave the pitch slide and final note at the same samples. */
  CHECK(start_music(&player,1,2));
  static int16_t reference[48000][2];
  size_t length = render_music(&player,reference,48000);
  CHECK(length == (96*16384+32)/33 && player.finished);
  CHECK(start_music(&player,1,2));
  for(size_t i = 0; i < length;) {
    size_t frames = render_music(&player,block,317);
    CHECK(frames && i+frames <= length);
    CHECK(!memcmp(block,reference+i,frames*sizeof *block));
    i += frames;
  }
  CHECK(!render_music(&player,block,1));
  return 0;
}
