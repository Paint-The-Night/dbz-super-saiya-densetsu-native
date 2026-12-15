#ifndef ENGINE_INPUT_H
#define ENGINE_INPUT_H

#include <stdbool.h>

/* Keep this order stable for recorded inputs and browser clients. */
typedef enum {
  PAD_B, PAD_Y, PAD_SELECT, PAD_START, PAD_UP, PAD_DOWN, PAD_LEFT, PAD_RIGHT,
  PAD_A, PAD_X, PAD_L, PAD_R, PAD_COUNT
} Button;

enum { INPUT_CAPACITY = 16, INPUT_MAX_FRAMES = 30 };

typedef struct {
  Button button;
  int remaining, delay;
} ButtonPulse;

/* Zero initialization starts with no held or pending buttons. */
typedef struct {
  unsigned keyboard, touch, gestures;
  ButtonPulse pulses[INPUT_CAPACITY];
} PadInput;

void input_set(unsigned *source, int button, bool down);
void input_schedule(PadInput *input, int button, int frames, int delay);
void input_cancel_pulses(PadInput *input);
unsigned input_held(const PadInput *input);
unsigned input_tick(PadInput *input);

typedef enum { MENU_WAIT, MENU_CONFIRM, MENU_CANCEL } MenuAction;
/* Called once per frame with newly pressed buttons in a two-choice menu. */
MenuAction menu_choose(int *choice, unsigned pressed, bool allow_cancel);

#endif
