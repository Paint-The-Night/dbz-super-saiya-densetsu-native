#include "melee.h"
#include "battle_screen.h"
#include "graphics.h"
#include "landing.h"
#include "portraits.h"
#include "sprites.h"
#include <string.h>

#define COUNT(a) (sizeof(a)/sizeof((a)[0]))

/* One row in the cartridge's attack and guard lists becomes one step.
 * Each pair of pose changes takes two frames in addition to the delay. */
static const MeleeStep sideKick[] = {
  {7,5,7,4}, {9,10,11,0}, {6,8,7,3}, {7,9,7,5}, {6,10,7,2}, {10,8,13,0}, {7,9,7,6},
  {10,8,13,0}, {8,5,8,0},
};
static const MeleeStep descent[] = {
  {6,8,7,1}, {9,9,10,0}, {6,10,7,3}, {9,5,10,0}, {7,9,7,4}, {6,10,7,2}, {7,9,7,6},
  {8,8,10,0}, {7,9,7,5}, {10,5,8,0},
};
static const MeleeStep longFlurry[] = {
  {6,8,7,0}, {9,5,11,0}, {7,9,7,6}, {9,5,11,0}, {6,8,7,2}, {9,5,7,0}, {10,10,13,0},
  {12,17,9,7}, {10,9,13,0}, {13,5,9,6}, {10,8,13,0}, {12,17,9,8}, {10,5,13,0},
  {8,9,8,0},
};
static const MeleeStep uppercut[] = {
  {10,8,11,0}, {12,9,7,5}, {10,10,11,0}, {13,9,7,6}, {10,8,11,0}, {12,9,7,4},
  {10,10,11,0}, {16,17,7,7}, {17,10,10,0}, {16,18,7,8}, {9,10,10,0}, {8,8,8,0},
};
static const MeleeStep mixedFlurry[] = {
  {10,10,10,0}, {12,17,7,8}, {9,10,10,0}, {16,18,7,7}, {9,10,10,0}, {13,9,7,6},
  {9,9,10,0}, {6,8,7,3}, {7,9,7,4}, {6,8,7,1}, {8,5,10,0}, {7,9,7,5}, {10,5,8,0},
};

const Combination combinations[COMBINATIONS] = {
  {sideKick,COUNT(sideKick)},
  {descent,COUNT(descent)},
  {longFlurry,COUNT(longFlurry)},
  {uppercut,COUNT(uppercut)},
  {mixedFlurry,COUNT(mixedFlurry)},
};

const uint8_t contact_sets[SHEET_COUNT] = {
  [SHEET_GOKU]=7, [SHEET_PICCOLO]=7, [SHEET_RADITZ]=7, [SHEET_KAIWAREMAN]=3,
  [SHEET_GOHAN]=3, [SHEET_KRILLIN]=3, [SHEET_TIEN]=7, [SHEET_YAMCHA]=7, [SHEET_CHIAOTZU]=3,
  [SHEET_NAPPA]=2, [SHEET_VEGETA]=4, [SHEET_APPULE]=4, [SHEET_BANAN]=7, [SHEET_CUI]=4,
  [SHEET_DODORIA]=7, [SHEET_ZARBON]=7, [SHEET_ZARBONCHANGED]=7, [SHEET_NAIL]=7,
  [SHEET_GULDO]=5, [SHEET_RECOOME]=0, [SHEET_BURTER]=0, [SHEET_JEICE]=4, [SHEET_GINYU]=2,
  [SHEET_KINGKAI]=5, [SHEET_FRIEZA1]=5, [SHEET_FRIEZA2]=1, [SHEET_FRIEZA3]=1,
  [SHEET_FRIEZA4]=6, [SHEET_28]=0, [SHEET_YAJIROBE]=0, [SHEET_DENDE]=0, [SHEET_GOHAN16]=0,
  [SHEET_VEGETA17]=0,
};

const ContactOffset contact_offsets[CONTACT_SETS][CONTACT_POINTS] = {
  {{16,23}, {17,14}, {15,4}, {23,16}, {24,7}, {22,-3}, {20,8}, {21,-7}, {0,36}, {16,0}},
  {{15,24}, {18,14}, {13,6}, {21,21}, {21,11}, {21,1}, {15,8}, {17,-6}, {0,36}, {16,0}},
  {{15,26}, {18,17}, {16,6}, {20,20}, {23,12}, {20,3}, {16,9}, {16,-4}, {8,28}, {12,0}},
  {{14,14}, {18,8}, {15,2}, {14,14}, {16,6}, {14,0}, {9,7}, {12,-4}, {0,20}, {10,0}},
  {{9,13}, {10,8}, {11,1}, {12,12}, {14,4}, {12,-4}, {8,9}, {9,-2}, {0,24}, {12,0}},
  {{8,17}, {11,8}, {8,-4}, {15,12}, {17,4}, {13,-6}, {12,8}, {10,-4}, {0,24}, {10,0}},
  {{9,18}, {12,12}, {12,2}, {14,12}, {16,4}, {13,-2}, {9,7}, {10,-4}, {0,24}, {10,0}},
  {{14,23}, {17,12}, {15,3}, {16,12}, {20,3}, {14,-4}, {9,7}, {10,-2}, {0,24}, {12,0}},
};

static const Combination *opening(MeleeMove move) {
  switch(move) {
    case SIDE_KICK: return &combinations[0];
    case DESCENDING_STRIKE: return &combinations[1];
    default: return &combinations[3];
  }
}

static bool supports_poses(unsigned fighter, MeleeMove move, bool striking) {
  if(fighter >= REV1_ENEMIES || !fighter_sprites[fighter].colors ||
     fighter_stats[fighter].school >= COUNT(suit_symbols)) return false;
  unsigned sheet = fighter_sprites[fighter].sheet;
  SpriteTile tiles[MAX_POSE_TILES];
  bool needed[SHEET_SLOTS] = {[5]=true,[9]=true};
  const Combination *sequence = opening(move);
  for(unsigned i = 0; i < sequence->count; i++) {
    MeleeStep step = sequence->steps[i];
    needed[striking ? step.attack : step.guard] = true;
  }
  if(!striking) needed[0] = needed[3] = needed[4] = true;
  else if(move == SIDE_KICK) needed[12] = true;
  else if(move == DESCENDING_STRIKE) needed[6] = true;
  else needed[14] = needed[15] = true;
  for(unsigned slot = 0; slot < SHEET_SLOTS; slot++) {
    if(!needed[slot]) continue;
    const PoseLayout *layout = fighter_pose_layout(sheet,slot);
    if(!layout || read_fighter_pose(sheet,slot,tiles,MAX_POSE_TILES) != layout->count) return false;
  }
  return true;
}

static unsigned exchange_duration(const MeleeScene *scene) {
  return scene->enemyAttacks ? 187 : 185;
}

unsigned melee_duration(const MeleeScene *scene) {
  if(scene && scene->move == DESCENDING_STRIKE) return KICK_FRAMES+2;
  if(scene && scene->move == SIDE_KICK) return KICK_FRAMES;
  if(scene && scene->move == SKY_LAUNCH) return LAUNCH_FRAMES;
  return scene ? exchange_duration(scene)+AIRBORNE_PAN_FRAMES : 0;
}

bool can_draw_melee(const MeleeScene *scene) {
  uint16_t card[6][4];
  if(!scene || (unsigned)scene->move > DESCENDING_STRIKE ||
     (unsigned)scene->stage >= (scene->move == SKY_LAUNCH ? LANDING_STAGES : KAI_HOUSE_STAGE) ||
     !battle_card_tiles(card,scene->heroCard) || !battle_card_tiles(card,scene->enemyCard)) return false;
  unsigned actor = scene->enemyAttacks ? scene->enemy : scene->hero;
  unsigned target = scene->enemyAttacks ? scene->hero : scene->enemy;
  return supports_poses(actor,scene->move,true) && supports_poses(target,scene->move,false);
}

static bool paint_pose(uint8_t screen[][256][3], unsigned fighter, unsigned slot, int left, int top,
                       bool flip, bool tumble, bool reverse, unsigned columns) {
  if(fighter >= REV1_ENEMIES) return false;
  FighterSprite sprite = fighter_sprites[fighter];
  const PoseLayout *layout = fighter_pose_layout(sprite.sheet,slot);
  SpriteTile tiles[MAX_POSE_TILES];
  if(!layout || read_fighter_pose(sprite.sheet,slot,tiles,MAX_POSE_TILES) != layout->count)
    return false;
  for(unsigned i = 0; i < layout->count; i++) {
    PoseOffset offset = layout->tiles[i];
    int x = left+(flip ? -offset.x : offset.x);
    int y = top+(tumble ? -offset.y : offset.y);
    /* On entry the game drops whole tiles until the pose origin is visible. */
    if(top < 0 && y <= 0) continue;
    for(int v = 0; v < 8; v++)
      for(int u = 0; u < 8; u++) {
        unsigned ink = tiles[i][tumble ? 7-v : v][flip ? 7-u : u];
        if(!ink || x+u < 0 || x+u >= 256 || y+v < 1 || y+v >= 168) continue;
        unsigned column = reverse ? 255-x-u : x+u;
        if(columns & (1u << (column%4)))
          color_pixel(screen[y+v][column],fighter_colors[sprite.colors][ink]);
      }
  }
  return true;
}

/* The guard leads the strike by two frames. Each fighter holds the
 * final pose of the combination until the finishing move takes over. */
static unsigned opening_pose(MeleeMove move, bool striking, unsigned tick) {
  if(tick < 3) return 5;
  unsigned start = striking ? 14 : 12;
  if(tick < start) return 9;
  const Combination *sequence = opening(move);
  unsigned slot = 9;
  for(unsigned i = 0; i < sequence->count && start <= tick; i++) {
    MeleeStep step = sequence->steps[i];
    slot = striking ? step.attack : step.guard;
    start += step.delay+2;
  }
  return slot;
}

static bool approach_actor(uint8_t screen[][256][3], unsigned fighter, bool striking,
                           bool reverse, unsigned tick, MeleeMove move) {
  unsigned slot = opening_pose(move,striking,tick);
  bool tumble = false;
  int gap = tick < 3 ? 48 : tick < 10 ? 6*(10-(int)tick) : 0;
  int left = striking ? 112-gap : 136+gap;
  int top = 113;
  if(move == SIDE_KICK || move == DESCENDING_STRIKE) {
    bool low = move == DESCENDING_STRIKE;
    int age = (int)tick-(low ? 120 : 118);
    if(striking) {
      if(age >= 21) return true;
      if(age >= -4) slot = low ? 6 : 12;
    } else {
      if(age >= -6) slot = age < 0 ? 0 : age < 5 ? 4 : 3;
      left += sideways_displacement(age);
    }
  } else if(striking) {
    if(tick >= 151) slot = tick < 160 ? 14 : 15;
  } else {
    if(reverse && tick >= 160) tick -= 2;
    if(tick >= 145) slot = tick < 160 ? 0 : tick < 165 ? 4 : tick < 170 ? 3 : 4;
    tumble = tick >= 165;
    if(tumble) {
      left += 8;
      top -= 8;
      if(tick >= 170) top += 9*(tick-169);
    }
  }
  int windup = reverse == striking ? 3 : 2;
  if(slot == 12) left += windup;
  if(slot == 6 || slot == 8) top -= windup;
  if(slot == 7 || slot == 10 || slot == 13 || slot == 15 || slot == 17) top += windup;
  return paint_pose(screen,fighter,slot,left,top,!striking && !tumble,tumble,reverse,15);
}

static void flash(uint8_t screen[][256][3], unsigned centerX, unsigned centerY, bool burst) {
  static const char small[8][9] = {
    "........","..*...*.", "..**.*..",".*****..",
    "..*****.",".*******","*..**...","....*..."
  };
  static const char quarter[8][9] = {
    "........",".*......","..**...*","...***.*",
    "...*****","*..*****",".*******","..******"
  };
  unsigned size = burst ? 16 : 8;
  for(unsigned y = 0; y < size; y++)
    for(unsigned x = 0; x < size; x++) {
      char ink = burst ? quarter[y < 8 ? y : 15-y][x < 8 ? x : 15-x] : small[y][x];
      unsigned column = centerX+x-size/2;
      if(ink == '*') color_pixel(screen[centerY+y-size/2][column],0x7fff);
    }
}

static void contact_flash(uint8_t screen[][256][3], unsigned target, bool reverse,
                          unsigned point, unsigned top, bool burst) {
  if(target >= REV1_ENEMIES || !point || point > CONTACT_POINTS) return;
  unsigned sheet = fighter_sprites[target].sheet;
  ContactOffset offset = contact_offsets[contact_sets[sheet]][point-1];
  flash(screen,reverse ? 112+offset.x : 144-offset.x,top-offset.y,burst);
}

static void spark(uint8_t screen[][256][3], unsigned tick, unsigned target, bool reverse, MeleeMove move) {
  unsigned start = 12, point = 0, age = 0;
  const Combination *sequence = opening(move);
  for(unsigned i = 0; i < sequence->count && start <= tick; i++) {
    MeleeStep step = sequence->steps[i];
    if(step.contact) {
      point = step.contact;
      age = tick-start;
    }
    start += step.delay+2;
  }
  bool sideways = move == SIDE_KICK || move == DESCENDING_STRIKE;
  unsigned final = move == SIDE_KICK ? 114 : move == DESCENDING_STRIKE ? 116 : 160;
  bool finish = tick >= final;
  if(finish) {
    point = sideways ? 7 : 9;
    age = tick-final;
  }
  if(!point || age >= (finish ? 10u : 11u)) return;
  bool burst = finish && sideways ? (age >= 1 && age <= 3) || (age >= 6 && age <= 8) :
               finish && reverse ? (age == 2 || age == 3 || age == 7 || age == 8) :
               finish ? (age == 1 || age == 2 || age == 6 || age == 7) :
                        (age == 2 || age == 3 || (age >= 6 && age < 9));
  contact_flash(screen,target,reverse,point,113,burst);
}

/* The attacking fighter flickers into view one group of columns at a time. */
static bool launch_actor(uint8_t screen[][256][3], unsigned fighter, bool striking,
                         bool reverse, unsigned tick) {
  if(striking) {
    int windup = reverse ? 116 : 115;
    if(tick < 175u-reverse)
      return paint_pose(screen,fighter,tick < 153 ? 17 : 16,112,tick < 153 ? windup : 113,
                        false,false,reverse,15);
    if(tick < 241u-reverse || tick >= 292) return true;
    unsigned hit = reverse ? 260 : 262;
    if(tick < hit) {
      static const unsigned stripes[] = {0,2,0,10,0,10,0,10,5,10,10};
      unsigned phase = (tick+reverse-241)/2;
      return paint_pose(screen,fighter,14,112,113,false,false,reverse,reverse && phase == 1 ? 8 : stripes[phase]);
    }
    unsigned age = tick-hit;
    unsigned mask = age < 3 ? 5 : age < 6 || (age >= 9 && age < 12) ? 10 : 15;
    return paint_pose(screen,fighter,15,112,windup,false,false,reverse,mask);
  }
  if(tick < 171) {
    int y = 113-(tick > 155 ? 9*(int)(tick-155) : 0);
    return paint_pose(screen,fighter,tick < 151 ? 0 : 4,136,y,true,false,reverse,15);
  }
  if(tick < 209) return true;
  if(tick < 262u+reverse) {
    int y = tick < 217 ? 178-9*(int)(tick-209) : 106;
    return paint_pose(screen,fighter,tick < 219 ? 4 : 0,136,y,true,false,reverse,15);
  }
  if(tick < 274) {
    unsigned step = (tick-262-reverse)/3;
    return paint_pose(screen,fighter,step < 2 ? 3 : 4,144,107+9*step,false,true,reverse,15);
  }
  if(tick < 282)
    return paint_pose(screen,fighter,tick < 278 ? 3 : 4,136,151+9*((tick-274)/2),true,false,reverse,15);
  if(tick < 294) return true;
  /* The target spins in place once the camera catches up. */
  unsigned step = (tick-294)/2;
  bool inverted = (step+2)%8 >= 4;
  int y = step < 13 ? 9*(int)step-4 : 113;
  return paint_pose(screen,fighter,step%4 < 2 ? 4 : 3,inverted ? 144 : 136,
                    inverted ? y-8 : y,!inverted,inverted,reverse,15);
}

static void launch_effects(uint8_t screen[][256][3], unsigned target, bool reverse, unsigned tick) {
  if(tick >= 153 && tick < 161)
    contact_flash(screen,target,reverse,7,113,tick%4 >= 2);
  if(tick >= 219 && tick < 235) {
    static const char surprise[16][17] = {
      "........*.......", "...*..*****..*..", "....*********...", "*..****S*****.*.",
      ".*****SS**S***..", "..****SS*SS***..", "..****S**SS****.", "******S**SS*****",
      "..****S**S*****.", "..*******S*****.", "...**SS*******..", "..***SS*SS****..",
      ".*..****SS**..*.", "...*.******.....", ".......**..*....", ".......*........"
    };
    for(unsigned y = 0; y < 16; y++)
      for(unsigned x = 0; x < 16; x++)
        if(surprise[y][x] != '.')
          color_pixel(screen[66+y][120+x],surprise[y][x] == '*' ? 0x1fff : 0x18c6);
  }
  unsigned hit = reverse ? 260 : 262;
  if(tick >= hit && tick < hit+20) {
    unsigned age = tick-hit;
    contact_flash(screen,target,reverse,9,106,
          (age >= 3 && age <= 8) || (age >= 14 && age <= 17));
  }
}

typedef uint16_t Panel[8][32];

static void number(Panel page, unsigned row, unsigned value) {
  unsigned width = 1;
  for(unsigned n = value; n >= 10; n /= 10) width++;
  if(width > 7) width = 7;
  while(width) {
    page[row][6+--width] = 0x0480+value%10;
    value /= 10;
  }
}

static void school(Panel page, unsigned left, unsigned suit) {
  const SuitSymbol *symbol = &suit_symbols[suit];
  for(unsigned i = 0; i < 4; i++)
    page[5+i/2][left+1+i%2] = symbol->tiles[i] | (symbol->palette<<10);
  page[5][left] = 0x0d17;
  page[5][left+3] = 0x0c95;
  page[6][left] = 0x0ca2;
  page[6][left+3] = 0x0d18;
}

static bool status_panel(uint8_t screen[][256][3], const TextFont *font, const MeleeScene *s) {
  Panel page;
  for(unsigned y = 0; y < 8; y++)
    for(unsigned x = 0; x < 32; x++) page[y][x] = 0x3d40;
  for(unsigned side = 0; side < 2; side++) {
    unsigned left = side ? 18 : 4;
    for(unsigned i = 0; i < 10; i++) {
      page[0][left+i] = i == 0 ? 0x2832 : i == 9 ? 0x2834 : 0x2833;
      page[7][left+i] = i == 0 ? 0x283b : i == 9 ? 0x283d : 0x283c;
    }
    for(unsigned y = 1; y <= 6; y++) {
      page[y][side ? 18 : 13] = side ? 0x2835 : 0x2836;
      for(unsigned x = 0; x < 7; x++) page[y][(side ? 19 : 6)+x] = 1;
    }
    page[1][side ? 19 : 6] = 0x8a;
    page[1][side ? 20 : 7] = 0x8b;
    unsigned id = side ? s->enemy : s->hero;
    if(id >= REV1_ENEMIES || fighter_stats[id].school >= COUNT(suit_symbols)) return false;
    school(page,side ? 26 : 2,fighter_stats[id].school);
    Portrait portrait;
    if(!load_portrait(&portrait,id)) return false;
    for(unsigned y = 0; y < 32; y++)
      for(unsigned x = 0; x < 32; x++)
        color_pixel(screen[176+y][(side ? 208 : 16)+x],portrait.palette.colors[portrait.pixels[y][x]]);
  }
  page[3][6] = 0x8d;
  page[3][7] = 0x8e;
  page[5][6] = 0x8c;
  page[5][7] = 0x8b;
  number(page,2,s->hp);
  number(page,4,s->ki);
  number(page,6,s->power);
  /* Four eight-pixel segments. Even the lowest reading shows one pixel. */
  unsigned health = s->enemyMaxHp ? 32*s->enemyHp/s->enemyMaxHp : 0;
  if(!health) health = 1;
  for(unsigned i = 0; i < 4; i++) {
    unsigned fill = health > 8 ? 8 : health;
    page[2][19+i] = 0x215c-fill;
    health -= fill;
  }
  /* The attacker's card overlaps the defender's. */
  for(unsigned layer = 0; layer < 2; layer++) {
    unsigned side = s->enemyAttacks ? 1-layer : layer;
    uint16_t card[6][4];
    if(!battle_card_tiles(card,side ? s->heroCard : s->enemyCard)) return false;
    for(unsigned y = 0; y < 6; y++)
      memcpy(&page[y+side*2][15-side*2],card[y],sizeof card[y]);
  }
  for(unsigned y = 0; y < 72; y++)
    for(unsigned x = 0; x < 256; x++) {
      if(y >= 8 && y < 40 && ((x >= 16 && x < 48) || (x >= 208 && x < 240))) continue;
      unsigned cell = y >= 64 ? 0x3d40 : page[y/8][x/8];
      unsigned ink = font->pixels[cell&1023][y%8][x%8];
      color_pixel(screen[168+y][x],ink ? text_colors[(cell>>10)&7][ink] : text_colors[7][3]);
    }
  return true;
}

bool draw_melee(uint8_t screen[][256][3], const ChaseTiles *tiles, const LandingTiles *landing,
                const TextFont *font, const MeleeScene *scene, unsigned tick) {
  if(!scene || (unsigned)scene->move > DESCENDING_STRIKE || !tiles || !font || !screen ||
     tick >= melee_duration(scene)) return false;
  bool reverse = scene->enemyAttacks;
  unsigned target = reverse ? scene->hero : scene->enemy;
  bool kick = scene->move == SIDE_KICK || scene->move == DESCENDING_STRIKE;
  if(kick) {
    if(!draw_kick_view(screen,tiles,landing,scene->stage,scene->hero,scene->enemy,
                       reverse,scene->move == DESCENDING_STRIKE,tick)) return false;
  } else if(scene->move == SKY_LAUNCH) {
    if(!draw_launch_view(screen,tiles,landing,scene->stage,target,reverse,tick)) return false;
  } else {
    unsigned pan = tick < exchange_duration(scene) ? 0 : tick-exchange_duration(scene)+1;
    if(!draw_airborne_view(screen,tiles,landing,scene->stage,target,reverse,pan)) return false;
    if(pan) return status_panel(screen,font,scene);
  }
  /* Party sprites win overlaps. */
  bool airborne = scene->move == SKY_LAUNCH && tick >= 147;
  for(unsigned side = 0; side < 2; side++) {
    unsigned fighter = side ? scene->hero : scene->enemy;
    bool striking = side ? !reverse : reverse;
    if(airborne) {
      if(!launch_actor(screen,fighter,striking,reverse,tick)) return false;
    } else if(!approach_actor(screen,fighter,striking,reverse,tick,scene->move)) return false;
  }
  if(airborne) launch_effects(screen,target,reverse,tick);
  else spark(screen,tick,target,reverse,scene->move);
  return status_panel(screen,font,scene);
}
