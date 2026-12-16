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
