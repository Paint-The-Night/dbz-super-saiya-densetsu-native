#include "terrain_check.h"

static unsigned word(const uint8_t *p) { return p[0] + 256u * p[1]; }
static WorldPoint point(const uint8_t *p) { return (WorldPoint){word(p), word(p + 2)}; }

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

static bool same(WorldPoint a, WorldPoint b) { return a.x == b.x && a.y == b.y; }

static bool same_exits(const MapExits *a, const MapExits *b) {
  if(a->count != b->count) return false;
  for(unsigned i = 0; i < a->count; i++) {
    const MapExit *p = &a->entries[i], *q = &b->entries[i];
    if(!same(p->position, q->position) || !same(p->arrival, q->arrival) ||
       p->destination != q->destination || p->shape != q->shape) return false;
  }
  return true;
}

static void observe_travel(TerrainCheck *c, unsigned pc, const uint8_t *rom,
                           const uint8_t *ram, bool mapped) {
  MapExits active;
  switch(pc) {
    case 0xec12:
      c->loading = mapped && load_exits(&c->exits, rom, ram[0x1a0]);
      if(!c->loading) { c->skipped++; return; }
      c->variant = map_variant(ram[0x1a0], ram[0x183]);
      break;
    case 0xec3a: case 0xec45:
      if(!c->loading) return;
      c->failed |= ram[0x1a0] != c->variant ||
        !decode_exits(&active, ram + 0x74c, 0x800 - 0x74c) || !same_exits(&active, &c->exits);
      c->loading = false;
      c->lists++;
      break;
    case 0xec76: {
      c->testing = mapped;
      if(!mapped) { c->skipped++; return; }
      c->travel = (Travel){ram[0x1a0], ram[0x1e5], ram[0x1f0], point(ram + 0x1aa),
                           (ram[0x1e7] & 128) != 0};
      c->transition = false;
      if(ram[0x1bc] & 1) return;
      if(!decode_exits(&active, ram + 0x74c, 0x800 - 0x74c)) {
        c->testing = false;
        c->skipped++;
        return;
      }
      const MapExit *gate = find_exit(point(ram + 0x1a2), active.entries, active.count);
      if(gate) {
        take_exit(&c->travel, gate, ram[0x183]);
        c->transition = true;
      }
      break;
    }
    case 0xec7c: case 0xec8c: case 0xed15:
      if(!c->testing) return;
      c->failed |= c->transition != (pc == 0xed15) || ram[0x1a0] != c->travel.map ||
        ram[0x1e5] != c->travel.previous || ram[0x1f0] != c->travel.saved ||
        !same(point(ram + 0x1aa), c->travel.arrival);
      if(c->transition) {
        c->failed |= ram[0x24] != 5 || ram[0x25] != 3 || ram[0x716] != 0xa1 ||
                     ram[0x1306] != 0x84 || ram[0x1308] != 0;
        c->transitions++;
      }
      c->testing = false;
      c->attempts++;
      break;
  }
}

static void predict_move(TerrainCheck *c, const uint8_t *ram) {
  unsigned flags = ram[0x700];
  c->oldPosition = point(ram + 0x33);
  c->follow = (FollowCamera){
    .position = c->oldPosition, .refreshX = flags & 2, .refreshY = flags & 8,
    .left = flags & 1, .up = flags & 4, .columnFirst = flags & 32, .loadWest = flags & 16
  };
  Terrain bounds = {.width = ram[0x703], .height = ram[0x702]};
  c->update = follow_player(&c->follow, &bounds, point(ram + 0x1a2));
  c->following = true;
}

static void check_move(TerrainCheck *c, const uint8_t *ram, unsigned pc) {
  FollowCamera f = c->follow;
  unsigned flags = f.left + 2 * f.refreshX + 4 * f.up + 8 * f.refreshY +
                   16 * f.loadWest + 32 * f.columnFirst;
  TerrainUpdate actual = pc == 0xeda1 ? KEEP_TILES : pc == 0xedad ? UPDATE_COLUMN : UPDATE_ROW;
  c->failed |= c->update != actual || flags != (ram[0x700] & 63) ||
    !same(c->oldPosition, point(ram + 0x1c)) || !same(f.position, point(ram + 0x33));
  c->following = false;
  c->moves++;
}

void observe_terrain(TerrainCheck *c, unsigned pc, const uint8_t *rom,
                     const uint8_t *ram, bool mapped) {
  if(pc < 0xed69) {
    observe_travel(c, pc, rom, ram, mapped);
    return;
  }
  const Terrain *map = &c->assets.map;
  switch(pc) {
    case 0xed69:
      if(mapped) predict_move(c, ram);
      else c->skipped++;
      break;
    case 0xeda1: case 0xedad: case 0xedb2:
      if(c->following) check_move(c, ram, pc);
      break;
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
          WorldPoint start = point(ram);
          if(c->following) c->failed |= !same(start, incoming_column(&c->follow));
          if(c->initializing) {
            WorldPoint expected = terrain_column_start(c->camera, c->initialColumn++);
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

static Facing direction(unsigned pad) {
  return direction_pressed(pad & 1, pad & 2, pad & 4, pad & 8);
}

static PlayerMotion read_player(const uint8_t *ram) {
  return (PlayerMotion){
    .position = point(ram + 0x1a2), .speed = point(ram + 0xd55),
    .facing = ram[0xd59], .course = direction(ram[0xd5e]),
    .flying = ram[0x1bc] & 1, .stopped = ram[0x1bc] & 32
  };
}

static bool known_terrain(const uint8_t *ram) {
  if(ram[0x1a1] & 128) return word(ram + 0x707) == 0xfa00 && ram[0x709] == 8;
  return word(ram + 0x707) == 0xefb0 && ram[0x709] == 9;
}

static Facing player_input(const uint8_t *ram) {
  return direction(ram[ram[0x1bc] & 1 ? 0x48 : 0x44]);
}

void predict_field(TerrainCheck *c, const uint8_t *rom, const uint8_t *ram,
                   const FieldObjects *objects) {
  if(!known_terrain(ram) || ram[0xd59] > FACE_RIGHT || !load_terrain(&c->assets, rom, ram + 0x702)) {
    c->skipped++;
    return;
  }
  c->expectedPlayer = read_player(ram);
  c->expectedCamera = (FollowCamera){.position = point(ram + 0x33)};
  c->expectedStep = update_field(&c->expectedPlayer, &c->expectedCamera, &c->assets.map,
                                 objects, player_input(ram), (ram[0x44] & 15) == 8);
  c->fieldPending = true;
}

void check_field(TerrainCheck *c, const uint8_t *ram) {
  if(!c->fieldPending) return;
  PlayerMotion actual = read_player(ram);
  PlayerMotion expected = c->expectedPlayer;
  c->failed |= !same(expected.position, actual.position) || expected.facing != actual.facing ||
    expected.course != actual.course || expected.stopped != actual.stopped ||
    !same(c->expectedCamera.position, point(ram + 0x33)) ||
    c->expectedStep.ground.surface != ram[0xd88];
  if(c->expectedStep.followed)
    c->failed |= c->update != c->expectedStep.update;
  c->fieldPending = false;
  c->fields++;
}

void observe_motion(TerrainCheck *c, unsigned pc, const uint8_t *rom,
                    const uint8_t *ram, bool mapped, bool carry) {
  switch(pc) {
    case 0x8401: case 0x82e3: case 0x8481: {
      if(!mapped || ram[0xd59] > FACE_RIGHT) { c->skipped++; return; }
      c->player = read_player(ram);
      unsigned pad = ram[c->player.flying ? 0x48 : 0x44] & 15;
      Facing input = direction(pad);
      if(pc == 0x8401) {
        if(input != FACE_NONE) c->player.facing = input;
        c->turning = true;
      } else if(pc == 0x82e3) {
        Terrain bounds = {.width = ram[0x703], .height = ram[0x702]};
        c->course = c->player.flying && pad ? pad : ram[0xd5e];
        bool moved = advance_player(&c->player, &bounds, input);
        c->scrollFlags = moved ? rom[0x83a0 + c->player.facing] : 0;
        c->stepping = true;
      } else {
        if(!known_terrain(ram) || !load_terrain(&c->assets, rom, ram + 0x702)) {
          c->skipped++;
          return;
        }
        c->contact = check_ground(&c->assets.map, &c->player, ram[0x1bc] & 15);
        c->probing = true;
        c->probes = 0;
      }
      break;
    }
    case 0x842d:
      if(!c->turning) return;
      c->failed |= ram[0xd59] != c->player.facing;
      c->turning = false;
      c->headings++;
      break;
    case 0x8305: case 0x839f:
      if(!c->stepping) return;
      c->failed |= !same(c->player.position, point(ram + 0x1a2)) ||
        c->player.stopped != ((ram[0x1bc] & 32) != 0) ||
        ram[0xd5e] != c->course || ram[0x700] != c->scrollFlags;
      c->stepping = false;
      c->steps++;
      break;
    case 0x8485:
      if(c->probing) c->probes++;
      break;
    case 0x8650: case 0x8667: case 0x8684: case 0x869f: case 0x86bc: case 0x86d7:
      if(!c->probing) return;
      c->failed |= c->contact.blocked != carry || c->contact.surface != ram[0xd88] ||
        c->contact.probes != c->probes ||
        (c->player.stopped || c->contact.stopFlight) != ((ram[0x1bc] & 32) != 0);
      if(c->contact.event)
        c->failed |= ram[0x1648] != 128 || ram[0x1d8] != c->contact.event;
      if(c->contact.enter)
        c->failed |= ram[0x24] != 5 || ram[0x25] != 3 || ram[0x716] != 0xa1 ||
                     ram[0x1306] != 0x84 || ram[0x1308] != 0;
      c->probing = false;
      c->collisions++;
      break;
  }
}
