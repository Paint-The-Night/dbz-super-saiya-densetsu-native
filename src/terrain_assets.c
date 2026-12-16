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
      /* Only the overworld collision table is verified. Other atlases
       * remain available for graphics, with movement disabled. */
      const uint8_t *rule = atlas == 0x09efb0 ? lorom_span(rom, 0x06e035 + tile, 1) : NULL;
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
  bool seen[128] = {false};
  for(unsigned i = 0; i < w * h; i++) {
    unsigned id = ids[i];
    if(id >= 128) return false;
    if(!seen[id] && !decode_page(&assets->pages[id], rom, id, lorom_pointer(descriptor + 5)))
      return false;
    seen[id] = true;
  }
  assets->map = (Terrain){w, h, ids, assets->pages};
  memcpy(assets->key, descriptor, 8);
  return true;
}

/* $00:92FB computes the scroll restored at $00:8CBD after the
 * initial tile uploads. At the last page the low byte is cleared. */
static unsigned arrival_scroll(unsigned position, unsigned center, unsigned pages) {
  unsigned scroll = position > center ? position - center : 0;
  return scroll / 256 + 1 >= pages ? scroll - scroll % 256 : scroll;
}

bool start_overworld(FieldState *state, const Terrain *map, const uint8_t *rom) {
  /* The arrival table is indexed by map at $06:FCDF. */
  WorldPoint start = {word(rom + 0x37cdf), word(rom + 0x37ce1)};
  if(start.x / 256 >= map->width || start.y / 256 >= map->height) return false;
  *state = (FieldState){
    .player = {.position=start, .speed={1,1}, .facing=FACE_DOWN, .course=FACE_NONE},
    .camera.position={arrival_scroll(start.x, 128, map->width),
                      arrival_scroll(start.y, 120, map->height)}
  };
  return true;
}

bool load_overworld(TerrainAssets *assets, TerrainArt *art, const uint8_t *rom) {
  /* $00:8E26 reads width and height before the layout bytes.
   * The outdoor tileset at $09:EFB0 is selected at $00:8C25. */
  unsigned header = word(rom + 0x372de);
  const uint8_t *size = lorom_span(rom, 0x060000 + header, 2);
  if(!size || header > 0xfffd) return false;
  unsigned layout = header + 2;
  const uint8_t world[] = {size[1],size[0],layout & 255,layout >> 8,6,0xb0,0xef,9};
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
