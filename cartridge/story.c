#include "engine/transformation.h"
#include "engine/dialogue.h"
#include "engine/growth.h"
#include "engine/dragon.h"
#include "art.h"
#include "compress.h"
#include "engine/streaks.h"
#include "engine/battle_screen.h"
#include "story_assets.h"
#include "engine/chase.h"
#include "engine/landing.h"
#include "engine/conversations.h"
#include <string.h>
#include "story_codes.inc"

enum { DIRECTORY = 0xd109, PATHS = 0xdfae, END = 0xe035 };

static void word(uint8_t *out, unsigned n) {
  out[0] = n;
  out[1] = n >> 8;
}

static unsigned assignment(uint8_t *p, StoryCommand c) {
  unsigned field = assignment_fields[c.op], v = c.value;
  if(!field) return 0;
  switch(c.op) {
    case STORY_SET_FLAGS: case STORY_SET_INSERT_BYTE: case STORY_SET_NUMBER_DIGIT:
      field += c.detail;
      break;
    case STORY_HIDE_WALKER: case STORY_SHOW_WALKER:
      if(c.detail >= WALKER_SLOTS || v >= 64) return 0;
      field += 7*c.detail;
      v = c.op == STORY_SHOW_WALKER ? 128+v : 0;
      break;
    case STORY_CLEAR_SCENE_ACTOR: field += 7*v; v = 0; break;
    case STORY_TRANSITION: v |= 128; break;
    case STORY_ESCAPE_RULE:
      v = v == ESCAPE_BLOCKED ? 64 : v == ESCAPE_GUARANTEED ? 32 : 0;
      break;
    case STORY_OPENING_RULE: v *= 32; break;
    case STORY_OVERRIDE_PLAYER: v |= c.detail*128; break;
    case STORY_HIDE_OBJECT_ON_RETURN: case STORY_LOCK_CAMERA:
    case STORY_SKIP_INTRO: case STORY_RESTORE_BEFORE_BATTLE: v *= 128; break;
    default: break;
  }
  if(v > 255) return 0;
  p[0] = v ? 19 : 26;
  word(p+1, field);
  p[3] = v;
  return v ? 4 : 3;
}

static unsigned scene(uint8_t *p, StoryCommand c) {
  for(unsigned i = 0; i < sizeof scenes/sizeof *scenes; i++) {
    StoryCommand s = scenes[i];
    if(s.op != c.op || s.value != c.value || s.detail != c.detail ||
       s.position.x != c.position.x || s.position.y != c.position.y ||
       s.target != c.target) continue;
    p[0] = 27;
    p[1] = i;
    return 2;
  }
  return 0;
}

/* Branch addresses are filled in on the second pass. */
static unsigned command(uint8_t p[7], StoryCommand c, const uint16_t *addresses) {
  static const uint8_t simple[STORY_OP_COUNT] = {
    [STORY_END]=1, [STORY_CLEAR_WINDOW]=22, [STORY_SAVE_VIEW]=34,
    [STORY_RESTORE_VIEW]=35, [STORY_KEEP_WINDOW]=45, [STORY_SAVE_ORDER]=49
  };
  static const uint8_t single[STORY_OP_COUNT] = {
    [STORY_SOUND]=6, [STORY_MUSIC]=7, [STORY_SET_FLAG]=12, [STORY_CLEAR_FLAG]=13,
    [STORY_DELAY]=16, [STORY_WALK]=23, [STORY_WALK_WITH_SCROLL]=39,
    [STORY_EFFECT]=41, [STORY_REMOVE_ACTOR]=42, [STORY_RESTORE_HERO]=43,
    [STORY_CHANGE_EVENT]=46
  };
  unsigned v = c.value, d = c.detail;
  if(!c.op || (unsigned)c.op >= STORY_OP_COUNT) return 0;
  if(simple[c.op]) { p[0] = simple[c.op]; return 1; }
  if(single[c.op]) {
    if(v > 255 && !(c.op == STORY_DELAY && v == 256)) return 0;
    p[0] = single[c.op]; p[1] = v;
    return 2;
  }
  switch(c.op) {
    case STORY_PLACE_ACTOR:
      p[0] = 3; p[1] = v; word(p+2, c.position.x); word(p+4, c.position.y);
      return 6;
    case STORY_MOVE_ACTOR: case STORY_RECRUIT:
      p[0] = c.op == STORY_MOVE_ACTOR ? 4 : 28; p[1] = v; p[2] = d;
      return 3;
    case STORY_DIALOGUE:
      if(v >= FIELD_SCRIPTS) return 0;
      p[0] = 5; word(p+1, v); return 3;
    case STORY_IF_FLAG: case STORY_BATTLE: case STORY_JUMP:
    case STORY_CALL: case STORY_TRAINING_BATTLE: {
      if(c.target >= REV1_COMMANDS) return 0;
      unsigned target = addresses[c.target];
      if(c.op == STORY_IF_FLAG) {
        p[0] = 11; p[1] = v; word(p+2, target); return 4;
      }
      if(c.op == STORY_BATTLE) {
        p[0] = 17; p[1] = v; p[2] = d; word(p+3, target); return 5;
      }
      p[0] = c.op == STORY_JUMP ? 18 : c.op == STORY_TRAINING_BATTLE ? 48 : v ? 37 : 31;
      word(p+1, target);
      return 3;
    }
    case STORY_SHOW_SCREEN_ACTOR:
      p[0] = 14; p[1] = v; p[2] = 0xa1 | (d<<1);
      word(p+3, 0x1000+128*c.target); p[5] = c.position.y; p[6] = c.position.x;
      return 7;
    case STORY_INSERT:
      p[0] = 29; p[1] = d; p[2] = v >> 8; p[3] = v; return 4;
    case STORY_LOAD_BACKDROP:
      p[0] = 30; p[1] = v; p[2] = d; p[3] = c.target; return 4;
    case STORY_RETURN: p[0] = v ? 38 : 32; return 1;
    case STORY_TRANSITION:
      if(d) return scene(p, c);
      if(v == 2) { p[0] = 33; p[1] = v; return 2; }
      return assignment(p, c);
    case STORY_ACTOR_ART: case STORY_SCREEN_EFFECT:
      p[0] = c.op == STORY_ACTOR_ART ? 36 : 40;
      p[1] = d == FADE_OUT ? 143 : 15; p[2] = v;
      return c.op == STORY_ACTOR_ART ? 3 : 2;
    case STORY_MAP_CHANGE:
      p[0] = 44; p[1] = d; p[2] = v;
      word(p+3, c.position.x); word(p+5, c.position.y); return 7;
    case STORY_INCREMENT_ATTEMPTS: p[0] = 47; word(p+1, 0x1b6); return 3;
    default: return assignment_fields[c.op] ? assignment(p, c) : scene(p, c);
  }
}

static bool pack_program(uint8_t *out) {
  uint16_t addresses[REV1_COMMANDS] = {0};
  for(unsigned pass = 0; pass < 2; pass++) {
    unsigned pos = 2*REV1_EVENTS;
    for(unsigned i = 0; i < REV1_COMMANDS; i++) {
      StoryCommand cue = rev1_story.commands[i];
      uint8_t code[7];
      addresses[i] = DIRECTORY+pos;
      unsigned size = command(code, cue, addresses);
      if(!size || pos+size > PATHS-DIRECTORY) return false;
      if(pass && cue.op == STORY_REJOIN_OPENING &&
         addresses[cue.target] != addresses[i]+size+12) return false;
      memcpy(out+pos, code, size);
      pos += size;
    }
    if(pos != PATHS-DIRECTORY) return false;
  }
  for(unsigned i = 0; i < REV1_EVENTS; i++) {
    if(rev1_story.entries[i] >= REV1_COMMANDS) return false;
    word(out+2*i, addresses[rev1_story.entries[i]]);
  }
  unsigned pos = PATHS-DIRECTORY+2*REV1_PATHS;
  for(unsigned i = 0; i < REV1_PATHS; i++) {
    const StoryPath *path = &rev1_story.paths[i];
    if(!path->count || path->count > STORY_PATH_SEGMENTS ||
       pos+3*path->count >= END-DIRECTORY) return false;
    word(out+(PATHS-DIRECTORY)+2*i, DIRECTORY+pos);
    for(unsigned j = 0; j < path->count; j++) {
      StorySegment step = path->segments[j];
      if(!step.duration || step.duration > 256 || step.direction > FACE_RIGHT) return false;
      out[pos++] = step.direction;
      out[pos++] = step.speed;
      out[pos++] = (uint8_t)step.duration; /* Zero encodes 256 ticks. */
    }
    out[pos++] = 255;
  }
  return pos == END-DIRECTORY;
}

/* The eight-step effect at $00:FA63 starts with two of the chase
 * projectile poses. Larger stages mirror the same 16-pixel cells in
 * each quadrant. Keep the original drawing order for sprite priority. */
typedef struct { int8_t col, row; uint8_t tile; } BurstCell;
static const BurstCell burstCells[] = {
  /* 4 cells */
  { 0, 0, 4}, { 0,-1, 4}, {-1, 0, 4}, {-1,-1, 4},
  /* 12 cells */
  { 0, 0,10}, { 0,-1,10}, {-1, 0,10}, {-1,-1,10}, { 1, 0, 8}, { 1,-1, 8},
  {-2, 0, 8}, {-2,-1, 8}, { 0, 1, 6}, {-1, 1, 6}, { 0,-2, 6}, {-1,-2, 6},
  /* 16 cells */
  { 0, 0,34}, {-1, 0,34}, { 0,-1,34}, {-1,-1,34}, { 1, 0,32}, { 1,-1,32},
  {-2, 0,32}, {-2,-1,32}, {-1, 1,14}, { 0, 1,14}, { 0,-2,14}, { 1, 1,12},
  { 1,-2,12}, {-2, 1,12}, {-1,-2,14}, {-2,-2,12},
  /* 36 cells */
  { 2, 2,36}, { 1, 2,38}, { 0, 2,40}, {-1, 2,40}, {-2, 2,38}, {-3, 2,36},
  { 2, 1,42}, { 1, 1,34}, { 0, 1,34}, {-3, 1,42}, {-1, 1,34}, {-2, 1,34},
  { 2, 0,44}, { 1, 0,34}, { 0, 0,34}, {-3, 0,44}, {-1, 0,34}, {-2, 0,34},
  { 2,-1,44}, { 2,-2,42}, { 2,-3,36}, { 1,-3,38}, { 1,-1,34}, { 1,-2,34},
  { 0,-3,40}, { 0,-1,34}, { 0,-2,34}, {-3,-1,44}, {-3,-2,42}, {-1,-3,40},
  {-2,-3,38}, {-3,-3,36}, {-1,-1,34}, {-2,-1,34}, {-1,-2,34}, {-2,-2,34},
  /* 60 cells */
  { 3, 0,74}, { 2, 0,34}, { 1, 0,34}, { 0, 0,34}, {-2, 0,34}, {-3, 0,34},
  {-4, 0,74}, {-1, 0,34}, { 3, 1,72}, { 2, 1,34}, { 1, 1,34}, { 0, 1,34},
  {-1, 1,34}, {-2, 1,34}, {-3, 1,34}, {-4, 1,72}, { 3, 2,68}, { 2, 2,70},
  { 1, 2,34}, { 0, 2,34}, {-1, 2,34}, {-2, 2,34}, {-3, 2,70}, {-4, 2,68},
  { 2, 3,46}, { 1, 3,64}, { 0, 3,66}, {-1, 3,66}, {-2, 3,64}, {-3, 3,46},
  { 3,-1,74}, { 3,-2,72}, { 3,-3,68}, { 2,-1,34}, { 2,-2,34}, { 2,-3,70},
  { 2,-4,46}, { 1,-2,34}, { 1,-3,34}, { 1,-1,34}, { 1,-4,64}, { 0,-2,34},
  { 0,-3,34}, { 0,-4,66}, { 0,-1,34}, {-1,-2,34}, {-2,-2,34}, {-1,-3,34},
  {-2,-3,34}, {-2,-1,34}, {-3,-1,34}, {-3,-2,34}, {-4,-1,74}, {-4,-2,72},
  {-3,-3,70}, {-4,-3,68}, {-1,-4,66}, {-2,-4,64}, {-3,-4,46}, {-1,-1,34},
};

enum { BURST_STAGES = 8, BURST_POINTERS = 2*BURST_STAGES };
static bool pack_burst(uint8_t *directory, uint8_t *layouts, size_t space) {
  static const unsigned counts[] = {4,12,16,36,60};
  SpritePart parts[60];
  unsigned next = 0;
  size_t cursor = 0;
  for(unsigned stage = 0; stage < sizeof counts/sizeof *counts; stage++) {
    unsigned count = counts[stage];
    if(count > sizeof parts/sizeof *parts || count+next > sizeof burstCells/sizeof *burstCells ||
       space-cursor < 2+4*count) return false;
    word(directory+2*(stage+3),0xfab7+cursor);
    for(unsigned j = 0; j < count; j++) {
      BurstCell cell = burstCells[next++];
      unsigned flips = (cell.col >= 0 ? 64 : 0) | (cell.row >= 0 ? 128 : 0);
      parts[j] = (SpritePart){16*cell.col,16*cell.row,cell.tile,0x31|flips};
    }
    size_t size = pack_pose(layouts+cursor,&(ActorPose){parts,count,true});
    if(!size) return false;
    cursor += size;
  }
  /* The small ship used during the distant island shot follows the burst. */
  for(unsigned i = 0; i < 4; i++)
    parts[i] = (SpritePart){-8*(int)(i%2),-8*(int)(i/2),19-i,0x31};
  return space-cursor == 18 && pack_pose(layouts+cursor,&(ActorPose){parts,4,false}) == 18;
}

static bool pack_chase(Section *out) {
  const ChaseArt *art = &dodoria_chase;
  /* The final two pattern bands overlap code. Leave that routine intact. */
  out[0] = (Section){0x4259, 20, art->patterns};
  static uint8_t panel[6*14*2+3*66], effects[0x7cd3-0x7a63];
  uint8_t *shots = effects+BURST_POINTERS;
  size_t n = 0, m = 6;
  for(unsigned y = 0; y < 6; y++)
    for(unsigned x = 0; x < 14; x++, n += 2) word(panel+n, art->panel[y][x]);
  const unsigned order[] = {1,2,0,3,4,5};
  for(unsigned i = 0; i < CHASE_POSES; i++) {
    unsigned id = order[i];
    ActorPose pose = {art->parts[id], art->counts[id], art->large[id]};
    if(pose.count > 16) return false;
    if(i >= 3) word(shots+2*(i-3), 0xfa73+m);
    size_t bytes = pack_pose(i < 3 ? panel+n : shots+m, &pose);
    if(!bytes) return false;
    if(i < 3) n += bytes;
    else m += bytes;
  }
  out[1] = (Section){0x4413, n, panel};
  if(n != 326 || m != 68) return false;
  memcpy(effects,shots,2);
  memcpy(effects+2,shots,4);
  if(!pack_burst(effects,shots+m,sizeof effects-BURST_POINTERS-m)) return false;
  out[2] = (Section){0x7a63, sizeof effects, effects};
  return true;
}

static bool pack_coast_pages(Section *out, const uint16_t (*const pages[])[32],
                             const unsigned offsets[], unsigned count, unsigned foregrounds,
                             uint8_t packed[][PACKED_CAPACITY(2048)]) {
  for(unsigned i = 0; i < count; i++) {
    uint8_t page[2048];
    unsigned rows = i < foregrounds ? 21 : 32;
    for(unsigned y = 0; y < rows; y++)
      for(unsigned x = 0; x < 32; x++) word(page+64*y+2*x, pages[i][y][x]);
    out[i] = (Section){offsets[i], pack_graphics(page, rows*64, packed[i]), packed[i]};
    if(!out[i].length) return false;
  }
  return true;
}

#include "landscape_variants.inc"

/* Each grid row starts sixteen tiles after the previous row. Two
 * middle rows repeat the first three cells of the top row. */
static bool pack_landscape_variants(Section *out) {
  uint16_t grid[21][32];
  for(unsigned y = 0; y < 21; y++)
    for(unsigned x = 0; x < 32; x++) {
      unsigned cell = 16*y+x;
      if((y == 10 || y == 11) && x < 3) cell = x;
      unsigned tile = cell-1;
      unsigned palette = tile < sizeof gridPalette ? gridPalette[tile] : 0;
      grid[y][x] = cell ? tile | (palette<<10) : 0xffff;
    }
  const uint16_t (*pages[])[32] = {
    (const uint16_t (*)[32])grid,coastalMapWest,coastalMapEast,
    pairedMapWest,pairedMapEast,sharedMap,lowerMapWest,lowerMapEast,
    islandSky,namekLandingSky,sceneMap3
  };
  const unsigned offsets[] = {
    0x52c13,0x54b63,0x54cad,0x5345d,0x537af,0x53acd,0x53e97,0x540ff,
    0x553b7,0x555d4,0x557c8
  };
  enum { COUNT = sizeof pages/sizeof *pages };
  _Static_assert(COUNT == sizeof offsets/sizeof *offsets, "landscape variant offsets");
  static uint8_t packed[COUNT][PACKED_CAPACITY(2048)];
  if(!pack_coast_pages(out,pages,offsets,COUNT,3,packed)) return false;
  out[COUNT] = out[0];
  out[COUNT].start = 0x530f9;
  out[COUNT+1] = out[5];
  out[COUNT+1].start = 0x53cb2;
  return true;
}

static void landscape_pointer(uint8_t *dst, unsigned offset) {
  word(dst,0x8000|(offset&0x7fff));
  dst[2] = offset/0x8000;
}

static bool pack_indoor_landscapes(Section *out) {
  static const struct { unsigned id, ground, sky; } interior[] = {
    {1,0x8e700,0x8e7c0}, {3,0x8e6c0,0x8e780}, {5,0x8e680,0x8e740},
    {8,0x8e580,0x8e8c0}, {12,0x8e540,0x8e800}, {13,0x8e4c0,0x8e5c0}, {14,0x8e500,0x8e600}
  };
  static uint8_t directory[8][24], palettes[7][2][64], gravityColors[64], skyPair[6];
  static uint8_t packed[8][PACKED_CAPACITY(2048)];
  static uint8_t floorTiles[PACKED_CAPACITY(GRAVITY_FLOOR_TILES*16)];
  BattleLandscape room, gravity;
  if(!landscape_layers(&room,interior[0].id) || !landscape_layers(&gravity,GRAVITY_LANDSCAPE))
    return false;

  const uint16_t (*pages[])[32] = {
    room.pages[0],room.pages[2],gravity.pages[0],gravity.pages[3],
    gravity.pages[4],gravity.pages[5],extraSkyWest,extraSkyEast
  };
  const unsigned offsets[] = {0x52f77,0x52ad8,0x51802,0x504fc,0x51d08,0x51ecf,0x52743,0x5290a};
  if(!pack_coast_pages(out,pages,offsets,8,3,packed)) return false;
  unsigned count = 8;
  for(unsigned i = 0; i < 7; i++) {
    unsigned id = interior[i].id;
    if(!landscape_layers(&room,id)) return false;
    for(unsigned j = 0; j < 2; j++) {
      unsigned address = j ? interior[i].sky : interior[i].ground;
      const uint16_t *colors = j ? room.skyColors : room.groundColors;
      for(unsigned k = 0; k < 32; k++) word(palettes[i][j]+2*k,colors[k]);
      out[count++] = (Section){address,64,palettes[i][j]};
      landscape_pointer(directory[i]+3*j,address);
    }
    for(unsigned j = 0; j < 6; j++) landscape_pointer(directory[i]+6+3*j,offsets[j>=2]);
    out[count++] = (Section){0xe85f1+24*id,24,directory[i]};
  }
  uint8_t tiles[GRAVITY_FLOOR_TILES][8][8];
  if(!load_gravity_floor(tiles)) return false;
  size_t length = compress_tiles(tiles,GRAVITY_FLOOR_TILES,2,floorTiles);
  if(length != 0x77b75-0x7779e) return false;
  floorTiles[length++] = 0xff;
  out[count++] = (Section){0x7779e,length,floorTiles};
  for(unsigned j = 0; j < 32; j++) word(gravityColors+2*j,gravity.groundColors[j]);
  out[count++] = (Section){0x77b76,64,gravityColors};
  const unsigned entries[] = {0x77b76,0x77b76,offsets[2],offsets[2],0x5039c,offsets[3],offsets[4],offsets[5]};
  for(unsigned j = 0; j < 8; j++) landscape_pointer(directory[7]+3*j,entries[j]);
  out[count++] = (Section){0xe85f1+24*GRAVITY_LANDSCAPE,24,directory[7]};
  for(unsigned j = 0; j < 2; j++) landscape_pointer(skyPair+3*j,offsets[6+j]);
  out[count++] = (Section){0xe8759,6,skyPair};
  out[count++] = (Section){0xe9532,sizeof interiorChoices,interiorChoices};
  /* The final choice shares the first byte of the attack pattern table. */
  if(landscapeChoices[LANDSCAPE_CHOICES-1] != attackPatterns[0][0]) return false;
  out[count++] = (Section){0xe9555,LANDSCAPE_CHOICES-1,landscapeChoices};
  return count == 35;
}

static bool pack_landing(Section *out) {
  static LandingTiles tiles;
  static uint8_t packed[16][PACKED_CAPACITY(2048)], colors[7][64];
  static uint8_t debris[PACKED_CAPACITY(288*16)];
  const uint16_t (*pages[])[32] = {
    islandsWest,islandsEast,earthPlainWest,earthPlainEast,namekPlainWest,namekPlainEast,
    horizonWest,horizonEast,earthSkyWest,earthSkyEast,namekSeaWest,namekSeaEast,
    namekHillWest,namekHillEast,namekRockWest,namekRockEast
  };
  const unsigned offsets[] = {
    0x52096,0x521f8,0x5435f,0x54545,0x50fc0,0x5119b,0x54de1,0x5500b,
    0x5471b,0x54954,0x52351,0x52569,0x50b17,0x50d52,0x5137c,0x515b8
  };
  if(!load_landing_tiles(&tiles) || !pack_coast_pages(out,pages,offsets,16,6,packed)) return false;
  out[16] = (Section){0x73ac3,compress_tiles(tiles.debris,288,2,debris),debris};
  const uint16_t *palettes[] = {islandColors,coastalSkyColors,earthPlainColors,namekIslandColors,
                                sprayColors,namekSprayColors,dustColors};
  const unsigned address[] = {0x8e940,0x8e880,0x8e840,0x8e440,0x807fd,0x807dd,0x807bd};
  for(unsigned i = 0; i < 7; i++) {
    unsigned count = i < 4 ? 32 : 16;
    for(unsigned j = 0; j < count; j++) word(colors[i]+2*j,palettes[i][j]);
    out[17+i] = (Section){address[i],2*count,colors[i]};
  }

  /* Each stage has two palettes, two foregrounds, the shared upper sky
   * on both sides, and two lower sky layouts. */
  static uint8_t directory[LANDING_STAGES][24];
  const unsigned entries[LANDING_STAGES][6] = {
    [EARTH_SEA_STAGE]   = {address[0],address[1],offsets[0],offsets[1],offsets[6],offsets[7]},
    [EARTH_PLAIN_STAGE] = {address[2],address[1],offsets[2],offsets[3],offsets[8],offsets[9]},
    [NAMEK_SEA_STAGE]   = {address[3],0x8e640,offsets[0],offsets[1],offsets[10],offsets[11]},
    [NAMEK_SHORE_STAGE] = {0x8e400,0x8e640,0x50000,0x501dd,0x506da,0x5090e},
    [NAMEK_HILL_STAGE]  = {0x8e400,0x8e640,0x50000,0x501dd,offsets[12],offsets[13]},
    [KAI_HOUSE_STAGE]   = {0x8e480,0x8e900,0x51a36,0x51b96,0x5039c,0x5039c},
    [NAMEK_ROCK_STAGE]  = {0x8e400,0x8e640,offsets[4],offsets[5],offsets[14],offsets[15]}
  };
  for(unsigned i = 0; i < LANDING_STAGES; i++) {
    for(unsigned j = 0; j < 8; j++) {
      unsigned offset = j < 4 ? entries[i][j] : j < 6 ? 0x5039c : entries[i][j-2];
      landscape_pointer(directory[i]+3*j,offset);
    }
    out[24+i] = (Section){0xe85f1+24*landingIndex[i],24,directory[i]};
  }
  static uint8_t base[PACKED_CAPACITY(136*16)], rocks[PACKED_CAPACITY(188*32)];
  static uint8_t cliffColors[3][32];
  if(!load_cliff_tiles(&tiles.cliff)) return false;
  out[31] = (Section){0x757b5,compress_tiles(tiles.cliff.base,136,2,base),base};
  out[32] = (Section){0x75dc6,compress_tiles(tiles.cliff.rocks,188,4,rocks),rocks};
  const uint16_t *cliffPalettes[] = {cliffBaseColors,earthRocks,namekRocks};
  const unsigned cliffOffsets[] = {0x80a5d,0x80a7d,0x80a9d};
  for(unsigned i = 0; i < 3; i++) {
    unsigned count = i ? 16 : 4;
    for(unsigned j = 0; j < count; j++) word(cliffColors[i]+2*j,cliffPalettes[i][j]);
    out[33+i] = (Section){cliffOffsets[i],sizeof cliffColors[i],cliffColors[i]};
  }
  static uint8_t lawn[PACKED_CAPACITY(115*16)], kaiPages[2][PACKED_CAPACITY(2048)];
  static uint8_t kaiColors[2][64];
  const uint16_t (*house[])[32] = {kaiWest,kaiEast};
  const unsigned *kai = entries[KAI_HOUSE_STAGE];
  if(!pack_coast_pages(out+36,house,kai+2,2,2,kaiPages)) return false;
  for(unsigned i = 0; i < 2; i++) {
    const uint16_t *palette = i ? kaiSkyColors : kaiGroundColors;
    for(unsigned j = 0; j < 32; j++) word(kaiColors[i]+2*j,palette[j]);
    out[38+i] = (Section){kai[i],64,kaiColors[i]};
  }
  out[40] = (Section){0x8d691,compress_tiles(tiles.lawn,115,2,lawn),lawn};
  return out[16].length && out[31].length && out[32].length && out[40].length;
}

static bool pack_pursuit(Section *out) {
  static ChaseTiles tiles;
  static uint8_t packed[4][PACKED_CAPACITY(4096)], colors[3][64];
  if(!load_chase_tiles(&tiles)) return false;
  const uint16_t (*pages[])[32] = {shoreLeft, shoreRight, upperSky, skyLeft, skyRight};
  const unsigned offsets[] = {0x50000,0x501dd,0x5039c,0x506da,0x5090e};
  static uint8_t layouts[5][PACKED_CAPACITY(2048)];
  if(!pack_coast_pages(out,pages,offsets,5,2,layouts)) return false;
  out[5] = (Section){0x8c000, compress_tiles(tiles.shore, 256, 2, packed[0]), packed[0]};
  out[6] = (Section){0x8cc45, compress_tiles(tiles.sky, 243, 2, packed[1]), packed[1]};
  out[7] = (Section){0x57610, compress_tiles(tiles.flyers, 31, 4, packed[2]), packed[2]};
  out[8] = (Section){0x66194, compress_tiles(tiles.blasts, 92, 4, packed[3]), packed[3]};
  const uint16_t *palettes[] = {shoreColors, skyColors, flyerColors};
  const unsigned address[] = {0x8e400,0x8e640,0x43d3};
  for(unsigned i = 0; i < 3; i++) {
    for(unsigned j = 0; j < 32; j++) word(colors[i]+2*j, palettes[i][j]);
    out[9+i] = (Section){address[i], 64, colors[i]};
  }
  for(unsigned i = 0; i < 9; i++) if(!out[i].length) return false;
  return true;
}

/* Scene 10 and scene 15 load different parts of the same tile sheet. */
static unsigned pack_scene_strips(uint8_t *out, const SceneStrip *rows, unsigned count) {
  word(out,0);
  word(out+2,0x88);
  word(out+4,201);
  unsigned n = 6;
  for(unsigned i = 0; i < count; i++) {
    const SceneStrip *row = &rows[i];
    word(out+n,2*(row->x+32*row->y));
    out[n+2] = row->count;
    n += 3;
    for(unsigned j = 0; j < row->count; j++, n += 2) word(out+n,row->cells[j]);
  }
  word(out+n,0xffff);
  return n+2;
}

static unsigned pack_scene_parts(uint8_t *out, const SpritePart *parts, unsigned count, int center) {
  unsigned n = 0;
  out[n++] = 0;
  for(unsigned i = 0; i < count; i++) {
    out[n++] = parts[i].dy-center;
    out[n++] = parts[i].tile;
    out[n++] = parts[i].attributes;
    out[n++] = parts[i].dx;
  }
  out[n++] = 0x80;
  return n;
}

static void pack_force_cameras(Section *out) {
  /* The dispatcher indexes the entry records by four times the phase.
   * The first fighter loads in phase 3. Odd phases load the next one. */
  static uint8_t cameras[12+8*FORCE_COUNT], zoom[16+3*FORCE_ZOOM_STEPS];
  for(unsigned i = 0; i < FORCE_COUNT; i++) {
    const ForceEntry *entry = &forceEntries[i];
    uint8_t *p = cameras+12+8*i;
    p[0] = entry->flyer;
    word(p+1,entry->scale);
    word(p+3,entry->x);
    word(p+5,entry->y);
  }
  for(unsigned i = 0; i < FORCE_ZOOM_STEPS; i++) {
    word(zoom+2*i,0xc688+3*i);
    word(zoom+16+3*i,forceZoom[i].threshold);
    zoom[18+3*i] = forceZoom[i].step;
  }
  word(zoom+14,0xc678+sizeof zoom);
  out[0] = (Section){0x240a4,sizeof cameras,cameras};
  out[1] = (Section){0x24678,sizeof zoom,zoom};
}

static bool pack_force(Section *out) {
  SpriteTile tiles[FORCE_TILES];
  static uint8_t members[PACKED_CAPACITY(FORCE_TILES*32)], front[96], back[64];
  if(!load_force_tiles(tiles)) return false;
  out[0] = (Section){0x9bfa0,compress_tiles(tiles,FORCE_TILES,4,members),members};
  for(unsigned i = 0; i < 48; i++) word(front+2*i,forceFrontColors[i]);
  for(unsigned i = 0; i < 32; i++) word(back+2*i,forceBackColors[i]);
  out[1] = (Section){0x9e4e2,sizeof front,front};
  out[2] = (Section){0x46984,sizeof back,back};

  static uint8_t maps[16+23*(FORCE_ROWS+VILLAGE_ROWS)];
  unsigned n = pack_scene_strips(maps,forceRows,FORCE_ROWS);
  n += pack_scene_strips(maps+n,villageRows,VILLAGE_ROWS);
  out[3] = (Section){0x2683f,n,maps};

  static uint8_t pieces[2*5+4*(POD_PIECES+FORCE_TILES)], directory[32];
  n = pack_scene_parts(pieces,friezaPod,POD_UPPER,32);
  n += pack_scene_parts(pieces+n,friezaPod+POD_UPPER,POD_PIECES-POD_UPPER,88);
  /* Ginyu draws first even though his layout follows his teammates. */
  for(unsigned i = 0; i < 3; i++) {
    const ForceMember *member = &forceMembers[i];
    uint8_t *entry = directory+8*((i+1)%3);
    word(entry,0xf4c3+n);
    entry[2] = 4;
    word(entry+3,member->y);
    word(entry+5,member->x);
    entry[7] = 9;
    if(n+2+4*member->count > sizeof pieces) return false;
    n += pack_scene_parts(pieces+n,member->parts,member->count,0);
  }
  /* The island flash follows the three group poses in the directory. */
  word(directory+24,0xee93);
  directory[26] = 4;
  word(directory+27,196);
  word(directory+29,76);
  out[4] = (Section){0x274c3,n,pieces};
  out[5] = (Section){0x9eba7,sizeof directory,directory};
  return out[0].length != 0;
}

static bool pack_village(Section *out) {
  static VillageTiles tiles;
  static uint8_t guards[PACKED_CAPACITY(201*32)], pod[PACKED_CAPACITY(109*32)];
  static uint8_t sky[PACKED_CAPACITY(22*64)], skyPalette[128], guardsPalette[192], podPalette[32];
  if(!load_village_tiles(&tiles)) return false;
  uint8_t page[22*64];
  for(unsigned y = 0; y < 22; y++)
    for(unsigned x = 0; x < 32; x++) word(page+64*y+2*x, villageSky[y][x]);
  for(unsigned i = 0; i < 32; i++) {
    word(skyPalette+2*i,villageColors[i]);
    word(guardsPalette+2*i,villageColors[32+i]);
  }
  for(unsigned i = 0; i < 16; i++) word(podPalette+2*i,podColors[i]);
  out[0] = (Section){0x4b7b6, compress_tiles(tiles.guards, 201, 4, guards), guards};
  out[1] = (Section){0x9c87d, compress_tiles(tiles.pod, 109, 4, pod), pod};
  out[2] = (Section){0x559b7, pack_graphics(page, sizeof page, sky), sky};
  out[3] = (Section){0x45e84,sizeof skyPalette,skyPalette};
  out[4] = (Section){0x469c4,sizeof guardsPalette,guardsPalette};
  out[5] = (Section){0x9e542,sizeof podPalette,podPalette};
  return out[0].length && out[1].length && out[2].length;
}

/* The island and Namek use the same hull and shadow with different anchors. */
static bool pack_first_voyage(Section *out) {
  static uint8_t hull[170], shadow[26], directory[40], island[128], palettes[64];
  const CapsulePose *ship = namekianShip;
  if(2+4*ship[0].count != sizeof hull || 2+4*ship[1].count != sizeof shadow) return false;
  pack_scene_parts(hull,ship[0].parts,ship[0].count,0);
  pack_scene_parts(shadow,ship[1].parts,ship[1].count,0);
  static const unsigned order[] = {1,3,0,2};
  for(unsigned i = 0; i < 4; i++) {
    const CapsulePose *pose = ship+order[i];
    uint8_t *entry = directory+8*i;
    word(entry,pose->parts == ship[0].parts ? 0xeee7 : 0xf487);
    entry[2] = 4;
    word(entry+3,pose->y);
    word(entry+5,pose->x);
  }
  for(unsigned i = 0; i < 48; i++) word(island+2*i,islandLaunchColors[i]);
  for(unsigned i = 0; i < 32; i++) word(palettes+2*i,shipColors[i]);
  out[0] = (Section){0x26ee7,sizeof hull,hull};
  out[1] = (Section){0x27487,sizeof shadow,shadow};
  out[2] = (Section){0x9eb9f,8,directory};
  /* Center the four-tile sprite that follows the speed-line lists. */
  word(directory+32,0xffd3);
  directory[34] = 4;
  word(directory+35,96);
  word(directory+37,128);
  out[3] = (Section){0x9ed67,32,directory+8};
  out[4] = (Section){0x45e04,sizeof island,island};
  out[5] = (Section){0x9e461,sizeof palettes,palettes};
  return true;
}

/* Capsule artwork follows the Namekian ship in bank 04.
 * The bounce reuses the closed hatch two pixels lower. */
static bool pack_launch_poses(Section *out) {
  static uint8_t layouts[1536], directory[8*CAPSULE_POSES], steps[CAPSULE_STEPS];
  unsigned n = 0, shadow = 0;
  for(unsigned i = 0; i < CAPSULE_POSES; i++) {
    const CapsulePose *pose = &capsulePoses[i];
    uint8_t *entry = directory+8*i;
    if(i == HATCH_BOUNCE) {
      if(pose->parts != capsulePoses[HATCH_CLOSED].parts) return false;
      memcpy(entry,directory+8*HATCH_CLOSED,2);
    } else {
      /* A separate, shorter shadow for the other ship sits between
       * the hull drawings and the capsule shadow. */
      if(i == SHIP_SHADOW) shadow = n;
      word(entry,i == SHIP_SHADOW ? 0xf4a1 : 0xef91+n);
      if(n+2+4*pose->count > sizeof layouts) return false;
      n += pack_scene_parts(layouts+n,pose->parts,pose->count,0);
    }
    entry[2] = 4;
    word(entry+3,pose->y);
    word(entry+5,pose->x);
  }
  for(unsigned i = 0; i < CAPSULE_STEPS; i++) steps[i] = 26+capsuleSteps[i];
  out[0] = (Section){0x26f91,shadow,layouts};
  out[3] = (Section){0x274a1,n-shadow,layouts+shadow};
  out[1] = (Section){0x9ec6f,sizeof directory,directory};
  out[2] = (Section){0x248d3,sizeof steps,steps};
  return true;
}

static bool pack_capsule(Section *out) {
  static CapsuleTiles tiles;
  static uint8_t ship[PACKED_CAPACITY(169*32)], stars[PACKED_CAPACITY(27*32)];
  static uint8_t sky[PACKED_CAPACITY(2048)], colors[32+128];
  if(!load_capsule_tiles(&tiles)) return false;
  uint8_t page[2048];
  for(unsigned y = 0; y < 32; y++)
    for(unsigned x = 0; x < 32; x++) word(page+64*y+2*x, launchSky[y][x]);
  for(unsigned i = 0; i < 16; i++) {
    word(colors+2*i, starColors[i]);
  }
  for(unsigned i = 0; i < 32; i++) word(colors+32+2*i, launchColors[i]);
  out[0] = (Section){0x9ae64, compress_tiles(tiles.ship, 169, 4, ship), ship};
  out[1] = (Section){0x9e5a2, compress_tiles(tiles.stars, 27, 4, stars), stars};
  out[2] = (Section){0x55200, pack_graphics(page, sizeof page, sky), sky};
  out[3] = (Section){0x9e582, 32, colors};
  out[4] = (Section){0x45d84, 128, colors+32};
  static uint8_t chart[PACKED_CAPACITY(1536)];
  for(unsigned y = 0; y < 24; y++)
    for(unsigned x = 0; x < 32; x++) word(page+64*y+2*x, starChart[y][x]);
  out[5] = (Section){0x9e7bd, pack_graphics(page, 1536, chart), chart};
  return out[0].length && out[1].length && out[2].length && out[5].length;
}

static unsigned snake_tile_word(SnakeTile tile) {
  return tile.tile | (tile.palette << 10) | (tile.mirror ? 0x4000 : 0);
}

/* $04:8351 fills each background, then applies row runs on the path
 * and one rectangular block of individual cells on the cloud layer. */
static Section pack_snake_layout(void) {
  enum { COLUMNS = 32, HEADER = 6, END_MARKER = 2 };
  static uint8_t data[2*(HEADER+END_MARKER)+6*ROAD_ROWS+3+2*COLUMNS*CLOUD_ROWS];
  uint8_t *p = data;
  for(unsigned layer = SNAKE_ROAD; layer <= SNAKE_CLOUDS; layer++) {
    word(p,0);
    word(p+2,0x0088); /* repeat 2,048 cells */
    word(p+4,snake_tile_word(snake_way_tile(layer,0,0)));
    p += HEADER;
    if(layer == SNAKE_ROAD) {
      for(unsigned row = ROAD_ROW; row < ROAD_ROW+ROAD_ROWS; row++) {
        word(p,2*COLUMNS*row);
        p[2] = 0x80;
        p[3] = COLUMNS;
        word(p+4,snake_tile_word(snake_way_tile(layer,row,0)));
        p += 6;
      }
    } else {
      word(p,2*COLUMNS*CLOUD_ROW);
      p[2] = COLUMNS*CLOUD_ROWS;
      p += 3;
      for(unsigned row = CLOUD_ROW; row < CLOUD_ROW+CLOUD_ROWS; row++)
        for(unsigned col = 0; col < COLUMNS; col++, p += 2)
          word(p,snake_tile_word(snake_way_tile(layer,row,col)));
    }
    word(p,0xffff);
    p += END_MARKER;
  }
  return (Section){0x26754,sizeof data,data};
}

/* Small square sprites follow both the dragon and the speed-line lists.
 * Their tiles run backwards from the bottom right, centered at (0,0). */
static size_t pack_square_sprite(uint8_t *out, unsigned side, unsigned firstTile) {
  size_t n = 0;
  out[n++] = 0;
  for(unsigned i = side*side; i-- > 0;) {
    out[n++] = 8*(i/side)-4*side;
    out[n++] = firstTile+i;
    out[n++] = 0x30;
    out[n++] = 8*(i%side)-4*side;
  }
  out[n++] = 0x80;
  return n;
}

/* Each quadrant has its own sprite list. Both color variants point
 * to those same twelve lists. */
static bool pack_streaks(Section out[3]) {
  static uint8_t layouts[1000+18], directory[2][12][8];
  static uint8_t packed[PACKED_CAPACITY(56*32)];
  uint8_t tiles[56][32] = {0};
  for(unsigned i = 0; i < 56; i++) memcpy(tiles[i],streakTiles[i],8);
  size_t n = 0;
  for(unsigned f = 0; f < STREAK_LAYOUTS; f++) {
    for(unsigned q = 0; q < 4; q++) {
      if(n+2+4*streaks[f].count > sizeof layouts) return false;
      for(unsigned palette = 0; palette < 2; palette++) {
        uint8_t *entry = directory[palette][4*f+q];
        word(entry,0xfbeb+n);
        entry[2] = 4;
        word(entry+3,(q&2) ? 192 : 64);
        word(entry+5,(q&1) ? 192 : 64);
        entry[7] = 9+16*palette;
      }
      layouts[n++] = 1;
      for(unsigned i = 0; i < streaks[f].count; i++) {
        StreakPart part = streaks[f].parts[i];
        layouts[n++] = (q&2) ? -16-part.y : part.y;
        layouts[n++] = part.tile;
        layouts[n++] = q<<6;
        layouts[n++] = (q&1) ? -16-part.x : part.x;
      }
      layouts[n++] = 0x80;
    }
  }
  if(n != 1000) return false;
  n += pack_square_sprite(layouts+n,2,0x82);
  out[0] = (Section){0x27beb,n,layouts};
  out[1] = (Section){0x9ea49,pack_graphics(&tiles[0][0],sizeof tiles,packed),packed};
  out[2] = (Section){0x9eca7,sizeof directory,&directory[0][0][0]};
  return n == sizeof layouts && out[1].length;
}

static bool pack_dragon_maps(uint8_t *maps, size_t capacity, unsigned start, unsigned end) {
  size_t n = 0;
  for(unsigned i = start; i < end; i++) {
    if(i == LIGHT_TUNNEL) {
      /* Fill the page with tile 52 before painting the vertical streaks. */
      if(n+6 > capacity) return false;
      word(maps+n,0);
      word(maps+n+2,0x0088);
      word(maps+n+4,52);
      n += 6;
    }
    for(unsigned j = 0; j < dragonRows[i]; j++) {
      const DragonRow *row = &dragonMaps[i][j];
      if(n+3+2*row->count > capacity || row->count > 12) return false;
      word(maps+n,2*(row->x+32*row->y));
      maps[n+2] = row->count;
      n += 3;
      for(unsigned k = 0; k < row->count; k++, n += 2) word(maps+n,row->tiles[k]);
    }
    if(n+2 > capacity) return false;
    word(maps+n,0xffff);
    n += 2;
  }
  return n == capacity;
}

static bool pack_dragons(Section *out, Section *placements) {
  SpriteTile body[PORUNGA_TILES], faces[DRAGON_FACES];
  static uint8_t earth[PACKED_CAPACITY(SHENRON_TILES*32)],
                 namek[PACKED_CAPACITY(PORUNGA_TILES*32)],
                 heads[PACKED_CAPACITY(DRAGON_FACES*32)];
  if(!load_dragon_tiles(SHENRON,body,faces)) return false;
  out[0] = (Section){0x4aa7a,compress_tiles(body,SHENRON_TILES,4,earth),earth};
  if(!load_dragon_tiles(PORUNGA,body,faces)) return false;
  out[1] = (Section){0x44b70,compress_tiles(body,PORUNGA_TILES,4,namek),namek};
  out[2] = (Section){0x9b98e,compress_tiles(faces,DRAGON_FACES,4,heads),heads};

  static uint8_t colors[3][256];
  const uint16_t *palettes[] = {shenronColors,porungaColors,faceColors};
  const unsigned offsets[] = {0x46784,0x46884,0x9e4a1};
  for(unsigned i = 0; i < 3; i++) {
    unsigned count = i == 2 ? 32 : 48;
    for(unsigned k = 0; k < count; k++) word(colors[i]+2*k,palettes[i][k]);
    out[3+i] = (Section){offsets[i],i == 2 ? 2*count+1 : sizeof colors[i],colors[i]};
  }

  static uint8_t maps[0x26754-0x262cf], poses[0x26ee7-0x26c65];
  if(!pack_dragon_maps(maps,sizeof maps,0,EARTH_BEAM)) return false;
  out[6] = (Section){0x262cf,sizeof maps,maps};
  unsigned address[DRAGON_POSES];
  static uint8_t layout[32];
  size_t n = 0;
  for(unsigned i = 0; i < DRAGON_POSES; i++) {
    address[i] = 0xec65+n;
    const DragonPose *pose = &dragonPoses[i];
    if(n+2+4*pose->count > sizeof poses) return false;
    poses[n++] = 0;
    for(unsigned j = 0; j < pose->count; j++) {
      DragonPart part = pose->parts[j];
      poses[n++] = part.y;
      poses[n++] = part.tile;
      poses[n++] = (i <= WHISKERS_B || i == ISLAND_FLASH ? 0x30 : 0x32) | (part.mirror ? 0x40 : 0);
      poses[n++] = part.x;
    }
    poses[n++] = 0x80;
  }
  if(n != 0x26ea5-0x26c65) return false;
  n += pack_square_sprite(poses+n,4,6);
  out[7] = (Section){0x26c65,n,poses};
  /* The two face frames per dragon use bank-local pointers. Horns
   * include a long pointer followed by vertical and horizontal offsets. */
  for(unsigned i = 0; i < 4; i++) word(layout+2*i,address[i]);
  for(unsigned i = 0; i < 3; i++) {
    DragonAttachment part = porungaHorns[i];
    if(part.pose >= DRAGON_POSES) return false;
    uint8_t *entry = layout+8+8*i;
    word(entry,address[part.pose]);
    word(entry+2,4);
    word(entry+4,part.y);
    word(entry+6,part.x);
  }
  *placements = (Section){0x23538,sizeof layout,layout};
  if(n != sizeof poses) return false;

  static uint8_t light[PACKED_CAPACITY(SUMMON_TILES*32)], palette[256];
  static uint8_t tunnel[0x262cf-0x25e9f], lightning[0x26c65-0x26b4b];
  if(!load_summon_tiles(body) ||
     !pack_dragon_maps(tunnel,sizeof tunnel,EARTH_BEAM,NAMEK_BEAM) ||
     !pack_dragon_maps(lightning,sizeof lightning,NAMEK_BEAM,DRAGON_MAPS)) return false;
  /* Two alternate light beams share the lower nine colors. */
  static const uint16_t highlights[2][6] = {
    {0x5fff,0x02ff,0x27ff,0x027f,0x037f,0x02ff},
    {0x6fff,0x03bd,0x02ff,0x02ff,0x027f,0x037f}
  };
  for(unsigned row = 0; row < 3; row++)
    for(unsigned ink = 0; ink < 16; ink++) {
      uint16_t color = row && ink && ink <= 6 ? highlights[row-1][ink-1] : summonColors[ink];
      word(palette+32*row+2*ink,color);
    }
  out[8] = (Section){0x48000,compress_tiles(body,SUMMON_TILES,4,light),light};
  out[9] = (Section){0x46684,sizeof palette,palette};
  out[10] = (Section){0x25e9f,sizeof tunnel,tunnel};
  out[11] = (Section){0x26b4b,sizeof lightning,lightning};
  return out[0].length && out[1].length && out[2].length && out[8].length;
}

/* Both lists use five bytes per member. Actors have a pose and an
 * eight-bit vertical coordinate. Scenery uses both bytes for height. */
static unsigned pack_groups(uint8_t *out, unsigned base, const uint8_t *index,
                            unsigned entries, const ChapterGroup *groups, unsigned count, bool scenery) {
  unsigned offset[10], n = 2*entries;
  for(unsigned i = 0; i < count; i++) {
    offset[i] = n;
    for(unsigned j = 0; j < groups[i].count; j++) {
      ChapterPlacement p = groups[i].members[j];
      out[n++] = p.kind+(scenery ? 64 : 0);
      word(out+n,p.x);
      word(out+n+2,scenery ? p.y : p.y+(p.pose<<8));
      n += 4;
    }
    out[n++] = 0xff;
  }
  for(unsigned i = 0; i < entries; i++) word(out+2*i,base+offset[index[i]]);
  return n;
}

static bool pack_transformation(Section *out) {
  SpriteTile body[FORM_BODY_TILES], parts[FORM_PART_TILES];
  static uint8_t torso[PACKED_CAPACITY(FORM_BODY_TILES*32)],
                 limbs[PACKED_CAPACITY(FORM_PART_TILES*32)];
  if(!load_transformation_tiles(body,parts)) return false;
  out[0] = (Section){0x4c6cd,compress_tiles(body,FORM_BODY_TILES,4,torso),torso};
  out[1] = (Section){0x9d1ba,compress_tiles(parts,FORM_PART_TILES,4,limbs),limbs};
  static uint8_t bodyPalette[256], partsPalette[32];
  for(unsigned i = 0; i < 16; i++) {
    word(bodyPalette+2*i,formBodyColors[i]);
    word(partsPalette+2*i,formPartsColors[i]);
  }
  out[2] = (Section){0x46a84,sizeof bodyPalette,bodyPalette};
  out[3] = (Section){0x9e562,sizeof partsPalette,partsPalette};

  static uint8_t map[256] = {0,0,0x88}, backdrop[] = {0,0,0x88,0,52,0,255,255};
  unsigned n = 6;
  for(unsigned i = 0; i < FORM_ROWS; i++) {
    const FormRow *row = &formRows[i];
    if(n+3+2*row->count+2 > sizeof map) return false;
    word(map+n,2*(row->x+32*row->y));
    map[n+2] = row->count;
    n += 3;
    for(unsigned j = 0; j < row->count; j++, n += 2) word(map+n,row->tiles[j]);
  }
  word(map+n,0xffff);
  out[4] = (Section){0x26a64,n+2,map};
  out[5] = (Section){0xd7981,sizeof backdrop,backdrop};

  /* Layouts are stored in drawing order, indexed by animation ID. */
  static const uint8_t order[FORM_GROUPS] = {
    5,6,7,8,9,10,11,12,13,14,0,1,2,3,15,16,17,18,19,20,4
  };
  static uint8_t layouts[1024], directory[8*FORM_GROUPS];
  n = 0;
  for(unsigned i = 0; i < FORM_GROUPS; i++) {
    const FormGroup *group = &formGroups[order[i]];
    uint8_t *entry = directory+8*order[i];
    word(entry,0xf835+n);
    entry[2] = 4;
    word(entry+3,group->y);
    word(entry+5,group->x);
    entry[7] = group->priority;
    if(n+2+4*group->count > sizeof layouts) return false;
    layouts[n++] = group->large;
    for(unsigned j = 0; j < group->count; j++) {
      FormPiece piece = group->pieces[j];
      layouts[n++] = piece.y;
      layouts[n++] = piece.tile;
      layouts[n++] = (piece.tile>>8) | (group->priority ? group->priority-0x20 : 0x30);
      layouts[n++] = piece.x;
    }
    layouts[n++] = 0x80;
  }
  out[6] = (Section){0x27835,n,layouts};
  out[7] = (Section){0x9ebc7,sizeof directory,directory};

  static uint8_t sequence[256], flashes[16];
  unsigned addresses[FORM_STAGES];
  n = FORM_STEPS*3;
  memcpy(sequence+FORM_STEPS*2,formSounds,FORM_STEPS);
  for(unsigned i = 0; i < FORM_STAGES; i++) {
    const FormStage *stage = &formStages[i];
    addresses[i] = 0xfa89+n;
    for(unsigned j = 0; j < stage->count; j++) sequence[n++] = stage->groups[j]+5;
    sequence[n++] = 0xff;
  }
  for(unsigned i = 0; i < FORM_STEPS; i++) word(sequence+2*i,addresses[formSteps[i]]);
  for(unsigned i = 0; i < 8; i++) {
    sequence[n++] = footCycle[i]+5;
    word(flashes+2*i,formFlash[i] ? 0xfbab : 0xfb99);
  }
  out[8] = (Section){0xd7a89,n,sequence};
  out[9] = (Section){0xd7b89,sizeof flashes,flashes};
  return true;
}

/* The scene index selects the player, cast and scenery independently.
 * The last camera address points beyond the map records at code. */
static void pack_chapter_views(Section *out) {
  const ChapterPlayer *player = chapterPlayers;
  static uint8_t starts[12*10];
  for(unsigned i = 0; i < 12; i++) {
    word(starts+2*i,0x9814+8*i);
    uint8_t *p = starts+24+8*i;
    p[0] = 0; /* on foot */
    word(p+1,player[i].x);
    word(p+3,player[i].y);
    p[5] = player[i].art;
    p[6] = player[i].pose;
    p[7] = player[i].facing;
  }
  out[0] = (Section){0x217fc,sizeof starts,starts};

  enum { KEEP = 255 };
  static const struct { bool stopSound; uint8_t state,scene,map; } exits[28] = {
    {true,6,KEEP,0}, {false,8,1,KEEP}, {false,8,2,KEEP}, {true,8,3,KEEP},
    {true,8,4,KEEP}, {true,6,KEEP,9}, {true,6,KEEP,5}, {false,8,12,KEEP},
    {false,8,9,KEEP}, {false,8,13,KEEP}, {false,0,KEEP,KEEP}, {true,8,18,KEEP},
    {false,10,KEEP,KEEP}, {false,10,KEEP,KEEP}, {false,10,KEEP,KEEP}, {true,0,KEEP,16},
    {true,12,KEEP,KEEP}, {true,0,KEEP,KEEP}, {true,6,KEEP,22}, {false,10,KEEP,KEEP},
    {true,8,6,KEEP}, {true,6,KEEP,20}, {false,10,KEEP,KEEP}, {false,10,KEEP,KEEP},
    {false,10,KEEP,KEEP}, {true,0,KEEP,KEEP}, {true,2,KEEP,KEEP}, {false,10,KEEP,KEEP}
  };
  static uint8_t transitions[4][28];
  for(unsigned i = 0; i < 28; i++) {
    transitions[0][i] = exits[i].stopSound ? 0x83 : 0;
    transitions[1][i] = exits[i].state;
    transitions[2][i] = exits[i].scene;
    transitions[3][i] = exits[i].map;
  }
  out[1] = (Section){0x21a0e,sizeof transitions,(const uint8_t *)transitions};

  static const uint8_t views[27] = {
    0,1,2,3,4,4,5,6,7,7,7,7,8,9,9,9,10,11,12,13,13,13,13,13,13,13,13
  };
  static const struct { unsigned x,y; uint8_t map; } cameras[13] = {
    {0,0,63},{512,576,0},{0,0,55},{768,1280,0},{0,0,1},{0,0,0},{768,768,5},
    {512,1024,11},{2560,2560,11},{768,1888,16},{256,512,16},{1856,768,16},{1152,128,16}
  };
  static uint8_t maps[54+5*13];
  for(unsigned i = 0; i < 27; i++) word(maps+2*i,0x9c68+5*views[i]);
  for(unsigned i = 0; i < 13; i++) {
    uint8_t *p = maps+54+5*i;
    word(p,cameras[i].x);
    word(p+2,cameras[i].y);
    p[4] = cameras[i].map;
  }
  out[2] = (Section){0x21c32,sizeof maps,maps};
}

static bool pack_chapter_groups(Section *out) {
  static uint8_t actors[256], scenery[256], soil[8];
  out[0] = (Section){0x21744,pack_groups(actors,0x9744,chapterCastIndex,12,chapterCast,10,false),actors};
  out[1] = (Section){0x218b6,pack_groups(scenery,0x98b6,chapterSceneryIndex,8,chapterScenery,7,true),scenery};
  for(unsigned i = 0; i < 4; i++) word(soil+2*i,arrivalSoil[i]);
  out[2] = (Section){0x23096,sizeof soil,soil};
  static uint8_t cameras[32];
  for(unsigned i = 0; i < 2; i++) {
    ApproachCamera c = saiyanCameras[i];
    uint8_t *p = cameras+16*i;
    word(p,c.angle);
    word(p+2,c.scale);
    word(p+4,c.centerX);
    word(p+6,c.centerY);
    /* Screen coordinates have a zero fractional word at startup. */
    word(p+10,c.screenX);
    word(p+14,c.screenY);
  }
  out[3] = (Section){0x22f16,sizeof cameras,cameras};
  return true;
}

bool pack_story(Section out[STORY_SECTIONS]) {
  static uint8_t program[END-DIRECTORY], powers[3*PICCOLO_POWER_ROWS], rewards[2*GRAVITY_ROWS];
  static uint8_t loss[32], masks[2][2*(STORY_FADE_FRAMES+1)];
  if(!pack_program(program)) return false;
  for(unsigned i = 0; i < PICCOLO_POWER_ROWS; i++) {
    unsigned value = rev1_story.piccoloPowers[i];
    word(powers+3*i, value);
    powers[3*i+2] = value >> 16;
  }
  for(unsigned i = 0; i < GRAVITY_ROWS; i++) word(rewards+2*i, rev1_story.gravityRewards[i]);
  for(unsigned i = 0; i < 32; i++) {
    if((unsigned)field_loss_rules[i] >= sizeof loss_codes) return false;
    loss[i] = loss_codes[field_loss_rules[i]];
  }
  for(unsigned d = 0; d < 2; d++)
    for(unsigned timer = 0; timer <= STORY_FADE_FRAMES; timer++)
      memset(masks[d]+2*timer,actor_fade_mask(d,timer),2);
  out[0] = (Section){0x1c5ba, sizeof powers, powers};
  out[1] = (Section){0x1cdb1, sizeof rewards, rewards};
  out[2] = (Section){0x2a15f, sizeof loss, loss};
  out[3] = (Section){0x2c273, sizeof masks[0], masks[FADE_IN]};
  out[4] = (Section){0x2c293, sizeof masks[0], masks[FADE_OUT]};
  out[5] = (Section){0x35109, sizeof program, program};
  static uint8_t narration[6*NARRATION_COUNT];
  for(unsigned i = 0; i < NARRATION_COUNT; i++) {
    const Narration *line = &narrations[i];
    word(narration+2*i, line->script);
    narration[2*NARRATION_COUNT+i] = line->mode;
    narration[3*NARRATION_COUNT+i] = line->scene;
    narration[4*NARRATION_COUNT+i] = line->map;
    narration[5*NARRATION_COUNT+i] = line->event;
  }
  out[6] = (Section){0x25937, sizeof narration, narration};
  static uint8_t path[PACKED_CAPACITY(11*16)], colors[2][64];
  SpriteTile road[11], goku[17];
  if(!load_snake_way(road, goku)) return false;
  out[7] = (Section){0x9e92a, compress_tiles(road, 11, 2, path), path};
  for(unsigned i = 0; i < 2; i++)
    for(unsigned j = 0; j < 8; j++) word(colors[i]+2*j, road_colors[i][j]);
  out[8] = (Section){0x9e9c9, sizeof colors, &colors[0][0]};
  out[171] = (Section){0x1cc5c, sizeof training_round_limits, training_round_limits};
  out[172] = (Section){0x1cffc, sizeof elder_forms, elder_forms};
  out[173] = (Section){0x1d249, sizeof reserve_forms, reserve_forms};
  out[77] = pack_snake_layout();
  if(!pack_streaks(out+78) || !pack_indoor_landscapes(out+81) ||
     !pack_landscape_variants(out+116)) return false;
  pack_chapter_views(out+174);
  pack_force_cameras(out+178);
  static uint8_t recovery[10];
  for(unsigned i = 0; i < 5; i++) word(recovery+2*i,recoveryStops[i]);
  out[180] = (Section){0x24d91,sizeof recovery,recovery};
  return pack_first_voyage(out+165) && pack_launch_poses(out+161) && pack_force(out+155) && pack_transformation(out+145) && pack_chapter_groups(out+141) && pack_dragons(out+129,out+177) && pack_chase(out+9) && pack_pursuit(out+12) && pack_village(out+24) &&
         pack_capsule(out+30) && pack_landing(out+36);
}
