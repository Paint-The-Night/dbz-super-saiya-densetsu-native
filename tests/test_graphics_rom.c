#include "engine/training_motion.h"
#include "engine/backdrops.h"
#include "engine/effect_maps.h"
#include "engine/profiles.h"
#include "engine/landing.h"
#include "engine/melee.h"
#include "engine/radar.h"
#include "engine/chase.h"
#include "engine/growth.h"
#include "engine/ending.h"
#include "engine/impact.h"
#include "engine/recovery.h"
#include "engine/encounter.h"
#include "story_assets.h"
#include "engine/residents.h"
#include "actor_check.h"
#include "terrain_assets.h"
#include "dialogue_assets.h"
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
static unsigned chasePad, matrixA, matrixProduct;
static uint8_t *rom, ram[0x20000];
static bool cleared, introWindow;
static unsigned mosaicSize;
static unsigned colorSource, colorMode, fixedColor;
static uint8_t spriteTiles[FIELD_SPRITE_BYTES], transfer[7];
static unsigned tileAddress;
static TerrainUpdate cameraUpdate;
static unsigned port, source, factor, product, dividend, quotient;
#define CHECK(expr) do { if(!(expr)) { fprintf(stderr, "%06x line %d: %s\n", source, __LINE__, #expr); exit(1); } } while(0)

static uint8_t read_byte(void *bus, uint32_t address) {
  (void)bus;
  if(address >= 0x7e0000 && address < 0x800000) return ram[address - 0x7e0000];
  unsigned offset = address & 65535;
  if(offset == 0x4212 || offset == 0x4218 || offset == 0x421a || offset == 0x421b) return 0;
  if(offset == 0x4219) return chasePad;
  if(offset >= 0x2134 && offset <= 0x2136) return matrixProduct >> (8*(offset-0x2134));
  if(offset == 0x4214) return quotient;
  if(offset == 0x4215) return quotient >> 8;
  if(offset == 0x4216) return product;
  if(offset == 0x4217) return product >> 8;
  if(offset < 0x2000) return ram[offset];
  CHECK(offset >= 0x8000 && address < 0x200000);
  return rom[(address >> 16) * 32768 + offset - 32768];
}

static void write_byte(void *bus, uint32_t address, uint8_t value) {
  (void)bus;
  if(address >= 0x7e0000 && address < 0x800000) ram[address - 0x7e0000] = value;
  else if(address >= 0x1d0100 && address < 0x1d0130) ram[address & 65535] = value;
  else if(address < 0x2000) ram[address] = value;
  else switch(address & 65535) {
    case 0x4202: factor = value; break;
    case 0x4203: product = factor * value; break;
    case 0x4204: dividend = value; break;
    case 0x4205: dividend |= 256u*value; break;
    case 0x4206:
      CHECK(value);
      quotient = dividend/value;
      product = dividend%value;
      break;
    case 0x211b: matrixA = (matrixA>>8) | (value<<8); break;
    case 0x211c: matrixProduct = (int16_t)matrixA * (int8_t)value; break;
    case 0x2108:
      CHECK(source == 0x05e102);
      CHECK(value == (ram[0x1540] == 0x76 || ram[0x1540] == 0x8b ? 0x62 : 0x61));
      break;
    case 0x2141: CHECK(source == 10304 && value == 24); break;
    case 0x2106: CHECK((value&15) == 15); mosaicSize = 1+(value>>4); break;
    case 0x212c: CHECK(value == 13); break;
    case 0x420c: case 0x2126: CHECK(!value); break;
    case 0x2127: CHECK(value == 255); break;
    case 0x2115: break;
    case 0x2100: CHECK(value == ram[0x29]); break;
    case 0x2116: tileAddress = value; break;
    case 0x2117: tileAddress += 256u*value; break;
    case 0x4300: case 0x4301: case 0x4302: case 0x4303:
    case 0x4304: case 0x4305: case 0x4306:
      transfer[address-0x4300] = value;
      break;
    case 0x420b: {
      CHECK(value == 1 && transfer[0] == 1 && transfer[1] == 0x18 && transfer[4] == 0x7e);
      unsigned start = transfer[2]+256u*transfer[3], length = transfer[5]+256u*transfer[6];
      CHECK(start+length <= sizeof ram && 2*tileAddress+length <= sizeof spriteTiles);
      memcpy(spriteTiles+2*tileAddress, ram+start, length);
      break;
    }
    case 0x2130: colorSource = value; break;
    case 0x2131: CHECK(value == 0x22 || value == 0x82); colorMode = value; break;
    case 0x2132:
      CHECK(value == 0xe0 || value == 0xec || value == 0x3f || value == 0x5f ||
            value == 0x7f || value == 0x9f);
      fixedColor = value;
      cleared = true;
      break;
    case 0x2181: port = value; break;
    case 0x2182: port |= (unsigned)value << 8; break;
    case 0x2183: port |= (unsigned)(value & 1) << 16; break;
    case 0x2180: CHECK(port < sizeof ram); ram[port++] = value; break;
    default: CHECK(false);
  }
}

static void idle(void *bus, bool waiting) { (void)bus; (void)waiting; }

static void run_with_a(unsigned entry, uint8_t value) {
  Cpu cpu = {.a=value, .read=read_byte, .write=write_byte, .idle=idle,
             .pc=(uint16_t)entry, .k=entry >> 16, .sp=0x1ff, .mf=true, .i=true};
  if(entry == 0x048c50) cpu.mf = false;
  if(entry == 0x1d878a) cpu.x = value;
  if(entry == 0x05bf34) cpu.x = 6*value;
  if(entry == 0x05c029) {
    cpu.x = 6*value;
    cpu.y = 3*ram[0x1421];
  }
  if(entry == 0x05f831) cpu.x = 3*value;
  if(entry == 0x05a683) cpu.y = 0x1440;
  if(entry == 0x05a612) cpu.y = 0x1400;
  if(entry == 0x00c120) cpu.x = ram[0x73]+256u*ram[0x74];
  if(entry == 0x05c8c5) cpu.y = ram[0x748]+256u*ram[0x749];
  if(entry == 0x01cfb2) cpu.y = ram[0x71d];
  /* Keep the landscape loader's return address below the backdrop color. */
  if(entry == 0x0598c8) cpu.sp -= 3;
  ram[cpu.sp+1] = 0xff;
  ram[cpu.sp+2] = 0x8f;
  for(unsigned step = 0; step < 1000000; step++) {
    if(entry == 0x0598c8 && value && cpu.k == 5 && cpu.pc == 0x990f) {
      CHECK(cpu.x < LANDSCAPE_CHOICES);
      CHECK(rom[0xe9555+cpu.x] == value-1u);
      return;
    }
    /* Dende's offer opens or closes a window. During recovery stop
     * before drawing the two gauges or closing the completed menu. */
    if(entry == 0x01a0d1 && cpu.k == 1 && (cpu.pc == 0xbe70 || cpu.pc == 0xbead)) return;
    if(entry == 0x01a146 && cpu.k == 1 && (cpu.pc == 0xa176 || cpu.pc == 0xef11)) return;
    /* Stop before the hand is drawn over the battle roster. */
    if(entry == 0x01abf2 && cpu.k == 1 && cpu.pc == 0xac99) return;
    /* Inspect the selected map and palette before decompression or DMA. */
    if(entry == 0x06eb52 && cpu.k == 0 && cpu.pc == 0xc559) return;
    if(entry == 0x06ead4 && cpu.k == 0 && cpu.pc == 0x88c5) return;
    /* Stop at message dispatch, sprite setup and speaker selection respectively. */
    if(cpu.k == 5 && ((entry == 0x05850f && cpu.pc == 0x854f) ||
                      (entry == 0x05d3d6 && cpu.pc == 0xd3fd) ||
                      (entry == 0x05a612 && cpu.pc == 0xa64c))) return;
    if(entry == 0x03cf71 && cpu.k == 3 && cpu.pc == 0xace3) return;
    if(entry == 0x05a2be && cpu.k == 5 && cpu.pc == 0x9000) return;
    if(entry == 0x05a683 && cpu.k == 5) {
      if(cpu.pc == 0xa9d0) cpu.pc += 3; /* Wait 30 frames. */
      if(cpu.pc == 0xa690) return; /* Portrait setup. */
    }
    if(entry == 0x1af25e && cpu.k == 0x1a && cpu.pc == 0x9000) return;
    if(entry == 0x01dbdc && cpu.k == 1 && cpu.pc == 0xe60c) return; /* Skip HP panel DMA. */
    if(entry == 0x04d89d && cpu.k == 4 && cpu.pc == 0xd8db) return;
    if(entry == 0x05c8c5 && cpu.k == 5 && (cpu.pc == 0xc8e0 || cpu.pc == 0xc8f3)) return;
    if(entry == 0x00c120 && !cpu.k && (cpu.pc == 0xc11d || cpu.pc == 0xbb98)) {
      CHECK((cpu.pc == 0xbb98) == (source == CHASE_FRAMES));
      return;
    }
    if(cpu.k == 3 && cpu.pc == 0xb7f4) introWindow = true;
    if(cpu.k == 6 && cpu.pc == 0xedad) cameraUpdate = UPDATE_COLUMN;
    if(cpu.k == 6 && cpu.pc == 0xedb2) cameraUpdate = UPDATE_ROW;
    if(entry == 0xb243 && !cpu.k && cpu.pc == 0xb29b) return; /* Palette selected. */
    if(entry == 0xb42d && !cpu.k && cpu.pc == 0xb442) return; /* End of star initialization. */
    if(entry == 0x00877e && cpu.k == 0 && cpu.pc == 0x87d0) return;
    if((entry == 0x05e089 || entry == 0x05e102) && cpu.k == 5 && cpu.pc == 0x9000) return;
    if(entry == 0x048c50 && cpu.k == 4 && cpu.pc == 0x9000) return;
    if(entry == 0x05f831 && cpu.k == 5 && cpu.pc == 0xf844) return;
    /* Effect tilemap is complete before the display helpers run. */
    if(cpu.k == 5 && ((entry == 0x05eb08 && cpu.pc == 0xeb27) ||
       ((entry == 0x05ea8f || entry == 0x05ea72) && cpu.pc == 0xeac6))) return;
    /* Omit only the art queue, display wait and palette transfer. */
    if(entry == 0x03f884 && cpu.k == 3 &&
       (cpu.pc == 0xf90d || cpu.pc == 0xf911 || cpu.pc == 0xf924)) {
      cpu.pc += 4;
      continue;
    }
    if(entry == 0x1d80a4 && cpu.pc == 0x80fb) return;
    lakesnes_cpu_runOpcode(&cpu);
    if((entry == 0xa898 || entry == 0xbaf9 || entry == 0xbb72) && !cpu.k && cpu.pc == 0x9000 && cpu.sp == 0x201) return;
    if(entry == 0x05ca40 && cpu.k == 5 && cpu.pc == 0xca6a) return;
    if((entry == 0x05c029 || entry == 0x059886 || entry == 0x05ca90 || (entry >= 0x05d572 && entry < 0x05d7ce)) &&
       cpu.k == 5 && cpu.pc == 0x9000 && cpu.sp == 0x201) return;
    if(entry == 0x02d9d9 && !cpu.k && cpu.pc == 0x9000) {
      CHECK(cpu.a == namek_defeat_scene(ram[0xe01]));
      return;
    }
    if(cpu.pc == 0x9000 && cpu.k == 0 && cpu.sp == (entry == 0x0598c8 ? 0x1ff : 0x202)) return;
  }
  CHECK(false);
}

static void run(unsigned entry) {
  run_with_a(entry,0);
}

static void test_enemy_art(void) {
  static const unsigned palettes[5] = {0x320,0x340,0x360,0x240,0x260};
  unsigned loaded = 0;
  for(source = 0; source < REV1_ENEMIES; source++) {
    EnemyArt art;
    if(!load_enemy_art(&art, source)) {
      CHECK(source == 83 || (source >= 84 && source <= 95) || source == 97);
      continue;
    }
    loaded++;
    memset(ram, 0, sizeof ram);
    /* The standing loader only overwrites the beginning of each slot.
     * A nonzero fill distinguishes untouched tiles from an explicit clear. */
    memset(ram + 0x10000, 0xd7, ENEMY_SLOTS*2048);
    memset(ram + 0x10000, source, ENEMY_SLOTS);
    run(0x05be54);
    run(0x01fa86);
    for(unsigned slot = 0; slot < ENEMY_SLOTS; slot++) {
      for(unsigned i = 32*art.count; i < 2048; i++)
        CHECK(ram[0x10000+slot*2048+i] == 0xd7);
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

/* Front shadows occupy a row in the tile map. Outer shadows instead
 * use sprite coordinates after the cartridge converts the enemy origins. */
static void test_formation_shadows(void) {
  SpriteTile base[FORMATION_TILES];
  uint8_t planes[FORMATION_TILES*32];
  CHECK(load_formation_tiles(base));
  CHECK(unpack_graphics(rom+0x46b84,0x46c01-0x46b84,planes,sizeof planes) == sizeof planes);
  for(unsigned i = 0; i < FORMATION_TILES; i++)
    for(unsigned y = 0; y < 8; y++)
      for(unsigned x = 0; x < 8; x++) {
        unsigned ink = 0;
        for(unsigned p = 0; p < 4; p++)
          ink |= ((planes[32*i+8*p+y] >> (7-x)) & 1) << p;
        CHECK(base[i][y][x] == ink);
      }

  for(source = 0; source < REV1_ENEMIES; source++) {
    const FighterLayout *layout = &fighter_layouts[source];
    for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
      Enemy enemy = {.present=true,.type=source,.position=battle_positions[layout->size][i]};
      if(!enemy.position.x) continue;
      memset(ram,0,sizeof ram);
      uint8_t *slot = ram+0xe00+32*i;
      slot[0] = 64;
      slot[1] = source;
      slot[15] = enemy.position.x;
      slot[16] = enemy.position.y;
      FormationShadow shadow;
      bool visible = formation_shadow(&shadow,&enemy,i);
      if(i < SPRITE_SLOTS) {
        run(0x01fbbc);
        uint16_t expected[32*32] = {0};
        if(visible) {
          CHECK(shadow.left >= 0 && shadow.left%8 == 0 && shadow.top%8 == 0);
          BattleImage image;
          memset(&image,0xff,sizeof image);
          EnemyParty party = {0};
          party.slots[i] = enemy;
          draw_formation_shadows(&image,&party);
          for(unsigned x = 0; x < 8*shadow.tiles; x++) {
            unsigned col = shadow.left/8+x/8;
            unsigned address = 0x4000+2*(shadow.top/8*32+col);
            unsigned id = ram[address];
            CHECK(id >= 6 && id < FORMATION_TILES);
            unsigned u = ram[address+1]&64 ? 7-x%8 : x%8;
            for(unsigned y = 0; y < 8; y++)
              CHECK(image.color[shadow.top+y][shadow.left+x] == (base[id][y][u] ? 0 : 0xffff));
          }
          for(unsigned j = 0; j < shadow.tiles; j++) {
            unsigned end = shadow.tiles-1-j;
            unsigned tile = j < 2 ? j : end < 2 ? end : 2;
            expected[shadow.top/8*32+shadow.left/8+j] = (end < 2 ? 0x6806 : 0x2806)+tile;
          }
        }
        for(unsigned j = 0; j < 32*32; j++)
          CHECK(expected[j] == ram[0x4000+2*j]+256*ram[0x4001+2*j]);
      } else {
        CHECK(visible);
        run(0x01fa1a);
        run(0x01f9ac);
        CHECK(ram[0x55] == shadow.tiles*4);
        for(unsigned j = 0; j < shadow.tiles; j++) {
          const uint8_t *piece = ram+0x400+4*j;
          CHECK(piece[0] == shadow.left+8*(int)j && piece[1]+1 == shadow.top);
        }
        ram[0x1bc] = 1;
        ram[0x55] = 0;
        run(0x01f9ac);
        CHECK(!ram[0x55]);
      }
    }
  }
}

static void test_map_water(void) {
  TerrainArt art;
  for(source = 0; source < MAP_COUNT; source++) {
    memset(ram,0,sizeof ram);
    memset(art.colors,0,sizeof art.colors);
    ram[0x1e7] = rom[0x1641b+source];
    for(unsigned frame = 0; frame < 256; frame++) {
      ram[0x4f] = frame;
      ram[0x715] = 0;
      run(0x06ebc1);
      CHECK(ram[0x715] == (!(ram[0x1e7]&128) && frame%8 == 0));
      animate_map_water(&art,source,frame);
      for(unsigned i = 0; i < 16; i++)
        CHECK(art.colors[4][i] == ram[0x280+2*i]+256*ram[0x281+2*i]);
    }
  }
}

static void test_status_layout(void) {
  uint16_t page[8][32];
  battle_status_layout(page);
  memset(ram,0,sizeof ram);
  run(0x1d80a4);
  for(unsigned y = 0; y < 8; y++)
    for(unsigned x = 0; x < 32; x++) {
      unsigned at = 0x3000+64*y+2*x;
      CHECK(page[y][x] == ram[at]+256*ram[at+1]);
    }
}

static void test_battle_scenery(void) {
  static const unsigned layouts[] = {0x0adae6,0x0ae09e,0x0ae1d0,0x0addc4,0x0adc4d,0x0ad9b7,0x0cf822};
  static const unsigned colors[] = {0x08df84,0x08e004,0x08df84,0,0x08de84,0x08de84,0x0cfa80};
  for(source = 0; source < MAP_COUNT; source++) {
    for(int variant = -1; variant < BATTLE_SCENES; variant++) {
      for(unsigned mode = 0; mode < 4; mode++) {
        memset(ram,0,sizeof ram);
        ram[0x1a0] = source;
        ram[0x1bc] = mode&1;
        ram[0x1e7] = (rom[0x1641b+source]&1) | ((mode&2) ? 16 : 0);
        ram[0x1648] = variant < 0 ? 0 : 128;
        ram[0x164b] = variant;
        BattleScene scene = select_battle_scene(source,mode&1,mode&2,variant);
        CHECK((unsigned)scene < BATTLE_SCENES);
        run(0x06eb52);
        CHECK(layouts[scene] == ram[0x83]+256u*ram[0x84]+65536u*ram[0x85]);
        run(0x06ead4);
        unsigned palette = colors[scene];
        if(scene == CAVE_GROUND) palette = 0x0cd100+256*outdoor_schemes[source];
        CHECK(palette == ram[0]+256u*ram[1]+65536u*ram[2]);
      }
    }
  }

  /* Rev 1, technique.inputs frame 3910 with group 17 and scenery
   * selected at the transition. Compare the visible playfield above
   * the announcement, excluding the blank first scanline. */
  static const char *const reference[BATTLE_SCENES] = {
    "34d8b9afa54d46db36a82205660c4a54e8a8b9bafcd116bc84188d3c108f25e7",
    "c749531c7f44631c789620716e590ba01dc3986b9d66e443172e64a9c3617c1b",
    "1686a9df117e06f471bea785419d5efd8a26288aa05bc53f8d95a1de4b4fdc26",
    "96e439ece232bad5de46fdc5dc0eefeb7d9e47194bbb246dbabcda7c0aaff53f",
    "a5076415d489b0bac1cf92b514fff08326c390019d0e15f5627afcd73948a89e",
    "effc760d9883d9027d8bd8a00bbb99f0c03d07e1bd2413473bcb66086e98538b",
    "a173d2618c6f7f73abf33beb119d1fbbbe3e581e4fea8ea998543f747637acac",
  };
  BattleAssets assets;
  CHECK(load_battle_assets(&assets));
  EnemyParty party = {0};
  EnemyArt art[ENEMY_SLOTS];
  arrange_enemies(&party,&assets.groups[17]);
  CHECK(position_enemies(&party,&assets.catalog));
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) CHECK(load_enemy_art(&art[i],party.slots[i].type));
  static BattleImage image;
  static uint8_t pixels[8*SKY_ROWS-1][BATTLE_WIDTH][3];
  for(source = 0; source < BATTLE_SCENES; source++) {
    CHECK(load_battle_scene(&image,source,0));
    if(source != EARTH_SKY && source != NAMEK_SKY) draw_formation_shadows(&image,&party);
    CHECK(draw_enemy_party(&image,&party,&assets.catalog,art));
    for(unsigned y = 1; y < 8*SKY_ROWS; y++)
      for(unsigned x = 0; x < BATTLE_WIDTH; x++)
        color_pixel(pixels[y-1][x],image.color[y][x]);
    char digest[65];
    dbz_sha256(&pixels[0][0][0],sizeof pixels,digest);
    CHECK(!strcmp(digest,reference[source]));
  }
  CHECK(!load_battle_scene(&image,BATTLE_SCENES,0));
  CHECK(!load_battle_scene(&image,CAVE_GROUND,MAP_COUNT));
}

static void test_formations(void) {
  BattleAssets assets;
  CHECK(load_battle_assets(&assets));
  memset(ram, 0, sizeof ram);
  ram[0x1d6] = 0x40;
  for(unsigned building = 0; building < 256; building++) {
    ram[0x1bd] = building;
    for(unsigned roll = 0; roll < 256; roll++) {
      source = building*256 + roll;
      ram[0x2f] = roll;
      ram[0x30] = 0xab;
      ram[0x31] = 0x34;
      ram[0x32] = 0x12;
      ram[0xea3] = 0xff;
      run(0x02d8a5);
      RandomStreams sample = {0xab00u + roll, 0x1234};
      CHECK(training_group(&assets.training, building, sample) == ram[0xea3]);
      CHECK(ram[0x2f] == roll && ram[0x30] == 0xab && ram[0x31] == 0x34 && ram[0x32] == 0x12);
    }
  }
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
      if(enemy->present) CHECK(load_enemy_art(&art[i], enemy->type) == available);
    }
    if(source == 17) {
      CHECK(load_battle_scene(&image,EARTH_GROUND,0));
      draw_formation_shadows(&image,&party);
      for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
        FormationShadow shadow;
        CHECK(formation_shadow(&shadow,&party.slots[i],i));
        for(unsigned x = 0; x < 8*shadow.tiles; x++)
          CHECK(image.color[shadow.top+3][shadow.left+x] == 0);
      }
    }
    CHECK(draw_enemy_party(&image, &party, &assets.catalog, art) == available);
    if(!available) {
      for(unsigned pose = 0; pose < 2; pose++) {
        EnemyParty lineup;
        CHECK(make_enemy_lineup(&lineup, &party, &assets.catalog,
                                pose ? SUBSTITUTE_ONE : SUBSTITUTE_ZERO));
        CHECK(load_enemy_art(&art[0], lineup.slots[0].type));
        CHECK(draw_enemy_party(&image, &lineup, &assets.catalog, art));
        CHECK(party.slots[0].type == assets.groups[source].type[0]);
      }
    }
  }
}

static void compare_text_page(const TextPage *page, TextStatus status, const TextFont *font) {
  memset(ram+0x3000, 0, 2048);
  bool portrait = false;
  for(unsigned steps = 0; steps < 512; steps++) {
    run(0x01cf3a);
    if((ram[0x71b]&15) == 5) run(0x01cec6);
    else run(0x01cfb2);
    unsigned mode = ram[0x71b]&15;
    if(mode == 4) {
      portrait = true;
      PortraitPlacement placement = place_portrait(page, ram[0x733] == 1, 0, false);
      CHECK(placement.speaker == ram[0xd01]);
      CHECK(placement.x + 16 == ram[0xd03] && placement.y + 16 == ram[0xd02]);
      if(ram[0x733] == 1) {
        CHECK(page->side == ram[0x7b6]);
        /* The paired portrait draws a separate frame on this layer. */
        memset(ram+0x3000, 0, 2048);
      }
      ram[0x71b] = 1;
    }
    if(mode == 2 || mode == 3) break;
  }
  CHECK(portrait == page->portrait);
  CHECK((ram[0x71b]&31) == (status == TEXT_NEXT_PAGE ? 2 : status == TEXT_PROMPT ? 19 : 3));
  CHECK(2*(page->promptRow*32+page->promptColumn) == ram[0x728]+256u*ram[0x729]);
  for(unsigned y = 0; y < TEXT_ROWS; y++) {
    for(unsigned x = 0; x < TEXT_COLUMNS; x++) {
      const uint8_t *tile = ram + 0x3000 + 2*(y*32+x);
      if(page->tiles[y][x] != tile[0]+256u*tile[1])
        fprintf(stderr, "bank %u line %u at %u,%u got %04x expected %02x%02x\n",
                ram[0x733], ram[0x723]+256u*ram[0x724], x,y,page->tiles[y][x],tile[1],tile[0]);
      CHECK(page->tiles[y][x] == tile[0]+256u*tile[1]);
    }
    for(unsigned row = 0; row < 8; row++) {
      uint8_t pixels[256];
      draw_text_row(pixels, font, page, 8*y+row);
      for(unsigned x = 0; x < 256; x++) {
        const uint8_t *tile = ram + 0x3000 + 2*(y*32+x/8);
        unsigned id = tile[0]+256u*(tile[1]&3);
        const uint8_t *planes = ram+0x9000+16*id+2*row;
        unsigned mask = 128u >> (x%8);
        CHECK(pixels[x] == (id ? !!(planes[0]&mask) + 2*!!(planes[1]&mask) : 0));
      }
    }
  }
  ram[0x71b] = 1;
}

static ActionResult run_action(DialogueState *state, unsigned script, unsigned action) {
  source = action;
  ram[0x72c] = script;
  ram[0x72d] = script >> 8;
  ram[0x72e] = action | 128;
  run(0x01d433);
  return apply_dialogue_action(state, script, action, support_attributes);
}

static unsigned story_offset(void) {
  return ram[0xa5]+256u*ram[0xa6]+ram[0x1dc]+256u*ram[0x1dd];
}

/* Exercise the movement phase directly. Some timer values are absent
 * from the shipped paths but can occur in a new story. */
static void test_story_timers(void) {
  for(unsigned actor = 0; actor < 2; actor++)
    for(unsigned facing = FACE_DOWN; facing <= FACE_RIGHT; facing++)
      for(unsigned duration = 1; duration <= 256; duration++) {
        source = (actor << 16) | (facing << 8) | (uint8_t)duration;
        memset(ram,0,8192);
        ram[0x1d9] = actor ? 4 : 23;
        ram[0x1da] = 2;
        ram[0x164f] = facing;
        ram[0x1650] = 3;
        ram[0x1652] = (uint8_t)duration;
        unsigned base = actor ? 0x1673 : 0x1a2;
        ram[base] = ram[base+2] = 1;
        StoryPath path = {.count=1,.segments={{facing,3,duration}}};
        StoryMotion motion = {.position={1,1}};
        CHECK(tick_story_motion(&motion,&path,actor));
        run(0x03ac41);
        CHECK(tick_story_motion(&motion,&path,actor));
        CHECK(motion.moving == (ram[0x1da] == 2));
        CHECK(motion.position.x == ram[base]+256u*ram[base+1]);
        CHECK(motion.position.y == ram[base+2]+256u*ram[base+3]);
      }
}

static void test_story_motion(const StoryAssets *data) {
  test_story_timers();
  for(unsigned actor = 0; actor < 2; actor++) {
    for(source = 0; source < REV1_PATHS; source++) {
      memset(ram, 0, 8192);
      ram[0x1d9] = actor ? 4 : 23;
      ram[0x1da] = 1;
      ram[0x164c] = source;
      unsigned base = actor ? 0x1673 : 0x1a2;
      ram[base] = 11;
      ram[base+2] = 29;
      StoryMotion motion = {.position={11,29}};
      for(unsigned tick = 0; !motion.done && tick < 1600; tick++) {
        run(0x03ac41);
        CHECK(tick_story_motion(&motion, &data->paths[source], actor));
        CHECK(motion.done == !!(ram[0x1648]&64));
        CHECK(motion.position.x == ram[base]+256u*ram[base+1]);
        CHECK(motion.position.y == ram[base+2]+256u*ram[base+3]);
        CHECK((unsigned)motion.facing == (actor ? ram[0x1677]/2 : ram[0xd59]));
      }
      CHECK(motion.done);
    }
  }
}

static ActorCheck castCheck;

static void compare_cast(const StoryCast *cast, WorldPoint camera, unsigned tick, bool share) {
  memset(ram+0x300, 0, 0x320);
  ram[0x55] = ram[0x56] = ram[0x715] = 0;
  ram[0x61] = !share;
  ram[0x33] = camera.x;
  ram[0x34] = camera.x>>8;
  ram[0x35] = camera.y;
  ram[0x36] = camera.y>>8;
  ram[0x4f] = tick;
  castCheck.expected = (ActorFrame){0};
  CHECK(draw_story_cast(&castCheck.expected, &castCheck.assets, cast, camera, tick, share));
  run(0x03b588);
  run(0x03b625);
  run(0x0098d5);
  castCheck.pending = true;
  check_actors(&castCheck, ram);
  CHECK(!castCheck.failed);
}

static void write_point(unsigned offset, WorldPoint point) {
  ram[offset] = point.x;
  ram[offset+1] = point.x>>8;
  ram[offset+2] = point.y;
  ram[offset+3] = point.y>>8;
}

static void test_story_scenery(void) {
  const WorldPoint camera = {65520,65520};
  const int edges[] = {-1,0,32,254,255,256};
  for(unsigned kind = 0; kind < WORLD_POSES; kind++)
    for(unsigned page = 0; page < 2; page++)
      for(unsigned edge = 0; edge < sizeof edges / sizeof *edges; edge++) {
        memset(ram, 0, 8192);
        StoryCast cast = {0};
        for(unsigned i = 0; i < SCENE_SCENERY; i++) {
          bool alternate = page ^ (i & 1);
          WorldPoint point = {camera.x+(i == 0 ? edges[edge] : 48),
                              camera.y+(i == 1 ? edges[edge] : 64)};
          if(i == 2 && edge == 0) continue; /* A hole hides the fourth slot. */
          unsigned id = i < 2 ? kind : 22;
          cast.scenery[i] = (SceneScenery){.occupied=true, .primaryTiles=!alternate,
                                         .kind=id, .position=point};
          ram[0x16b1+6*i] = 0x80 | (alternate ? 0x40 : 0) | id;
          write_point(0x16b3+6*i, point);
        }
        compare_cast(&cast, camera, 0, false);
      }
}

static bool same_point(unsigned offset, WorldPoint point) {
  return point.x == ram[offset]+256u*ram[offset+1] &&
         point.y == ram[offset+2]+256u*ram[offset+3];
}

static void compare_story_view(StoryCommand cue) {
  DialogueState view = {.arrival={1100,720},.camera={972,600},
    .savedArrival={260,360},.savedCamera={132,240},.map=7,.building=13,
    .indoors=true,.contactKind=4,.zone=7,.battleMode=128,.battleCount=3,
    .trainingAccess=64,.sessionsLeft=3,.reward=30};
  write_point(0x1aa, view.arrival);
  write_point(0x1a6, view.camera);
  write_point(0x1657, view.savedArrival);
  write_point(0x165b, view.savedCamera);
  view.enemiesVisible = true;
  view.textTimer = ram[0x725] = 7;
  ram[0xea1] = 128;
  ram[0x1a0] = view.map;
  ram[0x1a1] = 128;
  ram[0x1bd] = view.building;
  ram[0xd87] = view.contactKind;
  ram[0xd8b] = view.zone;
  ram[0x1ae] = view.battleMode;
  ram[0x1b0] = view.battleCount;
  ram[0x1d6] = view.trainingAccess;
  ram[0x1e4] = view.sessionsLeft;
  ram[0xd53] = view.reward;
  run(0x03ac41);
  CHECK(apply_story_view(&view, cue));
  CHECK(same_point(0x1aa, view.arrival) && same_point(0x1a6, view.camera));
  CHECK(same_point(0x1657, view.savedArrival) && same_point(0x165b, view.savedCamera));
  CHECK(ram[0x1a0] == view.map && ram[0x1bd] == view.building && !!ram[0x1a1] == view.indoors);
  CHECK(ram[0xd87] == view.contactKind && ram[0xd8b] == view.zone);
  CHECK(ram[0x1ae] == view.battleMode && ram[0x1b0] == view.battleCount);
  CHECK(ram[0x1d6] == view.trainingAccess && ram[0x1e4] == view.sessionsLeft);
  CHECK(ram[0xd53] == view.reward && ram[0x1bc] == view.travelMode);
  CHECK(view.textTimer == ram[0x725] && view.enemiesVisible == !!ram[0xea1]);
}

static void compare_story_walk(const StoryPath *path, bool follow) {
  static TerrainAssets terrain;
  CHECK(load_field_map(&terrain, 0));
  memcpy(ram+0x702, terrain.key, 8);
  StoryWalk walk = {.motion={.position={1152,1144},.facing=FACE_LEFT},.follow=follow};
  FollowCamera camera = {.position={1024,1024}};
  ram[0xd59] = walk.motion.facing;
  write_point(0x1a2, walk.motion.position);
  write_point(0x33, camera.position);
  if(!ram[0x1da]) run(0x03ac41);
  for(unsigned tick = 0; !walk.motion.done && tick < 1600; tick++) {
    memset(ram+0x800, 0, 512);
    ram[0x4f] = tick;
    cameraUpdate = KEEP_TILES;
    run(0x03ac41);
    CHECK(tick_story_walk(&walk, path, &camera, &terrain.map, tick));
    CHECK(same_point(0x1a2, walk.motion.position) && walk.motion.facing == ram[0xd59]);
    CHECK(walk.update == cameraUpdate);
    CHECK(walk.pose == ram[0x1e3] && same_point(0x33, camera.position));
    CHECK(walk.motion.done == !!(ram[0x1648]&64));
  }
  CHECK(walk.motion.done && !ram[0x1db]);
}

static void compare_story_flight(StoryCommand cue, unsigned trial) {
  bool landing = cue.op == STORY_LAND;
  FieldState field = {0};
  field.player.position = (WorldPoint){300,720};
  field.player.facing = (source+trial)%4;
  field.player.flying = landing;
  field.clock.pressure = trial ? 15 : 2;
  ram[0x1bc] = landing ? 0xc1 : 0x80;
  ram[0xd8a] = field.clock.pressure;
  ram[0xd59] = field.player.facing;
  write_point(0x1a2, field.player.position);
  run(0x03ac41);
  CHECK(begin_story_flight(&field, cue));
  CHECK(!begin_story_flight(&field, cue));
  for(unsigned tick = 0; field.animating && tick < 100; tick++) {
    ram[0x4f] = tick+trial;
    run(0x03ac41);
    CHECK(tick_story_flight(&field, ram[0x4f]&1) == !!(ram[0x1669]&128));
    CHECK(same_point(0xd5a, field.animation.sprite));
    CHECK(ram[0x1e3] == field.animation.pose && ram[0xd8a] == field.clock.pressure);
    CHECK(ram[0x59] == field.animation.delay);
  }
  CHECK(!field.animating && !ram[0xd68] && (ram[0x1648]&64));
  CHECK(field.player.flying == !!(ram[0x1bc]&1) && field.player.stopped == !!(ram[0x1bc]&32));
  CHECK(same_point(0xd55, field.player.speed));
}

/* Compare the display values at the same offset from each scene
 * transition. The field player includes its own transfer delays. */
static void test_ending_effects(void) {
  memset(ram,0,sizeof ram);
  for(unsigned challenge = 0; challenge < 2; challenge++) {
    ram[0x29] = 0;
    ram[0x82] = challenge ? VEGETA_CHALLENGE : 0;
    for(source = 1; source <= 8206; source++) {
      ram[0x73] = source;
      ram[0x74] = source>>8;
      run(0xbaf9);
      CHECK(ending_light(source,ram[0x82]) == ram[0x29]);
    }
  }
  ram[0x81] = 1;
  const unsigned romCuts[] = {128,1008,1776,1904,2927};
  const unsigned playerCuts[] = {0,SPACE_FLIGHT_START,SPACE_FLIGHT_END,EARTH_ARRIVAL,
                                 RETURN_TITLE_TICK-HOMECOMING_TICK-END_SIGN_FRAMES};
  for(unsigned scene = 0; scene < 4; scene++) {
    ram[0x29] = 0;
    for(source = romCuts[scene]+(scene == 0); source < romCuts[scene+1]; source++) {
      ram[0x73] = source;
      ram[0x74] = source>>8;
      run(0xbaf9);
      /* Compare the fade-in from the start and the fade-out from the end.
       * Allow different lengths only during the fully lit hold. */
      unsigned elapsed = source-romCuts[scene], left = romCuts[scene+1]-source;
      unsigned age = left <= 16 ? playerCuts[scene+1]-left : playerCuts[scene]+elapsed;
      if(left > 16 && elapsed >= 16) {
        CHECK(ram[0x29] == 15);
        continue;
      }
      CHECK(ending_light(HOMECOMING_TICK+age,VEGETA_CHALLENGE) == ram[0x29]);
    }
    for(unsigned age = playerCuts[scene]+16; age+16 < playerCuts[scene+1]; age++)
      CHECK(ending_light(HOMECOMING_TICK+age,VEGETA_CHALLENGE) == 15);
  }
  for(source = 10300; source < 10408; source++) {
    ram[0x73] = source;
    ram[0x74] = source>>8;
    run(0xb243);
    ChallengerColors colors = challenger_colors(source);
    CHECK(ram[3] == (colors == CHALLENGER_FLASH ? 74 : colors == CHALLENGER_GOLD ? 72 : 70));
  }
  for(source = 11160; source < VEGETA_DUEL_TICK; source++) {
    ram[0x73] = source;
    ram[0x74] = source>>8;
    run(0xbb72);
    CHECK(ending_mosaic(source,VEGETA_CHALLENGE) == mosaicSize);
    CHECK(!ending_mosaic(source,HOME_GOKU));
  }
  source = 0;
}

static void test_star_motion(void) {
  const uint16_t seeds[] = {0,1,0x7fff,0xffff};
  for(unsigned i = 0; i < sizeof seeds/sizeof *seeds; i++) {
    for(unsigned flight = 0; flight < 2; flight++) {
      memset(ram,0,sizeof ram);
      ram[0x2f] = seeds[i];
      ram[0x30] = seeds[i]>>8;
      run(0xb42d);
      StarField stars;
      seed_stars(&stars,seeds[i]);
      unsigned duration = flight ? SPACE_FLIGHT_END-SPACE_FLIGHT_START : 384;
      for(source = 0; source <= duration; source++) {
        CHECK(stars.seed == ram[0x2f]+256u*ram[0x30]);
        for(unsigned j = 0; j < FLIGHT_STARS; j++) {
          CHECK(stars.x[j] == ram[0x801+2*j]);
          CHECK(stars.y[j] == ram[0x800+2*j]);
        }
        if(source == duration) break;
        unsigned tick = flight ? (0x3f0+source)%256 : source;
        ram[0x73] = tick;
        ram[0x74] = tick>>8;
        ram[0x55] = ram[0x56] = 0;
        run(0xa898);
        move_stars(&stars,tick);
      }
    }
  }
}

/* Feed the same pose to each original sprite writer and the portable
 * renderer. Start partway through the hardware list to exercise all four
 * positions in the shared size/X byte, including the last available slot. */
static void test_sprite_writers(void) {
  static const SpritePart parts[] = {
    {-128,-127,1,0x01}, {-16,-8,2,0x82}, {-8,0,3,0x40},
    {0,0,4,0x20}, {8,8,5,0x03}, {127,127,6,0x08}
  };
  static const unsigned writers[] = {0x849c,0x85b9,0x85cf,0x85e9,0x85ef};
  static const int edges[] = {-257,-256,-1,0,7,128,167,239,240,255,256};
  const WorldPoint camera = {65530,65520};
  for(unsigned w = 0; w < sizeof writers/sizeof *writers; w++) {
    source = writers[w];
    bool screen = w >= 3;
    for(unsigned flags = 0; flags < 8; flags++)
      for(unsigned i = 0; i < sizeof edges/sizeof *edges; i++)
        for(unsigned j = 0; j < sizeof edges/sizeof *edges; j++) {
          int x = edges[i], y = edges[j];
          if(screen && (x < 0 || y < 0 || x > 255 || y > 255)) continue;
          bool large = flags&1, mirror = flags&2, invert = !screen && (flags&4);
          bool alternate = w == 4 || (w == 2 && (flags&4));
          unsigned first = (i+j)%5 == 4 ? SPRITE_LIMIT-1 : (i+j)%5;
          ActorPose pose = {parts,sizeof parts/sizeof *parts,large};
          memset(ram,0,0x2000);
          ram[1] = 0x10;
          ram[3] = 6 | (mirror ? 64 : 0) | (invert ? 128 : 0);
          ram[9] = alternate;
          ram[0xe] = 168;
          ram[0x55] = (uint8_t)(4*first);
          ram[0x56] = first/64;
          write_point(0x33,camera);
          write_point(0x0a,(WorldPoint){screen ? y : y+camera.y,screen ? x : x+camera.x});
          ram[0x1000] = large;
          for(unsigned p = 0; p < pose.count; p++) {
            uint8_t *record = ram+0x1001+4*p;
            record[0] = parts[p].dy;
            record[1] = parts[p].tile;
            record[2] = parts[p].attributes;
            record[3] = parts[p].dx;
          }
          ram[0x1001+4*pose.count] = 0x80;
          run(source);
          ActorCheck check = {.first=first,.pending=true,.expected={.count=first}};
          draw_pose_flipped(&check.expected,&pose,x,y,3,alternate,w == 1 ? 168 : 240,mirror,invert);
          check_actors(&check,ram);
          if(check.failed) fprintf(stderr,"Sprite at %d,%d flags %u first %u\n",x,y,flags,first);
          CHECK(!check.failed);
        }
  }
}

static void test_field_appearance(void) {
  for(source = 0; source < MAP_COUNT+BUILDING_COUNT; source++) {
    int building = source < MAP_COUNT ? -1 : (int)source-MAP_COUNT;
    ram[0x1a1] = building >= 0 ? 128 : 0;
    ram[0x1a0] = source%MAP_COUNT;
    ram[0x1bd] = building >= 0 ? building : 0;
    run(0x0086c8);
    CHECK(field_palette_slot(source%MAP_COUNT,building) == ram[0xd85]);
    for(unsigned flags = 0; flags < 16; flags++) {
      memset(ram, 0, 8192);
      FieldAppearance look = {.playerArt=1,.playerKind=1,.fieldArt=12,
                              .overridePlayer=flags&1,.replacement=2};
      StoryCursor cursor = {.event=flags&4 ? 72 : 25};
      ram[0x1d2] = ram[0x1e2] = 1;
      ram[0x1d3] = 12;
      ram[0x1d4] = look.overridePlayer ? 130 : 0;
      ram[0x1d7] = flags&2 ? 128 : 0;
      ram[0x1d8] = cursor.event;
      ram[0x1648] = flags&8 ? 128 : 0;
      ram[0x1a1] = building >= 0 ? 128 : 0;
      ram[0x1a0] = source%MAP_COUNT;
      ram[0x1bd] = building >= 0 ? building : 0;
      run(0x00877e);
      CHECK(select_field_appearance(&look, source%MAP_COUNT, building, flags&8 ? &cursor : NULL, flags&2));
      CHECK(look.playerArt == ram[0x1d2] && look.fieldArt == ram[0x1d3] && look.playerKind == ram[0x1e2]);
    }
  }
  FieldAppearance invalid = {0};
  CHECK(!select_field_appearance(&invalid, MAP_COUNT, -1, NULL, false));
  CHECK(!select_field_appearance(&invalid, 0, BUILDING_COUNT, NULL, false));
  FieldSpriteArt art = {0};
  invalid.fieldArt = FIELD_ART_SETS;
  CHECK(!load_field_sprites(&art, invalid));
  memset(spriteTiles, 0x5a, sizeof spriteTiles);
  memset(art.tiles, 0x5a, sizeof art.tiles);
  for(source = 0; source < FIELD_ART_SETS; source++) {
    memset(ram, 0, sizeof ram);
    FieldAppearance look = {.playerArt=source%3,.fieldArt=source};
    ram[0x1d2] = look.playerArt;
    ram[0x1d3] = look.fieldArt;
    run(0x0087d0);
    run(0x008921);
    CHECK(load_field_sprites(&art, look));
    CHECK(!memcmp(art.tiles, spriteTiles, sizeof spriteTiles));
    for(unsigned i = 0; i < ACTOR_SLOTS; i++)
      for(unsigned j = 0; j < PALETTE_COLORS; j++) {
        unsigned p = 0x300+32*i+2*j;
        CHECK(art.palettes[i].colors[j] == ram[p]+256u*ram[p+1]);
      }
  }
}

static void compare_nail_cast(const StoryCursor *story, const StoryCast *cast) {
  CHECK(story->fieldStage == ram[0x165f]);
  for(unsigned i = 0; i < SCENE_ACTORS; i++) {
    const SceneActor *actor = &cast->actors[i];
    unsigned record = 0x1671+7*i;
    CHECK(actor->present == !!(ram[record]&128));
    if(!actor->present) break;
    CHECK(actor->kind == (ram[record]&63));
    CHECK(same_point(record+2,actor->motion.position));
    CHECK(2*actor->motion.facing == ram[record+6]);
  }
}

static void test_nail_cast(void) {
  /* Each of five paths can be absent, fallen or healthy. Reverse the
   * order too, and leave a sixth-slot boundary case outside the scan. */
  for(source = 0; source < 2*243; source++) {
    memset(ram,0,sizeof ram);
    StoryCursor story = {.event=52};
    StoryCast cast = {0};
    Hero heroes[ALLY_SLOTS] = {0};
    uint8_t flags[32] = {4};
    ram[0x170] = flags[0];
    unsigned layout = source%243;
    for(unsigned i = 0; i < 5; i++, layout /= 3) {
      unsigned path = source < 243 ? PATH_KRILLIN+i : PATH_VEGETA-i;
      unsigned slot = i+1;
      heroes[slot] = (Hero){.active=layout%3 != 0,.hp=layout%3 == 2,.path=path};
      ram[0xb00+32*slot] = layout%3 == 2 ? 0xc0 : layout%3 ? 0x80 : 0;
      ram[0xb1c+32*slot] = path;
    }
    heroes[6] = (Hero){.active=true,.hp=1,.path=PATH_KRILLIN};
    ram[0xbc0] = 0xc0;
    ram[0xbdc] = PATH_KRILLIN;
    for(unsigned stage = 0; stage < 2; stage++) {
      run(0x03f884);
      CHECK(stage_nail_cast(&story,&cast,heroes,flags));
      compare_nail_cast(&story,&cast);
      CHECK(!memcmp(flags,ram+0x170,sizeof flags));
    }
    story.fieldStage = ram[0x165f] = 3;
    ram[0x15fa] = 0x80+(source&1);
    run(0x03f884);
    CHECK(stage_nail_cast(&story,&cast,heroes,flags));
    compare_nail_cast(&story,&cast);
  }
}

static void test_invasion_interludes(void) {
  const unsigned stages[] = {3,5,6,8};
  const unsigned rounds[] = {0,2,3,4,6,7,8};
  for(unsigned i = 0; i < sizeof stages / sizeof *stages; i++)
    for(unsigned j = 0; j < sizeof rounds / sizeof *rounds; j++)
      for(unsigned bits = 0; bits < 8; bits++) {
        source = stages[i]*1000+rounds[j]*10+bits;
        memset(ram, 0, sizeof ram);
        StoryCursor story = {.event=17,.battleStage=stages[i]};
        uint8_t flags[32] = {(bits&1 ? 2 : 0)|(bits&2 ? 8 : 0)|(bits&4 ? 64 : 0)};
        ram[0x1648] = 128;
        ram[0x1d8] = 17;
        ram[0x1661] = stages[i];
        ram[0xc40] = rounds[j];
        ram[0x170] = flags[0];
        ram[0x2800] = 192;
        unsigned joined = 0;
        for(unsigned line = 0; line < 7; line++) {
          InvasionCue cue = invasion_interlude(&story,rounds[j],flags);
          joined += cue.join;
          ram[0x71b] = 0;
          /* Collapse portrait loads and acknowledge the transition
           * between the warning and Goku's appearance. */
          for(unsigned tick = 0; tick < 12; tick++) {
            run(0x03dd83);
            if(ram[0x71b] || ram[0x1661] != stages[i] || !ram[0xd89]) break;
          }
          unsigned script = ram[0x71b] ? ram[0x72c]+256u*ram[0x72d] : NO_DIALOGUE;
          CHECK(script == cue.script);
          if(script != NO_DIALOGUE) {
            StoryCommand portrait = invasion_portrait(script);
            const uint8_t *record = ram+0xd00+4*portrait.target;
            CHECK(record[0] == (0xa1 | (portrait.detail<<1)));
            CHECK(record[1] == portrait.value);
            CHECK(record[2] == portrait.position.y && record[3] == portrait.position.x);
          }
          CHECK(ram[0x1bb] == joined);
          CHECK(story.battleStage == ram[0x1661] && flags[0] == ram[0x170]);
          CHECK(cue.endBattle == (ram[0x15fa] == 128));
          if(cue.script == NO_DIALOGUE) break;
          CHECK(line < 6);
        }
      }
}

static void test_raditz_round_dialogue(void) {
  const uint8_t rounds[] = {0,1,2,127,255};
  for(unsigned held = 0; held < 2; held++)
    for(unsigned r = 0; r < sizeof rounds; r++)
      for(unsigned slot = 0; slot < ALLY_SLOTS; slot++)
        for(unsigned status = 0; status < 3; status++)
          for(unsigned technique = 0; technique < 6; technique++) {
            memset(ram, 0, 8192);
            Encounter battle = {.group=5, .roundCounter=rounds[r]};
            battle.raditz.phase = held ? RADITZ_HELD : RADITZ_FREE;
            ram[0x1648] = 128;
            ram[0x1d8] = 1;
            ram[0xc42] = held ? 8 : 0;
            ram[0xc40] = rounds[r];
            unsigned base = 0xb00+32*slot;
            ram[base] = status == 2 ? 192 : status == 1 ? 128 : 0;
            ram[base+28] = PATH_PICCOLO;
            battle.heroes[slot] = (Hero){.active=status != 0, .hp=status == 2, .path=PATH_PICCOLO};
            battle.menu.moveIndices[slot] = ram[base+18] = technique;
            run(0x03dcb2);
            unsigned script = ram[0x71b] ? ram[0x72c]+256u*ram[0x72d] : NO_DIALOGUE;
            CHECK(raditz_round_dialogue(&battle) == script);
            CHECK((ram[0x24] == 0x84 && ram[0x25] == 2) == (script == NO_DIALOGUE));
          }
}

static void test_battle_intros(void) {
  static const uint8_t groups[] = {0,79,80,81,84,89,103,104,105,107};
  BattleIntro intro;
  for(unsigned event = 0; event <= 80; event++) {
    unsigned stages = event == 17 ? 12 : event == 63 ? 5 : 1;
    for(unsigned stage = 0; stage < stages; stage++) {
      for(unsigned sample = 0; sample < 12; sample++) {
        for(unsigned g = 0; g < sizeof groups; g++) {
          source = event*65536+stage*256+sample;
          memset(ram, 0, 8192);
          StoryCursor story = {.event=event,.battleStage=stage,.group=groups[g],
            .skipIntro=sample&1,.interlude=sample&2 ? 128 : 0,.introVariant=sample&1 ? 128 : 0};
          Hero party[ALLY_SLOTS] = {0};
          unsigned slot = sample%3 == 0 ? 0 : ALLY_SLOTS-1;
          party[0].type = ram[0xb01] = 35;
          party[slot].active = sample%3 != 0;
          party[slot].hp = sample%3 == 2;
          party[slot].path = ram[0xb1c+32*slot] = event == 54 ? 7 : 11;
          ram[0xb00+32*slot] = party[slot].active ? (party[slot].hp ? 192 : 128) : 0;
          ram[0x1648] = event < 80 ? 128 : 0;
          ram[0x1d8] = event;
          ram[0xea3] = story.group;
          ram[0x1661] = stage;
          ram[0x1662] = story.interlude;
          ram[0x1664] = story.skipIntro ? 128 : 0;
          ram[0x1665] = story.introVariant;
          ram[0xd60] = 3;
          introWindow = false;
          run(0x01abdd);
          CHECK(select_battle_intro(&intro, event < 80 ? &story : NULL, party));
          unsigned script = ram[0x71b] ? ram[0x72c]+256u*ram[0x72d] : NO_DIALOGUE;
          CHECK(intro.script == script && intro.drawWindow == introWindow);
          CHECK(ram[0x25] == (intro.progress == INTRO_SKIP ? 5 : 0));
          CHECK(ram[0xd60] == (intro.progress == INTRO_ADVANCE ? 4 : intro.progress == INTRO_RESTART ? 1 : 3));
          CHECK(story.battleAnimation == ram[0x15e8] && story.introVariant == ram[0x1665]);
          CHECK(story.inserts[0] == ram[0x1640]+256u*ram[0x1641]);
        }
      }
    }
  }
  StoryCursor invalid = {.event=80};
  CHECK(!select_battle_intro(&intro, &invalid, NULL));
}

static void compare_condition(StoryProgram program, unsigned index, unsigned trial) {
  memset(ram, 0, sizeof ram);
  uint8_t flags[32];
  memset(flags, trial&1 ? 255 : 0, sizeof flags);
  flags[2] = trial/2;
  flags[3] = trial/4;
  memcpy(ram+0x170, flags, sizeof flags);
  Hero heroes[ALLY_SLOTS] = {0};
  SupportInventory cards = {0};
  DialogueState state = {.heroes=heroes,.inventory=&cards};
  state.battleRound = ram[0x1652] = trial%12;
  state.map = ram[0x1a0] = 35+trial%7;
  state.recentMaps[0] = ram[0x1e8] = 35+trial/7%7;
  state.recentMaps[1] = ram[0x1e9] = 35+trial/49%7;
  unsigned slot = trial%ALLY_SLOTS, path = program.commands[index].value;
  if(trial&2) {
    heroes[slot] = (Hero){.active=true,.path=path,.hp=trial&4};
    ram[0xb00+32*slot] = trial&4 ? 192 : 128;
    ram[0xb1c+32*slot] = path;
  }
  static const uint8_t types[] = {17,16,23,33,34,35,36,37,38,39,4,16,12,33};
  for(unsigned i = 0; i < sizeof types; i++) {
    if(!(trial & (1u<<(i%9)))) continue;
    unsigned j = cards.count++;
    cards.cards[j] = (SupportCard){types[i],128+i};
    ram[0x100+2*j] = types[i];
    ram[0x101+2*j] = 128+i;
  }
  ram[0x1b2] = cards.count;
  StoryCursor cursor = {.next=index,.inserts={0x50ff}};
  ram[0x1db] = state.trainingWins = trial%5;
  ram[0x1640] = 255;
  ram[0x1641] = 0x50;
  StoryCommand cue;
  CHECK(step_story(&cursor, &program, flags, &cue));
  unsigned table = 0x1b6a8+2*rom[0x28000+source+1];
  run(0x030000+rom[table]+256*rom[table+1]);
  if(cue.op != STORY_CHECK_PROGRESS)
    CHECK(apply_story_condition(&state, cue, flags));
  CHECK(!memcmp(flags, ram+0x170, sizeof flags));
  CHECK(!memcmp(state.recentMaps, ram+0x1e8, 3));
  CHECK(state.trainingWins == ram[0x1db]);
  CHECK(cursor.inserts[0] == ram[0x1640]+256*ram[0x1641]);
  CHECK(cards.count == ram[0x1b2]);
  for(unsigned i = 0; i < SUPPORT_CAPACITY; i++) {
    CHECK(cards.cards[i].type == ram[0x100+2*i]);
    CHECK(cards.cards[i].attributes == ram[0x101+2*i]);
  }
}

static void compare_screen_tiles(StoryCommand cue, unsigned step) {
  uint8_t expected[FIELD_SPRITE_BYTES], actual[FIELD_SPRITE_BYTES];
  memset(expected, 0x35, sizeof expected);
  memset(actual, 0x35, sizeof actual);
  for(unsigned i = 0; i < 2; i++) {
    const uint8_t *job = ram+0x800+8*i;
    unsigned dest = 2*(job[1]+256*job[2]);
    unsigned from = job[3]+256*job[4];
    CHECK(job[0] == 128 && job[5] == 0x7e && job[6] == 0 && job[7] == 1);
    CHECK(dest+256 <= sizeof expected);
    memcpy(expected+dest, ram+from, 256);
  }
  CHECK(load_screen_tiles(actual, cue, step));
  CHECK(!memcmp(expected, actual, sizeof expected));
}

static void compare_menu(const TextPage *page) {
  for(unsigned y = 0; y < TEXT_ROWS; y++)
    for(unsigned x = 0; x < TEXT_COLUMNS; x++) {
      unsigned p = 0x3000+64*y+2*x;
      if(page->tiles[y][x] != ram[p]+256*ram[p+1])
        fprintf(stderr, "menu %u,%u C %04x ROM %04x\n", x,y,page->tiles[y][x],ram[p]+256*ram[p+1]);
      CHECK(page->tiles[y][x] == ram[p]+256*ram[p+1]);
    }
}

static void test_menu_strings(void) {
  /* Pass the same encoded text to both writers. Compare the entire page
   * so marks on the preceding row and clear tiles are checked too. */
  for(source = 0; source < 44; source++) {
    const uint8_t *pointer = rom+0x12b66+2*source;
    const uint8_t *record = rom+0x8000+pointer[0]+256u*pointer[1];
    TextPage page = {0};
    CHECK(write_card_name(&page,4,1,(TextSpan){record+1,record[0]}));
    memset(ram,0,sizeof ram);
    ram[0] = 2*(TEXT_COLUMNS+4);
    ram[3] = source;
    run(0x01bc09);
    compare_menu(&page);
  }
}

static void test_hand_cursor(void) {
  for(unsigned battle = 0; battle <= 1; battle++) {
    for(unsigned count = battle ? 1 : HAND_SIZE; count <= HAND_SIZE; count++) {
      for(unsigned slot = 0; slot < count; slot++) {
        for(unsigned direction = 1; direction <= 2; direction++) {
          source = 1000*battle+100*count+10*slot+direction;
          memset(ram,0,sizeof ram);
          ram[0] = 0xd2;
          ram[0x61] = battle;
          ram[0xd5f] = battle ? 1 : 2;
          ram[0xd62] = slot;
          ram[0x48] = direction;
          if(count < HAND_SIZE) ram[0x140+6*count] = 0x80;
          run(0x01bd84);
          unsigned next = (slot+(direction == 1 ? 1 : count-1))%count;
          CHECK(ram[0xd64] == count && ram[0xd62] == next && ram[0x1100+23] == next);
          TextPage page = {0};
          page.tiles[3][9+4*slot] = battle ? 0x3d40 : 0x2401;
          page.tiles[3][9+4*next] = battle ? 0x2d10 : 0x2929;
          compare_menu(&page);
        }
      }
    }
  }
}

static void test_battle_roster(void) {
  for(unsigned count = 1; count <= ALLY_SLOTS; count++)
    for(unsigned trial = 0; trial < 32; trial++)
      for(unsigned view = 0; view <= (count+2)/3; view++) {
        source = count*10000+trial*100+view;
        memset(ram,0,sizeof ram);
        Encounter fight = {0};
        ram[0x1bb] = count;
        fight.tactics.charging = trial&1;
        fight.tactics.surcharge = trial&2;
        ram[0xc37] = fight.tactics.charging ? 128 : 0;
        ram[0xc36] = fight.tactics.surcharge ? 128 : 0;
        for(unsigned i = 0; i < count; i++) {
          if(i+1 < count && trial == 31 && i%2 == 0) continue;
          unsigned base = 0xb00+32*i, path = (i+trial)%GROWTH_PATHS;
          Hero *hero = &fight.heroes[i];
          *hero = (Hero){.active=true,.path=path,.hp=trial ? 100+i : 0,
                         .ki=trial%2 ? 0 : 11+i,.power=trial ? 100000*trial+i : 0};
          ram[base] = 0xc0;
          ram[base+28] = path;
          write_point(base+3,(WorldPoint){hero->hp,hero->ki});
          write_point(base+7,(WorldPoint){hero->power&65535,hero->power>>16});
          if(trial&4) {
            fight.heroStatus[i].active = true;
            ram[base+25] = 128;
          }
          if(trial&8) {
            fight.powerCards[i].card = CARD_KING_KAI;
            ram[base] |= 32;
          }
          if(trial&16) {
            fight.round.allies[i].state = READY_TO_ACT;
            ram[base+24] = 128;
          }
        }
        ram[0xd66] = view ? 38 : 33;
        ram[0xd68] = 1;
        ram[0xd63] = view ? view-1 : 0;
        run(0x01b72b);
        run(view ? 0x01ad30 : 0x01abf2);
        TextPage page = {0};
        CHECK(battle_roster_tiles(&page,&fight,3*ram[0xd63],view != 0));
        compare_menu(&page);
      }
}

static void test_inventory_pages(void) {
  CardNames names;
  CHECK(encode_card_names(&names));
  TextPage page;
  SupportInventory bag = {0};
  CHECK(!draw_inventory_list(&page,&names,&bag,0));
  for(unsigned count = 1; count <= SUPPORT_CAPACITY; count++) {
    bag.count = count;
    for(unsigned slot = 0; slot < count; slot += INVENTORY_ROWS) {
      for(unsigned gap = 0; gap <= count; gap++) {
        source = count*10000+slot*100+gap;
        memset(ram,0,sizeof ram);
        for(unsigned i = 0; i < count; i++) {
          unsigned type = (i+count+gap)%SUPPORT_TYPES;
          bag.cards[i] = (SupportCard){type,i == gap ? 0 : CARD_FIELD};
          ram[0x100+2*i] = type;
          ram[0x101+2*i] = bag.cards[i].attributes;
        }
        ram[0x1b2] = count;
        ram[0xd66] = INVENTORY_WINDOW;
        ram[0xd63] = slot/INVENTORY_ROWS;
        run(0x01a4eb);
        page = (TextPage){0};
        CHECK(draw_inventory_list(&page,&names,&bag,slot));
        compare_menu(&page);
      }
    }
    CHECK(!draw_inventory_list(&page,&names,&bag,count));
  }
}

static void test_card_offers(void) {
  CardNames storage;
  const TextSpan *names = storage.names;
  CHECK(encode_card_names(&storage));
  for(unsigned type = 0; type < SUPPORT_TYPES; type++) {
    memset(ram, 0, sizeof ram);
    source = type;
    SupportInventory cards = {.count=1,.cards={{type,128}}};
    ram[0x100] = ram[0x2220] = type;
    ram[0x101] = ram[0x2221] = 128;
    ram[0x1b2] = ram[0x2261] = 1;
    CardOffer offer = {0};
    TextPage page = {0};
    run(0x03bb87);
    CHECK(draw_card_offer(&page, names, &cards, 0));
    compare_menu(&page);
    ram[0x47] = 128;
    ram[0x48] = 4;
    run(0x03bb87);
    CHECK(tick_card_offer(&offer, &cards, (1u<<PAD_A)|(1u<<PAD_DOWN), 0, &page, names));
    CHECK(offer.accepted == !ram[0x1669] && offer.sound == ram[0x1309]);
    CHECK(cards.count == ram[0x1b2] && cards.cards[0].type == ram[0x100]);
    CHECK(cards.cards[0].attributes == ram[0x101]);
  }
}

static void compare_offer(unsigned trial) {
  CardNames storage;
  const TextSpan *names = storage.names;
  CHECK(encode_card_names(&storage));
  SupportInventory cards = {.count=trial ? 24 : 17};
  for(unsigned i = 0; i < cards.count; i++) {
    unsigned id = trial ? (i == 3 ? 8 : i+16) : i;
    cards.cards[i] = (SupportCard){id,128+i};
    ram[0x100+2*i] = ram[0x2220+2*i] = id;
    ram[0x101+2*i] = ram[0x2221+2*i] = 128+i;
  }
  ram[0x1b2] = ram[0x2261] = cards.count;
  memset(ram+0x3000, 0, 2048);
  CardOffer offer = {0};
  TextPage page = {0};
  run(0x03ac41);
  run(0x03ac41);
  CHECK(draw_card_offer(&page, names, &cards, 0));
  compare_menu(&page);
  static const Button moves[] = {
    PAD_B, PAD_B, PAD_DOWN, PAD_DOWN, PAD_DOWN, PAD_A, PAD_RIGHT,
    PAD_DOWN, PAD_DOWN, PAD_DOWN, PAD_DOWN, PAD_DOWN, PAD_DOWN,
    PAD_UP, PAD_UP, PAD_UP, PAD_UP, PAD_UP, PAD_UP, PAD_UP, PAD_UP
  };
  for(unsigned i = 0; i < sizeof moves/sizeof moves[0]; i++) {
    Button button = moves[i];
    ram[0x47] = button == PAD_A ? 128 : 0;
    ram[0x48] = button == PAD_DOWN ? 4 : button == PAD_UP ? 8 : button == PAD_RIGHT ? 1 : 0;
    ram[0x4f] = i*8;
    memset(ram+0x1309, 0, 8);
    run(0x03ac41);
    CHECK(tick_card_offer(&offer, &cards, 1u<<button, i*8, &page, names));
    CHECK(!offer.accepted && ram[0x1669] && offer.sound == ram[0x1309]);
    CHECK(offer.slot == ram[0xc3f]);
    compare_menu(&page);
  }
  ram[0x47] = 128;
  ram[0x48] = 0;
  memset(ram+0x1309, 0, 8);
  run(0x03ac41);
  CHECK(tick_card_offer(&offer, &cards, 1u<<PAD_A, 0, &page, names));
  CHECK(offer.accepted && !ram[0x1669] && offer.sound == ram[0x1309]);
  CHECK(cards.count == ram[0x1b2]);
  for(unsigned j = 0; j < SUPPORT_CAPACITY; j++) {
    CHECK(cards.cards[j].type == ram[0x100+2*j]);
    CHECK(cards.cards[j].attributes == ram[0x101+2*j]);
  }
}

static void test_field_drawing(void) {
  for(unsigned window = 8; window <= 9; window++) {
    TextPage page = {0};
    memset(ram, 0, sizeof ram);
    ram[0xd66] = window;
    run(0x01b72b);
    CHECK(draw_window(&page, 2, window == 8 ? 18 : 21, 28, window == 8 ? 12 : 8, false));
    compare_menu(&page);
  }
  ActorPose poses[PLAYER_POSES];
  CHECK(load_player_poses(poses, 0));
  for(unsigned facing = 0; facing < 4; facing++) {
    for(unsigned tick = 0; tick < 16; tick++) {
      for(unsigned mode = 0; mode < 3; mode++) {
        memset(ram, 0, 8192);
        ram[0xd59] = facing;
        ram[0x44] = 8 >> facing;
        ram[0x4f] = tick;
        ram[0x1bc] = mode == 2 ? 0xa1 : mode == 1 ? 0x81 : 0;
        write_point(0x1a2, (WorldPoint){2160,2688});
        write_point(0x33, (WorldPoint){2032,2560});
        run(mode ? 0x01816f : 0x018000);
        PlayerGait gait = mode == 2 ? POSE_HOVER : mode == 1 ? POSE_FLY : POSE_WALK;
        unsigned pose = field_pose(gait,facing,tick/8);
        CHECK(ram[0x1e3] == pose);
        castCheck.expected = (ActorFrame){0};
        draw_pose(&castCheck.expected, &poses[pose], 128, mode ? 92+tick/8 : 116,
                  0, false, 240, facing == FACE_RIGHT);
        castCheck.pending = true;
        check_actors(&castCheck, ram);
        CHECK(!castCheck.failed);
        if(mode) {
          run(0x018136);
          if(tick&1) {
            FlightAura aura = flight_aura(facing,mode == 2);
            draw_pose_flipped(&castCheck.expected,&poses[aura.pose],128,92+tick/8,
                              0,false,240,aura.mirrorX,aura.mirrorY);
          }
          castCheck.pending = true;
          check_actors(&castCheck,ram);
          CHECK(!castCheck.failed);
        }
      }
    }
  }
}

static void compare_chase_return(unsigned hits, unsigned trial) {
  Chase race = {.frame=CHASE_FRAMES,.hits=hits};
  Hero party[ALLY_SLOTS] = {0};
  DialogueState view = {.heroes=party,.travelMode=16};
  uint8_t flags[32] = {0};
  memset(ram, 0, sizeof ram);
  ram[0x7f] = hits;
  ram[0x1bc] = view.travelMode;
  ram[0x172] = flags[2] = 64;
  ram[0x183] = flags[19] = 16;
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    unsigned base = 0xb00+32*i;
    bool living = (i+trial)%5 != 0;
    unsigned hp = living ? 1+(trial*31+97*i)%1200 : 0;
    if(i == 0 && trial == 1) hp = 320;
    party[i] = (Hero){.active=true,.hp=hp,.level=12,.path=12,.ki=12};
    ram[base] = living ? 192 : 128;
    ram[base+2] = ram[base+28] = 12;
    write_point(base+3, (WorldPoint){hp,12});
  }
  run(0x03ced8);
  CHECK(finish_chase(&race, &view, flags, NULL, NULL));
  CHECK(same_point(0x1a6, view.camera) && same_point(0x1aa, view.arrival));
  CHECK(ram[0x1bc] == view.travelMode && ram[0x24] == 128 && ram[0x1306] == 132);
  CHECK(!memcmp(flags, ram+0x170, sizeof flags));
  for(unsigned i = 0; i < ALLY_SLOTS; i++)
    CHECK(same_point(0xb03+32*i, (WorldPoint){party[i].hp,party[i].ki}));
}

static void compare_chase(unsigned trial) {
  Chase race;
  RandomStreams rng = {.first=trial == 6 ? 0 : trial*3333};
  begin_chase(&race);
  memset(ram, 0, sizeof ram);
  ram[0x2f] = rng.first;
  ram[0x30] = rng.first>>8;
  ram[0x81] = 255;
  ram[0x77] = ram[0x7a] = 64;
  ram[0x75] = ram[0x78] = 32;
  ram[0x76] = ram[0x79] = 1;
  unsigned timer = 0;
  for(unsigned frame = 1; frame <= CHASE_FRAMES; frame++) {
    source = frame;
    unsigned buttons = trial ? ((frame/(trial*5)) ^ (frame/73)) & 15 : 0;
    if(trial == 6) buttons = 1 | (((frame+110)/180)%2 ? 4 : 8);
    unsigned held = 0;
    for(unsigned i = 0; i < 4; i++) if(buttons & (1u<<i)) held |= 1u<<(PAD_RIGHT-i);
    chasePad = buttons;
    ram[0x55] = ram[0x56] = 0;
    memset(ram+0x1309, 0, 8);
    timer++;
    ram[0x73] = timer;
    ram[0x74] = timer>>8;
    run(0x00c120);
    timer = ram[0x73]+256u*ram[0x74];
    castCheck.expected = (ActorFrame){0};
    CHECK(tick_chase(&race, &dodoria_chase, &rng, held, &castCheck.expected));
    CHECK(race.player.x == ram[0x75]+256u*ram[0x76] && race.player.y == ram[0x77]);
    CHECK(race.opponent.x == ram[0x78]+256u*ram[0x79] && race.opponent.y == ram[0x7a]);
    CHECK(race.shotX == ram[0x7b] && race.shotY == ram[0x7c]);
    CHECK(race.pattern == ram[0x7d] && race.age == ram[0x7e] && race.hits == ram[0x7f]);
    CHECK(race.brightness == ram[0x29]);
    CHECK(race.nearScroll == ram[0x3b]+256u*ram[0x3c]);
    CHECK(race.farScroll == ram[0x3f]+256u*ram[0x40]);
    CHECK(rng.first == ram[0x2f]+256u*ram[0x30]);
    CHECK((race.sounds[0] ? race.sounds[0] : race.sounds[1]) == ram[0x1309]);
    for(unsigned row = 0; row < 32; row++)
      for(unsigned col = 0; col < 32; col++) {
        unsigned offset = 0x3000 + 64*row + 2*col;
        CHECK(race.panel.tiles[row][col] == ram[offset]+256u*ram[offset+1]);
      }
    castCheck.pending = true;
    check_actors(&castCheck, ram);
    CHECK(!castCheck.failed);
  }
  CHECK(!tick_chase(&race, &dodoria_chase, &rng, 0, NULL));
  static const unsigned expectedHits[] = {23,11,13,9,13,14,0};
  CHECK(race.hits == expectedHits[trial]);
  compare_chase_return(race.hits, trial);
}

static void test_story_commands(void) {
  /* Find instruction boundaries independently in the reference image. */
  static const uint8_t lengths[] = {
    0,1,0,6,3,3,2,2,0,0,0,4,2,2,7,0,2,5,3,4,
    0,0,1,2,0,0,3,2,3,4,4,3,1,2,1,1,3,3,1,2,
    2,2,2,2,7,1,2,3,3,1
  };
  uint16_t offsets[REV1_COMMANDS];
  unsigned pos = 0xd1af;
  for(unsigned i = 0; i < REV1_COMMANDS; i++) {
    CHECK(pos < 0xdfae);
    unsigned op = rom[0x28000+pos];
    CHECK(op < sizeof lengths && lengths[op]);
    offsets[i] = pos;
    pos += lengths[op];
  }
  CHECK(pos == 0xdfae);
  for(unsigned trial = 0; trial < 7; trial++) compare_chase(trial);
  for(unsigned hits = 0; hits < 32; hits++)
    for(unsigned sample = 0; sample < 128; sample++) compare_chase_return(hits, sample);
  test_story_motion(&rev1_story);
  for(source = 0; source < REV1_PATHS; source++) {
    memset(ram, 0, 8192);
    ram[0x1d9] = 39;
    ram[0x1da] = 1;
    ram[0x164c] = source;
    compare_story_walk(&rev1_story.paths[source], true);
  }
  CHECK(load_actor_assets(&castCheck.assets));
  test_story_scenery();
  StoryProgram program = story_program(&rev1_story);
  StoryCursor cursor;
  for(source = 0; source < REV1_EVENTS; source++) {
    memset(ram, 0, 8192);
    ram[0x1d8] = source;
    run(0x03ac41);
    CHECK(begin_story(&cursor, &program, source));
    CHECK(ram[0xa7] == 6 && story_offset() == offsets[cursor.next]);
  }
  unsigned branches = 0, dialogs = 0, battles = 0, unknown = 0, scenes = 0, handlers = 0;
  bool seen[256] = {0};
  for(unsigned i = 0; i < REV1_COMMANDS; i++) {
    source = offsets[i];
    StoryCommand command = rev1_story.commands[i];
    switch(command.op) {
      case STORY_RECORD_MAP: case STORY_CHECK_MEMBER: case STORY_CHECK_PROGRESS:
      case STORY_COUNT_WIN: case STORY_TRADE_PAIR: case STORY_REMOVE_DRAGON_BALLS:
      case STORY_CHECK_CARD:
        for(unsigned sample = 0; sample < 512; sample++) compare_condition(program, i, sample);
        break;
      default: break;
    }
    if(command.op == STORY_UNKNOWN) unknown++;
    if(command.op == STORY_SCENE) {
      scenes++;
      CHECK(command.value < 256);
      if(!seen[command.value]) handlers++;
      seen[command.value] = true;
    }
    for(unsigned trial = 0; trial < 2; trial++) {
      memset(ram, 0, 8192);
      run(0x03ac41);
      unsigned offset = source - story_offset();
      ram[0x1dc] = offset;
      ram[0x1dd] = offset>>8;
      run(0x03ac0b);
      CHECK(story_offset() == source+1 && ram[0x1d9] == rom[0x28000+source]);
      uint8_t flags[32];
      memset(flags, trial ? 255 : 0, sizeof flags);
      if(command.op == STORY_GRAVITY_REMAINING) flags[16] = trial*5;
      if(command.op == STORY_DISMISS_WALKERS) flags[0] = 0;
      memcpy(ram+0x170, flags, sizeof flags);
      cursor = (StoryCursor){.next=i};
      if(command.op == STORY_END_SIDE_EVENT) {
        cursor.parentEvent = 6+trial;
        cursor.parentNext = program.entries[cursor.parentEvent];
        cursor.escape = ESCAPE_BLOCKED;
        cursor.suppressOpening = true;
      }
      if(command.op == STORY_DISMISS_WALKERS)
        cursor.levelGain = ram[0x164d] = 3+trial;
      StoryCommand cue;
      if(command.op == STORY_UNKNOWN) {
        CHECK(!step_story(&cursor, &program, flags, &cue) && cursor.next == i);
        continue;
      }
      if(command.op == STORY_RETURN) {
        cursor.returns[command.value] = 0;
        cursor.hasReturn[command.value] = true;
      }
      if(command.op == STORY_WALK_WITH_SCROLL && trial) {
        cursor.cameraLocked = true;
        ram[0x1db] = 128;
      }
      CHECK(step_story(&cursor, &program, flags, &cue));
      switch(cue.op) {
        case STORY_PLAYER_ART: case STORY_FIELD_ART: case STORY_PLAYER_KIND: case STORY_OVERRIDE_PLAYER: {
          FieldAppearance look = {0};
          run(0x03ac41);
          CHECK(apply_appearance(&look, cue));
          CHECK(look.playerArt == ram[0x1d2] && look.fieldArt == ram[0x1d3]);
          CHECK(look.playerKind == ram[0x1e2] && look.overridePlayer == !!(ram[0x1d4]&128));
          CHECK(look.replacement == (ram[0x1d4]&7));
          break;
        }
        case STORY_TIMED_TRAINING:
          for(unsigned win = 0; win < 3; win++) {
            ram[0x1db] = win;
            ram[0x1e2] = trial;
            run(0x03cbff);
            TimedTraining result;
            DialogueState state = {.trainingWins=win};
            CHECK(prepare_timed_training(&result, &cursor, &state, trial, cue));
            CHECK(ram[0x164b] == cursor.variant && ram[0xea3] == cursor.group);
            CHECK(ram[0x1640]+256*ram[0x1641] == cursor.inserts[0]);
            CHECK(ram[0x7b7] == result.roundLimit && ram[0x1306] == result.music);
            CHECK(!memcmp(cursor.number, ram+0x1610, 3));
            CHECK(!memcmp(result.maximum, ram+0x1620, 3));
          }
          run(0x03ac41);
          run(0x03ac41);
          break;
        case STORY_NOOP:
          run(0x03ac41);
          CHECK(!ram[0x1da]);
          break;
        case STORY_ADD_GUEST: {
          StoryCast cast = {0};
          FieldParty party = {0};
          uint8_t count = ram[0x1bb] = 2;
          ram[0xd59] = trial;
          run(0x03ac41);
          run(0x03ac41);
          CHECK(apply_story_party(&party, (BattleRules){0}, cue, &count));
          CHECK(place_story_guest(&cast, trial));
          CHECK(count == ram[0x1bb] && ram[0xb01] == party.heroes[0].type);
          CHECK((ram[0x1671]&63) == cast.actors[0].kind);
          CHECK(same_point(0x1673, cast.actors[0].motion.position));
          compare_cast(&cast, (WorldPoint){0}, trial*16, false);
          break;
        }
        case STORY_KI_EXERCISE: {
          FieldParty party = {0};
          unsigned slot = trial ? 7 : 0;
          ram[0x7b9] = 32*slot;
          ram[0xb00+32*slot] = 192;
          ram[0xb03+32*slot] = 19;
          ram[0xb1c+32*slot] = 3;
          party.heroes[slot] = (Hero){.active=true,.hp=19,.path=3};
          run(0x03ac41);
          run(0x03ac41);
          CHECK(begin_ki_training(&party, slot));
          CHECK(ram[0x24] == cue.value && ram[0x25] == 3 && ram[0x716] == 0xa1);
          CHECK(ram[0x1306] == cue.detail && ram[0xb1c] == party.heroes[0].path);
          break;
        }
        case STORY_ENTER_BUILDING: case STORY_EXIT_BUILDING: {
          DialogueState view = {.indoors=trial,.contactKind=7};
          ram[0x1a1] = trial*128;
          ram[0xd87] = 7;
          ram[0x1648] = 128;
          run(0x03ac41);
          run(0x03ac41);
          CHECK(apply_story_view(&view, cue));
          CHECK(ram[0x24] == cursor.ended && ram[0x25] == 3 && ram[0x716] == cue.detail);
          CHECK(view.indoors == !!ram[0x1a1] && ram[0x1bd] == view.building);
          CHECK(view.contactKind == ram[0xd87]);
          CHECK(cursor.ended == !(ram[0x1648]&128));
          break;
        }
        case STORY_ABOVE_PLAYER: {
          WorldPoint player = {500,trial ? 10 : 720};
          StoryCast cast = {0};
          write_point(0x1a2, player);
          run(0x03ac41);
          run(0x03ac41);
          CHECK(place_above_player(&cast, cue, player));
          CHECK(ram[0x1672] == cast.actors[0].kind);
          CHECK(same_point(0x1673, cast.actors[0].motion.position));
          compare_cast(&cast, (WorldPoint){player.x-128,player.y-120}, trial*16, false);
          break;
        }
        case STORY_FREEZE_CAST: case STORY_CLEAR_FROZEN_CAST: case STORY_RESUME_WALKERS: {
          FieldObjects field = {0};
          StoryCast cast = {.backgroundShade=12};
          colorSource = fixedColor = 255;
          colorMode = 0;
          ram[0x1671] = 128+54;
          cast.actors[0] = (SceneActor){.present=true,.kind=54};
          for(unsigned j = 0; j < WALKER_SLOTS; j++) {
            uint8_t kind = j%3 == 0 ? 32 : j%3 == 1 ? 54 : 7;
            field.walkers[j] = (WorldObject){.occupied=true,.kind=kind};
            field.fixedWalkers[j] = trial;
            field.walkerFrames[j] = j%4;
            ram[0x1180+7*j] = 128+kind;
            ram[0x1186+7*j] = 128*trial+j%4;
          }
          run(0x03ac41);
          run(0x03ac41);
          CHECK(apply_story_actor(&field, cue, NULL) && apply_cast_command(&cast, cue));
          for(unsigned j = 0; j < WALKER_SLOTS; j++) {
            CHECK(!!ram[0x1180+7*j] == field.walkers[j].occupied);
            CHECK(ram[0x1186+7*j] == field.walkerFrames[j]+128*field.fixedWalkers[j]);
          }
          CHECK(!!ram[0x1671] == cast.actors[0].present);
          if(cue.op != STORY_CLEAR_FROZEN_CAST)
            CHECK(colorSource == 0 && fixedColor == 0xe0+cast.backgroundShade);
          if(cue.op == STORY_FREEZE_CAST) {
            CHECK(colorMode == 0x82 && cast.actors[0].fixed);
            CHECK(ram[0x1677] == 128+cast.actors[0].pose);
            CHECK(same_point(0x1673, cast.actors[0].motion.position));
            compare_cast(&cast, (WorldPoint){800,1860}, trial*16, false);
          }
          break;
        }
        case STORY_SHOW_ENEMIES: {
          DialogueState view = {0};
          ram[0x800] = trial*128;
          ram[0xd74] = 1;
          run(0x03ac41);
          run(0x03ac41);
          CHECK(apply_story_view(&view, cue));
          CHECK(view.enemiesVisible == !!(ram[0xea1]&128) && !ram[0xd74]);
          unsigned entry = 0x800+8*trial;
          CHECK(ram[entry] == 128 && ram[entry+2] == 0x68 && ram[entry+4] == 0x40);
          CHECK(ram[entry+5] == 0x7e && cue.value == ram[entry+6]+256*ram[entry+7]);
          break;
        }
        case STORY_SIDE_BATTLE: {
          DialogueState view = {.travelMode=16};
          ram[0x1bc] = view.travelMode;
          ram[0x1e7] = trial;
          ram[0xc41] = 64;
          run(0x03ac41);
          run(0x03ac41);
          CHECK(prepare_side_battle(&cursor, trial));
          CHECK(cursor.escape == ESCAPE_GUARANTEED && ram[0xc41] == 32);
          CHECK(cursor.variant == ram[0x164b] && ram[0x1306] == cue.detail);
          CHECK(ram[0x24] == cue.value && ram[0x25] == 3 && ram[0x716] == 0xa1);
          CHECK(!step_story(&cursor, &program, flags, &cue));
          run(0x03ac41);
          CHECK(resolve_story_battle(&cursor, trial));
          CHECK(apply_story_view(&view, cue) && view.travelMode == ram[0x1bc]);
          CHECK(!ram[0x1669] && !cursor.awaitingBattle);
          break;
        }
        case STORY_CHECK_SURVIVORS: case STORY_REFRESH_ROOM_CAST: case STORY_REFRESH_FIELD_CAST: {
          bool indoors = cue.op == STORY_REFRESH_ROOM_CAST;
          unsigned cases = indoors ? BUILDING_COUNT : MAP_COUNT;
          for(unsigned sample = 0; sample < cases; sample++) {
            FieldObjects field = {.map=indoors ? 0 : sample,.ignoreObstacles=true};
            field.objects[0] = (WorldObject){.occupied=true,.kind=30};
            field.walkers[0] = (WorldObject){.occupied=true,.kind=5};
            ram[0x1180] = 133;
            memset(ram+0x1181, 0, WALKER_SLOTS*7-1);
            ram[0x1a0] = field.map;
            ram[0x1a1] = indoors ? 128 : 0;
            ram[0x1bd] = sample;
            ram[0x1d2] = trial+1;
            ram[0x1d3] = sample%FIELD_ART_SETS;
            memset(flags, trial ? 255 : 0, sizeof flags);
            memcpy(ram+0x170, flags, sizeof flags);
            bool refresh = true;
            if(cue.op == STORY_CHECK_SURVIVORS) {
              EnemyParty enemies = {0};
              enemies.slots[1].hp = (sample&1) ? 256 : 0;
              enemies.slots[2].hp = (sample&2) ? 1 : 0;
              ram[0xe24] = enemies.slots[1].hp>>8;
              ram[0xe43] = enemies.slots[2].hp;
              refresh = check_story_survivors(&enemies, flags);
            }
            if(sample+1 == cases) {
              run(0x03ac41);
              run(0x03ac41);
            } else {
              run(indoors ? 0x03bf58 : cue.op == STORY_CHECK_SURVIVORS ? 0x03ce25 : 0x03d116);
            }
            CHECK(!memcmp(flags, ram+0x170, sizeof flags));
            if(refresh) CHECK(refresh_walkers(&field, indoors ? (int)sample : -1, flags));
            CHECK(field.objects[0].occupied && field.objects[0].kind == 30 && field.ignoreObstacles);
            for(unsigned j = 0; j < WALKER_SLOTS; j++) {
              unsigned slot = 0x1180+7*j;
              WorldObject actor = field.walkers[j];
              CHECK(actor.occupied == !!(ram[slot]&128));
              if(!actor.occupied) continue;
              CHECK(actor.kind == (ram[slot]&63) && actor.id == ram[slot+1]);
              CHECK(same_point(slot+2, actor.position) && field.walkerFrames[j] == ram[slot+6]);
            }
            if(cue.op == STORY_REFRESH_FIELD_CAST) {
              FieldAppearance look = {.playerArt=trial+1,.fieldArt=sample%FIELD_ART_SETS};
              Palette palettes[ACTOR_SLOTS];
              CHECK(load_field_palettes(palettes, look));
              for(unsigned j = 0; j < ACTOR_SLOTS; j++)
                for(unsigned k = 0; k < PALETTE_COLORS; k++) {
                  unsigned p = 0x300+32*j+2*k;
                  CHECK(palettes[j].colors[k] == ram[p]+256*ram[p+1]);
                }
            }
          }
          break;
        }
        case STORY_FLY_IN: case STORY_DESCEND_GROUP: case STORY_SHAKE_AND_SCATTER: {
          StoryCast cast = {0};
          GroupScene scene;
          WorldPoint camera = {800,824};
          SupportInventory cards = {.count=4,.cards={{5,128},{19,131},{7,133},{19,135}}};
          if(!trial) cards.cards[1].type = cards.cards[3].type = 6;
          ram[0x1b2] = cards.count;
          for(unsigned j = 0; j < cards.count; j++) {
            ram[0x100+2*j] = cards.cards[j].type;
            ram[0x101+2*j] = cards.cards[j].attributes;
          }
          if(cue.op == STORY_FLY_IN) {
            colorSource = 1;
            CHECK(begin_fly_in(&scene, &cast, &cards, cue));
          } else if(cue.op == STORY_DESCEND_GROUP) {
            begin_group_descent(&scene, &cast);
            camera = (WorldPoint){1792,668};
          } else {
            camera = (WorldPoint){512+trial,1024};
            begin_scatter(&scene, camera);
            CHECK(apply_cast_command(&cast, (StoryCommand){.op=STORY_STAGE_PAIR}));
            for(unsigned j = 0; j < 2; j++) {
              ram[0x1671+7*j] = 128+cast.actors[j].kind;
              write_point(0x1673+7*j, cast.actors[j].motion.position);
            }
          }
          write_point(0x33, camera);
          ram[0x1648] = 128;
          run(0x03ac41);
          run(0x03ac41);
          CHECK(cue.op != STORY_FLY_IN || !colorSource);
          CHECK(cards.count == ram[0x1b2]);
          for(unsigned j = 0; j < SUPPORT_CAPACITY; j++) {
            CHECK(cards.cards[j].type == ram[0x100+2*j]);
            CHECK(cards.cards[j].attributes == ram[0x101+2*j]);
          }
          unsigned ticks = 0;
          while(scene.active) {
            CHECK(ticks < 128);
            unsigned frame = ticks++ + trial*199;
            ram[0x4f] = frame;
            memset(ram+0x1309, 0, 8);
            if(scene.waiting && ticks >= 97+trial*4) ram[0x24] |= 128;
            run(0x03ac41);
            if(cue.op == STORY_FLY_IN) tick_fly_in(&scene, &cast, frame);
            else if(cue.op == STORY_DESCEND_GROUP) {
              tick_group_descent(&scene, &cast, &cursor, ticks >= 97+trial*4);
              if(scene.waiting) {
                CHECK((ram[0x24]&127) == cue.value && ram[0x1228] == cue.value);
                CHECK(ram[0x716] == cue.detail);
              }
            } else tick_scatter(&scene, &cast, &camera, frame);
            CHECK(scene.active == !!ram[0x1669] && scene.sound == ram[0x1309]);
            CHECK(cursor.ended == !(ram[0x1648]&128));
            CHECK(same_point(0x33, camera));
            for(unsigned j = 0; j < SCENE_ACTORS; j++) {
              SceneActor actor = cast.actors[j];
              CHECK(actor.present == !!ram[0x1671+7*j]);
              if(!actor.present) continue;
              CHECK(actor.kind == (ram[0x1671+7*j]&63));
              CHECK(same_point(0x1673+7*j, actor.motion.position));
            }
            compare_cast(&cast, camera, frame, false);
          }
          CHECK(ticks == (cue.op == STORY_FLY_IN ? 117 :
                           cue.op == STORY_SHAKE_AND_SCATTER ? 83 : 97+trial*4));
          break;
        }
        case STORY_OFFER_CARD:
          compare_offer(trial);
          break;
        case STORY_DIALOGUE_FRAME: {
          TextPage page = {0};
          memset(ram+0x3000, 0x5a, 2048);
          memset(page.tiles, 0x5a, sizeof page.tiles);
          ram[0x7b4] = trial;
          ram[0xd66] = 7;
          run(0x03ac41);
          run(0x03ac41);
          draw_story_frame(&page, trial);
          compare_menu(&page);
          CHECK(!ram[0x7b4] && ram[0xd66] == 7);
          break;
        }
        case STORY_DIAGONAL_PASS: {
          StoryCast cast = {0};
          StoryWalk player = {0};
          DiagonalPass scene = {0};
          WorldPoint camera = trial ? (WorldPoint){348,832} : (WorldPoint){216,704};
          cast.scenery[1].position = (WorldPoint){65530,65534};
          write_point(0x16b9, cast.scenery[1].position);
          run(0x03ac41);
          for(unsigned tick = 0; !scene.done; tick++) {
            CHECK(tick < 137);
            memset(ram+0x1309, 0, 8);
            run(0x03ac41);
            tick_diagonal_pass(&scene, &cast, &player);
            CHECK(scene.done == !ram[0x1669] && scene.sound == ram[0x1309]);
            CHECK(ram[0x16b1] == (cast.scenery[0].occupied ? 0xc0+cast.scenery[0].kind : 0));
            CHECK(same_point(0x16b3, cast.scenery[0].position));
            CHECK(same_point(0x16b9, cast.scenery[1].position));
            CHECK(player.motion.facing == ram[0xd59] && player.pose == ram[0x1e3]);
            write_point(0x33, camera);
            ram[0x55] = ram[0x56] = ram[0x715] = 0;
            memset(ram+0x300, 0, 0x320);
            castCheck.expected = (ActorFrame){0};
            CHECK(draw_story_cast(&castCheck.expected, &castCheck.assets, &cast, camera, tick, false));
            run(0x03b625);
            castCheck.pending = true;
            check_actors(&castCheck, ram);
            CHECK(!castCheck.failed);
          }
          break;
        }
        case STORY_HEALING_SCENE: {
          HealingScene scene = {0};
          WorldPoint player = {530,695};
          WorldObject platform = {.position={82,trial ? 511 : 48}};
          Hero heroes[ALLY_SLOTS] = {0};
          for(unsigned j = 0; j < ALLY_SLOTS; j++) {
            unsigned p = 0xb00+32*j;
            heroes[j] = (Hero){.active=j%3!=0,.hp=j%3==1,.maxHp=450+j,.maxKi=280+j};
            ram[p] = j%3 == 0 ? 0 : j%3 == 1 ? 192 : 128;
            ram[p+3] = heroes[j].hp;
            write_point(p+10, (WorldPoint){heroes[j].maxHp,heroes[j].maxKi});
          }
          write_point(0x1a2, player);
          write_point(0x1002, platform.position);
          ram[0x29] = 15;
          run(0x03ac41);
          unsigned wait = 0;
          while(scene.phase != HEALING_DONE) {
            CHECK(++wait < 300);
            if(!trial) run(0x0083cc);
            else if(wait%7 == 0) ram[0x716] = 0;
            bool fading = ram[0x716] != 0;
            memset(ram+0x1309, 0, 8);
            run(0x03ac41);
            if(trial) tick_healing_scene(&scene, &player, &platform, heroes, fading);
            else {
              advance_machine(&scene,&player,&platform,heroes);
              CHECK(machine_brightness(&scene) == ram[0x29]);
            }
            CHECK((scene.phase == HEALING_DONE) == !ram[0x1669]);
            CHECK(scene.sound == ram[0x1309]);
            if(!fading) CHECK(scene.transition == ram[0x716]);
            CHECK(same_point(0x1a2, player) && same_point(0x1002, platform.position));
            for(unsigned j = 0; j < ALLY_SLOTS; j++)
              CHECK(same_point(0xb03+32*j, (WorldPoint){heroes[j].hp,heroes[j].ki}));
          }
          break;
        }
        case STORY_WALK_TO_POINT: {
          static TerrainAssets terrain;
          CHECK(load_field_map(&terrain, 9));
          memcpy(ram+0x702, terrain.key, 8);
          WorldPoint start = trial ? (WorldPoint){2481,2862} : (WorldPoint){931,2420};
          StoryPath path = approach_path(start, cue.position);
          StoryWalk walk = {.motion={.position=start,.facing=FACE_UP}};
          FollowCamera camera = {.position={start.x-128,start.y-120}};
          uint8_t mode = ram[0x1bc] = 128;
          ram[0xd59] = walk.motion.facing;
          write_point(0x1a2, start);
          write_point(0x33, camera.position);
          run(0x03ac41);
          for(unsigned tick = 0; !walk.motion.done; tick++) {
            CHECK(tick < 500);
            memset(ram+0x800, 0, 512);
            ram[0x4f] = tick;
            cameraUpdate = KEEP_TILES;
            run(0x03ac41);
            CHECK(tick_approach(&walk, &path, &camera, &terrain.map, tick, &mode));
            CHECK(same_point(0x1a2, walk.motion.position) && walk.motion.facing == ram[0xd59]);
            CHECK(walk.update == cameraUpdate);
            CHECK(walk.pose == ram[0x1e3] && same_point(0x33, camera.position));
            CHECK(walk.motion.done == !ram[0x1669] && mode == ram[0x1bc]);
          }
          break;
        }
        case STORY_ENEMY_ART: {
          static BattleAssets assets;
          EnemyArt art;
          EnemySprite sprite;
          CHECK(load_battle_assets(&assets));
          CHECK(load_story_enemy(&art, &sprite, &assets, cue));
          memset(ram+0x10000, 255, ENEMY_SLOTS);
          memset(ram+0x5000, 0xff, 256);
          run(0x03ac41);
          run(0x03ac41);
          CHECK(ram[0xe01] == cue.value && sprite.count > 0);
          CHECK(!ram[0x5000] && ram[0x5001+4*sprite.count] == 128);
          for(unsigned j = 0; j < sprite.count; j++) {
            const uint8_t *piece = ram+0x5001+4*j;
            CHECK(piece[0] == (uint8_t)sprite.pieces[j].y && piece[1] == sprite.pieces[j].tile);
            CHECK(piece[2] == 0x30 && piece[3] == (uint8_t)sprite.pieces[j].x);
          }
          for(unsigned j = 0; j < 16; j++)
            CHECK(art.colors[j] == ram[0x320+2*j]+256u*ram[0x321+2*j]);
          for(unsigned j = 0; j < art.count; j++) {
            uint8_t pixels[8][8];
            decode_tile_4bpp(ram+0x10000+32*j, pixels);
            CHECK(!memcmp(pixels, art.pixels[j], sizeof pixels));
          }
          break;
        }
        case STORY_REJOIN_OPENING: {
          DialogueState view = {0};
          ram[0x164b] = 9;
          ram[0xd67] = ram[0xd7d] = ram[0xd7e] = 255;
          run(0x03ac41);
          run(0x03ac41);
          CHECK(apply_story_view(&view, cue));
          CHECK(cursor.event == ram[0x1d8] && cursor.variant == ram[0x164b]);
          CHECK(same_point(0x1aa, view.arrival) && same_point(0x1a6, view.camera));
          CHECK(cue.detail == ram[0xd59] && ram[0x25] == 2);
          CHECK(!ram[0xd67] && !ram[0xd7d] && !ram[0xd7e]);
          break;
        }
        case STORY_SEPARATE_PAIR: {
          StoryCast cast = {.sharedPalette=3};
          ScreenSeparation sequence = {0};
          Actor pair[2];
          ram[0xd85] = 3;
          if(trial) {
            const uint8_t record[] = {0xa1,9,200,32};
            memcpy(ram+0xd00, record, 4);
            cast.visible[0] = true;
            CHECK(decode_actor(&cast.screen[0], &castCheck.assets, record, 0));
          }
          CHECK(load_opening_pair(pair, &castCheck.assets));
          run(0x03ac41);
          while(!sequence.done) {
            unsigned frame = sequence.frame;
            CHECK(frame < 94);
            run(0x03ac41);
            if(frame < 2) compare_screen_tiles(cue, frame);
            tick_screen_separation(&sequence, &cast, pair);
            CHECK(sequence.done == !ram[0x1669]);
            for(unsigned j = 1; j <= 2 && j <= sequence.frame; j++) {
              CHECK(cast.visible[j] == !!(ram[0xd00+4*j]&128));
              CHECK(cast.screen[j].x == ram[0xd03+4*j] && cast.screen[j].y == ram[0xd02+4*j]);
            }
            compare_cast(&cast, (WorldPoint){0}, frame, trial);
          }
          CHECK(sequence.frame == 94 && ram[0x27] == 2);
          break;
        }
        case STORY_REPLACE_SCREEN_LEADER: {
          StoryCast cast = {0};
          run(0x03ac41);
          run(0x03ac41);
          compare_screen_tiles(cue, 0);
          CHECK(replace_screen_leader(&cast, &castCheck.assets, cue));
          CHECK(ram[0x1669] == 0x51);
          compare_cast(&cast, (WorldPoint){0}, 0, trial);
          break;
        }
        case STORY_END_SIDE_EVENT: {
          ram[0x7be] = 6+trial;
          unsigned saved = offsets[program.entries[6+trial]] - (source-offset);
          ram[0x7c0] = saved;
          ram[0x7c1] = saved>>8;
          ram[0xc41] = 64;
          ram[0xea2] = 32;
          run(0x03ac41);
          run(0x03ac41);
          CHECK(cursor.ended && !(ram[0x1648]&128) && !ram[0x1d9]);
          CHECK(cursor.event == ram[0x1d8] && story_offset() == offsets[cursor.next]);
          CHECK(cursor.escape == ESCAPE_NORMAL && !cursor.suppressOpening);
          CHECK(!ram[0xc41] && !ram[0xea2] && ram[0x25] == 1);
          continue;
        }
        case STORY_ASCEND_TO_ROOM: {
          DialogueState view = {.travelMode=0x47};
          PlayerMotion player = {.position={250,trial ? 512 : 672}};
          RoomAscent ascent;
          write_point(0x1a2, player.position);
          ram[0x1bc] = view.travelMode;
          run(0x03ac41);
          run(0x03ac41);
          CHECK(begin_room_ascent(&ascent, &view, &player, cue));
          CHECK(view.travelMode == ram[0x1bc] && ascent.pose == ram[0x1e3]);
          CHECK(player.facing == ram[0xd59]);
          for(unsigned tick = 0; ascent.ascending; tick++) {
            CHECK(tick < 256 && same_point(0xd5a, ascent.sprite));
            run(0x03ac41);
            CHECK(tick_room_ascent(&ascent, &view) == (ram[0x716] == cue.detail));
            CHECK(same_point(0xd5a, ascent.sprite) && same_point(0x1a2, player.position));
            CHECK(view.building == ram[0x1bd] && view.indoors == !!ram[0x1a1]);
          }
          run(0x03ac41);
          CHECK(ram[0x1669] && ram[0x25] == 3 && !ram[0x24]);
          ram[0x716] = 0;
          run(0x03ac41);
          CHECK(!ram[0x1669]);
          break;
        }
        case STORY_LOCKED_ARRIVAL: {
          DialogueState view = {0};
          FieldAppearance look = {0};
          run(0x03ac41);
          run(0x03ac41);
          ram[0x24] = trial*127;
          run(0x03ac41);
          CHECK(ram[0x716] == cue.detail && ram[0x1669] && !ram[0x1a0]);
          ram[0x24] |= 128;
          run(0x03ac41);
          CHECK(lock_story_arrival(&view, &cursor, &look, cue));
          CHECK(!ram[0x1669] && view.map == ram[0x1a0] && look.fieldArt == ram[0x1d3]);
          CHECK(cursor.cameraLocked == !!(ram[0x1db]&128));
          CHECK(same_point(0x1aa, view.arrival) && same_point(0x1a6, view.camera));
          break;
        }
        case STORY_RETURN_TO_MAP: {
          run(0x03ac41);
          ram[0x1a1] = trial*128;
          run(0x03ac41);
          CHECK(ram[0x716] == cue.detail && ram[0x24] == trial*5);
          run(0x03ac41);
          CHECK(ram[0x1669]);
          ram[0x716] = 0;
          for(unsigned sample = 0; sample < 48*4; sample++) {
            DialogueState view = {.map=sample%48};
            FieldReturn origin = {.previousMap=5,.savedMap=sample/48%2 ? 19 : 6,
              .position={320,780},.camera={192,660},.resetCamera=sample >= 96};
            ram[0x1a0] = view.map;
            ram[0x1e5] = origin.previousMap;
            ram[0x1f0] = origin.savedMap;
            ram[0x1e7] = origin.resetCamera*2;
            write_point(0x1c0, origin.position);
            write_point(0x1c8, origin.camera);
            ram[0x1669] = 129;
            run(sample+1 == 48*4 ? 0x03ac41 : 0x03ca2d);
            CHECK(restore_field_map(&view, &origin));
            CHECK(!ram[0x1669] && view.map == ram[0x1a0]);
            CHECK(same_point(0x1aa, view.arrival) && same_point(0x1a6, view.camera));
          }
          break;
        }
        case STORY_ROOM_FORK: {
          WorldPoint player = {trial ? 384 : 383,511};
          DialogueState view = {.building=36};
          write_point(0x1a2, player);
          ram[0x1bd] = view.building;
          ram[0x1648] = 128;
          run(0x03ac41);
          run(0x03ac41);
          CHECK(choose_story_room(&view, &cursor, &player, flags, cue));
          CHECK(view.contactKind == ram[0xd87] && view.building == ram[0x1bd]);
          CHECK(same_point(0x1a2, player) && !memcmp(flags, ram+0x170, sizeof flags));
          CHECK(cursor.ended == !(ram[0x1648]&128) && cursor.ended == (ram[0x716] == cue.detail));
          break;
        }
        case STORY_COUNT_LINES: case STORY_GUEST_LINE: {
          StoryLines lines;
          StoryCast cast = {0};
          run(0x03ac41);
          run(0x03ac41);
          CHECK(begin_story_lines(&lines, cue, &cursor, &cast));
          do {
            CHECK((ram[0x71b]&128) && lines.script == ram[0x72c]+256*ram[0x72d]);
            CHECK(cursor.inserts[0] == ram[0x1640]+256*ram[0x1641]);
            CHECK(!memcmp(cursor.number,ram+0x1610,2));
            if(cue.op == STORY_GUEST_LINE)
              compare_cast(&cast, (WorldPoint){1136,128}, trial*16, false);
            for(unsigned wait = 0; wait < trial*3; wait++) {
              run(0x03ac41);
              CHECK(ram[0x1669] == 128+lines.line);
            }
            ram[0x71b] = 0;
            run(0x03ac41);
          } while(next_story_line(&lines, &cursor));
          CHECK(!ram[0x1669] && !ram[0x71b]);
          break;
        }
        case STORY_RAISE_WALKER: case STORY_FLICKER_WALKER: {
          WalkerEffect effect;
          FieldObjects field = {0};
          StoryCast cast = {0};
          WorldPoint player = {1234,567};
          field.walkers[0].position.y = trial ? 840 : 16;
          write_point(0x1182, field.walkers[0].position);
          write_point(0x1a2, player);
          run(0x03ac41);
          run(0x03ac41);
          CHECK(begin_walker_effect(&effect, cue.op, &cast, player));
          if(cue.op == STORY_FLICKER_WALKER)
            CHECK(!colorSource && colorMode == 0x82 && fixedColor == 0xe0+cast.backgroundShade);
          for(unsigned tick = 0; effect.active; tick++) {
            CHECK(tick <= 96);
            ram[0x4f] = tick+trial*195;
            run(0x03ac41);
            tick_walker_effect(&effect, &field, &player, ram[0x4f]);
            CHECK(effect.active == !!ram[0x1669]);
            CHECK(same_point(0x1182, field.walkers[0].position) && same_point(0x1a2, player));
            CHECK(ram[0x1187] == (field.walkers[1].occupied ? 128+field.walkers[1].kind : 0));
          }
          break;
        }
        case STORY_FIELD_BURST: case STORY_OBJECT_BURST: case STORY_TRAINING_BURST: {
          StoryBurst burst;
          StoryCast cast = {0};
          FieldObjects field = {0};
          unsigned slot = trial ? 17 : 2;
          ram[0x2264] = slot*6;
          cursor.variant = ram[0x164b] = trial ? 72 : 0;
          ram[0x1e2] = trial;
          ram[0x1000+slot*6] = ram[0x1084] = 129;
          field.objects[slot].occupied = field.objects[22].occupied = true;
          WorldPoint origin = trial ? (WorldPoint){3,2} : (WorldPoint){352,880};
          field.objects[slot].position = origin;
          write_point(0x1002+6*slot, origin);
          ram[0x1671] = 129;
          cast.actors[0] = (SceneActor){.kind=1,.present=true,.motion={.position=origin}};
          write_point(0x1673, origin);
          run(0x03ac41);
          run(0x03ac41);
          CHECK(begin_burst(&burst, cue.op, &cast, &field, slot));
          for(unsigned j = 0; j < 5; j++) {
            CHECK(same_point(0x1673+7*j, cast.actors[j].motion.position));
            CHECK(ram[0x1671+7*j] == 128+cast.actors[j].kind);
          }
          for(unsigned tick = 0; tick < 128; tick++) {
            unsigned frame = tick+trial*201;
            ram[0x4f] = frame;
            memset(ram+0x1309, 0, 8);
            run(0x03ac41);
            tick_burst(&burst, &cast, &field, frame, trial, cursor.variant);
            CHECK(burst.active == !!ram[0x1669]);
            CHECK(burst.attributes == ram[0xa8]+256*ram[0xa9]);
            CHECK(burst.sound == ram[0x1309]);
            CHECK(field.objects[slot].occupied == !!ram[0x1000+6*slot]);
            CHECK(field.objects[22].occupied == !!ram[0x1084]);
            compare_cast(&cast, (WorldPoint){224,760}, frame, false);
          }
          CHECK(!burst.active);
          break;
        }
        case STORY_FLASH_PALETTE: {
          PaletteFlash flash;
          uint16_t colors[FLASH_COLORS];
          for(unsigned j = 0; j < FLASH_COLORS; j++) {
            colors[j] = j*501+trial;
            ram[0x240+2*j] = colors[j];
            ram[0x241+2*j] = colors[j]>>8;
          }
          run(0x03ac41);
          run(0x03ac41);
          begin_palette_flash(&flash, colors);
          for(unsigned frame = 0; frame <= FLASH_FRAMES; frame++) {
            unsigned before = ram[0x715];
            run(0x03ac41);
            CHECK(tick_palette_flash(&flash, colors) == (ram[0x715] != before));
            CHECK(flash.remaining == ram[0x1649] && flash.active == !!ram[0x1669]);
            for(unsigned j = 0; j < FLASH_COLORS; j++)
              CHECK(colors[j] == ram[0x240+2*j]+256*ram[0x241+2*j]);
          }
          CHECK(!flash.active && ram[0x715] == 28);
          break;
        }
        case STORY_SAVE_FIELD_ART: {
          FieldAppearance look = {.fieldArt=9+trial,.playerArt=7,.replacement=5};
          ram[0x1d3] = look.fieldArt;
          ram[0x1d2] = look.playerArt;
          run(0x03ac41);
          run(0x03ac41);
          CHECK(apply_appearance(&look, cue));
          CHECK(look.playerArt == ram[0x1d2] && look.fieldArt == ram[0x1d3]);
          CHECK(look.overridePlayer && 128+look.replacement == ram[0x1d4]);
          CHECK(look.savedFieldArt == ram[0x1d5]);
          break;
        }
        case STORY_FLANK_PLAYER: case STORY_SAVE_WALKERS: case STORY_DISMISS_WALKERS: {
          FieldObjects field = {0};
          InteractionQuery player = {.position=trial ? (WorldPoint){6,17} : (WorldPoint){630,740}};
          write_point(0x1a2, player.position);
          for(unsigned j = 0; j < WALKER_SLOTS; j++) {
            WorldObject *walker = &field.walkers[j];
            walker->position = (WorldPoint){300+16*j,460-j};
            walker->occupied = true;
            walker->kind = 39+j%2;
            ram[0x1180+7*j] = 128+walker->kind;
            write_point(0x1182+7*j, walker->position);
          }
          run(0x03ac41);
          run(0x03ac41);
          if(cue.op == STORY_SAVE_WALKERS) {
            CHECK(save_story_walkers(&cursor, &field));
            for(unsigned j = 0; j < 2; j++) CHECK(same_point(0x2ae0+4*j, cursor.savedWalkers[j]));
          } else CHECK(apply_story_actor(&field, cue, &player));
          for(unsigned j = 0; j < WALKER_SLOTS; j++) {
            CHECK(same_point(0x1182+7*j, field.walkers[j].position));
            CHECK(field.walkers[j].occupied == !!ram[0x1180+7*j]);
          }
          CHECK(!memcmp(flags, ram+0x170, sizeof flags));
          CHECK(cursor.inserts[0] == ram[0x1640]+256*ram[0x1641]);
          break;
        }
        case STORY_STAGE_PAIR: case STORY_SET_RETURN_VIEW: case STORY_CENTER_RETURN_VIEW: {
          DialogueState view = {0};
          WorldPoint player = trial ? (WorldPoint){65,70} : (WorldPoint){1440,818};
          write_point(0x1a2, player);
          run(0x03ac41);
          run(0x03ac41);
          if(cue.op == STORY_CENTER_RETURN_VIEW) center_return_view(&view, player);
          else CHECK(apply_story_view(&view, cue));
          if(cue.op == STORY_STAGE_PAIR) {
            StoryCast cast = {0};
            CHECK(apply_cast_command(&cast, cue));
            for(unsigned j = 0; j < 2; j++) {
              SceneActor actor = cast.actors[j];
              CHECK(actor.present && ram[0x1671+7*j] == 128+actor.kind);
              CHECK(same_point(0x1673+7*j, actor.motion.position));
              CHECK(ram[0x1677+7*j] == 2*actor.motion.facing);
            }
            compare_cast(&cast, view.camera, trial*16, false);
          }
          CHECK(view.travelMode == ram[0x1bc]);
          CHECK(same_point(0x1aa, view.arrival) && same_point(0x1a6, view.camera));
          CHECK(!memcmp(flags, ram+0x170, sizeof flags));
          break;
        }
        case STORY_CAPTURE_VIEW: {
          FieldState field = {.player={.position={1100,800}},.camera={.position={970,670}}};
          DialogueState view = {0};
          write_point(0x1a2, field.player.position);
          write_point(0x33, field.camera.position);
          run(0x03ac41);
          run(0x03ac41);
          capture_story_view(&view, &field);
          CHECK(same_point(0x1aa, view.arrival) && same_point(0x1a6, view.camera));
          break;
        }
        case STORY_SELECT_KIND: case STORY_SELECT_FLAGS:
          run(0x03ac41);
          CHECK((cue.op == STORY_SELECT_KIND ? cursor.selectedKind : cursor.flagMask) == ram[0x164f]);
          break;
        case STORY_CLEAR_WALKERS: case STORY_REPLACE_KIND: case STORY_REMOVE_KIND:
          if(cue.op != STORY_REMOVE_KIND || cue.detail) {
            FieldObjects field = {0};
            for(unsigned j = 0; j < WALKER_SLOTS; j++) {
              uint8_t kind = cue.value+1-j%2;
              field.walkers[j] = (WorldObject){.occupied=true,.kind=kind};
              ram[0x1180+7*j] = 128+kind;
            }
            run(0x03ac41);
            run(0x03ac41);
            CHECK(apply_story_actor(&field, cue, NULL));
            for(unsigned j = 0; j < WALKER_SLOTS; j++) {
              WorldObject walker = field.walkers[j];
              CHECK((walker.occupied ? 128+walker.kind : 0) == ram[0x1180+7*j]);
            }
            break;
          }
          /* fall through */
        case STORY_MERGE_FLAGS: {
          CHECK(i > 0);
          cursor.next = i-1;
          CHECK(step_story(&cursor, &program, flags, &cue));
          ram[0x164f] = cue.value;
          CHECK(step_story(&cursor, &program, flags, &cue));
          FieldObjects field = {0};
          for(unsigned slot = 0; slot < WALKER_SLOTS; slot++) {
            field.walkers[slot] = (WorldObject){.occupied=true,.kind=4+slot%3};
            ram[0x1180+7*slot] = 128+field.walkers[slot].kind;
          }
          run(0x03ac41);
          run(0x03ac41);
          if(cue.op == STORY_REMOVE_KIND) CHECK(apply_story_actor(&field, cue, NULL));
          for(unsigned slot = 0; slot < WALKER_SLOTS; slot++)
            CHECK(field.walkers[slot].occupied == !!ram[0x1180+7*slot]);
          CHECK(!memcmp(flags, ram+0x170, sizeof flags));
          break;
        }
        case STORY_HIDE_OBJECT_ON_RETURN: case STORY_FIELD_STAGE: {
          FieldState field = {0};
          FieldObjects objects = {.map=9};
          StoryCast cast = {0};
          run(0x03ac41);
          if(cue.op == STORY_HIDE_OBJECT_ON_RETURN) {
            cursor.event = ram[0x1d8] = 26;
            ram[0x1648] = 128;
            ram[0x1084] = 128;
            objects.objects[22].occupied = true;
            run(0x03d3b9);
            CHECK(stage_story_field(&cursor, &field, &objects, &cast));
            CHECK(objects.objects[22].occupied == !!ram[0x1084]);
          } else {
            cursor.event = 52;
            run(0x03f884);
            CHECK(stage_story_field(&cursor, &field, &objects, &cast));
            CHECK(same_point(0x33, field.camera.position) && same_point(0x1a2, field.player.position));
            CHECK(cast.actors[0].kind == (ram[0x1671]&63));
            CHECK(same_point(0x1673, cast.actors[0].motion.position));
          }
          break;
        }
        case STORY_RESET_GRAVITY: case STORY_GRAVITY_GOAL: case STORY_GRAVITY_REMAINING:
          run(0x03ac41);
          if(cue.op == STORY_GRAVITY_REMAINING) run(0x03ac41);
          CHECK(cursor.gravityRow == ram[0x1651] && cursor.gravityGoal == ram[0x164c]);
          CHECK(!memcmp(cursor.number, ram+0x1610, 3));
          break;
        case STORY_BATTLE_STAGE: case STORY_INTERLUDE: case STORY_RESET_INTERLUDE_PART:
        case STORY_SKIP_INTRO: case STORY_INTRO_VARIANT: case STORY_BATTLE_ANIMATION:
        case STORY_RESTORE_BEFORE_BATTLE:
          run(0x03ac41);
          CHECK(cursor.battleStage == ram[0x1661] && cursor.interlude == ram[0x1662]);
          CHECK(cursor.interludePart == ram[0x1663] && cursor.skipIntro == !!ram[0x1664]);
          CHECK(cursor.introVariant == ram[0x1665] && cursor.battleAnimation == ram[0x15e8]);
          CHECK(cursor.restoreBeforeBattle == !!ram[0x1652]);
          break;
        case STORY_TAKE_OFF: case STORY_LAND:
          compare_story_flight(cue, trial);
          break;
        case STORY_LOCK_CAMERA:
          run(0x03ac41);
          CHECK(cursor.cameraLocked == !!ram[0x1db]);
          break;
        case STORY_WALK_WITH_SCROLL: case STORY_WALK:
          CHECK(!cursor.cameraLocked);
          compare_story_walk(&rev1_story.paths[cue.value], cue.op == STORY_WALK_WITH_SCROLL);
          break;
        case STORY_CLEAR_OBJECT: {
          FieldObjects field = {0};
          field.objects[0].occupied = true;
          ram[0x1000] = 128;
          run(0x03ac41);
          CHECK(apply_story_actor(&field, cue, NULL) && field.objects[0].occupied == !!ram[0x1000]);
          break;
        }
        case STORY_TRAVEL_MODE: case STORY_RESET_TEXT_TIMER: case STORY_HIDE_ENEMIES:
        case STORY_SAVE_VIEW: case STORY_RESTORE_VIEW: case STORY_MAP_CHANGE:
        case STORY_SET_MAP: case STORY_SET_BUILDING: case STORY_LEAVE_ROOM:
        case STORY_CLEAR_CONTACT: case STORY_RESET_ZONE: case STORY_RESET_BATTLE_MODE:
        case STORY_RESET_BATTLE_COUNT: case STORY_RESET_TRAINING:
        case STORY_RESET_SESSIONS: case STORY_SET_REWARD:
          compare_story_view(cue);
          break;
        case STORY_IF_FLAG: case STORY_JUMP: case STORY_CALL: case STORY_RETURN:
          run(0x03ac41);
          if(cue.op == STORY_CALL) {
            unsigned slot = 0x1653 + 2u*cue.value;
            CHECK(ram[slot]+256u*ram[slot+1]+offsets[0] == offsets[cursor.returns[cue.value]]);
          }
          branches++;
          break;
        case STORY_HIDE_WALKER: case STORY_SHOW_WALKER: {
          FieldObjects field = {0};
          for(unsigned j = 0; j < WALKER_SLOTS; j++) {
            field.walkers[j] = (WorldObject){.kind=j,.occupied=true,.id=48+j,.position={10+j,32}};
            ram[0x1180+7*j] = 128+j;
          }
          run(0x03ac41);
          CHECK(apply_story_actor(&field, cue, NULL));
          for(unsigned j = 0; j < WALKER_SLOTS; j++) {
            WorldObject actor = field.walkers[j];
            CHECK(ram[0x1180+7*j] == (actor.occupied ? 128+actor.kind : 0));
            CHECK(actor.id == 48+j && actor.position.x == 10+j && actor.position.y == 32);
          }
          break;
        }
        case STORY_SET_FLAG: case STORY_CLEAR_FLAG: case STORY_SET_FLAGS:
          run(0x03ac41);
          CHECK(!memcmp(ram+0x170, flags, sizeof flags));
          break;
        case STORY_DIALOGUE:
          run(0x03ac41);
          CHECK(ram[0x72c]+256u*ram[0x72d] == cue.value);
          dialogs++;
          break;
        case STORY_INSERT: case STORY_SET_INSERT_BYTE:
          run(0x03ac41);
          for(unsigned n = 0; n < 3; n++)
            CHECK(cursor.inserts[n] == ram[0x1640+n*2]+256u*ram[0x1641+n*2]);
          break;
        case STORY_DELAY:
          run(0x03ac41);
          CHECK(ram[0x164b] == cue.value);
          break;
        case STORY_ESCAPE_RULE: case STORY_OPENING_RULE: case STORY_HERO_PATH:
        case STORY_LEVEL_GAIN: case STORY_BATTLE_VARIANT: case STORY_SET_GROUP:
        case STORY_SET_NUMBER_DIGIT: case STORY_INCREMENT_ATTEMPTS:
          run(0x03ac41);
          CHECK(cursor.escape == (ram[0xc41]&64 ? ESCAPE_BLOCKED :
                                  ram[0xc41]&32 ? ESCAPE_GUARANTEED : ESCAPE_NORMAL));
          CHECK(cursor.suppressOpening == !!(ram[0xea2]&32));
          CHECK(cursor.group == ram[0xea3] && cursor.variant == ram[0x164b]);
          CHECK(cursor.heroPath == ram[0x164c] && cursor.levelGain == ram[0x164d]);
          CHECK(cursor.attempts == ram[0x1b6] && !memcmp(cursor.number, ram+0x1610, 3));
          break;
        case STORY_ACTOR_ART: case STORY_SCREEN_EFFECT: {
          uint8_t tiles[4096], output[4096];
          StoryArt art;
          if(cue.op == STORY_SCREEN_EFFECT)
            for(unsigned k = 0; k < 2048; k++) tiles[k] = ram[0x10000+k] = k*13+trial;
          CHECK(load_story_art(&art, cue, tiles, sizeof tiles));
          CHECK(!tick_story_art(&art, &sprite_fade, output, art.length-1) && !art.frame);
          for(unsigned step = 0; step < STORY_FADE_FRAMES; step++) {
            memset(ram+0x800, 0, 256);
            run(0x03ac41);
            CHECK(tick_story_art(&art, &sprite_fade, output, sizeof output));
            unsigned transfer = 0x800+ram[0x15e9]+256u*ram[0x15ea];
            CHECK(transfer < 0x900);
            const uint8_t *job = ram+transfer;
            CHECK(art.destination == 2*(job[1]+256u*job[2]));
            CHECK(art.length == job[6]+256u*job[7]);
            unsigned buffer = job[3]+256u*job[4]+65536u*(job[5]-0x7e);
            CHECK(buffer <= sizeof ram-art.length && !memcmp(output, ram+buffer, art.length));
            CHECK(!!(ram[0x1648]&64) == (art.frame == STORY_FADE_FRAMES));
          }
          CHECK(!tick_story_art(&art, &sprite_fade, output, sizeof output));
          break;
        }
        case STORY_SHARED_PALETTE: case STORY_HIDE_SCREEN_ACTOR: case STORY_CLEAR_SCENE_ACTOR: {
          StoryCast cast = {0};
          cast.visible[0] = true;
          ram[0xd00] = 0x80;
          for(unsigned slot = 0; slot < 2; slot++) {
            cast.actors[slot].present = true;
            ram[0x1671+7*slot] = 0x80;
          }
          run(0x03ac41);
          CHECK(apply_cast_command(&cast, cue));
          CHECK(cast.sharedPalette == ram[0xd85] && cast.visible[0] == !!ram[0xd00]);
          CHECK(cast.actors[0].present == !!ram[0x1671] && cast.actors[1].present == !!ram[0x1678]);
          break;
        }
        case STORY_SHOW_SCREEN_ACTOR: {
          StoryCast cast = {.sharedPalette=3};
          ram[0xd85] = 3;
          if(trial) {
            /* Keep a previously occupied slot ahead of the new one. */
            cast.visible[0] = true;
            const uint8_t record[] = {0xa1,9,200,32};
            memcpy(ram+0xd00, record, 4);
            CHECK(decode_actor(&cast.screen[0], &castCheck.assets, record, 0));
          }
          run(0x03ac41);
          CHECK(ram[0x1da] == 1);
          run(0x03ac41);
          compare_screen_tiles(cue, 0);
          CHECK(show_screen_actor(&cast, &castCheck.assets, cue));
          CHECK(cast.visible[trial] && cue.target == ram[0xd40+trial]);
          compare_cast(&cast, (WorldPoint){0}, 0, trial);
          break;
        }
        case STORY_PLACE_ACTOR: {
          StoryCast cast = {0};
          run(0x03ac41);
          CHECK(apply_cast_command(&cast, cue));
          CHECK(cast.actors[0].kind == ram[0x1672]);
          WorldPoint camera = {cue.position.x-100, cue.position.y-80};
          compare_cast(&cast, camera, trial*16, false);
          break;
        }
        case STORY_MOVE_ACTOR: {
          StoryCast cast = {0};
          for(unsigned slot = 0; slot <= cue.value; slot++) {
            static const uint8_t kinds[] = {39,14,7};
            CHECK(slot < sizeof kinds);
            StoryCommand place = {.op=STORY_PLACE_ACTOR,.value=kinds[slot],.position={120,120}};
            CHECK(apply_cast_command(&cast, place));
            uint8_t *record = ram+0x1671+7*slot;
            record[0] = 128+kinds[slot];
            record[1] = kinds[slot];
            record[2] = record[4] = 120;
          }
          CHECK(apply_cast_command(&cast, cue));
          run(0x03ac41);
          CHECK(ram[0x164b] == 7*cue.value && ram[0x164c] == cue.detail);
          for(unsigned tick = 0; cast.walking && tick < 1600; tick++) {
            run(0x03ac41);
            CHECK(tick_cast(&cast, &rev1_story.paths[cue.detail]));
            CHECK(cast.walking == !(ram[0x1648]&64));
            compare_cast(&cast, (WorldPoint){0}, tick+16*trial, false);
          }
          CHECK(!cast.walking);
          break;
        }
        case STORY_LOAD_BACKDROP:
          run(0x03ac41);
          CHECK(ram[0x121b] == cue.value && ram[0x121c] == cue.detail && ram[0x121e] == cue.target);
          CHECK(ram[0x24] == 0x8c);
          break;
        case STORY_TRANSITION:
          run(0x03ac41);
          if(rom[0x28000+source] == 27) run(0x03ac41);
          CHECK((ram[0x24]&127) == cue.value);
          if(cue.detail) CHECK(ram[0x716] == cue.detail && ram[0x25] == 3);
          break;
        case STORY_RESTORE_HERO: {
          FieldParty party = {0};
          uint8_t count = ram[0x1bb] = trial;
          if(trial) {
            party.heroes[0].active = true;
            ram[0xb00] = 0xc0;
          }
          unsigned path = cue.value;
          CHECK(path < GROWTH_PATHS);
          party.saved[path] = (Hero){.active=true,.path=path,.level=13,.hp=100};
          unsigned record = 0x2800+32*path;
          ram[record] = 0xc0;
          ram[record+28] = path;
          ram[record+2] = 13;
          ram[record+3] = 100;
          run(0x03ac41);
          CHECK(apply_story_party(&party, (BattleRules){0}, cue, &count));
          CHECK(count == trial+1 && count == ram[0x1bb]);
          Hero restored = party.heroes[trial];
          CHECK(restored.active && restored.level == ram[0xb02+32*trial]);
          CHECK(restored.path == ram[0xb1c+32*trial] && restored.hp == ram[0xb03+32*trial]);
          break;
        }
        case STORY_FIXED_BATTLE:
          run(0x03ac41);
          run(0x03ac41);
          CHECK(ram[0xea2] == 32 && ram[0xc41] == 64);
          CHECK(cursor.suppressOpening && cursor.escape == ESCAPE_BLOCKED);
          break;
        case STORY_BATTLE: case STORY_TRAINING_BATTLE:
          ram[0x1648] = 128;
          if(trial) {
            ram[0xea2] = 32;
            ram[0xc41] = 64;
          }
          run(0x03ac41);
          CHECK(ram[0x1da] == 1 && ram[0x24] == (cue.op == STORY_BATTLE ? 2 : 15));
          CHECK(ram[0xea3] == cursor.group && ram[0x164b] == cursor.variant);
          CHECK(ram[0xea2] == 32*trial && ram[0xc41] == 64*trial);
          if(trial) {
            run(0x01ad04);
            CHECK(ram[0x72c] == 14 && ram[0xc41] == 0xc0);
          }
          ram[0x15fa] = trial ? 128 : 129;
          run(0x03ac41);
          CHECK(!step_story(&cursor, &program, flags, &cue));
          CHECK(resolve_story_battle(&cursor, trial));
          CHECK(!resolve_story_battle(&cursor, trial));
          battles++;
          break;
        default: continue;
      }
      CHECK(cursor.next < REV1_COMMANDS && story_offset() == offsets[cursor.next]);
    }
  }
  CHECK(branches == 2*(93+62+6+3) && dialogs == 354 && battles == 72);

  CHECK(!unknown);
  CHECK(!scenes && !handlers);
  printf("Host scene calls: %u, distinct handlers: %u\n", scenes, handlers);
  printf("Story commands: %u, unresolved: %u\n", REV1_COMMANDS, unknown);
}

static void test_story_actions(void) {
  for(unsigned flags = 0; flags < 256; flags++) {
    memset(ram, 0, sizeof ram);
    ram[0xea2] = flags;
    DialogueState state = {.suppressOpening=flags & 32,
      .opening=flags&128 ? POWER_OPENING : flags&64 ? RARE_OPENING : STANDARD_OPENING};
    CHECK(run_action(&state, 0, 0).effect == ACTION_BATTLE_INTRO);
    CHECK(state.enemiesVisible && ram[0xea1] == 128 && ram[0xd74] == 128 && !ram[0x72e]);
    ActionResult result = run_action(&state, 0, 2);
    CHECK(result.effect == (ram[0x72c] ? ACTION_REDIRECT : ACTION_CONTINUE));
    CHECK(result.script == ram[0x72c]);
    if(result.script == 11) {
      Hero heroes[ALLY_SLOTS] = {0};
      uint32_t powers[GROWTH_PATHS] = {0};
      state.heroes = heroes;
      state.basePowers = powers;
      for(unsigned i = 0; i < ALLY_SLOTS; i++) {
        unsigned path = (i+flags)%GROWTH_PATHS;
        heroes[i] = (Hero){.active=true,.path=path,.hp=(flags>>(i%5))&1};
        ram[0xb00+32*i] = heroes[i].hp ? 192 : 128;
        ram[0xb1c+32*i] = path;
        powers[path] = 0x123400+path;
        ram[0x4c00+3*path] = path;
        ram[0x4c01+3*path] = 0x34;
        ram[0x4c02+3*path] = 0x12;
      }
      CHECK(run_action(&state, 11, 3).effect == ACTION_ENEMY_FLED);
      CHECK(ram[0x15fa] == 129 && !ram[0x71b]);
      for(unsigned i = 0; i < ALLY_SLOTS; i++) {
        const uint8_t *p = ram + 0xb07 + 32*i;
        CHECK(heroes[i].power == p[0]+256u*p[1]+65536u*p[2]);
      }
    }
  }
  memset(ram, 0, sizeof ram);
  Hero heroes[ALLY_SLOTS] = {0};
  DialogueState state = {.heroes=heroes,.savedArrival={514,772},.savedCamera={1030,1287}};
  CHECK(run_action(&state, 7, 1).effect == ACTION_REFRESH_WINDOW);
  CHECK(ram[0xd01] == 27 && ram[0xd75] == 144 && !ram[0x72e]);
  CHECK(run_action(&state, 97, 15).effect == ACTION_START_BATTLE);
  CHECK(ram[0x24] == 132 && ram[0x25] == 2 && !ram[0x71b]);
  CHECK(run_action(&state, 209, 26).effect == ACTION_RESUME_EVENT);
  CHECK(!ram[0x25] && !ram[0x71b]);
  CHECK(run_action(&state, 276, 32).effect == ACTION_TRANSFORM);
  CHECK(state.scene == ram[0xea3] && ram[0x121f] == 26 && ram[0x24] == 7);
  for(unsigned action = 33; action <= 34; action++) {
    static const uint8_t saved[] = {2,2,4,3,6,4,7,5};
    memcpy(ram+0x1657, saved, sizeof saved);
    memset(ram+0x1a6, 0, 8);
    state.arrival = state.camera = (WorldPoint){0};
    CHECK(run_action(&state, action == 33 ? 277 : 274, action).effect == ACTION_RESUME_FIELD);
    CHECK(state.arrival.x == ram[0x1aa]+256u*ram[0x1ab]);
    CHECK(state.arrival.y == ram[0x1ac]+256u*ram[0x1ad]);
    CHECK(state.camera.x == ram[0x1a6]+256u*ram[0x1a7]);
    CHECK(state.camera.y == ram[0x1a8]+256u*ram[0x1a9]);
    CHECK(!ram[0x24] && ram[0x25] == 3 && !ram[0x71b]);
  }
  CHECK(run_action(&state, 290, 36).effect == ACTION_CONTINUE);
  CHECK(heroes[0].type == ram[0xb01] && ram[0x71b]);
  memset(ram, 0, sizeof ram);
  ActionResult sound = run_action(&state, 341, 47);
  CHECK(sound.effect == ACTION_SOUND && sound.sound == ram[0x1309]);
  unsigned delay = 0;
  while(ram[0x72e] && delay < 128) {
    run(0x01d433);
    delay++;
  }
  CHECK(delay == sound.delay && ram[0x130a] == sound.nextSound && !ram[0x72e]);
  sound = run_action(&state, 224, 48);
  CHECK(sound.effect == ACTION_SOUND && sound.sound == ram[0x130b]);
}

static void test_story_cards(void) {
  for(unsigned type = 0; type < SUPPORT_TYPES; type++) {
    for(unsigned n = 0; n <= SUPPORT_CAPACITY; n++) {
      for(unsigned second = 0; second < 2; second++) {
        memset(ram, 0, 0x3000);
        SupportInventory cards = {.count=n}, backup = {0};
        uint8_t flags = ram[0x174] = 0x5a;
        DialogueState state = {.inventory=&cards,.rescueCards=&backup,.rescueFlags=&flags};
        ram[0x1b2] = n;
        for(unsigned i = 0; i < n; i++) {
          cards.cards[i] = (SupportCard){i+1 == n ? type : 7, 128+i};
          ram[0x100+2*i] = cards.cards[i].type;
          ram[0x101+2*i] = cards.cards[i].attributes;
        }
        ram[0x47] = 128;
        ram[0x734] = second;
        CHECK(run_action(&state, 194, 25).effect == ACTION_CHOICE);
        DialogueChoice choice = {CONFIRM_RESCUE,second};
        CHECK(choose_reply(&choice, &state, 1u<<PAD_A).effect == ACTION_CLOSE);
        CHECK(flags == ram[0x174]);
        CHECK(backup.count == ram[0x2261]);
        for(unsigned i = 0; i < backup.count; i++) {
          CHECK(backup.cards[i].type == ram[0x2220+2*i]);
          CHECK(backup.cards[i].attributes == ram[0x2221+2*i]);
        }
        FieldParty party = {0};
        state.fieldParty = &party;
        state.partyCount = ram[0x1bb] = 1+second;
        party.previousOrder[0] = ram[0x190] = 5;
        party.previousCount = 1;
        ram[0x191] = 255;
        for(unsigned i = 0; i < 2; i++) {
          party.heroes[i] = (Hero){.active=true,.hp=20+i,.path=2+i};
          ram[0xb00+32*i] = 192;
          ram[0xb03+32*i] = 20+i;
          ram[0xb1c+32*i] = 2+i;
        }
        CHECK(run_action(&state, 78, 50).effect == ACTION_CONTINUE);
        CHECK(cards.count == ram[0x1b2]);
        CHECK(!memcmp(party.previousOrder, ram+0x190, party.previousCount));
        CHECK(ram[0x190+party.previousCount] == 255);
        for(unsigned i = 0; i < 2; i++)
          CHECK(party.saved[2+i].hp == ram[0x2843+32*i] && party.heroes[i].hp == ram[0xb03+32*i]);
      }
    }
  }
  for(unsigned row = 0; row < 2; row++) {
    memset(ram, 0, 8192);
    DialogueState state = {0};
    ram[0x1648] = ram[0x47] = 128;
    ram[0x734] = row;
    CHECK(run_action(&state, 212, 27).effect == ACTION_CHOICE);
    DialogueChoice choice = {CONFIRM_MEDICAL_MACHINE,row};
    ActionResult result = choose_reply(&choice, &state, 1u<<PAD_A);
    CHECK(result.effect == (ram[0x1648] ? ACTION_RESUME_EVENT : ACTION_CANCEL_EVENT));
  }
}

static void test_search_terrain(void) {
  static const unsigned positions[] = {0,83,84,99,100,103,104,111,112,127,128,255};
  static const unsigned rooms[] = {40,59,NO_DIALOGUE};
  for(unsigned i = 0; i < 12; i++)
    for(unsigned j = 0; j < 12; j++)
      for(unsigned trial = 0; trial < 144; trial++) {
        source = i*4096+j*256+trial;
        unsigned room = rooms[trial/4%3];
        unsigned surface = trial/12%3 == 0 ? 0x40 : trial/12%3 == 1 ? 0x41 : 0;
        InteractionQuery query = {.position={positions[i]+(trial/36 == 2 ? 1536 : 1792),positions[j]},
                                  .map=trial/36 ? 12 : 1, .facing=trial%4};
        memset(ram, 0, 8192);
        ram[0x1a0] = query.map;
        ram[0x1a1] = room == NO_DIALOGUE ? 0 : 128;
        ram[0x1a2] = positions[i];
        ram[0x1a3] = query.position.x >> 8;
        ram[0x1a4] = positions[j];
        ram[0x1bd] = room;
        ram[0xd59] = query.facing;
        ram[0xd88] = surface;
        if(trial/36 == 3) ram[0x170] = ram[0x172] = 255;
        SearchResult result = search_terrain(&query, surface, room, ram+0x170);
        /* Enter after the ground probe, with its surface filled in. */
        colorMode = 0;
        cleared = false;
        run(0x03a024);
        if(!ram[0x71b] && !ram[0x1648]) run(0x03a072);
        CHECK(result.clearColor == cleared);
        if(cleared) CHECK(fixedColor == 0xe0);
        CHECK(!colorMode || colorMode == 0x22);
        CHECK(result.event == ram[0x1d8]);
        CHECK(result.script == (ram[0x1648] ? NO_DIALOGUE : ram[0x71b] ? ram[0x72c] : 6));
      }
}

static void test_search(void) {
  DialogueBook book;
  CHECK(load_dialogue_book(&book));
  for(unsigned id = 160; id <= 210; id++) {
    for(unsigned trial = 0; trial < 128; trial++) {
      source = id*256 + trial;
      memset(ram, 0, 0x2300);
      InteractionQuery query = {.position={2,3}, .facing=trial%4};
      WorldObject objects[WORLD_SLOTS] = {0};
      unsigned slot = trial % WORLD_SLOTS;
      uint32_t story = trial < 32 ? UINT32_C(1)<<trial :
                       trial == 32 ? 0 : trial == 33 ? UINT32_MAX : trial * UINT32_C(2654435761);
      uint8_t flags[4];
      for(unsigned i = 0; i < 4; i++) flags[i] = ram[0x170+i] = story >> (8*i);
      ram[0x1a2] = 2;
      ram[0x1a4] = 3;
      ram[0xd59] = query.facing;
      ram[0x2f] = trial;
      ram[0x2262] = 255;
      unsigned count = trial%5;
      ram[0x1b2] = count;
      SupportInventory inventory = {.count=count};
      for(unsigned i = 0; i < count; i++) {
        unsigned type = (trial&4) || i < trial%3 ? 32+i : i;
        inventory.cards[i] = (SupportCard){type,support_attributes[type]};
        ram[0x100+2*i] = type;
        ram[0x101+2*i] = inventory.cards[i].attributes;
      }
      WorldObject *object = &objects[slot];
      *object = (WorldObject){.id=id, .occupied=true, .kind=id<184 ? 17 : 15};
      uint8_t *record = ram+0x1000+6*slot;
      record[0] = 128+object->kind;
      record[1] = id;
      DialogueState state = {.inventory=&inventory, .flags=flags};
      unsigned script = search_scenery(&state, &book, &query, objects, trial);
      run(0x039fd7);
      CHECK(state.searched == object && 6*slot == ram[0x2264]);
      CHECK(script == ram[0x72c]+256u*ram[0x72d]);
      CHECK(!memcmp(flags, ram+0x170, 4));
      CHECK(state.acceptanceFlag == ram[0x7ad]);
      CHECK(state.offer == ram[0x1640]+256u*ram[0x1641]);
      CHECK(state.quantity == ram[0x1651]+ram[0xd53]);
      CHECK(state.reward == ram[0xd53]);
      CHECK((state.selectedCard == SUPPORT_CAPACITY ? 255 : 2*state.selectedCard) == ram[0x2262]);
      if(script == 62) {
        CHECK(run_action(&state, script, 39).effect == ACTION_CONTINUE);
        CHECK(inventory.count == ram[0x1b2]);
        CHECK(!memcmp(flags, ram+0x170, 4));
        for(unsigned i = 0; i < inventory.count; i++)
          CHECK(inventory.cards[i].type == ram[0x100+2*i]);
      }
      if(script == 56 || script == 60 || script == 298 || script == 61 || script == 54) {
        unsigned action = script == 61 ? 40 : script == 54 ? 41 : 5;
        ActionResult result = run_action(&state, script, action);
        CHECK(object->kind == (record[0]&31));
        CHECK(result.event == ram[0x1d8]);
        CHECK((result.effect == ACTION_CONTINUE) == (ram[0x71b] == 128));
      }
    }
  }
}

static void test_shop_prompt(void) {
  for(unsigned trial = 0; trial < 128; trial++) {
    memset(ram, 0, sizeof ram);
    SupportInventory bag = {.count=trial&32 ? 2 : 0};
    DialogueState state = {.inventory=&bag, .balance=trial&64 ? 999 : 998};
    ram[0x1b2] = bag.count;
    ram[0x1b4] = state.balance;
    ram[0x1b5] = state.balance >> 8;
    ram[0x1bd] = 7;
    ram[0x734] = trial&1;
    ram[0x47] = trial&2 ? 128 : 0;
    ram[0x48] = (trial&4 ? 128 : 0) | (trial&8 ? 8 : 0) | (trial&16 ? 4 : 0);
    unsigned pressed = (trial&2 ? 1u<<PAD_A : 0) | (trial&4 ? 1u<<PAD_B : 0) |
                       (trial&8 ? 1u<<PAD_UP : 0) | (trial&16 ? 1u<<PAD_DOWN : 0);
    DialogueCursor cursor = {.script=27, .choice={9,trial&1}};
    CHECK(run_action(&state, 27, 9).effect == ACTION_CHOICE);
    ActionResult result = answer_dialogue(&cursor, &state, pressed);
    if(ram[0x7af] == 129) {
      CHECK(cursor.ended && result.effect == (ram[0x7b0] == 5 ? ACTION_BUY : ACTION_SELL));
    } else if(ram[0x72d]) {
      CHECK(result.effect == ACTION_REDIRECT && cursor.script == 366);
    } else if(ram[0x72e]) {
      CHECK(result.effect == ACTION_CHOICE && cursor.choice.row == ram[0x734]);
    } else CHECK(result.effect == ACTION_CONTINUE && !cursor.ended);
  }
}

static void test_recovery_cards(void) {
  const unsigned types[] = {0,1,2,3,4,8};
  const unsigned deficits[] = {0,1,3,4,5,9,10,11,12,24,25,26,49,50,51,101,256};
  for(unsigned i = 0; i < sizeof types/sizeof *types; i++) {
    for(unsigned h = 0; h < sizeof deficits/sizeof *deficits; h++) {
      for(unsigned k = 0; k < sizeof deficits/sizeof *deficits; k++) {
        source = types[i];
        unsigned slot = (h+k)%ALLY_SLOTS;
        unsigned base = 0xb00+32*slot;
        Hero hero = {.active=true,.hp=312-deficits[h],.maxHp=312,
                     .ki=256-deficits[k],.maxKi=256};
        memset(ram, 0, 0x2000);
        ram[0xd7c] = source;
        ram[0x748] = 32*slot;
        ram[0x749] = (32*slot)>>8;
        ram[0x73b] = ram[base] = 0x80;
        ram[0x4f] = 1; /* Skip sound playback. */
        write_point(base+3, (WorldPoint){hero.hp,hero.ki});
        write_point(base+10, (WorldPoint){hero.maxHp,hero.maxKi});
        run(0x01dc12);
        RecoveryGoal goal;
        bool accepted = plan_recovery(&goal, source, &hero);
        CHECK(accepted == (ram[0x73c] == 1));
        if(!accepted) {
          CHECK(ram[0xd68] == 10 && !ram[0x73b]);
          continue;
        }
        for(unsigned frame = 0; ; frame++) {
          CHECK(frame < 70);
          run(0x01dc12);
          bool done = tick_recovery(&hero, goal);
          CHECK(hero.hp == ram[base+3]+256u*ram[base+4]);
          CHECK(hero.ki == ram[base+5]+256u*ram[base+6]);
          CHECK(done == (ram[0x73c] == 2));
          if(done) break;
        }
      }
    }
  }
}

static void test_dende(void) {
  BattleAssets assets;
  CHECK(load_battle_assets(&assets));
  for(unsigned level = 1; level <= 3; level++)
    for(unsigned used = 0; used < 2; used++) {
      memset(ram,0,sizeof ram);
      ram[0xc20] = 32;
      ram[0xb22] = level;
      ram[0xc38] = used*128;
      ram[0x47] = 128;
      ram[0xd68] = 10;
      run(0x01a0d1);
      Encounter b = {.phase=ENTER_COMMANDS,.dendeUsed=used,.hand.count=5};
      b.menu.heroes[1] = (CommandHero){.available=true,.path=PATH_DENDE};
      CHECK(create_hero(&b.heroes[1],assets.growth,&assets.catalog,PATH_DENDE,level));
      CHECK(battle_confirm(&b,1) && b.menu.step == DENDE_MESSAGE);
      CHECK(can_heal_with_dende(&b) == (ram[0xd68] == 11));
      CHECK(battle_confirm(&b,0));
      CHECK(b.menu.step == (level == 3 && !used ? CHOOSE_PATIENT : CHOOSE_HERO));
    }

  const unsigned paths[] = {PATH_GOKU,PATH_GOHAN,PATH_PICCOLO,PATH_VEGETA,PATH_DENDE};
  const unsigned hp[] = {0,1,5,6,50};
  for(unsigned p = 0; p < sizeof paths/sizeof *paths; p++)
    for(unsigned trial = 0; trial < 80; trial++) {
      source = p*100+trial;
      unsigned path = paths[p], slot = path == PATH_DENDE ? 1 : trial%2 ? 0 : 8;
      unsigned base = 0xb00+32*slot;
      memset(ram,0,sizeof ram);
      Encounter b = {.rules=battle_rules(&assets),.phase=ENTER_COMMANDS,.hand.count=5};
      CHECK(create_hero(&b.heroes[1],assets.growth,&assets.catalog,PATH_DENDE,3));
      b.menu.heroes[1] = (CommandHero){.available=true,.path=PATH_DENDE};
      Hero *hero = &b.heroes[slot];
      unsigned level = path == PATH_DENDE || (trial&2) ? assets.growth[path].maximum : 1;
      CHECK(create_hero(hero,assets.growth,&assets.catalog,path,level));
      hero->maxHp = 50;
      hero->hp = hp[trial/16];
      if(path == PATH_DENDE && !hero->hp) hero->hp = 10;
      hero->maxKi = 20;
      hero->ki = trial&1 ? 20 : 1;
      if(trial&4) b.powerCards[slot].card = CARD_KING_KAI;
      b.tactics.surcharge = trial&8;
      ram[0x61] = ram[0x4f] = 1;
      ram[0xc36] = b.tactics.surcharge ? 128 : 0;
      ram[0xd62] = slot;
      ram[0xd68] = 12;
      ram[base] = (hero->hp ? 0xc0 : 0x80) | (trial&4 ? 32 : 0);
      ram[base+1] = hero->type;
      ram[base+2] = hero->level;
      ram[base+14] = hero->rating;
      ram[base+28] = path;
      write_point(base+3,(WorldPoint){hero->hp,hero->ki});
      write_point(base+10,(WorldPoint){hero->maxHp,hero->maxKi});
      for(unsigned i = 0; i < 3; i++) {
        ram[base+7+i] = hero->power>>(8*i);
        ram[base+15+i] = hero->experience>>(8*i);
      }
      CHECK(battle_confirm(&b,1) && battle_confirm(&b,0));
      CHECK(!battle_confirm(&b,ALLY_SLOTS));
      CHECK(battle_confirm(&b,slot) && b.menu.step == DENDE_HEALING);
      CHECK(!cancel_dende(&b));
      for(unsigned frame = 0; ; frame++) {
        CHECK(frame < 100);
        run(0x01a146);
        bool done = frame && tick_dende(&b);
        CHECK(done == !!ram[0xc38] && b.dendeUsed == done);
        CHECK(hero_available(hero) == !!(ram[base]&64));
        CHECK(hero->hp == ram[base+3]+256u*ram[base+4]);
        CHECK(hero->ki == ram[base+5]+256u*ram[base+6]);
        CHECK(hero->maxHp == ram[base+10]+256u*ram[base+11]);
        CHECK(hero->maxKi == ram[base+12]+256u*ram[base+13]);
        CHECK(hero->level == ram[base+2] && hero->rating == ram[base+14]);
        for(unsigned i = 0; i < 3; i++) {
          CHECK(((hero->power>>(8*i))&255) == ram[base+7+i]);
          CHECK(((hero->experience>>(8*i))&255) == ram[base+15+i]);
        }
        if(done) break;
      }
      CHECK(b.hand.count == 5 && b.menu.step == CHOOSE_HERO && b.menu.cursor == 1);
      CHECK(b.menu.heroes[slot].ki == hero->ki && b.menu.heroes[slot].rating == hero->rating);
      CHECK(battle_confirm(&b,1) && !can_heal_with_dende(&b) && cancel_dende(&b));
      run(0x059768);
      b.phase = NEED_CARDS;
      BattleCard enemyCards[ENEMY_SLOTS] = {0};
      CHECK(begin_round(&b,&b.hand,enemyCards));
      CHECK(!ram[0xc38] && !b.dendeUsed);
      CHECK(battle_confirm(&b,1) && can_heal_with_dende(&b));
    }
}

static void test_battle_recovery(void) {
  BattleAssets assets;
  CHECK(load_battle_assets(&assets));
  const unsigned cards[] = {0,1,2,3,4,8};
  const unsigned paths[] = {0,1,2,7};
  for(unsigned p = 0; p < 4; p++) {
    unsigned path = paths[p];
    for(unsigned i = 0; i < 6; i++) {
      for(unsigned trial = 0; trial < 32; trial++) {
        unsigned level = trial&1 ? assets.growth[path].maximum : path == 7 ? 17 : 1;
        Hero hero;
        CHECK(create_hero(&hero, assets.growth, &assets.catalog, path, level));
        hero.hp = trial&2 ? 6 : 5;
        hero.ki = 1;
        hero.maxKi = trial&4 ? 260 : 30;
        unsigned base = 0xb40;
        source = path*65536+cards[i]*256+trial;
        memset(ram, 0, sizeof ram);
        memset(ram+0x4c00, 0, 3*GROWTH_PATHS);
        for(unsigned n = 0; n < 6*HAND_SIZE; n++) ram[0x143+n] = 1+n%5;
        ram[0xd7c] = cards[i];
        ram[0x748] = 64;
        ram[0x73b] = 0x80;
        ram[0x61] = ram[0x4f] = 1;
        ram[0xc36] = trial&16 ? 0x80 : 0;
        ram[base] = trial&8 ? 0xe0 : 0xc0;
        ram[base+1] = hero.type;
        ram[base+2] = level;
        ram[base+28] = path;
        ram[base+14] = hero.rating;
        write_point(base+3, (WorldPoint){hero.hp,hero.ki});
        write_point(base+10, (WorldPoint){hero.maxHp,hero.maxKi});
        for(unsigned n = 0; n < 3; n++) {
          ram[base+7+n] = hero.power>>(8*n);
          ram[base+15+n] = hero.experience>>(8*n);
        }
        BattleRecovery effect;
        CHECK(begin_battle_recovery(&effect, cards[i], &hero, assets.growth,
                                    (trial&8) || (!path && (trial&16))));
        run(0x01dc12);
        CHECK(ram[0x73c] == 1 && !!ram[0xd95] == effect.refillKi);
        CHECK(hero.maxHp == ram[base+10]+256u*ram[base+11]);
        CHECK(hero.maxKi == ram[base+12]+256u*ram[base+13]);
        CHECK(hero.rating == ram[base+14]);
        for(unsigned n = 0; n < 3; n++)
          CHECK(ram[base+7+n] == ((hero.power>>(8*n))&255));
        for(unsigned frame = 0; ; frame++) {
          CHECK(frame < 2048);
          run(0x01dc12);
          bool done = tick_recovery(&hero, effect.goal);
          CHECK(hero.hp == ram[base+3]+256u*ram[base+4]);
          CHECK(hero.ki == ram[base+5]+256u*ram[base+6]);
          CHECK(done == (ram[0x73c] == 2));
          if(done) break;
        }
        /* Skip the delay, then run card removal and any level scene. */
        ram[0x73c] = 3;
        ram[0x1b2] = 2;
        ram[0x100] = cards[i];
        ram[0x101] = 0xc8;
        ram[0x102] = 23;
        ram[0x103] = 0x44;
        ram[0xd7d] = 48;
        run(0x01dc12);
        CHECK(ram[0x1b2] == 1 && ram[0x100] == 23 && ram[0x101] == 0x44);
        if(ram[0x24] == 0x84) run(0x05c8c5);
        for(unsigned n = 0; n < 6*HAND_SIZE; n++) CHECK(ram[0x143+n] == 1+n%5);
        finish_battle_recovery(&hero, &effect);
        CHECK(hero.ki == ram[base+5]+256u*ram[base+6]);
        CHECK(hero.level == ram[base+2]);
        for(unsigned n = 0; n < 3; n++)
          CHECK(ram[base+15+n] == ((hero.experience>>(8*n))&255));
      }
    }
  }
}

static void test_inventory_shift(void) {
  for(unsigned count = 1; count <= SUPPORT_CAPACITY; count++)
    for(unsigned remove = 0; remove < count; remove++) {
      source = 32*count+remove;
      memset(ram,0,sizeof ram);
      SupportInventory bag = {.count=count};
      ram[0x1b2] = count;
      for(unsigned i = 0; i < count; i++) {
        unsigned type = i%2 ? CARD_PORUNGA : CARD_YAJIROBE;
        bag.cards[i] = (SupportCard){type,support_attributes[type]};
        ram[0x100+2*i] = type;
        ram[0x101+2*i] = bag.cards[i].attributes;
        if(type == CARD_PORUNGA) {
          bag.wishes[i] = wish_flags[i%WISH_COUNT];
          ram[0x2ba0+2*i] = bag.wishes[i];
          ram[0x2ba1+2*i] = 100;
        }
      }
      ram[0x100+2*remove] = ram[0x101+2*remove] = 0;
      run(0x01c639);
      CHECK(discard_support_card(&bag,remove) && bag.count == ram[0x1b2]);
      for(unsigned i = 0; i < SUPPORT_CAPACITY; i++) {
        CHECK(bag.cards[i].type == ram[0x100+2*i]);
        CHECK(bag.cards[i].attributes == ram[0x101+2*i]);
        CHECK(bag.wishes[i] == ram[0x2ba0+2*i]);
      }
    }
}

/* Composite the actual OAM generated by $1A:F11A in sprite priority
 * order. The portable renderer instead uses the named tile layouts. */
static void test_radar_display(void) {
  uint8_t raw[36*32], tiles[36][8][8];
  static uint8_t expected[240][256][3], actual[240][256][3];
  CHECK(unpack_graphics(rom+0x66be6,803,raw,sizeof raw) == sizeof raw);
  CHECK(interleave_tiles(raw,sizeof raw));
  for(unsigned i = 0; i < 36; i++) decode_tile_4bpp(raw+32*i,tiles[i]);
  RadarSignals marks = {.count=3,.points={{114,132},{144,129},{128,128}}};
  for(unsigned state = 0; state < 16; state++) {
    source = state;
    unsigned zoom = state%4;
    bool flash = state&4, pressed = state&8;
    memset(ram,0,sizeof ram);
    ram[0x133e] = 0x83;
    ram[0x133f] = zoom;
    ram[0x1341] = 12;
    ram[0x43] = pressed ? 128 : 0;
    ram[0x4f] = flash ? 1 : 9;
    for(unsigned i = 0; i < marks.count; i++) write_point(0x137b+4*i,marks.points[i]);
    ram[0x1387] = ram[0x1388] = 255;
    run(0x1af11a);
    unsigned size = ram[0x55]+256u*ram[0x56];
    CHECK(size == 4*(65+(flash ? marks.count : 0)));
    memset(expected,0,sizeof expected);
    memset(actual,0,sizeof actual);
    for(unsigned end = size; end; end -= 4) {
      const uint8_t *obj = ram+0x400+end-4;
      unsigned tile = obj[2]-192;
      CHECK(tile < 36);
      for(unsigned y = 0; y < 8; y++)
        for(unsigned x = 0; x < 8; x++) {
          unsigned ink = tiles[tile][obj[3]&128 ? 7-y : y][obj[3]&64 ? 7-x : x];
          if(!ink) continue;
          unsigned pos = 0xd789e - 28*zoom+2*ink;
          color_pixel(expected[obj[1]+y][obj[0]+x],rom[pos]+256u*rom[pos+1]);
        }
    }
    draw_radar(actual,marks,zoom,pressed,flash);
    CHECK(!memcmp(expected,actual,sizeof actual));
  }
}

static void test_radar(void) {
  unsigned comparisons = 0;
  for(unsigned map = 0; map < MAP_COUNT; map++)
    for(unsigned trial = 0; trial < 128; trial++) {
      source = map*128+trial;
      memset(ram,0,sizeof ram);
      RadarLocation at = {.map=map,.indoors=trial&1,.interior=trial&2,
        .player={trial*71%3072,trial*353%3072},.entrance={trial*83%2048,trial*421%2048},
        .story=(trial&4)|(trial&8 ? 64 : 0),.progress=trial&16 ? 2 : 0};
      at.roomLayout = trial%4 == 1 ? 51+trial/4%2 : 48;
      ram[0x1a0] = at.indoors ? at.roomLayout : map;
      ram[0x1a1] = at.indoors ? 128 : 0;
      if(at.indoors) {
        unsigned room = 0;
        while(room < BUILDING_COUNT && scenery_records[room].returnMap != map) room++;
        if(room == BUILDING_COUNT) continue;
        ram[0x1bd] = room;
      }
      ram[0x1e7] = at.interior ? 128 : 0;
      ram[0x173] = at.story;
      ram[0x183] = at.progress;
      write_point(0x1a2,at.player);
      write_point(0x1de,at.entrance);
      SupportInventory bag = {0};
      for(unsigned i = 0; i < 7; i++) {
        if(!(trial & (1u<<i))) continue;
        ram[0x100+2*bag.count] = CARD_ONE_STAR+i;
        bag.cards[bag.count++].type = CARD_ONE_STAR+i;
      }
      run(0x1af3fc);
      for(unsigned zoom = 0; zoom < 4; zoom++) {
        ram[0x133f] = zoom;
        run(0x1af25e);
        RadarSignals result = scan_radar(at,&bag,zoom);
        comparisons++;
        for(unsigned i = 0; i < result.count; i++)
          CHECK(same_point(0x137b+4*i,result.points[i]));
        CHECK(ram[0x137b+4*result.count] == 255 && ram[0x137c+4*result.count] == 255);
        CHECK(same_point(0x1a2,at.player));
      }
    }
  printf("Radar projection checks %u\n",comparisons);
}

static void test_flight_card(void) {
  for(unsigned slot = 0; slot < SUPPORT_CAPACITY; slot++)
    for(unsigned airborne = 0; airborne < 2; airborne++) {
      source = 2*slot+airborne;
      memset(ram,0,sizeof ram);
      ram[0x1b2] = SUPPORT_CAPACITY;
      for(unsigned i = 0; i < SUPPORT_CAPACITY; i++) {
        ram[0x100+2*i] = i == slot ? CARD_FLIGHT : CARD_BUBBLES;
        ram[0x101+2*i] = CARD_FIELD;
      }
      ram[0xd63] = slot/8;
      ram[0xc3f] = slot%8;
      ram[0x1bc] = 0x80 | airborne;
      ram[0x174] = 0x40;
      ram[0x1648] = 0x81;
      ram[0x1d8] = 42;
      ram[0x1d9] = 3;
      ram[0x1dc] = 0x32;
      ram[0x1dd] = 0xab;
      run(0x01eba1);
      CHECK(ram[0x1b2] == SUPPORT_CAPACITY-1 && !ram[0xd63]);
      for(unsigned i = 0; i < SUPPORT_CAPACITY-1; i++) CHECK(ram[0x100+2*i] == CARD_BUBBLES);
      CHECK(ram[0x174] == 0x40+airborne && ram[0x25] == 5);
      CHECK(ram[0x1648] == 0x80 && ram[0x1d8] == 72 && !ram[0x1d9]);
      run(0x03cf71);
      CHECK(ram[0x1648] == 0x81 && ram[0x1d8] == 42 && ram[0x1d9] == 3);
      CHECK(ram[0x1dc] == 0x32 && ram[0x1dd] == 0xab);
    }
}

static void test_tail_card(void) {
  const unsigned powers[] = {250,65535,240000,1677722,0xffffff};
  for(unsigned slot = 0; slot < ALLY_SLOTS; slot++)
    for(unsigned trial = 0; trial < 10; trial++) {
      source = slot*10+trial;
      memset(ram,0,sizeof ram);
      Encounter b = {.phase=ENTER_COMMANDS};
      Hero *h = &b.heroes[slot];
      unsigned base = 0xb00+32*slot;
      *h = (Hero){.active=true,.path=PATH_GOHAN,.type=trial%2 ? F_GOHAN66 : F_GOHAN,
                  .power=powers[trial/2]};
      ram[base] = 0x80;
      ram[base+1] = h->type;
      ram[base+28] = PATH_GOHAN;
      ram[0x61] = ram[0x1b2] = 1;
      ram[0x100] = CARD_TAIL;
      ram[0x101] = CARD_BATTLE;
      run(0x01a456);
      CHECK((ram[0x101]&CARD_LOCKED) && !can_use_tail(&b));
      h->hp = 50;
      ram[base] = 0xc0;
      ram[0x101] = CARD_BATTLE;
      run(0x01a456);
      CHECK(!(ram[0x101]&CARD_LOCKED) && use_tail(&b) && !use_tail(&b));
      ram[0x47] = 128;
      run(0x01eb54);
      CHECK(ram[0xc35] == 8);
      for(unsigned j = 0; j < 3; j++) ram[base+7+j] = h->power >> (8*j);
      run(0x05850f);
      CHECK(!ram[0xc35] && !ram[0x1b2] && ram[0x14e0] == 0x48 && ram[0x14e1] == 1);
      CHECK(ram[0x14c3]+256u*ram[0x14c4] == slot*32);
      ram[0x1420] = ram[0x1401];
      run(0x05d3d6);
      run_with_a(0x05a612,0x5a);
      b.phase = TAKING_TURNS;
      b.orders.ready = true;
      b.round.allies[slot].state = READY_TO_ACT;
      RandomStreams rng = {0};
      TurnResult turn;
      CHECK(play_turn(&b,&rng,(TurnInput){0},&turn) && turn.greatApe);
      CHECK(turn.basicAction == 0x5a);
      CHECK(turn.actor.slot == slot && b.round.allies[slot].state == READY_TO_ACT);
      CHECK(h->type == ram[0x1401] && h->power == ram[0x1407]+256u*ram[0x1408]+65536u*ram[0x1409]);
      ram[base+1] = h->type;
      run(0x05b5c4);
      CHECK(ram[base+1] == b.tail.originalType);
    }
}

static void test_cargo_return(void) {
  BattleAssets assets;
  CHECK(load_battle_assets(&assets));
  FieldParty party = {0};
  memset(ram,0,sizeof ram);
  for(unsigned i = 0; i < 8; i++) {
    CHECK(!cargo_can_return(&party,9,8));
    CHECK(create_hero(&party.heroes[i],assets.growth,&assets.catalog,i,i == PATH_VEGETA ? 17 : 1));
    ram[0xb00+32*i] = 0xc0;
    ram[0xb01+32*i] = party.heroes[i].type;
  }
  party.heroes[8] = cargo_guest();
  party.heroes[8].hp = 1;
  ram[0xc00] = 0xc0;
  ram[0xc01] = F_CARGO;
  ram[0xc03] = 1;
  ram[0xc1c] = PATH_GUEST;
  ram[0xc40] = 9;
  ram[0x1b2] = 1;
  ram[0x100] = CARD_VEGETA;
  ram[0x101] = CARD_BATTLE;
  ram[0x1a0] = 9;
  ram[0x170] = 8;
  ram[0x1bb] = 8;
  Encounter b = {.phase=ENTER_COMMANDS,.rules=battle_rules(&assets),.startingAllies=9};
  b.menu.step = CHOOSE_HERO;
  memcpy(b.heroes,party.heroes,sizeof b.heroes);
  CHECK(!cargo_can_return(&party,8,8) && !cargo_can_return(&party,9,0));
  CHECK(!call_vegeta(&b));
  b.cargoCanReturn = cargo_can_return(&party,9,8);
  b.heroes[8] = party.heroes[0];
  CHECK(!call_vegeta(&b));
  b.heroes[8] = party.heroes[8];
  run(0x01ea9e);
  CHECK(ram[0xc01] == F_VEGETA74 && ram[0xd9b] == 0x80);
  CHECK(call_vegeta(&b) && !can_call_vegeta(&b));
  CHECK(b.heroes[8].type == ram[0xc01] && b.startingAllies == ram[0xc40]);
  run(0x01f802);
  CHECK(ram[0xd9b] == 0x40);
  run(0x06e942);
  CHECK(ram[0xc01] == F_CARGO && !ram[0xd9b]);
  for(unsigned i = 0; i < 3; i++) {
    Encounter battle = b;
    battle.phase = i == 0 ? VICTORY : i == 1 ? PARTY_ESCAPED : ENEMY_FLED;
    FieldParty result = party;
    RandomStreams rng = {0};
    CHECK(return_to_field(&battle,&result,&assets.deck,&rng,0));
    CHECK(story_party_count(&result) == 8);
    for(unsigned j = 0; j < 8; j++) CHECK(result.heroes[j].type == party.heroes[j].type);
    const Hero *cargo = &result.heroes[8];
    CHECK(cargo->active && cargo->type == ram[0xc01] && cargo->path == ram[0xc1c]);
    CHECK(cargo->hp == ram[0xc03] && cargo->maxHp == ram[0xc0a]);
    CHECK(cargo->ki == ram[0xc05] && cargo->maxKi == ram[0xc0c] && cargo->rating == ram[0xc0e]);
  }
}

static void test_vegeta_card(void) {
  BattleAssets assets;
  CHECK(load_battle_assets(&assets));
  for(unsigned mask = 0; mask < 1u<<ALLY_SLOTS; mask++) {
    source = mask;
    memset(ram,0,sizeof ram);
    Encounter b = {.phase=ENTER_COMMANDS,.rules=battle_rules(&assets)};
    b.menu.step = CHOOSE_HERO;
    for(unsigned i = 0; i < ALLY_SLOTS; i++) {
      if(!(mask & (1u<<i))) continue;
      b.heroes[i] = (Hero){.active=true,.type=F_GOKU,.hp=i%2};
      ram[0xb00+32*i] = i%2 ? 0xc0 : 0x80;
      ram[0xb01+32*i] = F_GOKU;
      if(i%2) b.startingAllies++;
    }
    ram[0xc40] = b.startingAllies;
    ram[0xc35] = 0x40;
    ram[0x1b2] = 3;
    ram[0x100] = ram[0x102] = CARD_VEGETA;
    ram[0x104] = CARD_YAJIROBE;
    ram[0x101] = ram[0x103] = ram[0x105] = CARD_BATTLE;
    run(0x01ea9e);
    CHECK(ram[0xc35] == 0x44 && ram[0x1b2] == 2 && ram[0x104] == 0);
    CHECK(ram[0x100] == CARD_VEGETA && ram[0x102] == CARD_YAJIROBE);
    ram[0x61] = 1;
    run(0x01a456);
    CHECK((ram[0x101]&CARD_LOCKED) && (ram[0x103]&CARD_LOCKED));
    if(mask == (1u<<ALLY_SLOTS)-1) {
      /* Rev 1 overwrites the ninth member in a completely full party. */
      CHECK(ram[0xc01] == F_VEGETA74);
      CHECK(!can_call_vegeta(&b) && !call_vegeta(&b) && b.heroes[8].type == F_GOKU);
      continue;
    }
    CHECK(can_call_vegeta(&b) && call_vegeta(&b) && !call_vegeta(&b));
    CHECK(b.startingAllies == ram[0xc40]);
    for(unsigned i = 0; i < ALLY_SLOTS; i++) {
      const Hero *hero = &b.heroes[i];
      const uint8_t *p = ram+0xb00+32*i;
      CHECK(hero->active == !!(p[0]&128) && hero->type == p[1]);
      if(hero->type != F_VEGETA74) continue;
      CHECK(hero->level == p[2] && hero->path == p[28] && hero->rating == p[14]);
      CHECK(hero->hp == p[3]+256u*p[4] && hero->maxHp == p[10]+256u*p[11]);
      CHECK(hero->ki == p[5]+256u*p[6] && hero->maxKi == p[12]+256u*p[13]);
      CHECK(hero->power == p[7]+256u*p[8]+65536u*p[9] && !hero->experience);
      CHECK(b.menu.heroes[i].available && b.menu.heroes[i].school == p[27]);
      CHECK(b.menu.heroes[i].moves == &assets.moves[F_VEGETA74]);
      CHECK(assets.types[hero->type].defense == p[23]);
    }
  }
}

static void test_yajirobe(void) {
  BattleAssets assets;
  CHECK(load_battle_assets(&assets));
  for(unsigned column = 0; column < ENEMY_SLOTS; column++)
    for(unsigned trial = 0; trial < 128; trial++) {
      source = column*128+trial;
      memset(ram,0,sizeof ram);
      Encounter b = {.phase=ENTER_COMMANDS,.rules=battle_rules(&assets)};
      CHECK(!call_yajirobe(&b,column));
      unsigned slot = enemy_at_column(column);
      b.enemies.slots[slot].present = true;
      ram[0xd62] = column;
      ram[0x47] = 128;
      ram[0x73c] = 1;
      run(0x01ea70);
      CHECK(call_yajirobe(&b,column) && ram[0xc35] == 0x40);
      CHECK(ram[0xc73] == b.yajirobe.target*32);
      CHECK(!call_yajirobe(&b,column) && b.yajirobe.target == slot);
      RandomStreams rng = {trial*397u,65535-trial*241u};
      write_point(0x2f,(WorldPoint){rng.first,rng.second});
      run(0x1d8b46);
      b.phase = TAKING_TURNS;
      CHECK(prepare_round_moves(&b,&rng));
      CHECK(b.yajirobe.card.attack == ram[0x14d8] && b.yajirobe.card.defense == ram[0x14d9]);
      CHECK(b.yajirobe.card.suit == ram[0x14da]);
      CHECK(rng.first == ram[0x2f]+256u*ram[0x30] && rng.second == ram[0x31]+256u*ram[0x32]);
      /* If the original target fell, the scan advances through slot order. */
      b.enemies.slots[slot].present = false;
      unsigned live = (slot+trial)%ENEMY_SLOTS;
      b.enemies.slots[live] = (Enemy){.present=true,.hp=5000,.maxHp=5000,.power=400,
                                     .card={2,5,1},.defense=14};
      b.enemies.count = 1;
      ram[0xe00+32*live] = 0xc0;
      ram[0x04] = 1;
      ram[0x03] = trial&1;
      unsigned base = ram[3] ? 0xe14 : 0xb14;
      b.heroes[0] = (Hero){.active=true,.type=F_GOKU,.hp=5000,.maxHp=5000,.power=400};
      b.round.allies[0].state = ALREADY_ACTED;
      Initiative *actor = ram[3] ? &b.round.enemies[live] : &b.round.allies[0];
      actor->state = READY_TO_ACT;
      TurnSide side = ram[3] ? ENEMY_TURN : ALLY_TURN;
      for(unsigned rank = 8; rank > b.yajirobe.card.attack; rank--) {
        ram[base] = rank;
        run(0x1d8b7c);
        CHECK(ram[0x14d8] && !ram[0x1401]);
        actor->card = (BattleCard){rank,5,1};
        Encounter faster = b;
        RandomStreams copy = rng;
        TurnResult regular;
        CHECK(play_turn(&faster,&copy,(TurnInput){.blockReactions=true},&regular));
        CHECK(regular.actor.side == side && faster.yajirobe.pending);
      }
      actor->card = (BattleCard){b.yajirobe.card.attack,8,1};
      ram[base] = b.yajirobe.card.attack;
      run(0x05ad9d);
      TurnResult out;
      CHECK(play_turn(&b,&rng,(TurnInput){0},&out));
      CHECK(out.actor.side == ASSIST_TURN && !b.yajirobe.pending && !ram[0x14d8]);
      CHECK(actor->state == READY_TO_ACT);
      CHECK(out.target == live && out.target*32 == ram[0x14c5]);
      CHECK(out.attackerType == ram[0x1401] && out.accuracy.attacker.power == ram[0x1407]+256u*ram[0x1408]);
      CHECK(out.accuracy.attacker.school == ram[0x141b] && out.move.strength == ram[0x141e]);
      CHECK(out.move.parameter == ram[0x141d] && ram[0x1418] == 128+slot);
      CHECK(!ram[0x1b2]);
    }
}

static void test_piccolo_card(void) {
  BattleAssets assets;
  CHECK(load_battle_assets(&assets));
  for(unsigned mask = 1; mask < 1u<<ENEMY_SLOTS; mask++)
    for(unsigned start = 0; start < ENEMY_SLOTS; start++) {
      source = mask*ENEMY_SLOTS+start;
      memset(ram,0,sizeof ram);
      Encounter b = {.phase=ENTER_COMMANDS,.rules={.moves=assets.moves}};
      for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
        unsigned base = 0xe00+32*i;
        bool present = mask & (1u<<i);
        b.enemies.slots[i] = (Enemy){.present=present,.school=i%2,.card={8-i,3+i,5}};
        b.round.enemies[i].card = b.enemies.slots[i].card;
        b.enemyCycleStart[i] = 3;
        b.plans[i] = (EnemyCommand){.moveIndex=1,.nextPosition=4};
        ram[base] = present ? 0xc0 : 0;
        ram[base+19] = b.enemyCycleStart[i];
        ram[base+27] = b.enemies.slots[i].school;
        ram[base+20] = 8-i;
        ram[base+21] = 3+i;
        ram[base+22] = 5;
      }
      ram[0xd62] = start;
      ram[0x73c] = 1;
      ram[0x47] = 0x80;
      run(0x01ed2e);
      CHECK(ram[0x73c] == 2);
      for(unsigned tick = 0; tick < PICCOLO_DELAY; tick++) run(0x01ed2e);
      CHECK(ram[0x73c] == 3);
      unsigned column = start;
      while(!b.enemies.slots[enemy_at_column(column)].present) {
        CHECK(!play_piccolo_card(&b,column));
        column = (column+1)%ENEMY_SLOTS;
      }
      CHECK(play_piccolo_card(&b,column));
      for(unsigned tick = 0; tick < PICCOLO_DELAY; tick++) run(0x01ed2e);
      CHECK(ram[0xd62] == column && ram[0x73c] == 4);
      run(0x038f5f); /* Choose actual commands after applying Piccolo. */
      for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
        BattleCard card = b.enemies.slots[i].card;
        const uint8_t *p = ram+0xe14+32*i;
        CHECK(card.attack == p[0] && card.defense == p[1] && card.suit == p[2]);
        CHECK(!memcmp(&card,&b.round.enemies[i].card,sizeof card));
        bool hit = i == enemy_at_column(column);
        CHECK(b.plans[i].moveIndex == !hit && b.plans[i].nextPosition == (hit ? 3 : 4));
        if(hit) {
          CHECK(b.plans[i].moveIndex == ram[0xe12+32*i]);
          CHECK(b.plans[i].nextPosition == ram[0xe13+32*i]);
          CHECK(b.plans[i].autoTarget == !!(ram[0xe18+32*i]&8));
        }
      }
    }
}

static void test_porunga(void) {
  BattleAssets assets;
  CHECK(load_battle_assets(&assets));
  static const unsigned hp[] = {0,8,9,10,14,16,17,33,76,99,128,555};
  for(unsigned wish = 0; wish < WISH_COUNT; wish++)
    for(unsigned trial = 0; trial < 36; trial++) {
      memset(ram,0,sizeof ram);
      source = 0xf000 + wish*256+trial;
      unsigned slot = trial%ALLY_SLOTS, base = 0xb00+32*slot;
      Encounter b = {.phase=ENTER_COMMANDS,.rules={.growth=assets.growth}};
      Hero *hero = &b.heroes[slot];
      unsigned path = trial%8;
      CHECK(create_hero(hero,assets.growth,&assets.catalog,path,path == 7 ? 17 : 1));
      ram[base] = 0xc0;
      ram[base+1] = hero->type;
      ram[base+2] = hero->level;
      ram[base+28] = path;
      write_point(base+3,(WorldPoint){hero->hp,hero->ki});
      write_point(base+10,(WorldPoint){hero->maxHp,hero->maxKi});
      for(unsigned n = 0; n < 3; n++) ram[base+7+n] = hero->power>>(8*n);
      b.hand.count = HAND_SIZE;
      for(unsigned i = 0; i < HAND_SIZE; i++) {
        b.hand.cards[i] = (BattleCard){2,4,1};
        ram[0x143+6*i] = 2;
        ram[0x144+6*i] = 4;
        ram[0x145+6*i] = 1;
      }
      for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
        unsigned health = hp[(trial+i)%12];
        b.enemies.slots[i] = (Enemy){.present=!!health,.hp=health};
        ram[0xe00+32*i] = health ? 0xc0 : 0;
        write_point(0xe03+32*i,(WorldPoint){health,0});
      }
      ram[0xd7c] = CARD_PORUNGA;
      ram[0x61] = ram[0x4f] = 1;
      ram[0x73b] = 0x80;
      ram[0x73c] = wish == WISH_HAND ? 1 : wish == WISH_LEVEL ? 7 : 9;
      ram[0x2ba1] = 150;
      WishEffect effect;
      CHECK(begin_wish(&effect,&b,wish,slot));
      if(wish == WISH_LEVEL) {
        ram[0xd62] = slot;
        ram[0x47] = 0x80;
        run(0x01dc12);
        CHECK(ram[0x73c] == 8 && hero->level == ram[base+2]);
        for(unsigned n = 0; n < 3; n++) CHECK(ram[base+7+n] == ((hero->power>>(8*n))&255));
        CHECK(hero->rating == ram[base+14]);
        for(unsigned n = 0; n < 3; n++)
          CHECK(ram[base+15+n] == ((hero->experience>>(8*n))&255));
      }
      for(unsigned tick = 0; ; tick++) {
        CHECK(tick < 18000);
        run(0x01dbdc);
        bool done = tick_wish(&effect,&b);
        if(wish == WISH_HAND) {
          for(unsigned i = 0; i < HAND_SIZE; i++) {
            const BattleCard *card = &b.hand.cards[i];
            CHECK(card->attack == ram[0x143+6*i] && card->defense == ram[0x144+6*i]);
            CHECK(card->suit == ram[0x145+6*i]);
          }
          if(ram[0x73c] == 3) ram[0x73c] = 4; /* Skip the final display delay. */
        } else if(wish == WISH_LEVEL) {
          CHECK(hero->maxHp == ram[base+10]+256u*ram[base+11]);
          CHECK(hero->maxKi == ram[base+12]+256u*ram[base+13]);
          for(unsigned n = 0; n < 3; n++) CHECK(ram[base+7+n] == ((hero->power>>(8*n))&255));
        } else {
          for(unsigned i = 0; i < ENEMY_SLOTS; i++)
            CHECK(!b.enemies.slots[i].present || b.enemies.slots[i].hp == ram[0xe03+32*i]+256u*ram[0xe04+32*i]);
        }
        CHECK(done == (ram[0x73c] == 4));
        if(done) break;
      }
      CHECK(ram[0x2ba0] == wish_flags[wish] && ram[0x2ba1] == 100);
    }

  /* One step documents why the portable counter departs from Rev 1.
   * Running the original to completion at 1 HP would hang the test. */
  memset(ram,0,sizeof ram);
  ram[0xd7c] = CARD_PORUNGA;
  ram[0x61] = ram[0x4f] = 1;
  ram[0x73b] = 0x80;
  ram[0x73c] = 10;
  ram[0xe00] = 0xc0;
  ram[0xe03] = ram[0x740] = 1;
  run(0x01dbdc);
  CHECK(ram[0xe03]+256u*ram[0xe04] == 65529);
  Encounter weak = {.phase=ENTER_COMMANDS};
  weak.enemies.slots[0] = (Enemy){.present=true,.hp=1};
  WishEffect drain;
  CHECK(begin_wish(&drain,&weak,WISH_ENEMIES,0));
  for(unsigned i = 0; i < 33*ENEMY_SLOTS; i++)
    CHECK(tick_wish(&drain,&weak) == (i+1 == 33*ENEMY_SLOTS));
  CHECK(weak.enemies.slots[0].hp == 1);
}

static void test_shenron(void) {
  BattleAssets assets;
  CHECK(load_battle_assets(&assets));
  static const unsigned paths[] = {0,1,2,7};
  for(unsigned order = 0; order < 4; order++)
    for(unsigned trial = 0; trial < 256; trial++) {
      Hero heroes[ALLY_SLOTS] = {0};
      bool fighting = trial & 1;
      unsigned boosted = trial&32 ? 2 : 0;
      source = 256*order+trial;
      memset(ram,0,sizeof ram);
      ram[0xd7c] = CARD_SHENRON;
      ram[0x1bb] = 4;
      ram[0x61] = fighting;
      ram[0x73b] = 128;
      ram[0x4f] = 1;
      for(unsigned i = 0; i < 4; i++) {
        unsigned path = paths[(order+i)%4], base = 0xb00+32*i;
        Hero *hero = &heroes[i];
        unsigned level = trial&128 ? assets.growth[path].maximum : (path == 7 ? 17 : 1);
        CHECK(create_hero(hero,assets.growth,&assets.catalog,path,level));
        hero->hp = trial & (2u<<i) ? 5 : hero->maxHp;
        if(trial&64) hero->ki = 1;
        ram[base] = boosted & (1u<<i) ? 0xe0 : 0xc0;
        ram[base+1] = hero->type;
        ram[base+2] = hero->level;
        ram[base+14] = hero->rating;
        ram[base+28] = path;
        write_point(base+3,(WorldPoint){hero->hp,hero->ki});
        write_point(base+10,(WorldPoint){hero->maxHp,hero->maxKi});
        for(unsigned n = 0; n < 3; n++) {
          ram[base+7+n] = hero->power>>(8*n);
          ram[base+15+n] = hero->experience>>(8*n);
        }
      }
      PartyRecovery effect;
      CHECK(begin_shenron(&effect,heroes,fighting ? assets.growth : NULL,boosted));
      run(0x01dc12);
      CHECK(ram[0x73c] == 1 && !!effect.count == !!ram[0xd95]);
      for(unsigned frame = 0; ; frame++) {
        CHECK(frame < 2048 && ram[0xd62] == effect.slot);
        unsigned base = 0xb00+32*effect.slot;
        Hero *hero = &heroes[effect.slot];
        run(0x01dc12);
        bool done = tick_shenron(&effect,heroes);
        CHECK(hero->hp == ram[base+3]+256u*ram[base+4]);
        CHECK(hero->ki == ram[base+5]+256u*ram[base+6]);
        if(ram[0x73c] != 2) { CHECK(!done); continue; }
        ram[0x73c] = 3; /* Skip the wait between portraits. */
        run(0x01dc12);
        CHECK((done || effect.awarding) == (ram[0x73c] == 5));
        if(done || effect.awarding) break;
        CHECK(ram[0x73c] == 4);
        run(0x01dc12);
        CHECK(ram[0x73c] == 1);
      }
      ram[0x1b2] = 2;
      ram[0x100] = CARD_SHENRON;
      ram[0x101] = support_attributes[CARD_SHENRON];
      ram[0x102] = CARD_DRAGON_RADAR;
      ram[0x103] = support_attributes[CARD_DRAGON_RADAR];
      ram[0xd7d] = 48;
      run(0x01dc12);
      CHECK(ram[0x1b2] == 1 && ram[0x100] == CARD_DRAGON_RADAR);
      if(ram[0x24] == 0x84) {
        for(unsigned i = 0; i < 3 && ram[0xd92+i] != 255; i++) {
          CHECK(effect.awarding && effect.slot*16 == ram[0xd92+i]);
          ram[0x748] = 2*ram[0xd92+i];
          run(0x05c8c5);
          CHECK(tick_shenron(&effect,heroes) == (i+1 == effect.count));
          for(unsigned j = 0; j < 4; j++) CHECK(heroes[j].level == ram[0xb02+32*j]);
        }
      }
      CHECK(!effect.awarding);
      if(effect.count) CHECK(tick_shenron(&effect,heroes));
      for(unsigned i = 0; i < 4; i++) {
        unsigned base = 0xb00+32*i;
        const Hero *hero = &heroes[i];
        CHECK(hero->level == ram[base+2] && hero->rating == ram[base+14]);
        CHECK(hero->maxHp == ram[base+10]+256u*ram[base+11]);
        CHECK(hero->maxKi == ram[base+12]+256u*ram[base+13]);
        for(unsigned n = 0; n < 3; n++) {
          CHECK(ram[base+7+n] == ((hero->power>>(8*n))&255));
          CHECK(ram[base+15+n] == ((hero->experience>>(8*n))&255));
        }
      }
    }
}

static void test_hand_items(void) {
  BattleAssets assets;
  CHECK(load_battle_assets(&assets));
  for(unsigned type = 0; type < SUPPORT_TYPES; type++) {
    if(!changes_hand(type)) continue;
    for(unsigned trial = 0; trial < 80; trial++) {
      source = type*256+trial;
      memset(ram, 0, sizeof ram);
      unsigned slot = affects_whole_hand(type) ? 0 : trial%HAND_SIZE;
      ram[0x73b] = 128;
      ram[0xd7c] = type;
      ram[0xd62] = slot;
      ram[0xd66] = 0x1d;
      ram[0x61] = trial&1;
      ram[0x51] = trial;
      RandomStreams rng = {trial*817u,65535-trial*661u};
      write_point(0x2f, (WorldPoint){rng.first,rng.second});
      PlayerHand hand = {.count=HAND_SIZE};
      for(unsigned i = 0; i < HAND_SIZE; i++) {
        uint8_t *p = ram+0x143+6*i;
        p[0] = 1+(trial+i)%8;
        p[1] = 1+(trial+2*i)%8;
        p[2] = (trial+3*i)%7;
        if(type == CARD_GOKU && trial%4 == 0 && i == slot) {
          p[0] = p[1] = 8;
          p[2] = 7;
        }
        hand.cards[i] = (BattleCard){p[0],p[1],p[2]};
      }
      if(!can_change_hand(&hand, type, slot)) {
        run(0x01dbdc);
        CHECK(!ram[0x73b] && ram[0xd68] == 10);
        continue;
      }
      HandChange change = {.type=type,.slot=slot};
      for(unsigned frame = 0; ; frame++) {
        CHECK(frame < 640);
        run(0x01dbdc);
        bool done = tick_hand_change(&change, &hand, &assets.deck, &rng, trial);
        CHECK(done == (ram[0x73c] == (type == REDRAW_CARD ? 4 : 2)));
        CHECK(rng.first == ram[0x2f]+256u*ram[0x30]);
        CHECK(rng.second == ram[0x31]+256u*ram[0x32]);
        for(unsigned i = 0; i < HAND_SIZE; i++) {
          const uint8_t *p = ram+0x143+6*i;
          BattleCard card = hand.cards[i];
          CHECK(hand_card_hidden(&change, i) == !!(ram[0x140+6*i]&64));
          CHECK(p[0] == card.attack && p[1] == card.defense && p[2] == card.suit);
        }
        if(done) break;
      }
    }
  }
}

static void test_shops(void) {
  CardShop shop;
  unsigned shops = 0, listings = 0;
  for(unsigned building = 0; building < 160; building++) {
    source = building;
    if(!load_card_shop(&shop, building)) continue;
    shops++;
    memset(ram, 0, sizeof ram);
    ram[0x1bd] = building;
    run(0x0397c5);
    CHECK(shop.stock.count == ram[0x2261]);
    for(unsigned i = 0; i < shop.stock.count; i++) {
      SupportCard card = shop.stock.cards[i];
      CHECK(card.type == ram[0x2220+2*i] && card.attributes == ram[0x2221+2*i]);
      listings++;
      unsigned price = shop.price[card.type];
      for(unsigned trial = 0; trial < 4; trial++) {
        memset(ram, 0, 8192);
        SupportInventory bag = {.count=trial == 3 ? 24 : trial == 2 ? 23 : 0};
        DialogueState state = {.inventory=&bag, .balance=trial == 2 ? 999 : trial == 1 ? price : price-1};
        ram[0x1b2] = bag.count;
        ram[0x1b4] = state.balance;
        ram[0x1b5] = state.balance >> 8;
        ram[0xd7c] = card.type;
        ram[0xc3f] = i;
        run(0x03a914);
        TradeResult result = buy_card(&state, &shop, i);
        CHECK(result == ram[0x72c]);
        CHECK(state.balance == ram[0x1b4]+256u*ram[0x1b5]);
        CHECK(bag.count == ram[0x1b2]);
        if(result != NO_CARD_SPACE) {
          uint8_t digits[3];
          shop_price_digits(digits, price);
          CHECK(!memcmp(digits, ram+0x1610, sizeof digits));
        }
        if(result == BOUGHT_CARD) {
          CHECK(bag.cards[bag.count-1].type == ram[0xfe + 2*bag.count]);
          CHECK(bag.cards[bag.count-1].attributes == ram[0xff+2*bag.count]);
        }
      }
    }
  }
  CHECK(shops == 34 && listings == 330);
  for(unsigned type = 0; type < SUPPORT_TYPES; type++) {
    source = type;
    for(unsigned trial = 0; trial < 4; trial++) {
      memset(ram, 0, sizeof ram);
      SupportInventory bag = {.count=trial ? 5 : 1};
      DialogueState state = {.inventory=&bag, .balance=trial == 2 ? 998 : 0};
      unsigned slot = trial == 3 ? 4 : trial ? 2 : 0;
      for(unsigned i = 0; i < bag.count; i++) {
        unsigned id = i == slot ? type : i;
        bag.cards[i] = (SupportCard){id,support_attributes[id]};
        ram[0x100+2*i] = ram[0x2220+2*i] = id;
        ram[0x101+2*i] = ram[0x2221+2*i] = bag.cards[i].attributes;
      }
      ram[0x1b2] = ram[0x2261] = bag.count;
      ram[0x1b4] = state.balance;
      ram[0x1b5] = state.balance >> 8;
      ram[0xd7c] = type;
      ram[0xc3f] = ram[0xd62] = slot;
      run(0x03a758);
      TradeResult result = sell_card(&state, &shop, slot);
      CHECK(result == ram[0x72c]);
      CHECK(state.balance == ram[0x1b4]+256u*ram[0x1b5]);
      CHECK(bag.count == ram[0x1b2]);
      /* The original defers closing the gap until the next prompt.
       * Run that confirmation before comparing the compacted slots. */
      if(result == SOLD_CARD) run(0x03a899);
      for(unsigned i = 0; i < bag.count; i++) {
        CHECK(bag.cards[i].type == ram[0x100+2*i]);
        CHECK(bag.cards[i].attributes == ram[0x101+2*i]);
      }
    }
  }
}

static void test_shop_cursor(void) {
  for(unsigned count = 1; count <= SUPPORT_CAPACITY; count++) {
    for(unsigned slot = 0; slot < count; slot++) {
      for(unsigned pad = 0; pad < 16; pad++) {
        source = count*65536 + slot*256 + pad;
        ram[0x2261] = count;
        ram[0xc3f] = slot;
        ram[0xd62] = slot%6;
        ram[0xd63] = slot/6;
        ram[0x48] = pad;
        memset(ram+0x1309,0,8);
        run(0x03aa92);
        CHECK(ram[0x1309] == (pad ? CUE_MOVE : CUE_SILENT));
        unsigned pressed = (pad&1 ? 1u<<PAD_RIGHT : 0) | (pad&2 ? 1u<<PAD_LEFT : 0) |
                           (pad&4 ? 1u<<PAD_DOWN : 0) | (pad&8 ? 1u<<PAD_UP : 0);
        CHECK(move_shop_cursor(slot, count, pressed) == ram[0xd62]+6u*ram[0xd63]);
      }
    }
  }
}

/* The reserve list at $7E:2AA0 is independent of the battery order.
 * Exercise every pattern of survivors, with gaps and reversed paths. */
static void test_reserve_order(void) {
  for(source = 0; source < (1u << ALLY_SLOTS); source++) {
    memset(ram,0,0x2b20);
    FieldParty party = {0};
    ram[0x190] = 0x55;
    for(unsigned i = 0; i < ALLY_SLOTS; i++) {
      unsigned path = ALLY_SLOTS-1-i;
      bool alive = (source >> i) & 1;
      if(!alive && i%2) continue;
      party.heroes[i] = (Hero){.active=true,.path=path,.hp=alive ? 40+i : 0};
      uint8_t *hero = ram+0xb00+32*i;
      hero[0] = alive ? 0xc0 : 0x80;
      hero[3] = party.heroes[i].hp;
      hero[28] = path;
    }
    CHECK(snapshot_party(&party,false));
    run(0x03e419);
    run(0x03e514);
    CHECK(!memcmp(ram+0x2aa0,party.previousOrder,party.previousCount));
    CHECK(ram[0x2aa0+party.previousCount] == 0xff);
    memset(ram+0xb00,0,32*ALLY_SLOTS);
    run(0x03e539);
    CHECK(ram[0x190] == 0x55);
    for(unsigned i = 0; i < ALLY_SLOTS; i++) {
      const uint8_t *hero = ram+0xb00+32*i;
      if(i >= party.previousCount) CHECK(!hero[0]);
      else {
        const Hero *saved = &party.saved[party.previousOrder[i]];
        CHECK(hero[0] == 0xc0 && hero[28] == saved->path && hero[3] == saved->hp);
      }
    }
  }
  /* The first sparring opponent is a full record in a different bank. */
  for(source = 0; source < GROWTH_PATHS; source++) {
    uint8_t *hero = ram+0x2800+32*source;
    for(unsigned i = 0; i < 32; i++) hero[i] = source*17+i;
    run_with_a(0x03e490,source);
    CHECK(!memcmp(ram+0x2b00,hero,32));
  }
}

static void test_ki_party(void) {
  for(unsigned slot = 0; slot < ALLY_SLOTS; slot++) {
    for(unsigned path = 0; path < 8; path++) {
      for(unsigned mask = 0; mask < 256; mask++) {
        source = slot*65536 + path*256 + mask;
        memset(ram, 0, 0x2a00);
        FieldParty party = {0};
        unsigned other = 0;
        for(unsigned i = 0; i < ALLY_SLOTS; i++) {
          unsigned id = path;
          bool alive = true;
          if(i != slot) {
            alive = (mask >> other) & 1;
            id = other + (other >= path);
            other++;
            if(!alive && i%2) continue;
          }
          Hero hero = {.active=true,.path=id,.hp=alive ? 100+i : 0,.ki=10+i};
          party.heroes[i] = hero;
          uint8_t *record = ram + 0xb00 + 32*i;
          record[0] = alive ? 192 : 128;
          record[3] = hero.hp;
          record[5] = hero.ki;
          record[28] = id;
        }
        ram[0x7b9] = 32*slot;
        ram[0x7ba] = (32*slot)>>8;
        ram[0x1d6] = 0x60;
        run(0x03ce92);
        CHECK(begin_ki_training(&party, slot));
        CHECK(party.heroes[0].path == ram[0xb1c] && party.heroes[0].hp == ram[0xb03]);
        for(unsigned i = 1; i < ALLY_SLOTS; i++)
          CHECK(!party.heroes[i].active && !ram[0xb00+32*i]);
        CHECK(!memcmp(party.previousOrder, ram+0x190, party.previousCount));
        CHECK(ram[0x190+party.previousCount] == 255);
        for(unsigned i = 0; i < ALLY_SLOTS; i++)
          CHECK(party.saved[i].hp == ram[0x2803+32*i] && party.saved[i].ki == ram[0x2805+32*i]);
        party.heroes[0].ki = ram[0xb05] = 37;
        run(0x03a6cb);
        CHECK(finish_ki_training(&party));
        for(unsigned i = 0; i < ALLY_SLOTS; i++) {
          const Hero *hero = &party.heroes[i];
          const uint8_t *record = ram + 0xb00 + 32*i;
          CHECK(hero->active == !!record[0] && hero->path == record[28]);
          CHECK(hero->hp == record[3] && hero->ki == record[5]);
        }
      }
    }
  }
}

static void test_training_menu(void) {
  for(unsigned start = 0; start < ALLY_SLOTS; start++) {
    for(unsigned buttons = 0; buttons < 64; buttons++) {
      unsigned pressed = (buttons&1 ? 1u<<PAD_RIGHT : 0) | (buttons&2 ? 1u<<PAD_LEFT : 0) |
                         (buttons&4 ? 1u<<PAD_DOWN : 0) | (buttons&8 ? 1u<<PAD_UP : 0) |
                         (buttons&16 ? 1u<<PAD_A : 0) | (buttons&32 ? 1u<<PAD_B : 0);
      for(unsigned variant = 0; variant < 5; variant++) {
        source = start*65536 + buttons*256 + variant;
        memset(ram, 0, 8192);
        ram[0x4f] = 1;
        ram[0x47] = buttons&16 ? 128 : 0;
        ram[0x48] = (buttons&15) | (buttons&32 ? 128 : 0);
        ram[0x1d6] = 64;
        Hero heroes[ALLY_SLOTS] = {0};
        DialogueState state = {.heroes=heroes,.trainingAccess=64};
        if(!variant) {
          if(start > 1) continue;
          unsigned row = ram[0x734] = start;
          ram[0x7b0] = 1;
          heroes[0] = (Hero){.active=true,.hp=1,.level=21};
          ram[0xb00] = 192;
          ram[0xb02] = 21;
          run(0x03a3f3);
          uint16_t script = choose_training(&state, &row, pressed);
          if(ram[0x7b0] == 1) CHECK(script == NO_DIALOGUE);
          else {
            CHECK(ram[0x7b0] == 2 || ram[0x7b0] == 5 || ram[0x7b0] == 7);
            run(ram[0x7b0] == 2 ? 0x03a421 : ram[0x7b0] == 5 ? 0x03a578 : 0x03a6ba);
            CHECK(script == ram[0x72c]+256u*ram[0x72d]);
          }
          CHECK(row == ram[0x734] && state.stake == ram[0x10c6]);
        } else {
          unsigned slot = start;
          ram[0x734] = start%3;
          ram[0x735] = start/3;
          ram[0x7b0] = 4;
          for(unsigned i = 0; i < ALLY_SLOTS; i++) {
            heroes[i] = (Hero){.active=variant!=1,.hp=variant>=3,.path=variant==4 ? 8 : 7};
            ram[0xb00+32*i] = variant==1 ? 0 : variant==2 ? 128 : 192;
            ram[0xb1c+32*i] = heroes[i].path;
          }
          run(0x03a48f);
          TraineeResult result = choose_trainee(&state, &slot, pressed);
          if(ram[0x1d8] == 79) {
            CHECK(result == START_KI && slot*32 == ram[0x7b9]+256u*ram[0x7ba]);
          } else if(!ram[0x7b0]) {
            CHECK(result == CANCEL_KI && slot == ram[0x734]+3u*ram[0x735]);
          }
          else {
            CHECK(result == (buttons&16 ? INVALID_TRAINEE : PICK_TRAINEE));
            CHECK(slot == ram[0x734]+3u*ram[0x735]);
          }
        }
        CHECK(state.trainingAccess == ram[0x1d6]);
      }
    }
  }
}

static void check_training_number(unsigned address, unsigned credits) {
  uint8_t digits[3];
  unsigned n = training_digits(digits, credits);
  CHECK(n && !memcmp(ram+address, digits, n) && ram[address+n] == 255);
}

/* The penalty may remove Run from the next menu. Exercise every
 * combination of attack and defense ranks that can stay above one. */
static void test_escape_penalty(void) {
  for(unsigned mask = 0; mask < (1u << (2*HAND_SIZE)); mask++) {
    source = mask;
    PlayerHand hand = {.count=HAND_SIZE};
    for(unsigned i = 0; i < HAND_SIZE; i++) {
      unsigned attack = mask & (1u << (2*i)) ? 3+i : 1+i%2;
      unsigned defense = mask & (2u << (2*i)) ? 8-i : 2-i%2;
      hand.cards[i] = (BattleCard){attack,defense,1};
      ram[0x143+6*i] = attack;
      ram[0x144+6*i] = defense;
    }
    bool locked = weaken_hand(&hand);
    run(0x01c492);
    for(unsigned i = 0; i < HAND_SIZE; i++) {
      CHECK(hand.cards[i].attack == ram[0x143+6*i]);
      CHECK(hand.cards[i].defense == ram[0x144+6*i]);
    }
    for(unsigned mode = 0; mode < 4; mode++) {
      ram[0xc41] = 0xc0;
      ram[0xc42] = mode << 5;
      ram[0x4800] = 19;
      run(0x0198df);
      CHECK(ram[0xc41] == (locked ? 0xc0 : 0x40));
      CHECK(ram[0x4800] == (!locked ? 19 : mode == 0 || mode == 3 ? 55 : 58));
    }
  }
}

static void test_battle_training(void) {
  for(unsigned map = 0; map < 32; map++) {
    ram[0x1a0] = map;
    run(0x03f040);
    CHECK(ram[0x1e4] == training_sessions[map]);
  }
  for(unsigned level = 0; level <= MAX_LEVEL; level++) {
    for(unsigned slot = 0; slot < ALLY_SLOTS; slot++) {
      source = level*256+slot;
      memset(ram, 0, 8192);
      Hero heroes[ALLY_SLOTS] = {0};
      unsigned fallen = (slot+1)%ALLY_SLOTS;
      heroes[fallen] = (Hero){.active=true,.level=MAX_LEVEL};
      ram[0xb00+32*fallen] = 128;
      ram[0xb02+32*fallen] = MAX_LEVEL;
      if(level) {
        heroes[slot] = (Hero){.active=true,.hp=1,.level=level};
        ram[0xb00+32*slot] = 192;
        ram[0xb02+32*slot] = level;
      }
      run(0x03a587);
      unsigned fee = training_fee(heroes);
      CHECK(fee == ram[0x10c6]);
      check_training_number(0x1610, fee);
      check_training_number(0x1620, 2*fee);
    }
  }
  for(unsigned fee = 10; fee <= 50; fee += 10) {
    for(unsigned match = 1; match <= 10; match++) {
      for(unsigned trial = 0; trial < 4; trial++) {
        source = fee*65536+match*256+trial;
        memset(ram, 0, 8192);
        DialogueState state = {.stake=fee,.balance=trial&1 ? 999 : 2*fee,
                               .trainingAccess=64,.sessionsLeft=3};
        ram[0x1d6] = 64;
        ram[0x1e4] = state.sessionsLeft;
        ram[0x10c6] = fee;
        ram[0x1b4] = state.balance;
        ram[0x1b5] = state.balance >> 8;
        ram[0x47] = 128;
        run(0x03a66b);
        CHECK(enter_battle_training(&state));
        CHECK(ram[0x1d8] == 75 && state.sessionsLeft == ram[0x1e4]);
        CHECK(state.trainingMatch == ram[0x10c5]);
        CHECK(state.balance == ram[0x1b4]+256u*ram[0x1b5]);
        if(trial == 0) {
          run(0x01988c);
          CHECK(flee_battle_training(&state));
          CHECK(state.balance == ram[0x1b4]+256u*ram[0x1b5] && state.balance == 0);
          continue;
        }
        state.trainingMatch = ram[0x10c5] = match;
        unsigned script = win_training_match(&state);
        if(match == 10) {
          CHECK(script == 332);
          run(0x03a636);
        } else {
          CHECK(script == 331);
          ram[0x734] = trial == 1 ? 0 : 1;
          DialogueChoice choice = {42,ram[0x734]};
          CHECK(run_action(&state, script, 42).effect == ACTION_CHOICE);
          ActionResult answer = choose_reply(&choice, &state, 1u<<PAD_A);
          if(trial == 1) {
            CHECK(answer.effect == ACTION_NEXT_MATCH);
            CHECK(state.trainingMatch == ram[0x10c5] && !state.prize);
            continue;
          }
          CHECK(answer.effect == ACTION_CONTINUE);
        }
        CHECK(state.balance == ram[0x1b4]+256u*ram[0x1b5]);
        check_training_number(0x1620, state.prize);
        CHECK(run_action(&state, script, match == 10 ? 49 : 43).effect == ACTION_EXIT_TRAINING);
        CHECK(!ram[0x1d6] && !state.trainingAccess);
      }
    }
  }
}

static void test_training(void) {
  for(unsigned stake = 0; stake < 256; stake++) {
    for(unsigned credits = 0; credits < 3; credits++) {
      memset(ram, 0, 8192);
      DialogueState state = {.stake=stake, .balance=2*stake+credits-1, .trainingAccess=128};
      ram[0x10c6] = stake;
      ram[0x1b4] = state.balance;
      ram[0x1b5] = state.balance >> 8;
      ram[0x1d6] = 128;
      ActionResult result = run_action(&state, 65, 7);
      CHECK((result.effect == ACTION_REDIRECT) == (ram[0x72c] == 66));
      CHECK(state.trainingAccess == ram[0x1d6]);
    }
  }
  for(unsigned available = 0; available < 2; available++) {
    memset(ram, 0, 8192);
    DialogueState state = {.sessionsLeft=available, .trainingAccess=128};
    ram[0x1e4] = available;
    ram[0x1d6] = 128;
    ActionResult result = run_action(&state, 29, 44);
    CHECK(state.trainingAccess == ram[0x1d6]);
    CHECK((result.effect == ACTION_REDIRECT) == !available);
    if(!available) CHECK(result.script == ram[0x72c]+256u*ram[0x72d]);
  }
  for(unsigned row = 0; row < 10; row++) {
    for(unsigned trial = 0; trial < 16; trial++) {
      memset(ram, 0, 8192);
      DialogueState state = {0};
      CHECK(run_action(&state, 293, 46).effect == ACTION_CONTINUE);
      CHECK(state.gravity == 10 && ram[0x1610] == 129 && ram[0x1611] == 128);
      state.gravity = (row+1)*10;
      ram[0x734] = row;
      ram[0x47] = trial&1 ? 128 : 0;
      ram[0x48] = (trial&2 ? 128 : 0) | (trial&4 ? 8 : 0) | (trial&8 ? 4 : 0);
      unsigned pressed = (trial&1 ? 1u<<PAD_A : 0) | (trial&2 ? 1u<<PAD_B : 0) |
                         (trial&4 ? 1u<<PAD_UP : 0) | (trial&8 ? 1u<<PAD_DOWN : 0);
      DialogueChoice choice = {45,row};
      CHECK(run_action(&state, 293, 45).effect == ACTION_CHOICE);
      ActionResult result = choose_reply(&choice, &state, pressed);
      CHECK((result.effect == ACTION_CHOICE) == (ram[0x72e] != 0));
      CHECK(state.gravity == (ram[0x734]+1u)*10);
      CHECK(state.scene == ram[0xea3]);
    }
  }
}

static void test_recovery_effects(void) {
  memset(ram,0,sizeof ram);
  ram[0x29] = 15;
  ram[0x72e] = 128+HEAL_WITH_FADE;
  run(0x01d433);
  for(unsigned frame = 2; frame <= ROBOT_RECOVERY_FRAMES; frame++) {
    run(0x0083cc);
    run(0x01d433);
    CHECK(ram[0x72e] && ram[0x29] == recovery_brightness(frame));
  }
  run(0x01d433);
  CHECK(!ram[0x72e] && ram[0x71b] == 128);
  for(unsigned start = 0; start < 256; start++) {
    memset(ram,0,sizeof ram);
    fixedColor = 0xe0;
    ram[0x72e] = 128+HEAL_WITH_FLASH;
    run(0x01d433);
    CHECK(colorMode == 0x22);
    for(unsigned elapsed = 1; elapsed <= HEAL_FLASH_FRAMES; elapsed++) {
      ram[0x4f] = start+elapsed;
      run(0x01d433);
      unsigned mask = fixedColor == 0xe0 ? 0 : fixedColor>>5;
      CHECK(ram[0x72e] && mask == healing_flash(ram[0x4f],elapsed));
    }
    run(0x01d433);
    CHECK(fixedColor == 0xe0 && !ram[0x72e] && ram[0x71b] == 128);
  }
}

static void test_robot_fade(void) {
  memset(ram,0,sizeof ram);
  ram[0x29] = 15;
  ram[0x47] = 128;
  ram[0x4f] = 1;
  ram[0x72e] = 128+CONFIRM_HEALING;
  run(0x01d433);
  CHECK(ram[0x72f] == 1);
  for(unsigned frame = 1; frame <= ROBOT_RECOVERY_FRAMES; frame++) {
    run(0x0083cc);
    run(0x01d433);
    CHECK(!ram[0x1d8] && ram[0x29] == recovery_brightness(frame));
  }
  run(0x01d433);
  CHECK(ram[0x1d8] == 68 && !ram[0x72e]);
}

static void test_choices(void) {
  static const unsigned scripts[][2] = {{53,4},{29,6},{31,11},{227,28},{228,29},{267,31},{291,37}};
  for(unsigned i = 0; i < sizeof scripts / sizeof *scripts; i++) {
    unsigned script = scripts[i][0], action = scripts[i][1];
    for(unsigned trial = 0; trial < 512; trial++) {
      memset(ram, 0, sizeof ram);
      ram[0x4f] = 1;
      ram[0x1a0] = 2 + trial%46;
      ram[0x1d6] = 128;
      ram[0x7ad] = trial/4;
      uint8_t flags[4] = {1,2,4,8};
      memcpy(ram+0x170, flags, 4);
      ram[0x734] = trial&1;
      ram[0x47] = trial&2 ? 128 : 0;
      ram[0x48] = (trial&4 ? 128 : 0) | (trial&8 ? 8 : 0) | (trial&16 ? 4 : 0);
      unsigned pressed = (trial&2 ? 1u<<PAD_A : 0) | (trial&4 ? 1u<<PAD_B : 0) |
                         (trial&8 ? 1u<<PAD_UP : 0) | (trial&16 ? 1u<<PAD_DOWN : 0);
      Hero party[ALLY_SLOTS] = {{.active=true, .hp=1, .maxHp=200, .maxKi=50}};
      ram[0xb00] = 192;
      ram[0xb03] = 1;
      ram[0xb0a] = 200;
      ram[0xb0c] = 50;
      DialogueState state = {.heroes=party, .flags=flags, .map=ram[0x1a0], .acceptanceFlag=ram[0x7ad], .trainingAccess=128};
      DialogueCursor cursor = {.script=script, .choice={action,trial&1}};
      CHECK(run_action(&state, script, action).effect == ACTION_CHOICE);
      ActionResult result = answer_dialogue(&cursor, &state, pressed);
      if(action == 37 && ram[0x72f] == 1) {
        /* Advance the two fade waits and the hold between them. */
        run(0x01d433);
        ram[0x716] = 0;
        run(0x01d433);
        for(unsigned tick = 0; tick < 64; tick++) run(0x01d433);
        ram[0x716] = 0;
        run(0x01d433);
        run(0x01d433);
        CHECK(result.effect == ACTION_HEAL_FADE);
      }
      CHECK(party[0].hp == ram[0xb03] && party[0].ki == ram[0xb05]);
      CHECK(!memcmp(flags, ram+0x170, 4));
      CHECK(result.event == ram[0x1d8]);
      CHECK(state.trainingAccess == ram[0x1d6]);
      CHECK((result.effect == ACTION_TRAIN) == (ram[0x7af] == 128));
      CHECK((result.effect == ACTION_CHOICE) == (ram[0x72e] != 0));
      if(cursor.choice.action) {
        CHECK(cursor.choice.row == ram[0x734] && !cursor.ended);
      } else if(action == 11) {
        CHECK(result.effect == ACTION_REDIRECT && !cursor.ended);
        CHECK(cursor.script == ram[0x72c]+256u*ram[0x72d]);
      } else {
        CHECK(cursor.ended == (ram[0x71b] == 0));
      }
    }
  }
}

static void test_dialogue_actions(void) {
  static const unsigned events[][2] = {
    {32,16},{108,17},{109,17},{110,17},{111,17},{169,19},
    {191,23},{192,23},{193,24},{207,24},{262,30},{315,30},{316,30},{0,38}
  };
  DialogueState state = {0};
  for(unsigned i = 0; i < sizeof events / sizeof *events; i++) {
    memset(ram, 0, 8192);
    ActionResult result = run_action(&state, events[i][0], events[i][1]);
    CHECK(result.effect == ACTION_EVENT && result.event == ram[0x1d8]);
    CHECK(ram[0x1648] == 128 && !ram[0x72e] && !ram[0x71b]);
  }
  memset(ram, 0, 8192);
  ram[0xd04] = ram[0xd08] = ram[0xd0c] = 128;
  CHECK(run_action(&state, 96, 18).effect == ACTION_HIDE_COMPANIONS);
  CHECK(!ram[0xd04] && !ram[0xd08] && !ram[0xd0c]);
  ram[0x1bc] = 33;
  CHECK(run_action(&state, 134, 51).effect == ACTION_LAND);
  CHECK(!ram[0x1bc] && ram[0x71b] == 128);
  for(unsigned balance = 0; balance <= 999; balance++) {
    state.balance = balance;
    state.reward = balance % 3 == 0 ? 65535 : balance % 3 == 1 ? 1 : 300;
    ram[0x1b4] = balance;
    ram[0x1b5] = balance >> 8;
    ram[0xd53] = state.reward;
    ram[0xd54] = state.reward >> 8;
    CHECK(run_action(&state, 17, 20).effect == ACTION_CLOSE);
    CHECK(state.balance == ram[0x1b4] + 256u*ram[0x1b5]);
  }
  for(unsigned action = 13; action <= 14; action++) {
    for(unsigned mask = 0; mask < 1u << ALLY_SLOTS; mask++) {
      memset(ram, 0, 8192);
      Hero heroes[ALLY_SLOTS];
      state.heroes = heroes;
      for(unsigned i = 0; i < ALLY_SLOTS; i++) {
        bool alive = mask & (1u<<i);
        heroes[i] = (Hero){.active=alive || i%2, .hp=alive ? 1 : 0, .ki=7,
                           .maxHp=512+i, .maxKi=256+i};
        uint8_t *p = ram+0xb00+32*i;
        p[0] = alive ? 0xc0 : i%2 ? 128 : 0;
        p[3] = heroes[i].hp;
        p[5] = 7;
        p[10] = p[12] = i;
        p[11] = 2;
        p[13] = 1;
      }
      ActionResult result = run_action(&state, action == 13 ? 28 : 95, action);
      CHECK(result.effect == (action == 13 ? ACTION_HEAL_FADE : ACTION_HEAL_FLASH));
      CHECK(ram[0x725] == (action == 13 ? 64 : 96));
      for(unsigned i = 0; i < ALLY_SLOTS; i++) {
        const uint8_t *p = ram+0xb00+32*i;
        CHECK(heroes[i].hp == p[3]+256u*p[4] && heroes[i].ki == p[5]+256u*p[6]);
      }
    }
  }
}

static void test_card_removal(void) {
  static const unsigned actions[] = {21,22,39};
  for(unsigned a = 0; a < 3; a++) {
    for(unsigned n = 0; n <= SUPPORT_CAPACITY; n++) {
      for(unsigned slot = 0; slot <= n; slot++) {
        if(a == 2 && slot == n) continue;
        memset(ram, 0, sizeof ram);
        SupportInventory inventory = {.count=n};
        DialogueState state = {.inventory=&inventory, .selectedCard=slot, .flags=(uint8_t[4]){0,9}};
        ram[0x171] = 9;
        ram[0x2262] = 2*slot;
        ram[0x1b2] = n;
        for(unsigned i = 0; i < n; i++) {
          unsigned type = i == slot || i == slot+2 ? (a ? 32 : 9) : i%8;
          inventory.cards[i] = (SupportCard){type,128+i};
          ram[0x100+2*i] = type;
          ram[0x101+2*i] = 128+i;
        }
        CHECK(run_action(&state, a == 0 ? 39 : a == 1 ? 180 : 62, actions[a]).effect == ACTION_CONTINUE);
        CHECK(!memcmp(state.flags, ram+0x170, 4));
        CHECK(inventory.count == ram[0x1b2] && ram[0x71b] == 128);
        for(unsigned i = 0; i < SUPPORT_CAPACITY; i++) {
          CHECK(inventory.cards[i].type == ram[0x100+2*i]);
          CHECK(inventory.cards[i].attributes == ram[0x101+2*i]);
        }
      }
    }
  }
}

static void test_battle_card_locks(void) {
  const unsigned types[] = {CARD_GRANDPA,CARD_YAJIROBE,CARD_VEGETA,CARD_TAIL,
                            CARD_STORY_GOHAN,CARD_DRAGON_RADAR,HP_50_CARD,CARD_LAUNCH};
  for(unsigned mask = 0; mask < 16; mask++) {
    memset(ram,0,sizeof ram);
    Encounter battle = {.group=5,.phase=ENTER_COMMANDS};
    SupportInventory bag = {.count=SUPPORT_CAPACITY};
    ram[0x61] = 1;
    ram[0xea3] = battle.group;
    ram[0x1b2] = bag.count;
    battle.grandpaUsed = (mask&1) != 0;
    battle.yajirobe.pending = (mask&2) != 0;
    if(mask&4) battle.heroes[1] = (Hero){.active=true,.type=F_VEGETA74};
    battle.heroes[8] = (Hero){.active=true,.hp=(mask&8) ? 0 : 10,.path=PATH_GOHAN};
    ram[0xc00] = (mask&8) ? 0x80 : 0xc0;
    ram[0xc1c] = PATH_GOHAN;
    ram[0xc35] = ((mask&1) ? 128 : 0) | ((mask&2) ? 64 : 0) | (mask&4);
    for(unsigned i = 0; i < bag.count; i++) {
      unsigned type = types[i%8];
      bag.cards[i] = (SupportCard){type,255};
      ram[0x100+2*i] = type;
    }
    run(0x01c535);
    run(0x01a456);
    CHECK(refresh_battle_cards(&bag,&battle));
    for(unsigned i = 0; i < bag.count; i++) {
      CHECK(bag.cards[i].type == ram[0x100+2*i]);
      CHECK(bag.cards[i].attributes == ram[0x101+2*i]);
    }
  }
}

static void test_card_prices(void) {
  const uint16_t empty[] = {0x3560,0x3561,0x3562,0x7560,0xb560,0xb561,0xb562,0x3573};
  SupportInventory bag = {.count=SUPPORT_CAPACITY};
  for(source = 0; source < SUPPORT_TYPES; source++) {
    for(unsigned slot = 0; slot < bag.count; slot++) {
      memset(ram,0,sizeof ram);
      TextPage page = {0};
      bag.cards[slot].type = source;
      ram[0xd7c] = source;
      ram[0xd63] = slot/8;
      ram[0xc3f] = slot%8;
      if(source == CARD_PORUNGA) {
        unsigned mask = slot%8;
        bag.wishes[slot] = mask<<5;
        unsigned used = (mask&1) + ((mask>>1)&1) + (mask>>2);
        ram[0x2ba1+2*slot] = 150-50*used;
      }
      for(unsigned i = 0; i < 8; i++) {
        unsigned addr = 0x3000+64*(i/4)+2*(i%4);
        ram[addr] = empty[i]&255;
        ram[addr+1] = empty[i]>>8;
      }
      run(0x01cacb);
      CHECK(draw_card_price(&page,&bag,slot,20,8));
      for(unsigned i = 0; i < 8; i++) {
        unsigned addr = 0x3000+64*(i/4)+2*(i%4);
        CHECK(page.tiles[8+i/4][20+i%4] == ram[addr]+256u*ram[addr+1]);
      }
    }
  }
}

static void test_support_cards(void) {
  test_card_prices();
  test_battle_card_locks();
  for(unsigned group = 4; group <= 6; group++) {
    for(unsigned fighting = 0; fighting < 2; fighting++) {
      for(source = 0; source < SUPPORT_TYPES; source++) {
        memset(ram, 0, 8192);
        ram[0xea3] = group;
        ram[0x61] = fighting;
        ram[0x1b2] = SUPPORT_CAPACITY;
        SupportInventory bag = {.count=SUPPORT_CAPACITY};
        for(unsigned i = 0; i < SUPPORT_CAPACITY; i++) {
          bag.cards[i] = (SupportCard){(source+i)%SUPPORT_TYPES,255};
          bag.wishes[i] = i;
          ram[0x100+2*i] = (source+i)%SUPPORT_TYPES;
          ram[0x101+2*i] = 255;
        }
        run(0x01c535);
        CHECK(refresh_card_permissions(&bag,fighting,group));
        for(unsigned i = 0; i < SUPPORT_CAPACITY; i++) {
          unsigned type = (source+i)%SUPPORT_TYPES;
          CHECK(ram[0x100+2*i] == type);
          CHECK(bag.cards[i].type == type && bag.wishes[i] == i);
          CHECK(ram[0x101+2*i] == bag.cards[i].attributes);
        }
      }
    }
  }
  const uint8_t *attributes = support_attributes;
  for(unsigned scene = 4; scene <= 5; scene++) {
    for(source = 0; source < SUPPORT_TYPES; source++) {
      for(unsigned count = 0; count <= SUPPORT_CAPACITY; count++) {
        memset(ram, 0, 8192);
        ram[0x1640] = source;
        ram[0xea3] = scene;
        ram[0x1b2] = count;
        SupportInventory inventory = {.count=count};
        for(unsigned i = 0; i < count; i++) {
          inventory.cards[i] = (SupportCard){i,attributes[i]};
          ram[0x100+2*i] = i;
          ram[0x101+2*i] = attributes[i];
        }
        run(0x01d6d5);
        SupportResult result = give_support_card(&inventory, attributes, source, scene);
        CHECK(result == (ram[0x7af] == 0x82 ? SUPPORT_FULL : SUPPORT_ADDED));
        CHECK(inventory.count == ram[0x1b2]);
        for(unsigned i = 0; i < SUPPORT_CAPACITY; i++) {
          CHECK(inventory.cards[i].type == ram[0x100+2*i]);
          CHECK(inventory.cards[i].attributes == ram[0x101+2*i]);
        }
      }
    }
  }
}

static void test_portraits(void) {
  Portrait portrait;
  for(source = 0; source < 152; source++) {
    CHECK(load_portrait(&portrait, source));
    memset(ram, 0, sizeof ram);
    ram[4] = source;
    run(0x01c8ab);
    for(unsigned i = 0; i < 16; i++)
      CHECK(portrait.palette.colors[i] == ram[0x300+2*i] + 256u*ram[0x301+2*i]);

    ram[0xd01] = source;
    ram[0xd75] = 0xa0;
    ram[0xd7b] = 14;
    run(0x01c987);
    CHECK(ram[0xd40] == 14);
    /* Follow the original pose and both queued transfers. Read the
     * four planes directly, with no shared C tile decoding. */
    unsigned pose = read_byte(NULL, 0x02a280) + 256u*read_byte(NULL, 0x02a281);
    for(unsigned part = 0; part < 4; part++) {
      unsigned address = 0x20000 + pose + 1 + 4*part;
      unsigned top = 16 + (int8_t)read_byte(NULL, address);
      unsigned left = 16 + (int8_t)read_byte(NULL, address+3);
      unsigned tile = read_byte(NULL, address+1) - 0xe0;
      CHECK(top <= 16 && left <= 16 && tile <= 6);
      for(unsigned y = 0; y < 16; y++) {
        const uint8_t *transfer = ram + 0x800 + (y/8)*8;
        CHECK(transfer[0] == 128 && transfer[5] == 0x7e && transfer[7] == 1);
        unsigned base = transfer[3] + 256u*transfer[4];
        CHECK(base >= 0x9000 && base <= 0x9300);
        for(unsigned x = 0; x < 16; x++) {
          const uint8_t *row = ram + base + (tile+x/8)*32 + (y%8)*2;
          unsigned bit = 128u >> (x%8);
          unsigned color = !!(row[0]&bit) + 2*!!(row[1]&bit)
                         + 4*!!(row[16]&bit) + 8*!!(row[17]&bit);
          CHECK(portrait.pixels[top+y][left+x] == color);
        }
      }
    }
    for(unsigned alternate = 0; alternate < 2; alternate++) {
      ram[0xd01] = source;
      ram[0x1a0] = 48;
      ram[0x1e7] = alternate;
      run(0x01d320);
      TextPage page = {.speaker=source};
      CHECK(place_portrait(&page, false, 48, alternate).speaker == ram[0xd01]);
    }
  }
  CHECK(!load_portrait(&portrait, 152));
}

/* Select each of the three input slots independently. Fill the others
 * with zeros so a swapped command cannot pass by reusing a prior name. */
static void check_insert(unsigned code, unsigned address, TextSpan input, TextSpan expected) {
  memset(ram+0x1600,0,0x48);
  memcpy(ram+address,input.data,input.size);
  ram[0x71b] = 0x11;
  ram[0x1646] = ram[0x1647] = 255;
  run_with_a(0x01d0a1,code);
  CHECK(ram[0x71b] == 0x15 && !ram[0x1646] && !ram[0x1647]);
  CHECK(!memcmp(ram+0x1600,expected.data,expected.size));
  CHECK(ram[0x1600+expected.size] == 255);
}

static void test_insert_slots(void) {
  const unsigned counts[] = {REV1_ENEMIES,SUPPORT_TYPES,NAMED_TECHNIQUES,LABEL_NAMES};
  for(unsigned slot = 0; slot < 3; slot++) {
    uint8_t amount[] = {0x81,0x80+slot,0x85,255};
    check_insert(0xf8-slot,0x1610+16*slot,(TextSpan){amount,4},(TextSpan){amount,3});
    for(unsigned kind = 0; kind < 4; kind++) {
      for(unsigned id = 0; id < counts[kind]; id++) {
        uint8_t token[] = {id,0x80 >> kind};
        NameBuffer storage;
        TextSpan expected;
        CHECK(dialogue_insert(&expected,&storage,id+256*token[1]));
        check_insert(0xfb-slot,0x1640+2*slot,(TextSpan){token,2},expected);
      }
    }
  }
}

/* Drive the original printer once per frame with a fighter and optional
 * damage amount. The leading insert is selected before tick zero. */
static void test_result_messages(void) {
  static const char *const amounts[] = {"4","37","543","1234","99999"};
  unsigned frames = 0, cases = 0;
  const unsigned lines[] = {0,1,2,3,4,5,6,7,87,101,103};
  for(unsigned i = 0; i < sizeof lines/sizeof lines[0]; i++) {
    unsigned line = lines[i];
    MessageBuffer encoded;
    CHECK(encode_message(&encoded,message_text(1,line)));
    TextMessage message = {{encoded.bytes,encoded.size},8,24,true};
    for(unsigned fighter = 0; fighter < REV1_ENEMIES; fighter++) {
      TextSpan inserts[6] = {0};
      NameBuffer name, attacker;
      unsigned actor = REV1_ENEMIES-1-fighter;
      CHECK(dialogue_insert(&inserts[5],&attacker,0x8000|actor));
      CHECK(dialogue_insert(&inserts[4],&name,0x8000|fighter));
      uint8_t digits[5];
      const char *amount = amounts[fighter%5];
      for(unsigned i = 0; amount[i]; i++) digits[i] = 0x80+amount[i]-'0';
      inserts[2] = (TextSpan){digits,strlen(amount)};
      for(unsigned fast = 0; fast <= 32; fast++) {
        memset(ram,0,0x3800);
        ram[0xd66] = 0x1d; /* Skip enqueuing a tile transfer. */
        ram[0x733] = 1;
        ram[0x723] = line;
        ram[0x71b] = 1;
        ram[0x1d0] = 2;
        ram[0x1640] = actor;
        ram[0x1641] = 0x80;
        ram[0x1642] = fighter;
        ram[0x1643] = 0x80;
        memcpy(ram+0x1610,digits,inserts[2].size);
        ram[0x1610+inserts[2].size] = 255;
        run(0x01cc62);
        run(0x01ccc4);
        CHECK((ram[0x71b]&15) == 5);
        for(unsigned tick = 0; ; tick++) {
          CHECK(tick < 64);
          ram[0x47] = tick == fast ? 128 : 0;
          run((ram[0x71b]&15) == 5 ? 0x01ce6d : 0x01ccc4);
          TextPage page = {0};
          unsigned duration = print_text(&page,message,inserts,tick,fast);
          bool finished = (ram[0x71b]&15) == 3;
          if(!duration || (duration == tick+1) != finished ||
             memcmp(page.tiles+23,ram+0x3000+23*64,4*64)) {
            fprintf(stderr,"line %u fighter %u fast %u tick %u duration %u mode %u\n",
                    line,fighter,fast,tick,duration,ram[0x71b]);
            CHECK(false);
          }
          frames++;
          if(finished) break;
        }
        cases++;
      }
    }
  }
  printf("Result messages: %u cases, %u frames\n",cases,frames);
}

static void test_text(void) {
  TextFont font;
  CHECK(load_text_font(&font));
  memset(ram, 0, sizeof ram);
  ram[0x84] = 128;
  ram[0x85] = 8;
  run(0xc559);
  run(0xc68c);
  unsigned pages = 0, messages = 0;
  for(source = 0; source < FIELD_SCRIPTS; source++) {
    DialogueCursor cursor = {.script=source};
    while(!cursor.ended) {
      DialogueCue cue;
      CHECK(next_dialogue_cue(&cue, &cursor));
      if(cue.kind != DIALOGUE_TEXT) continue;
      messages++;
      MessageBuffer encoded;
      TextMessage message;
      CHECK(dialogue_message(&message, &cue, cursor.bank, &encoded));
      memset(ram, 0, 8192);
      ram[0x733] = cursor.bank;
      ram[0x723] = cue.value;
      ram[0x724] = cue.value >> 8;
      ram[0x71b] = 1;
      run(0x01cc62);
      TextSpan inserts[6];
      NameBuffer names[3];
      for(unsigned i = 0; i < 3; i++) {
        uint8_t *p = ram+0x1630-16*i;
        p[0] = 0x84;
        p[1] = 0x80;
        p[2] = 255;
        inserts[i] = (TextSpan){p,2};
        ram[0x1644-2*i] = 25;
        ram[0x1645-2*i] = 64;
        CHECK(dialogue_insert(&inserts[i+3], &names[i], 0x4019));
      }
      size_t offset = 0;
      TextStatus status;
      do {
        TextPage page;
        status = layout_text(&page, message, &offset, inserts);
        CHECK(status != TEXT_INVALID);
        compare_text_page(&page, status, &font);
        pages++;
      } while(status == TEXT_NEXT_PAGE);
    }
  }
  CHECK(messages == 685 && pages == 971);
  printf("Dialogue: %u messages, %u pages\n", messages, pages);
}

static unsigned pose_word(unsigned offset) {
  return rom[offset] + 256u*rom[offset+1];
}

static unsigned pose_pointer(unsigned offset) {
  return 32768u*rom[offset+2] + (pose_word(offset)&32767);
}

/* Start after the fighter-to-sheet lookup. The CPU expands each run
 * directly to the sprite buffer, in reverse order within that run. */
static void check_pose_buffer(unsigned sheet, unsigned slot, const PoseLayout *layout) {
  ram[0x10] = 0;
  ram[0x11] = 0x14;
  ram[0x14] = ram[0x15] = 0;
  ram[0x1421] = slot;
  run_with_a(0x05bf34,sheet);
  unsigned cursor = 0x16000, first = 0;
  CHECK(!ram[cursor++] && ram[0x1428] == slot);
  for(unsigned r = 0; r < MAX_POSE_RUNS; r++) {
    unsigned length = layout->runs[r].count;
    for(unsigned i = length; i; i--) {
      unsigned index = first+i-1;
      PosePiece piece = pose_piece(layout,index);
      CHECK(ram[cursor++] == (uint8_t)layout->tiles[index].y);
      CHECK(ram[cursor++] == piece.tile);
      CHECK(ram[cursor++] == (0x30 | (piece.flips<<6)));
      CHECK(ram[cursor++] == (uint8_t)layout->tiles[index].x);
    }
    first += length;
  }
  CHECK(first == layout->count && ram[cursor++] == 0x80 && port == cursor);
}

/* Follow the original sheet directory independently of the C packer. */
static void test_pose_sheets(void) {
  SpriteTile tiles[MAX_POSE_TILES];
  for(unsigned sheet = 0; sheet < SHEET_COUNT; sheet++) {
    unsigned table = pose_pointer(0xa8060+6*sheet);
    PoseBank bank = {0};
    memset(ram,0,sizeof ram);
    memset(ram+0x10000,0xd7,MAX_POSE_TILES*32);
    for(unsigned slot = 0; slot < SHEET_SLOTS; slot++) {
      unsigned count = read_fighter_pose(sheet,slot,tiles,MAX_POSE_TILES);
      if(!count) continue;
      const PoseLayout *layout = fighter_pose_layout(sheet,slot);
      source = pose_pointer(0xa8063+6*sheet)+2*slot;
      if(layout) {
        if(layout->runs[0].references || layout->runs[1].count) CHECK(pose_fits(layout,count));
        check_pose_buffer(sheet,slot,layout);
      } else {
        /* These last entries are links to the next pointer table, or
         * in Raditz's case, just the terminator preceding that table. */
        unsigned start = (source & ~32767u)+(pose_word(source)&32767);
        unsigned next = sheet == SHEET_RECOOME ? SHEET_BUBBLES : sheet+1;
        CHECK((sheet == SHEET_RADITZ && slot == 27 && rom[start] == 0x80) ||
              (sheet == SHEET_RECOOME && slot == 28) || (sheet == SHEET_BURTER && slot == 26) ||
              (sheet == SHEET_JEICE && slot == 28) || (sheet == SHEET_FRIEZA2 && slot == 27));
        CHECK(start+(sheet == SHEET_RADITZ) == pose_pointer(0xa8063+6*next));
      }
      source = table + slot*3;
      unsigned list = pose_pointer(source), used = 0;
      bool indirect = pose_word(list) >= 32768;
      do {
        unsigned offset = indirect ? (list & ~32767u)+(pose_word(list)&32767) : list;
        uint8_t data[MAX_BLOCK_TILES*32];
        size_t length = unpack_graphics(rom+offset,32768-offset%32768,data,sizeof data);
        CHECK(length && !(length%32) && used+length/32 <= count);
        CHECK(interleave_tiles(data,length));
        for(unsigned i = 0; i < length; i += 32) {
          SpriteTile expected;
          decode_tile_4bpp(data+i,expected);
          CHECK(!memcmp(tiles[used],expected,sizeof expected));
          used++;
        }
        list += 2;
      } while(indirect && pose_word(list));
      /* Upload in directory order. Compare retained tiles too, including
       * when the new drawing only replaces part of the previous one. */
      ram[0x86] = ram[0x87] = 0;
      ram[0x88] = 0x7f;
      ram[0x1421] = slot;
      run_with_a(0x05c029,sheet);
      CHECK(upload_pose(&bank,sheet,slot));
      CHECK(count*32 == ram[0x86]+256u*ram[0x87]);
      for(unsigned i = 0; i < bank.loaded; i++) {
        SpriteTile expected;
        decode_tile_4bpp(ram+0x10000+i*32,expected);
        CHECK(!memcmp(bank.tiles[i],expected,sizeof expected));
      }
      for(unsigned i = bank.loaded*32; i < MAX_POSE_TILES*32; i++)
        CHECK(ram[0x10000+i] == 0xd7);
      CHECK(used == count);
    }
  }
}

static void test_snake_way(void) {
  SpriteTile road[11], goku[17];
  CHECK(load_snake_way(road, goku));
  for(unsigned group = 0; group < 2; group++) {
    unsigned address = group ? 0xe1000 : 0x9e92a;
    unsigned planes = group ? 4 : 2, count = group ? 17 : 11;
    SpriteTile *tiles = group ? goku : road;
    uint8_t data[17*32];
    CHECK(unpack_graphics(rom+address, 32768-address%32768, data, sizeof data) == count*planes*8);
    for(unsigned i = 0; i < count; i++)
      for(unsigned y = 0; y < 8; y++)
        for(unsigned x = 0; x < 8; x++) {
          unsigned ink = 0;
          for(unsigned p = 0; p < planes; p++)
            ink |= ((data[(i*planes+p)*8+y] >> (7-x)) & 1) << p;
          CHECK(tiles[i][y][x] == ink);
        }
    for(unsigned i = 0; i < 8; i++) {
      unsigned pos = 0x9e9c9+64*group+2*i;
      CHECK(road_colors[group][i] == rom[pos]+256*rom[pos+1]);
    }
  }
}

static void test_body_change(void) {
  for(unsigned duel = 0; duel < 2; duel++)
  for(unsigned mask = 0; mask < 8; mask++)
  for(unsigned score = 0; score <= 3; score++)
  for(unsigned grade = 0; grade <= 4; grade++) {
    memset(ram,0,sizeof ram);
    SupportInventory bag = {.count=3};
    ram[0x1b2] = bag.count;
    for(unsigned i = 0; i < bag.count; i++) {
      unsigned type = mask & (1u << i) ? CARD_FROG : CARD_STORY_FROG;
      bag.cards[i].type = ram[0x100+2*i] = type;
      bag.cards[i].attributes = ram[0x101+2*i] = 200+i;
      bag.wishes[i] = ram[0x2ba0+2*i] = i+1;
    }
    ram[0xea3] = duel ? 81 : 79;
    ram[0x14cc] = score;
    ram[0x14cd] = grade;
    run_with_a(0x05a2be,0x4d);
    unsigned frog = find_support_card(&bag,CARD_FROG);
    bool used = !duel && frog < bag.count;
    CHECK(ram[0x15f1] == (used ? 128 : duel || (score && grade >= 2)));
    CHECK(ram[0x14cc] == (duel ? 3 : used ? 0 : score));
    CHECK(ram[0x14cd] == (duel ? 3 : grade));
    if(used) {
      CHECK(discard_support_card(&bag,frog));
      ram[0x1440] = 0xc0;
      ram[0x1443] = ram[0x1444] = 1;
      ram[0xea0] = 2;
      ram[0x14c5] = 32;
      unsigned original = score&1 ? F_GINYU98 : F_GINYU;
      ram[0x17c2] = original;
      ram[0x1441] = F_PICCOLO;
      run_with_a(0x05a683,0x4d);
      CHECK(ram[0x14f3]+256u*ram[0x14f4]+65536u*ram[0x14f5] == fighter_stats[original].experience);
      CHECK(ram[0x1440] == 0x80 && !ram[0x1443] && !ram[0x1444] && ram[0xea0] == 1);
    }
    CHECK(ram[0x1b2] == bag.count);
    for(unsigned i = 0; i < bag.count; i++) {
      CHECK(bag.cards[i].type == ram[0x100+2*i]);
      CHECK(bag.cards[i].attributes == ram[0x101+2*i]);
      CHECK(bag.wishes[i] == ram[0x2ba0+2*i]);
    }
  }
  memset(ram,0,sizeof ram);
}

static void test_actor_motion(void) {
  static const struct { TrainingMove move; unsigned opcode; } commands[] = {
    {FORWARD,2},{BACKWARD,7},{RISE,9},{FALL,0x19},
    {RISE_FORWARD,0x16},{RISE_BACK,0x17},{FALL_FORWARD,0x5d},{FALL_BACK,0x5e},
    {RISE_LEFT,0x7d},{RISE_RIGHT,0x7c},{MOVE_RIGHT,0x7f},
    {RISE_BACK_EQUAL,0x25},{FALL_BACK_HALF,0x41},{FALL_LEFT_HALF,0x7e},
    {SWAY,0x2f},{TREMBLE,0x30}
  };
  static const unsigned scales[] = {0,8,16,24,32,255};
  for(unsigned side = 0; side < 2; side++) {
    unsigned base = side ? 0x1440 : 0x1400;
    memset(ram,0,sizeof ram);
    ram[0x20] = base;
    ram[0x21] = base>>8;
    ram[0xb7] = TRAINING_ACTION;
    ram[base+0x32] = side*64;
    for(unsigned i = 0; i < sizeof commands/sizeof *commands; i++) {
      unsigned table = 0x2cafa + 2*commands[i].opcode;
      source = 0x50000 + rom[table] + 256u*rom[table+1];
      bool shake = commands[i].move == SWAY || commands[i].move == TREMBLE;
      for(unsigned n = 0; n < sizeof scales/sizeof *scales; n++) {
        unsigned scale = ram[0x14c8] = scales[n];
        for(unsigned sample = 0; sample < 256; sample++) {
          unsigned speed = ram[4] = sample;
          unsigned distance = ram[5] = (sample*73+19)&255;
          unsigned elapsed = ram[base+0x2b] = (sample*31+7)&255;
          ram[base+0x35] = 0;
          ram[base+0x24] = 127;
          ram[base+0x26] = 11;
          ram[base+0x25] = ram[base+0x27] = 0;
          ram[base+0x2e] = 245;
          ram[base+0x2f] = 13;
          run(source);
          MotionStep step = actor_travel((TrainingCue){commands[i].move,speed,distance},
                                         side,scale,elapsed);
          unsigned x = ram[base+0x2e]+256u*ram[base+0x24]+65536u*ram[base+0x25];
          unsigned y = ram[base+0x2f]+256u*ram[base+0x26]+65536u*ram[base+0x27];
          CHECK(x == ((127*256+245+step.dx256)&0xffffffu));
          CHECK(y == ((11*256+13+step.dy256)&0xffffffu));
          CHECK(ram[base+0x35] == (step.finished ? (shake ? 2 : 3) : 0));
          CHECK(ram[base+0x2b] == (step.finished ? 0 : (elapsed+1)%256));
        }
      }
    }
    for(unsigned spin = 0; spin <= 255; spin++) {
      TrainingActor actor = {.spin=spin,.facingLeft=side,.pose=11};
      ram[base+0x31] = spin;
      ram[base+0x22] = 0;
      ram[base+0x21] = actor.pose;
      source = 0x05ca40;
      run(source);
      advance_actor_spin(&actor);
      CHECK(ram[base+0x31] == actor.spin);
      CHECK((ram[base+0x21]&127) == actor.pose);
      CHECK(ram[base+0x22] == 64*actor.mirror + 128*actor.upsideDown);
    }
  }
}

static void test_training_motion(void) {
  TrainingActor actor;
  CHECK(!start_training_motion(&actor,0x6f,0,false));
  CHECK(!start_training_motion(&actor,0x7c,0,false));
  for(unsigned action = 0x70; action <= 0x7b; action++)
    for(unsigned side = 0; side < 2; side++)
      for(unsigned grade = 0; grade <= 3; grade++) {
        memset(ram,0,sizeof ram);
        unsigned base = 0x1400+side*64;
        ram[0x20] = base;
        ram[0x21] = base>>8;
        ram[0xb7] = action;
        ram[0x14c2] = side;
        ram[0x14c8] = 24;
        ram[0x14cc] = grade != 0;
        ram[0x14cd] = grade;
        ram[base+0x24] = 128;
        ram[base+0x26] = 112;
        ram[base+0x32] = side*64;
        CHECK(start_training_motion(&actor,action,grade,side));
        for(unsigned tick = 0; ; tick++) {
          CHECK(tick < 300);
          source = 0x05ca90;
          run(source);
          bool moving = step_training_motion(&actor);
          unsigned x = ram[base+0x2e]+256u*ram[base+0x24]+65536u*ram[base+0x25];
          unsigned y = ram[base+0x2f]+256u*ram[base+0x26]+65536u*ram[base+0x27];
          CHECK(x == (actor.x256 & 0xffffffu));
          CHECK(y == (actor.y256 & 0xffffffu));
          CHECK((ram[base+0x21]&127) == actor.pose);
          CHECK(ram[base+0x2b] == actor.elapsed);
          CHECK(ram[base+0x31] == actor.spin);
          CHECK(ram[base+0x22] == 64*actor.mirror+128*actor.upsideDown);
          CHECK(ram[0xb6] == actor.focus);
          CHECK(moving == !ram[0xb8]);
          if(!moving) break;
        }
      }
  source = 0;
  memset(ram,0,sizeof ram);
}

static void test_battle_backdrops(void) {
  uint16_t cells[BACKDROP_CELLS];
  CHECK(!battle_backdrop(BATTLE_BACKDROPS,cells));
  for(unsigned id = 0; id < BATTLE_BACKDROPS; id++) {
    memset(ram,0,sizeof ram);
    source = 0x05f831;
    run_with_a(source,id);
    size_t count = battle_backdrop(id,cells);
    CHECK(count && count*2 == pose_word(pose_pointer(0x2f886+3*id)));
    for(unsigned i = 0; i < count; i++) {
      unsigned pos = 0x10000+2*i;
      unsigned expected = ram[pos]+256u*ram[pos+1];
      if(cells[i] != expected)
        fprintf(stderr,"Backdrop %u (%u,%u) got %04x expected %04x\n",id,i%32,i/32,cells[i],expected);
      CHECK(cells[i] == expected);
    }
  }
  memset(ram,0,sizeof ram);
  source = 0;
}

/* Execute the cartridge sheet selector and decompressor. Read the
 * interleaved SNES bitplanes independently of the C graphics packer. */
static void test_effect_art(void) {
  uint8_t ink[256];
  CHECK(effect_sheet(EFFECT_COUNT) == FX_SHEET_COUNT);
  CHECK(!effect_art(FX_SHEET_COUNT));
  CHECK(!battle_effect_scanline(ink,FIRST_EFFECT_MAP-1,0));
  CHECK(!battle_effect_scanline(ink,LAST_EFFECT_MAP+1,0));
  CHECK(!battle_effect_scanline(ink,FIRST_EFFECT_MAP,8*EFFECT_ROWS));
  for(unsigned id = 0; id < EFFECT_COUNT; id++) {
    unsigned sheet = rom[0xe92b2+id];
    CHECK(effect_sheet(id) == sheet);
    const EffectArt *art = effect_art(sheet);
    bool mapped = id >= FIRST_EFFECT_MAP && id <= LAST_EFFECT_MAP;
    if(mapped) CHECK(art && art->planes == 2);
    if(!art) continue;
    CHECK(pose_word(pose_pointer(0x2e0b1+3*sheet)) == art->count*8*art->planes);
    memset(ram,0,sizeof ram);
    source = 0x05e089;
    run_with_a(source,id);
    SpriteTile tiles[MAX_EFFECT_TILES];
    CHECK(art->count <= MAX_EFFECT_TILES);
    for(unsigned t = 0; t < art->count; t++) {
      for(unsigned y = 0; y < 8; y++) {
        for(unsigned x = 0; x < 8; x++) {
          unsigned color = 0;
          for(unsigned b = 0; b < art->planes; b++) {
            unsigned at = 0x10000+t*8*art->planes+16*(b/2)+2*y+b%2;
            color |= ((ram[at] >> (7-x)) & 1) << b;
          }
          CHECK(art->tiles[t][y][x] == (color ? 'A'+color-1 : '.'));
          tiles[t][y][x] = color;
        }
      }
    }
    if(!mapped) continue;
    memset(ram,0,sizeof ram);
    ram[0x1540] = id;
    source = id == 0x41 || id == 0x42 || id == 0x4b ? 0x05eb08 :
             id < 0x51 ? 0x05ea8f : 0x05ea72;
    run(source);
    for(unsigned y = 0; y < EFFECT_ROWS*8; y++) {
      CHECK(battle_effect_scanline(ink,id,y));
      for(unsigned x = 0; x < 256; x++) {
        unsigned pos = 0x10000+2*(y/8*32+x/8);
        unsigned cell = ram[pos]+256u*ram[pos+1];
        CHECK((cell & 1023) < art->count);
        unsigned u = (x ^ (cell >> 14 & 1 ? 7 : 0)) & 7;
        unsigned v = (y ^ (cell >> 15 ? 7 : 0)) & 7;
        CHECK(ink[x] == tiles[cell & 1023][v][u]);
      }
    }
  }
  memset(ram,0,sizeof ram);
  source = 0;
}

/* Start from the active dispatch gate, including the map clear and
 * transfer setup. Keep the same RAM through the phase counter wrap. */
static void test_effect_updates(void) {
  source = 0x05e102;
  for(unsigned id = FIRST_EFFECT_MAP; id <= LAST_EFFECT_MAP; id++) {
    bool lightning = id == 0x41 || id == 0x42;
    memset(ram,0,sizeof ram);
    ram[0x1540] = id;
    ram[0x1541] = 2+id%3;
    ram[0x1546] = 0x80;
    for(unsigned tick = 0; tick < (lightning ? 145u : 2u); tick++) {
      ram[0x800] = 0;
      run(source);
      unsigned frame = battle_effect_frame(id,tick);
      CHECK(ram[0x1540] == frame);
      CHECK(ram[0x1546] == (lightning ? 128+(tick+1)%128 : 0));
      bool upload = !tick || (lightning && !(tick%8));
      CHECK(ram[0x800] == (upload ? 0x80 : 0));
      if(!upload) continue;
      CHECK((ram[0x801]+256u*ram[0x802]) == 0x6000+0x800*(id%3));
      CHECK(ram[0x806]+256u*ram[0x807] == 22*64);
      uint16_t screen[EFFECT_ROWS][EFFECT_COLUMNS] = {0};
      CHECK(apply_battle_effect(screen,frame));
      for(unsigned y = 0; y < EFFECT_ROWS; y++) {
        for(unsigned x = 0; x < EFFECT_COLUMNS; x++) {
          unsigned at = 0x10000+2*(32*y+x);
          CHECK(screen[y][x] == ram[at]+256u*ram[at+1]);
        }
      }
    }
  }
  memset(ram,0,sizeof ram);
  source = 0;
}

static unsigned flight_word(unsigned pos) {
  return ram[pos]+256u*ram[pos+1];
}

static void test_scene_colors(void) {
  /* Cycle each channel through every starting and target intensity.
   * Vary their directions independently to detect cross-channel carry. */
  for(unsigned a = 0; a < 32; a++)
    for(unsigned b = 0; b < 32; b++)
      for(unsigned step = 1; step <= 31; step++) {
        unsigned start = a | ((31-a)<<5) | (b<<10);
        unsigned target = b | ((31-b)<<5) | (a<<10);
        source = (start<<5)|step;
        ram[0] = 0;
        ram[1] = 16;
        ram[2] = 0;
        ram[4] = step;
        ram[5] = 0;
        ram[6] = target;
        ram[7] = target >> 8;
        ram[0x1000] = start;
        ram[0x1001] = start >> 8;
        run(0x0495a3);
        CHECK(flight_word(0x1000) == scene_color(start,target,step));
      }
}

static void test_flight_zoom(void) {
  static const unsigned tables[] = {0x8d17,0x8d27,0x8d37,0x8d47};
  for(unsigned i = 0; i < 4; i++) {
    ZoomCurve curve = i == 0 ? ZOOM_PLANET : i == 3 ? ZOOM_IMPACT : ZOOM_FIGHTER;
    unsigned hold = i == 3 ? 17 : 1;
    unsigned scale = i == 3 ? 256 : 1024;
    ram[0x121d] = 0;
    for(unsigned tick = 0; tick < 160; tick++) {
      source = i*256+tick;
      if(tick > hold && scale) {
        ram[0] = tables[i];
        ram[1] = tables[i] >> 8;
        ram[2] = 4;
        ram[0x1202] = scale;
        ram[0x1203] = scale >> 8;
        run(0x048c50);
        scale = flight_word(0x1202);
        CHECK(scale == flight_word(0x1204));
        if(scale >= 0x8000) scale = 0;
      }
      CHECK(flight_scale(curve,tick) == scale);
    }
  }
}

static void test_flight_matrix(void) {
  static const uint16_t scales[] = {0,1,127,255,256,257,960,1024,16384,32767,65535};
  unsigned count = sizeof scales/sizeof *scales;
  for(unsigned i = 0; i < count; i++)
    for(unsigned j = 0; j < count; j++)
      for(unsigned angle = 0; angle < 256; angle++) {
        source = (i*count+j)*256+angle;
        ram[0x1200] = angle;
        ram[0x1202] = scales[i];
        ram[0x1203] = scales[i] >> 8;
        ram[0x1204] = scales[j];
        ram[0x1205] = scales[j] >> 8;
        run(0x0480a9);
        FlightMatrix plane = flight_matrix(angle,scales[i],scales[j]);
        CHECK(flight_word(0x1206) == (uint16_t)plane.xx);
        CHECK(flight_word(0x1208) == (uint16_t)plane.xy);
        CHECK(flight_word(0x120a) == (uint16_t)plane.yx);
        CHECK(flight_word(0x120c) == (uint16_t)plane.yy);
      }
  memset(ram,0,sizeof ram);
}

/* The ROM builds half of each effect and reflects it into the other
 * half of the tilemap. Check blank margins separately from blank tiles
 * inside the drawing, which still receive reflection flags. */
static void test_mirrored_effects(void) {
  static const unsigned ids[] = {5,0x1c,0x1d,0x1e,0x28,0x29,0x2a,0x2b,0x2c};
  source = 0x05e102;
  for(unsigned layout = 0; layout < sizeof ids/sizeof *ids; layout++) {
    memset(ram,0,sizeof ram);
    ram[0x1540] = ids[layout];
    ram[0x1546] = 0x80;
    run(source);
    for(unsigned y = 0; y < 22; y++) {
      uint8_t cells[16];
      unsigned width = glow_row(layout,y,cells);
      for(unsigned x = 0; x < 32; x++) {
        unsigned i = (x < 16 ? x : 31-x)+width-16;
        unsigned attrs = (x >= 16 ? 0x4000 : 0) | (layout < 4 && y >= 12 ? 0x8000 : 0);
        unsigned cell = i < width ? cells[i]|attrs : 0;
        CHECK(flight_word(0x10000+64*y+2*x) == cell);
      }
    }
  }

  for(unsigned phase = 0; phase < 4; phase++) {
    for(unsigned cloud = 0; cloud < 2; cloud++) {
      memset(ram,0,sizeof ram);
      ram[0x1540] = cloud ? 3 : 2;
      ram[0x1546] = 0x80+phase;
      run(source);
      for(unsigned y = 0; y < 22; y++) {
        uint16_t cells[12];
        unsigned width = debris_row(cloud,phase,y,cells);
        for(unsigned x = 0; x < 32; x++) {
          unsigned i = (x < 16 ? x : 31-x)+width-16;
          unsigned cell = i < width ? cells[i] | (x >= 16 ? 0x4000 : 0) : 0;
          CHECK(flight_word(0x10000+64*y+2*x) == cell);
        }
      }
    }
  }
  for(unsigned side = 0; side < 2; side++) {
    for(unsigned high = 0; high < 2; high++) {
      memset(ram,0,sizeof ram);
      ram[0x14c2] = side;
      ram[0x1540] = 4;
      ram[0x1546] = 0x80;
      ram[0xb7] = high ? 0x12 : 0x11;
      run(source);
      CHECK(flight_word(0x809) == (high ? 0x6480 : 0x64c0));
      for(unsigned y = 0; y < 8; y++) {
        for(unsigned x = 0; x < 21; x++) {
          unsigned at = (high ? 7 : 9)+y;
          unsigned column = side ? 11+x : 20-x;
          unsigned cell = rushAura[y < 4 ? y : 7-y][x < 15 ? x : 14];
          if(y >= 4) cell |= 0x8000;
          if(!side) cell |= 0x4000;
          CHECK(flight_word(0x10000+64*at+2*column) == cell);
        }
      }
    }
  }
  memset(ram,0,sizeof ram);
  source = 0;
}

static void test_rock_motion(void) {
  static const unsigned strength[] = {0,20,21,35,49};
  for(unsigned mode = 0; mode < 5; mode++) {
    memset(ram,0,sizeof ram);
    ram[0x1d6] = mode ? 0x60 : 0;
    ram[0x14cc] = strength[mode];
    source = 0x1d89d1;
    run(source);
    CHECK(ram[0x1570] == 0x80);
    for(unsigned i = 0; i < ROCK_COUNT; i++)
      CHECK(ram[0x1571+5*i] == (i < FIRST_CHIP ? 0xfe : 0xff));
    run(0x1d89df);
    for(unsigned i = 0; i < ROCK_COUNT; i++)
      CHECK(ram[0x1571+5*i] == rockMotion[i].delay);
    source = 0x1d8843;
    for(int frame = 1; frame <= 24; frame++) {
      ram[0x55] = ram[0x56] = 0;
      run(source);
      for(unsigned i = 0; i < ROCK_COUNT; i++) {
        int x, y;
        unsigned at = 0x1571+5*i;
        bool visible = rock_position(i,21+frame,mode ? mode : 2,&x,&y);
        CHECK(visible == (i < FIRST_CHIP || frame > (int)rockMotion[i].delay));
        if(!visible) continue;
        CHECK(flight_word(at+1) == (uint16_t)y);
        CHECK(flight_word(at+3) == (uint16_t)x);
      }
    }
  }
  memset(ram,0,sizeof ram);
  source = 0;
}

static void test_cliff_effects(void) {
  source = 0x05e102;
  for(unsigned slot = 0; slot < ROCK_LAYOUTS; slot++) {
    const RockLayout *rock = &rockLayouts[slot];
    unsigned at = 0x78000+pose_word(0x812b1+slot*2);
    CHECK(rom[at++] == 1);
    for(int j = 0; j < rock->count; j++) {
      RockPiece piece = rock->pieces[j];
      CHECK((int8_t)rom[at++] == piece.y);
      CHECK(rom[at++] == piece.tile);
      CHECK(rom[at++] == (slot < FIRST_CHIP ? 0x30 : 0x10));
      CHECK((int8_t)rom[at++] == piece.x);
    }
    CHECK(rom[at] == 0x80);
  }
  for(unsigned training = 0; training < 2; training++) {
    for(unsigned side = 0; side < 2; side++) {
      memset(ram,0,sizeof ram);
      ram[0x14c2] = side;
      ram[0x14cd] = side;
      ram[0x1d6] = training ? 0x60 : 0;
      ram[0x1540] = 1;
      ram[0x1546] = 0x80;
      run(source);
      bool mirror = side && !training;
      CHECK(flight_word(0x17db) == (training ? (side ? 0xff00 : 0) : (side ? 56 : 0xffc0)));
      for(unsigned y = 0; y < 22; y++)
        for(unsigned x = 0; x < 32; x++) {
          unsigned col = mirror ? 31-x : x;
          unsigned tile = y >= 10 && col >= 5 && col < 26 ? cliffFace[y-10][col-5] : 0;
          CHECK(flight_word(0x10000+64*y+2*x) == (mirror ? tile|0x4000 : tile));
        }
    }
  }
  memset(ram,0,sizeof ram);
  source = 0;
}

static void test_stationary_beams(void) {
  for(unsigned large = 0; large < 2; large++) {
    const BattleEffectMap *map = stationary_beam(large);
    source = 0x05e102;
    for(unsigned side = 0; side < 2; side++) {
      memset(ram,0,sizeof ram);
      ram[0x1540] = large ? 0x8a : 0x9a;
      ram[0x1546] = 0x80;
      ram[0x14c2] = side;
      run(source);
      bool mirror = !large && !side;
      for(unsigned y = 0; y < 22; y++) {
        for(unsigned x = 0; x < 32; x++) {
          unsigned cell = 0;
          if(y >= map->top && y < map->top+map->height) {
            const BattleEffectRow *row = &map->rows[y-map->top];
            unsigned column = (mirror ? 31-x : x)-row->left;
            if(column < row->count) cell = row->tiles[column];
          }
          if(mirror) cell ^= 0x4000;
          CHECK(flight_word(0x10000+64*y+2*x) == cell);
        }
      }
    }
  }
  memset(ram,0,sizeof ram);
  source = 0;
}

static void test_projectile_patterns(void) {
  source = 0x05e102;
  CHECK(!flight_pattern(0x0f,false) && !flight_pattern(0x1c,false));
  CHECK(!flight_pattern(0x18,false));
  for(unsigned id = 0x10; id <= 0x1b; id++) {
    if(id == 0x18) continue; /* Bare tiles, no flight header. */
    for(unsigned side = 0; side < 2; side++) {
      const FlightPattern *pattern = flight_pattern(id,!side);
      CHECK(pattern && pattern->period && pattern->trailHeight);
      for(unsigned lane = 0; lane < 4; lane++) {
        memset(ram,0,sizeof ram);
        ram[0x1540] = id;
        ram[0x1546] = 0x80;
        ram[0x14c2] = side;
        ram[0x14c7] = 2;
        ram[0x14d4] = lane;
        int shift = lane == 1 ? -2 : lane == 2 ? 2 : 0;
        run(source);
        CHECK(ram[0x1546] == 0x81);
        CHECK(flight_word(0x17db) == 256 && flight_word(0x17dd) == 0xfff8);
        unsigned actor = side ? 0x1440 : 0x1400;
        CHECK(flight_word(actor+0x24) == (side ? 256-pattern->width*8 : pattern->width*8));
        for(unsigned y = 0; y < 22; y++) {
          unsigned row = y-pattern->top-shift;
          for(unsigned x = 0; x < 32; x++) {
            unsigned column = (side ? x : 31-x)+pattern->width-32;
            unsigned cell = 0;
            if(row < pattern->height && column < pattern->width)
              cell = pattern->head[row*pattern->width+column];
            if(!side) cell ^= 0x4000;
            CHECK(flight_word(0x10000+64*y+2*x) == cell);
          }
        }

        /* With the head clear of the seam, advance two trail columns
         * at a time. Check both the queued destination and source tiles. */
        ram[0x17dc] = 0;
        run(source);
        CHECK(ram[0x1546] == 0x82);
        for(unsigned pair = 0; pair <= pattern->period; pair++) {
          ram[0x800] = 0;
          ram[0x17dc] = !side;
          ram[0x17db] = 16*pair;
          run(source);
          for(unsigned i = 0; i < 2; i++) {
            unsigned queue = 0x800+8*i;
            CHECK(ram[queue] == 0x81 && ram[queue+5] == 0x17);
            CHECK(flight_word(queue+6) == 2*pattern->trailHeight);
            unsigned dest = 0x6400+32*(11+shift-pattern->trailHeight/2)+2*pair+i;
            CHECK(flight_word(queue+1) == dest);
            unsigned offset = 0xb0000+flight_word(queue+3);
            unsigned col = (2*pair+i)%pattern->period;
            for(unsigned y = 0; y < pattern->trailHeight; y++)
              CHECK(pose_word(offset+2*y) == pattern->trail[col*pattern->trailHeight+y]);
          }
        }
      }
    }
  }
  memset(ram,0,sizeof ram);
  source = 0;
}

/* Run both sprite paths of the original battle effect dispatcher.
 * Verify placement, flags, size, clipping and the last visible tick. */
static void test_effect_poses(bool wrap) {
  static const struct { int x, y; } origins[] = {
    {128,96},{0,0},{256,168},{112,24},{240,150}
  };
  source = 0x1d878a;
  for(unsigned id = 0; id < EFFECT_POSES; id++) {
    for(unsigned flip = 0; flip < 4; flip++) {
      for(unsigned i = 0; i < sizeof origins/sizeof *origins; i++) {
        int x = origins[i].x, y = origins[i].y;
        memset(ram,0,sizeof ram);
        ram[0x1558] = 0x80+id;
        ram[0x1559] = 1;
        ram[0x155a] = y;
        ram[0x155c] = x;
        ram[0x155d] = x >> 8;
        ram[0x155e] = flip << 6;
        ram[0x155f] = wrap;
        run(source);
        CHECK(ram[0x1558] == id && !ram[0x1559]);
        castCheck.expected = (ActorFrame){0};
        if(wrap) draw_wrapped_pose(&castCheck.expected,&effectPoses[id],x,y,7,false,168,flip&1,flip&2);
        else draw_pose_flipped(&castCheck.expected,&effectPoses[id],x,y,7,false,168,flip&1,flip&2);
        castCheck.pending = true;
        check_actors(&castCheck,ram);
        if(castCheck.failed)
          fprintf(stderr,"Effect %02x flip %u at %d,%d\n",id,flip,x,y);
        CHECK(!castCheck.failed);
      }
    }
  }
  memset(ram,0,sizeof ram);
  source = 0;
}

/* Read the two-bit tile planes from the CPU loader's destination. */
static unsigned landscape_pixel(unsigned base, unsigned page, unsigned x, unsigned y) {
  unsigned tile = flight_word(0x1c000+2048*page+64*(y%256/8)+2*(x%256/8));
  unsigned row = tile&0x8000 ? 7-y%8 : y%8;
  unsigned bit = tile&0x4000 ? x%8 : 7-x%8;
  unsigned planes = flight_word(base+16*(tile&1023)+2*row)>>bit;
  unsigned ink = (planes&1)|((planes>>7)&2);
  return ink ? 4*((tile>>10)&7)+ink : 0;
}

static void check_view_pixels(uint8_t pixels[][256][3], unsigned gx0, unsigned gy0,
                              unsigned sx0, unsigned sy0, unsigned layers) {
  for(unsigned y = 0; y < 168; y++)
    for(unsigned x = 0; x < 256; x++) {
      unsigned gx = gx0+x, gy = gy0+y, sx = sx0+x, sy = sy0+y;
      unsigned ink = layers&4 ? landscape_pixel(0x18000,gx/256%2,gx,gy) : 0;
      unsigned color = flight_word(0x280+2*ink);
      if(!ink && (layers&8)) {
        unsigned sky = landscape_pixel(0x1a000,2+sy/256%2*2+sx/256%2,sx,sy);
        if(sky) color = flight_word(0x2c0+2*sky);
      }
      for(unsigned c = 0; c < 3; c++) {
        unsigned level = (color>>(5*c))&31;
        CHECK(pixels[y][x][c] == level*8+level/4);
      }
    }
}

static void check_landscape_pixels(unsigned id, const ChaseTiles *coast, const LandingTiles *tiles) {
  static uint8_t pixels[168][256][3];
  static const unsigned scroll[][4] = {{0,0,0,0},{184,54,193,214},{411,145,385,397}};
  for(unsigned i = 0; i < 3; i++) {
    const unsigned *s = scroll[i];
    CHECK(draw_battle_landscape(pixels,coast,tiles,id,s[0],s[1],s[2],s[3]));
    check_view_pixels(pixels,s[0],s[1],s[2],s[3],12);
  }

  /* ShowLayers preserves the horizontal pan, resets vertical scroll
   * and stops motion. Compare both halves using Load's tile buffers. */
  for(unsigned flying = 0; flying < 2; flying++) {
    for(unsigned side = 0; side < 2; side++) {
      ram[0x17d2] = 0xfe | flying;
      memset(ram+0x17dd,0xff,10);
      memset(ram+0x14ff,0xff,2);
      ram[0x17df] = ram[0x17e3] = 0;
      ram[0x17e0] = ram[0x17e4] = side;
      run(0x059886);
      BattleCamera camera = battle_camera(id,flying);
      camera.groundX = camera.skyX = side*256;
      CHECK(!flight_word(0x14ff) && !flight_word(0x17dd));
      CHECK(camera.groundX == flight_word(0x17df));
      CHECK(camera.groundY == flight_word(0x17e1));
      CHECK(camera.skyX == flight_word(0x17e3));
      CHECK(camera.skyY == flight_word(0x17e5));
      CHECK(ram[0xb0] == (16 | (camera.showGround ? 4 : 0) | (camera.showSky ? 8 : 0)));
      CHECK(draw_battle_view(pixels,coast,tiles,id,camera));
      check_view_pixels(pixels,flight_word(0x17df),flight_word(0x17e1),
                        flight_word(0x17e3),flight_word(0x17e5),ram[0xb0]);
    }
  }
}

static void test_landscape_loader(void) {
  static const struct { BattleField field; bool water, gravity; unsigned map, page; } inputs[] = {
    {EARTH_FIELD,false,false,0,0},{EARTH_FIELD,true,false,0,0},
    {NAMEK_FIELD,false,false,9,0},{NAMEK_FIELD,false,false,9,21},
    {NAMEK_FIELD,false,false,9,23},{NAMEK_FIELD,true,false,9,2},
    {KAI_FIELD,false,true,1,0},{EARTH_FIELD,false,true,0,0},
    {NAMEK_INTERIOR,false,false,17,0},{NAMEK_INTERIOR,false,false,8,0},
    {NAMEK_INTERIOR,false,false,10,0},{NAMEK_INTERIOR,false,false,14,0},
    {NO_FIELD,false,false,6,0},{NO_FIELD,false,false,4,0},{NAMEK_INTERIOR,false,false,35,0}
  };
  static const uint8_t flags[] = {0,1,2,0x80,0x81};
  static ChaseTiles coast;
  static LandingTiles tiles;
  CHECK(load_chase_tiles(&coast) && load_landing_tiles(&tiles));
  unsigned seen = 0;
  source = 0x0598c8;
  for(unsigned i = 0; i < sizeof inputs/sizeof *inputs; i++) {
    memset(ram,0,sizeof ram);
    ram[0x1d6] = inputs[i].gravity ? 128 : 0;
    ram[0x1e7] = flags[inputs[i].field] | (inputs[i].water ? 4 : 0);
    ram[0x1a0] = inputs[i].map;
    ram[0xd51] = inputs[i].page;
    run(source);
    unsigned id = battle_landscape(inputs[i].field,inputs[i].water,inputs[i].gravity,
                                   inputs[i].map,inputs[i].page);
    CHECK(ram[0x14fb] == id);
    BattleLandscape art;
    CHECK(landscape_layers(&art,id));
    seen |= 1u<<id;
    check_landscape_pixels(id,&coast,&tiles);
    for(unsigned j = 0; j < 32; j++) {
      CHECK(art.groundColors[j] == flight_word(0x280+2*j));
      CHECK(art.skyColors[j] == flight_word(0x2c0+2*j));
    }
    for(unsigned n = 0; n < 6; n++)
      for(unsigned y = 0; y < 32; y++)
        for(unsigned x = 0; x < 32; x++) {
          unsigned cell = y < (n < 2 ? 21 : art.skyRows) ? art.pages[n][y][x] : 0;
          CHECK(cell == flight_word(0x1c000+2048*n+64*y+2*x));
        }
    if(id == GRAVITY_LANDSCAPE) {
      uint8_t tiles[GRAVITY_FLOOR_TILES][8][8];
      CHECK(load_gravity_floor(tiles));
      for(unsigned t = 0; t < GRAVITY_FLOOR_TILES; t++)
        for(unsigned y = 0; y < 8; y++)
          for(unsigned x = 0; x < 8; x++) {
            unsigned row = flight_word(0x18000+16*t+2*y)>>(7-x);
            CHECK(tiles[t][y][x] == ((row&1)|((row>>7)&2)));
          }
    }
  }
  CHECK(seen == (1u<<BATTLE_LANDSCAPES)-1);
  /* Stop before decompressing. Vary every map and page selector byte. */
  memset(ram,0,sizeof ram);
  for(unsigned n = 0; n < 256; n++) {
    ram[0x1a0] = ram[0xd51] = n;
    ram[0x1e7] = 1;
    run_with_a(source,1+battle_landscape(NAMEK_FIELD,false,false,9,n));
    ram[0x1e7] = 0x81;
    run_with_a(source,1+battle_landscape(NAMEK_INTERIOR,false,false,n,0));
  }
  source = 0;
  memset(ram,0,sizeof ram);
}

static void test_vertical_beam(void) {
  source = 0x05e102;
  for(unsigned up = 0; up < 2; up++)
    for(unsigned high = 0; high < 2; high++) {
      memset(ram,0,sizeof ram);
      ram[0x1540] = up ? 0x8b : 0x76;
      ram[0x1546] = 0x80;
      ram[0xb7] = high ? 0x12 : 0x11;
      run(source);
      CHECK(flight_word(0x806) == 2048);
      uint16_t page[32][32];
      vertical_beam_map(page,up);
      for(unsigned y = 0; y < 32; y++)
        for(unsigned x = 0; x < 32; x++)
          CHECK(page[y][x] == flight_word(0x10000+64*y+2*x));
      for(unsigned age = 0; age <= 86; age++) {
        run(source);
        int scroll;
        bool active = vertical_beam_scroll(up,age,&scroll);
        CHECK(active == (ram[0x1546] != 0));
        CHECK(flight_word(0x809) == (high ? 0x6480 : 0x64c0));
        CHECK(flight_word(0x17dd) == (uint16_t)scroll);
      }
    }
  memset(ram,0,sizeof ram);
  source = 0;
}

static void test_clocked_sprites(void) {
  source = 0x05e102;
  for(unsigned mode = 0; mode < 2; mode++)
    for(unsigned phase = 0; phase < 4; phase++)
      for(unsigned action = 0x35; action <= 0x37; action++)
        for(unsigned fighter = 0x20; fighter <= 0x21; fighter++) {
          memset(ram,0,sizeof ram);
          unsigned id = mode ? 0x72 : 0x69;
          ram[0x1540] = id;
          ram[0x1546] = 0x80;
          ram[0xb7] = action;
          ram[0x1401] = fighter;
          unsigned start = 0xfff0+phase;
          for(unsigned age = 0; age < 180; age++) {
            ram[0x51] = start+age;
            ram[0x52] = (start+age)>>8;
            ram[0x55] = ram[0x56] = 0;
            run(source);
            run(0x1d878a);
            castCheck.expected = (ActorFrame){0};
            draw_clocked_sprites(&castCheck.expected,id,action,fighter,start,age);
            castCheck.pending = true;
            check_actors(&castCheck,ram);
            if(castCheck.failed)
              fprintf(stderr,"Clock effect %02x age %u phase %u\n",id,age,phase);
            CHECK(!castCheck.failed);
          }
        }
  memset(ram,0,sizeof ram);
  source = 0;
}

static void test_impact_sprites(void) {
  static const unsigned effects[] = {0x65,0x66,0x6c,0x6d,0x6f,0x78,0x79,0x7a,0x7b,0x7d,0x7e,0x80,0x81,0x82};
  source = 0x05e102;
  for(unsigned i = 0; i < sizeof effects/sizeof *effects; i++)
    for(unsigned side = 0; side < 2; side++)
      for(unsigned pose = 24; pose <= 25; pose++) {
        memset(ram,0,sizeof ram);
        unsigned id = effects[i];
        ram[0x1540] = id;
        ram[0x1546] = 0x80;
        ram[0x14c2] = side;
        ram[side ? 0x1461 : 0x1421] = pose;
        ram[0x0e] = 168;
        for(unsigned age = 0; age <= 140; age++) {
          ram[0x55] = ram[0x56] = 0;
          memset(ram+0x400,0,544);
          run(source);
          for(unsigned slot = 0; slot < 24; slot += 8)
            run_with_a(0x1d878a,slot);
          castCheck.expected = (ActorFrame){0};
          draw_impact_sprites(&castCheck.expected,id,side,pose,age);
          castCheck.pending = true;
          check_actors(&castCheck,ram);
          if(castCheck.failed)
            fprintf(stderr,"Effect %02x side %u pose %u age %u\n",id,side,pose,age);
          CHECK(!castCheck.failed);
        }
      }
  memset(ram,0,sizeof ram);
  source = 0;
}

static void test_projectile_sprites(void) {
  static const unsigned effects[] = {0x20,0x24,0x67,0x6b,0x6e,0x70,0x74,0x75,0x7f};
  source = 0x05e102;
  for(unsigned i = 0; i < sizeof effects/sizeof *effects; i++)
    for(unsigned side = 0; side < 2; side++)
      for(unsigned pass = 0; pass < 5; pass++) {
        memset(ram,0,sizeof ram);
        unsigned id = effects[i];
        ram[0x1540] = id;
        ram[0x1546] = 0x80;
        ram[0x14c2] = side;
        ram[0x14c7] = pass < 4 ? 2 : 0;
        ram[0x14d4] = pass < 4 ? pass : 1;
        for(unsigned age = 0; age < 80; age++) {
          run(source);
          ProjectileSprite shot;
          bool visible = projectile_sprite_frame(&shot,id,side,pass < 4 ? pass : 0,age);
          CHECK(visible == ((ram[0x1558]&128) != 0));
          if(!visible) continue;
          CHECK(128+shot.pose == ram[0x1558]);
          CHECK(shot.mirror == ((ram[0x155e]&64) != 0));
          CHECK((uint16_t)shot.x == flight_word(0x155c));
          CHECK((uint16_t)shot.y == flight_word(0x155a));
        }
      }
  source = 0;
  memset(ram,0,sizeof ram);
}

static void test_battle_smoke(void) {
  source = 0x05e102;
  for(unsigned full = 0; full < 2; full++)
    for(unsigned seed = 0; seed < 64; seed++) {
      memset(ram,0,sizeof ram);
      BattleSmoke smoke = {0};
      RandomStreams rng = {seed,63-seed};
      ram[0x2f] = rng.first;
      ram[0x31] = rng.second;
      ram[0x1540] = full ? 0x95 : 0x99;
      ram[0x1546] = 0x80;
      for(unsigned age = 0; age <= 63; age++) {
        run(source);
        bool active = tick_smoke(&smoke,&rng,full);
        CHECK(active == (ram[0x1546] != 0));
        if(!active) {
          CHECK(!ram[0x1558] && !ram[0x1560] && !ram[0x1568]);
          break;
        }
        CHECK(128+smoke.center.pose == ram[0x1558]);
        CHECK(smoke.center.x == (int)flight_word(0x155c));
        CHECK(smoke.center.y == (int)flight_word(0x155a));
        ram[0x55] = ram[0x56] = 0;
        run(0x1d875f);
        CHECK(rng.first == flight_word(0x2f));
        CHECK(rng.second == flight_word(0x31));
        for(unsigned i = 0; i < 2; i++) {
          const EffectSlot *puff = &smoke.puffs[i];
          unsigned at = 0x1560+i*8;
          CHECK((puff->variant&127) == (ram[at]&127));
          CHECK(puff->counter == ram[at+1]);
          CHECK(puff->y == flight_word(at+2));
          CHECK(puff->x == flight_word(at+4));
        }
      }
    }
  source = 0;
  memset(ram,0,sizeof ram);
}

static void test_charge_sprites(void) {
  static const unsigned effects[] = {0x25,0x26,0x27,0x2d,0x2e,0x2f,0x68,0x6a,0x71,0x73,0x77,0x7c,0x8c,0x8d,0x8e,0x8f,0x90,BEAM_CHARGE};
  static const unsigned actions[] = {0x28,0x29,0x30,0x5a,0x5f,0x60};
  static const unsigned sheets[] = {SHEET_GOKU,SHEET_KRILLIN,SHEET_YAMCHA,SHEET_DODORIA};
  source = 0x05e102;
  for(unsigned i = 0; i < sizeof effects/sizeof *effects; i++)
    for(unsigned a = 0; a < sizeof actions/sizeof *actions; a++)
      for(unsigned s = 0; s < sizeof sheets/sizeof *sheets; s++) {
        memset(ram,0,sizeof ram);
        unsigned id = effects[i];
        unsigned slot = (id == BEAM_CHARGE || id == 0x6a || id == 0x77 || id == 0x8e || id == 0x8f) ? 0x1560 : 0x1558;
        ram[0x1540] = id;
        ram[0x1546] = 0x80;
        ram[0x1434] = sheets[s];
        ram[0xb7] = actions[a];
        for(unsigned age = 0; ; age++) {
          CHECK(age < 160);
          run(source);
          ChargeSprite sprite = {0};
          bool visible = charge_sprite_frame(&sprite,id,actions[a],sheets[s],age);
          CHECK(visible == ((ram[slot]&128) != 0));
          if(!visible) break;
          CHECK(128+sprite.pose == ram[slot]);
          CHECK((uint16_t)sprite.x == flight_word(slot+4));
          CHECK((uint16_t)sprite.y == flight_word(slot+2));
          if(!ram[0x1546]) {
            CHECK(!charge_sprite_frame(&sprite,id,actions[a],sheets[s],age+1));
            break;
          }
          if(ram[slot+1]) {
            ram[0x55] = ram[0x56] = 0;
            run(0x1d878a);
          }
        }
      }
  source = 0;
  memset(ram,0,sizeof ram);
}

static void test_energy_balls(void) {
  /* A battle update chooses the pose. The sprite pass consumes a tick
   * of the hold time and clears the active bit when that time expires. */
  static const unsigned actions[] = {0x22,0x27,0x29,0x31,0x38,0x3d,0x50};
  static const unsigned sheets[] = {SHEET_GOKU,SHEET_KAIWAREMAN,SHEET_FRIEZA1,
                                    SHEET_FRIEZA2,SHEET_FRIEZA3};
  for(unsigned style = HELD_BALL; style <= THROWN_BALL; style++)
    for(unsigned a = 0; a < sizeof actions/sizeof *actions; a++)
      for(unsigned s = 0; s < sizeof sheets/sizeof *sheets; s++)
        for(unsigned side = 0; side < 2; side++) {
          memset(ram,0,sizeof ram);
          unsigned actor = side ? 0x1440 : 0x1400;
          ram[0x1540] = style;
          ram[0x1546] = 0x80;
          ram[0x14c2] = side;
          ram[actor+0x34] = sheets[s];
          ram[actor+0x21] = 24+side;
          ram[0xb7] = actions[a];
          ram[0xb9] = side;
          unsigned age = 0;
          do {
            source = 0x05e102;
            run(source);
            EnergyBall ball;
            bool active = energy_ball_frame(&ball,style,actions[a],sheets[s],24+side,side,age);
            CHECK(active == (ram[0x1546] != 0));
            if(!active) break;
            CHECK(ram[0x1558] == 128+ball.size);
            CHECK(flight_word(0x155a) == (unsigned)ball.y);
            CHECK(flight_word(0x155c) == (unsigned)ball.x);
            ram[0x55] = ram[0x56] = 0;
            run(0x1d878a);
            CHECK(++age <= 60);
          } while(true);
        }
  memset(ram,0,sizeof ram);
  source = 0;
}

static void test_effect_maps(void) {
  uint16_t screen[EFFECT_ROWS][EFFECT_COLUMNS];
  CHECK(!apply_battle_effect(screen,0x2f));
  CHECK(!apply_battle_effect(screen,0x65));
  for(unsigned id = 0x30; id <= 0x64; id++) {
    /* Start after the screen clear so untouched cells are observable. */
    bool compressed = id == 0x41 || id == 0x42 || id == 0x4b;
    source = compressed ? 0x05eb08 : id < 0x51 ? 0x05ea8f : 0x05ea72;
    for(unsigned fill = 0; fill <= 0xa5; fill += 0xa5) {
      memset(ram,0,sizeof ram);
      memset(ram+0x10000,fill,sizeof screen);
      memset(screen,fill,sizeof screen);
      ram[0x1540] = id;
      run(source);
      CHECK(apply_battle_effect(screen,id));
      for(unsigned y = 0; y < EFFECT_ROWS; y++) {
        for(unsigned x = 0; x < EFFECT_COLUMNS; x++) {
          unsigned pos = 0x10000 + 2*(y*32+x);
          CHECK(screen[y][x] == ram[pos]+256u*ram[pos+1]);
        }
      }
    }
  }
  memset(ram,0,sizeof ram);
  source = 0;
}

int main(int argc, char **argv) {
  CHECK(argc == 2);
  size_t size;
  rom = dbz_read_rom(argv[1], &size);
  CHECK(rom);
  test_actor_motion();
  test_training_motion();
  test_battle_backdrops();
  test_effect_poses(false);
  test_effect_poses(true);
  test_energy_balls();
  test_charge_sprites();
  test_battle_smoke();
  test_landscape_loader();
  test_vertical_beam();
  test_clocked_sprites();
  test_impact_sprites();
  test_projectile_sprites();
  test_effect_maps();
  test_effect_art();
  test_effect_updates();
  test_projectile_patterns();
  test_stationary_beams();
  test_scene_colors();
  test_flight_zoom();
  test_flight_matrix();
  test_mirrored_effects();
  test_rock_motion();
  test_cliff_effects();
  test_body_change();
  test_pose_sheets();
  test_snake_way();
  for(unsigned i = 0; i < NARRATION_COUNT; i++) {
    const Narration *line = &narrations[i];
    ram[0x1228] = i;
    ram[0x121f] = 11;
    ram[0x1a0] = 13;
    ram[0x1d8] = 15;
    ram[0x1229] = 1;
    run(0x04d89d);
    CHECK(ram[0x72c]+256u*ram[0x72d] == line->script && ram[0x121e] == line->mode);
    CHECK(ram[0x121f] == (line->scene == KEEP_CURRENT ? 11 : line->scene));
    CHECK(ram[0x1a0] == (line->map == KEEP_CURRENT ? 13 : line->map));
    CHECK(ram[0x1d8] == (line->event == KEEP_CURRENT ? 15 : line->event));
    CHECK(!ram[0x1229]);
  }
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
  test_portraits();
  test_text();
  test_insert_slots();
  test_result_messages();
  test_support_cards();
  test_dialogue_actions();
  test_ending_effects();
  test_star_motion();
  test_sprite_writers();
  test_field_appearance();
  test_invasion_interludes();
  test_nail_cast();
  test_raditz_round_dialogue();
  test_battle_intros();
  test_field_drawing();
  test_story_commands();
  test_story_actions();
  test_story_cards();
  test_recovery_effects();
  test_robot_fade();
  test_choices();
  test_training();
  test_reserve_order();
  test_ki_party();
  test_training_menu();
  test_escape_penalty();
  test_battle_training();
  test_menu_strings();
  test_hand_cursor();
  test_battle_roster();
  test_inventory_pages();
  test_card_offers();
  test_shop_cursor();
  test_hand_items();
  test_shops();
  test_recovery_cards();
  test_dende();
  test_battle_recovery();
  test_inventory_shift();
  test_radar_display();
  test_radar();
  test_flight_card();
  test_tail_card();
  test_vegeta_card();
  test_cargo_return();
  test_yajirobe();
  test_piccolo_card();
  test_porunga();
  test_shenron();
  test_shop_prompt();
  test_search();
  test_search_terrain();
  test_card_removal();
  for(source = 0; source < DEFEAT_SCENES; source++)
    CHECK(defeat_cast[source] == rom[0x27e3+2*source]);
  for(source = 0; source < 256; source++) {
    ram[0xe01] = source;
    run(0x02d9d9);
  }
  test_enemy_art();
  test_map_water();
  test_status_layout();
  test_battle_scenery();
  test_formation_shadows();
  test_formations();
  free(rom);
}
