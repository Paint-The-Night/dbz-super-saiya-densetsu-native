#include "art.h"
#include "engine/melee.h"
#include <string.h>

#include "action_commands.h"

enum { BASE=0x8570, LIMIT=0x8c7c };

/* A few sequences are identical across independent action scripts. */
#define APPROACH POSE,9, PAN_IN,64,48
#define ENGAGE START_EFFECT,5, WAIT_EFFECT
#define HOP HOP_UP,64,16, POSE,8, PAN_OUT,64,16, HOP_DOWN,64,16, END_SCENE
#define STEP_BACK PAN_OUT,64,48, POSE,5, END_SCENE
#define ROOM_EXIT BY_TERRAIN,5,7,7,7, IMPACT,1
#define OFFSCREEN SHIFT_LAYERS,1, HIDE,1, SIDE_X,32,1,224,255
#define KNOCKBACK HOLD_POSE,4,0, POSE,4, PAN_OUT,96,32, POSE,3, PAN_OUT,96,128
#define RECOIL OFFSCREEN, CAMERA_MODE,3,4, POSE,3, PAN_OUT,96,144, CAMERA_MODE,0, \
  BY_GRADE,5,5,5,13, POSE,0, PAN_OUT,48,16, WAIT,10, END_SCENE, \
  PAN_OUT,96,16, IMPACT,0, SWAY_ACTOR,20, WAIT,10, END_SCENE

/* Action $6D. The punch switches from the full body to a separately
 * positioned arm. The target signals when to extend the fist. */
enum { APE_START = 0x8f32 };
#define WORD(n) ((n)&255), (((unsigned)(n)>>8)&255)
static const uint8_t apePunch[] = {
  LAYERS,0, BACKDROP,0xf1,4, SHOW, BACKDROP,0x98,16, SCROLL,4, SHOW,
  LOAD_APE,16,3,0, PLACE_APE,16,0,WORD(0), WAIT_APE,16,
  DISPLAY_REGISTER,3,0x69, LAYERS,28, CAMERA_MODE,3,32, WAIT,30,
  APE_FORWARD,16,64,192, LAYERS,24, LOAD_APE,16,3,1,
  PLACE_APE,16,0,WORD(0x8100), WAIT_APE,16, LAYERS,28, FOCUS,0,
  WAIT,30, SIGNAL_ACTOR,1, WAIT_SIGNAL,0, WAIT,18, APE_FORWARD,16,128,112,
  SIGNAL_ACTOR,3, APE_FORWARD,16,128,32, SIGNAL_ACTOR,2, END_SCENE
};
enum { APE_TARGET = APE_START + sizeof apePunch };
static const uint8_t apeTarget[] = {
  WAIT_SIGNAL,1, SIGNAL_ACTOR,0, POSE,0, CENTER_Y, SIDE_X,WORD(-32),WORD(288),
  POSE,0, PAN_IN,64,160, BY_GRADE,5,10,26,26,
  WAIT_SIGNAL,3, JUMP,WORD(0x8266),
  WAIT_SIGNAL,2, CAMERA_MODE,0, SPARK,7, POSE,4, PAN_OUT,64,64,
  POSE,0, WAIT,10, END_SCENE,
  WAIT_SIGNAL,2, SPARK,7, POSE,4, PAN_OUT,96,32, POSE,3, PAN_OUT,96,64,
  CLEAR_EFFECT, SHIFT_LAYERS,1, HIDE,1, LAYERS,24, SIDE_X,WORD(288),WORD(-32),
  POSE,3, PAN_OUT,96,144, CAMERA_MODE,0, BY_GRADE,5,5,5,13,
  POSE,0, PAN_OUT,48,16, WAIT,10, END_SCENE,
  PAN_OUT,96,16, SWAY_ACTOR,20, WAIT,10, END_SCENE
};
/* $12 and $6E share the rush. The latter hands off to the large
 * defender as soon as the attacker reaches its first signal. */
enum { RUSH_START = 0x8cbe };
static const uint8_t rushApe[] = {
  LAYERS,0, HIDE,0, WAIT,2, BACKDROP,0xf1,4, SHOW, BACKDROP,4,2, SHOW,
  LAYERS,26, CENTER_Y, SIDE_X,WORD(-64),WORD(320), CAMERA_MODE,3,32,
  POSE,2, SOUND,14, PAN_IN,96,192, PAN_IN,96,192, CLEAR_EFFECT,
  SIGNAL_ACTOR,1, WAIT_SIGNAL,0, WAIT,20, SIDE_X,WORD(-64),WORD(320),
  START_EFFECT,4, POSE,2, PAN_IN,96,160, SIGNAL_ACTOR,3, IF_ACTION,0x6e,11,
  PAN_IN,96,64, SIGNAL_ACTOR,2, IF_APE,1,33,
  BY_GRADE,21,5,24,24, WAIT,30, SIDE_X,WORD(152),WORD(104), POSE,0,
  SOUND,255, CLEAR_EFFECT, BIG_SPARK, WAIT,10, END_SCENE, IF_ACTION,0x6e,6, SOUND,255,
  END_SCENE, PAN_IN,96,64, PAN_IN,96,128, CLEAR_EFFECT, SOUND,255, END_SCENE
};

/* $40 and $47 join action $12 just after its background setup. */
enum { RUSH_40 = 0x8c7c, RUSH_47 = 0x8c9b, RUSH_PAN = RUSH_START+16,
       RUSH_DEFENDER = 0x8d26 };
static const uint8_t rushCasts[] = {
  LAYERS,0, BACKDROP,0xf1,3, SHOW, LAYERS,20, CAMERA_MODE,3,16, CENTER,
  HOLD_POSE,60,23, SCENE_CUE, LAYERS,0, HIDE,0, BACKDROP,0xf1,4, SHOW,
  LAYERS,24, FOCUS,0, JUMP,WORD(RUSH_PAN),

  LAYERS,0, BACKDROP,0xf0,3, SHOW, LAYERS,20, CAMERA_MODE,36,16, CENTER,
  HOLD_POSE,60,23, SCENE_CUE, LAYERS,0, HIDE,0, BACKDROP,0xf1,4, SHOW,
  BACKDROP,4,2, SHOW, LAYERS,26, FOCUS,0, JUMP,WORD(RUSH_PAN)
};

/* The same three actions share the defender. IF_APE branches to
 * the large layer instead of the normal pose and recoil commands. */
static const uint8_t rushDefender[] = {
  WAIT_SIGNAL,1, IF_APE,1,103, SIGNAL_ACTOR,0, SHIFT_LAYERS,1, POSE,0,
  CENTER_Y, SIDE_X,WORD(64),WORD(192), WAIT,20, IF_ACTION,0x43,4, BIG_SPARK,
  BY_GRADE,5,10,26,26, WAIT_SIGNAL,3, JUMP,WORD(0x8266),
  WAIT_SIGNAL,2, CAMERA_MODE,0, WAIT,4, SPARK,10, POSE,0, PAN_OUT,48,32, WAIT,10, END_SCENE,
  WAIT_SIGNAL,2, WAIT,4, SPARK,10, POSE,4, PAN_OUT,96,32, POSE,3, PAN_OUT,96,64,
  SOUND,255, CLEAR_EFFECT, OFFSCREEN, POSE,3, PAN_OUT,96,144, CAMERA_MODE,0,
  BY_GRADE,5,5,5,13, POSE,0, PAN_OUT,48,16, WAIT,10, END_SCENE,
  PAN_OUT,96,16, SWAY_ACTOR,20, WAIT,10, END_SCENE,

  SAVE_EFFECT, BACKDROP,0x98,17, SCROLL,4, SCROLL,8, SCROLL,12, SHOW,
  RESTORE_EFFECT, LOAD_APE,0,3,0, PLACE_APE,0,16,WORD(0x8100), WAIT_APE,0,
  SIGNAL_ACTOR,0, LAYERS,28, APE_FORWARD,0,64,160, CAMERA_MODE,0, SOUND,255,
  BY_RESULT,6,33,33,33,6,
  WAIT_SIGNAL,3, APE_POSE,0,3, DISPLAY_REGISTER,3,0x6a, PLACE_APE,0,56,WORD(0),
  WAIT,20, PLACE_APE,0,148,WORD(0), WAIT,20, RISE_APE,0, WAIT,20, END_SCENE,
  WAIT_SIGNAL,2, POSITION,WORD(128),WORD(352), SPARK,10, APE_POSE,0,4,
  WAIT,20, BY_RESULT,0,6,12,12,0, APE_POSE,0,0, WAIT,30, END_SCENE,
  APE_POSE,0,3, PLACE_APE,0,32,WORD(0), WAIT,30, END_SCENE
};
static const uint8_t rushPointers[] = {WORD(RUSH_40),WORD(RUSH_47),WORD(RUSH_DEFENDER)};
_Static_assert(RUSH_40+sizeof rushCasts == RUSH_START &&
               RUSH_DEFENDER+sizeof rushDefender == 0x8df8, "Shared rush script sizes");

/* Both large defenders block with pose 4. A heavier blow sends
 * the whole layer back and can drop it below the frame. */
#define APE_BLOCK WAIT_SIGNAL,3, POSITION,WORD(128),WORD(352), SPARK,10, \
  APE_POSE,0,4, APE_BACK,0,64,64, APE_POSE,0,0, WAIT,20, END_SCENE
#define APE_RECOIL WAIT_SIGNAL,3, POSITION,WORD(128),WORD(352), SPARK,10, \
  APE_POSE,0,4, APE_BACK,0,64,192
#define APE_RECOVER WAIT,20, BY_RESULT,0,0,6,12,0, APE_POSE,0,0, WAIT,30, END_SCENE

enum { RUSH_TARGET = 0x8fde };
static const uint8_t apeAgainstRush[] = {
  WAIT_SIGNAL,1, SAVE_EFFECT, BACKDROP,0x98,17, SCROLL,4, SCROLL,8, SCROLL,12,
  SHOW, RESTORE_EFFECT, LOAD_APE,0,3,0, PLACE_APE,0,16,WORD(0x8100),
  WAIT_APE,0, SIGNAL_ACTOR,0, LAYERS,28, APE_FORWARD,0,64,160, CAMERA_MODE,0,
  SOUND,255, BY_RESULT,6,36,58,58,6,
  WAIT_SIGNAL,3, APE_POSE,0,3, DISPLAY_REGISTER,3,0x6a, PLACE_APE,0,56,WORD(0),
  WAIT,20, HIDE,1, CLEAR_EFFECT, PLACE_APE,0,148,WORD(0), WAIT,20, RISE_APE,0,
  WAIT,20, END_SCENE, APE_BLOCK, APE_RECOIL,
  CLEAR_EFFECT, HIDE,1, PLACE_APE,0,16,WORD(0), APE_RECOVER, EXIT_APE,0,40,
  WAIT,30, END_SCENE
};

/* $6F. Move both bodies apart before rejoining the arm change
 * in $6D. Each side has its own large-sprite slot and palette. */
enum { DUEL_START = 0x9069, DUEL_TARGET = 0x90aa };
static const uint8_t apeDuel[] = {
  LAYERS,0, BACKDROP,0xf0,4, SHOW, BACKDROP,0x98,17, SCROLL,4, SCROLL,8,
  SCROLL,12, SHOW, LOAD_APE,16,3,0, PLACE_APE,16,0,WORD(0), WAIT_APE,16,
  RESET_APE,16, SIGNAL_ACTOR,1, WAIT_SIGNAL,0, LAYERS,30, CAMERA_MODE,4,10,
  WAIT,30, LOAD_EFFECT,0xf1,4, SHOW, SIGNAL_ACTOR,2, WAIT,10, WAIT,10,
  APE_FORWARD,16,64,240, APE_FORWARD,16,64,32, WAIT,10, SIGNAL_ACTOR,0,
  JUMP,WORD(0x8f57)
};
static const uint8_t apeAgainstApe[] = {
  WAIT_SIGNAL,1, LOAD_APE,0,2,0, PLACE_APE,0,0,WORD(0), WAIT_APE,0, RESET_APE,0,
  SIGNAL_ACTOR,0, WAIT_SIGNAL,2, DISPLAY_REGISTER,2,0x61, DISPLAY_REGISTER,3,0x69,
  APE_BACK,0,64,128, WAIT_SIGNAL,1, PLACE_APE,0,16,WORD(0x8100), WAIT_APE,0,
  SIGNAL_ACTOR,0, LAYERS,30, APE_FORWARD,0,64,160, CAMERA_MODE,0, SOUND,255,
  BY_RESULT,6,22,44,44,6, WAIT_SIGNAL,3, APE_POSE,0,3, DISPLAY_REGISTER,2,0x62,
  PLACE_APE,0,72,WORD(0), WAIT,30, END_SCENE, APE_BLOCK, APE_RECOIL,
  LAYERS,26, PLACE_APE,0,0,WORD(0), APE_RECOVER, EXIT_APE,0,32, WAIT,30, END_SCENE
};
_Static_assert(RUSH_START+sizeof rushApe == 0x8d26 &&
               RUSH_TARGET+sizeof apeAgainstRush == DUEL_START &&
               DUEL_START+sizeof apeDuel == DUEL_TARGET &&
               DUEL_TARGET+sizeof apeAgainstApe == 0x9133, "Great Ape combat script sizes");

static const uint8_t apePointers[] = {
  WORD(APE_START), WORD(RUSH_START), WORD(DUEL_START),
  WORD(APE_TARGET), WORD(RUSH_TARGET), WORD(DUEL_TARGET)
};
#undef WORD
_Static_assert(APE_TARGET == 0x8f7d && APE_TARGET+sizeof apeTarget == 0x8fde,
               "Great Ape punch scripts changed size");

bool pack_melee(Section out[MELEE_SECTIONS]) {
  /* Use the same five exchange choices as the portable player. */
  const uint8_t sideways = melee_opening(SIDE_KICK)-combinations;
  const uint8_t falling = melee_opening(DESCENDING_STRIKE)-combinations;
  const uint8_t pursuit = melee_opening(CHASE_STRIKE)-combinations;
  const uint8_t uppercut = melee_opening(DOWNWARD_STRIKE)-combinations;
  const uint8_t mixed = melee_opening(DOUBLE_STRIKE)-combinations;
  const uint8_t sideKick[] = {
    APPROACH, BY_GRADE,5,10,42,42, WAIT,4, POSE,6, END_SCENE,
    ENGAGE, PAIR,sideways, WAIT_PAIR, CLEAR_EFFECT, POSE,10, BY_TERRAIN,5,17,5,17,
    HOP, STEP_BACK, ENGAGE, PAIR,sideways, WAIT_PAIR, CLEAR_EFFECT, POSE,12, SPARK,7, END_SCENE
  };
  const uint8_t sideTarget[] = {
    APPROACH, BY_GRADE,0,5,33,33, PAIR,sideways, WAIT_PAIR, POSE,10,
    BY_TERRAIN,5,17,5,17, HOP, STEP_BACK,
    PAIR,sideways, WAIT_PAIR, KNOCKBACK, ROOM_EXIT, RECOIL
  };
  const uint8_t descent[] = {
    APPROACH, BY_GRADE,5,10,34,34, WAIT,4, POSE,6, END_SCENE,
    ENGAGE, PAIR,falling, CAMERA_MODE,4,3, WAIT_PAIR, CLEAR_EFFECT, POSE,10, HOP,
    ENGAGE, PAIR,falling, CAMERA_MODE,4,3, WAIT_PAIR, CLEAR_EFFECT,
    POSE,6, SPARK,7, END_SCENE
  };
  const uint8_t climb[] = {
    APPROACH, BY_GRADE,5,10,10,10, WAIT,4, POSE,6, END_SCENE,
    ENGAGE, PAIR,falling, WAIT,6, CAMERA_MODE,8,3, CAMERA_RANGE,172,175,
    CAMERA_MODE,0, WAIT_PAIR, CLEAR_EFFECT, BY_GRADE,5,5,13,13,
    POSE,10, STEP_BACK, POSE,6, SPARK,7, END_SCENE
  };
  const uint8_t descentTarget[] = {
    APPROACH, BY_GRADE,0,5,33,33, PAIR,falling, WAIT_PAIR, POSE,10,
    BY_TERRAIN,17,5,17,5, HOP, STEP_BACK,
    PAIR,falling, WAIT_PAIR, KNOCKBACK, RECOIL
  };
  const uint8_t chase[] = {
    APPROACH, ENGAGE, PAIR,pursuit, WAIT_PAIR, CLEAR_EFFECT, HOLD_POSE,20,9,
    POSE,8, SOUND,CUE_DODGE, RISE_IN,64,176, SIGNAL_ACTOR,1, WAIT_SIGNAL,0,
    WAIT_SIGNAL,2, HEIGHT,68,0,156,0, SIDE_X,192,255,64,1, RETURN_IN,64,176,
    SIGNAL_ACTOR,3, HOLD_POSE,4,9, POSE,6, END_SCENE
  };
  const uint8_t chaseTarget[] = {
    APPROACH, PAIR,pursuit, WAIT_PAIR, POSE,10, PAN_OUT,48,16, POSE,17,
    SOUND,CUE_DODGE, RISE_OUT,64,128, WAIT_SIGNAL,1, SIGNAL_ACTOR,0,
    SHIFT_LAYERS,1, HEIGHT,60,0,164,0, SIDE_X,64,1,192,255,
    RETURN_OUT,64,80, SIGNAL_ACTOR,2, RETURN_OUT,64,128, POSE,10, WAIT_SIGNAL,3,
    BY_GRADE,0,5,18,18, WAIT,6, SPARK,5, POSE,10, PAN_OUT,64,48, HOLD_POSE,10,0, END_SCENE,
    WAIT,6, SPARK,5, KNOCKBACK, ROOM_EXIT, RECOIL
  };
#define RECOVER CAMERA_MODE,4,2, HOLD_POSE,4,3, TURN_ACTOR,0, HOLD_POSE,4,4, POSE,0, \
  WAIT_CAMERA, WAIT,10, END_SCENE
#define CRASH SOUND,CUE_CRASH, CAMERA_MODE,128,32, WAIT_CAMERA, WAIT,10, END_SCENE
#define SPLASH POSITION,128,0,226,255, FALL,96,142, WAIT_CAMERA, HIDE,0, \
  BACKDROP,2,2, SCROLL,4, BURST, CAMERA_MODE,128,32, WAIT_CAMERA, WAIT_EFFECT, WAIT,10, END_SCENE
#define FLINCH HOLD_POSE,4,4, TURN_ACTOR,192, HOLD_POSE,10,3, TURN_ACTOR,0, \
  HOLD_POSE,4,4, HOLD_POSE,10,0, END_SCENE
  const uint8_t downward[] = {
    APPROACH, BY_GRADE,5,10,26,26, WAIT,4, POSE,6, END_SCENE,
    ENGAGE, PAIR,uppercut, WAIT_PAIR, CLEAR_EFFECT, POSE,10, PAN_OUT,64,48, HOLD_POSE,10,5, END_SCENE,
    ENGAGE, PAIR,uppercut, WAIT_PAIR, WAIT,4, HOLD_POSE,8,14, POSE,15, SPARK,9,
    SIGNAL_ACTOR,1, WAIT_SIGNAL,0, CLEAR_EFFECT, END_SCENE
  };
  const uint8_t downwardTarget[] = {
    APPROACH, BY_GRADE,0,5,17,17, PAIR,uppercut, WAIT_PAIR, POSE,10, PAN_OUT,64,48, HOLD_POSE,10,5, END_SCENE,
    PAIR,uppercut, WAIT_PAIR, POSE,0, WAIT_SIGNAL,1, SIGNAL_ACTOR,0,
    HOLD_POSE,4,4, TURN_ACTOR,192, HOLD_POSE,4,3, POSE,4, FALL,96,128, HIDE,1,
    POSITION,128,0,188,255, CAMERA_MODE,4,6, FALL,96,174, POSE,4, CAMERA_RANGE,76,82,
    BY_GRADE,5,5,5,22, RECOVER, IMPACT,17, WAIT_CAMERA, BY_TERRAIN,5,23,5,5,
    CRASH, SPLASH
  };
  const uint8_t rise[] = {
    APPROACH, BY_GRADE,5,10,31,31, WAIT,8, POSE,6, END_SCENE,
    ENGAGE, PAIR,uppercut, WAIT_PAIR, CLEAR_EFFECT, POSE,10, HOP,
    ENGAGE, PAIR,uppercut, WAIT_PAIR, CLEAR_EFFECT, HOLD_POSE,6,17, POSE,16, SPARK,7, END_SCENE
  };
  const uint8_t riseTarget[] = {
    APPROACH, BY_GRADE,0,5,22,22, PAIR,uppercut, WAIT_PAIR, POSE,10, HOP,
    PAIR,uppercut, WAIT_PAIR, WAIT,6, HOLD_POSE,4,4, BY_TERRAIN,39,5,5,5,
    JUMP_UP,96,160, HIDE,1, CAMERA_MODE,8,8, WAIT_CAMERA, SET_Y,240,0, JUMP_UP,96,112,
    BY_GRADE,5,5,5,13, POSE,0, JUMP_UP,48,16, WAIT,10, END_SCENE,
    JUMP_UP,96,16, WAIT,10, END_SCENE,
    JUMP_UP,96,48, BY_GRADE,5,5,5,13, POSE,0, JUMP_UP,48,16, WAIT,10, END_SCENE,
    JUMP_UP,96,40, CAMERA_MODE,128,32, TREMBLE,20, WAIT_CAMERA, WAIT,10, END_SCENE
  };
  const uint8_t launch[] = {
    APPROACH, BY_GRADE,5,10,10,10, WAIT,4, POSE,6, END_SCENE,
    ENGAGE, PAIR,uppercut, WAIT_PAIR, CLEAR_EFFECT, HOLD_POSE,4,17, POSE,16,
    SPARK,7, WAIT_SIGNAL,3, HIDE,0, WAIT_SIGNAL,1, SIGNAL_ACTOR,0, SET_Y,112,0,
    SIDE_X,112,0,144,0, POSE,14, FADE_ACTOR,15, WAIT,10,
    POSE,15, SPARK,9, SIGNAL_ACTOR,2, END_SCENE
  };
  const uint8_t launchTarget[] = {
    APPROACH, BY_GRADE,0,5,5,5, PAIR,uppercut, WAIT_PAIR, HOLD_POSE,4,0, HOLD_POSE,4,4,
    JUMP_UP,96,160, SIGNAL_ACTOR,3, CAMERA_MODE,8,6, WAIT_CAMERA, SET_Y,240,0, JUMP_UP,96,128,
    POSE,0, BIG_SPARK, WAIT,20, SIGNAL_ACTOR,1, WAIT_SIGNAL,0, WAIT_SIGNAL,2,
    BY_GRADE,5,5,22,22, FLINCH, SPIN_ACTOR,1, FALL,96,112, HIDE,1, SET_Y,233,255,
    CAMERA_MODE,4,6, FALL,96,128, CAMERA_RANGE,76,82, SPIN_ACTOR,0, TURN_ACTOR,192, POSE,4,
    BY_GRADE,5,5,5,22, RECOVER, IMPACT,12, WAIT_CAMERA, CRASH,
    IF_SCENE,19,5, SKIP,7, FOCUS,4, MESSAGE,74,1, SPLASH
  };
#define RUSH_RECOIL(speed) SPARK,10, SPIN_ACTOR,1, PAN_OUT,96,96, BY_TERRAIN,5,8,8,8, \
  CLEAR_EFFECT, IMPACT,1, CLEAR_EFFECT, OFFSCREEN, CAMERA_MODE,3,6, PAN_OUT,speed,144, \
  CAMERA_MODE,0, SPIN_ACTOR,0, BY_GRADE,5,5,5,13, POSE,0, PAN_OUT,32,16, WAIT,10, END_SCENE, \
  PAN_OUT,64,16, IMPACT,0, HOLD_POSE,10,3, END_SCENE
  const uint8_t charge[] = {
    HOLD_POSE,4,9, POSE,10, SOUND,CUE_DODGE, RISE_OUT,64,128, SIGNAL_ACTOR,1, WAIT_SIGNAL,0,
    SHIFT_LAYERS,1, HEIGHT,80,0,144,0, SIDE_X,16,1,240,255, RETURN_OUT,64,128,
    HOLD_POSE,6,9, POSE,2, PAN_IN,96,160, SHIFT_LAYERS,1, WAIT,10, BACKDROP,4,2, SHOW,
    SIDE_X,224,255,32,1, CAMERA_MODE,3,6, POSE,2, SOUND,CUE_RUSH, PAN_IN,64,160,
    PAN_IN,64,160, CAMERA_MODE,0, CLEAR_EFFECT, SET_X,128,1, SHIFT_LAYERS,1,
    SIGNAL_ACTOR,2, WAIT,20, SIDE_X,224,255,32,1, SHOW, POSE,2, PAN_IN,96,172,
    SIGNAL_ACTOR,3, BY_GRADE,5,12,26,26, PAN_IN,96,160, SOUND,CUE_END_RUSH, CLEAR_EFFECT, END_SCENE,
    PAN_IN,96,24, WAIT,20, POSE,0, SOUND,CUE_END_RUSH, CLEAR_EFFECT, BIG_SPARK, WAIT,10, END_SCENE,
    PAN_IN,96,24, SOUND,CUE_END_RUSH, END_SCENE
  };
  const uint8_t chargeTarget[] = {
    WAIT_SIGNAL,1, SIGNAL_ACTOR,0, HIDE,0, WAIT_SIGNAL,2, POSE,0, SET_Y,112,0,
    SIDE_X,64,0,192,0, WAIT_SIGNAL,3, BY_GRADE,0,5,17,17,
    WAIT,6, POSE,0, SPARK,10, PAN_OUT,48,16, WAIT,10, END_SCENE, WAIT,6, RUSH_RECOIL(64)
  };
  const uint8_t doubleStrike[] = {
    APPROACH, ENGAGE, PAIR,mixed, WAIT_PAIR, CLEAR_EFFECT, POSE,16, SPARK,7,
    WAIT_SIGNAL,1, SIGNAL_ACTOR,0, HIDE,0, WAIT_SIGNAL,2, WAIT,10, BACKDROP,4,2, SHOW,
    SET_Y,112,0, SIDE_X,224,255,32,1, POSE,2, SOUND,CUE_RUSH, PAN_IN,96,168,
    BY_GRADE,5,14,30,30, SIGNAL_ACTOR,3, SOUND,CUE_END_RUSH, CLEAR_EFFECT, PAN_IN,96,152, END_SCENE,
    PAN_IN,96,32, SIGNAL_ACTOR,3, WAIT,20, POSE,0, SOUND,CUE_END_RUSH, CLEAR_EFFECT, BIG_SPARK,
    WAIT,10, END_SCENE, PAN_IN,96,32, SOUND,CUE_END_RUSH, SIGNAL_ACTOR,3, END_SCENE
  };
  const uint8_t doubleTarget[] = {
    APPROACH, PAIR,mixed, WAIT_PAIR, SPIN_ACTOR,1, PAN_OUT,96,160, SIGNAL_ACTOR,1, WAIT_SIGNAL,0,
    SHIFT_LAYERS,1, SIDE_X,32,1,224,255, CAMERA_MODE,3,6, PAN_OUT,96,224,
    SPIN_ACTOR,0, POSE,0, CAMERA_MODE,0, WAIT,8, SIGNAL_ACTOR,2, WAIT_SIGNAL,3,
    BY_GRADE,0,5,15,15, POSE,0, SPARK,10, PAN_OUT,48,16, WAIT,10, END_SCENE, RUSH_RECOIL(96)
  };
  const uint8_t drop[] = {
    APPROACH, BY_GRADE,5,8,8,8, POSE,6, END_SCENE, ENGAGE, PAIR,uppercut, WAIT_PAIR,
    HOLD_POSE,4,14, POSE,15, SPARK,9, SIGNAL_ACTOR,1, WAIT_SIGNAL,0, BY_GRADE,5,27,5,5,
    CLEAR_EFFECT, WAIT_SIGNAL,2, HIDE,0, WAIT_SIGNAL,3, SET_Y,112,0, POSE,10, WAIT_CAMERA,
    HOLD_POSE,4,17, POSE,16, SPARK,7, SIGNAL_ACTOR,4, END_SCENE, END_SCENE
  };
  const uint8_t dropTarget[] = {
    APPROACH, BY_GRADE,0,5,5,5, PAIR,uppercut, WAIT_PAIR, POSE,0, WAIT_SIGNAL,1, SIGNAL_ACTOR,0,
    BY_GRADE,5,5,22,22, FLINCH, SPIN_ACTOR,1, FALL,96,128, SIGNAL_ACTOR,2,
    CAMERA_MODE,4,6, SET_Y,224,255, FALL,96,144, CAMERA_RANGE,64,70,
    SIGNAL_ACTOR,3, WAIT_SIGNAL,4, PAN_OUT,96,160, OFFSCREEN, PAN_OUT,96,144,
    BY_GRADE,5,5,5,17, POSE,0, SPIN_ACTOR,0, TURN_ACTOR,0, PAN_OUT,48,16, WAIT,10, END_SCENE,
    PAN_OUT,96,16, IMPACT,0, POSE,3, SPIN_ACTOR,0, TURN_ACTOR,0, WAIT,10, END_SCENE
  };
  /* $1E:8BFB. The punch and kick differ by the second pose only.
   * Both attackers signal contact, wait for the defender, then depart. */
  uint8_t dashScripts[2][20];
  for(unsigned punch = 0; punch < 2; punch++) {
    const uint8_t attack[] = {
      POSE,DASH_START, PAN_IN,64,8, POSE,dash_strike_pose(punch), PAN_IN,96,72,
      SIGNAL_ACTOR,1, WAIT_SIGNAL,0, PAN_IN,96,16, SIGNAL_ACTOR,2, END_SCENE
    };
    _Static_assert(sizeof attack == sizeof dashScripts[0], "Dash script size changed");
    memcpy(dashScripts[punch],attack,sizeof attack);
  }
  /* Offsets count from each branch opcode. On a miss, a zero offset
   * transfers to the common dodge script. */
  const uint8_t dashRecoil[] = {
    WAIT_SIGNAL,1, SIGNAL_ACTOR,0, BY_GRADE,0,5,19,19,
    WAIT_SIGNAL,2, SPARK,7, WAIT,4, POSE,0, PAN_OUT,48,16, WAIT,10, END_SCENE,
    WAIT_SIGNAL,2, SPARK,7, WAIT,4, POSE,4, PAN_OUT,96,32, POSE,3, PAN_OUT,96,64,
    BY_TERRAIN,5,7,7,7, IMPACT,1,
    SHIFT_LAYERS,1, HIDE,1, SIDE_X,32,1,224,255, POSE,3, PAN_OUT,96,144,
    BY_GRADE,5,5,5,13, POSE,0, PAN_OUT,48,16, WAIT,10, END_SCENE,
    PAN_OUT,96,16, IF_ACTION,15,8, IF_ACTION,20,5, IMPACT,0,
    SWAY_ACTOR,20, WAIT,10, END_SCENE
  };
  /* A miss selects the shared dodge. The impact operand selects
   * one of two recoil scripts. */
  static const uint8_t dodge[] = {
    HOLD_POSE,4,10, CENTER_Y, POSE,11, SOUND,CUE_DODGE,
    BY_TERRAIN,24,5,5,5, JUMP_UP,96,160, HIDE,1, CAMERA_MODE,8,6,
    WAIT_CAMERA, SET_Y,112,0, POSE,10, FADE_ACTOR,15,
    WAIT,10, END_SCENE,
    JUMP_UP,96,64, WAIT,10, END_SCENE
  };
  static const uint8_t recoil[] = {
    CAMERA_MODE,3,4, SIDE_X,32,1,224,255, BACKDROP,0,2, START_EFFECT,1,
    POSE,3, PAN_OUT,96,96, SPIN_ACTOR,0, TURN_ACTOR,0, PLAY_EFFECT,
    CAMERA_MODE,64,60, SOUND,CUE_CRASH, PAN_OUT,96,56,
    WAIT_CAMERA, WAIT,10, END_SCENE
  };
  static const uint8_t indoorRecoil[] = {
    SHIFT_LAYERS,1, HIDE,1, CAMERA_MODE,3,4, SIDE_X,32,1,224,255,
    BACKDROP,0,2, START_EFFECT,0, WAIT_EFFECT, LAYERS,30,
    POSE,3, PAN_OUT,96,152, SPIN_ACTOR,0, POSE,3, CAMERA_MODE,64,40,
    SOUND,CUE_CRASH, WAIT_CAMERA, WAIT,10, END_SCENE
  };

  /* Emit each physical script once. Actions 0 and 4, for example,
   * select different cutaways from exactly the same pair of scripts. */
  typedef struct { const uint8_t *data; size_t size; } Script;
#define SCRIPT(a) {a,sizeof a}
  const Script scripts[] = {
    SCRIPT(sideKick), SCRIPT(sideTarget), SCRIPT(descent), SCRIPT(climb), SCRIPT(descentTarget),
    SCRIPT(chase), SCRIPT(chaseTarget), SCRIPT(downward), SCRIPT(downwardTarget),
    SCRIPT(rise), SCRIPT(riseTarget), SCRIPT(launch), SCRIPT(launchTarget),
    SCRIPT(charge), SCRIPT(chargeTarget), SCRIPT(doubleStrike), SCRIPT(doubleTarget),
    SCRIPT(drop), SCRIPT(dropTarget), SCRIPT(dashScripts[0]), SCRIPT(dashScripts[1]), SCRIPT(dashRecoil)
  };
#undef SCRIPT
  static uint8_t bytes[LIMIT-BASE], actors[2][40];
  size_t pos = 0;
  const uint8_t *pairs[][2] = {
    {sideKick,sideTarget}, {descent,descentTarget}, {chase,chaseTarget}, {downward,downwardTarget},
    {sideKick,sideTarget}, {climb,descentTarget}, {chase,chaseTarget}, {rise,riseTarget},
    {launch,launchTarget}, {charge,chargeTarget}, {charge,chargeTarget},
    {doubleStrike,doubleTarget}, {doubleStrike,doubleTarget}, {drop,dropTarget},
    {dashScripts[0],dashRecoil}, {dashScripts[0],dashRecoil},
    {dashScripts[0],dashRecoil}, {dashScripts[0],dashRecoil},
    /* Action 18 has a separate script outside this range. */
    {dashScripts[1],dashRecoil}, {dashScripts[1],dashRecoil}
  };
  unsigned assigned = 0;
  for(unsigned i = 0; i < sizeof scripts/sizeof *scripts; i++) {
    Script script = scripts[i];
    if(script.size > sizeof bytes-pos) return false;
    for(unsigned pair = 0; pair < sizeof pairs/sizeof *pairs; pair++)
      for(unsigned side = 0; side < 2; side++)
        if(pairs[pair][side] == script.data) {
          actors[side][2*pair] = BASE+pos;
          actors[side][2*pair+1] = (BASE+pos)>>8;
          assigned++;
        }
    memcpy(bytes+pos,script.data,script.size);
    pos += script.size;
  }
  if(pos != sizeof bytes || assigned != 40) return false;
  out[0] = (Section){0xf0000,36,actors[0]};
  out[1] = (Section){0xf0026,4,actors[0]+36};
  out[2] = (Section){0xf00fa,36,actors[1]};
  out[3] = (Section){0xf0120,4,actors[1]+36};
  out[4] = (Section){0xf01f7,sizeof dodge,dodge};
  out[5] = (Section){0xf021d,sizeof recoil,recoil};
  out[6] = (Section){0xf0240,sizeof indoorRecoil,indoorRecoil};
  out[7] = (Section){0xf0570,sizeof bytes,bytes};
  out[8] = (Section){0xf0024,2,apePointers+2};
  out[9] = (Section){0xf00da,6,apePointers};
  out[10] = (Section){0xf01d4,6,apePointers+6};
  out[11] = (Section){0xe8000+RUSH_START,sizeof rushApe,rushApe};
  out[12] = (Section){0xe8000+APE_START,sizeof apePunch,apePunch};
  out[13] = (Section){0xe8000+APE_TARGET,sizeof apeTarget,apeTarget};
  out[14] = (Section){0xe8000+RUSH_TARGET,sizeof apeAgainstRush,apeAgainstRush};
  out[15] = (Section){0xe8000+DUEL_START,sizeof apeDuel,apeDuel};
  out[16] = (Section){0xe8000+DUEL_TARGET,sizeof apeAgainstApe,apeAgainstApe};
  out[17] = (Section){0xe8000+RUSH_40,sizeof rushCasts,rushCasts};
  out[18] = (Section){0xe8000+RUSH_DEFENDER,sizeof rushDefender,rushDefender};
  out[19] = (Section){0xf0080,2,rushPointers};
  out[20] = (Section){0xf008e,2,rushPointers+2};
  out[21] = (Section){0xf011e,2,rushPointers+4};
  out[22] = (Section){0xf017a,2,rushPointers+4};
  out[23] = (Section){0xf0188,2,rushPointers+4};
  return true;
}
