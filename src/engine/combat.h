#ifndef ENGINE_COMBAT_H
#define ENGINE_COMBAT_H
#include "battle.h"

enum { MOVE_ENERGY_WAVE = 10 };

typedef enum { UNCOMMITTED, READY_TO_ACT, ALREADY_ACTED } TurnState;
typedef struct {
  BattleCard card;
  uint8_t rating;
  TurnState state;
} Initiative;
typedef struct {
  Initiative allies[ALLY_SLOTS], enemies[ENEMY_SLOTS];
} BattleRound;
typedef enum { ROUND_OVER, ALLY_TURN, ENEMY_TURN, ASSIST_TURN } TurnSide;
typedef struct { TurnSide side; unsigned slot; } Turn;

/* The caller marks a fighter ALREADY_ACTED after resolving the turn. */
Turn next_turn(const BattleRound *round, RandomStreams *rng);

typedef struct {
  unsigned count;
  uint8_t slots[ALLY_SLOTS];
} TargetList;
bool targets_party(bool automatic, TurnSide side, unsigned type, unsigned move);
TargetList group_targets(const BattleRound *round, TurnSide attacker);

typedef struct {
  uint8_t moveIndex, nextPosition;
  bool autoTarget;
} EnemyCommand;

uint8_t cycle_technique(const MoveList *moves, uint16_t ki, uint8_t *nextPosition);
EnemyCommand plan_enemy_command(const MoveList *moves, const Enemy *enemy, uint8_t position);

/* The first hero pays the previous turn's surcharge before
 * adopting the mode selected for the next turn. */
typedef struct {
  uint16_t ki;
  uint8_t type;
  uint32_t power;
  bool surcharge, nextSurcharge;
} KiState;

typedef struct {
  bool firstHero;
  uint8_t moveId, cost;
  uint32_t basePower;
} KiCharge;

/* Returns true when exhaustion restores the fighter's base form. */
bool spend_ki(KiState *state, KiCharge charge);

typedef struct { uint8_t id, offset; } MoveVariant;
MoveVariant attack_variant(uint8_t id, unsigned attackRank);

typedef struct { uint8_t id, parameter, strength; } ResolvedMove;
bool resolve_move(const MoveList *moves, unsigned index, unsigned attackRank,
                  bool move35Active, unsigned move35Count, ResolvedMove *result);

/* Normal command entry. Cursor positions refer to hero slots, packed
 * hand indices or enemy display columns, depending on the current step. */
typedef enum {
  CHOOSE_HERO, CHOOSE_CARD, CHOOSE_TARGET, CONFIRM_AUTO, CHOOSE_TECHNIQUE, CHOOSE_CHARGE,
  DENDE_MESSAGE, CHOOSE_PATIENT, DENDE_HEALING, COMMANDS_DONE
} CommandStep;
enum { AUTO_TARGET = ENEMY_SLOTS };
typedef struct {
  bool available, forceAuto;
  uint8_t school, rating, path;
  uint16_t ki;
  const MoveList *moves;
} CommandHero;
typedef struct {
  bool active, release;
  unsigned hero, moveIndex;
  BattleCard card;
} HeldCharge;
typedef struct {
  HeldCharge charge;
  CommandHero heroes[ALLY_SLOTS];
  unsigned targets[ALLY_SLOTS], moveIndices[ALLY_SLOTS];
  bool pathZeroSurcharge, move33Selected, move35Selected;
  unsigned pendingMove;
  CommandStep step;
  unsigned cursor, hero, card;
} CommandMenu;

/* Convert left-to-right display order to an enemy slot. */
unsigned enemy_at_column(unsigned column);

/* Technique rows omit the basic attack and hidden entries. Returns
 * zero for a missing row. The result indexes the original move list. */
unsigned technique_index(const MoveList *moves, unsigned row);
unsigned technique_cost(const CommandMenu *menu, BattleMove move);
void start_commands(CommandMenu *menu, const BattleRound *round, const PlayerHand *hand);
bool confirm_command(CommandMenu *menu, BattleRound *round, PlayerHand *hand,
                     const EnemyParty *party);

bool assign_auto_card(CommandMenu *menu, BattleRound *round, PlayerHand *hand,
                      unsigned slot, uint8_t *position);

/* Ordinary attacks search forward from the chosen slot, wrapping once.
 * Returns ENEMY_SLOTS when no opponents remain. */
unsigned resolve_target(const EnemyParty *party, unsigned target);

typedef struct {
  uint32_t power;
  uint16_t maxHp;
  BattleCard card;
  uint8_t school, strength, defense;
  bool schoolBonusAllowed;
} Fighter;

/* These checks sample the current random value without advancing it. */
typedef struct {
  Fighter attacker, target;
  uint8_t attackNumber, parameter, targetRating;
  bool forced, targetDisabled, openingAdvantage;
} Accuracy;

/* Number of successful rolls out of four at $05:BA04. */
unsigned power_attack_chance(const Fighter *attacker, const Fighter *defender);
unsigned finish_basic_action(unsigned base, bool flying, bool kick, const Accuracy *attack, uint16_t roll);
uint8_t hit_score(const Accuracy *attack, uint16_t roll);

typedef struct {
  Accuracy attack;
  uint8_t action, attackerLevel, targetLevel, attackerRating, score, grade;
  bool countering, blocked, retryOnMiss, restricted;
} Exchange;

typedef struct {
  uint8_t score;
  bool extraAttack;
} FollowUp;

FollowUp check_follow_up(const Exchange *exchange, uint16_t roll);
bool can_counter(const Exchange *exchange, uint16_t roll);

typedef struct {
  bool targetsHero;
  unsigned slot;
  uint8_t count;
} AttackSequence;

/* Switching sides or slots resets the count, even if the attacker stays the same. */
uint8_t record_target(AttackSequence *sequence, bool targetsHero, unsigned slot);

uint8_t technique_bonus(unsigned move, bool schoolBonusAllowed, bool held, uint16_t sample);

typedef struct {
  Fighter attacker, target;
  uint8_t attackNumber, bonus;
  bool useDefenseCard, doubleStrength, halveDefense, weakenDefense, doubleDamage;
} Strike;

typedef struct {
  uint32_t damage;
  uint8_t grade;
} DamageRoll;

enum { MOVE_RULE_COUNT = 65 };
extern const uint8_t move_rules[MOVE_RULE_COUNT];
void apply_contact_rules(unsigned move, uint8_t *score, DamageRoll *roll);

typedef enum {
  NO_DISABLE, POWER_DISABLE, SINGLE_DISABLE, GROUP_DISABLE, HIT_DISABLE
} DisableKind;

typedef struct {
  DisableKind kind;
  uint8_t turnsLeft;
  bool active;
} TurnStatus;

/* Return the duration inflicted by this hit, before stacking. */
extern const uint8_t disableDurations[2][4], kiDrainDivisors[2][8];
unsigned disable_target(TurnStatus *status, unsigned move, const Accuracy *attack,
                        unsigned sample, uint8_t *score, DamageRoll *roll);
bool skip_disabled_turn(TurnStatus *status);
void finish_status_round(TurnStatus *status);

/* Check the final grade after any action-specific overrides. */
typedef enum { ATTACK_MISSED, GRADE_ZERO, NO_DAMAGE, DEAL_DAMAGE } Impact;
Impact classify_impact(unsigned score, DamageRoll roll);

DamageRoll calculate_damage(const Strike *strike);

/* These techniques replace the ordinary HP hit. */
uint16_t transfer_hp(uint16_t *attacker, uint16_t *target, unsigned score, DamageRoll *roll);
uint16_t drain_ki(const Strike *strike, uint16_t *target, unsigned score,
                  DamageRoll *roll, unsigned sample);
uint32_t raise_power(unsigned type, uint32_t power);
uint8_t reduced_defense(uint8_t defense);
unsigned bolster_enemy(EnemyParty *party, RandomStreams *rng);
/* Normal extra strike against the same target. The original action's
 * technique-specific defense modifiers do not carry over. */
DamageRoll follow_up_damage(AttackSequence *sequence, Strike attack, uint8_t basicStrength);

typedef struct {
  uint16_t hp;
  bool defeated;
} HitResult;

typedef struct {
  bool protectedTarget, survive;
  uint16_t defeatThreshold;
} HitRules;

/* Heroes normally use zeroed rules. Some scripted opponents have
 * positive defeat thresholds or survive a lethal blow on one HP. */
HitRules enemy_hit_rules(unsigned type, unsigned group, bool swapped);
HitResult apply_hit(uint16_t hp, uint32_t damage, HitRules rules);
#endif
