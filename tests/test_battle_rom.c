#include "battle_check.h"
#include "native.h"
#include "rom.h"
#include <stdlib.h>
#include <string.h>

static uint8_t *rom, ram[8192];
static BattleCheck check;
static unsigned factor, product, entry, type, first, second;
#define CHECK(expr) do { if(!(expr)) { \
  fprintf(stderr, "entry %06x type %u seeds %u/%u line %d: %s\n", \
          entry, type, first, second, __LINE__, #expr); exit(1); } } while(0)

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
  else if(address == 0x4202) factor = value;
  else if(address == 0x4203) product = factor * value;
  else CHECK(false);
}

static void idle(void *bus, bool waiting) { (void)bus; (void)waiting; }

static void run(unsigned routine) {
  entry = routine;
  Cpu cpu = {.read=read_byte, .write=write_byte, .idle=idle, .a=type,
             .k=entry >> 16, .pc=(uint16_t)entry, .sp=0x1ff, .mf=true, .i=true};
  for(unsigned i = 0; i < 40000; i++) {
    unsigned pc = (cpu.k << 16) | cpu.pc;
    observe_battle(&check, pc, ram, true, cpu.a);
    if(check.failed) {
      fprintf(stderr, "flags %02x/%02x allies %u/%u enemies %u/%u\n",ram[0xea2],check.openingFlags,
              ram[99]+256*ram[100]+65536*ram[101],check.allies,
              ram[103]+256*ram[104]+65536*ram[105],check.enemies);
      fprintf(stderr, "pc %06x card %u/%u/%u expected %u/%u/%u\n",
              pc, ram[0], ram[1], ram[2], check.card.attack, check.card.defense, check.card.suit);
    }
    CHECK(!check.failed && !check.skipped);
    if(cpu.sp == 0x1ff && read_byte(NULL, pc) == 0x6b) return;
    lakesnes_cpu_runOpcode(&cpu);
  }
  CHECK(false);
}

static void seed(unsigned a, unsigned b) {
  first = a;
  second = b;
  ram[0x2f] = a;
  ram[0x30] = a >> 8;
  ram[0x31] = b;
  ram[0x32] = b >> 8;
}

static void place(unsigned offset, unsigned power) {
  ram[offset] = 0xc0;
  ram[offset + 7] = power;
  ram[offset + 8] = power >> 8;
  ram[offset + 9] = power >> 16;
}

static void test_openings(void) {
  unsigned results[3] = {0};
  for(unsigned i = 0; i < 8192; i++) {
    memset(ram, 0, sizeof ram);
    ram[0xea2] = i >> 4;
    ram[0x1ae] = i >> 3;
    ram[0xea0] = i % 6;
    for(unsigned j = 0; j < i / 6 % 10; j++)
      place(0xb00 + j * 32, (i * 29 + j) * 401);
    for(unsigned j = 0; j < ram[0xea0]; j++)
      place(0xe00 + j * 32, (i * 53 + j) * 109);
    seed(i, 0xffff);
    run(0x01f871);
    CHECK((ram[0xea2] >> 6) < 3);
    results[ram[0xea2] >> 6]++;
  }
  CHECK(check.openings == 8192 && results[0] && results[1] && results[2]);
}

int main(int argc, char **argv) {
  size_t size;
  CHECK(argc == 2);
  rom = dbz_read_rom(argv[1], &size);
  CHECK(rom && size == 0x100000 && load_battle_assets(&check.assets, rom));
  for(type = 0; type < REV1_GROUPS; type++) {
    for(unsigned parity = 0; parity < 2; parity++) {
      memset(ram, 0, sizeof ram);
      /* Exercise stale type IDs in unused slots. */
      for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
        ram[0xe00 + 32*i] = 0x40;
        ram[0xe01 + 32*i] = (type + i) % REV1_ENEMIES;
      }
      ram[0xea3] = type;
      seed(0xfffe + parity, 0xabcd);
      run(0x01f692);
      run(0x01f719);
      run(0x01f802);
    }
  }
  CHECK(check.formations == 224 && check.stats == 224 && check.hands == 224);
  for(type = 0; type < REV1_ENEMIES; type++) {
    /* Some types are used only in special battles. */
    memset(ram, 0, sizeof ram);
    ram[0xea0] = 1;
    ram[0xe00] = 0x40;
    ram[0xe01] = type;
    for(unsigned parity = 0; parity < 2; parity++) {
      seed(parity, 0);
      run(0x01f719);
    }
    /* The draw uses eight low bits of the first stream and five of the
     * second. Cover every combination including rejection draws. */
    for(unsigned a = 0; a < 256; a++) {
      for(unsigned b = 0; b < 32; b++) {
        seed(a, b);
        run(0x0594a1);
      }
    }
  }
  CHECK(check.stats == 434 && check.draws == 224 * ENEMY_SLOTS + 105 * 256 * 32);
  test_openings();
  free(rom);
}
