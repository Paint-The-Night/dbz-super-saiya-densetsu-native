#include "terrain.h"

uint16_t terrain_tile(const Terrain *map, MapPoint pixel) {
  unsigned x = pixel.x / 256, y = pixel.y / 256;
  if(x >= map->width || y >= map->height) return 0;
  unsigned id = map->layout[y * map->width + x];
  return map->pages[id].tiles[pixel.y % 256 / 8][pixel.x % 256 / 8];
}

static uint16_t scroll_axis(unsigned focus, unsigned center, unsigned pages) {
  if(focus < center) return 0;
  unsigned scroll = focus - center;
  /* Only crossing into the last page triggers the eight-pixel inset. */
  if(scroll / 256 >= pages - 1) return (uint16_t)((pages - 1) * 256 - 8);
  return scroll;
}

MapPoint terrain_camera(const Terrain *map, MapPoint focus) {
  return (MapPoint){scroll_axis(focus.x, 136, map->width),
                    scroll_axis(focus.y, 128, map->height)};
}

static unsigned tile_offset(MapPoint pixel) {
  unsigned screen = pixel.x / 256 % 2;
  unsigned line = pixel.y / 8 % PAGE_TILES;
  return (screen * PAGE_TILES + line) * PAGE_TILES + pixel.x / 8 % PAGE_TILES;
}

void terrain_row(const Terrain *map, MapPoint camera, bool above, TerrainRow *row) {
  MapPoint pixel = {camera.x - 4, (camera.y / 8) * 8 + (above ? -8 : 240)};
  row->count = 0;
  /* A horizontal transfer cannot cross into the adjacent screen.
   * Starting on the last tile splits the strip into 1 + 32 + 1. */
  for(unsigned i = 0; i < ROW_TILES;) {
    unsigned available = PAGE_TILES - pixel.x / 8 % PAGE_TILES;
    unsigned count = ROW_TILES - i;
    if(count > available) count = available;
    row->runs[row->count++] = (TileRun){tile_offset(pixel), i, count};
    for(unsigned j = 0; j < count; j++, pixel.x += 8)
      row->tiles[i++] = terrain_tile(map, pixel);
  }
}

void terrain_column(const Terrain *map, MapPoint start, TerrainColumn *column) {
  column->destination = tile_offset((MapPoint){start.x, 0});
  for(unsigned i = 0; i < PAGE_TILES; i++, start.y += 8)
    column->tiles[start.y / 8 % PAGE_TILES] = terrain_tile(map, start);
}

MapPoint terrain_column_start(MapPoint camera, unsigned index) {
  /* At a half-tile horizontal offset the initial fill begins one row lower. */
  unsigned y = camera.y / 8 + (camera.x % 8 >= 4);
  return (MapPoint){(camera.x / 8 + index) * 8, y * 8};
}

void terrain_scanline(const Terrain *map, const TerrainArt *art, MapPoint start,
                      unsigned width, uint8_t *rgb) {
  while(width) {
    unsigned tile = terrain_tile(map, start);
    unsigned index = tile & 1023;
    unsigned palette = (tile >> 10) & 7;
    bool flipX = tile & 0x4000, flipY = tile & 0x8000;
    unsigned y = start.y % 8;
    const uint8_t *line = art->pixels[index][flipY ? 7 - y : y];
    for(unsigned x = start.x % 8; x < 8 && width; x++, start.x++, width--) {
      unsigned ink = line[flipX ? 7 - x : x] & 15;
      unsigned color = art->colors[palette][ink];
      for(unsigned channel = 0; channel < 3; channel++, color >>= 5) {
        unsigned intensity = color & 31;
        *rgb++ = (intensity << 3) | (intensity >> 2);
      }
    }
  }
}
