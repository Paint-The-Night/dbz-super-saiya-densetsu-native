#include "story_assets.h"
#include "field_strip.h"
#include "engine/ending.h"
#include "engine/title.h"
#include "engine/sprites.h"
#include "engine/random.h"
#include "engine/scenery.h"
#include "nimbus_art.inc"
#include <string.h>

#include "engine/streaks.h"
#include "title_spark.inc"
typedef struct { int scale, tilt, centerX, panX, panY; } FlightPose;
#include "engine/flyers.h"
#include "engine/flight_layout.h"

#define COUNT(a) (sizeof(a)/sizeof((a)[0]))

enum { RADITZ_ENTRY = 90, RADITZ_HOLD = 64 };

static void pan_raditz(struct RaditzCamera *camera, unsigned frame);

/* $04:A1D1. The camera breathes between 240 and 255, holding each
 * endpoint for an extra update. The pan has an independent clock. */
static void hover_raditz(struct RaditzCamera *camera, unsigned frame) {
  if(camera->growing) {
    if(camera->scale == 255) camera->growing = false;
    else camera->scale++;
  } else if(camera->scale == 240) camera->growing = true;
  else camera->scale--;

  pan_raditz(camera,frame);
}

static void pan_raditz(struct RaditzCamera *camera, unsigned frame) {
  bool advance = frame%8 == 0;
  switch(camera->motion) {
    case 0:
      if(frame%4) return;
      if(camera->panY < 8) { camera->panY++; return; }
      break;
    case 1:
      if(frame%2) return;
      if(camera->panY) { camera->panY--; return; }
      break;
    case 2: case 15:
      if(frame%32) return;
      break;
    case 3: case 4: case 7:
      if(frame%2 == 0) camera->panX++;
      if(!advance) return;
      break;
    case 5: case 6: case 8:
      if(frame%2 == 0) camera->panX--;
      if(!advance) return;
      break;
    case 9:
      if(camera->angle >= -16) { camera->angle--; return; }
      break;
    case 10:
      if(camera->angle < 5) { camera->angle++; return; }
      break;
    case 11:
      camera->angle += (camera->angle < 0)-(camera->angle > 0);
      if(!advance) return;
      break;
    case 12: case 13:
      if(frame%2 == 0) camera->panY += camera->motion == 12 ? -1 : 1;
      if(!advance) return;
      break;
    case 14:
      if(!advance) return;
      break;
  }
  camera->motion = (camera->motion+1)%16;
}

/* The first line opens while Raditz is still approaching. Skipping
 * ahead must leave the camera in the same position at the text. */
static void approach_raditz(struct RaditzCamera *camera, unsigned tick) {
  if(tick <= 52) {
    camera->scale = flight_scale(ZOOM_FIGHTER,tick+2);
    camera->centerX = tick < 48 ? 128 : 175-(int)tick;
  } else if(tick < 84) hover_raditz(camera,tick);
}

static bool depart_raditz(struct RaditzCamera *camera) {
  /* Resume the close-up at stage three. After the scale runs out
   * the final matrix stays on screen while the pivot keeps moving. */
  const ZoomStage *stage = &zoom_stages[ZOOM_FIGHTER][camera->zoomStage];
  camera->centerX--;
  if(camera->scale < stage->step) return ++camera->hold >= RADITZ_HOLD;
  if(camera->scale <= stage->threshold && camera->zoomStage+1 < ZOOM_STAGES)
    camera->zoomStage++;
  camera->scale -= stage->step;
  if(camera->angle) camera->angle++;
  return false;
}

bool start_title(FieldGame *game) {
  if(!start_field_game(game) || !load_recap(&game->recap)) return false;
  game->opening = CLOUD_FLIGHT;
  game->cloudSeed = 148;
  return true;
}

/* $00:A9C1 checks the three markers before interrupting the title.
 * Keep the same snapshot for the slot list if Continue is selected. */
bool offer_continue(FieldGame *game, const Battery *battery) {
  if(game->opening != TITLE_SCREEN || game->titleMenu.active || game->loadMenu.active) return false;
  for(unsigned i = 0; i < SAVE_SLOTS; i++) {
    if(read_save(battery,i,NULL) == SAVE_ABSENT) continue;
    if(game->openingTick < 146) return true; /* Credits are still scrolling. */
    open_load_menu(game,battery);
    game->loadMenu.active = false;
    game->titleMenu.active = true;
    game->titleMenu.resume = false;
    game->titleMenu.age = 0;
    game->titleMenu.held = FACE_NONE;
    return true;
  }
  return false;
}

static void begin_prologue(FieldGame *game) {
  game->soundCue = CUE_CONFIRM;
  game->opening = RADITZ_ARRIVES;
  game->raditzCamera = (struct RaditzCamera){0};
  approach_raditz(&game->raditzCamera,0);
  game->openingTick = 0;
}

static void choose_start(FieldGame *game, FieldControls controls) {
  bool moved = controls.direction != game->titleMenu.held;
  game->titleMenu.held = controls.direction;
  game->titleMenu.moving = false;
  if(++game->titleMenu.age <= TITLE_REVEAL) return;
  if(controls.leave) {
    game->titleMenu.active = false;
    game->openingTick = 146;
  } else if(controls.menu) {
    game->titleMenu.active = false;
    game->loadMenu.active = true;
  } else if(moved && (controls.direction == FACE_LEFT || controls.direction == FACE_RIGHT)) {
    game->titleMenu.resume = !game->titleMenu.resume;
    game->titleMenu.moving = true;
  } else if(controls.interact) {
    game->titleMenu.active = false;
    if(game->titleMenu.resume) {
      game->loadMenu.active = true;
      game->loadMenu.age = 0;
      game->loadMenu.arrow = 0;
    } else begin_prologue(game);
  }
}

/* $00:9535 and $02:D9D9 choose the villain before title setup clears
 * the encounter. The gravity room always uses first-form Frieza. */
static unsigned defeat_fighter(const FieldGame *game) {
  if(game->training.travelMode & 16) return F_FRIEZA1;
  unsigned map = game->objects.map;
  if((unsigned)game->building < BUILDING_COUNT) map = scenery_records[game->building].returnMap;
  BattleField field = map < MAP_COUNT ? battleFields[map] : NO_FIELD;
  if(field != NAMEK_FIELD && field != NAMEK_INTERIOR) return F_VEGETA;
  return defeat_cast[namek_defeat_scene(game->battle.encounter.enemies.slots[0].type)];
}

enum {
  LAST_STREAKS = 385, ZOOM_START = 465, CLOSE_UP = ZOOM_START+192,
  LETTERS_START = 681, LETTERS_SETTLED = LETTERS_START+43
};

/* Pose changes consume an extra display frame apiece. The counter
 * also stops while the close-up is loaded and for 65 blank frames. */
static unsigned approach_tick(unsigned frame) {
  return frame - (frame >= 145) - (frame >= 226);
}

/* $00:ABB5. Five stars start four frames apart. Each spends twelve
 * frames moving inward and twelve hidden before picking a new angle. */
static void advance_sparks(FieldGame *game, unsigned tick) {
  for(unsigned i = 0; i < 5; i++) {
    if(tick == 0) game->defeat.spark[i].age = 12+2*i;
    unsigned age = game->defeat.spark[i].age;
    if(!(tick&1)) {
      if(++age == 24 || age == 12) {
        age = 0;
        game->defeat.spark[i].radius = 128;
        game->defeat.spark[i].angle = next_random(&game->stars.seed);
      }
      game->defeat.spark[i].age = age;
    }
    if(age < 12 && game->defeat.spark[i].radius)
      game->defeat.spark[i].radius -= 8;
  }
}

static bool large_frieza(unsigned fighter) {
  return fighter == F_FRIEZA2 || fighter == F_FRIEZA3;
}

static void advance_defeat(FieldGame *game) {
  unsigned frame = game->openingTick;
  /* The two largest forms need an extra frame for the turn and
   * two more for the close-up upload. The stars pause with the pose. */
  if(large_frieza(game->defeat.fighter)) {
    if(frame == 145) game->defeat.uploadWait = 1;
    if(frame == LAST_STREAKS+1) game->defeat.uploadWait = 2;
  }
  if(frame >= LETTERS_START) {
    game->defeat.scale = frame >= LETTERS_SETTLED ? 258 : (frame-LETTERS_START)*6;
    if(frame >= LETTERS_START+2) advance_sparks(game,frame-LETTERS_START-2);
  } else if(frame >= ZOOM_START) {
    if(frame > ZOOM_START && frame < CLOSE_UP)
      advance_sparks(game,frame-ZOOM_START-1);
    int scale = game->defeat.scale;
    if(frame == ZOOM_START) game->defeat.scale = 16384;
    else if(frame > ZOOM_START+64)
      game->defeat.scale = scale <= 256 ? 256 : scale-(scale>>5)-4;
  } else if(frame <= LAST_STREAKS+1 && frame != 145 && frame != 226) {
    unsigned tick = approach_tick(frame)-1;
    move_stars(&game->stars,tick);
    int center = game->defeat.centerX;
    if(tick >= 128 && center >= -64) {
      int distance = tick < 224 ? center-128 : 128-center;
      if(distance || tick >= 224)
        game->defeat.centerX -= 2*((distance/4+1+(int)(tick%4))/4);
    }
  }
}

bool begin_game_over(FieldGame *game) {
  unsigned fighter = defeat_fighter(game);
  uint16_t seed = game->battle.rng.first;
  if(!start_title(game)) return false;
  game->opening = GAME_OVER;
  game->defeat.fighter = fighter;
  game->defeat.centerX = 320;
  seed_stars(&game->stars,seed);
  /* The smaller first-form pose is ready one frame earlier. */
  if(fighter == F_FRIEZA1) {
    game->openingTick = 1;
    advance_defeat(game);
  }
  return true;
}

void step_opening(FieldGame *game, FieldControls controls) {
  if(game->titleMenu.active) {
    choose_start(game,controls);
    return;
  }
  if(game->opening == GAME_OVER) {
    if(controls.interact || controls.menu || controls.leave) {
      game->opening = TITLE_SCREEN;
      game->openingTick = 0;
    } else if(game->defeat.uploadWait) {
      game->defeat.uploadWait--;
    } else {
      if(game->openingTick == LETTERS_SETTLED+24) game->openingTick -= 24;
      game->openingTick++;
      advance_defeat(game);
    }
    return;
  }
  if(controls.leave) {
    game->opening = PLAYING;
    return;
  }
  game->openingTick++;
  switch(game->opening) {
    case CLOUD_FLIGHT:
      if(controls.interact || game->openingTick >= 1025) {
        game->opening = TITLE_SCREEN;
        game->openingTick = 0;
      }
      break;
    case TITLE_SCREEN:
      if(controls.interact) {
        begin_prologue(game);
      } else if(game->openingTick == 512) {
        game->opening = TITLE_RECAP;
        game->openingTick = 0;
      }
      break;
    case TITLE_RECAP:
      if(controls.interact || game->openingTick == RECAP_DURATION) {
        /* The flight consumes 145 visible launches and two more draws
         * during the transition. Keep this stream separate from combat. */
        if(!controls.interact)
          for(unsigned i = 0; i < 147; i++) next_random(&game->cloudSeed);
        game->opening = controls.interact ? TITLE_SCREEN : CLOUD_FLIGHT;
        game->openingTick = 0;
      }
      break;
    case RADITZ_ARRIVES:
      approach_raditz(&game->raditzCamera,game->openingTick);
      if(controls.interact || game->openingTick >= RADITZ_ENTRY) {
        for(unsigned t = game->openingTick+1; t < RADITZ_ENTRY; t++)
          approach_raditz(&game->raditzCamera,t);
        game->opening = OPENING_STORY;
        game->openingTick = 0;
      }
      break;
    case OPENING_STORY:
      /* While the message window opens, the frame clock keeps
       * running but the flight motion pauses. The three portraits
       * on page two appear 32 frames apart before its window opens. */
      if(!((game->openingPage == 0 && game->pageTick == 0) ||
           (game->openingPage == 1 && game->pageTick >= 98 && game->pageTick < 106) ||
           (game->openingPage == 2 && game->pageTick >= 2 && game->pageTick < 10)))
        hover_raditz(&game->raditzCamera,RADITZ_ENTRY+game->openingTick);
      if(controls.interact) {
        game->soundCue = CUE_CONFIRM;
        game->pageTick = 0;
        if(++game->openingPage == 3) {
          /* The confirmation advances the camera, then only the pan.
           * Closing the window takes one to four zoom steps. */
          hover_raditz(&game->raditzCamera,RADITZ_ENTRY+game->openingTick+1);
          pan_raditz(&game->raditzCamera,RADITZ_ENTRY+game->openingTick+2);
          while(game->raditzCamera.scale >= 240) game->raditzCamera.scale -= 4;
          game->raditzCamera.zoomStage = 3;
          game->opening = RADITZ_DEPARTS;
          game->openingTick = 0;
        }
      } else if(game->pageTick < 256) game->pageTick++;
      break;
    case RADITZ_DEPARTS:
      if(controls.interact || depart_raditz(&game->raditzCamera)) game->opening = PLAYING;
      break;
    case GAME_OVER: case PLAYING: break;
  }
}

static void title_line(FieldScreen screen, int top, const uint8_t *line, unsigned width) {
  for(unsigned i = 0; i < width; i++)
    for(int y = 0; y < 8 && top+y < FIELD_HEIGHT; y++)
      for(int x = 0; x < 8; x++) {
        char ink = titleFont[line[i]][y][x];
        if(ink != '0') color_pixel(screen[top+y][40+i*8+x],ink == '3' ? 32767 : 31744);
      }
}

static void title_choice(const FieldGame *game, FieldScreen screen) {
  unsigned age = game->titleMenu.age;
  uint8_t letters[TITLE_OPTIONS];
  title_options(letters);
  /* $00:AA70 expands the visible strip by two scanlines per frame.
   * When HDMA ends the entire four-row background becomes visible. */
  unsigned first = age < TITLE_REVEAL ? 216-age : 192;
  unsigned end = age < 8 ? 216+age : 224;
  for(unsigned y = first; y < end; y++) {
    memset(screen[y],0,sizeof screen[y]);
    if(y < 200 || y >= 216) continue;
    for(unsigned i = 0; i < TITLE_OPTIONS; i++) {
      unsigned tile = letters[i];
      if(y >= 208 && tile != 1) tile += 16;
      for(unsigned x = 0; x < 8; x++) {
        unsigned ink = titleFont[tile][y%8][x]-'0';
        if(ink) color_pixel(screen[y][32+i*8+x],title_menu_colors[3+ink]);
      }
    }
  }
  if(age <= TITLE_REVEAL || game->titleMenu.moving) return;
  unsigned phase = 512-game->openingTick+age-TITLE_REVEAL;
  unsigned arrow = 0x33+((phase>>3)&1);
  unsigned left = game->titleMenu.resume ? 136 : 24;
  for(unsigned y = 0; y < 8; y++)
    for(unsigned x = 0; x < 8; x++) {
      unsigned ink = titleFont[arrow][y][x]-'0';
      if(ink) color_pixel(screen[200+y][left+x],title_menu_colors[15+ink]);
    }
}

static bool title(const FieldGame *game, FieldScreen screen, unsigned tick) {
  TitleText text;
  if(!title_text(&text)) return false;
  paint_strip(screen,33,16,sizeof titleLogo[0]-1,COUNT(titleLogo),(const char *)titleLogo,
              (tick < 32 ? titleDim : titleBright)+1);
  /* Ten separate balls fan out from a single point at the left edge. */
  for(int i = 9; i >= 0; i--) {
    /* Every fourth frame gives each successive ball a one-pixel lead. */
    int rise = 10*(int)(tick/4) + (tick%4 == 3 ? i : 0);
    if(rise > 72) rise = 72;
    int left = -8+(56+16*i)*rise/72;
    int top = 201-rise;
    for(int y = 0; y < 16; y++)
      paint_strip(screen,left,top+y,16,1,&titleBalls[y][16*i],titleSpriteColors+1);
  }
  for(unsigned i = COUNT(spark); i > 0; i--) {
    Spark s = spark[i-1];
    if(s.tick != tick) continue;
    for(int y = 0; y < 8; y++)
      for(int x = 0; x < 8; x++) {
        char ink = titleShine[s.cell][s.flipY ? 7-y : y][s.flipX ? 7-x : x];
        if(ink != '.') color_pixel(screen[s.y+y][s.x+x],titleSpriteColors[ink-'A'+1]);
      }
  }
  if(tick > 57) {
    int left = tick < 85 ? 256-8*((int)tick-57) : tick < 91 ? 41+(int)tick-85 : 47;
    paint_strip(screen,left,144,160,40,(const char *)titleSubtitle,titleSubtitleColors+1);
  }
  if(game && game->titleMenu.active) {
    title_choice(game,screen);
    return true;
  }
  if(tick >= 90) {
    int top = tick < 146 ? 240-((int)tick-90) : 184;
    for(int i = 0; i < 3; i++) title_line(screen,top+16*i,text.credits[i],TITLE_CREDIT_WIDTH);
  }
  if(tick >= 146 && tick < 512 && !(tick&8)) title_line(screen,112,text.prompt,TITLE_PROMPT_WIDTH);
  return true;
}

static void speed_lines_until(FieldScreen screen, unsigned tick, uint16_t color, int limit) {
  /* Quadrants can update on different frames. Read across each row. */
  static const uint8_t lengths[6][4] = {
    {STREAK_SHORT,STREAK_LONG,STREAK_SHORT,STREAK_LONG},
    {STREAK_SHORT,STREAK_LONG,STREAK_SHORT,STREAK_SHORT},
    {STREAK_SHORT,STREAK_SHORT,STREAK_SHORT,STREAK_SHORT},
    {STREAK_MIDDLE,STREAK_MIDDLE,STREAK_MIDDLE,STREAK_MIDDLE},
    {STREAK_MIDDLE,STREAK_MIDDLE,STREAK_LONG,STREAK_MIDDLE},
    {STREAK_LONG,STREAK_LONG,STREAK_LONG,STREAK_LONG}
  };
  static const unsigned cycle[12] = {0,0,1,2,2,3,3,4,4,4,5,5};
  unsigned frame = cycle[tick%12];
  for(unsigned q = 0; q < 4; q++) {
    const StreakLayout *layout = &streaks[lengths[frame][q]];
    for(unsigned i = 0; i < layout->count; i++) {
      StreakPart part = layout->parts[i];
      for(int y = 0; y < 16; y++) {
        int row = 64+part.y+y;
        int dy = (q&2) ? 256-row : 1+row;
        if(dy >= limit) continue;
        for(int x = 0; x < 16; x++) {
          unsigned tile = part.tile+16*(y/8)+x/8;
          if(!(streakTiles[tile][y%8] & (128>>(x%8)))) continue;
          int col = 64+part.x+x;
          color_pixel(screen[dy][(q&1) ? 255-col : col],color);
        }
      }
    }
  }
}

static void speed_lines(FieldScreen screen, unsigned tick, uint16_t color) {
  speed_lines_until(screen,tick,color,FIELD_HEIGHT);
}

/* Sample a plane using the console's quarter-pixel scanline rounding.
 * The horizontal and vertical offsets are relative to the pivot. */
static void project_row(FieldScreen screen, int y, int scale, int tilt, int h, int v,
                        int originX, int originY, int width, int height,
                        const char *art, const uint16_t *colors) {
  int u = originX*256 + ((scale*h)&~63) + ((tilt*y)&~63) + ((tilt*v)&~63);
  int w = originY*256 + ((-tilt*h)&~63) + ((scale*y)&~63) + ((scale*v)&~63);
  for(int x = 0; x < FIELD_WIDTH; x++, u += scale, w -= tilt) {
    if(u < 0 || w < 0 || u >= width*256 || w >= height*256) continue;
    char ink = art[(w/256)*(width+1)+u/256];
    if(ink != '.') color_pixel(screen[y][x],colors[ink-'A']);
  }
}

#include "defeat_art.inc"

static void paint_star(FieldScreen screen, int x, int y, unsigned tile) {
  if(y >= 4 && y < 244)
    paint_strip(screen,x-4,y-3,8,8,(const char *)stars[tile],defeatStarColors);
}

void paint_stars(FieldScreen screen, const StarField *field) {
  for(unsigned i = 0; i < FLIGHT_STARS; i++)
    paint_star(screen,field->x[i],field->y[i],i%6);
}

/* Sample the 28 by 15 tile sign directly. The screen pivot is
 * (128,120) and the first cell starts at (16,64) on the plane. */
static void draw_game_over(FieldScreen screen, int scale) {
  for(int y = 1; y < FIELD_HEIGHT; y++) {
    int v = (120-64)*256 + ((scale*y)&~63) + ((-120*scale)&~63);
    if(v < 0 || v >= 120*256) continue;
    int row = v/256;
    for(int x = 0; x < FIELD_WIDTH; x++) {
      int u = (128-16)*256 + (x-128)*scale;
      if(u < 0 || u >= 224*256) continue;
      int col = u/256;
      unsigned tile = gameOverLayout[row/8][col/8];
      char ink = defeatLetters[tile][row%8][col%8];
      if(ink != '.') color_pixel(screen[y][x],defeatLettersColors[ink-'A']);
    }
  }
}

static bool render_defeat(const FieldGame *game, FieldScreen screen) {
  memset(screen,0,sizeof(FieldScreen));
  unsigned frame = game->openingTick;
  unsigned fighter = game->defeat.fighter;
  if(frame < ZOOM_START) {
    if(!frame || frame > LAST_STREAKS) return true;
    paint_stars(screen,&game->stars);
    unsigned tick = approach_tick(frame)-1;
    if(frame == LAST_STREAKS) {
      /* The last frame is cut short when the graphics upload begins. */
      unsigned blank = large_frieza(fighter) ? 91 : fighter == F_FRIEZA4 ? 82 : 78;
      memset(screen[blank],0,(FIELD_HEIGHT-blank)*sizeof screen[0]);
      return true;
    }
    if(tick < 128) return true;
    unsigned slot = tick >= 144 && tick < 224 ? 9 : 2;
    bool flip = tick < 176 || tick >= 208;
    FighterSprite sprite = fighter_sprites[fighter];
    const PoseLayout *layout = fighter_pose_layout(sprite.sheet,slot);
    SpriteTile tiles[MAX_POSE_TILES];
    unsigned count = read_fighter_pose(sprite.sheet,slot,tiles,MAX_POSE_TILES);
    /* Vegeta's approach loads 17 tiles but displays only the first 14. */
    if(!pose_fits(layout,count)) return false;
    for(unsigned i = 0; i < layout->count; i++) {
      PosePiece piece = pose_piece(layout,i);
      bool mirror = flip != !!(piece.flips & POSE_FLIP_X);
      PoseOffset offset = layout->tiles[i];
      int left = game->defeat.centerX+(flip ? -8-offset.x : offset.x);
      int top = 129+offset.y;
      for(int y = 0; y < 8; y++) {
        if(top+y < 1 || top+y >= FIELD_HEIGHT) continue;
        for(int x = 0; x < 8; x++) {
          unsigned ink = tiles[piece.tile][piece.flips & POSE_FLIP_Y ? 7-y : y][mirror ? 7-x : x];
          if(ink && left+x >= 0 && left+x < FIELD_WIDTH)
            color_pixel(screen[top+y][left+x],fighter_colors[sprite.colors][ink]);
        }
      }
    }
    return true;
  }
  if((frame > ZOOM_START && frame < CLOSE_UP) || frame >= LETTERS_START+2) {
    for(int i = 4; i >= 0; i--) {
      unsigned age = game->defeat.spark[i].age;
      if(age >= 6) continue;
      int radius = game->defeat.spark[i].radius;
      unsigned angle = game->defeat.spark[i].angle;
      paint_star(screen,128+radius*flight_sine(angle)/256,120+radius*flight_sine(angle+64)/256,age);
    }
  }
  const FlightStyle *style = &flightStyles[battle_flyer(fighter)];
  const FlightDrawing *art = &flightDrawings[style->drawing];
  int scale = game->defeat.scale;
  /* The drawing switches from the scaling background to stationary
   * sprites while the same plane is reused for the lettering. */
  if(frame >= CLOSE_UP)
    paint_strip(screen,art->left,art->top,art->width,art->height,art->pixels,style->colors+1);
  else
    for(int y = 1; y < FIELD_HEIGHT; y++)
      project_row(screen,y,scale,0,-128,-120,128-art->left,120-art->top,
                  art->width,art->height,art->pixels,style->colors+1);
  if(frame >= LETTERS_START && scale) draw_game_over(screen,scale);
  return true;
}

static void fly_in(FieldScreen screen, Flyer id, FlightPose pose) {
  const FlightStyle *style = &flightStyles[id];
  const FlightDrawing *art = &flightDrawings[style->drawing];
  int cx = pose.centerX, cy = 256-cx;
  for(int y = 1; y < FIELD_HEIGHT; y++)
    project_row(screen,y,pose.scale,pose.tilt,pose.panX-cx,pose.panY-cy,
                cx-art->left,cy-art->top,art->width,art->height,art->pixels,style->colors+1);
}

/* Sixteen tiles arrive per frame. The new layout can refer to a slot
 * that still contains part of an earlier fighter. */
static void load_entry_pixels(char *pixels, unsigned member, unsigned loaded) {
  const char *source[FLIGHT_MAX_TILES] = {0};
  int stride[FLIGHT_MAX_TILES];
  for(unsigned i = 0; i <= member; i++) {
    unsigned id = flightStyles[forceEntries[i].flyer].drawing;
    const FlightDrawing *art = &flightDrawings[id];
    const FlightSheet *sheet = &flyerSheets[id];
    int pitch = art->width+1;
    if(i < member) memset(source,0,sheet->count*sizeof *source);
    for(int y = 0; y < art->height; y += 8) {
      const FlightStrip *row = &sheet->rows[y/8];
      unsigned x = row->left*8;
      for(unsigned r = 0; r < COUNT(row->runs); r++) {
        const FlightRun *run = &row->runs[r];
        for(unsigned j = 0; j < run->length; j++, x += 8) {
          unsigned tile = run->mode == FLIGHT_LITERAL ? run->indices[j] :
                          run->indices[0]+(run->mode == FLIGHT_ASCENDING ? j : 0);
          if(tile == FLIGHT_GAP) continue;
          if(i < member) {
            source[tile] = art->pixels+y*pitch+x;
            stride[tile] = pitch;
          } else if(tile >= loaded) {
            for(unsigned k = 0; k < 8; k++) {
              char *dest = pixels+(y+k)*pitch+x;
              if(source[tile]) memcpy(dest,source[tile]+k*stride[tile],8);
              else memset(dest,'.',8);
            }
          }
        }
      }
    }
  }
}

void paint_force_entry(FieldScreen screen, unsigned member, const ForceCamera *camera) {
  if(member >= FORCE_COUNT || (camera->transition && member == FORCE_COUNT-1)) return;
  const FlightStyle *style = &flightStyles[forceEntries[member].flyer];
  const FlightDrawing *art = &flightDrawings[style->drawing];
  for(int y = 1; y < FIELD_HEIGHT; y++)
    for(int x = 0; x < FIELD_WIDTH; x++) color_pixel(screen[y][x],0x0fa8);
  if(camera->tick < 4 || camera->transition) return;
  /* The streak clock continues across changes of fighter. */
  static const unsigned streakPhase[] = {4,11,10,9,8};
  if(camera->scale >= 224)
    speed_lines(screen,camera->tick+streakPhase[member],style->lineColor);
  /* At release the lines remain visible through scanline 88. */
  else if(camera->scale == 223)
    speed_lines_until(screen,camera->tick+streakPhase[member],style->lineColor,89);
  const char *pixels = art->pixels;
  char loading[113*80];
  unsigned loaded = 16*(camera->tick-1);
  if(loaded < flyerSheets[style->drawing].count) {
    memcpy(loading,pixels,(art->width+1)*art->height);
    load_entry_pixels(loading,member,loaded);
    pixels = loading;
  }
  int x = camera->pivotX, y = camera->pivotY;
  for(int line = 1; line < FIELD_HEIGHT; line++)
    project_row(screen,line,camera->display.xx,camera->display.xy,
                (member == 0 ? -32 : 0)-x,camera->scrollY-y,
                x-art->left,y-art->top,art->width,art->height,pixels,style->colors+1);
}

typedef struct {
  ApproachCamera nappa, vegeta;
  int split;
} SaiyanApproach;

/* $04:AF8C. The upper view shrinks a line at a time, then snaps to
 * 48 lines for the last part of Nappa's zoom. The final step leaves
 * one scanline above Vegeta. Both views hold still through the fade. */
static bool advance_approach(SaiyanApproach *view, unsigned tick) {
  ApproachCamera *upper = &view->nappa, *lower = &view->vegeta;
  if(lower->scale < 48) return false;
  if(tick%4 == 1 && upper->angle < 16) upper->angle++;
  if(upper->scale > 96) {
    upper->scale -= 8;
    if(upper->scale == 160) view->split = 48;
    else if(upper->scale < 512 && view->split > 1) view->split--;
  } else view->split = 1;

  lower->scale -= 7;
  if(lower->scale < 512 && tick%2 == 0) lower->angle--;
  if(lower->centerX < 128) lower->centerX++;
  lower->centerY++;
  return true;
}

/* The Saiyans share one flight plane. Its top half rotates toward Nappa
 * while the lower half follows Vegeta. The split moves upward as they
 * approach, until Vegeta fills the screen. */
void paint_saiyan_approach(FieldScreen screen, unsigned tick) {
  static const uint16_t opening[] = {
    0x5eb1,0x566f,0x5e71,0x5e71,0x5e71,0x5e71,0x66b3,0x6ef5,
    0x7737,0x7f79,0x7737,0x6ef5,0x66b3,0x5e71,0x562f,0x4ded,0x45ab,0x3d69,0x45ab,0x4dad,0x55af
  };
  SaiyanApproach view = {saiyanCameras[0],saiyanCameras[1],128};
  /* The background pulse freezes one tick after the last zoom step. */
  unsigned age = 0;
  while(age <= tick && advance_approach(&view,age)) age++;
  if(age > tick) age = tick;
  unsigned pulse = (age+15)%16;
  uint16_t color = age < 21 ? opening[age] : 0x3ca9+0x842*(pulse > 8 ? 16-pulse : pulse);
  for(unsigned y = 1; y < FIELD_HEIGHT; y++)
    for(unsigned x = 0; x < FIELD_WIDTH; x++) color_pixel(screen[y][x],color);
  if(tick && tick == age) speed_lines(screen,tick+5,0);
  int split = view.split;
  for(unsigned i = 0; i < 2; i++) {
    const FlightStyle *style = &flightStyles[i ? FLY_VEGETA : FLY_NAPPA];
    const FlightDrawing *art = &flightDrawings[style->drawing];
    ApproachCamera camera = i ? view.vegeta : view.nappa;
    FlightMatrix cameraPlane = flight_matrix(camera.angle,camera.scale,camera.scale);
    int x = camera.centerX, y = camera.centerY;
    int first = i && split > 0 ? split+1 : 1;
    int last = i ? FIELD_HEIGHT-1 : split;
    for(int line = first; line <= last; line++)
      project_row(screen,line,cameraPlane.xx,cameraPlane.xy,camera.screenX-x,camera.screenY-y,
                  x-art->left,y-art->top-(i ? 256 : 0),art->width,art->height,
                  art->pixels,style->colors+1);
  }
}

/* The camera accelerates in stages. Once the scale falls below 240
 * the fighter turns one step per frame, through the target angle. */
static FlightPose follow_up_pose(int bank, unsigned tick) {
  int scale = flight_scale(ZOOM_FIGHTER,tick);
  int offset = tick < 63 ? 64-(int)tick : 1;
  int direction = (bank > 0)-(bank < 0);
  int steps = tick > 60 ? (int)tick-60 : 0;
  int limit = direction*bank+1;
  int angle = direction*(steps < limit ? steps : limit);
  FlightMatrix plane = flight_matrix(angle,scale,scale);
  return (FlightPose){plane.xx,plane.xy,128,-direction*offset,-offset};
}

/* Goku banks into the camera on his way back from King Kai's planet.
 * The zoom follows the battle curve but straightens out sooner. */
void paint_goku_return(FieldScreen screen, unsigned tick) {
  const FlightStyle *style = &flightStyles[FLY_GOKU];
  for(unsigned y = 1; y < FIELD_HEIGHT; y++)
    for(unsigned x = 0; x < FIELD_WIDTH; x++) color_pixel(screen[y][x],style->colors[0]);
  if(tick) speed_lines(screen,tick+4,style->lineColor);
  int angle = tick < 46 ? style->bankAngle : tick < 65 ? (int)tick-65 : 0;
  int center = tick < 49 ? 128 : 176-(int)tick;
  int scale = flight_scale(ZOOM_FIGHTER,tick);
  FlightMatrix plane = flight_matrix(angle,scale,scale);
  fly_in(screen,FLY_GOKU,(FlightPose){plane.xx,plane.xy,center,0,0});
}

/* Four ticks each toward white, the original color, black and back.
 * At saturation the return ramp can stop one shade below the base. */
static unsigned pulse_color(unsigned color, unsigned tick) {
  unsigned result = 0;
  for(unsigned shift = 0; shift < 15; shift += 5) {
    int base = (color>>shift)&31, level = base;
    for(unsigned t = 0; t < tick; t++) {
      switch((t/4)%4) {
        case 0: level = level < 29 ? level+2 : 31; break;
        case 1:
          if(level > base) level -= 2;
          else if(level == base && level) level--;
          break;
        case 2: level = level > 2 ? level-2 : 0; break;
        case 3: level = level+2 < base ? level+2 : base; break;
      }
    }
    result |= (unsigned)level<<shift;
  }
  return result;
}

static bool follow_up_view(FieldScreen screen, Flyer id, unsigned tick, unsigned phase) {
  if((unsigned)id >= FLYER_COUNT || tick >= FOLLOW_UP_FRAMES) return false;
  const FlightStyle *style = &flightStyles[id];
  unsigned sky = pulse_color(style->colors[0],tick);
  memset(screen[0],0,sizeof screen[0]);
  for(unsigned y = 1; y < FIELD_HEIGHT; y++)
    for(unsigned x = 0; x < FIELD_WIDTH; x++) color_pixel(screen[y][x],sky);
  if(tick) speed_lines(screen,tick+phase,style->lineColor);
  fly_in(screen,id,follow_up_pose(style->bankAngle,tick));
  return true;
}

bool render_rush_close_up(FieldScreen screen, unsigned fighter, unsigned tick) {
  unsigned start = GINYU_WINDUP+(fighter == F_BURTER ? 17 : 14);
  if(tick >= start && tick < start+FOLLOW_UP_FRAMES)
    return follow_up_view(screen,battle_flyer(fighter),tick-start,1);
  memset(screen,0,sizeof(FieldScreen));
  return true;
}

bool render_cave_follow_up(FieldScreen screen, Flyer id, unsigned tick) {
  return follow_up_view(screen,id,tick,5);
}

bool render_follow_up(FieldScreen screen, Flyer id, unsigned tick) {
  return follow_up_view(screen,id,tick,8);
}

/* The beam cuts to black while the close-up loads. Its radial lines
 * start one frame earlier in the cycle than after a melee attack. */
bool render_beam_follow_up(FieldScreen screen, Flyer id, unsigned remaining) {
  if(remaining > FOLLOW_UP_FRAMES) {
    memset(screen,0,sizeof(FieldScreen));
    return true;
  }
  return follow_up_view(screen,id,FOLLOW_UP_FRAMES-remaining,7);
}

/* The camera holds for 18 frames, then dives in five stages. */
/* The approach and battle impacts share the same tiled plane,
 * palette and quarter-pixel scanline rounding around (128,128). */
static bool project_landscape(FieldScreen screen, ImpactView view, int scale, int tilt, bool flash) {
  ImpactArt art = impactArt[view];
  const ImpactSheet *sheet = &impactSheets[art.sheet];
  const uint16_t *colors = impactColors[art.palette];
  memset(screen[0],0,sizeof screen[0]);
  for(int y = 1; y < FIELD_HEIGHT; y++) {
    int u = 128*256-128*scale-128*tilt+((tilt*y)&~63);
    int v = 128*256-128*scale+128*tilt+((scale*y)&~63);
    for(int x = 0; x < FIELD_WIDTH; x++, u += scale, v -= tilt) {
      unsigned px = (unsigned)u/256, py = (unsigned)v/256;
      unsigned color = colors[0];
      if(px < 256 && py < 256) {
        unsigned tile = impactLayouts[art.layout][py/8][px/8];
        if(tile >= sheet->count) return false;
        char ink = sheet->tiles[tile][py%8][px%8];
        if(ink != '.') color = colors[ink-'A'+1];
      }
      color_pixel(screen[y][x],flash ? 32767 : color);
    }
  }
  return true;
}

/* Mode 7 looks down on the planet at a fixed angle. The inverse
 * magnification drops faster as the camera approaches the surface. */
bool paint_planet_approach(FieldScreen screen, unsigned tick) {
  if(tick >= PLANET_ZOOM_LENGTH) return false;
  int distance = flight_scale(ZOOM_PLANET,tick);
  FlightMatrix plane = flight_matrix(-20,distance,distance);
  if(!project_landscape(screen,KAI_PLANET,plane.xx,plane.xy,false)) return false;
  if(tick) speed_lines(screen,tick+5,0);
  return true;
}

bool render_impact(FieldScreen screen, ImpactScene scene, unsigned tick) {
  if((unsigned)scene.view >= IMPACT_VIEWS || (unsigned)scene.motion > SPIN_LEFT ||
     tick >= IMPACT_FRAMES) return false;
  int scale = flight_scale(ZOOM_IMPACT,tick);
  int spin = scene.motion == STRAIGHT_DOWN || tick <= 18 ? 0 : (int)tick-18;
  FlightMatrix plane = flight_matrix(scene.motion == SPIN_LEFT ? -spin : spin,scale,scale);
  bool flash = tick >= 56 && (tick%16 >= 8 || tick == 96);
  if(!project_landscape(screen,scene.view,plane.xx,plane.xy,flash)) return false;
  if(tick && tick < 56) speed_lines(screen,tick+7,0);
  return true;
}

/* Omit entire 16-pixel sprite rows that start above the display. */
static void cloud_strip(FieldScreen screen, int x, int y, int size,
                        const char *pixels, const uint16_t *colors) {
  if(y < 1) {
    int skip = (1-y+15)/16*16;
    if(skip >= size) return;
    paint_strip(screen,x,y+skip,size,size-skip,pixels+skip*(size+1),colors);
    return;
  }
  paint_strip(screen,x,y,size,size,pixels,colors);
}

#define CLOUD(art,x,y) cloud_strip(screen,x,y,COUNT(art),(const char *)art,cloudPalette+1)

/* A cloud appears every four frames, with a rest after every fifth
 * launch. Its angle comes from the low byte of the opening random stream. */
static void clouds(FieldScreen screen, unsigned tick, bool extraUpdate, uint16_t seed) {
  if(tick < 8) return;
  unsigned elapsed = tick-8;
  for(unsigned launch = 0; launch <= elapsed/4 && launch < 173; launch++) {
    if(launch%6 == 5) continue;
    unsigned angle = (uint8_t)-seed;
    next_random(&seed);
    unsigned age = elapsed-4*launch;
    if(age >= 12) continue;
    /* A held update when the riders arrive and a double update when
     * they leave affect only clouds that are already in flight. */
    int motion = (int)age;
    unsigned born = 8+4*launch;
    if(tick >= 509 && born < 509) {
      motion--;
    } else if(extraUpdate && born < 573) motion++;
    int radius = 120-8*motion;
    int x = 128+flight_sine(angle+64)*radius/256;
    int y = 121+flight_sine(angle)*radius/256;
    switch(age/2) {
      case 0: CLOUD(cloud0,x-32,y-32); break;
      case 1: CLOUD(cloud1,x-24,y-24); break;
      case 2: CLOUD(cloud2,x-20,y-20); break;
      case 3: CLOUD(cloud3,x-16,y-16); break;
      case 4: CLOUD(cloud4,x-8,y-8); break;
      case 5: CLOUD(cloud5,x-8,y-4); break;
    }
  }
}

static int zoom(int scale, unsigned frames) {
  while(frames--) scale -= scale/16+4;
  return scale;
}

static void riders(FieldScreen screen, unsigned tick) {
  if(tick < 446 || tick >= 598) return;
  int scale = 264, tilt = 0;
  if(tick < 507) scale = zoom(16384,tick-446);
  else if(tick == 540) scale = 256;
  else if(tick > 540 && tick < 572) {
    unsigned angle = (tick-541)*8;
    scale = flight_sine(angle+64);
    tilt = flight_sine(angle);
  } else if(tick >= 572) scale = zoom(264,tick-572);
  for(int y = 1; y < FIELD_HEIGHT; y++)
    project_row(screen,y,scale,tilt,-128,-120,32,48,72,COUNT(nimbus),(const char *)nimbus,nimbusPalette+1);
}

/* The logo flies up from the horizon. Decrease the slope of the depth
 * plane until every row has the same scale, then slide the logo up. */
static void rising_logo(FieldScreen screen, int tick) {
  int pitch = tick < 136 ? 20 : tick < 156 ? 156-tick : 0;
  int pivot = 164+(tick < 127 ? 4*(127-tick) : 0);
  int pan = tick < 128 ? 4*(128-tick) : tick < 165 ? 0 : tick < 229 ? tick-165 : 64;
  for(int y = 1; y < FIELD_HEIGHT; y++) {
    int depth = 64+(y-169)*pitch/16;
    if(depth <= 0) continue;
    project_row(screen,y,16384/depth,0,-128,pan-pivot,95,pivot-80,
                199,109,(const char *)titleLogo,titleDim+1);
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

static unsigned recap_tint(unsigned color, int amount) {
  unsigned result = 0;
  for(unsigned shift = 0; shift <= 10; shift += 5) {
    int component = (int)((color>>shift)&31)+amount;
    if(component > 0) result |= (unsigned)(component > 31 ? 31 : component)<<shift;
  }
  return result;
}

static bool render_recap(const Recap *scene, FieldScreen screen, unsigned tick) {
  memset(screen,0,sizeof(FieldScreen));
  if(tick < 30) {
    for(unsigned y = 1; y < FIELD_HEIGHT; y++)
      for(unsigned x = 0; x < FIELD_WIDTH; x++) screen[y][x][2] = 255;
    if(!title(NULL,screen,512)) return false;
    for(unsigned y = 1; y < FIELD_HEIGHT; y++)
      for(unsigned x = 0; x < FIELD_WIDTH; x++)
        for(unsigned c = 0; c < 3; c++) screen[y][x][c] = screen[y][x][c]*(15-tick/2)/15;
    return true;
  }
  if(tick < 44 || tick > 3510) return true;
  /* Full white lasts until the display blanks partway down the
   * final frame, leaving only the first 44 visible rows. */
  if(tick >= 3312) {
    memset(screen[1],255,sizeof screen[0]*(tick == 3510 ? 44 : FIELD_HEIGHT-1));
    return true;
  }
  unsigned frame = tick-44, step = recap_step(frame);
  int shade = step < 143 ? 0 : step < 165 ? -(int)((step-141)/2) : -12;
  if(frame >= 3237) shade = (int)frame-3237;
  /* Reversing and mirroring the side views completes the rotation. */
  static const uint8_t turn[24] = {0,0,0,1,2,2,2,3,4,4,4,5,4,4,4,3,2,2,2,1,0,0,0,6};
  unsigned angle = step%24;
  int top = (int)(step < 143 ? step : 143)-59;
  /* Two 256-pixel pages rise from below the screen. The second
   * overlaps the first by a single blank scanline. */
  int scroll = (int)(step/2)-71;
  for(int y = 1; y < FIELD_HEIGHT; y++) {
    unsigned row = ((y+8+step*16)/8)%32;
    int line = y+scroll-256;
    if(line >= 256) line += 1;
    for(int x = 0; x < FIELD_WIDTH; x++) {
      LightColumn light = scene->sky[row][x/8];
      unsigned ink = light.slit && x%8 == 3 ? 0 : light.shade;
      unsigned color = recapColors[(step+light.band)%6][ink];
      if(x >= 112 && x < 144 && y >= top && y < top+56 && (y-top)/8*8+top > 0) {
        int column = angle >= 12 && angle < 23 ? 143-x : x-112;
        char pixel = recapGoku[turn[angle]][y-top][column];
        if(pixel != '.') color = fighter_colors[COLORS_GOKU][pixel-'A'+1];
      }
      color = recap_tint(color,shade);
      if(line >= 0 && line < 512) {
        unsigned glyph = scene->lettering[line/8][x/8];
        if(titleFont[glyph][line%8][x%8] == '3') color = 32767;
      }
      color_pixel(screen[y][x],color);
    }
  }
  return true;
}

bool render_opening(const FieldGame *game, FieldScreen screen) {
  static const uint16_t flash[] = {
    30583,30583,30583,30583,32697,32763,32765,32767,30653,28539,26425,24311,22197,
    20083,17969,15855,17969,20081,22193,24241,26355,28469,30583,32697,30583,28469
  };
  unsigned tick = game->openingTick;
  if(game->opening == GAME_OVER) return render_defeat(game,screen);
  if(game->opening == TITLE_RECAP) return render_recap(&game->recap,screen,tick);
  bool logoScene = game->opening == TITLE_SCREEN || game->opening == CLOUD_FLIGHT;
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
  if(game->opening == CLOUD_FLIGHT) {
    if(tick < 760) {
      clouds(screen,tick,tick >= 573,game->cloudSeed);
      if(tick == 573) clouds(screen,tick,false,game->cloudSeed);
      if(tick) riders(screen,tick-1);
      memset(screen[0],0,sizeof screen[0]);
    } else rising_logo(screen,(int)tick-761);
  } else if(logoScene) return title(game,screen,tick);
  else {
    if(game->opening != RADITZ_DEPARTS)
      speed_lines(screen,tick + (game->opening == OPENING_STORY ? 0 : 6),32767);
    const struct RaditzCamera *camera = &game->raditzCamera;
    FlightMatrix plane = flight_matrix(camera->angle,camera->scale,camera->scale);
    fly_in(screen,FLY_RADITZ,(FlightPose){plane.xx,plane.xy,camera->centerX,camera->panX,camera->panY});
    if(game->opening == RADITZ_ARRIVES) {
      if(tick < 14)
        for(int y = 1; y < FIELD_HEIGHT; y++)
          for(int x = 0; x < FIELD_WIDTH; x++)
            for(int c = 0; c < 3; c++)
              screen[y][x][c] = screen[y][x][c]*(tick+1)/15;
    }
    else if(game->opening == OPENING_STORY) return narration(game,screen);
  }
  return true;
}
