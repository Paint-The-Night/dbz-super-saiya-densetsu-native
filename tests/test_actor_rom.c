/* Run the complete Rev 1 actor loop, including its nested palette and sprite
 * routines, with the unmodified interpreter. Compare the visible output. */
#include "actor_check.h"
#include "interaction_check.h"
#include "native.h"
#include "rom.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t ram[65536];
static uint8_t *rom;
static ActorCheck check;
static unsigned trial;
#define CHECK(expr) do { if(!(expr)) { fprintf(stderr, "case %u line %d: %s\n", trial, __LINE__, #expr); exit(1); } } while(0)

static uint8_t read_byte(void *bus, uint32_t address) {
  (void)bus;
  unsigned bank = (address >> 16) & 0x7f, offset = address & 65535;
  CHECK(bank < 32);
  return offset >= 0x8000 ? rom[bank * 0x8000 + offset - 0x8000] : ram[offset];
}

static void write_byte(void *bus, uint32_t address, uint8_t value) {
  (void)bus;
  CHECK(address < 0x2000);
  ram[address] = value;
}

static void idle(void *bus, bool waiting) { (void)bus; (void)waiting; }

static bool run_original(uint8_t bank, uint16_t entry) {
  Cpu cpu = {.read=read_byte, .write=write_byte, .idle=idle,
             .k=bank, .pc=entry, .sp=0x1ff, .mf=true, .i=true};
  ram[0x200] = 0xff;
  ram[0x201] = 0x8f;
  for(unsigned step = 0; step < 50000; step++) {
    lakesnes_cpu_runOpcode(&cpu);
    if(cpu.pc == 0x9000 && cpu.k == 0 && cpu.sp == 0x202) return cpu.c;
  }
  CHECK(false);
  return false;
}

static void compare_frame(void) {
  predict_actors(&check, ram);
  CHECK(check.pending);
  run_original(0, 0x98d5);
  check_actors(&check, ram);
  CHECK(!check.failed);
}

static void place(uint8_t *record, uint16_t x, uint16_t y) {
  record[0] = x;
  record[1] = x >> 8;
  record[2] = y;
  record[3] = y >> 8;
}

static void compare_contacts(void) {
  InteractionCheck contact = {0};
  load_interactions(&contact, rom);
  unsigned hits[CONTACT_MAP + 1] = {0};
  for(trial = 0; trial < 16384; trial++) {
    memset(ram, 0, sizeof ram);
    unsigned kind = trial % 32, facing = (trial / 32) % 4;
    unsigned slot = (trial / 128) % WORLD_SLOTS;
    uint16_t x = (uint16_t)(trial * 503), y = (uint16_t)(trial * 67);
    place(ram + 0x1a2, x, y);
    ram[0xd59] = facing;
    ram[0x1bc] = trial % 79 == 0;
    ram[0x1a0] = slot % 2 ? 11 : 9;
    ram[0x44] = slot % 3 ? 8 : 9;
    ram[0x1308] = 7;
    unsigned type = kind + (slot % 7 == 3 ? 32 : 0);
    uint8_t *record = ram + 0x1000 + 6*slot;
    record[0] = 0x80 | type | (slot % 5 == 2 ? 0x40 : 0);
    record[1] = slot % 11 == 0 ? 160 : slot;
    int dx = contact.bounds[type][0];
    int dy = contact.bounds[type][1];
    if(trial < 4096) dx = dy = 0;
    else if(trial < 8192) { dx = -dx; dy = -dy; }
    else if(trial < 12288) { dx--; dy--; }
    place(record + 2, x + dx, y + dy);
    if(slot < 31 && slot % 3 == 1) {
      record[6] = 0x9a;
      place(record + 8, x, y);
    }
    predict_contact(&contact, ram);
    hits[contact.contact.kind]++;
    bool carry = run_original(3, 0x967e);
    check_contact(&contact, ram, carry);
    CHECK(!contact.failed);
  }
  for(unsigned i = 0; i <= CONTACT_MAP; i++) CHECK(hits[i]);
  CHECK(contact.checked == 16384);
  for(trial = 0; trial < 4096; trial++) {
    memset(ram, 0, sizeof ram);
    ram[0xd59] = trial % 4;
    ram[0x1bc] = trial % 29 == 0;
    ram[0x1a1] = trial % 11 == 0 ? 128 : 0;
    ram[0x1648] = trial % 7 == 0 ? 128 : 0;
    ram[0x171] = trial & 4;
    ram[0x1d8] = 0x77;
    place(ram+0x1a2, 0xfffe, 3);
    unsigned slot = (trial / 4) % WALKER_SLOTS;
    uint8_t *record = ram + 0x1180 + slot*7;
    record[0] = 0x80 | ((trial/3) % WALKER_TYPES);
    record[1] = 0x30 + trial % 61;
    place(record+2, trial % 9 == 0 ? 40 : 0xfffe, 3);
    predict_walker_contact(&contact, ram);
    CHECK(contact.pending);
    bool carry = run_original(3, 0x953e);
    check_contact(&contact, ram, carry);
    CHECK(!contact.failed);
  }
  CHECK(contact.walkerChecked == 4096);
  for(trial = 0; trial < 2*FIELD_CHARACTERS; trial++) {
    memset(ram, 0, sizeof ram);
    if(trial & 1) memset(ram+0x170, 255, STORY_BYTES);
    ram[0x1180] = 128;
    ram[0x1181] = 48 + trial/2;
    place(ram+0x1182, 0, 4);
    predict_walker_contact(&contact, ram);
    CHECK(contact.pending && contact.contact.kind != CONTACT_NONE);
    bool carry = run_original(3, 0x953e);
    check_contact(&contact, ram, carry);
    CHECK(!contact.failed);
  }
  CHECK(contact.walkerChecked == 4096 + 2*FIELD_CHARACTERS);
}

static unsigned bank2_word(unsigned address) {
  CHECK(address >= 0x8000 && address < 0xffff);
  const uint8_t *p = rom+0x8000+address;
  return p[0]+256u*p[1];
}

/* Compare every addressable frame, including player kinds whose lists
 * begin inside the walker table. */
static void check_player_frames(void) {
  ActorPose poses[PLAYER_POSES];
  for(unsigned kind = 0; kind < PLAYER_KINDS; kind++) {
    CHECK(load_player_poses(poses, kind));
    unsigned list = bank2_word(0x8000+2*kind);
    for(unsigned i = 0; i < PLAYER_POSES; i++) {
      unsigned address = bank2_word(list+2*i);
      const uint8_t *p = rom+0x8000+address;
      CHECK(*p++ == poses[i].large);
      for(unsigned j = 0; j < poses[i].count; j++, p+=4) {
        SpritePart part = poses[i].parts[j];
        CHECK(p[0] == (uint8_t)part.dy && p[1] == part.tile &&
              p[2] == part.attributes && p[3] == (uint8_t)part.dx);
      }
      CHECK(*p == 0x80);
    }
  }
  CHECK(!load_player_poses(poses, PLAYER_KINDS));
}

int main(int argc, char **argv) {
  CHECK(argc == 2);
  size_t size;
  rom = dbz_read_rom(argv[1], &size);
  CHECK(rom && load_actor_assets(&check.assets));
  check_player_frames();
  for(trial = 0; trial < 4096; trial++) {
    memset(ram, 0, sizeof ram);
    ram[0x61] = trial & 1;
    ram[0xd86] = (trial & 2) ? 128 : 0;
    ram[0xd85] = trial / 4;
    ram[0x715] = trial;
    unsigned start = (trial % 129) * 4;
    ram[0x55] = start;
    ram[0x56] = start >> 8;
    for(unsigned i = 0; i < ACTOR_SLOTS; i++) {
      uint8_t *record = ram + 0xd00 + 4*i;
      if(!(trial & (1u << i))) continue;
      record[0] = 0x80 | ((trial / 8 + i * 19) & 127);
      unsigned count = (record[0] & 0x60) ? 152 : (record[0] & 0x10) ? 47 : 14;
      record[1] = (trial + 13*i) % count;
      if(count == 14 && (trial & 4)) record[1] |= 128;
      record[2] = trial * 31 + i;
      record[3] = trial * 17 + i * 3;
      ram[0xd40+i] = ((trial+i) % POSE_COUNT) | (trial & 128);
    }
    compare_frame();
  }
  CHECK(check.checked == 4096 && check.skipped == 0);
  memset(ram, 0, sizeof ram);
  ram[0xd00] = 0xa4;
  ram[0xd01] = 0x83;
  ram[0xd40] = 2;
  compare_frame();
  ram[0xd40] = POSE_COUNT;
  predict_actors(&check, ram);
  CHECK(!check.pending && check.skipped == 1);
  ram[0xd40] = 0;
  ram[0xd01] = ACTOR_PALETTES;
  predict_actors(&check, ram);
  CHECK(!check.pending && check.skipped == 2);
  for(trial = 0; trial < 2048; trial++) {
    memset(ram, 0, sizeof ram);
    ram[0x1e7] = trial & 4 ? 0x80 : 0;
    ram[0x0e] = trial % 3 ? 240 : 160;
    uint16_t cameraX = trial * 193u, cameraY = trial * 709u;
    ram[0x33] = cameraX;
    ram[0x34] = cameraX >> 8;
    ram[0x35] = cameraY;
    ram[0x36] = cameraY >> 8;
    for(unsigned i = 0; i < WORLD_SLOTS; i++) {
      if((trial + i) % 4) continue;
      uint8_t *record = ram + 0x1000 + i*6;
      record[0] = 0x80 | ((trial + i) % WORLD_POSES);
      uint16_t x = cameraX + ((trial + 9*i) % 260) - 2;
      uint16_t y = cameraY + ((trial*13 + i) % 260) - 2;
      record[2] = x;
      record[3] = x >> 8;
      record[4] = y;
      record[5] = y >> 8;
    }
    predict_world(&check, ram);
    CHECK(check.pending);
    run_original(3, 0x9158);
    check_actors(&check, ram);
    CHECK(!check.failed);
  }
  CHECK(check.world_checked == 2048 && check.world_skipped == 0);
  for(trial = 0; trial < 4096; trial++) {
    memset(ram, 0, sizeof ram);
    uint16_t x = trial * 59, y = trial * 223;
    place(ram+0x33, x, y);
    ram[0x4f] = trial / 3;
    for(unsigned i = 0; i < WALKER_SLOTS; i++) {
      if((i+trial)%3) continue;
      uint8_t *record = ram + 0x1180 + 7*i;
      unsigned type = (trial + i*11) % WALKER_TYPES;
      unsigned poses = walker_start[type+1] - walker_start[type];
      record[0] = 0x80 | type;
      place(record+2, x + ((trial + i*7)%262) - 3, y + ((trial*3 + i)%260) - 2);
      if(trial & 1) record[6] = 128 | ((trial/5 + i) % poses);
      else record[6] = 2*((trial/7 + i) % (poses/2));
    }
    predict_walkers(&check, ram);
    CHECK(check.pending);
    run_original(3, 0x94a7);
    check_actors(&check, ram);
    CHECK(!check.failed);
  }
  CHECK(check.walker_checked == 4096 && !check.walker_skipped);
  compare_contacts();
  free(rom);
  puts("Verified actor, world, animation and interaction cases against the ROM");
}
