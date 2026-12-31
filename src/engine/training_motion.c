#include "training_motion.h"

static const TrainingCue highJump[] = {
  {HOLD_POSE,10,5}, {FOCUS,0,0}, {HOLD_POSE,10,10}, {SET_POSE,8,0},
  {RISE,24,32}, {HOLD_POSE,10,10}, {FOCUS,2,0}
};
static const TrainingCue highStrain[] = {
  {HOLD_POSE,10,17}, {SET_POSE,3,0}, {TREMBLE,30,0}
};
static const TrainingCue highRelease[] = {{SET_POSE,17,0}, {RISE_FORWARD,32,48}};

static const TrainingCue shortJump[] = {
  {HOLD_POSE,10,5}, {FOCUS,0,0}, {HOLD_POSE,10,8}, {HOLD_POSE,10,10},
  {SET_POSE,11,0}, {RISE,16,32}, {PLACE,124,76}, {HOLD_POSE,10,17},
  {FALL,48,32}, {FOCUS,2,0}
};
static const TrainingCue shortStrain[] = {{SET_POSE,3,0}, {TREMBLE,30,0}};
static const TrainingCue stand[] = {{SET_POSE,5,0}};

#define CYCLE {HOLD_POSE,8,8}, {HOLD_POSE,8,17}, {HOLD_POSE,8,16}
#define STRIDE {SET_POSE,6,0}, {RISE_FORWARD,32,16}, {SET_POSE,7,0}, {RISE_FORWARD,32,16}
static const TrainingCue climb[] = {
  {HOLD_POSE,10,5}, {FOCUS,0,0}, CYCLE, CYCLE, CYCLE, {HOLD_POSE,8,8},
  {SET_POSE,10,0}, {RISE_FORWARD,32,16}, STRIDE, STRIDE, STRIDE,
  {SET_POSE,17,0}, {FOCUS,2,0}
};
static const TrainingCue climbStrain[] = {
  {TURN,false,true}, {SET_POSE,3,0}, {FALL,48,29}, {TURN,false,true},
  {SET_POSE,4,0}, {FALL,48,30}, {TREMBLE,20,0}
};
static const TrainingCue climbRelease[] = {
  {SET_POSE,16,0}, {FALL,32,32}, {SET_POSE,17,0}, {FALL,32,30}, {SET_POSE,5,0}
};

static const TrainingCue leap[] = {
  {HOLD_POSE,10,5}, {FOCUS,0,0}, {HOLD_POSE,20,10}, {SET_POSE,17,0}, {RISE_FORWARD,40,80}
};
static const TrainingCue leapStrain[] = {
  {SPIN,1,0}, {FALL_FORWARD,24,48}, {SPIN,0,0}, {FOCUS,2,0}, {TURN,true,true}, {SET_POSE,3,0}
};
static const TrainingCue leapRelease[] = {{FALL_FORWARD,24,48}, {FOCUS,2,0}, {SET_POSE,10,0}};

static const TrainingCue runUp[] = {
  {HOLD_POSE,10,5}, {FOCUS,0,0}, {SET_POSE,10,0}, {FORWARD,32,32},
  {SET_POSE,8,0}, {FORWARD,48,32}, {SET_POSE,17,0}, {FORWARD,48,32},
  {RISE_FORWARD,48,128}, {WAIT_STILL,30,0}, {PLACE,128,-32},
  {SPIN,1,0}, {FALL,64,144}, {FOCUS,2,0}
};
static const TrainingCue runStrain[] = {
  {SPIN,0,0}, {TURN,false,true}, {SET_POSE,4,0}, {TREMBLE,20,0}
};
static const TrainingCue runRelease[] = {{SPIN,0,0}, {SET_POSE,5,0}};

static const TrainingCue shuttle[] = {
  {HOLD_POSE,10,5}, {FOCUS,0,0}, {HOLD_POSE,8,10}, {HOLD_POSE,8,8},
  {RISE_FORWARD,32,72}, {TURN,true,false}, {FALL_FORWARD,32,72}, {HOLD_POSE,20,10},
  {SET_POSE,8,0}, {RISE_BACK,32,72}, {TURN,false,false}, {FALL_BACK,32,72},
  {HOLD_POSE,20,10}, {HOLD_POSE,10,9}, {SET_POSE,17,0}
};
static const TrainingCue shuttleStrain[] = {
  {RISE_FORWARD,32,48}, {WAIT_STILL,10,0}, {SPIN,1,0}, {FALL_FORWARD,48,48},
  {SPIN,0,0}, {FOCUS,2,0}, {SET_POSE,3,0}
};
static const TrainingCue shuttleRelease[] = {{FOCUS,2,0}, {RISE_FORWARD,48,80}};

#define SEQ(name) {name, sizeof(name)/sizeof(*name)}
const TrainingMotion training_motions[TRAINING_MOTIONS] = {
  {SEQ(highJump),SEQ(highStrain),SEQ(highRelease)},
  {SEQ(shortJump),SEQ(shortStrain),SEQ(stand)},
  {SEQ(climb),SEQ(climbStrain),SEQ(climbRelease)},
  {SEQ(leap),SEQ(leapStrain),SEQ(leapRelease)},
  {SEQ(runUp),SEQ(runStrain),SEQ(runRelease)},
  {SEQ(shuttle),SEQ(shuttleStrain),SEQ(shuttleRelease)}
};

void advance_training_wait(RandomStreams *rng, TrainingWait wait) {
  advance_waits(rng,wait.cycles);
  while(wait.extraFirst--) next_random(&rng->first);
  while(wait.extraSecond--) next_random(&rng->second);
}

/* Manual exchanges measured from the animation sample to accuracy,
 * then from accuracy to initiative. motionRepeats and dealRepeats
 * count second-stream draws remaining before the motion sample
 * and the next card deal respectively. */
const TrainingReply *training_reply(unsigned opening, unsigned action) {
  static const TrainingReply replies[] = {
    /* Opening, action, grade, display frames, then random draws for
     * motion, accuracy, recovery and deal. Each wait is recorded as
     * {whole cycles, extra first-stream draws, extra second-stream draws}. */
    /* Climb and fall */
    {0x74,0x75,0, {284,309,317,12,401,448,102,30, 3}, 4, {5931,0,0}, {15801,1,0}, 2},
    {0x76,0x75,2, {285,323,330, 6,414,462,229,31,10}, 3, {5934,0,0}, {16526,0,0}, 0},
    /* Run and spin */
    {0x74,0x79,0, {281,282,290,13,374,421,102,30, 3}, 3, {5931,0,0}, {13590,0,0}, 1},
    {0x76,0x79,2, {282,304,312,16,395,443,229,31,10}, 3, {5934,1,0}, {14747,0,1}, 1},
    {0x78,0x79,2, {281,303,311,10,395,442,137,30, 4}, 3, {5933,1,1}, {14746,0,0}, 2},
    /* Double jump */
    {0x7a,0x7b,2, {367,368,375, 7,459,507,105,30, 6}, 4, {5932,0,0}, {19276,0,0}, 0}
  };
  for(unsigned i = 0; i < sizeof replies/sizeof *replies; i++)
    if(replies[i].opening == opening && replies[i].action == action) return &replies[i];
  return 0;
}

/* $05:AED7 picks the family from the opponent's HP before the hit.
 * A zero divisor leaves the cartridge quotient at all ones. */
unsigned training_action(uint16_t hp, uint16_t maxHp, bool gravityActs, uint16_t sample) {
  unsigned tenths = maxHp ? 10u*hp/maxHp : 10;
  unsigned family = tenths >= 7 ? 0 : tenths >= 4 ? 1 : 2;
  return TRAINING_ACTION + family*4 + (sample & 2) + gravityActs;
}

bool start_training_motion(TrainingActor *actor, unsigned action, unsigned grade, bool facingLeft) {
  unsigned pair = (action-TRAINING_ACTION)/2;
  if(!actor || pair >= TRAINING_MOTIONS) return false;
  const TrainingMotion *motion = &training_motions[pair];
  bool release = (grade >= 2) != ((action & 1) != 0);
  *actor = (TrainingActor){.current=motion->opening, .finish=release ? motion->release : motion->strain,
    .x256=128*256, .y256=112*256, .facingLeft=facingLeft};
  return true;
}

bool step_training_motion(TrainingActor *actor) {
  while(actor) {
    if(!actor->current.count) {
      if(!actor->finish.count) return false;
      actor->current = actor->finish;
      actor->finish.count = 0;
    }
    TrainingCue cue = *actor->current.cues;
    unsigned age = ++actor->elapsed;
    unsigned duration = 0;
    switch(cue.move) {
      case SET_POSE: actor->pose = cue.a; break;
      case HOLD_POSE: actor->pose = cue.b; duration = cue.a; break;
      case WAIT_STILL: duration = cue.a; break;
      case TREMBLE:
        duration = cue.a;
        if(age < duration && (age & 2)) actor->y256 += age & 4 ? 256 : -256;
        break;
      case PLACE: actor->x256 = cue.a*256; actor->y256 = cue.b*256; break;
      case FOCUS: actor->focus = cue.a ? (unsigned)cue.a : actor->facingLeft; break;
      case TURN:
        actor->mirror = cue.a;
        actor->upsideDown = cue.b;
        break;
      case SPIN:
        actor->spin = cue.a;
        if(!actor->spin) {
          actor->mirror = actor->facingLeft;
          actor->upsideDown = false;
        }
        break;
      default: {
        int speed = cue.a*24;
        duration = (cue.b*256+speed-1)/speed;
        bool reverse = cue.move == RISE_BACK || cue.move == FALL_BACK;
        if(cue.move != RISE && cue.move != FALL)
          actor->x256 += reverse != actor->facingLeft ? -speed : speed;
        if(cue.move == RISE || cue.move == FALL) actor->y256 += cue.move == RISE ? -speed : speed;
        else if(cue.move != FORWARD)
          actor->y256 += cue.move == RISE_FORWARD || cue.move == RISE_BACK ? -384 : 384;
        break;
      }
    }
    if(age >= duration) {
      actor->current.cues++;
      actor->current.count--;
      actor->elapsed = 0;
    }
    if(duration) return true;
  }
  return false;
}
