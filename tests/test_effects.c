#include "engine/effects.h"
#include <stdio.h>

#define CHECK(x) do { if(!(x)) { fprintf(stderr,"Line %d failed: %s\n",__LINE__,#x); return 1; } } while(0)

int main(void) {
  /* Vary only the first note velocity in cue 1. Rev 1 writes these
   * left and right levels to voice 7 for centered volume 220. */
  static const unsigned levels[] = {0,1,4,8,9,12,15,18,22,25,29,33,37,42,47,51};
  for(unsigned i = 0; i < 16; i++) CHECK(effect_level(220,i,10) == levels[i]);
  /* Sweep pan instead of fine tuning on the same note, velocity 15. */
  static const unsigned left[] = {
    0,1,2,5,9,14,20,27,33,42,51,59,65,69,73,75,78,79,80,82,83
  };
  for(unsigned i = 0; i <= 20; i++) CHECK(effect_level(220,15,i) == left[i]);
  CHECK(effect_level(220,16,10) == 0 && effect_level(220,15,21) == 0);
  CHECK(!effect_part(0,0,0) && !effect_part(2,1,0));
  CHECK(!effect_part(1,19,0) && !effect_part(0,19,0));
  CHECK(effect_part(0,4,2) && !effect_part(0,4,3));
  CHECK(!effect_part(1,21,0) && effect_part(1,21,1));
  CHECK(!effect_part(1,51,0) && effect_part(1,50,0));
  CHECK(effect_part(1,29,0)->events[3].action == SOUND_DRUM);
  CHECK(effect_part(1,35,1) == effect_part(1,36,1));
  CHECK(effect_part(1,38,0) == effect_part(1,39,0));
  unsigned parts = 0, cues = 0;
  uint32_t tick;
  const SoundEvent *event;
  for(unsigned bank = 0; bank < SAMPLE_BANKS; bank++) {
    for(unsigned cue = 1; cue <= effect_banks[bank].lastCue; cue++) {
      if(effect_score(bank,cue) != cue) continue;
      if(effect_part(bank,cue,0) || effect_part(bank,cue,1)) cues++;
      for(unsigned voice = 0; voice < EFFECT_VOICES; voice++) {
        const SoundPart *part = effect_part(bank,cue,voice);
        if(!part) continue;
        parts++;
        EffectCursor cursor = {.part=part};
        uint32_t previous = 0;
        unsigned count = 0;
        while(count < 512 && (event = next_effect_event(&cursor,&tick))) {
          CHECK(tick >= previous && tick <= cursor.tick);
          previous = tick;
          count++;
        }
        CHECK(cursor.tick > 0);
        CHECK((count == 512) == (part->events[part->count-1].action == SOUND_LOOP));
      }
    }
  }
  CHECK(parts == 94 && cues == 61);

  /* Rev 1 cue 1, four key-ons with the last pitch repeated more quietly. */
  EffectCursor first = {.part=effect_part(0,1,0)};
  unsigned notes = 0;
  while((event = next_effect_event(&first,&tick))) {
    if(event->action != SOUND_NOTE) continue;
    static const unsigned starts[] = {0,2,4,8}, velocities[] = {15,15,9,5};
    CHECK(notes < 4 && tick == starts[notes]);
    CHECK(first.velocity == velocities[notes] && first.gate == 7);
    CHECK(event->a == (notes ? 57 : 64));
    notes++;
  }
  CHECK(notes == 4 && first.tick == 12);

  /* Only the short tail loops. The opening slide happens once. */
  EffectCursor tail = {.part=effect_part(1,49,0)};
  unsigned slides = 0;
  while(tail.tick < 102) {
    event = next_effect_event(&tail,&tick);
    CHECK(event);
    if(event->action == SOUND_SLIDE) {
      CHECK(tick == 20 && event->c == 2);
      slides++;
    }
    if(tick >= 96) CHECK(event->action == SOUND_NOTE && event->a == 12);
  }
  CHECK(slides == 1);
  return 0;
}
