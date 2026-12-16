#include "combat.h"

static bool has_priority(Initiative candidate, Initiative best, RandomStreams *rng) {
  if(candidate.state != READY_TO_ACT) return false;
  if(candidate.card.attack != best.card.attack) return candidate.card.attack > best.card.attack;
  if(candidate.card.defense != best.card.defense) return candidate.card.defense > best.card.defense;
  if(candidate.rating != best.rating) return candidate.rating > best.rating;
  return (next_random(&rng->first) & 64) != 0;
}

Turn next_turn(const BattleRound *round, RandomStreams *rng) {
  Turn turn = {ROUND_OVER, 0};
  Initiative best = {0};
  bool committed = false;
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    Initiative ally = round->allies[i];
    if(ally.state != UNCOMMITTED) committed = true;
    if(has_priority(ally, best, rng)) {
      best = ally;
      turn = (Turn){ALLY_TURN, i};
    }
  }
  /* An ally who already acted still enables the enemy phase. */
  if(!committed) return turn;
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
    Initiative enemy = round->enemies[i];
    if(has_priority(enemy, best, rng)) {
      best = enemy;
      turn = (Turn){ENEMY_TURN, i};
    }
  }
  return turn;
}

bool can_use_technique(const MoveList *moves, uint16_t ki) {
  if(!ki || moves->count <= 1 || moves->count > MAX_MOVES) return false;
  /* The eligibility scan starts at byte two and stops before the list
   * length. It always tests the first technique, even for a pair. */
  unsigned end = moves->count == 2 ? 2 : moves->count - 1;
  for(unsigned i = 1; i < end; i++)
    if(moves->entries[i].kiCost <= ki) return true;
  return false;
}

static const unsigned enemy_columns[ENEMY_SLOTS] = {3, 1, 0, 2, 4};

void start_commands(CommandMenu *menu, const BattleRound *round, const PlayerHand *hand) {
  menu->step = COMMANDS_DONE;
  if(!hand->count) return;
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    if(menu->heroes[i].available && round->allies[i].state == UNCOMMITTED) {
      menu->step = CHOOSE_HERO;
      menu->cursor = i;
      return;
    }
  }
}

bool confirm_command(CommandMenu *menu, BattleRound *round, PlayerHand *hand,
                     const EnemyParty *party) {
  unsigned cursor = menu->cursor;
  if(menu->step == CHOOSE_HERO) {
    if(cursor >= ALLY_SLOTS || !menu->heroes[cursor].available ||
       round->allies[cursor].state != UNCOMMITTED) return false;
    menu->hero = cursor;
    menu->cursor = 0;
    menu->step = CHOOSE_CARD;
    return true;
  }
  if(menu->hero >= ALLY_SLOTS || hand->count > HAND_SIZE) return false;
  CommandHero hero = menu->heroes[menu->hero];
  if(menu->step == CHOOSE_CARD) {
    if(cursor >= hand->count) return false;
    unsigned suit = hand->cards[cursor].suit;
    unsigned column = 0;
    if(suit == 5 && hero.canUseTechnique) {
      menu->step = CHOOSE_TECHNIQUE;
    } else if(suit != 5 && (hero.forceAuto || suit == 7 || suit == hero.school)) {
      menu->step = CONFIRM_AUTO;
    } else {
      while(column < ENEMY_SLOTS && !party->slots[enemy_columns[column]].present) column++;
      if(column == ENEMY_SLOTS) return false;
      menu->step = CHOOSE_TARGET;
    }
    menu->card = cursor;
    menu->cursor = column;
    return true;
  }
  unsigned target = AUTO_TARGET;
  if(menu->step == CHOOSE_TARGET) {
    if(cursor >= ENEMY_SLOTS || !party->slots[enemy_columns[cursor]].present) return false;
    target = enemy_columns[cursor];
  } else if(menu->step != CONFIRM_AUTO || cursor != 0) return false;

  BattleCard card;
  if(!play_card(hand, menu->card, &card)) return false;
  round->allies[menu->hero] = (Initiative){card, hero.rating, READY_TO_ACT};
  menu->targets[menu->hero] = target;
  start_commands(menu, round, hand);
  return true;
}


unsigned resolve_target(const EnemyParty *party, unsigned target) {
  unsigned slot = target == AUTO_TARGET ? 0 : target;
  if(slot >= ENEMY_SLOTS) return ENEMY_SLOTS;
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
    if(party->slots[slot].present) return slot;
    slot = (slot + 1) % ENEMY_SLOTS;
  }
  return ENEMY_SLOTS;
}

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
