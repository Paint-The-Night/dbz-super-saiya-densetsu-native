#ifndef ENGINE_LANDSCAPE_H
#define ENGINE_LANDSCAPE_H
#include "terrain.h"

enum {
  MAP_COUNT = 48, ROOM_LAYOUTS = 16, LAYOUT_IDS = MAP_COUNT + ROOM_LAYOUTS,
  PAGE_IDS = 120, FIRST_ROOM_PAGE = 104, EARTH_TILES = 432, ROOM_TILES = 217,
  ROOM_SCHEMES = 7, OUTDOOR_SCHEMES = 10
};

typedef struct { uint8_t width, height, pages[12*12]; } MapLayout;
typedef uint16_t MapPage[16][16]; /* 16-pixel cells, left to right */
typedef struct { uint16_t tile; uint8_t surface; } LandscapeTile;
typedef struct { LandscapeTile parts[4]; } LandscapeCell;

extern const uint8_t layout_sources[LAYOUT_IDS], page_sources[PAGE_IDS];
extern const MapLayout layouts[LAYOUT_IDS];
extern const MapPage map_pages[PAGE_IDS];
extern const uint8_t room_schemes[ROOM_LAYOUTS];
extern const uint16_t room_colors[4*ROOM_SCHEMES][16], earth_phase[2][16];
void animate_earth_water(TerrainArt *art, unsigned frame);
extern const uint8_t outdoor_schemes[MAP_COUNT];
extern const uint16_t outdoor_colors[OUTDOOR_SCHEMES][4][16];

const LandscapeCell *landscape_cell(bool indoors, unsigned index);
/* Keep the caller's page buffer alive for as long as the map is in use. */
bool build_landscape(Terrain *map, TerrainPage pages[PAGE_IDS], unsigned id);
bool load_outdoor_art(TerrainArt *art, unsigned map);
bool load_earth_art(TerrainArt *art);
bool load_room_art(TerrainArt *art, unsigned map);
#endif
