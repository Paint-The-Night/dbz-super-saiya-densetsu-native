#ifndef ENGINE_SUPPORT_H
#define ENGINE_SUPPORT_H
#include "text.h"

/* Rev 1 inventory order. Some story versions share a display name. */
typedef enum {
  FULL_HP_CARD, HP_50_CARD, HP_25_CARD, FULL_KI_CARD,
  KI_10_CARD, CARD_KING_KAI, CARD_GRAND_ELDER, CARD_GRANDPA,
  FULL_RECOVERY_CARD, CARD_LAUNCH, MAX_ATTACK_CARD, MAX_DEFENSE_CARD,
  TECHNIQUE_CARD, REDRAW_CARD, CARD_SHENRON, CARD_PORUNGA,
  CARD_SCOUTER_A, CARD_SCOUTER_B, CARD_YAJIROBE, CARD_VEGETA,
  CARD_TAIL, CARD_BUBBLES, CARD_FLIGHT, CARD_DRAGON_RADAR,
  CARD_FROG, CARD_TURTLE, CARD_STORY_GOHAN, CARD_STORY_LAUNCH,
  CARD_GOKU, CARD_PICCOLO, CARD_SAIBAMAN, CARD_GOHAN,
  CARD_STORY_FROG, CARD_ONE_STAR, CARD_TWO_STAR, CARD_THREE_STAR,
  CARD_FOUR_STAR, CARD_FIVE_STAR, CARD_SIX_STAR, CARD_SEVEN_STAR,
  SUPPORT_TYPES
} SupportType;

enum {
  CARD_LOCKED = 1, CARD_GROUP = 2, CARD_PROTECTED = 4,
  CARD_HERO_TARGET = 8, CARD_HAND_TARGET = 16, CARD_STORY = 32,
  CARD_FIELD = 64, CARD_BATTLE = 128
};

enum { SUPPORT_CAPACITY = 24, INVENTORY_ROWS = 8, CARD_NAME_LENGTH = 8 };
typedef enum { WISH_HAND, WISH_LEVEL, WISH_ENEMIES, WISH_COUNT } Wish;
extern const uint8_t wish_flags[WISH_COUNT];
typedef struct { uint8_t type, attributes; } SupportCard;
typedef struct {
  SupportCard cards[SUPPORT_CAPACITY];
  unsigned count;
  uint8_t wishes[SUPPORT_CAPACITY]; /* Spent wishes, tracked separately for each Porunga. */
} SupportInventory;

static inline bool wish_available(const SupportInventory *bag, unsigned slot, Wish wish) {
  return slot < bag->count && bag->cards[slot].type == CARD_PORUNGA &&
         (unsigned)wish < WISH_COUNT && !(bag->wishes[slot] & wish_flags[wish]);
}

typedef struct {
  uint8_t glyphs[SUPPORT_TYPES][CARD_NAME_LENGTH];
  TextSpan names[SUPPORT_TYPES];
} CardNames;

/* Keep storage in place while the spans are in use. */
extern const char *const card_names[SUPPORT_TYPES];
bool encode_card_names(CardNames *storage);
bool draw_inventory_list(TextPage *page, const CardNames *names,
                         const SupportInventory *bag, unsigned slot);
static inline bool rescue_card(unsigned type) {
  return type <= KI_10_CARD || type == FULL_RECOVERY_CARD ||
         type == CARD_SHENRON || type == CARD_PORUNGA;
}

static inline bool affects_whole_hand(unsigned type) {
  return type == REDRAW_CARD || type == CARD_TURTLE;
}
static inline bool changes_hand(unsigned type) {
  return (type >= MAX_ATTACK_CARD && type <= REDRAW_CARD) ||
         type == CARD_TURTLE || type == CARD_GOKU;
}

extern const uint8_t support_attributes[SUPPORT_TYPES];
/* The current encounter can change permissions without changing the card. */
uint8_t support_traits(const uint8_t attributes[SUPPORT_TYPES], unsigned type, unsigned group);
uint8_t support_menu_traits(unsigned type, bool fighting, unsigned group);
bool refresh_card_permissions(SupportInventory *inventory, bool fighting, unsigned group);
enum { POWER_STEPS = 9 };
extern const uint16_t power_steps[POWER_STEPS];
extern const uint8_t support_prices[SUPPORT_TYPES];
bool draw_card_price(TextPage *page, const SupportInventory *cards, unsigned slot, unsigned x, unsigned y);
enum { TRAINING_MAPS = 32 };
extern const uint8_t training_sessions[TRAINING_MAPS];

enum { MERCHANT_COUNT = 34, STOCK_LISTS = 17 };
typedef struct { uint8_t building, list; } Merchant;
typedef struct { uint8_t types[SUPPORT_CAPACITY]; unsigned count; } StockList;
extern const Merchant merchants[MERCHANT_COUNT];
extern const StockList stock_lists[STOCK_LISTS];
#endif
