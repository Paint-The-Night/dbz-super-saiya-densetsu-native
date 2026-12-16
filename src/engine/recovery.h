#ifndef ENGINE_RECOVERY_H
#define ENGINE_RECOVERY_H
#include "progression.h"

typedef enum {
  FULL_HP_CARD = 0, HP_50_CARD = 1, HP_25_CARD = 2,
  FULL_KI_CARD = 3, KI_10_CARD = 4, FULL_RECOVERY_CARD = 8
} RecoveryCard;

typedef struct { uint16_t hp, ki; } RecoveryGoal;

/* Single-target support cards on the field. The caller owns the inventory. */
bool plan_recovery(RecoveryGoal *goal, unsigned type, const Hero *hero);
/* Apply one update. True when both goals have been reached. */
bool tick_recovery(Hero *hero, RecoveryGoal goal);

typedef struct {
  RecoveryGoal goal;
  const Level *growth;
  bool refillKi;
} BattleRecovery;

/* Use after confirming the target. Tick the returned goal until complete,
 * then finish once to apply the post-recovery scene. */
bool begin_battle_recovery(BattleRecovery *effect, unsigned type, Hero *hero,
                           const GrowthPath paths[GROWTH_PATHS], bool boosted);
void finish_battle_recovery(Hero *hero, const BattleRecovery *effect);
#endif
