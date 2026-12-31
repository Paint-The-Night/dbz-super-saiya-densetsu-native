#ifndef TRAINING_MOTION_H
#define TRAINING_MOTION_H
#include <stdbool.h>
#include <stdint.h>
#include "random.h"

/* Actions $70–7B use six paired routines. Distance is measured in pixels,
 * speed in sixteenths of a pixel before the battle's 1.5x motion scale. */
typedef enum {
  HOLD_POSE, SET_POSE, WAIT_STILL, TREMBLE, PLACE, RISE, FALL, FORWARD,
  RISE_FORWARD, RISE_BACK, FALL_FORWARD, FALL_BACK, BACKWARD,
  RISE_LEFT, RISE_RIGHT, MOVE_RIGHT, RISE_BACK_EQUAL, FALL_BACK_HALF,
  FALL_LEFT_HALF, SWAY, TURN, SPIN, FOCUS
} TrainingMove;

/* Movement takes speed and distance. HOLD_POSE takes duration and pose,
 * PLACE takes pixel coordinates, TURN takes mirror and upside-down flags. */
typedef struct { TrainingMove move; int a, b; } TrainingCue;

/* One battle animation update. Coordinates use 1/256 pixel units.
 * The caller supplies the number of updates already taken. */
enum { NORMAL_MOTION_SCALE = 24 };
typedef struct { int dx256, dy256; bool finished; } MotionStep;
MotionStep actor_travel(TrainingCue cue, bool facingLeft, uint8_t scale, uint8_t elapsed);

typedef struct { const TrainingCue *cues; unsigned count; } TrainingSequence;
typedef struct { TrainingSequence opening, strain, release; } TrainingMotion;
enum { TRAINING_ACTION = 0x70, TRAINING_MOTIONS = 6 };
extern const TrainingMotion training_motions[TRAINING_MOTIONS];

typedef struct {
  TrainingSequence current, finish;
  unsigned elapsed, pose, focus, spin;
  int x256, y256;
  bool mirror, upsideDown, facingLeft;
} TrainingActor;
unsigned battle_focus(uint8_t command, bool enemyAttacks);
void advance_actor_spin(TrainingActor *actor);

typedef struct {
  unsigned result, hideActor, text, pause, clear, frames;
  /* The reply inherits Bubbles' position and foot from the opening.
   * pauseAt counts running ticks to the first hop, excluding uploads. */
  unsigned pauseAt, intro, introPause;
} JumpTiming;

/* The two streams can be sampled partway through a wait. */
typedef struct { unsigned cycles, extraFirst, extraSecond; } TrainingWait;
void advance_training_wait(RandomStreams *rng, TrainingWait wait);

/* The same reply can take different amounts of time depending on
 * Bubbles' stride when Goku finishes his opening move. Grade zero
 * denotes the miss animation even if the damage calculation ran. */
typedef struct {
  unsigned opening, action, grade;
  JumpTiming timing;
  unsigned motionRepeats;
  TrainingWait accuracy, finish;
  unsigned dealRepeats;
} TrainingReply;

const TrainingReply *training_reply(unsigned opening, unsigned action);
unsigned training_action(uint16_t hp, uint16_t maxHp, bool gravityActs, uint16_t sample);
bool start_training_motion(TrainingActor *actor, unsigned action, unsigned grade, bool facingLeft);
/* One call per action update. Returns false once the actor has finished. */
bool step_training_motion(TrainingActor *actor);
#endif
