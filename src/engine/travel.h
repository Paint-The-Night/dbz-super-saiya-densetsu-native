#ifndef ENGINE_TRAVEL_H
#define ENGINE_TRAVEL_H
#include "scenery.h"

enum {
  STORY_MAPS = 32, EXIT_CAPACITY = 17, EXIT_LISTS = 30, REGION_LISTS = 23,
  REGION_LIMIT = 8, ENCOUNTER_ROWS = 25
};
typedef struct { MapExit entries[EXIT_CAPACITY]; unsigned count; } MapExits;
typedef struct { EncounterRegion entries[REGION_LIMIT]; unsigned count; } EncounterRegions;
typedef struct { uint8_t left, right, top, bottom, zone; } RegionArea;
typedef struct { RegionArea entries[REGION_LIMIT]; unsigned count; } RegionList;
typedef struct { uint8_t exits, regions, firstRow, pressure[4]; } TravelMap;

extern const WorldPoint story_starts[STORY_MAPS];
extern const TravelMap travel_maps[MAP_COUNT];
extern const MapExits map_exits[EXIT_LISTS];
extern const RegionList region_lists[REGION_LISTS];
extern const EncounterZone encounter_rows[ENCOUNTER_ROWS];
extern const uint8_t scroll_flags[4];

bool story_arrival(Arrival *out, unsigned map);
bool load_exits(MapExits *out, unsigned map);
bool load_regions(EncounterRegions *out, unsigned map);
bool load_encounter_zone(EncounterZone *out, unsigned map, unsigned zone);
#endif
