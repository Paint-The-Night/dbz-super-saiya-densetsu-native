#include "art.h"
#include "action_commands.h"
#include "engine/effect_audio.h"

#define WORD(n) ((n)&255), (((unsigned)(n)>>8)&255)
#define LINE(n) MESSAGE,WORD(n)
#define PLACE(x,y) POSITION,WORD(x),WORD(y)
#define LOAD(map,layer) BACKDROP,map,layer,SHOW
#define STOP_SOUND SOUND,255
#define CUT(map) WAIT,4,LOAD_EFFECT,map,2,SHOW
#define SYNC(send,receive) SIGNAL_ACTOR,send,WAIT_SIGNAL,receive
#define REPLY(receive,send) WAIT_SIGNAL,receive,SIGNAL_ACTOR,send
#define FINISH_PAIR WAIT_PAIR,WAIT_MESSAGE

/* $15–19 and $1E. A lone participant shares its last END_SCENE with the
 * absent fighter. In $19 the defender owns the entire animation. */
static const uint8_t shortScenes[] = {
  /* $15. A Great Ape gets a separate layer in place of pose 23. */
  FADE_ACTOR,0, LAYERS,0, LOAD(0xf8,4), WAIT_EFFECT, IF_APE,0,10,
  LAYERS,24, CENTER, HOLD_POSE,100,23, END_SCENE,
  BACKDROP,0x98,17, SCROLL,4, SCROLL,8, SCROLL,12, SHOW,
  LOAD_APE,0,3,0, WAIT_APE,0, LAYERS,28, APE_POSE,0,3, HOLD_APE,0,60, END_SCENE,

  /* $16. Pause at center before jumping out of view. */
  FADE_ACTOR,0, LAYERS,0, LOAD(0xf0,3), LAYERS,20, CAMERA_MODE,40,10,
  PLACE(128,112), POSE,5, WAIT,60, POSE,11, SOUND,CUE_DODGE,
  JUMP_UP,96,160, WAIT,30, END_SCENE,

  /* $17. The second fighter signals the first after the long hold. */
  FADE_ACTOR,0, WAIT_SIGNAL,1, PLACE(128,96), POSE,0, TREMBLE,30, END_SCENE,
  LAYERS,0, FADE_ACTOR,0, LOAD(0xf8,4), WAIT_EFFECT, LOAD(31,2), LAYERS,26,
  CENTER, HOLD_POSE,2,37, WAIT,120, SIGNAL_ACTOR,1, LAYERS,24, SET_X,WORD(140),
  TURN_ACTOR,64, POSE,0, TREMBLE,30, END_SCENE,

  /* $18. Two passes. The defender and guest recoil together. */
  LAYERS,0, LOAD(0xf1,3), LAYERS,20, CAMERA_MODE,35,16, PLACE(-32,96),
  POSE,9, PAN_IN,64,160, PAN_IN,64,192, SYNC(1,0), WAIT_SIGNAL,2,
  PLACE(-32,96), POSE,9, PAN_IN,64,128, POSE,6, PAN_IN,64,16, SIGNAL_ACTOR,3, END_SCENE,
  HIDE,0, REPLY(1,0), PLACE(288,96), POSE,0, PREPARE_TARGET, APPROACH_TARGET,64,144,
  WAIT,30, SYNC(2,3), SPARK,7, POSE,4, GUEST_POSE,4, BY_GRADE,5,5,15,15,
  RETREAT_TARGET,96,48, POSE,0, GUEST_POSE,0, WAIT,30, END_SCENE,
  RETREAT_TARGET,96,16, POSE,3, GUEST_POSE,3, RETREAT_TARGET,96,144,
  HIDE,1, SET_X,WORD(-32), RETREAT_TARGET,96,160, WAIT,30, END_SCENE,

  /* $19. The message controls the start of the jump. */
  PLACE(176,112), POSE,0, WAIT_MESSAGE, SET_Y,WORD(96), POSE,11,
  JUMP_UP,96,160, WAIT,30, END_SCENE,

  /* $1E. The attacker finishes immediately. For normal targets
   * $05:D4F2 skips the fade when bit 6 of the target flags is set. */
  END_SCENE,
  IF_APE,1,8, IF_TARGET_FLAG_40,4, FADE_ACTOR,0x8f, END_SCENE,
  LAYERS,20, PLACE_APE,0,0,WORD(0), LOAD(0xf3,4), CAMERA_MODE,4,10,
  BACKDROP,65,2, SCROLL,4, LAYERS,28, WAIT,30, SOUND,CUE_APE_ROAR,
  LOAD_EFFECT,65,2, SHOW, LAYERS,30, WAIT,60, DISPLAY_REGISTER,3,0x6a,
  APE_POSE,0,4, EXIT_APE,0,0, CLEAR_EFFECT, STOP_SOUND, CAMERA_MODE,0, END_SCENE
};
_Static_assert(sizeof shortScenes == 0x8f32-0x8df8, "short battle scene boundary");

/* Dodoria casts this attack in two story scenes. Only the first
 * includes the attack announcement. Action $3F uses the regular projectile target. */
static const uint8_t dodoria[] = {
  LAYERS,0, BACKDROP,45,17, LOAD(0xf1,3), BACKDROP,70,2, SCROLL,4, SHOW, WAIT_EFFECT,
  LAYERS,20, IF_ACTION,0x60,5, SKIP,7, FOCUS,4, LINE(45),
  CAMERA_MODE,1,16, PLACE(200,104), TURN_ACTOR,96, HOLD_POSE,60,27,
  SOUND,CUE_BEAM_ORB, LOAD_EFFECT,45,17, SHOW, WAIT_EFFECT, STOP_SOUND,
  LAYERS,22, WAIT,6, LOAD(71,2), CAMERA_MODE,128,60, SOUND,CUE_BEAM_FLIGHT,
  WAIT,60, IF_ACTION,0x61,11, LOAD(0xf5,4), WAIT_EFFECT, JUMP,WORD(0xa138), END_SCENE
};

/* Story battles share the normal action dispatcher. Each pair below
 * runs concurrently, exchanging numbered signals between actors. */
#define STRIKE WAIT_SIGNAL,4, SPARK,7, HOLD_POSE,10,4, POSE,3, PAN_OUT,64,192, \
  HIDE,1, SET_X,WORD(-32), PAN_OUT,64,160
#define FLY_PAST(speed) PAN_IN,speed,192, PAN_IN,speed,160
#define TRAINING_FALL PAIR,1, FALL,32,128, FALL,32,128
#define AURA_PAIR CUT(41), CUT(42)
static const uint8_t scenes[] = {
  /* $B875. Yajirobe's support card. */
  FADE_ACTOR,0, LAYERS,0, PORTRAIT,0,F_YAJIROBE, POSE,0, LOAD(0xf1,4),
  LAYERS,24, CAMERA_MODE,3,32, LINE(0), WAIT_MESSAGE,
  PLACE(-32,96), FORM,F_YAJIROBE, POSE,0, FLY_PAST(64), SYNC(1,0),
  WAIT_SIGNAL,2, PLACE(-32,96), PAN_IN,64,88, SIGNAL_ACTOR,3,
  PAN_IN,64,16, POSE,1, PAN_IN,64,16, SOUND,12, SIGNAL_ACTOR,4, POSE,2,
  PAN_IN,64,16, IF_APE,1,9, BY_RESULT,6,9,6,9,6, PAN_IN,64,192, END_SCENE,
  /* $B8C8. Normal and Great Ape reactions. */
  FADE_ACTOR,0, REPLY(1,0), PLACE(288,96), IF_APE,1,5, SKIP,8,
  START_EFFECT,0x96, HIDE,0, SKIP,4, POSE,0, PAN_IN,64,160, SYNC(2,3),
  IF_APE,1,71, BY_RESULT,6,18,9,45,6, JUMP,WORD(0x8266),
  WAIT_SIGNAL,4, SPARK,6, POSE,17, TREMBLE,30, END_SCENE,
  STRIKE, HOLD_POSE,10,4, HOLD_POSE,30,0, END_SCENE,
  STRIKE, WAIT,30, END_SCENE, WAIT_SIGNAL,4, SET_Y,WORD(396),
  SPARK,9, SIGNAL_ACTOR,128, WAIT_SECOND_EFFECT, WAIT_EFFECT,
  LAYERS,0, FOCUS,0x81, BACKDROP,0x98,0x91, SCROLL,4, SCROLL,8, SCROLL,12, SHOW,
  LOAD(0xf3,4), CAMERA_MODE,4,10, LOAD_APE,0, POSE,0, WAIT_APE,0,
  BACKDROP,65,2, SCROLL,4, LAYERS,28, WAIT,30, SOUND,27, LOAD_EFFECT,65,2, SHOW,
  LAYERS,30, WAIT,60, APE_POSE,0,4, EXIT_APE,0,0, CLEAR_EFFECT, STOP_SOUND,
  CAMERA_MODE,0, WAIT,20, LAYERS,0, RESTORE_APE_FORM,0,0, LOAD(0xf1,4),
  LAYERS,24, CAMERA_MODE,3,32, PLACE(128,-32), POSE,0, FALL,48,128, HOLD_POSE,60,0, END_SCENE,

  /* $B990. Nail and Frieza approach from opposite sides. */
  FOCUS,2, CAMERA_MODE,1,8, PLACE(288,80), TURN_ACTOR,79, POSE,2,
  PAN_OUT,48,224, PAN_OUT,48,224, WAIT,30, CAMERA_MODE,0, WAIT,30,
  SYNC(1,0), PLACE(64,112), TURN_ACTOR,15, POSE,5, FADE_ACTOR,15, WAIT,60, END_SCENE,
  PLACE(352,72), POSE,2, PAN_IN,48,224, PAN_IN,48,224,
  REPLY(1,0), PLACE(192,112), POSE,5, FADE_ACTOR,15, END_SCENE,
  /* $B9D7. Vegeta detects Zarbon. */
  FOCUS,2, POSE,5, FADE_ACTOR,15, WAIT,30, LINE(229), WAIT_MESSAGE, END_SCENE,
  POSE,5, FADE_ACTOR,15, END_SCENE,
  /* $B9E9. Dodoria's first target speaks before the explosion.
   * The second target at $BA05 ends immediately. */
  HIDE,0, REPLY(1,0), CENTER_Y, SIDE_X,WORD(-32),WORD(288), POSE,0, PREPARE_TARGET,
  APPROACH_TARGET,64,160, CAMERA_MODE,0, FOCUS,5, LINE(330), JUMP,WORD(0x8372),
  END_SCENE,
  /* $BA06. Goku's power-up joins Piccolo's aura loop. */
  LAYERS,0, FORM,F_GOKU, FOCUS,3, LOAD(41,2), WAIT_EFFECT, LOAD(0xf0,3),
  LAYERS,20, CAMERA_MODE,36,16, CENTER, HOLD_POSE,10,23, LINE(283),
  WAIT,60, WAIT_MESSAGE, LINE(56), JUMP,WORD(0xbbaa), END_SCENE,

  /* $BA2B. The four training passes accompany Kami and Popo's lines. */
  PORTRAIT,0,105, WAIT,1, PORTRAIT,1,108, WAIT,1, FOCUS,2, POSE,5,
  PLACE(-64,208), RISE_IN,32,48, LINE(158), PAIR,0, RISE_IN,32,160, RISE_IN,32,160,
  FINISH_PAIR, SYNC(1,2), LINE(159), FORM,F_CHIAOTZU, SET_Y,WORD(96),
  PAIR,2, PAN_OUT,32,192, PAN_OUT,32,160, FINISH_PAIR, SYNC(3,4),
  LINE(160), FORM,F_YAMCHA, PLACE(112,-32), TRAINING_FALL, FINISH_PAIR, SYNC(5,6),
  LINE(161), FORM,F_CHIAOTZU, PLACE(-56,0), PAIR,4, FALL_IN,32,192, FALL_IN,32,160,
  FINISH_PAIR, END_SCENE,
  POSE,5, PLACE(-32,208), RISE_OUT,32,48, PAIR,0, RISE_OUT,32,160, RISE_OUT,32,160,
  WAIT_PAIR, REPLY(1,2), FORM,F_KRILLIN, SET_Y,WORD(96), PAIR,2, FLY_PAST(32),
  WAIT_PAIR, REPLY(3,4), FORM,F_TIEN, PLACE(144,-32), TRAINING_FALL,
  WAIT_PAIR, REPLY(5,6), FORM,F_KRILLIN, PLACE(-32,0), PAIR,4, FALL_OUT,32,192,
  FALL_OUT,32,160, WAIT_PAIR, END_SCENE,

  /* $BAE3. Gohan intervenes to rescue Dende. */
  LAYERS,0, GUEST_POSE,0, WAIT,2, LOAD(0xf1,3), LAYERS,20, CAMERA_MODE,1,16,
  PLACE(384,96), POSE,9, FOCUS,4, LINE(224), WAIT_MESSAGE,
  PAN_IN,48,224, SYNC(1,0), PAN_IN,48,64, WAIT_SIGNAL,2,
  SPARK,7, POSE,3, PAN_OUT,80,224, END_SCENE,
  HIDE,0, REPLY(1,0), LINE(225), PLACE(-32,88), POSE,13, PAN_IN,64,88,
  SIGNAL_ACTOR,2, WAIT,10, SET_Y,WORD(96), HOLD_POSE,40,0,
  SOUND,CUE_DODGE, JUMP_WITH_GUEST,48,128, END_SCENE,

  /* $BB36. Zarbon and Vegeta conclude scene 19. */
  SCENE_FLAGS,2, WAIT,30, FOCUS,2, LINE(226), WAIT_MESSAGE, SCENE_FLAGS,1,
  LAYERS,0, LOAD(0xf1,3), LAYERS,20, CAMERA_MODE,34,16, CENTER_Y, SYNC(1,0),
  WAIT,20, PAN_OUT,64,128, CAMERA_MODE,162,16, FOCUS,3, LINE(227), WAIT,60,
  SIGNAL_ACTOR,2, WAIT,30, LOAD(19,2), LAYERS,22, PAN_IN,64,160, JUMP,WORD(0x8372),
  HIDE,1, END_SCENE,
  REPLY(1,0), CENTER_Y, WAIT_SIGNAL,2, POSE,0, PAN_IN,64,64, END_SCENE,
  LAYERS,24, CENTER, POSE,0, FOCUS,4, LINE(228), WAIT_MESSAGE, END_SCENE,
  HIDE,0, END_SCENE,

  /* $BB90. Piccolo's power-up. */
  LAYERS,0, LOAD(41,2), WAIT_EFFECT, LOAD(0xf0,3), LAYERS,22, FOCUS,3,
  LINE(282), CAMERA_MODE,36,8, CENTER, POSE,23, WAIT,4,
  SOUND,CUE_AWAKENING, LOAD_EFFECT,42,2, SHOW, LAYERS,22,
  AURA_PAIR, AURA_PAIR, AURA_PAIR, AURA_PAIR, AURA_PAIR,
  AURA_PAIR, AURA_PAIR, AURA_PAIR, AURA_PAIR, CUT(41),
  WAIT,4, STOP_SOUND, HIDE,0, FLASH,60, WAIT,60, END_SCENE
};

/* The Super Saiyan scripts between the two blocks are built from
 * the player’s awakening sequence in build.c. */
#define GUEST_GOHAN PLACE(96,96), STAGE_GOHAN, GUEST_POSE,0
#define SMALL_AURA_PAIR CUT(40), CUT(41)
static const uint8_t laterScenes[] = {
  /* $BCF2. The attack on Dende and the dialogue that follows. */
  WAIT,30, HOLD_POSE,30,26, LOAD(0x90,17), WAIT_EFFECT, HIDE,0, LAYERS,0,
  LOAD(0xf1,3), LAYERS,20, FOCUS,2, CAMERA_MODE,3,16, LOAD(16,2), LAYERS,22,
  FLY_PAST(64), CLEAR_EFFECT, SYNC(1,0), SHOW, PAN_IN,64,160, END_SCENE,
  REPLY(1,0), CENTER_Y, SET_X,WORD(-32), POSE,0, PAN_IN,64,160, CAMERA_MODE,0,
  SOUND,0x87, JUMP,WORD(0x82f8),
  CENTER, HOLD_POSE,30,23, FOCUS,4, LINE(259), WAIT_MESSAGE,
  PORTRAIT,0,F_GOHAN, FOCUS,2, LINE(260), WAIT_MESSAGE, END_SCENE,

  /* $BD49. Nappa fires at Gohan. Piccolo intercepts the attack.
   * The script resumes at $BDEE after the shared explosion. */
  FOCUS,5, LAYERS,0, LOAD(0xf2,4), WAIT_EFFECT, LOAD(0xf1,3), LAYERS,4,
  CAMERA_MODE,35,16, LINE(88), WAIT_MESSAGE, PLACE(288,96), TURN_ACTOR,15,
  POSE,23, LAYERS,20, PAN_IN,64,160, LINE(332), WAIT_MESSAGE,
  FOCUS,4, LINE(144), WAIT,60, HOLD_POSE,8,24, CAMERA_MODE,0,
  LOAD_EFFECT,0xf2,4, LAYERS,24, SOUND,CUE_BARRAGE_CAST, LOAD(33,17), WAIT_EFFECT,
  HIDE,0, FLASH,30, WAIT,30, LOAD_EFFECT,0xf1,3, SHOW, LAYERS,20,
  CAMERA_MODE,3,16, LOAD(0xe0,2), LAYERS,22, SOUND,CUE_BEAM_FLIGHT, LINE(333),
  FLY_PAST(64), CLEAR_EFFECT, SYNC(1,0), WAIT_SIGNAL,2, SHOW, PAN_IN,64,160,
  SIGNAL_ACTOR,3, END_SCENE,
  REPLY(1,0), GUEST_GOHAN, HIDE,0, PORTRAIT,0,F_GOHAN, FOCUS,3, LINE(334),
  WAIT,30, CENTER_Y, SIDE_X,WORD(-32),WORD(288), POSE,9, PORTRAIT,0,F_PICCOLO,
  LINE(326), PAN_IN,64,80, POSE,0, SIGNAL_ACTOR,2, PAN_IN,64,72,
  WAIT_SIGNAL,3, CAMERA_MODE,0, JUMP,WORD(0x8372),
  GUEST_GOHAN, SET_X,WORD(128), WAIT,30, FOCUS,3, LINE(145), WAIT,30,
  FADE_ACTOR,0x8f, WAIT,60, PORTRAIT,0,F_GOHAN, LINE(146), WAIT,80, END_SCENE,

  /* $BE0F. Nail's portrait accompanies Piccolo's aura. Action $6C
   * enters the same sequence after choosing a level-dependent line. */
  LAYERS,0, PORTRAIT,1,F_NAIL, LOAD(40,2), WAIT_EFFECT, LOAD(0xf0,3),
  LAYERS,22, FOCUS,2, CAMERA_MODE,36,10, CENTER, POSE,23, WAIT,4,
  SOUND,CUE_AWAKENING, LOAD_EFFECT,41,2, SHOW, LAYERS,22,
  SMALL_AURA_PAIR, SMALL_AURA_PAIR, SMALL_AURA_PAIR, SMALL_AURA_PAIR,
  SMALL_AURA_PAIR, SMALL_AURA_PAIR, SMALL_AURA_PAIR, CUT(42), WAIT,20,
  STOP_SOUND, IF_ACTION,0x6c,38, HIDE,0, FOCUS,3, FLASH,60, WAIT,60, END_SCENE,
  LAYERS,0, LOAD(0xf0,3), LOAD(41,2), WAIT_EFFECT, LAYERS,20,
  CAMERA_MODE,36,10, CENTER, POSE,23, RELOAD_FIGHTER, WAIT,1, LEVEL_MESSAGE,
  JUMP,WORD(0xbe29), LAYERS,20, END_SCENE
};

_Static_assert(sizeof dodoria == 0xac33-0xabe6, "Dodoria cast boundary");
_Static_assert(sizeof scenes == 0xbc2f-0xb875, "story battle boundary");
_Static_assert(sizeof laterScenes == 0xbeb8-0xbcf2, "Ki exercise boundary");

void pack_scripted_battles(Section out[BATTLE_SCENE_SECTIONS]) {
  /* The two directory tables have 125 entries each. Several defenders
   * point directly at the attacker's final END_SCENE. */
  static const uint8_t earlyCast[] = {
    WORD(0x8df8),WORD(0x8e24),WORD(0x8e44),WORD(0x8e75),WORD(0x8ef8),
    WORD(0xb990),WORD(0xb9d7),WORD(0xbcf2),WORD(0xbd35),WORD(0x8ef9)
  };
  static const uint8_t earlyTarget[] = {
    WORD(0x8e23),WORD(0x8e43),WORD(0x8e52),WORD(0x8ea5),WORD(0x8ee6),
    WORD(0xb9bc),WORD(0xb9e4),WORD(0xbd21),WORD(0xbd48),WORD(0x8efa)
  };
  static const uint8_t cast[] = {
    WORD(0xabe6),WORD(0xabe6),WORD(0xba06),WORD(0xba2b),
    WORD(0xbae3),WORD(0xbb36),WORD(0xbb81),WORD(0xbb90)
  };
  static const uint8_t target[] = {
    WORD(0xb9e9),WORD(0xba05),WORD(0xba2a),WORD(0xba95),
    WORD(0xbb13),WORD(0xbb74),WORD(0xbb8d),WORD(0xbc2e)
  };
  static const uint8_t lateCast[] = {WORD(0xbd49),WORD(0xbe0f),WORD(0xb875),WORD(0xbe9b)};
  static const uint8_t lateTarget[] = {WORD(0xbdb7),WORD(0xbe9a),WORD(0xb8c8),WORD(0xbeb7)};
  out[0] = (Section){0xf002a,sizeof earlyCast,earlyCast};
  out[1] = (Section){0xf0124,sizeof earlyTarget,earlyTarget};
  out[2] = (Section){0xf007e,2,cast}; /* $3F also uses Dodoria's cast. */
  out[3] = (Section){0xf00c0,sizeof cast,cast};
  out[4] = (Section){0xf01ba,sizeof target,target};
  out[5] = (Section){0xf00d2,sizeof lateCast,lateCast};
  out[6] = (Section){0xf01cc,sizeof lateTarget,lateTarget};
  out[7] = (Section){0xf2be6,sizeof dodoria,dodoria};
  out[8] = (Section){0xf3875,sizeof scenes,scenes};
  out[9] = (Section){0xf3cf2,sizeof laterScenes,laterScenes};
  out[10] = (Section){0xf0df8,sizeof shortScenes,shortScenes};
}
