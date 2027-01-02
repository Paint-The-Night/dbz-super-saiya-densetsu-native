#include "growth.h"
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

bool spend_ki(KiState *state, KiCharge charge) {
  bool surcharge = false;
  if(charge.firstHero) {
    if(charge.moveId == 0x3c) return false;
    surcharge = state->surcharge;
    state->surcharge = state->nextSurcharge;
  }
  unsigned cost = charge.cost + (surcharge ? 10 : 0);
  state->ki = state->ki > cost ? state->ki - cost : 0;
  if(state->ki || !surcharge) return false;
  state->type = 0x39;
  state->power = charge.basePower;
  state->surcharge = state->nextSurcharge = false;
  return true;
}

bool can_use_technique(const MoveList *moves, uint16_t ki) {
  if(!moves || !ki || moves->count <= 1 || moves->count > MAX_MOVES) return false;
  /* The eligibility scan starts at byte two and stops before the list
   * length. It always tests the first technique, even for a pair. */
  unsigned end = moves->count == 2 ? 2 : moves->count - 1;
  for(unsigned i = 1; i < end; i++)
    if(moves->entries[i].kiCost <= ki) return true;
  return false;
}

uint8_t cycle_technique(const MoveList *moves, uint16_t ki, uint8_t *nextPosition) {
  if(!moves->cycle[0]) {
    (*nextPosition)++;
    return 0;
  }
  /* Each rejected move advances the pattern. The original allows 17
   * attempts before falling back to the basic attack. */
  uint8_t position = *nextPosition;
  for(unsigned attempt = 0; attempt < 17; attempt++) {
    if(position >= MOVE_CYCLE || !moves->cycle[position]) position = 0;
    unsigned index = moves->cycle[position++];
    if(index >= moves->count) return 0;
    if(moves->entries[index].kiCost <= ki) {
      *nextPosition = position;
      return index;
    }
  }
  *nextPosition = position + 1;
  return 0;
}

EnemyCommand plan_enemy_command(const MoveList *moves, const Enemy *enemy, uint8_t position) {
  EnemyCommand command = {.nextPosition=position};
  if(enemy->card.suit != 5) {
    command.autoTarget = enemy->card.suit == enemy->school;
    return command;
  }
  if(!can_use_technique(moves, enemy->ki)) return command;
  command.moveIndex = cycle_technique(moves, enemy->ki, &command.nextPosition);
  return command;
}

/* Ties go to the last card examined, even for the defense fallback. */
static unsigned best_card(const PlayerHand *hand, int suit, bool defense) {
  unsigned best = HAND_SIZE, score = 0;
  for(unsigned i = 0; i < hand->count; i++) {
    BattleCard card = hand->cards[i];
    if(suit >= 0 && card.suit != suit) continue;
    unsigned rank = defense ? card.defense : card.attack;
    if(rank >= score) {
      score = rank;
      best = i;
    }
  }
  return best;
}

static unsigned basic_card(const PlayerHand *hand, unsigned school) {
  unsigned own = best_card(hand, school, false);
  if(own != HAND_SIZE) {
    if(hand->cards[own].attack < 5)
      for(unsigned i = 0; i < hand->count; i++)
        if(hand->cards[i].attack >= 5) return i;
    return own;
  }
  unsigned attack = best_card(hand, -1, false);
  if(hand->cards[attack].attack >= 4) return attack;
  unsigned defense = best_card(hand, -1, true);
  return hand->cards[defense].defense >= 4 ? defense : attack;
}

bool assign_auto_card(CommandMenu *menu, BattleRound *round, PlayerHand *hand,
                      unsigned slot, uint8_t *position) {
  if(!hand->count || hand->count > HAND_SIZE || slot >= ALLY_SLOTS ||
     !menu->heroes[slot].available || round->allies[slot].state != UNCOMMITTED) return false;
  const CommandHero *hero = &menu->heroes[slot];
  unsigned index = best_card(hand, 5, false);
  unsigned moveIndex = 0;
  bool basic = index == HAND_SIZE;
  if(!basic) {
    if(can_use_technique(hero->moves, hero->ki)) {
      moveIndex = cycle_technique(hero->moves, hero->ki, position);
      basic = !moveIndex;
    } else {
      /* Without Ki the original keeps the technique card only if every
       * remaining card has suit five. */
      basic = false;
      for(unsigned i = 0; i < hand->count; i++)
        if(hand->cards[i].suit != 5) basic = true;
    }
  }
  if(basic) index = basic_card(hand, hero->school);
  BattleCard card;
  if(!play_card(hand, index, &card)) return false;
  round->allies[slot] = (Initiative){card, hero->rating, READY_TO_ACT};
  menu->targets[slot] = hero->forceAuto || (basic && card.suit == hero->school) ? AUTO_TARGET : 0;
  menu->moveIndices[slot] = moveIndex;
  return true;
}

MoveVariant attack_variant(uint8_t id, unsigned attackRank) {
  /* A selectable move can reserve one or two following rows for stronger
   * variants. Those rows hold the parameters, not the actual move IDs. */
  if(id >= 0x38 && id <= 0x3e) {
    static const uint8_t variants[][3] = {
      {2,3}, {2,3,10}, {6,7,8}, {14,15}, {21,22}, {23,24}, {19,55}
    };
    unsigned tier = id == 0x39 || id == 0x3a
        ? (attackRank >= 4) + (attackRank >= 7) : attackRank >= 6;
    return (MoveVariant){variants[id-0x38][tier], tier};
  }
  return (MoveVariant){id, 0};
}

unsigned technique_index(const MoveList *moves, unsigned row) {
  if(!moves || moves->count > MAX_MOVES) return 0;
  for(unsigned i = 1; i < moves->count; i++) {
    if(moves->entries[i].id == 0xff) continue;
    if(!row) return i;
    row--;
  }
  return 0;
}

unsigned technique_cost(const CommandMenu *menu, BattleMove move) {
  bool surcharge = menu->heroes[menu->hero].path == PATH_GOKU && menu->pathZeroSurcharge;
  return move.kiCost+(surcharge ? 10 : 0);
}

static bool auto_technique(unsigned id) {
  return id == 0x12 || id == 0x1c || id == 0x23 || id == 0x27;
}

/* The battle script expands the set of group moves after planning. */
bool targets_party(bool automatic, TurnSide side, unsigned type, unsigned move) {
  return automatic || auto_technique(move) || move == 0x22 ||
         (side == ENEMY_TURN && type == 0x27 && move == 0x1a);
}

TargetList group_targets(const BattleRound *round, TurnSide attacker) {
  TargetList targets = {0};
  bool enemy = attacker == ENEMY_TURN;
  const Initiative *slots = enemy ? round->allies : round->enemies;
  unsigned count = enemy ? ALLY_SLOTS : ENEMY_SLOTS;
  /* Every present enemy participates. Heroes need a committed card,
   * including heroes who already used theirs this round. */
  for(unsigned i = 0; i < count; i++)
    if(slots[i].state != UNCOMMITTED) targets.slots[targets.count++] = i;
  return targets;
}

unsigned enemy_at_column(unsigned column) {
  static const unsigned slots[ENEMY_SLOTS] = {3, 1, 0, 2, 4};
  return column < ENEMY_SLOTS ? slots[column] : ENEMY_SLOTS;
}

static bool choose_target(CommandMenu *menu, const EnemyParty *party) {
  for(unsigned column = 0; column < ENEMY_SLOTS; column++) {
    if(party->slots[enemy_at_column(column)].present) {
      menu->cursor = column;
      menu->step = CHOOSE_TARGET;
      return true;
    }
  }
  return false;
}

void start_commands(CommandMenu *menu, const BattleRound *round, const PlayerHand *hand) {
  menu->step = COMMANDS_DONE;
  /* Manual orders count Dende without assigning him a card ($03:8243).
   * He can still be selected while fighters are awaiting orders. */
  bool assigned = false;
  for(unsigned i = 0; i < ALLY_SLOTS; i++)
    if(round->allies[i].state == READY_TO_ACT) assigned = true;
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    if(assigned && menu->heroes[i].path == PATH_DENDE) continue;
    if(menu->heroes[i].available && round->allies[i].state == UNCOMMITTED &&
       (hand->count || (menu->charge.active && menu->charge.hero == i))) {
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
    bool held = menu->charge.active && menu->charge.hero == cursor;
    if(cursor >= ALLY_SLOTS || !menu->heroes[cursor].available || (!held && !hand->count) ||
       round->allies[cursor].state != UNCOMMITTED) return false;
    menu->hero = cursor;
    menu->cursor = 0;
    if(menu->heroes[cursor].path == PATH_DENDE) menu->step = DENDE_MESSAGE;
    else menu->step = held ? CHOOSE_CHARGE : CHOOSE_CARD;
    return true;
  }
  if(menu->hero >= ALLY_SLOTS || hand->count > HAND_SIZE) return false;
  CommandHero hero = menu->heroes[menu->hero];
  bool held = menu->charge.active && menu->charge.hero == menu->hero;
  if(menu->step == CHOOSE_CARD) {
    if(cursor >= hand->count) return false;
    unsigned suit = hand->cards[cursor].suit;
    if(suit == 5 && can_use_technique(hero.moves, hero.ki)) {
      menu->step = CHOOSE_TECHNIQUE;
      menu->cursor = 0;
    } else if(suit != 5 && (hero.forceAuto || suit == 7 || suit == hero.school)) {
      menu->step = CONFIRM_AUTO;
      menu->cursor = 0;
    } else if(!choose_target(menu, party)) return false;
    menu->card = cursor;
    menu->pendingMove = 0;
    return true;
  }
  unsigned target = AUTO_TARGET;
  if(menu->step == CHOOSE_CHARGE) {
    if(!held || cursor > 1 || hero.ki < 30) return false;
    menu->charge.release = cursor == 0;
    menu->pendingMove = menu->charge.moveIndex;
    if(menu->charge.release) return choose_target(menu, party);
    target = 0;
  } else if(menu->step == CHOOSE_TECHNIQUE) {
    unsigned index = technique_index(hero.moves, cursor);
    if(!index || menu->card >= hand->count) return false;
    BattleMove move = hero.moves->entries[index];
    if(hero.ki < technique_cost(menu,move)) return false;

    /* Some moves commit immediately, without a second confirmation. */
    if(!hero.forceAuto && !auto_technique(move.id)) {
      if(move.id == 0x35) {
        menu->move35Selected = true;
        target = 0;
      } else {
        if(!choose_target(menu, party)) return false;
        if(move.id == 0x33 && !menu->move33Selected) {
          menu->move33Selected = true;
          menu->pathZeroSurcharge = true;
        }
        menu->pendingMove = index;
        return true;
      }
    }
    menu->pendingMove = index;
  } else if(menu->step == CHOOSE_TARGET) {
    if(cursor >= ENEMY_SLOTS || !party->slots[enemy_at_column(cursor)].present) return false;
    target = enemy_at_column(cursor);
  } else if(menu->step != CONFIRM_AUTO || cursor != 0) return false;

  BattleCard card;
  if(held) card = menu->charge.card;
  else if(!play_card(hand, menu->card, &card)) return false;
  round->allies[menu->hero] = (Initiative){card, hero.rating, READY_TO_ACT};
  menu->targets[menu->hero] = target;
  menu->moveIndices[menu->hero] = menu->pendingMove;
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

unsigned power_attack_chance(const Fighter *attacker, const Fighter *defender) {
  uint32_t power = effective_power(attacker);
  uint32_t resistance = effective_power(defender);
  if(power < 2*resistance) return 0;
  /* Rev 1 shifts the doubled resistance in 24 bits before adding
   * the original attack power. Only the addition checks overflow.
   * In ordinary fights with positive resistance this leaves one
   * chance in four, even for an overwhelmingly strong attacker. */
  uint32_t threshold = power+((4*resistance) & 0xffffff);
  if(threshold > 0xffffff) return 0;
  if(power < threshold || threshold >= 0x800000) return 1;
  return power < 2*threshold ? 2 : 3;
}

/* $05:AF59. Resolve the two overrides after the landscape lookup.
 * These decisions reuse the selector's roll without drawing again. */
unsigned finish_basic_action(unsigned base, bool flying, bool kick, const Accuracy *attack, uint16_t roll) {
  if(kick) return flying ? 14 : 15;
  if((roll & 3) < power_attack_chance(&attack->attacker,&attack->target))
    return flying ? 19 : 20;
  return base;
}

static unsigned stars(unsigned rank) {
  return rank == 8 ? 10 : rank;
}

static unsigned accuracy_points(const Accuracy *attack, uint16_t roll) {
  if(attack->parameter == 255) return 2;
  /* Subtraction wraps before the comparison, including at negative margins. */
  uint8_t margin = attack->parameter - attack->targetRating;
  return margin >= (roll & 15);
}

uint8_t hit_score(const Accuracy *attack, uint16_t roll) {
  if(attack->forced || attack->targetDisabled) return 1;
  unsigned score = 1;
  if(!attack->openingAdvantage) {
    unsigned rank = stars(attack->target.card.attack);
    unsigned threshold = 1 + (rank > attack->attackNumber ? rank - attack->attackNumber : 0);
    score = stars(attack->attacker.card.attack) >= threshold;
    if(effective_power(&attack->attacker) >= effective_power(&attack->target)) score++;
  }
  score += accuracy_points(attack, roll);
  return score >= 2 ? score : 0;
}

FollowUp check_follow_up(const Exchange *e, uint16_t roll) {
  FollowUp none = {0};
  if(e->attack.forced || e->countering || e->blocked) return none;
  if(e->restricted) {
    if(e->score && !e->grade) return none;
  } else {
    if(e->retryOnMiss) {
      if(e->score) return none;
      return (FollowUp){accuracy_points(&e->attack, roll), false};
    }
    switch(e->action) {
      case 0x2a: case 0x5f: case 0x2c: case 0x3a: case 0x3d:
      case 0x5a: case 0x48: case 0x4b: case 0x4d: case 0x59:
        return none;
    }
  }
  if(!e->attack.attacker.schoolBonusAllowed) return none;
  if(e->action != 0x51) {
    uint8_t chance = 10 + e->attackerLevel + e->attackerRating - stars(e->attack.attacker.card.attack);
    if(chance <= e->targetLevel) return none;
    chance -= e->targetLevel;
    if(chance > 24) chance = 24;
    unsigned range = e->action == 0x2f || e->action == 0x43 ? 16 : 32;
    if(roll % range >= chance) return none;
  }
  return (FollowUp){1, true};
}

bool can_counter(const Exchange *e, uint16_t roll) {
  const Accuracy *attack = &e->attack;
  if(e->countering || e->blocked || attack->forced || attack->targetDisabled ||
     (e->score && e->grade >= 2) ||
     e->action >= 0x20 || !attack->target.schoolBonusAllowed) return false;
  unsigned chance = effective_power(&attack->attacker) >= effective_power(&attack->target) ? 2 : 1;
  return (roll & 3) < chance;
}

/* Stronger or equal attackers use the first row. */
const uint8_t disableDurations[2][4] = {{1,2,0,0},{1,0,0,0}};

/* $1D:8FAB. The remaining bits also travel with the move in the
 * cartridge. Only these two affect the contact check at $05:BDAF. */
const uint8_t move_rules[MOVE_RULE_COUNT] = {
  0x40,0x60,0x60,0x60,0x28,0x60,0x60,0x60,
  0x60,0x60,0x60,0xa8,0x78,0x48,0x60,0x60,
  0x40,0x60,0x60,0x78,0x70,0x24,0x24,0x68,
  0x68,0x60,0x08,0x40,0x48,0x60,0x88,0x08,
  0x60,0x0c,0x08,0x40,0x40,0x88,0x60,0x40,
  0x40,0x68,0x24,0x60,0x88,0x68,0x48,0x48,
  0x60,0x48,0x78,0x88,0x68,0x68,0x68,0x78,
  0,0,0,0,0,0,0,0x60,0x88
};

void apply_contact_rules(unsigned move, uint8_t *score, DamageRoll *roll) {
  enum { FORCE_CONTACT = 4, ALLOW_ZERO_GRADE = 32 };
  if(move >= MOVE_RULE_COUNT) return;
  if(move_rules[move] & FORCE_CONTACT) *score = 1;
  if(!roll->grade && !(move_rules[move] & ALLOW_ZERO_GRADE)) roll->grade = 1;
}

unsigned disable_target(TurnStatus *status, unsigned move, const Accuracy *attack,
                        unsigned sample, uint8_t *score, DamageRoll *roll) {
  DisableKind kind;
  unsigned duration;
  switch(move) {
    case 0x04:
    case 0x1f:
    case 0x1a: {
      bool stronger = effective_power(&attack->attacker) >= effective_power(&attack->target);
      duration = disableDurations[!stronger][sample%4];
      kind = POWER_DISABLE;
      if(move == 0x1a) {
        kind = SINGLE_DISABLE;
        if(duration) duration = 1;
      }
      *score = duration ? 2 : 0;
      roll->grade = duration ? 2 : 0;
      apply_contact_rules(move,score,roll);
      break;
    }
    case 0x22:
      kind = GROUP_DISABLE;
      duration = sample % 4 == 0 ? 2 : 1;
      apply_contact_rules(move,score,roll);
      break;
    case 0x31:
      kind = HIT_DISABLE;
      duration = *score ? 1 + sample % 2 : 0;
      roll->grade = duration ? 2 : 0;
      break;
    default: return 0;
  }
  if(!duration) return 0;
  unsigned total = duration;
  if(status->kind == kind) total += status->turnsLeft;
  status->kind = kind;
  status->turnsLeft = total > 127 ? 127 : total;
  status->active = true;
  return duration;
}

bool skip_disabled_turn(TurnStatus *status) {
  if(!status->active) return false;
  if(status->turnsLeft) status->turnsLeft--;
  return true;
}

void finish_status_round(TurnStatus *status) {
  /* The separate effect type survives the timer cleanup. */
  if(!status->turnsLeft) status->active = false;
}

Impact classify_impact(unsigned score, DamageRoll roll) {
  if(!score) return ATTACK_MISSED;
  if(!roll.grade) return GRADE_ZERO;
  if(roll.grade == 1 || !roll.damage) return NO_DAMAGE;
  return DEAL_DAMAGE;
}

DamageRoll follow_up_damage(AttackSequence *sequence, Strike attack, uint8_t basicStrength) {
  attack.attackNumber = record_target(sequence, sequence->targetsHero, sequence->slot);
  attack.doubleDamage = true;
  attack.attacker.strength = basicStrength;
  attack.halveDefense = false;
  attack.weakenDefense = false;
  return calculate_damage(&attack);
}

/* Four technique variants add two strength per bonus point.
 * Sample the current first stream without advancing it. */
uint8_t technique_bonus(unsigned move, bool schoolBonusAllowed, bool held, uint16_t sample) {
  if(move != 3 && move != 7 && move != 15 && move != 0x37) return 0;
  if(!schoolBonusAllowed) return 1;
  if(held) return 4;
  unsigned roll = sample % 16;
  return 1 + (roll >= 3) + (roll >= 9) + (roll >= 13);
}

static unsigned attack_factor(const Strike *strike) {
  const Fighter *attacker = &strike->attacker;
  unsigned rank = strike->useDefenseCard ? attacker->card.defense : attacker->card.attack;
  unsigned strength = attacker->strength + 2 * strike->bonus;
  if(strike->doubleStrength) strength *= 2;
  return (uint8_t)(stars(rank) + 4) * (unsigned)(uint8_t)strength;
}

uint8_t reduced_defense(uint8_t defense) {
  return defense / 2 + defense / 4;
}

static unsigned defense_product(const Strike *strike) {
  unsigned defense = strike->target.defense;
  if(strike->halveDefense) defense /= 2;
  if(strike->weakenDefense) defense = reduced_defense(defense);
  unsigned rank = stars(strike->target.card.defense);
  unsigned remaining = rank > strike->attackNumber ? rank - strike->attackNumber : 0;
  return (uint8_t)(remaining + 5) * defense;
}

DamageRoll calculate_damage(const Strike *strike) {
  uint32_t attack = effective_power(&strike->attacker);
  uint32_t defense = effective_power(&strike->target);
  uint64_t force = (uint64_t)attack * attack_factor(strike) + attack;
  uint64_t resistance = (uint64_t)defense * (defense_product(strike) / 10);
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

uint16_t transfer_hp(uint16_t *attacker, uint16_t *target, unsigned score, DamageRoll *roll) {
  unsigned amount = *target / 4;
  if(!amount) roll->grade = 1;
  if(!score || roll->grade < 2) return 0;
  *target -= amount;
  /* Rev 1 adds directly to current HP without checking maximum HP. */
  *attacker += amount;
  roll->damage = amount;
  return amount;
}

const uint8_t kiDrainDivisors[2][8] = {
  {10,11,12,13,14,16,18,20}, {3,4,5,6,7,8,9,10}
};

uint16_t drain_ki(const Strike *strike, uint16_t *target, unsigned score,
                  DamageRoll *roll, unsigned sample) {
  if(!score || roll->grade < 2) return 0;
  /* The cartridge starts division before loading max Ki. The dividend
   * still holds the defense product from the damage calculation. */
  unsigned amount = defense_product(strike) / kiDrainDivisors[roll->grade > 2][sample % 8];
  if(amount > *target) amount = *target;
  *target -= amount;
  if(!(amount % 256)) roll->grade = 1;
  return amount;
}

uint32_t raise_power(unsigned type, uint32_t power) {
  unsigned gain = power / (type == 0x2f ? 4 : 2);
  return power + gain > 0xffffff ? 0xffffff : power + gain;
}

unsigned bolster_enemy(EnemyParty *party, RandomStreams *rng) {
  if(!party->count) return ENEMY_SLOTS;
  /* The low three bits visit all eight values before repeating. */
  for(unsigned draw = 0; draw < 8; draw++) {
    unsigned slot = next_random(&rng->first) % 8;
    if(slot >= ENEMY_SLOTS || !party->slots[slot].present) continue;
    Enemy *enemy = &party->slots[slot];
    enemy->defense = enemy->defense > 235 ? 255 : enemy->defense + 20;
    return slot;
  }
  return ENEMY_SLOTS;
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
