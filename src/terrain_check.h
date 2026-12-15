#ifndef TERRAIN_CHECK_H
#define TERRAIN_CHECK_H
#include "terrain_assets.h"

typedef struct TerrainCheck {
  TerrainAssets assets;
  TerrainRow row;
  TerrainColumn column;
  MapPoint camera;
  uint16_t tile;
  unsigned initialColumn, queue, tiles, rows, columns, cameras, skipped;
  bool initializing, fetching, streamingRow, streamingColumn, positioning, failed;
} TerrainCheck;

void observe_terrain(TerrainCheck *check, unsigned pc, const uint8_t *rom,
                     const uint8_t *ram, bool mapped);
#endif
