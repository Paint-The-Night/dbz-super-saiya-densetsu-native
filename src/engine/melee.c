#include "ape_art.h"
#include "training_motion.h"
#include "profiles.h"
#include "story.h"
#include "melee.h"
#include "flyers.h"
#include "battle_screen.h"
#include "graphics.h"
#include "melee_art.inc"
#include "ki_aura.inc"
const EffectLayout effectLayouts[] = {
  {3,51,true,{{4,0},{6,0},{4,2},{4,4},{3,5},{2,6},{3,6},{2,7},{2,7}}},
  {4,27,true,{{3,0},{6,0},{4,2},{3,4},{2,6},{2,6},{2,6},{2,6}}},
  {7,13,true,{{3,0},{4,0},{3,2},{2,3},{2,3}}},
  {8,4,true,{{2,0},{3,0},{2,2},{2,2}}},
  {5,4,false,{{1,0},{2,0},{2,0},{3,0},{3,1},{2,2},{2,2},{2,2},{2,2},{2,2},
              {4,0},{4,0},{2,0}}},
  {4,35,false,{{1,0},{2,0},{3,0},{3,1},{3,2},{2,3},{2,3},{2,3},{2,3},{2,3},
               {2,3},{5,0},{4,0},{3,0}}},
  {2,71,false,{{1,0},{2,0},{3,0},{4,0},{4,1},{2,3},{3,3},{2,4},{2,4},{2,4},
               {2,4},{2,4},{3,3},{3,3},{6,0},{5,0},{4,0}}},
  {1,121,false,{{1,0},{2,0},{3,0},{4,0},{5,1},{4,2},{3,4},{3,4},{2,5},{3,5},
                {3,5},{2,5},{3,5},{2,5},{4,4},{3,4},{7,0},{6,0},{6,0}}},
  {10,12,false,{{2,9},{2,9},{2,9},{2,9}}}
};
#include "beam_art.inc"
#include "burst_art.inc"
#include "landing.h"
#include "portraits.h"
#include "recap.h"
#include "sprites.h"
#include <string.h>

#define COUNT(a) (sizeof(a)/sizeof((a)[0]))

/* One row in the cartridge's attack and guard lists becomes one step.
 * Each pair of pose changes takes two frames in addition to the delay. */
static const MeleeStep sideKick[] = {
  {7,5,7,4}, {9,10,11,0}, {6,8,7,3}, {7,9,7,5}, {6,10,7,2}, {10,8,13,0}, {7,9,7,6},
  {10,8,13,0}, {8,5,8,0},
};
static const MeleeStep descent[] = {
  {6,8,7,1}, {9,9,10,0}, {6,10,7,3}, {9,5,10,0}, {7,9,7,4}, {6,10,7,2}, {7,9,7,6},
  {8,8,10,0}, {7,9,7,5}, {10,5,8,0},
};
static const MeleeStep longFlurry[] = {
  {6,8,7,0}, {9,5,11,0}, {7,9,7,6}, {9,5,11,0}, {6,8,7,2}, {9,5,7,0}, {10,10,13,0},
  {12,17,9,7}, {10,9,13,0}, {13,5,9,6}, {10,8,13,0}, {12,17,9,8}, {10,5,13,0},
  {8,9,8,0},
};
static const MeleeStep uppercut[] = {
  {10,8,11,0}, {12,9,7,5}, {10,10,11,0}, {13,9,7,6}, {10,8,11,0}, {12,9,7,4},
  {10,10,11,0}, {16,17,7,7}, {17,10,10,0}, {16,18,7,8}, {9,10,10,0}, {8,8,8,0},
};
static const MeleeStep mixedFlurry[] = {
  {10,10,10,0}, {12,17,7,8}, {9,10,10,0}, {16,18,7,7}, {9,10,10,0}, {13,9,7,6},
  {9,9,10,0}, {6,8,7,3}, {7,9,7,4}, {6,8,7,1}, {8,5,10,0}, {7,9,7,5}, {10,5,8,0},
};

const Combination combinations[COMBINATIONS] = {
  {sideKick,COUNT(sideKick)},
  {descent,COUNT(descent)},
  {longFlurry,COUNT(longFlurry)},
  {uppercut,COUNT(uppercut)},
  {mixedFlurry,COUNT(mixedFlurry)},
};

const uint8_t contact_sets[SHEET_COUNT] = {
  [SHEET_GOKU]=7, [SHEET_PICCOLO]=7, [SHEET_RADITZ]=7, [SHEET_KAIWAREMAN]=3,
  [SHEET_GOHAN]=3, [SHEET_KRILLIN]=3, [SHEET_TIEN]=7, [SHEET_YAMCHA]=7, [SHEET_CHIAOTZU]=3,
  [SHEET_NAPPA]=2, [SHEET_VEGETA]=4, [SHEET_APPULE]=4, [SHEET_BANAN]=7, [SHEET_CUI]=4,
  [SHEET_DODORIA]=7, [SHEET_ZARBON]=7, [SHEET_ZARBONCHANGED]=7, [SHEET_NAIL]=7,
  [SHEET_GULDO]=5, [SHEET_RECOOME]=0, [SHEET_BURTER]=0, [SHEET_JEICE]=4, [SHEET_GINYU]=2,
  [SHEET_KINGKAI]=5, [SHEET_FRIEZA1]=5, [SHEET_FRIEZA2]=1, [SHEET_FRIEZA3]=1,
  [SHEET_FRIEZA4]=6, [SHEET_BUBBLES]=0, [SHEET_YAJIROBE]=0, [SHEET_DENDE]=0, [SHEET_GOHAN16]=0,
  [SHEET_VEGETA17]=0,
};

const ContactOffset contact_offsets[CONTACT_SETS][CONTACT_POINTS] = {
  {{16,23}, {17,14}, {15,4}, {23,16}, {24,7}, {22,-3}, {20,8}, {21,-7}, {0,36}, {16,0}},
  {{15,24}, {18,14}, {13,6}, {21,21}, {21,11}, {21,1}, {15,8}, {17,-6}, {0,36}, {16,0}},
  {{15,26}, {18,17}, {16,6}, {20,20}, {23,12}, {20,3}, {16,9}, {16,-4}, {8,28}, {12,0}},
  {{14,14}, {18,8}, {15,2}, {14,14}, {16,6}, {14,0}, {9,7}, {12,-4}, {0,20}, {10,0}},
  {{9,13}, {10,8}, {11,1}, {12,12}, {14,4}, {12,-4}, {8,9}, {9,-2}, {0,24}, {12,0}},
  {{8,17}, {11,8}, {8,-4}, {15,12}, {17,4}, {13,-6}, {12,8}, {10,-4}, {0,24}, {10,0}},
  {{9,18}, {12,12}, {12,2}, {14,12}, {16,4}, {13,-2}, {9,7}, {10,-4}, {0,24}, {10,0}},
  {{14,23}, {17,12}, {15,3}, {16,12}, {20,3}, {14,-4}, {9,7}, {10,-2}, {0,24}, {12,0}},
};

/* $05:DE63. The actor running a command can be the defender, but
 * the three effect families always look up the attacker's identity. */
static const EffectChoice firstEffects[] = {
  {F_RADITZ,2}, {F_SAIBAMAN,5}, {F_JINKOMAN,0x87}, {F_GOHAN,2},
  {F_NAPPA,2}, {F_VEGETA,2}, {F_DODORIA,2}, {F_GOMAN,2},
  {F_FRIEZA1,2}, {F_FRIEZA2,3}, {F_LEMON,0x87}, {F_PANIRA,0x87}
};
static const EffectChoice secondEffects[] = {{F_PICCOLO,1}};
static const EffectChoice thirdEffects[] = {
  {F_RADITZ,2}, {F_JINKOMAN,0x87}, {F_GOHAN,2}, {F_NAPPA,2},
  {F_VEGETA,2}, {F_LEMON,0x87}, {F_DODORIA,2}, {F_GOMAN,2},
  {F_APRICO,2}, {F_PANIRA,0x87}, {F_FRIEZA1,2}, {F_FRIEZA2,3}
};
const EffectFamily attack_effects[EFFECT_FAMILIES] = {
  {firstEffects,COUNT(firstEffects),0}, {secondEffects,COUNT(secondEffects),3},
  {thirdEffects,COUNT(thirdEffects),0}
};
const uint8_t attack_effect_ids[EFFECT_VARIANTS] = {
  16,17,18,19,21,22,23,16,16,16,16,16,24,25,20,26,27
};

bool select_attack_effect(uint8_t *out, uint8_t command, unsigned attacker, unsigned actor) {
  if(!out || actor >= REV1_ENEMIES || attacker >= REV1_ENEMIES) return false;
  if(command >= 0xf0) {
    *out = 7 + (command-0xf0);
  } else if(command >= 0xe0) {
    unsigned index = command-0xe0;
    if(index >= EFFECT_FAMILIES) return false;
    const EffectFamily *family = &attack_effects[index];
    unsigned id = base_identity(attacker);
    unsigned variant = family->fallback;
    for(unsigned i = 0; i < family->count; i++) {
      if(family->choices[i].fighter != id) continue;
      variant = family->choices[i].variant;
      break;
    }
    *out = variant & 0x80 ? 32 : attack_effect_ids[variant];
  } else {
    bool alternate = actor == F_GOHAN16 && (command == 0x91 || command == 0x92);
    *out = command + alternate;
  }
  return true;
}

const Combination *melee_opening(MeleeMove move) {
  switch(move) {
    case GUARDED_COMBO:
    case GUARDED_SIDE_KICK:
    case AIR_COMBO:
    case SIDE_KICK: return &combinations[0];
    case GUARDED_DESCENT:
    case GUARDED_CLIMB:
    case CLIMBING_STRIKE:
    case DESCENDING_COMBO:
    case DESCENDING_STRIKE: return &combinations[1];
    case AIR_CHASE: case GUARDED_CHASE: case CHASE_DODGE:
    case CHASE_STRIKE: return &combinations[2];
    case AIR_DOUBLE_STRIKE: case GUARDED_DOUBLE: case DOUBLE_DODGE:
    case DOUBLE_STRIKE: return &combinations[4];
    default: return &combinations[3];
  }
}

/* $05:DEC3 has separate attack and guard streams with matching waits.
 * The script clock pauses for sprite transfers on the display clock.
 * A new pose doesn't cancel a flash from an earlier step. */
CombinationFrame combination_frame(const Combination *sequence, unsigned tick, unsigned uploadFrames) {
  CombinationFrame frame = {.attack=9,.guard=9};
  for(unsigned i = 0; i < sequence->count; i++) {
    MeleeStep step = sequence->steps[i];
    frame.previousAttack = frame.attack;
    frame.attack = step.attack;
    frame.guard = step.guard;
    if(step.contact) {
      frame.point = step.contact;
      frame.flashAge = tick;
      frame.shortFlash = step.delay == 9;
    }
    unsigned duration = step.delay+uploadFrames;
    if(tick < duration) return frame;
    tick -= duration;
  }
  frame.finished = true;
  return frame;
}

/* $05:DF60. Contact points are numbered from one. Horizontal
 * positions outside the screen suppress the flash but keep the sound.
 * Vertical positions wrap within the sprite's eight-bit coordinate. */
bool melee_contact(EnemyPosition *out, unsigned sheet, unsigned point, bool targetLeft,
                   int x, int y) {
  if(!out || sheet >= SHEET_COUNT || !point || point > CONTACT_POINTS) return false;
  ContactOffset offset = contact_offsets[contact_sets[sheet]][point-1];
  unsigned column = (uint16_t)((unsigned)x + (targetLeft ? offset.x : -offset.x));
  if(column >= 256) return false;
  *out = (EnemyPosition){column,(uint8_t)((unsigned)y-offset.y)};
  return true;
}

/* Rev 1 $05:95F6 reads the pose still on screen when the guard
 * starts a contact. The new attack pose hasn't been loaded yet. */
SoundCue strike_sound(unsigned pose, bool oddFrame) {
  switch(pose) {
    case 6: case 7: case 15: return CUE_STRIKE;
    case 12: case 13: case 16: return CUE_HEAVY_STRIKE;
    default: return oddFrame ? CUE_HEAVY_STRIKE : CUE_STRIKE;
  }
}

/* The single kick and punch follow the same path. The pose also
 * selects the contact sound when the defender signals a hit. */
unsigned dash_strike_pose(bool powerStrike) {
  return powerStrike ? DASH_PUNCH : DASH_KICK;
}

SoundCue melee_sound(const MeleeScene *scene, unsigned tick) {
  MeleeMove move = scene->move;
  unsigned finish;
  SoundCue last;
  switch(move) {
    case GINYU_RUSH: {
      bool burter = scene->enemy == F_BURTER;
      if(tick == 187u+10*burter) return CUE_RUSH;
      if(!scene->grade && tick == 274u+12*burter) return CUE_DODGE;
      if(tick == (scene->grade == 1 ? 311u+13*burter : 300u+12*burter)) return CUE_END_RUSH;
      return CUE_SILENT;
    }
    case AIR_CHARGE: case BODY_CHARGE: case GUARDED_CHARGE: case CHARGE_DODGE:
      if(tick == 4) return CUE_DODGE;
      if(tick == 92) return CUE_RUSH;
      if(move == CHARGE_DODGE) {
        if(tick == 196u+scene->enemyAttacks) return CUE_DODGE;
        return tick == 211 ? CUE_END_RUSH : CUE_SILENT;
      }
      if(tick == 197u+scene->enemyAttacks) return CUE_HEAVY_STRIKE;
      return tick == (move == GUARDED_CHARGE ? 215u : 194u) ? CUE_END_RUSH : CUE_SILENT;
    case AIR_CHASE: case CHASE_STRIKE: case GUARDED_CHASE: case CHASE_DODGE:
      if(tick == 182 || tick == 200) return CUE_DODGE;
      finish = move == CHASE_DODGE ? 282+2*scene->enemyAttacks : 285+scene->enemyAttacks;
      last = move == CHASE_DODGE ? CUE_DODGE : CUE_STRIKE;
      break;
    case AIR_DOUBLE_STRIKE: case DOUBLE_STRIKE: case GUARDED_DOUBLE: case DOUBLE_DODGE:
      if(tick == 146) return CUE_HEAVY_STRIKE;
      if(tick == 259u-scene->enemyAttacks) return CUE_RUSH;
      /* A guard sustains the aura through contact. On a hit or
       * dodge the rush ends before the fighters cross. */
      if(move == DOUBLE_DODGE) {
        if(tick == 279u-scene->enemyAttacks) return CUE_END_RUSH;
        finish = 284;
        last = CUE_DODGE;
      } else {
        bool guard = move == GUARDED_DOUBLE;
        if(tick == (guard ? 304u : 283u)-scene->enemyAttacks) return CUE_END_RUSH;
        finish = guard ? 283 : 285-2*scene->enemyAttacks;
        last = scene->enemyAttacks ? CUE_HEAVY_STRIKE : CUE_STRIKE;
      }
      break;
    case APE_RUSH: case APE_RUSH_DODGE:
      if(tick == 1) return CUE_RUSH;
      return tick == 94u+2*scene->enemyAttacks ? CUE_END_RUSH : CUE_SILENT;
    case APE_PUNCH_DODGE: return tick == 130u-scene->enemyAttacks ? CUE_DODGE : CUE_SILENT;
    case FLYING_KICK_DODGE: return tick == 16u+scene->enemyAttacks ? CUE_DODGE : CUE_SILENT;
    case DROP_DODGE: return tick == 15 ? CUE_DODGE : CUE_SILENT;
    case UPWARD_DODGE: case RISING_KICK_DODGE: case LAUNCH_DODGE:
      return tick == 14 ? CUE_DODGE : CUE_SILENT;
    case FLYING_KICK: case GUARDED_KICK:
      if(tick != 14u+scene->enemyAttacks) return CUE_SILENT;
      return strike_sound(dash_strike_pose(scene->powerStrike),false);
    case SIDE_KICK: case AIR_COMBO: case GUARDED_SIDE_KICK: case GUARDED_COMBO:
      finish = 111; last = CUE_HEAVY_STRIKE; break;
    case DESCENDING_STRIKE: case DESCENDING_COMBO: case CLIMBING_STRIKE:
    case GUARDED_DESCENT: case GUARDED_CLIMB:
      finish = 113; last = CUE_STRIKE; break;
    case RISING_KICK: case GUARDED_RISE:
      finish = 151; last = CUE_HEAVY_STRIKE; break;
    case SKY_LAUNCH: case LAUNCH_COMBO: case GUARDED_LAUNCH:
      finish = 150; last = CUE_HEAVY_STRIKE; break;
    case DROP_STRIKE: case DROP_COMBO: case GUARDED_DROP:
      finish = 149; last = CUE_STRIKE; break;
    case DOWNWARD_STRIKE: case SHORT_FALL: case RECOVERING_FALL: case GUARDED_STRIKE:
      finish = 157; last = CUE_STRIKE; break;
    default: return CUE_SILENT;
  }
  if(tick == finish) {
    switch(move) {
      case GUARDED_COMBO: case GUARDED_SIDE_KICK: case GUARDED_DESCENT:
      case GUARDED_CLIMB: case GUARDED_RISE: case GUARDED_STRIKE: return CUE_SILENT;
      default: return last;
    }
  }

  /* The audio command leads the spark by three frames. In the
   * follow-up replay the enemy starts one frame earlier, reversing
   * the phase of the alternating strikes. */
  if(tick < 9) return CUE_SILENT;
  CombinationFrame frame = combination_frame(melee_opening(move),tick-9,2);
  return frame.point && !frame.flashAge ?
         strike_sound(frame.previousAttack,(tick+scene->enemyAttacks)&1) : CUE_SILENT;
}

MeleeMove melee_move(unsigned action, bool hit, unsigned grade) {
  /* Basic attack numbers index the Rev 1 action table. */
  static const struct { MeleeMove strike, miss; } moves[] = {
    {AIR_COMBO,         UPWARD_DODGE},
    {DESCENDING_STRIKE, UPWARD_DODGE},
    {AIR_CHASE,         CHASE_DODGE},
    {DOWNWARD_STRIKE,   UPWARD_DODGE},
    {SIDE_KICK,         UPWARD_DODGE},
    {CLIMBING_STRIKE,   UPWARD_DODGE},
    {CHASE_STRIKE,      CHASE_DODGE},
    {RISING_KICK,       RISING_KICK_DODGE},
    {SKY_LAUNCH,        LAUNCH_DODGE},
    {AIR_CHARGE,        CHARGE_DODGE},
    {BODY_CHARGE,       CHARGE_DODGE},
    {AIR_DOUBLE_STRIKE, DOUBLE_DODGE},
    {DOUBLE_STRIKE,     DOUBLE_DODGE},
    {DROP_STRIKE,       DROP_DODGE},
    {FLYING_KICK,       FLYING_KICK_DODGE},
    {FLYING_KICK,       FLYING_KICK_DODGE}
  };
  /* Actions 19 and 20 use the same dash as 14 and 15, with a punch
   * in place of the kick. The terrain still selects the background. */
  if(action == 19 || action == 20) action -= 5;
  if(action == 0x6e && grade <= 4) return hit ? APE_RUSH : APE_RUSH_DODGE;
  if(action == 0x6f && grade <= 4) return hit ? APE_DUEL : APE_DUEL_DODGE;
  if(action == 0x6d && grade <= 4) return hit ? APE_PUNCH : APE_PUNCH_DODGE;
  if(action >= COUNT(moves)) return MELEE_MOVES;
  if(!hit) return moves[action].miss;
  MeleeMove move = moves[action].strike;
  if(grade == 4) return move;
  if(grade < 2) {
    switch(move) {
      case FLYING_KICK: return GUARDED_KICK;
      case DOWNWARD_STRIKE: return GUARDED_STRIKE;
      case DROP_STRIKE: return GUARDED_DROP;
      case SKY_LAUNCH: return GUARDED_LAUNCH;
      case AIR_CHASE: case CHASE_STRIKE: return GUARDED_CHASE;
      case AIR_CHARGE: case BODY_CHARGE: return GUARDED_CHARGE;
      case AIR_DOUBLE_STRIKE: case DOUBLE_STRIKE: return GUARDED_DOUBLE;
      case AIR_COMBO: return GUARDED_COMBO;
      case DESCENDING_STRIKE: return GUARDED_DESCENT;
      case SIDE_KICK: return GUARDED_SIDE_KICK;
      case CLIMBING_STRIKE: return GUARDED_CLIMB;
      case RISING_KICK: return GUARDED_RISE;
      default: return MELEE_MOVES;
    }
  }
  if(move == DOWNWARD_STRIKE) {
    if(grade == 2) return RECOVERING_FALL;
    if(grade == 3) return SHORT_FALL;
  }
  /* Grade two recovers upright. Grades three and four share the recoil. */
  if(grade == 2 || grade == 3) {
    switch(move) {
      case DROP_STRIKE: return DROP_COMBO;
      case SKY_LAUNCH: return LAUNCH_COMBO;
      case DESCENDING_STRIKE: return DESCENDING_COMBO;
      case SIDE_KICK: return AIR_COMBO;
      case CHASE_STRIKE: return AIR_CHASE;
      case BODY_CHARGE: return AIR_CHARGE;
      case DOUBLE_STRIKE: return AIR_DOUBLE_STRIKE;
      case AIR_COMBO: case AIR_CHASE: case AIR_CHARGE: case AIR_DOUBLE_STRIKE:
      case CLIMBING_STRIKE: case RISING_KICK: case FLYING_KICK: return move;
      default: break;
    }
  }
  return MELEE_MOVES;
}

static bool pursuit_dodge(MeleeMove move) {
  return move == CHASE_DODGE || move == CHARGE_DODGE || move == DOUBLE_DODGE;
}

static bool guard_retreat(MeleeMove move) {
  return move == GUARDED_COMBO || move == GUARDED_SIDE_KICK || move == GUARDED_DESCENT ||
         move == GUARDED_CLIMB || move == GUARDED_RISE;
}

static bool pursuit_guard(MeleeMove move) {
  return move == GUARDED_CHASE || move == GUARDED_CHARGE || move == GUARDED_DOUBLE;
}

static bool ape_duel(MeleeMove move) {
  return move == APE_DUEL || move == APE_DUEL_DODGE;
}

static bool ape_rush(MeleeMove move) {
  return move == APE_RUSH || move == APE_RUSH_DODGE;
}

bool melee_involves_ape(MeleeMove move) {
  return ape_rush(move) || ape_duel(move) || move == APE_PUNCH || move == APE_PUNCH_DODGE;
}

bool melee_is_guard(MeleeMove move) {
  if(pursuit_guard(move) || move == GUARDED_LAUNCH) return true;
  return move == GUARDED_STRIKE || move == GUARDED_KICK || move == GUARDED_DROP || guard_retreat(move);
}

bool melee_is_dodge(MeleeMove move) {
  return move == APE_RUSH_DODGE || move == APE_DUEL_DODGE || move == APE_PUNCH_DODGE ||
         move == UPWARD_DODGE || move == RISING_KICK_DODGE || move == LAUNCH_DODGE ||
         move == DROP_DODGE || move == FLYING_KICK_DODGE || pursuit_dodge(move);
}

static bool supports_poses(unsigned fighter, MeleeMove move, bool striking, bool evading, bool powerStrike) {
  if(fighter >= REV1_ENEMIES || !fighter_sprites[fighter].colors ||
     fighter_stats[fighter].school >= COUNT(suit_symbols)) return false;
  unsigned sheet = fighter_sprites[fighter].sheet;
  SpriteTile tiles[MAX_POSE_TILES];
  bool needed[SHEET_SLOTS] = {[5]=true};
  if(move == GINYU_RUSH) {
    needed[0] = true;
    if(striking) needed[2] = needed[23] = true;
  } else if(ape_rush(move)) {
    needed[5] = false;
    needed[0] = needed[2] = true;
  } else if(melee_involves_ape(move)) {
    needed[5] = false;
    needed[0] = true;
    if(move == APE_PUNCH_DODGE) needed[10] = needed[11] = true;
  } else if(melee_is_dodge(move)) {
    if(move == FLYING_KICK_DODGE) needed[DASH_START] = needed[dash_strike_pose(powerStrike)] = striking;
    else {
      needed[9] = true;
      needed[6] = striking;
    }
    needed[10] = needed[11] = !striking;
  } else if(move == GUARDED_KICK) {
    needed[DASH_START] = needed[dash_strike_pose(powerStrike)] = striking;
    needed[0] = !striking;
  } else if(move == FLYING_KICK) {
    needed[DASH_START] = needed[dash_strike_pose(powerStrike)] = striking;
  } else if(move == BODY_CHARGE) {
    needed[9] = needed[10] = needed[2] = striking;
  } else {
    needed[9] = true;
    if(melee_is_guard(move)) needed[10] = true;
    if(move == GUARDED_SIDE_KICK || move == GUARDED_DESCENT || move == GUARDED_RISE)
      needed[8] = true;
    const Combination *sequence = melee_opening(move);
    for(unsigned i = 0; i < sequence->count; i++) {
      MeleeStep step = sequence->steps[i];
      needed[striking ? step.attack : step.guard] = true;
    }
    if(striking && !melee_is_guard(move)) {
      if(move == SIDE_KICK || move == AIR_COMBO) needed[12] = true;
      else if(move == DESCENDING_STRIKE || move == DESCENDING_COMBO || move == CLIMBING_STRIKE || move == CHASE_STRIKE) needed[6] = true;
      else if(move == DOUBLE_STRIKE) needed[2] = needed[16] = true;
      else needed[14] = needed[15] = true;
    }
  }
  if(!striking && !melee_is_dodge(move) && !melee_is_guard(move)) needed[0] = needed[3] = needed[4] = true;
  if(evading) needed[10] = needed[11] = true;
  for(unsigned slot = 0; slot < SHEET_SLOTS; slot++) {
    if(!needed[slot]) continue;
    const PoseLayout *layout = fighter_pose_layout(sheet,slot);
    if(!pose_fits(layout,read_fighter_pose(sheet,slot,tiles,MAX_POSE_TILES))) return false;
  }
  return true;
}

static unsigned exchange_duration(const MeleeScene *scene) {
  return scene->enemyAttacks ? 187 : 185;
}

bool melee_has_landing(MeleeMove move) {
  return move != GINYU_RUSH && !melee_involves_ape(move) && move != DROP_COMBO && move != LAUNCH_COMBO && !melee_is_dodge(move) && !melee_is_guard(move) && move != RECOVERING_FALL && move != SHORT_FALL &&
         move != FLYING_KICK && move != RISING_KICK && move != CLIMBING_STRIKE &&
         move != DESCENDING_COMBO && move != AIR_COMBO && move != AIR_CHASE && move != AIR_CHARGE && move != AIR_DOUBLE_STRIKE;
}

/* The pursuit and its camera cuts are shared up to the cliff transition. */
static MeleeMove pursuit_path(MeleeMove move) {
  if(move == AIR_CHASE || move == CHASE_DODGE || move == GUARDED_CHASE) return CHASE_STRIKE;
  if(move == AIR_CHARGE || move == CHARGE_DODGE || move == GUARDED_CHARGE) return BODY_CHARGE;
  if(move == AIR_DOUBLE_STRIKE || move == DOUBLE_DODGE || move == GUARDED_DOUBLE) return DOUBLE_STRIKE;
  return move;
}

static FallResult fall_result(const MeleeScene *scene) {
  if(scene->move == RECOVERING_FALL) return RECOVER_ABOVE_GROUND;
  return scene->stage == EARTH_SEA_STAGE || scene->stage == NAMEK_SEA_STAGE ? HIT_WATER : HIT_GROUND;
}

/* Measure through the last frame before the next shot or forced blank.
 * A few landscapes cut away two frames early as the panel clears. */
static unsigned pursuit_guard_duration(const MeleeScene *scene) {
  bool reverse = scene->enemyAttacks, ground = scene->grounded;
  bool zero = scene->grade == 0;
  LandingStage stage = scene->stage;
  if(scene->move == GUARDED_CHASE) {
    if(reverse) return !ground && (stage == EARTH_PLAIN_STAGE || stage == NAMEK_SEA_STAGE) ? 404 : 406;
    bool early = ground ? stage == EARTH_PLAIN_STAGE || stage == NAMEK_HILL_STAGE :
                          stage == EARTH_SEA_STAGE || (!zero && stage == EARTH_PLAIN_STAGE);
    return early ? 404 : 406;
  }
  if(scene->move == GUARDED_CHARGE) {
    if(reverse) return !ground && stage == NAMEK_SHORE_STAGE ? 314 : 316;
    bool early = stage == NAMEK_HILL_STAGE || (ground && stage == NAMEK_ROCK_STAGE) ||
                 (zero && stage == NAMEK_SEA_STAGE);
    return early ? 316 : 318;
  }
  if(reverse) return zero && stage == NAMEK_HILL_STAGE ? 406 : 408;
  return ground && stage == EARTH_PLAIN_STAGE ? 408 : 410;
}

/* The two 256-pixel pages alternate when the next opponent enters.
 * Only a hit pans the camera before the page switch. */
unsigned next_kick_offset(const MeleeScene *scene) {
  unsigned pan = scene->move == FLYING_KICK ? 96 : 0;
  return (scene->cameraOffset+pan+256)%512;
}

static unsigned kick_text_start(const MeleeScene *scene) {
  if(scene->move == GUARDED_KICK) return 44+scene->enemyAttacks;
  if(scene->move == FLYING_KICK_DODGE)
    return 100+scene->enemyAttacks+(scene->grounded ? GROUND_RISE_FRAMES : 0);
  return (scene->grade == 2 ? 75 : 92)+scene->enemyAttacks;
}

/* The printer sees the input two frames later. */
static unsigned fast_age(unsigned start, unsigned confirm) {
  if(!confirm) return 32;
  return confirm+2 > start ? confirm+2-start : 0;
}

static unsigned kick_fast_age(const MeleeScene *scene) {
  return fast_age(kick_text_start(scene),scene->confirmTick);
}

static unsigned kick_clear(const MeleeScene *scene) {
  unsigned target = scene->enemyAttacks ? scene->hero : scene->enemy;
  unsigned damage = scene->move == FLYING_KICK ? scene->damage : 0;
  unsigned frames = result_message_frames(target,damage,scene->move == FLYING_KICK_DODGE,
                                         kick_fast_age(scene));
  return kick_text_start(scene)+frames+60;
}

bool accelerate_kick_message(MeleeScene *scene, unsigned tick) {
  if(!scene->groupKick || scene->confirmTick || !tick ||
     tick+3 < kick_text_start(scene) || tick >= kick_clear(scene)-60) return false;
  scene->confirmTick = tick;
  return true;
}

enum { SPLASH_RESULT = 294 };
static unsigned defeat_fast_age(unsigned confirm, unsigned start);

unsigned melee_duration(const MeleeScene *scene) {
  if(scene && scene->cave && scene->move == UPWARD_DODGE) return 133;
  if(scene && scene->move == GINYU_RUSH) {
    unsigned frames = !scene->grade ? 339 : scene->grade == 1 ? 323 : scene->grade == 2 ? 331 : 349;
    return frames+(scene->enemy == F_BURTER ? 13 : 0);
  }
  if(scene && ape_rush(scene->move)) {
    if(scene->move == APE_RUSH_DODGE) return 241+2*scene->enemyAttacks;
    if(scene->grade < 2) return 149+scene->enemyAttacks;
    return (scene->grade == 2 ? 190 : 213)+2*scene->enemyAttacks;
  }
  if(scene && ape_duel(scene->move)) {
    unsigned frames = scene->move == APE_DUEL_DODGE ? 206 :
                      scene->grade < 2 ? 207 : scene->grade == 2 ? 258 : 289;
    return frames+scene->enemyAttacks;
  }
  if(scene && melee_involves_ape(scene->move)) {
    if(scene->move == APE_PUNCH_DODGE) return scene->enemyAttacks ? 193 : 209;
    if(scene->grade < 2) return scene->enemyAttacks ? 153 : 155;
    if(scene->grade == 2) return scene->enemyAttacks ? 174 : 178;
    return scene->enemyAttacks ? 192 : 195;
  }
  if(scene && scene->groupKick) return kick_clear(scene)+10;
  if(scene && pursuit_guard(scene->move)) return pursuit_guard_duration(scene);
  if(scene && scene->move == GUARDED_LAUNCH) {
    if(!scene->enemyAttacks) return 429;
    if(scene->stage == KAI_HOUSE_STAGE) return 414;
    bool early = scene->stage == NAMEK_SHORE_STAGE || (!scene->grade && scene->stage == EARTH_PLAIN_STAGE);
    return early ? 424 : 426;
  }
  if(scene && scene->move == CHASE_DODGE) return scene->grounded ? 472 : 454;
  if(scene && scene->move == CHARGE_DODGE) return scene->grounded ? 396 : 367;
  if(scene && scene->move == DOUBLE_DODGE) return scene->grounded ? 472 : 455;
  if(scene && melee_is_dodge(scene->move)) return 178+(scene->grounded ? GROUND_RISE_FRAMES : 0)+
    (scene->move == FLYING_KICK_DODGE ? 1+scene->enemyAttacks : 0);
  if(scene && scene->move == GUARDED_STRIKE) return 264;
  if(scene && scene->move == GUARDED_KICK) return 120;
  if(scene && scene->move == GUARDED_DROP)
    return scene->enemyAttacks && scene->stage == EARTH_PLAIN_STAGE ? 277 : 279;
  if(scene && guard_retreat(scene->move)) {
    if(scene->move == GUARDED_RISE) return 246;
    return scene->move == GUARDED_COMBO || scene->move == GUARDED_SIDE_KICK ? 212 : 214;
  }
  if(scene && scene->move == RECOVERING_FALL) return 336;
  if(scene && scene->move == SHORT_FALL) {
    if(scene->defeated) return scene->dismissTick ? scene->dismissTick+13 : SPLASH_RESULT+62;
    return (fall_result(scene) == HIT_WATER ? 396 : 346)+(scene->view != OPENING_VIEW);
  }
  if(scene && scene->grade == 2) {
    switch(scene->move) {
      case AIR_CHASE: return 438;
      case AIR_COMBO: return 270;
      case DESCENDING_COMBO: case CLIMBING_STRIKE: return 272;
      case FLYING_KICK: return 154;
      default: break;
    }
  }
  if(scene && scene->move == AIR_CHASE) return 460;
  if(scene && scene->move == AIR_CHARGE) return 376;
  if(scene && scene->move == AIR_DOUBLE_STRIKE)
    return scene->grounded && scene->grade == 3 ? 442 : 444;
  if(scene && scene->move == AIR_COMBO) return CLIMB_FRAMES-2;
  if(scene && (scene->move == CLIMBING_STRIKE || scene->move == DESCENDING_COMBO)) return CLIMB_FRAMES;
  if(scene && scene->move == RISING_KICK) {
    if(!scene->cave) return 340;
    if(scene->enemyAttacks) return 311;
    return scene->cave == CAVE_OPENING ? 309 : 307;
  }
  if(scene && scene->move == FLYING_KICK) return 180;
  if(scene && scene->move == DROP_COMBO) return DROP_COMBO_FRAMES;
  if(scene && scene->move == LAUNCH_COMBO) {
    if(scene->grade == 3) return 568;
    return scene->enemyAttacks || scene->stage == KAI_HOUSE_STAGE ? 540 : 554;
  }
  if(scene && scene->move == DROP_STRIKE) return drop_duration(scene->enemyAttacks);
  if(scene && scene->move == BODY_CHARGE) return 271+scene->enemyAttacks;
  if(scene && scene->move == DOUBLE_STRIKE) return 341;
  if(scene && scene->move == CHASE_STRIKE) return 331+scene->enemyAttacks;
  if(scene && scene->move == DESCENDING_STRIKE) return KICK_FRAMES+2;
  if(scene && scene->move == SIDE_KICK) return KICK_FRAMES;
  if(scene && scene->move == SKY_LAUNCH) return LAUNCH_FRAMES+(scene->grounded ? GROUND_RISE_FRAMES : 0);
  return scene ? exchange_duration(scene)+AIRBORNE_PAN_FRAMES : 0;
}

bool can_draw_melee(const MeleeScene *scene) {
  uint16_t card[6][4];
  if(!scene || (unsigned)scene->move >= MELEE_MOVES) return false;
  bool kai = (scene->grounded && melee_is_dodge(scene->move) && !pursuit_dodge(scene->move)) ||
             scene->move == GUARDED_RISE || scene->move == GUARDED_CLIMB ||
             scene->move == SKY_LAUNCH || scene->move == LAUNCH_COMBO || scene->move == GUARDED_LAUNCH ||
             scene->move == RISING_KICK || scene->move == CLIMBING_STRIKE;
  if(scene->cave && scene->move != RISING_KICK && (scene->move != UPWARD_DODGE || !scene->enemyAttacks)) return false;
  if(scene->cave && scene->grade != 3) return false;
  if((!scene->cave && !melee_involves_ape(scene->move) && (unsigned)scene->stage >= (kai ? LANDING_STAGES : KAI_HOUSE_STAGE)) ||
     !battle_card_tiles(card,scene->heroCard) || !battle_card_tiles(card,scene->enemyCard)) return false;
  unsigned actor = scene->enemyAttacks ? scene->enemy : scene->hero;
  unsigned target = scene->enemyAttacks ? scene->hero : scene->enemy;
  if(scene->move == GINYU_RUSH)
    return scene->enemyAttacks && (actor == F_GULDO || actor == F_BURTER) &&
           scene->grade <= 4 && !great_ape_form(target) &&
           supports_poses(actor,scene->move,true,false,false) &&
           supports_poses(target,scene->move,false,!scene->grade,false);
  if(ape_rush(scene->move))
    return scene->grade <= 4 && !great_ape_form(actor) && great_ape_form(target) &&
           supports_poses(actor,scene->move,true,false,false);
  if(ape_duel(scene->move))
    return scene->grade <= 4 && great_ape_form(actor) && great_ape_form(target);
  if(melee_involves_ape(scene->move))
    return scene->grade <= 4 && great_ape_form(actor) && !great_ape_form(target) &&
           supports_poses(target,scene->move,false,false,false);
  MeleeMove path = pursuit_path(scene->move);
  if(path == DROP_COMBO || path == GUARDED_DROP) path = DROP_STRIKE;
  if(path == LAUNCH_COMBO || path == GUARDED_LAUNCH) path = SKY_LAUNCH;
  if(path == RECOVERING_FALL || path == SHORT_FALL) path = DOWNWARD_STRIKE;
  return supports_poses(actor,path,true,false,scene->powerStrike) &&
         supports_poses(target,path,false,pursuit_dodge(scene->move),false);
}

/* $05:CE8B. Action $3A reverses the usual facing. The layer scrolls
 * under the camera, so its horizontal offset decreases on a right-side
 * fighter's advance. */
GreatApe great_ape_layer(unsigned fighter, bool rightSide, bool defender, bool reverse) {
  return (GreatApe){.mirrored=rightSide == reverse, .gohan=base_identity(fighter) == F_GOHAN,
                    .defender=defender, .visible=true};
}

void place_great_ape(GreatApe *ape, int x, int y) {
  ape->x = x;
  ape->y = y;
  ape->visible = true;
  ape->entering = false;
}

/* $8100 in a placement script defers the choice of edge until the
 * next movement command specifies advance or retreat. */
void enter_great_ape(GreatApe *ape, int y) {
  place_great_ape(ape,0,y);
  ape->entering = true;
}

bool move_great_ape(GreatApe *ape, bool retreat, uint8_t speed, uint8_t distance, uint8_t tempo) {
  int direction = ape->mirrored != retreat ? 1 : -1;
  if(ape->entering) {
    ape->x = -192*direction;
    ape->travelFrames = 0;
    ape->entering = false;
  }
  /* $05:CD38 drops the fractional pixels on every step, but keeps
   * them when checking how much of the scripted distance has elapsed. */
  unsigned stride = speed*tempo;
  ape->x += direction*(int)(stride/256);
  ape->travelFrames++;
  if(ape->travelFrames*stride < 256u*distance) return false;
  ape->travelFrames = 0;
  return true;
}

bool lower_great_ape(GreatApe *ape, unsigned stop, unsigned frame) {
  /* Zero requests the full swaying exit. Intermediate stops such as
   * row 32 leave the sprite available for the next pass. */
  if(!stop) {
    stop = 148;
    ape->x += frame%4 < 2 ? -2 : 2;
  }
  if(++ape->y < (int)stop) return false;
  if(stop == 1 || stop == 148) ape->visible = false;
  return true;
}

/* $05:C1EE. Recoome and Burter skip the entrance fade. A pending
 * pose upload consumes a tick but leaves the transfer buffer alone. */
bool tick_fighter_fade(FighterFade *fade, unsigned opponentSheet, uint8_t *mask) {
  if(!fade->leaving && (opponentSheet == SHEET_RECOOME || opponentSheet == SHEET_BURTER))
    fade->remaining = 0;
  if(!fade->remaining) return false;
  fade->remaining--;
  if(fade->reload) return false;
  *mask = actor_fade_mask(fade->leaving ? FADE_OUT : FADE_IN,fade->remaining);
  fade->reload = fade->remaining != 0;
  return true;
}

/* $05:C1C8 uses the base identity, including Goku's later forms. */
PoseLight fighter_light(unsigned fighter, bool gokuBoost, bool active, bool strong) {
  if(gokuBoost && base_identity(fighter) == F_GOKU) return RED_FLASH;
  if(!active) return NORMAL_POSE;
  return strong ? KNOCKOUT_FLASH : KI_FLASH;
}

/* $05:C116. Black outlines have their own highlight. Other inks
 * saturate independently in each five-bit channel. */
const FighterFlash fighter_flashes[FIGHTER_FLASH_COUNT] = {
  [RED_FLASH-1]      = {0x001f,0x001f},
  [KI_FLASH-1]       = {0x01ef,0x03ff},
  [KNOCKOUT_FLASH-1] = {0x3def,0x7fff}
};

static uint16_t flash_ink(uint16_t color, PoseLight light) {
  if(light <= NORMAL_POSE || light > KNOCKOUT_FLASH) return color;
  FighterFlash flash = fighter_flashes[light-1];
  if(!color) return flash.outline;
  unsigned bright = 0;
  for(unsigned shift = 0; shift < 15; shift += 5) {
    unsigned channel = (color>>shift & 31)+(flash.add>>shift & 31);
    bright |= (channel < 31 ? channel : 31)<<shift;
  }
  return bright;
}

bool tick_fighter_flash(Palette *current, const Palette *original, PoseLight light, unsigned frame) {
  if(light == NORMAL_POSE || frame%8 < 4) {
    *current = *original;
    return true;
  }
  if(frame%8 != 4) return false;
  for(unsigned i = 0; i < PALETTE_COLORS; i++)
    current->colors[i] = flash_ink(current->colors[i],light);
  return true;
}

/* $05:9B91. Vertical motion wins over the horizontal direction
 * encoded in the same pose. The sheet number uses its low five bits. */
const uint8_t poseDirections[ADJUSTED_POSES] = {6,10,5,0,9,0,2,10,0,8,0,9};
const uint8_t poseDistances[ALIGNMENT_SHEETS] = {
  2,2,2,3,3,3,2,2,3,1,2,2,2,2,2,2,
  2,2,3,1,1,2,1,3,3,1,1,2,0,0,0,0
};

PoseOffset battle_pose_offset(unsigned sheet, unsigned pose, bool mirrored) {
  if(pose < FIRST_ADJUSTED_POSE || pose >= FIRST_ADJUSTED_POSE+ADJUSTED_POSES)
    return (PoseOffset){0,0};
  unsigned direction = poseDirections[pose-FIRST_ADJUSTED_POSE];
  int distance = poseDistances[sheet%ALIGNMENT_SHEETS];
  if(direction & 4) return (PoseOffset){0,-distance};
  if(direction & 8) return (PoseOffset){0,distance};
  int dx = direction & 1 ? -distance : direction & 2 ? distance : 0;
  return (PoseOffset){mirrored ? -dx : dx,0};
}

static int pose_lift(unsigned fighter, unsigned pose) {
  return battle_pose_offset(battle_sprite(fighter,0,pose).sheet,pose,false).y;
}

/* $05:C07B changes Gohan's palette without changing his sheet. */
FighterSprite battle_sprite(unsigned fighter, unsigned action, unsigned pose) {
  if(fighter >= REV1_ENEMIES) return (FighterSprite){0};
  FighterSprite sprite = fighter_sprites[fighter];
  if(fighter == F_GOHAN && (action == 0x5c || pose == 30)) sprite.colors = COLORS_GOHAN63;
  return sprite;
}

/* $05:B045 places the pair before either motion script starts. The
 * guest check uses the original hero even when $44 substitutes a sprite. */
bool place_battle_fighter(FighterStart *out, const MeleeScene *scene, bool enemy,
                          unsigned action, unsigned substitute, bool gravity) {
  if(!out || !scene) return false;
  unsigned fighter = enemy ? scene->enemy : action == 0x44 ? substitute : scene->hero;
  if(fighter >= REV1_ENEMIES) return false;
  unsigned x = enemy ? 192 : 64, pose = 5;
  if(!enemy) {
    if(gravity) {
      bool centered = training_action(scene->enemyHp,scene->enemyMaxHp,false,0) == TRAINING_ACTION;
      x = centered ? 128 : 48;
      if(centered) pose = 23;
    }
    if(x != 128 && (scene->hero == F_YAJIROBE || scene->hero == 0x6b)) pose = 0;
  }
  bool visible = !great_ape_form(fighter);
  if(!visible) pose = 0;
  *out = (FighterStart){.fighter=fighter, .x=x, .y=visible ? 112 : 256, .pose=pose,
                        .mirror=enemy, .visible=visible, .sprite=battle_sprite(fighter,action,pose)};
  return true;
}

static bool paint_pose_tiles(uint8_t screen[][256][3], unsigned fighter, unsigned slot, int left, int top,
                           bool flip, bool tumble, bool reverse, unsigned columns, PoseLight light, bool clipTop) {
  if(fighter >= REV1_ENEMIES) return false;
  FighterSprite sprite = battle_sprite(fighter,0,slot);
  const uint16_t *colors = fighter_colors[sprite.colors];
  Palette lit;
  if(light != NORMAL_POSE) {
    /* Static poses sample the bright half of the cycle. */
    memcpy(lit.colors,colors,sizeof lit.colors);
    tick_fighter_flash(&lit,&lit,light,4);
    colors = lit.colors;
  }
  const PoseLayout *layout = fighter_pose_layout(sprite.sheet,slot);
  SpriteTile tiles[MAX_POSE_TILES];
  if(!pose_fits(layout,read_fighter_pose(sprite.sheet,slot,tiles,MAX_POSE_TILES)))
    return false;
  for(unsigned i = 0; i < layout->count; i++) {
    PoseOffset offset = layout->tiles[i];
    PosePiece piece = pose_piece(layout,i);
    bool reflect = flip != !!(piece.flips & POSE_FLIP_X);
    bool invert = tumble != !!(piece.flips & POSE_FLIP_Y);
    SpriteTile *tile = &tiles[piece.tile];
    int x = left+(flip ? -offset.x : offset.x);
    int y = top+(tumble ? -offset.y : offset.y);
    /* On entry the game drops whole tiles until the pose origin is visible. */
    /* The upward dodge drops the top row as its origin reaches zero. */
    if((clipTop || top+(tumble ? 8 : 0) < 0 || (!top && slot == 11)) && y <= 0) continue;
    for(int v = 0; v < 8; v++)
      for(int u = 0; u < 8; u++) {
        unsigned ink = (*tile)[invert ? 7-v : v][reflect ? 7-u : u];
        if(!ink || x+u < 0 || x+u >= 256 || y+v < 1 || y+v >= 168) continue;
        unsigned column = reverse ? 255-x-u : x+u;
        if(columns & (1u << (column%4))) {
          color_pixel(screen[y+v][column],colors[ink]);
        }
      }
  }
  return true;
}

static bool paint_pose_lit(uint8_t screen[][256][3], unsigned fighter, unsigned slot, int left, int top,
                           bool flip, bool tumble, bool reverse, unsigned columns, PoseLight light) {
  return paint_pose_tiles(screen,fighter,slot,left,top,flip,tumble,reverse,columns,light,false);
}

/* The sheet's accent selects one of four cycling palettes. */
const uint16_t kiAuraColors[4][4][3] = {
  {{0x7fff,0x03ff,0x023f},{0x7fff,0x0a5f,0x03ff},{0x7fff,0x7fff,0x023f},{0x7fff,0x00ff,0x023f}},
  {{0x7fff,0x7ea0,0x4c00},{0x7fff,0x74a0,0x7de0},{0x7fff,0x7fff,0x4c00},{0x7fff,0x3400,0x60c0}},
  {{0x7fff,0x7dd5,0x480c},{0x7fff,0x480c,0x7dd5},{0x7fff,0x7fff,0x480c},{0x7fff,0x2406,0x480c}},
  {{0x7fff,0x03ee,0x01e0},{0x7fff,0x01a0,0x0f4b},{0x7fff,0x4ff7,0x01e0},{0x7fff,0x0120,0x0267}}
};

/* Build the left half of a centered strip, outside edge first.
 * The round effects reflect their top rows below the midpoint. */
unsigned glow_row(unsigned layout, unsigned y, uint8_t cells[16]) {
  if(layout >= COUNT(effectLayouts) || !cells) return 0;
  const EffectLayout *shape = &effectLayouts[layout];
  unsigned count = 0;
  while(count < COUNT(shape->rows) && shape->rows[count].edge) count++;
  if(y < shape->top) return 0;
  unsigned index = y-shape->top;
  if(index >= count) {
    if(!shape->round || index >= 2*count) return 0;
    index = 2*count-1-index;
  }
  unsigned tile = shape->firstTile;
  for(unsigned i = 0; i < index; i++) tile += shape->rows[i].edge;
  if(layout == 8 && index) tile++; /* The last strip skips tile 14. */
  EffectRow row = shape->rows[index];
  unsigned width = row.edge+row.fill;
  if(width > 16) return 0;
  for(unsigned x = 0; x < width; x++) cells[x] = x < row.edge ? tile++ : 1;
  return width;
}

/* Each size uses consecutive edge tiles around a white core.
 * A single half-row determines both sides of the glow. */
static void charge_aura(uint8_t screen[][256][3], unsigned sheet, unsigned tier, unsigned tick, unsigned origin) {
  unsigned accent = sheet == SHEET_VEGETA17 ? 1 : fighter_effects[sheet].accent;
  unsigned phase = (tick+1)/2;
  if(sheet == SHEET_GOKU || sheet == SHEET_PICCOLO) phase += 2;
  if(sheet == SHEET_TIEN || sheet == SHEET_YAMCHA) phase += 3;
  const uint16_t *palette = kiAuraColors[accent][phase%4];
  unsigned layout = KI_AURA_FIRST+tier-1;
  for(unsigned i = 0; i < 22; i++) {
    uint8_t cells[16];
    unsigned width = glow_row(layout,i,cells);
    unsigned top = origin+8*i;
    unsigned left = 128-8*width;
    for(unsigned col = 0; col < width; col++) {
      unsigned id = cells[col];
      for(unsigned y = 0; y < 8 && top+y < 168; y++)
        for(unsigned x = 0; x < 8; x++) {
          char ink = kiAuraTiles[id][y][x];
          if(ink == '.') continue;
          unsigned u = left+col*8+x;
          color_pixel(screen[top+y][u],palette[ink-'A']);
          color_pixel(screen[top+y][255-u],palette[ink-'A']);
        }
    }
  }
}

bool draw_ki_charge(uint8_t screen[][256][3], const ChaseTiles *coast, const LandingTiles *landing,
                    LandingStage stage, unsigned fighter, unsigned tier, unsigned tick, unsigned phase) {
  if(fighter >= REV1_ENEMIES || tier > KI_AURA_STAGES || !landing ||
     !draw_pursuit_view(screen,coast,stage,386,260,true)) return false;
  ground_shadow(screen,landing,fighter,false,false,128,0);
  unsigned sheet = fighter_sprites[fighter].sheet;
  /* The palette clock runs during the instructions. The first flash
   * starts between three and ten frames after the timer starts. */
  if(tier) charge_aura(screen,sheet,tier,tick+phase,16);
  unsigned first = 10-phase%8;
  bool flash = tick >= first && tick < KI_EXERCISE_FRAMES+2 && (tick-first)%8 < 4;
  PoseLight light = flash ? KI_FLASH : NORMAL_POSE;
  return paint_pose_lit(screen,fighter,5,128,113,false,false,false,15,light);
}

/* The opening shot starts at the cliff. The sky moves half as
 * fast as the ground and the fighter settles one frame later. */
bool draw_ki_intro(uint8_t screen[][256][3], const ChaseTiles *coast, const LandingTiles *landing,
                   LandingStage stage, unsigned fighter, unsigned age, unsigned step) {
  int pan = 6*(step < KI_PAN_FRAMES ? step : KI_PAN_FRAMES);
  if(!landing || fighter >= REV1_ENEMIES ||
     !draw_pursuit_view(screen,coast,stage,512-pan/2,512-pan,true)) return false;
  if(age >= 20 && pan < 222)
    draw_training_rocks(screen,&landing->cliff,stage,pan,pan ? pan-6 : 0,age >= 21,0,0);
  if(pan < 88) return true;
  int x = step > KI_PAN_FRAMES ? 128 : pan-128;
  ground_shadow(screen,landing,fighter,false,false,x,0);
  return paint_pose_lit(screen,fighter,5,x,113,false,false,false,15,NORMAL_POSE);
}

bool draw_ki_impact(uint8_t screen[][256][3], const ChaseTiles *coast, const LandingTiles *landing,
                    LandingStage stage, unsigned fighter, unsigned tier, unsigned tick) {
  int pan = tick < 44 ? 6*tick : 264;
  if(!landing || fighter >= REV1_ENEMIES || tier > KI_AURA_STAGES ||
     !draw_pursuit_view(screen,coast,stage,386+pan/2,260+pan,true)) return false;
  /* The sprites follow the camera a frame later than the cliff. */
  int offset = tick < 45 ? 262-6*(int)tick : -8;
  draw_training_rocks(screen,&landing->cliff,stage,256-pan,offset,true,tier,tick);
  if(pan >= 168) return true;
  ground_shadow(screen,landing,fighter,false,false,128-pan,0);
  return paint_pose_lit(screen,fighter,5,128-pan,113,false,false,false,15,NORMAL_POSE);
}

static bool paint_pose(uint8_t screen[][256][3], unsigned fighter, unsigned slot, int left, int top,
                       bool flip, bool tumble, bool reverse, unsigned columns) {
  return paint_pose_lit(screen,fighter,slot,left,top,flip,tumble,reverse,columns,NORMAL_POSE);
}

/* The guard leads the strike by two frames. Each fighter holds the
 * final pose of the combination until the finishing move takes over. */
static unsigned opening_pose(MeleeMove move, bool striking, unsigned tick) {
  if(tick < 3) return 5;
  unsigned start = striking ? 14 : 12;
  if(tick < start) return 9;
  CombinationFrame frame = combination_frame(melee_opening(move),tick-start,2);
  return striking ? frame.attack : frame.guard;
}

/* Keep the position before the pose offset so both the sprite and its
 * shadow use the same path, including when the fighter spins. */
typedef struct {
  unsigned slot;
  int x, y;
  bool flip, tumble, hidden;
} MeleePose;

static bool draw_melee_pose(uint8_t screen[][256][3], unsigned fighter, bool reverse, MeleePose pose) {
  int left = pose.x;
  if(pose.slot == 12) left += reverse == pose.flip ? 2 : 3;
  return pose.hidden || paint_pose(screen,fighter,pose.slot,left+(pose.tumble ? 8 : 0),
      pose.y-(pose.tumble ? 8 : 0),pose.flip,pose.tumble,reverse,15);
}

static bool sideways_attack(MeleeMove move) {
  return move == SIDE_KICK || move == DESCENDING_STRIKE || move == DESCENDING_COMBO || move == CLIMBING_STRIKE || move == AIR_COMBO;
}

static MeleePose approach_actor(unsigned fighter, bool striking, bool reverse, unsigned tick, MeleeMove move) {
  unsigned slot = opening_pose(move,striking,tick);
  bool tumble = false;
  int gap = tick < 3 ? 48 : tick < 10 ? 6*(10-(int)tick) : 0;
  int left = striking ? 112-gap : 136+gap;
  int top = 113;
  if(melee_is_dodge(move)) {
    if(tick >= 36 && (striking || tick < 66)) return (MeleePose){.hidden=true};
    if(move == FLYING_KICK_DODGE) {
      left = 184;
      if(tick < 13) return (MeleePose){5,left,113,true,false,false};
    }
    unsigned strike = move == RISING_KICK_DODGE ? 22 : move == DROP_DODGE ? 13 : 18;
    unsigned jump = move == RISING_KICK_DODGE ? 17 : 18;
    if(!striking && tick >= jump && tick < 36) {
      /* The early jump holds for one frame as the kick begins. */
      unsigned rise = tick-jump-(move == RISING_KICK_DODGE && tick >= 21);
      return (MeleePose){11,left,87-9*(int)rise,true,false,false};
    }
    if(tick >= 12) slot = striking ? (tick >= strike ? 6 : 9) : (tick == 12 && move == DROP_DODGE ? 9 : 10);
  } else if(move == GUARDED_STRIKE) {
    /* The guard pulls back two frames before the attacker. Each
     * fighter pauses for one step as the other starts or stops. */
    unsigned start = striking ? 147 : 145;
    if(tick >= start) {
      unsigned age = tick-start;
      unsigned steps = age >= 8 ? 8 : age+1-(age >= (striking ? 7u : 1u));
      left += (striking ? -6 : 6)*(int)steps;
      slot = age < 10 ? 10 : 5;
    }
  } else if(sideways_attack(move)) {
    bool low = move == DESCENDING_STRIKE || move == DESCENDING_COMBO || move == CLIMBING_STRIKE;
    int age = (int)tick-(low ? 120 : 118);
    if(striking) {
      if(age >= 21) return (MeleePose){.hidden=true};
      if(age >= -4) slot = low ? 6 : 12;
    } else {
      if(age >= -6) slot = age < 0 ? 0 : age < 5 ? 4 : 3;
      if((move == CLIMBING_STRIKE || move == DESCENDING_COMBO || move == AIR_COMBO) && age >= 39)
        left = recoil_position(age-39,reverse);
      else left += sideways_displacement(age);
    }
  } else if(move == DOWNWARD_STRIKE || move == DROP_STRIKE || move == SKY_LAUNCH) {
    if(striking) {
      if(tick >= 151) slot = tick < 160 ? 14 : 15;
    } else {
      if(reverse && tick >= 160) tick -= 2;
      if(tick >= 145) slot = tick < 160 ? 0 : tick < 165 ? 4 : tick < 170 ? 3 : 4;
      tumble = tick >= 165;
      if(tick >= 170) top += 9*(tick-169);
    }
  }
  top += pose_lift(fighter,slot);
  return (MeleePose){slot,left,top,!striking && !tumble,tumble,false};
}

static void flash(uint8_t screen[][256][3], unsigned centerX, unsigned centerY, bool burst) {
  static const char small[8][9] = {
    "........","..*...*.", "..**.*..",".*****..",
    "..*****.",".*******","*..**...","....*..."
  };
  static const char quarter[8][9] = {
    "........",".*......","..**...*","...***.*",
    "...*****","*..*****",".*******","..******"
  };
  unsigned size = burst ? 16 : 8;
  for(unsigned y = 0; y < size; y++)
    for(unsigned x = 0; x < size; x++) {
      char ink = burst ? quarter[y < 8 ? y : 15-y][x < 8 ? x : 15-x] : small[y][x];
      unsigned column = centerX+x-size/2;
      unsigned row = centerY+y-size/2;
      if(ink == '*' && column < 256 && row < 240) color_pixel(screen[row][column],0x7fff);
    }
}

/* Kami's lookout. The two pose uploads can finish on different frames.
 * Times are relative to the first attack of each pass. A tile transfer
 * that spans a second blank also holds the flight for one tick. */
typedef struct {
  uint8_t attacker, defender, sequence;
  uint8_t attack[14], guard[14], holds[19];
} SparringPass;

static const SparringPass sparring[] = {
  {F_TIEN,F_YAMCHA,0,
   {0,9,22,31,40,49,64,73,88}, {0,4,17,26,35,44,59,68,83},
   {3,8,16,21,25,30,34,39,43,48,58,63,67,72,82,87}},
  {F_CHIAOTZU,F_KRILLIN,2,
   {0,8,19,27,39,47,55,68,77,91,101,114,124,138},
   {0,7,18,26,38,46,54,67,76,90,100,113,123,137},
   {6,25,37,45,53,89,99,122}},
  {F_YAMCHA,F_TIEN,1,
   {0,9,21,30,42,51,60,69,81,90}, {0,7,19,28,40,49,58,67,79,88},
   {6,8,18,20,27,29,39,41,48,50,57,59,66,68,78,80,87,89}},
  {F_CHIAOTZU,F_KRILLIN,4,
   {0,10,17,28,36,47,55,66,74,82,90,101,109},
   {0,9,16,26,35,46,54,65,73,81,89,100,108},
   {27,34,45,53,64,72,80,88,99,107}},
};

typedef struct { int x, y; } FlightPoint;

static FlightPoint sparring_position(unsigned pass, int tick, bool guard) {
  const SparringPass *flight = sparring+pass;
  int moves = tick;
  for(const uint8_t *hold = flight->holds; *hold && *hold <= tick; hold++) moves--;
  int x, y;
  switch(pass) {
    case 0:
      if(tick < 0) {
        moves += (tick < -1)+(tick < -5)+(tick < -6);
      }
      x = (guard ? 28 : -16)+3*moves;
      y = (guard ? 178 : 184)-(3*moves+(moves >= 0))/2;
      break;
    case 1:
      if(moves > (guard ? 117 : 118)) moves = guard ? 117 : 118;
      x = (guard ? 337 : 308)-3*moves;
      y = 96;
      break;
    case 2:
      x = guard ? 144 : 112;
      y = (guard ? -29 : -32)+3*moves;
      break;
    default:
      x = (guard ? -29 : -56)+3*moves;
      y = (3*(moves+guard))/2;
      break;
  }
  return (FlightPoint){x,y};
}

static bool sparring_pose(uint8_t screen[][256][3], unsigned pass, int tick, bool guard) {
  const SparringPass *flight = sparring+pass;
  const Combination *combo = combinations+flight->sequence;
  const uint8_t *start = guard ? flight->guard : flight->attack;
  unsigned step = 0;
  while(step+1 < combo->count && tick >= start[step+1]) step++;
  unsigned slot = guard ? combo->steps[step].guard : combo->steps[step].attack;
  unsigned fighter = guard ? flight->defender : flight->attacker;
  if(tick < 0 && (!guard || tick < -10)) return true;
  FlightPoint at = sparring_position(pass,tick,guard);
  PoseOffset adjust = battle_pose_offset(fighter_sprites[fighter].sheet,slot,guard);
  return paint_pose_tiles(screen,fighter,slot,at.x+adjust.x-(guard ? 8 : 0),at.y+1+adjust.y,
                          guard,false,false,15,NORMAL_POSE,pass == 3);
}

static const unsigned sparringLead[] = {30,4,5,4};

/* The display clock stops during pose transfers, one frame before the
 * sprite positions hold. The lead-in also loads the two initial poses. */
unsigned sparring_ticks(unsigned pass, unsigned age) {
  if(pass >= COUNT(sparring)) return 0;
  unsigned ticks = age;
  if(age) ticks--;
  if(!pass) {
    ticks -= (age >= 2)+(age >= 4)+(age >= 6)+(age >= 10)+(age >= 23)+(age >= 28);
  } else if(pass == 2 && age >= 3) ticks--;
  for(const uint8_t *hold = sparring[pass].holds; *hold; hold++)
    if(age+1 >= sparringLead[pass]+*hold) ticks--;
  return ticks;
}

bool draw_sparring(uint8_t screen[][256][3], unsigned pass, unsigned age) {
  if(pass >= COUNT(sparring)) return false;
  int tick = (int)age-(int)sparringLead[pass];
  if(pass && tick < 0) return pass != 2 || tick >= -2 || sparring_pose(screen,1,145,true);
  if(!sparring_pose(screen,pass,tick,true) || !sparring_pose(screen,pass,tick,false)) return false;
  /* A spark stays where the blow landed. The first rising kick
   * connects during the lead-in, before the attack pose is visible. */
  const SparringPass *flight = sparring+pass;
  const Combination *combo = combinations+flight->sequence;
  for(unsigned i = combo->count; i-- > 0;) {
    unsigned point = combo->steps[i].contact;
    int start = !pass && !i ? -6 : flight->guard[i];
    if(!point || tick < start) continue;
    FlightPoint at = sparring_position(pass,start,true);
    EnemyPosition hit;
    unsigned sheet = fighter_sprites[flight->defender].sheet;
    if(!melee_contact(&hit,sheet,point,false,at.x,at.y+1)) break;
    unsigned elapsed = tick-start;
    unsigned first = start < 0 || pass == 2 || (pass == 3 && point == 7) ? 2 : 1;
    unsigned second = first+(pass ? 4 : 5);
    bool shortFlash = combo->steps[i].delay == 9;
    unsigned end = second+(shortFlash ? 3 : pass == 2 ? 5 : 4);
    if(elapsed < end)
      flash(screen,hit.x,hit.y,(elapsed >= first && elapsed < first+2) ||
                              (elapsed >= second && elapsed < second+(shortFlash ? 2 : 3)));
    break;
  }
  return true;
}

static void contact_flash(uint8_t screen[][256][3], unsigned target, bool reverse,
                          unsigned point, unsigned center, unsigned top, bool burst) {
  if(target >= REV1_ENEMIES) return;
  EnemyPosition hit;
  if(melee_contact(&hit,fighter_sprites[target].sheet,point,reverse,reverse ? 256-center : center,top))
    flash(screen,hit.x,hit.y,burst);
}

static void spark(uint8_t screen[][256][3], unsigned tick, unsigned target, bool reverse, MeleeMove move) {
  if(tick < 12) return;
  CombinationFrame frame = combination_frame(melee_opening(move),tick-12,2);
  unsigned point = frame.point, age = frame.flashAge;
  bool shortFlash = frame.shortFlash;
  bool sideways = sideways_attack(move);
  unsigned final = !sideways ? 160 : move == SIDE_KICK || move == AIR_COMBO ? 114 : 116;
  bool finish = move != GUARDED_STRIKE && move != CHASE_STRIKE && move != DOUBLE_STRIKE && tick >= final;
  if(finish) {
    point = sideways ? 7 : 9;
    age = tick-final;
  }
  if(!point || age >= (finish ? 10u : shortFlash ? 9u : 11u)) return;
  bool burst = finish && sideways ? (age >= 1 && age <= 3) || (age >= 6 && age <= 8) :
               finish && reverse ? (age == 2 || age == 3 || age == 7 || age == 8) :
               finish ? (age == 1 || age == 2 || age == 6 || age == 7) :
                        (age == 2 || age == 3 || (age >= 6 && age < (shortFlash ? 8u : 9u)));
  contact_flash(screen,target,reverse,point,144,113,burst);
}

/* The attacking fighter flickers into view one group of columns at a time. */
static bool launch_actor(uint8_t screen[][256][3], unsigned fighter, bool striking,
                         bool reverse, unsigned tick) {
  if(striking) {
    int windup = 113+pose_lift(fighter,17);
    if(tick < 175u-reverse)
      return paint_pose(screen,fighter,tick < 153 ? 17 : 16,112,tick < 153 ? windup : 113,
                        false,false,reverse,15);
    if(tick < 241u-reverse || tick >= 292) return true;
    unsigned hit = reverse ? 260 : 262;
    if(tick < hit) {
      static const unsigned stripes[] = {0,2,0,10,0,10,0,10,5,10,10};
      unsigned phase = (tick+reverse-241)/2;
      return paint_pose(screen,fighter,14,112,113,false,false,reverse,reverse && phase == 1 ? 8 : stripes[phase]);
    }
    unsigned age = tick-hit;
    unsigned mask = age < 3 ? 5 : age < 6 || (age >= 9 && age < 12) ? 10 : 15;
    return paint_pose(screen,fighter,15,112,windup,false,false,reverse,mask);
  }
  if(tick < 171) {
    int y = 113-(tick > 155 ? 9*(int)(tick-155) : 0);
    return paint_pose(screen,fighter,tick < 151 ? 0 : 4,136,y,true,false,reverse,15);
  }
  if(tick < 209) return true;
  if(tick < 262u+reverse) {
    int y = tick < 217 ? 178-9*(int)(tick-209) : 106;
    return paint_pose(screen,fighter,tick < 219 ? 4 : 0,136,y,true,false,reverse,15);
  }
  if(tick < 274) {
    unsigned step = (tick-262-reverse)/3;
    return paint_pose(screen,fighter,step < 2 ? 3 : 4,144,107+9*step,false,true,reverse,15);
  }
  if(tick < 282)
    return paint_pose(screen,fighter,tick < 278 ? 3 : 4,136,151+9*((tick-274)/2),true,false,reverse,15);
  if(tick < 294) return true;
  /* The target spins in place once the camera catches up. */
  unsigned step = (tick-294)/2;
  bool inverted = (step+2)%8 >= 4;
  int y = step < 13 ? 9*(int)step-4 : 113;
  return paint_pose(screen,fighter,step%4 < 2 ? 4 : 3,inverted ? 144 : 136,
                    inverted ? y-8 : y,!inverted,inverted,reverse,15);
}

/* The target breaks away first. Across the cut both fighters climb
 * three pixels for every twelve pixels of horizontal travel. */
static MeleePose chase_actor(unsigned fighter, bool striking, bool reverse, unsigned tick, bool grounded) {
  int x, y;
  unsigned slot;
  int t = tick;
  if(striking) {
    if(t < 181) return approach_actor(fighter,true,reverse,tick,CHASE_STRIKE);
    if(t < 203) {
      x = 112;
      y = 113;
      slot = 9;
    } else if(t < 232+reverse) {
      int step = t-202;
      x = 112+6*step;
      y = 111-reverse-(3*step+1)/2;
      slot = 8;
    } else if(t < 248) return (MeleePose){.hidden=true};
    else if(t < 280) {
      int step = t-248-(t >= 269+reverse);
      if(step > 29) step = 29;
      x = -58+6*step;
      y = grounded ? 68-reverse+(3*step+1)/2 : 153-reverse-3*step/2;
      if(grounded && step == 29) y = 111-reverse;
      slot = !grounded && step < 2 ? 10 : 8;
    } else {
      if(t >= 314+reverse) return (MeleePose){.hidden=true};
      x = 116;
      y = (t < 285 ? 112 : 110-reverse)+grounded;
      slot = t < 285 ? 9 : 6;
    }
  } else if(t < 185) {
    int step = t-178-(t >= 180)-(t >= 184);
    x = 136+(9*step+reverse)/2;
    y = 116-reverse;
    slot = 10;
  } else if(t < 233+reverse) {
    int step = t-184-(t >= 202);
    x = 154+6*step;
    y = 116-reverse-(3*step+1)/2;
    slot = 17;
  } else if(t < 288+reverse) {
    int step = t-233-reverse;
    if(step > 35) step = 35;
    x = -66+6*step;
    y = grounded ? 65-reverse+(3*step+1)/2 : 166-reverse-3*step/2;
    if(grounded && step >= 34) y = 116-reverse;
    slot = t < 270+reverse ? 17 : 10;
  } else {
    int age = t-293-reverse;
    x = (age < 21 ? 144 : 136)+sideways_displacement(age);
    y = grounded ? 113 : 111;
    slot = age < 0 ? 0 : age < 5 ? 4 : 3;
  }
  return (MeleePose){slot,x,y,!striking,false,false};
}

/* The second blow catches the defender after a full turn through the
 * next shot. A half turn switches between horizontal and vertical flip. */
static MeleePose spinning_target(int left, unsigned phase) {
  bool inverted = phase%8 < 4;
  return (MeleePose){phase%4 < 2 ? 3 : 4,left,113,!inverted,inverted,false};
}

/* Back away, build speed, cross the camera and ram the waiting guard.
 * The final cut follows the tumbling defender at half speed. */
static int charge_scroll(int tick, bool reverse) {
  int speed = reverse ? -3 : 3;
  if(tick < 29) return 256;
  if(tick < 77) return 352;
  if(tick < 95) return 448;
  if(tick < 148) return 448+speed*(tick-94);
  int scroll = 544+speed*54;
  int elapsed = tick-220-reverse;
  if(elapsed < 0) return scroll;
  return scroll+96+speed*(elapsed < 48 ? elapsed/2 : 24);
}

/* The second camera follows the defender down. The attacker reappears
 * just before the shadows reach full size and strikes horizontally. */
static bool drop_actor(uint8_t screen[][256][3], unsigned fighter, bool striking,
                       bool reverse, unsigned tick) {
  int t = (int)tick-reverse;
  int fall = reverse ? 183 : 185;
  unsigned cut = drop_cut(reverse);
  if(striking) {
    if((t >= fall && t < fall+51) || tick >= cut) return true;
    unsigned slot = tick < 153u-reverse ? 14 : t < 185 ? 15 : t < 243 ? 10 : t < 252 ? 17 : 16;
    int top = slot == 14 || slot == 16 ? 113 : 115+reverse;
    return paint_pose(screen,fighter,slot,112,top,false,false,reverse,15);
  }
  if(t < 153) return paint_pose(screen,fighter,0,136,113,true,false,reverse,15);
  if(t >= 167 && t < fall) return true;
  if(t >= fall && t < 185) return paint_pose(screen,fighter,4,136,-22,true,false,reverse,15);
  if(t < 213) {
    int step = (t < 183 ? t-153 : t-185)/2;
    int top = (t < 183 ? 122 : -13)+9*step;
    bool inverted = step%8 < 4;
    return paint_pose(screen,fighter,step%4 < 2 ? 3 : 4,inverted ? 144 : 136,
                      top-(inverted ? 8 : 0),!inverted,inverted,reverse,15);
  }
  if(t < 252) {
    /* Briefly hold the last rotation while the attacker materializes. */
    int phase = 6+(t-213)/2;
    if((reverse && t == 233) || t == 237) phase--;
    if(t >= 238) phase = t < 243 ? 2 : t < 247 ? 4 : 6;
    return draw_melee_pose(screen,fighter,reverse,spinning_target(136,phase));
  }
  unsigned phase = tick < cut ? (tick-252-reverse)/2 : (tick-cut)/2+2+reverse;
  return draw_melee_pose(screen,fighter,reverse,spinning_target(136+drop_displacement(tick,reverse),phase));
}

static bool rising_kick_actor(uint8_t screen[][256][3], unsigned fighter, bool striking,
                              bool reverse, unsigned tick, bool recover, bool cave) {
  if(striking) {
    if(!cave && tick >= 175) return true;
    unsigned slot = tick < 154 ? 17 : 16;
    int windup = cave ? pose_lift(fighter,17) : 2+reverse;
    return paint_pose(screen,fighter,slot,112,slot == 17 ? 113+windup : 113,false,false,reverse,15);
  }
  if(cave && tick >= 167) {
    /* At the ceiling the target bounces twice and holds the hit pose. */
    static const int bounce[] = {0,0,1,2,2,2,1,0};
    int lift = tick < 186 ? bounce[(tick-167)%8] : 2;
    return paint_pose(screen,fighter,4,136,14-lift,true,false,reverse,15);
  }
  if(tick < 152)
    return draw_melee_pose(screen,fighter,reverse,approach_actor(fighter,false,reverse,tick,RISING_KICK));
  if(tick < 172) return launch_actor(screen,fighter,false,reverse,tick-1);
  if(tick < 225) return true;
  if(recover && tick >= 232) {
    int top = tick < 236 ? 124-(9*(int)(tick-232)+1)/2 : 106;
    return paint_pose(screen,fighter,tick == 232 ? 4 : 0,136,top,true,false,reverse,15);
  }
  int y = tick >= 233 ? 106 : 178-9*(int)(tick-225);
  return paint_pose(screen,fighter,4,136,y,true,false,reverse,15);
}

/* Hits, guards and misses use the same attacker drawings. The camera
 * determines the horizontal position separately for a miss. */
static MeleePose dash_attacker(unsigned tick, int x, bool reverse, bool powerStrike) {
  unsigned slot = tick < 2 ? 5 : tick < 5 ? DASH_START : dash_strike_pose(powerStrike);
  int y = slot == DASH_START ? 111-reverse : slot == DASH_PUNCH ? 115+reverse : 113;
  return (MeleePose){slot,x,y,false,false,false};
}

static bool flying_kick_actor(uint8_t screen[][256][3], unsigned fighter, bool striking,
                              bool reverse, unsigned tick, bool recover, bool powerStrike) {
  int x = kick_position(striking,reverse,tick,recover);
  if(striking) {
    if(tick >= 35u+reverse) return true;
    return draw_melee_pose(screen,fighter,reverse,dash_attacker(tick,x,reverse,powerStrike));
  }
  int time = (int)tick-reverse;
  unsigned slot = time < 21 ? 5 : time < 26 ? 4 : 3;
  if(recover && time >= 52) slot = 0;
  return paint_pose(screen,fighter,slot,x,113,true,false,reverse,15);
}

static MeleePose charge_actor(bool striking, bool reverse, int tick, bool grounded) {
  if(striking) {
    if(tick < 7) return (MeleePose){tick < 2 ? 5 : 9,64,113,false,false,false};
    if(tick < 53) {
      if(tick == 29) return (MeleePose){.hidden=true};
      int step = tick < 29 ? tick-7 : tick >= 51 ? 21 : tick-30;
      int x = tick < 29 ? 58 : 266;
      int y = tick < 29 ? 113 : 145;
      y = grounded && tick >= 30 ? 84+(3*step+1)/2 : y-3*step/2;
      if(grounded && step == 21 && tick >= 30) y = 115;
      return (MeleePose){10,x-6*step,y+reverse,false,false,false};
    }
    if(tick < 60) return (MeleePose){9,140,112+grounded,false,false,false};
    int x;
    if(tick < 77) x = 149+9*(tick-60);
    else if(tick < 148+reverse) x = -26+6*(tick-95);
    else if(tick < 172 || tick >= 222+reverse) return (MeleePose){.hidden=true};
    else x = tick < 195 ? 175-9*(195-tick) : 175;
    return (MeleePose){2,x,112+grounded,false,false,false};
  }
  int time = tick-reverse;
  if(time < 29) return (MeleePose){5,184,113,true,false,false};
  if(time < 150) return (MeleePose){.hidden=true};
  if(time < 200) return (MeleePose){0,184,113,true,false,false};
  if(time < 222) {
    unsigned step = (time-200)/2;
    return spinning_target(193+9*step,step);
  }
  if(time >= 269) return (MeleePose){4,time == 269 ? 110 : 116,113,true,false,false};
  unsigned step = (time-222)/2;
  return spinning_target(-34+6*(int)step,step+3);
}

static MeleePose double_strike_actor(unsigned fighter, bool striking, bool reverse, unsigned tick) {
  int t = tick;
  if(striking) {
    if(t < 150) return approach_actor(fighter,true,reverse,tick,DOUBLE_STRIKE);
    if(t < (reverse ? 184 : 186)) return (MeleePose){16,112,113,false,false,false};
    if(t < 262-reverse || t >= 308) return (MeleePose){.hidden=true};
    int x = 175-9*(284-t-reverse);
    return (MeleePose){2,x < 175 ? x : 175,113,false,false,false};
  }
  if(t < 186) {
    unsigned step = tick < 148 ? 0 : (tick-148)/2;
    return spinning_target(145+9*step,step);
  }
  if(t >= 236 && t < 286)
    return (MeleePose){0,185,113,true,false,false};
  if(t >= 286 && t < 308) {
    unsigned step = (tick-286)/2;
    return spinning_target(194+9*step,step);
  }
  if(t >= 339) return (MeleePose){4,t == 339 ? 110 : 116,113,true,false,false};
  unsigned step = (tick-(tick < 236 ? 186 : 308))/2;
  return spinning_target(-31+9*(int)step,step+3);
}

static int double_strike_scroll(unsigned tick, bool reverse) {
  int dir = reverse ? -3 : 3;
  if(tick < 184) return 256;
  if(tick < 234) return 352+dir*(int)((tick-184)/2);
  int left = 352+dir*25;
  if(tick < 306) return left;
  return left+96+dir*(tick < 338 ? (int)((tick-306)/2) : 16);
}

const FighterEffects fighter_effects[SHEET_COUNT-1] = {
  [SHEET_GOKU] = {GOLD_AURA,0},
  [SHEET_PICCOLO] = {GOLD_AURA,3},
  [SHEET_RADITZ] = {GOLD_AURA,1},
  [SHEET_KAIWAREMAN] = {VIOLET_AURA,2},
  [SHEET_GOHAN] = {GOLD_AURA,0},
  [SHEET_KRILLIN] = {GOLD_AURA,0},
  [SHEET_TIEN] = {GOLD_AURA,0},
  [SHEET_YAMCHA] = {GOLD_AURA,0},
  [SHEET_CHIAOTZU] = {GOLD_AURA,0},
  [SHEET_NAPPA] = {GOLD_AURA,1},
  [SHEET_VEGETA] = {GOLD_AURA,1},
  [SHEET_APPULE] = {VIOLET_AURA,2},
  [SHEET_BANAN] = {VIOLET_AURA,2},
  [SHEET_CUI] = {BLUE_AURA,1},
  [SHEET_DODORIA] = {VIOLET_AURA,2},
  [SHEET_ZARBON] = {BLUE_AURA,3},
  [SHEET_ZARBONCHANGED] = {BLUE_AURA,3},
  [SHEET_NAIL] = {GOLD_AURA,3},
  [SHEET_GULDO] = {BLUE_AURA,1},
  [SHEET_RECOOME] = {GOLD_AURA,0},
  [SHEET_BURTER] = {BLUE_AURA,1},
  [SHEET_JEICE] = {GOLD_AURA,0},
  [SHEET_GINYU] = {VIOLET_AURA,2},
  [SHEET_KINGKAI] = {GOLD_AURA,0},
  [SHEET_FRIEZA1] = {VIOLET_AURA,2},
  [SHEET_FRIEZA2] = {VIOLET_AURA,2},
  [SHEET_FRIEZA3] = {VIOLET_AURA,2},
  [SHEET_FRIEZA4] = {VIOLET_AURA,2},
  [SHEET_BUBBLES] = {VIOLET_AURA,2},
  [SHEET_YAJIROBE] = {VIOLET_AURA,2},
  [SHEET_DENDE] = {VIOLET_AURA,2},
  [SHEET_GOHAN16] = {VIOLET_AURA,2},
};

const uint16_t rush_colors[AURA_COLORS][3][4] = {
  [GOLD_AURA] = {{0,0x7fff,0x0bbf,0x023f}, {0,0x7fff,0x02bf,0x017f}, {0,0x7fff,0x00df,0x0019}},
  [BLUE_AURA] = {{0,0x7fff,0x7feb,0x7e20}, {0,0x7fff,0x7dc2,0x5400}, {0,0x7fff,0x4400,0x2800}},
  [VIOLET_AURA] = {{0,0x7fff,0x7e9b,0x7413}, {0,0x7fff,0x7515,0x480c}, {0,0x7fff,0x3009,0x2005}}
};

/* The first trailing column repeats in the scroll buffer. */
const uint8_t rushAura[4][15] = {
  {0, 0, 0,81,82,83,84,85,86,87,  0,  0,  0,  0,  0},
  {0,88,89,90,91,92,93,94,95,96, 97,  0,  0,  0,  0},
  {98,99,100,1,1,1,1,1,1,101,102,103,104, 0, 0},
  {105,1,1,1,1,1,1,1,1,1,106,107,108,109,109}
};

/* The upper half of the rush follows the fighter. Mirror it below the
 * flight path and extend its last column to the trailing screen edge. */
static void rush_aura_at(uint8_t screen[][256][3], unsigned fighter, bool reverse,
                        unsigned phase, int front, int width, unsigned top) {
  if(fighter >= REV1_ENEMIES) return;
  unsigned sheet = fighter_sprites[fighter].sheet;
  AuraColor aura = GOLD_AURA;
  if(fighter != F_VEGETA75 && fighter != F_VEGETA79 && sheet < COUNT(fighter_effects))
    aura = fighter_effects[sheet].rush;
  const uint16_t *palette = rush_colors[aura][phase%3];
  for(unsigned y = 0; y < 64; y++)
    for(int x = 0; x < 256; x++) {
      int u = front-x;
      if(u < 0 || u >= width) continue;
      unsigned v = y < 32 ? y : 63-y;
      unsigned tile = u < 8 ? 0 : rushAura[v/8][u < 128 ? u/8-1 : 14];
      char ink = meleeEffects[tile][v%8][u%8];
      if(ink != '.') color_pixel(screen[top+y][reverse ? 255-x : x],palette[ink-'A'+1]);
    }
}

static void rush_aura(uint8_t screen[][256][3], unsigned fighter, bool reverse,
                      unsigned phase, int front, int width) {
  rush_aura_at(screen,fighter,reverse,phase,front,width,80);
}

/* The aura advances in two-tile increments. Its color cycle slows to
 * half speed on impact. The charge includes a separate flyby. */
static void pursuit_aura(uint8_t screen[][256][3], const MeleeScene *scene, unsigned tick) {
  bool reverse = scene->enemyAttacks;
  unsigned actor = reverse ? scene->enemy : scene->hero;
  if(scene->move == BODY_CHARGE) {
    if(tick >= 95 && tick < 148) {
      int front = 21+6*(tick-95);
      int width = tick < 122u+reverse ? 176 : (front+10+reverse)/16*16;
      rush_aura(screen,actor,reverse,tick-1-reverse-(tick >= 110u+reverse),front,width);
    } else if(tick >= 173 && tick < 220u+reverse) {
      int front = tick < 195 ? 24+9*(tick-173) : 222;
      unsigned age = tick-173;
      unsigned clock = age < 25u+reverse ? age : 25+reverse+(age-25-reverse)/2;
      int width = tick < 191u+reverse ? 176 : (front+10)/16*16;
      rush_aura(screen,actor,reverse,clock+3-reverse,front,width);
    }
  } else {
    if(tick >= 262u-reverse && tick < 306) {
      unsigned clock = tick < 284 ? tick : 284+(tick-284)/2;
      int age = (int)tick+reverse-262;
      int front = age < 22 ? 24+9*age : 222;
      int width = tick < 280 ? 176 : age < 20 ? 192 : age < 22 ? 208 : 224;
      rush_aura(screen,actor,reverse,clock-reverse,front,width);
    }
  }
}

/* Each camera cut advances both backgrounds by 96 pixels. Within a
 * shot the foreground moves twice as far as the clouds. */
static bool pursuit_view(uint8_t screen[][256][3], const ChaseTiles *tiles, const LandingTiles *landing,
                         const MeleeScene *scene, unsigned tick, MeleePose poses[2], bool finishing) {
  bool reverse = scene->enemyAttacks;
  int time = (int)tick-reverse;
  int scroll, origin;
  if(scene->move == BODY_CHARGE) {
    scroll = charge_scroll(tick,reverse);
    origin = tick < 29 ? 256 : tick < 77 ? 352 : tick < 148 ? 448 : time < 220 ? 544 : 640;
  } else if(scene->move == DOUBLE_STRIKE) {
    scroll = double_strike_scroll(tick,reverse);
    origin = tick < 184 ? 256 : tick < 306 ? 352 : 448;
  } else {
    int pan = time <= 313 ? 0 : time >= 329 ? 16 : time-313;
    origin = time < 232 ? 256 : time < 312 ? 352 : 448;
    scroll = origin+(reverse ? -2 : 2)*pan;
  }
  if(!draw_pursuit_view(screen,tiles,scene->stage,scroll,2*scroll-origin,scene->grounded)) return false;
  if(scene->grounded && !landing) return false;
  for(unsigned side = 0; side < 2; side++) {
    unsigned fighter = side ? scene->hero : scene->enemy;
    bool striking = side != reverse;
    MeleePose pose;
    unsigned height = 0;
    if(scene->move == BODY_CHARGE) {
      pose = charge_actor(striking,reverse,tick,scene->grounded);
      if(striking && tick < 53) {
        if(tick < 29) height = (tick >= 11)+(tick >= 17)+(tick >= 22)+(tick >= 27);
        else height = (tick < 46)+(tick < 41)+(tick < 35);
      }
    } else if(scene->move == DOUBLE_STRIKE && tick >= 147) {
      pose = double_strike_actor(fighter,striking,reverse,tick);
    } else if(scene->move == CHASE_STRIKE && tick >= 179) {
      pose = chase_actor(fighter,striking,reverse,tick,scene->grounded);
      int t = (int)tick;
      if(striking && t < 248) height = (t >= 207)+(t >= 213)+(t >= 218)+(t >= 223);
      else if(striking) height = (t < 273)+(t < 267)+(t < 261)+(t < 256);
      else if(t < 233+reverse) height = (t >= 189)+(t >= 195)+(t >= 200)+(t >= 206);
      else height = (t < 262+reverse)+(t < 257+reverse)+(t < 252+reverse)+(t < 247);
    } else pose = approach_actor(fighter,striking,reverse,tick,scene->move);
    poses[side] = pose;
    if(scene->grounded && !pose.hidden && (striking || !finishing))
      ground_shadow(screen,landing,side ? scene->hero : scene->enemy,!side,reverse,pose.x,height);
  }
  if(scene->move != CHASE_STRIKE) pursuit_aura(screen,scene,tick);
  return true;
}

static void double_strike_flash(uint8_t screen[][256][3], unsigned target, bool reverse, unsigned tick) {
  if(tick < 150) return;
  unsigned age = tick < 286 ? tick-150 : tick-286;
  if(age >= 16) return;
  bool burst = (age >= 2 && age <= 5) || (age >= 10 && age <= 13);
  if(tick < 286) contact_flash(screen,target,reverse,7,reverse ? 162 : 153,113,burst);
  else contact_flash(screen,target,reverse,10,193,113,burst);
}

static void surprise_mark(uint8_t screen[][256][3], unsigned left, unsigned top) {
  static const char surprise[16][17] = {
    "........*.......", "...*..*****..*..", "....*********...", "*..****S*****.*.",
    ".*****SS**S***..", "..****SS*SS***..", "..****S**SS****.", "******S**SS*****",
    "..****S**S*****.", "..*******S*****.", "...**SS*******..", "..***SS*SS****..",
    ".*..****SS**..*.", "...*.******.....", ".......**..*....", ".......*........"
  };
  for(unsigned y = 0; y < 16; y++)
    for(unsigned x = 0; x < 16; x++)
      if(surprise[y][x] != '.')
        color_pixel(screen[top+y][left+x],surprise[y][x] == '*' ? 0x1fff : 0x18c6);
}

static void launch_effects(uint8_t screen[][256][3], unsigned target, bool reverse, unsigned tick) {
  if(tick >= 153 && tick < 161)
    contact_flash(screen,target,reverse,7,144,113,tick%4 >= 2);
  if(tick >= 219 && tick < 235) surprise_mark(screen,120,66);
  unsigned hit = reverse ? 260 : 262;
  if(tick >= hit && tick < hit+20) {
    unsigned age = tick-hit;
    contact_flash(screen,target,reverse,9,144,106,
          (age >= 3 && age <= 8) || (age >= 14 && age <= 17));
  }
}

typedef uint16_t Panel[8][32];

static void number(Panel page, unsigned row, unsigned value) {
  unsigned width = 1;
  for(unsigned n = value; n >= 10; n /= 10) width++;
  if(width > 7) width = 7;
  while(width) {
    page[row][6+--width] = 0x0480+value%10;
    value /= 10;
  }
}

static void school(Panel page, unsigned left, unsigned suit) {
  const SuitSymbol *symbol = &suit_symbols[suit];
  for(unsigned i = 0; i < 4; i++)
    page[5+i/2][left+1+i%2] = symbol->tiles[i] | (symbol->palette<<10);
  page[5][left] = 0x0d17;
  page[5][left+3] = 0x0c95;
  page[6][left] = 0x0ca2;
  page[6][left+3] = 0x0d18;
}

static bool status_portraits(uint8_t screen[][256][3], const MeleeScene *s) {
  for(unsigned side = 0; side < 2; side++) {
    unsigned id = side ? s->enemy : s->hero;
    Portrait portrait;
    if(!load_portrait(&portrait,id)) return false;
    for(unsigned y = 0; y < 32; y++)
      for(unsigned x = 0; x < 32; x++)
        color_pixel(screen[176+y][(side ? 208 : 16)+x],portrait.palette.colors[portrait.pixels[y][x]]);
  }
  return true;
}

static bool draw_intro_pair(uint8_t screen[][256][3], const LandingTiles *landing,
                            const TextFont *font, bool grounded, AttackPanel panel,
                            unsigned tick, bool clearText, unsigned offset, bool cave) {
  if(tick >= 13) {
    unsigned phase = (tick-13)/3;
    unsigned hero = panel.ally ? panel.actor : panel.target;
    unsigned enemy = panel.ally ? panel.target : panel.actor;
    static const unsigned columns[] = {2,0,10,0,10,0,10,5,10,5,10,15,10};
    unsigned mask = phase < COUNT(columns) ? columns[phase] : 15;
    if(grounded && tick >= 52) {
      ground_shadow(screen,landing,hero,false,false,64,0);
      ground_shadow(screen,landing,enemy,true,false,184,0);
    }
    unsigned arrival = mask;
    if(offset) arrival = !phase ? 4 : mask == 5 || mask == 10 ? 15-mask : mask;
    unsigned enemyMask = phase ? mask : 8;
    if(cave && !phase) { arrival = 8; enemyMask = 2; }
    if(!paint_pose(screen,enemy,5,184,113,true,false,false,enemyMask) ||
       !paint_pose(screen,hero,5,64,113,false,false,false,arrival)) return false;
  }
  return draw_attack_panel(screen,font,panel,tick,clearText);
}

bool draw_cave_intro(uint8_t screen[][256][3], const ChaseTiles *tiles,
                     const LandingTiles *landing, const TextFont *font,
                     AttackPanel panel, unsigned tick, bool clearText) {
  unsigned index = battle_landscape(NO_FIELD,false,false,3,0);
  if(tick < 11) memset(screen,0,168*sizeof *screen);
  else if(!draw_battle_view(screen,tiles,landing,index,battle_camera(index,false))) return false;
  memset(screen[0],0,sizeof *screen);
  return draw_intro_pair(screen,landing,font,true,panel,tick ? tick-1 : 0,clearText,0,true);
}

/* The pair materializes in four interleaved sets of sprite columns.
 * Poses stay fixed until the cards replace the announcement. */
bool draw_attack_intro(uint8_t screen[][256][3], const ChaseTiles *tiles,
                       const LandingTiles *landing, const TextFont *font, LandingStage stage,
                       bool grounded, AttackPanel panel, unsigned tick, bool clearText, unsigned offset) {
  if(!screen || !tiles || !font || (unsigned)stage >= KAI_HOUSE_STAGE) return false;
  if(tick < 10) {
    unsigned sky = stage == EARTH_SEA_STAGE || stage == EARTH_PLAIN_STAGE
                   ? coastalSkyColors[0] : skyColors[0];
    for(unsigned y = 0; y < 168; y++)
      for(unsigned x = 0; x < 256; x++) color_pixel(screen[y][x],y ? sky : 0);
  } else if(offset && !grounded) {
    if(!draw_pursuit_view(screen,tiles,stage,256+offset,256+offset,false)) return false;
  } else if(!draw_retreat_view(screen,tiles,landing,stage,grounded,false)) return false;
  return draw_intro_pair(screen,landing,font,grounded,panel,tick,clearText,offset,false);
}

/* $1D:81F3. The HP label and the four following rows borrow the
 * first five blanks from the next fragment. The two cards cover the
 * gaps in the frames, with portraits covering the outside edges. */
enum { GAP = 0x3d40, TOP = 0x2833, BOTTOM = 0x283c };
const uint16_t status_cells[STATUS_CELLS] = {
  0x2832,TOP,TOP,TOP,TOP,TOP,TOP,TOP,TOP,0x2834,GAP,GAP,GAP,GAP,GAP,
  TOP,TOP,TOP,TOP,TOP,TOP,TOP,TOP,0x2834,
  0x8a,0x8b,1,1,1,1,1,0x2836,GAP,GAP,GAP,GAP,GAP,0x8a,0x8b,
  1,1,1,1,1,1,1,GAP,GAP,GAP,GAP,GAP,GAP,
  1,1,1,1,1,1,1,GAP,GAP,GAP,GAP,GAP,0x2835,1,1,1,1,1,1,1,
  0x283b,BOTTOM,BOTTOM,BOTTOM,BOTTOM,BOTTOM,BOTTOM,BOTTOM,BOTTOM,GAP,GAP,GAP,GAP,GAP,
  0x283b,BOTTOM,BOTTOM,BOTTOM,BOTTOM,BOTTOM,BOTTOM,BOTTOM,BOTTOM,0x283d
};
const uint8_t status_start[8] = {0,24,39,39,39,39,52,72};
const uint8_t status_column[8] = {4,6,6,6,6,6,6,4};

void battle_status_layout(uint16_t page[8][32]) {
  for(unsigned y = 0; y < 8; y++) {
    unsigned margin = status_column[y];
    for(unsigned x = 0; x < 32; x++) page[y][x] = GAP;
    memcpy(page[y]+margin,status_cells+status_start[y],(32-2*margin)*sizeof(uint16_t));
  }
}

static bool status_panel(uint8_t screen[][256][3], const TextFont *font, const MeleeScene *s) {
  Panel page;
  battle_status_layout(page);
  for(unsigned side = 0; side < 2; side++) {
    unsigned id = side ? s->enemy : s->hero;
    if(id >= REV1_ENEMIES || fighter_stats[id].school >= COUNT(suit_symbols)) return false;
    school(page,side ? 26 : 2,fighter_stats[id].school);
  }
  page[3][6] = 0x8d;
  page[3][7] = 0x8e;
  page[5][6] = 0x8c;
  page[5][7] = 0x8b;
  number(page,2,s->hp);
  number(page,4,s->ki);
  number(page,6,s->power);
  /* Four eight-pixel segments. Even the lowest reading shows one pixel. */
  unsigned health = s->enemyMaxHp ? 32*s->enemyHp/s->enemyMaxHp : 0;
  if(!health) health = 1;
  for(unsigned i = 0; i < 4; i++) {
    unsigned fill = health > 8 ? 8 : health;
    page[2][19+i] = 0x215c-fill;
    health -= fill;
  }
  /* The attacker's card overlaps the defender's. */
  for(unsigned layer = 0; layer < 2; layer++) {
    unsigned side = s->enemyAttacks ? 1-layer : layer;
    uint16_t card[6][4];
    if(!battle_card_tiles(card,side ? s->heroCard : s->enemyCard)) return false;
    for(unsigned y = 0; y < 6; y++)
      memcpy(&page[y+side*2][15-side*2],card[y],sizeof card[y]);
  }
  for(unsigned y = 0; y < 72; y++)
    for(unsigned x = 0; x < 256; x++) {
      if(y >= 8 && y < 40 && ((x >= 16 && x < 48) || (x >= 208 && x < 240))) continue;
      unsigned cell = y >= 64 ? 0x3d40 : page[y/8][x/8];
      unsigned ink = font->pixels[cell&1023][y%8][x%8];
      color_pixel(screen[168+y][x],ink ? text_colors[(cell>>10)&7][ink] : text_colors[7][3]);
    }
  return status_portraits(screen,s);
}

/* The last half turn after a launch leaves the defender farther to
 * the right than a direct downward strike. */
static bool finish_launch(uint8_t screen[][256][3], const ChaseTiles *tiles,
                          const LandingTiles *landing, const TextFont *font,
                          const MeleeScene *scene, unsigned age) {
  bool ally = scene->enemyAttacks, recover = scene->grade == 2;
  bool kai = scene->stage == KAI_HOUSE_STAGE;
  unsigned target = ally ? scene->hero : scene->enemy;
  if(!draw_launch_landing(screen,tiles,landing,scene->stage,recover,ally,age)) return false;
  bool inverted = age >= 2 && (!recover || age < 7);
  unsigned slot = age < 2 || (recover && age < 7) ? 3 : recover && age >= 12 ? 0 : 4;
  MeleePose pose = {slot,136,113,!inverted,inverted,false};
  if(!draw_melee_pose(screen,target,ally,pose)) return false;
  unsigned start = recover ? 22 : 46;
  if(age < start) return status_panel(screen,font,scene);
  unsigned fast = recover ? (ally || kai ? 0 : 32) : 6+ally+kai;
  unsigned clear = recover ? (ally ? 101 : kai ? 103 : 116) : (ally ? 128+kai : 130);
  if(!damage_panel(screen,font,target,scene->damage,age-start+97,fast,age < clear,ally)) return false;
  return age != start || status_portraits(screen,scene);
}

static bool finish_short_fall(uint8_t screen[][256][3], const ChaseTiles *tiles,
                              const LandingTiles *landing, const TextFont *font,
                              const MeleeScene *scene, unsigned tick, unsigned age) {
  bool ally = scene->enemyAttacks;
  unsigned target = ally ? scene->hero : scene->enemy;
  FallResult result = fall_result(scene);
  if(!draw_short_fall(screen,tiles,landing,scene->stage,result,ally,age,scene->cameraOffset,scene->view)) return false;
  bool water = result == HIT_WATER;
  bool recover = result == RECOVER_ABOVE_GROUND;
  if(!water || age < 9) {
    bool upsideDown = !recover || age < 7;
    unsigned slot = !recover || age < 2 ? 4 : age < 7 ? 3 : age < 12 ? 4 : 0;
    MeleePose pose = {slot,120,113,!upsideDown,upsideDown,false};
    if(!draw_melee_pose(screen,target,ally,pose)) return false;
  }
  unsigned start = recover ? 22 : water ? 81 : 45;
  if(age < start) return status_panel(screen,font,scene);
  if(scene->defeated && water) {
    unsigned fast = defeat_fast_age(scene->confirmTick,SPLASH_RESULT+30);
    bool message = !scene->dismissTick || tick+(scene->view != OPENING_VIEW) < scene->dismissTick+2;
    if(!beam_defeat_panel(screen,font,target,age-start,fast,message,SPLASH_PROMPT)) return false;
    return age != start || status_portraits(screen,scene);
  }
  unsigned fastAge = (recover ? 23 : water ? 28 : 2)-ally;
  unsigned clear = recover ? 328-ally : water ? 387-ally : 339;
  if(!damage_panel(screen,font,target,scene->damage,age-start+97,fastAge,tick < clear,ally)) return false;
  return age != start || status_portraits(screen,scene);
}

/* The defender reappears above the clouds two frames per phase.
 * Each bit selects one column in a repeating group of four. */
static unsigned returning_columns(unsigned age, bool reverse, bool secondStrike) {
  static const unsigned stripes[] = {0,8,0,10,0,10,0,10,5,10,5,10,15,10};
  unsigned phase = age/2;
  if(phase >= COUNT(stripes)) return 15;
  if(phase == 1) return secondStrike ? 1 : reverse ? 2 : 8;
  unsigned mask = stripes[phase];
  if(secondStrike && (mask == 5 || mask == 10)) mask ^= 15;
  return mask;
}

/* A missed charge continues past the target. The two pauses in
 * the approach also stop the palette cycle and trail extension. */
static void passing_aura(uint8_t screen[][256][3], unsigned actor, bool reverse,
                         unsigned tick, int jump, int position) {
  int front = position+47;
  unsigned phase = tick-173-reverse-(jump >= -6)-(jump >= -1);
  int width = (front+10)/16*16;
  if(tick == 197 || tick == 205 || (!reverse && (tick == 198 || tick == 207))) width -= 16;
  rush_aura(screen,actor,reverse,phase,front,width);
}

static bool evade_pursuit(uint8_t screen[][256][3], const ChaseTiles *coast,
                          const LandingTiles *tiles, const TextFont *font,
                          const MeleeScene *scene, unsigned tick) {
  bool reverse = scene->enemyAttacks, grounded = scene->grounded;
  bool chase = scene->move == CHASE_DODGE, charge = scene->move == CHARGE_DODGE;
  unsigned actor = reverse ? scene->enemy : scene->hero;
  unsigned target = reverse ? scene->hero : scene->enemy;
  /* The camera starts climbing 18 frames after the defender jumps. */
  int cut = chase ? 304+reverse : charge ? 217+reverse : 305;
  int time = (int)tick-cut;
  int targetX = chase ? 144 : charge ? 184 : 185;
  int sky = chase ? 352 : charge ? charge_scroll(cut,reverse) : double_strike_scroll(cut,reverse);
  int ground = 2*sky-(charge ? 544 : 352);
  if(!draw_pursuit_rise(screen,coast,scene->stage,sky,ground,grounded,chase,reverse,time)) return false;

  if(time < 0) {
    int jump = time+18;
    int steps = jump+(jump < -1)+(jump < -6)+reverse;
    int actorX = chase ? 116 : (charge ? 193 : 184)+9*steps;
    if(grounded) {
      if(!tiles) return false;
      if(jump <= 0) ground_shadow(screen,tiles,target,!reverse,reverse,targetX,jump == 0 ? 3 : 0);
      ground_shadow(screen,tiles,actor,reverse,reverse,actorX,0);
    }
    if(charge && tick < 212) passing_aura(screen,actor,reverse,tick,jump,actorX);
    bool windingUp = chase && jump == -1 && !reverse;
    unsigned strike = chase ? (windingUp ? 9 : 6) : 2;
    int actorY = chase ? (windingUp ? 112 : 110-reverse)+grounded : 113-(charge && !grounded);
    unsigned guard = jump < -5 ? 0 : jump < 0 ? 10 : 11;
    int targetY = jump < -5 ? 113 : jump < 0 ? 116-reverse-2*(chase && !grounded) : 87-9*jump;
    for(unsigned side = 0; side < 2; side++) {
      if(side != reverse) {
        if(!paint_pose(screen,actor,strike,actorX,actorY,false,false,reverse,15)) return false;
      } else if(!paint_pose(screen,target,guard,targetX,targetY,true,false,reverse,15)) return false;
    }
  }
  int aboveClouds = time-(grounded ? GROUND_RISE_FRAMES : 0);
  if(aboveClouds >= 30) {
    unsigned mask = returning_columns(aboveClouds-30,reverse,scene->move == DOUBLE_DODGE);
    if(!paint_pose(screen,target,10,targetX,116-reverse,true,false,reverse,mask)) return false;
  }
  if(aboveClouds < 50) return status_panel(screen,font,scene);
  bool quick = grounded && !charge;
  unsigned clear = quick ? 168-2*reverse : 180-3*reverse;
  if(!dodge_panel(screen,font,target,aboveClouds+36,reverse,quick ? 99 : 130,clear)) return false;
  return aboveClouds >= 52 || status_portraits(screen,scene);
}

/* A blocked kick holds the attacker in place. The defender slides
 * back 18 pixels, with the same rounding as a light hit. */
static bool guarded_kick(uint8_t screen[][256][3], const ChaseTiles *tiles,
                         const LandingTiles *landing, const TextFont *font,
                         const MeleeScene *scene, unsigned tick) {
  bool reverse = scene->enemyAttacks;
  unsigned target = reverse ? scene->hero : scene->enemy;
  unsigned attacker = reverse ? scene->enemy : scene->hero;
  if(scene->grounded && !landing) return false;
  unsigned scroll = 256+scene->cameraOffset;
  if(!draw_pursuit_view(screen,tiles,scene->stage,scroll,scroll,scene->grounded)) return false;
  unsigned slide = tick > 20u+reverse ? tick-20-reverse : 0;
  int guardX = 80+recovery_position(slide,reverse);
  unsigned approach = tick < 15 ? tick : 15;
  if(scene->grounded) {
    ground_shadow(screen,landing,attacker,reverse,reverse,kick_position(true,reverse,approach,false),0);
    ground_shadow(screen,landing,target,!reverse,reverse,guardX,0);
  }
  for(unsigned side = 0; side < 2; side++) {
    if(side != reverse) {
      if(!flying_kick_actor(screen,attacker,true,reverse,approach,false,scene->powerStrike)) return false;
    } else if(!paint_pose(screen,target,slide ? 0 : 5,guardX,113,true,false,reverse,15)) return false;
  }
  unsigned age = tick-16-reverse;
  if(age < 9) contact_flash(screen,target,reverse,7,192,113,age%5 == 1 || age%5 == 2);
  unsigned start = 35+reverse;
  if(tick < start) return status_panel(screen,font,scene);
  unsigned fast = scene->groupKick ? kick_fast_age(scene) : 0;
  unsigned clear = scene->groupKick ? kick_clear(scene) : 114u-reverse;
  if(!damage_panel(screen,font,target,0,tick-start+97,fast,tick < clear,reverse)) return false;
  return tick != start || status_portraits(screen,scene);
}

/* On land both fighters hop backward. The defender starts two frames
 * earlier. The pauses keep the fighters in step as they touch down. */
static MeleePose retreat_pose(bool striking, bool hero, bool land, bool descent,
                              unsigned age, unsigned *height) {
  static const uint8_t hops[2][12] = {
    {1,1,2,3,3,4,4,5,6,7,8,9}, {1,2,2,3,3,4,5,6,7,8,9,9}
  };
  int step, y = 113, offset = hero ? 2 : 3;
  unsigned slot;
  if(land) {
    step = age < 12 ? hops[striking][age] : 9;
    int lift = step < 4 ? step : step < 7 ? 3 : 9-step;
    slot = step < 4 ? 10 : 8;
    y += (slot == 10 ? offset : -offset)-6*lift;
    *height = lift == 3 ? 2 : lift > (descent ? 0 : 1);
  } else {
    step = age >= 8 ? 8 : age+1-(age >= (striking ? 7u : 1u));
    slot = age < 10 ? 10 : 5;
    if(slot == 10) y += offset;
  }
  return (MeleePose){slot,striking ? 112-6*step : 136+6*step,y,!striking,false,false};
}

static bool draw_guard_retreat(uint8_t screen[][256][3], const ChaseTiles *tiles,
                               const LandingTiles *landing, const TextFont *font,
                               const MeleeScene *scene, unsigned tick) {
  bool reverse = scene->enemyAttacks, kai = scene->stage == KAI_HOUSE_STAGE;
  bool descent = scene->move == GUARDED_DESCENT, climb = scene->move == GUARDED_CLIMB;
  bool rise = scene->move == GUARDED_RISE;
  bool land = descent || rise || scene->move == GUARDED_SIDE_KICK;
  unsigned start = rise ? 145 : descent || climb ? 114 : 112;
  unsigned target = reverse ? scene->hero : scene->enemy;
  if(!landing) return false;
  /* Before the block, keep the original camera and shadows. */
  if(tick < start && (climb || descent)) {
    KickCamera camera = descent ? KICK_DESCENT : scene->grade ? KICK_CLIMB_LIGHT : KICK_CLIMB;
    if(!draw_kick_view(screen,tiles,landing,scene->stage,scene->hero,scene->enemy,
                       reverse,camera,scene->grounded,tick,scene->grade)) return false;
  } else if(tick < start && rise) {
    if(!draw_launch_rise(screen,tiles,landing,scene->stage,scene->hero,scene->enemy,reverse,tick,true)) return false;
  } else if(!draw_retreat_view(screen,tiles,landing,scene->stage,land,descent)) return false;

  for(unsigned side = 0; side < 2; side++) {
    bool striking = side != reverse;
    unsigned fighter = side ? scene->hero : scene->enemy;
    unsigned first = start+2*striking, height = 0;
    MeleePose pose = tick < first ? approach_actor(fighter,striking,reverse,tick,scene->move)
                                 : retreat_pose(striking,side,land,descent,tick-first,&height);
    if(land && (tick >= start || (!descent && !rise)))
      elevated_shadow(screen,landing,fighter,!side,reverse,pose.x,height,descent ? 2 : 0);
    if(!draw_melee_pose(screen,fighter,reverse,pose)) return false;
  }
  unsigned message = start+12+land;
  if(tick < message) {
    if(tick < start) spark(screen,tick,target,reverse,scene->move);
    return status_panel(screen,font,scene);
  }
  unsigned fast = rise || climb ? 5+reverse+kai : descent ? 4+2*reverse : 7+(!land && reverse);
  unsigned clear = message+82-reverse-descent-((rise || climb) && !kai);
  if(!damage_panel(screen,font,target,0,tick-message+97,fast,tick < clear,reverse)) return false;
  return tick != message || status_portraits(screen,scene);
}

/* A blocked drop stops at the first blow. The defender turns upside
 * down in place and recovers without the camera following a fall. */
static bool guarded_drop(uint8_t screen[][256][3], const ChaseTiles *tiles, const LandingTiles *landing,
                         const TextFont *font, const MeleeScene *scene, unsigned tick) {
  bool reverse = scene->enemyAttacks;
  unsigned target = reverse ? scene->hero : scene->enemy;
  unsigned actor = reverse ? scene->enemy : scene->hero;
  unsigned time = tick-2*reverse;
  unsigned slot = time < 152 || time >= 173 ? 0 : time < 157 || time >= 168 ? 4 : 3;
  bool inverted = slot == 3;
  if(!draw_airborne_view(screen,tiles,landing,scene->stage,target,reverse,0,0,OPENING_VIEW)) return false;
  MeleePose attacker = {tick < 152 ? 14 : 15,112,tick < 152 ? 113 : 115+reverse,false,false,false};
  MeleePose defender = {slot,136,113,!inverted,inverted,false};
  if(!draw_melee_pose(screen,actor,reverse,attacker) || !draw_melee_pose(screen,target,reverse,defender)) return false;
  if(time < 183) {
    if(tick >= 152 && tick < 161u+reverse)
      spark(screen,tick+8,target,reverse,DROP_STRIKE);
    return status_panel(screen,font,scene);
  }
  if(!damage_panel(screen,font,target,0,time-183+97,12-reverse,tick < 268,reverse)) return false;
  return time != 183 || status_portraits(screen,scene);
}

/* A blocked pursuit stops the camera at contact. The defender slides
 * eight steps after a chase, four after a charge or second blow. */
static bool guarded_pursuit(uint8_t screen[][256][3], const ChaseTiles *tiles, const LandingTiles *landing,
                            const TextFont *font, const MeleeScene *scene, unsigned tick, unsigned age) {
  bool reverse = scene->enemyAttacks, ground = scene->grounded;
  bool chase = scene->move == CHASE_STRIKE, charge = scene->move == BODY_CHARGE;
  unsigned target = reverse ? scene->hero : scene->enemy;
  unsigned actor = reverse ? scene->enemy : scene->hero;
  int origin = charge ? 544 : 352;
  int scroll = charge ? charge_scroll(200,reverse) : chase ? origin : double_strike_scroll(286,reverse);
  if(ground && !landing) return false;
  if(!draw_pursuit_view(screen,tiles,scene->stage,scroll,2*scroll-origin,ground)) return false;

  unsigned stop = charge ? 218 : 307-reverse;
  MeleePose poses[2];
  if(chase) {
    int top = ground ? 113 : 111;
    int step = age < 8 ? age+1 : 8;
    poses[!reverse] = chase_actor(reverse ? scene->enemy : scene->hero,true,reverse,285,ground);
    poses[reverse] = (MeleePose){age < 9 ? 10 : 0,144+6*step,top+(age < 9 ? 3-reverse : 0),true,false,false};
  } else {
    int step = age < 4 ? age+1 : 4;
    int left = (charge ? 184 : 185)+(9*step+reverse)/2;
    poses[!reverse] = (MeleePose){tick < stop ? 2 : 0,175,charge ? 112+ground : 113,false,false,false};
    poses[reverse] = (MeleePose){0,left,113,true,false,false};
  }
  if(ground) {
    ground_shadow(screen,landing,scene->enemy,true,reverse,poses[0].x,0);
    ground_shadow(screen,landing,scene->hero,false,reverse,poses[1].x,0);
  }
  /* A block keeps the aura cycling at full speed until two frames
   * before the attacker straightens up. */
  if(!chase && tick < stop-2)
    rush_aura(screen,actor,reverse,(charge ? 26 : 285-reverse)+age,222,224);
  if(!draw_melee_pose(screen,scene->enemy,reverse,poses[0]) ||
     !draw_melee_pose(screen,scene->hero,reverse,poses[1])) return false;
  if(!chase && tick >= stop && tick < stop+16)
    surprise_mark(screen,reverse ? 57 : 183,charge && !ground ? 72 : 73);
  if(age < (chase ? 9u : 8u))
    contact_flash(screen,target,reverse,chase ? 5 : 10,chase ? 152 : charge ? 192 : 193,
                  chase && !ground ? 111 : 113,age%4 == 1 || age%4 == 2);
  unsigned message = chase ? 307u+reverse : stop+10;
  if(tick < message) return status_panel(screen,font,scene);
  unsigned clear = chase ? 395 : (charge ? 307 : 399)-2*reverse;
  if(!damage_panel(screen,font,target,0,tick-message+97,chase ? 16 : charge ? 0 : reverse ? 8 : 7,tick < clear,reverse)) return false;
  return tick != message || status_portraits(screen,scene);
}

/* Above the clouds the defender rotates in place while the attacker
 * finishes materializing. The camera holds until the panel clears. */
static bool guarded_launch(uint8_t screen[][256][3], const ChaseTiles *tiles, const LandingTiles *landing,
                           const TextFont *font, const MeleeScene *scene, unsigned tick) {
  bool reverse = scene->enemyAttacks;
  unsigned target = reverse ? scene->hero : scene->enemy;
  unsigned actor = reverse ? scene->enemy : scene->hero;
  if(!draw_launch_view(screen,tiles,landing,scene->stage,target,reverse,true,202,false,0)) return false;
  /* Alternate even and odd sprite columns before holding the full pose. */
  unsigned age = tick-(291-2*reverse);
  unsigned mask = age < 2u+reverse ? 5 : age < 4u+reverse || (age >= 6u+reverse && age < 9) ? 10 : 15;
  if(!paint_pose(screen,actor,15,112,115+reverse,false,false,reverse,mask)) return false;
  bool inverted = tick >= 300 && tick < 311;
  unsigned slot = inverted ? 3 : tick < 291u+reverse || tick >= 316 ? 0 : 4;
  MeleePose pose = {slot,136,106,!inverted,inverted,false};
  if(!draw_melee_pose(screen,target,reverse,pose)) return false;
  if(tick < 304u-reverse) {
    bool burst = (tick >= 293u-reverse && tick < 297u-reverse) ||
                 (tick >= 301u-reverse && tick < 303u-reverse);
    contact_flash(screen,target,reverse,9,144,106,burst);
  }
  if(tick < 326) return status_panel(screen,font,scene);
  bool kai = reverse && scene->stage == KAI_HOUSE_STAGE;
  unsigned clear = kai ? 403 : reverse ? 415 : 418;
  if(!damage_panel(screen,font,target,0,tick-326+97,kai ? 0 : 32,tick < clear,reverse)) return false;
  return tick != 326 || status_portraits(screen,scene);
}

static bool draw_ginyu_rush(uint8_t screen[][256][3], const MeleeScene *scene, int tick);
static bool draw_ape_rush(uint8_t screen[][256][3], const MeleeScene *scene, int tick);
static bool draw_ape_duel(uint8_t screen[][256][3], const MeleeScene *scene, int tick);
static bool draw_ape_punch(uint8_t screen[][256][3], const MeleeScene *scene, int tick);

/* Without an upward pan the attacker remains on the ground and
 * the defender stops at the ceiling until the result clears. */
static bool draw_cave_dodge(uint8_t screen[][256][3], const ChaseTiles *tiles, const LandingTiles *landing,
                            const TextFont *font, const MeleeScene *scene, unsigned tick) {
  unsigned index = battle_landscape(NO_FIELD,false,false,3,0);
  if(!draw_battle_view(screen,tiles,landing,index,battle_camera(index,false))) return false;
  memset(screen[0],0,sizeof *screen);
  unsigned poseTick = tick < 11 ? tick : tick < 24 ? tick+1 : 25;
  MeleePose attacker = approach_actor(scene->enemy,true,true,poseTick,UPWARD_DODGE);
  MeleePose defender = approach_actor(scene->hero,false,true,poseTick,UPWARD_DODGE);
  ground_shadow(screen,landing,scene->enemy,true,true,attacker.x,0);
  if(tick <= 17) ground_shadow(screen,landing,scene->hero,false,true,defender.x,tick == 17 ? 3 : 0);
  if(!draw_melee_pose(screen,scene->enemy,true,attacker) ||
     !draw_melee_pose(screen,scene->hero,true,defender)) return false;
  if(tick < 35) return status_panel(screen,font,scene);
  if(!dodge_panel(screen,font,scene->hero,tick+55,true,116,177)) return false;
  return tick != 35 || status_portraits(screen,scene);
}

bool draw_melee(uint8_t screen[][256][3], const ChaseTiles *tiles, const LandingTiles *landing,
                const TextFont *font, const MeleeScene *scene, unsigned tick) {
  if(!scene || (unsigned)scene->move >= MELEE_MOVES || !tiles || !font || !screen ||
     tick >= melee_duration(scene)) return false;
  if(scene->cave && scene->move == UPWARD_DODGE)
    return draw_cave_dodge(screen,tiles,landing,font,scene,tick);
  if(scene->move == GINYU_RUSH)
    return draw_ginyu_rush(screen,scene,tick) && status_panel(screen,font,scene);
  if(ape_rush(scene->move))
    return draw_ape_rush(screen,scene,tick) && status_panel(screen,font,scene);
  if(ape_duel(scene->move))
    return draw_ape_duel(screen,scene,tick) && status_panel(screen,font,scene);
  if(melee_involves_ape(scene->move))
    return draw_ape_punch(screen,scene,tick) && status_panel(screen,font,scene);
  bool reverse = scene->enemyAttacks;
  unsigned target = reverse ? scene->hero : scene->enemy;
  MeleePose poses[2];
  if(guard_retreat(scene->move)) return draw_guard_retreat(screen,tiles,landing,font,scene,tick);
  if(scene->move == GUARDED_KICK) return guarded_kick(screen,tiles,landing,font,scene,tick);
  MeleeScene path = *scene;
  if(pursuit_dodge(scene->move)) {
    unsigned split = scene->move == CHASE_DODGE ? 285+reverse :
                     scene->move == CHARGE_DODGE ? 193+reverse : 280-reverse;
    if(tick >= split) return evade_pursuit(screen,tiles,landing,font,scene,tick);
    path.move = pursuit_path(scene->move);
    scene = &path;
  }
  if(scene->move == GUARDED_DROP && tick >= 147) return guarded_drop(screen,tiles,landing,font,scene,tick);
  if(scene->move == DROP_COMBO || scene->move == GUARDED_DROP) {
    path.move = DROP_STRIKE;
    scene = &path;
  } else if(scene->move == GUARDED_LAUNCH) {
    if(tick >= 291u-2*reverse) return guarded_launch(screen,tiles,landing,font,scene,tick);
    path.move = SKY_LAUNCH;
    scene = &path;
  } else if(scene->move == LAUNCH_COMBO) {
    path.move = SKY_LAUNCH;
    unsigned cut = melee_duration(&path);
    if(tick >= cut) return finish_launch(screen,tiles,landing,font,scene,tick-cut);
    scene = &path;
  }
  if(scene->move == RECOVERING_FALL || scene->move == SHORT_FALL) {
    /* The second fighter holds the windup for one extra frame. */
    if(scene->view != OPENING_VIEW && tick >= 160) tick--;
    path.move = DOWNWARD_STRIKE;
    unsigned cut = melee_duration(&path);
    if(tick >= cut) return finish_short_fall(screen,tiles,landing,font,scene,tick,tick-cut);
    scene = &path;
  }
  path.move = pursuit_path(scene->move);
  if(pursuit_guard(scene->move)) {
    unsigned hit = path.move == CHASE_STRIKE ? 288+reverse : path.move == BODY_CHARGE ? 200+reverse : 286;
    if(tick >= hit) return guarded_pursuit(screen,tiles,landing,font,&path,tick,tick-hit);
    scene = &path;
  }
  bool stopInAir = path.move != scene->move;
  if(stopInAir) scene = &path;
  bool pursuit = scene->move == BODY_CHARGE || scene->move == DOUBLE_STRIKE || scene->move == CHASE_STRIKE;
  unsigned sceneTick = tick;
  /* Gohan starts four blows one frame earlier in the cave. The
   * remainder of the kick uses the same poses and contact times. */
  if(scene->cave && !reverse && tick >= 13) {
    unsigned blows = 1+(tick-13)/21;
    tick += blows < 4 ? blows : 4;
  }
  /* A launch from the ground has a longer camera climb. Both shots
   * resume the same fighter motion once the clouds stop scrolling. */
  unsigned launchTick = scene->grounded && tick >= 231 ? tick-GROUND_RISE_FRAMES : tick;
  if(melee_is_dodge(scene->move)) {
    bool kick = scene->move == FLYING_KICK_DODGE;
    unsigned delay = kick ? 1+reverse : 0;
    tick = tick < delay ? 0 : tick-delay;
    if(scene->grounded) {
      unsigned jump = scene->move == RISING_KICK_DODGE ? 17 : 18;
      if(!draw_dodge_rise(screen,tiles,landing,scene->stage,scene->hero,scene->enemy,
                          reverse,tick,jump,scene->move == LAUNCH_DODGE,kick,scene->powerStrike,sceneTick,scene->cameraOffset)) return false;
      /* Both fighters are off screen during the extra climb. */
      if(tick >= 36 && tick < 36+GROUND_RISE_FRAMES) return status_panel(screen,font,scene);
      if(tick >= 36) tick -= GROUND_RISE_FRAMES;
    } else {
      /* The launch camera uses the same climb starting at frame 174. */
      unsigned climb = tick < 36 ? 0 : tick < 64 ? 174+tick-36 : 202;
      if(!draw_launch_view(screen,tiles,landing,scene->stage,target,reverse,false,climb,false,scene->cameraOffset)) return false;
    }
  } else if(scene->move == GUARDED_STRIKE) {
    if(!draw_airborne_view(screen,tiles,landing,scene->stage,target,reverse,0,0,OPENING_VIEW)) return false;
  } else if(scene->move == RISING_KICK) {
    if(scene->cave) {
      if(!draw_cave_rise(screen,tiles,landing,scene->hero,scene->enemy,reverse,tick,scene->cave)) return false;
    } else if(tick < 217) {
      if(!draw_launch_rise(screen,tiles,landing,scene->stage,scene->hero,scene->enemy,reverse,tick,true)) return false;
    } else if(!draw_launch_view(screen,tiles,landing,scene->stage,target,reverse,true,202,false,0)) return false;
  } else if(scene->move == FLYING_KICK) {
    if(scene->grounded) {
      if(!draw_ground_view(screen,tiles,landing,scene->stage,scene->hero,scene->enemy,reverse,tick,scene->grade == 2,scene->cameraOffset)) return false;
    } else {
      int scroll = scene->cameraOffset+(tick < 33u+reverse ? 256 : 352);
      if(!draw_pursuit_view(screen,tiles,scene->stage,scroll,scroll,false)) return false;
    }
  } else if(scene->move == DROP_STRIKE) {
    if(!draw_drop_view(screen,tiles,landing,scene->stage,scene->hero,scene->enemy,reverse,tick,scene->grade)) return false;
  } else if(pursuit) {
    bool chase = scene->move == CHASE_STRIKE;
    bool recover = stopInAir && scene->grade == 2;
    unsigned end = melee_duration(scene);
    unsigned pause = end-(chase ? 1 : 2);
    /* A light hit holds the last tumbling pose for one more frame.
     * The defender then drifts upright to the center of the shot. */
    unsigned frame = recover && tick == pause ? tick-1 : tick;
    int top = chase && !scene->grounded ? 111 : 113;
    bool finishing = stopInAir && tick >= (recover ? pause+1 : end);
    if(!pursuit_view(screen,tiles,landing,scene,frame,poses,finishing)) return false;
    if(recover && tick > pause) {
      unsigned age = tick-pause;
      int left = chase ? recovery_position(age,reverse) : age < 6 ? 104+3*(int)age : 122;
      poses[reverse] = (MeleePose){0,left,top,true,false,false};
    } else if(stopInAir && tick >= end) {
      unsigned age = tick-end;
      int left = chase && age ? recoil_position(age-1,reverse) : 122;
      poses[reverse] = (MeleePose){!chase && age < 2 ? 4 : 3,left,top,true,false,false};
    }
    /* The final pose overrides the path. Place its shadow only once. */
    if(finishing && scene->grounded)
      ground_shadow(screen,landing,target,!reverse,reverse,poses[reverse].x,0);
  } else if(sideways_attack(scene->move)) {
    KickCamera camera = (scene->move == DESCENDING_STRIKE || scene->move == DESCENDING_COMBO) ? KICK_DESCENT :
                        scene->move == CLIMBING_STRIKE ? KICK_CLIMB :
                        scene->move == AIR_COMBO ? KICK_AIR : KICK_LEVEL;
    if(camera == KICK_CLIMB && (scene->grade == 2 || scene->grade == 3)) camera = KICK_CLIMB_LIGHT;
    if(!draw_kick_view(screen,tiles,landing,scene->stage,scene->hero,scene->enemy,
                       reverse,camera,scene->grounded,tick,scene->grade)) return false;
  } else if(scene->move == SKY_LAUNCH) {
    if(scene->grounded && tick < 231) {
      if(!draw_launch_rise(screen,tiles,landing,scene->stage,scene->hero,scene->enemy,reverse,tick,false)) return false;
      if(tick >= 175) return status_panel(screen,font,scene);
    } else if(!draw_launch_view(screen,tiles,landing,scene->stage,target,reverse,scene->grounded,launchTick,
                                scene->grade == 2 || scene->grade == 3,0)) return false;
  } else {
    unsigned pan = tick < exchange_duration(scene) ? 0 : tick-exchange_duration(scene)+1;
    if(!draw_airborne_view(screen,tiles,landing,scene->stage,target,reverse,pan,scene->cameraOffset,scene->view)) return false;
    if(pan) return status_panel(screen,font,scene);
  }
  /* Party sprites win overlaps. */
  bool airborne = scene->move == SKY_LAUNCH && tick >= 147;
  bool longCombo = scene->move == CLIMBING_STRIKE || scene->move == DESCENDING_COMBO;
  bool combo = longCombo || scene->move == AIR_COMBO;
  unsigned brake = longCombo ? 157 : 155;
  for(unsigned side = 0; side < 2; side++) {
    unsigned fighter = side ? scene->hero : scene->enemy;
    bool striking = side ? !reverse : reverse;
    if(scene->move == FLYING_KICK_DODGE && striking) {
      /* The attacker holds the approach for an extra frame as the
       * defender jumps, then stays in the shot until the camera rises. */
      if(tick < 36) {
        int left = missed_kick_position(sceneTick,reverse);
        MeleePose pose = dash_attacker(sceneTick,left,reverse,scene->powerStrike);
        if(!draw_melee_pose(screen,fighter,reverse,pose)) return false;
      }
    } else if(melee_is_dodge(scene->move) && !striking && tick >= 66 && tick < 94) {
      unsigned mask = returning_columns(tick-66,reverse,false);
      int left = scene->move == FLYING_KICK_DODGE ? 184 : 136;
      if(!paint_pose(screen,fighter,10,left,116-reverse,true,false,reverse,mask)) return false;
    } else if(scene->move == RISING_KICK && tick >= 146) {
      if(!rising_kick_actor(screen,fighter,striking,reverse,tick,scene->grade == 2,scene->cave)) return false;
    } else if(scene->cave) {
      MeleePose pose = approach_actor(fighter,striking,reverse,tick,scene->move);
      FighterSprite sprite = battle_sprite(fighter,0,pose.slot);
      pose.x += battle_pose_offset(sprite.sheet,pose.slot,pose.flip).x;
      if(!paint_pose(screen,fighter,pose.slot,pose.x,pose.y,pose.flip,false,reverse,15)) return false;
    } else if(scene->move == FLYING_KICK) {
      if(!flying_kick_actor(screen,fighter,striking,reverse,tick,scene->grade == 2,scene->powerStrike)) return false;
    } else if(scene->move == DROP_STRIKE && tick >= 147) {
      if(!striking && drop_stopped(tick,reverse,scene->grade)) {
        unsigned slot = scene->grade == 2 ? 0 : 3;
        int x = drop_stop_position(tick,reverse,scene->grade);
        if(!paint_pose(screen,fighter,slot,x,113,true,false,reverse,15)) return false;
      } else if(!drop_actor(screen,fighter,striking,reverse,tick)) return false;
    } else if(pursuit) {
      if(!draw_melee_pose(screen,fighter,reverse,poses[side])) return false;
    } else if(airborne) {
      if(!launch_actor(screen,fighter,striking,reverse,launchTick)) return false;
    } else if(!striking && combo && scene->grade == 2 && tick >= brake) {
      unsigned age = tick-brake;
      if(!paint_pose(screen,fighter,age ? 0 : 3,recovery_position(age,reverse),113,true,false,reverse,15)) return false;
    } else if(!draw_melee_pose(screen,fighter,reverse,approach_actor(fighter,striking,reverse,tick,scene->move))) return false;
  }
  if(melee_is_dodge(scene->move)) {
    if(tick < 86) return status_panel(screen,font,scene);
    unsigned delay = scene->grounded ? 2+(scene->stage == KAI_HOUSE_STAGE) : 0;
    unsigned fast = 108+reverse+delay+(delay != 0);
    unsigned clear = 172+delay;
    if(scene->move == FLYING_KICK_DODGE) {
      if(scene->grounded || reverse) fast -= 1+reverse;
      clear -= reverse;
      if(scene->groupKick) {
        fast = 99+kick_fast_age(scene);
        clear = kick_clear(scene)-(sceneTick-tick);
      }
    }
    if(!dodge_panel(screen,font,target,tick,reverse,fast,clear)) return false;
    return tick >= 88 || status_portraits(screen,scene);
  }
  if(scene->move == GUARDED_STRIKE && tick >= 167) {
    if(!damage_panel(screen,font,target,0,tick-70,32,tick < (reverse ? 256u : 259u),reverse)) return false;
    return tick != 167 || status_portraits(screen,scene);
  }
  if(stopInAir) {
    bool chase = scene->move == CHASE_STRIKE;
    bool charge = scene->move == BODY_CHARGE;
    unsigned start = chase ? 362+reverse : charge ? 283+reverse : 353;
    unsigned clear = chase ? 456-2*reverse : charge ? 368-reverse : 435-reverse;
    unsigned fastAge = chase ? 23 : charge ? 8 : 2+reverse;
    if(scene->grade == 2) {
      start = chase ? 345+reverse : charge ? 286+reverse : 356;
      clear = chase ? 430 : charge ? 369 : 437-2*reverse;
      fastAge = chase ? 10 : charge ? 5 : 0;
    }
    if(tick >= start) {
      if(!damage_panel(screen,font,target,scene->damage,tick-start+97,fastAge,tick < clear,reverse)) return false;
      return tick != start || status_portraits(screen,scene);
    }
  }
  if(combo) {
    bool kai = scene->stage == KAI_HOUSE_STAGE;
    unsigned start = longCombo ? 189 : 187;
    unsigned clear = longCombo ? (reverse ? 271+kai : 273) : (reverse ? 270 : 272);
    unsigned fastAge = (longCombo ? 6 : 8)+reverse+kai;
    if(scene->grade == 2) {
      start -= 17;
      clear = longCombo ? (reverse ? 263 : 265+kai) : (reverse ? 261 : 264);
      fastAge = 32;
    }
    if(tick >= start) {
      if(!damage_panel(screen,font,target,scene->damage,tick-start+97,fastAge,tick < clear,reverse)) return false;
      return tick != start || status_portraits(screen,scene);
    }
  }
  if(airborne) launch_effects(screen,target,reverse,launchTick);
  else if(scene->move == RISING_KICK && tick >= 146) {
    if(tick >= 154 && tick < 162) launch_effects(screen,target,reverse,tick-1);
    unsigned start = scene->cave ? 210 : scene->grade == 2 ? 247 : 244;
    if(tick >= start) {
      bool kai = scene->stage == KAI_HOUSE_STAGE;
      unsigned fastAge = scene->cave ? 21-2*reverse : 15+reverse+kai;
      unsigned clear = scene->cave ? (reverse ? 300 : 302) : reverse && !kai ? 331 : 332;
      if(scene->grade == 2) {
        fastAge = 12+reverse+kai;
        clear = 333-reverse+kai;
      }
      if(!damage_panel(screen,font,target,scene->damage,tick-start+97,fastAge,tick < clear,reverse)) return false;
      return tick != start || status_portraits(screen,scene);
    }
  } else if(scene->move == FLYING_KICK) {
    unsigned age = tick-16-reverse;
    if(age < 10) contact_flash(screen,target,reverse,7,192,113,age%5 == 1 || age%5 == 2);
    /* Both portraits survive the first frame of the panel change. */
    bool recover = scene->grade == 2;
    unsigned start = (recover ? 66 : 83)+reverse;
    if(tick >= start) {
      unsigned fast = scene->groupKick ? kick_fast_age(scene) : recover ? 1 : 16;
      unsigned clear = scene->groupKick ? kick_clear(scene) : recover ? 147 : 171;
      if(!damage_panel(screen,font,target,scene->damage,tick-start+97,fast,tick < clear,reverse)) return false;
      return tick != start || status_portraits(screen,scene);
    }
  } else if(scene->move == DROP_STRIKE && tick >= 147) {
    unsigned start = 334+3*reverse;
    if(tick >= start) {
      if(!damage_panel(screen,font,target,scene->damage,tick-start+97,21-2*reverse,tick < 426,reverse)) return false;
      return tick != start || status_portraits(screen,scene);
    }
    bool first = tick < 252u+reverse;
    unsigned hit = first ? 153-reverse : 252+reverse;
    if(tick >= hit && tick < hit+16) {
      unsigned phase = (tick-hit)%8;
      contact_flash(screen,target,reverse,first ? 9 : 7,144,113,phase >= 2 && phase < 6);
    }
  } else if(scene->move == BODY_CHARGE) {
    unsigned age = tick-200-reverse;
    if(age < 16) contact_flash(screen,target,reverse,10,192,113,age%8 >= 2 && age%8 < 6);
  } else if(scene->move == DOUBLE_STRIKE && tick >= 147) {
    double_strike_flash(screen,target,reverse,tick);
  } else if(scene->move == CHASE_STRIKE && tick >= 288u+reverse) {
    unsigned age = tick-288-reverse;
    if(age < 10) contact_flash(screen,target,reverse,5,152,scene->grounded ? 113 : 111,
                       age == 1 || age == 2 || age == 6 || age == 7);
  } else spark(screen,tick,target,reverse,scene->move);
  return status_panel(screen,font,scene);
}

/* The defeat effect removes alternating columns in two-frame steps.
 * The last flicker leaves one column out of every four. */
static unsigned fade_columns(unsigned step, bool odd, unsigned last) {
  if(step >= STORY_FADE_FRAMES) return 0;
  unsigned mask = sprite_fade.masks[FADE_OUT][step] & 15;
  if(mask == 1) return last;
  return odd ? ((mask & 5)<<1) | ((mask & 10)>>1) : mask;
}

/* After a block or miss the defender can answer with action zero.
 * Skip the sprite reload and start when both fighters are visible. */
typedef struct {
  unsigned intro, message, fast, frames;
} CounterTiming;

/* Five printer frames have elapsed when the camera returns. */
static unsigned counter_intro_speed(const MeleeScene *scene) {
  return scene->counterAnnouncementTick ? scene->counterAnnouncementTick+5+2 : 32;
}

static CounterTiming counter_timing(const MeleeScene *scene) {
  if(!scene || scene->grade > 4 || scene->move != melee_move(0,true,scene->grade))
    return (CounterTiming){0};
  unsigned actor = scene->enemyAttacks ? scene->enemy : scene->hero;
  unsigned target = scene->enemyAttacks ? scene->hero : scene->enemy;
  unsigned announcement = counter_announcement_frames(actor,counter_intro_speed(scene));
  if(!announcement) return (CounterTiming){0};
  unsigned intro = announcement+64;
  unsigned message = scene->grade < 2 ? 124 : scene->grade == 2 ? 170 : 187;
  if(scene->defeated) {
    unsigned fade = scene->enemyAttacks ? (scene->grade == 2 ? 270 : 293) : 238;
    return (CounterTiming){intro,message,0,intro+fade};
  }
  unsigned start = intro+message+9;
  unsigned fast = fast_age(start,scene->confirmTick);
  unsigned damage = scene->grade == 1 ? 0 : scene->damage;
  unsigned frames = scene->grade ? result_message_frames(target,damage,false,fast) :
                                   cancellation_frames(target,fast);
  /* Hold the completed result for sixty frames, then clear for nine. */
  return (CounterTiming){intro,message,fast,frames ? start+frames+69 : 0};
}

bool accelerate_counter_message(MeleeScene *scene, unsigned tick) {
  if(!scene || !tick) return false;
  CounterTiming timing = counter_timing(scene);
  if(!timing.frames) return false;
  if(tick+69 < timing.intro) {
    if(scene->counterAnnouncementTick) return false;
    scene->counterAnnouncementTick = tick;
    return true;
  }
  if(scene->defeated || scene->confirmTick || tick+3 < timing.intro+timing.message+9 ||
     tick+69 >= timing.frames) return false;
  scene->confirmTick = tick;
  return true;
}

enum { CAVE_COUNTER_LOAD = 13, CAVE_COUNTER_TEXT = 16, CAVE_COUNTER_HIT = 93 };

unsigned counter_duration(const MeleeScene *scene) {
  if(scene && scene->cave) return CAVE_COUNTER_HIT+melee_duration(scene);
  return counter_timing(scene).frames;
}

bool draw_counter(uint8_t screen[][256][3], const ChaseTiles *tiles, const LandingTiles *landing,
                  const TextFont *font, const MeleeScene *scene, unsigned tick) {
  if(scene && scene->cave) {
    if(tick >= CAVE_COUNTER_HIT)
      return draw_melee(screen,tiles,landing,font,scene,tick-CAVE_COUNTER_HIT);
    if(tick < CAVE_COUNTER_TEXT) {
      if(tick < CAVE_COUNTER_LOAD) memset(screen,0,168*sizeof *screen);
      else {
        unsigned index = battle_landscape(NO_FIELD,false,false,3,0);
        if(!draw_battle_view(screen,tiles,landing,index,battle_camera(index,false))) return false;
        memset(screen[0],0,sizeof *screen);
        return counter_panel(screen,font,scene->hero,0,CAVE_COUNTER_HIT-CAVE_COUNTER_TEXT,32) &&
               panel_portrait(screen,scene->hero,true);
      }
      return draw_empty_result(screen,font,scene->hero,true,true);
    }
    if(!draw_melee(screen,tiles,landing,font,scene,0)) return false;
    if(!counter_panel(screen,font,scene->hero,tick-CAVE_COUNTER_TEXT,
                            CAVE_COUNTER_HIT-CAVE_COUNTER_TEXT,32)) return false;
    return status_portraits(screen,scene);
  }
  CounterTiming timing = counter_timing(scene);
  unsigned duration = timing.frames;
  if(tick >= duration) return false;
  unsigned intro = timing.intro;
  unsigned strike = tick < intro ? 0 : tick-intro;
  /* Hold the last pose until the message has cleared. */
  unsigned hold = melee_duration(scene)-1;
  if(!draw_melee(screen,tiles,landing,font,scene,strike > hold ? hold : strike)) return false;
  if(tick < intro) {
    unsigned actor = scene->enemyAttacks ? scene->enemy : scene->hero;
    return counter_panel(screen,font,actor,tick,intro,counter_intro_speed(scene)) &&
           status_portraits(screen,scene);
  }
  if(strike <= timing.message) return true;
  unsigned target = scene->enemyAttacks ? scene->hero : scene->enemy;
  if(scene->defeated) {
    bool reverse = scene->enemyAttacks, light = scene->grade == 2;
    unsigned age = strike-timing.message;
    if(!draw_kick_view(screen,tiles,landing,scene->stage,scene->hero,scene->enemy,
                       reverse,KICK_AIR,scene->grounded,timing.message,scene->grade)) return false;
    unsigned step = (age-1)/2;
    unsigned mask = fade_columns(step,!light && reverse,light ? 4 : reverse ? 2 : 1);
    unsigned flash = (step+8-(light ? 5 : 3)-reverse)%8;
    if(mask && !paint_pose_lit(screen,target,light ? 0 : 3,122,113,true,false,reverse,mask,
                               step >= 3 && flash < 4 ? KNOCKOUT_FLASH : NORMAL_POSE)) return false;
    return counter_defeat_panel(screen,font,target,reverse,light,age,tick+9 < duration);
  }
  if(!scene->grade)
    return cancel_attack_panel(screen,font,target,strike-timing.message,scene->enemyAttacks,timing.fast,tick+9 < duration);
  return damage_panel(screen,font,target,scene->grade == 1 ? 0 : scene->damage,
                      strike-timing.message+97,timing.fast,tick+9 < duration,scene->enemyAttacks);
}

/* Speed lines advance sixteen pixels per step. Each cut resets the
 * horizontal position. Loading a pose occasionally holds the scroll. */
static unsigned rush_scroll(unsigned tick, bool reverse) {
  if(reverse) {
    if(tick < 17) return 0;
    if(tick < 61) return 256-(tick-16)*16;
    if(tick < 130) {
      unsigned steps = tick-61-(tick >= 62)-(tick >= 82)-(tick >= 85)-(tick >= 117)-(tick >= 122);
      return 144-steps*16;
    }
    if(tick <= 131 || tick >= 147) return 240;
    return 240-(tick-131)*16;
  }
  if(tick < 17) return 0;
  if(tick < 60) return (tick-16)*16;
  if(tick < 129) {
    unsigned steps = tick-60+1-(tick >= 61)-(tick >= 82)-(tick >= 85)-(tick >= 116)-(tick >= 121);
    return (steps+1)*16;
  }
  if(tick <= 130 || tick >= 146) return 128;
  return 128+(tick-130)*16;
}

/* The low nibble in each fighter's effect selection chooses the
 * speed lines independently of the aura. Bands run from center to edge. */
const RushGradient rush_gradients[RUSH_GRADIENTS] = {
  {0x6198, {
    {0x005,0x009,0x010,0x013,0x056,0x0b8,0x0da,0x11d,0x15f},
    {0x005,0x005,0x005,0x009,0x00e,0x015,0x099,0x0fd,0x15f}
  }},
  {0x6198, {
    {0x1000,0x1c00,0x2800,0x3400,0x4000,0x4c00,0x5800,0x6800,0x7c21},
    {0x1400,0x1400,0x1400,0x2000,0x3000,0x4400,0x5800,0x6800,0x7c00}
  }},
  {0x6198, {
    {0x1003,0x1c04,0x2406,0x2c08,0x3409,0x3c0b,0x480d,0x580f,0x6812},
    {0x0c02,0x0c02,0x0c02,0x1804,0x2005,0x2c07,0x380a,0x500e,0x6812}
  }},
  {0x77bd, {
    {0x00c0,0x0100,0x0180,0x01e0,0x0240,0x02a0,0x02e0,0x0360,0x03e0},
    {0x00c0,0x00c0,0x00c0,0x0120,0x0180,0x0200,0x0280,0x0320,0x03e0}
  }}
};

/* Start and length in eight-pixel tiles. Long streaks wrap around.
 * The final row sits behind the message panel. */
const RushStreak rush_streaks[22] = {
  {1,12},{18,12},{4,17},{0,9},{7,13},{27,19},{7,13},{26,14},
  [16]={0,10},{29,11},{5,13},{19,23},{16,12},{2,16}
};

/* $1E:9882 checks the attacker's drawing sheet, so story variants
 * with the same artwork use the same entrance. */
static const BeamEntrance beamEntrances[] = {
  [BEAM_LEFT] = {56,128,27,28,0x39},
  [BEAM_RIGHT] = {216,132,27,28,0x3a},
  [BEAM_CLOSEUPS] = {224,56,34,35,0x1f}
};

const CastRule cast_rules[CAST_RULES] = {
  {false,F_NAPPA,CAST_NAPPA}, {false,F_SOFUTO,CAST_SOFUTO},
  {true,SHEET_VEGETA,CAST_VEGETA}, {true,SHEET_DODORIA,CAST_DODORIA},
  {true,SHEET_ZARBON,CAST_ZARBON}, {true,SHEET_ZARBONCHANGED,CAST_ZARBON},
  {true,SHEET_GINYU,CAST_GINYU}, {true,SHEET_FRIEZA1,CAST_FRIEZA},
  {true,SHEET_FRIEZA2,CAST_FRIEZA}, {true,SHEET_FRIEZA4,CAST_FINAL_FORM}
};

CastStyle projectile_cast(unsigned fighter, unsigned sheet) {
  for(unsigned i = 0; i < CAST_RULES; i++) {
    const CastRule *rule = &cast_rules[i];
    if(rule->id == (rule->bySheet ? sheet : fighter)) return rule->style;
  }
  return CAST_STANDARD;
}

/* The two entry points at $9229 and $922E skip the same fallback
 * jump. A shared attacker animation does not imply a shared impact. */
bool uses_extended_impact(unsigned move, unsigned sheet, unsigned school,
                          unsigned defender, unsigned defenderSheet) {
  /* $05:D232 checks the displayed fighter before its drawing sheet.
   * Great Apes always take the ordinary projectile branch. */
  if(defender >= REV1_ENEMIES || great_ape_form(defender)) return false;
  switch(defenderSheet) {
    case SHEET_GOKU: case SHEET_PICCOLO: case SHEET_GOHAN:
    case SHEET_VEGETA: case SHEET_FRIEZA3: case SHEET_FRIEZA4:
      break;
    default: return false;
  }
  switch(move) {
    case 10: return sheet == SHEET_FRIEZA2 || sheet == SHEET_FRIEZA4;
    case 5: case 9: case 17: case 29:
    case 52: case 53: return school == 6;
    case 54: return true;
    default: return false;
  }
}

BeamStyle beam_style(unsigned sheet) {
  if(sheet == SHEET_GOKU) return BEAM_CLOSEUPS;
  if(sheet == SHEET_KRILLIN) return BEAM_RIGHT;
  return BEAM_LEFT;
}

BeamEntrance beam_entrance(BeamStyle style) {
  return beamEntrances[style];
}

/* Each cut alternates the charging pose with a strip showing Goku's
 * face. The background changes three frames before the sprites. */
enum { BEAM_SKY = 15, BEAM_ENTRY = 19, BEAM_CUTS = BEAM_ENTRY+53+BEAM_WINDUP,
       FACE_FRAMES = BEAM_HOLD+3, CUT_PERIOD = FACE_FRAMES+BEAM_HOLD+2,
       BEAM_RELEASE = BEAM_CUTS+(BEAM_CLOSEUP_COUNT-1)*CUT_PERIOD+3+FACE_FRAMES,
       BEAM_ORB = BEAM_RELEASE+2, BEAM_FIRE = 288, BEAM_FLASH = 349 };

SoundCue kamehameha_sound(unsigned tick) {
  switch(tick) {
    case BEAM_RELEASE: return CUE_BEAM_ORB;
    case BEAM_FIRE-4: return CUE_STOP;
    case BEAM_FIRE-1: return CUE_BEAM_FLIGHT;
    default: return CUE_SILENT;
  }
}

static bool beam_dim(unsigned tick) {
  if(tick < BEAM_CUTS) return tick >= 22 && (tick-22)%8 < 4;
  if(tick < 219) {
    unsigned cycle = (tick-BEAM_CUTS)/CUT_PERIOD, age = (tick-BEAM_CUTS)%CUT_PERIOD;
    return (cycle%2 == 0) != ((age >= 6 && age < 10) || (age >= 17 && age < 21));
  }
  if(tick < 275) return (tick-219)%8 >= 4;
  return tick == 285 || (tick > 285 && (tick-286)%8 < 4);
}

static unsigned beam_ink(const char tiles[][8][9], unsigned cell, unsigned x, unsigned y) {
  unsigned u = (cell&0x4000) ? 7-x%8 : x%8;
  unsigned v = (cell&0x8000) ? 7-y%8 : y%8;
  char ink = tiles[cell&1023][v][u];
  return ink == '.' ? 0 : ink-'A'+1;
}

static const unsigned beamShades[16] = {0,0,1,2,0,4,3,2,0,4,5,6,0,8,7,6};

static void beam_backdrop(uint8_t screen[][256][3], unsigned tick, unsigned sky, unsigned accent) {
  const RushGradient *gradient = &rush_gradients[0];
  bool dim = beam_dim(tick);
  const uint16_t *colors = gradient->bands[dim];
  bool horizontal = tick >= BEAM_CUTS && tick < BEAM_RELEASE &&
                    (tick-BEAM_CUTS)%CUT_PERIOD < BEAM_HOLD+2;
  memset(screen[0],0,sizeof screen[0]);
  for(unsigned y = 1; y < 168; y++) {
    unsigned row = y/8;
    RushStreak streak = rush_streaks[row];
    /* The bright phase shifts only the beam layer down two pixels. */
    uint8_t beam[256];
    unsigned shift = dim ? 0 : 2;
    bool firing = tick >= BEAM_FIRE && tick < BEAM_FLASH && y >= shift &&
                  battle_effect_scanline(beam,KAMEHAMEHA_RELEASE,y-shift);
    for(unsigned x = 0; x < 256; x++) {
      unsigned color;
      if(tick < BEAM_SKY) color = sky;
      else if(tick >= BEAM_FLASH) color = gradient->streak;
      else if(horizontal) {
        unsigned band = row < 8 ? 8-row : row < 16 ? 0 : row-15;
        color = row >= 10 && row < 14 ? accent : colors[band];
        if(y%8 == 3 && (x-streak.start*8)%256 < streak.length*8u) color = gradient->streak;
      } else {
        unsigned cell = diagonalMap[row][x/8];
        unsigned ink = beam_ink(diagonalTiles,cell,x,y);
        color = ink ? colors[beamShades[((cell>>8)&12)+ink]] : gradient->streak;
        if(firing) {
          unsigned light = beam[x];
          unsigned phase = tick+1 == BEAM_FLASH ? 2 : (tick-BEAM_FIRE)%3;
          if(light) color = rush_colors[GOLD_AURA][phase][light];
        }
      }
      color_pixel(screen[y][x],color);
    }
  }
}

/* The actor renderer clips whole sprite pieces before drawing. A large
 * piece spans two rows of the 16-tile-wide sprite sheet. */
static void draw_effect_pose(uint8_t screen[][256][3], const ChaseTiles *tiles,
                             unsigned id, int cx, int cy, unsigned phase) {
  ActorFrame frame = {0};
  draw_pose(&frame,&effectPoses[id],cx,cy,0,false,168,false);
  bool smoke = id >= CLOUD_FIRST;
  const uint16_t *palette = smoke ? smoke_colors : rush_colors[GOLD_AURA][phase];
  for(unsigned i = frame.count; i > 0; i--) {
    Sprite part = frame.sprites[i-1];
    int size = part.large ? 16 : 8;
    for(int y = 0; y < size && part.y+y < 168; y++) {
      if(part.y+y == 0) continue;
      unsigned v = part.attributes & 0x80 ? size-1-y : y;
      for(int x = 0; x < size; x++) {
        if(part.x+x < 0 || part.x+x >= 256) continue;
        unsigned u = part.attributes & 0x40 ? size-1-x : x;
        unsigned tile = part.tile+16*(v/8)+u/8;
        unsigned ink = smoke ? beam_ink(smokeTiles,tile,u,v) : tiles->blasts[tile][v%8][u%8];
        if(ink && ink < (smoke ? COUNT(smoke_colors) : 4))
          color_pixel(screen[part.y+y][part.x+x],palette[ink]);
      }
    }
  }
}

/* The outer balls enter from opposite sides, meet for sixteen frames,
 * then split along each diagonal while the center stays lit. */
static void draw_colliding_balls(ActorFrame *frame, unsigned age) {
  if(age < 44) {
    int left = -48+4*(int)age;
    draw_pose(frame,&effectPoses[3],left,96,7,false,168,false);
    draw_pose(frame,&effectPoses[3],256-left,96,7,false,168,false);
  } else if(age < 136) {
    if(age >= 60) {
      unsigned step = (age-60)%38;
      unsigned size = step < 8 ? 0 : 1+(step-8)/5;
      int y = 2*(int)step;
      int x = age < 98 ? -y : y;
      draw_pose(frame,&effectPoses[size],128+x,96+y,7,false,168,false);
      draw_pose(frame,&effectPoses[size],128-x,96-y,7,false,168,false);
    }
    draw_pose(frame,&effectPoses[4],128,96,7,false,168,false);
  }
}

/* Seven loose pieces use single-tile drawings outside the pose directory. */
static void draw_cliff_chips(ActorFrame *frame, unsigned age) {
  static const struct { int x, y, dx, dy; } chips[] = {
    {112,100,-2,1}, {120,92,-4,0}, {112,84,-3,-2}, {128,92,5,-2},
    {136,84,3,2}, {144,92,4,0}, {140,100,2,1}
  };
  if(age >= 10) return;
  for(unsigned i = 0; i < COUNT(chips); i++) {
    SpritePart part = {-4,-4,20+i,0x35};
    ActorPose pose = {&part,1,false};
    int x = chips[i].x+(int)age*chips[i].dx;
    int y = chips[i].y+(int)age*chips[i].dy;
    draw_wrapped_pose(frame,&pose,x,y,0,false,168,false,false);
  }
}

/* Two effects follow the scene clock instead of an isolated pose timer.
 * The alternating shard skips the first frame of every group of four. */
void draw_clocked_sprites(ActorFrame *frame, unsigned effect, unsigned action,
                          unsigned fighter, uint16_t start, unsigned age) {
  unsigned first = frame->count;
  uint16_t clock = start+age;
  if(effect == 0x69) {
    if(age >= 172) return;
    unsigned skipped = (age+(start+3)%4)/4;
    unsigned elapsed = age-skipped;
    if(elapsed >= 128 || (elapsed == 127 && clock%4)) return;
    int x = elapsed&2 ? 144 : 112;
    draw_pose(frame,&effectPoses[18],x,80,7,false,168,false);
  } else if(effect == 0x72) {
    unsigned size = (action != 0x36)+(clock/4)%3;
    int y = fighter == 0x21 ? 68 : 96;
    draw_pose(frame,&effectPoses[size],112,y,7,false,168,false);
  }
  /* Both effects force the high priority bit on each sprite part. */
  for(unsigned i = first; i < frame->count; i++) frame->sprites[i].attributes |= 0x20;
}

static void draw_shards(ActorFrame *frame, unsigned effect, unsigned age) {
  if(age >= 97) return;
  int t = (int)age;
  switch(effect) {
    case 0x65:
      if(age < 60) draw_pose(frame,&effectPoses[15],160-3*t,104-2*t,7,false,168,false);
      break;
    case 0x66: case 0x6f: {
      bool down = effect == 0x6f;
      if(age >= (down ? 97u : 57u)) return;
      int travel = age < 10 ? 0 : t-9;
      int x = (down ? 192 : 208)-3*travel;
      int y = down ? 64+2*travel : 160-2*travel;
      /* The pose is chosen before moving, then held at the last size. */
      int pose = down ? 23 : 19;
      if(travel) {
        int band = (x+3)/32;
        pose = down ? 17+band : 25-band;
        if(pose < 19) pose = 19;
        if(pose > 23) pose = 23;
      }
      draw_pose_flipped(frame,&effectPoses[pose],x,y,7,false,168,false,down);
      break;
    }
    case 0x6c:
      if(age < 16) draw_pose(frame,&effectPoses[17],160,64,7,false,168,false);
      if(age < 76) draw_pose_flipped(frame,&effectPoses[16],168-4*t,72+2*t,7,false,168,true,true);
      break;
    case 0x6d:
      if(age <= 40) draw_pose(frame,&effectPoses[16],144-4*t,80-2*t,7,false,168,true);
      break;
  }
}

void draw_impact_sprites(ActorFrame *frame, unsigned effect, bool fromRight,
                         unsigned fighterPose, unsigned age) {
  switch(effect) {
    case 0x65: case 0x66: case 0x6c: case 0x6d: case 0x6f:
      draw_shards(frame,effect,age);
      break;
    case 0x78: case 0x79: case 0x7a: {
      if(age >= 127) return;
      const ActorPose *pose = &effectPoses[effect == 0x78 ? 36 : 37];
      int tick = (int)age+1;
      int dx = effect == 0x7a ? (fromRight ? -2 : 2) : 0;
      int dy = effect == 0x7a ? 0 : -1;
      draw_wrapped_pose(frame,pose,3*dx*tick,3*dy*tick,7,false,168,false,false);
      draw_wrapped_pose(frame,pose,128+2*dx*tick,128+2*dy*tick,7,false,168,false,false);
      break;
    }
    case 0x7b: {
      if(age >= 63) return;
      int x = 128+(fighterPose&1 ? 3 : -3)*(int)age;
      int y = age < 12 ? 96+3*(int)age : 129-3*((int)age-11);
      unsigned size = age < 39 ? 9+(age+1)/8 : 14;
      draw_pose(frame,&effectPoses[size],x,y,7,false,168,false);
      break;
    }
    case 0x7d:
      if(age >= 64) return;
      if(age && age < 32) {
        if(!(age&4)) draw_wrapped_pose(frame,&effectPoses[5],128,96,7,false,168,false,false);
      } else draw_pose(frame,&effectPoses[5],128,96+((age&4)>>1),7,false,168,false);
      break;
    case 0x7e:
      draw_colliding_balls(frame,age);
      break;
    case 0x80:
      draw_cliff_chips(frame,age);
      break;
    case 0x81: case 0x82: {
      unsigned size = (effect == 0x81 ? 0 : 4)+age/8;
      /* The first sequence leaves its final pose active for the next effect. */
      if(effect == 0x81 && size > 4) size = 4;
      if(size <= 6)
        draw_pose(frame,&effectPoses[size],128,88,7,false,168,false);
      break;
    }
  }
}

static int shot_height(unsigned lane) {
  static const int height[] = {96,80,112,96};
  return height[lane];
}

bool projectile_sprite_frame(ProjectileSprite *shot, unsigned effect, bool fromRight,
                             unsigned lane, uint16_t age) {
  if(!shot || lane >= 4) return false;
  if(effect == 0x74 || effect == 0x75) {
    *shot = (ProjectileSprite){128,(int16_t)(3*age-32),effect == 0x74 ? 28 : 2,false};
    return true;
  }
  unsigned pose;
  switch(effect) {
    case 0x20: case 0x6b: pose = 24; break;
    case 0x24: pose = 25; break;
    case 0x67: pose = 5; break;
    case 0x6e: pose = 26; break;
    case 0x70: pose = 4; break;
    case 0x7f: pose = 38; break;
    default: return false;
  }
  /* Horizontal shots spend the first update setting their origin.
   * The caller controls their lifetime, including travel offscreen. */
  if(!age) return false;
  int x = fromRight ? 288-6*age : 6*age-32;
  *shot = (ProjectileSprite){(int16_t)x,shot_height(lane),pose,!fromRight};
  return true;
}

/* The two weaving sprites share an orbit. Speeds have eight fractional
 * bits, but the game discards the fraction of each step. */
static void weave_sprite(ChargeSprite *sprite, unsigned first, unsigned age) {
  int x = 128, y = 112, speed = 768, acceleration = 128, vertical = 0;
  bool left = true, up = true;
  for(unsigned tick = 0; tick < age; tick++) {
    x += (left ? -1 : 1)*(speed/256);
    /* The comparisons are unsigned even when a sprite moves offscreen. */
    if(left && (uint16_t)x < 128) up = true;
    if(!left && (uint16_t)x >= 128) up = false;
    if(left ? (uint16_t)x < 112 : (uint16_t)x >= 144) {
      acceleration += 6;
      speed -= acceleration;
      if(speed < 0) speed = 0;
    } else speed += acceleration;
    if(!speed) left = !left;

    y += (up ? -1 : 1)*(vertical/256);
    vertical += (up ? (uint16_t)y < 80 : (uint16_t)y >= 96) ? -128 : 128;
    if(vertical < 0) vertical = 0;
  }
  unsigned step = ((age+1)&127)/16;
  unsigned last = first ? 14 : 6;
  *sprite = (ChargeSprite){x,y,first+step < last ? first+step : last};
}

/* Each diagonal pass restarts at the upper right. The single shot
 * waits ten frames, including the frame that first sets its pose. */
static bool diagonal_sprite(ChargeSprite *sprite, bool volley, unsigned age) {
  static const int dx[] = {6,7,5,6}, dy[] = {4,3,5,4};
  unsigned passes = volley ? 4 : 1;
  for(unsigned i = 0; i < passes; i++) {
    int speed = volley ? dx[i] : 3;
    unsigned delay = volley ? 1 : 10;
    /* Keep the offscreen update that resets the next pass. */
    unsigned duration = delay+192/speed+(i+1 < passes);
    if(age >= duration) {
      age -= duration;
      continue;
    }
    if(age < delay) *sprite = (ChargeSprite){192,64,7};
    else {
      int steps = (int)(age-delay+1);
      int drop = steps*(volley ? dy[i] : 2);
      *sprite = (ChargeSprite){192-speed*steps,64+drop,drop < 96 ? 8+drop/16 : 14};
    }
    return true;
  }
  return false;
}

bool charge_sprite_frame(ChargeSprite *sprite, unsigned effect, unsigned action,
                         unsigned sheet, unsigned age) {
  if(!sprite) return false;
  if(effect == 0x25) {
    if(age >= 72) return false;
    *sprite = (ChargeSprite){120,72,7+age/8%3};
    return true;
  }
  if(effect == 0x26 || effect == 0x7c)
    return diagonal_sprite(sprite,effect == 0x7c,age);
  if(effect == 0x27 || effect == 0x73) {
    if(age >= 128) return false;
    weave_sprite(sprite,effect == 0x27 ? 9 : 0,age);
    return true;
  }
  if(effect == 0x8c) {
    if(age > 104) return false;
    *sprite = (ChargeSprite){112,208-2*(int)age,2};
    return true;
  }
  if(effect == 0x8d) {
    if(age >= 78) return false;
    int rise = age < 30 ? 0 : 2*(int)(age-29);
    unsigned pulse = action == 0x5a ? 0 : (age < 30 ? age : 30)/4%2;
    *sprite = (ChargeSprite){128,96-rise,2+pulse};
    return true;
  }
  if(age >= 59) return false;
  unsigned pulse = (age+1)/4%2;
  switch(effect) {
    case 0x2d:
      if(action == 0x29)
        *sprite = (ChargeSprite){168,sheet == SHEET_DODORIA ? 56 : 100,2+pulse};
      else *sprite = (ChargeSprite){184,action == 0x30 ? 72 : 104,2+pulse};
      break;
    case 0x2e:
      if(sheet == SHEET_KRILLIN) *sprite = (ChargeSprite){76,64,1+pulse};
      else if(sheet == SHEET_YAMCHA) *sprite = (ChargeSprite){184,48,1+pulse};
      else *sprite = (ChargeSprite){104,96,1+pulse};
      break;
    case 0x2f:
    case 0x68:
      *sprite = (ChargeSprite){160,104,(effect == 0x68 ? 3 : 0)+age%3};
      break;
    case 0x6a:
      *sprite = (ChargeSprite){184,64,4+pulse};
      break;
    case 0x71:
      *sprite = (ChargeSprite){112,76,(age >= 29)+pulse};
      break;
    case 0x77:
      *sprite = (ChargeSprite){96,96,1+pulse};
      break;
    case 0x8e:
      *sprite = (ChargeSprite){136,36,39};
      break;
    case 0x8f:
      *sprite = (ChargeSprite){144,104,2+pulse};
      break;
    case 0x90:
      *sprite = action == 0x28 ? (ChargeSprite){160,114,17} : (ChargeSprite){112,88,17};
      break;
    case BEAM_CHARGE:
      *sprite = (ChargeSprite){112,96,1+pulse};
      break;
    default: return false;
  }
  return true;
}

bool energy_ball_frame(EnergyBall *ball, BallStyle style, unsigned action, unsigned sheet,
                       unsigned pose, bool right, unsigned age) {
  if(!ball) return false;
  if(style == PULSING_BALL) {
    if(age >= 59) return false;
    unsigned size = action == 0x3d ? 0 : (age+1)/4%2;
    if(action == 0x38) *ball = (EnergyBall){120,76,size};
    else if(action == 0x3d) *ball = (EnergyBall){120,64,size};
    else *ball = (EnergyBall){124,32,size};
    return true;
  }
  if(style != HELD_BALL && style != THROWN_BALL) return false;
  bool thrown = style == THROWN_BALL;
  if(age >= (thrown ? 20u : 56u)) return false;
  bool centered = sheet == SHEET_KAIWAREMAN || action == 0x50 || action == 0x31 ||
                  action == 0x27 || (action == 0x29 && sheet != SHEET_FRIEZA1 && sheet != SHEET_FRIEZA2);
  int x = centered ? 128 : action != 0x29 && (pose & 127) == 25 ? 144 : 112;
  int y = sheet == SHEET_KAIWAREMAN ? 84 : 88;
  int travel = thrown ? 2*(int)age : 0;
  /* The first size lasts eight frames even for the faster throws. */
  unsigned size = thrown && age >= 8 ? 1+(age-8)/2 : age/8;
  *ball = (EnergyBall){x+(right ? travel : -travel),y-travel,size};
  return true;
}

static void energy_ball(uint8_t screen[][256][3], const ChaseTiles *tiles,
                        int cx, int cy, unsigned size, unsigned phase) {
  if(size < ENERGY_BALL_SIZES) draw_effect_pose(screen,tiles,size,cx,cy,phase);
}

static void beam_orb(uint8_t screen[][256][3], const ChaseTiles *tiles, unsigned age) {
  ChargeSprite orb;
  bool charging = charge_sprite_frame(&orb,BEAM_CHARGE,0,SHEET_GOKU,age);
  /* The scene holds the small orb after the secondary sprite stops. */
  if(!charging) orb = (ChargeSprite){112,96,1};
  energy_ball(screen,tiles,orb.x,orb.y+1,orb.pose,charging ? (age+2)%3 : 0);
}

bool draw_kamehameha(uint8_t screen[][256][3], const ChaseTiles *tiles, const TextFont *font,
                     LandingStage stage, AttackPanel panel, unsigned school, unsigned tick) {
  if(!tiles || !screen || !font || tick >= KAMEHAMEHA_FRAMES ||
     panel.actor >= REV1_ENEMIES || beam_style(fighter_sprites[panel.actor].sheet) != BEAM_CLOSEUPS) return false;
  BeamEntrance entrance = beam_entrance(BEAM_CLOSEUPS);
  unsigned sky = stage == EARTH_SEA_STAGE || stage == EARTH_PLAIN_STAGE
                 ? coastalSkyColors[0] : skyColors[0];
  beam_backdrop(screen,tick,sky,school == 6 ? 0x7fff : 0x017f);
  if(tick >= BEAM_ORB && tick < 285) beam_orb(screen,tiles,tick-BEAM_ORB);
  if(tick >= BEAM_ENTRY && tick < BEAM_FLASH) {
    unsigned age = tick-BEAM_ENTRY;
    if(tick >= BEAM_CUTS+3 && tick < BEAM_RELEASE && (tick-BEAM_CUTS-3)%CUT_PERIOD < FACE_FRAMES) {
      /* $05:D531 uses the active school, even when the same Goku
       * drawing sheet and palette are retained across the cut. */
      unsigned face = school == 6 ? 39 : BEAM_CLOSEUP_POSE;
      if(!paint_pose(screen,panel.actor,face,128,96,false,false,false,15)) return false;
    } else {
      /* Movement starts one step before the first visible frame.
       * The first close-up resets the caster to the scripted position. */
      unsigned steps = age < 53 ? age+1 : 54;
      int x = entrance.x-3*(int)steps;
      int y = entrance.y+1+3*steps/2;
      if(tick >= BEAM_CUTS+3+FACE_FRAMES) {
        x = BEAM_CAST_X;
        y = BEAM_CAST_Y+1;
      }
      unsigned pose = tick < BEAM_RELEASE ? entrance.charge : entrance.release;
      if(!paint_pose(screen,panel.actor,pose,x,y,false,false,false,15)) return false;
    }
  }
  return draw_attack_panel(screen,font,panel,UINT32_MAX,false);
}

static void horizontal_lines(uint8_t screen[][256][3], const RushGradient *gradient,
                             unsigned scroll, bool dim, unsigned blank) {
  memset(screen[0],0,sizeof screen[0]);
  for(unsigned y = 1; y < 168; y++) {
    unsigned row = y/8;
    unsigned band = row < 8 ? 8-row : row < 16 ? 0 : row-15;
    unsigned color = blank ? blank : gradient->bands[dim][band];
    unsigned left = rush_streaks[row].start*8, length = rush_streaks[row].length*8;
    for(unsigned x = 0; x < 256; x++) {
      bool line = !blank && y%8 == 3 && (x+scroll-left)%256 < length;
      color_pixel(screen[y][x],line ? gradient->streak : color);
    }
  }
}

/* $1E:BC70 alternates the sheet palette, dialogue portrait and face
 * pose together. Each 8-frame hold is a separate script instruction. */
#define FACE_PAIR {F_GOKU59,39,8}, {F_GOKU,37,8}
const AwakeningPose awakening_cuts[AWAKENING_CUTS] = {
  FACE_PAIR, FACE_PAIR, FACE_PAIR, FACE_PAIR, FACE_PAIR, FACE_PAIR,
  {F_GOKU59,39,20}
};
#undef FACE_PAIR

/* $1E:BC2F sets the opening position explicitly. The camera centers
 * Goku before line 287. Only the first and last poses delay the
 * printer, whereas the close-up flashes run alongside line 288. */
AwakeningStage awakening_stage(unsigned line) {
  switch(line) {
    case ACCUSE_FRIEZA: return (AwakeningStage){128,112,23,30};
    case REMEMBER_ALLIES: return (AwakeningStage){128,112,23,0};
    case SHOUT_FRIEZA: return (AwakeningStage){128,95,37,0};
    case SUPER_SAIYAN: return (AwakeningStage){128,95,33,30};
    default: return (AwakeningStage){128,95,23,0};
  }
}

AwakeningPose awakening_pose(unsigned line, unsigned age) {
  if(line != SHOUT_FRIEZA || age < AWAKENING_HOLD) {
    AwakeningStage stage = awakening_stage(line);
    return (AwakeningPose){line == SUPER_SAIYAN ? F_GOKU59 : F_GOKU,stage.pose,
                           line == SHOUT_FRIEZA ? AWAKENING_HOLD : stage.textDelay};
  }
  age -= AWAKENING_HOLD;
  for(unsigned i = 0; i < AWAKENING_CUTS; i++) {
    if(age < awakening_cuts[i].frames) return awakening_cuts[i];
    age -= awakening_cuts[i].frames;
  }
  return awakening_cuts[AWAKENING_CUTS-1];
}

bool draw_awakening(uint8_t screen[][256][3], const ChaseTiles *tiles, const LandingTiles *landing,
                    LandingStage stage, const TextFont *font, AwakeningSpeech speech, unsigned age) {
  AwakeningPose pose = awakening_pose(speech.line,age);
  if(speech.line == SHOUT_FRIEZA) {
    horizontal_lines(screen,&rush_gradients[0],age*16,pose.fighter == F_GOKU,0);
    /* Use the same four-row accent as the Kamehameha face cut-in. */
    for(unsigned y = 80; y < 112; y++)
      for(unsigned x = 0; x < 256; x++) {
        RushStreak streak = rush_streaks[y/8];
        if(y%8 != 3 || (x+age*16-streak.start*8)%256 >= streak.length*8u)
          color_pixel(screen[y][x],0x17f);
      }
  } else if(!draw_retreat_view(screen,tiles,landing,stage,false,false)) return false;
  AwakeningStage shot = awakening_stage(speech.line);
  if(!paint_pose(screen,pose.fighter,pose.pose,shot.x,shot.y+1,false,false,false,15)) return false;
  return draw_awakening_panel(screen,font,speech,pose.fighter,age,shot.textDelay);
}

static void rush_backdrop(uint8_t screen[][256][3], unsigned tick, bool reverse, bool direct,
                          unsigned actor, RushSource source) {
  unsigned sheet = fighter_sprites[actor].sheet;
  unsigned accent = sheet < COUNT(fighter_effects) ? fighter_effects[sheet].accent : 0;
  const RushGradient *gradient = &rush_gradients[accent];
  unsigned scroll = rush_scroll(tick,reverse);
  unsigned first = direct ? 17 : source == AFTER_KAMEHAMEHA ? 20 : 19;
  unsigned phase = tick < first ? 0 : tick-first-(tick >= 61u+reverse)-(tick >= 82)-(tick >= 85)-
                   (tick >= 116u+reverse)-(tick >= 121u+reverse)-(tick >= 130u+reverse);
  bool dim = tick >= first && tick < 178u+reverse && phase%8 < 4;
  if(source == AFTER_CAVE_KICK && tick < 15) {
    memset(screen,0,168*sizeof *screen);
    return;
  }
  unsigned blank = source == AFTER_KAMEHAMEHA ? 0x001f :
                   source == AFTER_SHOCKWAVE ? rush_gradients[0].streak : 0x7e45;
  horizontal_lines(screen,gradient,scroll,dim,tick < 15 ? blank : 0);
}

/* The leading edge advances six pixels per frame. The layer scrolls
 * right, so read the right-aligned head backwards and flip each tile.
 * The trail grows in pairs of columns and sometimes exposes its edge. */
static void flying_beam(uint8_t screen[][256][3], unsigned id, unsigned age,
                        unsigned cy, unsigned phase) {
  const FlightPattern *pattern = flight_pattern(id,false);
  static const int edge[] = {4,0,0,6,0,2,0,0};
  int width = 8*(int)pattern->width;
  unsigned entry = id == WIDE_SHOT ? 13 : 8;
  int left = 4 + 6*((int)age-(int)entry);
  int start = age < entry ? 0 : edge[(age-entry)%8];
  unsigned top = cy-4*pattern->height;
  for(unsigned y = 0; y < 8*pattern->height; y++) {
    const uint16_t *row = pattern->head+y/8*pattern->width;
    for(int x = start; x < 256 && x < left+width; x++) {
      unsigned cell = x < left ? pattern->trail[y/8] :
                      row[pattern->width-1-(x-left)/8] ^ 0x4000;
      unsigned ink = beam_ink(projectileTiles,cell,x-left,y);
      if(ink) color_pixel(screen[top+y][x],rush_colors[GOLD_AURA][phase][ink]);
    }
  }
}

bool can_draw_beam_flight(const MeleeScene *scene) {
  uint16_t card[6][4];
  if(!scene || scene->hero >= REV1_ENEMIES || scene->enemy >= REV1_ENEMIES) return false;
  unsigned sheet = fighter_sprites[scene->enemy].sheet;
  if(scene->extendedBeam) {
    if(!fighter_pose_layout(sheet,19)) return false;
    if(scene->beamImpact == ATTACK_MISSED && !fighter_pose_layout(sheet,21)) return false;
    if((scene->beamImpact == DEAL_DAMAGE || scene->beamImpact == NO_DAMAGE) &&
       (!fighter_pose_layout(sheet,1) || !fighter_pose_layout(sheet,20))) return false;
  }
  if(scene->barrage && (!fighter_pose_layout(sheet,10) ||
     (scene->beamImpact == ATTACK_MISSED && !fighter_pose_layout(sheet,9)))) return false;
  return fighter_stats[scene->hero].school < COUNT(suit_symbols) &&
         fighter_stats[scene->enemy].school < COUNT(suit_symbols) &&
         fighter_sprites[scene->enemy].colors && fighter_pose_layout(sheet,0) &&
         (!(scene->shockwave || scene->barrage) || fighter_pose_layout(sheet,4)) &&
         (scene->extendedBeam || scene->beamImpact != ATTACK_MISSED ||
          (fighter_pose_layout(sheet,10) &&
           fighter_pose_layout(sheet,11))) &&
         fighter_pose_layout(sheet,3) &&
         battle_card_tiles(card,scene->heroCard) && battle_card_tiles(card,scene->enemyCard);
}

/* After the second flash the palette pauses during changes of the
 * explosion layout. Each entry marks the next rotation of the four inks. */
static unsigned burst_phase(unsigned tick) {
  if(tick >= 214) return 1;
  if(tick >= 120) return ((tick-119-(tick >= 185))/2+3)%4;
  if(tick < 62) return tick < 50 ? tick/2%4 : 0;
  static const unsigned steps[] = {
    64,66,68,72,74,76,79,81,84,86,88,91,93,97,99,101,104,106,109,117,119
  };
  unsigned phase = 2;
  for(unsigned i = 0; i < COUNT(steps) && tick >= steps[i]; i++) phase++;
  return phase%4;
}

uint16_t radial_ink(unsigned palette, unsigned phase, unsigned ink) {
  static const uint16_t colors[RADIAL_PALETTES][4] = {
    {0x0010,0x029f,0x015f,0x001f},
    {0x340a,0x7ebf,0x7d59,0x7c13},
    {0x01a5,0x5ff7,0x2bf6,0x17e8},
    {0x2863,0x7ed0,0x7e10,0x7ca8}
  };
  phase %= 4;
  /* The last violet phase has one extra step of green in Rev 1. */
  if(palette == RADIAL_VIOLET && phase == 3 && ink == 1) return 0x7d79;
  return colors[palette][(ink+4-phase)%4];
}

static unsigned radial_color(unsigned x, unsigned y, unsigned phase) {
  unsigned ink = beam_ink(radialTiles,radialMap[y/8*32+x/8],x,y);
  return radial_ink(RADIAL_RED,phase,ink);
}

const uint16_t burst_colors[2][4] = {
  {0,0x7fff,0x1fff,0x1f3f}, {0,0x5fff,0x1fff,0x1f3f}
};
const uint16_t smoke_colors[8] = {0,0x7fff,0x6739,0x5294,0x7fff};
const uint16_t smoke_glow[8] = {0,0x7fff,0x1fff,0x1f3f,0x3fff};

/* The last explosion in the directory uses tiles 119–204 of the
 * same sheet. Mirror one quadrant about the center of a 32 by 24
 * tile screen. The compressed map ends after eight cells of row 23. */
void wide_explosion(uint16_t map[744]) {
  static const uint8_t quadrant[12][16] = {
    {  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,119,  0},
    {  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,120,  0},
    {  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,122,123,124,125,126,127},
    {  0,  0,  0,  0,  0,  0,  0,  0,  0,128,129,130,131,132,133,134},
    {  0,  0,  0,  0,135,136,  0,  0,137,138,139,140,141,142,143,144},
    {  0,  0,  0,  0,  0,145,146,147,148,149,150,151,152,  2,  2,153},
    {  0,  0,  0,  0,  0,  0,154,155,156,157,158,159,160,161,162,163},
    {  0,  0,  0,  0,164,165,166,167,168,169,170,  2,171,172,  2,  2},
    {  0,  0,  0,  0,  0,173,174,175,176,177,  2,  2,  2,  2,178,179},
    {  0,  0,  0,  0,  0,180,181,182,183,184,  2,  2,185,186,187,188},
    {  0,  0,189,189,189,189,190,191,192,  2,  2,193,194,  1,  1,  1},
    {  0,  0,  0,195,196,197,198,199,200,  2,201,202,203,204,  1,  1},
  };
  for(unsigned i = 0; i < 744; i++) {
    unsigned x = i%32, y = i/32;
    unsigned tile = quadrant[y < 12 ? y : 23-y][x < 16 ? x : 31-x];
    /* Rev 1 flips two transparent cells below the left and right
     * spikes, and swaps the vertical flip on two solid tiles. */
    bool flippedBlank = y == 19 && (x == 2 || x == 29);
    if(tile || flippedBlank) {
      if(x >= 16) tile |= 0x4000;
      if(y >= 12) tile |= 0x8000;
      if((x == 22 && y == 11) || (x == 9 && y == 12)) tile ^= 0x8000;
    }
    map[i] = tile;
  }
}

static void draw_burst_layer(uint8_t screen[][256][3], const uint16_t *map, unsigned width,
                           int shift, unsigned phase, bool white, unsigned palette, bool diamonds) {
  /* Upward scroll exposes the last row of the old diamond map.
   * Its indices now select explosion tiles. Only palette zero has
   * colors, so the outer bands mask the rays with black. */
  static const uint16_t lastRow[] = {
    1,1,1,1,0x4009,0xc00a,0x800a,9,0x4009,0xc00a,0x800a,9,0x4001,0x4001,0x4001,0x4001
  };
  const uint16_t *gold = burst_colors[white ? 0 : 1];
  for(unsigned y = 1; y < 168; y++) {
    unsigned v = y+shift;
    unsigned row = width == 32 ? v/8 : v/8+width/2-12;
    for(unsigned x = 0; x < 256; x++) {
      unsigned column = x/8+width/2-16;
      unsigned ink = map && row < width && column < width ?
        beam_ink(burstTiles,map[row*width+column],x,v) : 0;
      unsigned ray = beam_ink(radialTiles,radialMap[y/8*32+x/8],x,y);
      uint16_t color = ink ? gold[ink] : radial_ink(palette,phase,ray);
      if(v > 255 && diamonds) {
        unsigned u = x < 128 ? x : 255-x;
        ink = beam_ink(burstTiles,lastRow[u/8],u,v);
        if(ink) {
          color = u < 80 ? 0 : gold[ink];
          /* The wave leaves a second palette in the adjacent band. */
          if(palette == RADIAL_RED && white && u >= 64 && u < 80)
            color = burst_colors[1][ink];
        }
      }
      color_pixel(screen[y][x],color);
    }
  }
}

static void draw_burst_map(uint8_t screen[][256][3], const uint16_t *map, unsigned width,
                           int shift, unsigned phase, bool white, unsigned palette) {
  draw_burst_layer(screen,map,width,shift,phase,white,palette,palette == RADIAL_VIOLET);
}

static void draw_beam_burst(uint8_t screen[][256][3], unsigned tick, unsigned phase, bool wave) {
  memset(screen[0],0,sizeof screen[0]);
  if(tick >= 51 && tick < 62) {
    memset(screen[1],255,167*sizeof screen[0]);
    return;
  }
  const uint16_t *map = NULL;
  unsigned width = 32;
  int shift = 0;
  if(tick < 51) {
    if((tick >= 8 && (tick-8)%12 < 6) || tick == 50) map = raysMap;
    else { map = orbMap; width = 10; }
  } else if(tick < 119) {
    if(tick < 66 || (tick >= 85 && tick < 91) || tick >= (wave ? 115u : 116u)) {
      map = smallBurstMap;
      width = 12;
    } else if((tick >= 73 && tick < 79) || (tick >= 98 && tick < 104)) {
      map = largeBurstMap;
    } else {
      map = middleBurstMap;
      width = 16;
      if(wave) {
        if(tick < 69 || (tick >= 94 && tick < 98) || tick >= 105) shift = -2;
        if(tick >= 80 && tick < 85) shift = 2;
      } else {
        if((tick >= 66 && tick < 72) || tick >= 106) shift = -2;
        if((tick >= 81 && tick < 85) || (tick >= 91 && tick < 97)) shift = 2;
      }
    }
  }
  bool white = tick < 51 ? map == raysMap && phase < 2 : phase < 2;
  draw_burst_layer(screen,map,width,shift,phase,white,RADIAL_RED,wave);
}

static void beam_burst(uint8_t screen[][256][3], unsigned tick, unsigned phase) {
  draw_beam_burst(screen,tick,phase,false);
}

typedef enum { LARGE_PUFF, SMALL_PUFF, WISP, FADING_WISP } PuffSize;
typedef struct { unsigned start, x, y; PuffSize size; } SmokePuff;

static void smoke_puff(uint8_t screen[][256][3], const SmokePuff *track, unsigned count, unsigned age) {
  while(count > 1 && track[1].start <= age) { track++; count--; }
  draw_effect_pose(screen,NULL,PUFF_FIRST+track->size,track->x,track->y,0);
}

static unsigned cloud_pose(unsigned age) {
  return CLOUD_FIRST+age/8%3;
}

bool tick_smoke(BattleSmoke *smoke, RandomStreams *rng, bool outerPuffs) {
  if(smoke->age >= 63) return false;
  smoke->center = (ChargeSprite){128,96,cloud_pose(smoke->age)};
  /* Both effects seed the slots on entry. Only the full cloud runs
   * the outer sprite passes, where expired puffs get replaced. */
  for(unsigned i = 0; i < 2; i++) {
    EffectSlot *puff = &smoke->puffs[i];
    if(!smoke->age || outerPuffs) seed_effect(puff,rng);
    if(outerPuffs) puff->counter--;
  }
  smoke->age++;
  return true;
}

static void smoke_cloud(uint8_t screen[][256][3], unsigned age) {
  draw_effect_pose(screen,NULL,cloud_pose(age),128,97,0);
}

/* The central cloud contracts every eight frames. The two smaller
 * puffs use the positions seen in the Kaiwareman encounter. */
static void beam_smoke(uint8_t screen[][256][3], unsigned age, bool guard, bool wave) {
  /* The two outer slots on Gohan's cave route, from the sprite
   * pass at $1D:875F. The first puff update precedes the visible
   * cloud by a frame. These positions depend on the RNG at impact. */
  static const SmokePuff waveFront[] = {
    {0,149,113,LARGE_PUFF},
    {5,113,107,LARGE_PUFF},
    {11,111,86,WISP},
    {16,144,80,FADING_WISP},
    {23,148,77,FADING_WISP},
    {31,104,116,FADING_WISP},
    {34,112,82,FADING_WISP},
    {35,148,105,FADING_WISP},
    {39,107,117,WISP},
    {47,137,120,LARGE_PUFF},
    {54,136,110,FADING_WISP},
    {59,143,80,WISP},
  };
  static const SmokePuff waveBack[] = {
    {0,115,87,WISP},
    {3,140,108,FADING_WISP},
    {6,112,88,FADING_WISP},
    {13,105,108,LARGE_PUFF},
    {16,118,78,SMALL_PUFF},
    {21,139,117,WISP},
    {29,138,116,SMALL_PUFF},
    {32,146,114,SMALL_PUFF},
    {33,143,88,WISP},
    {40,111,80,WISP},
    {47,119,86,WISP},
    {52,148,118,FADING_WISP},
    {57,116,111,FADING_WISP},
    {59,141,78,LARGE_PUFF},
  };

  static const SmokePuff guardFront[] = {
    {0,146,116,SMALL_PUFF},
    {3,136,78,FADING_WISP},
    {8,143,73,WISP},
    {12,140,105,FADING_WISP},
    {16,111,111,WISP},
    {18,148,79,FADING_WISP},
    {20,108,83,FADING_WISP},
    {26,109,76,LARGE_PUFF},
    {29,143,86,WISP},
    {34,148,75,FADING_WISP},
    {40,147,74,WISP},
    {41,119,87,WISP},
    {43,140,81,FADING_WISP},
    {47,148,107,FADING_WISP},
    {53,136,116,FADING_WISP},
    {56,144,88,FADING_WISP},
  };
  static const SmokePuff guardBack[] = {
    {0,104,82,FADING_WISP},
    {1,115,88,WISP},
    {8,141,111,LARGE_PUFF},
    {10,147,118,WISP},
    {15,109,108,LARGE_PUFF},
    {18,106,117,SMALL_PUFF},
    {26,139,74,WISP},
    {27,139,110,WISP},
    {32,139,80,WISP},
    {39,145,116,LARGE_PUFF},
    {42,104,88,FADING_WISP},
    {49,111,111,WISP},
    {51,116,106,FADING_WISP},
    {52,105,87,LARGE_PUFF},
    {54,136,120,FADING_WISP},
    {61,146,112,SMALL_PUFF},
  };
  static const SmokePuff front[] = {
    {0,149,118,LARGE_PUFF},
    {5,113,88,LARGE_PUFF},
    {12,113,76,LARGE_PUFF},
    {15,105,110,LARGE_PUFF},
    {20,105,81,LARGE_PUFF},
    {24,149,115,LARGE_PUFF},
    {30,111,79,WISP},
    {32,148,74,FADING_WISP},
    {33,136,113,FADING_WISP},
    {37,141,76,LARGE_PUFF},
    {40,119,86,WISP},
    {45,139,82,WISP},
    {46,146,74,SMALL_PUFF},
    {47,140,112,FADING_WISP},
    {54,144,86,FADING_WISP},
    {59,119,84,WISP},
    {62,150,79,SMALL_PUFF},
  };
  static const SmokePuff back[] = {
    {0,115,84,WISP},
    {3,150,114,SMALL_PUFF},
    {4,150,86,SMALL_PUFF},
    {9,136,106,FADING_WISP},
    {10,114,80,SMALL_PUFF},
    {17,118,74,SMALL_PUFF},
    {18,144,119,FADING_WISP},
    {20,119,119,WISP},
    {22,140,75,FADING_WISP},
    {28,140,82,FADING_WISP},
    {29,140,118,FADING_WISP},
    {34,108,108,FADING_WISP},
    {37,107,106,WISP},
    {38,141,80,LARGE_PUFF},
    {45,137,80,LARGE_PUFF},
    {52,107,115,WISP},
    {58,117,109,LARGE_PUFF},
  };
  smoke_cloud(screen,age);
  if(wave) {
    smoke_puff(screen,waveBack,COUNT(waveBack),age+1);
    smoke_puff(screen,waveFront,COUNT(waveFront),age+1);
  } else if(guard) {
    smoke_puff(screen,guardBack,COUNT(guardBack),age);
    smoke_puff(screen,guardFront,COUNT(guardFront),age);
  } else {
    smoke_puff(screen,back,COUNT(back),age);
    smoke_puff(screen,front,COUNT(front),age);
  }
}

enum {
  BEAM_RESULT = 142+120+95, BEAM_TEXT = BEAM_RESULT+9,
  SHOCK_RESULT = 106, SHOCK_DODGE_RESULT = 140, SHOCK_CANCEL_RESULT = 110, SHOCK_GUARD_RESULT = 86,
  BARRAGE_RESULT = 137, DEFLECTION_RESULT = 206, BARRAGE_DODGE_RESULT = 209,
  BEAM_EXIT = 13
};

/* During the fade the printer is polled on alternate frames. */
static unsigned defeat_fast_age(unsigned confirm, unsigned start) {
  if(!confirm) return UINT32_MAX;
  if(confirm >= start-1) return confirm+9-start;
  return confirm < start-16 ? 0 : (confirm+16-start)/2;
}

/* The same text printer runs during the beam and rush knockouts.
 * Keep looping the two arrow frames until the player dismisses it. */
static void advance_defeat(unsigned enemy, unsigned start, unsigned tick,
                           unsigned *speedUp, unsigned *dismiss) {
  if(*dismiss) return;
  unsigned frames = beam_defeat_frames(enemy,defeat_fast_age(*speedUp,start));
  if(tick > start && tick+9 >= start+frames)
    *dismiss = tick;
  else if(!*speedUp && tick >= start-18 && (tick >= start-1 || (start-tick)%2 == 0))
    *speedUp = tick;
}

bool advance_splash_defeat(MeleeScene *scene, unsigned *remaining, bool confirm) {
  if(!scene || !remaining || !*remaining || scene->move != SHORT_FALL || !scene->defeated) return false;
  unsigned duration = melee_duration(scene);
  if(*remaining > duration) return false;
  unsigned tick = duration-*remaining+1;
  if(confirm && tick < SPLASH_RESULT) return false;
  if(confirm) advance_defeat(scene->enemy,SPLASH_RESULT+30,tick,&scene->confirmTick,&scene->dismissTick);
  if(!scene->dismissTick && tick == duration) tick -= 16;
  *remaining = melee_duration(scene)-tick;
  return true;
}

/* Large poses on Frieza's third sheet take extra upload frames.
 * Gohan's smaller poses need one fewer frame on each change. */
typedef struct {
  unsigned cast, flash, blast, result;
} BeamTiming;

static BeamTiming extended_timing(const MeleeScene *scene) {
  unsigned sheet = fighter_sprites[scene->enemy].sheet;
  bool large = sheet == SHEET_FRIEZA3;
  if(scene->beamImpact == ATTACK_MISSED) {
    unsigned result = sheet == SHEET_GOHAN ? 260 : large ? 292 : 275;
    return (BeamTiming){112+large,193+2*large,0,result};
  }
  if(scene->beamImpact == GRADE_ZERO) {
    unsigned flash = large ? 201 : 192;
    return (BeamTiming){112+large,flash,0,flash+91};
  }
  if(sheet == SHEET_GOHAN) return (BeamTiming){112,192,281,586};
  if(sheet == SHEET_FRIEZA3) return (BeamTiming){113,201,293,599};
  return (BeamTiming){112,192,283,589};
}

SoundCue extended_beam_sound(const MeleeScene *scene, unsigned tick) {
  if(!scene || scene->enemy >= REV1_ENEMIES) return CUE_SILENT;
  BeamTiming timing = extended_timing(scene);
  if(tick == 61) return CUE_STOP;
  if(tick == timing.cast) return CUE_BARRAGE_CAST;
  if(scene->beamImpact == ATTACK_MISSED)
    return tick == timing.cast+55 ? CUE_DODGE : CUE_SILENT;
  if(scene->beamImpact == GRADE_ZERO)
    return tick+1 == timing.flash ? CUE_DEFLECT : CUE_SILENT;
  if(tick == timing.blast-50) return CUE_FINAL_BLAST;
  return CUE_SILENT;
}

static unsigned impact_result(const MeleeScene *scene) {
  if(scene->energyWave) return BEAM_RESULT+1;
  if(scene->barrage) {
    if(scene->beamImpact == ATTACK_MISSED) return BARRAGE_DODGE_RESULT;
    return scene->beamImpact == GRADE_ZERO ? DEFLECTION_RESULT : BARRAGE_RESULT;
  }
  if(scene->extendedBeam) return extended_timing(scene).result;
  if(!scene->shockwave) return BEAM_RESULT;
  if(scene->beamImpact == ATTACK_MISSED) return SHOCK_DODGE_RESULT;
  if(scene->beamImpact == GRADE_ZERO) return SHOCK_CANCEL_RESULT;
  return scene->beamImpact == NO_DAMAGE ? SHOCK_GUARD_RESULT : SHOCK_RESULT;
}

static unsigned beam_text_start(const MeleeScene *scene) {
  if(scene->energyWave || scene->barrage || scene->shockwave || scene->extendedBeam) return impact_result(scene)+9;
  if(scene->beamImpact == ATTACK_MISSED) return 182;
  if(scene->beamImpact == GRADE_ZERO) return 153;
  return BEAM_TEXT;
}

/* The follow-up starts after nine empty message frames. Other turns
 * hold for eleven frames and return through a solid-color shot. */
static unsigned beam_clear_frames(const MeleeScene *scene) {
  return scene->beamFollowUp ? 9 : 11+BEAM_EXIT;
}

unsigned beam_flight_duration(const MeleeScene *scene) {
  if(!scene || scene->enemy >= REV1_ENEMIES) return 0;
  if(scene->defeated) return scene->dismissTick ? scene->dismissTick+BEAM_EXIT : impact_result(scene)+37+24;
  unsigned start = beam_text_start(scene), fast = fast_age(start,scene->confirmTick);
  unsigned frames = scene->beamImpact == GRADE_ZERO ? cancellation_frames(scene->enemy,fast) :
    result_message_frames(scene->enemy,scene->damage,scene->beamImpact == ATTACK_MISSED,fast);
  return start+frames+60+beam_clear_frames(scene);
}

/* A surviving target returns to the next turn automatically. A knockout
 * waits at the blinking arrow until the player acknowledges it. */
bool advance_beam_flight(MeleeScene *scene, unsigned *remaining, bool confirm) {
  unsigned duration = beam_flight_duration(scene);
  if(!remaining || !*remaining || *remaining > duration) return false;
  unsigned tick = duration-*remaining+1;
  if(scene->defeated) {
    if(confirm && tick < impact_result(scene)) return false;
    if(confirm) advance_defeat(scene->enemy,impact_result(scene)+30,tick,&scene->confirmTick,&scene->dismissTick);
    if(!scene->dismissTick && tick == duration) tick -= 16;
  } else if(confirm) {
    if(scene->confirmTick || tick+3 < beam_text_start(scene) || tick >= duration-60-beam_clear_frames(scene)) return false;
    scene->confirmTick = tick;
  }
  *remaining = beam_flight_duration(scene)-tick;
  return true;
}

static bool vertical_lines(uint8_t screen[][256][3], int scroll, bool dim, bool reverse) {
  LightColumn sky[32][32];
  if(!load_light_columns(sky)) return false;
  const RushGradient *gradient = &rush_gradients[reverse];
  for(unsigned y = 1; y < 168; y++)
    for(unsigned x = 0; x < 256; x++) {
      LightColumn tile = sky[((y+scroll)/8)%32][x/8];
      unsigned shade = beamShades[tile.band*4+tile.shade];
      bool line = tile.slit && x%8 == 3;
      color_pixel(screen[y][x],line ? gradient->streak : gradient->bands[dim][shade]);
    }
  return true;
}

/* The vertical speed lines use the opening recap's light columns.
 * The camera advances every other frame until the defender returns. */
static bool beam_dodge(uint8_t screen[][256][3], const MeleeScene *scene, unsigned tick) {
  unsigned enemy = scene->enemy;
  if(tick < 112) {
    unsigned age = tick < 111 ? tick-69 : 41;
    horizontal_lines(screen,&rush_gradients[0],400,tick < 96 || tick%8 >= 4,false);
    flying_beam(screen,WIDE_SHOT,age,96,tick < 111 ? tick%3 : 2);
    return paint_pose(screen,enemy,11,118,72-9*(int)(tick-94),true,false,false,15);
  }
  memset(screen[0],0,sizeof screen[0]);
  if(tick < 117) {
    for(unsigned y = 1; y < 168; y++)
      for(unsigned x = 0; x < 256; x++) color_pixel(screen[y][x],rush_gradients[0].streak);
    return true;
  }
  unsigned steps = tick < 129 ? 0 : tick < 157 ? (tick-127)/2 : tick-142;
  bool dim = tick < 129 ? tick >= 120 && tick < 124 :
             tick < 157 ? (tick-129)%16 < 8 : tick < 171 && (tick+1)%8 < 4;
  /* The rapid-fire shot enters on a different palette phase. */
  if(scene->barrage) {
    dim = tick < 129 ? (tick+2)%8 < 4 :
          tick < 157 ? (tick-125)%16 < 8 : tick < 171 && (tick-157)%8 < 4;
  }
  if(scene->shockwave) {
    dim = tick < 129 ? tick >= 121 && tick < 125 :
          tick < 157 ? (tick+13)%16 < 8 : tick < 172 && tick%8 < 4;
  }
  if(!vertical_lines(screen,-16*(int)steps,dim,false)) return false;
  return tick < 129 || paint_pose(screen,enemy,10,120,116,true,false,false,
                                  returning_columns(tick-129,false,false));
}

static bool beam_cancel(uint8_t screen[][256][3], const MeleeScene *scene, unsigned tick) {
  if(tick < 100) {
    horizontal_lines(screen,&rush_gradients[0],384,true,false);
    flying_beam(screen,WIDE_SHOT,23,96,2);
  } else if(tick < 123) {
    memset(screen[0],0,sizeof screen[0]);
    for(unsigned y = 1; y < 168; y++)
      for(unsigned x = 0; x < 256; x++) color_pixel(screen[y][x],rush_gradients[0].streak);
  } else {
    unsigned start = scene->shockwave ? 123 : 122;
    beam_burst(screen,214,tick < 143 ? (tick-start)/2%4 : 1);
  }
  int shake = tick >= 124 && tick < 142 && tick%4 < 2 ? 2 : 0;
  return paint_pose(screen,scene->enemy,0,118+shake,96,true,false,false,15);
}

/* Goku alternates hands every 41 frames. The first three balls
 * approach the camera. The fourth grows in place for eight frames
 * per size as the speed lines give way to the radial pattern. */
static bool barrage_cast(uint8_t screen[][256][3], const ChaseTiles *tiles,
                         const MeleeScene *scene, unsigned tick) {
  enum { LINES = 40, READY = 42, FIRST = 73, RAYS = 194, FLASH = 260 };
  unsigned elapsed = tick < FIRST ? 0 : tick-FIRST;
  unsigned shot = elapsed/41 < 3 ? elapsed/41 : 3;
  unsigned age = elapsed-41*shot;
  bool right = shot%2;
  if(tick < LINES) {
    unsigned sky = scene->stage == EARTH_SEA_STAGE || scene->stage == EARTH_PLAIN_STAGE ?
                   coastalSkyColors[0] : skyColors[0];
    horizontal_lines(screen,&rush_gradients[0],0,false,sky);
  } else if(tick < RAYS) {
    /* The line positions reset at release. The brightness cycle
     * continues across throws, counting only scrolling frames. */
    unsigned step = tick < READY ? 0 : tick-41-(tick >= FIRST-1);
    unsigned scroll = step;
    if(tick >= FIRST) {
      unsigned windup = age < 3 ? age : 2;
      if(age < 7) {
        step = 31+35*shot+windup;
        scroll = shot ? 16+windup : step;
      } else {
        scroll = age-7-(age >= 29)-(age == 40);
        step = 34+35*shot+scroll;
      }
    }
    horizontal_lines(screen,&rush_gradients[0],16*scroll,step%8 < 4,0);
  } else if(tick < FLASH) {
    unsigned phase = tick < 200 ? 1+(tick-RAYS)/2 : tick < 204 ? 3 : (tick-204)/2%4;
    memset(screen[0],0,sizeof screen[0]);
    for(unsigned y = 1; y < 168; y++)
      for(unsigned x = 0; x < 256; x++) color_pixel(screen[y][x],radial_color(x,y,phase));
  } else {
    horizontal_lines(screen,&rush_gradients[0],0,false,tick < 292 && (tick-FLASH)%8 < 4 ? 0x7fff : 0x4ccc);
  }
  if(tick < READY || tick > FLASH) return true;
  if(tick < FIRST || (shot < 3 && age >= 30))
    return paint_pose(screen,scene->hero,PALM_READY,128,96,false,false,false,15);
  if(!paint_pose(screen,scene->hero,PALM_RELEASE,right ? 120 : 128,96,right,false,false,15)) return false;
  EnergyBall ball;
  BallStyle style = shot == 3 ? HELD_BALL : THROWN_BALL;
  if(age >= 8 && tick < FLASH && energy_ball_frame(&ball,style,0x22,SHEET_GOKU,
                                                   PALM_RELEASE+right,right,age-8)) {
    /* The palette holds for one frame on the third throw. */
    unsigned phase = (tick-FIRST-8-(tick >= 166))%3;
    energy_ball(screen,tiles,ball.x,ball.y+1,ball.size,phase);
  }
  return true;
}

/* Follow the first shot across open sky, then pan past the enemy
 * as it dodges. The next pass catches it higher in the air. */
static bool barrage_flight(uint8_t screen[][256][3], const MeleeScene *scene, unsigned age) {
  unsigned step = age ? age-1-(age >= 58)-(age >= 61)-(age >= 87) : 0;
  if(age >= 118) {
    step = age < 122 ? 113 : age < 126 ? 114+(age-122)/2 :
           age < 153 ? 116+age-126 : 143;
  }
  horizontal_lines(screen,&rush_gradients[0],16*step,(step+2)%8 < 4 && age < 157,0);
  if(age >= 8 && age < 57) flying_beam(screen,NARROW_SHOT,age-8,96,age%3);
  if(age >= 68 && age < 122) {
    unsigned travel = age < 118 ? age-68-(age >= 87) : 48;
    flying_beam(screen,NARROW_SHOT,travel,96,travel%3);
  }
  if(age >= 63 && age < 124) {
    int x = age < 86 ? 118+6*(86-(int)age) : 118;
    bool sidestep = age >= 88;
    return paint_pose(screen,scene->enemy,sidestep ? 10 : 0,x,sidestep ? 99 : 96,true,false,false,15);
  }
  if(age >= 130) {
    if(age >= 132 && age < 153) flying_beam(screen,NARROW_SHOT,age-132,80,(age-132-(age >= 148))%3);
    int x = age < 153 ? 118+6*(153-(int)age) : 118;
    return paint_pose(screen,scene->enemy,age < 155 ? 10 : 4,x,age < 155 ? 92 : 89,true,false,false,15);
  }
  return true;
}

/* The strength roll tells the defender which of the four passes
 * connects first. A hit interrupts the pan for a flash, so the next
 * pass starts 77 frames later instead of the 64 after a sidestep. */
enum { BARRAGE_FLIGHT = 294, FIRST_SIDESTEP = 447, HIT_INTERVAL = 77 };
static const unsigned firstFlash[] = {0,0,516,452,385};
static const unsigned explosion[] = {0,584,597,610,620};

/* The first missed passes last 64 frames each. Connecting shots
 * interrupt the flight sound until the camera picks up the next one. */
SoundCue barrage_sound(const MeleeScene *scene, unsigned age) {
  if(age >= 79 && age <= 202 && (age-79)%41 == 0) return CUE_BARRAGE_CAST;
  if(age == 296) return CUE_BARRAGE_FLIGHT;
  Impact outcome = scene->beamImpact;
  unsigned hits = scene->barrageHits;
  if(outcome == ATTACK_MISSED || outcome == GRADE_ZERO) {
    if(age == 419) return CUE_BARRAGE_FLIGHT;
    if(age == 415) return CUE_STOP;
    if(outcome == ATTACK_MISSED) {
      if(age == 479 || age == 543 || age == 621) return CUE_STOP;
      if(age == 483 || age == 547) return CUE_BARRAGE_FLIGHT;
      if(age == 574) return CUE_DODGE;
    } else {
      if(age == 446 || age == 528 || age == 610) return CUE_DEFLECT;
      if(age == 501 || age == 583) return CUE_BARRAGE_FLIGHT;
    }
    return CUE_SILENT;
  }
  if(!hits || hits > 4) return CUE_SILENT;
  for(unsigned i = 0; i < 4-hits; i++) {
    if(age == 415+64*i) return CUE_STOP;
    if(age == 419+64*i) return CUE_BARRAGE_FLIGHT;
  }
  for(unsigned i = 0; i+1 < hits; i++) {
    unsigned start = firstFlash[hits]+i*HIT_INTERVAL;
    if(age == start-(!i && hits == 4 ? 1 : 4)) return CUE_STOP;
    if(age == start+43) return CUE_BARRAGE_FLIGHT;
  }
  if(age == explosion[hits]-10) return CUE_STOP;
  if(age == explosion[hits]-1) return CUE_BEAM_HIT;
  return CUE_SILENT;
}

unsigned barrage_duration(const MeleeScene *scene) {
  if(scene->beamImpact == ATTACK_MISSED || scene->beamImpact == GRADE_ZERO)
    return FIRST_SIDESTEP;
  return scene->barrageHits <= 4 && scene->barrageHits ? explosion[scene->barrageHits]+40 : 0;
}

static bool barrage_dodge(uint8_t screen[][256][3], const MeleeScene *scene, unsigned tick);

static bool barrage_hit(uint8_t screen[][256][3], const MeleeScene *scene, unsigned elapsed) {
  unsigned hits = scene->barrageHits;
  unsigned enemy = scene->enemy;
  if(elapsed >= explosion[hits]) {
    horizontal_lines(screen,&rush_gradients[0],0,false,0x7fff);
    return true;
  }
  if(hits == 1) {
    unsigned age = elapsed-FIRST_SIDESTEP;
    if(age < 128) return barrage_dodge(screen,scene,age);
    horizontal_lines(screen,&rush_gradients[0],16,true,0);
    return paint_pose(screen,enemy,10,118,99,true,false,false,15);
  }
  if(elapsed < firstFlash[hits]) {
    if(hits == 3) return barrage_flight(screen,scene,elapsed-BARRAGE_FLIGHT);
    if(hits == 2 && elapsed < firstFlash[hits]-5) return barrage_dodge(screen,scene,elapsed-FIRST_SIDESTEP);
    unsigned age = elapsed-(firstFlash[hits]-5);
    unsigned step = hits == 4 ? 3 : 8;
    horizontal_lines(screen,&rush_gradients[0],16*step,hits == 4 ? age >= 4 : age < 3,0);
    if(age < 2) return paint_pose(screen,enemy,hits == 4 ? 0 : 9,118,hits == 4 ? 96 : 105,true,false,false,15);
    return paint_pose(screen,enemy,4,118,hits == 4 ? 96 : 105,true,false,false,15);
  }

  /* The palette cycle continues across passes. Record the phase at
   * the start of each flash and at the resumption of scrolling. */
  typedef struct {
    unsigned flash, scroll;
    bool endsWhite, dimTransition;
    unsigned dimFrom, dimUntil;
  } PassLight;
  static const PassLight phases[3][3] = {
    {{2,7,false,false,0,0}},
    {{1,6,false,false,72,74}, {3,0,true,false,0,0}},
    {{5,2,true,true,74,77}, {7,4,false,true,72,76}, {1,6,false,false,72,81}}
  };
  static const unsigned height[] = {96,BARRAGE_HIGH+1,BARRAGE_LOW+1,96};
  unsigned pass = (elapsed-firstFlash[hits])/HIT_INTERVAL;
  if(pass >= hits-1) pass = hits-2;
  unsigned shot = 4-hits+pass;
  unsigned tick = elapsed-firstFlash[hits]-HIT_INTERVAL*pass;
  PassLight light = phases[hits-2][pass];
  if(tick < 39) {
    bool white = tick >= 30 ? light.endsWhite : (tick+light.flash)%8 < 4;
    horizontal_lines(screen,&rush_gradients[0],0,false,white ? 0x7fff : 0x4ccc);
    return tick >= 32 || paint_pose(screen,enemy,4,118,height[shot],true,false,false,15);
  }
  if(tick == 39) {
    RushGradient gradient = rush_gradients[0];
    gradient.streak = light.endsWhite ? 0x7fff : 0x4ccc;
    horizontal_lines(screen,&gradient,0,light.dimTransition,0);
    return true;
  }
  unsigned step = tick < 46 ? (tick-40)/2 : tick < 72 ? tick-43 : 29;
  bool dim = tick < 72 ? (step+light.scroll)%8 < 4 :
             tick >= light.dimFrom && tick < light.dimUntil;
  horizontal_lines(screen,&rush_gradients[0],16*step,dim,0);
  if(tick >= 51 && tick < 72)
    flying_beam(screen,NARROW_SHOT,tick-51,shot_height(shot+1),(tick-49+(!shot && tick < 61))%3);
  if(tick < 48) return true;
  int x = tick < 72 ? 118+6*(72-(int)tick) : 118;
  return paint_pose(screen,enemy,4,x,height[shot+1],true,false,false,15);
}

bool draw_energy_barrage(uint8_t screen[][256][3], const ChaseTiles *tiles, const TextFont *font,
                         const MeleeScene *scene, AttackPanel panel, unsigned tick) {
  if(!screen || !tiles || !font || !scene || tick >= barrage_duration(scene)) return false;
  enum { FLIGHT = BARRAGE_FLIGHT };
  bool allHit = scene->barrageHits == 4 && scene->beamImpact != ATTACK_MISSED &&
                scene->beamImpact != GRADE_ZERO;
  unsigned contact = allHit ? firstFlash[4]-5 : FIRST_SIDESTEP;
  if(tick < FLIGHT) {
    if(!barrage_cast(screen,tiles,scene,tick)) return false;
  } else if(tick < contact) {
    if(!barrage_flight(screen,scene,tick-FLIGHT)) return false;
  } else if(!barrage_hit(screen,scene,tick)) return false;
  if(tick < FLIGHT+2) return draw_attack_panel(screen,font,panel,UINT32_MAX,false);
  return status_panel(screen,font,scene);
}

/* Taiyōken switches to the status cards one frame after the flash.
 * The target alternates its ready and recoil poses every five frames. */
enum { FLARE_RAYS = 88, FLARE_FLASH = FLARE_RAYS+FLARE_WINDUP, FLARE_TARGET = 160,
       FLARE_LINES = 199, FLARE_RESULT = 231, FLARE_TEXT = FLARE_RESULT+9,
       FLARE_EXIT = 13 };

unsigned flare_reaction(unsigned step) {
  return step%2 ? 0 : 4;
}

unsigned solar_flare_duration(const MeleeScene *scene, bool blinded) {
  unsigned fast = fast_age(FLARE_TEXT,scene->confirmTick);
  unsigned frames = flare_message_frames(scene->enemy,blinded,fast);
  return frames ? FLARE_TEXT+frames+60+11+FLARE_EXIT : 0;
}

bool accelerate_solar_flare(MeleeScene *scene, bool blinded, unsigned *remaining) {
  if(!scene || !remaining || !*remaining || scene->confirmTick) return false;
  unsigned duration = solar_flare_duration(scene,blinded);
  if(*remaining > duration) return false;
  unsigned tick = duration-*remaining+1;
  if(tick+3 < FLARE_TEXT || tick+60+11+FLARE_EXIT >= duration) return false;
  scene->confirmTick = tick;
  *remaining = solar_flare_duration(scene,blinded)-tick;
  return true;
}

bool draw_solar_flare(uint8_t screen[][256][3], const TextFont *font, const MeleeScene *scene,
                      AttackPanel panel, bool blinded, unsigned remaining) {
  if(!screen || !font || !scene || !remaining) return false;
  unsigned duration = solar_flare_duration(scene,blinded);
  if(remaining > duration) return false;
  unsigned tick = duration-remaining;
  memset(screen[0],0,sizeof screen[0]);
  if(tick < 27) {
    unsigned sky = scene->stage == EARTH_SEA_STAGE || scene->stage == EARTH_PLAIN_STAGE ?
                   coastalSkyColors[0] : skyColors[0];
    horizontal_lines(screen,&rush_gradients[0],0,false,sky);
  } else if(tick < FLARE_RAYS) {
    unsigned step = tick < 29 ? 0 : tick-28;
    horizontal_lines(screen,&rush_gradients[0],256-16*step,!step || (step-1)%8 >= 4,0);
  } else if(tick < FLARE_FLASH) {
    unsigned phase = (tick-FLARE_RAYS+3)/2%4;
    for(unsigned y = 1; y < 168; y++)
      for(unsigned x = 0; x < 256; x++) color_pixel(screen[y][x],radial_color(x,y,phase));
  } else if(tick < FLARE_LINES) {
    unsigned color = 0x029f;
    if(tick >= FLARE_TARGET-2) {
      bool white = tick < 192 && (tick-157)%10 < 5;
      color = white ? 0x7fff : 0x4ccc;
    }
    horizontal_lines(screen,&rush_gradients[0],0,false,color);
  } else if(remaining > FLARE_EXIT) {
    unsigned step = tick < FLARE_LINES+2 ? 0 : tick-FLARE_LINES-1;
    bool dim = step < 30 && (!step || (step-1)%8 >= 4);
    if(!vertical_lines(screen,-10*(int)step,dim,false)) return false;
  } else horizontal_lines(screen,&rush_gradients[0],0,false,rush_gradients[0].streak);

  if(tick >= 29 && tick < FLARE_FLASH+2 &&
     !paint_pose(screen,scene->hero,PALM_READY,128,96,false,false,false,15)) return false;
  if(tick >= FLARE_TARGET && remaining > FLARE_EXIT) {
    unsigned age = tick-FLARE_TARGET;
    unsigned pose = blinded ? 3 : 0;
    if(age < 41) {
      unsigned step = age/(FLARE_HOLD+1);
      pose = flare_reaction(step < FLARE_REACTIONS ? step : FLARE_REACTIONS-1);
    }
    if(!paint_pose(screen,scene->enemy,pose,120,96,true,false,false,15)) return false;
  }
  if(tick <= FLARE_FLASH) return draw_attack_panel(screen,font,panel,UINT32_MAX,false);
  if(tick < FLARE_RESULT) return status_panel(screen,font,scene);
  if(remaining < FLARE_EXIT) return flare_panel(screen,font,scene->enemy,blinded,0,0,false);
  if(!flare_panel(screen,font,scene->enemy,blinded,tick-FLARE_RESULT,
                  fast_age(FLARE_TEXT,scene->confirmTick),remaining > FLARE_EXIT+11)) return false;
  return tick != FLARE_RESULT || status_portraits(screen,scene);
}

/* First to second form. Each growth stage flickers between the
 * previous and next drawings four times before holding the new one. */
AwakeningPose frieza_growth(unsigned stage, unsigned cut) {
  if(stage >= FRIEZA_STAGES || cut >= FRIEZA_STAGE_CUTS) return (AwakeningPose){0};
  unsigned current = 36+stage;
  unsigned previous = stage ? current-1 : 28;
  return (AwakeningPose){F_FRIEZA1,cut%2 ? previous : current,
                         cut+1 == FRIEZA_STAGE_CUTS ? 30 : 5};
}

/* $10:843D. Each palette has three brightness levels. The warm and
 * silver ramps run in the opposite order to the violet and green. */
const uint16_t diamond_colors[DIAMOND_COLORS][3][RUSH_BANDS] = {
  [DIAMOND_GOLD] = {
    {0x3f3f,0x477f,0x53bf,0x63ff,0x7fff,0x7fff,0x7fff,0x7fff,0x7fff},
    {0x01df,0x0a7f,0x1b3f,0x379f,0x4fff,0x7fff,0x7fff,0x7fff,0x7fff},
    {0x00d5,0x0119,0x099e,0x1a7f,0x273f,0x37bf,0x53ff,0x7fff,0x7fff}
  },
  [DIAMOND_SILVER] = {
    {0x5d4a,0x65ad,0x6e31,0x72b5,0x7f39,0x7f9c,0x7fff,0x7fff,0x7fff},
    {0x54e7,0x5d4a,0x65ad,0x6e31,0x72b5,0x7f39,0x7f9c,0x7fff,0x7fff},
    {0x4042,0x4ca5,0x5908,0x5d8c,0x6210,0x6a73,0x72f7,0x7b7b,0x7fff}
  },
  [DIAMOND_VIOLET] = {
    {0x58cd,0x68f0,0x6d72,0x75d5,0x7a37,0x7e99,0x7efb,0x7f5d,0x7fff},
    {0x5d50,0x6992,0x6df4,0x7256,0x7698,0x7efb,0x7f5d,0x7fff,0x7fff},
    {0x6992,0x6df4,0x7256,0x7698,0x7efb,0x7f5d,0x7fff,0x7fff,0x7fff}
  },
  [DIAMOND_GREEN] = {
    {0x09e2,0x1244,0x1ea7,0x2aea,0x3b2e,0x4b72,0x5bb6,0x6bda,0x7fff},
    {0x1244,0x1ea7,0x2aea,0x3b2e,0x4b72,0x5bb6,0x6bda,0x7fff,0x7fff},
    {0x1ea7,0x2aea,0x3b2e,0x4b72,0x5bb6,0x6bda,0x7fff,0x7fff,0x7fff}
  }
};

/* Four-tile bands of diamonds move vertically. Adjacent edges meet
 * on alternating scanlines and the right half mirrors the left. */
static void diamond_backdrop(uint8_t screen[][256][3], unsigned palette,
                             unsigned step, unsigned clock, bool lateScroll) {
  static const unsigned cycle[] = {2,1,0,1};
  const uint16_t *colors = diamond_colors[palette][cycle[(clock+3)/4%4]];
  for(unsigned y = 1; y < 168; y++) {
    unsigned row = (y+10*(step-(lateScroll && y == 1)))%32;
    unsigned d = row < 16 ? row : 31-row;
    unsigned a = (d+1)/2, b = d ? d/2+1 : 0;
    unsigned edge[] = {a,8-b,b,8-a};
    for(unsigned x = 0; x < 128; x++) {
      unsigned band = 0;
      if(x >= 96) band = 8;
      else if(x >= 32) {
        unsigned tile = x/8-4;
        band = tile+(x%8 >= edge[tile%4]);
      }
      color_pixel(screen[y][x],colors[band]);
      color_pixel(screen[y][255-x],colors[band]);
    }
  }
}

/* The small round aura uses the same mirrored tile set as a rush.
 * Its upper left quarter is layout $1E in the battle effect table. */
static void round_aura(uint8_t screen[][256][3], unsigned phase) {
  const uint16_t *palette = rush_colors[GOLD_AURA][phase%3];
  for(unsigned row = 8; row < 12; row++) {
    uint8_t cells[16];
    unsigned width = glow_row(3,row,cells);
    for(unsigned col = 0; col < width; col++)
      for(unsigned y = 0; y < 8; y++)
        for(unsigned x = 0; x < 8; x++) {
          char ink = meleeEffects[cells[col]][y][x];
          if(ink == '.') continue;
          unsigned u = 128-8*width+8*col+x, v = 8*row+y;
          for(unsigned side = 0; side < 2; side++) {
            unsigned px = side ? 255-u : u;
            color_pixel(screen[v][px],palette[ink-'A'+1]);
            color_pixel(screen[191-v][px],palette[ink-'A'+1]);
          }
        }
  }
}

bool draw_energy_wave(uint8_t screen[][256][3], const ChaseTiles *tiles, const TextFont *font,
                      AttackPanel panel, unsigned tick) {
  enum { LOAD = 28, AURA = 67, RELEASE = 99, RAYS = 132, ORB = 138, FLASH = 194 };
  if(!screen || !tiles || !font || tick >= ENERGY_WAVE_FRAMES) return false;
  memset(screen[0],0,sizeof *screen);
  if(tick < LOAD) memset(screen,0,168*sizeof *screen);
  else {
    unsigned age = tick-LOAD;
    if(age < RAYS) {
      /* Scroll pauses while the aura, open hands and rays transfer. */
      unsigned step = age ? age-1 : 0;
      if(age > 60) step -= age < 64 ? age-60 : 3;
      if(age >= 65) step--;
      if(age >= 98) step--;
      if(age >= 128) step = 121;
      diamond_backdrop(screen,DIAMOND_GOLD,step,step+14,false);
      if(age >= AURA) {
        unsigned pulse = age-AURA+2-(age >= 84)-(age >= 98);
        round_aura(screen,age >= 128 ? 0 : pulse);
      }
    } else if(age < FLASH) {
      unsigned phase = age < ORB-1 ? 1 : (2+(age+1-ORB)/2)%4;
      draw_burst_map(screen,NULL,32,0,phase,false,RADIAL_RED);
    } else {
      bool white = age >= FLASH+27 || (age-FLASH+1)%8 >= 4;
      horizontal_lines(screen,&rush_gradients[0],0,false,white ? 0x7fff : 0x4ccc);
    }
    if(age >= 2 && age <= FLASH &&
       !paint_pose(screen,panel.actor,age < RELEASE ? 23 : 26,128,96,false,false,false,15)) return false;
    if(age >= ORB && age < FLASH)
      energy_ball(screen,tiles,128,89,(age-ORB)/8,(age-ORB)%3);
  }
  return draw_attack_panel(screen,font,panel,UINT32_MAX,false);
}

static bool draw_ape_face(uint8_t screen[][256][3], GreatApe ape, unsigned pose, SpriteTile *tiles) {
  /* Poses 3 and 4 use the full combat sheet for both fighters. */
  unsigned count = load_ape_face(tiles,ape.gohan && pose < 3);
  const ApeLayout *face = &apeLayouts[pose];
  for(unsigned i = 0; i < face->count; i++) {
    ApePiece part = face->pieces[i];
    for(int y = 0; y < 16; y++) {
      int v = ape.y+65+part.y+y;
      if(v < 1 || v >= 168) continue;
      for(int x = 0; x < 16; x++) {
        int u = 116+part.x+x;
        u = ape.x+(ape.mirrored ? 255-u : u);
        unsigned tile = part.tile+16*(y/8)+x/8;
        if(tile >= count) return false;
        unsigned ink = tiles[tile][y%8][x%8];
        if(ink && u >= 0 && u < 256) color_pixel(screen[v][u],apeFaceColors[ink]);
      }
    }
  }
  return true;
}

typedef enum { APE_BODY_ONLY, APE_WITH_FACE, APE_FIST } ApePart;

static bool draw_ape(uint8_t screen[][256][3], GreatApe ape, ApePart part, unsigned pose) {
  /* Face sprites sit behind the high-priority body layer. Map cells
   * use 2-bit ink and select a four-color group independently. */
  SpriteTile tiles[APE_SHEET_TILES];
  if(part == APE_WITH_FACE && !draw_ape_face(screen,ape,pose,tiles)) return false;
  ApeLayer layer = ape.gohan ? GOHAN_BODY : VEGETA_BODY;
  if(part == APE_FIST) layer = ape.gohan ? GOHAN_ARM : VEGETA_ARM;
  const BattleEffectMap *map = &apeMaps[layer];
  const uint16_t *colors = apeBodyColors+(ape.gohan ? 32 : 0);
  unsigned count = load_ape_layer(tiles,layer);
  for(unsigned row = 0; row < map->height; row++) {
    const BattleEffectRow *run = &map->rows[row];
    for(unsigned i = 0; i < run->count; i++) {
      unsigned cell = run->tiles[i], tile = cell & 1023;
      if(tile >= count) return false;
      for(int y = 0; y < 8; y++) {
        int v = ape.y+8*(map->top+row)+y;
        if(v < 1 || v >= 168) continue;
        for(int x = 0; x < 8; x++) {
          int u = 8*(run->left+i)+x;
          u = ape.x+(ape.mirrored ? 255-u : u);
          unsigned ink = tiles[tile][y][cell & 0x4000 ? 7-x : x];
          if(ink && u >= 0 && u < 256)
            color_pixel(screen[v][u],colors[4*((cell>>10)&7)+ink]);
        }
      }
    }
  }
  return true;
}

/* $1E:8F7D. Count movement steps from contact, excluding the left
 * attacker's extra frames for changing the target sprite and camera. */
static bool punch_target(uint8_t screen[][256][3], const MeleeScene *scene, int age) {
  bool reverse = scene->enemyAttacks;
  unsigned target = reverse ? scene->hero : scene->enemy;
  bool guard = scene->grade < 2;
  int step = age+reverse;
  if(!reverse && !guard) step -= (age>=5)+(age>=14)+(scene->grade==2 && age>=31);
  unsigned pose = 0;
  int x = 126;
  if(age < -6) x += 6*(-6-age);
  if(step > 0) {
    if(guard) {
      pose = step <= 11+!reverse ? 4 : 0;
      x += 6*(step < 11 ? step : 11);
    } else if(step < 13) {
      pose = step < 5 ? 4 : 3;
      x += 9*step;
    } else if(step < 29) {
      /* Follow the defender from the opposite edge of the next shot. */
      pose = 3;
      x = -23+9*(step-13);
    } else if(scene->grade == 2) {
      x = 112+(9*(step-28)+reverse)/2;
      if(x > 130) x = 130;
    } else {
      pose = 3;
      x = step == 29 ? 121 : 130;
      if(step >= 31 && step < 51 && (step-31)%4 < 2) x += reverse ? -2 : 2;
    }
  }
  if(!paint_pose(screen,target,pose,x-8,96,true,false,reverse,15)) return false;
  if(step >= 1 && step <= 8+reverse)
    contact_flash(screen,target,reverse,7,126,96,step%4 >= 2);
  return true;
}

/* $8266. After the jump, the left attacker gets two frames per
 * fade step. The right attacker gets one and a different palette. */
static bool dodge_punch(uint8_t screen[][256][3], const MeleeScene *scene, int jump) {
  bool reverse = scene->enemyAttacks;
  unsigned target = reverse ? scene->hero : scene->enemy;
  int age = jump-(reverse ? 34 : 36);
  if(jump >= 24) {
    int steps = age < 0 ? 0 : reverse ? age : age < 28 ? age/2+1 : age-13;
    bool dim = reverse ? (age+16)%8 < 4 :
               age < 0 ? age >= -9 && age < -5 :
               age < 28 ? age%16 < 8 : (age+2)%8 < 4;
    if(!vertical_lines(screen,-16*steps,dim,reverse)) return false;
  } else if(jump >= 18) {
    for(unsigned y = 1; y < 168; y++)
      for(unsigned x = 0; x < 256; x++)
        color_pixel(screen[y][x],rush_gradients[reverse].streak);
  }
  if(age >= reverse) {
    unsigned phase = reverse ? 2*(age-1) : age;
    return paint_pose(screen,target,10,120,115+reverse,true,false,reverse,
                      returning_columns(phase,false,false));
  }
  if(jump < 10-reverse)
    return paint_pose(screen,target,11,118,81-9*jump,true,false,reverse,15);
  /* The last row of sprite tiles wraps back into the bottom of the
   * action window before the new pose replaces the jumping fighter. */
  if(jump < 17+2*reverse) return true;
  return paint_pose(screen,target,11,118,jump < 19 ? 184 : 175,true,false,reverse,15);
}

/* $1E:8F32. The opening pan and the fist use separate tile maps.
 * Stop the speed lines while loading the second map and target poses. */
static bool draw_ape_punch(uint8_t screen[][256][3], const MeleeScene *scene, int tick) {
  bool reverse = scene->enemyAttacks;
  bool dodge = scene->move == APE_PUNCH_DODGE;
  bool knockback = !dodge && scene->grade >= 2;
  int jump = dodge ? tick-130+reverse : -1;
  if(jump >= 18) {
    memset(screen[0],0,sizeof screen[0]);
    return dodge_punch(screen,scene,jump);
  }
  if(jump >= 0 && !reverse) tick--;
  int age = tick-133;
  int cut = 13-2*reverse;
  int clock = tick-(tick>=63)-(tick>=64)-(tick>=66)-(!reverse && tick>=100);
  if(!dodge && !reverse && age >= 0) {
    clock--;
    clock -= knockback ? (age>=5)+(age>=14)+(scene->grade==2 && age>=31) : age>=12;
  }
  int scroll = clock;
  if(!dodge && !knockback && age >= 0) scroll = reverse ? 129 : 128;
  if(knockback && age >= cut) {
    int travel = age-cut-!reverse;
    scroll = (reverse ? 7 : 2)+(travel < 0 ? 0 : travel > 16 ? 16 : travel);
  }
  horizontal_lines(screen,&rush_gradients[reverse],(reverse ? -16 : 16)*scroll,clock%8 >= 4,0);

  unsigned actor = reverse ? scene->enemy : scene->hero;
  GreatApe ape = great_ape_layer(actor,reverse,false,false);
  if(tick < 62) {
    if(tick > 30) ape.x = (reverse ? -6 : 6)*(tick-30);
    return draw_ape(screen,ape,tick ? APE_WITH_FACE : APE_BODY_ONLY,0);
  }
  int reach = tick-119+reverse;
  if(reach >= 0 && (!knockback || age < cut)) {
    ape.x = (reverse ? 1 : -1)*(192-12*(reach < 13 ? reach : 13));
    if(!draw_ape(screen,ape,APE_FIST,0)) return false;
  }
  if(jump > 0) return dodge_punch(screen,scene,jump);
  return tick < 100 || punch_target(screen,scene,age);
}

/* $1E:8FDE and $1E:90AA share the block and knockback. The
 * camera centers on the defender after 32 steps. The rush leaves
 * the body 16 pixels lower and stops its descent at 40. */
static unsigned ape_recoil(GreatApe *defender, const MeleeScene *scene, int age) {
  int direction = scene->enemyAttacks ? -1 : 1;
  if(scene->grade < 2) {
    defender->x = direction*(age < 11 ? 36+6*age : 96);
    return age < 11 ? 4 : 0;
  }
  if(age < 32) {
    defender->x = direction*(36+6*age);
    return 4;
  }
  bool duel = ape_duel(scene->move);
  defender->y = duel ? 0 : 16;
  if(age < 52) return 4;
  if(scene->grade == 2) return 0;
  int stop = duel ? 32 : 40;
  defender->y += age-51;
  if(defender->y > stop) defender->y = stop;
  return 4;
}

/* $1E:8CBE. The camera pauses while the flyby gives way to the
 * second shot. The palette continues cycling after the pan stops. */
static void ape_rush_lines(uint8_t screen[][256][3], int tick, bool reverse, bool blocked) {
  int clock = tick+1;
  if(tick >= 43+reverse) clock = tick < 54+reverse ? 43+reverse : tick-10;
  if(reverse) clock -= (tick>=61)+(tick>=62)+(tick>=64)+(tick>=66);
  else clock -= (tick>=60)+(tick>=61)+(tick>=63);
  clock -= (tick>=87+reverse)+(tick>=90+reverse);
  if(blocked && tick >= 140+reverse) clock--;
  int scroll = clock < 80+reverse ? clock : 80+reverse;
  horizontal_lines(screen,&rush_gradients[reverse],(reverse ? -16 : 16)*scroll,(clock+1)%8 < 4,0);
}

static bool rush_defender(uint8_t screen[][256][3], const MeleeScene *scene, int tick, int age) {
  bool reverse = scene->enemyAttacks;
  unsigned target = reverse ? scene->hero : scene->enemy;
  GreatApe ape = great_ape_layer(target,!reverse,true,false);
  ape.y = 16;
  unsigned pose = 0;
  if(age < 0) {
    int remaining = -16-age+(tick>=87+reverse)+(tick>=90+reverse);
    ape.x = (reverse ? -1 : 1)*(30+6*(remaining > 0 ? remaining : 0));
  } else if(scene->move == APE_RUSH_DODGE) {
    /* Duck, move to the lower edge and rise two pixels per frame. */
    pose = 3;
    ape.y = age < 20 ? 56 : age < 40 ? 148 : age < 114 ? 148-2*(age-39) : 0;
  } else pose = ape_recoil(&ape,scene,age);
  return draw_ape(screen,ape,APE_WITH_FACE,pose);
}

static bool draw_ape_rush(uint8_t screen[][256][3], const MeleeScene *scene, int tick) {
  bool reverse = scene->enemyAttacks;
  bool miss = scene->move == APE_RUSH_DODGE;
  bool blocked = !miss && scene->grade < 2;
  unsigned actor = reverse ? scene->enemy : scene->hero;
  int age = tick-109-2*reverse;
  ape_rush_lines(screen,tick,reverse,blocked);
  if(tick >= 65 && !rush_defender(screen,scene,tick,age)) return false;
  if(blocked && age >= 31-reverse) {
    if(!paint_pose(screen,actor,0,152,96,false,false,reverse,15)) return false;
    surprise_mark(screen,reverse ? 80 : 160,56);
    return true;
  }

  bool flyby = tick < 64;
  int step = flyby ? tick+1 : tick-90-reverse;
  if(step < 0 || age >= (miss ? 19 : 32)) return true;
  if(flyby && step >= 44) {
    /* Only the left attack leaves a stationary trail during the load. */
    if(!reverse && step < 54) rush_aura_at(screen,actor,false,0,370,368,64);
    return true;
  }
  int x = -64+9*(!flyby && !miss && step > 18 ? 18 : step);
  if(age < (blocked ? 29-reverse : 31)) {
    unsigned phase = step+2-(!flyby && step >= 8);
    int front = x+47;
    int width = front < (reverse ? 192 : 185) ? 176 : (front+7+reverse)/16*16;
    rush_aura_at(screen,actor,reverse,phase,front,width,64);
  }
  if(!paint_pose(screen,actor,2,x,96,false,false,reverse,15)) return false;
  if(!miss && age >= 0 && age < 8)
    flash(screen,reverse ? 138 : 116,97,age%4 == 1 || age%4 == 2);
  return true;
}

/* $1E:9069. The bodies start 80 pixels either side of center.
 * The defender backs out before the attacker crosses the screen. */
static bool duel_opening(uint8_t screen[][256][3], GreatApe attacker, GreatApe defender,
                         bool reverse, int tick) {
  int direction = reverse ? -1 : 1;
  int retreat = tick-33-reverse;
  int advance = tick-53;
  attacker.x = direction*(-80 + (advance > 0 ? 6*advance : 0));
  defender.x = direction*(80 + (retreat > 0 ? 6*retreat : 0));
  if(!draw_ape(screen,attacker,APE_WITH_FACE,0)) return false;
  /* On a right-side attack the second layer is visible one frame
   * before its position and face sprites are ready. */
  if(reverse && !tick) {
    defender.x = 0;
    return draw_ape(screen,defender,APE_BODY_ONLY,0);
  }
  return draw_ape(screen,defender,APE_WITH_FACE,0);
}

/* $1E:90AA. The second shot uses the arm from $6D behind the
 * defender. The face and body move together through the recoil. */
static bool duel_contact(uint8_t screen[][256][3], GreatApe attacker, GreatApe defender,
                         const MeleeScene *scene, int tick) {
  bool reverse = scene->enemyAttacks;
  bool miss = scene->move == APE_DUEL_DODGE;
  bool blocked = scene->grade < 2;
  int direction = reverse ? -1 : 1;
  int age = tick-177-reverse;
  int reach = tick-166;
  if(reach > 0 && (miss || blocked || age < 31)) {
    attacker.x = direction*(12*(reach < 13 ? reach : 13)-192);
    if(!draw_ape(screen,attacker,APE_FIST,0)) return false;
  }

  unsigned pose = 0;
  defender.y = 16;
  if(age < 0) {
    int approach = age < -3 ? -3-age : 0;
    defender.x = direction*(30+6*approach);
  } else if(miss) {
    defender.y = 72;
    pose = 3;
  } else pose = ape_recoil(&defender,scene,age);
  if(!draw_ape(screen,defender,APE_WITH_FACE,pose)) return false;
  if(!miss && age >= 0 && age < 8)
    flash(screen,reverse ? 138 : 116,97,age%4 == 1 || age%4 == 2);
  return true;
}

static bool draw_ape_duel(uint8_t screen[][256][3], const MeleeScene *scene, int tick) {
  bool reverse = scene->enemyAttacks;
  if(tick < 32) {
    memset(screen[0],0,sizeof screen[0]);
    int scroll = 10*(tick < 29 ? tick : 29);
    if(!vertical_lines(screen,scroll,(tick+3)%8 < 4,reverse)) return false;
  } else {
    /* The palette pauses during the transfer from body to arm. */
    bool dim = tick < 111 ? (tick+1)%8 < 4 : tick == 114 || (tick+1)%8 >= 4;
    horizontal_lines(screen,&rush_gradients[reverse],0,dim,0);
  }
  GreatApe attacker = great_ape_layer(reverse ? scene->enemy : scene->hero,reverse,false,false);
  GreatApe defender = great_ape_layer(reverse ? scene->hero : scene->enemy,!reverse,true,false);
  if(tick < 107) return duel_opening(screen,attacker,defender,reverse,tick);
  if(tick < 147) return true;
  return duel_contact(screen,attacker,defender,scene,tick);
}

/* $1E:B7EF. The palette clock stops while each set of columns
 * transfers. Larger poses need three frames per set instead of two. */
static unsigned copy_interval(unsigned sheet) {
  switch(sheet) {
    case SHEET_GOHAN: case SHEET_KRILLIN: case SHEET_CHIAOTZU:
    case SHEET_VEGETA: case SHEET_GOHAN16: return 2;
    default: return 3;
  }
}

unsigned copy_man_duration(unsigned model) {
  if(model >= REV1_ENEMIES) return 0;
  unsigned sheet = fighter_sprites[model].sheet;
  if(sheet >= COUNT(fighter_effects) || !fighter_pose_layout(sheet,23)) return 0;
  return 344+14*copy_interval(sheet)+(sheet == SHEET_GINYU ? 2 : 0);
}

/* Copy Man faces left. The new pose can start on a different
 * column of the four-pixel pattern. */
static unsigned copy_columns(unsigned sheet, unsigned phase) {
  unsigned mask = actor_fade_mask(FADE_IN,14-phase)&15;
  if(sheet == SHEET_GOKU) return mask == 1 ? 4 : mask;
  if(sheet == SHEET_PICCOLO || sheet == SHEET_TIEN || sheet == SHEET_YAMCHA || sheet == SHEET_NAIL)
    return ((mask&5)<<1) | ((mask&10)>>1);
  return mask;
}

bool draw_copy_man(uint8_t screen[][256][3], const TextFont *font, unsigned model, unsigned tick) {
  unsigned duration = copy_man_duration(model);
  if(!screen || !font || !duration || tick > duration) return false;
  unsigned rays = duration-100;
  bool changed = tick >= 236;
  unsigned fighter = changed ? model : F_COPYMAN;
  unsigned sheet = fighter_sprites[fighter].sheet;
  unsigned accent = fighter_effects[sheet].accent;
  unsigned transfer = sheet == SHEET_GINYU ? 3 : 2;
  bool portrait = tick < 164 || (tick >= 235+2*transfer && tick < duration);
  if(!draw_copy_panel(screen,font,fighter,tick,portrait,tick == duration)) return false;
  memset(screen[0],0,sizeof screen[0]);
  if(tick >= rays) {
    static const unsigned colors[] = {RADIAL_RED,RADIAL_BLUE,RADIAL_VIOLET,RADIAL_GREEN};
    unsigned phase = tick == duration ? 1 : (tick-rays+1)/2;
    for(unsigned y = 1; y < 168; y++)
      for(unsigned x = 0; x < 256; x++) {
        unsigned ink = beam_ink(radialTiles,radialMap[y/8*32+x/8],x,y);
        color_pixel(screen[y][x],radial_ink(colors[accent],phase,ink));
      }
    return paint_pose(screen,model,23,128,96,false,false,true,15);
  }

  unsigned mask = 15, step;
  if(tick < 162) {
    step = tick ? tick-1 : 0;
    if(tick < 2) mask = 0;
  } else if(tick < 190) {
    unsigned fade = (tick-162)/2;
    step = 161+fade;
    unsigned bits = actor_fade_mask(FADE_OUT,14-fade);
    mask = (bits&1)*8+(bits&2)*2+(bits&4)/2+(bits&8)/8;
  } else if(tick < 236) {
    step = tick < 235 ? tick-15 : 219;
    mask = 0;
  } else {
    unsigned age = tick-236;
    if(age < transfer) {
      step = 220;
      mask = 0;
    } else if(age < 2*transfer-1) {
      step = 221;
    } else if(tick < rays-5) {
      unsigned fade = (age+1-2*transfer)/copy_interval(sheet);
      step = 222+fade;
      if(fade) mask = copy_columns(sheet,fade);
    } else step = 241-(rays-tick);
  }
  /* The 16-step palette cycle trails the scroll by three steps. */
  unsigned clock = step+13;
  diamond_backdrop(screen,accent,step,clock,false);
  if(tick >= 101) {
    unsigned offset = sheet == SHEET_GOKU || sheet == SHEET_PICCOLO ? 6 :
                      sheet == SHEET_TIEN || sheet == SHEET_YAMCHA ? 4 : 2;
    charge_aura(screen,sheet,1,clock+offset,0);
  }
  return !mask || paint_pose(screen,fighter,23,128,96,false,false,true,mask);
}

bool draw_gohan_change(uint8_t screen[][256][3], const TextFont *font, unsigned fighter, unsigned tick) {
  if(!screen || !font || tick >= GOHAN_CHANGE_FRAMES) return false;
  /* $1E:AB41 after the camera centers. The palette and scroll pause
   * together during four tile transfer frames. */
  unsigned step = tick+1-(tick>=115)-(tick>=118)-(tick>=119)-(tick>=121);
  memset(screen[0],0,sizeof screen[0]);
  diamond_backdrop(screen,DIAMOND_GOLD,step,step+11,false);
  if(tick < 115) {
    /* Rise from below the window, hold for 30 frames, then descend. */
    int top = 96+3*(tick < 42 ? 42-tick : tick > 72 ? tick-72 : 0);
    if(!paint_pose(screen,fighter,0,128,top,false,false,false,15)) return false;
  }
  if(tick >= 126) {
    GreatApe ape = great_ape_layer(fighter,false,false,false);
    ape.y = tick < 198 ? 2*(198-tick) : 0;
    if(!draw_ape(screen,ape,APE_WITH_FACE,tick < 228 ? 0 : tick < 233 ? 1 : 2)) return false;
  }
  /* The portrait drawing arrives one frame before its palette. */
  return draw_change_panel(screen,font,tick < 116 ? fighter : F_GOHAN16,
                           tick < 117 ? fighter : F_GOHAN16);
}

/* Large drawings hold both the old sprite and the palette clock
 * while the next set of tiles transfers. Pose 28 costs three frames. */
static unsigned growth_transfer(unsigned pose) {
  if(pose == 28) return 3;
  return pose >= 38 ? 2 : 1;
}

/* Scroll starts one frame after the backdrop appears. The first
 * scanline still has the old scroll on the frame pose 28 arrives. */
static unsigned growth_frame(unsigned tick, unsigned *pose, bool *lateScroll) {
  *lateScroll = false;
  unsigned step = tick ? tick-1 : 0;
  *pose = PALM_READY;
  unsigned start = FRIEZA_SHAKE + FRIEZA_TREMBLE - 1;
  if(tick < start) return step;
  unsigned upload = growth_transfer(28);
  if(tick < start+upload) return start-2;
  *lateScroll = tick == start+upload;
  step -= upload;
  *pose = 28;
  start = FRIEZA_GROWTH_START;
  for(unsigned stage = 0; stage < FRIEZA_STAGES; stage++) {
    for(unsigned cut = 0; cut < FRIEZA_STAGE_CUTS; cut++) {
      if(tick < start) return step;
      AwakeningPose next = frieza_growth(stage,cut);
      unsigned delay = growth_transfer(next.pose);
      if(tick < start+delay) return step-(tick-start+1);
      step -= delay;
      *pose = next.pose;
      *lateScroll = next.pose == 28 && tick == start+delay;
      start += delay+next.frames;
    }
  }
  return step;
}

/* Seven armor pieces travel independently of the body for ten frames.
 * The body is earlier in the sprite list and covers overlapping debris. */
static bool armor_fragments(uint8_t screen[][256][3], int tick) {
  static const struct { int x, y, dx, dy; } piece[] = {
    {108,97,-2,1}, {116,89,-4,0}, {108,81,-3,-2}, {124,89,5,-2},
    {132,81,3,2}, {140,89,4,0}, {136,97,2,1}
  };
  SpriteTile tiles[COUNT(piece)];
  if(read_sprite_block(PART_FRIEZA1_28_7,tiles,COUNT(piece)) != COUNT(piece)) return false;
  const uint16_t *colors = fighter_colors[fighter_sprites[F_FRIEZA1].colors];
  for(unsigned i = COUNT(piece); i-- > 0;) {
    int left = piece[i].x+tick*piece[i].dx;
    int top = piece[i].y+tick*piece[i].dy;
    for(unsigned y = 0; y < 8; y++)
      for(unsigned x = 0; x < 8; x++) {
        unsigned ink = tiles[i][y][x];
        if(ink) color_pixel(screen[top+y][left+x],colors[ink]);
      }
  }
  return true;
}

/* $1E:9DE5. The diamond pattern scrolls only while the sprite
 * transfers are idle. The close-up and the body share an origin. */
bool draw_frieza_charge(uint8_t screen[][256][3], unsigned tick) {
  enum { ENTRY = 2, CUTS = ENTRY+30, CUT_LENGTH = 13,
         HIDE = CUTS+7*CUT_LENGTH-1, AURA = HIDE+15,
         FADE = AURA+86, CLOSEUP = FADE+6 };
  if(!screen || tick >= FRIEZA_CHARGE_FRAMES) return false;
  memset(screen[0],0,sizeof screen[0]);
  bool visible = tick >= ENTRY, face = false;
  unsigned scroll = 0, tier = 0, phase = 0;
  if(tick < HIDE) {
    if(visible) scroll = tick-ENTRY+1;
    /* Each switch holds the previous pose for two extra frames. */
    for(unsigned cut = CUTS; cut <= tick; cut += CUT_LENGTH) {
      scroll -= tick == cut ? 1 : 2;
      if(tick >= cut+2) face = !face;
    }
  } else if(tick < AURA) {
    visible = false;
    /* Body and aura tiles transfer while the actor is hidden. */
    unsigned age = tick-HIDE;
    scroll = 106+(age >= 1)+(age >= 4)+(age >= 10)+(age >= 11)+(age >= 14);
  } else if(tick < FADE) {
    unsigned age = tick-AURA;
    scroll = 112+age;
    tier = 3;
    for(unsigned change = 8; change <= age; change += 11) {
      scroll -= age == change ? 1 : 2;
      if(age >= change+2) tier = 7-tier;
    }
    phase = scroll-112+2;
  } else if(tick < CLOSEUP) {
    unsigned age = tick-FADE;
    scroll = 183+(age >= 2)+(age >= 3);
  } else {
    face = true;
    unsigned age = tick-CLOSEUP;
    scroll = 186+(age < 60 ? age : age == 60 ? 59 : 60);
  }
  diamond_backdrop(screen,DIAMOND_VIOLET,scroll,scroll,false);
  if(!visible) return true;
  if(tier) charge_aura(screen,SHEET_FRIEZA3,tier,phase,0);
  if(face)
    for(unsigned y = 80; y < 112; y++)
      for(unsigned x = 0; x < 256; x++) color_pixel(screen[y][x],0x7d37);
  return paint_pose(screen,F_FRIEZA3,face ? 27 : PALM_READY,128,97,false,false,false,15);
}

/* The two outer puffs follow the positions from the fighter 55 replay. */
static void final_smoke(uint8_t screen[][256][3], unsigned age) {
  static const SmokePuff front[] = {
    {0,143,73,WISP},
    {4,151,84,WISP},
    {7,113,76,LARGE_PUFF},
    {10,114,84,SMALL_PUFF},
    {13,144,120,FADING_WISP},
    {20,111,120,WISP},
    {27,138,83,SMALL_PUFF},
    {33,136,83,FADING_WISP},
    {39,104,77,FADING_WISP},
    {47,116,108,FADING_WISP},
    {50,143,82,WISP},
    {51,145,79,LARGE_PUFF},
    {53,140,108,FADING_WISP},
    {56,136,110,FADING_WISP},
    {61,143,81,WISP},
  };
  static const SmokePuff back[] = {
    {0,109,111,LARGE_PUFF},
    {2,150,86,SMALL_PUFF},
    {7,111,106,WISP},
    {8,110,87,SMALL_PUFF},
    {10,136,114,FADING_WISP},
    {11,108,106,FADING_WISP},
    {12,145,81,LARGE_PUFF},
    {16,139,76,WISP},
    {19,109,80,LARGE_PUFF},
    {26,141,110,LARGE_PUFF},
    {31,144,108,FADING_WISP},
    {34,108,120,FADING_WISP},
    {41,106,107,SMALL_PUFF},
    {47,138,74,SMALL_PUFF},
    {48,142,84,SMALL_PUFF},
    {51,143,117,WISP},
    {59,105,118,LARGE_PUFF},
  };
  smoke_cloud(screen,age);
  smoke_puff(screen,back,COUNT(back),age);
  smoke_puff(screen,front,COUNT(front),age);
}

/* Each change of explosion size can stall the palette clock while
 * the next map loads. These are the first frames of each new phase. */
static unsigned final_burst_phase(unsigned age) {
  static const uint8_t changes[] = {
    2,4,6,10,12,14,18,20,24,26,28,31,33,36,38,40,43,45,49,51,53,57,59,63,65,67,70,72,75,83
  };
  unsigned phase = 2;
  for(unsigned i = 0; i < COUNT(changes) && age >= changes[i]; i++) phase++;
  return phase%4;
}

static void final_burst(uint8_t screen[][256][3], unsigned age, unsigned palette, bool offset) {
  /* The blast expands and contracts twice. Camera movement affects
   * the explosion layer independently of the background rays. */
  enum { SMALL, MEDIUM, LARGE, WIDE };
  static const struct { unsigned start, size; int shift; } frames[] = {
    {0,SMALL,0}, {4,MEDIUM,2}, {10,MEDIUM,0}, {11,LARGE,0},
    {18,WIDE,0}, {20,WIDE,-2}, {25,LARGE,0}, {31,MEDIUM,-2},
    {36,MEDIUM,0}, {37,SMALL,0}, {43,MEDIUM,0}, {45,MEDIUM,2},
    {50,LARGE,0}, {57,WIDE,2}, {63,WIDE,0}, {64,LARGE,0},
    {70,MEDIUM,0}, {72,MEDIUM,-2}, {82,SMALL,0}
  };
  unsigned frame = 0;
  while(frame+1 < COUNT(frames) && age >= frames[frame+1].start) frame++;
  unsigned size = frames[frame].size;
  int shift = frames[frame].shift;
  uint16_t wide[744];
  if(size == WIDE) wide_explosion(wide);
  const uint16_t *maps[] = {smallBurstMap,middleBurstMap,largeBurstMap,wide};
  static const unsigned widths[] = {12,16,32,32};
  unsigned phase = final_burst_phase(age);
  if(palette == RADIAL_RED) {
    /* This attack enters one palette tick later than the transformation.
     * Several map loads also move by one frame. */
    static const uint8_t changes[] = {
      1,3,5,7,11,13,17,19,21,25,27,30,32,34,37,39,42,44,46,50,52,56,58,60,64,66,69,71,73,82,84
    };
    phase = 3;
    for(unsigned i = 0; i < COUNT(changes) && age >= changes[i]; i++) phase++;
    phase %= 4;
    if(age == 81) size = SMALL;
    /* The shake runs on the same palette clock. Each pulse
     * displaces the layer by two pixels until the next map. */
    static const struct { unsigned start, end; int shift; } shake[][6] = {
      {{4,5,-2},{21,25,-2},{32,37,-2},{46,50,2},{58,64,2},{73,81,-2}},
      {{4,7,2},{19,25,-2},{34,37,2},{44,50,2},{60,64,-2},{71,81,-2}}
    };
    shift = 0;
    for(unsigned i = 0; i < COUNT(shake[0]); i++)
      if(age >= shake[offset][i].start && age < shake[offset][i].end)
        shift = shake[offset][i].shift;
  }
  draw_burst_map(screen,maps[size],widths[size],shift,phase+offset,(phase+offset)%4 < 2,palette);
}

/* $1E:840C. Two white flashes separate the small orb, the rays
 * and the expanding cloud. The final form holds for sixty frames. */
static bool draw_final_change(uint8_t screen[][256][3], unsigned tick) {
  enum { ORB = FRIEZA_CHARGE_FRAMES+40, RAYS = ORB+63, BLAST = RAYS+62,
         SMOKE = BLAST+85, REVEAL = SMOKE+68 };
  if(tick < FRIEZA_CHARGE_FRAMES) return draw_frieza_charge(screen,tick);
  memset(screen[0],0,sizeof screen[0]);
  if(tick >= SMOKE) {
    unsigned age = tick-SMOKE;
    unsigned cycle = age-(age >= 64)-(age >= 65)-(age >= 68);
    draw_burst_map(screen,NULL,32,0,(cycle/2+1)%4,false,RADIAL_VIOLET);
    /* Hold the last smoke frame while the final pose loads. */
    if(age && age < 66) final_smoke(screen,age == 65 ? 63 : age-1);
    return tick < REVEAL || paint_pose(screen,F_FRIEZA4,PALM_READY,128,96,false,false,false,15);
  }
  if(tick >= BLAST) {
    final_burst(screen,tick-BLAST,RADIAL_VIOLET,0);
    return true;
  }
  bool rays = tick >= RAYS;
  unsigned age = tick < ORB ? 0 : tick-(rays ? RAYS : ORB);
  if(tick < ORB || age >= 51) {
    memset(screen[1],255,167*sizeof screen[0]);
    return true;
  }
  bool expanded = age >= 8 && ((age-8)%12 < 6 || age == 50);
  unsigned phase = ((age == 50 ? 49 : age)/2+(rays ? 0 : 2))%4;
  const uint16_t *map = expanded ? (rays ? raysMap : orbMap) : (rays ? orbMap : smallOrbMap);
  unsigned width = expanded ? (rays ? 32 : 10) : (rays ? 10 : 6);
  draw_burst_map(screen,map,width,0,phase,false,RADIAL_VIOLET);
  return true;
}

static bool draw_first_change(uint8_t screen[][256][3], unsigned tick) {
  memset(screen[0],0,sizeof screen[0]);
  if(tick >= FRIEZA_RELOAD) {
    if(tick < FRIEZA_REVEAL) {
      horizontal_lines(screen,&rush_gradients[0],0,false,0x6198);
      return true;
    }
    unsigned phase = (tick-FRIEZA_REVEAL+1)/2%4;
    for(unsigned y = 1; y < 168; y++)
      for(unsigned x = 0; x < 256; x++) {
        unsigned ink = beam_ink(radialTiles,radialMap[y/8*32+x/8],x,y);
        color_pixel(screen[y][x],radial_ink(RADIAL_VIOLET,phase,ink));
      }
    return paint_pose(screen,F_FRIEZA2,PALM_READY,128,96,false,false,false,15);
  }
  unsigned pose;
  bool late;
  unsigned step = growth_frame(tick,&pose,&late);
  diamond_backdrop(screen,DIAMOND_VIOLET,step,step,late);
  if(tick > FRIEZA_BREAK && tick <= FRIEZA_BREAK+10 &&
     !armor_fragments(screen,tick-FRIEZA_BREAK-1)) return false;
  if(tick < 2) return true;
  if(tick >= FRIEZA_GLOW) {
    unsigned glowStart = FRIEZA_GLOW-1-growth_transfer(28);
    charge_aura(screen,SHEET_FRIEZA1,2,step-glowStart,0);
  }
  int top = 96;
  if(tick >= FRIEZA_SHAKE && tick < FRIEZA_SHAKE+FRIEZA_TREMBLE) {
    static const int shake[] = {-1,-2,-2,-2,-1,0,0,0};
    top += shake[(tick-FRIEZA_SHAKE)%COUNT(shake)];
  }
  return paint_pose(screen,F_FRIEZA1,pose,128,top,false,false,false,15);
}

/* The FORM command swaps the graphics, leaving the encounter stats
 * alone. Alternate the two sheets four times before settling. */
unsigned zarbon_form(unsigned tick) {
  if(tick < ZARBON_WINDUP) return F_ZARBON;
  unsigned step = (tick-ZARBON_WINDUP)/FORM_INTERVAL;
  return step >= ZARBON_SWITCHES || step%2 ? F_ZARBONCHANGED : F_ZARBON;
}

/* The script clock stops during tile uploads. The first four
 * changes take two extra frames each. The last one also reloads
 * the fighter, holding the old drawing for two more frames. */
static bool draw_zarbon_change(uint8_t screen[][256][3], unsigned tick) {
  memset(screen[0],0,sizeof screen[0]);
  unsigned fighter = F_ZARBON;
  if(tick < ZARBON_RAYS) {
    unsigned scroll = tick > 2 ? tick-2 : 0;
    unsigned clock = tick > 4 ? tick-4 : 0;
    diamond_backdrop(screen,DIAMOND_GREEN,scroll,clock,false);
    if(tick < 3) return true;
  } else {
    unsigned clock = tick-ZARBON_RAYS;
    static const unsigned pauses[] = {68,75,82,89,95,99};
    for(unsigned i = 0; i < COUNT(pauses) && tick >= pauses[i]; i++)
      clock -= tick == pauses[i] ? 1 : 2;
    draw_burst_map(screen,NULL,32,0,(2+(clock+1)/2)%4,false,RADIAL_GREEN);
    static const unsigned visible[ZARBON_SWITCHES] = {70,77,84,91,ZARBON_FRAMES-FORM_HOLD};
    unsigned changes = 0;
    while(changes < COUNT(visible) && tick >= visible[changes]) changes++;
    fighter = zarbon_form(ZARBON_WINDUP+changes*FORM_INTERVAL);
  }
  return paint_pose(screen,fighter,PALM_READY,120,96,true,false,false,15);
}

unsigned form_duration(BossChange kind) {
  switch(kind) {
    case ZARBON_CHANGE: return ZARBON_FRAMES;
    case FRIEZA_FINAL_FORM: return FRIEZA_FINAL_FRAMES;
    case FRIEZA_SECOND_FORM: return FRIEZA_CHANGE_FRAMES;
    default: return 0;
  }
}

SoundCue form_sound(FormScene scene) {
  if(scene.page) return CUE_SILENT;
  if(scene.kind == FRIEZA_FINAL_FORM) {
    if(scene.tick == FINAL_AURA_START) return CUE_AWAKENING;
    if(scene.tick == FINAL_AURA_END) return CUE_END_AWAKENING;
    if(scene.tick == FINAL_BLAST_SOUND) return CUE_FINAL_BLAST;
  }
  if(scene.kind == FRIEZA_SECOND_FORM) {
    if(scene.tick == FRIEZA_BREAK) return CUE_ARMOR_BREAK;
    if(scene.tick == FRIEZA_GLOW-1) return CUE_AWAKENING;
    if(scene.tick == FRIEZA_RELOAD-1) return CUE_END_AWAKENING;
  }
  if(scene.kind == ZARBON_CHANGE &&
     (scene.tick == ZARBON_RAYS-1 || scene.tick == ZARBON_RAYS-1+FORM_INTERVAL))
    return CUE_FORM_CHANGE;
  return CUE_SILENT;
}

/* The first stripe is aligned to the pose. Subsequent stripes alternate
 * screen columns. Shadows return only when the last stripe has cleared. */
static unsigned arrival_columns(unsigned step, bool pursuit, bool enemy) {
  if(step >= STORY_FADE_FRAMES-1) return 15;
  if(step == 1) return pursuit ? (enemy ? 8 : 4) : (enemy ? 2 : 8);
  unsigned mask = actor_fade_mask(FADE_IN,STORY_FADE_FRAMES-1-step);
  if(pursuit && !enemy) return mask & 15;
  return ((mask & 5)<<1) | ((mask & 10)>>1);
}

bool draw_namek_pair(uint8_t screen[][256][3], const ChaseTiles *coast, const LandingTiles *tiles,
                     unsigned hero, unsigned enemy, bool pursuit, unsigned frame) {
  /* Action $1A pans the foreground twice as fast as the distant sky.
   * Both fighters fly left at four and a half pixels per update. */
  unsigned elapsed = pursuit && frame > 3 ? frame-3 : 0;
  draw_rocky_plain(screen,coast,4*(elapsed < 130 ? elapsed : 130));
  if(pursuit && frame < 165) {
    int x = 280-(int)((9*elapsed+1)/2);
    return paint_pose(screen,hero,2,x,81,true,false,false,15) &&
           paint_pose(screen,enemy,2,x+64,73,true,false,false,15);
  }
  if(!pursuit && frame < 3) return true;
  for(unsigned side = 0; side < 2; side++) {
    unsigned fighter = side ? enemy : hero;
    int x = side ? 184 : 64;
    /* Action $1B displays both stances briefly before the fade.
     * In $1A Frieza begins materializing one step before Nail. */
    unsigned start = pursuit ? (side ? 165 : 169) : 6;
    unsigned end = pursuit ? (side ? 221 : 224) : 48;
    unsigned columns = 15;
    if(frame >= start && frame < end)
      columns = arrival_columns((frame-start)/(pursuit ? 4 : 3),pursuit,side);
    else if(pursuit && frame < start) continue;
    else ground_shadow(screen,tiles,fighter,side,false,x,0);
    if(!paint_pose(screen,fighter,5,x,113,side,false,false,columns)) return false;
  }
  return true;
}

bool draw_form_change(uint8_t screen[][256][3], const TextFont *font,
                      const BattleImage *backdrop, FormScene scene) {
  if(!screen || !font || !backdrop || scene.tick >= form_duration(scene.kind)) return false;
  unsigned actor = scene.kind == FRIEZA_FINAL_FORM ? F_FRIEZA3 :
                   scene.kind == FRIEZA_SECOND_FORM ? F_FRIEZA1 : F_ZARBON;
  if(scene.page) {
    memset(screen[0],0,sizeof screen[0]);
    for(unsigned y = 1; y < 168; y++)
      for(unsigned x = 0; x < 256; x++)
        color_pixel(screen[y][x],backdrop->color[y-1][x]);
    bool mirror = actor == F_ZARBON;
    if(!paint_pose(screen,actor,PALM_READY,mirror ? 120 : 128,96,mirror,false,false,15)) return false;
  } else if(scene.kind == ZARBON_CHANGE) {
    if(!draw_zarbon_change(screen,scene.tick)) return false;
  } else if(scene.kind == FRIEZA_FINAL_FORM) {
    if(!draw_final_change(screen,scene.tick)) return false;
  } else if(!draw_first_change(screen,scene.tick)) return false;
  return draw_form_panel(screen,font,actor,scene.page);
}

/* Shōgekiha clears the battlefield while loading the speed lines.
 * The scroll pauses for one frame before Goku extends his palm. */
bool draw_shockwave(uint8_t screen[][256][3], const TextFont *font, LandingStage stage,
                    AttackPanel panel, unsigned tick) {
  if(!screen || !font || tick >= SHOCKWAVE_FRAMES) return false;
  memset(screen[0],0,sizeof screen[0]);
  if(tick < 28) {
    unsigned sky = stage == EARTH_SEA_STAGE || stage == EARTH_PLAIN_STAGE ? coastalSkyColors[0] : skyColors[0];
    for(unsigned y = 1; y < 168; y++)
      for(unsigned x = 0; x < 256; x++) color_pixel(screen[y][x],sky);
  } else if(tick < 120) {
    unsigned step = tick < 30 ? 0 : tick-29-(tick >= 110);
    if(!vertical_lines(screen,10*step,!step || (step-1)%8 >= 4,false)) return false;
  } else {
    unsigned phase = tick >= 199 ? 0 : (tick-119)/2%4;
    for(unsigned y = 1; y < 168; y++)
      for(unsigned x = 0; x < 256; x++) color_pixel(screen[y][x],radial_color(x,y,phase));
  }
  if(tick >= 30 && !paint_pose(screen,panel.actor,tick < 31+SHOCK_WINDUP ? PALM_READY : PALM_RELEASE,128,96,false,false,false,15))
    return false;
  return draw_attack_panel(screen,font,panel,UINT32_MAX,false);
}

static bool shockwave_impact(uint8_t screen[][256][3], const MeleeScene *scene, unsigned tick) {
  /* The dodge and deflection rejoin the beam animation after the
   * projectile leaves the screen. Shōgekiha has no visible projectile. */
  if(scene->beamImpact == ATTACK_MISSED && tick >= 79)
    return beam_dodge(screen,scene,tick+33);
  if(scene->beamImpact == GRADE_ZERO && tick >= 67)
    return beam_cancel(screen,scene,tick+34);
  unsigned step = tick < 31 ? tick : tick < 60 ? tick-1 : 58;
  unsigned phase = tick+6-(tick >= 31)-(tick >= 63)-(tick >= 68);
  bool dim = tick < 105 && phase%8 < 4;
  if(tick >= 59 && scene->beamImpact == GRADE_ZERO) {
    step = 57;
    dim = false;
  } else if(tick >= 61 && scene->beamImpact == ATTACK_MISSED) {
    dim = tick%8 >= 4;
  } else if(tick >= 61 && scene->beamImpact == NO_DAMAGE) {
    dim = tick < 81 && (tick+4-(tick >= 65))%8 < 4;
  }
  horizontal_lines(screen,&rush_gradients[0],step*16,dim,0);
  if(tick < 35) return true;
  if(tick < 61) {
    int x = tick < 58 ? 118+6*(58-tick) : 118;
    return paint_pose(screen,scene->enemy,0,x,96,true,false,false,15);
  }
  unsigned age = tick-61;
  if(scene->beamImpact == ATTACK_MISSED)
    return paint_pose(screen,scene->enemy,11,118,72-9*(int)age,true,false,false,15);
  if(scene->beamImpact == GRADE_ZERO)
    return paint_pose(screen,scene->enemy,0,118,96,true,false,false,15);
  /* A guard returns to idle after the first flash instead of recoiling. */
  static const unsigned shake[] = {96,95,94,94,94,95,96,96};
  unsigned y = age < 5 ? 96 : age < 24 ? shake[(age-5)%8] : 94;
  unsigned fade = scene->defeated && tick > SHOCK_RESULT ? (tick-SHOCK_RESULT-1)/2 : 0;
  bool guard = scene->beamImpact == NO_DAMAGE;
  unsigned pose = age < 5 ? 4 : guard ? 0 : 3;
  if(!paint_pose_lit(screen,scene->enemy,pose,118,guard ? 96 : y,true,false,false,
                     fade_columns(fade,false,1),fade%8 >= 3 && fade%8 < 7 ? KNOCKOUT_FLASH : NORMAL_POSE)) return false;
  if(age < 9) flash(screen,117,89,age%5 == 1 || age%5 == 2);
  return true;
}

/* Each pass takes 64 frames. On a miss the enemy ducks under
 * the high shot, rises over the low shot and flies up past the last.
 * The camera then follows the same return path as a dodged beam. */
static bool barrage_dodge(uint8_t screen[][256][3], const MeleeScene *scene, unsigned tick) {
  if(tick >= 148) return beam_dodge(screen,scene,tick-36);
  unsigned enemy = scene->enemy;
  unsigned pass = tick/64, age = tick%64;
  if(pass == 2 && age >= 2) {
    unsigned travel = age < 19 ? age+20 : 38;
    horizontal_lines(screen,&rush_gradients[0],16,(age-2)%8 >= 4,0);
    flying_beam(screen,NARROW_SHOT,travel,96,(travel+2)%3);
    return paint_pose(screen,enemy,11,118,72-9*(int)(age-2),true,false,false,15);
  }
  /* Pause when the beam crosses the fighter and again at the
   * right edge. Restart the pan at half speed for four frames. */
  unsigned step = age < 2 ? 0 : age < 29 ? age-1 : age < 33 ? 27 :
                  age < 37 ? 28+(age-33)/2 : age-7;
  step += 15+57*pass;
  horizontal_lines(screen,&rush_gradients[0],16*step,(step+2)%8 < 4,0);
  if(age < 33) {
    unsigned travel = age < 2 ? 21 : age < 29 ? age+20 : 48;
    flying_beam(screen,NARROW_SHOT,travel,pass == 0 ? 80 : pass == 1 ? 112 : 96,(travel+2)%3);
  } else if(age >= 43) {
    flying_beam(screen,NARROW_SHOT,age-43,pass ? 96 : 112,(age-41)%3);
  }
  if(age < 2) return paint_pose(screen,enemy,pass == 1 ? 9 : 10,118,
                                pass == 0 ? 92 : pass == 1 ? 105 : 99,true,false,false,15);
  if(age >= 35 && age < 40) return true;
  int x = age < 35 ? 118 : 118+6*(64-(int)age);
  return paint_pose(screen,enemy,pass ? 10 : 9,x,!pass ? 105 : age < 35 ? 108 : 99,true,false,false,15);
}

/* A cancellation cuts directly from the second pass to three
 * deflections. The defender shakes for the first half of each flash. */
static bool barrage_cancel(uint8_t screen[][256][3], unsigned enemy, unsigned tick) {
  unsigned pass = tick < 82 ? 0 : tick < 164 ? 1 : 2;
  unsigned age = tick-82*pass;
  if(pass < 2 && age >= 51) {
    unsigned travel = age-51;
    unsigned step = travel < 4 ? travel/2 : travel-2;
    horizontal_lines(screen,&rush_gradients[0],16*step,(step+4)%8 < 4,0);
    if(travel >= 10) flying_beam(screen,NARROW_SHOT,travel-10,pass ? 96 : 112,(travel-8)%3);
    if(travel < 8) return true;
    return paint_pose(screen,enemy,0,118+6*(31-travel),pass ? 96 : 105,true,false,false,15);
  }
  if(age >= 41 && pass < 2) {
    horizontal_lines(screen,&rush_gradients[0],0,false,0x015f);
    return true;
  }
  beam_burst(screen,214,age < 41 ? (age/2+2)%4 : 1);
  if(!pass && age < 2) return paint_pose(screen,enemy,10,118,92,true,false,false,15);
  unsigned shake = age < 20 && age%4 >= 2 ? 2 : 0;
  return paint_pose(screen,enemy,0,118+shake,pass == 0 ? 89 : pass == 1 ? 105 : 96,true,false,false,15);
}

/* The final impact alternates a small and large orb, then two
 * explosion sizes before returning to the horizontal speed lines. */
static bool barrage_result(uint8_t screen[][256][3], const MeleeScene *scene, unsigned tick) {
  memset(screen[0],0,sizeof screen[0]);
  if(scene->beamImpact == ATTACK_MISSED) return barrage_dodge(screen,scene,tick);
  if(scene->beamImpact == GRADE_ZERO) return barrage_cancel(screen,scene->enemy,tick);
  /* The palette keeps cycling during the approach. Relative to
   * three hits, the other routes enter the explosion 1 or 2 palette
   * ticks earlier in that cycle. */
  unsigned lag = scene->barrageHits == 3 ? 0 : scene->barrageHits == 2 ? 1 : 2;
  if(tick < 51) {
    bool large = tick == 50 || (tick >= 8 && (tick-8)%12 < 6);
    unsigned phase = ((4+(tick < 50 ? tick : 49)-lag)/2)%4;
    draw_burst_map(screen,large ? orbMap : smallOrbMap,large ? 10 : 6,0,phase,false,RADIAL_RED);
  } else if(tick < 62) {
    memset(screen[1],255,167*sizeof screen[0]);
  } else if(tick < 101) {
    bool large = (tick >= 67 && tick < 87 && (tick-67)%8 < 4) || tick >= 96;
    /* Hold the palette at frame 90 until the final expansion. */
    unsigned paletteTick = tick;
    if(tick > 90) paletteTick = 90;
    if(tick > 96) paletteTick += tick < 100 ? tick-96 : 3;
    unsigned phase = ((paletteTick-54-lag)/2)%4;
    int shift = 0;
    if(large && !lag && tick%8 != 6) shift = -2;
    if(large && lag && phase < 2) shift = 2;
    draw_burst_map(screen,large ? middleBurstMap : smallBurstMap,large ? 16 : 12,
                   shift,phase,phase < 2,RADIAL_RED);
  } else if(tick < 105) {
    horizontal_lines(screen,&rush_gradients[0],0,false,lag == 2 ? 0x015f : 0x029f);
  } else {
    /* The knockout freezes the lines. A surviving fighter keeps
     * drifting through a bright background during the damage text. */
    unsigned step = tick <= 106 ? 0 : tick-106;
    if(scene->defeated && step > 30) step = 30;
    horizontal_lines(screen,&rush_gradients[0],16*step,step < 30 && (step+2-lag)%8 >= 4,0);
    if(tick < 107) return true;
    if(scene->beamImpact == NO_DAMAGE)
      return paint_pose(screen,scene->enemy,0,120,96,true,false,false,15);
    unsigned fade = scene->defeated && tick > BARRAGE_RESULT ? (tick-BARRAGE_RESULT-1)/2 : 0;
    return paint_pose_lit(screen,scene->enemy,3,120,96,true,false,false,
                          fade_columns(fade,false,4),fade%8 >= 2 && fade%8 < 6 ? KNOCKOUT_FLASH : NORMAL_POSE);
  }
  return true;
}

/* $1E:922E. The beam stops for a close-up of the defender. The
 * incoming orb grows behind the fighter, then the full blast at
 * $840C takes over. Both clocks pause during the result branch. */
static void extended_smoke(uint8_t screen[][256][3], unsigned age) {
  static const SmokePuff front[] = {
    {0,149,88,LARGE_PUFF},
    {7,105,86,LARGE_PUFF},
    {12,117,81,LARGE_PUFF},
    {16,104,117,FADING_WISP},
    {24,136,105,FADING_WISP},
    {28,113,76,LARGE_PUFF},
    {31,147,116,WISP},
    {34,107,88,WISP},
    {41,142,74,SMALL_PUFF},
    {42,104,114,FADING_WISP},
    {43,140,78,FADING_WISP},
    {48,141,108,LARGE_PUFF},
    {51,143,118,WISP},
    {56,112,119,FADING_WISP},
    {58,139,120,WISP},
  };
  static const SmokePuff back[] = {
    {0,115,86,WISP},
    {5,116,83,FADING_WISP},
    {11,117,112,LARGE_PUFF},
    {18,145,85,LARGE_PUFF},
    {26,141,116,LARGE_PUFF},
    {29,111,76,WISP},
    {32,117,108,LARGE_PUFF},
    {35,141,78,LARGE_PUFF},
    {40,149,114,LARGE_PUFF},
    {41,148,88,FADING_WISP},
    {48,107,106,WISP},
    {49,107,78,WISP},
    {54,139,112,WISP},
    {61,107,88,WISP},
  };
  smoke_cloud(screen,age);
  smoke_puff(screen,back,COUNT(back),age);
  smoke_puff(screen,front,COUNT(front),age);
}

static void beam_flash(uint8_t screen[][256][3], bool white) {
  if(white) memset(screen[1],255,167*sizeof screen[0]);
  else for(unsigned y = 1; y < 168; y++)
    for(unsigned x = 0; x < 256; x++) color_pixel(screen[y][x],0x4ccc);
}

/* The camera moves one step per sprite upload while the defender
 * fades back in. Once all columns are visible it moves every frame. */
static bool extended_dodge(uint8_t screen[][256][3], unsigned fighter, unsigned age) {
  unsigned sheet = fighter_sprites[fighter].sheet;
  bool large = sheet == SHEET_FRIEZA3;
  if(age < 36) {
    beam_flash(screen,age >= 28 || (age+2*large)%8 >= 4);
    return true;
  }
  unsigned interval = sheet == SHEET_GOHAN ? 1 : large ? 3 : 2;
  unsigned elapsed = age-36;
  unsigned step = elapsed < 15*interval ? elapsed/interval : 15+elapsed-15*interval;
  bool dim = step < 28u+2*large && (step+2*large)%8 < 4;
  if(!vertical_lines(screen,-16*(int)step,dim,false)) return false;
  unsigned mask = step ? returning_columns(2*(step-1),!large,false) : 0;
  /* Vegeta's tiles start one column later in the four-column pattern. */
  if(sheet == SHEET_VEGETA) mask = ((mask << 1) | (mask >> 3)) & 15;
  return !mask || paint_pose(screen,fighter,21,120,96,true,false,false,mask);
}

static bool extended_deflection(uint8_t screen[][256][3], unsigned fighter, unsigned age) {
  bool large = fighter_sprites[fighter].sheet == SHEET_FRIEZA3;
  if(age < 60) {
    beam_flash(screen,age >= 28 || (age+2*large)%8 >= 4);
    if(age && age < 31) return true;
  } else {
    unsigned phase = age < 90 ? (age-60)/2+large : 1;
    draw_burst_map(screen,NULL,32,0,phase,false,RADIAL_RED);
  }
  return paint_pose(screen,fighter,19,120,113,true,false,false,15);
}

static bool extended_beam(uint8_t screen[][256][3], const ChaseTiles *tiles,
                         const MeleeScene *scene, unsigned tick) {
  enum { ARRIVAL = 92, RAYS = 63, CLOUD = RAYS+62, SMOKE = CLOUD+85 };
  unsigned fighter = scene->enemy, sheet = fighter_sprites[fighter].sheet;
  bool small = sheet == SHEET_GOHAN, large = sheet == SHEET_FRIEZA3;
  BeamTiming timing = extended_timing(scene);
  memset(screen[0],0,sizeof screen[0]);
  if(tick < ARRIVAL) {
    for(unsigned y = 1; y < 168; y++)
      for(unsigned x = 0; x < 256; x++) color_pixel(screen[y][x],rush_gradients[0].streak);
    return true;
  }
  if(tick < timing.flash) {
    /* Pause the palette when loading the orb and again at the
     * result branch. Frieza's last two sizes take twice as long. */
    unsigned clock = tick-(large && tick > ARRIVAL);
    if(clock > 162) clock = clock < 167 ? 162 : clock-4;
    bool dodge = scene->beamImpact == ATTACK_MISSED;
    if(dodge && clock > 164) {
      unsigned delay = 1+large;
      clock = clock > 164+delay ? clock-delay : 164;
    } else if(large && clock >= 179) clock = 179+(clock-179)/2;
    unsigned phase = (clock >= 114 && clock < 120 ? 0 : clock/2)+large;
    draw_burst_map(screen,NULL,32,0,phase,false,RADIAL_RED);
    if(clock >= 123) {
      unsigned size = clock < 155 ? (clock-123)/8 : clock < 172 ? 4 : clock < 180 ? 5 : 6;
      energy_ball(screen,tiles,128,89,size,(clock-122)%3);
    }
    unsigned jump = 170+2*large;
    if(dodge && tick >= jump) {
      int y = 87-9*(int)(tick-jump);
      return paint_pose(screen,fighter,21,120,y,true,false,false,15);
    }
    return tick < ARRIVAL+2u+large || paint_pose(screen,fighter,19,120,113,true,false,false,15);
  }
  if(scene->beamImpact == ATTACK_MISSED)
    return extended_dodge(screen,fighter,tick-timing.flash);
  if(scene->beamImpact == GRADE_ZERO)
    return extended_deflection(screen,fighter,tick-timing.flash);
  if(tick < timing.blast) {
    unsigned age = tick-timing.flash;
    unsigned clock = small ? age : large ? age-(age >= 16) : age-(age >= 1)-(age >= 12);
    beam_flash(screen,(large ? age >= 52 : clock >= 36) || (clock < 40 && clock%8 >= 4));
    unsigned recoil = timing.blast-79;
    if(tick < recoil+1) {
      unsigned pose = age < 2u-small+large ? 19 : 20;
      return paint_pose(screen,fighter,pose,120,113,true,false,false,15);
    }
    if(tick >= timing.blast-40) return true;
    static const unsigned shake[] = {113,113,112,111,111,111,112,113};
    unsigned y = tick >= recoil+27 ? 111 : shake[(tick-recoil)%8];
    return paint_pose(screen,fighter,1,120,y,true,false,false,15);
  }
  unsigned blast = tick-timing.blast;
  if(blast < CLOUD) {
    bool rays = blast >= RAYS;
    unsigned age = blast-(rays ? RAYS : 0);
    if(age == 50) {
      unsigned color = radial_ink(RADIAL_RED,large+(rays ? 2 : 0),0);
      for(unsigned y = 1; y < 168; y++)
        for(unsigned x = 0; x < 256; x++) color_pixel(screen[y][x],color);
      return true;
    }
    if(age > 50) {
      memset(screen[1],255,167*sizeof screen[0]);
      return true;
    }
    bool expanded = age >= 8 && (age-8)%12 < 6;
    const uint16_t *map = expanded ? (rays ? raysMap : orbMap) : (rays ? orbMap : smallOrbMap);
    draw_burst_map(screen,map,expanded ? (rays ? 32 : 10) : (rays ? 10 : 6),
                   0,(age+1)/2+(rays ? 1 : 3)+large,false,RADIAL_RED);
    return true;
  }
  if(blast < SMOKE) {
    final_burst(screen,blast-CLOUD,RADIAL_RED,large);
    return true;
  }
  unsigned age = blast-SMOKE;
  unsigned phase = tick+1 >= timing.result ? 1 : (age+1-(!small && age>=65))/2+2+large;
  draw_burst_map(screen,NULL,32,0,phase,false,RADIAL_RED);
  if(age && age <= 63) extended_smoke(screen,age-1);
  if(age < 66u-small) return true;
  unsigned fade = scene->defeated && tick > timing.result ? (tick-timing.result-1)/2 : 0;
  return paint_pose_lit(screen,fighter,scene->beamImpact == NO_DAMAGE ? 19 : 1,120,96,true,false,false,
                        fade_columns(fade,false,4),fade%8 >= 2 && fade%8 < 6 ? KNOCKOUT_FLASH : NORMAL_POSE);
}

bool draw_beam_flight(uint8_t screen[][256][3], const ChaseTiles *tiles, const TextFont *font,
                      const MeleeScene *scene, AttackPanel panel, unsigned tick) {
  if(!screen || !font || !scene || tick >= beam_flight_duration(scene)) return false;
  unsigned remaining = beam_flight_duration(scene)-tick;
  bool miss = scene->beamImpact == ATTACK_MISSED;
  bool cancel = scene->beamImpact == GRADE_ZERO;
  unsigned fast = fast_age(beam_text_start(scene),scene->confirmTick);
  if(!scene->defeated && !scene->beamFollowUp && remaining <= BEAM_EXIT) {
    memset(screen[0],0,sizeof screen[0]);
    bool violet = miss || ((scene->barrage || scene->shockwave) && !cancel);
    unsigned color = violet ? rush_gradients[0].streak : 0x001f;
    for(unsigned y = 1; y < 168; y++)
      for(unsigned x = 0; x < 256; x++) color_pixel(screen[y][x],color);
    return damage_panel(screen,font,scene->enemy,scene->damage,remaining == BEAM_EXIT ? 98 : 97,fast,false,false);
  }
  if(scene->barrage) {
    if(!barrage_result(screen,scene,tick)) return false;
  } else if(scene->shockwave) {
    if(!shockwave_impact(screen,scene,tick)) return false;
  } else if(scene->extendedBeam && tick >= 70) {
    if(!tiles || !extended_beam(screen,tiles,scene,tick)) return false;
  } else if(miss && tick >= 94) {
    if(!beam_dodge(screen,scene,tick)) return false;
  } else if(cancel && tick >= 92) {
    if(!beam_cancel(screen,scene,tick)) return false;
  } else if(scene->energyWave && tick < 102) {
    /* Gohan fires the round projectile. Scroll stops twice while
     * the camera changes from its flight to the defending fighter. */
    unsigned step = tick < 2 ? 0 : tick < 68 ? tick-2-(tick >= 64)-(tick >= 67) :
                    tick < 93 ? tick-68 : 25;
    bool dim = tick < 65 ? tick%8 < 4 && tick < 61 : tick < 70 || (tick-70)%8 >= 4 || tick >= 92;
    RushGradient gradient = rush_gradients[0];
    if(!tick) gradient.streak = 0x7fff;
    horizontal_lines(screen,&gradient,step*16,dim,false);
    if(tick >= 9 && tick < 63) flying_beam(screen,ROUND_SHOT,tick-9,96,(tick-9)%3);
    if(tick >= 69) {
      unsigned age = tick < 93 ? tick-69 : 24;
      if(age >= 5) flying_beam(screen,ROUND_SHOT,age-5,96,(age-5)%3);
      if(!paint_pose(screen,scene->enemy,0,age < 24 ? 256-6*age : 118,96,true,false,false,15)) return false;
    }
  } else if(tick >= 142u+scene->energyWave) {
    unsigned age = tick-142-scene->energyWave;
    unsigned phase = burst_phase(age);
    if(scene->energyWave && age < 214) phase = (phase+1)%4;
    draw_beam_burst(screen,age,phase,scene->energyWave);
    if(age >= 120 && age < 183) beam_smoke(screen,age-120,scene->beamImpact == NO_DAMAGE,scene->energyWave);
    if(age >= 185) {
      unsigned step = scene->defeated && tick > impact_result(scene) ? (tick-impact_result(scene)-1)/2 : 0;
      unsigned mask = fade_columns(step,scene->energyWave,scene->energyWave ? 8 : 4);
      unsigned light = (step+scene->energyWave)%8;
      if(mask && !paint_pose_lit(screen,scene->enemy,scene->beamImpact == NO_DAMAGE ? 0 : 3,120,96,true,false,false,mask,
                                 light >= 2 && light < 6 ? KNOCKOUT_FLASH : NORMAL_POSE)) return false;
    }
  } else if(tick >= 101) {
    memset(screen[0],0,sizeof screen[0]);
    memset(screen[1],255,167*sizeof screen[0]);
  } else {
    /* Hold the last straight section while the defender loads. */
    if(scene->extendedBeam && tick > 61) tick = 61;
    unsigned step = tick < 2 ? 0 : tick < 67 ? tick-1-(tick>=63)-(tick>=66) :
                    tick < 92 ? tick-67 : 25;
    bool dim = tick < 5 || (tick < 67 ? (tick-5)%8 >= 4 && tick < 61 :
                            (tick-67)%8 < 4 || tick >= 91);
    if(scene->extendedBeam && fighter_sprites[scene->enemy].sheet == SHEET_FRIEZA3 && tick < 61)
      dim = (tick+1)%8 < 4;
    horizontal_lines(screen,&rush_gradients[0],step*16,dim,false);
    if(tick >= 3 && tick < 62) flying_beam(screen,WIDE_SHOT,tick-3,96,(tick-2)%3);
    if(tick >= 68) {
      unsigned age = tick < 92 ? tick-68 : 24;
      flying_beam(screen,WIDE_SHOT,age,96,age%3);
      int x = tick < 91 ? 118+6*(91-(int)tick) : 118;
      if(!paint_pose(screen,scene->enemy,0,x,96,true,false,false,15)) return false;
    }
  }
  if(tick >= impact_result(scene) && scene->defeated) {
    fast = defeat_fast_age(scene->confirmTick,impact_result(scene)+30);
    bool message = !scene->dismissTick || tick < scene->dismissTick+2;
    DefeatPrompt prompt = scene->energyWave ? ENERGY_WAVE_PROMPT : scene->barrage ? BARRAGE_PROMPT : scene->shockwave ? SHOCKWAVE_PROMPT : BEAM_PROMPT;
    if(!beam_defeat_panel(screen,font,scene->enemy,tick-impact_result(scene),fast,message,prompt)) return false;
    return tick != impact_result(scene) || status_portraits(screen,scene);
  }
  unsigned result = beam_text_start(scene)-9;
  if(tick >= result) {
    bool message = remaining > beam_clear_frames(scene);
    unsigned age = tick-result;
    if(miss) {
      if(!dodge_panel(screen,font,scene->enemy,age+90,false,fast+99,message ? UINT32_MAX : 0)) return false;
    } else if(cancel) {
      if(!cancel_attack_panel(screen,font,scene->enemy,age,false,fast,message)) return false;
    } else if(!damage_panel(screen,font,scene->enemy,scene->damage,age+97,fast,message,false)) return false;
    return age || status_portraits(screen,scene);
  }
  return !scene->barrage && tick < (scene->shockwave ? 1u : scene->energyWave ? 3u : 2u) ? draw_attack_panel(screen,font,panel,UINT32_MAX,false) :
                    status_panel(screen,font,scene);
}

/* $1E:8C7C and $8C9B join the flying attack at $8CCE. The first pass
 * crosses the screen. On the second, the camera follows the defender. */
static bool ginyu_defender(uint8_t screen[][256][3], const MeleeScene *scene, int impact) {
  bool burter = scene->enemy == F_BURTER;
  int x = 184;
  unsigned pose = 0;
  if(scene->grade == 1 && impact >= 0) {
    int slide = impact+1-burter;
    x += slide >= 8 ? 36 : (9*slide+1)/2;
  } else if(impact >= 1) {
    int recoil = impact-14-burter;
    if(recoil < 0) {
      x += 9*(impact-(impact >= 5));
      pose = impact < 6 ? 4 : 3;
    } else if(scene->grade == 2 && recoil >= 16) {
      x = recoil >= 19 ? 122 : 104+(9*(recoil-15)+1)/2;
    } else {
      x = recoil < 17 ? -31+9*recoil : 122;
      if(recoil >= 18 && recoil < 38 && (recoil-18)%4 < 2) x -= 2;
      pose = 3;
    }
  }
  if(!paint_pose(screen,scene->hero,pose,x,96,true,false,true,15)) return false;
  if(scene->grade == 1) {
    int flash = impact-burter;
    if(flash >= 0 && flash < 8)
      contact_flash(screen,scene->hero,true,10,192,96,flash%4 == 1 || flash%4 == 2);
  } else if(impact >= 1 && impact < 10) {
    contact_flash(screen,scene->hero,true,10,192,96,impact%5 == 2 || impact%5 == 3);
  }
  return true;
}

static bool draw_ginyu_rush(uint8_t screen[][256][3], const MeleeScene *scene, int tick) {
  const RushGradient *sky = &rush_gradients[1];
  unsigned actor = scene->enemy;
  bool burter = actor == F_BURTER;
  bool dodge = scene->grade == 0, block = scene->grade == 1;
  memset(screen[0],0,sizeof screen[0]);
  if(tick < GINYU_WINDUP) {
    bool dim = (tick+2)%8 >= 4;
    if(burter) {
      if(!vertical_lines(screen,16*(tick+1),dim,true)) return false;
    } else horizontal_lines(screen,sky,-16*(tick+1),dim,0);
    return paint_pose(screen,actor,23,128,96,false,false,true,15);
  }
  int fly = tick-189-10*burter;
  if(fly < -1) {
    horizontal_lines(screen,sky,0,false,0xfa8);
    return true;
  }
  int approach = fly-67-2*burter;
  int impact = approach-32;
  int jump = approach-20-(burter && approach >= 20);
  int scroll = fly < 0 ? 0 : fly;
  int phase = scroll+(burter ? 0 : 6);
  if(fly >= 45) {
    /* The palette keeps cycling when the camera locks on a block.
     * A hit instead pauses both layers twice before the recoil cut. */
    int lead = (approach < 0)+(burter && approach < -3);
    scroll = approach+12+lead+(approach == -24);
    phase = approach+2*burter+lead;
    if(block) {
      if(impact >= -4) scroll = 7;
      phase -= (burter && impact >= 0)+(impact >= 25+burter);
    } else if(dodge && approach >= 20) {
      phase -= burter;
      scroll -= burter+(jump >= 17);
    } else {
      int holds = (impact >= 0)+(impact >= 5)+(burter && impact >= 14);
      phase -= holds;
      scroll -= holds;
      if(impact >= 13) scroll = impact > 29+burter ? 1 : impact-12-(burter && impact >= 14);
    }
  }
  if(dodge && jump >= 18) {
    if(jump < 23) {
      horizontal_lines(screen,sky,0,false,sky->streak);
      return jump >= 22 || paint_pose(screen,actor,2,170,96,false,false,true,15);
    }
    int descent = jump-34;
    if(!vertical_lines(screen,descent < 0 ? 0 : -16*(descent+1),!(phase&4),true)) return false;
    if(descent < 0) return true;
    unsigned mask = burter ? 15 : returning_columns(2*descent,false,false);
    return paint_pose(screen,scene->hero,10,120,116,true,false,true,mask);
  }
  horizontal_lines(screen,sky,-16*scroll,(phase&4) != 0,0);
  bool passing = fly >= 0 && fly < 44;
  int stop = block ? 26+burter : 14+burter;
  if(passing || (approach >= 0 && impact < stop)) {
    int travel = passing ? fly : approach-(dodge && burter && approach >= 20);
    int x = -64+9*(!passing && travel > 26 ? 26 : travel);
    if(burter && impact < (block ? 25 : 13)) {
      int front = x+47;
      int width = front < 192 ? 176 : (front+8)/16*16;
      int holds = dodge ? (impact == 6) : (impact >= 0)+(!block && impact >= 5);
      rush_aura_at(screen,actor,true,travel+1-holds,front,width,64);
    }
    if(!paint_pose(screen,actor,2,x,96,false,false,true,15)) return false;
  } else if(block && impact >= stop) {
    if(!paint_pose(screen,actor,0,152,96,false,false,true,15)) return false;
    surprise_mark(screen,80,56);
  }
  if(dodge && jump >= 0)
    return jump >= 9 || paint_pose(screen,scene->hero,11,184,72-9*jump,true,false,true,15);
  if(fly >= 46+burter && !ginyu_defender(screen,scene,impact)) return false;
  if(approach >= -1 && approach < 16) surprise_mark(screen,72,56);
  return true;
}

bool can_draw_follow_rush(unsigned actor, unsigned target) {
  if(actor >= REV1_ENEMIES || target >= REV1_ENEMIES ||
     !fighter_sprites[actor].colors || !fighter_sprites[target].colors) return false;
  unsigned attack = fighter_sprites[actor].sheet, guard = fighter_sprites[target].sheet;
  return fighter_pose_layout(attack,2) && fighter_pose_layout(guard,0) &&
         fighter_pose_layout(guard,3) && fighter_pose_layout(guard,4);
}

/* The portrait appears eight frames before the first damage glyph.
 * An enemy rush reaches the same pose one frame later. */
static unsigned rush_text_start(const FollowRush *rush) {
  return 188+rush->enemyAttacks;
}

static unsigned rush_fast_age(const FollowRush *rush) {
  return fast_age(rush_text_start(rush),rush->damageTick);
}

enum { BEAM_RUSH_LOAD = 22, RUSH_DEFEAT = 209, RUSH_EXIT = 13 };

static bool rush_after_beam(const FollowRush *rush) {
  return rush->source == AFTER_KAMEHAMEHA || rush->source == AFTER_SHOCKWAVE;
}

static unsigned rush_load(const FollowRush *rush) {
  return rush_after_beam(rush) ? BEAM_RUSH_LOAD : 0;
}

static unsigned rush_duration(const FollowRush *rush);

static bool accelerate_rush_message(FollowRush *rush, unsigned tick) {
  if(!rush || tick+3 < RUSH_ANNOUNCEMENT) return false;
  if(tick+3 < rush_text_start(rush)) {
    if(rush->announcementTick ||
       tick >= RUSH_ANNOUNCEMENT+rush_announcement_frames(rush->actor,rush->target,32)) return false;
    rush->announcementTick = tick;
    return true;
  }
  if(rush->defeated || rush->damageTick || tick+70+(rush_after_beam(rush) ? RUSH_EXIT : 0) >= rush_duration(rush)) return false;
  rush->damageTick = tick;
  return true;
}

static unsigned rush_duration(const FollowRush *rush) {
  if(!rush) return 0;
  if(rush->defeated) {
    if(rush_after_beam(rush))
      return rush->dismissTick ? rush->dismissTick+RUSH_EXIT : RUSH_DEFEAT+7+24;
    if(!rush->enemyAttacks) return 229;
    return battle_flyer(rush->actor) == FLYER_COUNT ? 287 : 290;
  }
  if(rush->target >= REV1_ENEMIES) return 0;
  unsigned frames = result_message_frames(rush->target,rush->damage,false,rush_fast_age(rush));
  return frames ? rush_text_start(rush)+frames+70+(rush_after_beam(rush) ? RUSH_EXIT : 0) : 0;
}

unsigned follow_rush_duration(const FollowRush *rush) {
  unsigned frames = rush_duration(rush);
  return frames ? frames+rush_load(rush) : 0;
}

bool advance_follow_rush(FollowRush *rush, unsigned *remaining, bool confirm) {
  unsigned duration = follow_rush_duration(rush);
  if(!remaining || !*remaining || *remaining > duration) return false;
  unsigned elapsed = duration-*remaining+1;
  if(elapsed <= rush_load(rush)) {
    if(confirm) return false;
    (*remaining)--;
    return true;
  }
  unsigned tick = elapsed-rush_load(rush);
  if(rush_after_beam(rush) && rush->defeated && tick >= 180) {
    if(confirm) advance_defeat(rush->target,RUSH_DEFEAT,tick,&rush->damageTick,&rush->dismissTick);
    if(!rush->dismissTick && elapsed == duration) tick -= 16;
  } else if(confirm && !accelerate_rush_message(rush,tick)) return false;
  *remaining = rush_duration(rush)-tick;
  return true;
}

/* The first pass crosses the whole screen. On the second the attacker
 * stops just short of the defender while the tail keeps flashing. */
bool draw_follow_rush(uint8_t screen[][256][3], const TextFont *font, const FollowRush *rush, unsigned tick) {
  if(!screen || !font || !rush || tick >= follow_rush_duration(rush)) return false;
  if(tick < rush_load(rush)) {
    memset(screen,0,240*sizeof screen[0]);
    return true;
  }
  tick -= rush_load(rush);
  unsigned actor = rush->actor, target = rush->target;
  if(rush_after_beam(rush) && !rush->defeated && tick+RUSH_EXIT >= rush_duration(rush)) {
    memset(screen[0],0,sizeof screen[0]);
    for(unsigned y = 1; y < 168; y++)
      for(unsigned x = 0; x < 256; x++) color_pixel(screen[y][x],rush_gradients[0].streak);
    return damage_panel(screen,font,target,rush->damage,tick+RUSH_EXIT == rush_duration(rush) ? 98 : 97,
                        rush_fast_age(rush),false,false);
  }
  bool reverse = rush->enemyAttacks;
  if(actor >= REV1_ENEMIES || target >= REV1_ENEMIES) return false;
  bool direct = battle_flyer(actor) == FLYER_COUNT;
  rush_backdrop(screen,tick,reverse,direct,actor,rush->source);
  unsigned time = tick >= 60 ? tick-reverse : tick;
  bool flyby = tick >= 17 && tick < 60;
  bool strike = tick >= 86 && time < 131;
  int x = 170;
  if(flyby || strike) {
    unsigned age = flyby ? tick-17 : tick-86;
    x = -55+9*(int)age;
    if(strike && x > 170) x = 170;
    if(time < 129) {
      unsigned phase = age+2-direct-(time >= 116)-(time >= 121);
      if(direct && (strike || age >= 12)) phase += 2;
      if(rush->source == AFTER_CAVE_KICK) phase += strike || age >= 30 ? 1 : 2;
      int front = x+47;
      /* The mirrored trail extends one pixel sooner on tile boundaries. */
      int width = front < (reverse ? 192 : 185) ? 176 : (front+7+reverse)/16*16;
      rush_aura_at(screen,actor,reverse,phase,front,width,64);
    }
  }
  /* Party sprites win overlaps, including when defending. */
  if(reverse && (flyby || strike) && !paint_pose(screen,actor,2,x,96,false,false,true,15)) return false;
  if(time >= 62 && time < 129) {
    int left = time < 117 ? 184 : 193+9*(int)(time-117-(time >= 121));
    unsigned slot = time < 117 ? 0 : time < 122 ? 4 : 3;
    if(!paint_pose(screen,target,slot,left,96,true,false,reverse,15)) return false;
  } else if(time >= 131) {
    int left = time < 148 ? -31+9*(int)(time-131) : 122;
    if(time >= 149 && time < 167 && (time-149)%4 < 2) left += reverse ? -2 : 2;
    /* A defeated opponent disappears two columns at a time. */
    unsigned step = !rush->defeated || time < 180 ? 0 : (time-180)/2;
    unsigned mask = fade_columns(step,reverse,reverse ? (direct ? 2 : 8) : 1);
    unsigned light = (step+reverse+direct)%8;
    if(mask && !paint_pose_lit(screen,target,3,left,96,true,false,reverse,mask,
                               time >= 180 && rush->defeated && light >= 2 && light < 6 ? KNOCKOUT_FLASH : NORMAL_POSE)) return false;
  }
  if(!reverse && (flyby || strike) && !paint_pose(screen,actor,2,x,96,false,false,false,15)) return false;
  if(time >= 83 && time < 100) surprise_mark(screen,reverse ? 72 : 168,56);
  if(time >= 117 && time < 126) {
    unsigned age = time-117;
    contact_flash(screen,target,reverse,10,192,96,age%5 == 1 || age%5 == 2);
  }
  if(rush_after_beam(rush) && rush->defeated && tick >= 180)
    return beam_defeat_panel(screen,font,target,tick-179,defeat_fast_age(rush->damageTick,RUSH_DEFEAT),
                             !rush->dismissTick || tick < rush->dismissTick+2,BEAM_PROMPT);
  if(!rush->defeated && tick >= 180u+reverse)
    return rush_damage_panel(screen,font,target,rush->damage,reverse,tick-180-reverse,
                             rush_fast_age(rush),tick+10+(rush_after_beam(rush) ? RUSH_EXIT : 0) < rush_duration(rush));
  unsigned fast = fast_age(RUSH_ANNOUNCEMENT,rush->announcementTick);
  if(!follow_rush_panel(screen,font,actor,target,reverse,direct,tick,fast)) return false;
  /* Without a close-up the previous portrait remains until the other
   * fighter joins it. Both remain visible during the rush. */
  if(direct && time < 180) {
    MeleeScene panel = {.hero=reverse ? target : actor,.enemy=reverse ? actor : target};
    if(tick >= 3) return status_portraits(screen,&panel);
    Portrait portrait;
    if(!load_portrait(&portrait,actor)) return false;
    for(unsigned y = 0; y < 32; y++)
      for(unsigned x = 0; x < 32; x++)
        color_pixel(screen[176+y][(reverse ? 208 : 16)+x],portrait.palette.colors[portrait.pixels[y][x]]);
  }
  return true;
}

void victory_backdrop(uint8_t screen[][256][3], VictoryBackdrop backdrop) {
  if(backdrop == BARRAGE_VICTORY) horizontal_lines(screen,&rush_gradients[0],30*16,false,0);
  else if(backdrop == SHOCKWAVE_VICTORY) horizontal_lines(screen,&rush_gradients[0],58*16,false,0);
  else if(backdrop == RUSH_VICTORY) rush_backdrop(screen,210,false,false,F_GOKU,AFTER_MELEE);
  else beam_burst(screen,214,1);
}


/* Eight pixels per stride, two frames per pixel and one to change feet.
 * Sprite uploads briefly hold the runner while Goku changes pose. */
static unsigned running_time(unsigned age, bool high) {
  typedef struct { unsigned start, length; } Pause;
  static const Pause highHolds[] = {
    {109,4},{115,2},{129,1},{141,1},{157,1},{168,1},{286,3},
    {405,4},{411,2},{425,1},{436,1},{452,1},{464,1},{475,1}
  };
  static const Pause jumpHolds[] = {
    {71,4},{77,2},{90,1},{101,1},{113,1},{137,1},{157,1},{257,3},
    {376,3},{381,3},{395,1},{406,1},{424,1},{436,1},{448,1}
  };
  const Pause *holds = high ? highHolds : jumpHolds;
  unsigned count = high ? COUNT(highHolds) : COUNT(jumpHolds);
  unsigned ticks = age;
  for(unsigned i = 0; i < count; i++) {
    if(age <= holds[i].start) break;
    unsigned elapsed = age-holds[i].start;
    ticks -= elapsed < holds[i].length ? elapsed : holds[i].length;
  }
  return ticks;
}

static void bubbles_tile(uint8_t screen[][256][3], SpriteTile tile, int x, int y, bool flip) {
  for(int v = 0; v < 8; v++)
    for(int u = 0; u < 8; u++) {
      unsigned ink = tile[v][flip ? 7-u : u];
      if(ink && x+u >= 0 && x+u < 256) color_pixel(screen[y+v][x+u],fighter_colors[COLORS_BUBBLES][ink]);
    }
}

static int stride_distance(unsigned ticks) {
  unsigned foot = ticks%17;
  return (int)(ticks/17*8+(foot == 16 ? 7 : foot/2));
}

static unsigned bubbles_pause(bool high) {
  return high ? 497 : 540;
}

static void draw_bubbles(uint8_t screen[][256][3], unsigned age, bool high, unsigned running, bool tailHeld) {
  /* Tail behind the body. At the far side Bubbles turns around
   * with two short hops before heading back to the left. */
  unsigned pause = bubbles_pause(high);
  bool back = age >= (high ? 573 : 537);
  bool hopping = age >= pause && age < pause+68;
  bool hop = hopping && (age-pause)/17%2 == 0;
  bool still = (!high && age >= 22 && age < 39) || (hopping && !hop);
  unsigned time = high ? running_time(age,true)+3 : running_time(age < 39 ? 0 : age-39,false);
  if(running) time = running;
  int x = (high ? -32 : -27)+stride_distance(time);
  bool mirror = time/17%2;
  if(!high && age < 39) x = -28;
  if(high && hopping) x = 191;
  if(high && age >= 565 && !back) { x = 192+(int)(age-565)/2; mirror = false; }
  if(back) {
    unsigned step = age >= pause+68 ? age-pause-68 : 0;
    x = (high ? 184 : 179)-stride_distance(step);
    if(age < pause+68) x = 180;
    mirror = age >= pause+68 && !(step/17%2);
  }
  if(back && x == 51) {
    /* The next stride turns right, keeping the body centered. */
    back = mirror = false;
    x += 16;
  }
  /* Both poses share the body. Tiles 14 and 15 hold the current tail. */
  bool alternate = !tailHeld && (still || (!hop && mirror != back));
  SpriteTile tiles[MAX_BLOCK_TILES];
  if(read_sprite_block(alternate ? PART_BUBBLES_1 : PART_BUBBLES_0,tiles,MAX_BLOCK_TILES) < 16)
    return;
  int top = hop ? 45 : 49;
  bubbles_tile(screen,tiles[14],x,top+12,back);
  bubbles_tile(screen,tiles[15],x+(back ? -8 : 8),top+12,back);
  if(still || hop) {
    int center = x+(back ? 8 : -8);
    for(int row = 0; row < 3; row++) {
      int edge = row == 2 ? 1 : 2;
      for(int col = -edge; col <= edge; col++) {
        int distance = col < 0 ? -col : col;
        int tile = row*5+edge+(hop ? -distance : distance);
        bool flip = hop ? (high ? col > 0 : col >= 0) : back && row < 2 ? col <= 0 : col < 0;
        bubbles_tile(screen,tiles[tile],center+8*col,top+row*8,flip);
      }
    }
    if(!hop) {
      bubbles_tile(screen,tiles[13],center-8,top+24,back);
      bubbles_tile(screen,tiles[13],center+8,top+24,!back);
    }
  } else {
    int center = x+(back ? 8 : -8);
    for(int tile = 0; tile < 14; tile++) {
      int col = tile < 10 ? tile%5-2 : tile < 13 ? tile-11 : 1;
      int row = tile < 10 ? tile/5 : tile < 13 ? 2 : 3;
      bubbles_tile(screen,tiles[tile],center+(mirror ? -8 : 8)*col,top+8*row,mirror);
    }
  }
}

/* Display frames include pauses for card and sprite transfers. Translate
 * those frames into the actor's own update clock on King Kai's planet. */
static unsigned jump_update(unsigned tick, bool pressed, bool high) {
  if(pressed) {
    if(tick < 140) return 0;
    if(tick < 151) return 10;
    if(tick < 168) {
      unsigned rise = tick-151-(tick >= (high ? 156u : 155u));
      return 20+(rise > 14 ? 14 : rise);
    }
    if(tick < 180) return 35;
    if(tick < 191) return 45;
    if(tick >= 219) return 58;
    unsigned shake = tick-191+(high && tick == 192)-(tick >= (high ? 210u : 209u));
    return shake ? 54+shake : 55;
  }
  if(high) {
    if(tick < 130) return 0;
    if(tick < 142) return 10;
    if(tick < 159) return tick < 157 ? 20+tick-142 : 34;
    if(tick < 170) return 35;
    return 45+tick-170-(tick >= 176);
  }
  if(tick < 129) return 0;
  if(tick < 141) return 10;
  if(tick < 153) return 20;
  if(tick < 177) return 30+tick-153-(tick >= 166)-(tick >= 176);
  if(tick < 188) return 52;
  if(tick < 197) return tick < 196 ? 62+tick-188 : 69;
  return 70;
}

static unsigned jump_shadow(unsigned tick, bool pressed, bool high) {
  if(pressed) return (tick >= 154)+(tick >= 158)+(tick >= 162)+(tick >= 165);
  if(high) return (tick >= 145)+(tick >= 148)+(tick >= 152)+(tick >= 155);
  if(tick < 177) return (tick >= 157)+(tick >= 163)+(tick >= 169)+(tick >= 174);
  return (tick < 189)+(tick < 190)+(tick < 192)+(tick < 194);
}

static bool start_gravity_actor(TrainingActor *actor, const MeleeScene *scene) {
  FighterStart start;
  if(!place_battle_fighter(&start,scene,false,scene->trainingAction,0,true) ||
     !start_training_motion(actor,scene->trainingAction,scene->grade,false)) return false;
  actor->x256 = start.x*256;
  actor->y256 = start.y*256;
  actor->pose = start.pose;
  return true;
}

static bool gravity_jump(uint8_t screen[][256][3], const LandingTiles *tiles,
                         const MeleeScene *scene, unsigned tick) {
  TrainingActor actor;
  if(!start_gravity_actor(&actor,scene)) return false;
  unsigned fighter = scene->hero;
  bool pressed = scene->enemyAttacks, high = scene->highJump;
  if(tick >= (pressed ? 128u : 118u)) {
    unsigned update = jump_update(tick,pressed,high);
    for(unsigned i = 0; i <= update; i++)
      if(!step_training_motion(&actor)) break;
  }
  int x = actor.x256/256, y = actor.y256/256;
  /* Pose origins differ from the shadow anchor. */
  y += actor.pose == 8 ? -1 : actor.pose == 10 || actor.pose == 17 ? 3 : 1;
  ground_shadow(screen,tiles,fighter,false,false,x,jump_shadow(tick,pressed,high));
  return paint_pose(screen,fighter,actor.pose,x,y,false,false,false,15);
}

static const JumpTiming travellingJumps[] = {
  {275,300,307,2,387,398,0,0,0}, {197,199,206,9,286,296,0,0,0},
  {272,273,280,3,360,371,0,0,0}, {306,326,333,5,413,423,0,0,0}
};

static const JumpTiming *jump_timing(const MeleeScene *scene) {
  unsigned action = scene->trainingAction;
  if(scene->enemyAttacks) {
    const TrainingReply *reply = training_reply(scene->openingAction,action);
    return reply ? &reply->timing : NULL;
  }
  if(action < 0x74 || action > 0x7a || (action & 1)) return NULL;
  return &travellingJumps[(action-0x74)/2];
}

/* The four travelling jumps start at the left edge of the lawn. Sprite
 * uploads stall one actor while the other changes pose. The renderer
 * sees the new coordinates two frames later, after the transfer. */
static bool travelling_jump(uint8_t screen[][256][3], const LandingTiles *tiles,
                            const MeleeScene *scene, unsigned tick) {
  TrainingActor actor;
  if(!start_gravity_actor(&actor,scene)) return false;
  TrainingActor visible = actor;
  unsigned uploads = 0;
  bool loading = false;
  unsigned start = scene->highJump ? 1 : 43;
  const JumpTiming *timing = jump_timing(scene);
  bool reply = scene->enemyAttacks;
  unsigned first = !reply ? 114 : scene->trainingAction == 0x7b ? 123 : 124;
  if(reply) start = timing->pauseAt%17 + 4;
  for(unsigned frame = first; frame+1 <= tick; frame++) {
    if(loading) {
      loading = false;
      continue;
    }
    if((frame+2-start-uploads)%17 == 0) continue;
    visible = actor;
    if(!step_training_motion(&actor) && actor.pose == visible.pose) break;
    advance_actor_spin(&actor);
    loading = actor.pose != visible.pose || actor.spin || visible.spin;
    if(loading && frame+2 <= tick) uploads++;
  }
  unsigned time = tick < 115 ? 0 : tick-start-uploads;
  unsigned age = tick;
  if(reply) {
    /* Four transfers prepare the starting pose. On two routes the
     * first one coincides with Bubbles changing feet. */
    unsigned clock = tick-uploads;
    if(tick >= first-3) clock -= tick < first ? tick-(first-4) : 4;
    if((scene->openingAction == 0x76 || scene->openingAction == 0x78) &&
       tick >= 120 && tick < 123) clock--;

    /* Bubbles reaches the turn after 28 strides of 17 ticks each. */
    age = clock+bubbles_pause(scene->highJump)-timing->pauseAt;
    time = clock+28*17-timing->pauseAt;
  }
  bool tailHeld = reply && scene->openingAction == 0x78 && tick >= 123 && age < bubbles_pause(scene->highJump);
  draw_bubbles(screen,age,scene->highJump,time,tailHeld);
  int x = visible.x256/256, y = visible.y256/256;
  unsigned height = y < 112 ? (112-y)/8 : 0;
  ground_shadow(screen,tiles,scene->hero,false,false,x,height);
  unsigned pose = visible.pose;
  y += 1+pose_lift(scene->hero,pose);
  return paint_pose(screen,scene->hero,pose,x-(visible.mirror ? 8 : 0),
                    y-(visible.upsideDown ? 8 : 0),visible.mirror,visible.upsideDown,false,15);
}

unsigned gravity_strike_frames(const MeleeScene *scene) {
  const JumpTiming *jump = jump_timing(scene);
  if(jump) return jump->frames;
  if(scene->enemyAttacks) return GRAVITY_PRESS_FRAMES;
  return scene->highJump ? GRAVITY_HIGH_FRAMES : GRAVITY_JUMP_FRAMES;
}

bool draw_gravity_strike(uint8_t screen[][256][3], const ChaseTiles *coast, const LandingTiles *tiles,
                         const TextFont *font, const MeleeScene *s, unsigned tick) {
  bool pressed = s->enemyAttacks;
  bool high = s->highJump && !pressed;
  const JumpTiming *timing = jump_timing(s);
  unsigned enter = pressed ? 22 : 10;
  if(pressed && tick >= (timing ? timing->frames-37 : 326)) {
    memset(screen,0,240*256*3);
    return true;
  }
  if(tick < enter) {
    for(unsigned y = 0; y < 168; y++)
      for(unsigned x = 0; x < 256; x++) color_pixel(screen[y][x],y ? 0x739f : 0);
  } else {
    draw_training_lawn(screen,coast,tiles);
    if(timing) {
      if(!travelling_jump(screen,tiles,s,tick)) return false;
    } else {
      unsigned jump = s->highJump ? GRAVITY_HIGH_FRAMES : GRAVITY_JUMP_FRAMES;
      draw_bubbles(screen,tick+(pressed ? jump : 0),s->highJump,0,false);
      if(!gravity_jump(screen,tiles,s,tick)) return false;
    }
  }
  unsigned cards = pressed ? 125 : 115, result = pressed ? 180 : high ? 170 : 197;
  if(timing) {
    result = timing->result;
    if(pressed && s->trainingAction == 0x7b) cards--;
  }
  if(tick >= cards && tick < result) return status_panel(screen,font,s);
  if(timing && tick >= result) {
    unsigned age = tick < timing->text ? 0 : tick-timing->text;
    if(age >= timing->pause) age -= age == timing->pause+1 ? 2 : 1;
    unsigned line = pressed ? (s->grade ? 170 : 172) : 171;
    unsigned firstGlyph = timing->text + (pressed && s->openingAction == 0x76 && s->trainingAction == 0x79);
    if(tick < firstGlyph || tick >= timing->clear) line = 0;
    bool show = tick < timing->hideActor;
    return gravity_panel(screen,font,s->hero,line,age,pressed || show,!pressed || show);
  }
  unsigned start = enter+9, line = pressed ? 165 : 164;
  bool hero = tick > enter, planet = hero || (pressed && !tick);
  if(pressed && timing) start = timing->intro;
  if(high) start++;
  if(tick >= result) {
    start = pressed ? 232 : high ? 196 : 206;
    line = pressed ? 170 : 171;
    if(pressed) planet = tick < 224;
    else hero = high ? tick < 188 : tick == result;
    if(tick >= (pressed ? 316u : high ? 275u : 285u)) line = 0;
  }
  /* Sprite transfers interrupt the text printer for two frames.
   * The first glyph after the transfer catches up one step. */
  unsigned age = tick >= start ? tick-start : 0;
  unsigned pause = tick < result ? (pressed ? 14 : 2) : (pressed ? 11 : 13);
  if(pressed && s->highJump) pause++;
  if(pressed && timing) pause = timing->introPause;
  if(high) pause = 10;
  if((!high || line == 164) && age >= pause) age -= age == pause+1 ? 2 : 1;
  if(pressed && timing && start == 30 && tick >= start+17+pause && tick < 55)
    age -= tick == start+18+pause ? 2 : 1;
  if(!high && line == 164 && age >= 18) age -= age == 19 ? 2 : 1;
  return gravity_panel(screen,font,s->hero,tick >= start ? line : 0,age,hero,planet);
}
