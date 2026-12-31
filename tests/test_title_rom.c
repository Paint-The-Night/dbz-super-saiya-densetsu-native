/* Compare the title choice, slot list and party confirmation to Rev 1. */
#include "field_game.h"
#include "rom.h"
#include "snes.h"
#include <stdio.h>
#include <stdlib.h>

#define CHECK(expr) do { if(!(expr)) { fprintf(stderr,"line %d: %s\n",__LINE__,#expr); exit(1); } } while(0)

int main(int argc, char **argv) {
  size_t size;
  CHECK(argc == 2);
  uint8_t *rom = dbz_read_rom(argv[1],&size);
  Snes *snes = snes_init();
  CHECK(rom && snes && snes_loadRom(snes,rom,size));
  free(rom);
  static FieldGame game;
  static FieldScreen screen;
  static uint8_t pixels[512*480*4];
  Battery battery = {0};
  CHECK(start_field_game(&game) && save_field(&game,&battery,2));
  CHECK(snes_loadBattery(snes,battery.bytes,sizeof battery));
  CHECK(start_title(&game));
  FieldControls ok = {.direction=FACE_NONE,.interact=true}, idle = {.direction=FACE_NONE};
  CHECK(step_field_game(&game,ok));
  /* Start skips Nimbus. The cartridge processes the next Start 186
   * title ticks later, then uploads the new tile map during vblank. */
  for(unsigned i = 0; i < 186; i++) CHECK(step_field_game(&game,idle));
  CHECK(offer_continue(&game,&battery) && game.titleMenu.active);
  /* Continue, wrap upward to slot three, inspect its party. The
   * corresponding C inputs follow the visible cartridge updates. */
  for(unsigned frame = 0; frame <= 960; frame++) {
    snes_setButtonState(snes,1,3,frame == 320 || frame == 540 || frame == 601);
    snes_setButtonState(snes,1,7,frame == 580);
    snes_setButtonState(snes,1,4,frame == 690);
    snes_setButtonState(snes,1,5,frame == 900 || frame == 930);
    snes_setButtonState(snes,1,8,frame == 720);
    snes_runFrame(snes);
    int16_t samples[2*534];
    snes_setSamples(snes,samples,533);
    if(frame < 542) continue;
    if(frame > 542) {
      FieldControls key = frame == 581 ? (FieldControls){.direction=FACE_RIGHT} : idle;
      if(frame == 602 || frame == 721) key = ok;
      if(frame == 691) key.direction = FACE_UP;
      if(frame == 901 || frame == 931) key.direction = FACE_DOWN;
      CHECK(step_field_game(&game,key));
    }
    CHECK(render_field_game(&game,screen));
    snes_setPixels(snes,pixels);
    for(unsigned y = 0; y < FIELD_HEIGHT; y++)
      for(unsigned x = 0; x < FIELD_WIDTH; x++) {
        const uint8_t *p = pixels+8*(512*y+x);
        for(unsigned c = 0; c < 3; c++) {
          if(screen[y][x][c] != p[3-c]) {
            fprintf(stderr,"Frame %u at (%u,%u), channel %u: C %u, ROM %u\n",
                    frame,x,y,c,screen[y][x][c],p[3-c]);
            return 1;
          }
        }
      }
  }
  CHECK(step_field_game(&game,ok) && game.opening == PLAYING);
  snes_free(snes);
  puts("Matched 419 full frames from Continue through the load confirmation.");
  return 0;
}
