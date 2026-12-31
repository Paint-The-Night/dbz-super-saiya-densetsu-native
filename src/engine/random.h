#ifndef ENGINE_RANDOM_H
#define ENGINE_RANDOM_H
#include <stdint.h>

typedef struct { uint16_t first, second; } RandomStreams;
typedef struct {
  uint8_t variant, counter;
  uint16_t y, x;
} EffectSlot;

typedef enum { FIRST_STREAM, SECOND_STREAM } RandomStream;
enum { DRAWS_PER_WAIT = 3 };
extern const RandomStream wait_order[DRAWS_PER_WAIT];
void advance_wait(RandomStreams *streams);
/* Advance whole iterations of the frame wait without drawing each sample. */
void advance_waits(RandomStreams *streams, unsigned count);

/* The menu can stop partway through the three draws of a wait.
 * Start phase at zero and carry it until the wait loop ends. */
enum { WAIT_CLOCKS = 1024, WAIT_FIRST_STORE = 228 };
void advance_wait_clocks(RandomStreams *streams, unsigned *phase, uint64_t clocks);

/* The timing adapter observes the wrapped product before the increment. */
static inline uint16_t random_product(uint16_t seed) {
  return (uint16_t)(5u * seed);
}
enum { RANDOM_INCREMENT = 17 };

/* Mutate just the selected stream. Arithmetic wraps at 16 bits. */
uint16_t next_random(uint16_t *seed);
void seed_effect(EffectSlot *slot, RandomStreams *streams);
#endif
