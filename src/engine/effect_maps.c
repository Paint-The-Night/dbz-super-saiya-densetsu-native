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
