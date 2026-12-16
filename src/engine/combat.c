#include "combat.h"

uint8_t record_target(AttackSequence *sequence, bool targetsHero, unsigned slot) {
  if(sequence->targetsHero == targetsHero && sequence->slot == slot) {
    sequence->count++;
  } else {
    *sequence = (AttackSequence){.targetsHero=targetsHero, .slot=slot, .count=1};
  }
  return sequence->count;
}

static uint32_t effective_power(const Fighter *fighter) {
  uint32_t power = fighter->power;
  if(fighter->schoolBonusAllowed &&
     (fighter->card.suit == 7 || fighter->card.suit == fighter->school))
    power += power / 4;
  return power & 0xffffff;
}

static unsigned stars(unsigned rank) {
  return rank == 8 ? 10 : rank;
}

static unsigned attack_factor(const Strike *strike) {
  const Fighter *attacker = &strike->attacker;
  unsigned rank = strike->useDefenseCard ? attacker->card.defense : attacker->card.attack;
  unsigned strength = attacker->strength + 2 * strike->bonus;
  if(strike->doubleStrength) strength *= 2;
  return (uint8_t)(stars(rank) + 4) * (unsigned)(uint8_t)strength;
}

static unsigned defense_factor(const Strike *strike) {
  unsigned defense = strike->target.defense;
  if(strike->halveDefense) defense /= 2;
  if(strike->weakenDefense) defense = defense / 2 + defense / 4;
  unsigned rank = stars(strike->target.card.defense);
  unsigned remaining = rank > strike->attackNumber ? rank - strike->attackNumber : 0;
  return (uint8_t)(remaining + 5) * defense / 10;
}

DamageRoll calculate_damage(const Strike *strike) {
  uint32_t attack = effective_power(&strike->attacker);
  uint32_t defense = effective_power(&strike->target);
  uint64_t force = (uint64_t)attack * attack_factor(strike) + attack;
  uint64_t resistance = (uint64_t)defense * defense_factor(strike);
  resistance /= strike->doubleDamage ? 16 : 8;

  /* The original divides two unsigned 40-bit values. A negative
   * numerator wraps and zero resistance produces all ones. */
  const uint64_t limit = (UINT64_C(1) << 40) - 1;
  uint64_t numerator = (force - defense) & limit;
  uint64_t damage = resistance ? numerator / resistance : limit;
  unsigned maxHp = strike->target.maxHp;
  unsigned grade;
  if(force < defense) grade = damage < 20 ? 1 : 0;
  else if(!damage) grade = 1;
  else if(damage >= maxHp - maxHp / 4) grade = 4;
  else if(damage >= maxHp / 8) grade = 3;
  else grade = 2;
  return (DamageRoll){damage > 0xffffff ? 0xffffff : (uint32_t)damage, grade};
}

HitRules enemy_hit_rules(unsigned type, unsigned group, bool swapped) {
  HitRules rules = {.survive = group == 0x51 && !swapped};
  switch(type) {
    case 0x35: rules.defeatThreshold = 300; break;
    case 0x36: rules.defeatThreshold = 20; break;
    case 0x1e: rules.defeatThreshold = 30; break;
    case 0x37: rules.defeatThreshold = 50; break;
  }
  return rules;
}

HitResult apply_hit(uint16_t hp, uint32_t damage, HitRules rules) {
  if(rules.protectedTarget) damage = 0;
  if(damage >= hp) return rules.survive ? (HitResult){1, false} : (HitResult){0, true};
  uint16_t remaining = hp - damage;
  if(remaining <= rules.defeatThreshold) return (HitResult){rules.defeatThreshold, true};
  return (HitResult){remaining, false};
}
