#include "melee.h"
#include "battle_screen.h"
#include "graphics.h"
#include "landing.h"
#include "portraits.h"
#include "sprites.h"
#include <string.h>

/* Pose changes are independent. A guard or recoil can lead the incoming
 * kick by two frames. Offsets are relative to the two contact positions. */
typedef struct {
  unsigned start, slot;
  int dx, dy;
} PoseChange;

static const PoseChange attacker[] = {
  {0,5,0,0}, {3,9,0,0}, {14,10,0,1},
  {27,12,1,0}, {36,10,0,1}, {49,13,0,1}, {58,10,0,1},
  {71,12,1,0}, {80,10,0,1}, {93,16,0,0}, {102,17,0,1},
  {114,16,0,0}, {123,9,0,0}, {135,8,0,-1}, {151,14,0,0}, {160,15,0,1}
};
static const PoseChange defender[] = {
  {0,5,0,0}, {3,9,0,0}, {12,8,0,-1}, {25,9,0,0}, {34,10,0,1},
  {47,9,0,0}, {56,8,0,-1}, {69,9,0,0}, {78,10,0,1},
  {91,17,0,1}, {100,10,0,1}, {112,18,0,0}, {121,10,0,1},
  {133,8,0,-1}, {145,0,0,0}, {160,4,0,0}, {165,3,0,0}, {170,4,0,0}
};

#define COUNT(a) (sizeof(a)/sizeof((a)[0]))

static bool supports_poses(unsigned fighter, const PoseChange *poses, unsigned count) {
  if(fighter >= REV1_ENEMIES || !fighter_sprites[fighter].colors ||
     fighter_stats[fighter].school >= COUNT(suit_symbols)) return false;
  unsigned sheet = fighter_sprites[fighter].sheet;
  SpriteTile tiles[MAX_POSE_TILES];
  bool checked[SHEET_SLOTS] = {false};
  for(unsigned i = 0; i < count; i++) {
    unsigned slot = poses[i].slot;
    if(checked[slot]) continue;
    checked[slot] = true;
    const PoseLayout *layout = fighter_pose_layout(sheet,slot);
    if(!layout || read_fighter_pose(sheet,slot,tiles,MAX_POSE_TILES) != layout->count) return false;
  }
  return true;
}

static unsigned exchange_duration(const MeleeScene *scene) {
  return scene->enemyAttacks ? 187 : 185;
}

unsigned melee_duration(const MeleeScene *scene) {
  if(scene && scene->launch) return LAUNCH_FRAMES;
  return scene ? exchange_duration(scene)+AIRBORNE_PAN_FRAMES : 0;
}

bool can_draw_melee(const MeleeScene *scene) {
  uint16_t card[6][4];
  return scene && (unsigned)scene->stage < (scene->launch ? LANDING_STAGES : KAI_HOUSE_STAGE) &&
    battle_card_tiles(card,scene->heroCard) && battle_card_tiles(card,scene->enemyCard)
    && supports_poses(scene->enemyAttacks ? scene->enemy : scene->hero,attacker,COUNT(attacker))
    && supports_poses(scene->enemyAttacks ? scene->hero : scene->enemy,defender,COUNT(defender));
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

static bool approach_actor(uint8_t screen[][256][3], unsigned fighter, bool striking,
                       bool reverse, unsigned tick) {
  if(fighter >= REV1_ENEMIES) return false;
  /* The opposite transfer order holds the party member's guard
   * for two extra frames while the enemy finishes the downswing. */
  if(reverse && !striking && tick >= 160) tick -= 2;
  const PoseChange *pose = striking ? attacker : defender;
  unsigned count = striking ? COUNT(attacker) : COUNT(defender);
  for(unsigned i = 1; i < count && pose[1].start <= tick; i++) pose++;
  int gap = tick < 3 ? 48 : tick < 10 ? 6*(10-(int)tick) : 0;
  bool tumble = !striking && tick >= 165;
  bool flip = !striking && !tumble;
  /* The right fighter shifts by three pixels on the wind-up,
   * while the left fighter shifts by two. */
  bool right = reverse == striking;
  int step = right ? 3 : 2;
  int left = (striking ? 112-gap : tumble ? 144 : 136+gap)+pose->dx*step;
  int top = (tumble ? 105 : 113)+pose->dy*step;
  if(!striking && tick >= 170) top += 9*(tick-169);
  return paint_pose(screen,fighter,pose->slot,left,top,flip,tumble,reverse,15);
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

static void spark(uint8_t screen[][256][3], unsigned tick, bool reverse) {
  static const struct { unsigned start, x, y, reverseX, reverseY; } blows[] = {
    {25,128,107,132,110}, {47,130,113,126,117}, {69,130,99,128,101},
    {91,135,106,121,106}, {112,132,117,122,115}, {160,144,93,112,89}
  };
  for(unsigned i = 0; i < COUNT(blows); i++) {
    if(tick < blows[i].start) break;
    unsigned age = tick-blows[i].start;
    bool finish = blows[i].start == 160;
    if(age >= (finish ? 10u : 11u)) continue;
    unsigned centerX = reverse ? blows[i].reverseX : blows[i].x;
    unsigned centerY = reverse ? blows[i].reverseY : blows[i].y;
    bool burst = finish && reverse ? (age == 2 || age == 3 || age == 7 || age == 8) :
                 finish ? (age == 1 || age == 2 || age == 6 || age == 7) :
                          (age == 2 || age == 3 || (age >= 6 && age < 9));
    flash(screen,centerX,centerY,burst);
  }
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

static void launch_effects(uint8_t screen[][256][3], bool reverse, unsigned tick) {
  if(tick >= 153 && tick < 161)
    flash(screen,reverse ? 121 : 135,106,tick%4 >= 2);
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
    flash(screen,reverse ? 112 : 144,reverse ? 82 : 86,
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
  if(!scene || !tiles || !font || !screen || tick >= melee_duration(scene)) return false;
  bool reverse = scene->enemyAttacks;
  unsigned target = reverse ? scene->hero : scene->enemy;
  if(scene->launch) {
    if(!draw_launch_view(screen,tiles,landing,scene->stage,target,reverse,tick)) return false;
  } else {
    unsigned pan = tick < exchange_duration(scene) ? 0 : tick-exchange_duration(scene)+1;
    if(!draw_airborne_view(screen,tiles,landing,scene->stage,target,reverse,pan)) return false;
    if(pan) return status_panel(screen,font,scene);
  }
  /* Both exchanges open with the same combination. Party sprites win overlaps. */
  bool airborne = scene->launch && tick >= 147;
  for(unsigned side = 0; side < 2; side++) {
    unsigned fighter = side ? scene->hero : scene->enemy;
    bool striking = side ? !reverse : reverse;
    if(airborne) {
      if(!launch_actor(screen,fighter,striking,reverse,tick)) return false;
    } else if(!approach_actor(screen,fighter,striking,reverse,tick)) return false;
  }
  if(airborne) launch_effects(screen,reverse,tick);
  else spark(screen,tick,reverse);
  return status_panel(screen,font,scene);
}
