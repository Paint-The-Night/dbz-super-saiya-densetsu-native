#include "progression.h"

void begin_rewards(BattleRewards *rewards, const EnemyParty *party) {
  rewards->experience = 0;
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
    const Enemy *enemy = &party->slots[i];
    rewards->opponents.type[i] = enemy->present ? enemy->type : EMPTY_ENEMY;
  }
}

bool count_defeat(BattleRewards *rewards, const EnemyCatalog *catalog, unsigned slot) {
  if(slot >= ENEMY_SLOTS) return false;
  unsigned type = rewards->opponents.type[slot];
  if(type == EMPTY_ENEMY || type >= catalog->typeCount) return false;
  rewards->experience = (rewards->experience + catalog->types[type].experience) & 0xffffff;
  return true;
}

GrowthResult award_experience(Hero *hero, const GrowthPath paths[GROWTH_PATHS], uint32_t amount) {
  if(!hero->active || hero->type == 0x4a) return NO_LEVEL_CHANGE;
  if(hero->path >= GROWTH_PATHS) return INVALID_GROWTH;
  const GrowthPath *path = &paths[hero->path];
  if(path->maximum > MAX_LEVEL || path->minimum > path->maximum) return INVALID_GROWTH;
  hero->experience = (hero->experience + amount) & 0xffffff;
  if(hero->level >= path->maximum) return NO_LEVEL_CHANGE;
  if(hero->level < path->minimum) hero->level = path->minimum;
  unsigned start = hero->level;
  while(hero->level < path->maximum) {
    const Level *next = &path->levels[hero->level];
    /* The game tests the sign of the 24-bit difference, including wrap. */
    uint32_t difference = (next->experience - hero->experience) & 0xffffff;
    if(difference && difference < 0x800000) break;
    hero->level++;
    hero->power = (hero->power + next->powerGain) & 0xffffff;
    hero->hp = hero->maxHp = next->maxHp;
    hero->maxKi += next->kiGain;
    hero->ki = hero->maxKi;
    hero->rating = next->rating;
  }
  return hero->level > start ? LEVEL_UP : NO_LEVEL_CHANGE;
}
