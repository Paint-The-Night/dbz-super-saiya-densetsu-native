#include "sprites.h"
#include "profiles.h"
#include <string.h>

/* Number of rolls producing ranks 1 through 8, in draw order. */
static const uint8_t frequencies[RANK_SETS][8] = {
  [RANK_NORMAL] = {3, 4, 5, 6, 5, 4, 3, 2},
  [RANK_LOW] = {10, 10, 8, 4, 0, 0, 0, 0},
  [RANK_HIGH] = {1, 1, 1, 4, 6, 6, 6, 7},
  [RANK_UNIFORM] = {4, 4, 4, 4, 4, 4, 4, 4},
  [RANK_EXTREMES] = {8, 6, 2, 0, 0, 2, 7, 7},
};

bool enemy_ranks(RankSet set, uint8_t ranks[CARD_WEIGHTS]) {
  if((unsigned)set >= RANK_SETS) return false;
  unsigned roll = 0;
  for(unsigned rank = 1; rank <= 8; rank++) {
    unsigned count = frequencies[set][rank-1];
    if(count > CARD_WEIGHTS-roll) return false;
    for(unsigned n = 0; n < count; n++) ranks[roll++] = rank;
  }
  return roll == CARD_WEIGHTS;
}

const uint8_t enemy_suits[SUIT_WEIGHTS] = {0,1,2,3,4,5,6, 0,1,2,3,4,5,6, 1,3};

/* Attack ranks, defense ranks, suit rule, then two targeting choices.
 * The default flags preserve the distinct cartridge encodings for
 * ordinary cards and random targeting. */
const BattleProfile battle_profiles[REV1_ENEMIES] = {
  [F_GOKU] = {.defaultCards=true, .first=TARGET_STRONGEST, .second=TARGET_RANDOM},
  [F_PICCOLO] = {.defaultCards=true, .first=TARGET_FRONT, .second=TARGET_FRONT},
  [F_RADITZ] = {RANK_NORMAL, RANK_HIGH, ANY_SUIT, TARGET_RANDOM, TARGET_RANDOM},
  [F_KAIWAREMAN] = {RANK_LOW, RANK_LOW, RARE_FIVE, TARGET_RANDOM, TARGET_RANDOM},
  [F_KYUKONMAN] = {RANK_NORMAL, RANK_LOW, ANY_SUIT, TARGET_FRONT, TARGET_RANDOM},
  [F_COPYMAN] = {RANK_UNIFORM, RANK_UNIFORM, ANY_SUIT, TARGET_RANDOM, TARGET_RANDOM},
  [F_SAIBAMAN] = {.defaultCards=true, .first=TARGET_FRONT, .second=TARGET_RANDOM},
  [F_TENNENMAN] = {RANK_EXTREMES, RANK_NORMAL, ANY_SUIT, TARGET_STRONGEST, TARGET_RANDOM},
  [F_JINKOMAN] = {RANK_NORMAL, RANK_NORMAL, FAVOR_FIVE, TARGET_FRONT, TARGET_RANDOM},
  [F_GOHAN] = {.defaultCards=true, .first=TARGET_RANDOM, .second=TARGET_RANDOM},
  [F_KRILLIN] = {.defaultCards=true, .first=TARGET_FRONT, .second=TARGET_RANDOM},
  [F_TIEN] = {.defaultCards=true, .first=TARGET_FRONT, .second=TARGET_RANDOM},
  [F_YAMCHA] = {.defaultCards=true, .first=TARGET_HIGH_HP, .second=TARGET_RANDOM},
  [F_CHIAOTZU] = {.defaultCards=true, .first=TARGET_RANDOM, .second=TARGET_RANDOM},
  [F_NAPPA] = {RANK_LOW, RANK_HIGH, ANY_SUIT, TARGET_RANDOM, TARGET_RANDOM},
  [F_VEGETA] = {RANK_NORMAL, RANK_NORMAL, RARE_FIVE, TARGET_FORM_NINE, TARGET_FORM_NINE},
  [F_GOHAN16] = {.defaultCards=true, .first=TARGET_RANDOM, .second=TARGET_RANDOM},
  [F_VEGETA17] = {.defaultCards=true, .first=TARGET_HIGH_HP, .second=TARGET_HIGH_HP},
  [F_APPULE] = {RANK_NORMAL, RANK_NORMAL, AVOID_OWN, TARGET_FRONT, TARGET_RANDOM},
  [F_LEMON] = {RANK_UNIFORM, RANK_EXTREMES, ANY_SUIT, TARGET_HIGH_HP, TARGET_RANDOM},
  [F_ORLEN] = {RANK_HIGH, RANK_LOW, ANY_SUIT, TARGET_RANDOM, TARGET_RANDOM},
  [F_BANAN] = {RANK_NORMAL, RANK_NORMAL, RARE_FIVE, TARGET_LOW_HP, TARGET_RANDOM},
  [F_GUREPPU] = {.defaultCards=true, .first=TARGET_STRONGEST, .second=TARGET_RANDOM},
  [F_PEACH] = {RANK_NORMAL, RANK_NORMAL, RARE_FIVE, TARGET_FRONT, TARGET_RANDOM},
  [F_CUI] = {RANK_HIGH, RANK_NORMAL, RARE_FIVE, TARGET_STRONGEST, TARGET_RANDOM},
  [F_GURIN] = {RANK_NORMAL, RANK_NORMAL, FAVOR_FIVE, TARGET_STRONGEST, TARGET_RANDOM},
  [F_STROCK] = {RANK_UNIFORM, RANK_UNIFORM, ANY_SUIT, TARGET_STRONGEST, TARGET_RANDOM},
  [F_DODORIA] = {RANK_NORMAL, RANK_HIGH, RARE_FIVE, TARGET_RANDOM, TARGET_RANDOM},
  [F_GOMAN] = {RANK_NORMAL, RANK_NORMAL, FAVOR_FIVE, TARGET_FRONT, TARGET_RANDOM},
  [F_APRICO] = {RANK_EXTREMES, RANK_LOW, ANY_SUIT, TARGET_HIGH_HP, TARGET_RANDOM},
  [F_ZARBON] = {RANK_NORMAL, RANK_NORMAL, RARE_FIVE, TARGET_FRONT, TARGET_RANDOM},
  [F_ZARBONCHANGED] = {RANK_UNIFORM, RANK_HIGH, RARE_FIVE, TARGET_HIGH_HP, TARGET_RANDOM},
  [F_AVOCADO] = {RANK_NORMAL, RANK_EXTREMES, ANY_SUIT, TARGET_FRONT, TARGET_RANDOM},
  [F_MANDARIN] = {RANK_NORMAL, RANK_NORMAL, FAVOR_OWN, TARGET_STRONGEST, TARGET_RANDOM},
  [F_NAIL] = {.defaultCards=true, .first=TARGET_STRONGEST, .second=TARGET_RANDOM},
  [F_TSUMURI] = {.defaultCards=true, .first=TARGET_FRONT, .second=TARGET_RANDOM},
  [F_MAIMA] = {.defaultCards=true, .first=TARGET_HIGH_HP, .second=TARGET_RANDOM},
  [F_GULDO] = {RANK_NORMAL, RANK_NORMAL, FAVOR_FIVE, TARGET_FRONT, TARGET_RANDOM},
  [F_ZERA] = {RANK_HIGH, RANK_NORMAL, ANY_SUIT, TARGET_WEAKEST, TARGET_RANDOM},
  [F_PURIN] = {RANK_NORMAL, RANK_LOW, FAVOR_FIVE, TARGET_FRONT, TARGET_RANDOM},
  [F_RECOOME] = {RANK_UNIFORM, RANK_HIGH, RARE_FIVE, TARGET_RANDOM, TARGET_RANDOM},
  [F_AASU] = {RANK_UNIFORM, RANK_NORMAL, FAVOR_OWN, TARGET_LOW_HP, TARGET_RANDOM},
  [F_SOFUTO] = {RANK_EXTREMES, RANK_EXTREMES, FAVOR_FIVE, TARGET_FRONT, TARGET_RANDOM},
  [F_BURTER] = {RANK_NORMAL, RANK_NORMAL, RARE_FIVE, TARGET_HIGH_HP, TARGET_RANDOM},
  [F_MARIGAN] = {RANK_NORMAL, RANK_LOW, FAVOR_FIVE, TARGET_RANDOM, TARGET_RANDOM},
  [F_JAN] = {RANK_NORMAL, RANK_LOW, FAVOR_OWN, TARGET_FRONT, TARGET_RANDOM},
  [F_JEICE] = {RANK_NORMAL, RANK_NORMAL, FAVOR_FIVE, TARGET_STRONGEST, TARGET_RANDOM},
  [F_PANIRA] = {.defaultCards=true, .first=TARGET_RANDOM, .second=TARGET_RANDOM},
  [F_MUSU] = {RANK_NORMAL, RANK_NORMAL, FAVOR_FIVE, TARGET_STRONGEST, TARGET_RANDOM},
  [F_GINYU] = {RANK_HIGH, RANK_NORMAL, OWN_OR_FIVE, TARGET_STRONGER, TARGET_STRONGER},
  [F_MIRUGA] = {RANK_NORMAL, RANK_NORMAL, FAVOR_FIVE, TARGET_HIGH_HP, TARGET_RANDOM},
  [F_RAKUTO] = {RANK_UNIFORM, RANK_NORMAL, ANY_SUIT, TARGET_RANDOM, TARGET_RANDOM},
  [F_KINGKAI] = {.defaultCards=true, .first=TARGET_RANDOM, .second=TARGET_RANDOM},
  [F_FRIEZA1] = {.defaultCards=true, .first=TARGET_FRONT, .second=TARGET_RANDOM},
  [F_FRIEZA2] = {RANK_NORMAL, RANK_NORMAL, RARE_FIVE, TARGET_FRONT, TARGET_RANDOM},
  [F_FRIEZA3] = {RANK_NORMAL, RANK_NORMAL, RARE_FIVE, TARGET_STRONGEST, TARGET_RANDOM},
  [F_FRIEZA4] = {RANK_NORMAL, RANK_NORMAL, RARE_FIVE, TARGET_FORM_NINE, TARGET_FORM_NINE},
  [F_GOKU57] = {.defaultCards=true, .first=TARGET_FRONT, .second=TARGET_RANDOM},
  [F_GOKU58] = {.defaultCards=true, .first=TARGET_FRONT, .second=TARGET_RANDOM},
  [F_GOKU59] = {.defaultCards=true, .first=TARGET_FRONT, .second=TARGET_RANDOM},
  [F_GOKU60] = {.defaultCards=true, .defaultTargets=true},
  [F_PICCOLO61] = {.defaultCards=true, .first=TARGET_FRONT, .second=TARGET_FRONT},
  [F_PICCOLO62] = {.defaultCards=true, .first=TARGET_FRONT, .second=TARGET_FRONT},
  [F_GOHAN63] = {.defaultCards=true, .first=TARGET_RANDOM, .second=TARGET_RANDOM},
  [F_KRILLIN64] = {RANK_NORMAL, RANK_NORMAL, RARE_FIVE, TARGET_FORM_NINE, TARGET_FORM_NINE},
  [F_KRILLIN65] = {.defaultCards=true, .first=TARGET_FRONT, .second=TARGET_RANDOM},
  [F_GOHAN66] = {.defaultCards=true, .first=TARGET_RANDOM, .second=TARGET_RANDOM},
  [F_KRILLIN67] = {.defaultCards=true, .first=TARGET_FRONT, .second=TARGET_RANDOM},
  [F_TIEN68] = {.defaultCards=true, .first=TARGET_FRONT, .second=TARGET_RANDOM},
  [F_YAMCHA69] = {.defaultCards=true, .first=TARGET_HIGH_HP, .second=TARGET_RANDOM},
  [F_CHIAOTZU70] = {.defaultCards=true, .first=TARGET_RANDOM, .second=TARGET_RANDOM},
  [F_TIEN71] = {.defaultCards=true, .first=TARGET_FRONT, .second=TARGET_RANDOM},
  [F_YAMCHA72] = {.defaultCards=true, .first=TARGET_HIGH_HP, .second=TARGET_RANDOM},
  [F_CHIAOTZU73] = {.defaultCards=true, .first=TARGET_RANDOM, .second=TARGET_RANDOM},
  [F_VEGETA74] = {.defaultCards=true, .first=TARGET_LOW_HP, .second=TARGET_RANDOM},
  [F_VEGETA75] = {.defaultCards=true, .first=TARGET_LOW_HP, .second=TARGET_RANDOM},
  [F_GOHAN76] = {.defaultCards=true, .first=TARGET_RANDOM, .second=TARGET_RANDOM},
  [F_GOHAN77] = {.defaultCards=true, .first=TARGET_RANDOM, .second=TARGET_RANDOM},
  [F_FRIEZA78] = {RANK_LOW, RANK_NORMAL, AVOID_OWN, TARGET_RANDOM, TARGET_RANDOM},
  [F_VEGETA79] = {.defaultCards=true, .first=TARGET_HIGH_HP, .second=TARGET_HIGH_HP},
  [F_VEGETA80] = {RANK_NORMAL, RANK_NORMAL, OWN_OR_FIVE, TARGET_LOW_HP, TARGET_RANDOM},
  [F_RADITZ81] = {RANK_NORMAL, RANK_HIGH, ANY_SUIT, TARGET_RANDOM, TARGET_RANDOM},
  [F_UNKNOWN82] = {RANK_NORMAL, RANK_HIGH, ANY_SUIT, .defaultTargets=true},
  [F_YAJIROBE] = {RANK_HIGH, RANK_NORMAL, ANY_SUIT, TARGET_RANDOM, TARGET_RANDOM},
  [F_CARGO] = {.defaultCards=true, .defaultTargets=true},
  [F_GRAVITY1] = {RANK_LOW, RANK_LOW, ANY_SUIT, .defaultTargets=true},
  [F_GRAVITY2] = {RANK_LOW, RANK_LOW, ANY_SUIT, .defaultTargets=true},
  [F_GRAVITY3] = {RANK_LOW, RANK_LOW, ANY_SUIT, .defaultTargets=true},
  [F_GRAVITY4] = {RANK_LOW, RANK_LOW, ANY_SUIT, .defaultTargets=true},
  [F_GRAVITY5] = {RANK_LOW, RANK_LOW, ANY_SUIT, .defaultTargets=true},
  [F_GRAVITY6] = {RANK_LOW, RANK_LOW, ANY_SUIT, .defaultTargets=true},
  [F_GRAVITY7] = {RANK_LOW, RANK_LOW, ANY_SUIT, .defaultTargets=true},
  [F_GRAVITY8] = {RANK_LOW, RANK_LOW, ANY_SUIT, .defaultTargets=true},
  [F_GRAVITY9] = {RANK_LOW, RANK_LOW, ANY_SUIT, .defaultTargets=true},
  [F_GRAVITY10] = {RANK_LOW, RANK_LOW, ANY_SUIT, .defaultTargets=true},
  [F_GRAVITY11] = {RANK_LOW, RANK_LOW, ANY_SUIT, .defaultTargets=true},
  [F_RADITZ96] = {RANK_NORMAL, RANK_NORMAL, FAVOR_OWN, TARGET_LEADER, TARGET_LEADER},
  [F_DENDE] = {.defaultCards=true, .defaultTargets=true},
  [F_GINYU98] = {RANK_HIGH, RANK_LOW, OWN_OR_FIVE, TARGET_STRONGER, TARGET_STRONGER},
  [F_FRIEZA99] = {.defaultCards=true, .first=TARGET_RANDOM, .second=TARGET_RANDOM},
  [F_FRIEZA100] = {RANK_LOW, RANK_LOW, AVOID_OWN, TARGET_RANDOM, TARGET_RANDOM},
  [F_PICCOLO101] = {.defaultCards=true, .first=TARGET_RANDOM, .second=TARGET_RANDOM},
  [F_GOHAN102] = {.defaultCards=true, .first=TARGET_RANDOM, .second=TARGET_RANDOM},
  [F_NAIL103] = {.defaultCards=true, .first=TARGET_STRONGEST, .second=TARGET_RANDOM},
  [F_FRIEZA104] = {RANK_NORMAL, RANK_NORMAL, RARE_FIVE, TARGET_RANDOM, TARGET_RANDOM},
};

/* Alternate forms use the base identity for targeting and school checks. */
unsigned base_identity(unsigned id) {
  switch(id) {
    case F_GOKU57: case F_GOKU58: case F_GOKU59: case F_GOKU60:
      return F_GOKU;
    case F_PICCOLO61: case F_PICCOLO62:
      return F_PICCOLO;
    case F_RADITZ81: case F_UNKNOWN82:
      return F_RADITZ;
    case F_GOHAN16: case F_GOHAN63: case F_GOHAN66: case F_GOHAN76: case F_GOHAN77:
      return F_GOHAN;
    case F_KRILLIN65: case F_KRILLIN67:
      return F_KRILLIN;
    case F_TIEN68: case F_TIEN71:
      return F_TIEN;
    case F_YAMCHA69: case F_YAMCHA72:
      return F_YAMCHA;
    case F_CHIAOTZU70: case F_CHIAOTZU73:
      return F_CHIAOTZU;
    case F_VEGETA17: case F_KRILLIN64: case F_VEGETA74: case F_VEGETA75: case F_VEGETA79: case F_VEGETA80:
      return F_VEGETA;
    case F_FRIEZA78: case F_FRIEZA99:
      return F_FRIEZA1;
    case F_FRIEZA100:
      return F_FRIEZA3;
    case F_FRIEZA104:
      return F_FRIEZA4;
    default: return id;
  }
}

/* $0D:8269 packs two action rates per byte. Forms with the same
 * identity can have different rates when fighting as enemies. */
static ActionRate action_rate(unsigned id) {
  switch(id) {
    case F_RADITZ: case F_NAPPA: case F_CUI: case F_STROCK: case F_ZARBON:
    case F_GULDO: case F_RECOOME: case F_SOFUTO: case F_MARIGAN: case F_JAN:
    case F_MIRUGA: case F_RAKUTO: case F_FRIEZA1: case F_FRIEZA99: case F_FRIEZA100:
      return REPEAT_ON_ODD;
    case F_VEGETA: case F_VEGETA17: case F_DODORIA: case F_ZARBONCHANGED:
    case F_FRIEZA2: case F_FRIEZA3: case F_KRILLIN64: case F_VEGETA79:
      return REPEAT_ALWAYS;
    case F_BURTER: case F_JEICE: case F_GINYU: case F_FRIEZA4: case F_VEGETA75:
    case F_GINYU98: case F_FRIEZA104:
      return REPEAT_UP_TO_THREE;
    case F_VEGETA80:
      return REPEAT_ON_HIGH;
    default:
      return SINGLE_ACTION;
  }
}

bool great_ape_form(unsigned id) {
  return id == F_GOHAN16 || id == F_VEGETA17 || id == F_GOHAN76 ||
         id == F_GOHAN77 || id == F_VEGETA79;
}

/* Both unused records and explicit stay orders return immediately. */
#define STAY {RETREAT_NEVER, RETREAT_NEVER}
static const RetreatProfile retreat_profiles[REV1_ENEMIES] = {
  [F_GOKU] = STAY,
  [F_PICCOLO] = STAY,
  [F_RADITZ] = STAY,
  [F_KAIWAREMAN] = STAY,
  [F_KYUKONMAN] = STAY,
  [F_COPYMAN] = {RETREAT_NO_KI, RETREAT_NO_KI},
  [F_SAIBAMAN] = STAY,
  [F_TENNENMAN] = STAY,
  [F_JINKOMAN] = STAY,
  [F_GOHAN] = STAY,
  [F_KRILLIN] = STAY,
  [F_TIEN] = STAY,
  [F_YAMCHA] = STAY,
  [F_CHIAOTZU] = STAY,
  [F_NAPPA] = STAY,
  [F_VEGETA] = STAY,
  [F_GOHAN16] = STAY,
  [F_VEGETA17] = STAY,
  [F_APPULE] = {RETREAT_VEGETA, RETREAT_COUNTER_THREE},
  [F_LEMON] = {RETREAT_VEGETA, RETREAT_HP_TEN},
  [F_ORLEN] = {RETREAT_POWER, RETREAT_VEGETA},
  [F_BANAN] = {RETREAT_VEGETA, RETREAT_COUNTER_THREE},
  [F_GUREPPU] = {RETREAT_VEGETA, RETREAT_VEGETA},
  [F_PEACH] = {RETREAT_VEGETA, RETREAT_HP_TEN},
  [F_CUI] = STAY,
  [F_GURIN] = {RETREAT_HP_FOUR, RETREAT_HP_FOUR},
  [F_STROCK] = {RETREAT_NO_KI, RETREAT_NO_KI},
  [F_DODORIA] = STAY,
  [F_GOMAN] = {RETREAT_HP_TEN, RETREAT_HP_TEN},
  [F_APRICO] = {RETREAT_POWER, RETREAT_POWER},
  [F_ZARBON] = STAY,
  [F_ZARBONCHANGED] = STAY,
  [F_AVOCADO] = {RETREAT_AFTER_ALLY, RETREAT_AFTER_ALLY},
  [F_MANDARIN] = {RETREAT_HP_FOUR, RETREAT_HP_FOUR},
  [F_NAIL] = STAY,
  [F_TSUMURI] = STAY,
  [F_MAIMA] = STAY,
  [F_GULDO] = STAY,
  [F_ZERA] = {RETREAT_NO_KI, RETREAT_HP_TEN},
  [F_PURIN] = {RETREAT_NO_KI, RETREAT_HP_TEN},
  [F_RECOOME] = STAY,
  [F_AASU] = STAY,
  [F_SOFUTO] = STAY,
  [F_BURTER] = STAY,
  [F_MARIGAN] = STAY,
  [F_JAN] = {RETREAT_AFTER_ALLY, RETREAT_AFTER_ALLY},
  [F_JEICE] = STAY,
  [F_PANIRA] = STAY,
  [F_MUSU] = STAY,
  [F_GINYU] = STAY,
  [F_MIRUGA] = STAY,
  [F_RAKUTO] = STAY,
  [F_KINGKAI] = STAY,
  [F_FRIEZA1] = STAY,
  [F_FRIEZA2] = STAY,
  [F_FRIEZA3] = STAY,
  [F_FRIEZA4] = STAY,
  [F_GOKU57] = STAY,
  [F_GOKU58] = STAY,
  [F_GOKU59] = STAY,
  [F_GOKU60] = {RETREAT_UNUSED, RETREAT_UNUSED},
  [F_PICCOLO61] = STAY,
  [F_PICCOLO62] = STAY,
  [F_GOHAN63] = STAY,
  [F_KRILLIN64] = STAY,
  [F_KRILLIN65] = STAY,
  [F_GOHAN66] = STAY,
  [F_KRILLIN67] = STAY,
  [F_TIEN68] = STAY,
  [F_YAMCHA69] = STAY,
  [F_CHIAOTZU70] = STAY,
  [F_TIEN71] = STAY,
  [F_YAMCHA72] = STAY,
  [F_CHIAOTZU73] = STAY,
  [F_VEGETA74] = STAY,
  [F_VEGETA75] = STAY,
  [F_GOHAN76] = STAY,
  [F_GOHAN77] = STAY,
  [F_FRIEZA78] = STAY,
  [F_VEGETA79] = STAY,
  [F_VEGETA80] = STAY,
  [F_RADITZ81] = STAY,
  [F_UNKNOWN82] = {RETREAT_UNUSED, RETREAT_UNUSED},
  [F_YAJIROBE] = {RETREAT_UNUSED, RETREAT_UNUSED},
  [F_CARGO] = {RETREAT_UNUSED, RETREAT_UNUSED},
  [F_GRAVITY1] = STAY,
  [F_GRAVITY2] = STAY,
  [F_GRAVITY3] = STAY,
  [F_GRAVITY4] = STAY,
  [F_GRAVITY5] = STAY,
  [F_GRAVITY6] = STAY,
  [F_GRAVITY7] = STAY,
  [F_GRAVITY8] = STAY,
  [F_GRAVITY9] = STAY,
  [F_GRAVITY10] = STAY,
  [F_GRAVITY11] = STAY,
  [F_RADITZ96] = STAY,
  [F_DENDE] = {RETREAT_UNUSED, RETREAT_UNUSED},
  [F_GINYU98] = STAY,
  [F_FRIEZA99] = STAY,
  [F_FRIEZA100] = STAY,
  [F_PICCOLO101] = STAY,
  [F_GOHAN102] = STAY,
  [F_NAIL103] = STAY,
  [F_FRIEZA104] = STAY,
};
#undef STAY

bool standard_fighter(EnemyType *out, unsigned id) {
  if(!out || id >= REV1_ENEMIES) return false;
  const FighterStats *stats = &fighter_stats[id];
  const BattleProfile *profile = &battle_profiles[id];
  const FighterLayout *layout = &fighter_layouts[id];
  if(layout->size >= SIZE_CLASSES) return false;
  EnemyType result = {
    .retreat=retreat_profiles[id],
    .actionRate=action_rate(id), .identity=base_identity(id), .targeting={profile->first, profile->second},
    .school=stats->school, .level=stats->level, .hp=stats->hp, .power=stats->power,
    .ki=stats->ki, .defense=stats->defense, .rating=stats->rating,
    .experience=stats->experience, .anchor=layout->anchor,
    .noSchoolBonus=great_ape_form(id)
  };
  if(fighter_sprites[id].shape >= SHAPE_COUNT) return false;
  result.shape = fighter_shapes[fighter_sprites[id].shape];
  result.cards.rule = profile->suit;
  if(!enemy_ranks(profile->attack, result.cards.attack) ||
     !enemy_ranks(profile->defense, result.cards.defense)) return false;
  memcpy(result.cards.suits, enemy_suits, sizeof enemy_suits);
  memcpy(result.positions, battle_positions[layout->size], sizeof result.positions);
  *out = result;
  return true;
}

/* First three positions are in pixels, last two in background tiles. */
const EnemyPosition battle_positions[SIZE_CLASSES][ENEMY_SLOTS] = {
  [0] = {{128,152}, {88,144}, {168,144}, {3,10}, {21,10}},
  [1] = {{128,152}, {0,0}, {0,0}, {0,0}, {0,0}},
  [2] = {{128,152}, {88,144}, {168,144}, {3,11}, {22,11}},
  [3] = {{128,152}, {88,144}, {168,144}, {3,11}, {22,11}},
  [4] = {{128,152}, {88,144}, {168,144}, {4,11}, {24,11}},
  [5] = {{128,152}, {0,0}, {0,0}, {0,0}, {0,0}},
  [6] = {{128,152}, {88,144}, {168,144}, {4,13}, {23,13}},
  [7] = {{128,152}, {88,144}, {168,144}, {4,13}, {23,13}},
  [8] = {{128,152}, {0,0}, {0,0}, {0,0}, {0,0}},
};

/* $01:FA55. Unlike the center slots, outer fighters are painted
 * into the scenery. Their foot positions use a separate pixel grid. */
const EnemyPosition outer_feet[ENEMY_SLOTS-SPRITE_SLOTS][SIZE_CLASSES-1] = {
  {{52,112},{0,0},{52,112},{50,112},{50,114},{0,0},{52,122},{48,120}},
  {{204,112},{0,0},{204,112},{202,112},{210,114},{0,0},{204,122},{200,120}}
};

bool formation_shadow(FormationShadow *out, const Enemy *enemy, unsigned slot) {
  if(!out || !enemy || !enemy->present || enemy->type >= REV1_ENEMIES || slot >= ENEMY_SLOTS)
    return false;
  const FighterLayout *layout = &fighter_layouts[enemy->type];
  if(layout->size == SIZE_CLASSES-1) return false; /* Large single-fighter scene. */
  unsigned width = layout->shadowTiles;
  if(slot < SPRITE_SLOTS) {
    /* Round to the nearest column. Odd widths have an extra tile on the right. */
    out->left = ((enemy->position.x+4)/8 - (int)width/2)*8;
    out->top = enemy->position.y/8*8;
  } else {
    EnemyPosition feet = outer_feet[slot-SPRITE_SLOTS][layout->size];
    out->left = feet.x + (int8_t)layout->anchor.x - (int)width*4;
    out->top = feet.y + layout->anchor.y - 4 + 1; /* OAM Y precedes the first visible row. */
  }
  out->tiles = width;
  return true;
}

const FighterLayout fighter_layouts[REV1_ENEMIES] = {
  [F_GOKU] = {3, {4,22}, 7},
  [F_PICCOLO] = {3, {4,22}, 7},
  [F_RADITZ] = {3, {4,22}, 6},
  [F_KAIWAREMAN] = {7, {4,14}, 4},
  [F_KYUKONMAN] = {7, {4,14}, 4},
  [F_COPYMAN] = {7, {4,14}, 4},
  [F_SAIBAMAN] = {7, {4,14}, 4},
  [F_TENNENMAN] = {7, {4,14}, 4},
  [F_JINKOMAN] = {7, {4,14}, 4},
  [F_GOHAN] = {7, {0,10}, 4},
  [F_KRILLIN] = {7, {0,14}, 4},
  [F_TIEN] = {3, {4,22}, 7},
  [F_YAMCHA] = {3, {4,22}, 7},
  [F_CHIAOTZU] = {7, {0,10}, 4},
  [F_NAPPA] = {2, {2,26}, 7},
  [F_VEGETA] = {4, {4,22}, 4},
  [F_GOHAN16] = {8, {0,16}, 4},
  [F_VEGETA17] = {8, {0,16}, 4},
  [F_APPULE] = {4, {2,18}, 5},
  [F_LEMON] = {4, {2,18}, 5},
  [F_ORLEN] = {4, {2,18}, 5},
  [F_BANAN] = {3, {4,18}, 6},
  [F_GUREPPU] = {3, {4,18}, 6},
  [F_PEACH] = {3, {4,18}, 6},
  [F_CUI] = {4, {2,18}, 5},
  [F_GURIN] = {4, {2,18}, 5},
  [F_STROCK] = {4, {2,18}, 5},
  [F_DODORIA] = {3, {4,24}, 6},
  [F_GOMAN] = {3, {4,24}, 6},
  [F_APRICO] = {3, {4,24}, 6},
  [F_ZARBON] = {3, {4,22}, 6},
  [F_ZARBONCHANGED] = {3, {4,22}, 6},
  [F_AVOCADO] = {3, {4,22}, 6},
  [F_MANDARIN] = {3, {4,22}, 6},
  [F_NAIL] = {3, {4,22}, 7},
  [F_TSUMURI] = {3, {4,22}, 7},
  [F_MAIMA] = {3, {4,22}, 7},
  [F_GULDO] = {6, {5,15}, 4},
  [F_ZERA] = {6, {5,15}, 4},
  [F_PURIN] = {6, {5,15}, 4},
  [F_RECOOME] = {0, {2,30}, 8},
  [F_AASU] = {0, {2,30}, 8},
  [F_SOFUTO] = {0, {2,30}, 8},
  [F_BURTER] = {0, {2,22}, 8},
  [F_MARIGAN] = {0, {2,22}, 8},
  [F_JAN] = {0, {2,22}, 8},
  [F_JEICE] = {4, {252,24}, 5},
  [F_PANIRA] = {4, {252,24}, 5},
  [F_MUSU] = {4, {252,24}, 5},
  [F_GINYU] = {2, {2,26}, 7},
  [F_MIRUGA] = {2, {2,26}, 7},
  [F_RAKUTO] = {2, {2,26}, 7},
  [F_KINGKAI] = {6, {8,22}, 4},
  [F_FRIEZA1] = {6, {4,16}, 4},
  [F_FRIEZA2] = {1, {4,26}, 7},
  [F_FRIEZA3] = {1, {2,26}, 7},
  [F_FRIEZA4] = {5, {4,20}, 5},
  [F_GOKU57] = {3, {4,22}, 7},
  [F_GOKU58] = {3, {4,22}, 7},
  [F_GOKU59] = {3, {4,22}, 7},
  [F_GOKU60] = {3, {4,22}, 7},
  [F_PICCOLO61] = {3, {4,22}, 7},
  [F_PICCOLO62] = {3, {4,22}, 7},
  [F_GOHAN63] = {7, {0,10}, 4},
  [F_KRILLIN64] = {7, {0,14}, 4},
  [F_KRILLIN65] = {7, {0,14}, 4},
  [F_GOHAN66] = {7, {0,10}, 4},
  [F_KRILLIN67] = {7, {0,14}, 4},
  [F_TIEN68] = {3, {4,22}, 7},
  [F_YAMCHA69] = {3, {4,22}, 7},
  [F_CHIAOTZU70] = {7, {0,10}, 4},
  [F_TIEN71] = {3, {4,22}, 7},
  [F_YAMCHA72] = {3, {4,22}, 7},
  [F_CHIAOTZU73] = {7, {0,10}, 4},
  [F_VEGETA74] = {4, {4,22}, 4},
  [F_VEGETA75] = {4, {4,22}, 4},
  [F_GOHAN76] = {8, {0,16}, 4},
  [F_GOHAN77] = {8, {0,16}, 4},
  [F_FRIEZA78] = {6, {4,16}, 4},
  [F_VEGETA79] = {8, {0,16}, 4},
  [F_VEGETA80] = {4, {4,22}, 4},
  [F_RADITZ81] = {3, {4,22}, 6},
  [F_UNKNOWN82] = {3, {4,22}, 6},
  [F_YAJIROBE] = {0, {0,0}, 4},
  [F_CARGO] = {0, {0,0}, 4},
  [F_GRAVITY1] = {0, {0,0}, 4},
  [F_GRAVITY2] = {0, {0,0}, 4},
  [F_GRAVITY3] = {0, {0,0}, 4},
  [F_GRAVITY4] = {0, {0,0}, 4},
  [F_GRAVITY5] = {0, {0,0}, 4},
  [F_GRAVITY6] = {0, {0,0}, 4},
  [F_GRAVITY7] = {0, {0,0}, 4},
  [F_GRAVITY8] = {0, {0,0}, 4},
  [F_GRAVITY9] = {0, {0,0}, 4},
  [F_GRAVITY10] = {0, {0,0}, 4},
  [F_GRAVITY11] = {0, {0,0}, 4},
  [F_RADITZ96] = {3, {4,22}, 6},
  [F_DENDE] = {0, {0,0}, 4},
  [F_GINYU98] = {3, {4,22}, 7},
  [F_FRIEZA99] = {6, {4,16}, 4},
  [F_FRIEZA100] = {1, {2,26}, 7},
  [F_PICCOLO101] = {3, {4,22}, 7},
  [F_GOHAN102] = {7, {0,10}, 4},
  [F_NAIL103] = {3, {4,22}, 7},
  [F_FRIEZA104] = {5, {4,20}, 5},
};

/* Move 51 adds factor / 2 times base power. Columns follow attack rank.
 * The first row also applies to levels below 11. */
const PowerBoostTable standard_boosts = {.factors={
  /* Lv 11 */ { 1,  1,  1,  2,  2,  2,  3,  3},
  /* Lv 12 */ { 1,  1,  1,  2,  2,  2,  3,  3},
  /* Lv 13 */ { 1,  1,  1,  2,  2,  2,  3,  4},
  /* Lv 14 */ { 1,  1,  2,  2,  2,  3,  3,  4},
  /* Lv 15 */ { 1,  2,  2,  2,  3,  3,  3,  4},
  /* Lv 16 */ { 2,  2,  2,  3,  3,  3,  4,  4},
  /* Lv 17 */ { 2,  2,  2,  3,  3,  3,  4,  5},
  /* Lv 18 */ { 2,  2,  3,  3,  3,  4,  4,  5},
  /* Lv 19 */ { 2,  3,  3,  3,  4,  4,  5,  5},
  /* Lv 20 */ { 3,  3,  3,  4,  4,  4,  5,  5},
  /* Lv 21 */ { 3,  3,  3,  4,  4,  4,  5,  6},
  /* Lv 22 */ { 3,  3,  4,  4,  4,  5,  5,  6},
  /* Lv 23 */ { 3,  4,  4,  4,  5,  5,  6,  6},
  /* Lv 24 */ { 4,  4,  4,  5,  5,  5,  6,  6},
  /* Lv 25 */ { 4,  4,  5,  5,  5,  6,  6,  7},
  /* Lv 26 */ { 4,  5,  5,  5,  6,  6,  7,  7},
  /* Lv 27 */ { 5,  5,  5,  6,  6,  6,  7,  7},
  /* Lv 28 */ { 5,  5,  6,  6,  6,  7,  7,  8},
  /* Lv 29 */ { 5,  6,  6,  6,  7,  7,  8,  8},
  /* Lv 30 */ { 6,  6,  6,  7,  7,  7,  8,  8},
  /* Lv 31 */ { 6,  6,  7,  7,  7,  8,  8,  9},
  /* Lv 32 */ { 6,  7,  7,  7,  8,  8,  9,  9},
  /* Lv 33 */ { 7,  7,  7,  8,  8,  8,  9,  9},
  /* Lv 34 */ { 7,  7,  8,  8,  8,  9,  9, 10},
  /* Lv 35 */ { 7,  8,  8,  8,  9,  9, 10, 10},
  /* Lv 36 */ { 8,  8,  8,  9,  9,  9, 10, 10},
  /* Lv 37 */ { 8,  8,  9,  9,  9, 10, 10, 11},
  /* Lv 38 */ { 8,  9,  9,  9, 10, 10, 11, 11},
  /* Lv 39 */ { 9,  9,  9, 10, 10, 11, 11, 12},
  /* Lv 40 */ { 9,  9, 10, 10, 11, 11, 12, 13},
  /* Lv 41 */ { 9, 10, 10, 11, 11, 12, 13, 14},
  /* Lv 42 */ {10, 10, 11, 11, 12, 13, 14, 15},
  /* Lv 43 */ {10, 11, 11, 12, 13, 14, 15, 16},
  /* Lv 44 */ {11, 11, 12, 13, 14, 15, 16, 17},
  /* Lv 45 */ {11, 12, 13, 14, 15, 16, 17, 18},
  /* Lv 46 */ {12, 13, 14, 15, 16, 17, 18, 19},
  /* Lv 47 */ {13, 14, 15, 16, 17, 18, 19, 20},
  /* Lv 48 */ {14, 15, 16, 17, 18, 19, 20, 20},
}};

/* Each entry represents one of eight equally likely rolls. */
const TrainingOpponents training_opponents = {
  .buildings={8, 17, 27, 31, 34, 52, 54, 71, 73, 110, 111, 128},
  .groups={
    /* house   8 */ {  0,  10,  10,   4,   4,   9,  13,  25},
    /* house  17 */ {  4,  13,  13,  25,  17,  17,  15,  16},
    /* house  27 */ { 30,  30,  19,  19,  42,  42,  34,  32},
    /* house  31 */ { 30,  40,  31,  31,  34,  41,  41,  43},
    /* house  34 */ { 30,  19,  42,  42,  31,  34,  34,  33},
    /* house  52 */ { 31,  31,  33,  33,  41,  41,  43,  43},
    /* house  54 */ { 31,  34,  33,  41,  43,  44,  49,  49},
    /* house  71 */ { 54,  55,  55,  62,  64,  65,  66,  66},
    /* house  73 */ { 54,  50,  59,  63,  63,  65,  67,  67},
    /* house 110 */ { 43,  49,  51,  53,  60,  48, 102, 101},
    /* house 111 */ { 43,  45,  45,  47,  47, 103, 101, 102},
    /* house 128 */ { 76,  76,  74,  74,  71,  71,  70,  72},
    /* fallback */ { 75,  75,  73,  73,  68,  68,  70,  69},
  }
};
