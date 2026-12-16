#include "support.h"
#include <string.h>

static const char *const japanese_names[SUPPORT_TYPES] = {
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

/* The inventory font uses a different byte for the scouter A than the
 * normal alphabet. Each source character here is three bytes in UTF-8. */
static const struct { char kana[4]; uint8_t code; } alphabet[] = {
  {"い",0x05}, {"う",0x06}, {"お",0x08}, {"か",0x09}, {"き",0x0a}, {"く",0x0b},
  {"さ",0x0e}, {"し",0x0f}, {"せ",0x11}, {"ち",0x14}, {"つ",0x15}, {"と",0x17},
  {"な",0x18}, {"に",0x19}, {"ま",0x22}, {"み",0x23}, {"め",0x25}, {"ら",0x2a},
  {"ろ",0x2e}, {"ん",0x31}, {"ゃ",0x38}, {"ゅ",0x39}, {"ょ",0x3a}, {"ー",0x43},
  {"ア",0x44}, {"イ",0x45}, {"ウ",0x46}, {"エ",0x47}, {"オ",0x48}, {"カ",0x49},
  {"ク",0x4b}, {"コ",0x4d}, {"サ",0x4e}, {"シ",0x4f}, {"ス",0x50}, {"タ",0x53},
  {"チ",0x54}, {"ハ",0x5d}, {"マ",0x62}, {"ミ",0x63}, {"メ",0x65}, {"ヤ",0x67},
  {"ラ",0x6a}, {"リ",0x6b}, {"ル",0x6c}, {"レ",0x6d}, {"ロ",0x6e}, {"ン",0x71},
  {"ェ",0x75}, {"ッ",0x77}, {"１",0x81}, {"２",0x82}, {"３",0x83}, {"４",0x84},
  {"５",0x85}, {"６",0x86}, {"７",0x87}, {"Ｂ",0x8c}, {"じ",0xa6}, {"だ",0xaa},
  {"ぶ",0xb6}, {"ガ",0xb9}, {"ゴ",0xbd}, {"ジ",0xbf}, {"ダ",0xc3}, {"ド",0xc7},
  {"バ",0xcd}, {"ブ",0xcf}, {"ベ",0xd0}, {"ピ",0xd8}, {"プ",0xd9}, {"ポ",0xdb},
  {"Ａ",0xe8},
};

bool encode_card_names(CardNames *storage) {
  if(!storage) return false;
  for(unsigned i = 0; i < SUPPORT_TYPES; i++) {
    const char *name = japanese_names[i];
    if(!name) return false;
    size_t bytes = strlen(name);
    if(!bytes || bytes%3 || bytes > 3*CARD_NAME_LENGTH) return false;
    for(size_t j = 0; j < bytes/3; j++) {
      unsigned k = 0;
      while(k < sizeof alphabet/sizeof *alphabet && memcmp(name+3*j, alphabet[k].kana, 3)) k++;
      if(k == sizeof alphabet/sizeof *alphabet) return false;
      storage->glyphs[i][j] = alphabet[k].code;
    }
    storage->names[i] = (TextSpan){storage->glyphs[i],bytes/3};
  }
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
