#include "field_audio.h"
#include <SDL.h>
#include <stdio.h>
#include <errno.h>
#include <string.h>

static const char openingTitle[] =
  "Super Saiya Densetsu  |  Z advance   X skip   M load menu at title   1–3 slot   F9 load";
static const char fieldTitle[] =
  "Earth  |  Arrows move   Z talk / enter   M menu   A stats   C cards   F fly / land   1–3 slot   F5 save   F9 load";

typedef enum { READ_SLOT, WRITE_SLOT, LIST_SLOTS, CHECK_TITLE } SlotAction;

static const char *access_slot(FieldGame *game, unsigned slot, SlotAction action, bool *success) {
  char *directory = SDL_GetPrefPath("Paint-The-Night","dbz-field");
  if(!directory) return "Cannot open save directory";
  char path[4096], temp[4096];
  int length = snprintf(path,sizeof path,"%sfield-v1.sav",directory);
  SDL_free(directory);
  if(length < 0 || (size_t)length+5 > sizeof path) return "Save path too long";
  memcpy(temp,path,length);
  memcpy(temp+length,".tmp",5);

  Battery battery = {0};
  FILE *file = fopen(path,"rb");
  if(file) {
    bool valid = fread(&battery,1,sizeof battery,file) == sizeof battery &&
                 fgetc(file) == EOF && !ferror(file);
    fclose(file);
    if(!valid) return "Cannot read save file";
  } else if(errno != ENOENT) return "Cannot open save file";

  if(action == CHECK_TITLE) {
    *success = offer_continue(game,&battery);
    return "Left/Right select   Z confirm   X back";
  }
  if(action == LIST_SLOTS) {
    open_load_menu(game,&battery);
    *success = true;
    return "Up/Down select   Z confirm   X back";
  }
  SaveStatus status = read_save(&battery,slot,NULL);
  if(action == READ_SLOT) {
    if(status == SAVE_ABSENT) return "Empty";
    if(!load_field(game,&battery,slot)) return "Cannot load this slot";
    *success = true;
    return status == SAVE_BACKUP ? "Restored from backup" : "Loaded";
  }
  if(!save_field(game,&battery,slot)) return "Finish the action and save outdoors";
  file = fopen(temp,"wb");
  if(!file) return "Cannot create save file";
  bool written = fwrite(&battery,1,sizeof battery,file) == sizeof battery;
  if(fclose(file) || !written || rename(temp,path)) {
    remove(temp);
    return "Save failed";
  }
  *success = true;
  return "Saved";
}

static bool play(FieldGame *game, SDL_AudioDeviceID audio, SDL_Window *window, SDL_Renderer *renderer, SDL_Texture *texture) {
  static FieldScreen screen;
  static FieldAudio mix;
  Uint64 frequency = SDL_GetPerformanceFrequency();
  Uint64 next = SDL_GetPerformanceCounter();
  bool inBattle = false, opening = game->opening != PLAYING;
  unsigned slot = 0;
  Uint32 noticeUntil = 0;
  FieldControls controls = {0};
  for(;;) {
    SDL_Event event;
    while(SDL_PollEvent(&event)) {
      if(event.type == SDL_QUIT) return true;
      if(event.type == SDL_KEYUP && (event.key.keysym.sym == SDLK_LSHIFT ||
                                     event.key.keysym.sym == SDLK_RSHIFT)) controls.flight.slow = true;
      if(event.type != SDL_KEYDOWN || event.key.repeat) continue;
      SDL_Keycode key = event.key.keysym.sym;
      if((key >= SDLK_1 && key <= SDLK_3) || key == SDLK_F5 || key == SDLK_F9) {
        const char *message = "F5 save / F9 load";
        if(key >= SDLK_1 && key <= SDLK_3) slot = key-SDLK_1;
        else {
          bool success = false;
          message = access_slot(game,slot,key == SDLK_F5 ? WRITE_SLOT : READ_SLOT,&success);
          if(audio && success && key == SDLK_F9) {
            SDL_ClearQueuedAudio(audio);
            memset(&mix,0,sizeof mix);
          }
          controls = (FieldControls){0};
          opening = game->opening != PLAYING;
          inBattle = game->battle.encounter.phase != NO_BATTLE;
        }
        char title[128];
        snprintf(title,sizeof title,"Slot %u  |  %s",slot+1,message);
        SDL_SetWindowTitle(window,title);
        noticeUntil = SDL_GetTicks()+3500;
        continue;
      }
      switch(key) {
        case SDLK_ESCAPE: return true;
        case SDLK_SPACE: case SDLK_RETURN: case SDLK_z: controls.interact = true; break;
        case SDLK_BACKSPACE: case SDLK_x: controls.leave = controls.flight.stop = true; break;
        case SDLK_m: controls.menu = true; break;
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
    controls.inspectEnemies = keys[SDL_SCANCODE_F];
    controls.directions = chase_directions(keys[SDL_SCANCODE_RIGHT], keys[SDL_SCANCODE_LEFT],
                                          keys[SDL_SCANCODE_DOWN], keys[SDL_SCANCODE_UP]);
    controls.direction = direction_pressed(keys[SDL_SCANCODE_RIGHT], keys[SDL_SCANCODE_LEFT],
                                    keys[SDL_SCANCODE_DOWN], keys[SDL_SCANCODE_UP]);
    if((controls.menu || controls.interact) && game->opening == TITLE_SCREEN &&
       !game->loadMenu.active && !game->titleMenu.active) {
      bool handled = false;
      const char *message = access_slot(game,slot,controls.menu ? LIST_SLOTS : CHECK_TITLE,&handled);
      if(handled || controls.menu) {
        SDL_SetWindowTitle(window,message);
        noticeUntil = SDL_GetTicks()+3500;
        controls = (FieldControls){.direction=FACE_NONE};
      }
    }
    bool selecting = game->loadMenu.active;
    unsigned selected = game->loadMenu.slot;
    if(!step_field_game(game, controls)) {
      fprintf(stderr, "Field update failed in building %d at frame %u\n", game->building, game->tick);
      return false;
    }
    if(selecting && game->opening == PLAYING) {
      slot = selected;
      if(audio) SDL_ClearQueuedAudio(audio);
      memset(&mix,0,sizeof mix);
    }
    if(game->saveRequest) {
      slot = game->saveRequest-1;
      bool success = false;
      const char *message = access_slot(game,slot,WRITE_SLOT,&success);
      finish_field_save(game,success);
      char title[128];
      snprintf(title,sizeof title,"Slot %u  |  %s",slot+1,message);
      SDL_SetWindowTitle(window,title);
      noticeUntil = SDL_GetTicks()+3500;
    }
    if(!render_field_game(game, screen)) return false;
    if(audio) {
      mix_field_audio(&mix,game);
      /* Buffer two ticks on startup or after an underrun. Bound
       * latency when the system audio clock runs behind the game. */
      unsigned queued = SDL_GetQueuedAudioSize(audio);
      if(!queued) {
        static const int16_t silence[2*AUDIO_BLOCK][2] = {{0}};
        SDL_QueueAudio(audio,silence,sizeof silence);
      }
      if(queued < 6*AUDIO_BLOCK*sizeof mix.pcm[0])
        SDL_QueueAudio(audio,mix.pcm,mix.frames*sizeof mix.pcm[0]);
    }
    controls = (FieldControls){0};
    if((noticeUntil && SDL_TICKS_PASSED(SDL_GetTicks(),noticeUntil)) ||
       opening != (game->opening != PLAYING) || inBattle != (game->battle.encounter.phase != NO_BATTLE)) {
      noticeUntil = 0;
      inBattle = game->battle.encounter.phase != NO_BATTLE;
      opening = game->opening != PLAYING;
      SDL_SetWindowTitle(window, opening ? openingTitle : inBattle ?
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
  if(!start_title(&game)) {
    fprintf(stderr, "Cannot initialize field data\n");
    return 1;
  }
  SDL_SetMainReady();
  SDL_Window *window = NULL;
  SDL_Renderer *renderer = NULL;
  SDL_Texture *texture = NULL;
  if(!SDL_Init(SDL_INIT_VIDEO)) {
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "nearest");
    window = SDL_CreateWindow(openingTitle,
      SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, FIELD_WIDTH*3, FIELD_HEIGHT*3,
      SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
    if(window) renderer = SDL_CreateRenderer(window, -1, 0);
    if(renderer && !SDL_RenderSetLogicalSize(renderer, FIELD_WIDTH, FIELD_HEIGHT))
      texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGB24, SDL_TEXTUREACCESS_STREAMING,
                                  FIELD_WIDTH, FIELD_HEIGHT);
  }
  SDL_AudioDeviceID audio = 0;
  if(texture && SDL_InitSubSystem(SDL_INIT_AUDIO) == 0) {
    SDL_AudioSpec spec = {.freq=SOUND_RATE,.format=AUDIO_S16SYS,.channels=2,.samples=512};
    audio = SDL_OpenAudioDevice(NULL,0,&spec,NULL,0);
    if(audio) SDL_PauseAudioDevice(audio,0);
  }
  bool ok = texture && play(&game, audio, window, renderer, texture);
  if(audio) SDL_CloseAudioDevice(audio);
  if(!ok) fprintf(stderr, "Field player stopped. %s\n", SDL_GetError());
  if(texture) SDL_DestroyTexture(texture);
  if(renderer) SDL_DestroyRenderer(renderer);
  if(window) SDL_DestroyWindow(window);
  SDL_Quit();
  return ok ? 0 : 1;
}
