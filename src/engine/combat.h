#ifndef ENGINE_COMBAT_H
#define ENGINE_COMBAT_H
#include "battle.h"

typedef struct {
  uint32_t power;
  uint16_t maxHp;
  BattleCard card;
  uint8_t school, strength, defense;
  bool schoolBonusAllowed;
} Fighter;

typedef struct {
  bool targetsHero;
  unsigned slot;
  uint8_t count;
} AttackSequence;

/* Switching sides or slots resets the count, even if the attacker stays the same. */
uint8_t record_target(AttackSequence *sequence, bool targetsHero, unsigned slot);

typedef struct {
  Fighter attacker, target;
  uint8_t attackNumber, bonus;
  bool useDefenseCard, doubleStrength, halveDefense, weakenDefense, doubleDamage;
} Strike;

typedef struct {
  uint32_t damage;
  uint8_t grade;
} DamageRoll;

DamageRoll calculate_damage(const Strike *strike);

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
