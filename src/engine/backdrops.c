#include "backdrops.h"
#include "melee.h"
#include "recap.h"
#include <string.h>

enum { FLIP_X = 0x4000, FLIP_Y = 0x8000 };

static uint16_t tile(unsigned index, unsigned palette) {
  return index | (palette << 10);
}

/* Sky tiles 1–3 are solid shades. Tiles 25–27 add a streak.
 * The lower half flips the plain tiles vertically. The center keeps
 * the original four-tile mirror pattern even on a solid fill. */
static void rush_lines(uint16_t *cells) {
  static const uint16_t shades[9] = {
    1,2,3,0x402,0x401,0x802,0x803,0xc02,0xc01
  };
  for(unsigned y = 0; y < 22; y++) {
    unsigned band = y < 8 ? 8-y : y < 16 ? 0 : y-15;
    RushStreak streak = rush_streaks[y];
    for(unsigned x = 0; x < 32; x++) {
      unsigned cell = shades[band];
      if((x+32-streak.start)%32 < streak.length) {
        cell += 24;
        if(band == 6) cell |= 0x400; /* shared boundary shade */
      } else if(y >= 16) cell |= 0x8000;
      else if(!band && (x < 16 ? x : 31-x)%8 < 4) cell |= 0x4000;
      cells[32*y+x] = cell;
    }
  }
}

static uint16_t column_band(unsigned x, unsigned y) {
  if(x < 4 || x >= 28) return tile(1,3);
  if(x >= 12 && x < 20) return tile(1,0) | (x < 16 ? FLIP_X : 0);
  unsigned distance = x < 16 ? 11-x : x-20;
  bool edge = x%4 == 0 || x%4 == 3;
  bool middle = y%4 == 1 || y%4 == 2;
  unsigned index = edge ? (middle ? 8 : 9) : (middle ? 11 : 10);
  return tile(index,distance/2) | (x%4 < 2 ? FLIP_X : 0) |
         (edge == (y%4 < 2) ? FLIP_Y : 0);
}

static uint16_t horizontal_band(unsigned x, unsigned y) {
  if(y >= 8 && y < 16) return 1;
  unsigned palette = y < 8 ? 3-y/2 : (y-16)/2;
  bool middle = y%4 == 1 || y%4 == 2;
  bool edge = x%4 == 0 || x%4 == 3;
  unsigned index = middle ? (edge ? 7 : 6) : (edge ? 4 : 5);
  return tile(index,palette) | (middle == (x%4 < 2) ? FLIP_X : 0) |
         (y%4 >= 2 ? FLIP_Y : 0);
}

/* Each step spans two columns. The solid center retains the original
 * stair-stepped boundary between upright and inverted tiles. */
static uint16_t diagonal_band(unsigned x, unsigned y) {
  static const uint16_t edge[] = {2,3,0x402,0x801,0xc03,0xc02};
  unsigned step = x/2 + y;
  if(step < 10 || step > 30) return 1;
  if(step < 16) return edge[step-10] | FLIP_Y;
  if(step >= 25) return edge[30-step];
  unsigned boundary = y < 4 ? 16 : y < 9 ? 13 : y < 14 ? 7 : y < 17 ? 20-y : 0;
  return tile(1,3) | (x/2 < boundary ? FLIP_Y : 0);
}

/* Three strips meet at the off-center seam. The far right mirrors the
 * inner eight tiles, with separate caps at the top and bottom. */
static void offset_burst(uint16_t *cells) {
  static const uint16_t caps[] = {191,206,207,208,209,210};
  static const uint16_t lower[] = {190,175,174};
  for(unsigned y = 0; y < 22; y++) {
    uint16_t *row = cells + 32*y;
    unsigned left = 211 + 8*(y < 7 ? 6-y : y >= 9 ? y-9 : 0);
    for(unsigned x = 0; x < 8; x++) {
      if(y == 7 || y == 8) row[x] = x < 5 ? (y == 7 ? 372 : 0) : (y+4)*16;
      else row[x] = (left+x) | (y < 7 ? FLIP_Y : 0);
    }
    unsigned center = y < 9 ? 16*(4+y) : y < 20 ? 16*(19-y) : 323+16*(y-20);
    for(unsigned x = 0; x < 16; x++)
      row[8+x] = (center+x) | (y >= 9 && y < 20 ? FLIP_Y : 0);
    unsigned right = y == 7 ? 192 : y == 8 ? 176 : center;
    for(unsigned x = 0; x < 8; x++)
      row[24+x] = (right+15-x) | FLIP_X | (y >= 7 && y < 20 ? FLIP_Y : 0);
    if(y < 6) row[24] = caps[y];
    else if(y < 10) memset(row+22,0,4*sizeof *row);
    else if(y < 19) row[23] = (y < 16 ? caps[15-y] : lower[y-16]) | FLIP_X | FLIP_Y;
    else if(y == 19) {
      row[8] = 373 | FLIP_Y;
      row[23] = 371;
    } else if(y == 20) row[24] = 369 | FLIP_X;
    else {
      row[22] = 15 | FLIP_X;
      row[23] = 370 | FLIP_X | FLIP_Y;
      row[24] = 0xffff;
      row[25] = 15;
    }
  }
}

/* Reflect one quadrant. The cartridge stops eight cells into row 24. */
static void color_rings(uint16_t *cells) {
  static const char palettes[12][17] = {
    "3333334444422222", "3333334423222222", "3334444222226626",
    "3344422226666666", "3344222666611111", "3442226661111115",
    "3422266661115555", "3422666115555000", "4222661115550000",
    "2222611155000000", "2226611555000000", "2226611550000000"
  };
  for(unsigned i = 0; i < 736; i++) {
    unsigned x = i%32, y = i/32;
    unsigned u = x < 16 ? x : 31-x, v = y < 12 ? y : 23-y;
    unsigned index = v*16+u;
    cells[i] = tile(index ? index : 191,palettes[v][u]-'0') |
               (x >= 16 ? FLIP_X : 0) | (y >= 12 ? FLIP_Y : 0);
    if(index == 191) cells[i] = 190;
  }
  /* The final partial row repeats the end of the second reflected row. */
  for(unsigned i = 0; i < 8; i++) cells[736+i] = cells[728+i];
  cells[736] = tile(191,4) | FLIP_X | FLIP_Y;
}

size_t battle_backdrop(BattleBackdrop id, uint16_t cells[BACKDROP_CELLS]) {
  if(!cells) return 0;
  switch(id) {
    case LIGHT_COLUMNS: {
      LightColumn sky[32][32];
      if(!load_light_columns(sky)) return 0;
      for(unsigned i = 0; i < 1024; i++) {
        LightColumn light = sky[i/32][i%32];
        cells[i] = tile(light.shade + (light.slit ? 21 : 0),light.band) |
                   (light.flipX ? FLIP_X : 0) | (light.flipY ? FLIP_Y : 0);
      }
      return 1024;
    }
    case RUSH_LINES: rush_lines(cells); break;
    case RADIAL_LINES: memcpy(cells,radialMap,sizeof radialMap); break;
    case DIAGONAL_LINES: memcpy(cells,diagonalMap,sizeof diagonalMap); break;
    case OFFSET_BURST: offset_burst(cells); break;
    case COLOR_RINGS: color_rings(cells); return 744;
    case COLUMN_BANDS:
      for(unsigned i = 0; i < 1024; i++) cells[i] = column_band(i%32,i/32);
      return 1024;
    case HORIZONTAL_BANDS:
    case DIAGONAL_BAND:
      for(unsigned i = 0; i < 704; i++)
        cells[i] = id == HORIZONTAL_BANDS ? horizontal_band(i%32,i/32) : diagonal_band(i%32,i/32);
      break;
    default: return 0;
  }
  return 704;
}
