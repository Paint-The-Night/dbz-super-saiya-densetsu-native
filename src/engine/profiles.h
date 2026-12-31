#ifndef ENGINE_PROFILES_H
#define ENGINE_PROFILES_H
#include "roster.h"
#include "encounter.h"

typedef enum { RANK_NORMAL, RANK_LOW, RANK_HIGH, RANK_UNIFORM, RANK_EXTREMES, RANK_SETS } RankSet;
enum { SIZE_CLASSES = 9 };

typedef struct {
  RankSet attack, defense;
  SuitRule suit;
  TargetRule first, second;
  bool defaultCards, defaultTargets;
} BattleProfile;

typedef struct {
  uint8_t size;
  EnemyPosition anchor;
  uint8_t shadowTiles;
} FighterLayout;

/* Ground shadows use background tiles in the center and sprites at the sides. */
typedef struct { int left, top; unsigned tiles; } FormationShadow;
extern const EnemyPosition outer_feet[ENEMY_SLOTS-SPRITE_SLOTS][SIZE_CLASSES-1];
bool formation_shadow(FormationShadow *out, const Enemy *enemy, unsigned slot);

extern const BattleProfile battle_profiles[REV1_ENEMIES];
extern const FighterLayout fighter_layouts[REV1_ENEMIES];
extern const EnemyPosition battle_positions[SIZE_CLASSES][ENEMY_SLOTS];
extern const uint8_t enemy_suits[SUIT_WEIGHTS];
extern const PowerBoostTable standard_boosts;
extern const TrainingOpponents training_opponents;

bool enemy_ranks(RankSet set, uint8_t ranks[CARD_WEIGHTS]);
unsigned base_identity(unsigned id);
bool great_ape_form(unsigned id);
bool standard_fighter(EnemyType *out, unsigned id);
#endif
