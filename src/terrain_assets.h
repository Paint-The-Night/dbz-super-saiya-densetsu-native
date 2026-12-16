#ifndef TERRAIN_ASSETS_H
#define TERRAIN_ASSETS_H
#include "engine/flight.h"
#include "engine/travel.h"

typedef struct {
  Terrain map;
  TerrainPage pages[PAGE_IDS];
  uint8_t key[8];
} TerrainAssets;

/* Zero-initialize in place. Resolve an emulator descriptor against the engine maps.
 * Descriptor contains height, width, layout address and tile set address. */
bool load_terrain(TerrainAssets *assets, const uint8_t *descriptor);

/* Map zero's initial player and camera, before the first field input. */
bool start_overworld(FieldState *state, const Terrain *map);
bool load_overworld(TerrainAssets *assets, TerrainArt *art);

bool load_field_map(TerrainAssets *assets, unsigned map);
/* Select the original exit list before applying story-dependent layout changes. */
bool load_arrival(TerrainAssets *assets, FieldState *field, MapExits *exits,
                  Arrival arrival, uint8_t storyFlags);
bool decode_exits(MapExits *out, const uint8_t *data, size_t size);
#endif
