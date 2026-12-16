#include "terrain_assets.h"
#include "layout_address.h"
#include <string.h>
#include "lorom.h"

static unsigned word(const uint8_t *p) { return p[0] + 256u * p[1]; }

bool load_terrain(TerrainAssets *assets, const uint8_t *descriptor) {
  if(assets->map.layout && !memcmp(assets->key, descriptor, 8)) return true;
  unsigned address = lorom_pointer(descriptor+2);
  unsigned atlas = lorom_pointer(descriptor+5);
  for(unsigned id = 0; id < LAYOUT_IDS; id++) {
    if(layout_sources[id] != id || address != 0x060002 + layout_address(id)) continue;
    if(atlas != (id >= MAP_COUNT ? 0x08fa00u : 0x09efb0u) ||
       descriptor[0] != layouts[id].height || descriptor[1] != layouts[id].width) return false;
    return load_field_map(assets, id);
  }
  return false;
}

bool load_field_map(TerrainAssets *assets, unsigned map) {
  if(map >= LAYOUT_IDS) return false;
  assets->map.layout = NULL;
  if(!build_landscape(&assets->map, assets->pages, map)) return false;
  /* The emulator adapter compares the current layout with the live descriptor.
   * Preserve the address of the page list for those comparisons. */
  unsigned address = layout_address(map)+2;
  unsigned atlas = assets->map.indoors ? 0x08fa00 : 0x09efb0;
  const uint8_t key[] = {assets->map.height, assets->map.width, address & 255,
                         address >> 8, 6, atlas & 255, (atlas >> 8) & 255, atlas >> 16};
  memcpy(assets->key, key, sizeof key);
  return true;
}

bool story_arrival(Arrival *out, const uint8_t *rom, unsigned map) {
  if(map >= 32) return false;
  const uint8_t *p = rom + 0x37cdf + 4 * map;
  *out = (Arrival){map, {word(p), word(p+2)}, FACE_DOWN};
  return true;
}

bool building_arrival(Arrival *out, const uint8_t *rom, unsigned building,
                      Facing facing, bool eventActive) {
  if(building >= BUILDING_COUNT) return false;
  unsigned kind = rom[0x16629 + 5 * building] & 31;
  unsigned layout = rom[0x163fb + kind];
  if(layout >= ROOM_LAYOUTS) return false;
  WorldPoint position = {128,168};
  if(building == 50) position.y = 120;
  if(building == 158 || building == 159) {
    facing = FACE_DOWN;
    if(building == 159) position = (WorldPoint){76,112};
    else position = eventActive ? (WorldPoint){128,142} : (WorldPoint){80,128};
  }
  *out = (Arrival){MAP_COUNT + layout, position, facing};
  return true;
}

bool building_return(Arrival *out, const uint8_t *rom, unsigned building) {
  if(building >= BUILDING_COUNT) return false;
  unsigned map = rom[0x3798d + building];
  if(map >= MAP_COUNT) return false;
  const uint8_t *p = rom + 0x16629 + 5 * building;
  *out = (Arrival){map, {word(p+1), word(p+3)+16}, FACE_DOWN};
  return true;
}

bool load_arrival(TerrainAssets *assets, FieldState *field, MapExits *exits,
                  const uint8_t *rom, Arrival arrival, uint8_t storyFlags) {
  unsigned map = arrival.map;
  MapExits gates = {0};
  if(map < MAP_COUNT) {
    if(!load_exits(&gates, rom, map)) return false;
    map = map_variant(map, storyFlags);
  }
  if((unsigned)arrival.facing > FACE_RIGHT || map >= LAYOUT_IDS ||
     layout_sources[map] >= LAYOUT_IDS) return false;
  const MapLayout *layout = &layouts[layout_sources[map]];
  if(arrival.position.x / 256 >= layout->width || arrival.position.y / 256 >= layout->height ||
     !load_field_map(assets, map) || !start_field(field, &assets->map, arrival.position, arrival.facing)) return false;
  *exits = gates;
  return true;
}

bool start_overworld(FieldState *state, const Terrain *map, const uint8_t *rom) {
  Arrival start;
  return story_arrival(&start, rom, 0) && start_field(state, map, start.position, start.facing);
}

bool load_overworld(TerrainAssets *assets, TerrainArt *art) {
  return load_field_map(assets, 0) && load_earth_art(art);
}

bool decode_exits(MapExits *out, const uint8_t *data, size_t size) {
  out->count = 0;
  while(size >= 2) {
    if(word(data) == 0xffff) return true;
    if(size < 10 || out->count == EXIT_CAPACITY) return false;
    unsigned type = data[9];
    ExitShape shape = DOOR;
    if(type & 0x80) shape = type & 0x40 ? EAST_EDGE : WEST_EDGE;
    else if(type) shape = type & 0x10 ? SOUTH_EDGE : NORTH_EDGE;
    out->entries[out->count++] = (MapExit){
      {word(data), word(data + 2)}, {word(data + 4), word(data + 6)}, data[8], shape
    };
    data += 10;
    size -= 10;
  }
  return false;
}

bool load_exits(MapExits *out, const uint8_t *rom, unsigned map) {
  if(map >= MAP_COUNT) return false;
  unsigned address = word(rom + 0x37a2d + map * 2);
  if(address < 0x8000) return false;
  return decode_exits(out, rom + 0x28000 + address, 0x10000 - address);
}

bool load_encounter_zone(EncounterZone *out, const uint8_t *rom, unsigned map, unsigned zone) {
  if(map >= MAP_COUNT || !zone || zone > 3) return false;
  unsigned base = word(rom + 0x156ea + 2 * map);
  unsigned offset = base + 8 * (zone - 1);
  if(base < 0x8000 || offset > 0xfff8) return false;
  memcpy(out->groups, rom + 0x8000 + offset, 8);
  return true;
}

bool load_regions(EncounterRegions *out, const uint8_t *rom, unsigned map) {
  if(map >= MAP_COUNT) return false;
  unsigned address = word(rom + 0x154a4 + map * 2);
  out->count = 0;
  while(address >= 0xd504 && address < 0xd62a) {
    const uint8_t *p = rom + 0x8000 + address;
    if(p[0] == 255) return true;
    if(out->count == 8 || address + 5 > 0xd62a || p[4] > 3) return false;
    out->entries[out->count++] = (EncounterRegion){
      p[0], p[1], p[2], p[3], p[4], rom[0x1562a + 4 * map + p[4]]
    };
    address += 5;
  }
  return false;
}
