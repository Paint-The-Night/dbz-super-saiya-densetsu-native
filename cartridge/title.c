#include "art.h"
#include "compress.h"
#include "engine/title.h"
#include "engine/recap.h"
#include "defeat_art.inc"
#include "title_spark.inc"
#include "end_sign.inc"
#include <string.h>

/* Tile slots in the original logo sheet. The right tip uses the last
 * slot and several flat colors recur throughout the lettering. */
static const uint8_t logoLayout[14][25] = {
  {  0,  1,  2,  3,  4,  5,  6,  7,  8,  9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24},
  { 25, 26, 27, 28, 29, 30, 31, 27, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48},
  { 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 27, 27, 70,252},
  {  0, 71, 72, 73, 74, 75, 76, 27, 77, 78, 79, 80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90, 27, 91,  0},
  {  0,  0, 92, 93, 94, 95, 96, 97, 98, 99,100,101,102,103,104,105,106,107,108,109,110,111,112,113,  0},
  {  0,  0,114,115,116,117,118,119,120,121,122,123,124,125,126,127,128,129,130,131,132,132,132,133,  0},
  {  0,134,135,136,137,138,139,140,141,142,143,144,145,146,  0,  0,147,148,153,153,153,153,149,150,  0},
  {151,152,153,154,155,153,156,157,158,159,160,161,162,163,  0,  0,164,165,166,167,153,168,169,  0,  0},
  {  0,170,171,172,173,174,175,176,153,177,178,179,180,181,182,183,184,185,186,187,188,189,  0,190,  0},
  {  0,  0,191,153,192,153,193,194,195,196,197,198,199,200,201,202,203,204,205,153,206,207,208,209,  0},
  {  0,  0,210,211,212,213,214,215,216,217,218,219,220,221,222,223,224,225,153,226,227,228,229,230,  0},
  {  0,  0,231,232,233,234,  0,  0,  0,  0,  0,  0,235,236,  0,237,238,239,240,241,242,243,244,  0,  0},
  {  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,245,246,153,153,153,153,247,248,  0,  0},
  {  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,249,250,250,250,250,250,250,250,251,  0,  0},
};

/* The first column has a one-pixel transparent margin. */
static bool logo_tiles(SpriteTile tiles[253], uint8_t map[2048]) {
  bool used[253] = {true};
  for(int row = 0; row < 14; row++)
    for(int col = 0; col < 25; col++) {
      SpriteTile tile = {0};
      for(int y = 0; y < 8; y++)
        for(int x = 0; x < 8; x++) {
          int u = 8*col+x-1, v = 8*row+y;
          if(u < 0 || v >= 109) continue;
          char ink = titleLogo[v][u];
          if(ink != '.' && (ink < 'A' || ink > 'O')) return false;
          tile[y][x] = ink == '.' ? 0 : ink-'A'+1;
        }
      unsigned id = logoLayout[row][col];
      if(id >= 253 || (used[id] && memcmp(tiles[id],tile,sizeof tile))) return false;
      memcpy(tiles[id],tile,sizeof tile);
      used[id] = true;
      map[2*(32*(row+10)+col+4)] = id;
    }
  return true;
}

static bool subtitle_tiles(SpriteTile tiles[101]) {
  /* Tile 100 is blank and fills the remainder of the scrolling layer. */
  for(unsigned y = 0; y < 40; y++)
    for(unsigned x = 0; x < 160; x++) {
      char ink = titleSubtitle[y][x];
      if(ink != '.' && (ink < 'A' || ink > 'L')) return false;
      tiles[y/8*20+x/8][y%8][x%8] = ink == '.' ? 0 : ink-'A'+1;
    }
  return true;
}

static bool sprite_tiles(SpriteTile tiles[84]) {
  for(unsigned i = 0; i < 32; i++)
    if(!read_indexed_tile(tiles[i],(const char *)titleShine[i],9)) return false;
  /* Eight balls per row, with two 8x8 cells across and two down. */
  for(unsigned i = 0; i < 10; i++)
    for(unsigned y = 0; y < 2; y++)
      for(unsigned x = 0; x < 2; x++) {
        unsigned tile = 32 + i/8*32 + i%8*2 + y*16+x;
        const char *pixels = (const char *)titleBalls+y*8*sizeof titleBalls[0]+i*16+x*8;
        if(!read_indexed_tile(tiles[tile],pixels,sizeof titleBalls[0])) return false;
      }
  return true;
}

static void palette(uint8_t *out, const uint16_t *colors, unsigned count) {
  for(unsigned i = 0; i < count; i++) {
    out[2*i] = colors[i];
    out[2*i+1] = colors[i]>>8;
  }
}

/* Each eight-cell span stores its eight tile indices followed by the
 * eight attributes. The text spans both halves of the scrolling screen. */
static bool pack_recap(Section *out) {
  static uint8_t colors[72], sky[PACKED_CAPACITY(2048)], text[PACKED_CAPACITY(4096)];
  uint8_t background[2048], letters[4096] = {0};
  Recap scene;
  if(!load_recap(&scene)) return false;
  for(unsigned i = 0; i < 9; i++) palette(colors+8*i,recapColors[i%6],4);
  for(unsigned y = 0; y < 64; y++)
    for(unsigned x = 0; x < 32; x++) {
      unsigned at = y*64 + (x/8)*16 + x%8;
      letters[at] = scene.lettering[y][x];
      if(y < 32) {
        LightColumn light = scene.sky[y][x];
        background[at] = light.shade + (light.slit ? 21 : 0);
        background[at+8] = (light.band<<2) | (light.flipX ? 64 : 0) | (light.flipY ? 128 : 0);
      }
    }
  out[0] = (Section){0x2f7f,sizeof colors,colors};
  out[1] = (Section){0x6fe3,pack_graphics(background,sizeof background,sky),sky};
  out[2] = (Section){0x7130,pack_graphics(letters,sizeof letters,text),text};
  return true;
}

static bool pack_signs(Section *out) {
  static uint8_t colors[12], lettering[PACKED_CAPACITY(36*32)], dots[PACKED_CAPACITY(6*32)];
  static uint8_t gameOver[PACKED_CAPACITY(2048)], ending[PACKED_CAPACITY(2048)];
  SpriteTile letters[36] = {0}, points[6];
  for(unsigned i = 0; i < 36; i++)
    if(!read_indexed_tile(letters[i],(const char *)defeatLetters[i],9)) return false;
  uint8_t map[2048] = {0};
  for(unsigned y = 0; y < 15; y++)
    for(unsigned x = 0; x < 28; x++) {
      unsigned id = gameOverLayout[y][x];
      if(id >= 36) return false;
      /* Each group of eight tile numbers precedes its eight attributes. */
      unsigned column = x+2;
      map[(y+8)*64+column/8*16+column%8] = id;
    }
  for(unsigned i = 0; i < 6; i++)
    if(!read_indexed_tile(points[i],(const char *)stars[i],sizeof stars[i][0])) return false;
  palette(colors,defeatStarColors,3);
  palette(colors+6,defeatLettersColors,3);
  out[0] = (Section){0x3007,sizeof colors,colors};
  out[1] = (Section){0x6a09,compress_tiles(letters,36,4,lettering),lettering};
  out[2] = (Section){0x6b76,compress_tiles(points,6,4,dots),dots};
  out[3] = (Section){0x7608,pack_graphics(map,sizeof map,gameOver),gameOver};
  for(unsigned i = 0; i < 1024; i++) {
    map[i*2] = 1;
    map[i*2+1] = 0x20;
  }
  for(unsigned y = 0; y < 8; y++)
    for(unsigned x = 0; x < 27; x++) {
      char cell = endLayout[y][x];
      map[(y+11)*64+2*(x+3)] = cell == '+' ? 3 : cell == '#' ? 0 : 1;
    }
  out[4] = (Section){0x7504,pack_graphics(map,sizeof map,ending),ending};
  return true;
}

/* The title star starts with an unused resting pose, then advances
 * one drawing per tick from 32 through 57. Coordinates are relative
 * to the anchor before the layer scroll and sprite scanline delay. */
static bool pack_title_poses(Section *out) {
  static uint8_t shine[0xfa13-0xf86f], balls[80];
  unsigned pos = 27*2, next = 0;
  for(unsigned frame = 0; frame < 27; frame++) {
    unsigned address = 0xf86f+pos;
    shine[frame*2] = address;
    shine[frame*2+1] = address>>8;
    if(pos+6 > sizeof shine) return false;
    shine[pos++] = 0;
    if(!frame) {
      shine[pos++] = 8;
      shine[pos++] = 1;
      shine[pos++] = 0x30;
      shine[pos++] = 0;
    }
    while(next < sizeof spark/sizeof *spark && spark[next].tick == frame+31) {
      if(pos+5 > sizeof shine) return false;
      Spark s = spark[next++];
      shine[pos++] = s.y-35;
      shine[pos++] = s.cell;
      shine[pos++] = 0x30 | (s.flipX ? 64 : 0) | (s.flipY ? 128 : 0);
      shine[pos++] = s.x-166;
    }
    shine[pos++] = 0x80;
  }
  if(pos != sizeof shine || next != sizeof spark/sizeof *spark) return false;
  for(unsigned i = 0; i < 10; i++) {
    unsigned address = 0xfa27+6*i;
    balls[i*2] = address;
    balls[i*2+1] = address>>8;
    uint8_t pose[] = {1,-8,32+i/8*32+i%8*2,0x30,-8,0x80};
    memcpy(balls+20+i*6,pose,sizeof pose);
  }
  out[0] = (Section){0x786f,sizeof shine,shine};
  out[1] = (Section){0x7a13,sizeof balls,balls};
  return true;
}

/* The six large burst drawings share the pointer list with sixteen
 * small streaks. The first drawing interleaves its four rows. */
static bool pack_stars(Section *out) {
  static const struct { int left, top, side, firstCell; } burst[] = {
    {-32,-32,4,0}, {-24,-24,3,16}, {-20,-20,3,25},
    {-16,-16,2,34}, {-8,-8,1,38}, {-8,-4,1,39}
  };
  static const unsigned firstRows[] = {3,1,2,0};
  static uint8_t data[0xf86f-0xf773];
  unsigned pos = 22*2;
  for(unsigned frame = 0; frame < 12; frame++) {
    unsigned address = 0xf773+pos;
    for(unsigned i = frame; i < 22; i += 6) {
      data[2*i] = address;
      data[2*i+1] = address>>8;
      if(frame < 6) break;
    }
    if(frame < 6) {
      int side = burst[frame].side;
      if(pos+2+4*side*side > sizeof data) return false;
      data[pos++] = 1;
      for(int row = side-1; row >= 0; row--) {
        int y = frame ? row : (int)firstRows[3-row];
        for(int col = side-1; col >= 0; col--) {
          unsigned cell = burst[frame].firstCell+y*side+col;
          data[pos++] = burst[frame].top+16*y;
          data[pos++] = 32*(cell/8)+2*(cell%8);
          data[pos++] = 0;
          data[pos++] = burst[frame].left+16*col;
        }
      }
    } else {
      if(pos+6 > sizeof data) return false;
      data[pos++] = 0;
      data[pos++] = -4;
      data[pos++] = frame-6;
      data[pos++] = 5;
      data[pos++] = -4;
    }
    data[pos++] = 0x80;
  }
  if(pos != sizeof data) return false;
  *out = (Section){0x7773,sizeof data,data};
  return true;
}

bool pack_title(Section out[TITLE_SECTIONS]) {
  static uint8_t labels[105], logoColors[64], otherColors[58];
  static uint8_t logo[PACKED_CAPACITY(8096)], map[PACKED_CAPACITY(2048)];
  static uint8_t subtitle[PACKED_CAPACITY(3232)], sprites[PACKED_CAPACITY(2688)];
  static uint8_t font[PACKED_CAPACITY(4096)];
  TitleText text;
  if(!title_text(&text)) return false;
  /* Three left-aligned credit rows. The last ends after the year.
   * The prompt and its blank counterpart use two bytes per tile. */
  memcpy(labels,text.credits,61);
  for(unsigned i = 0; i < TITLE_PROMPT_WIDTH; i++) labels[61+2*i] = text.prompt[i];
  palette(logoColors,titleDim,16);
  palette(logoColors+32,titleBright,16);
  palette(otherColors,titleSubtitleColors,13);
  palette(otherColors+26,titleSpriteColors,16);
  SpriteTile logoTiles[253] = {0}, subtitleTiles[101] = {0}, objects[84] = {0}, letters[256];
  uint8_t layout[2048] = {0};
  if(!logo_tiles(logoTiles,layout) || !subtitle_tiles(subtitleTiles) || !sprite_tiles(objects))
    return false;
  for(unsigned t = 0; t < 256; t++)
    for(unsigned y = 0; y < 8; y++)
      for(unsigned x = 0; x < 8; x++) {
        char ink = titleFont[t][y][x];
        if(ink < '0' || ink > '3') return false;
        letters[t][y][x] = ink-'0';
      }
  out[0] = (Section){0x2e6a,sizeof labels,labels};
  out[1] = (Section){0x2ed3,sizeof logoColors,logoColors};
  out[2] = (Section){0x2f45,sizeof otherColors,otherColors};
  out[3] = (Section){0x47da,compress_tiles(logoTiles,253,4,logo),logo};
  out[4] = (Section){0x5f39,compress_tiles(letters,256,2,font),font};
  out[5] = (Section){0x674a,compress_tiles(objects,84,4,sprites),sprites};
  out[6] = (Section){0x6b97,pack_graphics(layout,sizeof layout,map),map};
  out[7] = (Section){0x56400,compress_tiles(subtitleTiles,101,4,subtitle),subtitle};
  if(!pack_recap(out+8) || !pack_signs(out+11) || !pack_title_poses(out+16) ||
     !pack_stars(out+18)) return false;
  for(unsigned i = 0; i < TITLE_SECTIONS; i++) if(!out[i].length) return false;
  return true;
}
