#include "ape_art.h"
#include "graphics.h"
#include "effect_maps.h"
#include <string.h>

#define H(tile) ((tile) | 0x4000)
#define V(tile) ((tile) | 0x8000)
#define HV(tile) H(V(tile))
#define ROW(left, ...) {left, sizeof((uint16_t[]){__VA_ARGS__})/sizeof(uint16_t), {__VA_ARGS__}}
/* A shorter animation stage can reuse all rows below a given cut. */
#define MAP(top, art, skip, packed) {top, sizeof(art)/sizeof((art)[0])-(skip), (art)+(skip), packed}
#include "effect_maps.inc"
#include "effect_art.inc"
#include "flight_patterns.inc"
#include "effect_poses.inc"

/* A two-tile shaft and a five-row tip fill the same 32x32 page.
 * The reverse pass flips ten pairs of rows and clears the last row. */
void vertical_beam_map(uint16_t page[32][32], bool upward) {
  memset(page,0,32*32*sizeof(uint16_t));
  for(unsigned y = 0; y < 23; y++) {
    page[y][15] = flightTip[5][0];
    page[y][16] = flightTip[5][1];
  }
  for(unsigned y = 0; y < 5; y++)
    memcpy(page[23+y]+14,flightTip[y],sizeof flightTip[y]);
  if(upward) {
    for(unsigned y = 0; y < 10; y++)
      for(unsigned x = 0; x < 32; x++) {
        uint16_t top = page[y][x];
        page[y][x] = page[31-y][x]^0x8000;
        page[31-y][x] = top^0x8000;
      }
    memset(page[31],0,32*sizeof(uint16_t));
  }
}

bool vertical_beam_scroll(bool upward, unsigned age, int *scroll) {
  if(age > 86) return false;
  *scroll = upward ? 320+3*(int)age : 256-3*(int)age;
  return age < 86;
}

const FlightPattern *flight_pattern(unsigned id, bool alternateTrail) {
  if(id < NARROW_SHOT || id >= NARROW_SHOT+FLIGHT_PATTERNS) return NULL;
  const FlightPattern *pattern = &patterns[id-NARROW_SHOT];
  static const FlightPattern reverse = {10,6,2,twinHead,2,2,twinReverse};
  if(id == 0x17 && alternateTrail) return &reverse;
  return pattern->head ? pattern : NULL;
}

const BattleEffectMap *stationary_beam(bool large) {
  static const BattleEffectMap beams[] = {
    MAP(9,shortBeam,0,false), MAP(7,longBeam,0,false)
  };
  return &beams[large];
}

EffectSheet effect_sheet(unsigned id) {
  /* Each entry starts a run that lasts until the next effect ID. */
  static const struct { uint8_t first, sheet; } runs[] = {
    {0x00,FX_CLIFF}, {0x02,FX_SPRAY}, {0x04,FX_RUSH}, {0x06,FX_ROCKS},
    {0x07,FX_DIAGONAL}, {0x09,FX_RADIAL}, {0x0a,FX_DIAGONAL}, {0x0c,FX_RADIAL},
    {0x0d,FX_DIAGONAL}, {0x0f,FX_SWIRLS}, {0x10,FX_FLIGHT}, {0x1c,FX_RUSH},
    {0x1f,FX_DIAGONAL}, {0x20,FX_STREAKS}, {0x21,FX_ENERGY}, {0x24,FX_STREAKS},
    {0x25,FX_ORBS}, {0x28,FX_TRAINING}, {0x2d,FX_ENERGY}, {0x30,FX_BEAM},
    {0x3c,FX_SPIRAL}, {0x48,FX_IMPACT}, {0x4e,FX_BEAM}, {0x4f,FX_LIGHTNING},
    {0x51,FX_APPROACH}, {0x65,FX_SHARDS}, {0x67,FX_ENERGY}, {0x69,FX_SHARDS},
    {0x6a,FX_ENERGY}, {0x6b,FX_STREAKS}, {0x6c,FX_SHARDS}, {0x6e,FX_STREAKS},
    {0x6f,FX_SHARDS}, {0x70,FX_ENERGY}, {0x74,FX_STREAKS}, {0x75,FX_ENERGY},
    {0x76,FX_FLIGHT}, {0x77,FX_ENERGY}, {0x78,FX_ROCKS}, {0x7b,FX_ORBS},
    {0x7d,FX_ENERGY}, {0x7f,FX_STREAKS}, {0x80,FX_CLIFF}, {0x81,FX_ENERGY},
    {0x83,FX_EXPLOSION}, {0x8a,FX_FLIGHT}, {0x8c,FX_ENERGY}, {0x8e,FX_SHARDS},
    {0x8f,FX_ENERGY}, {0x90,FX_SHARDS}, {0x91,FX_APE_BODY}, {0x92,FX_APE_BODY_ALT},
    {0x93,FX_APE_ARM}, {0x94,FX_APE_ARM_ALT}, {0x95,FX_SMOKE}, {0x96,FX_FRAGMENTS},
    {0x97,FX_APE_FACE}, {0x98,FX_APE_FACE_ALT}, {0x99,FX_SMOKE}, {0x9a,FX_FLIGHT},
    {0x9b,FX_ENERGY},
  };
  if(id >= EFFECT_COUNT) return FX_SHEET_COUNT;
  for(unsigned i = 1; i < sizeof runs/sizeof *runs; i++)
    if(id < runs[i].first) return runs[i-1].sheet;
  return runs[sizeof runs/sizeof *runs-1].sheet;
}

const EffectArt *effect_art(EffectSheet sheet) {
  static const EffectArt art[FX_SHEET_COUNT] = {
    [FX_BEAM] = {beamTiles,BEAM_TILES,2},
    [FX_SWIRLS] = {swirlsTiles,sizeof swirlsTiles/sizeof *swirlsTiles,2},
    [FX_STREAKS] = {streaksTiles,sizeof streaksTiles/sizeof *streaksTiles,4},
    [FX_ORBS] = {orbsTiles,sizeof orbsTiles/sizeof *orbsTiles,4},
    [FX_SHARDS] = {shardsTiles,sizeof shardsTiles/sizeof *shardsTiles,4},
    [FX_SPIRAL] = {spiralTiles,sizeof spiralTiles/sizeof *spiralTiles,2},
    [FX_IMPACT] = {impactTiles,sizeof impactTiles/sizeof *impactTiles,2},
    [FX_LIGHTNING] = {lightningTiles,sizeof lightningTiles/sizeof *lightningTiles,2},
    [FX_APPROACH] = {approachTiles,sizeof approachTiles/sizeof *approachTiles,2},
    [FX_FRAGMENTS] = {fragmentsTiles,sizeof fragmentsTiles/sizeof *fragmentsTiles,4},
  };
  if((unsigned)sheet >= FX_SHEET_COUNT || !art[sheet].tiles) return NULL;
  return &art[sheet];
}

unsigned battle_effect_frame(unsigned id, unsigned tick) {
  /* Lightning switches before the first upload, then every eight frames.
   * All other layouts in this range stay loaded until the script replaces them. */
  if(tick%16 < 8) {
    if(id == 0x41) return 0x42;
    if(id == 0x42) return 0x41;
  }
  return id;
}

bool battle_effect_scanline(uint8_t ink[256], unsigned id, unsigned y) {
  const BattleEffectMap *map = battle_effect_map(id);
  if(!ink || !map || y >= EFFECT_ROWS*8) return false;
  memset(ink,0,256);
  if(y/8 < map->top || y/8 >= map->top+map->height) return true;
  const BattleEffectRow *row = &map->rows[y/8-map->top];
  const EffectArt *art = effect_art(effect_sheet(id));
  if(!art || row->left+row->count > EFFECT_COLUMNS) return false;
  for(unsigned i = 0; i < row->count; i++) {
    unsigned cell = row->tiles[i], tile = cell & 1023;
    if(tile >= art->count) return false;
    unsigned v = (cell & 0x8000) ? 7-y%8 : y%8;
    const char *pixels = art->tiles[tile][v];
    for(unsigned x = 0; x < 8; x++) {
      char pixel = pixels[(cell & 0x4000) ? 7-x : x];
      ink[8*(row->left+i)+x] = pixel == '.' ? 0 : pixel-'A'+1;
    }
  }
  return true;
}

const BattleEffectMap *battle_effect_map(unsigned id) {
  if(id < FIRST_EFFECT_MAP || id > LAST_EFFECT_MAP) return NULL;
  return &maps[id-FIRST_EFFECT_MAP];
}

bool apply_battle_effect(uint16_t screen[EFFECT_ROWS][EFFECT_COLUMNS], unsigned id) {
  const BattleEffectMap *map = battle_effect_map(id);
  if(!screen || !map || map->top + map->height > EFFECT_ROWS) return false;
  for(unsigned y = 0; y < map->height; y++) {
    const BattleEffectRow *row = &map->rows[y];
    if(row->left + row->count > EFFECT_COLUMNS) return false;
    memcpy(screen[map->top+y]+row->left,row->tiles,row->count*sizeof(uint16_t));
  }
  return true;
}

#include "ape_art.inc"

/* The overlapping face sheets have two runs of common tiles, with
 * one row of expression tiles between them. */
unsigned load_ape_face(SpriteTile *tiles, bool gohan) {
  const char *const (*face)[8] = gohan ? gohanFace : vegetaFace;
  unsigned count = gohan ? 148 : 256;
  if(!load_strips(tiles,72,16,sharedFace,9) ||
     !load_strips(tiles+72,8,16,face,1) ||
     !load_strips(tiles+80,8,16,sharedFace+9,1) ||
     !load_strips(tiles+88,count-88,16,face+1,(count-88+7)/8)) return 0;
  return count;
}

unsigned load_ape_layer(SpriteTile *tiles, ApeLayer layer) {
  static const struct { const char *const (*rows)[8]; unsigned count; } art[] = {
    [VEGETA_BODY]={vegetaBody,89}, [VEGETA_ARM]={vegetaArm,69},
    [GOHAN_BODY]={gohanBody,74}, [GOHAN_ARM]={gohanArm,84}
  };
  if((unsigned)layer >= APE_LAYERS) return 0;
  unsigned count = art[layer].count;
  return load_strips(tiles,count,4,art[layer].rows,(count+7)/8) ? count : 0;
}
