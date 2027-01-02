#ifndef ENGINE_ENCOUNTER_H
#define ENGINE_ENCOUNTER_H
#include "progression.h"
#include "impact.h"
#include "story.h"
#include "tactics.h"

/* All borrowed tables must outlive the encounter. Only move $33 needs boosts. */
typedef struct {
  const EnemyCatalog *catalog;
  const MoveList *moves;
  const uint8_t *kiCosts;
  const GrowthPath *growth;
  const PowerBoostTable *boosts;
} BattleRules;

extern const uint8_t action_costs[ACTION_RATES][4];
unsigned action_cost(const EnemyType *fighter, TurnSide side, unsigned sample,
                     bool blocked, bool vegetaSingle, bool gohanBurst);

typedef struct {
  ResolvedMove move;
  bool groupAttack, transform;
} PlannedMove;

typedef enum { GOHAN_NONE, GOHAN_FEAR, GOHAN_POWER } GohanReaction;

typedef struct {
  bool vegetaChecked, vegetaSingle, gohanBurst;
  uint8_t allySpent[ALLY_SLOTS], enemySpent[ENEMY_SLOTS];
  GohanReaction gohan;
  PlannedMove heroes[ALLY_SLOTS], enemies[ENEMY_SLOTS];
  bool ready;
} RoundOrders;

typedef enum {
  LOSS_NO_READY_HERO, LOSS_GOKU_OR_PICCOLO, LOSS_GOHAN, LOSS_GOKU_OR_GOHAN,
  LOSS_GOKU, LOSS_GOHAN_OR_PICCOLO, LOSS_PICCOLO, LOSS_GOHAN_WITHOUT_GOKU,
  LOSS_GOKU_AND_GOHAN, LOSS_GROUP_38, LOSS_PARTY_WIPE
} FieldLossRule;

typedef enum { NO_BATTLE, ENTER_COMMANDS, TAKING_TURNS, NEED_CARDS, VICTORY, DEFEAT, ENEMY_FLED, PARTY_ESCAPED, BODY_CHANGED } BattlePhase;
typedef enum { RADITZ_FREE, GOKU_COMMITTED, RADITZ_HELD, HOLD_BROKEN } RaditzPhase;
typedef struct {
  RaditzPhase phase;
  bool gohanPending;
  unsigned goku;
} RaditzFight;

typedef struct {
  BattleRules rules;
  RaditzFight raditz;
  struct {
    bool pending;
    unsigned target;
    BattleCard card;
  } yajirobe;
  struct {
    bool pending, transformed;
    unsigned slot;
    uint8_t originalType;
    uint32_t originalPower;
  } tail;
  bool vegetaUsed, dendeUsed;
  bool cargoCanReturn, cargoDisplaced;
  GohanReaction gohan; /* Reaction already used in this encounter. */
  BattlePhase phase;
  FieldLossRule lossRule;
  BattleOpening opening;
  EscapeRule storyEscape;
  bool escapeLocked;
  bool gravityBonus;
  unsigned group, startingAllies;
  uint8_t fallenAllies; /* Unique identities in Goku’s speech order. */
  Hero heroes[ALLY_SLOTS];
  EnemyParty enemies;
  /* Keep the model even when this scan used the last field charge. */
  unsigned scouter;
  uint8_t roundCounter; /* Opening hand is zero. Calling Vegeta also increments it. */
  PlayerHand hand;
  BattleRound round;
  CommandMenu menu;
  uint8_t heroCycles[ALLY_SLOTS], enemyCycleStart[ENEMY_SLOTS];
  EnemyCommand plans[ENEMY_SLOTS];
  RoundOrders orders;
  TacticalMemory tactics;
  bool surchargeDue;
  /* A party starting in form $3A must supply its unboosted power here
   * after begin_encounter. Move $33 saves it automatically. */
  uint32_t basePower;
  unsigned boostFactor;
  struct {
    unsigned card;
    uint32_t original, goal;
  } powerCards[ALLY_SLOTS];
  bool autoHeroes, grandpaUsed, marked[ALLY_SLOTS];
  uint8_t previousMask, lookupFamily;
  bool powerRaised[ENEMY_SLOTS], defenseLowered[ALLY_SLOTS];
  TurnStatus heroStatus[ALLY_SLOTS], enemyStatus[ENEMY_SLOTS];
  AttackSequence sequence;
  Turn pendingActor;
  ResolvedMove activeMove; /* Targeting can replace the attack without changing its price. */
  TargetList targets;
  unsigned nextTarget;
  struct {
    bool active;
    unsigned ally, foe, originalAlly, originalType, originalSchool;
  } bodyChange;
  BattleRewards rewards;
  uint8_t escapedEnemies;
} Encounter;

typedef struct {
  uint16_t previousQuotient;
  uint8_t powerHigh;
} RetreatContext;

bool enemy_attempts_retreat(const Encounter *battle, unsigned slot, uint8_t roll,
                            RetreatContext context);

/* Check the final Frieza battle after a casualty. */
bool awaken_super_saiyan(Encounter *battle);
uint8_t fallen_ally_bit(unsigned identity);
void advance_awakening(AwakeningSpeech *speech);

/* The duel ends with the two combatants in each other's bodies. */
bool change_ginyu_bodies(Encounter *battle);

extern const uint8_t front_weights[ENEMY_SLOTS][ENEMY_SLOTS];

/* Single-target AI. Move $2E may change if no hero is stronger.
 * Returns ALLY_SLOTS when no eligible target remains. */
unsigned choose_ai_target(const Encounter *battle, Turn actor,
                          uint8_t *move, RandomStreams *rng);

/* The host supplies random samples made at separate points in the animation. */
typedef struct {
  uint16_t accuracy, effect, followUp, counter;
  uint8_t action; /* Explicit basic action when no surface is supplied. */
  BattleField field;
  BattleSurface surface;
  bool flying;
  unsigned shockwaveWaits; /* Delay from technique setup to the accuracy roll. */
  unsigned shockwaveFollowWaits; /* From the hit check to the follow-up roll. */
  unsigned barrageWaits; /* Delay from the strength bonus to the accuracy roll. */
  unsigned flareWaits; /* Elapsed waits before Taiyōken checks accuracy. */
  unsigned diveAccuracyWaits; /* From action selection to the hit check after Shōgekiha. */
  unsigned diveWaits; /* Extra wait iterations before testing a heavy dive follow-up. */
  bool sparring; /* Manual cave battle with timed attack animations. */
  bool lessonCardSlide; /* Manual selection finishes the hand animation before initiative. */
  unsigned lessonOpening; /* Previous travelling jump on the manual route. */
  unsigned lessonActionWaits; /* From targeting to Goku's animation choice. */
  bool blockReactions;
  uint8_t frame;
  bool frogAvailable;
  RetreatContext retreat;
} TurnInput;

typedef enum { VEGETA_NORMAL, VEGETA_REFUSES, VEGETA_FIRST, VEGETA_SHIELD } VegetaAction;
typedef struct {
  VegetaAction action;
  unsigned slot, shield;
} VegetaReaction;

VegetaReaction check_vegeta(Encounter *battle, unsigned frame, uint16_t sample);

typedef struct {
  Turn actor;
  unsigned target;
  bool moreTargets, skipped, retreated, intercepted;
  VegetaReaction vegeta;
  bool greatApe, gohanAttack, grabbed, struggle, gokuFell;
  GohanReaction gohan; /* Announcement on this turn only. */
  unsigned sharedDamage;
  unsigned disableTurns;
  ResolvedMove move;
  unsigned attackerType, defenderType; /* Before transformations or defeat. */
  BattleNames names;
  unsigned announcement, factor; /* Bank 1 line and Kaioken insert. */
  ChargeEffect charge;
  bool transformed, restoredBaseForm;
  uint16_t motionRoll; /* First stream at animation selection. */
  uint8_t techniqueBonus; /* Also sets the number of barrage hits. */
  uint16_t actionRoll; /* Gravity uses the later accuracy sample. */
  unsigned basicAction;
  Accuracy accuracy;
  uint8_t score;
  DamageRoll damage;
  HitResult hit;
  uint16_t hpStolen, kiDrained;
  uint32_t powerGain;
  bool loweredDefense, bolsteredEnemy;
  unsigned bolsteredSlot;
  bool followedUp, countered;
  DamageRoll reactionDamage;
  bool frogUsed, bodiesChanged;
  uint8_t rememberedAllies; /* Nonzero only on the transformation turn. */
  HitResult reactionHit;
} TurnResult;

/* Begin with occupied slots, initialized stats and cards already dealt. */
bool begin_encounter(Encounter *battle, BattleRules rules, unsigned group,
                     const Hero heroes[ALLY_SLOTS], const EnemyParty *enemies,
                     const PlayerHand *hand);
typedef struct {
  Hero heroes[ALLY_SLOTS];
  Hero saved[GROWTH_PATHS];
  uint8_t previousOrder[ALLY_SLOTS], previousCount;
  /* Vacant slots still draw cards using their previous occupant's profile. */
  uint8_t enemyTypes[ENEMY_SLOTS];
  PlayerHand hand;
} FieldParty;

/* Each destination names a source slot. Only active slots participate. */
bool reorder_field_party(FieldParty *party, const uint8_t order[ALLY_SLOTS]);
bool reorder_party(Encounter *battle, FieldParty *party, const uint8_t order[ALLY_SLOTS]);

/* Earth event 2 is the level-triggered alternative to walking into Raditz. */
bool suppress_field_encounters(unsigned map, const FieldParty *party, const uint8_t flags[32],
                               FriezaPursuit *pursuit);
bool prepare_invasion(const FieldParty *party, FieldObjects *field, uint8_t flags[32]);
bool raditz_approaches(const FieldParty *party, const uint8_t flags[32]);

/* Deal the opening hand from reset and build the two starting heroes. */
bool new_game_party(FieldParty *party, BattleRules rules, const PlayerDeck *deck);

/* Story recruitment returns the slot used, or ALLY_SLOTS on invalid input.
 * A full roster replaces its leader, as in the script handler. */
unsigned recruit_hero(FieldParty *party, BattleRules rules, unsigned path, unsigned level);

/* Save occupied heroes by path without removing them from the field.
 * Preserve the earlier order during solo sequences. */
bool snapshot_party(FieldParty *party, bool keepOrder);

/* Event 79 puts the selected hero alone in slot zero. On return,
 * restore the living roster in its original order with the trainee's
 * updated stats. Both transitions leave invalid parties untouched. */
bool begin_ki_training(FieldParty *party, unsigned slot);
bool finish_ki_training(FieldParty *party);

/* Apply the party changes for a story map. The late solo sequence checks
 * whether training is already complete. Return the script's party count,
 * or -1 without changing the party if required data is missing. */
void namek_farewell(const FieldParty *party, StoryCursor *story, uint8_t flags[32]);
bool board_capsule(FieldParty *party, BattleRules rules, uint8_t flags[32]);
int enter_story_map(FieldParty *party, BattleRules rules, unsigned map, bool trained);

enum { TRAINING_HOUSES = 12, TRAINING_CHOICES = 8 };
typedef struct {
  uint8_t buildings[TRAINING_HOUSES];
  /* The last row is the fallback for an unlisted building. */
  uint8_t groups[TRAINING_HOUSES + 1][TRAINING_CHOICES];
} TrainingOpponents;

/* Sample before the scene change. Selection does not advance either stream. */
unsigned training_group(const TrainingOpponents *opponents, uint8_t building,
                        RandomStreams sample);

/* Prepare a scripted group with no field opening roll. Supply the streams
 * at enemy initialization, which may differ from the group selection sample. */
bool begin_group_encounter(Encounter *b, BattleRules rules, const FieldParty *party,
                           const EnemyFormation *groups, size_t count, unsigned group,
                           RandomStreams *rng);

/* Start a pending story battle. Opening rolls can be disabled by
 * field state, independently of the event's opening restrictions. */
bool begin_story_encounter(Encounter *battle, BattleRules rules, const FieldParty *party,
                           const EnemyFormation *groups, size_t count,
                           const StoryCursor *story, bool allowOpening, RandomStreams *rng);

/* Event 4 selects a saved hero once. Each fight updates this separate
 * copy so a rematch retains damage without changing the party save. */
typedef struct {
  Hero savedOpponent;
  Hero reserves[ALLY_SLOTS];
  unsigned reserveCount;
  uint32_t basePowers[GROWTH_PATHS];
} StoryBattleState;

/* Restore the waiting party without Goku and select the ship battle. */
unsigned ginyu_rematch(FieldParty *party, uint8_t flags[32], bool changed);

/* Event 17 stages a separate team for the other half of the battle.
 * The incoming roster and the departing team have independent counts. */
typedef struct {
  Hero incoming[ALLY_SLOTS], departing[ALLY_SLOTS];
  uint8_t incomingCount, departingCount;
  WorldPoint position, arrival;
} StoryRoster;

bool swap_story_roster(StoryRoster *roster, FieldParty *party, uint8_t *count,
                       const uint32_t powers[GROWTH_PATHS], WorldPoint position,
                       WorldPoint arrival);
enum { PICCOLO_FIRST_LEVEL = 33, PICCOLO_POWER_ROWS = 8 };
/* Capture the five possible companions before the first Frieza battle.
 * Fighters who fall in that battle stay with Gohan. */
uint8_t prepare_frieza_arrival(const FieldParty *party, uint8_t flags[32], uint8_t companions[5]);

/* Apply after the ordinary battle return. Companions exclude Piccolo. */
bool regroup_piccolo(FieldParty *party, BattleRules rules, uint8_t *count,
                     const uint8_t *companions, unsigned size,
                     const uint32_t powers[PICCOLO_POWER_ROWS]);

bool battle_lost(const Encounter *battle);

typedef struct {
  unsigned next;
  uint16_t message;
  bool active, waiting, gameOver;
} FieldDamage;

bool begin_field_damage(FieldDamage *damage, FieldParty *party, unsigned amount,
                        StoryCommand cue, FieldLossRule rule, const BattleRound *round,
                        const EnemyParty *enemies,
                        const EnemyCatalog *catalog, unsigned group);
/* True opens the next message. Only check gameOver on that update.
 * Keep the roster unchanged until the final tick removes casualties. */
bool tick_field_damage(FieldDamage *damage, StoryCursor *story, FieldParty *party,
                       uint8_t *count, bool dialogueBusy);

bool prepare_solo_battle(FieldParty *party, BattleRules rules, uint8_t *count);
bool goku_recovery_due(const StoryCursor *story, const Encounter *fight);
bool recover_goku(FieldParty *party, const Encounter *fight);
bool prepare_reinforcements(StoryBattleState *state, FieldParty *party, uint8_t *count,
                            const uint8_t *order, unsigned size);
bool begin_reinforced_encounter(Encounter *battle, BattleRules rules, const FieldParty *party,
                                const StoryCursor *story, const Enemy *previous,
                                RandomStreams *rng);
bool train_story_reserves(StoryBattleState *state, FieldParty *party, BattleRules rules);
bool save_party_power(uint32_t powers[GROWTH_PATHS], const Hero heroes[ALLY_SLOTS]);
bool restore_party_power(Hero heroes[ALLY_SLOTS], const uint32_t powers[GROWTH_PATHS]);
bool load_story_opponent(Enemy *enemy, const StoryBattleState *state);
bool begin_sparring(Encounter *battle, BattleRules rules, const FieldParty *party,
                    const EnemyFormation *formation, const StoryBattleState *state,
                    const StoryCursor *story, RandomStreams *rng);
/* Keep slots intact for the recall after Nappa. Event 4 handles revival
 * through its script. King Kai’s training revives the leader here. */
bool finish_temporary_battle(Encounter *battle, FieldParty *party, const PlayerDeck *deck,
                             RandomStreams *rng, uint8_t phase);
bool apply_story_battle_state(StoryBattleState *state, FieldParty *party,
                              StoryCommand cue, uint8_t *count, const Enemy *opponent);

/* The guest occupies a slot outside the normal story party count. */
/* After combat or field damage, save the fallen and close only their
 * gaps. Active heroes must have valid growth paths. Returns losses. */
unsigned remove_fallen_heroes(FieldParty *party);
Hero cargo_guest(void);
bool cargo_can_return(const FieldParty *party, unsigned map, uint8_t storyFlags);
uint8_t story_party_count(const FieldParty *party);

/* Apply a recruitment, removal or training cue. */
bool apply_story_party(FieldParty *party, BattleRules rules, StoryCommand cue, uint8_t *count);

/* Start a normal field battle using the group selected by tick_field.
 * The opening roll can end it immediately with ENEMY_FLED.
 * Initialize the encounter to zero once, then reuse it after return_to_field. */
bool begin_field_encounter(Encounter *battle, BattleRules rules, const FieldParty *party,
                           const EnemyFormation *groups, size_t count, unsigned group,
                           RandomStreams *rng);

typedef enum { ESCAPE_UNAVAILABLE, ESCAPE_FAILED, ESCAPE_SUCCEEDED } EscapeResult;
/* Choose Run before committing any hero. Failure leaves the party at
 * the options menu with weaker cards. */
EscapeResult battle_escape(Encounter *battle, EscapeRule rule, RandomStreams *rng);

/* Victory or either side escaping. Preserve previously fallen heroes in the supplied field
 * party. The caller supplies the random streams and phase at the final deal. */
bool return_to_field(Encounter *battle, FieldParty *party, const PlayerDeck *deck,
                     RandomStreams *rng, uint8_t phase);

/* At NEED_CARDS, deal the enemies first. The host supplies the delay
 * in wait iterations before the player refill and the phase at refill.
 * Group 26 skips both the delay and refill while any cards remain. */
bool deal_next_round(Encounter *battle, const PlayerDeck *deck, RandomStreams *rng,
                     unsigned waits, uint8_t phase);
/* Finish an animated deal after deal_enemy_cards has run. */
bool finish_round_deal(Encounter *battle, const PlayerDeck *deck, RandomStreams *rng, uint8_t phase);
/* Alternatively supply a scripted hand and enemy cards. */
bool begin_round(Encounter *battle, const PlayerHand *hand, const BattleCard cards[ENEMY_SLOTS]);
/* Assign cards from a fresh command menu in descending power order.
 * Only a guest without a card needs a deck, random streams and phase. */
bool battle_auto(Encounter *battle, const PlayerDeck *deck, RandomStreams *rng, uint8_t phase);
/* Accept the low-Ki prompt to abandon a held charge and pick a new card. */
bool cancel_charge(Encounter *battle);
bool call_gohan(Encounter *battle);
typedef struct {
  Wish kind;
  unsigned slot, ticks;
  uint32_t power;
  uint16_t hp, ki;
} WishEffect;

/* A Scouter stays equipped between fights. The reading is local to
 * one battle and never changes enemy power or combat rolls. */
typedef struct { uint8_t card, remaining; } Scouter;
typedef struct {
  unsigned card, slot, nextSlot, pause;
  uint32_t power;
  bool complete, broken;
} ScouterScan;
Scouter equip_scouter(unsigned card);
bool begin_scan(ScouterScan *scan, Scouter *device, const EnemyParty *enemies);
void tick_scan(ScouterScan *scan, Scouter *device, const EnemyParty *enemies);

bool can_wish_level(const Encounter *battle, unsigned slot);
bool begin_wish(WishEffect *effect, Encounter *battle, Wish kind, unsigned hero);
bool tick_wish(WishEffect *effect, Encounter *battle);
bool can_play_launch(const Encounter *battle, unsigned slot);
bool play_launch(Encounter *battle, unsigned slot);
enum { PICCOLO_DELAY = 48 };
/* Rebuild the battle list, including restrictions on duplicate cards. */
bool refresh_battle_cards(SupportInventory *inventory, const Encounter *battle);
bool can_call_vegeta(const Encounter *battle);
bool call_vegeta(Encounter *battle);
bool can_use_tail(const Encounter *battle);
bool use_tail(Encounter *battle);
bool call_yajirobe(Encounter *battle, unsigned column);
bool play_piccolo_card(Encounter *battle, unsigned column);
bool play_grandpa_card(Encounter *battle, unsigned column);
bool can_raise_power(const Encounter *battle, unsigned card, unsigned slot);
uint32_t power_card_goal(unsigned card, uint32_t power);
bool begin_power_card(Encounter *battle, unsigned card, unsigned slot);
bool tick_power_card(Encounter *battle, unsigned slot);
unsigned raditz_grade(RaditzPhase phase, unsigned grade);
unsigned struggle_damage(uint16_t sample);
unsigned shared_damage(unsigned amount);
bool king_kai_training(unsigned group);
bool king_kai_duel(unsigned event, unsigned group);
bool gravity_group(unsigned group);
/* Returns zero when the landscape and card should select a basic attack. */
unsigned special_action(unsigned hero, bool tailOpening, const Accuracy *attack);
bool advance_ship_training(Hero *hero, const GrowthPath paths[GROWTH_PATHS]);
bool choose_gravity_card(Encounter *battle, unsigned index);
bool battle_confirm(Encounter *battle, unsigned cursor);
bool dende_command(const Encounter *battle);
bool can_heal_with_dende(const Encounter *battle);
bool cancel_dende(Encounter *battle);
bool tick_dende(Encounter *battle);
/* Optional preview after commands. The first turn also prepares orders
 * if needed. Repeating this call does not consume additional draws. */
bool prepare_round_moves(Encounter *battle, RandomStreams *rng);
/* Redraw one fighter's command after charging the previous action. */
bool prepare_repeat_move(Encounter *battle, Turn acting, RandomStreams *rng);
/* Resolve one target, power boost or charge. While moreTargets is true,
 * supply fresh samples for the same actor on the next call. On error, the
 * encounter, initiative seeds and output stay unchanged. */
bool play_turn(Encounter *battle, RandomStreams *rng, TurnInput input, TurnResult *result);
#endif
