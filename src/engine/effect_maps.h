#ifndef DBZ_EFFECT_MAPS_H
#define DBZ_EFFECT_MAPS_H
#include <stdbool.h>
#include <stdint.h>

enum { EFFECT_COLUMNS = 32, EFFECT_ROWS = 23, FIRST_EFFECT_MAP = 0x30, LAST_EFFECT_MAP = 0x64 };
typedef struct {
  uint8_t left, count;
  uint16_t tiles[EFFECT_COLUMNS];
} BattleEffectRow;

typedef struct {
  uint8_t top, height;
  const BattleEffectRow *rows;
  bool compressed;
} BattleEffectMap;

const BattleEffectMap *battle_effect_map(unsigned id);
/* Cells outside each run survive. A zero inside a run explicitly clears a tile. */
bool apply_battle_effect(uint16_t screen[EFFECT_ROWS][EFFECT_COLUMNS], unsigned id);
#endif
