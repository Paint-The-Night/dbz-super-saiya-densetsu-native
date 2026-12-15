#include "terrain_assets.h"
#include "engine/graphics.h"
#include <string.h>

static unsigned word(const uint8_t *p) { return p[0] + 256u * p[1]; }
static unsigned pointer(const uint8_t *p) { return word(p) + 65536u * p[2]; }

static const uint8_t *span(const uint8_t *rom, unsigned address, unsigned length) {
  unsigned offset = address & 65535;
  if(address >= 0x200000 || offset < 32768 || length > 65536 - offset) return NULL;
  return rom + (address >> 16) * 32768 + (offset - 32768);
}

static bool decode_page(TerrainPage *page, const uint8_t *rom, unsigned id, unsigned atlas) {
  unsigned address = word(rom + 0x371ee + id * 2) * 256;
  const uint8_t *cells = span(rom, address, 512);
  if(!cells) return false;
  for(unsigned y = 0; y < 32; y++) {
    for(unsigned x = 0; x < 32; x++) {
      unsigned cell = word(cells + 2 * (16 * (y / 2) + x / 2));
      /* Each 16x16 cell selects the top left of a 2x2 tile block.
       * The atlas stores attribute bytes before tile numbers. */
      unsigned tile = (cell & 0x3fde) + 32 * (y % 2) + x % 2;
      const uint8_t *pair = span(rom, atlas + 2 * tile, 2);
      if(!pair) return false;
      page->tiles[y][x] = 256u * pair[0] + pair[1];
      /* Only the overworld collision table is verified. Other atlases
       * remain available for graphics, with movement disabled. */
      const uint8_t *rule = atlas == 0x09efb0 ? span(rom, 0x06e035 + tile, 1) : NULL;
      page->collision[y][x] = rule ? *rule : FLIGHT_BARRIER;
    }
  }
  return true;
}

bool load_terrain(TerrainAssets *assets, const uint8_t *rom, const uint8_t *descriptor) {
  if(assets->map.layout && !memcmp(assets->key, descriptor, 8)) return true;
  assets->map.layout = NULL;
  unsigned h = descriptor[0], w = descriptor[1];
  const uint8_t *ids = span(rom, pointer(descriptor + 2), w * h);
  if(!w || !h || !ids) return false;
  bool seen[128] = {false};
  for(unsigned i = 0; i < w * h; i++) {
    unsigned id = ids[i];
    if(id >= 128) return false;
    if(!seen[id] && !decode_page(&assets->pages[id], rom, id, pointer(descriptor + 5)))
      return false;
    seen[id] = true;
  }
  assets->map = (Terrain){w, h, ids, assets->pages};
  memcpy(assets->key, descriptor, 8);
  return true;
}

bool load_overworld(TerrainAssets *assets, TerrainArt *art, const uint8_t *rom) {
  /* Map descriptor and palette phase from the flight replay. */
  const uint8_t world[] = {11,9,0x60,0xf3,6,0xb0,0xef,9};
  const unsigned palettes[] = {0x65100, 0x65120, 0x651c0, 0x65160};
  if(!load_terrain(assets, rom, world)) return false;

  enum { TILE_COUNT = 432, BYTES_PER_TILE = 32 };
  uint8_t planes[TILE_COUNT * BYTES_PER_TILE];
  if(unpack_graphics(rom + 0x40d4c, 0x8000 - 0xd4c, planes, sizeof planes) != sizeof planes ||
     !interleave_tiles(planes, sizeof planes)) return false;

  memset(art, 0, sizeof *art);
  for(unsigned p = 0; p < 4; p++)
    for(unsigned i = 0; i < 16; i++)
      art->colors[p + 2][i] = word(rom + palettes[p] + 2 * i);

  for(unsigned i = 0; i < TILE_COUNT; i++) {
    const uint8_t *tile = planes + i * BYTES_PER_TILE;
    for(unsigned y = 0; y < 8; y++) {
      for(unsigned plane = 0; plane < 4; plane++) {
        unsigned bits = tile[(plane / 2) * 16 + y * 2 + plane % 2];
        for(unsigned x = 0; x < 8; x++)
          if(bits & (128u >> x)) art->pixels[i][y][x] |= 1u << plane;
      }
    }
  }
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
