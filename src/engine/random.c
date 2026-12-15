#include "random.h"

uint16_t next_random(uint16_t *seed) {
  *seed = (uint16_t)(5u * *seed + 17u);
  return *seed;
}

/* The two 16-position bands have a 16-position gap between them. */
static unsigned band_offset(uint16_t roll) {
  return roll & 0x2f;
}

void seed_effect(EffectSlot *slot, RandomStreams *streams) {
  if(slot->counter) return;
  slot->variant = 0xa0 + next_random(&streams->first) % 4;
  slot->counter = 1 + next_random(&streams->second) % 8;
  slot->x = 104 + band_offset(next_random(&streams->first));
  slot->y = 72 + band_offset(next_random(&streams->second));
}
