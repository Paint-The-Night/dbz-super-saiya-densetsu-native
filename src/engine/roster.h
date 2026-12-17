#ifndef ENGINE_ROSTER_H
#define ENGINE_ROSTER_H
#include "battle.h"

/* Numeric suffixes distinguish records with the same display name.
 * They indicate the record index except for Frieza's four forms and
 * the gravity training sequence. */
enum {
  F_GOKU, F_PICCOLO, F_RADITZ, F_KAIWAREMAN, F_KYUKONMAN,
  F_COPYMAN, F_SAIBAMAN, F_TENNENMAN, F_JINKOMAN, F_GOHAN,
  F_KRILLIN, F_TIEN, F_YAMCHA, F_CHIAOTZU, F_NAPPA,
  F_VEGETA, F_GOHAN16, F_VEGETA17, F_APPULE, F_LEMON,
  F_ORLEN, F_BANAN, F_GUREPPU, F_PEACH, F_CUI,
  F_GURIN, F_STROCK, F_DODORIA, F_GOMAN, F_APRICO,
  F_ZARBON, F_ZARBONCHANGED, F_AVOCADO, F_MANDARIN, F_NAIL,
  F_TSUMURI, F_MAIMA, F_GULDO, F_ZERA, F_PURIN,
  F_RECOOME, F_AASU, F_SOFUTO, F_BURTER, F_MARIGAN,
  F_JAN, F_JEICE, F_PANIRA, F_MUSU, F_GINYU,
  F_MIRUGA, F_RAKUTO, F_KINGKAI, F_FRIEZA1, F_FRIEZA2,
  F_FRIEZA3, F_FRIEZA4, F_GOKU57, F_GOKU58, F_GOKU59,
  F_GOKU60, F_PICCOLO61, F_PICCOLO62, F_GOHAN63, F_KRILLIN64,
  F_KRILLIN65, F_GOHAN66, F_KRILLIN67, F_TIEN68, F_YAMCHA69,
  F_CHIAOTZU70, F_TIEN71, F_YAMCHA72, F_CHIAOTZU73, F_VEGETA74,
  F_VEGETA75, F_GOHAN76, F_GOHAN77, F_FRIEZA78, F_VEGETA79,
  F_VEGETA80, F_RADITZ81, F_UNKNOWN82, F_YAJIROBE, F_CARGO,
  F_GRAVITY1, F_GRAVITY2, F_GRAVITY3, F_GRAVITY4, F_GRAVITY5,
  F_GRAVITY6, F_GRAVITY7, F_GRAVITY8, F_GRAVITY9, F_GRAVITY10,
  F_GRAVITY11, F_RADITZ96, F_DENDE, F_GINYU98, F_FRIEZA99,
  F_FRIEZA100, F_PICCOLO101, F_GOHAN102, F_NAIL103, F_FRIEZA104,
  REV1_ENEMIES, REV1_GROUPS = 112, MOVE_PATTERNS = 17
};

typedef struct {
  uint8_t school, level;
  uint16_t hp, ki;
  uint32_t power;
  uint8_t defense, rating;
  uint32_t experience;
} FighterStats;

typedef struct {
  uint8_t id, parameter;
  uint16_t strength;
} Technique;

typedef struct {
  unsigned count;
  Technique moves[MAX_MOVES];
} TechniqueSet;

extern const FighterStats fighter_stats[REV1_ENEMIES];
typedef struct { uint8_t weight, card; } CardDrop;
extern const CardDrop card_drops[REV1_GROUPS][2];
extern const EnemyFormation standard_groups[REV1_GROUPS];
extern const uint16_t power_variation[8];
extern const uint8_t technique_costs[KI_COST_COUNT];
extern const uint8_t move_patterns[MOVE_PATTERNS][MOVE_CYCLE];
extern const uint8_t fighter_pattern[REV1_ENEMIES];

unsigned technique_owner(unsigned fighter);
const TechniqueSet *fighter_techniques(unsigned fighter);
bool standard_moves(MoveList *out, unsigned fighter);
#endif
