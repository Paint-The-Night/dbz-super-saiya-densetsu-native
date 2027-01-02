#include "dragon.h"
#include "battle_screen.h"
#include "graphics.h"
#include "chase.h"
#include "dragon_art.inc"
#include <string.h>

#define COUNT(a) (sizeof(a)/sizeof *(a))
const unsigned dragonRows[] = {COUNT(shenronBody),COUNT(island),COUNT(porungaBody),COUNT(namek),
                               COUNT(earthBeam),COUNT(lightTunnel),COUNT(namekBeam)};

/* Positions in the dragon picture before the scene scroll is applied.
 * The cartridge submits these in front-to-back order. */
const DragonAttachment porungaHorns[3] = {
  {RIGHT_HORN,128,56}, {LEFT_HORN,32,56}, {CROWN,80,32}
};

bool load_dragon_tiles(Dragon dragon, SpriteTile body[PORUNGA_TILES], SpriteTile faces[DRAGON_FACES]) {
  if(!load_strips(faces,DRAGON_FACES,16,facesArt,COUNT(facesArt))) return false;
  if(dragon == PORUNGA) return load_strips(body,PORUNGA_TILES,16,porungaArt,COUNT(porungaArt));
  return dragon == SHENRON && load_strips(body,SHENRON_TILES,16,shenronArt,COUNT(shenronArt));
}

static void paint_tile(uint8_t screen[][256][3], SpriteTile tile, const uint16_t *colors,
                       int x, int y, bool mirror) {
  for(int row = 0; row < 8; row++) {
    if(y+row < 1 || y+row >= 224) continue;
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
                 8*(int)(row->x+j)-4,8*row->y-scroll,cell&0x4000);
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

bool load_summon_tiles(SpriteTile tiles[SUMMON_TILES]) {
  return load_strips(tiles,SUMMON_TILES,16,summonArt,COUNT(summonArt));
}

static uint16_t shade(uint16_t color, int amount, bool blue) {
  unsigned result = 0;
  for(unsigned channel = 0; channel < 15; channel += 5) {
    int value = ((color>>channel)&31)+amount;
    if(value < 0) value = 0;
    if(value > 31 || (blue && channel == 10)) value = 31;
    result |= value<<channel;
  }
  return result;
}

/* The beam closes one sixteenth of the remaining distance per frame.
 * Retain fractional pixels between steps, then bob around the target. */
static int beam_position(unsigned age) {
  int y = 312*16;
  for(unsigned i = 0; i < age; i++) {
    if(y/16 == 512) {
      static const int bob[] = {0,-1,0,1};
      return bob[((age-i+1)/8)%4];
    }
    y += 512-y/16;
  }
  return y/16-512;
}

/* Frame offsets from the first appearance of the light column. */
enum {
  FLASH_START = 155, BLACKOUT = FLASH_START+64, HORNS_START = BLACKOUT+2,
  HORNS_SETTLED = HORNS_START+30, REVEAL = HORNS_SETTLED+3, FULL_COLOR = REVEAL+30
};

static bool paint_beam(uint8_t screen[][256][3], Dragon dragon, unsigned age, unsigned tick) {
  SpriteTile tiles[SUMMON_TILES];
  if(!load_summon_tiles(tiles)) return false;
  uint16_t colors[16];
  memcpy(colors,summonColors,sizeof colors);
  if(age < FLASH_START) {
    /* Rotate on the global four-frame clock, independent of the
     * button press that started the summoning. */
    unsigned rotations = (age+((tick-age)&3))/4;
    for(unsigned i = 0; i < 3; i++) colors[1+i] = summonColors[1+(i+2*rotations)%3];
  } else {
    unsigned phase = (age-FLASH_START)%16;
    int light = phase < 8 ? phase*4 : 31-(phase-8)*4;
    for(unsigned i = 1; i < 16; i++)
      colors[i] = shade(age < FLASH_START+8 ? colors[i] : 0,light,phase > 0 && phase < 8);
  }
  /* The streaks repeat every 256 pixels and stop moving at the flash. */
  unsigned elapsed = age < FLASH_START ? age : FLASH_START;
  int scroll = -(int)(16*elapsed%256);
  paint_layer(screen,tiles,colors,LIGHT_TUNNEL,scroll);
  paint_layer(screen,tiles,colors,LIGHT_TUNNEL,scroll+256);
  if(age < FLASH_START)
    paint_layer(screen,tiles,colors,dragon == SHENRON ? EARTH_BEAM : NAMEK_BEAM,beam_position(age));
  return true;
}

static bool paint_sky(uint8_t screen[][256][3], Dragon dragon, unsigned age) {
  if(age >= 31) return true;
  SpriteTile sky[SKY_TILES];
  if(!load_sky_tiles(sky)) return false;
  const uint16_t *source = dragon == SHENRON ? sky_colors[0] : villageColors;
  uint16_t colors[16];
  for(unsigned i = 0; i < 16; i++) colors[i] = shade(source[i],-(int)age,false);
  for(unsigned y = 0; y < 22; y++)
    for(unsigned x = 2; x < 18; x++) {
      SkyCell cell = sky_map[y][x];
      unsigned tile = dragon == SHENRON ? cell.tile : villageSky[y][x]&1023;
      paint_tile(screen,sky[tile],colors,8*x-16,8*y+20,cell.mirror);
    }
  return true;
}

/* The body and scenery scroll separately. The face and horns are
 * sprites, so they can extend over the frame around the picture. */
bool draw_dragon(uint8_t screen[][256][3], const TextFont *font, Dragon dragon, unsigned tick, unsigned age) {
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
    /* The target alternates every four ticks. Blue snaps to white
     * on the first tick, then fades back toward the body palette. */
    unsigned fadeTicks = tick&4 ? 1+(tick&3) : 0;
    colors[13] = scene_color(0x7fff,porungaColors[13],4*fadeTicks);
  }
  unsigned beam = age < NIGHTFALL_FRAMES ? 0 : age-NIGHTFALL_FRAMES;
  int fade = beam < REVEAL ? 31 : beam < FULL_COLOR ? FULL_COLOR-beam : 0;
  /* Backgrounds fade by subtraction. The sprite palette instead raises
   * red and green one step at a time and sets blue immediately. */
  uint16_t face[16];
  unsigned step = beam < REVEAL ? 0 : 31-fade;
  for(unsigned i = 0; i < 16; i++)
    face[i] = scene_color(0,faceColors[16*dragon+i],step);
  if(age < NIGHTFALL_FRAMES) {
    if(!paint_sky(screen,dragon,age)) return false;
    if(namekScene) colors[31] = shade(villageColors[1],-(int)age,false);
    paint_layer(screen,body,colors,2*dragon+1,4);
  } else if(beam < BLACKOUT) {
    if(!paint_beam(screen,dragon,beam,tick)) return false;
  } else if(beam >= REVEAL) {
    for(unsigned i = 0; i < 48; i++) colors[i] = shade(colors[i],-fade,false);
    paint_layer(screen,body,colors,2*dragon+1,4);
    paint_layer(screen,body,colors,2*dragon,scroll);
  }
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
  if(beam < HORNS_START) return true;
  if(namekScene) {
    int rise = beam < HORNS_SETTLED ? HORNS_SETTLED-beam : 0;
    for(unsigned i = COUNT(porungaHorns); i > 0; i--) {
      DragonAttachment part = porungaHorns[i-1];
      paint_pose(screen,faces,face,part.pose,part.x-4,part.y-scroll+rise);
    }
    paint_pose(screen,faces,face,phase&1 ? JAW_A : JAW_B,76,46);
  } else {
    if(tick&1) paint_pose(screen,faces,face,ISLAND_FLASH,76,196);
    paint_pose(screen,faces,face,phase&1 ? WHISKERS_A : WHISKERS_B,76,56-scroll);
  }
  return true;
}
