#ifndef BATTLE_ASSETS_H
#define BATTLE_ASSETS_H
#include "engine/progression.h"

enum { REV1_GROUPS = 112, REV1_ENEMIES = 105, REV1_MOVES = 9 };
typedef struct {
  uint8_t id, parameter, strength;
} BattleMove;
typedef struct {
  unsigned count;
  BattleMove entries[REV1_MOVES];
} MoveList;
typedef struct {
  EnemyFormation groups[REV1_GROUPS];
  EnemyType types[REV1_ENEMIES];
  EnemyCatalog catalog;
  PlayerDeck deck;
  uint8_t identities[128];
  MoveList moves[REV1_ENEMIES];
  GrowthPath growth[GROWTH_PATHS];
} BattleAssets;

/* Decode the validated image in place. The catalog references types. */
bool load_battle_assets(BattleAssets *assets, const uint8_t *rom);
bool load_enemy_art(EnemyArt *art, const uint8_t *rom, unsigned type);
#endif
