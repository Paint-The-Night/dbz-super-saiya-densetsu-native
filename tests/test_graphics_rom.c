#include "engine/graphics.h"
#include "battle_assets.h"
#include "native.h"
#include "rom.h"
#include <stdlib.h>
#include <string.h>

/* Unique source pointers seen at $C559 and $C5ED on flight-event.inputs.
 * Each block is exercised through both destination paths. */
static const unsigned sources[] = {
  0x00c7da, 0x00d13b, 0x00d6c0, 0x00df39, 0x00e74a, 0x00eb97, 0x00ee97,
  0x07e47a, 0x07e548, 0x07e57b, 0x088000, 0x088d4c, 0x08eb84, 0x0983fa,
  0x0ae1d0, 0x0ae400, 0x0f8000, 0x0f81f7, 0x0fab95, 0x0faf50, 0x0fb072,
  0x0fb171, 0x0fd70b, 0x128afc, 0x13ea49, 0x168000, 0x168367, 0x16f1e8,
  0x1ca57a, 0x1ca5a6, 0x1ca688, 0x1ca724, 0x1ca742
};
static uint8_t *rom, ram[0x20000];
static unsigned port, source;
#define CHECK(expr) do { if(!(expr)) { fprintf(stderr, "%06x line %d: %s\n", source, __LINE__, #expr); exit(1); } } while(0)

static uint8_t read_byte(void *bus, uint32_t address) {
  (void)bus;
  if(address >= 0x7e0000 && address < 0x800000) return ram[address - 0x7e0000];
  unsigned offset = address & 65535;
  if(offset < 0x2000) return ram[offset];
  CHECK(offset >= 0x8000 && address < 0x200000);
  return rom[(address >> 16) * 32768 + offset - 32768];
}

static void write_byte(void *bus, uint32_t address, uint8_t value) {
  (void)bus;
  if(address >= 0x7e0000 && address < 0x800000) ram[address - 0x7e0000] = value;
  else if(address < 0x2000) ram[address] = value;
  else switch(address & 65535) {
    case 0x2115: break;
    case 0x2181: port = value; break;
    case 0x2182: port |= (unsigned)value << 8; break;
    case 0x2183: port |= (unsigned)(value & 1) << 16; break;
    case 0x2180: CHECK(port < sizeof ram); ram[port++] = value; break;
    default: CHECK(false);
  }
}

static void idle(void *bus, bool waiting) { (void)bus; (void)waiting; }

static void run(unsigned entry) {
  Cpu cpu = {.read=read_byte, .write=write_byte, .idle=idle,
             .pc=(uint16_t)entry, .k=entry >> 16, .sp=0x1ff, .mf=true, .i=true};
  ram[0x200] = 0xff;
  ram[0x201] = 0x8f;
  for(unsigned step = 0; step < 1000000; step++) {
    lakesnes_cpu_runOpcode(&cpu);
    if(cpu.pc == 0x9000 && cpu.k == 0 && cpu.sp == 0x202) return;
  }
  CHECK(false);
}

static void test_enemy_art(void) {
  static const unsigned palettes[5] = {0x320,0x340,0x360,0x240,0x260};
  unsigned loaded = 0;
  for(source = 0; source < REV1_ENEMIES; source++) {
    EnemyArt art;
    if(!load_enemy_art(&art, rom, source)) {
      CHECK(source == 83 || (source >= 84 && source <= 95) || source == 97);
      continue;
    }
    loaded++;
    memset(ram, 0, sizeof ram);
    memset(ram + 0x10000, source, ENEMY_SLOTS);
    run(0x05be54);
    run(0x01fa86);
    for(unsigned slot = 0; slot < ENEMY_SLOTS; slot++) {
      const uint8_t *colors = ram + palettes[slot];
      for(unsigned i = 0; i < 16; i++)
        CHECK(art.colors[i] == colors[2*i] + 256u * colors[2*i+1]);
      for(unsigned i = 0; i < art.count; i++) {
        const uint8_t *tile = ram + 0x10000 + slot * 2048 + 32 * i;
        for(unsigned y = 0; y < 8; y++) {
          for(unsigned x = 0; x < 8; x++) {
            unsigned mask = 128 >> x;
            unsigned color = !!(tile[y*2] & mask) + 2 * !!(tile[y*2+1] & mask)
                           + 4 * !!(tile[y*2+16] & mask) + 8 * !!(tile[y*2+17] & mask);
            CHECK(art.pixels[i][y][x] == color);
          }
        }
      }
    }
  }
  CHECK(loaded == 91);
}

static void test_formations(void) {
  BattleAssets assets;
  CHECK(load_battle_assets(&assets, rom));
  for(source = 0; source < REV1_GROUPS; source++) {
    EnemyParty party = {0};
    EnemyArt art[ENEMY_SLOTS] = {0};
    static BattleImage image;
    memset(&image, 0, sizeof image);
    arrange_enemies(&party, &assets.groups[source]);
    CHECK(position_enemies(&party, &assets.catalog));
    bool available = source != 26 && (source < 90 || source > 100);
    for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
      const Enemy *enemy = &party.slots[i];
      if(enemy->present) CHECK(load_enemy_art(&art[i], rom, enemy->type) == available);
    }
    CHECK(draw_enemy_party(&image, &party, &assets.catalog, art) == available);
    if(!available) {
      for(unsigned pose = 0; pose < 2; pose++) {
        EnemyParty lineup;
        CHECK(make_enemy_lineup(&lineup, &party, &assets.catalog,
                                pose ? SUBSTITUTE_ONE : SUBSTITUTE_ZERO));
        CHECK(load_enemy_art(&art[0], rom, lineup.slots[0].type));
        CHECK(draw_enemy_party(&image, &lineup, &assets.catalog, art));
        CHECK(party.slots[0].type == assets.groups[source].type[0]);
      }
    }
  }
}

int main(int argc, char **argv) {
  CHECK(argc == 2);
  size_t size;
  rom = dbz_read_rom(argv[1], &size);
  CHECK(rom);
  uint8_t expected[0x7000];
  for(unsigned i = 0; i < sizeof sources / sizeof *sources; i++) {
    source = sources[i];
    unsigned offset = (source >> 16) * 32768 + (source & 32767);
    for(unsigned upper = 0; upper < 2; upper++) {
      memset(ram, 0, sizeof ram);
      ram[0x83] = source;
      ram[0x84] = source >> 8;
      ram[0x85] = source >> 16;
      ram[0x88] = 0x7f;
      run(upper ? 0xc5ed : 0xc559);
      size_t length = unpack_graphics(rom + offset, 32768 - (source & 32767),
                                      expected, sizeof expected);
      CHECK(length && length == ram[0x89] + 256u * ram[0x8a]);
      CHECK(!memcmp(expected, ram + 0x9000, length));
      uint8_t *tiles = ram + (upper ? 0x10000 : 0x9000);
      CHECK(!memcmp(expected, tiles, length));
      run(upper ? 0xc707 : 0xc68c);
      CHECK(interleave_tiles(expected, length));
      CHECK(!memcmp(expected, tiles, length));
    }
  }
  test_enemy_art();
  test_formations();
  free(rom);
}
