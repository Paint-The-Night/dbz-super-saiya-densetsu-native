#include "art.h"
#include "layout_address.h"
#include "compress.h"
#include <string.h>

static void word(uint8_t *out, unsigned value) {
  out[0] = value;
  out[1] = value >> 8;
}

/* A cell occupies two columns on each of two consecutive 32-tile rows. */
static unsigned cell_origin(unsigned id) {
  return (id/16)*64 + (id%16)*2;
}

static bool pack_maps(Section *out) {
  static uint8_t index[0xf876-0xf1ee], pages[101][512];
  unsigned slot = 0;
  for(unsigned i = 0; i < PAGE_IDS; i++) {
    unsigned source = page_sources[i];
    if(source > i || page_sources[source] != source) return false;
    if(source != i) {
      memcpy(index+2*i, index+2*source, 2);
      continue;
    }
    /* No page pointer targets the slot at $0C:C400. */
    if(slot == 98) slot++;
    if(slot >= 101) return false;
    unsigned bank = 11 + slot/64, high = 128 + 2*(slot%64);
    word(index+2*i, bank*256 + high);
    for(unsigned y = 0; y < 16; y++) {
      for(unsigned x = 0; x < 16; x++) {
        unsigned cell = map_pages[i][y][x];
        if(!landscape_cell(i >= FIRST_ROOM_PAGE, cell)) return false;
        word(pages[slot]+2*(16*y+x), cell_origin(cell));
      }
    }
    slot++;
  }
  if(slot != 101) return false;
  for(unsigned i = 0; i < LAYOUT_IDS; i++) {
    unsigned address = layout_address(i);
    if(address < 0xf35e) return false;
    word(index+2*(PAGE_IDS+i), address);
    if(layout_sources[i] != i) continue;
    const MapLayout *layout = &layouts[i];
    unsigned length = layout->width*layout->height;
    if(!length || length > sizeof layout->pages || address+2+length > 0xf876) return false;
    uint8_t *dst = index+(address-0xf1ee);
    dst[0] = layout->width;
    dst[1] = layout->height;
    memcpy(dst+2, layout->pages, length);
  }
  out[0] = (Section){0x371ee, sizeof index, index};
  out[1] = (Section){0x58000, 98*512, (const uint8_t *)pages};
  out[2] = (Section){0x64600, 2*512, (const uint8_t *)(pages+99)};
  return true;
}

typedef struct {
  uint8_t tiles[2*1344], surfaces[1344];
} Atlas;

static bool pack_atlas(Section *out, Atlas *atlas, bool indoors) {
  unsigned cells = indoors ? 165 : 325;
  unsigned tiles = indoors ? 0x47a00 : 0x4efb0;
  unsigned rules = indoors ? 0x36575 : 0x36035;
  for(unsigned i = 0; i < cells; i++) {
    const LandscapeCell *cell = landscape_cell(indoors, i);
    if(!cell) return false;
    for(unsigned p = 0; p < 4; p++) {
      unsigned at = cell_origin(i) + (p/2)*32 + p%2;
      unsigned tile = cell->parts[p].tile;
      /* Tile attributes precede the low byte of the tile number. */
      atlas->tiles[2*at] = tile>>8;
      atlas->tiles[2*at+1] = tile;
      atlas->surfaces[at] = cell->parts[p].surface;
    }
  }
  /* The final two rows have only five cells. Leave their tails alone. */
  unsigned last = cell_origin(cells-1)+2;
  unsigned tail = cell_origin(cells-5)+32;
  out[0] = (Section){tiles, last*2, atlas->tiles};
  out[1] = (Section){tiles+2*tail, 20, atlas->tiles+2*tail};
  out[2] = (Section){rules, last, atlas->surfaces};
  out[3] = (Section){rules+tail, 10, atlas->surfaces+tail};
  return true;
}

bool pack_landscapes(Section out[LANDSCAPE_SECTIONS]) {
  static Atlas outside, inside;
  static uint8_t earth[PACKED_CAPACITY(EARTH_TILES*32)], rooms[PACKED_CAPACITY(ROOM_TILES*32)];
  static uint8_t colors[ROOM_SCHEMES+OUTDOOR_SCHEMES][128], pointers[LAYOUT_IDS*3], phase[2][64];
  if(!pack_maps(out) || !pack_atlas(out+3, &outside, false) ||
     !pack_atlas(out+7, &inside, true)) return false;
  TerrainArt art;
  if(!load_earth_art(&art)) return false;
  size_t length = compress_tiles(art.pixels, EARTH_TILES, 4, earth);
  if(!length) return false;
  out[11] = (Section){0x40d4c, length, earth};
  if(!load_room_art(&art, MAP_COUNT)) return false;
  length = compress_tiles(art.pixels, ROOM_TILES, 4, rooms);
  if(!length) return false;
  out[12] = (Section){0x43f20, length, rooms};

  for(unsigned i = 0; i < ROOM_SCHEMES+OUTDOOR_SCHEMES; i++) {
    for(unsigned p = 0; p < 4; p++) {
      const uint16_t *palette = i < ROOM_SCHEMES ? room_colors[4*i+p] : outdoor_colors[i-ROOM_SCHEMES][p];
      for(unsigned j = 0; j < 16; j++) word(colors[i]+32*p+2*j, palette[j]);
    }
    out[13+i] = (Section){0x64a00+256*i, 128, colors[i]};
  }
  for(unsigned i = 0; i < LAYOUT_IDS; i++) {
    unsigned scheme = i < MAP_COUNT ? ROOM_SCHEMES+outdoor_schemes[i] : room_schemes[i-MAP_COUNT];
    if(scheme >= ROOM_SCHEMES+OUTDOOR_SCHEMES) return false;
    word(pointers+3*i, 0xca00+scheme*256);
    pointers[3*i+2] = 12;
  }
  out[LANDSCAPE_SECTIONS-3] = (Section){0x37876, sizeof pointers, pointers};
  for(unsigned world = 0; world < 2; world++) {
    for(unsigned p = 0; p < 2; p++) {
      animate_map_water(&art,world ? 9 : 0,8*(p+1));
      for(unsigned i = 0; i < 16; i++) word(phase[world]+32*p+2*i,art.colors[4][i]);
    }
    out[LANDSCAPE_SECTIONS-2+world] = (Section){0x651c0+256*world,sizeof phase[world],phase[world]};
  }
  return true;
}
