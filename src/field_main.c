#include "field_game.h"
#include <SDL.h>
#include <stdio.h>

static const char fieldTitle[] =
  "Earth  |  Arrows move   Z talk / enter   C cards   F fly / land   X stop / leave   Esc quit";

static bool play(FieldGame *game, SDL_Window *window, SDL_Renderer *renderer, SDL_Texture *texture) {
  static FieldScreen screen;
  Uint64 frequency = SDL_GetPerformanceFrequency();
  Uint64 next = SDL_GetPerformanceCounter();
  bool inBattle = false;
  FieldControls controls = {0};
  for(;;) {
    SDL_Event event;
    while(SDL_PollEvent(&event)) {
      if(event.type == SDL_QUIT) return true;
      if(event.type == SDL_KEYUP && (event.key.keysym.sym == SDLK_LSHIFT ||
                                     event.key.keysym.sym == SDLK_RSHIFT)) controls.flight.slow = true;
      if(event.type != SDL_KEYDOWN || event.key.repeat) continue;
      switch(event.key.keysym.sym) {
        case SDLK_ESCAPE: return true;
        case SDLK_SPACE: case SDLK_RETURN: case SDLK_z: controls.interact = true; break;
        case SDLK_BACKSPACE: case SDLK_x: controls.leave = controls.flight.stop = true; break;
        case SDLK_c: controls.cards = true; break;
        case SDLK_a: controls.autoFight = true; break;
        case SDLK_r: controls.escape = true; break;
        case SDLK_f: controls.toggleFlight = true; break;
        case SDLK_LSHIFT: case SDLK_RSHIFT: controls.flight.boost = true; break;
      }
    }
    Uint64 now = SDL_GetPerformanceCounter();
    if(now < next) {
      SDL_Delay(1);
      continue;
    }
    if(now-next > frequency/4) next = now;
    next += frequency/60;
    const Uint8 *keys = SDL_GetKeyboardState(NULL);
    controls.directions = chase_directions(keys[SDL_SCANCODE_RIGHT], keys[SDL_SCANCODE_LEFT],
                                          keys[SDL_SCANCODE_DOWN], keys[SDL_SCANCODE_UP]);
    controls.direction = direction_pressed(keys[SDL_SCANCODE_RIGHT], keys[SDL_SCANCODE_LEFT],
                                    keys[SDL_SCANCODE_DOWN], keys[SDL_SCANCODE_UP]);
    if(!step_field_game(game, controls) || !render_field_game(game, screen)) {
      fprintf(stderr, "Field update failed in building %d at frame %u\n", game->building, game->tick);
      return false;
    }
    controls = (FieldControls){0};
    if(inBattle != (game->battle.encounter.phase != NO_BATTLE)) {
      inBattle = !inBattle;
      SDL_SetWindowTitle(window, inBattle ?
        "Battle  |  Arrows select   Z confirm   X back   C cards   A auto   R run" : fieldTitle);
    }
    if(SDL_UpdateTexture(texture, NULL, screen, sizeof screen[0]) ||
       SDL_RenderClear(renderer) || SDL_RenderCopy(renderer, texture, NULL, NULL)) return false;
    SDL_RenderPresent(renderer);
  }
}

int main(int argc, char **argv) {
  /* The previous command accepted a ROM path. Old launchers can
   * still pass it, but the field player opens no cartridge file. */
  if(argc > 2) {
    fprintf(stderr, "Usage: %s\n", argv[0]);
    return 1;
  }
  static FieldGame game;
  if(!start_field_game(&game)) {
    fprintf(stderr, "Cannot initialize field data\n");
    return 1;
  }
  SDL_SetMainReady();
  SDL_Window *window = NULL;
  SDL_Renderer *renderer = NULL;
  SDL_Texture *texture = NULL;
  if(!SDL_Init(SDL_INIT_VIDEO)) {
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "nearest");
    window = SDL_CreateWindow(fieldTitle,
      SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, FIELD_WIDTH*3, FIELD_HEIGHT*3,
      SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
    if(window) renderer = SDL_CreateRenderer(window, -1, 0);
    if(renderer && !SDL_RenderSetLogicalSize(renderer, FIELD_WIDTH, FIELD_HEIGHT))
      texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGB24, SDL_TEXTUREACCESS_STREAMING,
                                  FIELD_WIDTH, FIELD_HEIGHT);
  }
  bool ok = texture && play(&game, window, renderer, texture);
  if(!ok) fprintf(stderr, "Field player stopped. %s\n", SDL_GetError());
  if(texture) SDL_DestroyTexture(texture);
  if(renderer) SDL_DestroyRenderer(renderer);
  if(window) SDL_DestroyWindow(window);
  SDL_Quit();
  return ok ? 0 : 1;
}
