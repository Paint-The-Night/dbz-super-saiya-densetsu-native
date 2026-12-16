#include "encounter.h"

static bool valid_type(const BattleRules *rules, unsigned type) {
  if(type >= rules->catalog->typeCount) return false;
  unsigned count = rules->moves[type].count;
  return count && count <= MAX_MOVES;
}

static void open_commands(Encounter *b) {
  b->orders = (RoundOrders){0};
  b->autoHeroes = false;
  b->round = (BattleRound){0};
  HeldCharge held = b->menu.charge;
  held.active = held.active && b->tactics.charging && held.hero < ALLY_SLOTS &&
                b->heroes[held.hero].active && b->heroes[held.hero].hp;
  b->menu = (CommandMenu){.charge=held, .pathZeroSurcharge=b->tactics.surcharge};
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
    if(!heroes[i].path) {
      b.basePower = heroes[i].power;
      if(heroes[i].type == 0x3a) b.surchargeDue = b.tactics.surcharge = true;
    }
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

bool battle_auto(Encounter *battle, const PlayerDeck *deck, RandomStreams *rng, uint8_t phase) {
  if(battle->phase != ENTER_COMMANDS || battle->menu.step != CHOOSE_HERO) return false;
  Encounter b = *battle;
  for(unsigned i = 0; i < ALLY_SLOTS; i++)
    if(b.round.allies[i].state != UNCOMMITTED) return false;
  if(b.menu.charge.active) {
    unsigned slot = b.menu.charge.hero;
    b.round.allies[slot] = (Initiative){b.menu.charge.card, b.heroes[slot].rating, READY_TO_ACT};
    b.menu.moveIndices[slot] = b.menu.charge.moveIndex;
  }
  while(b.hand.count) {
    unsigned best = ALLY_SLOTS;
    for(unsigned i = 0; i < ALLY_SLOTS; i++) {
      if(!b.menu.heroes[i].available || b.round.allies[i].state != UNCOMMITTED) continue;
      /* The comparison tests the sign of the 24-bit power difference. */
      if(best == ALLY_SLOTS || ((b.heroes[best].power - b.heroes[i].power) & 0x800000))
        best = i;
    }
    if(best == ALLY_SLOTS) break;
    if(!assign_auto_card(&b.menu, &b.round, &b.hand, best, &b.heroCycles[best])) return false;
  }
  /* The guest on path seven receives a separate draw if the five
   * shared cards ran out before reaching that slot. */
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    const Hero *hero = &b.heroes[i];
    if(!hero->active || hero->path != 7) continue;
    if(hero->type == 0x4a && b.round.allies[i].state == UNCOMMITTED) {
      if(!deck || !rng) return false;
      BattleCard card = draw_player_card(deck, rng, phase);
      b.round.allies[i] = (Initiative){card, hero->rating, READY_TO_ACT};
    }
    break;
  }
  /* Paths eleven and twelve give their cards back in slot order
   * after selection. The other heroes keep their original choices. */
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    Initiative *turn = &b.round.allies[i];
    if(b.heroes[i].path < 11 || turn->state != READY_TO_ACT) continue;
    if(b.hand.count >= HAND_SIZE) return false;
    b.hand.cards[b.hand.count++] = turn->card;
    turn->state = UNCOMMITTED;
  }
  b.menu.step = COMMANDS_DONE;
  b.autoHeroes = true;
  b.phase = TAKING_TURNS;
  *battle = b;
  return true;
}

bool cancel_charge(Encounter *b) {
  if(b->phase != ENTER_COMMANDS || b->menu.step != CHOOSE_CHARGE ||
     !b->menu.charge.active || b->heroes[b->menu.hero].ki >= 30) return false;
  b->tactics.charging = b->tactics.releaseCharge = false;
  b->tactics.chargeCount = 0;
  b->menu.charge = (HeldCharge){0};
  start_commands(&b->menu, &b->round, &b->hand);
  if(b->menu.step == COMMANDS_DONE) b->phase = TAKING_TURNS;
  return true;
}

bool battle_confirm(Encounter *b, unsigned cursor) {
  if(b->phase != ENTER_COMMANDS) return false;
  CommandMenu menu = b->menu;
  menu.cursor = cursor;
  if(!confirm_command(&menu, &b->round, &b->hand, &b->enemies)) return false;
  if(menu.move35Selected && !b->menu.move35Selected) {
    b->tactics.charging = true;
    b->tactics.releaseCharge = false;
    b->tactics.chargeCount = 0;
  }
  if(b->menu.step == CHOOSE_CHARGE) b->tactics.releaseCharge = menu.charge.release;
  b->menu = menu;
  if(menu.step == COMMANDS_DONE) b->phase = TAKING_TURNS;
  return true;
}

/* A round commits every move before initiative. Later damage and Ki
 * changes must not influence decisions already made for slower actors. */
static bool prepare_move(Encounter *b, TacticalView *view, bool enemyActs,
                         unsigned slot, RandomStreams *rng, PlannedMove *out) {
  const Hero *hero = &b->heroes[slot];
  const Enemy *enemy = slot < ENEMY_SLOTS ? &b->enemies.slots[slot] : NULL;
  BattleCard card = enemyActs ? enemy->card : b->round.allies[slot].card;
  unsigned index = enemyActs ? b->plans[slot].moveIndex : b->menu.moveIndices[slot];
  if(!enemyActs && card.suit != 5) index = 0;
  view->slot = slot;
  view->type = enemyActs ? enemy->type : hero->type;
  view->ki = enemyActs ? enemy->ki : hero->ki;
  view->attackRank = card.attack;
  view->enemyHp = enemy ? enemy->hp : 0;
  view->enemyMaxHp = enemy ? enemy->maxHp : 0;
  const MoveList *moves = &b->rules.moves[view->type];
  if(index >= moves->count) return false;
  unsigned family = moves->entries[index].id;
  /* A tiered move leaves its family pending until the next override.
   * A declined override also sets the pending bit (KEEP_MOVE is 255). */
  if(family >= 0x38 && family <= 0x3e) b->lookupFamily = family | 128;
  view->priorFamily = b->lookupFamily & 128 ? b->lookupFamily & 127 : 0;
  MoveOverride decision = {KEEP_MOVE, KEEP_MOVE, false, view->previousMask, 0};
  if(card.suit == 5 && (enemyActs || b->autoHeroes)) {
    if(enemyActs && (view->type == 0x39 || view->type == 0x3a)) {
      decision = (MoveOverride){.family=b->lookupFamily, .nextMask=b->lookupFamily};
    } else {
      decision = choose_override(view, &b->tactics, b->rules.kiCosts, rng);
      b->lookupFamily = decision.family;
    }
    view->previousMask = decision.nextMask;
  }
  if(!finish_move(moves, index, decision, view, &b->tactics, &out->move) ||
     out->move.id >= KI_COST_COUNT) return false;
  out->transform = decision.transform;
  unsigned id = out->move.id;
  out->groupAttack = id == 0x12 || id == 0x1c || id == 0x23 || id == 0x27;
  return true;
}

static bool plan_moves(Encounter *b, RandomStreams *rng) {
  TacticalView view = {.enemyCount=b->enemies.count, .previousMask=b->previousMask};
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) view.enemyPower[i] = b->enemies.slots[i].power;
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    const Hero *hero = &b->heroes[i];
    if(!hero->active) continue;
    view.heroCount = i + 1;
    view.heroes[i] = (TacticalHero){
      .active=hero->hp != 0, .marked=b->marked[i], .path=hero->path,
      .school=b->rules.catalog->types[hero->type].school, .power=hero->power,
      .hp=hero->hp, .maxHp=hero->maxHp, .maxKi=hero->maxKi
    };
  }
  for(unsigned i = 0; i < ALLY_SLOTS; i++)
    if(b->round.allies[i].state == READY_TO_ACT &&
       !prepare_move(b, &view, false, i, rng, &b->orders.heroes[i])) return false;
  for(unsigned i = 0; i < ENEMY_SLOTS; i++)
    if(b->round.enemies[i].state == READY_TO_ACT &&
       !prepare_move(b, &view, true, i, rng, &b->orders.enemies[i])) return false;
  b->orders.ready = true;
  return true;
}

bool prepare_round_moves(Encounter *battle, RandomStreams *rng) {
  if(battle->phase != TAKING_TURNS) return false;
  if(battle->orders.ready) return true;
  Encounter b = *battle;
  RandomStreams rolls = *rng;
  if(!plan_moves(&b, &rolls)) return false;
  *battle = b;
  *rng = rolls;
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

static void pay_move_cost(Encounter *b, Hero *hero, Enemy *enemy, TurnResult *out) {
  bool allyActs = out->actor.side == ALLY_TURN;
  bool first = allyActs && hero->path == 0;
  KiState state = {
    .ki=allyActs ? hero->ki : enemy->ki, .type=hero->type, .power=hero->power,
    .surcharge=b->surchargeDue, .nextSurcharge=b->tactics.surcharge
  };
  KiCharge payment = {.firstHero=first, .moveId=out->move.id,
                      .cost=b->rules.kiCosts[out->move.id], .basePower=b->basePower};
  out->restoredBaseForm = spend_ki(&state, payment);
  if(allyActs) hero->ki = state.ki;
  else enemy->ki = state.ki;
  if(first) b->surchargeDue = state.surcharge;
  if(out->restoredBaseForm) {
    hero->type = state.type;
    hero->power = state.power;
    b->tactics.surcharge = b->tactics.charging = b->tactics.releaseCharge = false;
    b->tactics.chargeCount = 0;
    b->menu.charge.active = false;
  }
}

static bool start_action(Encounter *b, Turn actor, unsigned enemyTarget) {
  bool enemy = actor.side == ENEMY_TURN;
  unsigned i = actor.slot;
  unsigned type = enemy ? b->enemies.slots[i].type : b->heroes[i].type;
  unsigned move = enemy ? b->orders.enemies[i].move.id : b->orders.heroes[i].move.id;
  bool automatic = enemy ? b->plans[i].autoTarget : b->menu.targets[i] == AUTO_TARGET;
  b->nextTarget = 0;
  b->pendingActor = actor;
  if(targets_party(automatic, actor.side, type, move)) {
    b->targets = group_targets(&b->round, actor.side);
    return b->targets.count != 0;
  }
  unsigned slot = enemy ? enemyTarget : resolve_target(&b->enemies, b->menu.targets[i]);
  if(slot >= (enemy ? ALLY_SLOTS : ENEMY_SLOTS)) return false;
  b->targets = (TargetList){.count=1, .slots={slot}};
  return true;
}

static bool resolve_turn(Encounter *b, TurnInput input, TurnResult *out) {
  bool enemyActs = out->actor.side == ENEMY_TURN;
  unsigned actor = out->actor.slot;
  out->target = b->targets.slots[b->nextTarget++];
  out->moreTargets = b->nextTarget < b->targets.count;
  unsigned ally = enemyActs ? out->target : actor;
  unsigned foe = enemyActs ? actor : out->target;
  if(ally >= ALLY_SLOTS || foe >= ENEMY_SLOTS) return false;
  Hero *hero = &b->heroes[ally];
  Enemy *enemy = &b->enemies.slots[foe];
  if(!hero->active || !hero->hp || !enemy->present) return false;

  const EnemyType *stats = &b->rules.catalog->types[hero->type];
  Fighter player = {
    .power=hero->power, .maxHp=hero->maxHp, .school=stats->school, .defense=stats->defense,
    .card=b->round.allies[ally].card, .schoolBonusAllowed=!stats->noSchoolBonus
  };
  Fighter opponent = {
    .power=enemy->power, .maxHp=enemy->maxHp, .school=enemy->school, .defense=enemy->defense,
    .card=enemy->card, .schoolBonusAllowed=!b->rules.catalog->types[enemy->type].noSchoolBonus
  };
  unsigned type = enemyActs ? enemy->type : hero->type;
  const MoveList *moves = &b->rules.moves[type];
  PlannedMove order = enemyActs ? b->orders.enemies[foe] : b->orders.heroes[ally];
  if(order.transform && order.move.id != 0x33) return false;
  out->move = order.move;
  Initiative *turn = enemyActs ? &b->round.enemies[foe] : &b->round.allies[ally];
  if(!out->moreTargets) turn->state = ALREADY_ACTED;
  if(!enemyActs && out->move.id == 0x33) {
    if(hero->path || hero->type != 0x39 || !valid_type(&b->rules, 0x3a)) return false;
    b->basePower = hero->power;
    if(!boosted_power(b->rules.boosts, hero->level, turn->card.attack,
                      b->basePower, &hero->power)) return false;
    hero->type = 0x3a;
    b->tactics.surcharge = true;
    out->transformed = true;
    pay_move_cost(b, hero, enemy, out);
    return true;
  }
  if(out->move.id == 0x35 || out->move.id == 0x36) {
    if(enemyActs || hero->path != 0) return false;
    out->charge = apply_charge(&b->tactics, out->move.id);
  }
  if(out->charge == BUILD_CHARGE) {
    unsigned index = 0;
    while(index < moves->count && moves->entries[index].id != 0x35) index++;
    if(index == moves->count) return false;
    b->menu.charge = (HeldCharge){.active=true, .hero=ally, .moveIndex=index, .card=turn->card};
    pay_move_cost(b, hero, enemy, out);
    return true;
  }
  if(out->charge == RELEASE_CHARGE) b->menu.charge.active = false;
  Strike strike = {
    .attacker=enemyActs ? opponent : player, .target=enemyActs ? player : opponent,
    .attackNumber=record_target(&b->sequence, enemyActs, out->target)
  };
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
  if(!out->moreTargets) pay_move_cost(b, hero, enemy, out);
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
  if(!b.orders.ready && !plan_moves(&b, &rolls)) return false;
  TurnResult out = {.actor=b.pendingActor};
  if(out.actor.side == ROUND_OVER) {
    out.actor = next_turn(&b.round, &rolls);
    if(out.actor.side == ROUND_OVER) b.phase = NEED_CARDS;
    else if(!start_action(&b, out.actor, input.enemyTarget)) return false;
  }
  if(out.actor.side != ROUND_OVER) {
    if(!resolve_turn(&b, input, &out)) return false;
    if(b.phase != TAKING_TURNS || (out.countered && out.reactionHit.defeated))
      out.moreTargets = false;
    if(!out.moreTargets) b.pendingActor = (Turn){0};
  }
  *battle = b;
  *rng = rolls;
  *result = out;
  return true;
}
