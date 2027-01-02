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
  /* No layout refers to this 8 by 9 interior on the page between
   * slots 97 and 99. Preserve it without adding a playable destination. */
  static const uint8_t unusedRoom[9][8] = {
    {1, 2, 2, 2, 2, 2, 2, 13},
    {3, 43, 109, 110, 111, 112, 44, 12},
    {3, 14, 14, 113, 114, 14, 14, 12},
    {53, 54, 54, 127, 128, 54, 54, 59},
    {55, 154, 61, 115, 116, 154, 123, 124},
    {55, 153, 117, 118, 119, 120, 125, 126},
    {55, 61, 152, 121, 122, 61, 152, 58},
    {55, 152, 61, 61, 153, 61, 153, 58},
    {56, 57, 57, 57, 57, 57, 57, 60}
  };
  for(unsigned y = 0; y < 9; y++)
    for(unsigned x = 0; x < 8; x++)
      word(pages[98]+2*((y+2)*16+x+4), cell_origin(unusedRoom[y][x]));
  out[0] = (Section){0x371ee, sizeof index, index};
  out[1] = (Section){0x58000, 99*512, (const uint8_t *)pages};
  out[2] = (Section){0x64600, 2*512, (const uint8_t *)(pages+99)};
  return true;
}

/* Atlas entries put the attributes before the low byte of the tile id. */
static void atlas_tile(uint8_t *tiles, unsigned at, unsigned id) {
  tiles[2*at] = id >> 8;
  tiles[2*at+1] = id;
}

/* The banks continue past the last playable cells with overlapping
 * 32-tile strips. Keep them out of the engine's collision tables. */
static void room_tail(uint8_t *tiles) {
  for(unsigned y = 0; y < 2; y++) {
    unsigned line = (20+y)*32;
    atlas_tile(tiles,line+10,y ? 15 : 0xe3ff);
    atlas_tile(tiles,line+11,y ? 16 : 0);
    for(unsigned x = 12; x < 32; x++) {
      unsigned id;
      if(x < 16) id = 0x14f-x%2;
      else if(x < 26) id = 0x14f+x-16;
      else if(x < 29) id = 0x177+x-26;
      else if(x < 31) id = y ? 0x14f+x-16 : 0x17c+x-29;
      else id = 0x15e;
      atlas_tile(tiles,line+x,id+16*y);
    }
    for(unsigned x = 0; x < 32; x++) {
      unsigned id = (x < 7 ? 0x163 : 0x15f)+x;
      atlas_tile(tiles,line+64+x,id+16*y);
    }
  }
}

static unsigned outdoor_strip_tile(unsigned id) {
  if(id == 0x36 || id == 0x37 || id == 0x3a || id == 0x3b || id == 0x66 || id == 0x67)
    return id | 0x0c00;
  if(id >= 0x9a && id <= 0xbe) {
    static const uint8_t palettes[] = {
      2,2,3,2,2,2, 3,2,2,2,3,2,2,2,3,2,3,2,2,3,2,3,
      2,3,3,2,2,3,2,3,0,2,3,2,3,2,0
    };
    return id | (palettes[id-0x9a]<<10);
  }
  if(id >= 0x159 && id <= 0x173) return id | 0x0400;
  return id;
}

static void outdoor_tail(uint8_t *tiles) {
  /* The first two strips begin after five four-tile cells. */
  for(unsigned y = 0; y < 2; y++)
    for(unsigned x = 0; x < 22; x++)
      atlas_tile(tiles,(40+y)*32+10+x,(x >= 16 && x < 20 ? x-16 : x)+16*y-1);
  for(unsigned y = 0; y < 23; y++)
    for(unsigned x = 0; x < 32; x++) {
      unsigned id = y < 11 ? 16*y+x-1 : 0x14f+16*(y-11)+x;
      if(y == 2 && x == 30) id = 0xffff;
      if(y == 11 && (x < 2 || x == 8 || x == 9)) id = 15+x%2;
      atlas_tile(tiles,(42+y)*32+x,outdoor_strip_tile(id));
    }
}

static bool pack_atlas(Section *out, bool indoors) {
  static uint8_t roomTiles[0x600], outdoorTiles[0x1050];
  static uint8_t roomSurfaces[22*32], outdoorSurfaces[42*32];
  uint8_t *tiles = indoors ? roomTiles : outdoorTiles;
  uint8_t *surfaces = indoors ? roomSurfaces : outdoorSurfaces;
  unsigned cells = indoors ? 165 : 325;
  for(unsigned i = 0; i < cells; i++) {
    const LandscapeCell *cell = landscape_cell(indoors, i);
    if(!cell) return false;
    for(unsigned p = 0; p < 4; p++) {
      unsigned at = cell_origin(i) + (p/2)*32 + p%2;
      atlas_tile(tiles,at,cell->parts[p].tile);
      surfaces[at] = cell->parts[p].surface;
    }
  }
  if(indoors) {
    room_tail(tiles);
    out[0] = (Section){0x47a00,sizeof roomTiles,tiles};
    out[1] = (Section){0x36575,sizeof roomSurfaces,surfaces};
  } else {
    outdoor_tail(tiles);
    out[0] = (Section){0x4efb0,sizeof outdoorTiles,tiles};
    out[1] = (Section){0x36035,sizeof outdoorSurfaces,surfaces};
  }
  return true;
}

bool pack_landscapes(Section out[LANDSCAPE_SECTIONS]) {
  static uint8_t earth[PACKED_CAPACITY(EARTH_TILES*32)], rooms[PACKED_CAPACITY(ROOM_TILES*32)];
  static uint8_t colors[ROOM_SCHEMES+OUTDOOR_SCHEMES][128], pointers[(LAYOUT_IDS+5)*3], phase[2][64];
  if(!pack_maps(out) || !pack_atlas(out+3, false) ||
     !pack_atlas(out+5, true)) return false;
  TerrainArt art;
  if(!load_earth_art(&art)) return false;
  size_t length = compress_tiles(art.pixels, EARTH_TILES, 4, earth);
  if(!length) return false;
  out[7] = (Section){0x40d4c, length, earth};
  if(!load_room_art(&art, MAP_COUNT)) return false;
  length = compress_tiles(art.pixels, ROOM_TILES, 4, rooms);
  if(!length) return false;
  out[8] = (Section){0x43f20, length, rooms};

  for(unsigned i = 0; i < ROOM_SCHEMES+OUTDOOR_SCHEMES; i++) {
    for(unsigned p = 0; p < 4; p++) {
      const uint16_t *palette = i < ROOM_SCHEMES ? room_colors[4*i+p] : outdoor_colors[i-ROOM_SCHEMES][p];
      for(unsigned j = 0; j < 16; j++) word(colors[i]+32*p+2*j, palette[j]);
    }
    out[9+i] = (Section){0x64a00+256*i, 128, colors[i]};
  }
  for(unsigned i = 0; i < LAYOUT_IDS; i++) {
    unsigned scheme = i < MAP_COUNT ? ROOM_SCHEMES+outdoor_schemes[i] : room_schemes[i-MAP_COUNT];
    if(scheme >= ROOM_SCHEMES+OUTDOOR_SCHEMES) return false;
    word(pointers+3*i, 0xca00+scheme*256);
    pointers[3*i+2] = 12;
  }
  /* Five more room palette pointers follow the indexed layouts. */
  for(unsigned i = 0; i < 5; i++) {
    uint8_t *entry = pointers+3*(LAYOUT_IDS+i);
    word(entry, i ? 0xcb00 : 0xce00);
    entry[2] = 12;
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
