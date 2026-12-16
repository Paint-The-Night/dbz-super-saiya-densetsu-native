#ifndef ENGINE_PROGRESSION_H
#define ENGINE_PROGRESSION_H
#include "battle.h"

typedef struct {
  EnemyFormation opponents;
  uint32_t experience;
} BattleRewards;

void begin_rewards(BattleRewards *rewards, const EnemyParty *party);
bool count_defeat(BattleRewards *rewards, const EnemyCatalog *catalog, unsigned slot);

enum { GROWTH_PATHS = 13, MAX_LEVEL = 48 };
typedef struct {
  uint32_t experience, powerGain;
  uint16_t maxHp, kiGain;
  uint8_t rating;
} Level;
typedef struct {
  uint8_t minimum, maximum;
  Level levels[MAX_LEVEL];
} GrowthPath;

typedef struct {
  bool active;
  uint8_t type, path, level, rating;
  uint32_t experience, power;
  uint16_t hp, maxHp, ki, maxKi;
} Hero;

typedef enum { INVALID_GROWTH, NO_LEVEL_CHANGE, LEVEL_UP } GrowthResult;
/* Each eligible hero receives the full award. Level entries are indexed
 * from zero, while a hero's first level is one. */
GrowthResult award_experience(Hero *hero, const GrowthPath paths[GROWTH_PATHS], uint32_t amount);
#endif
