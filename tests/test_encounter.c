#include "engine/encounter.h"
#include "engine/growth.h"
#include "engine/roster.h"
#include <stdio.h>
#include <stdlib.h>

#define CHECK(expr) do { if(!(expr)) { fprintf(stderr, "line %d: %s\n", __LINE__, #expr); exit(1); } } while(0)

static const EnemyType types[] = {
  {.school=1, .defense=20}, {.school=2, .defense=20, .experience=7}
};
static const EnemyCatalog catalog = {.types=types, .typeCount=2};
static const MoveList moves[] = {
  {.count=1, .entries={{0,16,4,0}}},
  {.count=1, .entries={{0,16,4,0}}}
};
static const uint8_t costs[KI_COST_COUNT] = {0};
static const GrowthPath growth[GROWTH_PATHS] = {
  {.minimum=1, .maximum=2, .levels={[1]={.experience=14, .maxHp=110, .powerGain=20}}}
};
static const BattleRules rules = {&catalog, moves, costs, growth, NULL};
static const Hero hero = {.active=true, .hp=100, .maxHp=100, .power=400, .level=1};
static const Enemy rival = {
  .present=true, .type=1, .hp=100, .maxHp=100, .power=400, .level=1,
  .school=2, .defense=20, .card={1,2,3}
};

static void confirm_default(Encounter *battle) {
  CHECK(battle->menu.step == CHOOSE_HERO);
  for(unsigned i = 0; i < 3; i++) CHECK(battle_confirm(battle, battle->menu.cursor));
}

static void test_retarget_and_growth(void) {
  Hero heroes[ALLY_SLOTS] = {[0]=hero, [1]=hero, [3]=hero};
  heroes[1].hp = 0;
  heroes[2] = hero;
  heroes[2].withdrawn = true;
  EnemyParty party = {.count=2, .slots={[1]=rival,[4]=rival}};
  party.slots[1].hp = party.slots[4].hp = 1;
  PlayerHand hand = {.count=2, .cards={{6,2,3},{5,2,3}}};
  Encounter battle;
  CHECK(begin_encounter(&battle, rules, 0, heroes, &party, &hand));
  CHECK(!battle_confirm(&battle, 8) && battle.menu.cursor == 0);
  confirm_default(&battle);
  confirm_default(&battle);
  CHECK(battle.menu.targets[0] == 1 && battle.menu.targets[3] == 1);
  TurnResult result;
  RandomStreams rng = {0};
  CHECK(play_turn(&battle, &rng, (TurnInput){0}, &result));
  CHECK(result.actor.slot == 0 && result.target == 1 && result.hit.defeated);
  CHECK(!battle.enemies.slots[1].present && battle.enemies.count == 1);
  CHECK(battle.rewards.experience == 7 && !battle.heroes[0].experience);
  CHECK(play_turn(&battle, &rng, (TurnInput){0}, &result));
  CHECK(result.actor.slot == 3 && result.target == 4 && battle.phase == VICTORY);
  CHECK(battle.heroes[0].experience == 14 && battle.heroes[3].experience == 14);
  CHECK(!battle.heroes[1].experience && !battle.heroes[1].hp);
  CHECK(!battle.heroes[2].experience && battle.heroes[2].hp == 100);
  CHECK(!battle.menu.heroes[2].available);
  CHECK(battle.heroes[3].level == 2 && battle.heroes[3].power == 420);
  CHECK(!play_turn(&battle, &rng, (TurnInput){0}, &result));
  CHECK(battle.heroes[0].experience == 14);
  CHECK(heroes[0].level == 1 && party.count == 2 && hand.count == 2);
}

static void test_enemy_retreat(void) {
  EnemyType local[] = {types[0],types[1]};
  local[1].retreat = (RetreatProfile){RETREAT_NO_KI,RETREAT_NO_KI};
  EnemyCatalog foes = catalog;
  foes.types = local;
  BattleRules custom = rules;
  custom.catalog = &foes;
  Hero heroes[ALLY_SLOTS] = {[2]=hero};
  EnemyParty party = {.count=1,.slots={[4]=rival}};
  party.slots[4].card.attack = 7;
  PlayerHand hand = {.count=1,.cards={{2,2,3}}};
  Encounter battle;
  CHECK(begin_encounter(&battle,custom,0,heroes,&party,&hand));
  CHECK(battle.roundCounter == 0);
  confirm_default(&battle);
  TurnResult result;
  RandomStreams rng = {0};
  CHECK(play_turn(&battle,&rng,(TurnInput){0},&result));
  CHECK(result.retreated && result.announcement == 94 && !result.moreTargets);
  CHECK(battle.phase == VICTORY && battle.heroes[2].hp == hero.hp);
  CHECK(!battle.enemies.slots[4].present && battle.enemies.slots[4].hp == rival.hp);
  CHECK(!battle.enemies.count && battle.escapedEnemies == 1 && !battle.rewards.experience);
}

static void test_enemy_turn(void) {
  Hero heroes[ALLY_SLOTS] = {[2]=hero};
  heroes[2].hp = 1;
  EnemyParty party = {.count=1, .slots={[4]=rival}};
  party.slots[4].card.attack = 7;
  PlayerHand hand = {.count=1, .cards={{2,2,3}}};
  Encounter battle;
  CHECK(begin_encounter(&battle, rules, 0, heroes, &party, &hand));
  confirm_default(&battle);
  TurnResult result = {.target=99};
  RandomStreams rng = {0};
  CHECK(play_turn(&battle, &rng, (TurnInput){0}, &result));
  CHECK(rng.first == 102 && !rng.second);
  CHECK(result.actor.side == ENEMY_TURN && result.actor.slot == 4 && result.target == 2);
  CHECK(battle.phase == DEFEAT && battle.heroes[2].hp == 0);
  CHECK(!battle.rewards.experience);
}

static void test_next_round(void) {
  Hero heroes[ALLY_SLOTS] = {hero};
  EnemyParty party = {.count=1, .slots={rival}};
  PlayerHand hand = {.count=1, .cards={{5,2,3}}};
  Encounter battle;
  CHECK(begin_encounter(&battle, rules, 0, heroes, &party, &hand));
  confirm_default(&battle);
  TurnResult result;
  TurnInput input = {.blockReactions=true};
  RandomStreams rng = {0};
  CHECK(play_turn(&battle, &rng, input, &result) && result.actor.side == ALLY_TURN);
  CHECK(play_turn(&battle, &rng, input, &result) && result.actor.side == ENEMY_TURN);
  CHECK(play_turn(&battle, &rng, input, &result) && result.actor.side == ROUND_OVER);
  CHECK(battle.phase == NEED_CARDS && !battle.hand.count);
  Encounter ordinary = battle;
  RandomStreams before = rng;
  PlayerDeck deck = {0};
  /* A bad type late in the draw cannot consume earlier cards or seeds. */
  ordinary.enemies.slots[4].type = EMPTY_ENEMY;
  CHECK(!deal_next_round(&ordinary, &deck, &rng, 5, 1));
  CHECK(ordinary.phase == NEED_CARDS && !ordinary.hand.count);
  CHECK(ordinary.enemies.slots[0].card.attack == rival.card.attack);
  CHECK(before.first == rng.first && before.second == rng.second);
  ordinary.enemies.slots[4].type = 0;
  CHECK(deal_next_round(&ordinary, &deck, &rng, 5, 1));
  CHECK(ordinary.hand.count == HAND_SIZE && !ordinary.sequence.count);
  CHECK(!deal_next_round(&ordinary, &deck, &rng, 5, 1));
  BattleCard cards[ENEMY_SLOTS] = {{8,2,3}};
  uint16_t hp = battle.enemies.slots[0].hp;
  CHECK(hp < rival.hp && begin_round(&battle, &hand, cards));
  CHECK(battle.phase == ENTER_COMMANDS && battle.enemies.slots[0].hp == hp);
  CHECK(!battle.orders.ready);
  confirm_default(&battle);
  CHECK(play_turn(&battle, &rng, input, &result) && result.actor.side == ENEMY_TURN);
}

static void test_gohan_turns(void) {
  EnemyType fighters[] = {types[0],types[1]};
  fighters[0].identity = F_GOHAN;
  EnemyCatalog roster = {.types=fighters,.typeCount=2};
  BattleRules custom = rules;
  custom.catalog = &roster;
  EnemyParty party = {.count=1,.slots={rival}};
  PlayerHand hand = {.count=1,.cards={{5,2,3}}};
  BattleCard cards[ENEMY_SLOTS] = {rival.card};
  TurnInput input = {.blockReactions=true};
  for(unsigned level = 10; level <= 11; level++) {
    Hero heroes[ALLY_SLOTS] = {hero};
    heroes[0].level = level;
    Encounter battle;
    RandomStreams rng = {0};
    CHECK(begin_encounter(&battle,custom,0,heroes,&party,&hand));
    GohanReaction reaction = level == 10 ? GOHAN_FEAR : GOHAN_POWER;
    for(unsigned round = 0; round < 2; round++) {
      if(round) CHECK(begin_round(&battle,&hand,cards));
      CHECK(battle.roundCounter == round);
      confirm_default(&battle);
      /* Danger is sampled during planning, even if HP recovers by
       * the time the turn starts. It cannot trigger twice. */
      battle.heroes[0].hp = 9;
      CHECK(prepare_round_moves(&battle,&rng));
      battle.heroes[0].hp = 100;
      TurnResult result;
      CHECK(play_turn(&battle,&rng,input,&result));
      CHECK(result.actor.side == ALLY_TURN && battle.gohan == reaction);
      CHECK(result.gohan == (round ? GOHAN_NONE : reaction));
      if(!round && reaction == GOHAN_FEAR) {
        CHECK(result.skipped && result.hit.hp == rival.hp && !battle.sequence.count);
        CHECK(!result.followedUp && !result.countered && !result.moreTargets);
      } else {
        Strike strike = {.attacker=result.accuracy.attacker,.target=result.accuracy.target,
                         .attackNumber=1,.doubleStrength=reaction == GOHAN_POWER};
        CHECK(!result.skipped && result.damage.damage == calculate_damage(&strike).damage);
        CHECK(result.hit.hp < rival.hp);
      }
      CHECK(play_turn(&battle,&rng,input,&result) && result.actor.side == ENEMY_TURN);
      CHECK(play_turn(&battle,&rng,input,&result) && result.actor.side == ROUND_OVER);
    }
  }
}

static void test_vegeta_turns(void) {
  EnemyType fighters[F_VEGETA80+1] = {types[0],types[1],[F_VEGETA80]=types[0]};
  fighters[F_VEGETA80].identity = F_VEGETA;
  MoveList techniques[F_VEGETA80+1] = {moves[0],moves[1],[F_VEGETA80]=moves[0]};
  EnemyCatalog roster = {.types=fighters,.typeCount=F_VEGETA80+1};
  BattleRules custom = rules;
  custom.catalog = &roster;
  custom.moves = techniques;
  EnemyParty party = {.count=1,.slots={rival}};
  party.slots[0].card.attack = 7;
  Hero heroes[ALLY_SLOTS] = {hero,hero};
  heroes[0].type = F_VEGETA80;
  heroes[0].path = PATH_VEGETA;
  for(unsigned mode = 0; mode < 5; mode++) {
    PlayerHand hand = {.count=mode == 1 ? 2 : 1,.cards={{2,2,3},{3,3,3}}};
    Encounter b;
    RandomStreams rng = {0};
    heroes[1].active = mode != 4;
    CHECK(begin_encounter(&b,custom,0,heroes,&party,&hand));
    confirm_default(&b);
    if(mode == 1) confirm_default(&b);
    TurnInput input = {.blockReactions=true,.frame=mode == 2 ? 1 : mode == 3 ? 4 : 0};
    TurnResult t;
    CHECK(play_turn(&b,&rng,input,&t));
    if(mode < 2) {
      CHECK(t.skipped && t.actor.side == ALLY_TURN && !b.sequence.count);
      CHECK(t.vegeta.action == (mode ? VEGETA_REFUSES : VEGETA_SHIELD));
      CHECK(b.round.allies[0].state == UNCOMMITTED);
      CHECK(b.round.allies[1].state == (mode ? READY_TO_ACT : ALREADY_ACTED));
      CHECK(play_turn(&b,&rng,input,&t) && t.actor.side == ENEMY_TURN && t.target == 1);
    } else if(mode == 2) {
      CHECK(t.vegeta.action == VEGETA_FIRST && t.actor.side == ALLY_TURN && b.vegetaUsed);
      CHECK(play_turn(&b,&rng,input,&t) && t.actor.side == ENEMY_TURN);
    } else {
      CHECK(t.actor.side == ENEMY_TURN && t.target == 0 && b.vegetaUsed == (mode == 3));
    }
    CHECK(t.vegeta.action == VEGETA_NORMAL);
  }
}

/* Enemy Vegeta redraws a weaker card. Gohan's burst redraws twice.
 * In both cases the opposing fighter gets the next turn. */
static void test_repeat_actions(void) {
  EnemyType fighters[] = {types[0],types[1]};
  fighters[0].identity = F_GOHAN;
  fighters[0].actionRate = SINGLE_ACTION;
  fighters[1].identity = F_VEGETA;
  fighters[1].actionRate = REPEAT_ALWAYS;
  for(unsigned i = 0; i < 2; i++) {
    for(unsigned j = 0; j < CARD_WEIGHTS; j++)
      fighters[i].cards.attack[j] = fighters[i].cards.defense[j] = i+1;
    for(unsigned j = 0; j < SUIT_WEIGHTS; j++) fighters[i].cards.suits[j] = 3;
  }
  EnemyCatalog roster = {.types=fighters,.typeCount=2};
  BattleRules custom = rules;
  custom.catalog = &roster;
  EnemyParty party = {.count=1,.slots={rival}};
  party.slots[0].card.attack = 8;
  party.slots[0].maxHp = party.slots[0].hp = 1000;
  Hero heroes[ALLY_SLOTS] = {hero};
  heroes[0].level = 11;
  heroes[0].maxHp = heroes[0].hp = 1000;
  PlayerHand hand = {.count=1,.cards={{5,2,3}}};
  Encounter b;
  RandomStreams rng = {0};
  CHECK(begin_encounter(&b,custom,0,heroes,&party,&hand));
  confirm_default(&b);
  CHECK(prepare_round_moves(&b,&rng));
  b.orders.gohan = GOHAN_POWER;
  const TurnSide order[] = {ENEMY_TURN,ALLY_TURN,ENEMY_TURN,ALLY_TURN,ALLY_TURN,ROUND_OVER};
  const unsigned enemyCost[] = {4,4,7,7,7,7}, heroCost[] = {0,3,3,6,7,7};
  for(unsigned i = 0; i < 6; i++) {
    TurnResult t;
    CHECK(play_turn(&b,&rng,(TurnInput){.counter=3,.followUp=31},&t));
    CHECK(t.actor.side == order[i]);
    CHECK(b.orders.enemySpent[0] == enemyCost[i] && b.orders.allySpent[0] == heroCost[i]);
    CHECK(b.round.enemies[0].card.attack == 2 && b.enemies.slots[0].card.attack == 2);
    CHECK(b.round.allies[0].card.attack == (i ? 1 : 5));
    CHECK(t.gohan == (i == 1 ? GOHAN_POWER : GOHAN_NONE));
    CHECK(!b.hand.count);
  }
  BattleCard cards[ENEMY_SLOTS] = {rival.card};
  CHECK(begin_round(&b,&hand,cards));
  CHECK(!b.orders.allySpent[0] && !b.orders.enemySpent[0] && !b.orders.gohanBurst);
}

static void test_technique_strength(void) {
  Hero heroes[ALLY_SLOTS] = {hero};
  EnemyParty party = {.count=1, .slots={rival}};
  PlayerHand hand = {.count=1, .cards={{6,2,3}}};
  Encounter battle;
  CHECK(begin_encounter(&battle,rules,0,heroes,&party,&hand));
  confirm_default(&battle);
  battle.orders.ready = true;
  battle.orders.heroes[0].move = (ResolvedMove){3,16,4};
  for(unsigned seed = 0; seed < 16; seed++) {
    Encounter trial = battle;
    TurnResult result;
    RandomStreams rng = {.first=seed};
    CHECK(play_turn(&trial,&rng,(TurnInput){.blockReactions=true},&result));
    CHECK(result.actor.side == ALLY_TURN && result.move.id == 3);
    Strike strike = {.attacker=result.accuracy.attacker,.target=result.accuracy.target,
                     .attackNumber=result.accuracy.attackNumber,
                     .bonus=technique_bonus(3,true,false,result.actionRoll)};
    DamageRoll expected = calculate_damage(&strike);
    CHECK(result.techniqueBonus == strike.bonus);
    CHECK(result.damage.damage == expected.damage && result.damage.grade == expected.grade);

    /* The field samples strength before waiting for the accuracy roll.
     * Keep the later stream fixed while varying only the first sample. */
    static const unsigned hits[] = {1,1,1,2,2,2,2,2,2,3,3,3,3,4,4,4};
    trial = battle;
    rng = (RandomStreams){.first=0x847a};
    TurnInput field = {.blockReactions=true,.accuracy=seed,.barrageWaits=5038};
    CHECK(play_turn(&trial,&rng,field,&result));
    CHECK(result.techniqueBonus == hits[seed]);
    strike.bonus = hits[seed];
    expected = calculate_damage(&strike);
    CHECK(result.damage.damage == expected.damage && result.damage.grade == expected.grade);
  }
}

static void test_counter(void) {
  Hero heroes[ALLY_SLOTS] = {hero};
  heroes[0].power = heroes[0].hp = 1;
  EnemyParty party = {.count=1, .slots={rival}};
  PlayerHand hand = {.count=1, .cards={{5,2,3}}};
  MoveList attacks[] = {moves[0], moves[1]};
  attacks[0].entries[0].parameter = 0;
  BattleRules custom = rules;
  custom.moves = attacks;
  Encounter battle;
  CHECK(begin_encounter(&battle, custom, 0, heroes, &party, &hand));
  confirm_default(&battle);
  TurnResult result;
  RandomStreams rng = {0};
  TurnInput input = {.accuracy=15, .followUp=31, .counter=0};
  CHECK(play_turn(&battle, &rng, input, &result));
  CHECK(!result.score && result.hit.hp == rival.hp && result.countered);
  CHECK(result.reactionHit.defeated && battle.phase == DEFEAT);
  CHECK(!battle.heroes[0].hp && battle.enemies.count == 1);
}

static void test_failed_reward(void) {
  Hero heroes[ALLY_SLOTS] = {hero, hero};
  EnemyParty party = {.count=1, .slots={rival}};
  party.slots[0].hp = 1;
  PlayerHand hand = {.count=2, .cards={{5,2,3},{5,2,3}}};
  GrowthPath paths[GROWTH_PATHS] = {{.minimum=2, .maximum=1}};
  BattleRules custom = rules;
  custom.growth = paths;
  Encounter battle;
  CHECK(begin_encounter(&battle, custom, 0, heroes, &party, &hand));
  confirm_default(&battle);
  confirm_default(&battle);
  TurnResult result = {.target=99};
  RandomStreams rng = {0};
  CHECK(!play_turn(&battle, &rng, (TurnInput){0}, &result));
  CHECK(result.target == 99 && !rng.first && !battle.rewards.experience);
  CHECK(battle.enemies.count == 1 && battle.enemies.slots[0].hp == 1);
  CHECK(battle.phase == TAKING_TURNS);
  paths[0] = growth[0];
  CHECK(play_turn(&battle, &rng, (TurnInput){0}, &result));
  CHECK(rng.first && battle.phase == VICTORY && battle.heroes[1].experience == 7);
}

static void test_enemy_tactics(void) {
  EnemyType fighters[5] = {[0]=types[0], [4]=types[1]};
  EnemyCatalog roster = {.types=fighters, .typeCount=5};
  MoveList attacks[5] = {[0]=moves[0], [4]={.count=2, .entries={{0,16,4,0},{2,20,6,4}}}};
  const uint8_t prices[KI_COST_COUNT] = {[2]=4};
  BattleRules custom = {&roster, attacks, prices, growth, NULL};
  Hero heroes[ALLY_SLOTS] = {hero};
  EnemyParty party = {.count=1, .slots={rival}};
  party.slots[0].type = 4;
  party.slots[0].card = (BattleCard){7,2,5};
  PlayerHand hand = {.count=1, .cards={{2,2,3}}};
  for(unsigned ki = 3; ki <= 4; ki++) {
    party.slots[0].ki = ki;
    Encounter battle;
    CHECK(begin_encounter(&battle, custom, 0, heroes, &party, &hand));
    CHECK(!battle.plans[0].moveIndex);
    confirm_default(&battle);
    RandomStreams rng = {0};
    CHECK(prepare_round_moves(&battle, &rng));
    CHECK(battle.orders.enemies[0].move.id == (ki == 4 ? 2 : 0));
    TurnResult turn;
    CHECK(play_turn(&battle, &rng, (TurnInput){.blockReactions=true}, &turn));
    CHECK(turn.actor.side == ENEMY_TURN && turn.move.strength == (ki == 4 ? 6 : 4));
    CHECK(battle.enemies.slots[0].ki == (ki == 4 ? 0 : 3));
  }
}

static void test_auto(void) {
  Hero heroes[ALLY_SLOTS] = {[0]=hero, [2]=hero, [4]=hero};
  heroes[2].power++;
  heroes[4].path = 11;
  EnemyParty party = {.count=2, .slots={[1]=rival, [4]=rival}};
  PlayerHand hand = {.count=3, .cards={{1,8,3},{4,2,1},{7,3,4}}};
  Encounter battle;
  CHECK(begin_encounter(&battle, rules, 0, heroes, &party, &hand));
  CHECK(battle_auto(&battle, NULL, NULL, 0));
  CHECK(battle.phase == TAKING_TURNS && battle.autoHeroes && battle.hand.count == 1);
  CHECK(battle.round.allies[2].card.attack == 7 && battle.menu.targets[2] == 0);
  CHECK(battle.round.allies[0].card.attack == 4 && battle.menu.targets[0] == AUTO_TARGET);
  CHECK(battle.round.allies[4].state == UNCOMMITTED && battle.hand.cards[0].defense == 8);
  CHECK(!battle_auto(&battle, NULL, NULL, 0));
  TurnResult turn;
  RandomStreams rng = {.first=1};
  CHECK(play_turn(&battle, &rng, (TurnInput){.blockReactions=true}, &turn));
  CHECK(turn.actor.side == ALLY_TURN && turn.actor.slot == 2);
  CHECK(turn.target == 4 && !turn.moreTargets && rng.first == 127);
  CHECK(begin_encounter(&battle, rules, 0, heroes, &party, &hand));
  confirm_default(&battle);
  CHECK(!battle_auto(&battle, NULL, NULL, 0));
  CHECK(battle.hand.count == 2);
}

static void test_group_reactions(void) {
  Hero heroes[ALLY_SLOTS] = {hero};
  heroes[0].power = 1;
  MoveList attacks[] = {moves[0], moves[1]};
  attacks[0].entries[0].parameter = 0;
  BattleRules custom = rules;
  custom.moves = attacks;
  PlayerHand hand = {.count=1, .cards={{5,2,1}}};
  for(unsigned count = 1; count <= 2; count++) {
    EnemyParty party = {.count=count, .slots={rival}};
    if(count == 2) party.slots[4] = rival;
    for(unsigned counter = 0; counter < 2; counter++) {
      Encounter battle;
      CHECK(begin_encounter(&battle, custom, 0, heroes, &party, &hand));
      confirm_default(&battle);
      RandomStreams rng = {0};
      TurnInput input = {.accuracy=15, .followUp=counter ? 31 : 0, .counter=0};
      for(unsigned i = 0; i < count; i++) {
        TurnResult result;
        CHECK(play_turn(&battle, &rng, input, &result));
        CHECK(!result.score && result.target == 4*i);
        CHECK(result.moreTargets == (i+1 < count));
        CHECK(result.followedUp == (count == 1 && !counter));
        CHECK(result.countered == (count == 1 && counter));
      }
    }
  }
}

static void test_group_attack(void) {
  Hero heroes[ALLY_SLOTS] = {hero};
  heroes[0].maxKi = heroes[0].ki = 20;
  EnemyParty party = {.count=2, .slots={[1]=rival,[4]=rival}};
  party.slots[1].hp = party.slots[4].hp = 1;
  MoveList list[] = {moves[0], moves[1]};
  list[0].count = 2;
  list[0].entries[1] = (BattleMove){0x12,16,4,6};
  uint8_t prices[KI_COST_COUNT] = {[0x12]=6};
  BattleRules custom = rules;
  custom.moves = list;
  custom.kiCosts = prices;
  for(unsigned technique = 0; technique < 2; technique++) {
    /* Leveling refills Ki. Keep the technique case below the threshold. */
    GrowthPath paths[GROWTH_PATHS] = {growth[0]};
    if(technique) paths[0].levels[1].experience++;
    custom.growth = paths;
    PlayerHand hand = {.count=1, .cards={{6,2,technique ? 5 : 1}}};
    Encounter battle;
    CHECK(begin_encounter(&battle, custom, 0, heroes, &party, &hand));
    confirm_default(&battle);
    TurnResult result;
    RandomStreams rng = {0};
    TurnInput input = {.blockReactions=true};
    CHECK(play_turn(&battle, &rng, input, &result));
    CHECK(result.target == 1 && result.hit.defeated && result.moreTargets);
    CHECK(result.move.id == (technique ? 0x12 : 0));
    CHECK(battle.heroes[0].ki == 20 && battle.rewards.experience == 7);
    CHECK(battle.phase == TAKING_TURNS && !battle.heroes[0].experience);
    RandomStreams before = rng;
    CHECK(play_turn(&battle, &rng, input, &result));
    CHECK(before.first == rng.first && before.second == rng.second);
    CHECK(result.target == 4 && result.hit.defeated && !result.moreTargets);
    CHECK(result.actor.side == ALLY_TURN && result.actor.slot == 0);
    CHECK(battle.heroes[0].ki == (technique ? 14 : 20));
    CHECK(battle.phase == VICTORY && battle.heroes[0].experience == 14);
    CHECK(battle.heroes[0].level == (technique ? 1 : 2));
  }
}

static void test_enemy_group(void) {
  Hero heroes[ALLY_SLOTS] = {[1]=hero, [4]=hero, [8]=hero};
  EnemyParty party = {.count=1, .slots={[3]=rival}};
  party.slots[3].card = (BattleCard){6,2,2};
  PlayerHand hand = {.count=2, .cards={{7,2,3},{3,2,3}}};
  Encounter battle;
  CHECK(begin_encounter(&battle, rules, 0, heroes, &party, &hand));
  confirm_default(&battle);
  CHECK(battle_confirm(&battle, 8) && battle_confirm(&battle, 0));
  CHECK(battle_confirm(&battle, battle.menu.cursor));
  TurnResult result;
  RandomStreams rng = {0};
  TurnInput input = {.blockReactions=true};
  CHECK(play_turn(&battle, &rng, input, &result) && result.actor.side == ALLY_TURN);
  CHECK(play_turn(&battle, &rng, input, &result) && result.actor.side == ENEMY_TURN);
  CHECK(result.target == 1 && result.moreTargets);
  CHECK(play_turn(&battle, &rng, input, &result) && result.actor.side == ENEMY_TURN);
  CHECK(result.target == 8 && !result.moreTargets);
  CHECK(battle.heroes[4].hp == hero.hp && battle.round.enemies[3].state == ALREADY_ACTED);
  CHECK(play_turn(&battle, &rng, input, &result) && result.actor.slot == 8);
}

static void test_shared_defense_limit(void) {
  Hero heroes[ALLY_SLOTS] = {hero, [8]=hero};
  EnemyParty party = {.count=3, .slots={rival,rival,rival}};
  for(unsigned i = 0; i < party.count; i++) party.slots[i].card.attack = 8-i;
  PlayerHand hand = {.count=2, .cards={{1,2,3},{2,2,3}}};
  Encounter b;
  CHECK(begin_encounter(&b, rules, 0, heroes, &party, &hand));
  confirm_default(&b);
  confirm_default(&b);
  b.orders.ready = true;
  for(unsigned i = 0; i < party.count; i++) {
    b.orders.enemies[i].move = (ResolvedMove){0x0c,16,1};
    RandomStreams rng = {.first=i == 1 ? 0 : 1};
    TurnResult result;
    CHECK(play_turn(&b, &rng, (TurnInput){.blockReactions=true}, &result));
    CHECK(result.actor.side == ENEMY_TURN && result.target == (i == 1 ? 0 : 8));
    CHECK(result.loweredDefense == (i == 0));
    CHECK(result.accuracy.target.defense == (i == 2 ? 15 : 20));
    CHECK(!b.defenseLowered[0] && b.defenseLowered[8]);
  }
}

static void test_launch_turn(void) {
  Hero heroes[ALLY_SLOTS] = {hero};
  EnemyParty enemies = {.count=2,.slots={rival,rival}};
  PlayerHand hand = {.count=1,.cards={{7,2,3}}};
  BattleCard cards[ENEMY_SLOTS] = {rival.card,rival.card};
  for(unsigned automatic = 0; automatic < 2; automatic++) {
    Encounter b;
    RandomStreams rng = {0};
    CHECK(begin_encounter(&b,rules,0,heroes,&enemies,&hand));
    CHECK(play_launch(&b,0) && !play_launch(&b,0));
    CHECK(!play_launch(&b,1) && !play_launch(&b,ALLY_SLOTS));
    if(automatic) CHECK(battle_auto(&b,NULL,&rng,0));
    else confirm_default(&b);
    CHECK(b.menu.targets[0] == AUTO_TARGET);
    TurnResult t;
    for(unsigned target = 0; target < 2; target++) {
      CHECK(play_turn(&b,&rng,(TurnInput){.blockReactions=true},&t));
      CHECK(t.actor.side == ALLY_TURN && t.target == target && t.moreTargets == !target);
    }
    for(unsigned tick = 0; b.phase == TAKING_TURNS; tick++)
      CHECK(tick < 12 && play_turn(&b,&rng,(TurnInput){.blockReactions=true},&t));
    CHECK(begin_round(&b,&hand,cards));
    CHECK(!b.menu.heroes[0].forceAuto && can_play_launch(&b,0));
    CHECK(battle_confirm(&b,0) && battle_confirm(&b,0));
    CHECK(b.menu.step == CHOOSE_TARGET);
  }
}

static void test_grandpa_turns(void) {
  Hero heroes[ALLY_SLOTS] = {hero};
  EnemyParty party = {.count=1,.slots={rival}};
  PlayerHand hand = {.count=1,.cards={{1,2,0}}};
  BattleCard cards[ENEMY_SLOTS] = {rival.card};
  Encounter b;
  CHECK(begin_encounter(&b,rules,0,heroes,&party,&hand));
  RandomStreams rng = {0};
  b.enemyStatus[0] = (TurnStatus){.kind=GROUP_DISABLE,.turnsLeft=1,.active=true};
  for(unsigned round = 0; round < 3; round++) {
    if(round) CHECK(begin_round(&b,&hand,cards));
    CHECK(!b.grandpaUsed);
    if(!round) {
      CHECK(play_grandpa_card(&b,2) && !play_grandpa_card(&b,2));
      CHECK(b.enemyStatus[0].kind == GROUP_DISABLE && b.enemyStatus[0].turnsLeft == 2);
    }
    confirm_default(&b);
    bool acted = false;
    for(unsigned i = 0; b.phase == TAKING_TURNS; i++) {
      TurnResult result;
      CHECK(i < 12 && play_turn(&b,&rng,(TurnInput){.blockReactions=true},&result));
      if(b.phase == NEED_CARDS || result.actor.side != ENEMY_TURN) continue;
      CHECK(result.skipped == (round < 2));
      acted = true;
    }
    CHECK(acted && b.phase == NEED_CARDS);
    CHECK(b.enemyStatus[0].active == (round == 0));
  }
}

static void test_lost_turn(void) {
  Hero heroes[ALLY_SLOTS] = {hero};
  heroes[0].ki = heroes[0].maxKi = 20;
  EnemyParty party = {.count=2, .slots={rival,rival}};
  MoveList list[] = {moves[0], moves[1]};
  list[0].count = 2;
  list[0].entries[1] = (BattleMove){0x12,16,4,6};
  uint8_t prices[KI_COST_COUNT] = {[0x12]=6};
  BattleRules custom = rules;
  custom.moves = list;
  custom.kiCosts = prices;
  PlayerHand hand = {.count=1, .cards={{7,2,5}}};
  Encounter b;
  CHECK(begin_encounter(&b, custom, 0, heroes, &party, &hand));
  b.heroStatus[0] = (TurnStatus){.kind=SINGLE_DISABLE, .turnsLeft=1, .active=true};
  confirm_default(&b);
  RandomStreams rng = {0};
  TurnResult result;
  TurnInput input = {.blockReactions=true};
  CHECK(play_turn(&b, &rng, input, &result));
  CHECK(result.skipped && !result.moreTargets && !result.followedUp);
  CHECK(b.heroes[0].ki == 20 && !b.sequence.count);
  CHECK(b.heroStatus[0].active && !b.heroStatus[0].turnsLeft);
  for(unsigned i = 0; i < 2; i++) {
    CHECK(play_turn(&b, &rng, input, &result));
    CHECK(result.actor.side == ENEMY_TURN && !result.skipped);
    CHECK(result.accuracy.targetDisabled && result.score == 1);
  }
  CHECK(play_turn(&b, &rng, input, &result) && b.phase == NEED_CARDS);
  CHECK(!b.heroStatus[0].active);
  BattleCard cards[ENEMY_SLOTS] = {rival.card, rival.card};
  CHECK(begin_round(&b, &hand, cards));
  confirm_default(&b);
  for(unsigned i = 0; i < 2; i++) {
    CHECK(play_turn(&b, &rng, input, &result));
    CHECK(!result.skipped && result.actor.side == ALLY_TURN && result.target == i);
    CHECK(b.heroes[0].ki == (i ? 14 : 20));
  }
}

static void test_saved_power(void) {
  uint32_t powers[GROWTH_PATHS] = {12, 41};
  Hero heroes[ALLY_SLOTS] = {
    {.active=true,.hp=100,.path=0,.power=25},
    {.active=true,.hp=0,.path=1,.power=50},
    {.active=true,.hp=1,.path=GROWTH_PATHS,.power=100}
  };
  CHECK(!save_party_power(powers, heroes) && powers[0] == 12);
  CHECK(!restore_party_power(heroes, powers) && heroes[0].power == 25);
  heroes[2].active = false;
  CHECK(save_party_power(powers, heroes) && powers[0] == 25 && powers[1] == 41);
  heroes[0].power = 51;
  CHECK(restore_party_power(heroes, powers));
  CHECK(heroes[0].power == 25 && heroes[1].power == 50 && heroes[2].power == 100);
}

static void test_field_party(void) {
  Encounter b = {.rules=rules, .phase=VICTORY};
  b.heroes[0] = (Hero){.active=true, .path=2, .power=300};
  b.heroes[1] = (Hero){.active=true, .type=0x4a, .hp=12};
  b.heroes[2] = hero;
  b.heroes[2].level = 3;
  b.enemies.slots[3].type = 1;
  FieldParty field = {.saved={[1]={.active=true, .power=230}}};
  RandomStreams rng = {12,37};
  PlayerDeck deck;
  for(unsigned i = 0; i < CARD_WEIGHTS; i++) deck.ranks[i] = 4;
  CHECK(!return_to_field(&b, &field, &deck, &rng, 0));
  CHECK(b.phase == VICTORY && !field.saved[2].active && !field.hand.count);
  CHECK(rng.first == 12 && rng.second == 37);
  b.heroes[2].level = 2;
  CHECK(return_to_field(&b, &field, &deck, &rng, 0));
  CHECK(field.saved[1].power == 230 && field.saved[2].power == 300);
  CHECK(!field.heroes[0].active && field.heroes[1].level == 2);
  CHECK(!field.heroes[2].active && field.hand.count == HAND_SIZE);

  EnemyType profiles[2] = {types[0], types[1]};
  for(unsigned i = 0; i < CARD_WEIGHTS; i++) profiles[1].cards.attack[i] = 8;
  EnemyCatalog opponents = {.types=profiles, .typeCount=2};
  BattleRules custom = rules;
  custom.catalog = &opponents;
  const EnemyFormation group = {{1,EMPTY_ENEMY,EMPTY_ENEMY,EMPTY_ENEMY,EMPTY_ENEMY}};
  /* One power roll and five cards leave the first stream at 1311,
   * selecting the off-guard opening without another draw. */
  rng.first = 21;
  RandomStreams before = rng;
  CHECK(!begin_field_encounter(&b, custom, &field, &group, 1, 1, &rng));
  CHECK(!begin_field_encounter(&b, custom, &field, &group, 1, 0, &rng));
  CHECK(rng.first == before.first && rng.second == before.second && b.phase == NO_BATTLE);
  profiles[1].hp = 70;
  CHECK(begin_field_encounter(&b, custom, &field, &group, 1, 0, &rng));
  CHECK(b.opening == RARE_OPENING && rng.first == 1311);
  CHECK(!b.enemies.slots[3].present && b.enemies.slots[3].card.attack == 8);
  CHECK(b.enemies.slots[2].card.attack == 0 && b.enemies.count == 1);
  CHECK(!begin_field_encounter(&b, custom, &field, &group, 1, 0, &rng));
  CHECK(b.phase == ENTER_COMMANDS && b.heroes[1].level == 2 && !b.rewards.experience);
  CHECK(!return_to_field(&b, &field, &deck, &rng, 0));
}

static void test_escape_menu(void) {
  CHECK(cycle_battle_option(OPTION_FIGHT, true, false) == OPTION_MENU);
  CHECK(cycle_battle_option(OPTION_MENU, false, false) == OPTION_FIGHT);
  CHECK(cycle_battle_option(OPTION_MENU, true, true) == OPTION_CARDS);
  CHECK(cycle_battle_option(OPTION_CARDS, false, true) == OPTION_MENU);
  Hero heroes[ALLY_SLOTS] = {hero};
  EnemyParty party = {.count=1, .slots={rival}};
  PlayerHand hand = {.count=HAND_SIZE};
  for(unsigned i = 0; i < HAND_SIZE; i++) hand.cards[i] = (BattleCard){2,1,i};
  Encounter b;
  CHECK(begin_encounter(&b, rules, 0, heroes, &party, &hand));
  RandomStreams rng = {123,456};
  CHECK(battle_escape(&b, ESCAPE_BLOCKED, &rng) == ESCAPE_FAILED);
  CHECK(b.escapeLocked && b.phase == ENTER_COMMANDS);
  CHECK(battle_escape(&b, ESCAPE_NORMAL, &rng) == ESCAPE_UNAVAILABLE);
  CHECK(battle_confirm(&b, 0));
  CHECK(battle_escape(&b, ESCAPE_NORMAL, &rng) == ESCAPE_UNAVAILABLE);
  CHECK(rng.first == 123 && rng.second == 456);
  CHECK(begin_encounter(&b, rules, 0, heroes, &party, &hand));
  CHECK(battle_escape(&b, ESCAPE_GUARANTEED, &rng) == ESCAPE_SUCCEEDED);
  CHECK(!battle_confirm(&b, 0) && b.phase == PARTY_ESCAPED);
  CHECK(rng.first == 123 && rng.second == 456);
}

static void test_new_game(void) {
  GrowthPath paths[GROWTH_PATHS] = {
    [0]={.maximum=2, .levels={{.maxHp=70, .kiGain=13, .powerGain=400},
                              {.maxHp=90, .kiGain=4, .powerGain=35, .experience=250}}},
    [2]={.maximum=1, .heroType=1, .levels={{.maxHp=55, .kiGain=10, .powerGain=300}}}
  };
  BattleRules custom = rules;
  custom.growth = paths;
  PlayerDeck deck;
  for(unsigned i = 0; i < CARD_WEIGHTS; i++) deck.ranks[i] = 3;
  FieldParty field = {.saved={[1]={.active=true}}, .enemyTypes={1,1}};
  CHECK(new_game_party(&field, custom, &deck));
  CHECK(field.heroes[0].hp == 70 && field.heroes[0].ki == 13);
  CHECK(field.heroes[1].type == 1 && field.heroes[1].power == 300);
  CHECK(!field.heroes[2].active && !field.saved[1].active && !field.enemyTypes[0]);
  CHECK(field.hand.count == HAND_SIZE && field.hand.cards[4].defense == 3);
  Hero recruit;
  CHECK(create_hero(&recruit, paths, &catalog, 0, 2));
  CHECK(recruit.power == 35 && recruit.maxKi == 4 && recruit.experience == 250);
  CHECK(!create_hero(&recruit, paths, &catalog, 0, 3));
  CHECK(!create_hero(&recruit, paths, &catalog, GROWTH_PATHS, 1));
  CHECK(recruit.hp == 90 && recruit.ki == 4);
  paths[2].heroType = 2;
  field.heroes[0].hp = 42;
  CHECK(!new_game_party(&field, custom, &deck));
  CHECK(field.heroes[0].hp == 42);
}

static void test_story_maps(void) {
  GrowthPath paths[GROWTH_PATHS] = {[0]={.maximum=15}};
  for(unsigned i = 0; i < 15; i++) {
    paths[0].levels[i] = (Level){.experience=100*i, .maxHp=50+i, .powerGain=2, .kiGain=3};
  }
  BattleRules custom = rules;
  custom.growth = paths;
  FieldParty party = {.heroes={hero}, .hand={.count=2}};
  CHECK(enter_story_map(&party, custom, 18, false) == 1);
  CHECK(party.heroes[0].level == 14 && party.heroes[0].experience == 1300);
  CHECK(party.heroes[0].hp == 63 && party.heroes[0].power == 426 && party.heroes[0].ki == 39);
  CHECK(party.saved[0].level == 1 && party.hand.count == 2);
  CHECK(enter_story_map(&party, custom, 18, true) == 1 && party.heroes[0].level == 14);
  CHECK(enter_story_map(&party, custom, 18, false) == 1 && party.heroes[0].level == 15);
  CHECK(enter_story_map(&party, custom, 1, false) == -1);
  CHECK(party.heroes[0].level == 15 && party.saved[0].level == 14);
  CHECK(enter_story_map(&party, custom, 32, false) == -1);
  CHECK(recruit_hero(&party, custom, GROWTH_PATHS, 1) == ALLY_SLOTS);

  party.heroes[4] = (Hero){.path=4, .active=true, .hp=45};
  party.heroes[7] = (Hero){.path=1, .active=true, .hp=0};
  CHECK(enter_story_map(&party, custom, 16, false) == 2);
  CHECK(party.heroes[0].path == 1 && party.heroes[0].active && !party.heroes[0].hp);
  CHECK(!party.heroes[1].active && party.heroes[2].path == 4);
  CHECK(enter_story_map(&party, custom, 22, false) == 2);
  CHECK(party.heroes[0].level == 15 && party.heroes[1].path == 4);
  CHECK(enter_story_map(&party, custom, 9, false) == 1);
  CHECK(party.heroes[0].path == 4 && party.previousCount == 1);
  party.saved[12] = (Hero){.active=true, .path=12, .hp=5};
  CHECK(enter_story_map(&party, custom, 11, false) == 1);
  CHECK(party.heroes[0].path == 4 && party.heroes[1].path == 12);
}

static void test_ki_training(void) {
  FieldParty party = {0};
  party.heroes[0] = (Hero){.active=true,.hp=15,.path=2};
  party.heroes[2] = (Hero){.active=true,.path=4};
  party.heroes[3] = (Hero){.active=true,.hp=9,.path=8};
  party.heroes[7] = (Hero){.active=true,.hp=45,.path=7,.ki=10};
  CHECK(!begin_ki_training(&party, ALLY_SLOTS));
  CHECK(!begin_ki_training(&party, 1));
  CHECK(!begin_ki_training(&party, 2));
  CHECK(!begin_ki_training(&party, 3));
  CHECK(!finish_ki_training(&party));
  CHECK(begin_ki_training(&party, 7));
  CHECK(party.heroes[0].path == 7 && party.heroes[0].ki == 10);
  CHECK(party.saved[4].active && !party.saved[4].hp);
  party.heroes[0].ki = 20;
  party.previousOrder[1] = GROWTH_PATHS;
  CHECK(!finish_ki_training(&party));
  CHECK(party.heroes[0].ki == 20 && party.saved[7].ki == 10);
  party.previousOrder[1] = 8;
  CHECK(finish_ki_training(&party));
  CHECK(party.heroes[0].path == 2 && party.heroes[1].path == 8);
  CHECK(party.heroes[2].path == 7 && party.heroes[2].ki == 20);
  CHECK(!party.heroes[3].active && !party.heroes[7].active);
}

int main(void) {
  test_new_game();
  test_story_maps();
  test_ki_training();
  test_escape_menu();
  test_saved_power();
  test_field_party();
  test_launch_turn();
  test_grandpa_turns();
  test_lost_turn();
  test_shared_defense_limit();
  test_group_attack();
  test_group_reactions();
  test_enemy_group();
  test_auto();
  test_enemy_tactics();
  test_gohan_turns();
  test_vegeta_turns();
  test_repeat_actions();
  test_technique_strength();
  test_counter();
  test_failed_reward();
  test_retarget_and_growth();
  test_enemy_retreat();
  test_enemy_turn();
  test_next_round();
}
