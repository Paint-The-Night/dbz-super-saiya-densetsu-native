#include "field_strip.h"
#include <string.h>

typedef struct { uint8_t x, y, mask; } Streak;
typedef struct { uint8_t tick, x, y, cell; } Spark;
typedef struct { int tick, scale, tilt, centerX, panX, panY; } FlightPose;
#include "opening_art.inc"

#define COUNT(a) (sizeof(a)/sizeof((a)[0]))

#define DURATION(path) ((unsigned)path[COUNT(path)-1].tick+1)

static FlightPose interpolate(const FlightPose *path, unsigned tick) {
  while((int)tick > path->tick) path++;
  if((int)tick == path->tick) return *path;
  FlightPose from = path[-1], to = *path;
  int elapsed = (int)tick-from.tick, span = to.tick-from.tick;
#define MIX(field) from.field+(to.field-from.field)*elapsed/span
  return (FlightPose){(int)tick,MIX(scale),MIX(tilt),MIX(centerX),MIX(panX),MIX(panY)};
#undef MIX
}

bool start_title(FieldGame *game) {
  if(!start_field_game(game)) return false;
  game->opening = TITLE_SCREEN;
  return true;
}

void step_opening(FieldGame *game, FieldControls controls) {
  if(controls.leave) {
    game->opening = PLAYING;
    return;
  }
  game->openingTick++;
  switch(game->opening) {
    case TITLE_SCREEN:
      if(controls.interact) {
        game->opening = RADITZ_ARRIVES;
        game->openingTick = 0;
      } else if(game->openingTick >= 162) game->openingTick -= 16;
      break;
    case RADITZ_ARRIVES:
      if(controls.interact || game->openingTick >= DURATION(approach)) {
        game->opening = OPENING_STORY;
        game->openingTick = 0;
      }
      break;
    case OPENING_STORY:
      game->openingTick %= DURATION(hover);
      if(controls.interact) {
        game->pageTick = 0;
        if(++game->openingPage == 3) {
          game->opening = RADITZ_DEPARTS;
          game->openingTick = 0;
        }
      } else if(game->pageTick < 256) game->pageTick++;
      break;
    case RADITZ_DEPARTS:
      if(controls.interact || game->openingTick >= DURATION(departure)) game->opening = PLAYING;
      break;
    case PLAYING: break;
  }
}

static void title(FieldScreen screen, unsigned tick) {
  paint_strip(screen,33,16,sizeof logo[0]-1,COUNT(logo),(const char *)logo,
              tick < 32 ? unlitColors : logoColors);
  /* Ten separate balls fan out from a single point at the left edge. */
  for(int i = 9; i >= 0; i--) {
    int step = tick < 32 ? (int)tick/4 : 8;
    int left = step == 8 ? 48+16*i : -8+(56+16*i)*step*10/72;
    int top = step == 8 ? 129 : 201-10*step;
    for(int y = 0; y < 16; y++)
      paint_strip(screen,left,top+y,16,1,&balls[y][16*i],ballsColors);
  }
  for(unsigned i = COUNT(spark); i > 0; i--) {
    Spark s = spark[i-1];
    if(s.tick == tick) paint_strip(screen,s.x,s.y,8,8,shine[s.cell*8],shineColors);
  }
  if(tick > 57) {
    int left = tick < 85 ? 256-8*((int)tick-57) : tick < 91 ? 41+(int)tick-85 : 47;
    PAINT(subtitle,left,144);
  }
  if(tick >= 90) {
    int top = tick < 146 ? 240-((int)tick-90) : 184;
    PAINT(copyright,40,top);
  }
  if(tick >= 146 && !(tick&8)) PAINT(pushStart,40,112);
}

static void speed_lines(FieldScreen screen, unsigned tick) {
  static const struct { const Streak *tiles; unsigned count; } frames[] = {
    {streaks0,COUNT(streaks0)}, {streaks1,COUNT(streaks1)}, {streaks2,COUNT(streaks2)},
    {streaks3,COUNT(streaks3)}, {streaks4,COUNT(streaks4)}, {streaks5,COUNT(streaks5)}
  };
  static const unsigned cycle[12] = {0,0,1,2,2,3,3,4,4,4,5,5};
  unsigned frame = cycle[tick%12];
  for(unsigned i = 0; i < frames[frame].count; i++) {
    Streak tile = frames[frame].tiles[i];
    for(unsigned y = 0; y < 16; y++)
      for(unsigned x = 0; x < 16; x++)
        if(streakMask[tile.mask][y] & (1u<<x))
          color_pixel(screen[tile.y+y][tile.x+x],32767);
  }
}

/* Rotate and zoom around a moving focal point. The SNES rounds each
 * scanline's starting position down to a quarter pixel. */
static void fly_in(FieldScreen screen, FlightPose pose) {
  int a = pose.scale, b = pose.tilt;
  int cx = pose.centerX, cy = 256-cx;
  int h = pose.panX-cx, v = pose.panY-cy;
  for(int y = 1; y < FIELD_HEIGHT; y++) {
    int u = (cx-90)*256 + ((a*h)&~63) + ((b*y)&~63) + ((b*v)&~63);
    int w = (cy-88)*256 + ((-b*h)&~63) + ((a*y)&~63) + ((a*v)&~63);
    for(int x = 0; x < FIELD_WIDTH; x++, u += a, w -= b) {
      if(u < 0 || w < 0 || u >= 90*256 || w >= 49*256) continue;
      char ink = raditz[w/256][u/256];
      if(ink != '.') color_pixel(screen[y][x],raditzColors[ink-'A']);
    }
  }
}

static bool narration(const FieldGame *game, FieldScreen screen) {
  ConversationView view = {0};
  unsigned page = game->openingPage, age = game->pageTick;
  if(page) {
    static const PortraitPlacement cast[] = {
      {F_GOKU,24,120}, {F_PICCOLO,200,120}, {PORTRAIT_WARRIOR,112,32}
    };
    for(unsigned i = 0; i < COUNT(cast); i++) {
      if(page == 1 && age < 34+32*i) break;
      if(!load_portrait(&view.face,cast[i].speaker)) return false;
      view.placement = cast[i];
      view.page.portrait = true;
      paint_page(game,screen,&view);
    }
  }
  if(!encode_message(&view.encoded,japanese_messages[692+page])) return false;
  TextMessage message = {{view.encoded.bytes,view.encoded.size},4,23,false};
  size_t offset = 0;
  if(layout_text(&view.page,message,&offset,NULL) == TEXT_INVALID) return false;
  static const unsigned delay[] = {1,106,10};
  unsigned remaining = age > delay[page] ? age-delay[page] : 0;
  for(unsigned y = 23; y <= 27; y += 2) {
    if(y != 23 && remaining) remaining--;
    for(unsigned x = 4; x < 28; x++) {
      if(!view.page.tiles[y][x]) continue;
      if(remaining) remaining--;
      else view.page.tiles[y][x] = view.page.tiles[y-1][x] = 0;
    }
  }
  static const unsigned ready[] = {70,170,70};
  if(age >= ready[page] && view.page.promptColumn < TEXT_COLUMNS)
    view.page.tiles[view.page.promptRow][view.page.promptColumn] =
      (game->openingTick+2)&8 ? 0x2929 : 0x292a;
  draw_window(&view.page,2,21,28,8,true);
  for(unsigned y = 22; y <= 27; y++)
    for(unsigned x = 3; x < 29; x++)
      if(!view.page.tiles[y][x]) view.page.tiles[y][x] = 0x2801;
  paint_page(game,screen,&view);
  return true;
}

bool render_opening(const FieldGame *game, FieldScreen screen) {
  static const uint16_t flash[] = {
    30583,30583,30583,30583,32697,32763,32765,32767,30653,28539,26425,24311,22197,
    20083,17969,15855,17969,20081,22193,24241,26355,28469,30583,32697,30583,28469
  };
  unsigned tick = game->openingTick;
  bool logoScene = game->opening == TITLE_SCREEN;
  unsigned background = logoScene ? 31744 : 30583;
  if(game->opening == RADITZ_ARRIVES && tick < 84) {
    unsigned phase = (tick+5)%16;
    background = 15785 + 2114*(phase <= 8 ? phase : 16-phase);
  }
  if(game->opening == RADITZ_DEPARTS)
    background = tick < COUNT(flash) ? flash[tick] : flash[COUNT(flash)-1];
  memset(screen[0],0,sizeof screen[0]);
  for(int y = 1; y < FIELD_HEIGHT; y++)
    for(int x = 0; x < FIELD_WIDTH; x++)
      color_pixel(screen[y][x],background);
  if(logoScene) title(screen,tick);
  else {
    if(game->opening != RADITZ_DEPARTS)
      speed_lines(screen,tick + (game->opening == OPENING_STORY ? 0 : 6));
    if(game->opening == RADITZ_ARRIVES) {
      fly_in(screen,interpolate(approach,tick));
      if(tick < 14)
        for(int y = 1; y < FIELD_HEIGHT; y++)
          for(int x = 0; x < FIELD_WIDTH; x++)
            for(int c = 0; c < 3; c++)
              screen[y][x][c] = screen[y][x][c]*(tick+1)/15;
    }
    else if(game->opening == RADITZ_DEPARTS) fly_in(screen,interpolate(departure,tick));
    else {
      fly_in(screen,interpolate(hover,tick));
      return narration(game,screen);
    }
  }
  return true;
}
