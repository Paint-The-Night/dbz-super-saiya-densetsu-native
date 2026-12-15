#ifndef BATTLE_ASSETS_H
#define BATTLE_ASSETS_H
#include "engine/battle.h"

enum { REV1_GROUPS = 112, REV1_ENEMIES = 105 };
typedef struct {
  EnemyFormation groups[REV1_GROUPS];
  EnemyType types[REV1_ENEMIES];
  EnemyCatalog catalog;
} BattleAssets;

/* Decode the validated image in place. The catalog references types. */
bool load_battle_assets(BattleAssets *assets, const uint8_t *rom);
#endif
