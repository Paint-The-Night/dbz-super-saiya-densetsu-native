#include "transformation.h"
#include "graphics.h"
#include "dragon.h"
#define COUNT(a) (sizeof(a)/sizeof *(a))
#include "frieza_art.inc"

/* Each change alternates briefly with its predecessor. One step
 * lasts four frames. The last two entries share the finished pose. */
const uint8_t formSteps[FORM_STEPS] = {
  0,0,0,0,1,0,1,2,1,2,2,2,2,2,2,2,
  2,2,2,2,3,2,3,4,3,4,3,4,4,4,4,4,
  4,4,4,4,4,4,4,4,5,4,5,6,5,6,7,6,
  7,6,7,7,7,7,7,7
};
const uint8_t formSounds[FORM_STEPS] = {
  [4]=14,[7]=14,[10]=128,[20]=14,[23]=14,[26]=14,[29]=128,
  [41]=14,[44]=14,[47]=14,[51]=128
};
enum {
  LEFT_FOOT, LEFT_RAISED, RIGHT_FOOT, RIGHT_RAISED, TAIL,
  HEAD, HEAD_GROWING, HEAD_LONG, HEAD_FINAL,
  LEFT, LEFT_GROWING, LEFT_EXPANDED, RIGHT, RIGHT_GROWING, RIGHT_EXPANDED,
  HORN, BUD, FORM_RIGHT_HORN, RIGHT_BUD, FORM_LEFT_HORN, LEFT_BUD
};
const bool formFlash[8] = {[3]=true,[5]=true};
const uint8_t footCycle[8] = {LEFT_FOOT,LEFT_RAISED,LEFT_FOOT,LEFT_RAISED,LEFT_FOOT,LEFT_FOOT,LEFT_FOOT,LEFT_FOOT};
const FormStage formStages[FORM_STAGES] = {
  {3,{HEAD,LEFT,RIGHT}},
  {6,{HEAD,LEFT,RIGHT,BUD,RIGHT_BUD,LEFT_BUD}},
  {6,{HEAD,LEFT,RIGHT,HORN,FORM_RIGHT_HORN,FORM_LEFT_HORN}},
  {6,{HEAD,LEFT_GROWING,RIGHT_GROWING,HORN,FORM_RIGHT_HORN,FORM_LEFT_HORN}},
  {6,{HEAD,LEFT_EXPANDED,RIGHT_EXPANDED,HORN,FORM_RIGHT_HORN,FORM_LEFT_HORN}},
  {6,{HEAD_GROWING,LEFT_EXPANDED,RIGHT_EXPANDED,HORN,FORM_RIGHT_HORN,FORM_LEFT_HORN}},
  {6,{HEAD_LONG,LEFT_EXPANDED,RIGHT_EXPANDED,HORN,FORM_RIGHT_HORN,FORM_LEFT_HORN}},
  {6,{HEAD_FINAL,LEFT_EXPANDED,RIGHT_EXPANDED,HORN,FORM_RIGHT_HORN,FORM_LEFT_HORN}}
};

bool load_transformation_tiles(SpriteTile *body, SpriteTile *parts) {
  return load_strips(body,FORM_BODY_TILES,16,bodyArt,COUNT(bodyArt)) &&
         load_strips(parts,FORM_PART_TILES,16,piecesArt,COUNT(piecesArt));
}

static void draw_group(uint8_t screen[][256][3], SpriteTile *parts, unsigned id, uint8_t bodyInk[][256]) {
  const FormGroup *group = &formGroups[id];
  unsigned size = group->large ? 2 : 1;
  for(unsigned i = group->count; i; i--) {
    FormPiece p = group->pieces[i-1];
    for(unsigned y = 0; y < size; y++)
      for(unsigned x = 0; x < size; x++) {
        uint8_t (*tile)[8] = parts[p.tile+y*16+x];
        for(unsigned row = 0; row < 8; row++)
          for(unsigned col = 0; col < 8; col++) {
            unsigned px = group->x+p.x+x*8+col, py = group->y+p.y+y*8+1+row;
            if(!tile[row][col]) continue;
            /* The horns mask later sprites (including the tail) even
             * where the torso background takes priority over them. */
            unsigned behind = group->priority ? bodyInk[py][px] : 0;
            color_pixel(screen[py][px],behind ? formBodyColors[behind] : formPartsColors[tile[row][col]]);
          }
      }
  }
}

bool draw_transformation(uint8_t screen[][256][3], unsigned clock, unsigned step) {
  SpriteTile body[FORM_BODY_TILES], parts[FORM_PART_TILES];
  if(step >= FORM_STEPS || !load_transformation_tiles(body,parts)) return false;
  /* The scene opens partway through a flash. Two palette ramps
   * follow in every 64-frame cycle, each with eight ticks per half. */
  static const uint16_t opening[] = {
    0,0x7dc4,0x7e48,0x6dc4,0x5d40,0x4d40,0x3d40,0x2d40,0x1d40,0x1540
  };
  unsigned cycle = (clock-2)%64, phase = cycle%8;
  unsigned color = summonColors[15];
  if(clock >= FORM_CLOCK && clock-FORM_CLOCK < COUNT(opening))
    color = opening[clock-FORM_CLOCK];
  else if(formFlash[cycle/8]) {
    unsigned light = 4*(phase+1);
    color = 0x7c00+(light+10 > 31 ? 31 : light+10)*32+(light > 31 ? 31 : light);
  } else if(formFlash[(cycle/8+7)%8] && phase < 7) {
    unsigned light = 27-4*phase;
    color = (light<5 ? 5 : light)*1024+(light<10 ? 10 : light)*32+light;
  }
  for(unsigned y = 1; y < 176; y++)
    for(unsigned x = 0; x < 256; x++) color_pixel(screen[y][x],color);
  const FormStage *stage = &formStages[formSteps[step]];
  uint8_t bodyInk[176][256] = {0};
  for(unsigned i = 0; i < FORM_ROWS; i++) {
    const FormRow *row = &formRows[i];
    for(unsigned j = 0; j < row->count; j++)
      for(unsigned y = 0; y < 8; y++)
        for(unsigned x = 0; x < 8; x++) {
          unsigned px = 8*(row->x+j)+x, py = 8*row->y+y;
          unsigned ink = body[row->tiles[j]][y][x];
          bodyInk[py][px] = ink;
          if(ink) color_pixel(screen[py][px],formBodyColors[ink]);
        }
  }
  unsigned foot = footCycle[(clock-2)/8%8];
  draw_group(screen,parts,TAIL,bodyInk);
  draw_group(screen,parts,foot+2,bodyInk);
  draw_group(screen,parts,foot,bodyInk);
  for(unsigned i = stage->count; i; i--)
    draw_group(screen,parts,stage->groups[i-1],bodyInk);
  return true;
}
