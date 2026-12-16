#include "engine/cast.h"
#include "engine/residents.h"
#include "engine/graphics.h"
#include "rom.h"
#include "terrain_assets.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
  uint8_t tiles[61][8][8];
  Palette palettes[2];
  FieldObjects field;
} Buildings;

static bool load_buildings(Buildings *out) {
  FieldAppearance look = {0};
  FieldSpriteArt art = {0};
  if(!load_scenery(&out->field, 0, (uint8_t[STORY_BYTES]){0}) ||
     !select_field_appearance(&look, 0, -1, NULL, false) ||
     !load_field_sprites(&art, look)) return false;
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
    if(kind >= WORLD_POSES || scenery_poses[kind].large) continue;
    for(unsigned j = scenery_poses[kind].count; j-- > 0;) {
      SpritePart part = scenery_poses[kind].parts[j];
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

/* Start from the outdoor sprite set so a partial indoor transfer keeps
 * the right tiles. Leave out the player to show every resident. */
static bool building_preview(uint8_t screen[256][256][3], unsigned id) {
  FieldObjects people;
  if(!load_room_objects(&people, id, (uint8_t[STORY_BYTES]){0})) return false;
  TerrainPage pages[PAGE_IDS];
  Terrain room;
  TerrainArt background;
  FieldSpriteArt art = {0};
  FieldAppearance look = {0};
  ActorAssets cast;
  ActorFrame frame = {0};
  unsigned map = scenery_records[id].returnMap;
  if(!build_landscape(&room, pages, people.map) || room.width != 1 || room.height != 1 ||
     !load_room_art(&background, people.map) ||
     !select_field_appearance(&look, map, -1, NULL, false) || !load_field_sprites(&art, look) ||
     !select_field_appearance(&look, people.map, id, NULL, false) || !load_field_sprites(&art, look) ||
     !load_actor_assets(&cast) || !draw_field_objects(&frame, &cast, &people, (WorldView){0}, 0))
    return false;
  for(unsigned y = 0; y < 256; y++)
    terrain_scanline(&room, &background, (WorldPoint){0,y}, 256, screen[y][0]);
  paint_field_sprites(screen, 256, &art, &frame);
  return true;
}

int main(int argc, char **argv) {
  bool interior = argc == 4 && !strcmp(argv[1], "--building");
  bool buildings = !interior && (argc == 3 || argc == 4) && !strcmp(argv[argc-1], "--buildings");
  bool outdoor = argc == 4 && !strcmp(argv[1], "--map");
  bool room = argc == 4 && !strcmp(argv[1], "--room");
  if(argc != 2 && argc != 3 && !buildings && !room && !outdoor && !interior) {
    fprintf(stderr, "Usage: dbz-overworld map.ppm [--buildings]\n       dbz-overworld --map 0..47 map.ppm\n       dbz-overworld --room 0..15 room.ppm\n       dbz-overworld --building 0..159 interior.ppm\n       dbz-overworld rev1.sfc map.ppm [--buildings]\n");
    return 1;
  }
  if(interior) {
    char *end;
    long id = strtol(argv[2], &end, 10);
    static uint8_t screen[256][256][3];
    if(end == argv[2] || *end || id < 0 || id >= BUILDING_COUNT || !building_preview(screen, id)) {
      fprintf(stderr, "Cannot render building %s (expected 0 to 159)\n", argv[2]);
      return 1;
    }
    FILE *out = fopen(argv[3], "wbx");
    bool ok = out && fprintf(out, "P6\n256 256\n255\n") > 0 &&
              fwrite(screen, 1, sizeof screen, out) == sizeof screen;
    if(out && fclose(out)) ok = false;
    if(!ok) fprintf(stderr, "Cannot write new file %s\n", argv[3]);
    return ok ? 0 : 1;
  }
  size_t size = 0;
  bool withRom = !room && !outdoor && argc == (buildings ? 4 : 3);
  uint8_t *rom = withRom ? dbz_read_rom(argv[1], &size) : NULL;
  const char *path = (room || outdoor) ? argv[3] : withRom ? argv[2] : argv[1];
  static TerrainAssets assets;
  static TerrainArt art;
  static Buildings houses;
  if(outdoor) {
    char *end;
    long id = strtol(argv[2], &end, 10);
    if(end == argv[2] || *end || id < 0 || id >= MAP_COUNT ||
       !load_field_map(&assets, id) || !load_outdoor_art(&art, id)) {
      fprintf(stderr, "Expected a map number from 0 to 47\n");
      return 1;
    }
  } else if(room) {
    char *end;
    long id = strtol(argv[2], &end, 10);
    if(end == argv[2] || *end || id < 0 || id >= ROOM_LAYOUTS ||
       !load_field_map(&assets, MAP_COUNT+id) || !load_room_art(&art, MAP_COUNT+id)) {
      fprintf(stderr, "Expected a room number from 0 to 15\n");
      return 1;
    }
  } else if((withRom && !rom) || !load_overworld(&assets, &art) ||
            (buildings && !load_buildings(&houses))) {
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
