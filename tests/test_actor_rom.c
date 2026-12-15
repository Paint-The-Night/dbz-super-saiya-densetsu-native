/* Run the complete Rev 1 actor loop, including its nested palette and sprite
 * routines, with the unmodified interpreter. Compare the visible output. */
#include "actor_check.h"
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

static void run_original(void) {
  Cpu cpu = {.read=read_byte, .write=write_byte, .idle=idle,
             .pc=0x98d5, .sp=0x1ff, .mf=true, .i=true};
  ram[0x200] = 0xff;
  ram[0x201] = 0x8f;
  for(unsigned step = 0; step < 10000; step++) {
    lakesnes_cpu_runOpcode(&cpu);
    if(cpu.pc == 0x9000 && cpu.k == 0 && cpu.sp == 0x202) return;
  }
  CHECK(false);
}

static void compare_frame(void) {
  predict_actors(&check, ram);
  CHECK(check.pending);
  run_original();
  check_actors(&check, ram);
  CHECK(!check.failed);
}

int main(int argc, char **argv) {
  CHECK(argc == 2);
  size_t size;
  rom = dbz_read_rom(argv[1], &size);
  CHECK(rom && load_actor_assets(&check.assets, rom, size));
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
  free(rom);
  puts("4096 actor frames match the original palette and sprite output");
}
