#include "dialogue_assets.h"
#include "engine/cast.h"
#include "engine/growth.h"
#include "engine/impact.h"
#include "interaction_check.h"
#include "native.h"
#include "rom.h"
#include "terrain_check.h"
#include <stdlib.h>
#include <string.h>

static uint8_t *rom, ram[8192];
static unsigned factor, product, x, y;
static bool clearedColor;
static uint8_t commandWindow;
static TerrainCheck check;
#define CHECK(expr) do { if(!(expr)) { fprintf(stderr, "x=%u y=%u line %d: %s\n", x, y, __LINE__, #expr); exit(1); } } while(0)

static uint8_t read_byte(void *bus, uint32_t address) {
  (void)bus;
  unsigned offset = address & 65535;
  if(offset < sizeof ram) return ram[offset];
  if(offset == 0x4216) return product;
  if(offset == 0x4217) return product >> 8;
  CHECK(offset >= 0x8000 && address < 0x200000);
  return rom[(address >> 16) * 32768 + offset - 32768];
}

static void write_byte(void *bus, uint32_t address, uint8_t value) {
  (void)bus;
  if(address < sizeof ram) ram[address] = value;
  else if(address == 0x7e4800) commandWindow = value;
  else if(address > 0x7e4800 && address < 0x7e4c00) CHECK(value == 255);
  else if(address == 0x2132) { CHECK(value == 0xe0); clearedColor = true; }
  else if(address == 0x4202) factor = value;
  else if(address == 0x4203) product = factor * value;
  else CHECK(false);
}

static void idle(void *bus, bool waiting) { (void)bus; (void)waiting; }

static void run(unsigned entry, unsigned stop) {
  Cpu cpu = {.read=read_byte, .write=write_byte, .idle=idle,
             .k=6, .pc=entry, .sp=0x1ff, .mf=true, .i=true};
  observe_terrain(&check, entry, ram, true);
  for(unsigned step = 0; step < 10000; step++) {
    lakesnes_cpu_runOpcode(&cpu);
    if(cpu.k == 6 && (cpu.pc == stop || (entry == 0xf089 && cpu.pc == 0xf088))) {
      observe_terrain(&check, cpu.pc, ram, true);
      CHECK(!check.failed && !check.skipped);
      return;
    }
  }
  CHECK(false);
}

static void point(unsigned offset) {
  ram[offset] = x;
  ram[offset+1] = x >> 8;
  ram[offset+2] = y;
  ram[offset+3] = y >> 8;
}

/* Exercise a complete long-call routine, including any nested calls. */
static void run_world(unsigned entry) {
  Cpu cpu = {.read=read_byte, .write=write_byte, .idle=idle,
             .k=6, .pc=entry, .sp=0x1ff, .mf=true, .i=true};
  if(entry < 0x8700) cpu.k = 1;
  for(unsigned step = 0; step < 10000; step++) {
    if(cpu.k == 1) observe_motion(&check, cpu.pc, ram, true, cpu.c);
    if(cpu.k == 6 && cpu.pc >= 0xec12 && cpu.pc <= 0xf1eb)
      observe_terrain(&check, cpu.pc, ram, true);
    if(check.failed || check.skipped) {
      fprintf(stderr, "entry %04x pc %04x facing %u rule %02x/%02x blocked %u/%u probes %u/%u\n",
              entry, cpu.pc, ram[0xd59], ram[0xd88], check.contact.surface, cpu.c,
              check.contact.blocked, check.probes, check.contact.probes);
      CHECK(false);
    }
    if(cpu.sp == 0x1ff && read_byte(NULL, (cpu.k << 16) + cpu.pc) == 0x6b) return;
    lakesnes_cpu_runOpcode(&cpu);
  }
  CHECK(false);
}

static void test_movement(void) {
  ram[0xd55] = 3;
  ram[0xd57] = 4;
  for(unsigned i = 0; i < 4096; i++) {
    ram[0x1bc] = ((i >> 4) & 1) | ((i >> 5) & 1) * 32;
    ram[0xd59] = i >> 6 & 3;
    ram[0xd5e] = 1 << (i >> 8 & 3);
    ram[0x44] = ram[0x48] = i & 15;
    x = (unsigned[]){15,16,2287,2288}[i >> 10];
    y = (unsigned[]){15,16,2799,2800}[i >> 10];
    point(0x1a2);
    run_world(0x8401);
    run_world(0x82e3);
  }
  CHECK(check.steps == 4096 && check.headings == 4096);
}

static void test_collision(void) {
  bool seen[256] = {0};
  const Terrain *map = &check.assets.map;
  for(unsigned ty = 16; ty < 2800; ty += 8) {
    for(unsigned tx = 16; tx < 2288; tx += 8) {
      unsigned page = map->layout[ty / 256 * map->width + tx / 256];
      unsigned rule = map->pages[page].collision[ty / 8 % 32][tx / 8 % 32];
      if(seen[rule]) continue;
      seen[rule] = true;
      for(unsigned i = 0; i < 512; i++) {
        unsigned facing = i >> 6 & 3;
        ram[0xd59] = facing;
        ram[0x1bc] = i >> 8;
        x = tx + (i & 7) - (int[]){4,4,-8,8}[facing];
        y = ty + (i >> 3 & 7) - (int[]){4,-4,0,0}[facing];
        point(0x1a2);
        ram[0x24] = ram[0x25] = ram[0x716] = ram[0x1306] = 0;
        run_world(0x8481);
        CHECK((ram[0x24] == 5) == check.contact.enter);
      }
    }
  }
  CHECK(check.collisions == 9 * 512);
}

static void test_follow(void) {
  const unsigned positions[] = {0,1,3,4,7,8,250,251,252,253,254,255,256,257,2045,2048};
  const int distances[] = {-400,-5,-4,-3,-1,0,1,2,4,5,400};
  for(unsigned i = 0; i < sizeof positions / sizeof *positions; i++) {
    for(unsigned j = 0; j < sizeof distances / sizeof *distances; j++) {
      for(unsigned flags = 0; flags < 64; flags++) {
        memset(ram + 0x800, 0, 0x200);
        x = positions[i];
        y = i >= 14 ? x + 512 : x;
        point(0x33);
        int dx = distances[j], dy = distances[(j + i) % 11];
        x = (int)x + 128 + dx < 0 ? 0 : x + 128 + dx;
        y = (int)y + 120 + dy < 0 ? 0 : y + 120 + dy;
        point(0x1a2);
        ram[0x700] = flags;
        run_world(0xed69);
      }
    }
  }
  CHECK(check.moves == 11264);
}

static void test_travel(void) {
  const int offsets[] = {-17,-16,-15,-9,-8,-7,0,1,8,9,16,17};
  unsigned attempts = 0;
  for(unsigned map = 0; map < MAP_COUNT; map++) {
    for(unsigned flags = 0; flags < 8; flags++) {
      ram[0x1a0] = map;
      ram[0x183] = flags << 5;
      run_world(0xec12);
    }
    for(unsigned i = 0; i < check.exits.count; i++) {
      WorldPoint p = check.exits.entries[i].position;
      for(unsigned a = 0; a < 12; a++) {
        for(unsigned b = 0; b < 12; b++) {
          x = p.x + offsets[a];
          y = p.y + offsets[b];
          point(0x1a2);
          ram[0x1a0] = map;
          ram[0x1bc] = a == 0 && b == 0;
          ram[0x1e7] = (a & 1) << 7;
          ram[0x1f0] = 0x7f;
          ram[0x1308] = 1;
          run_world(0xec76);
          attempts++;
        }
      }
    }
  }
  CHECK(check.lists == 384 && check.attempts == attempts && check.transitions > 0);
  printf("%u exit checks, %u transitions\n", check.attempts, check.transitions);
}

/* Compare a single prediction at the field loop boundary with the entire
 * original control flow, including contact short circuits and transfers. */
static void test_field(void) {
  InteractionCheck tables = {0};
  load_interactions(&tables, rom);
  unsigned blocked = 0, contacts = 0, steps = 0;
  for(unsigned trial = 0; trial < 4096; trial++) {
    memset(ram + 0x800, 0, 0x1800);
    x = 144 + trial * 397 % 2000;
    y = 144 + trial * 691 % 2500;
    point(0x1a2);
    ram[0x1bc] = (trial >> 5) & 1;
    ram[0x44] = trial & 15;
    ram[0x48] = (trial >> 4) & 15;
    ram[0xd59] = (trial >> 8) & 3;
    ram[0xd5e] = 1 << (trial % 4);
    ram[0xd55] = 2;
    ram[0xd57] = 4;
    if(trial % 3) {
      unsigned slot = trial % 3 == 1 ? 0x1000 : 0x1180;
      ram[slot] = 0x80 | (trial % 32);
      ram[slot+1] = 0x30;
      point(slot+2);
    }
    x -= 124 + trial % 9;
    y -= 116 + trial % 9;
    point(0x33);
    FieldObjects objects = read_field_objects(&tables, ram);
    predict_field(&check, ram, &objects);
    CHECK(check.fieldPending);
    blocked += check.expectedStep.ground.blocked;
    contacts += check.expectedStep.contact.kind != CONTACT_NONE;
    steps += check.expectedStep.moved;
    Cpu cpu = {.read=read_byte, .write=write_byte, .idle=idle,
               .pc=0x976e, .sp=0x1ff, .mf=true, .i=true};
    bool followed = false;
    for(unsigned i = 0; i < 15000; i++) {
      if(cpu.k == 0 && cpu.pc == 0x978c) break;
      if(cpu.k == 6 && cpu.pc >= 0xed69 && cpu.pc <= 0xf1eb) {
        followed |= cpu.pc == 0xed69;
        observe_terrain(&check, cpu.pc, ram, true);
      }
      lakesnes_cpu_runOpcode(&cpu);
    }
    CHECK(cpu.k == 0 && cpu.pc == 0x978c && cpu.sp == 0x1ff);
    CHECK(followed == check.expectedStep.followed);
    check_field(&check, ram);
    CHECK(!check.failed && !check.skipped);
  }
  CHECK(check.fields == 4096 && blocked && contacts && steps);
  printf("Field loop: %u blocked by terrain, %u contacts, %u steps\n", blocked, contacts, steps);
}

static void test_landing(void) {
  InteractionCheck tables = {0};
  load_interactions(&tables, rom);
  unsigned clear = 0;
  for(unsigned i = 0; i < 4096; i++) {
    memset(ram, 0, sizeof ram);
    x = 500;
    y = 400;
    point(0x1a2);
    unsigned slot = i & 1 ? 0x1180 + 7 * (i % 16) : 0x1000 + 6 * (i % 32);
    ram[slot] = 128 | (i / 2 % 64);
    x += (i / 128) - 16;
    y += (i * 17 % 35) - 17;
    point(slot + 2);
    ram[0xd88] = i % 7 == 0;
    FieldState state = {.player = {.position = {500,400}, .flying = true}, .surface = ram[0xd88]};
    FieldObjects objects = read_field_objects(&tables, ram);
    bool allowed = select_flight(&state, &objects);
    Cpu cpu = {.read=read_byte, .write=write_byte, .idle=idle,
               .k=1, .pc=0x89bb, .sp=0x1ff, .mf=true, .i=true};
    for(unsigned j = 0; j < 2000; j++) {
      lakesnes_cpu_runOpcode(&cpu);
      if(cpu.k == 1 && (cpu.pc == 0x89c4 || cpu.pc == 0x89c6)) break;
    }
    CHECK(cpu.k == 1 && (cpu.pc == 0x89c4 || cpu.pc == 0x89c6));
    CHECK(cpu.c == allowed);
    clear += allowed;
  }
  CHECK(clear && clear < 4096);
}

/* Stop at the original routine's return, scene handoff or draw dispatch. */
static void flight_call(unsigned entry) {
  Cpu cpu = {.read=read_byte, .write=write_byte, .idle=idle, .k=entry >> 16,
             .pc=(uint16_t)entry, .sp=0x1ff, .mf=true, .i=true};
  FlightCheck *flight = &check.flight;
  for(unsigned i = 0; i < 500; i++) {
    unsigned pc = (cpu.k << 16) | cpu.pc;
    observe_flight(flight, pc, ram, true);
    if(flight->failed || flight->skipped) {
      fprintf(stderr,"entry %06x pc %06x phase %d/%u pose %u/%u pressure %u/%u delay %u/%u\n",
              entry, pc, flight->animation.phase, ram[0xd68], flight->animation.pose, ram[0x1e3],
              flight->clock.pressure, ram[0xd8a], flight->animation.delay, ram[0x59]);
      CHECK(false);
    }
    if(pc == 0x01894a || pc == 0x01811e || pc == 0x02d241 || pc == 0x008fff ||
       (cpu.sp == 0x1ff && read_byte(NULL, pc) == 0x6b)) return;
    lakesnes_cpu_runOpcode(&cpu);
  }
  CHECK(false);
}

static void test_flight(void) {
  /* Start after battle preparation and sample the actual pursuit roll.
   * The cartridge uses bit 7 for active and stores one less return. */
  for(unsigned mode = 0; mode < 3; mode++)
    for(unsigned pending = 0; pending <= 2; pending++)
      for(unsigned seed = 0; seed < 256; seed++) {
        PlayerMotion player = {.flying=mode != 0,.speed={mode == 2 ? 4 : 2,2}};
        ram[0x1bc] = (unsigned[]){0,1,65}[mode];
        ram[0x1bf] = pending ? pending+127 : 0;
        ram[0x2f] = seed;
        flight_call(0x02d262);
        unsigned expected = flight_pursuit(&player,seed,pending);
        CHECK(ram[0x1bf] == (expected ? expected+127 : 0));
      }
  FlightCheck *flight = &check.flight;
  for(unsigned trial = 0; trial < 256; trial++) {
    bool landing = trial & 1;
    memset(ram, 0, sizeof ram);
    x = 192;
    y = 241 + trial;
    point(0x1a2);
    ram[0xd59] = trial >> 1 & 3;
    ram[0x1bc] = landing ? 0xa1 : 0x80;
    ram[0xd8a] = 1 + trial % 15;
    ram[0xd55] = ram[0xd57] = landing ? 2 : 1;
    ram[0x4f] = trial >> 3;
    for(unsigned tick = 0; tick < 80; tick++) {
      flight_call(landing ? 0x018f81 : 0x0189c7);
      CHECK(!flight->animating);
      if(flight->animation.phase == COMPLETE) break;
      ram[0x4f]++;
    }
    CHECK(flight->animation.phase == COMPLETE);
  }

  for(unsigned i = 0; i < 1024; i++) {
    bool fast = i & 1;
    ram[0xd59] = i >> 1 & 3;
    ram[0x1bc] = 0x81 | (fast ? 64 : 0) | (i & 8 ? 32 : 0);
    ram[0xd8a] = 1 + i % 15;
    ram[0xd55] = ram[0xd57] = fast ? 4 : 2;
    ram[0x48] = (i >> 4 & 3) * 64;
    ram[0x47] = i & 64;
    flight_call(0x0180a2);
    flight_call(0x008ff1);
  }
  CHECK(flight->controls == 1024 && flight->pauses == 1024);

  for(unsigned i = 0; i < 16384; i++) {
    ram[0x51] = i;
    ram[0xd8a] = (i >> 4) & 15;
    ram[0xaa] = i & 256 ? 1 : 0;
    ram[0x1bc] = (i & 512 ? 1 : 0) | (i & 1024 ? 32 : 0);
    ram[0x44] = i & 2048 ? 4 : 0;
    ram[0x1a1] = i & 4096 ? 128 : 0;
    ram[0xd8b] = i & 8192 ? 1 : 0;
    flight_call(0x02d1f6);
  }
  CHECK(flight->ticks == 16384 && flight->due);

  for(unsigned map = 0; map < MAP_COUNT; map++) {
    EncounterRegions regions;
    CHECK(load_regions(&regions, map));
    ram[0x1a0] = map;
    for(unsigned i = 0; i < 256; i++) {
      ram[0x34] = i % 16;
      ram[0x36] = i / 16;
      ram[0x28] = i & 8 ? 128 : 0;
      ram[0x1bc] = (unsigned[]){0,1,65}[i % 3];
      ram[0xd55] = i % 3 == 2 ? 4 : 2;
      ram[0x1bf] = (uint8_t[]){0,128,129,130}[i % 4];
      flight_call(0x02d38b);
    }
    for(unsigned i = 0; i < regions.count; i++) {
      ram[0xd8b] = regions.entries[i].zone;
      if(!ram[0xd8b]) continue;
      for(unsigned index = 0; index < 8; index++) {
        ram[0x51] = index;
        flight_call(0x02d34a);
      }
    }
  }
  CHECK(flight->regions == MAP_COUNT * 256 && flight->groups == 416);
  printf("Flight: %u animation ticks, %u controls, %u timers, %u group selections\n",
         flight->animations, flight->controls, flight->ticks, flight->groups);
}

static unsigned call_map(unsigned entry) {
  Cpu cpu = {.read=read_byte, .write=write_byte, .idle=idle,
             .k=entry >> 16, .pc=(uint16_t)entry, .sp=0x1ff, .mf=true, .i=true};
  for(unsigned i = 0; i < 5000; i++) {
    unsigned pc = (cpu.k << 16) + cpu.pc;
    if(pc == 0x00939b || (cpu.sp == 0x1ff && read_byte(NULL, pc) == 0x6b))
      return cpu.a & 255;
    lakesnes_cpu_runOpcode(&cpu);
  }
  CHECK(false);
  return 0;
}

static bool matches_point(unsigned address, WorldPoint p) {
  return p.x == ram[address]+256u*ram[address+1] &&
         p.y == ram[address+2]+256u*ram[address+3];
}

static bool check_arrival(Arrival arrival) {
  CHECK(ram[0x1a0] == arrival.map && matches_point(0x1aa, arrival.position));
  CHECK(load_field_map(&check.assets, arrival.map));
  const Terrain *map = &check.assets.map;
  CHECK(map->width == ram[0x703] && map->height == ram[0x702]);
  FieldState field;
  if(!start_field(&field, map, arrival.position, arrival.facing)) return false;
  CHECK(matches_point(0x1a6, field.camera.position));
  return true;
}

static void check_object(WorldObject actual, WorldObject expected) {
  CHECK(actual.occupied == expected.occupied);
  if(!actual.occupied) return;
  CHECK(actual.id == expected.id && actual.passive == expected.passive);
  CHECK(actual.position.x == expected.position.x && actual.position.y == expected.position.y);
  CHECK(actual.halfWidth == expected.halfWidth && actual.halfHeight == expected.halfHeight);
}

static void check_sprites(const ActorFrame *frame) {
  CHECK(4*frame->count == ram[0x55]+256u*ram[0x56]);
  for(unsigned i = 0; i < frame->count; i++) {
    const uint8_t *p = ram + 0x400 + 4*i;
    unsigned high = (ram[0x600+i/4] >> (2*(i%4))) & 3;
    Sprite sprite = frame->sprites[i];
    CHECK(sprite.x == p[0] - ((high&1) ? 256 : 0) && sprite.y == p[1]);
    CHECK(sprite.tile == p[2] && sprite.attributes == p[3] && sprite.large == !!(high&2));
  }
}

/* Exercise every anchor on both sides of the view clipping boundaries.
 * Use the ROM loader to verify the map lists independently of visibility. */
static void test_field_overlays(void) {
  static const int edge[] = {-1,0,1,4,11,12,128,235,239,240,251,254,255};
  for(x = 0; x < MAP_COUNT; x++) {
    memset(ram,0,sizeof ram);
    ram[0x1a0] = x;
    call_map(0x0399b3);
    OverlayList list = x < OVERLAY_MAPS ? overlay_lists[map_overlays[x]] : (OverlayList){0};
    CHECK(list.count <= 8);
    for(y = 0; y < 8; y++) {
      unsigned slot = 0xc43+5*y;
      if(y >= list.count) {
        CHECK(!(ram[slot]&128));
        continue;
      }
      FieldOverlay site = overlay_sites[list.first+y];
      CHECK(ram[slot] == 128+site.shadow && matches_point(slot+1,site.position));
      for(unsigned i = 0; i < sizeof edge/sizeof *edge; i++)
        for(unsigned j = 0; j < sizeof edge/sizeof *edge; j++) {
          WorldPoint camera = {site.position.x-edge[i],site.position.y-edge[j]};
          ram[0x33] = camera.x;
          ram[0x34] = camera.x >> 8;
          ram[0x35] = camera.y;
          ram[0x36] = camera.y >> 8;
          ram[0x55] = ram[0x56] = 0;
          memset(ram+0x600,0,32);
          call_map(0x03994c);
          ActorFrame frame = {0};
          draw_field_overlays(&frame,x,camera);
          check_sprites(&frame);
        }
    }
  }
}

static void compare_population_sprites(const FieldObjects *objects, const ActorAssets *art) {
  WorldView view = {.clipParts=interior_map(objects->map),.bottom=240};
  ram[0x1e7] = x < MAP_COUNT ? rom[0x1641b+x] : 0;
  CHECK(view.clipParts == !!(ram[0x1e7]&128));
  if(x < MAP_COUNT) {
    const WorldObject *focus = objects->walkers[0].occupied ? objects->walkers : objects->objects;
    /* The resident held in pose 2 on map 16 is well away from slot zero. */
    for(unsigned i = 0; i < WALKER_SLOTS; i++)
      if(objects->fixedWalkers[i]) focus = &objects->walkers[i];
    if(focus->occupied) {
      view.camera.x = focus->position.x > 128 ? focus->position.x-128 : 0;
      view.camera.y = focus->position.y > 120 ? focus->position.y-120 : 0;
    }
  }
  ram[0x33] = view.camera.x;
  ram[0x34] = view.camera.x >> 8;
  ram[0x35] = view.camera.y;
  ram[0x36] = view.camera.y >> 8;
  for(unsigned phase = 0; phase < 2; phase++) {
    ram[0x55] = ram[0x56] = 0;
    memset(ram+0x600, 0, 32);
    ram[0x4f] = 16*phase;
    ActorFrame frame = {0};
    CHECK(draw_field_objects(&frame, art, objects, view, ram[0x4f]));
    ram[0x0e] = view.bottom;
    call_map(0x039158);
    call_map(0x0394a7);
    call_map(0x0399b3);
    call_map(0x03994c);
    check_sprites(&frame);
  }
}

static void test_ground_commands(void) {
  for(x = 0; x < MAP_COUNT; x++)
    for(y = 0; y < 2; y++) {
      memset(ram,0,sizeof ram);
      ram[0x1a1] = y ? 128 : 0;
      ram[0x1e7] = rom[0x1641b+x];
      commandWindow = 255;
      call_map(0x00982c);
      CHECK(commandWindow == (map_allows_flight(x,y) ? WALK_WINDOW : INDOOR_WINDOW));
    }
}

static void test_population(void) {
  static ActorAssets art;
  CHECK(load_actor_assets(&art));
  InteractionCheck tables = {0};
  load_interactions(&tables, rom);
  bool listed[256] = {0};
  FieldObjects objects;
  for(x = 0; x < MAP_COUNT + BUILDING_COUNT; x++) {
    bool indoors = x >= MAP_COUNT;
    for(y = 0; y < 34; y++) {
      uint32_t bits = y < 32 ? UINT32_C(1) << y : y == 32 ? 0 : UINT32_MAX;
      memset(ram, 0, sizeof ram);
      uint8_t flags[STORY_BYTES] = {0};
      if(y == 33) memset(flags, 255, sizeof flags);
      for(unsigned i = 0; i < 4; i++) flags[i] = bits >> (8*i);
      memcpy(ram+0x170, flags, sizeof flags);
      if(indoors) {
        unsigned building = x-MAP_COUNT;
        CHECK(load_room_objects(&objects, building, flags));
        ram[0x1a1] = 128;
        ram[0x1bd] = building;
        ram[0xd87] = rom[0x16629 + 5*building] & 31;
        ram[0x1a0] = call_map(0x008d2b);
      } else {
        CHECK(load_field_objects(&objects, x, flags));
        ram[0x1a0] = x;
      }
      call_map(indoors ? 0x039336 : 0x0393fa);
      call_map(0x0391fc);
      if(y >= 32) compare_population_sprites(&objects, &art);
      FieldObjects cpu = read_field_objects(&tables, ram);
      CHECK(objects.map == cpu.map && objects.eventBusy == cpu.eventBusy);
      for(unsigned i = 0; i < WORLD_SLOTS; i++) {
        check_object(objects.objects[i], cpu.objects[i]);
        if(!cpu.objects[i].occupied) continue;
        CHECK(objects.objects[i].kind == cpu.objects[i].kind);
        listed[cpu.objects[i].id] = true;
      }
      for(unsigned i = 0; i < WALKER_SLOTS; i++) {
        check_object(objects.walkers[i], cpu.walkers[i]);
        if(!cpu.walkers[i].occupied) continue;
        CHECK(objects.walkers[i].kind == (ram[0x1180+7*i] & 63));
        CHECK(objects.walkerFrames[i] == ram[0x1186+7*i]);
        CHECK(objects.events[i].enabled == cpu.events[i].enabled);
        CHECK(objects.events[i].event == cpu.events[i].event);
      }
      if(x == 5 || x == 16 || x == MAP_COUNT+50) {
        const int events[] = {-1,46,47,52,72};
        for(unsigned j = 0; j < sizeof events / sizeof *events; j++) {
          FieldObjects entry = objects;
          ram[0x1648] = events[j] < 0 ? 0 : 128;
          ram[0x1d8] = events[j] < 0 ? 0 : events[j];
          for(unsigned i = 0; i < WALKER_SLOTS; i++)
            ram[0x1186+7*i] = objects.walkerFrames[i];
          call_map(0x03d2f2);
          apply_entry_poses(&entry, indoors ? 50 : -1, events[j], flags);
          for(unsigned i = 0; i < WALKER_SLOTS; i++) {
            if(!entry.walkers[i].occupied) continue;
            CHECK(entry.walkerFrames[i] == (ram[0x1186+7*i]&127));
            CHECK(entry.fixedWalkers[i] == !!(ram[0x1186+7*i]&128));
          }
          compare_population_sprites(&entry, &art);
        }
      }
    }
  }
  CHECK(listed[8] && !listed[9] && !listed[10] && !listed[11] && listed[12]);
  CHECK(!load_field_objects(&objects, MAP_COUNT, ram));
  CHECK(!load_room_objects(&objects, BUILDING_COUNT, ram));
}

static void test_dialogue_names(void) {
  static const struct { unsigned token, count, table; } sets[] = {
    {0x8000, REV1_ENEMIES, 0x12ce8}, {0x4000, SUPPORT_TYPES, 0x130d9},
    {0x2000, NAMED_TECHNIQUES, 0x12ea6}, {0x1000, LABEL_NAMES, 0x13204}
  };
  NameBuffer storage;
  TextSpan name;
  for(x = 0; x < sizeof sets / sizeof *sets; x++) {
    for(y = 0; y < sets[x].count; y++) {
      const uint8_t *p = rom+sets[x].table+2*y;
      const uint8_t *original = rom+0x8000+p[0]+256u*p[1];
      CHECK(dialogue_insert(&name, &storage, sets[x].token+y));
      CHECK(name.size == original[0] && !memcmp(name.data, original+1, name.size));
    }
    CHECK(!dialogue_insert(&name, &storage, sets[x].token+sets[x].count));
  }
  CHECK(!dialogue_insert(&name, &storage, 0));
}

static void test_cues(void) {
  unsigned messages = 0, actions = 0;
  for(x = 0; x < FIELD_SCRIPTS; x++) {
    memset(ram, 0, sizeof ram);
    ram[0x739] = 128;
    ram[0x73a] = 7;
    ram[0x72c] = x;
    ram[0x72d] = x >> 8;
    DialogueCursor cursor = {.script=x};
    for(y = 0; y < 64; y++) {
      DialogueCue cue;
      CHECK(next_dialogue_cue(&cue, &cursor));
      call_map(0x01d37a);
      CHECK(cursor.position == ram[0x72a]+256u*ram[0x72b]);
      CHECK(cursor.bank == ram[0x733]);
      unsigned code = ram[0x12]+256u*ram[0x13];
      if(cue.kind == DIALOGUE_END) {
        CHECK(code == 0xf000);
        CHECK(!next_dialogue_cue(&cue, &cursor));
        break;
      }
      if(cue.kind == DIALOGUE_ACTION) {
        CHECK(code == 0xe000);
        /* Re-read an action after a bank change so the CPU exposes
         * the complete command word in the ordinary command path. */
        if(ram[0x11] == 0xd0) {
          ram[0x72a]--;
          call_map(0x01d37a);
        }
        CHECK(0xe000u + cue.value == ram[0x10]+256u*ram[0x11]);
        actions++;
        continue;
      }
      CHECK(!code && cue.value == ram[0x723]+256u*ram[0x724]);
      call_map(0x01cf3a);
      MessageBuffer encoded;
      CHECK(encode_message(&encoded, cue.text));
      size_t offset = ram[2]*32768 + ram[0]+256u*ram[1]-32768;
      CHECK(offset+encoded.size <= 0x100000 && !memcmp(encoded.bytes, rom+offset, encoded.size));
      messages++;
    }
    CHECK(y < 64);
  }
  CHECK(messages == 685 && actions == 103);
}

static void test_talk(void) {
  DialogueBook book;
  CHECK(load_dialogue_book(&book));
  InteractionCheck tables = {0};
  load_interactions(&tables, rom);
  for(x = 0; x < 105; x++) {
    unsigned speaker = x == 104 ? 108 : x;
    for(y = 0; y < 128; y++) {
      memset(ram, 0, sizeof ram);
      uint32_t bits = y < 32 ? UINT32_C(1)<<y : y == 32 ? 0 :
                      y == 33 ? UINT32_MAX : y * UINT32_C(2654435761);
      for(unsigned i = 0; i < 4; i++) ram[0x170+i] = bits >> (8*i);
      uint8_t flags[4];
      memcpy(flags, ram+0x170, sizeof flags);
      ram[0x1a1] = 128;
      ram[0x1b2] = 2;
      ram[0x100] = (y&1) ? 9 : 1;
      ram[0xb03] = (y&2) ? 14 : 13;
      SupportInventory bag = {.count=2,.cards={{ram[0x100],0},{0,0}}};
      TalkContext context = {.inventory=&bag, .leaderHp=ram[0xb03]};
      for(unsigned i = 0; i < 3; i++) {
        if(!(y & (4u<<i))) continue;
        unsigned path = i ? i+10 : 5;
        ram[0xb00+32*i] = 0xc0;
        ram[0xb1c+32*i] = path;
        context.presentPaths |= 1u << path;
      }
      Facing facing = y%4;
      ram[0xd59] = facing;
      ram[0x1a2] = ram[0x1a4] = 128;
      bool counter = y & 8;
      ram[0xd88] = counter ? 0x44 : 0;
      unsigned slot = y%WALKER_SLOTS;
      uint8_t *p = ram + 0x1180 + 7*slot;
      p[0] = 128;
      p[1] = speaker;
      int distance = counter ? 16 : 0;
      p[2] = 128 + (facing == FACE_RIGHT ? 4+distance : facing == FACE_LEFT ? -4-distance : 0);
      p[4] = 128 + (facing == FACE_DOWN ? 4+distance : facing == FACE_UP ? -8-distance : 0);
      if(y >= 120) p[2] = 32;
      InteractionQuery query = {.position={128,128}, .facing=facing};
      FieldObjects objects = read_field_objects(&tables, ram);
      TalkResult result;
      CHECK(talk_to_character(&result, &book, &query, objects.walkers, counter, context, flags));
      CHECK(result.slot == (y >= 120 ? WALKER_SLOTS : slot));
      clearedColor = false;
      call_map(0x039ae8);
      CHECK(result.clearColor == clearedColor);
      CHECK(result.acceptanceFlag == ram[0x7ad]);
      CHECK(!memcmp(flags, ram+0x170, sizeof flags));
      CHECK(matches_point(0x1a2, query.position));
      CHECK((result.script != NO_DIALOGUE) == (ram[0x71b] == 128));
      if(result.script != NO_DIALOGUE) CHECK(result.script == ram[0x72c]+256u*ram[0x72d]);
      CHECK(result.event == ram[0x1d8] && (result.event != 0) == (ram[0x1648] == 128));
      CHECK(matches_point(0x1640, (WorldPoint){result.inserts[0],result.inserts[1]}));
      CHECK(result.showQuantity == (ram[0x1610] == 0x84 && ram[0x1611] == 128 &&
                                    ram[0x1612] == 255 && ram[0xd53] == 40));
      CHECK(result.requestService == (ram[0x1d6] == 64 && ram[0x725] == 1));
    }
  }
}

static void test_arrivals(void) {
  Arrival arrival;
  unsigned outside = 0;
  for(x = 0; x < 32; x++) {
    memset(ram, 0, sizeof ram);
    ram[0x1a0] = x;
    call_map(0x00933a);
    CHECK(story_arrival(&arrival, x));
    if(!check_arrival(arrival)) {
      CHECK(x == 15 || x == 18);
      outside++;
    }
  }
  CHECK(outside == 2 && !story_arrival(&arrival, 32));

  for(x = 0; x < BUILDING_COUNT; x++) {
    for(y = 0; y < 8; y++) {
      memset(ram, 0, sizeof ram);
      ram[0x1bd] = x;
      ram[0x1648] = (y & 4) ? 128 : 0;
      ram[0xd59] = y & 3;
      CHECK(building_arrival(&arrival, x, y & 3, y & 4));
      CHECK(call_map(0x008d2b) == arrival.map);
      call_map(0x02d97d);
      CHECK(matches_point(0x1a2, arrival.position) && ram[0xd59] == arrival.facing);
    }
    ram[0x1a1] = 128;
    ram[0x1648] = 0;
    call_map(0x00929c);
    CHECK(building_return(&arrival, x));
    if(!check_arrival(arrival)) {
      CHECK(x >= 9 && x <= 11);
      outside++;
    }
  }
  CHECK(outside == 5);
  CHECK(!building_return(&arrival, BUILDING_COUNT));
  CHECK(!building_arrival(&arrival, BUILDING_COUNT, FACE_DOWN, false));
}

static void test_invasion(void) {
  InteractionCheck tables = {0};
  load_interactions(&tables,rom);
  /* Exercise both callers, the region entry and the free field tick. */
  for(x = 0; x < 512; x++) {
    for(y = 0; y < 32; y++) {
      memset(ram,0,sizeof ram);
      FieldObjects field;
      FieldParty party = {0};
      ram[0x1a0] = 5;
      uint8_t flags[32] = {[2]=0xa0|(x&15),[3]=0x80|((x>>4 & 15)<<1),[4]=0x42};
      memcpy(ram+0x170,flags,sizeof flags);
      for(unsigned i = 0; i < 2; i++) {
        unsigned slot = i ? 8 : 1, pos = 0xb00+32*slot;
        Hero *hero = &party.heroes[slot];
        hero->active = i || !(y&16);
        hero->withdrawn = y&(4<<i);
        hero->hp = 1;
        hero->level = ram[pos+2] = 8+i+((y>>i)&1);
        hero->path = ram[pos+28] = i ? PATH_GOHAN : PATH_PICCOLO;
        ram[pos] = !hero->active ? 0 : hero->withdrawn ? 128 : 192;
      }
      call_map(0x0393fa);
      CHECK(load_field_objects(&field,5,flags));
      call_map(x&256 ? 0x02d428 : 0x03f247);
      CHECK(prepare_invasion(&party,&field,flags) == !!(ram[0x173]&32));
      CHECK(!memcmp(flags,ram+0x170,sizeof flags));
      FieldObjects expected = read_field_objects(&tables,ram);
      for(unsigned i = 0; i < WALKER_SLOTS; i++) {
        check_object(field.walkers[i],expected.walkers[i]);
        if(field.walkers[i].occupied) CHECK(field.walkerFrames[i] == ram[0x1186+7*i]);
      }
      CHECK(!prepare_invasion(&party,&field,flags));
    }
  }
}

static void test_raditz_approach(void) {
  /* The cartridge reads past the roster on a failed lookup. Keep the
   * unused byte there zero, as in the initial Earth party. */
  for(x = 0; x < 64; x++) {
    for(y = 0; y < 64; y++) {
      memset(ram, 0, sizeof ram);
      FieldParty party = {0};
      ram[0x170] = x & 1 ? 8 : 0;
      ram[0x171] = x & 2 ? 8 : 0;
      for(unsigned j = 0; j < 2; j++) {
        unsigned slot = (x & 4) ? 8-j : j;
        unsigned pos = 0xb00+32*slot;
        Hero *hero = &party.heroes[slot];
        hero->path = ram[pos+28] = j ? PATH_PICCOLO : PATH_GOKU;
        hero->level = ram[pos+2] = j ? 1+y/8 : 1+y%8;
        hero->active = !(x & 32);
        hero->withdrawn = x & (8u << j);
        hero->hp = 80;
        ram[pos] = !hero->active ? 0 : hero->withdrawn ? 128 : 192;
      }
      bool expected = raditz_approaches(&party, ram+0x170);
      call_map(0x03f212);
      CHECK(ram[0x1648] == (expected ? 128 : 0));
      CHECK(ram[0x1d8] == (expected ? 2 : 0));
    }
  }
}

static void test_room_events(void) {
  for(x = 0; x < BUILDING_COUNT; x++) {
    for(y = 0; y < 16; y++) {
      memset(ram, 0, sizeof ram);
      ram[0x1a1] = 128;
      ram[0x1bd] = x;
      ram[0x170] = y;
      int event = room_entry_event(x, ram+0x170);
      call_map(0x03f7a4);
      CHECK(ram[0x1648] == (event < 0 ? 0 : 128));
      if(event >= 0) CHECK(ram[0x1d8] == event);
    }
  }
}

/* Compare the actual sprite entries, including the flight card's
 * shadow suppression and horizontal reflection when facing right. */
static void test_shadow_sprites(BattleSurface surface) {
  ActorPose poses[PLAYER_POSES];
  CHECK(load_player_poses(poses,0));
  ram[0x33] = x-128;
  ram[0x34] = (x-128)>>8;
  ram[0x35] = y-120;
  ram[0x36] = (y-120)>>8;
  for(unsigned trial = 0; trial < 32; trial++) {
    bool stopped = trial&1, flightCard = trial&2;
    unsigned tick = trial>>2&1;
    Facing facing = trial>>3;
    ram[0x1bc] = stopped ? 0xa1 : 0x81;
    ram[0x1648] = flightCard ? 128 : 0;
    ram[0x1d8] = 72;
    ram[0x4f] = tick;
    ram[0xd59] = facing;
    ram[0x55] = ram[0x56] = 0;
    run_world(0x81d3);
    ActorFrame frame = {0};
    if(flight_shadow_visible(stopped,tick,flightCard))
      draw_pose(&frame,poses,128,120+flight_shadow_offset(surface),0,false,240,facing == FACE_RIGHT);
    CHECK(ram[0x55] == 4*frame.count && !ram[0x56]);
    for(unsigned i = 0; i < frame.count; i++) {
      const uint8_t *sprite = ram+0x400+4*i;
      CHECK(sprite[0] == frame.sprites[i].x && sprite[1] == frame.sprites[i].y);
      CHECK(sprite[2] == frame.sprites[i].tile && sprite[3] == frame.sprites[i].attributes);
    }
  }
}

/* Sample every 32-pixel landscape square off-center so a lookup
 * that accidentally uses the player's exact tile is visible. */
static unsigned test_surface_grid(const Terrain *map, bool tested[4]) {
  unsigned count = 0;
  for(y = 29; y < map->height*256; y += 32) {
    for(x = 25; x < map->width*256; x += 32) {
      point(0x1a2);
      BattleSurface surface = battle_surface(map,(WorldPoint){x,y});
      ram[0x1e7] = surface == SEA_CELL ? 0x81 : 0x85;
      run_world(0x842e);
      CHECK(surface == ram[0x736]);
      if(x >= 128 && y >= 120 && !tested[surface]) {
        test_shadow_sprites(surface);
        tested[surface] = true;
      }
      CHECK(ram[0x1e7] == (surface == SEA_CELL ? 0x85 : 0x81));
      CHECK(flight_shadow_offset(surface) == 8-ram[5] && ram[6] == 0);
      count++;
    }
  }
  return count;
}

static void test_layouts(void) {
  bool seen[256] = {0};
  bool tested[4] = {0};
  unsigned events = 0, squares = 0;
  for(unsigned id = 0; id < MAP_COUNT+ROOM_LAYOUTS; id++) {
    memset(ram, 0, sizeof ram);
    ram[0x1a0] = id;
    call_map(0x008e26);
    CHECK(load_field_map(&check.assets, id));
    CHECK(!memcmp(check.assets.key, ram+0x702, 5));
    memcpy(ram+0x707, check.assets.key+5, 3);
    ram[0x1a1] = id >= MAP_COUNT ? 128 : 0;
    const Terrain *map = &check.assets.map;
    for(y = 0; y < map->height*256; y += 256) {
      for(x = 0; x < map->width*256; x += 256) {
        point(0);
        run(0xf089, 0xf14c);
      }
    }
    if(id < MAP_COUNT) {
      squares += test_surface_grid(map,tested);
      continue;
    }
    for(y = 4; y < 256; y += 8) {
      for(x = 4; x < 256; x += 8) {
        ram[0xd59] = x < 128 ? FACE_LEFT : FACE_RIGHT;
        ram[0x1a2] = x < 128 ? x+8 : x-8;
        ram[0x1a4] = y;
        ram[0x1d8] = ram[0x1648] = 0;
        run_world(0x8481);
        CHECK(check.contact.event == ram[0x1d8]);
        seen[check.contact.surface] = true;
        if(check.contact.event) {
          events++;
        }
      }
    }
  }
  for(unsigned rule = 0x40; rule <= 0x45; rule++) CHECK(seen[rule]);
  CHECK(!load_field_map(&check.assets, MAP_COUNT+ROOM_LAYOUTS));
  CHECK(events == 30);
  CHECK(tested[SEA_CELL] && tested[ROCK_CELL] && tested[LAND_CELL]);
  printf("Landscape squares: %u\n",squares);
  printf("Indoor event tiles: %u\n", events);
}

int main(int argc, char **argv) {
  size_t size;
  CHECK(argc == 2);
  rom = dbz_read_rom(argv[1], &size);
  CHECK(rom && size == 0x100000);
  /* Descriptor observed on the overworld in flight-event.inputs. */
  const uint8_t world[] = {11,9,0x60,0xf3,6,0xb0,0xef,9};
  memcpy(ram + 0x702, world, sizeof world);
  for(y = 0; y < 11 * 256; y += 8)
    for(x = 0; x < 9 * 256; x += 8) {
      point(0);
      run(0xf089, 0xf14c);
    }
  CHECK(check.tiles == 101376);

  for(x = 0; x < 512; x++) {
    y = (x * 37) % (11 * 256);
    memset(ram + 0x800, 0, 0x200);
    ram[0x800] = 0x81; /* leave one previous transfer queued */
    point(0);
    run(0xef11, 0xef9a);
    for(unsigned above = 0; above < 2; above++) {
      ram[0x700] = above * 4;
      point(0x33);
      run(0xef9b, 0xf081);
    }
  }
  CHECK(check.rows == 1024 && check.columns == 512);
  for(x = 0; x < 3072; x++) {
    y = 3071 - x;
    point(0x1a2);
    run(0xf14d, 0xf19d);
  }
  CHECK(check.cameras == 3072);
  /* Full-brightness background reference from the original tile routine
   * and LakeSnes BG2 with graphics and colors at flight frame 5700. */
  static TerrainArt art;
  CHECK(load_overworld(&check.assets, &art));
  const Terrain *map = &check.assets.map;
  CHECK(map->width == 9 && map->height == 11);
  size_t bytes = 2304 * 2816 * 3;
  uint8_t *rgb = malloc(bytes);
  CHECK(rgb);
  for(y = 0; y < 2816; y++)
    terrain_scanline(map, &art, (WorldPoint){0,y}, 2304, rgb + y * 2304 * 3);
  char hash[65];
  dbz_sha256(rgb, bytes, hash);
  CHECK(!strcmp(hash, "0e803055f850357fec269701a76580f8576ef3a0ffb3b18a672be0cbdfd32b61"));
  free(rgb);
  /* The camera tests stopped before the initial fill. Start a fresh pass. */
  memset(&check, 0, sizeof check);
  CHECK(load_overworld(&check.assets, &art));
  test_movement();
  test_collision();
  test_follow();
  test_travel();
  test_field();
  test_landing();
  test_flight();
  test_dialogue_names();
  test_cues();
  test_talk();
  test_ground_commands();
  test_field_overlays();
  test_population();
  test_arrivals();
  test_invasion();
  test_raditz_approach();
  test_room_events();
  test_layouts();
  free(rom);
}
