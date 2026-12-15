#include "engine/input.h"
#include <stdio.h>

#define CHECK(expr) do { if(!(expr)) { fprintf(stderr, "line %d: %s\n", __LINE__, #expr); return 1; } } while(0)

int main(void) {
  PadInput pad = {0};
  input_set(&pad.keyboard, PAD_A, true);
  input_set(&pad.touch, PAD_A, true);
  input_set(&pad.keyboard, PAD_A, false);
  input_set(&pad.touch, -1, true);
  input_set(&pad.touch, PAD_COUNT, true);
  pad.gestures = 0x10;
  CHECK(input_held(&pad) == 0x110);
  input_schedule(&pad, PAD_B, 2, 1);
  input_schedule(&pad, PAD_START, 1, 2);
  CHECK(input_tick(&pad) == 0x110);
  CHECK(input_tick(&pad) == 0x111);
  CHECK(input_tick(&pad) == 0x119);
  CHECK(input_tick(&pad) == 0x110);
  input_schedule(&pad, PAD_X, 10, 0);
  input_schedule(&pad, PAD_X, 1, 1);
  input_cancel_pulses(&pad);
  CHECK(input_tick(&pad) == 0x110);
  CHECK(input_tick(&pad) == 0x110);

  pad = (PadInput){0};
  input_schedule(&pad, PAD_B, 0, -1);
  input_schedule(&pad, PAD_COUNT, 1, 0);
  CHECK(input_tick(&pad) == 1);
  CHECK(input_tick(&pad) == 0);
  input_schedule(&pad, PAD_A, 31, 0);
  for(int i = 0; i < 30; i++) CHECK(input_tick(&pad) == 0x100);
  CHECK(input_tick(&pad) == 0);
  input_schedule(&pad, PAD_B, 1, 1);
  for(int i = 1; i < INPUT_CAPACITY; i++) input_schedule(&pad, PAD_Y, 2, 0);
  input_schedule(&pad, PAD_A, 1, 0);
  CHECK(input_tick(&pad) == 0x102);
  CHECK(input_tick(&pad) == 2);

  int choice = 0;
  CHECK(menu_choose(&choice, 0x10, false) == MENU_WAIT && choice == 1);
  CHECK(menu_choose(&choice, 0x30, false) == MENU_WAIT && choice == 1);
  CHECK(menu_choose(&choice, 0x28, false) == MENU_CONFIRM && choice == 0);
  CHECK(menu_choose(&choice, 1, false) == MENU_CONFIRM);
  CHECK(menu_choose(&choice, 0x101, true) == MENU_CANCEL);
  CHECK(menu_choose(&choice, 0x200, true) == MENU_CONFIRM);
  return 0;
}
