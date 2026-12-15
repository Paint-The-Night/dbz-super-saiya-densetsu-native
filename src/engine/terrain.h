#ifndef ENGINE_TERRAIN_H
#define ENGINE_TERRAIN_H
#include <stdint.h>
#include <stdbool.h>

enum { PAGE_TILES = 32, ROW_TILES = 34, MAX_ROW_RUNS = 3, INITIAL_COLUMNS = 35 };

typedef struct { uint16_t tiles[PAGE_TILES][PAGE_TILES]; } TerrainPage;
/* Page IDs are stored left to right, then top to bottom. Each page
 * covers 256 pixels on both axes. The caller owns both arrays. */
typedef struct {
  unsigned width, height;
  const uint8_t *layout;
  const TerrainPage *pages;
} Terrain;

typedef struct { uint16_t x, y; } MapPoint;
typedef struct {
  unsigned destination; /* word offset in two adjacent 32x32 tile maps */
  unsigned first, count;
} TileRun;
typedef struct {
  uint16_t tiles[ROW_TILES];
  unsigned count;
  TileRun runs[MAX_ROW_RUNS];
} TerrainRow;
typedef struct {
  uint16_t tiles[PAGE_TILES];
  unsigned destination;
} TerrainColumn;

uint16_t terrain_tile(const Terrain *map, MapPoint pixel);
MapPoint terrain_camera(const Terrain *map, MapPoint focus);
MapPoint terrain_column_start(MapPoint camera, unsigned index);
void terrain_row(const Terrain *map, MapPoint camera, bool above, TerrainRow *row);
void terrain_column(const Terrain *map, MapPoint start, TerrainColumn *column);

typedef struct {
  uint8_t pixels[1024][8][8];
  uint16_t colors[8][16]; /* RGB555 */
} TerrainArt;

/* Paint the terrain layer at full brightness, using palette entry zero
 * as the backdrop. Output space is three RGB bytes per pixel. */
void terrain_scanline(const Terrain *map, const TerrainArt *art, MapPoint start,
                      unsigned width, uint8_t *rgb);
#endif
