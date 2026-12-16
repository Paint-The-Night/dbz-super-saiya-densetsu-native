#include "shop.h"

TradeResult buy_card(DialogueState *player, const CardShop *shop, unsigned slot) {
  SupportInventory *bag = player->inventory;
  if(!bag || bag->count > SUPPORT_CAPACITY || shop->stock.count > SUPPORT_CAPACITY ||
     slot >= shop->stock.count) return TRADE_INVALID;
  SupportCard card = shop->stock.cards[slot];
  if(card.type >= SUPPORT_TYPES) return TRADE_INVALID;
  if(bag->count == SUPPORT_CAPACITY) return NO_CARD_SPACE;
  unsigned price = shop->price[card.type];
  if(player->balance < price) return NOT_ENOUGH_CREDITS;
  player->balance -= price;
  bag->cards[bag->count++] = card;
  return BOUGHT_CARD;
}

TradeResult sell_card(DialogueState *player, const CardShop *shop, unsigned slot) {
  SupportInventory *bag = player->inventory;
  if(!bag || bag->count > SUPPORT_CAPACITY || slot >= bag->count || player->balance >= 999)
    return TRADE_INVALID;
  SupportCard card = bag->cards[slot];
  if(card.type >= SUPPORT_TYPES) return TRADE_INVALID;
  if(card.attributes & 4) return PROTECTED_CARD;
  unsigned total = player->balance + shop->price[card.type];
  player->balance = total > 999 ? 999 : total;
  discard_support_card(bag, slot);
  return bag->count ? SOLD_CARD : SOLD_LAST_CARD;
}

unsigned move_shop_cursor(unsigned slot, unsigned count, unsigned pressed) {
  if(slot >= count || count > SUPPORT_CAPACITY) return slot;
  if(pressed & ((1u<<PAD_LEFT) | (1u<<PAD_RIGHT)))
    return (slot ^ 1u) < count ? slot ^ 1u : slot;
  if(pressed & (1u<<PAD_DOWN)) {
    if(slot+2 < count) return slot+2;
    /* Stay on the page at its bottom edge. Within the page the
     * cursor slides left into an incomplete last row. */
    if(slot%6 < 4 || (slot/2+1)*2 < count) return count-1;
  } else if(pressed & (1u<<PAD_UP)) {
    if(slot < 2) return slot;
    return slot-2;
  }
  return slot;
}

void shop_price_digits(uint8_t digits[3], uint8_t price) {
  digits[0] = 0x80 + price/100;
  digits[1] = 0x80 + price/10%10;
  digits[2] = 0x80 + price%10;
}
