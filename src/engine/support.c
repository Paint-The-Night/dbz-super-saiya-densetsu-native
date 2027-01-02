#include "support.h"
#include "names.h"
#include <string.h>

/* $01:A691 draws the pages in order without erasing a taller frame.
 * The exposed rows below a short page cannot receive the cursor. */
bool draw_inventory_list(TextPage *page, const CardNames *names,
                         const SupportInventory *bag, unsigned slot) {
  if(!page || !names || !bag || slot >= bag->count || bag->count > SUPPORT_CAPACITY) return false;
  for(unsigned start = 0; start <= slot; start += INVENTORY_ROWS) {
    unsigned rows = bag->count-start;
    if(rows > INVENTORY_ROWS) rows = INVENTORY_ROWS;
    if(!draw_menu_window(page,INVENTORY_WINDOW,rows)) return false;
    for(unsigned row = 0; row < rows; row++) {
      const SupportCard *card = &bag->cards[start+row];
      if(!card->attributes) break;
      if(card->type >= SUPPORT_TYPES ||
         !write_card_name(page,4,4+2*row,names->names[card->type])) return false;
    }
    if(start) page->tiles[2][4] = 0x2926;
    if(start+rows < bag->count) page->tiles[19][4] = 0x2913;
  }
  return true;
}

uint8_t support_traits(const uint8_t attributes[SUPPORT_TYPES], unsigned type, unsigned group) {
  if(type >= SUPPORT_TYPES) return CARD_LOCKED;
  if(type == CARD_STORY_GOHAN && group == 5) return CARD_BATTLE | CARD_PROTECTED;
  return attributes[type];
}

uint8_t support_menu_traits(unsigned type, bool fighting, unsigned group) {
  uint8_t traits = support_traits(support_attributes, type, group);
  unsigned usage = traits & (CARD_FIELD | CARD_BATTLE);
  if(usage == (fighting ? CARD_FIELD : CARD_BATTLE)) traits |= CARD_LOCKED;
  return traits;
}

/* $01:C535 rewrites permissions on field entry and when opening Cards.
 * A save can contain flags from another context. Preserve the order and
 * Porunga wish history while rebuilding the derived attributes. */
bool refresh_card_permissions(SupportInventory *inventory, bool fighting, unsigned group) {
  if(inventory->count > SUPPORT_CAPACITY) return false;
  for(unsigned i = 0; i < inventory->count; i++)
    if(inventory->cards[i].type >= SUPPORT_TYPES) return false;
  for(unsigned i = 0; i < inventory->count; i++) {
    SupportCard *card = &inventory->cards[i];
    card->attributes = support_menu_traits(card->type,fighting,group);
  }
  return true;
}

const char *const card_names[SUPPORT_TYPES] = {
  [FULL_HP_CARD] = "かみさま",
  [HP_50_CARD] = "かめせんにん",
  [HP_25_CARD] = "ブルマ",
  [FULL_KI_CARD] = "ミスターポポ",
  [KI_10_CARD] = "プーアル",
  [CARD_KING_KAI] = "カイオウさま",
  [CARD_GRAND_ELDER] = "さいちょうろう",
  [CARD_GRANDPA] = "じいちゃん",
  [FULL_RECOVERY_CARD] = "カリンさま",
  [CARD_LAUNCH] = "ランチ",
  [MAX_ATTACK_CARD] = "エンマだいおう",
  [MAX_DEFENSE_CARD] = "うらないババ",
  [TECHNIQUE_CARD] = "チチ",
  [REDRAW_CARD] = "ウーロン",
  [CARD_SHENRON] = "シェンロン",
  [CARD_PORUNGA] = "ポルンガ",
  [CARD_SCOUTER_A] = "スカウターＡ",
  [CARD_SCOUTER_B] = "スカウターＢ",
  [CARD_YAJIROBE] = "ヤジロベー",
  [CARD_VEGETA] = "ベジータ",
  [CARD_TAIL] = "シッポとつき",
  [CARD_BUBBLES] = "バブルス",
  [CARD_FLIGHT] = "ぶくうじゅつ",
  [CARD_DRAGON_RADAR] = "ドラゴンレーダ",
  [CARD_FROG] = "カエル",
  [CARD_TURTLE] = "ウミガメ",
  [CARD_STORY_GOHAN] = "ゴハン",
  [CARD_STORY_LAUNCH] = "ランチ",
  [CARD_GOKU] = "ゴクウ",
  [CARD_PICCOLO] = "ピッコロ",
  [CARD_SAIBAMAN] = "サイバイマン",
  [CARD_GOHAN] = "ゴハン",
  [CARD_STORY_FROG] = "カエル",
  [CARD_ONE_STAR] = "１しんちゅう",
  [CARD_TWO_STAR] = "２しんちゅう",
  [CARD_THREE_STAR] = "３しんちゅう",
  [CARD_FOUR_STAR] = "４しんちゅう",
  [CARD_FIVE_STAR] = "５しんちゅう",
  [CARD_SIX_STAR] = "６しんちゅう",
  [CARD_SEVEN_STAR] = "７しんちゅう",
};

bool encode_card_names(CardNames *storage) {
  if(!storage) return false;
  for(unsigned i = 0; i < SUPPORT_TYPES; i++)
    if(!encode_name(&storage->names[i], storage->glyphs[i], CARD_NAME_LENGTH, card_names[i]))
      return false;
  return true;
}

const uint8_t support_attributes[SUPPORT_TYPES] = {
  [FULL_HP_CARD] = CARD_BATTLE | CARD_FIELD | CARD_HERO_TARGET,
  [HP_50_CARD] = CARD_BATTLE | CARD_FIELD | CARD_HERO_TARGET,
  [HP_25_CARD] = CARD_BATTLE | CARD_FIELD | CARD_HERO_TARGET,
  [FULL_KI_CARD] = CARD_BATTLE | CARD_FIELD | CARD_HERO_TARGET,
  [KI_10_CARD] = CARD_BATTLE | CARD_FIELD | CARD_HERO_TARGET,
  [CARD_KING_KAI] = CARD_BATTLE | CARD_HERO_TARGET,
  [CARD_GRAND_ELDER] = CARD_BATTLE | CARD_HERO_TARGET,
  [CARD_GRANDPA] = CARD_BATTLE,
  [FULL_RECOVERY_CARD] = CARD_BATTLE | CARD_FIELD | CARD_HERO_TARGET,
  [CARD_LAUNCH] = CARD_BATTLE | CARD_HERO_TARGET,
  [MAX_ATTACK_CARD] = CARD_BATTLE | CARD_FIELD | CARD_HAND_TARGET,
  [MAX_DEFENSE_CARD] = CARD_BATTLE | CARD_FIELD | CARD_HAND_TARGET,
  [TECHNIQUE_CARD] = CARD_BATTLE | CARD_FIELD | CARD_HAND_TARGET,
  [REDRAW_CARD] = CARD_BATTLE | CARD_FIELD | CARD_HAND_TARGET,
  [CARD_SHENRON] = CARD_BATTLE | CARD_FIELD | CARD_HERO_TARGET | CARD_GROUP,
  [CARD_PORUNGA] = CARD_BATTLE | CARD_HAND_TARGET | CARD_GROUP,
  [CARD_SCOUTER_A] = CARD_FIELD,
  [CARD_SCOUTER_B] = CARD_FIELD,
  [CARD_YAJIROBE] = CARD_BATTLE,
  [CARD_VEGETA] = CARD_BATTLE,
  [CARD_TAIL] = CARD_BATTLE,
  [CARD_BUBBLES] = CARD_FIELD,
  [CARD_FLIGHT] = CARD_FIELD,
  [CARD_DRAGON_RADAR] = CARD_FIELD | CARD_PROTECTED,
  [CARD_FROG] = CARD_BATTLE | CARD_PROTECTED | CARD_LOCKED,
  [CARD_TURTLE] = CARD_BATTLE | CARD_FIELD | CARD_HAND_TARGET | CARD_GROUP,
  [CARD_STORY_GOHAN] = CARD_STORY | CARD_PROTECTED | CARD_LOCKED,
  [CARD_STORY_LAUNCH] = CARD_BATTLE | CARD_PROTECTED,
  [CARD_GOKU] = CARD_BATTLE | CARD_HAND_TARGET,
  [CARD_PICCOLO] = CARD_BATTLE,
  [CARD_SAIBAMAN] = CARD_FIELD | CARD_LOCKED,
  [CARD_GOHAN] = CARD_FIELD | CARD_PROTECTED,
  [CARD_STORY_FROG] = CARD_STORY | CARD_PROTECTED | CARD_LOCKED,
  [CARD_ONE_STAR] = CARD_STORY | CARD_PROTECTED | CARD_LOCKED,
  [CARD_TWO_STAR] = CARD_STORY | CARD_PROTECTED | CARD_LOCKED,
  [CARD_THREE_STAR] = CARD_STORY | CARD_PROTECTED | CARD_LOCKED,
  [CARD_FOUR_STAR] = CARD_STORY | CARD_PROTECTED | CARD_LOCKED,
  [CARD_FIVE_STAR] = CARD_STORY | CARD_PROTECTED | CARD_LOCKED,
  [CARD_SIX_STAR] = CARD_STORY | CARD_PROTECTED | CARD_LOCKED,
  [CARD_SEVEN_STAR] = CARD_STORY | CARD_PROTECTED | CARD_LOCKED,
};

const uint8_t wish_flags[WISH_COUNT] = {0x80,0x40,0x20};
/* $01:CACB. The price uses two rows of tiles, with flipped halves for
 * symmetrical digits. Story cards have their own symbol instead. */
bool draw_card_price(TextPage *page, const SupportInventory *cards, unsigned slot, unsigned x, unsigned y) {
  if(!page || !cards || cards->count > SUPPORT_CAPACITY || slot >= cards->count ||
     x > TEXT_COLUMNS-4 || y > TEXT_ROWS-2) return false;
  unsigned type = cards->cards[slot].type;
  if(type >= SUPPORT_TYPES) return false;
  unsigned price = support_prices[type];
  /* The badge shows remaining wish points. Shops still pay the catalog price. */
  if(type == CARD_PORUNGA) {
    price = 0;
    for(unsigned i = 0; i < WISH_COUNT; i++)
      if(wish_available(cards,slot,i)) price += 50;
  }
  uint16_t badge[] = {0x3560,0x3561,0x3562,0x7560,0xb560,0xb561,0xb562,0x3573};
  if(price == 255) {
    static const uint16_t special[] = {0x2d17,0x2121,0x2122,0x2c95,0x2ca2,0x2123,0x2124,0x2d18};
    memcpy(badge,special,sizeof badge);
  } else {
    for(int i = 2; i >= 0 && (i == 2 || price); i--, price /= 10) {
      unsigned digit = price%10;
      badge[i] = i == 0 ? 0x356c+digit : digit ? 0x3563+digit : 0x3562;
      badge[i+4] = digit == 0 || digit == 6 ? 0xb562 : digit == 8 ? 0xb56b : badge[i]+16;
    }
  }
  for(unsigned i = 0; i < 8; i++) page->tiles[y+i/4][x+i%4] = badge[i];
  return true;
}

const uint16_t power_steps[POWER_STEPS] = {5,22,88,333,777,3333,7777,33333,44444};

const uint8_t support_prices[SUPPORT_TYPES] = {
  [FULL_HP_CARD] = 10,  [HP_50_CARD] = 6,
  [HP_25_CARD] = 3,  [FULL_KI_CARD] = 10,
  [KI_10_CARD] = 4,  [CARD_KING_KAI] = 15,
  [CARD_GRAND_ELDER] = 30,  [CARD_GRANDPA] = 18,
  [FULL_RECOVERY_CARD] = 20,  [CARD_LAUNCH] = 15,
  [MAX_ATTACK_CARD] = 13,  [MAX_DEFENSE_CARD] = 15,
  [TECHNIQUE_CARD] = 14,  [REDRAW_CARD] = 4,
  [CARD_SHENRON] = 60,  [CARD_PORUNGA] = 150,
  [CARD_SCOUTER_A] = 10,  [CARD_SCOUTER_B] = 20,
  [CARD_YAJIROBE] = 5,  [CARD_VEGETA] = 40,
  [CARD_TAIL] = 80,  [CARD_BUBBLES] = 10,
  [CARD_FLIGHT] = 15,  [CARD_DRAGON_RADAR] = 255,
  [CARD_FROG] = 255,  [CARD_TURTLE] = 6,
  [CARD_STORY_GOHAN] = 255,  [CARD_STORY_LAUNCH] = 15,
  [CARD_GOKU] = 40,  [CARD_PICCOLO] = 20,
  [CARD_SAIBAMAN] = 10,  [CARD_GOHAN] = 40,
  [CARD_STORY_FROG] = 255,  [CARD_ONE_STAR] = 255,
  [CARD_TWO_STAR] = 255,  [CARD_THREE_STAR] = 255,
  [CARD_FOUR_STAR] = 255,  [CARD_FIVE_STAR] = 255,
  [CARD_SIX_STAR] = 255,  [CARD_SEVEN_STAR] = 255,
};

const uint8_t training_sessions[TRAINING_MAPS] = {
  [0]=10, [5]=10, [9]=9, [11]=10, [16]=12, [22]=12, [24]=15
};

const Merchant merchants[MERCHANT_COUNT] = {
  {7,0}, {9,1}, {16,2}, {18,3}, {23,4}, {25,5},
  {33,6}, {47,7}, {49,8}, {56,9}, {57,10}, {61,11},
  {66,7}, {68,8}, {75,9}, {76,10}, {80,11}, {85,7},
  {87,8}, {94,9}, {95,10}, {99,11}, {104,12}, {108,13},
  {112,14}, {113,15}, {122,12}, {126,13}, {130,14}, {131,16},
  {140,12}, {144,13}, {148,14}, {149,16},
};

/* Entries appear in the order displayed in the shop. */
#define STOCK(...) {{__VA_ARGS__}, sizeof((uint8_t[]){__VA_ARGS__})}
const StockList stock_lists[STOCK_LISTS] = {
  [0] = STOCK(FULL_HP_CARD, HP_50_CARD, HP_25_CARD, FULL_KI_CARD,
               KI_10_CARD, CARD_SHENRON, REDRAW_CARD, MAX_DEFENSE_CARD,
               CARD_FLIGHT, CARD_TURTLE),
  [1] = STOCK(HP_50_CARD, HP_25_CARD, KI_10_CARD, FULL_RECOVERY_CARD,
               REDRAW_CARD, MAX_ATTACK_CARD, MAX_DEFENSE_CARD, CARD_BUBBLES,
               CARD_FLIGHT, CARD_TURTLE, CARD_PICCOLO),
  [2] = STOCK(HP_50_CARD, HP_25_CARD, KI_10_CARD, FULL_RECOVERY_CARD,
               REDRAW_CARD, TECHNIQUE_CARD, CARD_GRANDPA, CARD_FLIGHT,
               CARD_LAUNCH),
  [3] = STOCK(FULL_HP_CARD, HP_50_CARD, HP_25_CARD, FULL_KI_CARD,
               KI_10_CARD, CARD_SHENRON, REDRAW_CARD, MAX_ATTACK_CARD,
               MAX_DEFENSE_CARD, CARD_FLIGHT),
  [4] = STOCK(HP_25_CARD, FULL_KI_CARD, KI_10_CARD, FULL_RECOVERY_CARD,
               REDRAW_CARD, MAX_ATTACK_CARD, CARD_GRANDPA, CARD_FLIGHT,
               CARD_SCOUTER_A, CARD_LAUNCH),
  [5] = STOCK(HP_50_CARD, HP_25_CARD, KI_10_CARD, CARD_KING_KAI,
               REDRAW_CARD, MAX_DEFENSE_CARD, CARD_FLIGHT, CARD_TURTLE),
  [6] = STOCK(FULL_HP_CARD, HP_50_CARD, HP_25_CARD, KI_10_CARD,
               CARD_SHENRON, REDRAW_CARD, MAX_DEFENSE_CARD, TECHNIQUE_CARD,
               CARD_BUBBLES, CARD_FLIGHT),
  [7] = STOCK(HP_50_CARD, HP_25_CARD, KI_10_CARD, REDRAW_CARD,
               MAX_ATTACK_CARD, MAX_DEFENSE_CARD, TECHNIQUE_CARD, CARD_FLIGHT,
               CARD_LAUNCH),
  [8] = STOCK(FULL_HP_CARD, HP_50_CARD, HP_25_CARD, KI_10_CARD,
               REDRAW_CARD, MAX_DEFENSE_CARD, CARD_FLIGHT, CARD_TURTLE),
  [9] = STOCK(HP_50_CARD, HP_25_CARD, FULL_KI_CARD, KI_10_CARD,
               CARD_KING_KAI, REDRAW_CARD, MAX_DEFENSE_CARD, CARD_FLIGHT),
  [10] = STOCK(FULL_HP_CARD, HP_50_CARD, HP_25_CARD, FULL_KI_CARD,
               KI_10_CARD, CARD_SHENRON, REDRAW_CARD, CARD_BUBBLES,
               CARD_FLIGHT, CARD_SCOUTER_B),
  [11] = STOCK(HP_50_CARD, HP_25_CARD, KI_10_CARD, FULL_RECOVERY_CARD,
               REDRAW_CARD, MAX_ATTACK_CARD, CARD_GRANDPA, CARD_FLIGHT,
               CARD_SCOUTER_A, CARD_LAUNCH),
  [12] = STOCK(HP_50_CARD, HP_25_CARD, KI_10_CARD, CARD_GRAND_ELDER,
               FULL_RECOVERY_CARD, REDRAW_CARD, MAX_DEFENSE_CARD, CARD_FLIGHT,
               CARD_SCOUTER_A, CARD_TURTLE, CARD_GOKU),
  [13] = STOCK(HP_50_CARD, HP_25_CARD, KI_10_CARD, CARD_KING_KAI,
               CARD_SHENRON, REDRAW_CARD, MAX_ATTACK_CARD, MAX_DEFENSE_CARD,
               TECHNIQUE_CARD, CARD_FLIGHT, CARD_PICCOLO),
  [14] = STOCK(HP_50_CARD, HP_25_CARD, KI_10_CARD, FULL_RECOVERY_CARD,
               REDRAW_CARD, MAX_ATTACK_CARD, MAX_DEFENSE_CARD, TECHNIQUE_CARD,
               CARD_FLIGHT, CARD_LAUNCH),
  [15] = STOCK(FULL_HP_CARD, HP_50_CARD, HP_25_CARD, FULL_KI_CARD,
               KI_10_CARD, REDRAW_CARD, CARD_GRANDPA, CARD_FLIGHT,
               CARD_SCOUTER_A, CARD_SCOUTER_B, CARD_LAUNCH),
  [16] = STOCK(FULL_HP_CARD, HP_50_CARD, HP_25_CARD, FULL_KI_CARD,
               KI_10_CARD, REDRAW_CARD, CARD_FLIGHT, CARD_SCOUTER_A,
               CARD_SCOUTER_B, CARD_LAUNCH),
};
#undef STOCK
