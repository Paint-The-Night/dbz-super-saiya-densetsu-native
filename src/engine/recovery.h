#ifndef ENGINE_RECOVERY_H
#define ENGINE_RECOVERY_H
#include "progression.h"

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
void prepare_dende_recovery(Hero *hero, const GrowthPath paths[GROWTH_PATHS], bool boosted);

typedef struct {
  unsigned first, slot;
  uint32_t powerGain;
  RecoveryGoal goal;
  /* $0D92 holds up to three selections in Goku, Gohan, Vegeta order. */
  uint8_t selections[3], count, current;
  const Level *levels[3];
  bool awarding;
} PartyRecovery;

/* Pass NULL for paths on the field. Boosted slots affect stat gains only. */
bool begin_shenron(PartyRecovery *effect, Hero heroes[ALLY_SLOTS],
                   const GrowthPath paths[GROWTH_PATHS], unsigned boosted);
/* After restoring the final member, each subsequent tick processes
 * one queued level. Returns true when both phases are complete. */
bool tick_shenron(PartyRecovery *effect, Hero heroes[ALLY_SLOTS]);
#endif
