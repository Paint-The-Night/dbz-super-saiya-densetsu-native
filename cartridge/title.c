#include "art.h"
#include "compress.h"
#include "engine/title.h"
#include "engine/recap.h"
#include "engine/raditz_art.inc"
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

/* The seven poses sit together in bank 1C. The cartridge starts with
 * the front view, then stores the six views that follow it in the spin.
 * Each image omits transparent tiles except the spacer on the back view. */
static bool pack_turn(Section *out) {
  static uint8_t pointers[7*3], graphics[7*PACKED_CAPACITY(28*32)];
  size_t cursor = 0;
  for(unsigned i = 0; i < 7; i++) {
    unsigned pose = (i+6)%7;
    SpriteTile tiles[28], empty = {0};
    unsigned count = 0;
    for(unsigned y = 0; y < 56; y += 8)
      for(unsigned x = 0; x < 32; x += 8) {
        const char *pixels = (const char *)recapGoku[pose]+y*33+x;
        if(!read_indexed_tile(tiles[count],pixels,33)) return false;
        if(memcmp(tiles[count],empty,sizeof empty) || (pose == 5 && y == 24 && x == 0))
          count++;
      }
    unsigned address = 0xa920+cursor;
    pointers[3*i] = address;
    pointers[3*i+1] = address>>8;
    pointers[3*i+2] = 0x1c;
    size_t length = compress_tiles(tiles,count,4,graphics+cursor);
    if(!length) return false;
    cursor += length;
  }
  out[0] = (Section){0xe021f,sizeof pointers,pointers};
  out[1] = (Section){0xe2920,cursor,graphics};
  return true;
}

/* Each row starts at a byte column and a tile row on the rotation plane.
 * Short runs use explicit indices. Longer runs repeat or increment. */
static bool raditz_layout(uint8_t *out, uint8_t map[7][12]) {
  enum { LITERAL = 0x80, REPEAT, ASCENDING };
  typedef struct { unsigned length, mode; } Run;
  static const struct { unsigned start; Run runs[3]; } rows[] = {
    {3, {{5,ASCENDING}}},
    {0, {{5,ASCENDING}, {4,LITERAL}}},
    {0, {{4,ASCENDING}, {4,REPEAT}, {3,ASCENDING}}},
    {0, {{12,ASCENDING}}},
    {1, {{11,ASCENDING}}},
    {3, {{7,ASCENDING}}},
    {8, {{1,LITERAL}}}
  };
  for(unsigned y = 0; y < 7; y++) {
    unsigned x = rows[y].start;
    *out++ = 2*(11+x);
    *out++ = 11+y;
    for(unsigned r = 0; r < 3; r++) {
      unsigned length = rows[y].runs[r].length, mode = rows[y].runs[r].mode;
      if(!length) break;
      *out++ = length;
      *out++ = mode;
      unsigned first = map[y][x];
      if(mode != LITERAL) *out++ = first;
      for(unsigned i = 0; i < length; i++) {
        unsigned index = map[y][x+i];
        if(mode == LITERAL) *out++ = index;
        else if(index != first+(mode == ASCENDING ? i : 0)) return false;
      }
      x += length;
    }
  }
  *out++ = 0xff;
  *out = 0xff;
  return true;
}

/* Store opaque tiles in reading order. The center of the hair repeats
 * one solid tile. The sheet ends with a single blank tile. */
static bool pack_raditz(Section *out) {
  static uint8_t graphics[PACKED_CAPACITY(51*32)], colors[30];
  static uint8_t layout[49];
  uint8_t map[7][12];
  memset(map,0xff,sizeof map);
  SpriteTile tiles[51] = {0}, tile, blank = {0};
  unsigned count = 0;
  for(unsigned y = 0; y < 56; y += 8)
    for(unsigned x = 0; x < 96; x += 8) {
      const char *pixels = (const char *)raditz+y*97+x;
      if(!read_indexed_tile(tile,pixels,97)) return false;
      if(!memcmp(tile,blank,sizeof tile)) continue;
      unsigned index = 0;
      while(index < count && memcmp(tile,tiles[index],sizeof tile)) index++;
      map[y/8][x/8] = index;
      if(index < count) continue;
      if(count == 50) return false;
      memcpy(tiles[count++],tile,sizeof tile);
    }
  if(count != 50 || !raditz_layout(layout,map)) return false;
  palette(colors,raditzColors,15);
  out[0] = (Section){0x90afc,compress_tiles(tiles,51,4,graphics),graphics};
  out[1] = (Section){0x97d7a,sizeof colors,colors};
  out[2] = (Section){0x25aba,sizeof layout,layout};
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
  if(!pack_recap(out+8) || !pack_turn(out+11) || !pack_raditz(out+13)) return false;
  for(unsigned i = 0; i < TITLE_SECTIONS; i++) if(!out[i].length) return false;
  return true;
}
