#include "terrain_assets.h"
#include "engine/graphics.h"
#include <string.h>
#include "lorom.h"

static unsigned word(const uint8_t *p) { return p[0] + 256u * p[1]; }
static bool decode_page(TerrainPage *page, const uint8_t *rom, unsigned id, unsigned atlas) {
  unsigned address = word(rom + 0x371ee + id * 2) * 256;
  const uint8_t *cells = lorom_span(rom, address, 512);
  if(!cells) return false;
  for(unsigned y = 0; y < 32; y++) {
    for(unsigned x = 0; x < 32; x++) {
      unsigned cell = word(cells + 2 * (16 * (y / 2) + x / 2));
      /* Each 16x16 cell selects the top left of a 2x2 tile block.
       * The atlas stores attribute bytes before tile numbers. */
      unsigned tile = (cell & 0x3fde) + 32 * (y % 2) + x % 2;
      const uint8_t *pair = lorom_span(rom, atlas + 2 * tile, 2);
      if(!pair) return false;
      page->tiles[y][x] = 256u * pair[0] + pair[1];
      const uint8_t *rule = NULL;
      if(atlas == 0x09efb0) rule = lorom_span(rom, 0x06e035 + tile, 1);
      if(atlas == 0x08fa00) rule = lorom_span(rom, 0x06e575 + tile, 1);
      page->collision[y][x] = rule ? *rule : FLIGHT_BARRIER;
    }
  }
  return true;
}

bool load_terrain(TerrainAssets *assets, const uint8_t *rom, const uint8_t *descriptor) {
  if(assets->map.layout && !memcmp(assets->key, descriptor, 8)) return true;
  assets->map.layout = NULL;
  unsigned h = descriptor[0], w = descriptor[1];
  const uint8_t *ids = lorom_span(rom, lorom_pointer(descriptor + 2), w * h);
  if(!w || !h || !ids) return false;
  unsigned atlas = lorom_pointer(descriptor + 5);
  bool seen[128] = {false};
  for(unsigned i = 0; i < w * h; i++) {
    unsigned id = ids[i];
    if(id >= 128) return false;
    if(!seen[id] && !decode_page(&assets->pages[id], rom, id, atlas))
      return false;
    seen[id] = true;
  }
  assets->map = (Terrain){w, h, ids, assets->pages, atlas == 0x08fa00};
  memcpy(assets->key, descriptor, 8);
  return true;
}

static bool load_layout(TerrainAssets *assets, const uint8_t *rom, unsigned map,
                        const Arrival *arrival) {
  if(map >= MAP_COUNT + ROOM_LAYOUTS) return false;
  unsigned header = word(rom + 0x372de + 2 * map);
  const uint8_t *size = lorom_span(rom, 0x060000 + header, 2);
  if(!size || header > 0xfffd) return false;
  if(arrival && (arrival->position.x / 256 >= size[0] ||
                 arrival->position.y / 256 >= size[1])) return false;
  unsigned layout = header + 2;
  unsigned atlas = map < MAP_COUNT ? 0x09efb0 : 0x08fa00;
  const uint8_t descriptor[] = {size[1],size[0],layout & 255,layout >> 8,6,
                                atlas & 255,(atlas >> 8) & 255,atlas >> 16};
  return load_terrain(assets, rom, descriptor);
}

bool load_field_map(TerrainAssets *assets, const uint8_t *rom, unsigned map) {
  return load_layout(assets, rom, map, NULL);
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
  if((unsigned)arrival.facing > FACE_RIGHT || !load_layout(assets, rom, map, &arrival) ||
     !start_field(field, &assets->map, arrival.position, arrival.facing)) return false;
  *exits = gates;
  return true;
}

bool start_overworld(FieldState *state, const Terrain *map, const uint8_t *rom) {
  Arrival start;
  return story_arrival(&start, rom, 0) && start_field(state, map, start.position, start.facing);
}

bool load_overworld(TerrainAssets *assets, TerrainArt *art, const uint8_t *rom) {
  const unsigned palettes[] = {0x65100, 0x65120, 0x651c0, 0x65160};
  if(!load_field_map(assets, rom, 0)) return false;

  enum { TILE_COUNT = 432, BYTES_PER_TILE = 32 };
  uint8_t planes[TILE_COUNT * BYTES_PER_TILE];
  if(unpack_graphics(rom + 0x40d4c, 0x8000 - 0xd4c, planes, sizeof planes) != sizeof planes ||
     !interleave_tiles(planes, sizeof planes)) return false;

  memset(art, 0, sizeof *art);
  for(unsigned p = 0; p < 4; p++)
    for(unsigned i = 0; i < 16; i++)
      art->colors[p + 2][i] = word(rom + palettes[p] + 2 * i);

  for(unsigned i = 0; i < TILE_COUNT; i++)
    decode_tile_4bpp(planes + i * BYTES_PER_TILE, art->pixels[i]);
  return true;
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

bool load_room_art(TerrainArt *art, const uint8_t *rom, unsigned map) {
  if(map < MAP_COUNT || map >= MAP_COUNT+ROOM_LAYOUTS) return false;
  const uint8_t *palette = lorom_span(rom, lorom_pointer(rom+0x37876+3*map), 128);
  uint8_t planes[217*32];
  if(!palette || unpack_graphics(rom+0x43f20, 0x40e0, planes, sizeof planes) != sizeof planes ||
     !interleave_tiles(planes, sizeof planes)) return false;
  memset(art, 0, sizeof *art);
  for(unsigned i = 0; i < 64; i++)
    art->colors[2+i/16][i%16] = i%16 ? word(palette+2*i) : 0;
  for(unsigned i = 0; i < sizeof planes/32; i++)
    decode_tile_4bpp(planes+32*i, art->pixels[i]);
  return true;
}
