#include "input.h"
#include <string.h>

static unsigned bit(Button button) {
  return 1u << button;
}

void input_set(unsigned *source, int button, bool down) {
  if(button < 0 || button >= PAD_COUNT) return;
  if(down) *source |= bit(button);
  else *source &= ~bit(button);
}

void input_schedule(PadInput *input, int button, int frames, int delay) {
  if(button < 0 || button >= PAD_COUNT) return;
  if(frames < 1) frames = 1;
  if(frames > INPUT_MAX_FRAMES) frames = INPUT_MAX_FRAMES;
  if(delay < 0) delay = 0;

  /* Preserve the browser's overflow rule: replace slot zero when full. */
  ButtonPulse *slot = &input->pulses[0];
  for(int i = 0; i < INPUT_CAPACITY; i++) {
    if(!input->pulses[i].remaining) {
      slot = &input->pulses[i];
      break;
    }
  }
  *slot = (ButtonPulse){button, frames, delay};
}

void input_cancel_pulses(PadInput *input) {
  memset(input->pulses, 0, sizeof input->pulses);
}

unsigned input_held(const PadInput *input) {
  return input->keyboard | input->touch | input->gestures;
}

unsigned input_tick(PadInput *input) {
  unsigned held = input_held(input);
  for(int i = 0; i < INPUT_CAPACITY; i++) {
    ButtonPulse *pulse = &input->pulses[i];
    if(pulse->delay) pulse->delay--;
    else if(pulse->remaining) {
      held |= bit(pulse->button);
      pulse->remaining--;
    }
  }
  return held;
}

MenuAction menu_choose(int *choice, unsigned pressed, bool allow_cancel) {
  unsigned direction = pressed & (bit(PAD_UP) | bit(PAD_DOWN));
  if(direction == bit(PAD_UP) || direction == bit(PAD_DOWN))
    *choice = 1 - *choice;
  if(pressed & bit(PAD_B)) return allow_cancel ? MENU_CANCEL : MENU_CONFIRM;
  if(pressed & (bit(PAD_A) | bit(PAD_START) | bit(PAD_X))) return MENU_CONFIRM;
  return MENU_WAIT;
}
