#include "battle_check.h"
#include "engine/impact.h"
#include "engine/dialogue.h"

static unsigned word(const uint8_t *p) { return p[0] + 256u * p[1]; }
static unsigned triple(const uint8_t *p) { return word(p) + 65536u*p[2]; }

static Hero read_hero(const uint8_t *p) {
  return (Hero){
    .active=(p[0] & 0x40) != 0, .type=p[1], .level=p[2], .path=p[28],
    .hp=word(p+3), .ki=word(p+5), .power=triple(p+7), .maxHp=word(p+10),
    .maxKi=word(p+12), .rating=p[14], .experience=triple(p+15)
  };
}

static bool same_hero(const Hero *a, Hero b) {
  return a->type == b.type && a->active == b.active && a->path == b.path &&
         a->level == b.level && a->rating == b.rating && a->experience == b.experience &&
         a->hp == b.hp && a->maxHp == b.maxHp && a->ki == b.ki && a->maxKi == b.maxKi &&
         a->power == b.power;
}

static RandomStreams streams(const uint8_t *ram) {
  return (RandomStreams){word(ram + 0x2f), word(ram + 0x31)};
}
static bool same_streams(RandomStreams rng, const uint8_t *ram) {
  return rng.first == word(ram + 0x2f) && rng.second == word(ram + 0x31);
}
static bool same_card(BattleCard card, const uint8_t *p) {
  return card.attack == p[0] && card.defense == p[1] && card.suit == p[2];
}

static void read_slots(EnemyParty *party, const uint8_t *ram, unsigned mask) {
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
    const uint8_t *p = ram + 0xe00 + i * 32;
    party->slots[i].present = (p[0] & mask) != 0;
    party->slots[i].type = p[1];
  }
}

static bool same_formation(const EnemyParty *party, const uint8_t *ram) {
  if(party->count != ram[0xea0] || party->layout != ram[0xea5]) return false;
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
    const Enemy *enemy = &party->slots[i];
    const uint8_t *p = ram + 0xe00 + i * 32;
    if(p[0] != (enemy->present ? 0x40 : 0) || p[1] != enemy->type) return false;
    if(enemy->present && p[28] != enemy->type) return false;
  }
  return true;
}

static bool same_stats(const EnemyParty *party, const uint8_t *ram) {
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
    const Enemy *enemy = &party->slots[i];
    if(!enemy->present) continue;
    const uint8_t *p = ram + 0xe00 + i * 32;
    if(p[2] != enemy->level || word(p + 3) != enemy->hp || word(p + 5) != enemy->ki ||
       word(p + 7) + 65536u * p[9] != enemy->power || word(p + 10) != enemy->maxHp ||
       word(p + 12) != enemy->maxKi || p[14] != enemy->rating || p[23] != enemy->defense ||
       p[27] != enemy->school) return false;
  }
  return true;
}

static void read_team_power(BattleCheck *c, const uint8_t *ram) {
  Combatants allies = {0}, enemies = {0};
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    const uint8_t *p = ram + 0xb00 + 32 * i;
    if((p[0] & 0xc0) == 0xc0) allies.power[allies.count++] = word(p + 7) + 65536u * p[9];
  }
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
    const uint8_t *p = ram + 0xe00 + 32 * i;
    if(p[0] & 0x40) enemies.power[enemies.count++] = word(p + 7) + 65536u * p[9];
  }
  c->allies = average_power(&allies);
  c->enemies = average_power(&enemies);
}

static void predict_opening(BattleCheck *c, const uint8_t *ram) {
  read_team_power(c, ram);
  c->rng = streams(ram);
  c->openingFlags = ram[0xea2] & 63;
  BattleOpening result = roll_opening(c->allies, c->enemies, !(ram[0x1ae] & 128),
                                      !(c->openingFlags & 32), &c->rng);
  c->comparePower = !(ram[0x1ae] & 128) && result != RARE_OPENING;
  if(result == POWER_OPENING) c->openingFlags |= 128;
  if(result == RARE_OPENING) c->openingFlags |= 64;
  c->opening = true;
}

static bool predict_backdrop(BattleCheck *c, const uint8_t *ram) {
  for(unsigned y = 0; y < BACKDROP_SIDE; y++)
    for(unsigned x = 0; x < BACKDROP_SIDE; x++)
      c->backdrop.tiles[y][x] = word(ram + 0x4000 + 2 * (y * BACKDROP_SIDE + x));
  for(unsigned i = SPRITE_SLOTS; i < ENEMY_SLOTS; i++) {
    const uint8_t *slot = ram + 0xe00 + i * 32;
    if(!(slot[0] & 0x40)) continue;
    unsigned tile = word(slot + 15) / 2;
    EnemyPosition origin = {tile % BACKDROP_SIDE, tile / BACKDROP_SIDE};
    if(slot[1] >= REV1_ENEMIES || tile >= BACKDROP_SIDE * BACKDROP_SIDE ||
       !paint_enemy(&c->backdrop, &c->assets.types[slot[1]].shape, origin, i)) return false;
  }
  return true;
}

static bool predict_sprites(BattleCheck *c, const uint8_t *ram) {
  for(unsigned i = 0; i < SPRITE_SLOTS; i++) {
    const uint8_t *slot = ram + 0xe00 + 32 * i;
    EnemySprite *sprite = &c->sprites[i];
    sprite->count = 0;
    if(!(slot[0] & 0x40)) continue;
    if(slot[1] >= REV1_ENEMIES ||
       !compose_enemy(&c->assets.types[slot[1]].shape, sprite)) return false;
  }
  return true;
}

static bool same_sprite(const EnemySprite *sprite, const uint8_t *data) {
  if(*data++ != 0) return false;
  for(unsigned i = 0; i < sprite->count; i++, data += 4) {
    EnemyPiece piece = sprite->pieces[i];
    if(data[0] != (uint8_t)piece.y || data[1] != piece.tile ||
       data[2] != 0x30 || data[3] != (uint8_t)piece.x) return false;
  }
  return *data == 0x80;
}

/* The checker also observes inactive slots with masked IDs 105–127.
 * Their adjacent bytes all permit the school bonus and none identifies
 * Goku or Gohan. Keep that behavior without indexing past the roster. */
static bool has_identity(const BattleAssets *assets, uint8_t id, unsigned identity) {
  unsigned type = id & 127;
  return type < REV1_ENEMIES && assets->types[type].identity == identity;
}

static Fighter fighter(const BattleAssets *assets, const uint8_t *p) {
  return (Fighter){
    .power=triple(p+7), .maxHp=word(p+10), .card={p[20], p[21], p[22]},
    .school=p[27], .strength=p[30], .defense=p[23],
    .schoolBonusAllowed=(p[1] & 127) >= REV1_ENEMIES || !assets->types[p[1] & 127].noSchoolBonus
  };
}

static unsigned status_timer(TurnStatus status) {
  return status.active ? 128 + status.turnsLeft : 0;
}

static void predict_status(BattleCheck *c, const uint8_t *ram, unsigned site) {
  unsigned action = ram[0xb7];
  /* Power-based moves sample the roll during accuracy calculation.
   * The two other moves sample it later in the effect script. */
  if(site == 0x05a291) {
    if(action != 0x23 && action != 0x3e && action != 0x39) return;
  } else if(action != 0x41 && action != 0x50) return;
  bool enemy = ram[0x14c2] & 1;
  unsigned slot = word(ram + (enemy ? 0x14c3 : 0x14c5))/32;
  if(slot >= (enemy ? ALLY_SLOTS : ENEMY_SLOTS)) {
    c->skipped++;
    return;
  }
  c->statusTarget = enemy ? 0x1400 : 0x1440;
  c->statusIndex = 0x152d + (enemy ? 0 : ALLY_SLOTS) + slot;
  const uint8_t *target = ram + c->statusTarget;
  Accuracy attack = {.attacker=fighter(&c->assets, ram + (enemy ? 0x1440 : 0x1400)),
                     .target=fighter(&c->assets, target)};
  unsigned kind = ram[c->statusIndex];
  c->status = (TurnStatus){
    .kind=kind == 1 ? POWER_DISABLE : kind == 2 ? SINGLE_DISABLE :
          kind == 4 ? GROUP_DISABLE : kind == 8 ? HIT_DISABLE : NO_DISABLE,
    .active=target[25]&128, .turnsLeft=target[25]&127
  };
  c->statusScore = ram[0x14cc];
  DamageRoll roll = {.grade=ram[0x14cd]};
  disable_target(&c->status, action-0x1f, &attack, ram[0x2f], &c->statusScore, &roll);
  c->statusGrade = roll.grade;
  c->checkingStatus = true;
}

static unsigned predict_basic_action(const BattleCheck *c, const uint8_t *ram) {
  bool enemy = ram[0x14c2] & 1;
  const uint8_t *actor = ram+(enemy ? 0x1440 : 0x1400);
  const uint8_t *target = ram+(enemy ? 0x1400 : 0x1440);
  Accuracy attack = {.attacker=fighter(&c->assets,actor), .target=fighter(&c->assets,target)};
  unsigned flags = ram[0x1e7];
  BattleField field = flags & 2 ? KAI_FIELD : flags & 128 ? NO_FIELD :
                      flags & 1 ? NAMEK_FIELD : EARTH_FIELD;
  BattleSurface surface = flags & 4 ? SEA_CELL : LAND_CELL;
  bool flying = ram[0x17d2] & 1;
  unsigned roll = word(ram+0x2f);
  unsigned base = basic_action(field,surface,actor[2],actor[20],flying,roll);
  return finish_basic_action(base,flying,(ram[0x14c7] & 0x44) == 4,&attack,roll);
}

static bool predict_exchange(BattleCheck *c, const uint8_t *ram, unsigned site) {
  bool enemy = ram[0x14c2] & 1;
  const uint8_t *a = ram + (enemy ? 0x1440 : 0x1400);
  const uint8_t *t = ram + (enemy ? 0x1400 : 0x1440);
  c->exchangeFlags = ram[0x14c2];
  c->effectFlags = ram[0x14c7];
  Exchange e = {
    .attack={.attacker=fighter(&c->assets, a), .target=fighter(&c->assets, t),
             .parameter=a[29], .targetRating=t[14], .attackNumber=ram[0x14df],
             .forced=ram[0x14e8]==2, .targetDisabled=t[25]&128,
             .openingAdvantage=ram[0x14c2]&4},
    .action=ram[0xb7], .attackerLevel=a[2], .targetLevel=t[2], .attackerRating=a[14],
    .score=ram[0x14cc], .grade=ram[0x14cd], .countering=ram[0x14c2]&2,
    .blocked=ram[0x14c7]&8, .retryOnMiss=ram[0x1527]&32, .restricted=ram[0x1528]&128
  };
  if(site == 0x05b5e3 && e.countering && !e.attack.forced && !e.attack.targetDisabled) {
    if(a[1] >= REV1_ENEMIES) return false;
    e.attack.parameter = c->assets.moves[a[1]].entries[0].parameter;
  }
  unsigned roll = word(ram+0x2f);
  if(site == 0x05b5e3) {
    c->score = hit_score(&e.attack, roll);
  } else if(site == 0x05ba8b) {
    FollowUp result = check_follow_up(&e, roll);
    c->score = result.score;
    if(result.extraAttack) {
      c->exchangeFlags |= 8;
      c->effectFlags &= ~64;
    }
  } else {
    c->score = can_counter(&e, roll);
    if(c->score) {
      c->exchangeFlags ^= 3;
      c->effectFlags &= ~64;
    }
  }
  c->exchangeSite = site;
  return true;
}

static bool predict_damage(BattleCheck *c, const uint8_t *ram, bool doubled) {
  bool enemyAttacks = ram[0x14c2] & 1;
  const uint8_t *attacker = ram + (enemyAttacks ? 0x1440 : 0x1400);
  const uint8_t *target = ram + (enemyAttacks ? 0x1400 : 0x1440);
  unsigned slot = word(ram + (enemyAttacks ? 0x14c3 : 0x14c5)) / 32;
  if(slot >= (enemyAttacks ? ALLY_SLOTS : ENEMY_SLOTS)) return false;
  unsigned status = ram[0x152d + (enemyAttacks ? 0 : ALLY_SLOTS) + slot];
  bool modified = ram[0x14c7] & 64;
  Strike strike = {
    .attacker=fighter(&c->assets, attacker), .target=fighter(&c->assets, target),
    .attackNumber=ram[0x14df], .bonus=ram[0x14d3], .useDefenseCard=ram[0x14c2] & 2,
    .doubleStrength=!enemyAttacks && (ram[0x14ea] & 64) &&
                    has_identity(&c->assets, attacker[1], 9),
    .halveDefense=modified && attacker[18] == 0x21,
    .weakenDefense=modified && (status & 12), .doubleDamage=doubled
  };
  if(ram[0x14c2] & 10) {
    if(attacker[1] >= REV1_ENEMIES) return false;
    strike.attacker.strength = c->assets.moves[attacker[1]].entries[0].strength;
  }
  c->roll = calculate_damage(&strike);
  return true;
}

static void predict_hit(BattleCheck *c, const uint8_t *ram) {
  bool targetIsEnemy = !(ram[0x14c2] & 1);
  c->targetAddress = targetIsEnemy ? 0x1440 : 0x1400;
  const uint8_t *target = ram + c->targetAddress;
  HitRules rules = {0};
  if(targetIsEnemy) rules = enemy_hit_rules(target[1], ram[0xea3], ram[0x15f1] == 2);
  rules.protectedTarget = ram[0x1700] & (targetIsEnemy ? 2 : 1);
  c->hit = apply_hit(word(target+3), triple(ram+0x14cf), rules);
  c->applying = true;
}

static Initiative read_initiative(const uint8_t *p, bool ally) {
  Initiative actor = {.card={p[20],p[21],p[22]}, .rating=p[14]};
  if((p[0] & 0x40) && (!ally || (p[24] & 0x80)))
    actor.state = (p[24] & 0x70) == 0x70 ? ALREADY_ACTED : READY_TO_ACT;
  return actor;
}

static void predict_turn(BattleCheck *c, const uint8_t *ram) {
  BattleRound round;
  for(unsigned i = 0; i < ALLY_SLOTS; i++)
    round.allies[i] = read_initiative(ram + 0xb00 + 32*i, true);
  for(unsigned i = 0; i < ENEMY_SLOTS; i++)
    round.enemies[i] = read_initiative(ram + 0xe00 + 32*i, false);
  c->turnRng = streams(ram);
  c->turn = next_turn(&round, &c->turnRng);
  c->choosing = true;
}

static bool predict_enemy_commands(BattleCheck *c, const uint8_t *ram) {
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
    const uint8_t *p = ram + 0xe00 + 32*i;
    c->commandFlags[i] = p[24];
    c->commands[i] = (EnemyCommand){.moveIndex=p[18], .nextPosition=p[19]};
    if(!(p[0] & 0x40)) continue;
    if(p[1] >= REV1_ENEMIES) return false;
    Enemy enemy = {.ki=word(p+5), .school=p[27], .card={p[20],p[21],p[22]}};
    c->commands[i] = plan_enemy_command(&c->assets.moves[p[1]], &enemy, p[19]);
    c->commandFlags[i] |= c->commands[i].autoTarget ? 0x88 : 0x80;
  }
  return true;
}

static TacticalMemory read_tactics(const uint8_t *ram) {
  return (TacticalMemory){
    .specialUsed=ram[0x10c1], .recoveryUsed=ram[0x10c2], .thresholdsChecked=ram[0x10c3],
    .surcharge=ram[0xc36]&128, .charging=ram[0xc37]&128,
    .releaseCharge=ram[0xc37]&64, .chargeCount=ram[0xc37]&15
  };
}

static bool predict_orders(BattleCheck *c, const uint8_t *ram) {
  Encounter battle = {
    .rules=battle_rules(&c->assets),
    .phase=TAKING_TURNS, .tactics=read_tactics(ram), .autoHeroes=ram[0xd81]&128,
    .previousMask=ram[0x10], .lookupFamily=ram[0xd84]
  };
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    const uint8_t *p = ram + 0xb00 + 32*i;
    battle.heroes[i] = read_hero(p);
    battle.marked[i] = p[0]&2;
    if((battle.heroes[i].active || (p[24]&128)) && p[1] >= REV1_ENEMIES) return false;
    if(!(p[24]&128)) continue;
    battle.round.allies[i] = read_initiative(p, true);
    battle.round.allies[i].state = READY_TO_ACT;
    battle.menu.moveIndices[i] = p[18];
  }
  battle.enemies.count = ram[0xea0];
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
    const uint8_t *p = ram + 0xe00 + 32*i;
    battle.enemies.slots[i] = (Enemy){
      .type=p[1], .hp=word(p+3), .maxHp=word(p+10), .ki=word(p+5),
      .power=triple(p+7), .card={p[20], p[21], p[22]}
    };
    if(!(p[24]&128)) continue;
    if(p[1] >= REV1_ENEMIES) return false;
    battle.round.enemies[i].state = READY_TO_ACT;
    battle.plans[i].moveIndex = p[18];
  }
  c->orderRng = streams(ram);
  if(!prepare_round_moves(&battle, &c->orderRng)) return false;
  c->orders = battle.orders;
  return true;
}

static bool same_orders(const PlannedMove *orders, unsigned count, const uint8_t *p) {
  for(unsigned i = 0; i < count; i++, p += 32) {
    if(!(p[24]&128)) continue;
    ResolvedMove move = orders[i].move;
    if(p[18] != move.id || p[29] != move.parameter || p[30] != move.strength ||
       (orders[i].groupAttack && !(p[24]&8))) return false;
  }
  return true;
}

static bool predict_override(BattleCheck *c, const uint8_t *ram, unsigned type, unsigned y) {
  if(type >= REV1_ENEMIES || y%32 || y >= ALLY_SLOTS*32 || ram[0x1bb] > ALLY_SLOTS)
    return false;
  TacticalView view = {
    .type=type, .slot=y/32, .heroCount=ram[0x1bb], .enemyCount=ram[0xea0],
    .ki=word(ram+0x1e), .attackRank=ram[0], .priorFamily=(ram[0xd84]&128) ? ram[0xd84]&127 : 0,
    .previousMask=ram[0x10],
    .enemyHp=word(ram+0xe03+y), .enemyMaxHp=word(ram+0xe0a+y)
  };
  for(unsigned i = 0; i < ENEMY_SLOTS; i++)
    view.enemyPower[i] = triple(ram+0xe07+32*i);
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    const uint8_t *p = ram + 0xb00 + 32*i;
    view.heroes[i] = (TacticalHero){
      .hp=word(p+3), .power=triple(p+7), .maxHp=word(p+10), .maxKi=word(p+12),
      .path=p[28], .school=p[27], .active=(p[0]&0xc0)==0xc0, .marked=(p[0]&2)!=0
    };
  }
  c->tactics = read_tactics(ram);
  c->decisionRng = streams(ram);
  c->decision = choose_override(&view, &c->tactics, c->assets.kiCosts, &c->decisionRng);
  c->decisionActor = 0xb01 + y;
  c->decisionType = c->decision.transform ? 0x3a : ram[c->decisionActor];
  return true;
}

static bool same_override(const BattleCheck *c, const uint8_t *ram, unsigned id) {
  const TacticalMemory *m = &c->tactics;
  return id == c->decision.id && (id == KEEP_MOVE || ram[0xd84] == c->decision.family) &&
         ram[c->decisionActor] == c->decisionType && same_streams(c->decisionRng, ram) &&
         ram[0x10c1] == m->specialUsed && ram[0x10c2] == m->recoveryUsed &&
         ram[0x10c3] == m->thresholdsChecked && !!(ram[0xc36]&128) == m->surcharge &&
         !!(ram[0xc37]&128) == m->charging && !!(ram[0xc37]&64) == m->releaseCharge &&
         (ram[0xc37]&15) == m->chargeCount;
}

static void predict_ki(BattleCheck *c, const uint8_t *ram) {
  bool enemy = ram[0x14c2] & 1;
  c->kiAddress = enemy ? 0x1440 : 0x1400;
  const uint8_t *actor = ram + c->kiAddress;
  c->kiState = (KiState){
    .type=actor[1], .ki=word(actor+5), .power=triple(actor+7),
    .surcharge=(ram[0x1ee]&128)!=0, .nextSurcharge=(ram[0xc36]&128)!=0
  };
  c->initialKi = c->kiState.ki;
  c->kiReset = false;
  c->charging = true;
  if(ram[0x14c7] & 13) return;
  unsigned offset = word(ram + (enemy ? 0x14c5 : 0x14c3));
  if(offset >= 32*(enemy ? ENEMY_SLOTS : ALLY_SLOTS) || offset%32) {
    c->charging = false;
    c->skipped++;
    return;
  }
  unsigned id = ram[(enemy ? 0xe12 : 0xb12) + offset];
  if(id >= sizeof c->assets.kiCosts) {
    c->charging = false;
    c->skipped++;
    return;
  }
  KiCharge charge = {
    .firstHero=!enemy && has_identity(&c->assets, actor[1], 0),
    .moveId=id, .cost=c->assets.kiCosts[id],
    .basePower=triple(ram+0x1eb)
  };
  c->kiReset = spend_ki(&c->kiState, charge);
}

static bool predict_return(BattleCheck *c, const uint8_t *ram) {
  if((ram[0x1648] & 128) && ram[0x1d8] == 4) return false;
  Encounter b = {.phase=c->exitPhase, .rules=battle_rules(&c->assets)};
  read_slots(&b.enemies, ram, 0x40);
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    const uint8_t *p = ram + 0xb00 + 32*i;
    b.heroes[i] = read_hero(p);
    b.heroes[i].active = (p[0] & 0xc0) != 0;
  }
  for(unsigned i = 0; i < HAND_SIZE; i++) {
    const uint8_t *p = ram + 0x140 + 6*i;
    if(p[0] & 128) continue;
    if(i != b.hand.count) return false;
    b.hand.cards[b.hand.count++] = (BattleCard){p[3],p[4],p[5]};
  }
  c->field = (FieldParty){0};
  c->fieldRng = streams(ram);
  return return_to_field(&b, &c->field, &c->assets.deck, &c->fieldRng, ram[0x51]);
}

static bool same_return(const BattleCheck *c, const uint8_t *ram) {
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    const uint8_t *p = ram + 0xb00 + 32*i;
    const Hero *hero = &c->field.heroes[i];
    if(hero->active ? !same_hero(hero, read_hero(p)) : (p[0] & 0xc0)) return false;
    if(p[18] || p[19] || p[25]) return false;
  }
  for(unsigned i = 0; i < GROWTH_PATHS; i++) {
    if(!c->field.saved[i].active) continue;
    const uint8_t *p = ram + 0x2800 + 32*i;
    Hero saved = read_hero(p);
    saved.active = (p[0] & 0xc0) == 0x80;
    if(!same_hero(&c->field.saved[i], saved)) return false;
  }
  for(unsigned i = 0; i < HAND_SIZE; i++) {
    const uint8_t *p = ram + 0x140 + 6*i;
    if((p[0] & 0xa0) || !same_card(c->field.hand.cards[i], p+3)) return false;
  }
  return same_streams(c->fieldRng, ram);
}

static bool same_starting_party(const BattleAssets *assets, const uint8_t *ram) {
  FieldParty party;
  if(!new_game_party(&party, battle_rules(assets), &assets->deck) || ram[0x1bb] != 2)
    return false;
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    const uint8_t *p = ram + 0xb00 + 32*i;
    if(party.heroes[i].active) {
      if(!same_hero(&party.heroes[i], read_hero(p))) return false;
    } else if(p[0] & 0xc0) return false;
  }
  for(unsigned i = 0; i < HAND_SIZE; i++) {
    const uint8_t *p = ram + 0x140 + 6*i;
    if((p[0] & 128) || !same_card(party.hand.cards[i], p+3)) return false;
  }
  return true;
}

void observe_battle(BattleCheck *c, unsigned site, const uint8_t *ram,
                    bool mapped, uint8_t type, unsigned y) {
  switch(site) {
    case 0x02d914:
      if(!mapped) { c->skipped++; return; }
      c->failed |= training_group(&c->assets.training, ram[0x1bd], streams(ram)) != ram[0xea3];
      break;
    case 0x03b203:
      c->creatingHero = mapped && create_hero(&c->recruit, c->assets.growth,
                                              &c->assets.catalog, ram[0x10], ram[0x11]);
      if(!c->creatingHero) c->skipped++;
      break;
    case 0x03b25f: {
      if(!c->creatingHero) return;
      c->creatingHero = false;
      if(y >= 32*ALLY_SLOTS || y % 32) { c->failed = true; return; }
      const uint8_t *p = ram + 0xb00 + y;
      const EnemyType *stats = &c->assets.types[c->recruit.type];
      c->failed |= !same_hero(&c->recruit, read_hero(p)) || p[0] != 0xc0 ||
                   p[23] != stats->defense || p[27] != stats->school;
      c->recruits++;
      break;
    }
    case 0x03eab2:
      if(ram[0x1a0] != 0) return;
      if(!mapped) { c->skipped++; return; }
      c->failed |= !same_starting_party(&c->assets, ram);
      c->newParties++;
      break;
    case 0x06e85c:
      if(c->exitPhase == NO_BATTLE) return;
      c->returning = mapped && predict_return(c, ram);
      c->exitPhase = NO_BATTLE;
      if(!c->returning) c->skipped++;
      break;
    case 0x06e8ed:
      if(!c->returning) return;
      c->failed |= !same_return(c, ram);
      c->returns++;
      c->returning = false;
      break;
    case 0x05a291: case 0x05a581:
      if(mapped) predict_status(c, ram, site);
      break;
    case 0x05a8e9: case 0x05a907: {
      if(!c->checkingStatus) return;
      static const uint8_t kinds[] = {0,1,2,4,8};
      c->failed |= ram[c->statusIndex] != kinds[c->status.kind] ||
                   ram[c->statusTarget+25] != status_timer(c->status) ||
                   ram[0x14cc] != c->statusScore || ram[0x14cd] != c->statusGrade;
      c->checkingStatus = false;
      c->statusChecks++;
      break;
    }
    case 0x0585c9:
      c->lostTurns++;
      break;
    case 0x0580c1:
      c->orders.ready = false;
      if(!mapped || !predict_orders(c, ram)) c->skipped++;
      break;
    case 0x0580c9:
      if(!c->orders.ready) return;
      c->failed |= !same_orders(c->orders.heroes, ALLY_SLOTS, ram+0xb00) ||
                   !same_orders(c->orders.enemies, ENEMY_SLOTS, ram+0xe00) ||
                   !same_streams(c->orderRng, ram);
      c->rounds++;
      c->orders.ready = false;
      break;
    case 0x0389f2:
      c->deciding = mapped && predict_override(c, ram, type, y);
      if(!c->deciding) c->skipped++;
      break;
    case 0x038a02: case 0x038a07:
      if(!c->deciding) return;
      c->failed |= !same_override(c, ram, type);
      c->decisions++;
      c->deciding = false;
      break;
    case 0x059caf:
      if(mapped) predict_ki(c, ram);
      else c->skipped++;
      break;
    case 0x059d4a: {
      if(!c->charging) return;
      const uint8_t *actor = ram + c->kiAddress;
      c->failed |= c->kiState.ki != word(actor+5) || c->kiState.type != actor[1] ||
                   c->kiState.power != triple(actor+7) ||
                   c->kiState.surcharge != !!(ram[0x1ee]&128) ||
                   c->kiState.nextSurcharge != !!(ram[0xc36]&128) ||
                   (c->kiReset && (ram[0xc36] || ram[0xc37] || ram[0x1ee]));
      c->charges++;
      c->kiSpent += c->initialKi - c->kiState.ki;
      c->charging = false;
      break;
    }
    case 0x038f5f:
      c->planning = mapped && predict_enemy_commands(c, ram);
      if(!c->planning) c->skipped++;
      break;
    case 0x038fa0:
      if(!c->planning) return;
      for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
        const uint8_t *p = ram + 0xe00 + 32*i;
        c->failed |= p[18] != c->commands[i].moveIndex ||
                     p[19] != c->commands[i].nextPosition || p[24] != c->commandFlags[i];
      }
      c->plans++;
      c->planning = false;
      break;
    case 0x05b20e:
      if(mapped) predict_turn(c, ram);
      else c->skipped++;
      break;
    case 0x05b2b8:
      if(!c->choosing) return;
      c->failed |= !same_streams(c->turnRng, ram) ||
                   (ram[4] != 0) != (c->turn.side != ROUND_OVER) ||
                   (ram[3] != 0) != (c->turn.side == ENEMY_TURN) ||
                   (ram[4] && y != 32*c->turn.slot);
      c->choosing = false;
      c->turns++;
      break;
    case 0x01c257:
      if(!mapped) { c->skipped++; return; }
      c->playerRng = streams(ram);
      c->playerCard = draw_player_card(&c->assets.deck, &c->playerRng, ram[0x51]);
      c->playerDrawing = true;
      break;
    case 0x01c28d:
      if(!c->playerDrawing) return;
      c->failed |= !same_card(c->playerCard, ram+0x10) || !same_streams(c->playerRng, ram);
      c->playerDraws++;
      c->playerDrawing = false;
      break;
    case 0x05af59:
      c->choosingAction = mapped;
      if(mapped) c->expectedAction = predict_basic_action(c,ram);
      else c->skipped++;
      break;
    case 0x05af84:
      if(!c->choosingAction) return;
      c->choosingAction = false;
      c->failed |= c->expectedAction != ram[0xb7];
      c->basicActions++;
      break;
    case 0x05b5e3: case 0x05ba8b: case 0x05bbf1:
      if(!mapped || !predict_exchange(c, ram, site)) c->skipped++;
      break;
    case 0x05b5f6: case 0x05b62b: case 0x05b654:
    case 0x05bab1: case 0x05bb51: case 0x05bc5a:
      if(!c->exchangeSite || (site == 0x05b654 && c->exchangeSite != 0x05ba8b)) return;
      c->failed |= c->score != ram[16] || c->exchangeFlags != ram[0x14c2] ||
                   c->effectFlags != ram[0x14c7];
      if(c->exchangeSite == 0x05b5e3) c->accuracyChecks++;
      else if(c->exchangeSite == 0x05ba8b) c->followUps++;
      else c->counters++;
      c->exchangeSite = 0;
      break;
    case 0x05b7fc: case 0x05b801:
      c->rolling = mapped && predict_damage(c, ram, site == 0x05b7fc);
      if(!c->rolling) c->skipped++;
      break;
    case 0x05b9bd:
      if(!c->rolling) return;
      c->failed |= c->roll.damage != triple(ram+0x14cf) || c->roll.grade != ram[0x14cd];
      c->rolls++;
      c->rolling = false;
      break;
    case 0x05a46b:
      if(mapped) predict_hit(c, ram);
      else c->skipped++;
      break;
    case 0x05a483: case 0x05a4a7: case 0x05a4ac:
      if(!c->applying) return;
      c->failed |= c->hit.hp != word(ram+c->targetAddress+3) ||
                   c->hit.defeated != !(ram[c->targetAddress] & 64);
      c->hits++;
      c->applying = false;
      break;
    case 0x059701:
      if(!mapped) { c->skipped++; return; }
      read_slots(&c->party, ram, 0x40);
      begin_rewards(&c->rewards, &c->party);
      c->starting = true;
      break;
    case 0x059767:
      if(!c->starting) return;
      for(unsigned i = 0; i < ENEMY_SLOTS; i++)
        c->failed |= c->rewards.opponents.type[i] != ram[0x17c1+i];
      c->failed |= c->rewards.experience != triple(ram + 0x14f3);
      c->rewardStarts++;
      c->starting = false;
      break;
    case 0x1d8c33:
      if(!mapped) { c->skipped++; return; }
      for(unsigned i = 0; i < ENEMY_SLOTS; i++)
        c->rewards.opponents.type[i] = ram[0x17c1+i];
      c->rewards.experience = triple(ram + 0x14f3);
      c->scoring = count_defeat(&c->rewards, &c->assets.catalog, word(ram+0x14c5) / 32);
      if(!c->scoring) c->skipped++;
      break;
    case 0x1d8c66:
      if(!c->scoring) return;
      c->failed |= c->rewards.experience != triple(ram + 0x14f3);
      c->lastDefeatTotal = c->rewards.experience;
      c->defeats++;
      c->scoring = false;
      break;
    case 0x058fae:
      if(!mapped) { c->skipped++; return; }
      c->heroOffset = word(ram + 0x14f9);
      if(c->heroOffset >= ALLY_SLOTS * 32) return;
      c->hero = read_hero(ram + 0xb00 + c->heroOffset);
      c->growth = award_experience(&c->hero, c->assets.growth, triple(ram + 0x14f3));
      c->awarding = c->growth != INVALID_GROWTH;
      if(!c->awarding) c->skipped++;
      break;
    case 0x058fe1:
      if(!c->awarding) return;
      c->failed |= !same_hero(&c->hero, read_hero(ram + 0xb00 + c->heroOffset)) ||
                   ram[0x1f] != (c->growth == LEVEL_UP ? 128 : 0);
      c->awards++;
      c->exitPhase = VICTORY;
      c->awarding = false;
      break;
    case 0x01f611:
      if(!mapped) { c->skipped++; return; }
      read_slots(&c->party, ram, 0x40);
      c->positioning = position_enemies(&c->party, &c->assets.catalog);
      if(!c->positioning) c->skipped++;
      break;
    case 0x01f65f:
      if(!c->positioning) return;
      for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
        const Enemy *enemy = &c->party.slots[i];
        if(!enemy->present) continue;
        EnemyPosition pos = enemy->position;
        unsigned packed = i < SPRITE_SLOTS ? pos.x + 256u * pos.y
                                           : 2u * (pos.x + BACKDROP_SIDE * pos.y);
        c->failed |= packed != word(ram + 0xe0f + 32*i);
      }
      c->positions++;
      c->positioning = false;
      break;
    case 0x01f4b6:
      c->composing = mapped && predict_sprites(c, ram);
      if(!c->composing) c->skipped++;
      break;
    case 0x01f4e8:
      c->painting = mapped && predict_backdrop(c, ram);
      if(!c->painting) c->skipped++;
      if(!c->composing) return;
      for(unsigned i = 0; i < SPRITE_SLOTS; i++) {
        if(!c->sprites[i].count) continue;
        c->failed |= !same_sprite(&c->sprites[i], ram + 0x5000 + i * 256);
        c->compositions++;
      }
      c->composing = false;
      break;
    case 0x01f525:
      if(!c->painting) return;
      for(unsigned y = 0; y < BACKDROP_SIDE; y++)
        for(unsigned x = 0; x < BACKDROP_SIDE; x++)
          c->failed |= c->backdrop.tiles[y][x] != word(ram + 0x4000 + 2*(y*BACKDROP_SIDE+x));
      c->painting = false;
      c->backdrops++;
      break;
    case 0x01d4d5: {
      if(!mapped) { c->skipped++; return; }
      DialogueState state = {
        .suppressOpening=ram[0xea2]&32,
        .opening=ram[0xea2]&128 ? POWER_OPENING : ram[0xea2]&64 ? RARE_OPENING : STANDARD_OPENING
      };
      ActionResult result = apply_dialogue_action(&state, 0, CHECK_OPENING, NULL);
      c->checkingScript = true;
      c->openingScript = result.script;
      break;
    }
    case 0x01d4fe:
      if(!c->checkingScript) return;
      c->checkingScript = false;
      c->failed |= ram[0x72e] != 0;
      if(c->openingScript) {
        c->failed |= word(ram+0x72c) != c->openingScript || word(ram+0x72a) ||
                     ram[0x71b] != 128;
      }
      if(c->openingScript == 11) {
        c->exitPhase = ENEMY_FLED;
        c->retreats++;
      }
      c->openingScripts++;
      break;
    case 0x0198b3:
      if(!mapped) { c->skipped++; return; }
      c->penaltyHand.count = HAND_SIZE;
      for(unsigned i = 0; i < HAND_SIZE; i++) {
        const uint8_t *p = ram + 0x143 + 6*i;
        c->penaltyHand.cards[i] = (BattleCard){p[0],p[1],p[2]};
      }
      c->escapeLocked = weaken_hand(&c->penaltyHand);
      c->checkingPenalty = true;
      break;
    case 0x0198bb:
      if(!c->checkingPenalty) return;
      for(unsigned i = 0; i < HAND_SIZE; i++)
        c->failed |= !same_card(c->penaltyHand.cards[i], ram + 0x143 + 6*i);
      c->failed |= ((ram[0xc41] & 128) != 0) != c->escapeLocked;
      c->checkingPenalty = false;
      c->penalties++;
      break;
    case 0x01ad04: {
      if(!mapped) { c->skipped++; return; }
      read_team_power(c, ram);
      c->escapeRng = streams(ram);
      EscapeRule rule = ram[0xc41] & 64 ? ESCAPE_BLOCKED :
                        ram[0xc41] & 32 ? ESCAPE_GUARANTEED : ESCAPE_NORMAL;
      BattleOpening opening = ram[0xea2] & 64 ? RARE_OPENING : STANDARD_OPENING;
      c->escaped = roll_escape(c->allies, c->enemies, opening, rule, &c->escapeRng);
      c->escaping = true;
      break;
    }
    case 0x01ad2b:
      if(!c->escaping) return;
      c->failed |= y != (c->escaped ? 13u : 14u) || !same_streams(c->escapeRng, ram);
      if(c->escaped) c->exitPhase = PARTY_ESCAPED;
      c->escaping = false;
      c->escapeChecks++;
      break;
    case 0x01f871:
      if(mapped) predict_opening(c, ram);
      else c->skipped++;
      break;
    case 0x01f88f: case 0x01f90e:
      if(!c->opening) return;
      c->failed |= c->openingFlags != ram[0xea2] || !same_streams(c->rng, ram);
      if(c->comparePower)
        c->failed |= c->allies != word(ram + 0x63) + 65536u * ram[0x65] ||
                     c->enemies != word(ram + 0x67) + 65536u * ram[0x69];
      c->openings++;
      c->opening = false;
      break;
    case 0x01f692:
      if(!mapped || ram[0xea3] >= REV1_GROUPS) { c->skipped++; return; }
      read_slots(&c->party, ram, 0xff);
      arrange_enemies(&c->party, &c->assets.groups[ram[0xea3]]);
      c->forming = true;
      break;
    case 0x01f6db:
      if(!c->forming) return;
      c->failed |= !same_formation(&c->party, ram);
      c->forming = false;
      c->formations++;
      break;
    case 0x01f719:
      if(!mapped) { c->skipped++; return; }
      read_slots(&c->party, ram, 0xff);
      c->rng = streams(ram);
      c->initializing = initialize_enemies(&c->party, &c->assets.catalog, &c->rng);
      if(!c->initializing) c->skipped++;
      break;
    case 0x01f7f1:
      if(!c->initializing) return;
      c->failed |= !same_stats(&c->party, ram) || !same_streams(c->rng, ram);
      c->initializing = false;
      c->stats++;
      break;
    case 0x01f802:
      if(!mapped) { c->skipped++; return; }
      if(ram[0xd9b] & 128) return; /* deferred draw */
      read_slots(&c->party, ram, 0xff);
      c->rng = streams(ram);
      c->dealing = deal_enemy_cards(&c->party, &c->assets.catalog, &c->rng);
      if(!c->dealing) c->skipped++;
      break;
    case 0x01f83c:
      if(!c->dealing) return;
      for(unsigned i = 0; i < ENEMY_SLOTS; i++)
        c->failed |= !same_card(c->party.slots[i].card, ram + 0xe14 + 32 * i);
      c->failed |= !same_streams(c->rng, ram);
      c->dealing = false;
      c->hands++;
      break;
    case 0x0594a1:
      if(!mapped || type >= REV1_ENEMIES) { c->skipped++; return; }
      c->cardRng = streams(ram);
      c->card = draw_enemy_card(&c->assets.types[type], &c->cardRng);
      c->drawing = true;
      break;
    case 0x059569:
      if(!c->drawing) return;
      c->failed |= !same_card(c->card, ram) || !same_streams(c->cardRng, ram);
      c->drawing = false;
      c->draws++;
      break;
  }
}
