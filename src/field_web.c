#include "field_audio.h"
#include <string.h>
#include "engine/ending.h"

/* WebAssembly entry points. The browser supplies one button sample
 * per update and copies RGBA pixels directly into an ImageData. */
static FieldGame game;
static Battery battery;
static FieldAudio audio;
static bool audioReady;

static void reset_audio(void) {
  memset(&audio,0,sizeof audio);
  audioReady = false;
}
static FieldScreen screen;
static uint8_t pixels[FIELD_HEIGHT][FIELD_WIDTH][4];

enum {
  UP = 1, DOWN = 2, LEFT = 4, RIGHT = 8, CONFIRM = 16, CANCEL = 32,
  CARDS = 64, FLIGHT = 128, AUTO = 256, ESCAPE = 512, BOOST = 1024, MENU = 2048
};

uint8_t *field_draw(void) {
  if(!render_field_game(&game, screen)) return NULL;
  for(unsigned y = 0; y < FIELD_HEIGHT; y++)
    for(unsigned x = 0; x < FIELD_WIDTH; x++) {
      for(unsigned i = 0; i < 3; i++) pixels[y][x][i] = screen[y][x][i];
      pixels[y][x][3] = 255;
    }
  return &pixels[0][0][0];
}

int field_title(void) {
  reset_audio();
  return start_title(&game);
}

int field_start(void) {
  reset_audio();
  return start_field_game(&game);
}

int field_step(unsigned held, unsigned pressed, unsigned released) {
  unsigned direction = held | pressed;
  FieldControls input = {
    .directions=chase_directions(direction & RIGHT, direction & LEFT, direction & DOWN, direction & UP),
    .direction=direction_pressed(direction & RIGHT, direction & LEFT, direction & DOWN, direction & UP),
    .interact=pressed & CONFIRM, .leave=pressed & CANCEL, .cards=pressed & CARDS, .menu=pressed & MENU,
    .toggleFlight=pressed & FLIGHT, .inspectEnemies=held & FLIGHT, .autoFight=pressed & AUTO, .escape=pressed & ESCAPE,
    .flight={.stop=pressed & CANCEL,.boost=pressed & BOOST,.slow=released & BOOST}
  };
  if(game.opening == TITLE_SCREEN && !game.loadMenu.active && !game.titleMenu.active) {
    if(input.menu) open_load_menu(&game,&battery);
    if(input.menu || (input.interact && offer_continue(&game,&battery)))
      input = (FieldControls){.direction=FACE_NONE};
  }
  bool selecting = game.loadMenu.active;
  if(!step_field_game(&game,input)) return false;
  if(selecting && game.opening == PLAYING) reset_audio();
  mix_field_audio(&audio,&game);
  audioReady = true;
  /* Zero signals failure, one a normal frame, and 2..4 a save request. */
  return 1+game.saveRequest;
}

const int16_t *field_audio(void) {
  if(!audioReady) return NULL;
  audioReady = false;
  return audio.pcm[0];
}

unsigned field_audio_frames(void) { return audio.frames; }

unsigned field_location(void) {
  if(game.titleMenu.active) return 211;
  if(game.loadMenu.delay) return 210;
  if(game.loadMenu.active) return game.loadMenu.confirming ? 209 : 208;
  if(game.talk.visible && game.talk.prompt == TRAIN_EXERCISE) {
    if(game.talk.exercise.stage == KI_TOO_LOW) return 217;
    if(game.talk.kiPage < KI_CHARGE) return 213;
    if(game.talk.kiPage == KI_CHARGE) return 214;
    return game.talk.kiPage < KI_RESULT ? 216 : 215;
  }
  if(game.opening == GAME_OVER) return 212;
  if(game.opening == TITLE_RECAP) return 207;
  if(game.opening == CLOUD_FLIGHT) return 206;
  if(game.opening) return game.opening == TITLE_SCREEN ? 204 : 205;
  if(game.ending) return game.endingTick >= ending_duration(game.endingCast) ? 203 : 201;
  if(game.pursuit.active) return 10;
  if(game.event.active && game.event.cursor.event == 46 &&
     (game.event.intro.active || game.battle.encounter.phase == NO_BATTLE)) return 186;
  if(game.chapter.active && game.chapter.index == 23) return 4;
  if(game.event.active && game.event.cursor.event == 64 && game.event.intro.active) return 200;
  if(game.event.active && game.event.cursor.event == 63 &&
     (game.event.intro.active || game.battle.encounter.phase == NO_BATTLE)) return 200;
  if(game.event.intro.active && game.objects.map == 5) return 8;
  if(game.event.intro.active) return game.event.cursor.event == 10 ? 4 : 3;
  if(game.battle.encounter.phase != NO_BATTLE) return gravity_group(game.battle.encounter.group) ? 7 : 1;
  if(game.building >= 0) return 16 + game.building;
  if(game.objects.map == 2) return 2;
  if(game.chapter.active) return 4;
  if(game.objects.map == 1) return 15;
  if(game.objects.map == 11) {
    if(game.flags[3]&8) return 185;
    return game.flags[0]&8 ? 184 : 176;
  }
  if(game.objects.map == 17) return game.flags[3]&4 ? 194 : 193;
  if(game.objects.map == 24) {
    if(game.flags[1]&1) return 202;
    if(game.flags[2]&32) return 199;
    if((game.flags[2]&3) == 3 || (game.flags[0]&4)) return 198;
    return 197;
  }
  if(game.objects.map == 22) return game.look.overridePlayer ? 196 : 195;
  if(game.objects.map == 16) {
    if(game.flags[4]&4) return 192;
    return game.flags[3]&128 ? 191 : 187;
  }
  if(game.flags[0]&4) {
    if(game.objects.map == 19) return 188;
    if(game.objects.map == 15) return 189;
    if(game.objects.map == 12) return 190;
  }
  if(game.objects.map == 12) return 177;
  if(game.objects.map == 13) return 178;
  if(game.objects.map >= 35 && game.objects.map <= 41) return 179;
  if(game.objects.map == 15) return game.flags[0]&8 ? 182 : 180;
  if(game.objects.map == 34) return 181;
  if(game.objects.map == 19) return 183;
  if(game.objects.map == 7) return 6;
  if(game.objects.map == 5) return 8;
  if(game.objects.map == 10) return game.flags[0]&1 ? 12 : 11;
  if(game.objects.map == 9) {
    if((game.flags[0]&0x89) == 0x89 && (game.flags[3]&0x28) == 0x28) return 14;
    return (game.flags[0]&129) == 128 ? 13 : 9;
  }
  return game.objects.map == 3 ? 5 : 0;
}

/* The browser owns persistence. Refresh the battery before each action
 * so that a second tab cannot silently revert the other slots. */
uint8_t *field_battery(void) { return battery.bytes; }
void field_save_finished(int success) { finish_field_save(&game,success != 0); }
int field_save(unsigned slot) { return save_field(&game,&battery,slot); }
int field_load(unsigned slot) {
  if(!load_field(&game,&battery,slot)) return false;
  reset_audio();
  return true;
}
unsigned field_selection(void) { return game.loadMenu.slot; }
int field_slot(unsigned slot) { return read_save(&battery,slot,NULL); }
