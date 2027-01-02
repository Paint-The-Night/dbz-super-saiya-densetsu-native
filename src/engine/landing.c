#include <string.h>
#include "landing.h"
#include "melee.h"
#include "battle_screen.h"
#include "portraits.h"
#include "graphics.h"
#include "names.h"
#include "messages.h"
#include "sprites.h"
#include "profiles.h"

/* Larger drawings can delay the camera move by a frame. scrollLine
 * is the first scanline using the new shoreline position. */
typedef struct {
  unsigned delay, scrollLine, allyDelay, allyScrollLine;
} FallTiming;
#include "landing_art.inc"

static const BattleLandscape stages[LANDING_STAGES] = {
  [EARTH_SEA_STAGE] = {islandColors,coastalSkyColors,
    {islandsWest,islandsEast,upperSky,upperSky,horizonWest,horizonEast},32,sprayColors},
  [EARTH_PLAIN_STAGE] = {earthPlainColors,coastalSkyColors,
    {earthPlainWest,earthPlainEast,upperSky,upperSky,earthSkyWest,earthSkyEast},32,dustColors},
  [NAMEK_SEA_STAGE] = {namekIslandColors,skyColors,
    {islandsWest,islandsEast,upperSky,upperSky,namekSeaWest,namekSeaEast},32,namekSprayColors},
  [NAMEK_SHORE_STAGE] = {shoreColors,skyColors,
    {shoreLeft,shoreRight,upperSky,upperSky,skyLeft,skyRight},32,dustColors},
  [NAMEK_HILL_STAGE] = {shoreColors,skyColors,
    {shoreLeft,shoreRight,upperSky,upperSky,namekHillWest,namekHillEast},32,dustColors},
  [KAI_HOUSE_STAGE] = {kaiGroundColors,kaiSkyColors,
    {kaiWest,kaiEast,upperSky,upperSky,upperSky,upperSky},32,dustColors},
  [NAMEK_ROCK_STAGE] = {shoreColors,skyColors,
    {namekPlainWest,namekPlainEast,upperSky,upperSky,namekRockWest,namekRockEast},32,dustColors}
};

/* $05:9A09 uses the original map page number before shared pages are resolved. */
LandingStage landing_stage(ImpactView view, unsigned page) {
  switch(view) {
    case KAI_PLANET: return KAI_HOUSE_STAGE;
    case EARTH_WATER: return EARTH_SEA_STAGE;
    case EARTH_CLIFF:
    case EARTH_LAND: return EARTH_PLAIN_STAGE;
    case NAMEK_WATER: return NAMEK_SEA_STAGE;
    case NAMEK_CLIFF:
    case NAMEK_LAND:
      if(page == 2 || page == 23 || (page >= 26 && page <= 29) ||
         (page >= 31 && page <= 40) || page == 87) return NAMEK_ROCK_STAGE;
      if(page == 21 || page == 22 || page == 25 || page == 30) return NAMEK_HILL_STAGE;
      return NAMEK_SHORE_STAGE;
    default: return LANDING_STAGES;
  }
}

#include "landscape_pages.inc"

const uint8_t landingIndex[LANDING_STAGES] = {
  [EARTH_SEA_STAGE]=9, [EARTH_PLAIN_STAGE]=7, [NAMEK_SEA_STAGE]=6,
  [NAMEK_SHORE_STAGE]=0, [NAMEK_HILL_STAGE]=2, [NAMEK_ROCK_STAGE]=4,
  [KAI_HOUSE_STAGE]=10
};

const uint8_t interiorChoices[INTERIOR_MAPS] = {
  13,13,13,13,14,13,15,13,18,13,17,13,18,13,16,18,
  13,19,13,18,13,13,13,13,13,13,18,13,13,13,13,13,13,13,18
};

/* The last five choices reuse earlier records with different map IDs. */
const uint8_t landscapeChoices[LANDSCAPE_CHOICES] = {
  0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,12,8,5,3,1
};

unsigned battle_landscape(BattleField field, bool water, bool gravity, unsigned map, unsigned page) {
  if(field == KAI_FIELD) return landingIndex[KAI_HOUSE_STAGE];
  if(gravity) return GRAVITY_LANDSCAPE;
  if(field == NO_FIELD || field == NAMEK_INTERIOR)
    return landscapeChoices[map < INTERIOR_MAPS ? interiorChoices[map] : 13];
  if(field == NAMEK_FIELD)
    return landingIndex[landing_stage(water ? NAMEK_WATER : NAMEK_LAND,page)];
  return landingIndex[water ? EARTH_SEA_STAGE : EARTH_PLAIN_STAGE];
}

bool landscape_layers(BattleLandscape *layers, unsigned index) {
  if(!layers || index >= BATTLE_LANDSCAPES) return false;
  if(index == GRAVITY_LANDSCAPE) {
    *layers = (BattleLandscape){gravityLandscapeColors,gravityLandscapeColors,
      {gravityFloor,gravityFloor,upperSky,gravityUpperEast,gravityLowerWest,gravityLowerEast},32,NULL};
    return true;
  }
  for(unsigned i = 0; i < LANDING_STAGES; i++) {
    if(landingIndex[i] != index) continue;
    *layers = stages[i];
    return true;
  }
  static const unsigned interiors[] = {1,3,5,8,12,13,14};
  for(unsigned i = 0; i < sizeof interiors/sizeof *interiors; i++) {
    if(interiors[i] != index) continue;
    *layers = (BattleLandscape){interiorColors[i][0],interiorColors[i][1],
      {interiorGround,interiorGround,interiorSky,interiorSky,interiorSky,interiorSky},21,NULL};
    return true;
  }
  return false;
}

bool load_gravity_floor(uint8_t tiles[GRAVITY_FLOOR_TILES][8][8]) {
  return load_strips(tiles,GRAVITY_FLOOR_TILES,4,gravityLandscapeTiles,14);
}

/* The west and east pages adjoin at x = 256. A ground row beyond
 * the bottom of the drawing leaves the sky visible across the screen. */
typedef struct {
  unsigned groundX, groundY, skyX, skyY;
  bool aboveHorizon;
} LandscapeRow;

static uint16_t landscape_color(const ChaseTiles *coast, const BattleLandscape *art,
                                const SpriteTile *ground, LandscapeRow row, unsigned x) {
  unsigned gx = (x+row.groundX)%512, sx = (x+row.skyX)%512;
  if(row.groundY < 168) {
    unsigned cell = art->pages[gx/256][row.groundY/8][gx%256/8];
    unsigned ink = landscape_ink(ground,cell,gx,row.groundY);
    if(ink) return art->groundColors[ink];
  }
  if(row.skyY/8 < art->skyRows) {
    unsigned page = (row.aboveHorizon ? 2 : 4)+sx/256;
    unsigned cell = art->pages[page][row.skyY/8][sx%256/8];
    unsigned ink = landscape_ink(coast->sky,cell,sx,row.skyY);
    if(ink) return art->skyColors[ink];
  }
  return art->groundColors[0];
}

static void paint_landscape_row(uint8_t screen[][256][3], unsigned y, const ChaseTiles *coast,
                                const BattleLandscape *art, const SpriteTile *ground, LandscapeRow row) {
  for(unsigned x = 0; x < 256; x++) {
    color_pixel(screen[y][x],y ? landscape_color(coast,art,ground,row,x) : 0);
  }
}

/* $05:9886. Training in the ship uses the foreground alone.
 * Indoors both layers stay aligned even when the party was flying. */
BattleCamera battle_camera(unsigned index, bool flying) {
  BattleCamera camera = {.showGround=true, .showSky=index != GRAVITY_LANDSCAPE};
  for(unsigned i = 0; i < LANDING_STAGES; i++) {
    if(index != landingIndex[i]) continue;
    camera.showGround = !flying;
    camera.skyY = flying ? 172 : 344;
    break;
  }
  return camera;
}

static LandscapeRow camera_row(BattleCamera camera, unsigned y) {
  unsigned sky = (camera.skyY+y)%512;
  return (LandscapeRow){camera.groundX,camera.showGround ? (camera.groundY+y)%256 : 256,
                        camera.skyX,camera.showSky ? sky%256 : 256,sky < 256};
}

static void paint_camera(uint8_t screen[][256][3], const ChaseTiles *coast,
                         const BattleLandscape *art, const SpriteTile *ground, BattleCamera camera) {
  for(unsigned y = 0; y < 168; y++)
    paint_landscape_row(screen,y,coast,art,ground,camera_row(camera,y));
}

bool draw_battle_view(uint8_t screen[][256][3], const ChaseTiles *coast,
                      const LandingTiles *tiles, unsigned index, BattleCamera camera) {
  BattleLandscape art;
  if(!screen || !coast || !tiles || !landscape_layers(&art,index)) return false;
  SpriteTile floor[GRAVITY_FLOOR_TILES];
  const SpriteTile *ground = coast->shore;
  if(index == GRAVITY_LANDSCAPE) {
    if(!load_gravity_floor(floor)) return false;
    ground = (const SpriteTile *)floor;
  } else if(index == landingIndex[KAI_HOUSE_STAGE]) ground = tiles->lawn;
  for(unsigned y = 0; y < 168; y++) {
    LandscapeRow row = camera_row(camera,y);
    /* Exports include the first scanline, blanked during battle. */
    for(unsigned x = 0; x < 256; x++)
      color_pixel(screen[y][x],landscape_color(coast,&art,ground,row,x));
  }
  return true;
}

/* The foreground wraps after two pages. The sky scrolls through four
 * pages and shows through the foreground's transparent pixels. */
bool draw_battle_landscape(uint8_t screen[][256][3], const ChaseTiles *coast,
                           const LandingTiles *tiles, unsigned index,
                           unsigned groundX, unsigned groundY, unsigned skyX, unsigned skyY) {
  BattleCamera camera = {groundX,groundY,skyX,skyY,true,true};
  return draw_battle_view(screen,coast,tiles,index,camera);
}

static unsigned fall_sheet(unsigned fighter) {
  if(fighter >= REV1_ENEMIES || !fighter_sprites[fighter].colors) return SHEET_COUNT;
  return base_fighter_sheet(fighter_sprites[fighter].sheet);
}

static unsigned fall_delay(unsigned sheet, bool allyTarget, bool kai) {
  const FallTiming *layout = &fallTiming[sheet];
  if(allyTarget) return layout->allyDelay;
  if(kai && (sheet == SHEET_PICCOLO || sheet == SHEET_NAIL || sheet == SHEET_TIEN)) return 1;
  return layout->delay;
}

unsigned landing_duration(LandingStage stage, unsigned fighter, bool allyTarget) {
  if((unsigned)stage >= LANDING_STAGES) return 0;
  unsigned sheet = fall_sheet(fighter);
  if(sheet >= SHEET_COUNT || !fighter_pose_layout(sheet,POSE_FALL)) return 0;
  NameBuffer storage;
  TextSpan name;
  if(!dialogue_insert(&name,&storage,0x8000|fighter) || name.size > 8) return 0;
  /* With the recorded confirm timing, short names reach the same advance
   * window. Longer names keep the panel open for another frame per glyph. */
  bool kai = stage == KAI_HOUSE_STAGE;
  unsigned length = name.size+fall_delay(sheet,allyTarget,kai);
  if(kai) return 185+(length+allyTarget)/2;
  if(allyTarget && length <= 2) return 190;
  unsigned base = allyTarget ? 191 : 192;
  if(length <= 4) return base;
  return length <= 6 ? base+1 : base+1+length-6;
}

bool load_formation_tiles(SpriteTile tiles[FORMATION_TILES]) {
  if(!tiles || !load_strips(tiles,6,4,formationBase,1) ||
     !load_strips(tiles+6,2,4,shadow,1)) return false;
  memset(tiles[8],1,sizeof tiles[8]);
  return true;
}

bool load_landing_tiles(LandingTiles *tiles) {
  return load_strips(tiles->lawn,115,4,kaiGround,15) &&
         load_strips(tiles->debris,288,4,debris,36) &&
         load_strips(tiles->shadow,2,4,shadow,1);
}

/* The first camera move can split the near and far layers across
 * scanlines. Some drawings expose a partly updated offset for one line. */
typedef struct {
  unsigned groundLine, skyLine;
  bool groundStep, groundShift, skyStep, skyShift;
} CameraStart;

static CameraStart camera_start(unsigned fighter, unsigned sheet, bool allyTarget) {
  const FallTiming *layout = &fallTiming[sheet];
  if(!allyTarget) {
    unsigned line = fighter == F_GOHAN102 ? 108 : layout->scrollLine;
    return (CameraStart){.groundLine=line,.skyLine=line+!layout->delay};
  }
  unsigned line = layout->allyScrollLine;
  if(fighter == F_GOHAN102) line = 42;
  if(fighter == F_FRIEZA78 || fighter == F_FRIEZA99) line = 135;
  CameraStart start = {.groundLine=line,.skyLine=line};
  start.groundStep = fighter == F_VEGETA || fighter == F_VEGETA74 || fighter == F_VEGETA80;
  start.skyStep = fighter == F_KINGKAI || fighter == F_KRILLIN64 || fighter == F_GINYU98;
  start.skyShift = sheet == SHEET_KRILLIN && !start.skyStep;
  if(sheet == SHEET_VEGETA || sheet == SHEET_TIEN || start.skyShift ||
     (sheet == SHEET_NAIL && fighter != F_TSUMURI) || line == 135) start.skyLine++;
  return start;
}

/* On King Kai’s planet the first frame starts two pixels lower.
 * The house and sky can start moving on different scanlines. */
static CameraStart kai_camera(unsigned fighter, unsigned sheet, bool allyTarget) {
  CameraStart start = camera_start(fighter,sheet,allyTarget);
  if(allyTarget) {
    start.groundStep = false;
    start.skyStep = (sheet == SHEET_KRILLIN && fighter != F_KRILLIN64) ||
                    fighter == F_TSUMURI || fighter == F_PICCOLO101;
    start.skyShift = fighter == F_KINGKAI;
    if(fighter == F_MAIMA) start.groundLine++;
    start.skyLine = start.groundLine + (sheet == SHEET_TIEN || sheet == SHEET_VEGETA ||
                    start.skyShift || (sheet == SHEET_NAIL && fighter != F_MAIMA));
  } else {
    if(fall_delay(sheet,false,true) && !fallTiming[sheet].delay) start.groundLine = 1;
    start.skyLine = start.groundLine + (sheet == SHEET_GOHAN ||
                    sheet == SHEET_RECOOME || sheet == SHEET_BURTER);
    start.groundStep = (sheet == SHEET_RADITZ && fighter != F_RADITZ96) || sheet == SHEET_NAPPA;
    if(start.groundStep) start.groundLine--;
    start.groundShift = fighter == F_RADITZ96;
    start.skyShift = sheet == SHEET_GOHAN && fighter != F_GOHAN;
  }
  return start;
}

static void draw_landscape(uint8_t screen[][256][3], const ChaseTiles *coast,
                       const BattleLandscape *art, const SpriteTile *ground, unsigned tick, CameraStart start) {
  unsigned initial = art == &stages[KAI_HOUSE_STAGE] ? 11 : 13;
  unsigned shake = ((tick >= 34 && tick < 45) || (tick >= 57 && tick < 67) ||
                    (tick >= 71 && tick < 75) || (tick >= 79 && tick < 83)) ? 2 : 0;
  for(unsigned y = 0; y < 168; y++) {
    /* The initial camera move starts mid-scan, sometimes a line earlier on the near plane. */
    unsigned near = (y+256-(tick == 0 || (tick == 1 && y < start.groundLine) ? initial : 8)-shake)%256;
    unsigned far = (y+(tick == 0 || (tick == 1 && y < start.skyLine) ? 332 : tick <= 2 ? 338 : 344)-shake)%256;
    bool split = tick == 1 && y == start.groundLine;
    if(split && start.groundStep) near = y+1;
    if(split && start.skyStep) far = (y+1)%256;
    bool west = tick == 1 && start.groundShift && y+1 == start.groundLine;
    unsigned skyLeft = split && start.skyShift ? 249 : 256;
    LandscapeRow row = {west ? 1u : 256u,near,skyLeft,far,split && start.skyStep};
    paint_landscape_row(screen,y,coast,art,ground,row);
  }
}

/* $10:81ED. Shadow pieces run from right to left. The outer tiles
 * mirror across the centre and wider layouts repeat the inner tile. */
#define FLAT(x,tile) {x,-4,tile,0x30}
#define FLIPPED(x,tile) {x,-4,tile,0x70}
const ActorPose ground_effects[GROUND_EFFECTS] = {
  { (const SpritePart[]){FLAT(-4,247)}, 1, false },
  { (const SpritePart[]){
    {0,0,248,0xf0}, {0,-8,248,0x70},
    {-8,0,248,0xb0}, {-8,-8,248,0x30}}, 4, false },
  { (const SpritePart[]){
    {0,0,252,0x30}, {-8,0,251,0x30}, {0,-8,250,0x30}, {-8,-8,249,0x30}}, 4, false },
  { (const SpritePart[]){FLIPPED(0,253), FLAT(-8,253)}, 2, false },
  { (const SpritePart[]){FLIPPED(8,253), FLIPPED(0,254), FLAT(-8,254), FLAT(-16,253)}, 4, false },
  { (const SpritePart[]){FLAT(0,255), FLIPPED(16,253), FLIPPED(8,254),
                         FLAT(-8,255), FLAT(-16,254), FLAT(-24,253)}, 6, false },
  { (const SpritePart[]){FLIPPED(20,253), FLIPPED(12,254), FLAT(4,255),
                         FLAT(-4,255), FLAT(-12,255), FLAT(-20,254), FLAT(-28,253)}, 7, false },
  {0}
};
#undef FLAT
#undef FLIPPED

/* $05:C2B3 alternates the first two drawings every two frames. */
unsigned timed_ground_layout(unsigned effect, unsigned remaining) {
  if(!remaining || !effect) return EMPTY_SHADOW;
  if(effect == 0x80) return remaining/2%2;
  return effect < GROUND_EFFECTS ? effect : EMPTY_SHADOW;
}

/* $05:C341 tests first-form Frieza before reducing alternate records
 * to their base identity. The sprite sheet alone cannot tell them apart. */
static bool wide_shadow(unsigned fighter) {
  unsigned id = base_identity(fighter);
  return fighter != F_FRIEZA1 && id != F_CHIAOTZU && id != F_VEGETA && id != F_KINGKAI &&
         (id < F_KAIWAREMAN || id > F_KRILLIN) && (id < F_GULDO || id > F_PURIN);
}

unsigned shadow_layout(unsigned fighter, int height) {
  if(fighter >= REV1_ENEMIES || height < -4 || height >= 32) return EMPTY_SHADOW;
  unsigned layout = (wide_shadow(fighter) ? 6 : 5) - height/8;
  return layout < FIRST_SHADOW ? EMPTY_SHADOW : layout;
}

bool show_battle_shadows(unsigned action, unsigned scene, bool specialView) {
  if(action == 0x12) return false;
  if(!specialView || action >= 0x70) return true;
  if(action == 0x1f) return scene == 19 || scene == 23;
  return action < 0x15 || action == 0x1a || action == 0x1b;
}

static bool shadow_pixel(const SpriteTile edges[2], int x, unsigned y, int width) {
  int u = x < width/2 ? x : width-1-x;
  return u >= 16 || edges[u/8][y][u%8];
}

static const SpriteTile *ground_tiles(const ChaseTiles *coast, const LandingTiles *tiles, LandingStage stage) {
  return stage == KAI_HOUSE_STAGE ? tiles->lawn : coast->shore;
}

void draw_formation_shadows(BattleImage *image, const EnemyParty *party) {
  /* The standing scene uses black ink and the same two edge tiles as
   * the landing animation. Interior tiles are solid. */
  SpriteTile edges[2];
  if(!load_strips(edges,2,4,shadow,1)) return;
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
    FormationShadow shadow;
    if(!formation_shadow(&shadow,&party->slots[i],i)) continue;
    int width = shadow.tiles*8;
    for(unsigned y = 0; y < 8; y++)
      for(int x = 0; x < width; x++) {
        if(!shadow_pixel((const SpriteTile *)edges,x,y,width)) continue;
        int px = shadow.left+x, py = shadow.top+(int)y;
        if(px >= 0 && px < BATTLE_WIDTH && py >= 0 && py < SKY_ROWS*8)
          image->color[py][px] = 0;
      }
  }
}

static void draw_shadow(uint8_t screen[][256][3], const LandingTiles *tiles,
                        int left, unsigned top, int width) {
  for(unsigned y = 0; y < 8 && top+y < 168; y++)
    for(int x = 0; x < width; x++) {
      if(left+x >= 0 && left+x < 256 && shadow_pixel(tiles->shadow,x,y,width))
        color_pixel(screen[y+top][left+x],0x18c6);
    }
}

static bool falling_pose(uint8_t screen[][256][3], const LandingTiles *tiles,
                         unsigned fighter, unsigned sheet, bool allyTarget,
                         int centerY, bool entering, unsigned width, unsigned shadowY) {
  const PoseLayout *layout = fighter_pose_layout(sheet,POSE_FALL);
  const uint16_t *colors = fighter_colors[fighter_sprites[fighter].colors];
  SpriteTile pixels[MAX_POSE_TILES];
  if(!layout || read_fighter_pose(sheet,POSE_FALL,pixels,MAX_POSE_TILES) < layout->count) return false;
  if(width) {
    unsigned left = 128-width/2-(sheet == SHEET_KRILLIN || sheet == SHEET_GOKU ? 2 : 0);
    unsigned top = shadowY+fighter_layouts[fighter].anchor.y;
    draw_shadow(screen,tiles,left,top,width);
  }
  for(unsigned i = 0; i < layout->count; i++) {
    int top = centerY-layout->tiles[i].y;
    int left = 128+layout->tiles[i].x;
    if(top+8 > BATTLE_HEIGHT || left < 0 || left+8 > BATTLE_WIDTH) return false;
    /* The entry pass omits tiles starting above the visible area.
     * Later passes allow a tile to straddle the edge. */
    if(entering && top <= 0) continue;
    for(int y = 0; y < 8; y++) {
      if(top+y <= 0) continue;
      for(unsigned x = 0; x < 8; x++) {
        unsigned ink = pixels[i][7-y][x];
        unsigned column = left+x;
        if(ink) color_pixel(screen[top+y][allyTarget ? 255-column : column],colors[ink]);
      }
    }
  }
  return true;
}

static bool draw_fall(uint8_t screen[][256][3], const LandingTiles *tiles,
                      unsigned fighter, unsigned sheet, bool allyTarget, int tick) {
  bool wide = wide_shadow(fighter);
  unsigned width = tick >= 17 ? (wide ? 48 : 32) : (wide && tick == 16 ? 16 : 0);
  int drop = tick < 17 ? 9*(tick-17) : tick == 24 ? 7 : 0;
  return falling_pose(screen,tiles,fighter,sheet,allyTarget,98+drop,tick < 6,width,117);
}

/* When both fighters leave the shot, the camera follows the target.
 * The clouds move six pixels per step. The ground enters later and
 * moves fifteen pixels every two steps. The scroll can change mid-frame. */
bool draw_airborne_view(uint8_t screen[][256][3], const ChaseTiles *coast, const LandingTiles *tiles,
                        LandingStage stage, unsigned target, bool allyTarget, unsigned frame, unsigned offset, AttackView view) {
  if(!screen || !coast || (unsigned)stage >= KAI_HOUSE_STAGE || frame > AIRBORNE_PAN_FRAMES)
    return false;
  const BattleLandscape *art = &stages[stage];
  unsigned tick = frame ? frame-1 : 0;
  unsigned groundLine = allyTarget ? 100 : 92;
  unsigned skyLine = allyTarget ? 101 : 92;
  if(tick == 19) {
    groundLine = 168;
    skyLine = 0;
  } else if(tick == 20) {
    groundLine = allyTarget ? 49 : 0;
    skyLine = allyTarget ? 50 : 0;
  } else if(tick == 21) {
    groundLine = allyTarget ? 95 : 85;
    skyLine = allyTarget ? 95 : 86;
  } else if(allyTarget && tick == 25) {
    groundLine = skyLine = 103;
  } else if(tick == 26) {
    groundLine = allyTarget ? 106 : 94;
    skyLine = allyTarget ? 106 : 95;
  }
  for(unsigned y = 0; y < 168; y++) {
    /* The camera pauses for one update while the target stops falling.
     * A late scroll write advances only the rows below the split. */
    unsigned cloudStep = frame-(tick >= 19)+(tick >= 15 && y >= skyLine);
    unsigned cloud = 172+6*cloudStep;
    unsigned step = tick-(tick >= 20)+(y >= groundLine);
    /* The ground layer becomes visible at step 16, starting 88 pixels
     * above its first row. */
    unsigned near = tick < 16 ? 256 : (y+256-88+(step-16)*15/2)%256;
    unsigned skyLeft = 256, groundLeft = 256;
    /* A few lines catch the two halves of a scroll update. */
    if(allyTarget && y == 100) {
      if(tick == 15) cloud = 1;
      if(tick == 17 || tick == 23 || tick == 24) skyLeft = 249;
    }
    if(!allyTarget && y == 91) {
      if(view == OPENING_VIEW && (tick == 17 || tick == 24)) near = y+1;
      if((view == FAST_REUSED_VIEW && tick == 16) ||
         (view == REUSED_VIEW && (tick == 22 || tick == 23))) near = y+6;
      if(tick == 25) groundLeft = 1;
    }
    if(!allyTarget && tick == 26 && y == 94) skyLeft = 249;
    unsigned far = cloud+y;
    /* The near layer scrolls twice as far as the cloud layer. */
    LandscapeRow row = {(groundLeft+2*offset)%512,near,(skyLeft+offset)%512,far%256,far < 256};
    paint_landscape_row(screen,y,coast,art,coast->shore,row);
  }
  if(!frame) return true;
  unsigned sheet = fall_sheet(target);
  if(!tiles || sheet >= SHEET_COUNT) return false;
  int centerY = tick < 19 ? 9*(int)tick-66 : 105;
  unsigned width = frame == AIRBORNE_PAN_FRAMES && wide_shadow(target) ? 16 : 0;
  return falling_pose(screen,tiles,target,sheet,allyTarget,centerY,tick < 7,width,137);
}

/* During the descent the clouds advance three pixels per step. The ground
 * enters at step 34 and moves fifteen pixels every four steps. A zero
 * scanline means the camera holds its position for this frame. */
static LandscapeRow descent_row(unsigned tick, unsigned y, bool reverse, LandingStage stage, bool blocked) {
  static const unsigned pauses[] = {20,22,32,34,41,43,53};
  static const unsigned split[2][30] = {
    {132,129,129,129,134,134,0,42,0,168,135,134,134,139,139,0,43,0,132,129,129,132,136,142,0,62,0,156,139,147},
    {27,126,127,127,132,132,0,115,0,51,128,129,129,134,134,0,136,0,27,126,127,130,135,140,0,155,0,62,138,147}
  };
  unsigned step = tick < 15 ? 0 : tick-14;
  for(unsigned i = 0; i < sizeof pauses/sizeof pauses[0]; i++) step -= tick >= pauses[i];
  unsigned near = 256, left = 256, skyLeft = 256;
  bool shortGround = false, shortSky = false;
  if(tick >= 55) {
    step = 33;
    for(unsigned i = 0; i < tick-55; i++) step += split[reverse][i] != 0;
    unsigned line = split[reverse][tick-55];
    unsigned groundStep = step+(line && y >= line);
    step = groundStep;
    /* A scroll change can start one line earlier on the near plane. */
    if(line && y+1 == line) {
      bool shiftSky = tick == 68 || tick == 69 || (!reverse && (tick == 59 || tick == 60));
      bool namek = stage == NAMEK_SHORE_STAGE || stage == NAMEK_HILL_STAGE;
      shortGround = reverse ? tick == 56 || tick == 60 || tick == 74 || (tick == 59 && namek)
                            : tick == 65 || tick == 75 || tick == 78;
      if(shiftSky && !shortGround) skyLeft = 249;
      if(reverse && tick == 80) left = 1;
      if(blocked && reverse && namek) {
        if(tick == 56 || tick == 59 || tick == 74) shortGround = false;
        if(tick == 74 || tick == 80) left = tick == 74 ? 1 : 256;
      }
      shortSky = !reverse && tick == 82;
      if(tick == 59 || shiftSky || shortSky || (reverse ? tick == 77 || tick == 82 || tick == 83 :
                                  tick == 71 || tick == 76 || tick == 80)) groundStep++;
    }
    if(tick > 55 && groundStep >= 34) near = (y+256-88+(groundStep-34)*15/4)%256;
  }
  unsigned far = y+172+step*3;
  return (LandscapeRow){left,shortGround ? y+1 : near,skyLeft,shortSky ? y+1 : far%256,far < 256};
}

static void fighter_shadow(uint8_t screen[][256][3], const LandingTiles *tiles,
                           unsigned fighter, bool hero, bool moving, unsigned tick, unsigned grade) {
  unsigned sheet = fall_sheet(fighter);
  if(sheet >= SHEET_COUNT || tick < 77 || (!moving && tick >= 141)) return;
  static const unsigned heights[] = {159,156,152,152,148,148,144,141,137};
  unsigned top = tick >= 86 ? 133 : heights[tick-77];
  int width = tick >= 85 ? 56 : tick >= 83 ? 48 : tick >= 79 ? 32 : 16;
  if(!wide_shadow(fighter)) width -= tick >= 85 ? 8 : 16;
  int center = hero ? 112 : 144;
  if(sheet == SHEET_KRILLIN || sheet == SHEET_GOKU) center -= 2;
  if(moving && tick >= 120) {
    int shift = sideways_displacement((int)tick-120);
    if(grade == 2 && tick >= 157) shift = recovery_position(tick-157,hero)-136;
    if(grade == 3 && tick >= 159) shift = recoil_position(tick-159,hero)-136;
    center += hero ? -shift : shift;
  }
  draw_shadow(screen,tiles,center-width/2,top-22+fighter_layouts[fighter].anchor.y,width);
}

/* Follow the fall in half-speed steps. The reverse shot's scroll writes
 * arrive partway down the screen as the ground comes into view. */
static LandscapeRow drop_row(int tick, unsigned y, bool reverse) {
  int time = tick-reverse;
  unsigned left = tick >= (int)drop_cut(reverse)-2 ? 352 : 256;
  unsigned skyLeft = left;
  int sky = 172, ground = 0;
  if(time >= 183 && time < 214) sky += 6*((time-181)/2);
  if(time >= 214 && time < 231) {
    int step = (time-214)/2;
    unsigned split = step == 0 ? 42 : 46-(step+1)/2;
    bool late = reverse && time%2 == 0;
    int nearStep = step-(late && y < split);
    if(nearStep >= 0 && !(reverse && time == 214)) ground = -88+15*nearStep/2;
    sky = 274+6*(step-(late && y < split+(step > 0 && step < 7)));
  }
  if(time >= 231) {
    ground = -28;
    sky = 320;
    if(time >= 232+reverse) { ground = -23; sky = 326; }
    if(time >= 235) {
      if(time > 235 || !reverse || y >= 78) ground = -16;
      if(time > 235 || y >= (reverse ? 79 : 2)) sky = 332;
      if(time == 235 && reverse && y == 78) skyLeft = 249;
    }
    if(time > 237 || (time == 237 && y >= (reverse ? 74 : 14))) ground = -8;
    if(time > 237 || (time == 237 && y >= (reverse ? 74 : 15))) sky = 338;
    if(time >= 240) sky = 344;
  }
  return (LandscapeRow){left,ground ? (256+y+ground)%256 : 256,skyLeft,(y+sky)%256,y+sky < 256};
}

int drop_displacement(unsigned tick, bool reverse) {
  int age = (int)tick-252-reverse;
  int cut = drop_cut(reverse);
  if(age < 0) return 0;
  if((int)tick < cut) return 9*(age/2+!reverse);
  return -167+9*(((int)tick-cut)/2);
}

int drop_stop_position(unsigned tick, bool reverse, unsigned grade) {
  return grade == 2 ? recovery_position(tick-319-3*reverse,reverse) : 122;
}

static void drop_shadow(uint8_t screen[][256][3], const LandingTiles *tiles, unsigned fighter,
                        bool hero, bool reverse, unsigned tick, unsigned grade) {
  unsigned sheet = fall_sheet(fighter);
  int time = (int)tick-reverse;
  bool moving = hero == reverse;
  if(time < (reverse ? 234 : 236) || sheet >= SHEET_COUNT) return;
  if(!moving && tick >= drop_cut(reverse)) return;
  int top = time < 236 ? 153 : time < 238 ? 148 : time < 240 ? 141 : 133;
  int width = time < 236 ? 16 : time < 240 ? 32 : 48;
  if(!wide_shadow(fighter)) width -= 16;
  int center = hero ? 112 : 144;
  if(sheet == SHEET_KRILLIN || sheet == SHEET_GOKU) center -= 2;
  if(moving) {
    int shift = drop_stopped(tick,reverse,grade) ? drop_stop_position(tick,reverse,grade)-136
                                                : drop_displacement(tick,reverse);
    center += hero ? -shift : shift;
  }
  draw_shadow(screen,tiles,center-width/2,top-16+fighter_layouts[fighter].anchor.y,width);
}

bool draw_drop_view(uint8_t screen[][256][3], const ChaseTiles *coast, const LandingTiles *tiles,
                    LandingStage stage, unsigned hero, unsigned enemy, bool reverse, unsigned tick, unsigned grade) {
  if(!screen || !coast || !tiles || (unsigned)stage >= KAI_HOUSE_STAGE ||
     tick >= (grade == 2 || grade == 3 ? DROP_COMBO_FRAMES : drop_duration(reverse))) return false;
  for(unsigned y = 0; y < 168; y++)
    paint_landscape_row(screen,y,coast,&stages[stage],coast->shore,drop_row(tick,y,reverse));
  drop_shadow(screen,tiles,hero,true,reverse,tick,grade);
  drop_shadow(screen,tiles,enemy,false,reverse,tick,grade);
  return true;
}

/* Positions face right. The shadow stays on the line of travel while
 * the attacker's extended leg shifts the pose a few pixels forward. */
int kick_position(bool striking, bool reverse, unsigned tick, bool recover) {
  if(striking) {
    if(tick < 5) return tick < 2 ? 64 : tick == 2 ? 70 : 76;
    int step = tick < 13 ? tick-5 : tick < 15 ? tick-6 : 9;
    return 85+9*step;
  }
  int time = (int)tick-reverse;
  if(time < 35) return 184+sideways_displacement(time-21);
  if(recover && time >= 51) return recovery_position(time-51,reverse);
  if(time < 53) return -31+9*(time-35);
  return recoil_position(time-53,reverse);
}

void elevated_shadow(uint8_t screen[][256][3], const LandingTiles *tiles,
                   unsigned fighter, bool enemy, bool reverse, int x, unsigned height, int rise) {
  unsigned sheet = fall_sheet(fighter);
  if(sheet >= SHEET_COUNT) return;
  if(height >= 4) return;
  int width = 8*ground_effects[shadow_layout(fighter,8*height)].count;
  if(!width) return;
  int center = (reverse ? 248-x : x)+(enemy ? 8 : 0);
  if(sheet == SHEET_KRILLIN || sheet == SHEET_GOKU) center -= 2;
  draw_shadow(screen,tiles,center-width/2,109+rise+fighter_layouts[fighter].anchor.y,width);
}

void ground_shadow(uint8_t screen[][256][3], const LandingTiles *tiles,
                   unsigned fighter, bool enemy, bool reverse, int x, unsigned height) {
  elevated_shadow(screen,tiles,fighter,enemy,reverse,x,height,0);
}

/* The training lawn uses the west page with a stationary sky. */
void draw_training_lawn(uint8_t screen[][256][3], const ChaseTiles *coast, const LandingTiles *tiles) {
  BattleCamera camera = battle_camera(landingIndex[KAI_HOUSE_STAGE],false);
  paint_camera(screen,coast,&stages[KAI_HOUSE_STAGE],tiles->lawn,camera);
}

bool draw_ground_view(uint8_t screen[][256][3], const ChaseTiles *coast, const LandingTiles *tiles,
                      LandingStage stage, unsigned hero, unsigned enemy, bool reverse, unsigned tick, bool recover, unsigned offset) {
  if(!screen || !coast || !tiles || (unsigned)stage >= KAI_HOUSE_STAGE) return false;
  unsigned scroll = offset+(tick < 33u+reverse ? 256 : 352);
  BattleCamera camera = battle_camera(landingIndex[stage],false);
  camera.groundX = camera.skyX = scroll;
  paint_camera(screen,coast,&stages[stage],coast->shore,camera);
  for(unsigned side = 0; side < 2; side++) {
    bool striking = side == reverse;
    if(striking && tick >= 35u+reverse) continue;
    unsigned fighter = side ? enemy : hero;
    int x = kick_position(striking,reverse,tick,recover);
    ground_shadow(screen,tiles,fighter,side,reverse,x,0);
  }
  return true;
}

bool draw_retreat_view(uint8_t screen[][256][3], const ChaseTiles *coast, const LandingTiles *tiles,
                       LandingStage stage, bool land, bool descent) {
  if(!screen || !tiles || !coast || (unsigned)stage >= LANDING_STAGES) return false;
  const SpriteTile *ground = ground_tiles(coast,tiles,stage);
  BattleCamera camera = battle_camera(landingIndex[stage],!land);
  camera.groundX = camera.skyX = 256;
  if(descent) camera.groundY = 254;
  paint_camera(screen,coast,&stages[stage],ground,camera);
  return true;
}

bool draw_pursuit_view(uint8_t screen[][256][3], const ChaseTiles *coast,
                      LandingStage stage, int scroll, int ground, bool grounded) {
  if(!screen || !coast || (unsigned)stage >= KAI_HOUSE_STAGE) return false;
  BattleCamera camera = battle_camera(landingIndex[stage],!grounded);
  camera.groundX = (unsigned)ground;
  camera.skyX = (unsigned)scroll;
  paint_camera(screen,coast,&stages[stage],coast->shore,camera);
  return true;
}

/* The camera climbs during the exchange. A pose change can delay a
 * scroll update by a frame. The first 23 steps still show the ground. */
static LandscapeRow climb_row(unsigned tick, unsigned y, bool reverse, LandingStage stage, bool light, bool blocked) {
  static const unsigned pauses[] = {32,34,41,43,53,55,62,64,71,73,80,82};
  static const unsigned split[2][27] = {
    {144,140,140,140,134,134,134,129,129,0,42,0,168,135,135,135,139,139,0,45,0,125,121,126,126,126,126},
    {48,138,140,140,134,134,134,129,129,0,117,0,51,128,129,129,134,134,0,168,0,37,127,133,133,133,133}
  };
  unsigned step = tick < 22 ? 0 : tick-22;
  for(unsigned i = 0; i < sizeof pauses/sizeof pauses[0]; i++) step -= tick >= pauses[i];
  unsigned left = 256, skyLeft = 256, near = 256;
  bool shortGround = false, shortSky = false;
  if(tick == 49) near = (y+256-87)%256;
  if(tick < 49) {
    bool kai = stage == KAI_HOUSE_STAGE;
    unsigned line = tick < 22 ? 0 : split[reverse][tick-22];
    if(kai && reverse && !light && tick == 43) line++;
    if(line && y >= line) step++;
    unsigned ground = step;
    /* On the line before the split the two layers can disagree.
     * A partial scroll write can also select a different sky page. */
    if(line && y+1 == line) {
      if(reverse) {
        shortGround = (tick == 25 && !kai && stage != NAMEK_SHORE_STAGE) || tick == 29 ||
                      (tick == 30 && stage != NAMEK_SHORE_STAGE) || (tick == 32 && !kai) || (tick == 38 && kai);
        if(tick == 39 && !kai) left = 1;
        if(tick >= 45 || (kai && !light && tick == 43)) ground++;
        if(kai && light) {
          if(tick == 29 || tick == 30 || tick == 38) shortGround = false;
          if(tick == 38) ground++;
          if(tick == 39) shortGround = true;
          if(tick == 44) left = 1;
        }
        if(tick >= 45 && (tick != 47 || kai)) skyLeft = 249;
        if(blocked && !kai && stage != NAMEK_SHORE_STAGE) {
          if(tick == 24 || tick == 38) shortGround = true;
          if(tick == 25 || tick == 29) shortGround = false;
          if(tick == 39) left = 256;
          if(tick == 46 || tick == 47) skyLeft = tick == 46 ? 256 : 249;
        }
        if(blocked && kai && (tick == 29 || tick == 39)) shortGround = tick == 39;
        if(blocked && kai && tick == 47) skyLeft = 256;
      } else {
        shortGround = tick == 24 || tick == 25 || tick == 45 || tick == 47 || tick == 48 ||
                      (kai && (tick == 29 || tick == 46));
        if(light && !kai) {
          if(tick == 24 || tick == 25) shortGround = false;
          if(tick == 46) shortGround = true;
        }
        if(tick == 22 || tick == 23 || (tick >= 36 && tick <= 39)) ground++;
        if(kai && tick == 22) skyLeft = 249;
        if(tick == 35) left = 1;
        shortSky = tick == 36 || tick == 37;
      }
    }
    near = (y+256-(ground ? (15*ground+5)/4 : 0))%256;
  }
  unsigned far = y+(tick >= 91 ? 172 : 344-3*step);
  if(blocked && reverse && stage == KAI_HOUSE_STAGE && tick == 34 && y == 51) far = 769+y;
  bool upper = far < 256 || (shortSky && tick == 37);
  return (LandscapeRow){left,shortGround ? y+1 : near,skyLeft,shortSky ? y+1 : far%256,upper};
}

bool draw_kick_view(uint8_t screen[][256][3], const ChaseTiles *coast, const LandingTiles *tiles,
                    LandingStage stage, unsigned hero, unsigned enemy, bool allyTarget,
                    KickCamera camera, bool grounded, unsigned tick, unsigned grade) {
  bool descending = camera == KICK_DESCENT, climbing = camera == KICK_CLIMB || camera == KICK_CLIMB_LIGHT;
  bool fullDescent = descending && (grade == 2 || grade == 3);
  unsigned length = climbing || fullDescent ? CLIMB_FRAMES :
                    camera == KICK_AIR ? CLIMB_FRAMES-2 : KICK_FRAMES+2u*descending;
  if(!screen || !coast || (unsigned)stage >= (climbing ? LANDING_STAGES : KAI_HOUSE_STAGE) ||
     tick >= length ||
     ((descending || climbing || grounded) && !tiles)) return false;
  unsigned cut = climbing || descending ? 139 : 137;
  int step = tick <= cut+1 ? 0 : tick >= cut+17 ? 16 : (int)(tick-cut-1);
  int direction = allyTarget ? -1 : 1;
  for(unsigned y = 0; y < 168; y++) {
    LandscapeRow row = {256,256,256,(y+172)%256,y+172 < 256};
    if(descending) {
      if(tick < 85) row = descent_row(tick,y,allyTarget,stage,grade == 0);
      else row = (LandscapeRow){256,(y+254)%256,256,(y+344-(tick == 85))%256,false};
    } else if(climbing) row = climb_row(tick,y,allyTarget,stage,camera == KICK_CLIMB_LIGHT,grade == 0);
    else if(grounded) row = (LandscapeRow){256,y,256,(y+344)%256,false};
    if(tick >= cut) {
      row.groundX = 352+direction*4*step;
      row.skyX = 352+direction*2*step;
    }
    paint_landscape_row(screen,y,coast,&stages[stage],stage == KAI_HOUSE_STAGE ? tiles->lawn : coast->shore,row);
  }
  if(climbing) {
    if(tick >= 33) return true;
    int gap = tick < 3 ? 48 : tick < 10 ? 6*(10-(int)tick) : 0;
    unsigned step = tick < 24 ? 0 : tick < 32 ? tick-23 : 8;
    unsigned rise = step ? (15*step+5)/4 : 0;
    unsigned height = (tick >= 25)+(tick >= 27)+(tick >= 30);
    elevated_shadow(screen,tiles,hero,false,false,112-gap,height,rise);
    elevated_shadow(screen,tiles,enemy,true,false,136+gap,height,rise);
  } else if(descending) {
    fighter_shadow(screen,tiles,hero,true,allyTarget,tick,grade);
    fighter_shadow(screen,tiles,enemy,false,!allyTarget,tick,grade);
  } else if(grounded) {
    int gap = tick < 3 ? 48 : tick < 10 ? 6*(10-(int)tick) : 0;
    if(tick < 139) ground_shadow(screen,tiles,allyTarget ? enemy : hero,allyTarget,allyTarget,112-gap,0);
    int x = 136+gap+sideways_displacement((int)tick-118);
    if(camera == KICK_AIR && grade == 2 && tick >= 155) x = recovery_position(tick-155,allyTarget);
    else if(camera == KICK_AIR && tick >= 157) x = recoil_position(tick-157,allyTarget);
    ground_shadow(screen,tiles,allyTarget ? hero : enemy,!allyTarget,allyTarget,x,0);
  }
  return true;
}

static void launch_shadows(uint8_t screen[][256][3], const LandingTiles *tiles, unsigned hero,
                           unsigned enemy, bool reverse, unsigned tick, bool quick) {
  int gap = tick < 3 ? 48 : tick < 10 ? 6*(10-(int)tick) : 0;
  if(tick < 175u-(!quick && reverse))
    ground_shadow(screen,tiles,reverse ? enemy : hero,reverse,reverse,112-gap,0);
  unsigned rise = quick ? 156 : 155;
  if(tick < rise+4)
    ground_shadow(screen,tiles,reverse ? hero : enemy,!reverse,reverse,136+gap,tick > rise ? tick-rise : 0);
}

bool draw_cave_rise(uint8_t screen[][256][3], const ChaseTiles *coast, const LandingTiles *tiles,
                    unsigned hero, unsigned enemy, bool reverse, unsigned tick, CaveAttack attack) {
  unsigned index = battle_landscape(NO_FIELD,false,false,3,0);
  BattleCamera camera = battle_camera(index,false);
  unsigned shake = attack == CAVE_COUNTER ? 169 : 170+(!reverse && attack == CAVE_REPLY);
  int shift = attack == CAVE_COUNTER ? -2 : 2;
  if(tick >= shake && tick < shake+32 && (tick-shake)%8 < 4) {
    camera.groundY = shift & 255;
    camera.skyY = shift & 511;
  }
  if(!draw_battle_view(screen,coast,tiles,index,camera)) return false;
  memset(screen[0],0,sizeof *screen);
  if(tick < 170) launch_shadows(screen,tiles,hero,enemy,reverse,tick,true);
  else {
    /* The shadow follows the shake one frame after the floor moves. */
    int lift = tick > shake && tick <= shake+28 && (tick-shake-1)%8 < 4 ? -shift : 0;
    elevated_shadow(screen,tiles,reverse ? enemy : hero,reverse,reverse,112,0,lift);
  }
  return true;
}

/* The rising kick moves the near layer ten pixels per step and the
 * clouds eight. The longer launch moves both at three quarters speed. */
bool draw_launch_rise(uint8_t screen[][256][3], const ChaseTiles *coast, const LandingTiles *tiles,
                      LandingStage stage, unsigned hero, unsigned enemy, bool reverse, unsigned tick,
                      bool quick) {
  if(!screen || !coast || !tiles || (unsigned)stage >= LANDING_STAGES ||
     tick >= (quick ? 217u : 231u)) return false;
  for(unsigned y = 0; y < 168; y++) {
    unsigned start = quick ? 174 : 173;
    unsigned step = tick < start ? 0 : tick-start;
    unsigned line = tick == 173 && !reverse ? 114 : 77;
    bool split = tick >= start && tick <= (quick ? 181u : 183u);
    unsigned climb = step+(split && y >= line);
    unsigned sky = step+(split && y >= line+!reverse);
    unsigned distance = quick ? 10*climb : 15*climb/2;
    unsigned near = distance <= 82 ? (256+y-distance-(climb != 0))%256 : 256;
    unsigned far = 344-(quick ? 8 : 6)*sky+y;
    LandscapeRow row = {256,near,256,far%256,far < 256};
    paint_landscape_row(screen,y,coast,&stages[stage],stage == KAI_HOUSE_STAGE ? tiles->lawn : coast->shore,row);
  }
  launch_shadows(screen,tiles,hero,enemy,reverse,tick,quick);
  return true;
}

/* The chase scrolls the ground out of view. The faster rushes
 * drop the ground layer as soon as the sky starts moving. */
bool draw_pursuit_rise(uint8_t screen[][256][3], const ChaseTiles *coast, LandingStage stage,
                       unsigned skyX, unsigned groundX, bool grounded, bool chase,
                       bool reverse, int time) {
  if(!screen || !coast || (unsigned)stage >= KAI_HOUSE_STAGE) return false;
  unsigned step = time < 0 ? 0 : time+1;
  bool split = grounded && chase && time >= -1 && time <= 9;
  static const bool early[] = {1,1,0,1,0,1,1,1,1,0,0};
  for(unsigned y = 0; y < 168; y++) {
    unsigned sky = step+(split && y >= 80);
    unsigned climb = step+(split && y >= 80u-reverse);
    unsigned near = 256;
    if(grounded && (chase || time < 0) && climb <= 11)
      near = (256+y-15*climb/2-(climb != 0))%256;
    if(split && y == 79 && (reverse ? time == 9 : early[time+1])) near = y+1;
    unsigned offset = grounded ? 344 : 172;
    unsigned far = y+(offset > 6*sky ? offset-6*sky : 0);
    LandscapeRow row = {groundX%512,near,skyX%512,far%256,far < 256};
    paint_landscape_row(screen,y,coast,&stages[stage],coast->shore,row);
  }
  return true;
}

bool draw_dodge_rise(uint8_t screen[][256][3], const ChaseTiles *coast, const LandingTiles *tiles,
                     LandingStage stage, unsigned hero, unsigned enemy, bool reverse,
                     unsigned tick, unsigned jump, bool launch, bool kickRun, bool powerStrike, unsigned run, unsigned offset) {
  if(!screen || !coast || !tiles || (unsigned)stage >= LANDING_STAGES) return false;
  const SpriteTile *ground = ground_tiles(coast,tiles,stage);
  unsigned step = tick < 35 ? 0 : tick-35;
  bool split = tick >= 35 && tick <= 45;
  /* On the last line before the scroll update the ground can show
   * the low byte of the new position before the high byte arrives.
   * The launch and kick reach that line together on Kai's planet. */
  static const bool plain[] = {0,0,1,1,0,0,1,0,0,1,1};
  static const bool kick[] = {0,1,1,1,1,0,1,0,0,1,1};
  static const bool lawn[] = {0,1,0,1,1,0,1,1,1,1,1};
  static const bool lawnKick[] = {1,0,1,1,1,1,1,1,1,1,0};
  const bool *early = stage == KAI_HOUSE_STAGE ? (jump == 17 || launch ? lawnKick : lawn)
                                              : (jump == 17 ? kick : plain);
  for(unsigned y = 0; y < 168; y++) {
    unsigned climb = step+(split && y >= 80u-(reverse || kickRun));
    unsigned sky = step+(split && y >= (powerStrike ? 79u : 80u));
    unsigned near = climb > 11 ? 256 : (256+y-15*climb/2-(climb != 0))%256;
    unsigned left = 256;
    if(!kickRun && !reverse && split && y == 79 && early[step]) {
      if(early == lawn && tick == 38) left = 1;
      else near = y+1;
    }
    unsigned far = (sky >= 58 ? 0 : 344-6*sky)+y;
    unsigned skyLeft = kickRun && !powerStrike && reverse && y == 79 && (tick == 41 || tick == 45) ? 249 : 256;
    LandscapeRow row = {left+offset,near,skyLeft+offset,far%256,far < 256};
    paint_landscape_row(screen,y,coast,&stages[stage],ground,row);
  }
  int gap = tick < 3 ? 48 : tick < 10 ? 6*(10-(int)tick) : 0;
  int left = kickRun ? missed_kick_position(run,reverse) : 112-gap;
  if(tick < 36) ground_shadow(screen,tiles,reverse ? enemy : hero,reverse,reverse,left,0);
  if(tick <= jump) ground_shadow(screen,tiles,reverse ? hero : enemy,!reverse,reverse,
                                kickRun ? 184 : 136+gap,tick == jump ? 3 : 0);
  return true;
}

bool draw_launch_view(uint8_t screen[][256][3], const ChaseTiles *coast, const LandingTiles *tiles,
                      LandingStage stage, unsigned target, bool allyTarget, bool grounded, unsigned tick, bool shortLanding, unsigned offset) {
  if(!screen || !coast || !tiles || (unsigned)stage >= LANDING_STAGES ||
     tick >= LAUNCH_FRAMES || target >= REV1_ENEMIES) return false;
  const BattleLandscape *art = &stages[stage];
  bool kai = stage == KAI_HOUSE_STAGE;
  /* A shorter landing changes two scroll writes on the way down.
   * The rock and house scenes retain the heavy-hit timing. */
  bool kaiSky = kai && !grounded;
  bool earlySplit = shortLanding && !kai && stage != NAMEK_ROCK_STAGE;
  /* Rise at full speed, hold above the clouds, then descend at half speed. */
  unsigned cloud = tick < 174 ? 172 : tick < 202 ? 172-6*(tick-173) :
                   tick < 292 ? 0 : 6*((tick-292)/2+1);
  for(unsigned y = 0; y < 168; y++) {
    unsigned near = 256, far = cloud+y, skyLeft = 256;
    if(tick >= 381) {
      static const unsigned split[] = {45,45,44,44,42,42,46,46,45,47,49};
      unsigned step = (tick-381)/2;
      far = y+276+6*step;
      near = (y+256-86+(15*step+1)/2)%256;
      /* On a party member's fall the scroll changes during the scan.
       * A few rows catch the low byte before the high byte arrives. */
      if(allyTarget && tick%2) {
        unsigned line = split[step];
        unsigned groundLine = line-(step < 4 || step == 6 || step == 7 || step == 8);
        if(y < line) far -= 6;
        if(!step) near = 256;
        else if(y < groundLine) near = (y+256-86+(15*(step-1)+1)/2)%256;
        if(y == 45 && (step == 6 || (!kaiSky && step == 7))) near = y+1;
        if(y == 44 && (kaiSky ? step == 0 : step == 8)) skyLeft = 249;
        if(earlySplit && step == 1 && y == 44) skyLeft = 249;
        if(!kaiSky && !earlySplit && step == 9 && y == 47) far = 1+y;
      }
    }
    LandscapeRow row = {256+offset,near,skyLeft+offset,far%256,far < 256};
    paint_landscape_row(screen,y,coast,art,kai ? tiles->lawn : coast->shore,row);
  }
  unsigned sheet = fall_sheet(target);
  if(tick >= 400 && sheet < SHEET_COUNT && wide_shadow(target)) {
    draw_shadow(screen,tiles,allyTarget ? 102 : 138,157,16);
  }
  return true;
}

static unsigned effect_palette(unsigned tick) {
  if(tick >= 96) return 1;
  if(tick >= 65) return (3+(tick-65)/2)%4;
  if(tick >= 57) return 2;
  if(tick >= 54) return 1;
  if(tick >= 45) return 0;
  if(tick >= 37) return 3;
  return tick >= 34 ? 2 : 1;
}

/* The house scene starts the dust cycle at a different point.
 * Each side reaches the rapid two-frame cycle on a different beat. */
static unsigned kai_dust(unsigned tick, bool allyTarget) {
  if(tick >= 96) return 1;
  if(!allyTarget) return (effect_palette(tick)+3)%4;
  if(tick >= 64) return (1+(tick-64)/2)%4;
  if(tick >= 55) return 0;
  if(tick >= 47) return 3;
  if(tick >= 44) return 2;
  return tick >= 35;
}

/* Dust and water share the first four-row splash. Preserve interior
 * gaps and trailing blanks, including tile 256 on the second page. */
unsigned debris_row(bool cloud, unsigned phase, unsigned y, uint16_t cells[12]) {
  if(!cells || phase > 3) return 0;
  bool dustFrame = cloud && phase;
  unsigned row = y-(dustFrame ? 2 : 5);
  if(row >= (dustFrame ? 19u : 15u)) return 0;
  unsigned count = 0;
  for(unsigned x = 0; x < (dustFrame ? 12u : 5u); x++) {
    unsigned tile = dustFrame ? dust[phase-1][row][x] : spray[phase][row][x];
    if(count || tile) cells[count++] = tile;
  }
  return count;
}

static void draw_debris(uint8_t screen[][256][3], const LandingTiles *tiles,
                        const BattleLandscape *art, unsigned tick, bool allyTarget, AttackView view) {
  unsigned phase = tick >= 57 ? 3 : (tick-27)/10;
  unsigned palette = art == &stages[KAI_HOUSE_STAGE] ? kai_dust(tick,allyTarget) : effect_palette(tick);
  /* The previous turn leaves the color cycle running. A shortened
   * announcement brings the spray into its rapid cycle two ticks earlier. */
  if(view == REUSED_VIEW && tick < 96) {
    if(tick >= 66) palette = (3+(tick-66)/2)%4;
    else if(tick >= 64) palette = 2;
    else if(tick >= 55) palette = 1;
    else if(tick >= 47) palette = 0;
    else if(tick >= 44) palette = 3;
    else palette = 2;
  } else if(view == FAST_REUSED_VIEW && tick < 96) {
    if(tick >= 64) palette = (3+(tick-64)/2)%4;
    else if(tick >= 55) palette = 2;
    else if(tick >= 47) palette = 1;
    else if(tick >= 44) palette = 0;
    else if(tick >= 35) palette = 3;
  }
  const uint16_t *colors = art->effectPalette+4*palette;
  for(unsigned row = 0; row < 21; row++) {
    uint16_t cells[12];
    unsigned width = debris_row(art->effectPalette == dustColors,phase,row,cells);
    for(unsigned col = 0; col < width; col++) {
      unsigned tile = cells[col];
      /* Two shared slots have been overwritten by the time the plume breaks. */
      if(!tile || tile == 256) continue;
      for(unsigned y = 0; y < 8; y++)
        for(unsigned x = 0; x < 8; x++) {
          unsigned ink = tile == 258 ? 2 : tiles->debris[tile][y][x];
          if(!ink) continue;
          unsigned u = 128-8*width+8*col+x;
          color_pixel(screen[8*row+y][u],colors[ink]);
          color_pixel(screen[8*row+y][255-u],colors[ink]);
        }
    }
  }
}

/* A light blow slows the camera to two pixels per step in the sky
 * and five pixels every two steps on the ground. The last updates
 * take effect partway down the screen. */
static LandscapeRow recovery_row(unsigned age, unsigned y, bool ally) {
  unsigned step;
  switch(age) {
    case 0: step = 0; break;
    case 1: step = !ally || y >= 59; break;
    case 2: step = 1+(y >= (ally ? 103u : 91u)); break;
    case 3: case 4: step = age-1+(y >= (ally ? 108u : 97u)); break;
    case 5: step = 4; break;
    case 6: step = 4+(!ally || y >= 57); break;
    case 7: step = 5; break;
    default: step = 6; break;
  }
  unsigned ground = step >= 5 ? 10 : step ? (step-1)*5/2 : 0;
  unsigned sky = 332+2*step;
  if(ally && y == 108 && (age == 3 || age == 4)) sky -= 2;
  if(!ally && y == 97 && age == 3) sky = 1;
  return (LandscapeRow){256,(y+256-13+ground)%256,256,(y+sky)%256,false};
}

static bool ground_bounce(unsigned age) {
  return age >= 5 && age < 33 && (age-5)%8 < 4;
}

static int launch_shake(unsigned age, bool ally, bool kai) {
  unsigned start = kai ? (ally ? 4 : 7) : 6+ally;
  if(age < start || age >= start+28 || (age-start)%8 >= 4) return 0;
  return kai && !ally ? -2 : 2;
}

bool draw_launch_landing(uint8_t screen[][256][3], const ChaseTiles *coast, const LandingTiles *tiles,
                         LandingStage stage, bool recover, bool ally, unsigned age) {
  if(!screen || !coast || !tiles || (unsigned)stage >= LANDING_STAGES) return false;
  bool kai = stage == KAI_HOUSE_STAGE;
  int shake = recover ? 0 : launch_shake(age,ally,kai);
  for(unsigned y = 0; y < 168; y++) {
    LandscapeRow row;
    if(recover) {
      row = recovery_row(age,y,ally);
      if(!age || (ally && age == 1 && y < 54)) row.groundY = (y+256-11)%256;
      if(ally && age == 1 && y >= 54 && y < 59) row.skyY = (y+334)%256;
      if(!ally && age == 4 && y == 97) row.skyY = y+1;
      if(ally && kai && y == 108) {
        if(age == 3) row.skyY = y+1;
        if(age == 4) row.skyX = 249;
      }
    } else {
      bool first = !age || (ally && age == 1 && y < 53);
      unsigned sky = first ? 332 : age < 3 ? 338 : 344;
      row = (LandscapeRow){256,(y+256-(first ? 11 : 8)+shake)%256,256,(y+sky+shake)%256,false};
      if(ally && !kai && age == 1 && y == 52) row.groundX = 1;
    }
    paint_landscape_row(screen,y,coast,&stages[stage],kai ? tiles->lawn : coast->shore,row);
  }
  unsigned width = age < 2 ? 16 : 32;
  unsigned top = age < 2 ? 141 : 134;
  if(recover) {
    if(age == 3) top = 136;
    if(age >= 5) top = age < 7 ? 131 : age == 7 ? 129 : 126;
    if(age >= 7) width = ally ? 40 : 48;
  } else if(age >= 3) {
    int bounce = launch_shake(age-1,ally,kai);
    top = 131-bounce;
    if(bounce > 0) width = ally ? 40 : 48;
  }
  if(ally) width += 16;
  draw_shadow(screen,tiles,(ally ? 110 : 144)-width/2,top+8*ally,width);
  return true;
}

bool draw_short_fall(uint8_t screen[][256][3], const ChaseTiles *coast, const LandingTiles *tiles,
                     LandingStage stage, FallResult result, bool ally, unsigned age, unsigned offset, AttackView view) {
  if(!screen || !coast || !tiles || (unsigned)stage >= KAI_HOUSE_STAGE) return false;
  const BattleLandscape *art = &stages[stage];
  bool water = result == HIT_WATER;
  bool recover = result == RECOVER_ABOVE_GROUND;
  bool shake = water ? (age >= 18 && age < 29) || (age >= 41 && age < 51) ||
                       (age >= 55 && age < 59) || (age >= 63 && age < 67) : ground_bounce(age);
  if(water && view == REUSED_VIEW)
    shake = (age >= 21 && age < 38) || (age >= 49 && age < 53) ||
            (age >= 57 && age < 61) || (age >= 65 && age < 69);
  for(unsigned y = 0; y < 168; y++) {
    LandscapeRow row;
    if(recover) row = recovery_row(age,y,ally);
    else {
      bool first = !age && y < (ally ? 109u : 97u);
      unsigned sky = first ? 332 : age < (water ? 8u : 2u) ? 338 : 344;
      unsigned line = y+2*shake;
      unsigned left = (256+offset)%512;
      row = (LandscapeRow){(256+2*offset)%512,(line+256-(first ? 13 : 8))%256,left,(line+sky)%256,false};
    }
    paint_landscape_row(screen,y,coast,art,coast->shore,row);
  }
  if(water && age >= 9) {
    /* The fighter disappears two frames before the spray rises. */
    if(age >= 11) draw_debris(screen,tiles,art,age+16,ally,view);
    return true;
  }
  unsigned width = 32, top = 136;
  if(!age || (recover && age == 1)) {
    width = 16;
    top = 144;
  } else if(recover) {
    if(age >= 7) width = ally ? 40 : 48;
    if(age >= 4) top = age == 4 ? 134 : age < 7 ? 131 : age == 7 ? 129 : 126;
  } else if(water) {
    if(age == 8) top = 131;
  } else if(age >= 2) {
    /* The shadow follows the landscape one frame later. */
    bool bounce = ground_bounce(age-1);
    top = bounce ? 129 : 131;
    if(bounce) width = ally ? 40 : 48;
  }
  if(ally) width += 16;
  draw_shadow(screen,tiles,128-2*ally-width/2,top+8*ally,width);
  return true;
}

typedef struct {
  int delay, allyDelay;
} CrashTiming;
#include "cliff_art.inc"

/* Extra display frames during the pan and rock bursts, grouped by
 * the total delay of each pose. Physics advances only on active frames. */
static unsigned crash_phase(unsigned tick, int delay, bool early) {
  static const uint8_t holds[27][26] = {
    [1] = {34},
    [2] = {34,36},
    [4] = {34,36,38,40},
    [5] = {21,35,37,39,41},
    [6] = {21,35,37,39,41,43},
    [7] = {11,22,36,38,40,42,44},
    [8] = {21,35,37,39,41,43,45,47},
    [9] = {11,22,36,38,40,42,44,46,48},
    [10] = {11,22,29,37,39,41,43,45,47,49},
    [12] = {11,22,36,38,40,42,44,46,48,50,52,54},
    [16] = {11,22,24,26,30,32,40,42,44,46,48,50,52,54,56,58},
    [19] = {8,12,23,25,27,29,31,33,35,37,39,41,46,48,50,52,54,56,58},
    [24] = {8,12,22,24,26,28,30,32,34,36,38,40,42,44,48,50,52,54,56,58,60,62,64,66},
    [25] = {8,12,22,24,26,28,30,32,34,36,38,40,42,44,48,50,52,54,56,58,60,62,64,66,68},
    [26] = {11,21,23,25,27,29,31,33,35,37,39,41,43,47,49,51,53,55,57,59,61,63,65,67,69,71},
  };
  if(delay < 0 || (early && tick < 33)) return tick+1;
  unsigned phase = tick;
  for(int i = 0; i < delay && holds[delay][i] <= tick; i++) phase--;
  return phase;
}

static int crash_delay(unsigned fighter, unsigned sheet, bool allyTarget) {
  if(allyTarget) return crashTiming[sheet].allyDelay;
  if(fighter == F_FRIEZA78 || fighter == F_FRIEZA99) return 2;
  return crashTiming[sheet].delay;
}

unsigned cliff_duration(unsigned fighter, bool allyTarget) {
  unsigned sheet = fall_sheet(fighter);
  if(sheet >= SHEET_COUNT || !fighter_pose_layout(sheet,POSE_CRASH)) return 0;
  NameBuffer storage;
  TextSpan name;
  if(!dialogue_insert(&name,&storage,0x8000|fighter) || name.size > 8) return 0;
  int delay = crash_delay(fighter,sheet,allyTarget);
  int length = (int)name.size+delay;
  if(allyTarget) {
    if(delay == 26) return 219;
    if(length >= 17) return length == 17 ? 196 : 198;
    if(length >= 10) return 181+length;
    if(length >= 8) return 190;
    if(length >= 6) return 189;
    return length <= 2 ? 187 : 188;
  }
  /* Window closes nine frames before the cut. Very long animations
   * miss the first confirm pulse and print at normal speed. */
  if(delay > 14) return length >= 28 ? 218 : 190+length;
  if(length <= 4) return 187;
  if(length <= 6) return 188;
  if(length <= 8) return 189;
  if(length <= 10) return 190+(fighter == F_ZARBON || delay == 7);
  return length >= 15 ? 194 : 181+length;
}

bool load_cliff_tiles(CliffTiles *tiles) {
  return load_strips(tiles->base,136,4,cliffBase,17) &&
         load_strips(tiles->rocks,188,16,fragments,24);
}

static void cliff_background(uint8_t screen[][256][3], const ChaseTiles *coast,
                             const BattleLandscape *art, unsigned step, bool allyTarget) {
  unsigned nearScroll = 416+(step==14 ? 54 : step*4);
  unsigned farScroll = 384+step*2;
  if(allyTarget) {
    nearScroll = step == 14 ? 238 : 288-step*4;
    farScroll = step == 14 ? 296 : 320-step*2;
  }
  for(unsigned y = 0; y < 168; y++) {
    LandscapeRow row = {nearScroll,(y+254)%256,farScroll,(y+344)%256,false};
    paint_landscape_row(screen,y,coast,art,coast->shore,row);
  }
}

static unsigned cliff_ink(const CliffTiles *tiles, int x, int y) {
  if(x < 40 || x >= 208 || y < 80 || y >= 168) return 0;
  unsigned tile = cliffFace[y/8-10][x/8-5];
  return tiles->base[tile][y%8][x%8];
}

/* Both shots share the same fragments. The two camera moves take
 * opposite directions, but the shake always moves right first. */
typedef struct {
  bool reverse;
  int wall, rocks;
  uint8_t strips[168];
} CliffView;

static void rock_piece(uint8_t screen[][256][3], const CliffTiles *tiles, const uint16_t *colors,
                       int left, int top, unsigned tile, bool chip, CliffView *view) {
  /* A mirrored chip exactly four pixels into a page appears on the
   * opposite edge for one frame when the horizontal carry changes. */
  if(view->reverse && chip && (left & 255) == 4) {
    if(left >= 256) return;
    left += 256;
  }
  left = view->rocks + (view->reverse ? 248-left : left);
  if(top < 1 || top >= 168 || left <= -16 || left >= 256) return;
  /* The console fetches up to 34 eight-pixel strips on each scanline. */
  for(int y = 0; y < 16 && top+y < 168; y++)
    for(int col = 0; col < 16; col += 8) {
      if(left+col <= -8 || left+col >= 256 || view->strips[top+y]++ >= 34) continue;
      for(int x = col; x < col+8; x++) {
        if(left+x < 0 || left+x >= 256) continue;
        int u = view->reverse ? 15-x : x;
        unsigned ink = tiles->rocks[tile+16*(y/8)+u/8][y%8][u%8];
        if(!ink) continue;
        /* Small chips pass behind the remaining cliff face. */
        int local = left+x-view->wall;
        unsigned wall = chip ? cliff_ink(tiles,view->reverse ? 255-local : local,top+y) : 0;
        color_pixel(screen[top+y][left+x],wall ? cliffBaseColors[wall] : colors[ink]);
      }
    }
}

static void draw_rock(uint8_t screen[][256][3], const CliffTiles *tiles, const uint16_t *colors,
                      int cx, int cy, unsigned index, CliffView *view) {
  const RockLayout *layout = &rockLayouts[index];
  for(int i = layout->count-1; i >= 0; i--) {
    RockPiece p = layout->pieces[i];
    rock_piece(screen,tiles,colors,cx+p.x,cy+p.y,p.tile,index >= FIRST_CHIP,view);
  }
}

/* Training uses the cliff impact sprites at half, normal, one-and-a-half
 * or double speed. Odd negative velocities round toward minus infinity. */
static int training_speed(int speed, unsigned tier) {
  int scaled = speed*(int)tier;
  return (scaled-(scaled < 0))/2;
}

/* The impact starts the delays at tick 22. During training, the camera
 * and moving boulders have different origins from a normal battle. */
bool rock_position(unsigned index, int tick, unsigned tier, int *x, int *y) {
  if(index >= ROCK_COUNT) return false;
  const RockMotion *rock = &rockMotion[index];
  int age = tick-21-(int)rock->delay;
  if(rock->layout >= FIRST_CHIP && (age <= 0 || !tier)) return false;
  if(age < 0) age = 0;
  *x = rock->x+training_speed(rock->dx,tier)*age;
  *y = rock->y+training_speed(rock->dy,tier)*age;
  return true;
}

static void moving_rocks(uint8_t screen[][256][3], const CliffTiles *tiles, const uint16_t *colors,
                         int tick, int offset, unsigned tier, CliffView *view) {
  for(int i = ROCK_COUNT-1; i >= 0; i--) {
    int x, y;
    if(rock_position(i,tick,tier,&x,&y))
      draw_rock(screen,tiles,colors,x+offset,y+1,rockMotion[i].layout,view);
  }
}

void draw_training_rocks(uint8_t screen[][256][3], const CliffTiles *tiles, LandingStage stage,
                         int wall, int offset, bool bouldersVisible, unsigned tier, unsigned tick) {
  CliffView view = {.wall=wall};
  for(int y = 80; y < 168; y++)
    for(int x = 40; x < 208 && x+view.wall < 256; x++) {
      unsigned ink = cliff_ink(tiles,x,y);
      if(ink) color_pixel(screen[y][x+view.wall],cliffBaseColors[ink]);
    }
  if(!bouldersVisible) return;
  const uint16_t *colors = stage == EARTH_PLAIN_STAGE ? earthRocks : namekRocks;
  int time = (int)tick-33;
  /* The slowest burst stalls while the most sprites overlap. */
  if(tier == 1) time -= (tick >= 67) + (tick >= 69) + (tick >= 76) + (tick >= 113);
  moving_rocks(screen,tiles,colors,time,offset,tier,&view);
}

static bool draw_crash(uint8_t screen[][256][3], const ChaseTiles *coast, const LandingTiles *tiles,
                       const BattleLandscape *art, unsigned fighter, unsigned sheet, bool allyTarget, int tick) {
  const PoseLayout *layout = fighter_pose_layout(sheet,POSE_CRASH);
  const uint16_t *colors = fighter_colors[fighter_sprites[fighter].colors];
  const CliffTiles *cliff = &tiles->cliff;
  /* Pan toward the cliff, then shake by one step every four frames. */
  int step;
  if(tick < 8) step = 0;
  else if(tick <= 10) step = tick == 8 ? 1 : 2;
  else if(tick <= 21) step = tick-8;
  else if(tick == 22 || (tick < 79 && ((tick-23)/4)%2)) step = 13;
  else step = 14;
  int offset = 56-4*step;
  cliff_background(screen,coast,art,step,allyTarget);
  if(tick < 8) return true;
  int shift = tick < 10 ? -162 : tick < 28 ? 9*(tick-28) : 0;
  bool wide = wide_shadow(fighter);
  int width = wide ? 56 : 48;
  int center = allyTarget ? 126-shift : 130+shift;
  if(sheet == SHEET_KRILLIN || sheet == SHEET_GOKU) center -= 2;
  int left = center-width/2;
  int top = 111+fighter_layouts[fighter].anchor.y;
  CliffView view = {.reverse=allyTarget,.wall=12+offset};
  if(allyTarget) view.wall = tick < 22 ? -offset-4 : offset-12;
  draw_shadow(screen,tiles,left,top,width);
  for(unsigned y = 80; y < 168; y++)
    for(unsigned x = 40; x < 208; x++) {
      unsigned ink = cliff_ink(cliff,x,y);
      int column = view.wall+(allyTarget ? 255-x : x);
      if(ink && column >= 0 && column < 256) color_pixel(screen[y][column],cliffBaseColors[ink]);
    }
  SpriteTile pixels[MAX_POSE_TILES];
  if(!layout || read_fighter_pose(sheet,POSE_CRASH,pixels,MAX_POSE_TILES) < layout->count) return false;
  for(unsigned i = 0; i < layout->count; i++) {
    int x = 122-layout->tiles[i].x+shift;
    int row = 113+layout->tiles[i].y;
    if(row < 0 || row+8 > (int)sizeof view.strips) return false;
    if(allyTarget) x = 248-x;
    if(x > -8 && x < 256)
      for(unsigned y = 0; y < 8; y++) view.strips[row+y]++;
    for(int y = 0; y < 8; y++)
      for(int u = 0; u < 8; u++) {
        unsigned ink = pixels[i][y][allyTarget ? u : 7-u];
        if(ink && x+u >= 0 && x+u < 256) color_pixel(screen[row+y][x+u],colors[ink]);
      }
  }
  if(tick >= 9 && tick < 80) {
    /* The rock sprites follow the camera one frame later. */
    int rockOffset = tick < 22 ? offset+4 : tick < 24 ? 4 : 4*((tick-24)/4%2);
    const uint16_t *palette = art->groundColors == earthPlainColors ? earthRocks : namekRocks;
    view.rocks = allyTarget && tick < 22 ? 8-rockOffset : rockOffset;
    moving_rocks(screen,cliff,palette,tick,12,2,&view);
  }
  return true;
}

/* Bank 1 uses insert 5 for the attacker, 4 for the defender and 2
 * for damage. The same editable lines feed the cartridge and player. */
enum {
  HIT = 1, LOST = 2, GUARD = 3, DODGE = 4, FOLLOW = 5, CANCEL = 7,
  BLINDED = 11, NO_EFFECT = 12, COUNTER = 87, ENEMY_LOST = 103
};

static unsigned timed_message(TextPage *page, unsigned index, unsigned actor, unsigned fighter,
                               unsigned damage, unsigned age, unsigned fast, unsigned speed) {
  const char *line = message_text(1,index);
  MessageBuffer encoded;
  NameBuffer attacker, defender;
  TextSpan inserts[6] = {0};
  if(!dialogue_insert(&inserts[5],&attacker,(index == CARD_WON ? 0x4000 : 0x8000)|actor)) return 0;
  if(index != COUNTER && (!dialogue_insert(&inserts[4],&defender,0x8000|fighter) ||
                          inserts[4].size > 8)) return 0;
  if(!encode_message(&encoded,line)) return 0;
  uint8_t digits[8];
  inserts[2] = amount_text(digits,damage);
  TextMessage message = {{encoded.bytes,encoded.size},8,24,true};
  return print_text_speed(page,message,inserts,age,fast,speed);
}

static unsigned battle_message(TextPage *page, unsigned index, unsigned actor, unsigned fighter,
                               unsigned damage, unsigned age, unsigned fast) {
  return timed_message(page,index,actor,fighter,damage,age,fast,2);
}

static unsigned hit_message(TextPage *page, unsigned fighter, unsigned damage, bool dodge,
                            unsigned age, unsigned fast) {
  return battle_message(page,dodge ? DODGE : damage ? HIT : GUARD,0,fighter,damage,age,fast);
}

unsigned result_message_frames(unsigned fighter, unsigned damage, bool dodge, unsigned fast) {
  TextPage page = {0};
  return hit_message(&page,fighter,damage,dodge,0,fast);
}

static bool draw_face(uint8_t screen[][256][3], unsigned fighter, unsigned palette, bool allyTarget) {
  Portrait face;
  if(!load_portrait(&face,fighter)) return false;
  if(palette != fighter && !actor_palette(&face.palette,palette)) return false;
  for(unsigned y = 0; y < 32; y++)
    for(unsigned x = 0; x < 32; x++)
      color_pixel(screen[176+y][(allyTarget ? 16 : 208)+x],face.palette.colors[face.pixels[y][x]]);
  return true;
}

bool panel_portrait(uint8_t screen[][256][3], unsigned fighter, bool allyTarget) {
  return draw_face(screen,fighter,fighter,allyTarget);
}

static bool draw_result(uint8_t screen[][256][3], const TextFont *font, const TextPage *page,
                        unsigned fighter, bool portrait, bool allyTarget) {
  for(unsigned y = 168; y < 240; y++) {
    uint8_t row[256];
    draw_text_row(row,font,page,y+8);
    for(unsigned x = 0; x < 256; x++) {
      unsigned palette = (page->tiles[y/8+1][x/8]>>10)&7;
      color_pixel(screen[y][x],row[x] ? text_colors[palette][row[x]] : text_colors[7][3]);
    }
  }
  return !portrait || panel_portrait(screen,fighter,allyTarget);
}

/* Pose transfers share the text tilemap upload. Each run starts with
 * the printer tick that reached VRAM and continues one tick per frame. */
static const struct { uint8_t age, tick, length; } lookoutText[4][10] = {
  {{40,0,6},{48,7,3},{53,11,2},{57,13,1},{58,15,2},{62,18,2},{66,21,3},{71,25,2},{75,28,2}},
  {{13,0,9},{24,11,4},{32,18,9},{44,29,5},{52,36,5},{60,42,1}},
  {{15,0,8},{27,10,1},{29,12,3},{36,17,8}},
  {{12,0,1},{15,3,3},{19,7,1},{22,10,8},{33,20,1}}
};

bool draw_lookout(uint8_t screen[][256][3], const ChaseTiles *coast, const TextFont *font,
                  unsigned pass, unsigned age, unsigned clock, unsigned wait, bool cleared) {
  if(pass >= 4) return false;
  BattleCamera camera = battle_camera(landingIndex[EARTH_PLAIN_STAGE],true);
  bool panel = pass || age >= 4, faces = pass || age >= 13;
  paint_camera(screen,coast,&stages[EARTH_PLAIN_STAGE],coast->shore,camera);
  if(!panel)
    for(unsigned y = 168; y < 240; y++)
      for(unsigned x = 0; x < 256; x++) color_pixel(screen[y][x],earthPlainColors[0]);
  if(!draw_sparring(screen,pass,age)) return false;
  if(!panel) return true;
  TextPage page = {0};
  draw_text_box(&page,22,false);
  if(!cleared && age >= lookoutText[pass][0].age) {
    unsigned tick = 0;
    for(unsigned i = 0; i < 10; i++) {
      unsigned start = lookoutText[pass][i].age, length = lookoutText[pass][i].length;
      if(!length || age < start) break;
      tick = lookoutText[pass][i].tick+(age-start < length ? age-start : length-1);
    }
    if(!battle_message(&page,158+pass,0,0,0,tick,UINT32_MAX)) return false;
    /* A prompt update starts on an eight-tick boundary. If the next
     * blank belongs to a pose upload the update arrives later. */
    static const unsigned ready[] = {76,59,43,33};
    for(unsigned t = age+wait; t >= ready[pass]+2; t--) {
      unsigned stamp = clock+sparring_ticks(pass,t-2);
      if(stamp%8 || sparring_ticks(pass,t-2) == sparring_ticks(pass,t-3)) continue;
      unsigned delay = 0;
      if(sparring_ticks(pass,t-1) == sparring_ticks(pass,t-2)) delay = pass+2;
      if(pass == 3 && sparring_ticks(pass,t-3) == sparring_ticks(pass,t-4)) delay++;
      if(t+delay > age+wait) continue;
      if(page.promptColumn < TEXT_COLUMNS)
        page.tiles[page.promptRow][page.promptColumn] = 0x2929+((stamp/8)&1);
      break;
    }
  }
  return draw_result(screen,font,&page,PORTRAIT_ELDER,faces,true) &&
         (!faces || panel_portrait(screen,PORTRAIT_POPO,false));
}

unsigned training_release_frames(unsigned fast) {
  TextPage page = {0};
  return battle_message(&page,KI_RELEASE_LINE,0,0,0,0,fast);
}

bool gravity_panel(uint8_t screen[][256][3], const TextFont *font, unsigned fighter,
                   unsigned line, unsigned age, bool hero, bool planet) {
  TextPage page = {0};
  draw_text_box(&page,22,false);
  if(line && !battle_message(&page,line,fighter,fighter,0,age,UINT32_MAX)) return false;
  return draw_result(screen,font,&page,fighter,hero,true) &&
         (!planet || panel_portrait(screen,F_GRAVITY1,false));
}

/* The side view uses the same mirrored flight poses as battles. */
static bool draw_cruising_fighter(uint8_t screen[][256][3], unsigned fighter, int x, int y) {
  FighterSprite sprite = fighter_sprites[fighter];
  const uint16_t *colors = fighter_colors[sprite.colors];
  const PoseLayout *layout = fighter_pose_layout(sprite.sheet,POSE_CRUISE);
  SpriteTile pixels[MAX_POSE_TILES];
  if(!layout || read_fighter_pose(sprite.sheet,POSE_CRUISE,pixels,MAX_POSE_TILES) < layout->count)
    return false;
  for(unsigned i = 0; i < layout->count; i++) {
    int left = x-layout->tiles[i].x-8;
    int top = y+layout->tiles[i].y+1;
    for(int row = 0; row < 8; row++)
      for(int col = 0; col < 8; col++) {
        unsigned ink = pixels[i][row][7-col];
        if(ink && (unsigned)(left+col) < 256)
          color_pixel(screen[top+row][left+col],colors[ink]);
      }
  }
  return true;
}

bool draw_saiyan_flight(uint8_t screen[][256][3], const ChaseTiles *coast, unsigned tick, unsigned departure, bool clearing) {
  for(unsigned y = 0; y < 240; y++) {
    /* Clearing the text delays the sky scroll until scanline 12. */
    unsigned sky = tick-(clearing && y < 12);
    LandscapeRow row = {(512-2*tick%512)%512,(432+y)%512,(512-sky%512)%512,16+y,false};
    paint_landscape_row(screen,y,coast,&stages[EARTH_PLAIN_STAGE],coast->shore,row);
  }
  if(departure >= 24) return true;
  /* Both fighters enter at four pixels per frame. During the reading
   * pause they drift in opposite directions on an eight-frame beat. */
  unsigned travel = tick-departure;
  int x = travel < 47 ? 288-4*(int)travel : 100;
  unsigned beat = travel < 49 ? 0 : ((travel-49)/8+1)%8;
  int spread = beat > 4 ? 8-beat : beat;
  int vegetaY = 88-(travel >= 81 && (travel-81)%64 < 16);
  int nappaY = 56-(travel >= 73 && (travel-73)%64 < 16);
  x -= 8*(int)departure;
  return draw_cruising_fighter(screen,F_NAPPA,x+32+spread,nappaY) &&
         draw_cruising_fighter(screen,F_VEGETA,x-spread,vegetaY);
}

void draw_pod_descent(uint8_t screen[][256][3], const ChaseTiles *coast, unsigned tick) {
  unsigned ground = tick < 50 ? 312 : 312+6*(tick-49);
  for(unsigned y = 0; y < 240; y++) {
    unsigned sky = y+4*tick;
    LandscapeRow row = {0,(ground+y)%512,0,sky%256,sky < 256};
    if(y == 1 && tick >= 65) {
      /* The display switches the foreground page two dots into line one. */
      paint_landscape_row(screen,y,coast,&stages[EARTH_PLAIN_STAGE],coast->shore,row);
      row.groundY %= 256;
      for(unsigned x = 2; x < 256; x++)
        color_pixel(screen[y][x],landscape_color(coast,&stages[EARTH_PLAIN_STAGE],coast->shore,row,x));
      continue;
    }
    paint_landscape_row(screen,y,coast,&stages[EARTH_PLAIN_STAGE],coast->shore,row);
  }
}

void draw_rocky_plain(uint8_t screen[][256][3], const ChaseTiles *coast, unsigned pan) {
  for(unsigned y = 0; y < 168; y++) {
    LandscapeRow row = {(512-2*pan%512)%512,y,(512-pan%512)%512,y+88,false};
    paint_landscape_row(screen,y,coast,&stages[NAMEK_ROCK_STAGE],coast->shore,row);
  }
}

bool draw_warning_panel(uint8_t screen[][256][3], const TextFont *font, unsigned hero,
                        unsigned enemy, bool faces, unsigned age, bool prompt) {
  TextPage page = {0};
  draw_text_box(&page,22,false);
  if(age && !battle_message(&page,229,hero,enemy,0,age-1,0)) return false;
  if(prompt && page.promptColumn < TEXT_COLUMNS)
    page.tiles[page.promptRow][page.promptColumn] = 0x292a;
  return draw_result(screen,font,&page,hero,faces,true) &&
         (!faces || panel_portrait(screen,enemy,false));
}

bool draw_change_panel(uint8_t screen[][256][3], const TextFont *font, unsigned face, unsigned palette) {
  TextPage page = {0};
  draw_text_box(&page,22,false);
  return draw_result(screen,font,&page,face,false,true) && draw_face(screen,face,palette,true);
}

bool draw_copy_panel(uint8_t screen[][256][3], const TextFont *font,
                     unsigned fighter, unsigned tick, bool portrait, bool finished) {
  TextPage page = {0};
  draw_text_box(&page,22,false);
  /* By the result page both name inserts already refer to the new fighter. */
  if(finished) {
    if(!battle_message(&page,77,fighter,fighter,0,512,UINT32_MAX)) return false;
  } else if(tick >= 3 && !battle_message(&page,61,F_COPYMAN,0,0,tick-2,UINT32_MAX))
    return false;
  return draw_result(screen,font,&page,fighter,portrait,false);
}

bool draw_form_panel(uint8_t screen[][256][3], const TextFont *font,
                     unsigned fighter, unsigned number) {
  TextPage page = {0};
  draw_text_box(&page,22,false);
  if(number) {
    unsigned line = fighter == F_FRIEZA3 ? FRIEZA_FINAL_LINE :
                    fighter == F_FRIEZA1 ? FRIEZA_CHANGE_LINE : ZARBON_LINE;
    const char *speech = message_text(1,line);
    const char *split = speech ? strstr(speech,"{page}") : NULL;
    if(!split || number > 2) return false;
    char first[MESSAGE_CAPACITY];
    size_t length = split-speech;
    if(length >= sizeof first) return false;
    memcpy(first,speech,length);
    first[length] = 0;
    MessageBuffer encoded;
    const char *text = number == 1 ? first : split+6;
    /* draw_result already supplies the right-hand portrait. */
    if(fighter == F_FRIEZA3 && !strncmp(text,"{right:55}",10)) text += 10;
    if(!encode_message(&encoded,text)) return false;
    TextMessage message = {{encoded.bytes,encoded.size},8,24,true};
    TextSpan inserts[6] = {0};
    if(!print_text_speed(&page,message,inserts,512,UINT32_MAX,2)) return false;
  }
  return draw_result(screen,font,&page,fighter,number != 0,false);
}

bool draw_training_panel(uint8_t screen[][256][3], const TextFont *font, unsigned line, unsigned amount,
                         unsigned age, unsigned fast) {
  TextPage page = {0};
  draw_text_box(&page,22,false);
  if(line && !battle_message(&page,line,0,0,amount,age,fast)) return false;
  return draw_result(screen,font,&page,0,false,false);
}

bool draw_awakening_panel(uint8_t screen[][256][3], const TextFont *font,
                          AwakeningSpeech speech, unsigned face, unsigned age, unsigned delay) {
  TextPage page = {0};
  draw_text_box(&page,22,false);
  if(age >= delay &&
     !battle_message(&page,speech.line,speech.first,speech.second,0,age-delay,UINT32_MAX))
    return false;
  return draw_result(screen,font,&page,face,true,true);
}

/* Time starts when the battle window opens. On the paired shot the
 * printer runs behind the camera cut. A leading name costs one extra
 * step. Kaioken instead pauses for two frames after its factor. */
static unsigned attack_text_start(unsigned line) {
  return line == 14 ? 29 : 53;
}

static unsigned attack_text_age(unsigned line, unsigned tick) {
  unsigned age = tick-attack_text_start(line);
  if(line != 14) return age + (line == 182 || line == 183 ? 7 : 6);
  if(age >= 12) return age-2;
  return age >= 9 ? 8 : age;
}

/* On the next turn an early press can speed up the leading name
 * before the first visible line of text. */
static unsigned attack_fast_age(AttackPanel panel) {
  unsigned start = attack_text_start(panel.line);
  if(panel.confirmTick < start) return UINT32_MAX;
  if(panel.line == NEXT_ATTACK && panel.confirmTick == start) return 2;
  return panel.confirmTick-start+attack_text_age(panel.line,start);
}

static unsigned attack_text(TextPage *page, AttackPanel panel, unsigned age, unsigned fast) {
  unsigned actor = panel.names.exchanged ? panel.names.actor : panel.actor;
  unsigned target = panel.names.exchanged ? panel.names.target : panel.target;
  return battle_message(page,panel.line,actor,target,panel.factor,age,fast);
}

/* The paired introduction holds the printed line for one second.
 * Basic attacks then show an empty window until the cards arrive. */
unsigned attack_intro_duration(AttackPanel panel) {
  TextPage page = {0};
  unsigned start = attack_text_start(panel.line);
  unsigned lead = attack_text_age(panel.line,start);
  unsigned fast = attack_fast_age(panel);
  unsigned duration = attack_text(&page,panel,0,fast);
  return duration ? start-lead+duration+60+ATTACK_WINDOW_CLEAR : 0;
}

bool accelerate_attack_panel(AttackPanel *panel, unsigned tick) {
  if(panel->confirmTick) return false;
  if(tick < attack_text_start(panel->line)) {
    if(panel->line != NEXT_ATTACK) return false;
    panel->confirmTick = attack_text_start(panel->line);
    return true;
  }
  TextPage page = {0};
  unsigned duration = attack_text(&page,*panel,0,UINT32_MAX);
  if(attack_text_age(panel->line,tick)+1 >= duration) return false;
  panel->confirmTick = tick+2;
  return true;
}

bool draw_attack_panel(uint8_t screen[][256][3], const TextFont *font,
                       AttackPanel panel, unsigned tick, bool clearText) {
  TextPage page = {0};
  draw_text_box(&page,22,false);
  bool solo = panel.line == 14;
  bool gathering = panel.line == 182;
  unsigned start = attack_text_start(panel.line);
  if(!clearText && tick >= start) {
    unsigned age = attack_text_age(panel.line,tick);
    unsigned fast = attack_fast_age(panel);
    if(!attack_text(&page,panel,age,fast)) return false;
  }
  unsigned arrival = solo ? 11 : gathering ? 5 : 13;
  if(!draw_result(screen,font,&page,panel.actor,tick >= arrival,panel.ally)) return false;
  return solo || tick < 13 || panel_portrait(screen,panel.target,!panel.ally);
}

unsigned counter_announcement_frames(unsigned actor, unsigned fast) {
  TextPage page = {0};
  return battle_message(&page,COUNTER,actor,0,0,0,fast);
}

unsigned cancellation_frames(unsigned fighter, unsigned fast) {
  TextPage page = {0};
  return battle_message(&page,CANCEL,0,fighter,0,0,fast);
}

/* Message 343. The defender cancels the attack with a burst of ki. */
bool cancel_attack_panel(uint8_t screen[][256][3], const TextFont *font, unsigned fighter,
                         unsigned tick, bool allyTarget, unsigned fast, bool message) {
  TextPage page = {0};
  draw_text_box(&page,22,false);
  if(message && tick >= 9 &&
     !battle_message(&page,CANCEL,0,fighter,0,tick-9,fast)) return false;
  return draw_result(screen,font,&page,fighter,true,allyTarget);
}

bool counter_panel(uint8_t screen[][256][3], const TextFont *font, unsigned actor,
                   unsigned tick, unsigned duration, unsigned fast) {
  TextPage page = {0};
  draw_text_box(&page,22,false);
  if(tick+9 < duration) {
    NameBuffer storage;
    TextSpan name;
    if(!dialogue_insert(&name,&storage,0x8000|actor) || name.size > 8) return false;
    /* The counter resumes with five glyphs visible. Skip one printer
     * frame after the cut once the attacker's name is complete. */
    unsigned age = tick+4+(tick && tick+5 > name.size);
    if(!battle_message(&page,COUNTER,actor,0,0,age,fast)) return false;
  }
  return draw_result(screen,font,&page,actor,false,false);
}

static bool defeat_message(TextPage *page, unsigned target, bool ally, unsigned visible, unsigned prompt) {
  NameBuffer storage;
  TextSpan name;
  if(!dialogue_insert(&name,&storage,0x8000|target)) return false;
  /* The fade reveals the name and particle together. The ally line
   * also includes a carriage return before the first counted glyph. */
  unsigned age = name.size+1+ally+visible;
  if(!battle_message(page,ally ? LOST : ENEMY_LOST,0,target,0,age,UINT32_MAX)) return false;
  if(!ally && prompt && page->promptColumn < TEXT_COLUMNS)
    page->tiles[page->promptRow][page->promptColumn] = prompt;
  return true;
}

static unsigned print_victory(TextPage *page, VictoryPage line, unsigned age, unsigned fast) {
  unsigned name = line.line == CARD_WON ? line.value : line.hero;
  return timed_message(page,line.line,name,0,line.value,age,fast,line.speed);
}

unsigned victory_frames(VictoryPage line, unsigned fast) {
  TextPage page = {0};
  return print_victory(&page,line,0,fast);
}

bool victory_panel(uint8_t screen[][256][3], const TextFont *font, VictoryPage line,
                   unsigned elapsed, unsigned start, unsigned fast, unsigned blink,
                   unsigned previousHero, bool portrait) {
  TextPage page = {0};
  draw_text_box(&page,22,false);
  if(elapsed >= start) {
    unsigned age = elapsed-start;
    unsigned frames = print_victory(&page,line,age,fast);
    if(!frames) return false;
    unsigned phase = (elapsed+16-blink)%16;
    /* Level, training and accelerated messages release the prompt
     * after the final glyph, even on a blink boundary. */
    bool training = line.line == KI_GAIN_LINE || line.line == KI_MISS_LINE ||
                    (line.line >= KI_FIRST_COST_LINE && line.line <= KI_LAST_COST_LINE);
    unsigned ready = frames - (!training && line.line != LEVEL_REACHED && fast == UINT32_MAX);
    if(age >= ready+phase%8 && page.promptColumn < TEXT_COLUMNS)
      page.tiles[page.promptRow][page.promptColumn] = phase < 8 ? 0x292a : 0x2929;
  }
  if(line.line == LEVEL_REACHED && portrait && elapsed+11 <= start && start != UINT32_MAX) {
    /* The portrait tiles change one frame before the palette. */
    unsigned face = elapsed+11 == start ? line.hero : previousHero;
    return draw_result(screen,font,&page,line.hero,false,true) &&
           draw_face(screen,face,previousHero,true);
  }
  return draw_result(screen,font,&page,line.hero,portrait,true);
}

unsigned beam_defeat_frames(unsigned target, unsigned fast) {
  TextPage page = {0};
  return battle_message(&page,ENEMY_LOST,0,target,0,0,fast);
}

bool beam_defeat_panel(uint8_t screen[][256][3], const TextFont *font, unsigned target,
                       unsigned age, unsigned fast, bool message, DefeatPrompt prompt) {
  TextPage page = {0};
  draw_text_box(&page,22,false);
  if(message && age >= 30) {
    /* Seven printer steps elapse during the fade. The arrow blinks on
     * an independent eight-frame clock once the end command is read. */
    unsigned printed = age-30+7;
    unsigned frames = battle_message(&page,ENEMY_LOST,0,target,0,printed,fast);
    if(!frames) return false;
    unsigned blink = prompt == SHOCKWAVE_PROMPT ? 38 : 37;
    bool firstDown = prompt == BEAM_PROMPT;
    if(prompt == ENERGY_WAVE_PROMPT) blink = 44;
    if(prompt == SPLASH_PROMPT) {
      firstDown = fast != UINT32_MAX;
      blink = firstDown ? 36 : 46;
    }
    if(age >= blink && printed+1-(age-blink)%8 >= frames && page.promptColumn < TEXT_COLUMNS)
      page.tiles[page.promptRow][page.promptColumn] = ((age-blink)%16 < 8) == firstDown ? 0x2929 : 0x292a;
  }
  return draw_result(screen,font,&page,target,age != 0,false);
}

bool counter_defeat_panel(uint8_t screen[][256][3], const TextFont *font, unsigned target,
                          bool ally, bool light, unsigned age, bool message) {
  TextPage page = {0};
  draw_text_box(&page,22,false);
  if(message && age >= 30) {
    unsigned time = age-30;
    unsigned visible = ally ? (light ? 10 : time+2+2*(time >= 5)) : light ? 2+3*time : time;
    unsigned prompt = !light || time < 10 ? 0 : (time-10)%16 < 8 ? 0x2929 : 0x292a;
    if(!defeat_message(&page,target,ally,visible,prompt)) return false;
  }
  return draw_result(screen,font,&page,target,true,ally);
}

unsigned rush_announcement_frames(unsigned actor, unsigned target, unsigned fast) {
  TextPage page = {0};
  return battle_message(&page,FOLLOW,actor,target,0,0,fast);
}

bool follow_rush_panel(uint8_t screen[][256][3], const TextFont *font, unsigned actor,
                       unsigned target, bool reverse, bool direct, unsigned tick, unsigned fast) {
  TextPage page = {0};
  draw_text_box(&page,22,false);
  if(tick >= RUSH_ANNOUNCEMENT && tick < 180) {
    unsigned age = tick-RUSH_ANNOUNCEMENT;
    /* The announcement has a three-frame longer hold than the result. */
    if(age < rush_announcement_frames(actor,target,fast)+63 &&
       !battle_message(&page,FOLLOW,actor,target,0,age,fast)) return false;
  }
  if(reverse && tick) tick--;
  if(reverse && tick >= 209 && tick < (direct ? 275u : 279u)) {
    unsigned age = tick-209;
    unsigned visible = direct ? age+2 : age < 2 ? 0 : age-1;
    if(direct && age >= 3) visible += 2*(age-2);
    if(!direct && age >= 8) visible += 2;
    if(!defeat_message(&page,target,true,visible,false)) return false;
  } else if(!reverse && tick >= 209 && tick < 218) {
    if(!defeat_message(&page,target,false,tick-209,false)) return false;
  }
  return draw_result(screen,font,&page,target,tick >= 180,reverse);
}

bool rush_damage_panel(uint8_t screen[][256][3], const TextFont *font, unsigned target,
                       unsigned damage, bool reverse, unsigned age, unsigned fast, bool message) {
  TextPage page = {0};
  draw_text_box(&page,22,false);
  if(message && age >= 8 && !hit_message(&page,target,damage,false,age-8,fast)) return false;
  return draw_result(screen,font,&page,target,true,reverse);
}

unsigned flare_message_frames(unsigned fighter, bool blinded, unsigned fast) {
  TextPage page = {0};
  return battle_message(&page,blinded ? BLINDED : NO_EFFECT,0,fighter,0,0,fast);
}

bool flare_panel(uint8_t screen[][256][3], const TextFont *font, unsigned fighter,
                 bool blinded, unsigned tick, unsigned fast, bool message) {
  TextPage page = {0};
  draw_text_box(&page,22,false);
  if(tick >= 9 && message &&
     !battle_message(&page,blinded ? BLINDED : NO_EFFECT,0,fighter,0,tick-9,fast)) return false;
  return draw_result(screen,font,&page,fighter,tick != 0,false);
}

bool draw_empty_result(uint8_t screen[][256][3], const TextFont *font,
                       unsigned fighter, bool portrait, bool allyTarget) {
  TextPage page = {0};
  draw_text_box(&page,22,false);
  return draw_result(screen,font,&page,fighter,portrait,allyTarget);
}

bool damage_panel(uint8_t screen[][256][3], const TextFont *font,
                         unsigned fighter, unsigned damage, unsigned tick,
                         unsigned fastAge, bool message, bool allyTarget) {
  TextPage page = {0};
  draw_text_box(&page,22,false);
  if(tick >= 106 && message &&
     !hit_message(&page,fighter,damage,false,tick-106,fastAge)) return false;
  return draw_result(screen,font,&page,fighter,tick >= 98,allyTarget);
}

bool dodge_panel(uint8_t screen[][256][3], const TextFont *font, unsigned fighter,
                 unsigned tick, bool allyTarget, unsigned fast, unsigned clear) {
  TextPage page = {0};
  draw_text_box(&page,22,false);
  if(tick >= 99 && tick < clear &&
     !hit_message(&page,fighter,0,true,tick-99,fast > 99 ? fast-99 : 0)) return false;
  return draw_result(screen,font,&page,fighter,tick >= 88,allyTarget);
}

bool draw_landing(uint8_t screen[][256][3], const ChaseTiles *coast, const LandingTiles *tiles,
                 const TextFont *font, LandingStage stage, unsigned fighter, bool allyTarget,
                  unsigned damage, unsigned tick) {
  unsigned duration = landing_duration(stage,fighter,allyTarget);
  if(tick >= duration || (unsigned)stage >= LANDING_STAGES) return false;
  const BattleLandscape *art = &stages[stage];
  bool message = tick < duration-9;
  unsigned sheet = fall_sheet(fighter);
  bool kai = stage == KAI_HOUSE_STAGE;
  unsigned delay = fall_delay(sheet,allyTarget,kai);
  if(tick >= delay) tick -= delay;
  CameraStart camera = kai ? kai_camera(fighter,sheet,allyTarget)
                           : camera_start(fighter,sheet,allyTarget);
  draw_landscape(screen,coast,art,kai ? tiles->lawn : coast->shore,tick,camera);
  if(tick <= 24 && !draw_fall(screen,tiles,fighter,sheet,allyTarget,tick)) return false;
  if(tick >= 27) draw_debris(screen,tiles,art,tick,allyTarget,OPENING_VIEW);
  unsigned confirm = kai ? 2+allyTarget : allyTarget ? 12 : 14;
  return damage_panel(screen,font,fighter,damage,tick,confirm-delay,message,allyTarget);
}

bool draw_cliff(uint8_t screen[][256][3], const ChaseTiles *coast, const LandingTiles *tiles,
                const TextFont *font, LandingStage stage, unsigned fighter, bool allyTarget,
                unsigned damage, unsigned tick) {
  unsigned sheet = fall_sheet(fighter);
  unsigned duration = cliff_duration(fighter,allyTarget);
  if(tick >= duration || (unsigned)stage >= LANDING_STAGES ||
     stage == KAI_HOUSE_STAGE || stage == EARTH_SEA_STAGE || stage == NAMEK_SEA_STAGE) return false;
  int delay = crash_delay(fighter,sheet,allyTarget);
  unsigned phase = crash_phase(tick,delay,allyTarget && sheet == SHEET_GULDO);
  if(!draw_crash(screen,coast,tiles,&stages[stage],fighter,sheet,allyTarget,phase)) return false;
  /* Confirm repeats every 32 frames. The long third-form shot starts
   * the message while the button is still down. */
  int pulse = (allyTarget ? 15 : 14)-delay;
  unsigned fastAge = pulse == -1 ? 0 : (pulse+32)%32;
  return damage_panel(screen,font,fighter,damage,phase+5,fastAge,tick < duration-9,allyTarget);
}
