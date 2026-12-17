#ifndef ENGINE_SYNTHESIS_H
#define ENGINE_SYNTHESIS_H
#include <stdint.h>
unsigned sample_pitch(unsigned note, unsigned fraction, unsigned tuning);
int gaussian_sample(const int16_t *samples, unsigned fraction);
#endif
