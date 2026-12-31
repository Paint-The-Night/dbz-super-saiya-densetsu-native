#include "shop.h"

bool load_card_shop(CardShop *shop, unsigned building) {
  for(unsigned i = 0; i < MERCHANT_COUNT; i++) {
    if(merchants[i].building != building) continue;
    if(merchants[i].list >= STOCK_LISTS) return false;
    const StockList *list = &stock_lists[merchants[i].list];
    if(!list->count || list->count > SUPPORT_CAPACITY) return false;
    CardShop result = {.stock.count=list->count};
    for(unsigned j = 0; j < SUPPORT_TYPES; j++) result.price[j] = support_prices[j];
    for(unsigned j = 0; j < list->count; j++) {
      unsigned type = list->types[j];
      if(type >= SUPPORT_TYPES) return false;
      result.stock.cards[j] = (SupportCard){type,support_attributes[type]};
    }
    *shop = result;
    return true;
  }
  return false;
}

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
  bag->wishes[bag->count] = 0;
  bag->cards[bag->count++] = card;
  return BOUGHT_CARD;
}

TradeResult sell_card(DialogueState *player, const CardShop *shop, unsigned slot) {
  SupportInventory *bag = player->inventory;
  if(!bag || bag->count > SUPPORT_CAPACITY || slot >= bag->count || player->balance >= 999)
    return TRADE_INVALID;
  SupportCard card = bag->cards[slot];
  if(card.type >= SUPPORT_TYPES) return TRADE_INVALID;
  if(card.attributes & CARD_PROTECTED) return PROTECTED_CARD;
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

bool draw_card_offer(TextPage *page, const TextSpan names[SUPPORT_TYPES],
                     const SupportInventory *inventory, unsigned slot) {
  if(!page || !names || !inventory || inventory->count > SUPPORT_CAPACITY) return false;
  /* As in CONFIRM_RESCUE, the original reads the first slot even
   * when the bag is empty. A cleared record displays Kami. */
  unsigned count = inventory->count ? inventory->count : 1;
  if(slot >= count) return false;
  unsigned start = slot/6*6;
  draw_text_box(page, 2, false);
  for(unsigned i = 0; i < 6 && start+i < count; i++) {
    unsigned id = inventory->cards[start+i].type;
    if(id >= SUPPORT_TYPES || !write_card_name(page, 8+9*(i%2), 4+2*(i/2), names[id]))
      return false;
  }
  if(start) page->tiles[2][15] = 0x2926;
  if(start+6 < inventory->count) page->tiles[9][15] = 0x2913;
  return true;
}

bool tick_card_offer(CardOffer *offer, SupportInventory *inventory, unsigned pressed,
                     unsigned frame, TextPage *page, const TextSpan names[SUPPORT_TYPES]) {
  if(!offer || !inventory || !page || offer->accepted ||
     inventory->count > SUPPORT_CAPACITY || (offer->slot && offer->slot >= inventory->count)) return false;
  offer->sound = CUE_SILENT;
  if(pressed & (1u<<PAD_A)) {
    unsigned type = inventory->cards[offer->slot].type;
    if(rescue_card(type)) {
      offer->sound = CUE_RESCUE;
      offer->accepted = !inventory->count || discard_support_card(inventory, offer->slot);
    } else offer->sound = CUE_CONFIRM;
    return true;
  }
  if(pressed & ((1u<<PAD_LEFT)|(1u<<PAD_RIGHT)|(1u<<PAD_UP)|(1u<<PAD_DOWN))) {
    unsigned slot = move_shop_cursor(offer->slot, inventory->count, pressed);
    if(!draw_card_offer(page, names, inventory, slot)) return false;
    offer->slot = slot;
    offer->sound = CUE_MOVE;
    frame = 0;
  }
  if(frame%8 == 0) {
    unsigned x = 7+9*(offer->slot%2), y = 4+2*(offer->slot%6/2);
    page->tiles[y][x] = frame&8 ? 0x2928 : 0x2927;
  }
  return true;
}
