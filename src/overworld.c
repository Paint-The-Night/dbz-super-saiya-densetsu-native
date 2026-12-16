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
  FieldAppearance look = {0};
  FieldSpriteArt art = {0};
  if(!load_actor_assets(&out->actors, rom, size) ||
     !load_field_objects(&out->field, rom, 0, (uint8_t[STORY_BYTES]){0}) ||
     !select_field_appearance(&look, rom, 0, -1, NULL, false) ||
     !load_field_sprites(&art, rom, look)) return false;
  /* Building tiles start in the second sprite page. */
  for(unsigned i = 0; i < 61; i++) decode_tile_4bpp(art.tiles+8192+32*i, out->tiles[i]);
  memcpy(out->palettes, art.palettes, sizeof out->palettes);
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
  bool room = argc == 4 && !strcmp(argv[1], "--room");
  if(argc != 2 && argc != 3 && !buildings && !room) {
    fprintf(stderr, "Usage: dbz-overworld map.ppm\n       dbz-overworld --room 0..15 room.ppm\n       dbz-overworld rev1.sfc map.ppm [--buildings]\n");
    return 1;
  }
  size_t size = 0;
  bool withRom = buildings || argc == 3;
  uint8_t *rom = withRom ? dbz_read_rom(argv[1], &size) : NULL;
  const char *path = room ? argv[3] : withRom ? argv[2] : argv[1];
  static TerrainAssets assets;
  static TerrainArt art;
  static Buildings houses;
  if(room) {
    char *end;
    long id = strtol(argv[2], &end, 10);
    if(end == argv[2] || *end || id < 0 || id >= ROOM_LAYOUTS ||
       !load_field_map(&assets, MAP_COUNT+id) || !load_room_art(&art, MAP_COUNT+id)) {
      fprintf(stderr, "Expected a room number from 0 to 15\n");
      return 1;
    }
  } else if((withRom && !rom) || !load_overworld(&assets, &art) ||
            (buildings && !load_buildings(&houses, rom, size))) {
    fprintf(stderr, "Cannot decode Japanese Rev 1 overworld\n");
    free(rom);
    return 1;
  }

  unsigned width = assets.map.width * 256, height = assets.map.height * 256;
  uint8_t *line = malloc(3 * width);
  FILE *out = line ? fopen(path, "wbx") : NULL;
  bool ok = out && fprintf(out, "P6\n%u %u\n255\n", width, height) > 0;
  for(unsigned y = 0; ok && y < height; y++) {
    terrain_scanline(&assets.map, &art, (WorldPoint){0,y}, width, line);
    if(buildings) draw_buildings(line, width, y, &houses);
    ok = fwrite(line, 3, width, out) == width;
  }
  if(out && fclose(out)) ok = false;
  if(!ok) fprintf(stderr, "Cannot write new file %s\n", path);
  free(line);
  free(rom);
  return ok ? 0 : 1;
}
