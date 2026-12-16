#ifndef ENGINE_ENCOUNTER_H
#define ENGINE_ENCOUNTER_H
#include "progression.h"
#include "tactics.h"

/* The catalog and parallel move lists must outlive the encounter. */
typedef struct {
  const EnemyCatalog *catalog;
  const MoveList *moves;
  const uint8_t *kiCosts;
  const GrowthPath *growth;
} BattleRules;

typedef struct {
  ResolvedMove move;
  bool groupAttack, transform;
} PlannedMove;

typedef struct {
  PlannedMove heroes[ALLY_SLOTS], enemies[ENEMY_SLOTS];
  bool ready;
} RoundOrders;

typedef enum { NO_BATTLE, ENTER_COMMANDS, TAKING_TURNS, NEED_CARDS, VICTORY, DEFEAT } BattlePhase;
typedef struct {
  BattleRules rules;
  BattlePhase phase;
  unsigned group;
  Hero heroes[ALLY_SLOTS];
  EnemyParty enemies;
  PlayerHand hand;
  BattleRound round;
  CommandMenu menu;
  uint8_t heroCycles[ALLY_SLOTS];
  EnemyCommand plans[ENEMY_SLOTS];
  RoundOrders orders;
  TacticalMemory tactics;
  bool autoHeroes, marked[ALLY_SLOTS];
  uint8_t previousMask, lookupFamily;
  AttackSequence sequence;
  BattleRewards rewards;
} Encounter;

/* The host supplies decisions and random samples made at separate points
 * in the animation. Enemy targets are hero slot numbers. */
typedef struct {
  unsigned enemyTarget;
  uint16_t accuracy, followUp, counter;
  uint8_t action;
  bool blockReactions;
} TurnInput;

typedef struct {
  Turn actor;
  unsigned target;
  ResolvedMove move;
  Accuracy accuracy;
  uint8_t score;
  DamageRoll damage;
  HitResult hit;
  bool followedUp, countered;
  DamageRoll reactionDamage;
  HitResult reactionHit;
} TurnResult;

/* Begin with occupied slots, initialized stats and cards already dealt.
 * Supply a fresh hand and enemy cards between rounds. */
bool begin_encounter(Encounter *battle, BattleRules rules, unsigned group,
                     const Hero heroes[ALLY_SLOTS], const EnemyParty *enemies,
                     const PlayerHand *hand);
bool begin_round(Encounter *battle, const PlayerHand *hand, const BattleCard cards[ENEMY_SLOTS]);
/* Assign cards from a fresh command menu in descending power order.
 * Only a guest without a card needs a deck, random streams and phase. */
bool battle_auto(Encounter *battle, const PlayerDeck *deck, RandomStreams *rng, uint8_t phase);
bool battle_confirm(Encounter *battle, unsigned cursor);
/* Optional preview after commands. The first turn also prepares orders
 * if needed. Repeating this call does not consume additional draws. */
bool prepare_round_moves(Encounter *battle, RandomStreams *rng);
/* Resolve one ordinary single-target turn. On invalid input, the entire
 * encounter, initiative seeds and output stay unchanged. */
bool play_turn(Encounter *battle, RandomStreams *rng, TurnInput input, TurnResult *result);
#endif
