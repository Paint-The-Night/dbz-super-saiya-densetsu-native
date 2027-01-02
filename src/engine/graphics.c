#include "graphics.h"
#include <string.h>

uint16_t shift_color(uint16_t start, uint16_t target, unsigned amount) {
  if(amount > 31) amount = 31;
  unsigned result = 0;
  for(unsigned bit = 0; bit < 15; bit += 5) {
    unsigned a = (start>>bit)&31, b = (target>>bit)&31;
    unsigned value = a+amount < b ? a+amount : b+amount < a ? a-amount : b;
    result |= value<<bit;
  }
  return result;
}

/* $04:95A3 falls through to the target write after increasing blue.
 * Darkening blue and both directions for red and green use the step. */
uint16_t scene_color(uint16_t start, uint16_t target, unsigned amount) {
  if(amount && (start&0x7c00) < (target&0x7c00))
    start = (start&1023)|(target&0x7c00);
  return shift_color(start,target,amount);
}

size_t unpack_graphics(const uint8_t *packed, size_t available,
                       uint8_t *output, size_t capacity) {
  if(!packed || !output || available < 2) return 0;
  size_t length = packed[0] + 256u * packed[1];
  if(!length || length > capacity) return 0;

  size_t cursor = 2, written = 0;
  while(written < length) {
    if(cursor == available) return 0;
    unsigned literals = packed[cursor++];
    for(unsigned bit = 1; bit <= 128 && written < length; bit *= 2) {
      if(cursor == available) return 0;
      if(literals & bit) {
        output[written++] = packed[cursor++];
        continue;
      }

      if(available - cursor < 2) return 0;
      unsigned token = packed[cursor] + 256u * packed[cursor + 1];
      cursor += 2;
      unsigned distance = token >> 4;
      unsigned count = (token & 15) + 3;
      if(!distance || count > length - written) return 0;
      /* References before the first byte read as zero. Copy forward so
       * a short pattern can repeat within its own run. */
      for(unsigned i = 0; i < count; i++) {
        output[written] = written < distance ? 0 : output[written - distance];
        written++;
      }
    }
  }
  return written;
}

bool interleave_tiles(uint8_t *tiles, size_t length) {
  if(!tiles || length % TILE_BYTES) return false;
  for(size_t offset = 0; offset < length; offset += TILE_BYTES) {
    uint8_t rows[TILE_BYTES];
    for(unsigned i = 0; i < TILE_BYTES; i++)
      rows[tile_row_offset(i)] = tiles[offset + i];
    memcpy(tiles + offset, rows, TILE_BYTES);
  }
  return true;
}

void decode_tile_4bpp(const uint8_t tile[32], uint8_t pixels[8][8]) {
  for(unsigned y = 0; y < 8; y++) {
    memset(pixels[y], 0, 8);
    for(unsigned plane = 0; plane < 4; plane++) {
      unsigned bits = tile[(plane / 2) * 16 + y * 2 + plane % 2];
      for(unsigned x = 0; x < 8; x++)
        if(bits & (128u >> x)) pixels[y][x] |= 1u << plane;
    }
  }
}

unsigned read_tile_strip(const char *const rows[8], uint8_t (*tiles)[8][8],
                         unsigned capacity, unsigned colors) {
  if(!tiles || !rows) return 0;
  if(!rows[0]) return 0;
  size_t width = strlen(rows[0]);
  unsigned count = (width+1)/9;
  if(!count || count > capacity || width != 9*count-1) return 0;
  for(unsigned y = 0; y < 8; y++) {
    if(!rows[y] || strlen(rows[y]) != width) return 0;
    for(unsigned i = 0; i < count; i++) {
      if(i && rows[y][9*i-1] != ' ') return 0;
      for(unsigned x = 0; x < 8; x++) {
        const char *inks = ".123456789ABCDEF";
        const char *ink = strchr(inks, rows[y][9*i+x]);
        if(!ink || (unsigned)(ink-inks) >= colors) return 0;
        tiles[i][y][x] = ink-inks;
      }
    }
  }
  return count;
}

bool load_strips(uint8_t (*tiles)[8][8], unsigned count, unsigned colors,
                 const char *const rows[][8], unsigned strips) {
  unsigned used = 0;
  for(unsigned i = 0; i < strips; i++) {
    unsigned n = read_tile_strip(rows[i], tiles+used, count-used, colors);
    if(!n) return false;
    used += n;
  }
  return used == count;
}

void color_pixel(uint8_t pixel[3], unsigned color) {
  for(unsigned c = 0; c < 3; c++, color >>= 5) {
    unsigned value = color & 31;
    pixel[c] = (value << 3) | (value >> 2);
  }
}
