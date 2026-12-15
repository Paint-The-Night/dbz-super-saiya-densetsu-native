#ifndef SDL_INPUT_H
#define SDL_INPUT_H
#include <SDL.h>
#include "engine/input.h"

static int key_button(SDL_Keycode key) {
  switch(key) {
    case SDLK_z: return PAD_B;
    case SDLK_a: return PAD_Y;
    case SDLK_RSHIFT: return PAD_SELECT;
    case SDLK_RETURN: return PAD_START;
    case SDLK_UP: return PAD_UP;
    case SDLK_DOWN: return PAD_DOWN;
    case SDLK_LEFT: return PAD_LEFT;
    case SDLK_RIGHT: return PAD_RIGHT;
    case SDLK_x: return PAD_A;
    case SDLK_s: return PAD_X;
    case SDLK_d: return PAD_L;
    case SDLK_c: return PAD_R;
    default: return -1;
  }
}
#endif
