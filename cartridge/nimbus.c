#include "art.h"
#include "compress.h"
#include "../src/nimbus_art.inc"
#include <string.h>

static bool read_tile(SpriteTile tile, const char *pixels, unsigned stride) {
  for(unsigned y = 0; y < 8; y++)
    for(unsigned x = 0; x < 8; x++) {
      char ink = pixels[y*stride+x];
      if(ink != '.' && (ink < 'A' || ink > 'O')) return false;
      tile[y][x] = ink == '.' ? 0 : ink-'A'+1;
    }
  return true;
}

/* The map stores each row as two 32-tile screens. The riders straddle
 * the seam. Repeated tiles share their first slot, including blank 0. */
static bool riders(SpriteTile tiles[64], uint8_t map[2048]) {
  unsigned used = 1;
  for(unsigned row = 0; row < 11; row++)
    for(unsigned column = 0; column < 9; column++) {
      SpriteTile tile = {0};
      if(!read_tile(tile,&nimbus[row*8][column*8],sizeof nimbus[0])) return false;
      unsigned id = 0;
      while(id < used && memcmp(tiles[id],tile,sizeof tile)) id++;
      if(id == used) {
        if(used == 64) return false;
        memcpy(tiles[used++],tile,sizeof tile);
      }
      map[(9+row)*64 + (column < 4 ? 20 : 28) + column] = id;
    }
  return true;
}

/* Store consecutive 16x16 objects in a 16-tile-wide sheet. */
static bool clouds(SpriteTile tiles[160]) {
#define CLOUD(a) {(const char *)a, sizeof a[0]-1}
  static const struct { const char *pixels; unsigned size; } art[] = {
    CLOUD(cloud0), CLOUD(cloud1), CLOUD(cloud2), CLOUD(cloud3), CLOUD(cloud4), CLOUD(cloud5)
  };
#undef CLOUD
  unsigned object = 0;
  for(unsigned i = 0; i < sizeof art/sizeof art[0]; i++) {
    unsigned size = art[i].size;
    for(unsigned y = 0; y < size; y += 16)
      for(unsigned x = 0; x < size; x += 16) {
        unsigned slot = object++;
        unsigned first = (slot/8)*32 + (slot%8)*2;
        if(first+17 >= 160) return false;
        for(unsigned dy = 0; dy < 2; dy++)
          for(unsigned dx = 0; dx < 2; dx++) {
            const char *pixels = art[i].pixels+(y+8*dy)*(size+1)+x+8*dx;
            if(!read_tile(tiles[first+dy*16+dx],pixels,size+1)) return false;
          }
      }
  }
  return true;
}

bool pack_nimbus(Section out[NIMBUS_SECTIONS]) {
  static uint8_t colors[64], actors[PACKED_CAPACITY(2048)];
  static uint8_t sky[PACKED_CAPACITY(5120)], layout[PACKED_CAPACITY(2048)];
  SpriteTile actorTiles[64] = {0}, cloudTiles[160] = {0};
  uint8_t map[2048] = {0};
  if(!riders(actorTiles,map) || !clouds(cloudTiles)) return false;
  for(unsigned i = 0; i < 32; i++) {
    uint16_t color = i < 16 ? nimbusPalette[i] : cloudPalette[i-16];
    colors[i*2] = color;
    colors[i*2+1] = color>>8;
  }
  out[0] = (Section){0x2f13,sizeof colors,colors};
  out[1] = (Section){0x513b,compress_tiles(actorTiles,64,4,actors),actors};
  out[2] = (Section){0x56c0,compress_tiles(cloudTiles,160,4,sky),sky};
  out[3] = (Section){0x6e97,pack_graphics(map,sizeof map,layout),layout};
  return out[1].length && out[2].length && out[3].length;
}
