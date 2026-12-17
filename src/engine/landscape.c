#include "landscape.h"
#include "graphics.h"
#include <string.h>

#include "layouts.inc"
#include "map_pages.inc"

#define TILE(id,palette,rule) {(id) | ((palette)<<10), rule}
#define FLIP_X(id,palette,rule) TILE((id)|0x4000,palette,rule)
#define FLIP_Y(id,palette,rule) TILE((id)|0x8000,palette,rule)
#define EVENT(id) (64+(id))
#include "landscapes.inc"

#define RGB(r,g,b) ((r) | ((g)<<5) | ((b)<<10))
#include "terrain_colors.inc"
#include "outdoor_colors.inc"

static const char *const earth_rows[][8] = {
#include "earth_tiles.inc"
};
static const char *const room_rows[][8] = {
#include "room_tiles.inc"
};

const LandscapeCell *landscape_cell(bool indoors, unsigned index) {
  if(indoors) return index < sizeof indoor / sizeof *indoor ? &indoor[index] : NULL;
  return index < sizeof outdoor / sizeof *outdoor ? &outdoor[index] : NULL;
}

static bool expand_page(TerrainPage *page, unsigned source, bool indoors) {
  if(source >= PAGE_IDS || (source >= FIRST_ROOM_PAGE) != indoors) return false;
  for(unsigned y = 0; y < 16; y++) {
    for(unsigned x = 0; x < 16; x++) {
      const LandscapeCell *cell = landscape_cell(indoors, map_pages[source][y][x]);
      if(!cell) return false;
      for(unsigned i = 0; i < 4; i++) {
        unsigned row = 2*y + i/2, col = 2*x + i%2;
        page->tiles[row][col] = cell->parts[i].tile;
        page->collision[row][col] = cell->parts[i].surface;
      }
    }
  }
  return true;
}

bool build_landscape(Terrain *map, TerrainPage pages[PAGE_IDS], unsigned id) {
  if(!map || !pages || id >= LAYOUT_IDS || layout_sources[id] >= LAYOUT_IDS) return false;
  const MapLayout *layout = &layouts[layout_sources[id]];
  unsigned count = layout->width * layout->height;
  if(!count || count > sizeof layout->pages) return false;
  bool indoors = id >= MAP_COUNT, seen[PAGE_IDS] = {false};
  for(unsigned i = 0; i < count; i++) {
    unsigned page = layout->pages[i];
    if(page >= PAGE_IDS) return false;
    if(!seen[page] && !expand_page(&pages[page], page_sources[page], indoors)) return false;
    seen[page] = true;
  }
  *map = (Terrain){layout->width, layout->height, layout->pages, pages, indoors};
  return true;
}

bool load_outdoor_art(TerrainArt *art, unsigned map) {
  if(!art || map >= MAP_COUNT || outdoor_schemes[map] >= OUTDOOR_SCHEMES) return false;
  memset(art, 0, sizeof *art);
  unsigned scheme = outdoor_schemes[map];
  memcpy(art->colors+2, outdoor_colors[scheme], sizeof outdoor_colors[scheme]);
  if(!scheme) animate_earth_water(art,8);
  return load_strips(art->pixels, EARTH_TILES, 16, earth_rows, sizeof earth_rows / sizeof *earth_rows);
}

void animate_earth_water(TerrainArt *art, unsigned frame) {
  const uint16_t *cycle[] = {outdoor_colors[0][2],earth_phase[0],earth_phase[1],earth_phase[0]};
  memcpy(art->colors[4],cycle[frame/8%4],sizeof art->colors[4]);
}

bool load_earth_art(TerrainArt *art) {
  return load_outdoor_art(art, 0);
}

bool load_room_art(TerrainArt *art, unsigned map) {
  if(!art || map < MAP_COUNT || map >= LAYOUT_IDS) return false;
  unsigned scheme = room_schemes[map-MAP_COUNT];
  if(scheme >= ROOM_SCHEMES) return false;
  memset(art, 0, sizeof *art);
  memcpy(art->colors+2, room_colors+4*scheme, 4*sizeof art->colors[0]);
  for(unsigned i = 2; i < 6; i++) art->colors[i][0] = 0;
  return load_strips(art->pixels, ROOM_TILES, 16, room_rows, sizeof room_rows / sizeof *room_rows);
}
