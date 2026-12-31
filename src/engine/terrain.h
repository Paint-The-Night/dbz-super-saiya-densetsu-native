#ifndef ENGINE_TERRAIN_H
#define ENGINE_TERRAIN_H
#include "world.h"
#include <stdint.h>
#include <stdbool.h>

enum { PAGE_TILES = 32, ROW_TILES = 34, MAX_ROW_RUNS = 3, INITIAL_COLUMNS = 35 };

/* TerrainPage stores one compact surface identifier per tile. */
typedef enum {
  OPEN_GROUND, WALK_BARRIER, FLIGHT_BARRIER, ENTRANCE = 16,
  LOWER_HALF_UP = 128, LOWER_HALF_DOWN, RISING_DIAGONAL, FALLING_DIAGONAL,
  WEST_SEAM, EAST_SEAM
} Surface;

typedef struct {
  uint16_t tiles[PAGE_TILES][PAGE_TILES];
  uint8_t collision[PAGE_TILES][PAGE_TILES];
} TerrainPage;
/* Page IDs are stored left to right, then top to bottom. Each page
 * covers 256 pixels on both axes. The caller owns both arrays. */
typedef struct {
  unsigned width, height;
  const uint8_t *layout;
  const TerrainPage *pages;
  bool indoors;
} Terrain;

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

uint16_t terrain_tile(const Terrain *map, WorldPoint pixel);
WorldPoint terrain_camera(const Terrain *map, WorldPoint focus);
WorldPoint terrain_column_start(WorldPoint camera, unsigned index);
void terrain_row(const Terrain *map, WorldPoint camera, bool above, TerrainRow *row);
void terrain_column(const Terrain *map, WorldPoint start, TerrainColumn *column);

typedef struct {
  uint8_t pixels[1024][8][8];
  uint16_t colors[8][16]; /* RGB555 */
} TerrainArt;

/* Paint the terrain layer at full brightness, using palette entry zero
 * as the backdrop. Output space is three RGB bytes per pixel. */
void terrain_scanline(const Terrain *map, const TerrainArt *art, WorldPoint start,
                      unsigned width, uint8_t *rgb);

typedef enum { KEEP_TILES, UPDATE_ROW, UPDATE_COLUMN } TerrainUpdate;
typedef struct {
  WorldPoint position;
  bool refreshX, refreshY, left, up;
  bool columnFirst, loadWest;
} FollowCamera;

TerrainUpdate follow_player(FollowCamera *camera, const Terrain *map, WorldPoint player);
WorldPoint incoming_column(const FollowCamera *camera);

/* Two side-by-side tile maps wrap every 512 by 256 pixels. */
typedef struct {
  uint16_t tiles[2*PAGE_TILES*PAGE_TILES];
} TerrainWindow;
void fill_terrain_window(TerrainWindow *window, const Terrain *map, WorldPoint camera);
void scroll_terrain_window(TerrainWindow *window, const Terrain *map,
                           const FollowCamera *camera, TerrainUpdate update);
void window_scanline(const TerrainWindow *window, const TerrainArt *art, WorldPoint start,
                     unsigned width, uint8_t *rgb);
#endif
