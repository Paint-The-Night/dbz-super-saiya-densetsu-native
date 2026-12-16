#include "battle_check.h"
#include "native.h"
#include "rom.h"
#include <stdlib.h>
#include <string.h>

static uint8_t *rom, ram[0x5300];
static BattleCheck check;
static unsigned factor, product, entry, type, first, second;
#define CHECK(expr) do { if(!(expr)) { \
  fprintf(stderr, "entry %06x type %u seeds %u/%u line %d: %s\n", \
          entry, type, first, second, __LINE__, #expr); exit(1); } } while(0)

static uint8_t read_byte(void *bus, uint32_t address) {
  (void)bus;
  unsigned offset = address & 65535;
  if(offset < 8192) return ram[offset];
  if(offset == 0x4216) return product;
  if(offset == 0x4217) return product >> 8;
  CHECK(offset >= 0x8000 && address < 0x200000);
  return rom[(address >> 16) * 32768 + offset - 32768];
}

static void write_byte(void *bus, uint32_t address, uint8_t value) {
  (void)bus;
  if(address >= 0x7e4000 && address < 0x7e5300) ram[address & 65535] = value;
  else if(address < 8192) ram[address] = value;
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
    if(entry == 0x058fae && pc == 0x058fe1) return;
    if(entry == 0x01f4b6 && pc == 0x01f525) return;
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

static void test_substitution(void) {
  for(unsigned group = 0; group < REV1_GROUPS; group++) {
    EnemyParty party = {0}, lineup;
    arrange_enemies(&party, &check.assets.groups[group]);
    for(unsigned flag = 0; flag < 256; flag++) {
      CHECK(make_enemy_lineup(&lineup, &party, &check.assets.catalog,
                              flag ? SUBSTITUTE_ONE : SUBSTITUTE_ZERO));
      Cpu cpu = {.read=read_byte, .write=write_byte, .idle=idle,
                 .pc=0x965a, .sp=0x1ff, .mf=true, .i=true};
      ram[0x1e2] = flag;
      ram[0xe01] = party.slots[0].type;
      for(unsigned i = 0; i < 8 && cpu.pc != 0x9668; i++) lakesnes_cpu_runOpcode(&cpu);
      CHECK(cpu.pc == 0x9668 && ram[0xe01] == lineup.slots[0].type);
      /* The intervening drawing call is tested separately. */
      cpu.pc = 0x966c;
      lakesnes_cpu_runOpcode(&cpu);
      lakesnes_cpu_runOpcode(&cpu);
      CHECK(cpu.pc == 0x9670 && ram[0xe01] == party.slots[0].type && cpu.sp == 0x1ff);
    }
  }
}

static void put24(unsigned offset, unsigned value) {
  ram[offset] = value;
  ram[offset+1] = value >> 8;
  ram[offset+2] = value >> 16;
}

static void test_experience(void) {
  for(type = 0; type < REV1_ENEMIES; type++) {
    for(unsigned slot = 0; slot < ENEMY_SLOTS; slot++) {
      memset(ram, 0, sizeof ram);
      ram[0xe00 + 32*slot] = 0x40;
      ram[0xe01 + 32*slot] = type;
      ram[0x14c5] = 32 * slot;
      put24(0x14f3, 0xdeadbe);
      run(0x059701);
      run(0x1d8c33);
      put24(0x14f3, 0xfffffe);
      run(0x1d8c33);
    }
  }
  CHECK(check.rewardStarts == 525 && check.defeats == 1050);
  unsigned trials = 0;
  for(type = 0; type < GROWTH_PATHS; type++) {
    const GrowthPath *path = &check.assets.growth[type];
    for(unsigned level = 1; level <= MAX_LEVEL; level++) {
      unsigned threshold = level < path->maximum ? path->levels[level].experience : 100;
      unsigned amounts[] = {0, threshold-1, threshold, threshold+1, 1000000,
                            0x800000,0xffffff,0,0};
      for(unsigned k = 0; k < sizeof amounts / sizeof *amounts; k++) {
        memset(ram, 0, sizeof ram);
        unsigned offset = 32 * k;
        ram[0x14f9] = offset;
        ram[0x14fa] = offset >> 8;
        unsigned hero = 0xb00 + offset;
        ram[hero] = k == 7 ? 0x80 : 0xc0;
        ram[hero+1] = k == 8 ? 0x4a : 0;
        ram[hero+2] = level;
        ram[hero+28] = type;
        ram[hero+12] = 19;
        put24(hero+7, 0xfffffe);
        put24(hero+15, k >= 6 ? 100 : 0);
        put24(0x14f3, amounts[k]);
        first = level;
        second = k;
        run(0x058fae);
        trials++;
      }
    }
  }
  CHECK(check.awards == trials);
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
    for(unsigned slot = 0; slot < ENEMY_SLOTS; slot++) {
      ram[0xe00 + 32*slot] = 0x40;
      ram[0xe01 + 32*slot] = type;
    }
    run(0x01f611);
    if(check.assets.types[type].shape.width) {
      memset(ram + 0x4000, 0x55, 0x1300);
      run(0x01f4b6);
    }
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
  CHECK(check.backdrops == 92 && check.positions == 105 && check.compositions == 92 * SPRITE_SLOTS);
  /* Check mixed type IDs, vacant slots and the actual pairs of backdrops. */
  for(type = 0; type < REV1_GROUPS; type++) {
    const EnemyFormation *group = &check.assets.groups[type];
    if(group->type[3] == EMPTY_ENEMY && group->type[4] == EMPTY_ENEMY) continue;
    memset(ram, 0, sizeof ram);
    ram[0xea3] = type;
    run(0x01f692);
    run(0x01f611);
    run(0x01f4b6);
  }
  CHECK(check.backdrops == 92 + 46);
  test_openings();
  test_substitution();
  test_experience();
  free(rom);
}
