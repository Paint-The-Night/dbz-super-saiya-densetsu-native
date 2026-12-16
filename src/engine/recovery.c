#include "growth.h"
#include "recovery.h"

static uint16_t restore(unsigned value, unsigned amount, unsigned limit) {
  return value + amount < limit ? value + amount : limit;
}

bool plan_recovery(RecoveryGoal *goal, unsigned type, const Hero *hero) {
  if(!hero_available(hero)) return false;
  RecoveryGoal next = {hero->hp, hero->ki};
  switch(type) {
    case FULL_HP_CARD: next.hp = hero->maxHp; break;
    case HP_50_CARD: next.hp = restore(hero->hp, 50, hero->maxHp); break;
    case HP_25_CARD: next.hp = restore(hero->hp, 25, hero->maxHp); break;
    case FULL_KI_CARD: next.ki = hero->maxKi; break;
    case KI_10_CARD: next.ki = restore(hero->ki, 10, hero->maxKi); break;
    case FULL_RECOVERY_CARD:
      next.hp = hero->maxHp;
      next.ki = hero->maxKi;
      break;
    default: return false;
  }
  if(next.hp <= hero->hp && next.ki <= hero->ki) return false;
  *goal = next;
  return true;
}

bool tick_recovery(Hero *hero, RecoveryGoal goal) {
  if(hero->hp < goal.hp) hero->hp = restore(hero->hp, 11, goal.hp);
  if(hero->ki < goal.ki) hero->ki = restore(hero->ki, 4, goal.ki);
  return hero->hp >= goal.hp && hero->ki >= goal.ki;
}

bool begin_battle_recovery(BattleRecovery *effect, unsigned type, Hero *hero,
                           const GrowthPath paths[GROWTH_PATHS], bool boosted) {
  RecoveryGoal goal;
  if(!plan_recovery(&goal, type, hero)) return false;
  *effect = (BattleRecovery){.goal=goal};
  if((type != FULL_HP_CARD && type != FULL_RECOVERY_CARD) || hero->hp >= 6 ||
     (hero->path != PATH_GOKU && hero->path != PATH_GOHAN && hero->path != PATH_VEGETA)) return true;

  /* $01:DCD3 leaves the recovery scene enabled at the level cap. */
  const Level *next = hero_level(paths, hero->path, hero->level+1);
  if(next && boosted) return true;
  effect->refillKi = true;
  if(!next) return true;
  effect->growth = next;
  hero->power = (hero->power + next->powerGain) & 0xffffff;
  hero->rating = next->rating;
  hero->maxHp = effect->goal.hp = next->maxHp;
  hero->maxKi += next->kiGain;
  if(type == FULL_RECOVERY_CARD) effect->goal.ki = hero->maxKi;
  return true;
}

void finish_battle_recovery(Hero *hero, const BattleRecovery *effect) {
  /* $01:DDB0 copies only the low byte of maximum Ki. */
  if(effect->refillKi) hero->ki = (hero->ki & 0xff00) | (hero->maxKi & 255);
  if(effect->growth) {
    hero->experience = effect->growth->experience;
    hero->level++;
  }
}
