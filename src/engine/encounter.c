#include "encounter.h"

static bool valid_type(const BattleRules *rules, unsigned type) {
  if(type >= rules->catalog->typeCount) return false;
  unsigned count = rules->moves[type].count;
  return count && count <= MAX_MOVES;
}

static void open_commands(Encounter *b) {
  b->round = (BattleRound){0};
  b->menu = (CommandMenu){0};
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    const Hero *hero = &b->heroes[i];
    if(!hero->active || !hero->hp) continue;
    b->menu.heroes[i] = (CommandHero){
      .available=true, .rating=hero->rating, .school=b->rules.catalog->types[hero->type].school,
      .moves=&b->rules.moves[hero->type], .ki=hero->ki, .path=hero->path
    };
  }
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
    const Enemy *enemy = &b->enemies.slots[i];
    if(!enemy->present) continue;
    b->plans[i] = plan_enemy_command(&b->rules.moves[enemy->type], enemy, b->plans[i].nextPosition);
    b->round.enemies[i] = (Initiative){enemy->card, enemy->rating, READY_TO_ACT};
  }
  start_commands(&b->menu, &b->round, &b->hand);
  b->phase = ENTER_COMMANDS;
}

bool begin_encounter(Encounter *battle, BattleRules rules, unsigned group,
                     const Hero heroes[ALLY_SLOTS], const EnemyParty *enemies,
                     const PlayerHand *hand) {
  if(!rules.catalog || !rules.catalog->types || !rules.moves || !rules.growth || !rules.kiCosts ||
     !hand->count || hand->count > HAND_SIZE) return false;
  Encounter b = {.rules=rules, .group=group, .enemies=*enemies, .hand=*hand};
  unsigned living = 0, opponents = 0;
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    b.heroes[i] = heroes[i];
    if(!heroes[i].active) continue;
    if(!valid_type(&rules, heroes[i].type) || heroes[i].path >= GROWTH_PATHS) return false;
    if(heroes[i].hp) living++;
  }
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
    const Enemy *enemy = &enemies->slots[i];
    if(!enemy->present) continue;
    if(!enemy->hp || enemy->type == EMPTY_ENEMY || !valid_type(&rules, enemy->type)) return false;
    opponents++;
  }
  if(!living || !opponents || opponents != enemies->count) return false;
  begin_rewards(&b.rewards, enemies);
  open_commands(&b);
  *battle = b;
  return true;
}

bool begin_round(Encounter *b, const PlayerHand *hand, const BattleCard cards[ENEMY_SLOTS]) {
  if(b->phase != NEED_CARDS || !hand->count || hand->count > HAND_SIZE) return false;
  b->hand = *hand;
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) b->enemies.slots[i].card = cards[i];
  open_commands(b);
  return true;
}

bool battle_confirm(Encounter *b, unsigned cursor) {
  if(b->phase != ENTER_COMMANDS) return false;
  CommandMenu menu = b->menu;
  menu.cursor = cursor;
  if(!confirm_command(&menu, &b->round, &b->hand, &b->enemies)) return false;
  b->menu = menu;
  if(menu.step == COMMANDS_DONE) b->phase = TAKING_TURNS;
  return true;
}

static bool finish_defeat(Encounter *b, bool hero, unsigned slot) {
  if(hero) {
    b->round.allies[slot].state = UNCOMMITTED;
    for(unsigned i = 0; i < ALLY_SLOTS; i++)
      if(b->heroes[i].active && b->heroes[i].hp) return true;
    b->phase = DEFEAT;
    return true;
  }
  if(!count_defeat(&b->rewards, b->rules.catalog, slot)) return false;
  b->enemies.slots[slot].present = false;
  b->round.enemies[slot].state = UNCOMMITTED;
  if(--b->enemies.count) return true;
  for(unsigned i = 0; i < ALLY_SLOTS; i++)
    if(award_experience(&b->heroes[i], b->rules.growth, b->rewards.experience) == INVALID_GROWTH)
      return false;
  b->phase = VICTORY;
  return true;
}

static HitResult damage_target(uint16_t *hp, HitRules rules, unsigned score, DamageRoll roll) {
  if(classify_impact(score, roll) != DEAL_DAMAGE) return (HitResult){*hp, false};
  HitResult hit = apply_hit(*hp, roll.damage, rules);
  *hp = hit.hp;
  return hit;
}

static bool resolve_turn(Encounter *b, TurnInput input, TurnResult *out) {
  bool enemyActs = out->actor.side == ENEMY_TURN;
  unsigned actor = out->actor.slot;
  unsigned ally = enemyActs ? input.enemyTarget : actor;
  unsigned foe = enemyActs ? actor : resolve_target(&b->enemies, b->menu.targets[actor]);
  if(ally >= ALLY_SLOTS || foe >= ENEMY_SLOTS) return false;
  Hero *hero = &b->heroes[ally];
  Enemy *enemy = &b->enemies.slots[foe];
  if(!hero->active || !hero->hp || !enemy->present) return false;
  out->target = enemyActs ? ally : foe;

  const EnemyType *stats = &b->rules.catalog->types[hero->type];
  Fighter player = {
    .power=hero->power, .maxHp=hero->maxHp, .school=stats->school, .defense=stats->defense,
    .card=b->round.allies[ally].card, .schoolBonusAllowed=!stats->noSchoolBonus
  };
  Fighter opponent = {
    .power=enemy->power, .maxHp=enemy->maxHp, .school=enemy->school, .defense=enemy->defense,
    .card=enemy->card, .schoolBonusAllowed=!b->rules.catalog->types[enemy->type].noSchoolBonus
  };
  Strike strike = {
    .attacker=enemyActs ? opponent : player, .target=enemyActs ? player : opponent,
    .attackNumber=record_target(&b->sequence, enemyActs, out->target)
  };
  unsigned type = enemyActs ? enemy->type : hero->type;
  unsigned index = enemyActs ? b->plans[foe].moveIndex : b->menu.moveIndices[ally];
  const MoveList *moves = &b->rules.moves[type];
  if(!resolve_move(moves, index, strike.attacker.card.attack, false, 0, &out->move) ||
     out->move.id >= KI_COST_COUNT) return false;
  strike.attacker.strength = out->move.strength;
  out->accuracy = (Accuracy){
    .attacker=strike.attacker, .target=strike.target, .attackNumber=strike.attackNumber,
    .parameter=out->move.parameter, .targetRating=enemyActs ? hero->rating : enemy->rating
  };
  out->score = hit_score(&out->accuracy, input.accuracy);
  out->damage = calculate_damage(&strike);
  HitRules foeRules = enemy_hit_rules(enemy->type, b->group, false);
  HitRules rules = enemyActs ? (HitRules){0} : foeRules;
  uint16_t *targetHp = enemyActs ? &hero->hp : &enemy->hp;
  out->hit = damage_target(targetHp, rules, out->score, out->damage);
  uint16_t *ki = enemyActs ? &enemy->ki : &hero->ki;
  KiState state = {.ki=*ki};
  KiCharge charge = {.cost=b->rules.kiCosts[out->move.id], .moveId=out->move.id,
                     .firstHero=!enemyActs && hero->path==0};
  spend_ki(&state, charge);
  *ki = state.ki;
  Initiative *turn = enemyActs ? &b->round.enemies[foe] : &b->round.allies[ally];
  turn->state = ALREADY_ACTED;
  if(out->hit.defeated) return finish_defeat(b, enemyActs, out->target);

  Exchange e = {
    .attack=out->accuracy, .action=input.action, .score=out->score, .grade=out->damage.grade,
    .attackerLevel=enemyActs ? enemy->level : hero->level,
    .targetLevel=enemyActs ? hero->level : enemy->level,
    .attackerRating=turn->rating, .blocked=input.blockReactions
  };
  FollowUp follow = check_follow_up(&e, input.followUp);
  if(follow.extraAttack) {
    out->followedUp = true;
    out->reactionDamage = follow_up_damage(&b->sequence, strike, moves->entries[0].strength);
    out->reactionHit = damage_target(targetHp, rules, follow.score, out->reactionDamage);
    if(out->reactionHit.defeated) return finish_defeat(b, enemyActs, out->target);
  } else if(can_counter(&e, input.counter)) {
    out->countered = true;
    Strike counter = {
      .attacker=strike.target, .target=strike.attacker, .useDefenseCard=true,
      .attackNumber=record_target(&b->sequence, !enemyActs, actor)
    };
    counter.attacker.strength = b->rules.moves[enemyActs ? hero->type : enemy->type].entries[0].strength;
    out->reactionDamage = calculate_damage(&counter);
    out->reactionHit = damage_target(enemyActs ? &enemy->hp : &hero->hp,
                                    enemyActs ? foeRules : (HitRules){0}, 1, out->reactionDamage);
    if(out->reactionHit.defeated) return finish_defeat(b, !enemyActs, actor);
  }
  return true;
}

bool play_turn(Encounter *battle, RandomStreams *rng, TurnInput input, TurnResult *result) {
  if(battle->phase != TAKING_TURNS) return false;
  Encounter b = *battle;
  RandomStreams rolls = *rng;
  TurnResult out = {.actor=next_turn(&b.round, &rolls)};
  if(out.actor.side == ROUND_OVER) b.phase = NEED_CARDS;
  else if(!resolve_turn(&b, input, &out)) return false;
  *battle = b;
  *rng = rolls;
  *result = out;
  return true;
}
