#ifndef CARTRIDGE_ART_H
#define CARTRIDGE_ART_H
#include "engine/sprites.h"

typedef struct {
  size_t start, length;
  const uint8_t *data;
} Section;

/* One section per compressed block and palette, two per standing pose,
 * plus the two shared tables. */
enum { MAX_ART_SECTIONS = TILE_BLOCK_COUNT + COLOR_SET_COUNT + 2*SHEET_COUNT + 2 };
enum { SCREEN_SECTIONS = 6, MAX_PORTRAIT_SECTIONS = 192 };
size_t pack_portrait_sections(Section *sections);
bool pack_screen_sections(Section sections[SCREEN_SECTIONS]);
size_t pack_sprite_sections(Section *sections);
#endif
