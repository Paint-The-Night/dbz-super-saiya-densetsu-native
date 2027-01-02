#ifndef ENGINE_GRAPHICS_H
#define ENGINE_GRAPHICS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

uint16_t shift_color(uint16_t start, uint16_t target, unsigned amount);
uint16_t scene_color(uint16_t start, uint16_t target, unsigned amount);

enum { TILE_ROWS = 8, TILE_BYTES = 2 * TILE_ROWS };

/* Expand one length-prefixed block. Input and output must be disjoint.
 * Returns the number of bytes written, or zero on invalid input. */
size_t unpack_graphics(const uint8_t *packed, size_t available,
                       uint8_t *output, size_t capacity);

/* Each tile stores eight rows of plane zero followed by eight of plane one.
 * Renderers expect the two bytes for each row next to each other. */
static inline unsigned tile_row_offset(unsigned plane_byte) {
  unsigned plane = plane_byte / TILE_ROWS;
  unsigned row = plane_byte % TILE_ROWS;
  return row * 2 + plane;
}

/* Eight pixel rows with a space separating adjacent tiles. */
unsigned read_tile_strip(const char *const rows[8], uint8_t (*tiles)[8][8],
                         unsigned capacity, unsigned colors);
bool load_strips(uint8_t (*tiles)[8][8], unsigned count, unsigned colors,
                 const char *const rows[][8], unsigned strips);
bool interleave_tiles(uint8_t *tiles, size_t length);
void decode_tile_4bpp(const uint8_t tile[32], uint8_t pixels[8][8]);
void color_pixel(uint8_t pixel[3], unsigned color);
#endif
