#include "terrain_check.h"

static unsigned word(const uint8_t *p) { return p[0] + 256u * p[1]; }
static MapPoint point(const uint8_t *p) { return (MapPoint){word(p), word(p + 2)}; }

static bool transfer(const uint8_t *slot, unsigned mode, unsigned offset,
                     unsigned source, unsigned length) {
  return slot[0] == mode && word(slot + 1) == 0x6000 + offset &&
         word(slot + 3) == source && !slot[5] && word(slot + 6) == length;
}

static bool matches(const uint8_t *buffer, const uint16_t *tiles, unsigned count) {
  for(unsigned i = 0; i < count; i++)
    if(word(buffer + 2 * i) != tiles[i]) return false;
  return true;
}

void observe_terrain(TerrainCheck *c, unsigned pc, const uint8_t *rom,
                     const uint8_t *ram, bool mapped) {
  const Terrain *map = &c->assets.map;
  switch(pc) {
    case 0xf089: case 0xef11: case 0xef9b: case 0xf14d:
      if(!mapped || !load_terrain(&c->assets, rom, ram + 0x702)) {
        c->skipped++;
        return;
      }
      if(pc == 0xf089) {
        c->tile = terrain_tile(map, point(ram));
        c->fetching = true;
      } else if(pc == 0xf14d) {
        c->camera = terrain_camera(map, point(ram + 0x1a2));
        c->positioning = true;
        c->initializing = true;
        c->initialColumn = 0;
      } else {
        c->queue = 0x800;
        while(c->queue < 0x880 && ram[c->queue] & 128) c->queue += 8;
        if(pc == 0xef11) {
          MapPoint start = point(ram);
          if(c->initializing) {
            MapPoint expected = terrain_column_start(c->camera, c->initialColumn++);
            c->failed |= start.x != expected.x || start.y != expected.y;
          }
          terrain_column(map, start, &c->column);
          c->streamingColumn = true;
        } else {
          terrain_row(map, point(ram + 0x33), ram[0x700] & 4, &c->row);
          c->streamingRow = true;
        }
      }
      break;
    case 0xf088: case 0xf14c:
      if(!c->fetching) return;
      c->failed |= word(ram + 4) != c->tile;
      c->fetching = false;
      c->tiles++;
      break;
    case 0xf19d: /* before the initial column uploads */
      if(!c->positioning) return;
      c->failed |= word(ram + 0x33) != c->camera.x || word(ram + 0x35) != c->camera.y;
      c->positioning = false;
      c->cameras++;
      break;
    case 0xf1eb:
      if(!c->initializing) return;
      c->failed |= c->initialColumn != INITIAL_COLUMNS ||
        word(ram + 0x35) != ((ram[0x1a1] & 128) ? 0 : c->camera.y);
      c->initializing = false;
      break;
    case 0xef9a:
      if(!c->streamingColumn) return;
      c->failed |= !matches(ram + 0x880, c->column.tiles, PAGE_TILES) ||
        !transfer(ram + c->queue, 0x81, c->column.destination, 0x880, 64);
      c->streamingColumn = false;
      c->columns++;
      break;
    case 0xf081:
      if(!c->streamingRow) return;
      c->failed |= !matches(ram + 0x900, c->row.tiles, ROW_TILES);
      for(unsigned i = 0; i < c->row.count; i++) {
        TileRun run = c->row.runs[i];
        c->failed |= !transfer(ram + c->queue + 8 * i, 0x80, run.destination,
                               0x900 + 2 * run.first, 2 * run.count);
      }
      c->streamingRow = false;
      c->rows++;
      break;
  }
}
