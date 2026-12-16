#include "story_assets.h"
#include "engine/scenery.h"
#include "dialogue_assets.h"

enum { EVENT_TABLE = 0x35109, FIRST = 0xd1af, LIMIT = 0xdfae, BANK = 0x28000 };
static unsigned word(const uint8_t *p) { return p[0] + 256u*p[1]; }

/* $03:AC4C dispatches the original byte codes. Zero lengths reject
 * unused opcodes whose boundaries are unknown. */
static const uint8_t lengths[] = {
  0,1,0,6,3,3,2,2,0,0,0,4,2,2,7,0,2,5,3,4,
  0,0,1,2,0,0,3,2,3,4,4,3,1,2,1,1,3,3,1,2,
  2,2,2,2,7,1,2,3,3,1
};

StoryProgram story_program(const StoryAssets *assets) {
  return (StoryProgram){assets->commands, REV1_COMMANDS, assets->entries, REV1_EVENTS};
}

/* Decode known assignments at the asset boundary. Never treat a script
 * destination as an address in the portable engine. */
static StoryCommand assignment(unsigned field, unsigned value) {
  StoryCommand c = {.value=value};
  if(field >= 0x170 && field < 0x190) {
    c.op = STORY_SET_FLAGS;
    c.detail = field - 0x170;
  } else if(field >= 0x1640 && field <= 0x1645) {
    c.op = STORY_SET_INSERT_BYTE;
    c.detail = field - 0x1640;
  } else switch(field) {
    case 0x24: c.op = STORY_TRANSITION; c.value &= 127; break;
    case 0x1e3: c.op = STORY_PLAYER_POSE; break;
    case 0x7b5: c.op = STORY_CLEAR_PORTRAIT; break;
    case 0xd00: if(!value) c.op = STORY_HIDE_SCREEN_ACTOR; break;
    case 0xd85: c.op = STORY_SHARED_PALETTE; break;
    case 0xd68: c.op = STORY_RESET_FLIGHT_PHASE; break;
    case 0x1186: c.op = STORY_ACTOR_FRAME; break;
    case 0x121f: c.op = STORY_PREPARE_TRANSITION; break;
    case 0x1228: c.op = STORY_SCENE_ART; break;
    case 0x15fa: c.op = STORY_RESET_RESULT; break;
    case 0x1610: case 0x1611: case 0x1612:
      c.op = STORY_SET_NUMBER_DIGIT;
      c.detail = field-0x1610;
      break;
    /* $03:ACD7 clears the command phase after every instruction.
     * The explicit clear in event 17 has no additional effect. */
    case 0x1da: if(!value) c.op = STORY_NOOP; break;
    case 0x725: if(!value) c.op = STORY_RESET_TEXT_TIMER; break;
    case 0xea1: if(!value) c.op = STORY_HIDE_ENEMIES; break;
    case 0x164f: if(!value) c.op = STORY_HIDE_OBJECT_ON_RETURN; break;
    case 0x165f: c.op = STORY_FIELD_STAGE; break;
    case 0x15e8: c.op = STORY_BATTLE_ANIMATION; break;
    case 0x1651: if(!value) c.op = STORY_RESET_GRAVITY; break;
    case 0x1652: c.op = STORY_RESTORE_BEFORE_BATTLE; c.value = !!(value&128); break;
    case 0x1661: c.op = STORY_BATTLE_STAGE; break;
    case 0x1662: c.op = STORY_INTERLUDE; break;
    case 0x1663: if(!value) c.op = STORY_RESET_INTERLUDE_PART; break;
    case 0x1664: c.op = STORY_SKIP_INTRO; c.value = !!(value&128); break;
    case 0x1665: c.op = STORY_INTRO_VARIANT; break;
    case 0x164b: c.op = STORY_BATTLE_VARIANT; break;
    case 0x164c: c.op = STORY_HERO_PATH; break;
    case 0x164d: c.op = STORY_LEVEL_GAIN; break;
    case 0x1671: case 0x1678:
      c.op = STORY_CLEAR_SCENE_ACTOR;
      c.value = (field-0x1671)/7;
      break;
    case 0x1d2: c.op = STORY_PLAYER_ART; break;
    case 0x1d3: c.op = STORY_FIELD_ART; break;
    case 0x1d4:
      c.op = STORY_OVERRIDE_PLAYER;
      c.detail = !!(value&128);
      c.value = value&7;
      break;
    case 0x1e2: c.op = STORY_PLAYER_KIND; break;
    case 0x1db: c.op = STORY_LOCK_CAMERA; c.value = !!(value&128); break;
    case 0x1a1: if(!value) c.op = STORY_LEAVE_ROOM; break;
    case 0x1ae: if(!value) c.op = STORY_RESET_BATTLE_MODE; break;
    case 0x1b0: if(!value) c.op = STORY_RESET_BATTLE_COUNT; break;
    case 0xd87: if(!value) c.op = STORY_CLEAR_CONTACT; break;
    case 0xd8b: if(!value) c.op = STORY_RESET_ZONE; break;
    case 0x1000: if(!value) c.op = STORY_CLEAR_OBJECT; break;
    case 0x1a0: c.op = STORY_SET_MAP; break;
    case 0x1bc: c.op = STORY_TRAVEL_MODE; break;
    case 0x1bd: c.op = STORY_SET_BUILDING; break;
    case 0x1d6: if(!value) c.op = STORY_RESET_TRAINING; break;
    case 0x1e4: if(!value) c.op = STORY_RESET_SESSIONS; break;
    case 0xc41:
      c.op = STORY_ESCAPE_RULE;
      c.value = value & 64 ? ESCAPE_BLOCKED : value & 32 ? ESCAPE_GUARANTEED : ESCAPE_NORMAL;
      break;
    case 0xd53: c.op = STORY_SET_REWARD; break;
    case 0xd59: c.op = STORY_FACE; break;
    case 0xea2: c.op = STORY_OPENING_RULE; c.value = !!(value & 32); break;
    case 0xea3: c.op = STORY_SET_GROUP; break;
    case 0x1180: case 0x1187: case 0x119c:
      c.op = STORY_SET_ACTOR;
      c.detail = (field-0x1180)/7;
      break;
  }
  return c;
}

/* Entries in the scene dispatch table at $03:B6A8. */
static StoryCommand scene_command(unsigned scene) {
  static const StoryCommand scenes[] = {
    [0] = {.op=STORY_FACE_PLAYER},
    [1] = {.op=STORY_SHOW_ENEMIES,.value=2048},
    [3] = {.op=STORY_DIALOGUE_FRAME},
    [7] = {.op=STORY_TRANSITION,.detail=0xa1},
    [9] = {.op=STORY_TAKE_OFF},
    [10] = {.op=STORY_LAND},
    [11] = {.op=STORY_ABOVE_PLAYER,.value=19},
    [12] = {.op=STORY_SWAP_ROSTER},
    [13] = {.op=STORY_REJOIN_OPENING,.value=1,.detail=FACE_UP,.position={504,528}},
    [14] = {.op=STORY_SEPARATE_PAIR},
    [15] = {.op=STORY_SELECT_OPPONENT,.value=2},
    [16] = {.op=STORY_SAVE_OPPONENT},
    [17] = {.op=STORY_REVIVE_LEADER,.value=6},
    [18] = {.op=STORY_FIXED_BATTLE},
    [19] = {.op=STORY_DIAGONAL_PASS},
    [20] = {.op=STORY_ADD_GUEST},
    [21] = {.op=STORY_OFFER_CARD},
    [22] = {.op=STORY_REPLACE_KIND,.value=40,.detail=39},
    [23] = {.op=STORY_REMOVE_KIND,.value=39,.detail=1},
    [24] = {.op=STORY_REMOVE_KIND},
    [25] = {.op=STORY_RECRUIT_PAIR},
    [26] = {.op=STORY_FIELD_BURST},
    [27] = {.op=STORY_HEALING_SCENE},
    [28] = {.op=STORY_CAPTURE_VIEW},
    [29] = {.op=STORY_REMOVE_KIND,.value=4,.detail=1},
    [31] = {.op=STORY_MERGE_FLAGS,.detail=19},
    [32] = {.op=STORY_RECORD_MAP},
    [33] = {.op=STORY_REFRESH_ROOM_CAST},
    [34] = {.op=STORY_ASCEND_TO_ROOM,.value=50,.detail=0xa1},
    [35] = {.op=STORY_ENTER_BUILDING,.value=63,.detail=0xa1},
    [36] = {.op=STORY_EXIT_BUILDING,.value=63,.detail=0xa1},
    [37] = {.op=STORY_FLY_IN,.value=19},
    [38] = {.op=STORY_LOCKED_ARRIVAL,.value=16,.position={1920,896},.detail=0xa1},
    [39] = {.op=STORY_DESCEND_GROUP,.value=8,.detail=0x82},
    [40] = {.op=STORY_FLANK_PLAYER},
    [41] = {.op=STORY_SOLO_LEADER},
    [42] = {.op=STORY_SNAPSHOT_PARTY},
    [43] = {.op=STORY_ENEMY_ART,.value=5},
    [44] = {.op=STORY_RAISE_WALKER},
    [45] = {.op=STORY_CLEAR_WALKERS},
    [46] = {.op=STORY_COUNT_LINES,.value=242},
    [47] = {.op=STORY_TRANSITION,.value=8,.detail=0x82},
    [48] = {.op=STORY_SOLO_BATTLE,.value=87,.detail=0x81,.position={512,1024}},
    [49] = {.op=STORY_SHAKE_AND_SCATTER},
    [50] = {.op=STORY_GUEST_LINE,.value=251,.detail=41,.position={1264,248}},
    [51] = {.op=STORY_CHECK_MEMBER,.value=2,.target=1},
    [52] = {.op=STORY_FLICKER_WALKER},
    [53] = {.op=STORY_REGROUP_PICCOLO},
    [54] = {.op=STORY_LEAD_WITH_PICCOLO},
    [55] = {.op=STORY_TRANSITION,.value=6,.detail=0x82},
    [56] = {.op=STORY_TRAIN_HERO},
    [57] = {.op=STORY_SET_RETURN_VIEW,.position={448,528}},
    [58] = {.op=STORY_GATHER_ALLIES},
    [59] = {.op=STORY_WALK_TO_POINT,.position={2176,2688}},
    [60] = {.op=STORY_REINFORCEMENTS,.value=86,.detail=0xa1},
    [62] = {.op=STORY_RETURN_LEADER},
    [64] = {.op=STORY_FIELD_DAMAGE,.value=294},
    [65] = {.op=STORY_OBJECT_BURST},
    [66] = {.op=STORY_RETURN_TO_MAP,.detail=0x81},
    [69] = {.op=STORY_SELECT_FIGHTERS},
    [70] = {.op=STORY_RECALL_PARTY},
    [71] = {.op=STORY_CHECK_PROGRESS},
    [72] = {.op=STORY_TRAINING_BURST},
    [73] = {.op=STORY_MOVE_GUEST_BACK,.value=12},
    [75] = {.op=STORY_TIMED_TRAINING,.value=132},
    [76] = {.op=STORY_CHECK_MEMBER,.value=5,.target=33,.detail=1},
    [77] = {.op=STORY_CHECK_MEMBER,.value=3,.target=24,.detail=1},
    [78] = {.op=STORY_SIDE_BATTLE,.value=2,.detail=132},
    [79] = {.op=STORY_COUNT_WIN},
    [80] = {.op=STORY_CHECK_TRAINING_HP},
    [81] = {.op=STORY_GRAVITY_WIN},
    [82] = {.op=STORY_GRAVITY_REWARD},
    [83] = {.op=STORY_GRAVITY_REMAINING},
    [84] = {.op=STORY_ROOM_FORK,.value=127,.detail=0xa1},
    [85] = {.op=STORY_CHECK_SURVIVORS},
    [86] = {.op=STORY_REPLACE_SCREEN_LEADER,.position={32,200}},
    [87] = {.op=STORY_KI_EXERCISE,.value=16,.detail=132},
    [88] = {.op=STORY_CHASE,.value=128,.detail=132},
    [89] = {.op=STORY_END_SIDE_EVENT},
    [90] = {.op=STORY_REMOVE_HERO},
    [91] = {.op=STORY_TRAIN_PARTY,.value=2},
    [92] = {.op=STORY_SAVE_FIELD_ART},
    [93] = {.op=STORY_CENTER_RETURN_VIEW},
    [94] = {.op=STORY_DISMISS_WALKERS,.value=39},
    [95] = {.op=STORY_FREEZE_CAST,.position={900,1968},.value=54,.detail=3},
    [96] = {.op=STORY_CLEAR_FROZEN_CAST,.value=32,.detail=54},
    [97] = {.op=STORY_RESUME_WALKERS},
    [98] = {.op=STORY_STAGE_PAIR,.position={512,1024},.value=16},
    [99] = {.op=STORY_REFRESH_FIELD_CAST},
    [100] = {.op=STORY_TRADE_PAIR},
    [101] = {.op=STORY_FLASH_PALETTE},
    [102] = {.op=STORY_FUSE_PICCOLO,.value=2,.detail=62},
    [103] = {.op=STORY_TRAIN_RESERVES},
    [104] = {.op=STORY_REMOVE_DRAGON_BALLS},
    [105] = {.op=STORY_SAVE_WALKERS},
    [106] = {.op=STORY_CHECK_CARD,.value=23},
    [107] = {.op=STORY_RESTORE_POWER},
    [109] = {.op=STORY_RESET_FORM,.value=1,.detail=66},
  };
  if(scene < sizeof scenes/sizeof *scenes && scenes[scene].op != STORY_UNKNOWN)
    return scenes[scene];
  return (StoryCommand){.op=STORY_SCENE,.value=scene};
}

static StoryCommand decode(const uint8_t *p) {
  unsigned arg = lengths[*p] > 1 ? p[1] : 0;
  switch(*p) {
    case 1: return (StoryCommand){.op=STORY_END};
    case 3: return (StoryCommand){.op=STORY_PLACE_ACTOR,.value=arg,.position={word(p+2),word(p+4)}};
    case 4: return (StoryCommand){.op=STORY_MOVE_ACTOR,.value=arg,.detail=p[2]};
    case 5: return (StoryCommand){.op=STORY_DIALOGUE,.value=word(p+1)};
    case 6: return (StoryCommand){.op=STORY_SOUND,.value=arg};
    case 7: return (StoryCommand){.op=STORY_MUSIC,.value=arg};
    case 11: return (StoryCommand){.op=STORY_IF_FLAG,.value=arg,.target=word(p+2)};
    case 12: return (StoryCommand){.op=STORY_SET_FLAG,.value=arg};
    case 13: return (StoryCommand){.op=STORY_CLEAR_FLAG,.value=arg};
    case 14: {
      /* The Rev 1 scenes use the first art table and alternate tiles.
       * Each pose takes 128 words in the sprite tile area. */
      unsigned tiles = word(p+3);
      if((p[2]&0xf1) != 0xa1 || tiles < 0x1000 || tiles >= 0x1800 || tiles%128)
        return (StoryCommand){.op=STORY_UNKNOWN};
      return (StoryCommand){.op=STORY_SHOW_SCREEN_ACTOR,.value=arg,.detail=(p[2]>>1)&7,
                            .target=(tiles-0x1000)/128,.position={p[6],p[5]}};
    }
    case 16: return (StoryCommand){.op=STORY_DELAY,.value=arg ? arg : 256};
    case 17: return (StoryCommand){.op=STORY_BATTLE,.value=arg,.detail=p[2],.target=word(p+3)};
    case 18: return (StoryCommand){.op=STORY_JUMP,.target=word(p+1)};
    case 19: return assignment(word(p+1), p[3]);
    case 22: return (StoryCommand){.op=STORY_CLEAR_WINDOW};
    case 23: return (StoryCommand){.op=STORY_WALK,.value=arg};
    case 26: return assignment(word(p+1), 0);
    case 27: return scene_command(arg);
    case 28: return (StoryCommand){.op=STORY_RECRUIT,.value=arg,.detail=p[2]};
    case 29: return (StoryCommand){.op=STORY_INSERT,.detail=arg,.value=256u*p[2]+p[3]};
    case 30: return (StoryCommand){.op=STORY_LOAD_BACKDROP,.value=arg,.detail=p[2],.target=p[3]};
    case 33: return (StoryCommand){.op=STORY_TRANSITION,.value=arg};
    case 36: case 40:
      if(arg != 15 && arg != 143) return (StoryCommand){.op=STORY_UNKNOWN};
      return (StoryCommand){.op=*p == 36 ? STORY_ACTOR_ART : STORY_SCREEN_EFFECT,
                            .value=*p == 36 ? p[2] : 0,.detail=arg == 143 ? FADE_OUT : FADE_IN};
    case 47:
      if(word(p+1) == 0x1b6) return (StoryCommand){.op=STORY_INCREMENT_ATTEMPTS};
      return (StoryCommand){.op=STORY_UNKNOWN};
    case 48: return (StoryCommand){.op=STORY_TRAINING_BATTLE,.target=word(p+1)};
    case 31: case 37: return (StoryCommand){.op=STORY_CALL,.value=*p==37,.target=word(p+1)};
    case 32: case 38: return (StoryCommand){.op=STORY_RETURN,.value=*p==38};
    case 34: return (StoryCommand){.op=STORY_SAVE_VIEW};
    case 35: return (StoryCommand){.op=STORY_RESTORE_VIEW};
    case 39: return (StoryCommand){.op=STORY_WALK_WITH_SCROLL,.value=arg};
    case 41: return (StoryCommand){.op=STORY_EFFECT,.value=arg};
    case 42: return (StoryCommand){.op=STORY_REMOVE_ACTOR,.value=arg};
    case 43: return (StoryCommand){.op=STORY_RESTORE_HERO,.value=arg};
    case 44: return (StoryCommand){.op=STORY_MAP_CHANGE,.value=p[2],.detail=arg,
                                  .position={word(p+3),word(p+5)}};
    case 45: return (StoryCommand){.op=STORY_KEEP_WINDOW};
    case 46: return (StoryCommand){.op=STORY_CHANGE_EVENT,.value=arg};
    case 49: return (StoryCommand){.op=STORY_SAVE_ORDER};
    default: return (StoryCommand){.op=STORY_UNKNOWN};
  }
}

static bool load_paths(StoryAssets *assets, const uint8_t *rom) {
  for(unsigned i = 0; i < REV1_PATHS; i++) {
    unsigned p = word(rom+BANK+LIMIT+2*i);
    if(p < 0xdfce || p >= 0xe035) return false;
    StoryPath *path = &assets->paths[i];
    path->count = 0;
    while(p < 0xe035 && rom[BANK+p] != 255) {
      if(p+3 > 0xe035 || path->count >= STORY_PATH_SEGMENTS) return false;
      const uint8_t *data = rom+BANK+p;
      if(data[0] > FACE_RIGHT || !data[2]) return false;
      path->segments[path->count++] = (StorySegment){data[0],data[1],data[2]};
      p += 3;
    }
    if(p == 0xe035 || !path->count) return false;
  }
  return true;
}

bool load_story_assets(StoryAssets *assets, const uint8_t *rom, size_t size) {
  if(!assets || !rom || size < BANK+0xe035 || !load_paths(assets, rom)) return false;
  for(unsigned i = 0; i < PICCOLO_POWER_ROWS; i++) {
    const uint8_t *row = rom+0x1c5ba+3*i;
    assets->piccoloPowers[i] = word(row)+65536u*row[2];
  }
  for(unsigned i = 0; i < GRAVITY_ROWS; i++)
    assets->gravityRewards[i] = word(rom+0x1cdb1+2*i);
  /* $05:C20D counts down before applying a repeated two-byte mask. */
  for(unsigned direction = 0; direction < 2; direction++) {
    for(unsigned frame = 0; frame < STORY_FADE_FRAMES; frame++) {
      unsigned index = (direction == FADE_OUT ? 16 : 0) + STORY_FADE_FRAMES-1-frame;
      const uint8_t *mask = rom+0x2c273+2*index;
      if(mask[0] != mask[1]) return false;
      assets->fade.masks[direction][frame] = mask[0];
    }
  }
  uint16_t indices[LIMIT-FIRST] = {0};
  unsigned offset = FIRST;
  for(unsigned i = 0; i < REV1_COMMANDS; i++) {
    if(offset >= LIMIT) return false;
    const uint8_t *p = rom+BANK+offset;
    if(*p >= sizeof lengths || !lengths[*p] || offset+lengths[*p] > LIMIT) return false;
    assets->offsets[i] = offset;
    indices[offset-FIRST] = i+1;
    assets->commands[i] = decode(p);
    /* A shared operand has three different consumers. Retain the
     * meaning selected by the following scene or the map return. */
    if(*p == 19 && word(p+1) == 0x164f && offset+6 <= LIMIT) {
      if(p[4] == 27 && p[5] == 24)
        assets->commands[i] = (StoryCommand){.op=STORY_SELECT_KIND,.value=p[3]};
      else if(p[4] == 27 && p[5] == 31)
        assets->commands[i] = (StoryCommand){.op=STORY_SELECT_FLAGS,.value=p[3]};
      else if(p[4] == 12 && p[5] == 24)
        assets->commands[i] = (StoryCommand){.op=STORY_HIDE_OBJECT_ON_RETURN,.value=!!(p[3]&128)};
    }
    offset += lengths[*p];
  }
  if(offset != LIMIT) return false;
  for(unsigned i = 0; i < REV1_EVENTS; i++) {
    unsigned start = word(rom+EVENT_TABLE+2*i);
    if(start < FIRST || start >= LIMIT || !indices[start-FIRST]) return false;
    assets->entries[i] = indices[start-FIRST]-1;
  }
  for(unsigned i = 0; i < REV1_COMMANDS; i++) {
    StoryCommand *c = &assets->commands[i];
    /* Scene 81 reads the win target from the same parameter used by
     * the party scenes for a growth path. */
    if(c->op == STORY_HERO_PATH && i+1 < REV1_COMMANDS &&
       assets->commands[i+1].op == STORY_GRAVITY_WIN) c->op = STORY_GRAVITY_GOAL;
    if((c->op == STORY_WALK || c->op == STORY_WALK_WITH_SCROLL) && c->value >= REV1_PATHS) return false;
    if(c->op == STORY_MOVE_ACTOR && c->detail >= REV1_PATHS) return false;
    if(c->op == STORY_DIALOGUE && c->value >= FIELD_SCRIPTS) return false;
    if(c->op == STORY_CHANGE_EVENT && c->value >= REV1_EVENTS) return false;
    /* $03:B969 skips twelve bytes after the scene operand to enter
     * event 1 at the same command as its battle victory branch. */
    if(c->op == STORY_REJOIN_OPENING) c->target = assets->offsets[i]+2+12;
    if(c->op == STORY_REJOIN_OPENING || c->op == STORY_BATTLE ||
       c->op == STORY_TRAINING_BATTLE || c->op == STORY_JUMP ||
       c->op == STORY_CALL || c->op == STORY_IF_FLAG) {
      unsigned dest = c->target;
      if(dest < FIRST || dest >= LIMIT || !indices[dest-FIRST]) return false;
      c->target = indices[dest-FIRST]-1;
    }
  }
  return true;
}

bool field_loss_rule(FieldLossRule *out, const uint8_t *rom, unsigned map, int building,
                     unsigned group) {
  if(!out || !rom || building < -1 || building >= BUILDING_COUNT) return false;
  if(group == 38) {
    *out = LOSS_GROUP_38;
    return true;
  }
  if(building >= 0) map = scenery_records[building].returnMap;
  if(map >= 32) return false;
  switch(rom[0x2a15f+map]) {
    case 0: *out = LOSS_NO_READY_HERO; break;
    case 1: *out = LOSS_GOKU_OR_PICCOLO; break;
    case 3: *out = LOSS_GOHAN; break;
    case 4: *out = LOSS_GOHAN_OR_PICCOLO; break;
    case 5: *out = LOSS_GOKU_OR_GOHAN; break;
    case 6: *out = LOSS_GOKU_AND_GOHAN; break;
    case 8: *out = LOSS_GOKU; break;
    case 9: *out = LOSS_PICCOLO; break;
    case 11: *out = LOSS_GOHAN_WITHOUT_GOKU; break;
    default: return false;
  }
  return true;
}
