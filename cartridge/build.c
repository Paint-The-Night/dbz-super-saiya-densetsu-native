#include "engine/battle_screen.h"
#include "engine/names.h"
#include "engine/landing.h"
#include "engine/dialogue.h"
#include "engine/title.h"
#include "engine/radar.h"
#include "engine/melee.h"
#include "engine/ending.h"
#include "engine/impact.h"
#include "engine/flight.h"
#include "engine/combat.h"
#include "engine/roster.h"
#include "compress.h"
#include "art.h"
#include "action_commands.h"
#include "rev1_battle.h"
#include "engine/profiles.h"
#include "rom.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Headerless LoROM file offsets. Only the linker sections are read from
 * sections.bin. The C sections below have no access to the input image. */
enum { HEADER = 0x7fc0, CHECKSUM = HEADER+28, RANKS = 0xc28e,
       HERO_NAMES = 0x12bbe, NAME_TABLE = 0x130d9, SHOPS = 0x1982f };

static void put_word(uint8_t *out, unsigned value) {
  out[0] = value;
  out[1] = value >> 8;
}

typedef struct {
  uint8_t names[0x13204-NAME_TABLE], shops[0x1994c-SHOPS];
} CardTables;

static bool pack_names(CardTables *out) {
  CardNames storage;
  if(!encode_card_names(&storage)) return false;
  size_t cursor = 2*SUPPORT_TYPES;
  for(unsigned i = 0; i < SUPPORT_TYPES; i++) {
    TextSpan name = storage.names[i];
    uint8_t *pointer = out->names+2*i;
    /* Goku and Gohan borrow the party name records. The two frog
     * items share one record. The two Launch records remain separate. */
    if(i == CARD_GOHAN || i == CARD_STORY_FROG) {
      unsigned alias = i == CARD_GOHAN ? CARD_STORY_GOHAN : CARD_FROG;
      if(name.size != storage.names[alias].size ||
         memcmp(name.data, storage.names[alias].data, name.size)) return false;
      memcpy(pointer, out->names+2*alias, 2);
      continue;
    }
    if(i == CARD_GOKU || i == CARD_STORY_GOHAN) {
      put_word(pointer,HERO_NAMES-0x8000+(i == CARD_GOKU ? 0 : 4));
      continue;
    }
    if(cursor+1+name.size > sizeof out->names) return false;
    uint8_t *record = out->names+cursor;
    put_word(pointer,NAME_TABLE-0x8000+cursor);
    cursor += 1+name.size;
    record[0] = name.size;
    memcpy(record+1, name.data, name.size);
  }
  return cursor == sizeof out->names;
}

static bool pack_shops(CardTables *out) {
  size_t cursor = MERCHANT_COUNT*3;
  unsigned address[STOCK_LISTS];
  for(unsigned i = 0; i < STOCK_LISTS; i++) {
    const StockList *stock = &stock_lists[i];
    if(!stock->count || stock->count > SUPPORT_CAPACITY ||
       cursor+stock->count+1 > sizeof out->shops) return false;
    address[i] = SHOPS-0x10000+cursor;
    memcpy(out->shops+cursor, stock->types, stock->count);
    cursor += stock->count;
    out->shops[cursor++] = 255;
  }
  for(unsigned i = 0; i < MERCHANT_COUNT; i++) {
    if(merchants[i].list >= STOCK_LISTS) return false;
    out->shops[i] = merchants[i].building;
    put_word(out->shops+MERCHANT_COUNT+2*i, address[merchants[i].list]);
  }
  return cursor == sizeof out->shops;
}

typedef struct {
  uint8_t front[ENEMY_SLOTS][8];
  uint8_t costs[ACTION_RATES*4];
  uint8_t rates[(REV1_ENEMIES+1)/2];
  uint8_t identities[REV1_ENEMIES], cards[REV1_ENEMIES*2], targets[REV1_ENEMIES];
  uint8_t retreat[REV1_ENEMIES];
  uint8_t feet[2*(ENEMY_SLOTS-SPRITE_SLOTS)*(SIZE_CLASSES-1)], widths[REV1_ENEMIES];
  uint8_t shadowSprites[0xab20-0xaa94], shadowRows[0xab66-0xab20];
  uint8_t sizes[REV1_ENEMIES], anchors[REV1_ENEMIES*2];
  uint8_t tileBases[2*ENEMY_SLOTS];
  uint8_t positions[ENEMY_SLOTS*SIZE_CLASSES*2], ranks[RANK_SETS*CARD_WEIGHTS];
  uint8_t boosts[BOOST_LEVELS*ATTACK_RANKS], groups[(TRAINING_HOUSES+1)*TRAINING_CHOICES];
} ProfileTables;

/* $02:AA94 and $02:AB20 describe the same five shadows. The outer
 * pair uses centered sprite strips, the middle three use tile rows. */
static bool pack_shadows(ProfileTables *out) {
  for(unsigned side = 0; side < ENEMY_SLOTS-SPRITE_SLOTS; side++)
    for(unsigned size = 0; size < SIZE_CLASSES-1; size++) {
      EnemyPosition feet = outer_feet[side][size];
      unsigned i = 2*(side*(SIZE_CLASSES-1)+size);
      out->feet[i] = feet.x;
      out->feet[i+1] = feet.y;
    }
  for(unsigned i = 0; i < REV1_ENEMIES; i++) {
    unsigned width = fighter_layouts[i].shadowTiles;
    if(width < 4 || width > 8) return false;
    out->widths[i] = width-4;
  }
  unsigned sprite = 10, row = 10;
  for(unsigned width = 4; width <= 8; width++) {
    put_word(out->shadowSprites+2*(width-4),0xaa94+sprite);
    put_word(out->shadowRows+2*(width-4),0xab20+row);
    out->shadowSprites[sprite++] = 0;
    for(unsigned x = 0; x < width; x++) {
      unsigned right = width-1-x;
      unsigned tile = 6 + (x < 2 ? x : right < 2 ? right : 2);
      unsigned flags = right < 2 ? 0x60 : 0x20;
      out->shadowSprites[sprite++] = -4;
      out->shadowSprites[sprite++] = tile;
      out->shadowSprites[sprite++] = flags;
      out->shadowSprites[sprite++] = 8*x-4*width;
      put_word(out->shadowRows+row,((flags|8)<<8) | tile);
      row += 2;
    }
    out->shadowSprites[sprite++] = 0x80;
  }
  return sprite == sizeof out->shadowSprites && row == sizeof out->shadowRows;
}

static bool pack_profiles(ProfileTables *out) {
  if(!pack_shadows(out)) return false;
  static const uint8_t targetCode[] = {
    [TARGET_RANDOM]=1, [TARGET_FRONT]=2, [TARGET_HIGH_HP]=4, [TARGET_LOW_HP]=7,
    [TARGET_STRONGEST]=5, [TARGET_WEAKEST]=8, [TARGET_LEADER]=9,
    [TARGET_FORM_NINE]=10, [TARGET_STRONGER]=11
  };
  /* Front-biased targeting uses cumulative thresholds in eight-byte rows. */
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
    unsigned total = 0;
    for(unsigned j = 0; j < 8; j++) {
      if(j <= i) total += front_weights[i][j];
      out->front[i][j] = total;
    }
    if(total != 32) return false;
  }
  for(unsigned i = 0; i < ACTION_RATES; i++)
    for(unsigned j = 0; j < 4; j++) out->costs[4*i+j] = action_costs[i][j] << 4;
  for(unsigned i = 0; i < REV1_ENEMIES; i++) {
    EnemyType fighter;
    if(!standard_fighter(&fighter, i)) return false;
    if(i%2 == 0) out->rates[i/2] = fighter.actionRate << 4;
    else out->rates[i/2] |= fighter.actionRate;
    out->identities[i] = fighter.identity | (fighter.noSchoolBonus ? 128 : 0);
    out->sizes[i] = fighter_layouts[i].size;
    out->anchors[2*i] = fighter.anchor.x;
    out->anchors[2*i+1] = fighter.anchor.y;

    const BattleProfile *profile = &battle_profiles[i];
    if((unsigned)profile->first > TARGET_STRONGER || (unsigned)profile->second > TARGET_STRONGER ||
       (unsigned)profile->suit > OWN_OR_FIVE) return false;
    if(profile->defaultCards && (profile->attack || profile->defense || profile->suit)) return false;
    if(profile->defaultTargets && (profile->first || profile->second)) return false;
    out->cards[2*i] = profile->defaultCards ? 16 : profile->suit;
    out->cards[2*i+1] = 16*profile->attack + profile->defense;
    out->retreat[i] = fighter.retreat.first | (fighter.retreat.second << 4);
    out->targets[i] = profile->defaultTargets ? 0 :
        targetCode[profile->first] + 16*targetCode[profile->second];
  }

  /* Each slot has 64 four-bit tiles. The outer two use the background
   * character area starting at VRAM word $5000. */
  for(unsigned slot = 0; slot < ENEMY_SLOTS; slot++) {
    unsigned base = slot < SPRITE_SLOTS ? 0 : 0x5000;
    unsigned index = slot < SPRITE_SLOTS ? slot : slot-SPRITE_SLOTS;
    put_word(out->tileBases+2*slot,base+64*16*(index+1));
  }
  for(unsigned size = 0; size < SIZE_CLASSES; size++) {
    for(unsigned slot = 0; slot < ENEMY_SLOTS; slot++) {
      EnemyPosition pos = battle_positions[size][slot];
      uint8_t *p = out->positions + 2*(slot*SIZE_CLASSES+size);
      if(slot < SPRITE_SLOTS) {
        p[0] = pos.x;
        p[1] = pos.y;
      } else {
        if(pos.x >= BACKDROP_SIDE || pos.y >= BACKDROP_SIDE) return false;
        put_word(p, 2*(pos.y*BACKDROP_SIDE+pos.x));
      }
    }
  }
  for(unsigned i = 0; i < RANK_SETS; i++)
    if(!enemy_ranks(i, out->ranks + i*CARD_WEIGHTS)) return false;
  memcpy(out->boosts, standard_boosts.factors, sizeof out->boosts);
  memcpy(out->groups, training_opponents.groups, sizeof out->groups);
  return true;
}

static int by_offset(const void *left, const void *right) {
  const Section *a = left, *b = right;
  return (a->start > b->start) - (a->start < b->start);
}

static int build(const uint8_t *original, uint8_t *image, size_t size, FILE *linked) {
  PlayerDeck deck = standard_player_deck();
  /* No message or drawing pointer targets the two bytes between the
   * final menu message and Kaiwareman's first drawing. */
  static const uint8_t menuTail[] = {0xe2,0x14};
  /* Sheet 28 belongs to the extra actor after the enemy roster. */
  static uint8_t guestColors[32];
  static const uint16_t inks[] = {0x7f5f,0,0x00eb,0x0190,0x367a,0x21d5,0x0d30,0x08fa};
  for(unsigned i = 0; i < 8; i++) {
    guestColors[2*i] = inks[i];
    guestColors[2*i+1] = inks[i]>>8;
  }
  /* Only explicitly identified padding is synthesized. Other gaps
   * still come from the local image, even when they contain $FF. */
  static uint8_t fill[0x4000];
  memset(fill,0xff,sizeof fill);
  static const struct { size_t start, end; } padding[] = {
    {0x07ce7,0x07fc0}, {0x0feb1,0x10000}, {0x17464,0x18000}, {0x1fe2a,0x20000},
    {0x27fe5,0x28000}, {0x2fff9,0x30000}, {0x37d5f,0x38000}, {0x3ed63,0x40000}, {0x40d18,0x40d4c}, {0x43f1f,0x43f20}, {0x45923,0x45c00},
    {0x45d00,0x45d44}, {0x46c01,0x46d00}, {0x4cc5a,0x4d200}, {0x4efa7,0x4efb0},
    {0x551f1,0x55200}, {0x563d7,0x56400},
    {0x56ce9,0x570a0}, {0x57603,0x57610}, {0x5788b,0x58000}, {0x66153,0x66194},
    {0x66f09,0x66f10}, {0x6709a,0x67233}, {0x67a63,0x67a80}, {0x67b00,0x68000},
    {0x6ffaf,0x70000}, {0x7067c,0x7067e}, {0x77bb6,0x78000},
    {0x79f52,0x79f59}, {0x7a22d,0x7a241}, {0x7b5c2,0x7b5d5}, {0x7c8ca,0x7c8cf},
    {0x7d72f,0x7d730}, {0x7f9c6,0x80000}, {0x87d4d,0x88000},
    {0x88000,0x8c000}, {0x8db48,0x8e400}, {0x8e980,0x8ea00}, {0x97f7a,0x98000}, {0x9ed87,0xa0000},
    {0xa7fd1,0xa8000}, {0xaffa9,0xb0000}, {0xb0728,0xb072a}, {0xb7f47,0xb8000}, {0xbfff7,0xc0000}, {0xd7bb8,0xd8000},
    {0xdfffc,0xe0000}, {0xe7fec,0xe8000}, {0xefc8b,0xf0000}, {0xf7f68,0xf8000}, {0xfff1c,0x100000},
  };
  enum { FILL_COUNT = sizeof padding / sizeof *padding,
         PALETTE_SLOTS = ROOM_SCHEMES + OUTDOOR_SCHEMES };
  ProfileTables profiles;
  if(!pack_profiles(&profiles)) {
    fprintf(stderr, "Invalid fighter profile or placement\n");
    return 0;
  }
  RosterTables roster;
  if(!pack_roster(&roster)) {
    fprintf(stderr, "Fighter data no longer fits the Rev 1 layout\n");
    return 0;
  }
  /* $03:86EB sits between awakening and the technique renderer.
   * No reader identified yet. Keep it out of the gameplay rules. */
  static const uint8_t unidentified86eb[] = {0,1,2,3,4,8,14,255};
  static const uint8_t transformedTypes[PATH_VEGETA+1] = {
    [PATH_GOKU]=F_GOKU59, [PATH_GOHAN]=F_GOHAN63,
    [PATH_PICCOLO]=F_PICCOLO62, [PATH_VEGETA]=F_VEGETA74
  };
  GrowthTables growth;
  if(!pack_growth(&growth)) {
    fprintf(stderr, "Character levels no longer fit the Rev 1 layout\n");
    return 0;
  }
  CardTables tables;
  if(!pack_names(&tables) || !pack_shops(&tables)) {
    fprintf(stderr, "Support cards no longer fit the Rev 1 layout\n");
    return 0;
  }
  uint8_t epilogue[0x408a-0x3d87], pages[CREDIT_PAGES*CREDIT_ROWS*CREDIT_COLUMNS*2];
  uint8_t staff[PACKED_CAPACITY(sizeof pages)];
  size_t used = 0;
  for(unsigned i = 0; i < ENDING_PASSAGES; i++) {
    size_t length = encode_ending(epilogue+used, sizeof epilogue-used, i);
    if(!length) return 0;
    used += length;
  }
  if(used != sizeof epilogue) return 0;
  used = 0;
  for(unsigned i = 0; i < CREDIT_PAGES; i++) {
    CreditPage page;
    if(!draw_credits(page, i)) return 0;
    for(unsigned y = 0; y < CREDIT_ROWS; y++)
      for(unsigned x = 0; x < CREDIT_COLUMNS; x++, used += 2)
        put_word(pages+used, page[y][x]);
  }
  size_t staffSize = pack_graphics(pages, sizeof pages, staff);
  if(staffSize != 1379) return 0;
  /* The last credit row ends in blank cells. The original compressor
   * repeats one 16-bit cell, while zero lookahead picks two cells. */
  if(staff[staffSize-2] == 0x4b && !staff[staffSize-1] &&
     !memcmp(pages+used-16, pages+used-14, 14))
    put_word(staff+staffSize-2, (2<<4) | (14-3));
  /* The cartridge searches these combinations in order, then indexes
   * a pair of lines. Preserve even the mutually exclusive conditions. */
  static const uint8_t attack_conditions[] = {
    16,8,4,2,1, 20,18,17,12,10,9, 22,21,14,13,19,11,7,23,15,6,5,3
  };
  uint8_t basic_lines[sizeof attack_conditions*2 + 1];
  for(unsigned i = 0; i < sizeof attack_conditions; i++) {
    basic_lines[2*i] = basic_attack_line(attack_conditions[i],false,KEEP_LINE);
    basic_lines[2*i+1] = basic_attack_line(attack_conditions[i],true,KEEP_LINE);
  }
  basic_lines[sizeof basic_lines-1] = KEEP_LINE;
  /* $1E:BC2F. Each message and pose command can be followed by
   * more animation before the script waits for acknowledgement. */
#define LINE(id) MESSAGE, (id)&255, (id)>>8
  AwakeningStage opening = awakening_stage(ACCUSE_FRIEZA);
  AwakeningStage result = awakening_stage(SUPER_SAIYAN);
  const uint8_t speech[] = {
    0x82,2, POSITION,opening.x,0,opening.y,0, HOLD_POSE,opening.textDelay,opening.pose, FOCUS,3,
    LINE(ACCUSE_FRIEZA), WAIT_MESSAGE,
    LINE(REMEMBER_ALLIES), WAIT_MESSAGE, MORE_ALLIES,0x3f,0xbc,
    0x82,1, LAYERS,0, HIDE,0,
    BACKDROP,0xf3,4,SHOW, BACKDROP,0x1f,3,SHOW, BACKDROP,0x2c,2,SHOW,
    CAMERA_MODE,4,8, LAYERS,0x18, CENTER, POSE,awakening_stage(NO_FORGIVENESS).pose,
    LINE(NO_FORGIVENESS), WAIT_MESSAGE,
    HOLD_POSE,1,awakening_stage(SHOUT_FRIEZA).pose, LAYERS,0x1e, LINE(SHOUT_FRIEZA),
    WAIT,AWAKENING_HOLD, SOUND,CUE_AWAKENING
  };
  const uint8_t transformed[] = {
    WAIT_MESSAGE, HIDE,0, LAYERS,0x18, BACKDROP,0x2b,3, SCROLL,4, SHOW,
    LAYERS,0x1c, CENTER, FORM,F_GOKU59, HOLD_POSE,result.textDelay,result.pose,
    LINE(SUPER_SAIYAN), WAIT_MESSAGE, SOUND,0xff, END_SCENE
  };
  /* $1E:BEB8. Branch distances count from the command byte.
   * A miss skips the burst and joins the wait before the Ki cost. */
  const uint8_t exercise[] = {
    LAYERS,0x1c, BACKDROP,6,17, SCROLL,4, SCROLL,8, SCROLL,12,
    BACKDROP,1,2, SHOW, POSITION,0x80,0xff,112,0, POSE,5,
    CHECK_KI,93,
    LINE(KI_OVERVIEW_LINE), WAIT_MESSAGE,
    CAMERA_MODE,1,6, PAN_IN,64,128, PAN_IN,64,120, SET_X,128,0, CAMERA_MODE,0,
    LINE(KI_INSTRUCTION_LINE), WAIT_MESSAGE,
    LINE(KI_BUTTONS_LINE), WAIT_MESSAGE,
    LINE(KI_READY_LINE), WAIT_MESSAGE,
    LINE(KI_START_LINE), WAIT_MESSAGE,
    BACKDROP,40,2, SCROLL,4, SOUND,11, CHARGE, SOUND,0xff,
    LINE(KI_RELEASE_LINE), WAIT_MESSAGE,
    WAIT,20, LAYERS,0x1c, BACKDROP,1,2, SHOW, CAMERA_MODE,2,6,
    PAN_OUT,64,128, PAN_OUT,64,128, CAMERA_MODE,0, WAIT,10,
    CHECK_SCORE,9,8, LINE(KI_MISS_LINE), SKIP,10,
    PLAY_EFFECT, SOUND,CUE_CRASH, WAIT,20, LINE(KI_GAIN_LINE), WAIT_MESSAGE,
    LINE(KI_LAST_COST_LINE), WAIT_MESSAGE, END_SCENE,
    LINE(KI_LOW_LINE), WAIT_MESSAGE, END_SCENE
  };
#undef LINE
  /* Both sequences have an idle defender pointing at the attacker's
   * last END_SCENE. The Ki script has a second ending for low Ki. */
  enum { SPEECH_START = 0xbc2f, EXERCISE_START = 0xbf30 - sizeof exercise };
  uint8_t speechActor[2], speechTarget[2], exerciseActor[2], exerciseTarget[2];
  put_word(speechActor,SPEECH_START);
  put_word(speechTarget,0xbcd8+sizeof transformed-1);
  put_word(exerciseActor,EXERCISE_START);
  put_word(exerciseTarget,EXERCISE_START+sizeof exercise-1);
  uint8_t closeups[AWAKENING_CUTS][8];
  for(unsigned i = 0; i < AWAKENING_CUTS; i++) {
    AwakeningPose cut = awakening_cuts[i];
    const uint8_t commands[] = {FORM,cut.fighter, PORTRAIT,0,cut.fighter, HOLD_POSE,cut.frames,cut.pose};
    memcpy(closeups[i],commands,sizeof commands);
  }
  uint8_t variants[0xdea1-0xde63];
  size_t variantPos = 2*EFFECT_FAMILIES;
  for(unsigned i = 0; i < EFFECT_FAMILIES; i++) {
    const EffectFamily *family = &attack_effects[i];
    if(variantPos + 2*(family->count+1) > sizeof variants) return 0;
    put_word(variants+2*i,0xde63+variantPos);
    for(unsigned j = 0; j < family->count; j++) {
      variants[variantPos++] = family->choices[j].fighter;
      variants[variantPos++] = family->choices[j].variant;
    }
    variants[variantPos++] = 255;
    variants[variantPos++] = family->fallback;
  }
  if(variantPos != sizeof variants) return 0;
  uint8_t effects[144];
  size_t effectSize = 2*GROUND_EFFECTS;
  for(unsigned i = 0; i < GROUND_EFFECTS; i++) {
    const ActorPose *pose = &ground_effects[i];
    if(effectSize+2+4*pose->count > sizeof effects) return false;
    put_word(effects+2*i,0x81ed+effectSize);
    effects[effectSize++] = pose->large;
    for(unsigned j = 0; j < pose->count; j++) {
      const SpritePart *part = &pose->parts[j];
      effects[effectSize++] = part->dy;
      effects[effectSize++] = part->tile;
      effects[effectSize++] = part->attributes;
      effects[effectSize++] = part->dx;
    }
    effects[effectSize++] = 0x80;
  }
  if(effectSize != sizeof effects) return false;
  uint8_t flashes[4*FIGHTER_FLASH_COUNT];
  for(unsigned i = 0; i < FIGHTER_FLASH_COUNT; i++) {
    put_word(flashes+4*i,fighter_flashes[i].add);
    put_word(flashes+4*i+2,fighter_flashes[i].outline);
  }
  uint8_t scroll[2*SCOUTER_TARGETS*2];
  for(unsigned layer = 0; layer < 2; layer++)
    for(unsigned i = 0; i < SCOUTER_TARGETS; i++) {
      unsigned at = 2*(layer*SCOUTER_TARGETS+i);
      scroll[at] = scouter_scroll[layer][i].x;
      scroll[at+1] = scouter_scroll[layer][i].y;
    }
  uint8_t scouterTiles[96] = {0};
  for(unsigned i = 0; i < 4; i++) {
    unsigned side = i < 2 ? 4 : 2;
    uint8_t *block = scouterTiles+(i < 2 ? i*36 : 72+(i-2)*12);
    const uint16_t *tiles = i < 2 ? scouter_sights[i] : scouter_arrows[i-2];
    block[0] = block[1] = side-1;
    for(unsigned j = 0; j < side*side; j++) put_word(block+4+2*j,tiles[j]);
  }
  uint8_t powerSteps[2*POWER_STEPS];
  for(unsigned i = 0; i < POWER_STEPS; i++) put_word(powerSteps+2*i,power_steps[i]);
  uint8_t commands[53], settings[44], labels[MENU_LABEL_BYTES];
  unsigned menuBytes = 0;
  for(unsigned i = MAIN_LABELS; i <= MENU_LABELS; i++) {
    unsigned size = encode_battle_labels(labels,i);
    if(!size || menuBytes+size > sizeof commands) return 0;
    memcpy(commands+menuBytes,labels,size);
    menuBytes += size;
  }
  if(menuBytes != sizeof commands || encode_battle_labels(labels,ORDER_LABELS) != 13) return 0;
  memcpy(settings,labels,13);
  if(encode_battle_labels(labels,SPEED_LABELS) != 31) return 0;
  memcpy(settings+13,labels,31);
  uint8_t badges[SAVE_SLOTS*20];
  for(unsigned slot = 0; slot < SAVE_SLOTS; slot++) {
    uint8_t *block = badges+20*slot;
    uint16_t tiles[8];
    slot_badge(tiles,slot);
    block[0] = 3;
    block[1] = 1;
    put_word(block+2,0x1b4+slot*0x200);
    for(unsigned i = 0; i < 8; i++) put_word(block+4+2*i,tiles[i]);
  }
  uint8_t titleOptions[TITLE_OPTIONS], menuColors[2+sizeof title_menu_colors];
  title_options(titleOptions);
  put_word(menuColors,0x7c00);  /* First color of the recap palette at $00:AFDF. */
  for(unsigned i = 0; i < sizeof title_menu_colors/2; i++) put_word(menuColors+2+2*i,title_menu_colors[i]);
  uint8_t loadLabels[32];
  if(encode_battle_labels(labels,LOAD_LABELS) != sizeof loadLabels) return 0;
  memcpy(loadLabels,labels,sizeof loadLabels);
  uint8_t savedLabels[24];
  if(encode_battle_labels(labels,SAVED_LABELS) != sizeof savedLabels) return 0;
  memcpy(savedLabels,labels,sizeof savedLabels);
  uint8_t fieldLabels[77], slotLabels[34], cardBack[52] = {3,5};
  unsigned fieldSize = 0;
  for(unsigned i = WALK_LABELS; i <= FLY_LABELS; i++) {
    unsigned size = encode_battle_labels(labels,i);
    if(!size || fieldSize+size > sizeof fieldLabels) return 0;
    memcpy(fieldLabels+fieldSize,labels,size);
    fieldSize += size;
  }
  if(fieldSize != sizeof fieldLabels || encode_battle_labels(labels,SLOT_LABELS) != sizeof slotLabels) return 0;
  memcpy(slotLabels,labels,sizeof slotLabels);
  for(unsigned y = 0; y < 6; y++)
    for(unsigned x = 0; x < 4; x++) put_word(cardBack+4+2*(4*y+x),field_card_back[y][x]);
  uint8_t locked[16];
  if(encode_battle_labels(labels,LOCKED_LABELS) != sizeof locked) return 0;
  memcpy(locked,labels,sizeof locked);
  uint8_t statusBlocks[75] = {0,22,0,0};
  memset(statusBlocks+4,0x7b,23);
  statusBlocks[27] = 1;
  statusBlocks[28] = 6;
  memcpy(statusBlocks+31,status_headings,sizeof status_headings);
  statusBlocks[45] = statusBlocks[46] = 3;
  statusBlocks[65] = 5;
  put_word(statusBlocks+67,2*(5*32+19));
  TextSpan heading;
  if(!encode_name(&heading,statusBlocks+69,6,status_labels[3]) || heading.size != 6) return 0;
  uint8_t fallen[72] = {6,7};
  memcpy(fallen+4,fallen_figures,sizeof fallen_figures);
  fallen[60] = fallen[61] = 1;
  for(unsigned i = 0; i < 4; i++) put_word(fallen+64+2*i,0x292b | i<<14);
  uint8_t faceVram[2*ALLY_SLOTS];
  uint8_t facePositions[2*ALLY_SLOTS], faceTiles[2*PORTRAIT_SLOTS], faceColors[2*PORTRAIT_SLOTS];
  for(unsigned i = 0; i < PORTRAIT_SLOTS; i++) {
    put_word(faceTiles+2*i,portrait_origin(i));
    put_word(faceColors+2*i,portrait_palettes[i]<<10);
  }
  uint8_t statRows[2*ALLY_SLOTS], portraitRows[2*ALLY_SLOTS], cursorRows[2*ALLY_SLOTS];
  for(unsigned slot = 0; slot < ALLY_SLOTS; slot++) {
    unsigned at = 2*(32*(3+8*(slot/3))+6+8*(slot%3));
    unsigned column = slot%2 || slot == 8 ? 26 : 2;
    put_word(faceVram+2*slot,0x5000+16*(portrait_origin(slot)-0x2000));
    put_word(facePositions+2*slot,2*(32*(2+4*(slot/2))+column));
    put_word(statRows+2*slot,at);
    put_word(portraitRows+2*slot,at+2*(4-32));
    put_word(cursorRows+2*slot,at+6);
  }
  uint8_t targetRows[2*ENEMY_SLOTS], enemyRows[2*ENEMY_SLOTS], enemyCards[2*ENEMY_SLOTS];
  uint8_t enemyColumns[ENEMY_SLOTS], enemyOffsets[2*ENEMY_SLOTS];
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
    enemyColumns[i] = enemy_at_column(i);
    unsigned slot = enemyColumns[i];
    put_word(targetRows+2*slot,2*(32*(19+2*i)+16));
    put_word(enemyRows+2*slot,2*(32*(4+2*i)+4));
    put_word(enemyCards+2*slot,2*(32*14+4+5*i));
    put_word(enemyOffsets+2*i,32*enemyColumns[i]);
  }
  const FighterStats *guest = &fighter_stats[F_YAJIROBE];
  uint8_t yajirobe[32] = {
    [0]=0xc0, [1]=F_YAJIROBE, [2]=guest->level, [14]=guest->rating,
    [20]=1, [21]=1, [22]=1, [24]=0x80, [27]=guest->school, [29]=16, [30]=4
  };
  put_word(yajirobe+7,guest->power);
  yajirobe[9] = guest->power>>16;
  SpriteTile radarTiles[RADAR_TILES];
  uint8_t radarArt[2048], radarData[0xf8ba-0xf5c6];
  if(!load_radar_tiles(radarTiles)) return 0;
  size_t radarSize = compress_tiles(radarTiles,RADAR_TILES,4,radarArt);
  if(radarSize != 803) return 0;
  size_t rp = 16;
  for(unsigned i = 0; i < 7; i++) {
    put_word(radarData+2*i,0xf5c6+rp);
    for(const BallLocation *site = radar_sites[i]; site->stars; site++) {
      radarData[rp++] = site->stars;
      put_word(radarData+rp,site->position.x);
      put_word(radarData+rp+2,site->position.y);
      rp += 4;
    }
    radarData[rp++] = 255;
  }
  put_word(radarData+14,0xf5c6+rp);
  memcpy(radarData+rp,radar_maps,MAP_COUNT);
  rp += MAP_COUNT;
  for(unsigned face = 0; face < 4; face++) {
    radarData[rp++] = 0;
    for(unsigned i = 0; i < (face < 2 ? 64u : 1u); i++) {
      RadarPiece piece = face < 2 ? radar_faces[face][i] : (RadarPiece){-4,-4,32+face,0};
      radarData[rp++] = piece.y;
      radarData[rp++] = piece.tile;
      radarData[rp++] = 0x30 | piece.flips;
      radarData[rp++] = piece.x;
    }
    radarData[rp++] = 0x80;
  }
  for(unsigned i = RADAR_LEVELS; i; i--)
    for(unsigned c = 0; c < 14; c++,rp+=2) put_word(radarData+rp,radar_colors[i-1][c]);
  if(rp != sizeof radarData) return 0;
  uint8_t distances[2*ALIGNMENT_SHEETS];
  for(unsigned i = 0; i < ALIGNMENT_SHEETS; i++) put_word(distances+2*i,poseDistances[i]);
  uint8_t slotMasks[18];
  for(unsigned i = 0; i < 9; i++) put_word(slotMasks+2*i,1u<<i);
  /* Scene resource requested before setup. 255 skips the transfer. */
  static const uint8_t sceneResources[32] = {
    255,0,1,2,3,13,9,255,7,12,255,17,18,255,255,20,
    255,255,255,255,5,255,255,255,255,23,255,255,255,255,255,255
  };
  /* Rows 22-29 are the message box. Rows 0-7 hold fighter status. */
  uint8_t windows[64+120+2*STATUS_CELLS], schools[14];
  for(unsigned i = 0; i < 8; i++) {
    unsigned edge = i == 0 ? 0 : i == 7 ? 2 : 1;
    put_word(windows+2*i,0x817b+40*edge);
    put_word(windows+16+2*i,0x81f3+2*status_start[i]);
    put_word(windows+32+2*i,64*(22+i)+12);
    put_word(windows+48+2*i,64*i+2*status_column[i]);
  }
  for(unsigned i = 0; i < 20; i++) {
    unsigned edge = i == 0 ? 0 : i == 19 ? 2 : 1;
    put_word(windows+64+2*i,0x2832+edge);
    put_word(windows+104+2*i,edge == 1 ? 1 : 0x2835+edge/2);
    put_word(windows+144+2*i,0x283b+edge);
  }
  for(unsigned i = 0; i < STATUS_CELLS; i++) put_word(windows+184+2*i,status_cells[i]);
  for(unsigned i = 0; i < 7; i++)
    put_word(schools+2*i,suit_symbols[i].tiles[0] | suit_symbols[i].palette<<10);

  /* Eleven fixed-size tile uploads followed by a pair whose sizes
   * are filled in after decompression in training.s. */
  uint8_t uploads[11*9+17] = {0};
  for(unsigned i = 0; i < 11; i++) {
    uint8_t *entry = uploads+9*i;
    entry[0] = 0x80;
    put_word(entry+1,0x4000+0x400*(i < 8 ? i : i+2));
    put_word(entry+3,0x8000+0x800*i);
    entry[5] = 0x7f;
    put_word(entry+6,0x800);
  }
  for(unsigned i = 0; i < 2; i++) {
    uint8_t *entry = uploads+99+8*i;
    entry[0] = 0x80;
    put_word(entry+1,0x0f70+0x1000*i);
    entry[5] = 0x7f;
  }
  /* The last three card-drop records double as the first twelve bytes
   * of Gohan's headbutt record, copied at $05:84E5. */
  static const uint8_t headbutt[20] = {
    1,0,1,1,0,0,0x3d,0,1,1,1,0,0x80
  };
  static const uint8_t guestActor[16] = {REV1_ENEMIES,0x80,14,1,0xe0,0xff,64};
  static const uint8_t guestSprite[] = {0xa0,0x81,0x0d,SHEET_28};
  static const uint16_t spareInks[] = {0x7f73,0,0x539f,0x36bb,0x2a58,0x53fb,0x4377,0x32f3};
  uint8_t sparePalette[32] = {0};
  for(unsigned i = 0; i < 8; i++) put_word(sparePalette+2*i,spareInks[i]);

  const Section fixed[] = {
    {0, 0x06a0, NULL}, {0x06a0, 0x1e7, NULL}, {0x0887, 0x27, NULL},
    {0x08ae, 0x5a, NULL}, {0x0908, 0x8e, NULL}, {0x0996, 0x14f, NULL},
    {0x0ae5, sizeof growth.identities, growth.identities}, {0x0af1, 0x24, NULL},
    {0x0b15, 0x239, NULL}, {0x0d4e, 0x5e, NULL}, {0x0dac, 0x38, NULL},
    {0x0de4, sizeof faceVram, faceVram}, {0x0df6, 0x1c0, NULL},
    {0x0fb6, 8, NULL}, {0x0fbe, 0x79, NULL}, {0x1037, 0x2a, NULL}, {0x1061, 0x4d4, NULL},
    {0x1535, 0x149, NULL},
    {0x167e, 0xaa, NULL}, {0x1728, sizeof closing_roles, closing_roles},
    {0x1730, 0x667, NULL},
    {0x1d97, 0xbbf, NULL},
    {0x2956, 0x18b, NULL},
    {0x2ae1, sizeof titleOptions, titleOptions},
    {0x2af7, 0x373, NULL},
    {0x2fdf, sizeof menuColors, menuColors},
    {0x3013, 0x0d74, NULL},
    {0x3d87, sizeof epilogue, epilogue}, {0x570a0, staffSize, staff},
    {0x408a, 0x1cf, NULL}, {0x426d, 0x166, NULL},
    {0x4559, 0x281, NULL}, {0x7cd3, 20, NULL},
    {HEADER, 64, NULL},
    {0x8000, 0x3a0, NULL}, {0x83cd, 0x30b, NULL},
    {0x881d, 0x3a4, NULL},
    {0x8bc1, 0x10, NULL}, {0x8bd1, 0x37a, NULL}, {0x8f4b, 0x179, NULL},
    {0x90c4, 0x94, NULL}, {0x9158, sizeof statRows, statRows}, {0x916a, 0x17f, NULL},
    {0x92e9, sizeof portraitRows, portraitRows}, {0x92fb, 0xa0, NULL},
    {0x939b, 0x312, NULL},
    {0x96ad, 0x20, NULL}, {0x96cd, 0xd4, NULL}, {0x97a1, 0x61, NULL}, {0x9802, 0x4f0, NULL},
    {0x9cf2, sizeof enemyOffsets, enemyOffsets},
    {0x9cfc, 0xfd, NULL}, {0x9df9, sizeof enemyColumns, enemyColumns},
    {0x9dfe, 0x5dd, NULL}, {0xa3db, 0x7b, NULL}, {0xa456, 0x39, NULL}, {0xa48f, 0x106, NULL},
    {0xa595, 0x1e6, NULL}, {0xa77b, 0x29d, NULL},
    {0xaa18, 0x2cd, NULL}, {0xace5, 0x16d, NULL},
    {0xae52, 0xb7, NULL}, {0xaf09, 0x13, NULL}, {0xaf1c, sizeof targetRows, targetRows},
    {0xaf26, 0x9c, NULL}, {0xafc2, sizeof enemyRows, enemyRows}, {0xafcc, 0xbc, NULL},
    {0xb088, 0xf1, NULL}, {0xb179, 0x2b, NULL}, {0xb1a4, 0x18f, NULL},
    {0xb333, 0x227, NULL},
    {0xb55a, 0x26a, NULL}, {0xb7c4, 0x509, NULL},
    {0xbccd, 0x65, NULL}, {0xbd32, sizeof cursorRows, cursorRows}, {0xbd44, 0x40, NULL},
    {0xbd84, 0x207, NULL}, {0xbf8b, 0x19e, NULL},
    {0xc129, 0x10d, NULL}, {0xc236, 0x58, NULL},
    {RANKS, sizeof deck.ranks, deck.ranks},
    {0xc2ae, 0x287, NULL}, {0xc535, 0x4f, NULL},
    {0xc584, sizeof support_attributes, support_attributes},
    {0xc5ac, 0x102, NULL}, {0xc6ae, 0x1d, NULL},
    {0xc6cb, 0x168, NULL}, {0xc833, sizeof facePositions, facePositions},
    {0xc845, sizeof faceTiles, faceTiles}, {0xc865, sizeof faceColors, faceColors},
    {0xc885, 0x102, NULL}, {0xc987, 0x204, NULL},
    {0xcb8b, sizeof support_prices, support_prices},
    {0xcbb3, 0x2b, NULL}, {0xcbde, 0x2c, NULL}, {0xcc0a, 0xaa, NULL},
    {0xccc4, 0xf1, NULL}, {0xcdb5, 0xb8, NULL},
    {0xce6d, 0x50d, NULL}, {0xd37a, 0x862, NULL},
    {0xdbdc, 0x84, NULL}, {0xdc60, 0x235, NULL}, {0xde95, 0x6e, NULL},
    {0xdf03, 0xc9, NULL}, {0xdfcc, 0x4f, NULL},
    {0xe01b, 0x4b, NULL}, {0xe066, 0x51, NULL}, {0xe0b7, 0x11c, NULL}, {0xe1d3, 0xd2, NULL},
    {0xe2a5, 0x2a2, NULL}, {0xe547, 0x5b, NULL}, {0xe5a2, 0x73, NULL}, {0xe615, 0x120, NULL}, {0xe735, 0x34, NULL},
    {0xe769, sizeof powerSteps, powerSteps}, {0xe77b, 0x114, NULL},
    {0xe88f, 0x89, NULL}, {0xe918, sizeof scroll, scroll},
    {0xea64, 0x3a, NULL}, {0xea9e, 0xaa, NULL}, {0xeb48, 0x2b, NULL},
    {0xeb73, 0x2e, NULL},
    {0xeba1, 0x43, NULL},
    {0xebe4, 0x68, NULL},
    {0xec4c, 0x5, NULL},
    {0xec51, 0x4c, NULL}, {0xec9d, 0xd, NULL}, {0xecaa, 0x43, NULL},
    {0xeced, 0x41, NULL}, {0xed2e, 0xc6, NULL},
    {0xedf4, 0x35c, NULL},
    {0xf150, 0x15, NULL}, {0xf165, 0x197, NULL}, {0xf2fc, sizeof wish_flags, wish_flags},
    {0xf2ff, 0xb2, NULL}, {0xf3b1, sizeof scouter_meter, scouter_meter[0]},
    {0xf3bd, 0x53, NULL}, {0xf410, 0x45, NULL}, {0xf455, 0x1a, NULL}, {0xf46f, 0x17, NULL},
    {0xf486, 0x1c, NULL},
    {0xf4a2, 0x350, NULL},
    {0xf7f2, sizeof roster.variation, roster.variation},
    {0xf802, 0x3b, NULL},
    {0xf83d, 0x2a, NULL}, {0xf867, sizeof enemyCards, enemyCards},
    {0xf871, 0x38f, NULL},
    {0xfc00, 0x23, NULL}, {0xfc23, sizeof profiles.tileBases, profiles.tileBases},
    {0xfc2d, sizeof profiles.positions, profiles.positions},
    {0xfc87, sizeof profiles.feet, profiles.feet},
    {0xfca7, sizeof profiles.sizes, profiles.sizes},
    {0xfd10, sizeof profiles.widths, profiles.widths},
    {0xfd79, sizeof profiles.anchors, profiles.anchors},
    {0xfe4b, 0x66, NULL},
    {0x12a94, sizeof profiles.shadowSprites, profiles.shadowSprites},
    {0x12b20, sizeof profiles.shadowRows, profiles.shadowRows},
    {NAME_TABLE, sizeof tables.names, tables.names},
    {0x13214, sizeof roster.stats, roster.stats},
    {0x137d2, sizeof roster.moves, roster.moves},
    {0x13f0b, sizeof roster.groups, roster.groups},
    {GROWTH, sizeof growth.records, growth.records},
    {0x151f6, 0x11e, NULL}, {0x15314, 0x28, NULL}, {0x1533c, 0xe, NULL},
    {0x1534a, 0x152, NULL}, {0x1549c, sizeof pursuit_rolls, pursuit_rolls},
    {0x15812, 0x93, NULL},
    {0x158a5, 0x70, NULL},
    {0x15915, sizeof profiles.groups, profiles.groups},
    {0x1597d, 0x91, NULL}, {0x15a0e, sizeof defeat_scenes, defeat_scenes},
    {0x15ab6, sizeof fieldLabels, fieldLabels},
    {0x15b03, sizeof settings, settings}, {0x15b51, sizeof savedLabels, savedLabels},
    {0x15be3, sizeof statusBlocks, statusBlocks},
    {0x15d6e, sizeof cardBack, cardBack},
    {0x15e16, sizeof fallen, fallen}, {0x15eb1, sizeof commands, commands},
    {0x15f0c, sizeof scouterTiles, scouterTiles},
    {0x15faf, sizeof locked, locked},
    {0x15feb, sizeof slotLabels, slotLabels},
    {0x1600d, sizeof badges, badges},
    {0x16049, sizeof loadLabels, loadLabels},
    {0x16fe1, 0x483, NULL},
    {0x18000, 0x50e, NULL},
    {0x1850e, sizeof growth.limits, growth.limits},
    {0x1851b, 0x160, NULL},
    {0x1867b, sizeof transformedTypes, transformedTypes},
    {0x18683, 0x68, NULL},
    {0x186eb, sizeof unidentified86eb, unidentified86eb},
    {0x186f3, 0x158, NULL},
    {0x1884b, sizeof technique_costs, technique_costs},
    {0x18893, 0x722, NULL},
    {0x18fb5, sizeof roster.patterns, roster.patterns},
    {0x1903d, sizeof fighter_pattern, fighter_pattern},
    {0x190a6, 0xb2, NULL},
    {0x19158, 0x157, NULL},
    {0x192cf, 0x26f, NULL},
    {0x1953e, 0x287, NULL},
    {0x197c5, 0x6a, NULL},
    {SHOPS, sizeof tables.shops, tables.shops},
    {0x1994c, 0xdc, NULL},
    {0x19ae8, 0x309, NULL},
    {0x19fd7, 0x274, NULL},
    {0x1a3a8, 0x339, NULL},
    {0x1a6e1, 0x46c, NULL},
    {0x1ab4d, 0xe1c, NULL},
    {0x1b969, 0xd1, NULL},
    {0x1ba3a, 0x37, NULL},
    {0x1ba71, 0x38e, NULL},
    {0x1bdff, 0xb9, NULL},
    {0x1beb8, 0x702, NULL},
    {0x1c5d2, 0x68a, NULL},
    {0x1cc5f, 0x152, NULL},
    {0x1cdc5, 0x1ac, NULL},
    {0x1cf71, 0x8b, NULL},
    {0x1d003, 0x246, NULL},
    {0x1d250, 0x26f, NULL},
    {0x1d4bf, 0xf5a, NULL},
    {0x1e419, 0x48, NULL},
    {0x1e461, 0x5e, NULL},
    {0x1e4bf, 0x97, NULL},
    {0x1e556, 0x2b6, NULL},
    {0x1e80c, 0x212, NULL},
    {0x1ea1e, 0x1ab, NULL},
    {0x1ebc9, 0x9a, NULL},
    {0x1ec63, 0x8c, NULL},
    {0x1ecef, 0xad, NULL},
    {0x1ed9c, 0x8e, NULL},
    {0x1ee2a, 0x4a, NULL},
    {0x1ee74, 0x6e, NULL},
    {0x1eee2, 0x38, NULL},
    {0x1ef1a, 0xf, NULL},
    {0x1ef29, 0xd4, NULL},
    {0x1effd, 0x24, NULL},
    {0x1f021, 0x2e, NULL},
    {0x1f04f, sizeof training_sessions, training_sessions},
    {0x1f06f, 0x7a, NULL},
    {0x1f163, 0x23e, NULL},
    {0x1f3a1, 0xaa, NULL},
    {0x1f44b, 0x63, NULL},
    {0x1f4ae, 0xb3, NULL},
    {0x1f561, 0x22, NULL},
    {0x1f583, 0x73, NULL},
    {0x1f5f6, 0x1ae, NULL},
    {0x1f7a4, 0x363, NULL},
    {0x1fb07, 0x25d, NULL},
    {0x1fd64, 0xaa, NULL},
    {0x1fe0e, 0x1c, NULL},
    {0x20000, 0x1fe, NULL}, {0x201fe, sizeof flight_arc, flight_arc},
    {0x2027e, 0x3f6, NULL},
    {0x20674, 0x41b, NULL}, {0x20abc, 0x25b, NULL}, {0x20d8d, 0x235, NULL},
    {0x21235, 0x50f, NULL},
    {0x217b1, 0x4b, NULL},
    {0x21874, 0x42, NULL},
    {0x21904, 0x10a, NULL},
    {0x21a7e, 0x1b4, NULL},
    {0x21ca9, 0xa4, NULL},
    {0x21d4d, 0x40, NULL},
    {0x21d8d, sizeof sceneResources, sceneResources},
    {0x21dad, 0xbb1, NULL},
    {0x2295e, 0xaa, NULL},
    {0x22a08, 0x50e, NULL},
    {0x22f36, 0x160, NULL},
    {0x2309e, 0x49a, NULL},
    {0x23558, 0x3ae, NULL},
    {0x23906, 0x1b8, NULL},
    {0x23abe, 0x3b, NULL},
    {0x23af9, 0x2c, NULL},
    {0x23b25, 0x2c, NULL},
    {0x23b51, 0x553, NULL},
    {0x240d8, 0x5a0, NULL},
    {0x2469d, 0x78, NULL},
    {0x24715, 0x19a, NULL},
    {0x248af, 0x24, NULL},
    {0x248f8, 0x26, NULL},
    {0x2491e, 0x27, NULL},
    {0x24945, 0x44c, NULL},
    {0x24d9b, 0x7ab, NULL},
    {0x25546, 0x315, NULL},
    {0x2585b, 0xdc, NULL},
    {0x259f7, 0x61, NULL},
    {0x28000, 0x4e5, NULL},
    {0x284e5, 0x2a, NULL},
    {0x2850f, 0x51, NULL},
    {0x28560, 0xaa, NULL},
    {0x2860a, 0xb6, NULL},
    {0x286c0, 0x5d, NULL},
    {0x2871d, 0x55, NULL},
    {0x28772, 0x115, NULL},
    {0x28887, 0x2af, NULL},
    {0x28b36, 0x278, NULL},
    {0x28dae, 0x16, NULL},
    {0x28dc4, 0x4e0, NULL},
    {0x292a4, 0xc2, NULL},
    {0x29366, sizeof ki_gain, ki_gain},
    {0x2936b, sizeof ki_cost_percent, ki_cost_percent},
    {0x29370, 0x259, NULL},
    {0x295c9, 0x10e, NULL},
    {0x296d7, 0x2a, NULL},
    {0x29701, 0xc8, NULL},
    {0x297c9, 0x442, NULL},
    {0x29c0b, sizeof poseDirections, poseDirections},
    {0x29c17, sizeof distances, distances},
    {0x29c57, 0x140, NULL},
    {0x29d97, 0x12a, NULL}, {0x29ec1, 0x46, NULL},
    {0x29f07, 0xa1, NULL},
    {0x29fa8, 0x82, NULL},
    {0x2a02a, 0x14, NULL},
    {0x2a03e, sizeof profiles.costs, profiles.costs},
    {0x2a056, 0xe0, NULL},
    {0x2a136, 0x29, NULL},
    {0x2a17f, 0x13f, NULL},
    {0x2a2be, 0xd6, NULL},
    {0x2a394, 0x27e, NULL},
    {0x2a612, 0x71, NULL},
    {0x2a683, 0x1f8, NULL},
    {0x2a87b, 0x105, NULL},
    {0x2a980, sizeof disableDurations, (const uint8_t *)disableDurations},
    {0x2a988, sizeof slotMasks, slotMasks},
    {0x2a99a, sizeof kiDrainDivisors, (const uint8_t *)kiDrainDivisors},
    {0x2a9aa, 0x80, NULL},
    {0x2aa2a, 0x136, NULL},
    {0x2ab60, 0xa3, NULL},
    {0x2ac03, 0x23, NULL},
    {0x2ac26, 0x16a, NULL},
    {0x2ad90, 13, NULL},
    {0x2ad9d, 0x2a, NULL},
    {0x2adc7, 0xce, NULL},
    {0x2ae95, 0x42, NULL},
    {0x2aed7, 0x2c6, NULL},
    {0x2b19d, 0x71, NULL},
    {0x2b20e, 0xab, NULL},
    {0x2b2b9, 0x134, NULL},
    {0x2b3ed, sizeof profiles.front, (const uint8_t *)profiles.front},
    {0x2b415, 0x15d, NULL},
    {0x2b572, 0x22, NULL},
    {0x2b594, 0x4f, NULL},
    {0x2b5e3, 0x72, NULL},
    {0x2b655, 0x5d, NULL},
    {0x2b6b2, 0x321, NULL},
    {0x2b9d3, 0x31, NULL},
    {0x2ba04, 0x87, NULL},
    {0x2ba8b, 0x166, NULL},
    {0x2bbf1, 0x14a, NULL},
    {0x2bd3b, 0x340, NULL},
    {0x2c07b, 0x141, NULL},
    {0x2c1bc, sizeof flashes, flashes},
    {0x2c1c8, 0xab, NULL},
    {0x2c2b3, 0x19d, NULL},
    {0x2c450, sizeof battle_exit_states, battle_exit_states},
    {0x2c45f, 0x4be, NULL},
    {0x2c91d, 0x1dd, NULL},
    {0x2cafa, 0x10a, NULL},
    {0x2cc04, 0x8e, NULL},
    {0x2cc92, 0x276, NULL},
    {0x2cf08, 0x210, NULL},
    {0x2d118, 0xc9, NULL},
    {0x2d1e1, 0xac, NULL},
    {0x2d28d, 0x79, NULL},
    {0x2d306, 0x102, NULL},
    {0x2d408, 0x129, NULL},
    {0x2d531, 0x29d, NULL},
    {0x2d7ce, 0x10d, NULL},
    {0x2d8db, 0x32, NULL},
    {0x2d90d, 0x180, NULL},
    {0x2da8d, 0x29c, NULL},
    {0x2dd29, 0x13a, NULL},
    {0x2de63, sizeof variants, variants},
    {0x2dea1, 0x11, NULL},
    {0x2deb2, sizeof attack_effect_ids, attack_effect_ids},
    {0x2dec3, 0xff, NULL},
    {0x2dfe3, 0x35, NULL},
    {0x2e018, 0x99, NULL}, {0x2e102, 0x1729, NULL},
    {0x2f82b, 0x5b, NULL}, {0x2f8a1, 0x758, NULL},
    {0x36835, 0x29f, NULL}, {0x36ad4, 0xed, NULL}, {0x36bc1, 0x1a8, NULL},
    {0x36d69, 0x485, NULL},
    {0x3d79e, sizeof menuTail, menuTail}, {0x681a0, sizeof guestColors, guestColors},
    {0x66be6, radarSize, radarArt},
    {0x68200, sizeof profiles.identities, profiles.identities},
    {0x68269, sizeof profiles.rates, profiles.rates},
    {0x6829e, sizeof profiles.cards, profiles.cards},
    {0x68370, sizeof profiles.targets, profiles.targets},
    {0x683d9, sizeof profiles.retreat, profiles.retreat},
    {0x80000, 0x1ed, NULL},
    {0x801ed, sizeof effects, effects},
    {0x9eb47, 0x58, NULL},
    {0xd711a, 0x245, NULL},
    {0xd735f, sizeof radar_radius, radar_radius},
    /* Unused edge widths and zoom shifts. Projection stops at row 24. */
    {0xd7377,7,(const uint8_t[]){11,8,5,3,4,5,6}},
    {0xd737e, 0x248, NULL},
    {0xd75c6, sizeof radarData, radarData},
    {0xd78ba,199,NULL}, {0xd7989,256,NULL}, {0xd7b6e,27,NULL}, {0xd7b99,31,NULL},
    {0xe0000, 0x191, NULL},
    {0xe8000,0x13b,NULL}, {0xe813b,sizeof windows,windows},
    {0xe82b3,0x192,NULL}, {0xe8445,sizeof schools,schools}, {0xe8453,0x19e,NULL},
    {0xe875f, 0x209, NULL}, {0xe89d1, 0x27, NULL}, {0xe8a77, 0xe, NULL},
    {0xe8a85, 0x38, NULL}, {0xe8abd, 0x89, NULL}, {0xe8b46, 0x96, NULL},
    {0xe8bdc, sizeof yajirobe, yajirobe},
    {0xe8bfc, 0x37, NULL},
    {0xe8c33, 0x34, NULL},
    {0xe8cd0, sizeof profiles.ranks, profiles.ranks},
    {0xe8d70, sizeof enemy_suits, enemy_suits},
    {0xe8d80,sizeof uploads,uploads},
    {0xe8df4, sizeof attack_conditions, attack_conditions},
    {0xe8e0b, sizeof basic_lines, basic_lines},
    {0xe8e3a, sizeof technique_lines, technique_lines},
    {0xe8e7b, sizeof profiles.boosts, profiles.boosts},
    {0xe8fab,sizeof move_rules,move_rules},
    {0xe934e, sizeof card_drops, (const uint8_t *)card_drops},
    {0xe950e,sizeof headbutt,headbutt}, {0xe9522,sizeof guestActor,guestActor},
    {0xe95a8,1,(const uint8_t[]){6}}, /* Before the basic action list. */
    {0xf4caa,sizeof guestSprite,guestSprite}, {0xf4d6e,sizeof sparePalette,sparePalette},
    {0xf00d0, sizeof speechActor, speechActor},
    {0xf00f8, sizeof exerciseActor, exerciseActor},
    {0xf01ca, sizeof speechTarget, speechTarget},
    {0xf01f2, sizeof exerciseTarget, exerciseTarget},
    {0xe8000+SPEECH_START, sizeof speech, speech},
    {0xf3c70, sizeof closeups, closeups[0]},
    {0xf3cd8, sizeof transformed, transformed},
    {0xe8000+EXERCISE_START, sizeof exercise, exercise}
  };
  enum { FIXED_COUNT = sizeof fixed / sizeof fixed[0] };
  Section sections[FIXED_COUNT + FILL_COUNT + PALETTE_SLOTS + MAX_ART_SECTIONS + SCREEN_SECTIONS + MAX_PORTRAIT_SECTIONS + LANDSCAPE_SECTIONS + MAX_FIELD_SECTIONS + MAX_CAST_SECTIONS + TRAVEL_SECTIONS + CONVERSATION_SECTIONS + MESSAGE_SECTIONS + NAME_SECTIONS + STORY_SECTIONS + NIMBUS_SECTIONS + TITLE_SECTIONS + FLYER_SECTIONS + IMPACT_SECTIONS + AUDIO_SECTIONS + MENU_SECTIONS + APE_SECTIONS + EFFECT_MAP_SECTIONS + TRAINING_MOTION_SECTIONS + MELEE_SECTIONS + TECHNIQUE_SECTIONS + SPECIAL_MOVE_SECTIONS + BATTLE_SCENE_SECTIONS];
  memcpy(sections, fixed, sizeof fixed);
  size_t artCount = pack_sprite_sections(sections+FIXED_COUNT);
  if(!artCount) {
    fprintf(stderr, "Cannot encode fighter sprites\n");
    return 0;
  }
  if(!pack_screen_sections(sections+FIXED_COUNT+artCount)) {
    fprintf(stderr, "Cannot encode battle screen graphics\n");
    return 0;
  }
  artCount += SCREEN_SECTIONS;
  size_t portraits = pack_portrait_sections(sections+FIXED_COUNT+artCount);
  if(!portraits) {
    fprintf(stderr, "Cannot encode actor portraits\n");
    return 0;
  }
  artCount += portraits;
  if(!pack_landscapes(sections+FIXED_COUNT+artCount)) {
    fprintf(stderr, "Cannot encode landscapes\n");
    return 0;
  }
  artCount += LANDSCAPE_SECTIONS;
  size_t field = pack_field_art(sections+FIXED_COUNT+artCount);
  if(!field) {
    fprintf(stderr, "Cannot encode field sprites and scenery\n");
    return 0;
  }
  artCount += field;
  size_t cast = pack_cast(sections+FIXED_COUNT+artCount);
  if(!cast) {
    fprintf(stderr, "Cannot encode actor poses and residents\n");
    return 0;
  }
  artCount += cast;
  if(!pack_travel(sections+FIXED_COUNT+artCount)) {
    fprintf(stderr, "Cannot encode travel and encounter tables\n");
    return 0;
  }
  artCount += TRAVEL_SECTIONS;
  if(!pack_conversations(sections+FIXED_COUNT+artCount)) {
    fprintf(stderr, "Cannot encode dialogue branches and scripts\n");
    return 0;
  }
  artCount += CONVERSATION_SECTIONS;
  if(!pack_messages(sections+FIXED_COUNT+artCount)) {
    fprintf(stderr, "Cannot encode Japanese dialogue\n");
    return 0;
  }
  artCount += MESSAGE_SECTIONS;
  if(!pack_actor_names(sections+FIXED_COUNT+artCount)) {
    fprintf(stderr, "Cannot encode fighter and technique names\n");
    return 0;
  }
  artCount += NAME_SECTIONS;
  if(!pack_story(sections+FIXED_COUNT+artCount)) {
    fprintf(stderr, "Cannot encode story program\n");
    return 0;
  }
  artCount += STORY_SECTIONS;
  if(!pack_nimbus(sections+FIXED_COUNT+artCount)) {
    fprintf(stderr, "Cannot encode the Flying Nimbus opening\n");
    return 0;
  }
  artCount += NIMBUS_SECTIONS;
  if(!pack_title(sections+FIXED_COUNT+artCount)) {
    fprintf(stderr, "Cannot encode the title screen\n");
    return 0;
  }
  artCount += TITLE_SECTIONS;
  if(!pack_flyers(sections+FIXED_COUNT+artCount)) {
    fprintf(stderr, "Cannot encode flight drawings\n");
    return 0;
  }
  artCount += FLYER_SECTIONS;
  if(!pack_impacts(sections+FIXED_COUNT+artCount)) {
    fprintf(stderr, "Cannot encode battle landscapes\n");
    return 0;
  }
  artCount += IMPACT_SECTIONS;
  if(!pack_audio(sections+FIXED_COUNT+artCount)) {
    fprintf(stderr, "Cannot encode sound banks\n");
    return 0;
  }
  artCount += AUDIO_SECTIONS;
  if(!pack_menu_sections(sections,FIXED_COUNT+artCount)) {
    fprintf(stderr,"Cannot encode menu blocks\n");
    return 0;
  }
  artCount += MENU_SECTIONS;
  if(!pack_ape_art(sections+FIXED_COUNT+artCount)) {
    fprintf(stderr,"Invalid Great Ape art\n");
    return 0;
  }
  artCount += APE_SECTIONS;
  if(!pack_effect_maps(sections+FIXED_COUNT+artCount)) {
    fprintf(stderr,"Cannot encode battle effect maps\n");
    return 0;
  }
  artCount += EFFECT_MAP_SECTIONS;
  if(!pack_training_motion(sections+FIXED_COUNT+artCount)) {
    fprintf(stderr,"Cannot encode training motions\n");
    return 0;
  }
  artCount += TRAINING_MOTION_SECTIONS;
  if(!pack_melee(sections+FIXED_COUNT+artCount)) {
    fprintf(stderr,"Cannot encode melee scripts\n");
    return 0;
  }
  artCount += MELEE_SECTIONS;
  if(!pack_techniques(sections+FIXED_COUNT+artCount)) {
    fprintf(stderr,"Cannot encode technique scripts\n");
    return 0;
  }
  artCount += TECHNIQUE_SECTIONS;
  pack_special_moves(sections+FIXED_COUNT+artCount);
  artCount += SPECIAL_MOVE_SECTIONS;
  pack_scripted_battles(sections+FIXED_COUNT+artCount);
  artCount += BATTLE_SCENE_SECTIONS;
  size_t filled = 0;
  for(unsigned i = 0; i < FILL_COUNT; i++) {
    size_t length = padding[i].end-padding[i].start;
    if(!length || length > sizeof fill) return 0;
    sections[FIXED_COUNT+artCount++] = (Section){padding[i].start,length,fill};
    filled += length;
  }
  /* Each 128-byte map palette occupies a 256-byte slot. Earth and
   * Namek use the final 64 bytes for their animated water colors. */
  static const uint8_t blank[128] = {0};
  for(unsigned i = 0; i < PALETTE_SLOTS; i++) {
    size_t length = i == ROOM_SCHEMES || i == ROOM_SCHEMES+1 ? 64 : 128;
    const uint8_t *bytes = i >= ROOM_SCHEMES+2 && i+1 < PALETTE_SLOTS ? fill : blank;
    sections[FIXED_COUNT+artCount++] = (Section){0x64a80+256*i,length,bytes};
    filled += length;
  }
  qsort(sections, FIXED_COUNT+artCount, sizeof *sections, by_offset);
  size_t cursor = 0, assembled = 0, generated = 0;
  for(unsigned i = 0; i < FIXED_COUNT+artCount; i++) {
    size_t start = sections[i].start, length = sections[i].length;
    if(start < cursor || start >= size || length > size-start) {
      fprintf(stderr, "Overlapping or out-of-range section at 0x%06zx\n", start);
      return 0;
    }
    /* Only the two sound processor programs still require original
     * code. Refuse a missing section anywhere else, including padding. */
    if(start > cursor) {
      static const struct { size_t begin, end; } driver[] = {
        {0xc00d8,0xc0d61}, {0xc0dc4,0xc11f8},
        {0xcb97c,0xcc605}, {0xcc668,0xcca9c},
      };
      bool allowed = false;
      for(unsigned j = 0; j < sizeof driver / sizeof *driver; j++)
        if(cursor == driver[j].begin && start == driver[j].end) allowed = true;
      if(!allowed) {
        fprintf(stderr,"Missing source at file offset 0x%06zx\n",cursor);
        return 0;
      }
      memcpy(image+cursor, original+cursor, start-cursor);
    }
    if(sections[i].data) {
      memcpy(image+start, sections[i].data, length);
      generated += length;
    } else {
      if(fread(image+start, 1, length, linked) != length) {
        fprintf(stderr, "Incomplete linked section at 0x%06zx\n", start);
        return 0;
      }
      assembled += length;
    }
    cursor = start+length;
  }
  if(fgetc(linked) != EOF || ferror(linked)) {
    fprintf(stderr, "Unexpected linked section layout\n");
    return 0;
  }
  if(cursor != size) {
    fprintf(stderr,"Incomplete image at file offset 0x%06zx\n",cursor);
    return 0;
  }

  /* training.s reserves each immediate operand with its house index.
   * Check the instruction layout before resolving the building IDs. */
  for(unsigned i = 0; i < TRAINING_HOUSES; i++) {
    uint8_t *compare = image + 0x158b4 + i*6;
    if(compare[0] != 0xc9 || compare[1] != i) {
      fprintf(stderr, "Invalid training house operand %u\n", i);
      return 0;
    }
    compare[1] = training_opponents.buildings[i];
  }
  assembled -= TRAINING_HOUSES;
  generated += TRAINING_HOUSES;

  for(unsigned i = 0; i < DEFEAT_OPPONENTS; i++) {
    uint8_t *compare = image + 0x159df + i*5;
    if(compare[0] != 0xc9 || compare[1] != i) {
      fprintf(stderr, "Invalid defeat opponent operand %u\n", i);
      return 0;
    }
    compare[1] = defeat_opponents[i];
  }
  assembled -= DEFEAT_OPPONENTS;
  generated += DEFEAT_OPPONENTS;

  /* Each checksum/complement byte pair contributes 255 to the sum. */
  unsigned sum = 510;
  for(size_t i = 0; i < size; i++)
    if(i < CHECKSUM || i >= CHECKSUM+4) sum += image[i];
  put_word(image+CHECKSUM, ~sum);
  put_word(image+CHECKSUM+2, sum);

  char hash[65];
  dbz_sha256(image, size, hash);
  if(strcmp(hash, DBZ_ROM_SHA256) || memcmp(original, image, size)) {
    for(size_t i = 0; i < size; i++) {
      if(original[i] != image[i] && (i < CHECKSUM || i >= CHECKSUM+4)) {
        fprintf(stderr, "Mismatch at file offset 0x%06zx: expected %02x, built %02x\n",
                i, original[i], image[i]);
        break;
      }
    }
    fprintf(stderr, "Rebuild rejected, SHA-256 %s\n", hash);
    return 0;
  }
  printf("Partial rebuild of %zu bytes\n", size);
  printf("  %zu assembled code, 60 header and vectors, 4 checksum, %zu C tables, graphics and sound, %zu bank fill\n",
         assembled-64, generated-filled, filled);
  printf("  %zu reconstructed, %zu copied from Rev 1\n",
         assembled+generated, size-assembled-generated);
  printf("Verified byte for byte, SHA-256 %s\n", hash);
  return 1;
}

int main(int argc, char **argv) {
  if(argc != 4) {
    fprintf(stderr, "Usage: dbz-rebuild original.sfc sections.bin new-output.sfc\n");
    return 1;
  }
  size_t size;
  uint8_t *original = dbz_read_rom(argv[1], &size);
  if(!original) return 1;
  FILE *linked = fopen(argv[2], "rb");
  uint8_t *image = malloc(size);
  if(!linked) perror(argv[2]);
  int ok = linked && image && build(original, image, size, linked);
  if(linked) fclose(linked);
  if(ok) {
    /* Never truncate the source image, including through a symlink. */
    FILE *out = fopen(argv[3], "wbx");
    if(!out) {
      perror(argv[3]);
      ok = 0;
    } else {
      ok = fwrite(image, 1, size, out) == size;
      if(fclose(out)) ok = 0;
      if(!ok) {
        fprintf(stderr, "Could not write %s\n", argv[3]);
        remove(argv[3]);
      }
    }
  }
  free(image);
  free(original);
  return ok ? 0 : 1;
}
