#ifndef ENGINE_RANDOM_H
#define ENGINE_RANDOM_H
#include <stdint.h>

typedef struct { uint16_t first, second; } RandomStreams;
typedef struct {
  uint8_t variant, counter;
  uint16_t y, x;
} EffectSlot;

/* Mutate just the selected stream. Arithmetic wraps at 16 bits. */
uint16_t next_random(uint16_t *seed);
void seed_effect(EffectSlot *slot, RandomStreams *streams);
#endif
