#include "roster.h"
#include "growth.h"
#include "progression.h"

/* $05:B131. A winning entry resets the draw to 15. This still
 * permits a second guaranteed card when both weights are 16. */
CardDrops victory_cards(unsigned group, unsigned sample) {
  CardDrops result = {{NO_CARD_DROP,NO_CARD_DROP,NO_CARD_DROP}};
  if(group >= REV1_GROUPS) return result;
  unsigned draw = sample%16, count = 0;
  for(unsigned i = 0; i < 2; i++) {
    CardDrop entry = card_drops[group][i];
    if(draw < entry.weight) {
      result.cards[count++] = entry.card;
      draw = 15;
    } else draw -= entry.weight;
  }
  if(group == 54 && !count) result.cards[0] = HP_25_CARD;
  if(group == 104) result.cards[2] = MAX_DEFENSE_CARD;
  return result;
}

/* $05:C41F. The last exit restores the pending result instead of
 * playing the return sound. State seven advances the event counter. */
const uint8_t battle_exit_states[BATTLE_EXITS] = {
  7,7,7,7,7, 0,0,0,0,0, 8,8,0,0,2
};

bool scripted_battle_exit(BattleExit *out, unsigned scene, unsigned savedResult) {
  unsigned index = scene-FIRST_BATTLE_EXIT;
  if(!out || index >= BATTLE_EXITS) return false;
  unsigned state = battle_exit_states[index];
  bool restore = index == BATTLE_EXITS-1;
  *out = (BattleExit){.state=state, .result=restore ? savedResult : 0,
                      .advance=state == 7, .playSound=!restore};
  return true;
}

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

const Level *hero_level(const GrowthPath paths[GROWTH_PATHS], unsigned path, unsigned level) {
  if(!paths || path >= GROWTH_PATHS || !level || level > MAX_LEVEL) return NULL;
  /* The fixed-stat recruits share the first experience table but cannot
   * gain levels. Their advancement cap is zero. */
  const GrowthPath *table = paths[path].fixedStats ? &paths[PATH_GOKU] : &paths[path];
  if(level > table->maximum) return NULL;
  return &table->levels[level-1];
}

bool refresh_hero_rating(Hero *hero, const GrowthPath paths[GROWTH_PATHS]) {
  if(!hero || !paths || hero->path >= GROWTH_PATHS) return false;
  if(hero->type == F_CARGO) {
    hero->rating = 1;
    return true;
  }
  const GrowthPath *path = &paths[hero->path];
  unsigned level = hero->level < path->minimum ? path->minimum : hero->level;
  if(!level || level > MAX_LEVEL) return false;
  const Level *row = level == path->formLevel ? &path->levels[level-1]
                                              : hero_level(paths, hero->path, level);
  if(!row) return false;
  hero->level = level;
  hero->rating = row->rating;
  return true;
}

bool enter_hero_form(Hero *hero, const GrowthPath paths[GROWTH_PATHS], uint8_t type) {
  if(!hero || !paths || hero->path >= GROWTH_PATHS || !hero_available(hero)) return false;
  const GrowthPath *path = &paths[hero->path];
  if(!path->formLevel || path->formLevel > MAX_LEVEL) return false;
  const Level *row = &path->levels[path->formLevel-1];
  hero->type = type;
  hero->level = path->formLevel;
  hero->power = row->powerGain;
  hero->hp = hero->maxHp = row->maxHp;
  hero->ki = hero->maxKi = row->kiGain;
  hero->rating = row->rating;
  return true;
}

bool create_hero(Hero *hero, const GrowthPath paths[GROWTH_PATHS], const EnemyCatalog *catalog,
                 unsigned path, unsigned level) {
  if(!hero || !paths || !catalog || !catalog->types || path >= GROWTH_PATHS) return false;
  const GrowthPath *growth = &paths[path];
  if(growth->heroType >= catalog->typeCount) return false;
  if(level < growth->minimum) level = growth->minimum;
  const Level *row = hero_level(paths, path, level);
  if(!row) return false;
  Hero recruit = {.active=true, .type=growth->heroType, .path=path, .level=level,
                  .power=row->powerGain, .rating=row->rating, .experience=row->experience,
                  .maxHp=row->maxHp, .maxKi=row->kiGain};
  if(growth->fixedStats) {
    const EnemyType *stats = &catalog->types[recruit.type];
    recruit.level = stats->level;
    recruit.power = stats->power;
    recruit.rating = stats->rating;
    recruit.maxHp = stats->hp;
    recruit.maxKi = stats->ki;
  }
  recruit.hp = recruit.maxHp;
  recruit.ki = recruit.maxKi;
  *hero = recruit;
  return true;
}

GrowthResult award_experience(Hero *hero, const GrowthPath paths[GROWTH_PATHS], uint32_t amount) {
  if(!hero->active || hero->type == F_VEGETA74) return NO_LEVEL_CHANGE;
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
