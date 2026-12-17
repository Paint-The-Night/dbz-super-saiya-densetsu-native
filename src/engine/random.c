#include "random.h"

uint16_t next_random(uint16_t *seed) {
  *seed = (uint16_t)(random_product(*seed) + RANDOM_INCREMENT);
  return *seed;
}

/* One iteration while waiting for the next frame signal. */
const RandomStream wait_order[DRAWS_PER_WAIT] = {
  FIRST_STREAM, SECOND_STREAM, SECOND_STREAM
};

void advance_wait(RandomStreams *streams) {
  for(unsigned i = 0; i < DRAWS_PER_WAIT; i++)
    next_random(wait_order[i] == FIRST_STREAM ? &streams->first : &streams->second);
}

/* Compose the affine random step by repeated squaring. The second
 * stream gets two draws for each draw on the first stream. */
void advance_waits(RandomStreams *streams, unsigned count) {
  uint32_t factor = random_product(1), increment = RANDOM_INCREMENT;
  while(count) {
    if(count & 1) streams->first = factor*streams->first+increment;
    increment = (factor+1)*increment;
    factor *= factor;
    if(count & 1) streams->second = factor*streams->second+increment;
    count >>= 1;
  }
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
