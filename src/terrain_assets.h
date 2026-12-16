#ifndef TERRAIN_ASSETS_H
#define TERRAIN_ASSETS_H
#include "engine/flight.h"

typedef struct {
  Terrain map;
  TerrainPage pages[128];
  uint8_t key[8];
} TerrainAssets;

/* Zero-initialize in place and use one image per instance. The validated 1 MiB Rev 1 image must outlive the decoded map.
 * Descriptor contains height, width, layout address and tile set address. */
bool load_terrain(TerrainAssets *assets, const uint8_t *rom, const uint8_t *descriptor);

/* Map zero's initial player and camera, before the first field input. */
bool start_overworld(FieldState *state, const Terrain *map, const uint8_t *rom);
bool load_overworld(TerrainAssets *assets, TerrainArt *art, const uint8_t *rom);

enum { MAP_COUNT = 48, EXIT_CAPACITY = 17 };
typedef struct { MapExit entries[EXIT_CAPACITY]; unsigned count; } MapExits;
bool decode_exits(MapExits *out, const uint8_t *data, size_t size);
bool load_exits(MapExits *out, const uint8_t *rom, unsigned map);
typedef struct { EncounterRegion entries[8]; unsigned count; } EncounterRegions;
bool load_regions(EncounterRegions *out, const uint8_t *rom, unsigned map);
bool load_encounter_zone(EncounterZone *out, const uint8_t *rom, unsigned map, unsigned zone);
#endif
