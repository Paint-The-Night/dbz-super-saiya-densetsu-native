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
