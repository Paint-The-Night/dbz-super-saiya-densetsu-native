#include "native.h"
#include "rom.h"
#include "terrain_check.h"
#include <stdlib.h>
#include <string.h>

static uint8_t *rom, ram[8192];
static unsigned factor, product, x, y;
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
  else if(address == 0x4202) factor = value;
  else if(address == 0x4203) product = factor * value;
  else CHECK(false);
}

static void idle(void *bus, bool waiting) { (void)bus; (void)waiting; }

static void run(unsigned entry, unsigned stop) {
  Cpu cpu = {.read=read_byte, .write=write_byte, .idle=idle,
             .k=6, .pc=entry, .sp=0x1ff, .mf=true, .i=true};
  observe_terrain(&check, entry, rom, ram, true);
  for(unsigned step = 0; step < 10000; step++) {
    lakesnes_cpu_runOpcode(&cpu);
    if(cpu.k == 6 && (cpu.pc == stop || (entry == 0xf089 && cpu.pc == 0xf088))) {
      observe_terrain(&check, cpu.pc, rom, ram, true);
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
  CHECK(load_overworld(&check.assets, &art, rom));
  const Terrain *map = &check.assets.map;
  CHECK(map->width == 9 && map->height == 11);
  size_t bytes = 2304 * 2816 * 3;
  uint8_t *rgb = malloc(bytes);
  CHECK(rgb);
  for(y = 0; y < 2816; y++)
    terrain_scanline(map, &art, (MapPoint){0,y}, 2304, rgb + y * 2304 * 3);
  char hash[65];
  dbz_sha256(rgb, bytes, hash);
  CHECK(!strcmp(hash, "0e803055f850357fec269701a76580f8576ef3a0ffb3b18a672be0cbdfd32b61"));
  free(rgb);
  free(rom);
}
