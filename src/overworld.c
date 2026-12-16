#include "actor_assets.h"
#include "engine/graphics.h"
#include "object_assets.h"
#include "rom.h"
#include "terrain_assets.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
  uint8_t tiles[61][8][8];
  Palette palettes[2];
  ActorAssets actors;
  FieldObjects field;
} Buildings;

static bool load_buildings(Buildings *out, const uint8_t *rom, size_t size) {
  uint8_t tiles[61*32];
  if(!load_actor_assets(&out->actors, rom, size) ||
     !load_field_objects(&out->field, rom, 0, (uint8_t[STORY_BYTES]){0})) return false;
  if(unpack_graphics(rom+0x7ab95, 0x80000-0x7ab95, tiles, 48*32) != 48*32 ||
     unpack_graphics(rom+0x7af50, 0x80000-0x7af50, tiles+48*32, 13*32) != 13*32 ||
     !interleave_tiles(tiles, sizeof tiles)) return false;
  for(unsigned i = 0; i < 61; i++) decode_tile_4bpp(tiles+32*i, out->tiles[i]);
  for(unsigned i = 0; i < 2; i++) {
    const uint8_t *colors = rom + (i ? 0x8ed20 : 0x45c00);
    for(unsigned c = 0; c < 16; c++)
      out->palettes[i].colors[c] = colors[2*c] + 256u*colors[2*c+1];
  }
  return true;
}

static void draw_buildings(uint8_t *line, unsigned width, unsigned y, const Buildings *art) {
  for(unsigned i = WORLD_SLOTS; i-- > 0;) {
    const WorldObject *object = &art->field.objects[i];
    if(!object->occupied || object->id >= BUILDING_COUNT) continue;
    unsigned kind = object->kind;
    if(kind >= WORLD_POSES || art->actors.worldLarge[kind]) continue;
    for(unsigned j = art->actors.worldCounts[kind]; j-- > 0;) {
      SpritePart part = art->actors.worldParts[kind][j];
      unsigned row = y - (object->position.y + part.dy);
      unsigned palette = (part.attributes >> 1) & 7;
      if(row >= 8 || part.tile >= 61 || palette >= 2) continue;
      for(unsigned x = 0; x < 8; x++) {
        unsigned col = object->position.x + part.dx + x;
        unsigned ink = art->tiles[part.tile][row][x];
        if(!ink || col >= width) continue;
        unsigned color = art->palettes[palette].colors[ink];
        for(unsigned c = 0; c < 3; c++) {
          unsigned v = (color >> (5*c)) & 31;
          line[3*col+c] = (v << 3) | (v >> 2);
        }
      }
    }
  }
}

int main(int argc, char **argv) {
  bool buildings = argc == 4 && !strcmp(argv[3], "--buildings");
  if(argc != 3 && !buildings) {
    fprintf(stderr, "Usage: dbz-overworld rev1.sfc map.ppm [--buildings]\n");
    return 1;
  }
  size_t size;
  uint8_t *rom = dbz_read_rom(argv[1], &size);
  static TerrainAssets assets;
  static TerrainArt art;
  static Buildings houses;
  if(!rom || !load_overworld(&assets, &art, rom) ||
     (buildings && !load_buildings(&houses, rom, size))) {
    fprintf(stderr, "Cannot decode Japanese Rev 1 overworld\n");
    free(rom);
    return 1;
  }

  unsigned width = assets.map.width * 256, height = assets.map.height * 256;
  uint8_t *line = malloc(3 * width);
  FILE *out = line ? fopen(argv[2], "wbx") : NULL;
  bool ok = out && fprintf(out, "P6\n%u %u\n255\n", width, height) > 0;
  for(unsigned y = 0; ok && y < height; y++) {
    terrain_scanline(&assets.map, &art, (WorldPoint){0,y}, width, line);
    if(buildings) draw_buildings(line, width, y, &houses);
    ok = fwrite(line, 3, width, out) == width;
  }
  if(out && fclose(out)) ok = false;
  if(!ok) fprintf(stderr, "Cannot write new file %s\n", argv[2]);
  free(line);
  free(rom);
  return ok ? 0 : 1;
}
