#include "art.h"
#include "compress.h"
#include "engine/portraits.h"
#include "portrait_addresses.inc"
#include <string.h>

enum { PAIR_COUNT = sizeof pairs / sizeof pairs[0] };
_Static_assert(PAIR_COUNT + ACTOR_PALETTES + 1 <= MAX_PORTRAIT_SECTIONS, "portrait section limit");

size_t pack_portrait_sections(Section *sections) {
  static uint8_t blocks[PAIR_COUNT][PACKED_CAPACITY(1024)];
  static uint8_t colors[ACTOR_PALETTES][32];
  static uint8_t records[5*ACTOR_PALETTES + (ACTOR_PALETTES+7)/8];
  uint8_t *graphics = records+2*ACTOR_PALETTES;
  uint8_t *sides = graphics+3*ACTOR_PALETTES;
  unsigned addresses[ACTOR_PALETTES] = {0};
  unsigned halves[ACTOR_PALETTES] = {0};
  size_t count = 0;

  for(unsigned i = 0; i < PAIR_COUNT; i++) {
    Portrait faces[2] = {0};
    for(unsigned side = 0; side < 2; side++) {
      unsigned drawing = pairs[i].drawing[side];
      if(drawing == NO_PORTRAIT) continue;
      if(drawing >= ACTOR_PALETTES || addresses[drawing] ||
         portrait_sources[drawing].drawing != drawing ||
         !load_portrait(&faces[side], drawing)) return 0;
      addresses[drawing] = pairs[i].address;
      halves[drawing] = side;
    }
    uint8_t raw[1024];
    if(!encode_portrait_pair(raw, &faces[0], &faces[1])) return 0;
    size_t length = pack_graphics(raw, sizeof raw, blocks[i]);
    unsigned address = pairs[i].address;
    if(!length || !(address&0x8000) || (address&65535)+length > 65536) return 0;
    size_t start = (address>>16)*32768u + (address&32767);
    sections[count++] = (Section){start, length, blocks[i]};
  }

  memset(records, 0, sizeof records);
  for(unsigned i = 0; i < ACTOR_PALETTES; i++) {
    PortraitSource source = portrait_sources[i];
    if(source.drawing >= ACTOR_PALETTES || source.colors >= ACTOR_PALETTES) return 0;
    unsigned palette = palette_address[source.colors];
    unsigned address = addresses[source.drawing];
    if(palette < 0x8000 || !address) return 0;
    records[2*i] = palette;
    records[2*i+1] = palette>>8;
    graphics[3*i] = address;
    graphics[3*i+1] = address>>8;
    graphics[3*i+2] = address>>16;
    sides[i/8] |= halves[source.drawing] << (i%8);

    if(source.colors != i) continue;
    Palette inks;
    if(!actor_palette(&inks, i)) return 0;
    for(unsigned j = 0; j < PALETTE_COLORS; j++) {
      colors[i][2*j] = inks.colors[j];
      colors[i][2*j+1] = inks.colors[j]>>8;
    }
    sections[count++] = (Section){0x40000+palette, sizeof colors[i], colors[i]};
  }
  sections[count++] = (Section){0x12284, sizeof records, records};
  return count;
}
