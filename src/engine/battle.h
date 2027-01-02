#ifndef ENGINE_BATTLE_H
#define ENGINE_BATTLE_H
#include "random.h"
#include "support.h"
#include <stdbool.h>
#include <stddef.h>

enum { ENEMY_SLOTS = 5, EMPTY_ENEMY = 255, CARD_WEIGHTS = 32, SUIT_WEIGHTS = 16 };

enum { SPRITE_SLOTS = 3, SHAPE_SIDE = 9, EMPTY_TILE = 255, MAX_ENEMY_TILES = 63 };

/* During Body Change the message names follow the people while
 * portraits, sprites and techniques follow the bodies. */
typedef struct {
  bool exchanged;
  unsigned actor, target;
} BattleNames;

enum { ACCUSE_FRIEZA = 285, REMEMBER_ALLIES, NO_FORGIVENESS, SHOUT_FRIEZA, SUPER_SAIYAN };
typedef struct {
  unsigned line, first, second;
  uint8_t remaining;
} AwakeningSpeech;

/* Sprite positions are pixel centers. Background positions are tile origins. */
typedef struct { uint8_t x, y; } EnemyPosition;
typedef struct {
  uint8_t width, height, tiles[SHAPE_SIDE * SHAPE_SIDE];
} EnemyShape;
typedef struct { int8_t x, y; uint8_t tile; } EnemyPiece;
typedef struct {
  unsigned count;
  EnemyPiece pieces[MAX_ENEMY_TILES];
} EnemySprite;

typedef struct {
  unsigned count;
  uint16_t colors[16];
  uint8_t pixels[64][8][8];
} EnemyArt;

typedef struct { uint8_t type[ENEMY_SLOTS]; } EnemyFormation;
typedef struct { uint8_t attack, defense, suit; } BattleCard;

enum { MAX_MOVES = 9, MOVE_CYCLE = 6, KI_COST_COUNT = 72 };
typedef struct {
  uint8_t id, parameter, strength, kiCost;
} BattleMove;
/* Optional parameters for family lookups outside the selectable list.
 * Custom move sets can leave this table unset. */
typedef struct {
  uint8_t parameter, strength;
  bool available;
} MoveParameters;
typedef struct {
  MoveParameters families[256];
  MoveParameters extraTiers[2];
} MoveExtras;

typedef struct {
  unsigned count;
  BattleMove entries[MAX_MOVES];
  uint8_t cycle[MOVE_CYCLE];
  const MoveExtras *extras;
} MoveList;

bool can_use_technique(const MoveList *moves, uint16_t ki);

enum {
  HAND_SIZE = 5,
  REDRAW_INTERVAL = 16,
  REDRAW_DEAL_TICK = (HAND_SIZE+1)*REDRAW_INTERVAL
};
typedef struct { uint8_t ranks[CARD_WEIGHTS]; } PlayerDeck;
typedef struct {
  BattleCard cards[HAND_SIZE];
  unsigned count;
} PlayerHand;

PlayerDeck standard_player_deck(void);
BattleCard draw_player_card(const PlayerDeck *deck, RandomStreams *rng, uint8_t phase);
void refill_hand(PlayerHand *hand, const PlayerDeck *deck, RandomStreams *rng, uint8_t phase);

typedef struct {
  unsigned type, slot, elapsed;
} HandChange;

bool can_change_hand(const PlayerHand *hand, unsigned type, unsigned slot);
bool hand_card_hidden(const HandChange *change, unsigned slot);
/* Call once per update after confirming a valid target. Return true after
 * the reveal delay, when the support item can be removed. */
bool tick_hand_change(HandChange *change, PlayerHand *hand, const PlayerDeck *deck,
                      RandomStreams *rng, uint8_t phase);

bool play_card(PlayerHand *hand, unsigned index, BattleCard *played);

typedef enum {
  ANY_SUIT, RARE_FIVE, FAVOR_FIVE, AVOID_OWN, FAVOR_OWN, OWN_OR_FIVE
} SuitRule;

typedef struct {
  uint8_t attack[CARD_WEIGHTS], defense[CARD_WEIGHTS], suits[SUIT_WEIGHTS];
  SuitRule rule;
} CardProfile;

typedef enum {
  TARGET_RANDOM, TARGET_FRONT, TARGET_HIGH_HP, TARGET_LOW_HP,
  TARGET_STRONGEST, TARGET_WEAKEST, TARGET_LEADER, TARGET_FORM_NINE,
  TARGET_STRONGER
} TargetRule;

typedef enum {
  NO_REPEAT, SINGLE_ACTION, REPEAT_ON_ODD, REPEAT_ALWAYS,
  REPEAT_UP_TO_THREE, REPEAT_ON_HIGH, ACTION_RATES
} ActionRate;

typedef enum {
  RETREAT_UNUSED, RETREAT_COUNTER_THREE, RETREAT_HP_FOUR, RETREAT_HP_TEN,
  RETREAT_NO_KI, RETREAT_VEGETA, RETREAT_POWER, RETREAT_AFTER_ALLY, RETREAT_NEVER
} RetreatRule;

typedef struct { RetreatRule first, second; } RetreatProfile;

typedef struct {
  ActionRate actionRate;
  uint8_t identity;
  TargetRule targeting[2];
  uint8_t school, level;
  uint16_t hp, ki;
  uint32_t power;
  uint8_t defense, rating;
  uint32_t experience;
  bool noSchoolBonus;
  CardProfile cards;
  EnemyPosition positions[ENEMY_SLOTS];
  EnemyPosition anchor;
  EnemyShape shape;
  RetreatProfile retreat;
} EnemyType;

typedef struct {
  bool present;
  uint8_t type, level, school, defense, rating;
  uint16_t hp, maxHp, ki, maxKi;
  uint32_t power;
  BattleCard card;
  EnemyPosition position;
} Enemy;

typedef struct {
  Enemy slots[ENEMY_SLOTS];
  unsigned count, layout;
} EnemyParty;

typedef struct {
  const EnemyType *types;
  size_t typeCount;
  uint16_t variation[8];
} EnemyCatalog;

/* Vacated slots retain their type for subsequent card draws. Zero-initialize
 * a fresh party, or reuse the existing one for a new encounter. */
bool can_inspect_enemies(const EnemyParty *party);
void arrange_enemies(EnemyParty *party, const EnemyFormation *formation);
bool initialize_enemies(EnemyParty *party, const EnemyCatalog *catalog, RandomStreams *rng);
BattleCard draw_enemy_card(const EnemyType *type, RandomStreams *rng);
bool deal_enemy_cards(EnemyParty *party, const EnemyCatalog *catalog, RandomStreams *rng);

bool position_enemies(EnemyParty *party, const EnemyCatalog *catalog);
typedef enum { ORIGINAL_POSE, SUBSTITUTE_ZERO, SUBSTITUTE_ONE } EnemyAppearance;
/* Special scenes replace only the first displayed type. Combat IDs stay intact. */
bool make_enemy_lineup(EnemyParty *display, const EnemyParty *party,
                       const EnemyCatalog *catalog, EnemyAppearance appearance);

/* First three slots use centered sprite pieces. The last two use backgrounds.
 * A missing shape or an oversized sprite returns false. */
bool compose_enemy(const EnemyShape *shape, EnemySprite *sprite);

enum { BACKDROP_SIDE = 32 };
typedef struct { uint16_t tiles[BACKDROP_SIDE][BACKDROP_SIDE]; } EnemyBackdrop;
/* Draw the last two slots as priority tiles, preserving transparent cells. */
bool paint_enemy(EnemyBackdrop *backdrop, const EnemyShape *shape,
                 EnemyPosition origin, unsigned slot);

/* Build a normal encounter from the selected field group. */
bool prepare_enemy_party(EnemyParty *party, const EnemyFormation *formation,
                         const EnemyCatalog *catalog, RandomStreams *rng);

enum { ALLY_SLOTS = 9 };
typedef struct {
  uint32_t power[ALLY_SLOTS];
  unsigned count;
} Combatants;

/* A rare opening catches the enemy off guard. A successful power
 * comparison makes the enemy flee before the party chooses commands. */
typedef enum { STANDARD_OPENING, RARE_OPENING, POWER_OPENING } BattleOpening;
typedef enum { OPTION_FIGHT, OPTION_CARDS, OPTION_RUN, OPTION_MENU } BattleOption;
BattleOption cycle_battle_option(BattleOption current, bool up, bool escapeLocked);
/* Apply a failed escape to a full hand. True when Run is now unavailable. */
bool weaken_hand(PlayerHand *hand);

typedef enum { ESCAPE_NORMAL, ESCAPE_BLOCKED, ESCAPE_GUARANTEED } EscapeRule;

/* Empty or oversized teams return the division-by-zero sentinel 0xffffff. */
uint32_t average_power(const Combatants *team);
BattleOpening roll_opening(uint32_t allies, uint32_t enemies, bool enabled,
                           bool allowPower, RandomStreams *rng);
/* Resolve the player's escape choice. Script overrides take precedence. */
bool roll_escape(uint32_t allies, uint32_t enemies, BattleOpening opening,
                 EscapeRule rule, RandomStreams *rng);
enum { BATTLE_WIDTH = 256, BATTLE_HEIGHT = 224 };
typedef struct { uint16_t color[BATTLE_HEIGHT][BATTLE_WIDTH]; } BattleImage;
/* Overlay the initial standing poses onto a caller-provided BGR555 image. */
bool draw_enemy_party(BattleImage *image, const EnemyParty *party,
                      const EnemyCatalog *catalog, const EnemyArt art[ENEMY_SLOTS]);
#endif
