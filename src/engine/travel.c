#include "travel.h"
#include "travel_data.inc"

const uint8_t scroll_flags[4] = {
  [FACE_DOWN]=0x80, [FACE_UP]=0xc0, [FACE_LEFT]=0x30, [FACE_RIGHT]=0x20
};

bool story_arrival(Arrival *out, unsigned map) {
  if(!out || map >= STORY_MAPS) return false;
  *out = (Arrival){map, story_starts[map], FACE_DOWN};
  return true;
}

bool load_exits(MapExits *out, unsigned map) {
  if(!out || map >= MAP_COUNT || travel_maps[map].exits >= EXIT_LISTS) return false;
  *out = map_exits[travel_maps[map].exits];
  return out->count <= EXIT_CAPACITY;
}

bool load_regions(EncounterRegions *out, unsigned map) {
  if(!out || map >= MAP_COUNT || travel_maps[map].regions >= REGION_LISTS) return false;
  const TravelMap *route = &travel_maps[map];
  const RegionList *regions = &region_lists[route->regions];
  if(regions->count > REGION_LIMIT) return false;
  out->count = regions->count;
  for(unsigned i = 0; i < out->count; i++) {
    RegionArea area = regions->entries[i];
    if(area.zone > 3) return false;
    out->entries[i] = (EncounterRegion){
      area.left, area.right, area.top, area.bottom, area.zone, route->pressure[area.zone]
    };
  }
  return true;
}

bool load_encounter_zone(EncounterZone *out, unsigned map, unsigned zone) {
  if(!out || map >= MAP_COUNT || !zone || zone > 3) return false;
  unsigned index = travel_maps[map].firstRow+zone-1;
  /* Maps without random encounters can point one past the last row. */
  if(index >= ENCOUNTER_ROWS) return false;
  *out = encounter_rows[index];
  return true;
}
