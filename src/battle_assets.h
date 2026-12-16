#ifndef BATTLE_ASSETS_H
#define BATTLE_ASSETS_H
#include "engine/encounter.h"
#include "engine/sprites.h"
#include "engine/battle_screen.h"

typedef struct {
  TrainingOpponents training;
  EnemyFormation groups[REV1_GROUPS];
  EnemyType types[REV1_ENEMIES];
  EnemyCatalog catalog;
  PlayerDeck deck;
  uint8_t identities[128], kiCosts[KI_COST_COUNT];
  MoveList moves[REV1_ENEMIES];
  MoveExtras extras[REV1_ENEMIES];
  GrowthPath growth[GROWTH_PATHS];
  PowerBoostTable boosts;
} BattleAssets;

/* Decode the validated image in place. The catalog and move lists reference storage inside assets. */
bool load_battle_assets(BattleAssets *assets, const uint8_t *rom);
BattleRules battle_rules(const BattleAssets *assets);
bool load_story_enemy(EnemyArt *art, EnemySprite *sprite, const BattleAssets *assets,
                      StoryCommand cue);
#endif
