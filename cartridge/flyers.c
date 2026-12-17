#include "art.h"
#include "compress.h"
#include "engine/flyers.h"
#include "engine/roster.h"
#include <string.h>

enum { LITERAL = 0x80, REPEAT, ASCENDING, GAP = 255, MAX_TILES = 76 };

typedef struct { uint8_t mode, length, indices[14]; } Run;
typedef struct { uint8_t left; Run runs[3]; } Strip;
typedef struct { unsigned count; Strip rows[10]; } Sheet;

static const Sheet sheets[FLIGHT_DRAWINGS] = {
#include "flight_rows.inc"
};

static void word(uint8_t *out, unsigned value) {
  out[0] = value;
  out[1] = value>>8;
}

static void pointer(uint8_t *out, unsigned offset) {
  word(out,0x8000 | (offset & 0x7fff));
  out[2] = offset>>15;
}

/* Recover the shared tiles from the full drawing. Repeated references
 * must agree, and gaps and margins must be transparent. */
static bool split_drawing(unsigned id, SpriteTile *tiles, uint8_t **layout) {
  const FlightDrawing *art = &flightDrawings[id];
  const Sheet *sheet = &sheets[id];
  bool used[MAX_TILES] = {0};
  if(sheet->count > MAX_TILES || art->height > 80 || art->width > 112 ||
     art->height%8 || art->width%8) return false;
  uint8_t *dest = *layout;
  for(int y = 0; y < art->height; y += 8) {
    const Strip *row = &sheet->rows[y/8];
    uint8_t map[14];
    memset(map,GAP,sizeof map);
    unsigned col = row->left;
    *dest++ = art->left/4+2*col;
    *dest++ = (art->top+y)/8;
    for(unsigned r = 0; r < 3; r++) {
      const Run *run = &row->runs[r];
      if(!run->length) break;
      if(col+run->length > (unsigned)art->width/8) return false;
      *dest++ = run->length;
      *dest++ = run->mode;
      if(run->mode != LITERAL) *dest++ = run->indices[0];
      for(unsigned i = 0; i < run->length; i++) {
        if(run->mode == LITERAL) map[col++] = *dest++ = run->indices[i];
        else map[col++] = run->indices[0]+(run->mode == ASCENDING ? i : 0);
      }
    }
    for(int x = 0; x < art->width; x += 8) {
      unsigned index = map[x/8];
      SpriteTile tile, empty = {0};
      if(!read_indexed_tile(tile,art->pixels+y*(art->width+1)+x,art->width+1)) return false;
      if(index == GAP) {
        if(memcmp(tile,empty,sizeof tile)) return false;
      } else {
        if(index >= sheet->count || (used[index] && memcmp(tile,tiles[index],sizeof tile)))
          return false;
        memcpy(tiles[index],tile,sizeof tile);
        used[index] = true;
      }
    }
  }
  *dest++ = 0xff;
  *dest++ = 0xff;
  *layout = dest;
  return true;
}

bool pack_flyers(Section out[FLYER_SECTIONS]) {
  static uint8_t lookup[6*FLYER_COUNT], drawings[3*FLIGHT_DRAWINGS], palettes[3*FLYER_COUNT];
  static uint8_t layouts[FLIGHT_DRAWINGS*(10*(2+3*2+14)+2)];
  static uint8_t packed[FLIGHT_DRAWINGS][PACKED_CAPACITY(MAX_TILES*32)];
  static uint8_t bank[21*32], extra[24*32];
  uint8_t *layout = layouts;
  unsigned starts[FLIGHT_DRAWINGS];
  size_t address = 0x90000, size = 0, tail = 0;
  for(unsigned i = 0; i < FLIGHT_DRAWINGS; i++) {
    SpriteTile tiles[MAX_TILES] = {0};
    starts[i] = 0xda58+(layout-layouts);
    if(!split_drawing(i,tiles,&layout)) return false;
    pointer(drawings+3*i,address);
    size_t length = compress_tiles(tiles,sheets[i].count,4,packed[i]);
    if(!length) return false;
    out[6+i] = (Section){address,length,packed[i]};
    /* Odd lengths have an unrelated byte before the next even address. */
    address += length+(length&1);
  }
  /* The first 21 palettes follow the drawings in bank 12. */
  for(unsigned i = 0; i < FLYER_COUNT; i++) {
    const FlightStyle *style = &flightStyles[i];
    if(style->drawing >= FLIGHT_DRAWINGS || style->colorCount > 16) return false;
    word(lookup+2*i,0x913f+3*style->drawing);
    word(lookup+2*(FLYER_COUNT+i),starts[style->drawing]);
    word(lookup+2*(2*FLYER_COUNT+i),0x919f+3*i);
    pointer(palettes+3*i,i < 21 ? address+size : 0x9a0d4+tail);
    uint8_t *colors = i < 21 ? bank+size : extra+tail;
    for(unsigned j = 0; j < style->colorCount; j++) word(colors+2*j,style->colors[j]);
    if(i < 21) size += 2*style->colorCount;
    else tail += 2*style->colorCount;
  }
  static uint8_t lines[FLYER_COUNT];
  for(unsigned i = 0; i < FLYER_COUNT; i++) lines[i] = flightStyles[i].lineColor ? 0xff : 0;
  out[8+FLIGHT_DRAWINGS] = (Section){0x20fc2,sizeof lines,lines};
  static uint8_t angles[FLYER_COUNT];
  for(unsigned i = 0; i < FLYER_COUNT; i++) angles[i] = flightStyles[i].bankAngle;
  out[7+FLIGHT_DRAWINGS] = (Section){0x20a8f,sizeof angles,angles};
  static uint8_t selection[REV1_ENEMIES];
  for(unsigned i = 0; i < REV1_ENEMIES; i++) {
    Flyer id = battle_flyer(i);
    selection[i] = id == FLYER_COUNT ? 0xff : id;
  }
  out[6+FLIGHT_DRAWINGS] = (Section){0xe8c67,sizeof selection,selection};
  out[0] = (Section){0x20fef,sizeof lookup,lookup};
  out[1] = (Section){0x2113f,sizeof drawings,drawings};
  out[2] = (Section){0x2119f,sizeof palettes,palettes};
  out[3] = (Section){0x25a58,layout-layouts,layouts};
  out[4] = (Section){address,size,bank};
  out[5] = (Section){0x9a0d4,tail,extra};
  return true;
}
