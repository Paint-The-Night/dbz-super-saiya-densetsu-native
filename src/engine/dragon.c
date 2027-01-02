#include "dragon.h"
#include "battle_screen.h"
#include "graphics.h"
#include "dragon_art.inc"
#include <string.h>

#define COUNT(a) (sizeof(a)/sizeof *(a))
const unsigned dragonRows[] = {COUNT(shenronBody),COUNT(island),COUNT(porungaBody),COUNT(namek)};

bool load_dragon_tiles(Dragon dragon, SpriteTile body[PORUNGA_TILES], SpriteTile faces[DRAGON_FACES]) {
  if(!load_strips(faces,DRAGON_FACES,16,facesArt,COUNT(facesArt))) return false;
  if(dragon == PORUNGA) return load_strips(body,PORUNGA_TILES,16,porungaArt,COUNT(porungaArt));
  return dragon == SHENRON && load_strips(body,SHENRON_TILES,16,shenronArt,COUNT(shenronArt));
}

static void paint_tile(uint8_t screen[][256][3], SpriteTile tile, const uint16_t *colors,
                       int x, int y, bool mirror) {
  for(int row = 0; row < 8; row++) {
    if((unsigned)(y+row) >= 224) continue;
    for(int col = 0; col < 8; col++) {
      unsigned ink = tile[row][mirror ? 7-col : col];
      if(ink && (unsigned)(x+col) < 256) color_pixel(screen[y+row][x+col],colors[ink]);
    }
  }
}

static void paint_layer(uint8_t screen[][256][3], SpriteTile *tiles, const uint16_t *colors,
                        unsigned layer, int scroll) {
  for(unsigned i = 0; i < dragonRows[layer]; i++) {
    const DragonRow *row = &dragonMaps[layer][i];
    for(unsigned j = 0; j < row->count; j++) {
      unsigned cell = row->tiles[j];
      paint_tile(screen,tiles[cell&1023],colors+16*((cell>>10)&7),
                 8*(row->x+j)-4,8*row->y-scroll,cell&0x4000);
    }
  }
}

static void paint_pose(uint8_t screen[][256][3], SpriteTile *faces, const uint16_t *colors,
                       unsigned pose, int x, int y) {
  const DragonPose *frame = &dragonPoses[pose];
  for(unsigned i = frame->count; i > 0; i--) {
    DragonPart part = frame->parts[i-1];
    paint_tile(screen,faces[part.tile],colors,x+part.x,y+part.y+1,part.mirror);
  }
}

/* The body and scenery scroll separately. The face and horns are
 * sprites, so they can extend over the frame around the picture. */
bool draw_dragon(uint8_t screen[][256][3], const TextFont *font, Dragon dragon, unsigned tick) {
  SpriteTile body[PORUNGA_TILES], faces[DRAGON_FACES];
  if(!load_dragon_tiles(dragon,body,faces)) return false;
  TextPage frame = {0};
  if(!draw_window(&frame,3,2,13,26,true)) return false;
  bool namekScene = dragon == PORUNGA;
  uint16_t colors[48];
  memcpy(colors,namekScene ? porungaColors : shenronColors,sizeof colors);
  unsigned phase = tick/16%4;
  static const int sway[] = {-5,-6,-5,-4};
  int scroll = namekScene ? 10 : sway[phase];
  if(namekScene) {
    static const uint16_t glow[] = {0x7fff,0x7fff,0x7fff,0x7fff,0x6fff,0x5fff,0x4fff,0x3fff};
    colors[13] = glow[tick%8];
  }
  paint_layer(screen,body,colors,2*dragon+1,4);
  paint_layer(screen,body,colors,2*dragon,scroll);
  for(unsigned y = 1; y < 224; y++) {
    uint8_t pixels[256];
    draw_text_row(pixels,font,&frame,y);
    /* The border tiles curve inward at the four corners. */
    unsigned left = 29, right = 123;
    if(y < 21 || y >= 219) left = right = 0;
    else if(y < 24) { left = 32-(y-21); right = y == 23 ? 122 : 120; }
    else if(y >= 216) { left = y == 216 ? 31 : 32; right = y == 216 ? 121 : 120; }
    for(unsigned x = 0; x < 128; x++) {
      if(y < 16 || x < 24) color_pixel(screen[y][x],text_colors[7][3]);
      else if(x < left || x >= right) color_pixel(screen[y][x],text_colors[2][pixels[x]]);
    }
  }
  if(namekScene) {
    const uint16_t *palette = faceColors+16;
    paint_pose(screen,faces,palette,CROWN,76,22);
    paint_pose(screen,faces,palette,LEFT_HORN,28,46);
    paint_pose(screen,faces,palette,RIGHT_HORN,124,46);
    paint_pose(screen,faces,palette,phase&1 ? JAW_A : JAW_B,76,46);
  } else {
    if(tick&1) paint_pose(screen,faces,faceColors,ISLAND_FLASH,76,196);
    paint_pose(screen,faces,faceColors,phase&1 ? WHISKERS_A : WHISKERS_B,76,56-scroll);
  }
  return true;
}
