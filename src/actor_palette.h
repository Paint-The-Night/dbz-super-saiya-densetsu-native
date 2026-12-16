#ifndef ACTOR_PALETTE_H
#define ACTOR_PALETTE_H
#include "engine/actors.h"
#include "lorom.h"

enum { ACTOR_PALETTES = 152 };

/* The portrait, party and enemy lists share the same bank of colors. */
static inline bool actor_palette(Palette *out, const uint8_t *rom, unsigned index) {
  if(index >= ACTOR_PALETTES) return false;
  const uint8_t *entry = rom + 0x12284 + 2*index;
  const uint8_t *colors = lorom_span(rom, 0x90000 + entry[0] + 256u*entry[1], 32);
  if(!colors) return false;
  for(unsigned i = 0; i < PALETTE_COLORS; i++)
    out->colors[i] = colors[2*i] + 256u*colors[2*i+1];
  return true;
}
#endif
