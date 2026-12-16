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

bool load_arrival(TerrainAssets *assets, FieldState *field, MapExits *exits,
                  Arrival arrival, uint8_t storyFlags) {
  unsigned map = arrival.map;
  MapExits gates = {0};
  if(map < MAP_COUNT) {
    if(!load_exits(&gates, map)) return false;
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

bool start_overworld(FieldState *state, const Terrain *map) {
  Arrival start;
  return story_arrival(&start, 0) && start_field(state, map, start.position, start.facing);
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
