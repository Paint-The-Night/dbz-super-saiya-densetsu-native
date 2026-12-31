#include "art.h"
#include "engine/training_motion.h"

enum { SCRIPT_BASE = 0xbf30, SCRIPT_BYTES = 0xc0c6-SCRIPT_BASE };

static void write_word(uint8_t *out, uint16_t word) {
  out[0] = word;
  out[1] = word >> 8;
}

static bool sequence(uint8_t *out, size_t *pos, TrainingSequence part) {
  static const uint8_t commands[] = {
    [HOLD_POSE]=0x33, [SET_POSE]=0x03, [WAIT_STILL]=0x01, [TREMBLE]=0x30,
    [PLACE]=0x0c, [RISE]=0x09, [FALL]=0x19, [FORWARD]=0x02, [RISE_FORWARD]=0x16,
    [RISE_BACK]=0x17, [FALL_FORWARD]=0x5d, [FALL_BACK]=0x5e, [TURN]=0x1a,
    [BACKWARD]=0x07, [RISE_LEFT]=0x7d, [RISE_RIGHT]=0x7c, [MOVE_RIGHT]=0x7f,
    [RISE_BACK_EQUAL]=0x25, [FALL_BACK_HALF]=0x41, [FALL_LEFT_HALF]=0x7e,
    [SWAY]=0x2f, [SPIN]=0x20, [FOCUS]=0x2d
  };
  for(unsigned i = 0; i < part.count; i++) {
    TrainingCue cue = part.cues[i];
    if(*pos+5 > SCRIPT_BYTES || (unsigned)cue.move >= sizeof commands) return false;
    out[(*pos)++] = commands[cue.move];
    if(cue.move == PLACE) {
      write_word(out+*pos,cue.a);
      write_word(out+*pos+2,cue.b);
      *pos += 4;
    } else if(cue.move == TURN) {
      out[(*pos)++] = 0x0f | (cue.a ? 64 : 0) | (cue.b ? 128 : 0);
    } else {
      out[(*pos)++] = cue.a;
      if(cue.move == HOLD_POSE || (cue.move >= RISE && cue.move <= FALL_LEFT_HALF))
        out[(*pos)++] = cue.b;
    }
  }
  return true;
}

bool pack_training_motion(Section out[TRAINING_MOTION_SECTIONS]) {
  static uint8_t scripts[SCRIPT_BYTES], pointers[TRAINING_MOTIONS*4];
  size_t pos = 0;
  for(unsigned i = 0; i < TRAINING_MOTIONS; i++) {
    const TrainingMotion *motion = &training_motions[i];
    unsigned odd = TRAINING_ACTION+2*i+1;
    write_word(pointers+4*i,SCRIPT_BASE+pos);
    write_word(pointers+4*i+2,SCRIPT_BASE+pos);
    if(!sequence(scripts,&pos,motion->opening) || pos+8 > SCRIPT_BYTES) return false;

    /* Low grades take the first test. The paired action reverses which
     * finish plays, so the second test jumps back to the shared strain. */
    size_t grades = pos;
    scripts[pos++] = 0x08;
    scripts[pos++] = 5;
    scripts[pos++] = 5;
    pos += 2;
    size_t low = pos;
    scripts[pos++] = 0x3c;
    scripts[pos++] = odd;
    pos++;
    size_t strain = pos;
    if(!sequence(scripts,&pos,motion->strain) || pos+4 > SCRIPT_BYTES) return false;
    scripts[pos++] = 0;
    size_t high = pos;
    scripts[pos++] = 0x3c;
    scripts[pos++] = odd;
    pos++;
    size_t release = pos;
    if(!sequence(scripts,&pos,motion->release) || pos+4 > SCRIPT_BYTES) return false;
    scripts[pos++] = 0;
    if(pos-grades > 255) return false;
    scripts[grades+3] = scripts[grades+4] = high-grades;
    scripts[low+2] = release-low;
    scripts[high+2] = pos-high;
    scripts[pos++] = 0x3a;
    write_word(scripts+pos,SCRIPT_BASE+strain);
    pos += 2;
  }
  if(pos != SCRIPT_BYTES) return false;
  /* Both participants use the same choreography. */
  out[0] = (Section){0xf0000+2*TRAINING_ACTION,sizeof pointers,pointers};
  out[1] = (Section){0xf00fa+2*TRAINING_ACTION,sizeof pointers,pointers};
  out[2] = (Section){0xf3f30,sizeof scripts,scripts};
  return true;
}
