#ifndef ENGINE_SHOP_H
#define ENGINE_SHOP_H
#include "dialogue.h"

typedef struct {
  SupportInventory stock;
  uint8_t price[SUPPORT_TYPES];
} CardShop;

/* Result values are the merchant's follow-up scripts. */
typedef enum {
  TRADE_INVALID = 0, SOLD_CARD = 70, SOLD_LAST_CARD = 27,
  BOUGHT_CARD = 81, NOT_ENOUGH_CREDITS = 82, NO_CARD_SPACE = 83,
  PROTECTED_CARD = 85
} TradeResult;

TradeResult buy_card(DialogueState *player, const CardShop *shop, unsigned slot);
TradeResult sell_card(DialogueState *player, const CardShop *shop, unsigned slot);
/* Absolute index in pages of six cards, two columns per row. */
unsigned move_shop_cursor(unsigned slot, unsigned count, unsigned pressed);
/* Three glyphs for the $F8 insert in the purchase receipt. */
void shop_price_digits(uint8_t digits[3], uint8_t price);
#endif
