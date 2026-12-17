#ifndef ENGINE_TACTICS_H
#define ENGINE_TACTICS_H
#include "combat.h"

enum { KEEP_MOVE = 255, BOOST_LEVELS = 38, ATTACK_RANKS = 8 };
typedef struct { uint8_t factors[BOOST_LEVELS][ATTACK_RANKS]; } PowerBoostTable;

/* Move $33 adds half the product of base power and a level/card factor. */
bool boosted_power(const PowerBoostTable *table, unsigned level, unsigned rank,
                   uint32_t base, uint32_t *result);

typedef struct {
  uint16_t hp, maxHp, maxKi;
  uint32_t power;
  bool active, marked;
  uint8_t path, school;
} TacticalHero;

typedef struct {
  TacticalHero heroes[ALLY_SLOTS];
  unsigned heroCount, enemyCount;
  uint32_t enemyPower[ENEMY_SLOTS];
  uint16_t enemyHp, enemyMaxHp;
  uint16_t ki;
  uint8_t type, slot, attackRank;
  /* Original attack family for an already-resolved variant, or zero. */
  uint8_t priorFamily;
  /* One fighter reuses the previous slot mask instead of computing it. */
  uint8_t previousMask;
} TacticalView;

typedef struct {
  uint8_t specialUsed, recoveryUsed, thresholdsChecked;
  bool surcharge, charging, releaseCharge;
  uint8_t chargeCount;
} TacticalMemory;

/* Bank 1 announcements. Each basic condition has a group and a solo line. */
enum { TECHNIQUE_LINES = 65, GROUP_EFFECT = 4, SIX_MATCH = 8, SCHOOL_MATCH = 16 };
enum { KI_RISE = 149, POWER_GROUP = 150, ALL_TARGETS = 151, KEEP_LINE = 255,
       GATHER = 182, SUPER_BOMB = 183 };
unsigned basic_attack_line(unsigned condition, bool solo, unsigned pending);
extern const uint8_t technique_lines[TECHNIQUE_LINES];

typedef struct {
  unsigned suit, school, opponents;
  bool group;
  uint8_t status; /* Fighter status at the start of the strike. */
  unsigned move;
  bool goku;
} AttackContext;

unsigned attack_message(AttackContext attack, const TacticalMemory *memory, unsigned pending);

typedef enum { NO_CHARGE, BUILD_CHARGE, RELEASE_CHARGE } ChargeEffect;
/* Resolve the charge portion of a move before paying Ki. */
ChargeEffect apply_charge(TacticalMemory *memory, unsigned moveId);

typedef struct {
  uint8_t id, family;
  bool transform;
  /* Rakuto uses the last comparison or family lookup as his mask. */
  uint8_t nextMask, rejectedOffset;
} MoveOverride;

/* A rejected override can still use a one-time opportunity. A family
 * selects a strength row while id identifies the executed technique. */
MoveOverride choose_override(const TacticalView *view, TacticalMemory *memory,
                             const uint8_t costs[KI_COST_COUNT], RandomStreams *rng);

/* An override changes the executed ID but takes parameter and strength
 * from the first row of the selected family. */
bool finish_move(const MoveList *moves, unsigned index, MoveOverride decision,
                 const TacticalView *view, const TacticalMemory *memory,
                 ResolvedMove *move);
#endif
