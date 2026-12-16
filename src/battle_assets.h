#ifndef BATTLE_ASSETS_H
#define BATTLE_ASSETS_H
#include "engine/encounter.h"

enum { REV1_GROUPS = 112, REV1_ENEMIES = 105 };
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
bool load_enemy_art(EnemyArt *art, const uint8_t *rom, unsigned type);
bool load_story_enemy(EnemyArt *art, EnemySprite *sprite, const BattleAssets *assets,
                      const uint8_t *rom, StoryCommand cue);
bool load_battle_sky(BattleImage *image, const uint8_t *rom);
bool battle_card_tiles(uint16_t tiles[6][4], const uint8_t *rom, BattleCard card);
#endif
