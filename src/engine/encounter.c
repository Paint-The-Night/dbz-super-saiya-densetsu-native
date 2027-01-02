#include "roster.h"
#include "training_motion.h"
#include "growth.h"
#include "recovery.h"
#include "encounter.h"
#include <string.h>

/* Seven points exhaust the command. The low two bits are sampled
 * without a draw. A second action competes for initiative again. */
const uint8_t action_costs[ACTION_RATES][4] = {
  [NO_REPEAT] = {7,7,7,7},
  [SINGLE_ACTION] = {7,7,7,7},
  [REPEAT_ON_ODD] = {7,4,7,4},
  [REPEAT_ALWAYS] = {4,4,4,4},
  [REPEAT_UP_TO_THREE] = {7,4,3,3},
  [REPEAT_ON_HIGH] = {7,7,4,4}
};

unsigned action_cost(const EnemyType *fighter, TurnSide side, unsigned sample,
                     bool blocked, bool vegetaSingle, bool gohanBurst) {
  if(blocked || fighter->actionRate == NO_REPEAT) return 7;
  if(side == ALLY_TURN) {
    if(fighter->identity == F_VEGETA) return vegetaSingle ? 7 : 4;
    if(fighter->identity == F_GOHAN && gohanBurst) return 3;
  }
  return action_costs[fighter->actionRate][sample & 3];
}

static bool valid_type(const BattleRules *rules, unsigned type) {
  if(type >= rules->catalog->typeCount) return false;
  unsigned count = rules->moves[type].count;
  return count && count <= MAX_MOVES;
}

/* The card queues one guest attack. Goku's subsequent command costs
 * neither a card nor Ki. Keep his slot across the following rounds. */
bool call_gohan(Encounter *b) {
  if(b->group != 5 || b->phase != ENTER_COMMANDS || b->menu.step != CHOOSE_HERO ||
     b->raditz.gohanPending || b->raditz.phase != RADITZ_FREE) return false;
  for(unsigned i = 0; i < ALLY_SLOTS; i++)
    if(b->round.allies[i].state != UNCOMMITTED) return false;
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    if(!hero_available(&b->heroes[i]) || b->heroes[i].path != PATH_GOKU) continue;
    b->raditz = (RaditzFight){.gohanPending=true,.goku=i};
    b->menu.cursor = i;
    return true;
  }
  return false;
}

static void commit_grab(Encounter *b) {
  unsigned slot = b->raditz.goku;
  b->round.allies[slot] = (Initiative){.rating=b->heroes[slot].rating,.state=READY_TO_ACT};
  b->raditz.phase = GOKU_COMMITTED;
  start_commands(&b->menu, &b->round, &b->hand);
  if(b->menu.step == COMMANDS_DONE) b->phase = TAKING_TURNS;
}

unsigned raditz_grade(RaditzPhase phase, unsigned grade) {
  if(phase == RADITZ_HELD) return grade < 2 ? 1 : 3;
  return phase == HOLD_BROKEN ? grade : grade & 1;
}

unsigned struggle_damage(uint16_t sample) { return 4 + (sample & 7); }
unsigned shared_damage(unsigned amount) { return amount < 2 ? 1 : amount / 2; }

/* Rev 1 chooses enemy moves at $05:80BD after the player commits.
 * The portable menu prepares them early. Always replan from the same
 * position if a support card changes the enemy hand before commitment. */
static void plan_enemy_turn(Encounter *b, unsigned slot) {
  const Enemy *enemy = &b->enemies.slots[slot];
  b->plans[slot] = plan_enemy_command(&b->rules.moves[enemy->type],enemy,b->enemyCycleStart[slot]);
  b->round.enemies[slot] = (Initiative){enemy->card, enemy->rating, READY_TO_ACT};
}

static CommandHero hero_commands(const Encounter *b, const Hero *hero) {
  return (CommandHero){
    .available=true, .rating=hero->rating, .school=b->rules.catalog->types[hero->type].school,
    .moves=&b->rules.moves[hero->type], .ki=hero->ki, .path=hero->path
  };
}

static bool party_destinations(const Hero heroes[ALLY_SLOTS], const uint8_t order[ALLY_SLOTS],
                               unsigned destinations[ALLY_SLOTS]) {
  unsigned count = 0;
  for(unsigned i = 0; i < ALLY_SLOTS; i++) destinations[i] = ALLY_SLOTS;
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    if(!heroes[i].active) continue;
    unsigned from = order[count++];
    if(from >= ALLY_SLOTS || !heroes[from].active || destinations[from] != ALLY_SLOTS) return false;
    destinations[from] = i;
  }
  return true;
}

bool reorder_field_party(FieldParty *party, const uint8_t order[ALLY_SLOTS]) {
  unsigned destinations[ALLY_SLOTS];
  if(!party_destinations(party->heroes,order,destinations)) return false;
  Hero before[ALLY_SLOTS];
  memcpy(before,party->heroes,sizeof before);
  for(unsigned i = 0; i < ALLY_SLOTS; i++)
    if(destinations[i] != ALLY_SLOTS) party->heroes[destinations[i]] = before[i];
  return true;
}

/* $01:93E8 builds a separate list and $01:9430 commits it. In the
 * portable battle, per-fighter state lives in several parallel arrays. */
bool reorder_party(Encounter *b, FieldParty *party, const uint8_t order[ALLY_SLOTS]) {
  if(b->phase != ENTER_COMMANDS || b->menu.step != CHOOSE_HERO) return false;
  unsigned destinations[ALLY_SLOTS];
  if(!party_destinations(b->heroes,order,destinations)) return false;
  Encounter old = *b;
  FieldParty field = *party;
  for(unsigned from = 0; from < ALLY_SLOTS; from++) {
    if(destinations[from] == ALLY_SLOTS) continue;
    unsigned to = destinations[from];
    b->heroes[to] = old.heroes[from];
    party->heroes[to] = field.heroes[from];
    b->round.allies[to] = old.round.allies[from];
    b->menu.heroes[to] = old.menu.heroes[from];
    b->menu.targets[to] = old.menu.targets[from];
    b->menu.moveIndices[to] = old.menu.moveIndices[from];
    b->heroCycles[to] = old.heroCycles[from];
    b->heroStatus[to] = old.heroStatus[from];
    b->powerCards[to] = old.powerCards[from];
    b->marked[to] = old.marked[from];
    b->powerRaised[to] = old.powerRaised[from];
    b->defenseLowered[to] = old.defenseLowered[from];
    if(old.menu.charge.active && old.menu.charge.hero == from) b->menu.charge.hero = to;
    if(old.raditz.goku == from) b->raditz.goku = to;
    if(old.bodyChange.active && old.bodyChange.ally == from) b->bodyChange.ally = to;
  }
  start_commands(&b->menu,&b->round,&b->hand);
  return true;
}

static void open_commands(Encounter *b) {
  if(b->phase == NEED_CARDS && b->roundCounter < 128) b->roundCounter++;
  b->orders = (RoundOrders){0};
  b->sequence = (AttackSequence){0};
  b->autoHeroes = false;
  b->grandpaUsed = false; /* $00:8FB6 unlocks the card for a new round. */
  b->dendeUsed = false; /* $00:91EB, called by $05:9768 after each round. */
  b->escapeLocked = false;
  b->round = (BattleRound){0};
  HeldCharge held = b->menu.charge;
  held.active = held.active && b->tactics.charging && held.hero < ALLY_SLOTS &&
                hero_available(&b->heroes[held.hero]);
  b->menu = (CommandMenu){.charge=held, .pathZeroSurcharge=b->tactics.surcharge};
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    const Hero *hero = &b->heroes[i];
    if(!hero_available(hero)) continue;
    if(b->raditz.phase == RADITZ_HELD && i == b->raditz.goku) continue;
    b->menu.heroes[i] = hero_commands(b,hero);
  }
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
    const Enemy *enemy = &b->enemies.slots[i];
    if(!enemy->present) continue;
    b->enemyCycleStart[i] = b->plans[i].nextPosition;
    plan_enemy_turn(b,i);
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
    if(hero_available(&heroes[i])) living++;
  }
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
    const Enemy *enemy = &enemies->slots[i];
    if(!enemy->present) continue;
    if(!enemy->hp || enemy->type == EMPTY_ENEMY || !valid_type(&rules, enemy->type)) return false;
    opponents++;
  }
  if(!living || !opponents || opponents != enemies->count) return false;
  /* Standalone fights have no map. Field battles supply the local
   * rule at entry, including the outdoor origin of indoor fights. */
  b.lossRule = group == 5 ? LOSS_GOKU_OR_PICCOLO : LOSS_PARTY_WIPE;
  b.startingAllies = living;
  begin_rewards(&b.rewards, enemies);
  open_commands(&b);
  *battle = b;
  return true;
}

static void team_power(const Encounter *b, uint32_t *partyPower, uint32_t *enemyPower) {
  Combatants heroes = {0}, enemies = {0};
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    const Hero *hero = &b->heroes[i];
    if(hero_available(hero)) heroes.power[heroes.count++] = hero->power;
  }
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
    const Enemy *enemy = &b->enemies.slots[i];
    if(enemy->present) enemies.power[enemies.count++] = enemy->power;
  }
  *partyPower = average_power(&heroes);
  *enemyPower = average_power(&enemies);
}

unsigned training_group(const TrainingOpponents *opponents, uint8_t building,
                        RandomStreams sample) {
  unsigned row = 0;
  while(row < TRAINING_HOUSES && opponents->buildings[row] != building) row++;
  return opponents->groups[row][sample.first % TRAINING_CHOICES];
}

bool begin_group_encounter(Encounter *b, BattleRules rules, const FieldParty *party,
                           const EnemyFormation *groups, size_t count, unsigned group,
                           RandomStreams *rng) {
  if(b->phase != NO_BATTLE || !party || !groups || group >= count || !rng ||
     !rules.catalog || !rules.catalog->types) return false;
  EnemyParty enemies = {0};
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) enemies.slots[i].type = party->enemyTypes[i];
  RandomStreams rolls = *rng;
  if(!prepare_enemy_party(&enemies, &groups[group], rules.catalog, &rolls) ||
     !begin_encounter(b, rules, group, party->heroes, &enemies, &party->hand)) return false;
  *rng = rolls;
  return true;
}

/* Event 4 uses the normal formation's card and position, then substitutes
 * the training partner before initiative and technique selection. */
bool begin_sparring(Encounter *battle, BattleRules rules, const FieldParty *party,
                    const EnemyFormation *formation, const StoryBattleState *state,
                    const StoryCursor *story, RandomStreams *rng) {
  if(!battle || battle->phase != NO_BATTLE || !party || !formation || !state ||
     !story || !story->awaitingBattle || story->event != 4 || story->group != 29 ||
     !rng || !rules.catalog || !rules.catalog->types) return false;
  EnemyParty enemies = {0};
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) enemies.slots[i].type = party->enemyTypes[i];
  RandomStreams rolls = *rng;
  if(!prepare_enemy_party(&enemies, formation, rules.catalog, &rolls) ||
     enemies.count != 1 || !load_story_opponent(&enemies.slots[0], state) ||
     !begin_encounter(battle, rules, story->group, party->heroes, &enemies, &party->hand))
    return false;
  battle->storyEscape = story->escape;
  *rng = rolls;
  return true;
}

bool king_kai_training(unsigned group) {
  return group == 26 || group == 27 || group == 82;
}

/* The battle entry handlers at $03:D8C7 and $03:DA99 count a duel
 * once, even when the trainee escapes. Gravity uses a per-round clock. */
bool king_kai_duel(unsigned event, unsigned group) {
  return (event == 67 && group == 27) || (event == 76 && group == 82);
}

bool finish_temporary_battle(Encounter *battle, FieldParty *party, const PlayerDeck *deck,
                             RandomStreams *rng, uint8_t phase) {
  if(!battle || !party || !rng || !deck) return false;
  bool kai = king_kai_training(battle->group);
  bool ship = !kai && gravity_group(battle->group);
  if(!kai && !ship && battle->group != 20 && battle->group != 29) return false;
  if(battle->phase != VICTORY && battle->phase != PARTY_ESCAPED &&
     (battle->phase != DEFEAT || ship)) return false;
  for(unsigned i = 0; i < ALLY_SLOTS; i++) party->heroes[i] = battle->heroes[i];
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) party->enemyTypes[i] = battle->enemies.slots[i].type;
  if(kai && !party->heroes[0].hp) party->heroes[0].hp = 6;
  party->hand = battle->hand;
  refill_hand(&party->hand, deck, rng, phase);
  battle->phase = NO_BATTLE;
  return true;
}

static void start_opening(Encounter *b, bool allowOpening, bool allowPower, RandomStreams *rng) {
  uint32_t partyPower, enemyPower;
  team_power(b, &partyPower, &enemyPower);
  b->opening = roll_opening(partyPower, enemyPower, allowOpening, allowPower, rng);
  if(b->opening == POWER_OPENING) b->phase = ENEMY_FLED;
}

bool begin_field_encounter(Encounter *b, BattleRules rules, const FieldParty *party,
                           const EnemyFormation *groups, size_t count, unsigned group,
                           RandomStreams *rng) {
  if(!begin_group_encounter(b, rules, party, groups, count, group, rng)) return false;
  start_opening(b, true, true, rng);
  return true;
}

bool begin_story_encounter(Encounter *b, BattleRules rules, const FieldParty *party,
                           const EnemyFormation *groups, size_t count,
                           const StoryCursor *story, bool allowOpening, RandomStreams *rng) {
  if(!story || !story->awaitingBattle ||
     !begin_group_encounter(b, rules, party, groups, count, story->group, rng)) return false;
  b->storyEscape = story->escape;
  start_opening(b, allowOpening, !story->suppressOpening, rng);
  return true;
}

EscapeResult battle_escape(Encounter *b, EscapeRule rule, RandomStreams *rng) {
  if(!rng || b->phase != ENTER_COMMANDS || b->escapeLocked ||
     b->menu.step != CHOOSE_HERO || b->hand.count != HAND_SIZE) return ESCAPE_UNAVAILABLE;
  for(unsigned i = 0; i < ALLY_SLOTS; i++)
    if(b->round.allies[i].state != UNCOMMITTED) return ESCAPE_UNAVAILABLE;
  uint32_t partyPower, enemyPower;
  team_power(b, &partyPower, &enemyPower);
  if(b->storyEscape != ESCAPE_NORMAL) rule = b->storyEscape;
  if(roll_escape(partyPower, enemyPower, b->opening, rule, rng)) {
    b->phase = PARTY_ESCAPED;
    return ESCAPE_SUCCEEDED;
  }
  b->escapeLocked = weaken_hand(&b->hand);
  return ESCAPE_FAILED;
}

/* Launch grants group targeting for this round. Opening the next
 * command menu rebuilds the per-fighter flags, as at $00:9222. */
bool can_play_launch(const Encounter *b, unsigned slot) {
  return b->phase == ENTER_COMMANDS && slot < ALLY_SLOTS &&
         b->menu.heroes[slot].available && !b->menu.heroes[slot].forceAuto &&
         b->round.allies[slot].state == UNCOMMITTED;
}

bool play_launch(Encounter *b, unsigned slot) {
  if(!can_play_launch(b,slot)) return false;
  b->menu.heroes[slot].forceAuto = true;
  return true;
}

/* $01:EA9E uses the first empty slot. A fallen or withdrawn hero
 * still occupies theirs. Keep the guest separate from story Vegeta. */
static unsigned vegeta_slot(const Encounter *b) {
  if(b->phase != ENTER_COMMANDS || b->menu.step != CHOOSE_HERO ||
     !b->rules.catalog || !b->rules.catalog->types || !b->rules.moves ||
     !valid_type(&b->rules,F_VEGETA74))
    return ALLY_SLOTS;
  unsigned vacant = ALLY_SLOTS;
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    if(b->round.allies[i].state != UNCOMMITTED ||
       (b->heroes[i].active && b->heroes[i].type == F_VEGETA74)) return ALLY_SLOTS;
    if(!b->heroes[i].active && vacant == ALLY_SLOTS) vacant = i;
  }
  /* The ROM falls back to slot nine. Only Cargo can be restored. */
  const Hero *last = &b->heroes[ALLY_SLOTS-1];
  if(vacant == ALLY_SLOTS && b->cargoCanReturn &&
     last->path == PATH_GUEST && last->type == F_CARGO) return ALLY_SLOTS-1;
  return vacant;
}

bool can_call_vegeta(const Encounter *b) {
  return vegeta_slot(b) < ALLY_SLOTS;
}

bool call_vegeta(Encounter *b) {
  unsigned slot = vegeta_slot(b);
  if(slot == ALLY_SLOTS) return false;
  b->cargoDisplaced = b->heroes[slot].active;
  const EnemyType *guest = &b->rules.catalog->types[F_VEGETA74];
  b->heroes[slot] = (Hero){
    .active=true, .type=F_VEGETA74, .path=PATH_VEGETA, .level=guest->level,
    .hp=guest->hp, .maxHp=guest->hp, .ki=guest->ki, .maxKi=guest->ki,
    .power=guest->power, .rating=guest->rating
  };
  b->menu.heroes[slot] = hero_commands(b,&b->heroes[slot]);
  b->startingAllies++;
  /* $01:EABB increments the same counter that hides Scouter A cards. */
  b->roundCounter++;
  return true;
}

/* $01:C535 resets the per-slot attributes. $01:A456 then disables all
 * copies of a restricted card. The Tail check at $03:F021 tests the
 * growth path, independent of the costume and transformation script. */
bool refresh_battle_cards(SupportInventory *inventory, const Encounter *battle) {
  if(!refresh_card_permissions(inventory,true,battle->group)) return false;
  bool gohanAvailable = false, vegetaCalled = false;
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    const Hero *hero = &battle->heroes[i];
    if(hero_available(hero) && hero->path == PATH_GOHAN) gohanAvailable = true;
    if(hero->active && hero->type == F_VEGETA74) vegetaCalled = true;
  }
  for(unsigned i = 0; i < inventory->count; i++) {
    SupportCard *card = &inventory->cards[i];
    if((card->type == CARD_GRANDPA && battle->grandpaUsed) ||
       (card->type == CARD_YAJIROBE && battle->yajirobe.pending) ||
       (card->type == CARD_VEGETA && vegetaCalled) ||
       (card->type == CARD_TAIL && !gohanAvailable))
      card->attributes |= CARD_LOCKED;
  }
  return true;
}

/* $01:A456 checks the growth path. The battle script then looks
 * for Gohan's fighter identity, which includes his later costume. */
static unsigned tail_slot(const Encounter *b) {
  if(b->phase != ENTER_COMMANDS || b->tail.pending || b->tail.transformed) return ALLY_SLOTS;
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    const Hero *h = &b->heroes[i];
    if(hero_available(h) && h->path == PATH_GOHAN &&
       (h->type == F_GOHAN || h->type == F_GOHAN66)) return i;
  }
  return ALLY_SLOTS;
}

bool can_use_tail(const Encounter *b) {
  return tail_slot(b) < ALLY_SLOTS;
}

bool use_tail(Encounter *b) {
  unsigned slot = tail_slot(b);
  if(slot == ALLY_SLOTS) return false;
  b->tail.slot = slot;
  b->tail.pending = true;
  return true;
}

/* $05:D3E4 maps the costume and $05:A612 keeps the low 24 bits. */
static TurnResult transform_gohan(Encounter *b) {
  unsigned slot = b->tail.slot;
  Hero *hero = &b->heroes[slot];
  b->tail.pending = false;
  b->tail.transformed = true;
  b->tail.originalType = hero->type;
  b->tail.originalPower = hero->power;
  hero->type = hero->type == F_GOHAN ? F_GOHAN16 : F_GOHAN77;
  hero->power = (hero->power * 10u) & 0xffffff;
  return (TurnResult){.actor={ALLY_TURN,slot},.greatApe=true,.move={.id=0x3b},
                      .basicAction=special_action(b->tail.originalType,true,NULL),
                      .attackerType=hero->type};
}

static void restore_gohan(const Encounter *b, unsigned slot, Hero *hero) {
  if(b->tail.transformed && slot == b->tail.slot) {
    hero->type = b->tail.originalType;
    hero->power = b->tail.originalPower;
  }
}

bool call_yajirobe(Encounter *b, unsigned column) {
  unsigned slot = enemy_at_column(column);
  if(b->phase != ENTER_COMMANDS || b->yajirobe.pending || slot >= ENEMY_SLOTS ||
     !b->enemies.slots[slot].present || !b->rules.catalog ||
     b->rules.catalog->typeCount <= F_YAJIROBE) return false;
  b->yajirobe.pending = true;
  b->yajirobe.target = slot;
  return true;
}

/* $01:EDC6 changes all three card fields, including the suit. */
bool play_piccolo_card(Encounter *b, unsigned column) {
  unsigned slot = enemy_at_column(column);
  if(b->phase != ENTER_COMMANDS || slot >= ENEMY_SLOTS || !b->enemies.slots[slot].present ||
     !b->rules.moves) return false;
  b->enemies.slots[slot].card = (BattleCard){1,1,1};
  plan_enemy_turn(b,slot);
  return true;
}

/* $01:DFE3 increments the existing seven-bit timer without changing
 * the technique that set it. A wrapped timer stays active until cleanup. */
bool play_grandpa_card(Encounter *b, unsigned column) {
  unsigned slot = enemy_at_column(column);
  if(b->phase != ENTER_COMMANDS || b->grandpaUsed ||
     slot >= ENEMY_SLOTS || !b->enemies.slots[slot].present)
    return false;
  TurnStatus *status = &b->enemyStatus[slot];
  status->turnsLeft = (status->turnsLeft+1)&127;
  status->active = true;
  b->grandpaUsed = true;
  return true;
}

bool can_raise_power(const Encounter *b, unsigned card, unsigned slot) {
  return (card == CARD_KING_KAI || card == CARD_GRAND_ELDER) &&
         slot < ALLY_SLOTS && hero_available(&b->heroes[slot]) && !b->powerCards[slot].card;
}

/* $01:DF13. Both cards use the same one-per-fighter allowance. */
uint32_t power_card_goal(unsigned card, uint32_t power) {
  if(card != CARD_KING_KAI && card != CARD_GRAND_ELDER) return power;
  uint32_t goal = (power + power/(card == CARD_KING_KAI ? 4 : 2)) & 0xffffff;
  /* The cartridge checks only the high byte, even just below 9,999,999. */
  return goal >= 0x980000 ? 9999999 : goal;
}

bool begin_power_card(Encounter *b, unsigned card, unsigned slot) {
  if(!can_raise_power(b,card,slot)) return false;
  uint32_t power = b->heroes[slot].power;
  b->powerCards[slot].card = card;
  b->powerCards[slot].original = b->heroes[slot].type == F_GOKU58 ? b->basePower : power;
  b->powerCards[slot].goal = power_card_goal(card,power);
  return true;
}

static unsigned power_increment(uint32_t goal) {
  /* $01:E735 picks a constant step from the final BP. */
  static const uint32_t thresholds[POWER_STEPS-1] = {
    0x400,0x1400,0x2700,0xc300,0x20000,0x80000,0xf0000,0x4c0000
  };
  unsigned row = 0;
  while(row < POWER_STEPS-1 && goal >= thresholds[row]) row++;
  return power_steps[row];
}

/* $01:AB75 sets the use counter to zero. The field acknowledgement
 * at $01:E67C and battle entry at $02:D314 both increment it.
 * The fourth (A) or seventh (B) increment clears it before scanning. */
Scouter equip_scouter(unsigned card) {
  if(card == CARD_SCOUTER_A) return (Scouter){card,2};
  if(card == CARD_SCOUTER_B) return (Scouter){card,5};
  return (Scouter){0};
}

bool begin_scan(ScouterScan *scan, Scouter *device, const EnemyParty *enemies) {
  *scan = (ScouterScan){0};
  if(!device->remaining) return false;
  scan->card = device->card;
  if(--device->remaining == 0) *device = (Scouter){0};
  /* Even formations start in slot one. Subsequent slots can be empty. */
  scan->slot = !(enemies->count & 1);
  while(scan->slot < ENEMY_SLOTS && !enemies->slots[scan->slot].present) scan->slot++;
  if(scan->slot == ENEMY_SLOTS) {
    *scan = (ScouterScan){0};
    return false;
  }
  scan->nextSlot = scan->slot;
  scan->pause = 48;
  return true;
}

/* $01:E694 advances past the goal before clamping, so an exact
 * multiple of the step holds for one more tick. $01:F410 tests the
 * clamped value and freezes a broken meter one below its limit. */
void tick_scan(ScouterScan *scan, Scouter *device, const EnemyParty *enemies) {
  if(!scan->card || scan->complete) return;
  if(scan->pause) {
    if(--scan->pause == 0) {
      scan->slot = scan->nextSlot;
      scan->power = 0;
    }
    return;
  }
  uint32_t goal = enemies->slots[scan->slot].power;
  uint32_t limit = scan->card == CARD_SCOUTER_A ? 22000 : 300000;
  uint32_t next = scan->power + power_increment(goal);
  scan->power = next > goal ? goal : next;
  if(scan->power > limit) {
    scan->power = limit-1;
    scan->broken = scan->complete = true;
    *device = (Scouter){0};
  } else if(next > goal) {
    unsigned slot = scan->slot+1;
    while(slot < ENEMY_SLOTS && !enemies->slots[slot].present) slot++;
    if(slot == ENEMY_SLOTS) scan->complete = true;
    else {
      scan->nextSlot = slot;
      scan->pause = 48;
    }
  }
}

static bool tick_power(Hero *hero, uint32_t goal) {
  uint32_t next = hero->power + power_increment(goal);
  hero->power = next < goal ? next : goal;
  return hero->power == goal;
}

bool tick_power_card(Encounter *b, unsigned slot) {
  if(slot >= ALLY_SLOTS || !b->powerCards[slot].card) return false;
  return tick_power(&b->heroes[slot],b->powerCards[slot].goal);
}

bool can_wish_level(const Encounter *b, unsigned slot) {
  if(slot >= ALLY_SLOTS || !b->rules.growth) return false;
  const Hero *hero = &b->heroes[slot];
  return hero_available(hero) && hero->path < GROWTH_PATHS &&
         hero->level < b->rules.growth[hero->path].maximum &&
         !b->powerCards[slot].card && (hero->path || !b->tactics.surcharge);
}

bool begin_wish(WishEffect *effect, Encounter *b, Wish kind, unsigned slot) {
  if(b->phase != ENTER_COMMANDS || (unsigned)kind >= WISH_COUNT) return false;
  WishEffect next = {.kind=kind};
  if(kind == WISH_HAND && b->hand.count != HAND_SIZE) return false;
  if(kind == WISH_LEVEL) {
    if(!can_wish_level(b,slot)) return false;
    Hero *hero = &b->heroes[slot];
    const Level *level = hero_level(b->rules.growth,hero->path,hero->level+1);
    if(!level) return false;
    next.slot = slot;
    next.hp = level->maxHp;
    next.ki = hero->maxKi+level->kiGain;
    next.power = (hero->power+level->powerGain)&0xffffff;
    hero->power = next.power; /* $01:E484 applies the gain before the counters start. */
    hero->level++;
    hero->experience = level->experience;
    hero->rating = b->menu.heroes[slot].rating = level->rating;
  }
  *effect = next;
  return true;
}

bool tick_wish(WishEffect *effect, Encounter *b) {
  switch(effect->kind) {
    case WISH_HAND:
      if(effect->slot >= HAND_SIZE) return true;
      if(++effect->ticks == 96) b->hand.cards[effect->slot] = (BattleCard){8,8,5};
      if(effect->ticks < 97) return false;
      effect->ticks = 0;
      return ++effect->slot == HAND_SIZE;
    case WISH_LEVEL: {
      if(effect->slot >= ALLY_SLOTS) return false;
      Hero *hero = &b->heroes[effect->slot];
      /* $01:E4D4 raises the limits without refilling current HP or Ki. */
      hero->maxHp = hero->maxHp+11 < effect->hp ? hero->maxHp+11 : effect->hp;
      hero->maxKi = hero->maxKi+4 < effect->ki ? hero->maxKi+4 : effect->ki;
      if(!tick_power(hero,effect->power) || hero->maxHp != effect->hp || hero->maxKi != effect->ki)
        return false;
      if(!hero->path) b->basePower = hero->power;
      return true;
    }
    case WISH_ENEMIES: {
      if(effect->slot >= ENEMY_SLOTS) return true;
      Enemy *enemy = &b->enemies.slots[effect->slot];
      if(effect->ticks < 32) {
        if(++effect->ticks == 32) effect->hp = enemy->hp > 1 ? enemy->hp/2 : 1;
        return false;
      }
      if(enemy->present) {
        /* Clamp before subtracting. Rev 1 can wrap below 8 HP and never finish. */
        unsigned reduced = enemy->hp >= 8 ? enemy->hp-8 : 0;
        if(reduced >= effect->hp) {
          enemy->hp = reduced;
          return false;
        }
        enemy->hp = effect->hp;
      }
      effect->ticks = 0;
      return ++effect->slot == ENEMY_SLOTS;
    }
    default: return false;
  }
}

bool return_to_field(Encounter *b, FieldParty *party, const PlayerDeck *deck,
                     RandomStreams *rng, uint8_t phase) {
  if(b->phase != VICTORY && b->phase != ENEMY_FLED && b->phase != PARTY_ESCAPED) return false;
  if(!party || !deck || !rng || !b->rules.growth || b->hand.count > HAND_SIZE) return false;
  FieldParty next = *party;
  next.hand = b->hand;
  for(unsigned i = 0; i < ALLY_SLOTS; i++) next.heroes[i] = (Hero){0};
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) next.enemyTypes[i] = b->enemies.slots[i].type;
  bool guestLeft = false;
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    Hero hero = b->heroes[i];
    restore_gohan(b,i,&hero);
    if(b->powerCards[i].card) hero.power = b->powerCards[i].original;
    /* Guest removal clears a slot before the game compacts casualties. */
    if(hero.type == F_VEGETA74 && !guestLeft) {
      guestLeft = true;
      if(b->cargoDisplaced) next.heroes[i] = cargo_guest();
      continue;
    }
    if(!hero.active) continue;
    if(hero.path >= GROWTH_PATHS) return false;
    if(hero.type == F_GOKU58) hero.type = F_GOKU57;
    if(hero_available(&hero) && !refresh_hero_rating(&hero, b->rules.growth)) return false;
    next.heroes[i] = hero;
  }
  remove_fallen_heroes(&next);
  refill_hand(&next.hand, deck, rng, phase);
  *party = next;
  b->phase = NO_BATTLE;
  return true;
}

bool deal_next_round(Encounter *b, const PlayerDeck *deck, RandomStreams *rng,
                     unsigned waits, uint8_t phase) {
  if(b->phase != NEED_CARDS || !deck || !rng || b->hand.count > HAND_SIZE) return false;
  EnemyParty party = b->enemies;
  RandomStreams rolls = *rng;
  if(!deal_enemy_cards(&party, b->rules.catalog, &rolls)) return false;
  /* King Kai deals a new opposing card every round. Goku must
   * finish the whole hand before the next five cards are drawn. */
  if(b->group != 26 || !b->hand.count) advance_waits(&rolls,waits);
  b->enemies = party;
  *rng = rolls;
  return finish_round_deal(b,deck,rng,phase);
}

bool finish_round_deal(Encounter *b, const PlayerDeck *deck, RandomStreams *rng, uint8_t phase) {
  if(b->phase != NEED_CARDS || !deck || !rng || b->hand.count > HAND_SIZE) return false;
  if(b->group != 26 || !b->hand.count) refill_hand(&b->hand,deck,rng,phase);
  open_commands(b);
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
  if(b.raditz.gohanPending) commit_grab(&b);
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
    if(!hero_available(hero) || hero->path != PATH_VEGETA) continue;
    if(hero->type == F_VEGETA74 && b.round.allies[i].state == UNCOMMITTED) {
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

/* Gravity takes a single card. Even a technique card uses the basic
 * strike, without the hero, technique or target prompts. */
bool gravity_group(unsigned group) {
  return group == 26 || (group >= 91 && group <= 100);
}

/* Guest and scripted attacks precede the large-form tests. The same
 * identity flag that disables school bonuses selects these animations. */
unsigned special_action(unsigned hero, bool tailOpening, const Accuracy *attack) {
  if(hero == F_YAJIROBE) return 0x6b;
  if(tailOpening) return 0x5a;
  unsigned large = !attack->attacker.schoolBonusAllowed + 2*!attack->target.schoolBonusAllowed;
  return large ? 0x6c + large : 0;
}

/* $05:8E42 sets experience to the threshold two levels ahead, then
 * applies both level gains through the ordinary growth routine. */
bool advance_ship_training(Hero *hero, const GrowthPath paths[GROWTH_PATHS]) {
  if(!hero || !hero->active || hero->path != PATH_GOKU || !paths) return false;
  unsigned target = hero->level + 2;
  if(target > paths[PATH_GOKU].maximum) target = paths[PATH_GOKU].maximum;
  const Level *level = hero_level(paths, PATH_GOKU, target);
  if(!level) return false;
  hero->experience = level->experience;
  return award_experience(hero, paths, 0) != INVALID_GROWTH;
}

bool choose_gravity_card(Encounter *b, unsigned index) {
  if(!b || !gravity_group(b->group) || b->phase != ENTER_COMMANDS ||
     !hero_available(b->heroes) || !b->enemies.slots[0].present) return false;
  BattleCard card;
  if(!play_card(&b->hand, index, &card)) return false;
  b->round.allies[0] = (Initiative){card, b->heroes[0].rating, READY_TO_ACT};
  b->menu.step = COMMANDS_DONE;
  b->phase = TAKING_TURNS;
  return true;
}

bool dende_command(const Encounter *b) {
  CommandStep step = b->menu.step;
  return b->phase == ENTER_COMMANDS &&
         (step == DENDE_MESSAGE || step == CHOOSE_PATIENT || step == DENDE_HEALING);
}

bool can_heal_with_dende(const Encounter *b) {
  unsigned slot = b->menu.hero;
  if(!dende_command(b) || b->dendeUsed || slot >= ALLY_SLOTS) return false;
  const Hero *hero = &b->heroes[slot];
  return hero_available(hero) && hero->path == PATH_DENDE && hero->level >= 3;
}

static void return_to_dende(CommandMenu *menu) {
  menu->cursor = menu->hero;
  menu->step = CHOOSE_HERO;
}

bool cancel_dende(Encounter *b) {
  if(!dende_command(b) || b->menu.step == DENDE_HEALING) return false;
  if(b->menu.step == CHOOSE_PATIENT) b->menu.step = DENDE_MESSAGE;
  else return_to_dende(&b->menu);
  return true;
}

/* $01:A0D1 opens the party list without checking for a recovery card.
 * Even a full-health target can use up Dende's heal for this round. */
static bool confirm_dende(Encounter *b, unsigned cursor) {
  CommandMenu *menu = &b->menu;
  if(menu->step == DENDE_MESSAGE) {
    if(!can_heal_with_dende(b)) return cancel_dende(b);
    unsigned first = 0;
    while(first < ALLY_SLOTS && !b->heroes[first].active) first++;
    menu->cursor = first;
    menu->step = CHOOSE_PATIENT;
    return true;
  }
  if(menu->step != CHOOSE_PATIENT || cursor >= ALLY_SLOTS ||
     !b->heroes[cursor].active || !b->rules.growth || !can_heal_with_dende(b)) return false;
  Hero *target = &b->heroes[cursor];
  bool boosted = b->powerCards[cursor].card || (target->path == PATH_GOKU && b->tactics.surcharge);
  prepare_dende_recovery(target,b->rules.growth,boosted);
  if(target->path == PATH_GOKU && !boosted) b->basePower = target->power;
  menu->cursor = cursor;
  menu->step = DENDE_HEALING;
  return true;
}

bool tick_dende(Encounter *b) {
  if(b->phase != ENTER_COMMANDS || b->menu.step != DENDE_HEALING ||
     b->menu.cursor >= ALLY_SLOTS) return false;
  Hero *target = &b->heroes[b->menu.cursor];
  bool done = tick_recovery(target,(RecoveryGoal){target->maxHp,target->maxKi});
  CommandHero *commands = &b->menu.heroes[b->menu.cursor];
  commands->ki = target->ki;
  commands->rating = target->rating;
  if(done) {
    b->dendeUsed = true;
    return_to_dende(&b->menu);
  }
  return done;
}

bool battle_confirm(Encounter *b, unsigned cursor) {
  if(b->phase != ENTER_COMMANDS) return false;
  if(b->raditz.gohanPending && b->raditz.phase == RADITZ_FREE) {
    if(cursor != b->raditz.goku) return false;
    commit_grab(b);
    return true;
  }
  if(dende_command(b)) return confirm_dende(b,cursor);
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
  if(!enemyActs && b->raditz.phase == GOKU_COMMITTED && slot == b->raditz.goku) {
    out->move.id = 0x3c;
    return true;
  }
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

/* Check at the start of the round, before any fighter can change HP.
 * Gohan must have a card. An injured ally need not have one. */
static GohanReaction plan_gohan_reaction(const Encounter *b) {
  if(b->gohan != GOHAN_NONE) return GOHAN_NONE;
  const Hero *gohan = NULL;
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    const Hero *hero = &b->heroes[i];
    if(!hero_available(hero) || b->rules.catalog->types[hero->type].identity != F_GOHAN) continue;
    if(b->round.allies[i].state == UNCOMMITTED) return GOHAN_NONE;
    gohan = hero;
    break;
  }
  if(!gohan) return GOHAN_NONE;
  GohanReaction reaction = gohan->level < 11 ? GOHAN_FEAR : GOHAN_POWER;
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
    const Enemy *enemy = &b->enemies.slots[i];
    if(enemy->present && enemy->power >= 10*gohan->power) return reaction;
  }
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    const Hero *hero = &b->heroes[i];
    if(hero_available(hero) && hero->hp < 20 && 10*hero->hp < hero->maxHp) return reaction;
  }
  return GOHAN_NONE;
}

/* $05:ACDE runs after move planning, before initiative breaks ties.
 * Refusing can recur. First strike has one opportunity per encounter. */
VegetaReaction check_vegeta(Encounter *b, unsigned frame, uint16_t sample) {
  VegetaReaction none = {0};
  if(b->orders.vegetaChecked) return none;
  b->orders.vegetaChecked = true;
  unsigned slot = 0;
  for(; slot < ALLY_SLOTS; slot++) {
    const Hero *hero = &b->heroes[slot];
    if(hero_available(hero) && b->rules.catalog->types[hero->type].identity == F_VEGETA) break;
  }
  if(slot == ALLY_SLOTS || b->heroes[slot].type != F_VEGETA80) return none;
  Initiative *turn = &b->round.allies[slot];
  if(turn->state == UNCOMMITTED) return none;
  unsigned phase = frame & 7;
  b->orders.vegetaSingle = phase % 3 == 1;
  if(phase % 3 != 0) {
    if(b->vegetaUsed) return none;
    b->vegetaUsed = true;
    /* Phase four consumes the opportunity without granting priority. */
    if(phase == 4) return none;
    return (VegetaReaction){VEGETA_FIRST,slot,0};
  }
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    if(i == slot || !hero_available(&b->heroes[i]) || b->round.allies[i].state == UNCOMMITTED)
      continue;
    turn->state = UNCOMMITTED;
    return (VegetaReaction){VEGETA_REFUSES,slot,0};
  }

  /* The only committed hero cannot simply drop his card. */
  unsigned start = (sample >> 5) & 3;
  for(unsigned n = 0; n < ALLY_SLOTS; n++) {
    unsigned i = (start+n)%ALLY_SLOTS;
    if(i == slot || !hero_available(&b->heroes[i]) || b->heroes[i].path >= 11) continue;
    b->round.allies[i].state = ALREADY_ACTED;
    b->round.allies[i].card = turn->card;
    turn->state = UNCOMMITTED;
    return (VegetaReaction){VEGETA_SHIELD,slot,i};
  }
  /* The original loops forever if a custom party has no eligible shield. */
  return none;
}

static TacticalView tactical_view(const Encounter *b) {
  TacticalView view = {.enemyCount=b->enemies.count, .previousMask=b->previousMask};
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) view.enemyPower[i] = b->enemies.slots[i].power;
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    const Hero *hero = &b->heroes[i];
    if(!hero->active) continue;
    view.heroCount = i + 1;
    view.heroes[i] = (TacticalHero){
      .active=hero_available(hero), .marked=b->marked[i], .path=hero->path,
      .school=b->rules.catalog->types[hero->type].school, .power=hero->power,
      .hp=hero->hp, .maxHp=hero->maxHp, .maxKi=hero->maxKi
    };
  }
  return view;
}

static bool plan_moves(Encounter *b, RandomStreams *rng) {
  TacticalView view = tactical_view(b);
  for(unsigned i = 0; i < ALLY_SLOTS; i++)
    if(b->round.allies[i].state == READY_TO_ACT &&
       !prepare_move(b, &view, false, i, rng, &b->orders.heroes[i])) return false;
  for(unsigned i = 0; i < ENEMY_SLOTS; i++)
    if(b->round.enemies[i].state == READY_TO_ACT &&
       !prepare_move(b, &view, true, i, rng, &b->orders.enemies[i])) return false;
  b->orders.gohan = plan_gohan_reaction(b);
  if(b->yajirobe.pending)
    b->yajirobe.card = draw_enemy_card(&b->rules.catalog->types[F_YAJIROBE],rng);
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

/* $05:AA0B defines the order independently of party slots and KO order. */
static const uint8_t remembered[] = {
  F_GOHAN, F_PICCOLO, F_VEGETA, F_KRILLIN, F_TIEN, F_YAMCHA, F_CHIAOTZU
};

uint8_t fallen_ally_bit(unsigned identity) {
  for(unsigned i = 0; i < sizeof remembered; i++)
    if(remembered[i] == identity) return 1u << i;
  return 0;
}

static unsigned take_name(uint8_t *remaining) {
  for(unsigned i = 0; i < sizeof remembered; i++) {
    unsigned bit = 1u << i;
    if(*remaining & bit) {
      *remaining &= ~bit;
      return remembered[i];
    }
  }
  return F_UNKNOWN82; /* A space when the last name stands alone. */
}

/* $1E:BC3B loops over line 286 until $05:9447 has used every name. */
void advance_awakening(AwakeningSpeech *speech) {
  if(speech->line == ACCUSE_FRIEZA || speech->line == REMEMBER_ALLIES) {
    if(speech->remaining) {
      speech->line = REMEMBER_ALLIES;
      speech->first = take_name(&speech->remaining);
      speech->second = take_name(&speech->remaining);
    } else speech->line = NO_FORGIVENESS;
  } else if(speech->line == SUPER_SAIYAN) speech->line = 0;
  else if(speech->line) speech->line++;
}

/* $03:8683 compares the surviving party against the count at entry.
 * No particular ally has to fall. The animation dispatcher only calls
 * this once per transformation. */
bool awaken_super_saiyan(Encounter *b) {
  if(!b || b->group != 86) return false;
  Hero *goku = NULL;
  unsigned survivors = 0;
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    Hero *hero = &b->heroes[i];
    if(!hero_available(hero)) continue;
    survivors++;
    if(hero->path == PATH_GOKU) goku = hero;
  }
  if(!goku || survivors >= b->startingAllies || goku->level < 47 ||
     goku->type == F_GOKU59 || !enter_hero_form(goku, b->rules.growth, F_GOKU59)) return false;
  b->powerCards[goku-b->heroes].card = 0;
  b->basePower = goku->power;
  b->surchargeDue = b->tactics.surcharge = false;
  return true;
}

/* $05:D28D and $1D:8BFC exchange the live stats. Experience, growth
 * path, initiative and the selected commands stay with their slots. */
static void swap_body_stats(Encounter *b, unsigned ally, unsigned foe) {
  Hero *hero = &b->heroes[ally];
  Enemy *enemy = &b->enemies.slots[foe];
  Hero before = *hero;
  hero->type = enemy->type;
  hero->level = enemy->level;
  hero->power = enemy->power;
  hero->maxHp = enemy->maxHp;
  hero->hp = enemy->hp;
  hero->maxKi = enemy->maxKi;
  hero->ki = enemy->ki;
  enemy->type = before.type;
  enemy->level = before.level;
  enemy->power = before.power;
  enemy->hp = before.hp;
  enemy->maxHp = before.maxHp;
  enemy->ki = before.ki;
  enemy->maxKi = before.maxKi;
  enemy->school = b->rules.catalog->types[before.type].school;
}

static void exchange_bodies(Encounter *b, unsigned ally, unsigned foe) {
  const Enemy *captain = &b->enemies.slots[foe];
  b->bodyChange.active = b->group != 81;
  b->bodyChange.ally = ally;
  b->bodyChange.foe = foe;
  b->bodyChange.originalAlly = b->heroes[ally].type;
  b->bodyChange.originalType = captain->type;
  b->bodyChange.originalSchool = captain->school;
  swap_body_stats(b,ally,foe);
  b->heroes[ally].type = F_GINYU;
  b->heroes[ally].hp = 10;
}

/* $05:9D97 treats the two knockouts differently. A fallen ally
 * gets the original body back, but Ginyu keeps the borrowed stats. */
static void end_body_change(Encounter *b, bool hero, unsigned slot) {
  unsigned ally = b->bodyChange.ally, foe = b->bodyChange.foe;
  if(!b->bodyChange.active || slot != (hero ? ally : foe)) return;
  Enemy *captain = &b->enemies.slots[foe];
  Enemy borrowed = *captain;
  swap_body_stats(b,ally,foe);
  if(hero) {
    *captain = borrowed;
    captain->type = b->bodyChange.originalType;
    captain->school = b->bodyChange.originalSchool;
    b->heroes[ally].hp = 0;
  } else {
    b->heroes[ally].hp = 6;
  }
  b->bodyChange.active = false;
}

/* $05:BC5B selects the acting fighter's rule but reads the lead
 * enemy's stats, even after that slot has left the fight. */
bool enemy_attempts_retreat(const Encounter *b, unsigned slot, uint8_t roll,
                            RetreatContext context) {
  if(slot >= ENEMY_SLOTS || !b->enemies.slots[slot].present) return false;
  const EnemyType *types = b->rules.catalog->types;
  RetreatProfile profile = types[b->enemies.slots[slot].type].retreat;
  RetreatRule rule = roll & 64 ? profile.second : profile.first;
  const Enemy *lead = b->enemies.slots;
  switch(rule) {
    case RETREAT_COUNTER_THREE: return b->roundCounter >= 3;
    case RETREAT_HP_FOUR:
    case RETREAT_HP_TEN:
      /* Writes go to the multiplier. The subsequent comparison reads
       * the old division result instead of max HP divided by 4 or 10. */
      return lead->hp < context.previousQuotient && !(roll & 3);
    case RETREAT_NO_KI: return !lead->ki;
    case RETREAT_AFTER_ALLY: return b->escapedEnemies && !(roll & 1);
    case RETREAT_VEGETA:
    case RETREAT_POWER:
      for(unsigned i = 0; i < ALLY_SLOTS; i++) {
        const Hero *hero = &b->heroes[i];
        if(!hero_available(hero)) continue;
        if(rule == RETREAT_VEGETA && types[hero->type].identity != F_VEGETA) continue;
        /* $05:BCFF indexes the high byte with the enemy pointer ($1909). */
        uint32_t power = (hero->power & 65535) | ((uint32_t)context.powerHigh << 16);
        return power >= lead->power && !(roll & (rule == RETREAT_POWER ? 3 : 1));
      }
      return false;
    default: return false;
  }
}

static bool remove_enemy(Encounter *b, unsigned slot) {
  b->enemies.slots[slot].present = false;
  b->round.enemies[slot].state = UNCOMMITTED;
  b->enemies.count--;
  /* Group 38 requires both injured Namekians to survive. The loss
   * check precedes victory even if this was the last enemy. */
  if(b->lossRule == LOSS_GROUP_38 && battle_lost(b)) {
    b->phase = DEFEAT;
    return true;
  }
  if(b->enemies.count) return true;
  if(gravity_group(b->group) && b->group != 26) {
    if(!advance_ship_training(&b->heroes[0], b->rules.growth)) return false;
    b->phase = VICTORY;
    return true;
  }
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    if(!hero_available(&b->heroes[i])) continue;
    restore_gohan(b,i,&b->heroes[i]);
    if(b->tail.slot == i) b->tail.transformed = false;
    /* Restore battle-only BP before adding permanent level gains. */
    if(b->powerCards[i].card) {
      b->heroes[i].power = b->powerCards[i].original;
      b->powerCards[i].card = 0;
    }
    if(award_experience(&b->heroes[i], b->rules.growth, b->rewards.experience) == INVALID_GROWTH)
      return false;
  }
  b->phase = VICTORY;
  return true;
}

static bool finish_defeat(Encounter *b, bool hero, unsigned slot) {
  end_body_change(b,hero,slot);
  if(hero) {
    b->round.allies[slot].state = UNCOMMITTED;
    unsigned type = b->heroes[slot].type;
    b->fallenAllies |= fallen_ally_bit(b->rules.catalog->types[type].identity);
    if(!battle_lost(b)) return true;
    /* $05:8DE7 keeps Goku alive when the duel ends before Body Change. */
    if(b->group == 81) b->heroes[0].hp = 1;
    b->phase = DEFEAT;
    return true;
  }
  if(!count_defeat(&b->rewards, b->rules.catalog, slot)) return false;
  return remove_enemy(b,slot);
}

static HitResult damage_target(uint16_t *hp, HitRules rules, unsigned score, DamageRoll roll) {
  if(classify_impact(score, roll) != DEAL_DAMAGE) return (HitResult){*hp, false};
  HitResult hit = apply_hit(*hp, roll.damage, rules);
  *hp = hit.hp;
  return hit;
}

/* $05:8CDD checks the first Vegeta after the escape animation. He
 * keeps his selected strength and card even though the move ID clears.
 * No new target is recorded for this strike. */
static bool resolve_retreat(Encounter *b, unsigned foe, Fighter opponent,
                            uint8_t roll, TurnResult *out) {
  out->moreTargets = false;
  out->move = (ResolvedMove){0};
  out->announcement = 94;
  if(!(roll & 128)) {
    for(unsigned i = 0; i < ALLY_SLOTS; i++) {
      const Hero *hero = &b->heroes[i];
      if(!hero_available(hero)) continue;
      const EnemyType *stats = &b->rules.catalog->types[hero->type];
      if(stats->identity != F_VEGETA) continue;
      if(stats->noSchoolBonus) break;
      Strike strike = {
        .attacker={.power=hero->power,.school=stats->school,.schoolBonusAllowed=true,
                   .card=b->round.allies[i].card,.strength=b->orders.heroes[i].move.strength},
        .target=opponent,.doubleDamage=true,.attackNumber=b->sequence.count
      };
      out->intercepted = true;
      out->reactionDamage = calculate_damage(&strike);
      if(!out->reactionDamage.grade) out->reactionDamage.grade = 1;
      Enemy *enemy = &b->enemies.slots[foe];
      HitRules rules = enemy_hit_rules(enemy->type,b->group,false);
      out->reactionHit = damage_target(&enemy->hp,rules,0xf0,out->reactionDamage);
      b->round.enemies[foe].state = ALREADY_ACTED;
      return !out->reactionHit.defeated || finish_defeat(b,false,foe);
    }
  }
  out->retreated = true;
  b->escapedEnemies++;
  return remove_enemy(b,foe);
}

/* $1D:8B7C compares attack alone. A tie goes to the helper and
 * the interrupted fighter remains ready for the next selection. */
static bool yajirobe_first(const Encounter *b, Turn next) {
  if(!b->yajirobe.pending) return false;
  if(next.side == ROUND_OVER) return true;
  const Initiative *actor = next.side == ENEMY_TURN ? &b->round.enemies[next.slot]
                                                    : &b->round.allies[next.slot];
  return b->yajirobe.card.attack >= actor->card.attack;
}

/* The temporary fighter at $1D:8BDC never occupies a party slot. */
static bool yajirobe_strike(Encounter *b, TurnInput input, TurnResult *out) {
  unsigned slot = resolve_target(&b->enemies,b->yajirobe.target);
  if(slot == ENEMY_SLOTS) return false;
  Enemy *enemy = &b->enemies.slots[slot];
  const EnemyType *types = b->rules.catalog->types;
  Strike strike = {
    .attacker={.power=types[F_YAJIROBE].power,.card=b->yajirobe.card,.school=1,
               .strength=4,.schoolBonusAllowed=!types[F_YAJIROBE].noSchoolBonus},
    .target={.power=enemy->power,.card=enemy->card,.maxHp=enemy->maxHp,
             .school=enemy->school,.defense=enemy->defense,
             .schoolBonusAllowed=!types[enemy->type].noSchoolBonus},
    .attackNumber=record_target(&b->sequence,false,slot)
  };
  *out = (TurnResult){.actor={ASSIST_TURN,0},.target=slot,.attackerType=F_YAJIROBE,
    .defenderType=enemy->type,.basicAction=special_action(F_YAJIROBE,false,NULL),.move={.parameter=16,.strength=4},
    .accuracy={.attacker=strike.attacker,.target=strike.target,.attackNumber=strike.attackNumber,
               .parameter=16,.targetRating=enemy->rating,.targetDisabled=b->enemyStatus[slot].active}};
  out->score = hit_score(&out->accuracy,input.accuracy);
  out->damage = calculate_damage(&strike);
  out->hit = damage_target(&enemy->hp,enemy_hit_rules(enemy->type,b->group,false),out->score,out->damage);
  b->yajirobe.pending = false;
  return !out->hit.defeated || finish_defeat(b,false,slot);
}

static void pay_move_cost(Encounter *b, Hero *hero, Enemy *enemy, TurnResult *out) {
  bool allyActs = out->actor.side == ALLY_TURN;
  bool first = allyActs && b->rules.catalog->types[hero->type].identity == F_GOKU;
  unsigned slot = out->actor.slot;
  unsigned selected = allyActs ? b->orders.heroes[slot].move.id : b->orders.enemies[slot].move.id;
  KiState state = {
    .ki=allyActs ? hero->ki : enemy->ki, .type=hero->type, .power=hero->power,
    .surcharge=b->surchargeDue, .nextSurcharge=b->tactics.surcharge
  };
  KiCharge payment = {.firstHero=first, .moveId=selected,
                      .cost=b->rules.kiCosts[selected], .basePower=b->basePower};
  out->restoredBaseForm = spend_ki(&state, payment);
  if(allyActs) hero->ki = state.ki;
  else enemy->ki = state.ki;
  if(first) b->surchargeDue = state.surcharge;
  if(out->restoredBaseForm) {
    b->boostFactor = 0;
    hero->type = state.type;
    hero->power = state.power;
    b->tactics.surcharge = b->tactics.charging = b->tactics.releaseCharge = false;
    b->tactics.chargeCount = 0;
    b->menu.charge.active = false;
  }
}

/* Each row divides 32 possible rolls among the eligible fighters
 * in roster order. Rev 1 reads past the five rows for a larger party,
 * where the first comparison always succeeds. */
const uint8_t front_weights[ENEMY_SLOTS][ENEMY_SLOTS] = {
  {32}, {19,13}, {14,10,8}, {12,9,7,4}, {10,8,6,4,4}
};

static unsigned front_target(unsigned count, unsigned roll) {
  if(count > ENEMY_SLOTS) return 0;
  for(unsigned i = 0; i < count; i++) {
    unsigned weight = front_weights[count-1][i];
    if(roll < weight) return i;
    roll -= weight;
  }
  return 0;
}

static unsigned target_value(const Encounter *b, bool hero, unsigned slot, TargetRule rule) {
  const Hero *ally = &b->heroes[slot];
  const Enemy *enemy = hero ? NULL : &b->enemies.slots[slot];
  if(rule == TARGET_HIGH_HP || rule == TARGET_LOW_HP) {
    /* Rev 1 compares the low byte of HP, breaking ties by level. */
    unsigned hp = hero ? ally->hp : enemy->hp;
    unsigned level = hero ? ally->level : enemy->level;
    return (hp % 256) * 256 + level;
  }
  return hero ? ally->power : enemy->power;
}

static unsigned fallback_move(BattleCard card) {
  if(card.suit != 5) return 0;
  if(card.attack < 4) return 2;
  return card.attack < 7 ? 3 : 10;
}

unsigned choose_ai_target(const Encounter *b, Turn actor, uint8_t *move, RandomStreams *rng) {
  TargetList targets = group_targets(&b->round, actor.side);
  if(!targets.count) return ALLY_SLOTS;
  const EnemyType *types = b->rules.catalog->types;
  bool enemy = actor.side == ENEMY_TURN;
  unsigned i = actor.slot;
  const Enemy *foe = enemy ? &b->enemies.slots[i] : NULL;
  unsigned type = enemy ? foe->type : b->heroes[i].type;
  /* Yajirobe skips the initial strategy draw. A replacement card
   * requests a fresh target before the cartridge checks his type. */
  if(!enemy && type == F_YAJIROBE && !b->orders.allySpent[i]) return targets.slots[0];
  unsigned coin = (next_random(&rng->first) >> 6) & 1;
  TargetRule rule = types[type].targeting[coin];

  switch(rule) {
    case TARGET_RANDOM: break;
    case TARGET_FRONT:
      return targets.slots[front_target(targets.count, next_random(&rng->first) & 31)];
    case TARGET_LEADER:
    case TARGET_FORM_NINE: {
      if(!enemy) break;
      unsigned identity = rule == TARGET_LEADER ? 0 : 9;
      for(unsigned j = 0; j < targets.count; j++) {
        unsigned slot = targets.slots[j];
        const EnemyType *hero = &types[b->heroes[slot].type];
        if(hero->identity != identity) continue;
        if(identity == 0 || hero->noSchoolBonus) return slot;
        /* Only the first identity match is tested for the alternate form. */
        break;
      }
      break;
    }
    case TARGET_STRONGER:
      if(!enemy) {
        *move = fallback_move(b->round.allies[i].card);
        break;
      }
      if(*move != 0x2e) break;
      if(foe->card.attack == 9) return targets.slots[0];
      /* fall through */
    case TARGET_HIGH_HP:
    case TARGET_LOW_HP:
    case TARGET_STRONGEST:
    case TARGET_WEAKEST: {
      bool low = rule == TARGET_LOW_HP || rule == TARGET_WEAKEST;
      unsigned best = low ? 0xffffff : 0;
      if(rule == TARGET_STRONGER) best = foe->power;
      unsigned choice = ALLY_SLOTS;
      for(unsigned j = 0; j < targets.count; j++) {
        unsigned slot = targets.slots[j];
        unsigned value = target_value(b, enemy, slot, rule);
        if(low ? value < best : value > best) {
          best = value;
          choice = slot;
        }
      }
      if(choice != ALLY_SLOTS) return choice;
      if(rule != TARGET_STRONGER) return targets.slots[0];
      *move = fallback_move(foe->card);
      break;
    }
  }
  unsigned index = (next_random(&rng->first) & 255) % targets.count;
  return targets.slots[index];
}

static bool start_action(Encounter *b, Turn actor, RandomStreams *rng) {
  bool enemy = actor.side == ENEMY_TURN;
  unsigned i = actor.slot;
  unsigned type = enemy ? b->enemies.slots[i].type : b->heroes[i].type;
  b->activeMove = enemy ? b->orders.enemies[i].move : b->orders.heroes[i].move;
  bool automatic = enemy ? b->plans[i].autoTarget : b->menu.targets[i] == AUTO_TARGET;
  b->nextTarget = 0;
  b->pendingActor = actor;
  if((enemy && b->raditz.phase == RADITZ_HELD) ||
     (!enemy && b->raditz.phase == GOKU_COMMITTED && i == b->raditz.goku)) {
    b->targets = (TargetList){.count=1,.slots={enemy ? b->raditz.goku : 0}};
    return true;
  }
  if(targets_party(automatic, actor.side, type, b->activeMove.id)) {
    b->targets = group_targets(&b->round, actor.side);
    return b->targets.count != 0;
  }
  unsigned slot = enemy || b->autoHeroes || b->orders.allySpent[i]
    ? choose_ai_target(b, actor, &b->activeMove.id, rng)
    : resolve_target(&b->enemies, b->menu.targets[i]);
  if(slot >= (enemy ? ALLY_SLOTS : ENEMY_SLOTS)) return false;
  b->targets = (TargetList){.count=1, .slots={slot}};
  return true;
}

/* $05:865D checks the pair again after targeting. Jeice and Burter
 * can also fight separately alongside Ginyu. Keep the original card
 * and target, but advance the technique cycle if a partner is gone. */
static bool resolve_pair_move(Encounter *b, unsigned slot, RandomStreams *rng) {
  bool jeice = false, burter = false;
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
    const Enemy *enemy = &b->enemies.slots[i];
    if(!enemy->present) continue;
    unsigned id = b->rules.catalog->types[enemy->type].identity;
    if(id == F_JEICE) jeice = true;
    if(id == F_BURTER) burter = true;
  }
  if(jeice && burter) return true;
  const Enemy *actor = &b->enemies.slots[slot];
  EnemyCommand *plan = &b->plans[slot];
  plan->moveIndex = cycle_technique(&b->rules.moves[actor->type],actor->ki,&plan->nextPosition);
  TacticalView view = tactical_view(b);
  PlannedMove *order = &b->orders.enemies[slot];
  if(!prepare_move(b,&view,true,slot,rng,order)) return false;
  b->activeMove = order->move;
  return true;
}

static bool lower_defense(Encounter *b, unsigned ally) {
  /* The cartridge uses only the low byte of the slot offset to track
   * uses. Slots zero and eight share a lockout, but keep separate stats. */
  if(b->defenseLowered[ally]) return false;
  if((ally == 0 && b->defenseLowered[8]) || (ally == 8 && b->defenseLowered[0]))
    return false;
  b->defenseLowered[ally] = true;
  return true;
}

/* $05:D28D exchanges the physical stats. The party path, experience,
 * rating and the original field save stay with their respective owners. */
bool change_ginyu_bodies(Encounter *b) {
  if(!b || b->group != 81 || b->phase != TAKING_TURNS) return false;
  Hero *goku = &b->heroes[0];
  Enemy *captain = &b->enemies.slots[0];
  if(!goku->active || goku->path != PATH_GOKU || !captain->present || captain->type != F_GINYU)
    return false;
  exchange_bodies(b,0,0);
  b->phase = BODY_CHANGED;
  return true;
}

/* Copy Man scans the party in slot order. On equal HP the later
 * slot wins. The copied stats persist when the turn ends. */
static bool copy_fighter(Encounter *battle, Enemy *enemy) {
  const Hero *model = NULL;
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    const Hero *hero = &battle->heroes[i];
    if(!hero_available(hero) || hero->type == F_CARGO || hero->type == F_DENDE) continue;
    if(!model || hero->hp >= model->hp) model = hero;
  }
  if(!model) return false;
  enemy->type = model->type;
  enemy->hp = model->hp;
  enemy->maxHp = model->maxHp;
  enemy->power = model->power - model->power/4;
  return true;
}

static bool resolve_turn(Encounter *b, TurnInput input, RandomStreams *rng, TurnResult *out) {
  bool enemyActs = out->actor.side == ENEMY_TURN;
  unsigned actor = out->actor.slot;
  out->target = b->targets.slots[b->nextTarget++];
  out->moreTargets = b->nextTarget < b->targets.count;
  unsigned ally = enemyActs ? out->target : actor;
  unsigned foe = enemyActs ? actor : out->target;
  if(ally >= ALLY_SLOTS || foe >= ENEMY_SLOTS) return false;
  Hero *hero = &b->heroes[ally];
  Enemy *enemy = &b->enemies.slots[foe];
  if(!hero_available(hero) || !enemy->present) return false;
  /* $05:87B8 substitutes retreat for the remaining fighter's action.
   * Keep his HP for the story script after the battle. */
  if(enemyActs && b->group == 78 && b->enemies.count == 1) {
    b->phase = ENEMY_FLED;
    return true;
  }

  const EnemyType *stats = &b->rules.catalog->types[hero->type];
  /* $05:8772 checks the acting fighter. $05:92E0 spends Goku's
   * entire turn, including any repeat, in place of the planned move. */
  if(!enemyActs && b->fallenAllies && stats->identity == F_GOKU && stats->school != 6 &&
     awaken_super_saiyan(b)) {
    out->rememberedAllies = b->fallenAllies;
    b->fallenAllies = 0;
    out->moreTargets = false;
    b->round.allies[ally].state = ALREADY_ACTED;
    b->orders.allySpent[ally] = 7;
    return true;
  }
  Fighter player = {
    .power=hero->power, .maxHp=hero->maxHp, .school=stats->school, .defense=stats->defense,
    .card=b->round.allies[ally].card, .schoolBonusAllowed=!stats->noSchoolBonus
  };
  if(b->defenseLowered[ally]) player.defense = reduced_defense(player.defense);
  Fighter opponent = {
    .power=enemy->power, .maxHp=enemy->maxHp, .school=enemy->school, .defense=enemy->defense,
    .card=enemy->card, .schoolBonusAllowed=!b->rules.catalog->types[enemy->type].noSchoolBonus
  };
  unsigned type = enemyActs ? enemy->type : hero->type;
  const MoveList *moves = &b->rules.moves[type];
  PlannedMove order = enemyActs ? b->orders.enemies[foe] : b->orders.heroes[ally];
  out->move = b->activeMove;
  Initiative *turn = enemyActs ? &b->round.enemies[foe] : &b->round.allies[ally];
  TurnStatus *acting = enemyActs ? &b->enemyStatus[foe] : &b->heroStatus[ally];
  TurnStatus *target = enemyActs ? &b->heroStatus[ally] : &b->enemyStatus[foe];
  out->attackerType = type;
  out->defenderType = enemyActs ? hero->type : enemy->type;
  /* $05:93D4 selects names before the attack can restore either body.
   * A group strike may include fighters outside the exchanged pair. */
  if(b->bodyChange.active) {
    unsigned playerName = ally == b->bodyChange.ally ? b->bodyChange.originalAlly : hero->type;
    unsigned enemyName = foe == b->bodyChange.foe ? b->bodyChange.originalType : enemy->type;
    out->names = (BattleNames){true, enemyActs ? enemyName : playerName,
                                    enemyActs ? playerName : enemyName};
  }
  if(enemyActs && b->group == 81 && (enemy->hp == 1 || out->move.id == 0x2e)) {
    out->move.id = 0x2e;
    out->bodiesChanged = true;
    return change_ginyu_bodies(b);
  }
  if(enemyActs && b->raditz.phase == RADITZ_HELD) {
    out->struggle = true;
    turn->state = ALREADY_ACTED;
    out->damage = (DamageRoll){struggle_damage(input.accuracy), 3};
    out->score = 1;
    out->hit = damage_target(&hero->hp, (HitRules){0}, 1, out->damage);
    if(!out->hit.defeated) return true;
    b->raditz.phase = HOLD_BROKEN;
    out->gokuFell = true;
    return finish_defeat(b, true, ally);
  }
  if(!enemyActs && b->raditz.phase == GOKU_COMMITTED && ally == b->raditz.goku) {
    turn->state = ALREADY_ACTED;
    b->raditz.phase = RADITZ_HELD;
    out->grabbed = true;
    out->hit.hp = enemy->hp;
    return true;
  }
  /* The game has selected a target but has not started a group strike. */
  if(skip_disabled_turn(acting)) {
    out->skipped = true;
    out->moreTargets = false;
    turn->state = ALREADY_ACTED;
    out->hit.hp = enemyActs ? hero->hp : enemy->hp;
    return true;
  }
  if(enemyActs && b->nextTarget == 1 && !gravity_group(b->group) &&
     enemy_attempts_retreat(b,foe,rng->first,input.retreat)) {
    out->hit.hp = hero->hp;
    return resolve_retreat(b,foe,opponent,input.followUp,out);
  }
  if(enemyActs && out->move.id == 0x29) {
    if(!resolve_pair_move(b,foe,rng)) return false;
    order = b->orders.enemies[foe];
    out->move = b->activeMove;
  }
  /* Consume the reaction only when Gohan gets to act. Fear costs this
   * action. The strength boost applies for the rest of the battle. */
  bool gohan = stats->identity == F_GOHAN;
  if(!enemyActs && gohan && b->orders.gohan != GOHAN_NONE) {
    out->gohan = b->gohan = b->orders.gohan;
    b->orders.gohanBurst = out->gohan == GOHAN_POWER;
    b->orders.gohan = GOHAN_NONE;
    if(out->gohan == GOHAN_FEAR) {
      out->skipped = true;
      out->moreTargets = false;
      turn->state = ALREADY_ACTED;
      out->hit.hp = enemy->hp;
      return true;
    }
  }
  if(!out->moreTargets) turn->state = ALREADY_ACTED;
  /* A casualty can change Goku's form between command selection and
   * his turn. A pending Kaioken can no longer replace Super Saiyan. */
  if(!enemyActs && hero->type == F_GOKU59) {
    order.transform = false;
    if(out->move.id == 0x33) {
      out->skipped = true;
      return true;
    }
  }
  AttackContext context = {
    .suit=turn->card.suit, .school=enemyActs ? opponent.school : player.school,
    .opponents=group_targets(&b->round,out->actor.side).count, .group=b->targets.count > 1,
    .move=out->move.id, .goku=b->rules.catalog->types[type].identity == F_GOKU
  };
  /* $05:A2BE unwinds an earlier exchange even if this attempt fails. */
  if(out->move.id == 0x2e && b->bodyChange.active) {
    swap_body_stats(b,b->bodyChange.ally,b->bodyChange.foe);
    b->bodyChange.active = false;
  }
  /* $05:A30B checks the bag before checking accuracy or damage grade.
   * The forced duel has already returned. The caster leaves the fight. */
  if(enemyActs && out->move.id == 0x2e && input.frogAvailable) {
    out->frogUsed = true;
    out->hit.hp = hero->hp;
    out->moreTargets = false;
    enemy->hp = 0;
    return finish_defeat(b,false,foe);
  }
  out->announcement = attack_message(context,&b->tactics,context.group ? ALL_TARGETS : 0);
  if(out->move.id == 0x34) out->factor = b->boostFactor;
  /* Auto requests Kaioken before it checks Ki. When the replacement
   * costs too much the fighter still changes form, then uses the move
   * that was already selected. */
  if(!enemyActs && (order.transform || out->move.id == 0x33)) {
    if(hero->path || hero->type != 0x39 || !valid_type(&b->rules, 0x3a)) return false;
    b->basePower = hero->power;
    if(!boosted_power(b->rules.boosts, hero->level, turn->card.attack,
                      b->basePower, &hero->power)) return false;
    unsigned row = hero->level > 11 ? hero->level-11 : 0;
    b->boostFactor = b->rules.boosts->factors[row][turn->card.attack-1];
    if(out->move.id == 0x33) out->factor = b->boostFactor;
    hero->type = 0x3a;
    b->tactics.surcharge = true;
    out->transformed = true;
    if(out->move.id == 0x33) {
      pay_move_cost(b, hero, enemy, out);
      return true;
    }
    player.power = hero->power;
  }
  if(out->move.id == 0x35 || out->move.id == 0x36) {
    if(enemyActs || hero->path != PATH_GOKU) return false;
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
    .attackNumber=gravity_group(b->group) ? 0 : record_target(&b->sequence, enemyActs, out->target)
  };
  strike.attacker.strength = out->move.strength;
  strike.doubleStrength = !enemyActs && gohan && b->gohan == GOHAN_POWER;
  strike.halveDefense = out->move.id == 0x21;
  strike.weakenDefense = out->move.id &&
    (target->kind == GROUP_DISABLE || target->kind == HIT_DISABLE);
  out->actionRoll = rng->first;
  out->accuracy = (Accuracy){
    .attacker=strike.attacker, .target=strike.target, .attackNumber=strike.attackNumber,
    .forced=b->raditz.phase == RADITZ_HELD,
    .targetDisabled=target->active, .parameter=out->move.parameter,
    .targetRating=enemyActs ? hero->rating : enemy->rating
  };
  /* $05:AF00 reads the first stream without drawing. The reply waits
   * 1,202 more full iterations and one first-stream draw before that read. */
  bool lesson = b->group == 26 && input.lessonActionWaits;
  unsigned opening = input.lessonOpening;
  bool reply = enemyActs && opening >= 0x74 && opening <= 0x7a && !(opening & 1);
  if(lesson) {
    unsigned waits = input.lessonActionWaits;
    /* The lowest band takes the extra comparison before the sample. */
    if(input.lessonCardSlide && !enemyActs && 10u*enemy->hp < 4u*enemy->maxHp) waits = 221;
    if(reply) waits = 220;
    advance_waits(rng,waits + (enemyActs ? 1202 : 0));
    if(enemyActs) next_random(&rng->first);
  }
  out->motionRoll = rng->first;
  out->basicAction = input.action;
  unsigned special = special_action(hero->type,false,&out->accuracy);
  if(gravity_group(b->group)) {
    out->basicAction = training_action(enemy->hp,enemy->maxHp,enemyActs,out->motionRoll);
  } else if(!out->move.id && special) {
    out->basicAction = special;
  } else if(!out->move.id && input.surface) {
    unsigned level = enemyActs ? enemy->level : hero->level;
    unsigned base = basic_action(input.field,input.surface,level,strike.attacker.card.attack,
                                 input.flying,out->actionRoll);
    out->basicAction = finish_basic_action(base,input.flying,b->targets.count > 1,
                                          &out->accuracy,out->actionRoll);
  }
  /* Technique setup at $05:B7AC precedes accuracy at $05:B5E3.
   * The field player already took one wait and saved its initial sample. */
  unsigned bonusRoll = out->actionRoll;
  bool shockwave = !enemyActs && context.goku && out->move.id == 1;
  bool barrage = !enemyActs && context.goku && out->move.id == 3;
  unsigned delay = shockwave ? input.shockwaveWaits : barrage ? input.barrageWaits : 0;
  if(delay) {
    bonusRoll = input.accuracy;
    advance_waits(rng,delay-1);
    input.accuracy = rng->first;
    if(barrage) next_random(&rng->second);
    advance_wait(rng); /* Keep the field player's pre-sampled wait. */
  }
  if(input.diveAccuracyWaits && !out->move.id && out->basicAction == 3) {
    advance_waits(rng,input.diveAccuracyWaits);
    input.accuracy = rng->first;
  }
  if(lesson) {
    const TrainingReply *motion = reply ? training_reply(opening,out->basicAction) : NULL;
    /* $05:AF00 to the hit check at $05:899C on both jump paths. */
    if(input.lessonCardSlide && !enemyActs && out->basicAction >= 0x74) {
      /* The left-side starting pose needs a shorter transfer. */
      static const unsigned waits[] = {6063,6064,6062,6064};
      /* The last wait stops after the first draw or the first two. */
      advance_waits(rng,waits[(out->basicAction-0x74)/2]-1);
      next_random(&rng->first);
      if(out->basicAction & 2) next_random(&rng->second);
    } else if(motion) {
      for(unsigned i = 0; i < motion->motionRepeats; i++) next_random(&rng->second);
      advance_training_wait(rng,motion->accuracy);
    } else advance_waits(rng,enemyActs ? 5949 : 6078);
    input.accuracy = rng->first;
    out->actionRoll = input.accuracy;
  }
  bool caveKick = input.sparring && !out->move.id && out->basicAction == 7;
  bool caveSideKick = input.sparring && enemyActs && !out->move.id && out->basicAction == 4;
  bool heroOpens = !enemyActs && b->round.enemies[0].state == READY_TO_ACT;
  if(input.sparring && !enemyActs && out->move.id == MOVE_ENERGY_WAVE) {
    /* The paired introduction ends one second-stream store short
     * of 7,088 complete waits at $05:B5E3. */
    advance_waits(rng,7087);
    input.accuracy = next_random(&rng->first);
    next_random(&rng->second);
  }
  if(caveSideKick) {
    advance_waits(rng,7725);
    input.accuracy = rng->first;
  }
  if(caveKick) {
    /* $05:B7AC to $05:B5E3. One stream stops partway through a wait. */
    advance_waits(rng,enemyActs ? 6520 : heroOpens ? 7724 : 7727);
    if(enemyActs || heroOpens) next_random(&rng->first);
    next_random(&rng->second);
    input.accuracy = rng->first;
  }
  out->score = hit_score(&out->accuracy, input.accuracy);
  if(gravity_group(b->group)) {
    /* $05:899C latches a shared strength bonus on the first miss.
     * It survives the next card deal, even when the other side acts. */
    if(!out->score) b->gravityBonus = true;
    strike.bonus = b->gravityBonus;
  } else {
    strike.bonus = technique_bonus(out->move.id, strike.target.schoolBonusAllowed,
                                   out->accuracy.forced, bonusRoll);
    /* $05:899C replaces the current bonus on a miss. It carries
     * into a follow-up or counter, then the next action resets it. */
    bool enhanced = strike.bonus != 0;
    if(!out->score) strike.bonus = 1;
    if(enhanced) out->techniqueBonus = strike.bonus;
  }
  out->damage = calculate_damage(&strike);
  if(!enemyActs && b->group == 5) {
    out->damage.grade = raditz_grade(b->raditz.phase, out->damage.grade);
    if(b->raditz.phase == RADITZ_HELD && out->move.id == 9) {
      out->score = 3;
      out->damage = (DamageRoll){65535, 3};
    }
  }
  /* The disabling moves replace the initial result with a separate
   * duration check. Their final grade is resolved in disable_target. */
  apply_contact_rules(out->move.id,&out->score,&out->damage);
  HitRules foeRules = enemy_hit_rules(enemy->type, b->group, false);
  HitRules rules = enemyActs ? (HitRules){0} : foeRules;
  uint16_t *targetHp = enemyActs ? &hero->hp : &enemy->hp;
  out->hit.hp = *targetHp;
  switch(out->move.id) {
    case 0x04: case 0x1a: case 0x1f: case 0x22: case 0x31:
      /* Power-based effects test the first stream at $05:A291.
       * A partial wait contributes one extra second-stream draw. */
      if(out->move.id == 4 && input.flareWaits) {
        advance_waits(rng,input.flareWaits);
        next_random(&rng->second);
        input.effect = rng->first;
      }
      out->disableTurns = disable_target(target, out->move.id, &out->accuracy,
                                         input.effect, &out->score, &out->damage);
      break;
    case 0x40:
      if(!enemyActs) return false;
      out->transformed = copy_fighter(b,enemy);
      enemy->ki = 0;
      out->damage = (DamageRoll){0};
      return true;
    case 0x25:
      out->bolsteredSlot = bolster_enemy(&b->enemies, rng);
      if(out->bolsteredSlot == ENEMY_SLOTS) return false;
      out->bolsteredEnemy = true;
      break;
    case 0x2c:
      if(!enemyActs) return false;
      if(!b->powerRaised[actor]) {
        uint32_t power = raise_power(enemy->type, enemy->power);
        out->powerGain = power - enemy->power;
        enemy->power = power;
        b->powerRaised[actor] = true;
      }
      break;
    case 0x2e:
      out->damage.damage = 0;
      out->announcement = 0;
      if(out->score && out->damage.grade >= 2) {
        exchange_bodies(b,ally,foe);
        out->bodiesChanged = true;
        out->hit.hp = *targetHp;
      }
      pay_move_cost(b,hero,enemy,out);
      return true;
    case 0x2d:
      out->kiDrained = drain_ki(&strike, enemyActs ? &hero->ki : &enemy->ki,
                                out->score, &out->damage, input.effect);
      break;
    case 0x2f:
      out->hpStolen = transfer_hp(enemyActs ? &enemy->hp : &hero->hp, targetHp,
                                  out->score, &out->damage);
      out->hit.hp = *targetHp;
      break;
    default:
      if(out->move.id == 0x0c && enemyActs) {
        out->loweredDefense = lower_defense(b, ally);
        if(out->loweredDefense) strike.target.defense = reduced_defense(player.defense);
      }
      out->hit = damage_target(targetHp, rules, out->score, out->damage);
      break;
  }
  if(!out->moreTargets) pay_move_cost(b, hero, enemy, out);
  if(!enemyActs && b->raditz.phase == RADITZ_HELD) {
    Hero *goku = &b->heroes[b->raditz.goku];
    if(out->hit.defeated) {
      goku->hp = 0;
      out->gokuFell = true;
      return finish_defeat(b, false, foe);
    }
    if(classify_impact(out->score, out->damage) == DEAL_DAMAGE) {
      out->sharedDamage = shared_damage(out->damage.damage);
      if(out->sharedDamage >= goku->hp) {
        goku->hp = 0;
        b->raditz.phase = HOLD_BROKEN;
        out->gokuFell = true;
        return finish_defeat(b, true, b->raditz.goku);
      }
      goku->hp -= out->sharedDamage;
    }
    return true;
  }
  if(out->hit.defeated) return finish_defeat(b, enemyActs, out->target);

  /* $05:8B36 jumps straight to cleanup while a group attack is
   * active. The final target is still part of the same attack. */
  if(b->targets.count > 1) return true;

  Exchange e = {
    .attack=out->accuracy, .action=out->move.id ? 0x1fu + out->move.id : out->basicAction,
    .score=out->score, .grade=out->damage.grade,
    .attackerLevel=enemyActs ? enemy->level : hero->level,
    .targetLevel=enemyActs ? hero->level : enemy->level,
    .attackerRating=turn->rating, .blocked=input.blockReactions
  };
  if(input.diveWaits && e.action == 3 && e.score && e.grade == 4) {
    advance_waits(rng,input.diveWaits > input.diveAccuracyWaits ? input.diveWaits-input.diveAccuracyWaits : 0);
    input.followUp = rng->first;
  }
  if(shockwave && input.shockwaveFollowWaits && e.score && e.grade >= 2) {
    /* The damage window closes before the roll at $05:BB37. */
    advance_waits(rng,input.shockwaveFollowWaits-1);
    next_random(&rng->second);
    next_random(&rng->second);
    input.followUp = rng->first;
  }
  if(caveKick && e.score && e.grade == 3) {
    /* The follow-up roll at $05:BB37 is sampled after the result window. */
    advance_waits(rng,enemyActs ? 18513 : 18137);
    if(heroOpens) next_random(&rng->second);
    else if(!enemyActs) next_random(&rng->first);
    next_random(&rng->second);
    input.followUp = rng->first;
  }
  if(caveSideKick && !e.score) {
    /* Gohan leaps to the ceiling. The counter check runs one frame
     * after the follow-up check, during the cut to the next attack. */
    advance_waits(rng,7861);
    next_random(&rng->second);
    next_random(&rng->second);
    input.followUp = rng->first;
    advance_waits(rng,61);
    input.counter = next_random(&rng->first);
    next_random(&rng->second);
  }
  FollowUp follow = check_follow_up(&e, input.followUp);
  if(follow.extraAttack) {
    out->followedUp = true;
    out->reactionDamage = follow_up_damage(&b->sequence, strike, moves->entries[0].strength);
    if(!enemyActs && b->group == 5)
      out->reactionDamage.grade = raditz_grade(b->raditz.phase, out->reactionDamage.grade);
    if(!out->reactionDamage.grade) out->reactionDamage.grade = 1;
    out->reactionHit = damage_target(targetHp, rules, follow.score, out->reactionDamage);
    if(out->reactionHit.defeated) return finish_defeat(b, enemyActs, out->target);
  } else if(can_counter(&e, input.counter)) {
    out->countered = true;
    Strike counter = {
      .attacker=strike.target, .target=strike.attacker, .useDefenseCard=true, .bonus=strike.bonus,
      .attackNumber=record_target(&b->sequence, !enemyActs, actor)
    };
    counter.doubleStrength = enemyActs && gohan && b->gohan == GOHAN_POWER;
    counter.attacker.strength = b->rules.moves[enemyActs ? hero->type : enemy->type].entries[0].strength;
    out->reactionDamage = calculate_damage(&counter);
    if(enemyActs && b->group == 5)
      out->reactionDamage.grade = raditz_grade(b->raditz.phase, out->reactionDamage.grade);
    if(!out->reactionDamage.grade) out->reactionDamage.grade = 1;
    out->reactionHit = damage_target(enemyActs ? &enemy->hp : &hero->hp,
                                    enemyActs ? foeRules : (HitRules){0}, 1, out->reactionDamage);
    if(out->reactionHit.defeated) return finish_defeat(b, !enemyActs, actor);
  }
  return true;
}

/* $05:9F07. A repeat draws from the fighter's own profile, even for
 * manually commanded heroes. Only this fighter gets a new move. */
static bool finish_action(Encounter *b, const TurnResult *out, bool blocked, RandomStreams *rng) {
  bool enemy = out->actor.side == ENEMY_TURN;
  unsigned i = out->actor.slot;
  Initiative *turn = enemy ? &b->round.enemies[i] : &b->round.allies[i];
  if(turn->state != ALREADY_ACTED) return true;
  unsigned type = enemy ? b->enemies.slots[i].type : b->heroes[i].type;
  const EnemyType *fighter = &b->rules.catalog->types[type];
  uint8_t *spent = enemy ? &b->orders.enemySpent[i] : &b->orders.allySpent[i];
  unsigned cost = action_cost(fighter,out->actor.side,rng->first,blocked || out->skipped,
                              b->orders.vegetaSingle,b->orders.gohanBurst);
  if(*spent + cost >= 7) {
    *spent = 7;
    return true;
  }
  *spent += cost;
  return prepare_repeat_move(b,out->actor,rng);
}

bool prepare_repeat_move(Encounter *b, Turn acting, RandomStreams *rng) {
  bool enemy = acting.side == ENEMY_TURN;
  unsigned i = acting.slot;
  if(acting.side == ROUND_OVER || i >= (enemy ? ENEMY_SLOTS : ALLY_SLOTS)) return false;
  Initiative *turn = enemy ? &b->round.enemies[i] : &b->round.allies[i];
  unsigned type = enemy ? b->enemies.slots[i].type : b->heroes[i].type;
  const EnemyType *fighter = &b->rules.catalog->types[type];
  turn->state = READY_TO_ACT;
  turn->card = draw_enemy_card(fighter,rng);
  const MoveList *moves = &b->rules.moves[type];
  Enemy actor = {.card=turn->card,.school=fighter->school,
                 .ki=enemy ? b->enemies.slots[i].ki : b->heroes[i].ki};
  EnemyCommand next = plan_enemy_command(moves,&actor,enemy ? b->plans[i].nextPosition : b->heroCycles[i]);
  if(turn->card.suit == 7 || turn->card.suit == fighter->school) next.autoTarget = true;
  if(enemy) {
    b->enemies.slots[i].card = turn->card;
    b->plans[i] = next;
  } else {
    b->heroCycles[i] = next.nextPosition;
    b->menu.moveIndices[i] = next.moveIndex;
    b->menu.targets[i] = next.autoTarget ? AUTO_TARGET : 0;
  }
  TacticalView view = tactical_view(b);
  PlannedMove *order = enemy ? &b->orders.enemies[i] : &b->orders.heroes[i];
  *order = (PlannedMove){0};
  return prepare_move(b,&view,enemy,i,rng,order);
}

bool play_turn(Encounter *battle, RandomStreams *rng, TurnInput input, TurnResult *result) {
  if(battle->phase != TAKING_TURNS) return false;
  Encounter b = *battle;
  RandomStreams rolls = *rng;
  if(!b.orders.ready && !plan_moves(&b, &rolls)) return false;
  if(b.raditz.gohanPending) {
    b.raditz.gohanPending = false;
    *result = (TurnResult){.actor={ALLY_TURN,b.raditz.goku},.gohanAttack=true,
                           .move={.id=0x3d},.hit={.hp=b.enemies.slots[0].hp}};
    *battle = b;
    *rng = rolls;
    return true;
  }
  if(b.tail.pending) {
    *result = transform_gohan(&b);
    *battle = b;
    *rng = rolls;
    return true;
  }
  TurnResult out = {.actor=b.pendingActor};
  if(out.actor.side == ROUND_OVER) {
    out.vegeta = check_vegeta(&b, input.frame, rolls.first);
    if(out.vegeta.action == VEGETA_NORMAL) out.actor = next_turn(&b.round, &rolls);
    else {
      out.actor = (Turn){ALLY_TURN,out.vegeta.slot};
      if(out.vegeta.action != VEGETA_FIRST) {
        out.skipped = true;
        *battle = b;
        *rng = rolls;
        *result = out;
        return true;
      }
    }
    if(out.vegeta.action == VEGETA_NORMAL && yajirobe_first(&b,out.actor)) {
      if(!yajirobe_strike(&b,input,&out)) return false;
      *battle = b;
      *rng = rolls;
      *result = out;
      return true;
    }
    if(out.actor.side == ROUND_OVER) {
      for(unsigned i = 0; i < ALLY_SLOTS; i++) finish_status_round(&b.heroStatus[i]);
      for(unsigned i = 0; i < ENEMY_SLOTS; i++) finish_status_round(&b.enemyStatus[i]);
      b.phase = NEED_CARDS;
    } else if(!start_action(&b, out.actor, &rolls)) return false;
  }
  if(out.actor.side != ROUND_OVER) {
    if(!resolve_turn(&b, input, &rolls, &out)) return false;
    if(b.phase != TAKING_TURNS || (out.countered && out.reactionHit.defeated))
      out.moreTargets = false;
    if(!out.moreTargets) {
      if(!out.retreated && !out.intercepted && !out.rememberedAllies &&
         b.phase == TAKING_TURNS && b.raditz.phase == RADITZ_FREE &&
         !finish_action(&b,&out,input.blockReactions,&rolls)) return false;
      b.pendingActor = (Turn){0};
    }
  }
  *battle = b;
  *rng = rolls;
  *result = out;
  return true;
}

/* Event 64 rebuilds enemy 56 from its catalog entry and rolls fresh
 * power. Only current and maximum HP carry across the party change. */
bool begin_reinforced_encounter(Encounter *battle, BattleRules rules, const FieldParty *party,
                                const StoryCursor *story, const Enemy *previous,
                                RandomStreams *rng) {
  if(!battle || battle->phase != NO_BATTLE || !story || !story->awaitingBattle ||
     !party || !previous || !rng || !rules.catalog || !rules.catalog->types) return false;
  EnemyParty enemies = {.count=1};
  enemies.slots[0] = (Enemy){.present=true,.type=F_FRIEZA4};
  for(unsigned i = 1; i < ENEMY_SLOTS; i++) enemies.slots[i].type = party->enemyTypes[i];
  RandomStreams rolls = *rng;
  if(!initialize_enemies(&enemies, rules.catalog, &rolls)) return false;
  enemies.slots[0].hp = previous->hp;
  enemies.slots[0].maxHp = previous->maxHp;
  if(!deal_enemy_cards(&enemies, rules.catalog, &rolls) ||
     !position_enemies(&enemies, rules.catalog) ||
     !begin_encounter(battle, rules, story->group, party->heroes, &enemies, &party->hand))
    return false;
  /* $03:C7D1 counts the reunion deal before opening commands. */
  battle->roundCounter = 1;
  battle->storyEscape = story->escape;
  *rng = rolls;
  return true;
}
