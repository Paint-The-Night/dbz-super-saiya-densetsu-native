#ifndef ENGINE_RECAP_H
#define ENGINE_RECAP_H
#include <stdint.h>
#include <stdbool.h>

typedef struct {
  uint8_t band, shade;
  bool slit, flipX, flipY;
} LightColumn;

enum { RECAP_DURATION = 3543 };
typedef struct {
  uint8_t lettering[64][32];
  LightColumn sky[32][32];
} Recap;

extern const char recapGoku[7][56][33];
extern const uint16_t recapColors[6][4];
bool load_light_columns(LightColumn sky[32][32]);
bool load_recap(Recap *out);
unsigned recap_step(unsigned frame);
#endif
