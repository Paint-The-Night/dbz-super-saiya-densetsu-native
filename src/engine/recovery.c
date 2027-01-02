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

static void apply_growth_stats(Hero *hero, const Level *next) {
  hero->power = (hero->power + next->powerGain) & 0xffffff;
  hero->rating = next->rating;
  hero->maxHp = next->maxHp;
  hero->maxKi += next->kiGain;
}

static bool recovery_growth(const Hero *hero) {
  return hero->hp < 6 &&
         (hero->path == PATH_GOKU || hero->path == PATH_GOHAN || hero->path == PATH_VEGETA);
}

/* $01:A146 runs combined recovery but clears the queued level scene.
 * Critical HP can change the stats without changing level or experience. */
void prepare_dende_recovery(Hero *hero, const GrowthPath paths[GROWTH_PATHS], bool boosted) {
  if(!hero->hp) hero->withdrawn = true; /* Restoring HP leaves the participation bit alone. */
  if(boosted || !recovery_growth(hero)) return;
  const Level *next = hero_level(paths,hero->path,hero->level+1);
  if(next) apply_growth_stats(hero,next);
}

bool begin_battle_recovery(BattleRecovery *effect, unsigned type, Hero *hero,
                           const GrowthPath paths[GROWTH_PATHS], bool boosted) {
  RecoveryGoal goal;
  if(!plan_recovery(&goal, type, hero)) return false;
  *effect = (BattleRecovery){.goal=goal};
  if((type != FULL_HP_CARD && type != FULL_RECOVERY_CARD) || !recovery_growth(hero)) return true;

  /* $01:DCD3 leaves the recovery scene enabled at the level cap. */
  const Level *next = hero_level(paths, hero->path, hero->level+1);
  if(next && boosted) return true;
  effect->refillKi = true;
  if(!next) return true;
  effect->growth = next;
  apply_growth_stats(hero,next);
  effect->goal.hp = hero->maxHp;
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

static unsigned next_living(const Hero heroes[ALLY_SLOTS], unsigned slot) {
  while(slot < ALLY_SLOTS && !hero_available(&heroes[slot])) slot++;
  return slot;
}

bool begin_shenron(PartyRecovery *effect, Hero heroes[ALLY_SLOTS],
                   const GrowthPath paths[GROWTH_PATHS], unsigned boosted) {
  unsigned first = next_living(heroes,0);
  if(first == ALLY_SLOTS) return false;
  Hero *lead = &heroes[first];
  *effect = (PartyRecovery){.first=first,.slot=first,.goal={lead->maxHp,lead->maxKi}};
  if(!paths) return true;

  /* $01:E21A queues the low-HP fighter for a level. $01:DCEA still
   * uses the first recovery slot for the stats, even for later matches.
   * It updates the HP goal but keeps the original Ki goal. */
  static const unsigned candidates[] = {PATH_GOKU,PATH_GOHAN,PATH_VEGETA};
  for(unsigned n = 0; n < sizeof candidates/sizeof *candidates; n++) {
    for(unsigned i = first; i < ALLY_SLOTS; i++) {
      const Hero *hero = &heroes[i];
      if(!hero_available(hero) || hero->path != candidates[n]) continue;
      if(hero->hp >= 6) break;
      unsigned entry = effect->count++;
      effect->selections[entry] = i;
      effect->levels[entry] = hero_level(paths,hero->path,hero->level+1);
      if(effect->levels[entry] && !(boosted & (1u<<i))) {
        const Level *next = hero_level(paths,lead->path,lead->level+1);
        if(next) {
          apply_growth_stats(lead,next);
          effect->powerGain += next->powerGain;
        }
        effect->goal.hp = lead->maxHp;
      }
      break;
    }
  }
  return true;
}

bool tick_shenron(PartyRecovery *effect, Hero heroes[ALLY_SLOTS]) {
  /* $05:C8BA consumes one selection even at the level cap. Stat
   * changes already happened during recovery. Only level and XP
   * belong to this part of the sequence. */
  if(effect->count && effect->current == effect->count) return true;
  if(effect->awarding) {
    unsigned entry = effect->current++;
    Hero *target = &heroes[effect->selections[entry]];
    if(effect->levels[entry]) {
      target->experience = effect->levels[entry]->experience;
      target->level++;
    }
    if(effect->current == effect->count) {
      effect->awarding = false;
      return true;
    }
    effect->slot = effect->selections[effect->current];
    return false;
  }
  Hero *hero = &heroes[effect->slot];
  if(!tick_recovery(hero,effect->goal)) return false;
  unsigned next = next_living(heroes,effect->slot+1);
  if(next < ALLY_SLOTS) {
    effect->slot = next;
    effect->goal = (RecoveryGoal){heroes[next].maxHp,heroes[next].maxKi};
    return false;
  }
  if(!effect->count) return true;
  hero->ki = (hero->ki & 0xff00) | (hero->maxKi & 255);
  effect->awarding = true;
  effect->slot = effect->selections[0];
  return false;
}
