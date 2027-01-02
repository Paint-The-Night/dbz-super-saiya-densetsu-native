#include "chase.h"
#include "growth.h"
#include "battle_screen.h"
#include "field_art.h"
#include "actors.h"
#include "sprites.h"
#include "graphics.h"
#include "messages.h"
#include "names.h"
#include "combat.h"
#include <string.h>

/* $02:DF0C. The right and bottom quadrants reuse flipped tiles. */
#define EMPTY 0x3000
const uint16_t scouter_sights[2][16] = {
  {EMPTY,EMPTY,0x3144,0x7144, EMPTY,EMPTY,0xb144,0xf144,
   0x3146,EMPTY,0x3143,0x7143, 0xb146,EMPTY,0xb143,0xf143},
  {EMPTY,EMPTY,EMPTY,EMPTY, EMPTY,EMPTY,EMPTY,EMPTY,
   0x3145,EMPTY,0x3144,0x7144, 0xb145,EMPTY,0xb144,0xf144}
};
const uint16_t scouter_arrows[2][4] = {
  {0x3142,0x3141,0x313f,0xf142}, {EMPTY,EMPTY,EMPTY,EMPTY}
};
#undef EMPTY
const uint8_t scouter_meter[4][3] = {
  {71,72,73}, {71,72,72}, {71,72,0}, {71,73,0}
};

/* Horizontal and vertical BG3 scroll in pixels by fighter. The second
 * table covers the two opponents painted as background tiles. */
const ScouterScroll scouter_scroll[2][SCOUTER_TARGETS] = {
  {
    {-2, 0},{ 0, 0},{ 0, 0},{-2, 0},{-2, 0},{-2, 0},{-2, 0},{-2, 0},
    {-2, 0},{ 0, 0},{ 0, 0},{-1, 0},{-2, 0},{ 0, 0},{-2, 0},{-4,-4},
    { 0, 0},{ 0, 0},{-4, 0},{-4, 0},{-4, 0},{-2, 2},{-2, 2},{-2, 2},
    {-4, 4},{-4, 4},{-4, 4},{ 0, 0},{ 0, 0},{ 0, 0},{ 0, 0},{-2, 0},
    {-2, 0},{-2, 0},{ 0, 0},{ 0, 0},{ 0, 0},{-10,-4},{-10,-4},{-10,-4},
    {-4, 0},{-4, 0},{-4, 0},{-4, 0},{-4, 0},{-4, 0},{ 4, 0},{ 4, 0},
    { 4, 0},{ 0, 4},{ 0, 4},{ 0, 4},{-8,-8},{-2, 0},{ 4, 0},{-4, 6},
    {-4, 2},{-2, 0},{-2, 0},{-2, 0},{-2, 0},{ 0, 0},{ 0, 0},{ 0, 0},
    { 0, 0},{ 0, 0},{ 0, 0},{ 0, 0},{-1, 0},{-2, 0},{ 0, 0},{-1, 0},
    {-2, 0},{ 0, 0},{-4,-4},{-4,-4},{ 0, 0},{ 0, 0},{-2, 0},{ 0, 0},
    {-2, 0},{ 0, 0},{ 0, 0},
  },
  {
    { 2, 4},{ 6, 0},{ 4, 4},{ 2, 2},{ 2, 2},{ 2, 2},{ 2, 2},{ 2, 2},
    { 2, 2},{ 8, 0},{ 8, 0},{ 4, 6},{ 2, 4},{ 8, 0},{12, 0},{ 0, 0},
    { 0, 0},{ 0, 0},{ 2, 0},{ 2, 0},{ 2, 0},{ 2, 4},{ 2, 4},{ 2, 4},
    { 2, 4},{ 2, 4},{ 2, 4},{ 4, 4},{ 4, 4},{ 4, 4},{ 4, 4},{ 4, 2},
    { 4, 2},{ 4, 2},{ 4, 4},{ 4, 4},{ 4, 4},{ 0,-6},{ 0,-6},{ 0,-6},
    { 2, 8},{ 2, 8},{ 2, 8},{ 2,12},{ 2,12},{ 2,12},{ 8, 0},{ 8, 0},
    { 8, 0},{14, 6},{14, 6},{14, 6},{ 0, 0},{ 0, 0},{ 0, 0},{ 0, 0},
    { 0, 0},{ 2, 4},{ 2, 4},{ 2, 4},{ 2, 4},{ 6, 0},{ 6, 0},{ 8, 0},
    { 8, 0},{ 8, 0},{ 8, 0},{ 8, 0},{ 4, 6},{ 2, 4},{ 8, 0},{ 4, 6},
    { 2, 4},{ 8, 0},{ 8, 0},{ 8, 0},{ 0, 0},{ 0, 0},{ 0, 0},{ 0, 0},
    { 8, 0},{ 4, 4},{ 4, 4},
  }
};

/* $01:F455 subtracts a fixed color from the sky and backdrop. */
void tint_scouter_sky(BattleImage *image) {
  for(unsigned y = 0; y < SKY_ROWS*8; y++)
    for(unsigned x = 0; x < BATTLE_WIDTH; x++) {
      int color = image->color[y][x];
      int r = (color&31)-18, g = ((color>>5)&31)-14, b = ((color>>10)&31)-29;
      image->color[y][x] = (r > 0 ? r : 0) | (g > 0 ? g<<5 : 0) | (b > 0 ? b<<10 : 0);
    }
}

/* $01:E88F both runs use the same scroll pointer. The sprite
 * and background layouts restore zero scroll at different heights. */
void paint_scouter(BattleImage *image, const TextFont *font, const TextPage *page,
                   unsigned fighter, bool background) {
  ScouterScroll scroll = {0};
  if(fighter < SCOUTER_TARGETS) scroll = scouter_scroll[background][fighter];
  for(unsigned y = 0; y < BATTLE_HEIGHT; y++) {
    bool shifted = y < (background ? 152u : 168u);
    unsigned row = (y+(shifted ? scroll.y : 0))&255;
    for(unsigned x = 0; x < BATTLE_WIDTH; x++) {
      unsigned col = (x+(shifted ? scroll.x : 0))&255;
      unsigned cell = page->tiles[row/8][col/8];
      unsigned tile = cell&1023;
      if(!tile || tile >= FONT_TILES) continue;
      unsigned u = (col%8) ^ (cell&0x4000 ? 7 : 0);
      unsigned v = (row%8) ^ (cell&0x8000 ? 7 : 0);
      unsigned ink = font->pixels[tile][v][u];
      if(ink) image->color[y][x] = text_colors[(cell>>10)&7][ink];
    }
  }
}

/* $01:FC00 rounds the X position to a tile. $01:E716 shifts the
 * origin three tiles up and left. Background actors shift right one.
 * Phases 2 and 3 retain the previous sight as the meter changes. */
void scouter_reading(TextPage *page, EnemyPosition center, bool background,
                     uint32_t power, unsigned tick) {
  int x = (center.x+4)/8-3+background, y = center.y/8-3;
  if(x < 0 || x+6 > TEXT_COLUMNS || y < 5 || y+6 >= TEXT_ROWS) return;
  unsigned phase = (tick/4)%4, sight = phase != 0;
  page->tiles[y-5][x] = 0x3133;
  page->tiles[y-5][x+1] = 0x3134;
  for(int i = 5; i >= 0; i--) {
    page->tiles[y-4][x+i] = 0x3135+power%10;
    power /= 10;
  }
  for(unsigned i = 0; i < 16; i++)
    page->tiles[y+i/4][x+i%4] = scouter_sights[sight][i];
  for(unsigned i = 0; i < 4; i++)
    page->tiles[y-2+i/2][x+4+i%2] = scouter_arrows[sight][i];
  for(unsigned i = 0; i < 3; i++) {
    unsigned tile = scouter_meter[phase][i];
    page->tiles[y+6][x+i] = tile ? 0x3100+tile : 0x3000;
  }
}

static const char *const sky_rows[][8] = {
#include "sky_tiles.inc"
};

static const char *const font_rows[][8] = {
#include "font_tiles.inc"
};

bool load_text_font(TextFont *font) {
  return font && load_strips(font->pixels, FONT_TILES, 4, font_rows,
                             sizeof font_rows / sizeof font_rows[0]);
}

bool load_sky_tiles(uint8_t tiles[SKY_TILES][8][8]) {
  return tiles && load_strips(tiles, SKY_TILES, 16, sky_rows,
                              sizeof sky_rows / sizeof sky_rows[0]);
}

#define RGB(r,g,b) ((r) | ((g)<<5) | ((b)<<10))
const uint16_t sky_colors[2][16] = {
  {RGB( 0, 0, 0), RGB( 5,18,31), RGB(23,29,16), RGB(20,26,13),
   RGB(14,25, 9), RGB(10,22, 9), RGB( 9,21, 7), RGB(31,28,20),
   RGB(27,21,13), RGB(24,18,10), RGB(19,14, 0), RGB(17, 9, 2),
   RGB(11,25,31), RGB(27,31,20), RGB(24,28,31), RGB(31,31,31)},
  {RGB( 5,18,31), RGB(27,31,17), RGB(23,29,16), RGB(20,26,13),
   RGB(14,25, 9), RGB(10,22, 9), RGB( 9,21, 7), RGB(31,28,20),
   RGB(27,21,13), RGB(24,18,10), RGB(19,14, 0), RGB( 2, 8,23),
   RGB( 4,13,28), RGB( 5,18,31), RGB(24,28,31), RGB(31,31,31)},
};
const uint16_t text_colors[8][4] = {
  {RGB( 6,28,17), RGB(31,29,25), RGB(31,10, 0), RGB(10, 9,31)},
  {RGB( 6,28,17), RGB(31,29,25), RGB( 2,23, 4), RGB( 0, 0, 6)},
  {RGB( 6,28,17), RGB(31,29,25), RGB(31,10, 0), RGB(16, 0, 0)},
  {RGB( 6,28,17), RGB(31,31,31), RGB(31,17, 0), RGB( 0, 0, 0)},
  {RGB( 6,28,17), RGB(31,31,12), RGB( 2,23, 4), RGB( 0, 0, 0)},
  {RGB( 6,28,17), RGB(31,31,12), RGB(19,13,31), RGB( 0, 0, 0)},
  {RGB( 6,28,17), RGB(31,31,12), RGB(31,12,23), RGB( 0, 0, 0)},
  {RGB( 6,28,17), RGB(26,26,26), RGB(16,16,16), RGB( 4, 6,10)},
};
#undef RGB

/* A and B select the two scenery palettes. M mirrors a tile horizontally.
 * The bottom rows also reference a separate tile set under the menu. */
#define A(n) {n,4,false}
#define B(n) {n,5,false}
#define MA(n) {n,4,true}
#define MB(n) {n,5,true}
#define UI(n) {n,0,false}
const SkyCell sky_map[32][32] = {
  {A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(0),
   A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(0),
   A(3), A(10), A(11), A(0), A(0), A(0), A(0), A(0),
   A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(0)},
  {A(0), A(0), A(0), A(0), A(3), A(10), A(11), A(0),
   A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(0),
   A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(0),
   A(0), A(0), A(0), A(0), A(8), A(9), A(10), A(11)},
  {A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(0),
   A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(0),
   A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(0),
   A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(0)},
  {A(0), A(1), A(2), A(0), A(0), A(0), A(0), A(0),
   A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(0),
   A(0), A(0), A(0), A(0), A(0), A(3), A(10), A(11),
   A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(0)},
  {A(3), A(4), A(5), A(6), A(7), A(0), A(0), A(0),
   A(8), A(9), A(10), A(11), A(0), A(0), A(0), A(0),
   A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(0),
   A(0), A(0), A(1), A(2), A(0), A(0), A(0), A(0)},
  {A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(0),
   A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(0),
   A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(0),
   A(0), A(3), A(4), A(5), A(6), A(7), A(0), A(0)},
  {A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(0),
   A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(0),
   A(1), A(2), A(0), A(0), A(0), A(0), A(0), A(0),
   A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(0)},
  {A(0), A(0), A(0), A(8), A(9), A(10), A(11), A(0),
   A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(3),
   A(4), A(5), A(6), A(7), A(0), A(0), A(8), A(9),
   A(10), A(11), A(0), A(0), A(0), A(0), A(0), A(0)},
  {A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(0),
   A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(0),
   A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(0),
   A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(0)},
  {A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(0),
   A(0), A(0), A(0), A(0), A(0), A(3), A(10), A(11),
   A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(0),
   A(0), A(0), A(1), A(2), A(0), A(0), A(0), A(0)},
  {A(0), A(3), A(10), A(11), A(0), A(0), A(0), A(0),
   A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(0),
   A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(0),
   A(0), A(3), A(4), A(5), A(6), A(7), A(0), A(0)},
  {A(0), A(0), A(0), A(0), A(0), A(0), A(8), A(9),
   A(10), A(11), A(0), A(0), A(0), A(0), A(0), A(0),
   A(0), A(0), A(0), A(1), A(2), A(0), A(0), A(0),
   A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(0)},
  {A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(0),
   A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(0),
   A(0), A(0), A(3), A(4), A(5), A(6), A(7), A(0),
   A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(0)},
  {A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(0),
   A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(0),
   A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(0),
   A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(0)},
  {A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(0),
   A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(0),
   A(3), A(10), A(11), A(0), A(0), A(0), A(0), A(0),
   A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(0)},
  {A(0), A(0), A(0), A(0), A(3), A(10), A(11), A(0),
   A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(0),
   A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(0),
   A(0), A(0), A(0), A(0), A(8), A(9), A(10), A(11)},
  {A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(0),
   A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(0),
   A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(0),
   A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(0)},
  {A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(0),
   A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(0),
   A(0), A(0), A(0), A(0), A(0), A(3), A(10), A(11),
   A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(0)},
  {A(400), A(401), A(402), A(400), A(401), A(402), A(400), A(401),
   A(402), A(400), A(401), A(402), A(400), A(401), A(402), A(400),
   A(401), A(402), A(400), A(389), A(390), A(400), A(401), A(402),
   A(400), A(401), A(402), A(400), A(401), A(402), A(437), A(438)},
  {A(197), A(388), A(388), A(388), A(388), A(388), A(388), A(388),
   A(388), A(388), A(388), A(388), A(388), A(388), A(388), A(388),
   A(388), A(388), A(391), A(392), A(393), A(394), A(395), A(388),
   A(388), A(388), A(388), A(388), A(201), A(202), A(203), A(204)},
  {MA(212), MA(210), A(388), A(388), A(388), A(388), A(388), A(388),
   A(388), A(388), A(201), A(202), A(196), A(197), A(388), A(388),
   A(388), A(388), A(388), A(388), A(388), A(388), A(201), A(202),
   A(388), A(388), A(388), A(210), A(212), A(213), A(214), A(215)},
  {MB(229), MB(263), MB(220), B(217), B(216), B(217), B(216), B(217),
   B(216), B(217), MB(216), B(217), B(216), B(217), B(216), MB(217),
   B(216), B(217), MB(216), B(220), B(221), B(222), B(223), B(224),
   B(225), B(229), B(232), B(232), B(232), B(232), B(232), B(232)},
  {A(0), A(0), A(0), A(0), A(0), A(0), A(255), A(256),
   A(257), A(258), A(259), A(260), A(261), A(262), A(0), A(0),
   A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(0),
   A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(0)},
  {A(0), A(0), A(0), A(0), A(0), A(0), A(271), A(272),
   A(273), A(274), A(275), A(276), A(277), A(278), A(0), A(0),
   A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(0),
   A(0), A(0), A(0), A(0), A(0), A(0), A(0), A(0)},
  {UI(0), UI(0), UI(0), UI(0), UI(0), UI(0), UI(287), UI(288),
   UI(289), UI(290), UI(291), UI(292), UI(293), UI(294), UI(0), UI(0),
   UI(0), UI(0), UI(0), UI(0), UI(0), UI(0), UI(0), UI(0),
   UI(0), UI(0), UI(0), UI(0), UI(0), UI(0), UI(0), UI(0)},
  {UI(0), UI(0), UI(0), UI(0), UI(0), UI(0), UI(303), UI(304),
   UI(305), UI(306), UI(307), UI(308), UI(309), UI(310), UI(0), UI(0),
   UI(0), UI(0), UI(0), UI(0), UI(0), UI(0), UI(0), UI(0),
   UI(0), UI(0), UI(0), UI(0), UI(0), UI(0), UI(0), UI(0)},
  {UI(0), UI(0), UI(0), UI(0), UI(0), UI(0), UI(319), UI(320),
   UI(321), UI(322), UI(323), UI(324), UI(325), UI(326), UI(0), UI(0),
   UI(0), UI(0), UI(0), UI(0), UI(0), UI(0), UI(0), UI(0),
   UI(0), UI(0), UI(0), UI(0), UI(0), UI(0), UI(0), UI(0)},
  {UI(0), UI(0), UI(0), UI(0), UI(0), UI(0), UI(335), UI(336),
   UI(337), UI(338), UI(339), UI(340), UI(341), UI(342), UI(0), UI(0),
   UI(0), UI(0), UI(0), UI(0), UI(0), UI(0), UI(0), UI(0),
   UI(0), UI(0), UI(0), UI(0), UI(0), UI(0), UI(0), UI(0)},
  {UI(0), UI(0), UI(0), UI(0), UI(0), UI(0), UI(351), UI(352),
   UI(353), UI(354), UI(355), UI(356), UI(357), UI(358), UI(0), UI(0),
   UI(0), UI(0), UI(0), UI(0), UI(0), UI(0), UI(0), UI(0),
   UI(0), UI(0), UI(0), UI(0), UI(0), UI(0), UI(0), UI(0)},
  {UI(0), UI(0), UI(0), UI(0), UI(0), UI(0), UI(367), UI(368),
   UI(369), UI(370), UI(371), UI(372), UI(373), UI(374), UI(0), UI(0),
   UI(0), UI(0), UI(0), UI(0), UI(0), UI(0), UI(0), UI(0),
   UI(0), UI(0), UI(0), UI(0), UI(0), UI(0), UI(0), UI(0)},
  {UI(0), UI(0), UI(0), UI(0), UI(0), UI(0), UI(383), UI(384),
   UI(385), UI(386), UI(387), UI(388), UI(389), UI(390), UI(0), UI(0),
   UI(0), UI(0), UI(0), UI(0), UI(0), UI(0), UI(0), UI(0),
   UI(0), UI(0), UI(0), UI(0), UI(0), UI(0), UI(0), UI(0)},
  {UI(0), UI(0), UI(0), UI(0), UI(0), UI(0), UI(399), UI(400),
   UI(401), UI(402), UI(403), UI(404), UI(405), UI(406), UI(0), UI(0),
   UI(0), UI(0), UI(0), UI(0), UI(0), UI(0), UI(0), UI(0),
   UI(0), UI(0), UI(0), UI(0), UI(0), UI(0), UI(0), UI(0)},
};
#undef A
#undef B
#undef MA
#undef MB
#undef UI

#include "battle_scenery.inc"

const BattleScene map_battle_scene[MAP_COUNT] = {
  EARTH_GROUND, CAVE_GROUND, CAVE_GROUND, CAVE_GROUND, CAVE_GROUND, EARTH_GROUND,
  CAVE_GROUND, KAI_GROUND, CAVE_GROUND, NAMEK_GROUND, CAVE_GROUND, NAMEK_GROUND,
  CAVE_GROUND, CAVE_GROUND, CAVE_GROUND, CAVE_GROUND, NAMEK_GROUND, CAVE_GROUND,
  EARTH_GROUND, CAVE_GROUND, KAI_GROUND, CAVE_GROUND, NAMEK_GROUND, NAMEK_GROUND,
  NAMEK_GROUND, NAMEK_GROUND, CAVE_GROUND, CAVE_GROUND, CAVE_GROUND, CAVE_GROUND,
  CAVE_GROUND, CAVE_GROUND, CAVE_GROUND, CAVE_GROUND, CAVE_GROUND, CAVE_GROUND,
  CAVE_GROUND, CAVE_GROUND, CAVE_GROUND, CAVE_GROUND, CAVE_GROUND, CAVE_GROUND,
  CAVE_GROUND, CAVE_GROUND, CAVE_GROUND, CAVE_GROUND, CAVE_GROUND, CAVE_GROUND,
};

/* $06:EAD4 and $06:EB52. Flight takes precedence over scripted terrain.
 * A negative story scene leaves selection to the current map. */
BattleScene select_battle_scene(unsigned map, bool flying, bool gravity, int storyScene) {
  if(flying) return map < MAP_COUNT &&
    (battleFields[map] == NAMEK_FIELD || battleFields[map] == NAMEK_INTERIOR) ? NAMEK_SKY : EARTH_SKY;
  if(gravity) return GRAVITY_ROOM;
  if((unsigned)storyScene < BATTLE_SCENES) return (BattleScene)storyScene;
  return map < MAP_COUNT ? map_battle_scene[map] : EARTH_SKY;
}

bool load_gravity_tiles(uint8_t tiles[GRAVITY_TILES][8][8]) {
  return tiles && load_strips(tiles,GRAVITY_TILES,16,gravityTiles,sizeof gravityTiles/sizeof gravityTiles[0]);
}

const uint16_t (*battle_scene_layout(BattleScene scene))[32] {
  switch(scene) {
    case EARTH_GROUND: return earthGround;
    case KAI_GROUND: return kaiPlanet;
    case CAVE_GROUND: return cavern;
    case NAMEK_GROUND: return namekGround;
    case NAMEK_SKY: return villageSky;
    case GRAVITY_ROOM: return gravityRoom;
    default: return NULL; /* Earth sky uses the larger scrolling map. */
  }
}

bool load_battle_scene(BattleImage *image, BattleScene scene, unsigned map) {
  uint8_t tiles[SKY_TILES][8][8];
  if(!image || (unsigned)scene >= BATTLE_SCENES) return false;
  unsigned count = scene == GRAVITY_ROOM ? GRAVITY_TILES : SKY_TILES;
  if(scene == GRAVITY_ROOM ? !load_gravity_tiles(tiles) : !load_sky_tiles(tiles)) return false;
  const uint16_t (*layout)[32] = battle_scene_layout(scene);
  const uint16_t *palette[2] = {sky_colors[0],sky_colors[1]};
  switch(scene) {
    case KAI_GROUND: palette[0] = kaiBattleColors; break;
    case GRAVITY_ROOM: palette[0] = gravityColors; break;
    case NAMEK_SKY: case NAMEK_GROUND:
      palette[0] = villageColors;
      palette[1] = villageColors+16;
      break;
    case CAVE_GROUND:
      if(map >= MAP_COUNT || outdoor_schemes[map] >= OUTDOOR_SCHEMES) return false;
      palette[0] = outdoor_colors[outdoor_schemes[map]][0];
      break;
    default: break;
  }
  memset(image,0,sizeof *image);
  for(unsigned row = 0; row < SKY_ROWS; row++) {
    for(unsigned col = 0; col < 32; col++) {
      SkyCell cell = sky_map[row][col];
      bool flipY = false;
      if(layout) {
        unsigned tile = layout[row][col];
        cell = (SkyCell){tile&1023,(tile>>10)&7,(tile&0x4000)!=0};
        flipY = (tile&0x8000)!=0;
      }
      if(cell.tile >= count || cell.palette < 4 || cell.palette > 5) return false;
      for(unsigned y = 0; y < 8; y++)
        for(unsigned x = 0; x < 8; x++) {
          unsigned ink = tiles[cell.tile][flipY ? 7-y : y][cell.mirror ? 7-x : x];
          /* Transparent portholes retain the ship's backdrop color. */
          image->color[8*row+y][8*col+x] = scene == GRAVITY_ROOM && !ink
            ? 0x4786 : palette[cell.palette-4][ink];
        }
    }
  }
  return true;
}

bool load_battle_sky(BattleImage *image) {
  return load_battle_scene(image,EARTH_SKY,0);
}

/* The alert and the enemy announcement wait independently for
 * input. The sky remains visible throughout both pauses. */
void advance_encounter_arrival(EncounterArrival *arrival, bool confirm) {
  unsigned tick = ++arrival->tick;
  if(arrival->training) {
    /* A match has just one announcement. Confirm clears it, reveals
     * the opponents and opens the party and card windows. */
    if(arrival->reveal) {
      if(tick >= arrival->reveal+22) arrival->active = false;
    } else if(confirm && tick >= ENCOUNTER_ALERT+9) arrival->reveal = tick;
  } else if(arrival->dismiss) {
    if(tick >= arrival->dismiss+23) arrival->active = false;
  } else if(arrival->reveal) {
    if(confirm && tick >= arrival->reveal+30) arrival->dismiss = tick;
  } else if(confirm && tick >= ENCOUNTER_ALERT+8) arrival->reveal = tick;
}

bool draw_arrival_window(uint8_t screen[][256][3], const TextFont *font,
                         const EncounterArrival *arrival) {
  TextPage page = {0};
  draw_text_box(&page,22,false);
  unsigned tick = arrival->tick;
  bool training = arrival->training;
  bool second = !training && arrival->reveal && tick >= arrival->reveal+2;
  unsigned start = second ? arrival->reveal+20 : ENCOUNTER_ALERT+(training ? 1u : 0u);
  bool cleared = training ? arrival->reveal && tick > arrival->reveal :
                            arrival->dismiss && tick >= arrival->dismiss+2;
  if(tick >= start && !cleared) {
    MessageBuffer encoded;
    unsigned line = training ? 313 : second ? 89 : 88;
    if(!encode_message(&encoded,message_text(1,line))) return false;
    TextMessage text = {{encoded.bytes,encoded.size},8,24,true};
    TextSpan inserts[6] = {0};
    NameBuffer name;
    if(training && (arrival->leader >= GROWTH_PATHS ||
       !encode_name(&inserts[5],name.glyphs,sizeof name.glyphs,fighter_names[arrival->leader]))) return false;
    unsigned frames = print_text(&page,text,inserts,tick-start,UINT32_MAX);
    if(!frames) return false;
    unsigned blink = (tick+(training ? 2 : 6))%16;
    if(tick-start >= frames+blink%8 && page.promptColumn < TEXT_COLUMNS)
      page.tiles[page.promptRow][page.promptColumn] = blink < 8 ? 0x2929 : 0x292a;
  }
  for(unsigned y = 176; y < 240; y++) {
    uint8_t pixels[256];
    draw_text_row(pixels,font,&page,y);
    for(unsigned x = 0; x < 256; x++) {
      unsigned palette = (page.tiles[y/8][x/8]>>10)&7;
      color_pixel(screen[y][x],pixels[x] ? text_colors[palette][pixels[x]] : text_colors[7][3]);
    }
  }
  return true;
}

/* Tile indices within the dialogue and card font, in reading order. */
const uint8_t attack_symbols[8][4] = {
  {144, 145, 160, 161},
  {150, 147, 163, 167},
  {254, 255, 166, 167},
  {150, 151, 166, 167},
  {152, 153, 168, 169},
  {154, 155, 170, 171},
  {156, 157, 172, 173},
  {158, 159, 174, 175},
};
const uint8_t defense_symbols[8][4] = {
  {176, 177, 192, 193},
  {178, 179, 194, 195},
  {180, 181, 196, 197},
  {182, 183, 198, 199},
  {184, 185, 200, 201},
  {186, 187, 202, 203},
  {188, 189, 204, 205},
  {190, 191, 206, 207},
};
const SuitSymbol suit_symbols[8] = {
  {{244, 245, 258, 259}, 0},
  {{248, 249, 262, 263}, 0},
  {{242, 243, 256, 257}, 0},
  {{246, 247, 260, 261}, 0},
  {{250, 251, 264, 265}, 3},
  {{240, 241, 301, 302}, 0},
  {{252, 253, 266, 267}, 6},
  {{285, 286, 287, 288}, 6}, /* Wild suit uses layout $43 at $02:DFBF. */
};
const uint8_t card_frame[6][4] = {
  {3, 3, 148, 149},
  {3, 3, 3, 165},
  {146, 3, 3, 165},
  {146, 3, 3, 165},
  {146, 3, 3, 165},
  {162, 164, 164, 3},
};

bool battle_card_tiles(uint16_t tiles[6][4], BattleCard card) {
  if(!tiles || !card.attack || card.attack > 8 || !card.defense ||
     card.defense > 8 || card.suit > 7) return false;
  const SuitSymbol *suit = &suit_symbols[card.suit];
  for(unsigned y = 0; y < 6; y++)
    for(unsigned x = 0; x < 4; x++) tiles[y][x] = 0x2c00 | card_frame[y][x];
  for(unsigned i = 0; i < 4; i++) {
    tiles[i/2][i%2] = 0x2c00 | attack_symbols[card.attack-1][i];
    tiles[2+i/2][1+i%2] = 0x2000 | (suit->palette<<10) | suit->tiles[i];
    tiles[4+i/2][2+i%2] = 0x2c00 | defense_symbols[card.defense-1][i];
  }
  return true;
}

/* $01:AFE4 divides max HP into 32 steps before measuring current
 * HP. A partial bar never looks empty or completely full. */
static void enemy_health_bar(uint16_t *tiles, const Enemy *enemy) {
  unsigned step = (uint16_t)(enemy->maxHp*8u);
  unsigned fill = step ? 256u*enemy->hp/step : 32;
  if(!fill) fill = 1;
  if(enemy->hp < enemy->maxHp && fill >= 32) fill = 31;
  for(unsigned i = 0; i < 4; i++) {
    unsigned pixels = fill < 8 ? fill : 8;
    tiles[i] = 0x215c-pixels;
    fill -= pixels;
  }
}

static bool status_number(TextPage *page, unsigned x, unsigned y, unsigned value) {
  uint8_t digits[8];
  return write_card_name(page,x,y,amount_text(digits,value));
}

/* $02:DD6E reuses tile E5 in both middle positions of the bottom edge. */
const uint16_t field_card_back[6][4] = {
  {0x38d0,0x38d1,0x38d2,0x38d3}, {0x38d4,0x34d5,0x34d6,0x38d7},
  {0x38d8,0x34d9,0x34da,0x38db}, {0x38dc,0x34dd,0x34de,0x38df},
  {0x38e0,0x34e1,0x34e2,0x38e3}, {0x38e4,0x38e5,0x38e5,0x38e7}
};

static void portrait_space(TextPage *page, unsigned x, unsigned y) {
  for(unsigned i = 0; i < 4; i++)
    for(unsigned j = 0; j < 4; j++) page->tiles[y+i][x+j] = 0x2400;
}

/* $01:EF1B–F07E. The display previews an upgrade before the
 * underlying hand changes. The white flash alternates every four ticks. */
static void hand_item_face(uint16_t tiles[6][4], BattleCard card, const HandChange *change) {
  unsigned age = change->elapsed, type = change->type;
  bool swap = type == CARD_TURTLE;
  unsigned duration = type == MAX_ATTACK_CARD ? 128 : 96;
  if(age >= duration || type == REDRAW_CARD) return;
  if(age >= 48) {
    BattleCard preview = card;
    if(type == MAX_ATTACK_CARD || swap) preview.attack = swap ? card.defense : 8;
    if(type == MAX_DEFENSE_CARD || swap) preview.defense = swap && age >= 64 ? card.attack : 8;
    if(type == TECHNIQUE_CARD) preview.suit = 5;
    battle_card_tiles(tiles,preview);
  }
  if(!(age & 4)) return;
  for(unsigned i = 0; i < 4; i++) {
    if(type == MAX_ATTACK_CARD || swap) tiles[i/2][i%2] = 0x2d19+i;
    if(type == MAX_DEFENSE_CARD || swap) tiles[4+i/2][2+i%2] = 0x2d4c+i;
    if(type == TECHNIQUE_CARD) tiles[2+i/2][1+i%2] = 0x2114;
  }
}

bool hand_item_tiles(TextPage *page, const PlayerHand *hand, const HandChange *change) {
  if(!page || !hand || !change || change->slot > HAND_SIZE ||
     hand->count != HAND_SIZE || !draw_menu_layout(page,LAYOUT_HAND_TARGET,0)) return false;
  portrait_space(page,4,23);
  for(unsigned i = 0; i < HAND_SIZE; i++) {
    uint16_t tiles[6][4];
    BattleCard card = hand->cards[i];
    if(hand_card_hidden(change,i)) memcpy(tiles,field_card_back,sizeof tiles);
    else {
      /* At a Turtle handoff the previous ranks survive for two frames.
       * The suit always belongs to the current card. */
      if(change->type == CARD_TURTLE && change->slot && change->elapsed < 2 &&
         change->slot%HAND_SIZE == i) {
        BattleCard previous = hand->cards[change->slot-1];
        card.attack = previous.attack;
        card.defense = previous.defense;
      }
      if(!battle_card_tiles(tiles,card)) return false;
      if(i == change->slot) hand_item_face(tiles,card,change);
    }
    for(unsigned y = 0; y < 6; y++)
      memcpy(&page->tiles[4+y][9+4*i],tiles[y],sizeof tiles[y]);
  }
  return true;
}

/* $01:904B starts with all five backs. A countdown from 16 through
 * zero expires on the seventeenth update, revealing one more card. */
bool field_hand_tiles(TextPage *page, const PlayerHand *hand, unsigned age) {
  if(!page || !hand || hand->count > HAND_SIZE) return false;
  for(unsigned i = 0; i < hand->count; i++) {
    uint16_t tiles[6][4];
    if(i >= age/HAND_REVEAL_INTERVAL) memcpy(tiles,field_card_back,sizeof tiles);
    else if(!battle_card_tiles(tiles,hand->cards[i])) return false;
    for(unsigned y = 0; y < 6; y++)
      memcpy(&page->tiles[23+y][10+4*i],tiles[y],sizeof tiles[y]);
  }
  return true;
}

const char *const menu_questions[2] = {"これで いいですか？","セーブしますか？"};

/* $02:DA16 indexes rectangular text blocks. Dimensions are stored
 * minus one and the destination is a byte offset into a 32-wide map. */
unsigned encode_battle_labels(uint8_t out[MENU_LABEL_BYTES], BattleLabels labels) {
  static const struct {
    uint8_t x, y, width, height;
    const char *text;
  } blocks[] = {
    [MAIN_LABELS] = {4,21,4,4,"たたかうカード にげる メニュー"},
    [FIGHT_LABELS] = {4,25,5,2,"マニュアルオート  "},
    [MENU_LABELS] = {12,23,5,3,"のうりょくならびかえスピード "},
    [SPEED_LABELS] = {19,23,9,3,"メッセージスピードはやい   おそい１ ２ ３ ４ ５"},
    [ORDER_LABELS] = {25,25,3,3,"はい    いいえ"},
    [LOCKED_LABELS] = {4,23,4,3,"たたかうカード メニュー"},
    [WALK_LABELS] = {4,19,4,5,"はなす しらべるひこう カード メニュー"},
    [FIELD_LABELS] = {12,19,6,5,"バトルカードのうりょく ならびかえ スピード  セーブ   "},
    [FLY_LABELS] = {4,23,5,3,"ちゃくりくカード  メニュー "},
    [SLOT_LABELS] = {19,19,6,5,"なんばんに セーブする？  ０１    ０２    ０３  "},
    [SAVED_LABELS] = {15,4,10,2,"セーブしゅうりょう      しました‼"},
    [LOAD_LABELS] = {15,25,14,2,"これでいいですか？  はい            いいえ"},
    [PARTY_SIZE_LABELS] = {13,16,15,2,"バトルさんかにんずうは これで" "    いいですか？     "},
    [CARD_USE_LABELS] = {15,6,4,3," バトル マップ そのた"},
    [CARD_ACTION_LABELS] = {22,13,3,2,"つかうすてる"},
    [DEBUG_LABELS] = {4,2,7,10,"マップ    " "ロード    " "いえ     " "パティー   " "かおアップ  "
                                "バトルがめん " "バトルスプライ" "おんがく   " "モード７がめん" "デモ     "},
    [SOUND_TEST_LABELS] = {4,2,6,3,"ステレオ  ミュージックこうかおん "},
    [KI_BP_LABELS] = {21,9,2,2,"ＫＩＢＰ"},
    [CANNOT_USE_LABELS] = {16,6,11,2,"このカードは     " "    つかえません‼"},
    [CANNOT_DROP_LABELS] = {16,6,11,2,"このカードは     " " すてちゃいけません‼"},
    [NO_EFFECT_LABELS] = {19,12,9,3,"このカードを   " "    つかっても" "いみがありません‼"},
    [SPIRIT_BOMB_LABELS] = {13,16,14,2,"できたぞ          " "  ちょうげんきだまだーっ‼"},
    [INDOOR_LABELS] = {4,21,4,4,"はなす しらべるカード メニュー"},
    [PRACTICE_LABELS] = {4,23,4,3,"とっくんやめる メニュー"},
    [CONFIRM_LABELS] = {25,25,3,2,"はい いいえ"},
    [LOW_KI_LABELS] = {13,16,15,3,"ＫＩがたりません げんきだまを" "やめますか？      はい " "            いいえ"},
    [MATCH_LABELS] = {4,23,4,3,"たたかうにげる メニュー"},
    [DAMAGED_DATA_LABELS] = {11,10,11,2,"データが       " "  はかいされました‼"}
  };
  if((unsigned)labels >= sizeof blocks/sizeof *blocks) return 0;
  unsigned dest = 2*(32*blocks[labels].y+blocks[labels].x);
  out[0] = blocks[labels].width-1;
  out[1] = blocks[labels].height-1;
  out[2] = dest;
  out[3] = dest>>8;
  TextSpan text;
  if(!encode_name(&text,out+4,MENU_LABEL_BYTES-4,blocks[labels].text) ||
     text.size != blocks[labels].height*blocks[labels].width) return 0;
  return 4+text.size;
}

bool draw_battle_labels(TextPage *page, BattleLabels labels) {
  uint8_t block[MENU_LABEL_BYTES];
  if(!encode_battle_labels(block,labels)) return false;
  unsigned dest = (block[2]+256*block[3])/2;
  unsigned width = block[0]+1;
  for(unsigned row = 0; row <= block[1]; row++) {
    TextSpan line = {block+4+row*width,width};
    if(!write_card_name(page,dest%32,dest/32+(labels == ORDER_LABELS ? row : 2*row),line)) return false;
  }
  return true;
}

/* $01:90D4 and $01:A808 share the same block of per-fighter figures. */
const char *const status_labels[4] = {"スピード","つぎの  まで あと","しょうひ","ひっさつわざ"};
const uint8_t status_headings[7][2] = {
  {0xee,0xef},{1,1},{0x8a,0x8b},{1,1},{1,1},{0x8d,0x8e},{0x8c,0x8b}
};
const uint8_t fallen_figures[8][7] = {
  {128,128,1,1,0,0,0},{1,1,1,1,0,0,0},{128,128,128,128,0,0,0},
  {143,128,128,128,128,1,1},{1,1,1,1,1,1,1},{128,128,128,143,128,128,128},
  {1,1,1,1,1,1,1},{128,128,128,128,128,128,128}
};

static void status_header(TextPage *page, unsigned y) {
  for(unsigned i = 0; i < 7; i++)
    for(unsigned j = 0; j < 2; j++) page->tiles[y+i][3+j] = 0x2400+status_headings[i][j];
}

static void status_digits(TextPage *page, unsigned x, unsigned y, unsigned value, unsigned width) {
  uint8_t digits[8];
  amount_text(digits,value);
  for(unsigned i = 0; i < width; i++) page->tiles[y][x+i] = 0x2400+digits[8-width+i];
}

static bool status_vitals(TextPage *page, unsigned x, unsigned hpRow, unsigned powerRow,
                          const Hero *hero) {
  unsigned kiRow = hpRow+3;
  page->tiles[hpRow+1][x] = 0x248f;
  uint8_t digits[8];
  TextSpan ki = amount_text(digits,hero->ki);
  if(!write_card_name(page,x,kiRow,ki)) return false;
  page->tiles[kiRow][x+ki.size] = 0x248f;
  return status_number(page,x,hpRow,hero->hp) &&
         status_number(page,x+1,hpRow+1,hero->maxHp) &&
         (!hero->maxKi || status_number(page,x+ki.size+1,kiRow,hero->maxKi)) &&
         (!hero->power || status_number(page,x,powerRow,hero->power));
}

static bool status_values(TextPage *page, unsigned x, unsigned y, const Hero *hero) {
  status_digits(page,x,y,hero->level,2);
  return status_vitals(page,x,y+2,y+6,hero);
}

/* $01:BD44 wraps rows and columns independently, including empty slots. */
unsigned status_neighbor(unsigned slot, bool vertical, bool backwards) {
  unsigned row = slot/3, column = slot%3, delta = backwards ? 2 : 1;
  if(vertical) row = (row+delta)%3;
  else column = (column+delta)%3;
  return row*3+column;
}

void status_grid_frame(TextPage *page, bool inBattle) {
  for(unsigned y = 27; y < TEXT_ROWS; y++)
    for(unsigned x = 0; x < TEXT_COLUMNS; x++) page->tiles[y][x] = inBattle ? 0x3d40 : 0x2400;
  for(unsigned y = 10; y <= 18; y += 8)
    for(unsigned x = 3; x < 29; x++) page->tiles[y][x] = 0x2525;
  for(unsigned y = 3; y < 26; y++)
    page->tiles[y][13] = page->tiles[y][21] = 0x247b;
  for(unsigned y = 3; y <= 19; y += 8) status_header(page,y);
}

bool party_status_tiles(TextPage *page, const StatusParty *party) {
  status_grid_frame(page,party->battle != NULL);
  const Hero *heroes = party->heroes;
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    unsigned x = 6+8*(i%3), y = 3+8*(i/3);
    const Hero *hero = &heroes[i];
    if(hero_available(hero) && !status_values(page,x,y,hero)) return false;
    portrait_space(page,x+4,y-1);
    if(hero->active && !hero_available(hero)) {
      for(unsigned r = 0; r < 8; r++)
        for(unsigned c = 0; c < 7; c++)
          page->tiles[y+r][x+c] = 0x2400+fallen_figures[r][c];
      for(unsigned j = 0; j < 4; j++)
        page->tiles[y+j/2][x+5+j%2] = 0x292b | j<<14;
    }
  }
  return true;
}

static bool status_text(TextPage *page, unsigned x, unsigned y, const char *text) {
  NameBuffer storage;
  TextSpan span;
  return encode_name(&span,storage.glyphs,sizeof storage.glyphs,text) &&
         write_card_name(page,x,y,span);
}

static void school_badge(TextPage *page, unsigned x, unsigned y, unsigned school) {
  page->tiles[y][x] = 0x2d17;
  page->tiles[y][x+3] = 0x2c95;
  page->tiles[y+1][x] = 0x2ca2;
  page->tiles[y+1][x+3] = 0x2d18;
  const SuitSymbol *symbol = &suit_symbols[school];
  for(unsigned j = 0; j < 4; j++)
    page->tiles[y+j/2][x+1+j%2] = 0x2000 | symbol->palette<<10 | symbol->tiles[j];
}

/* $01:AA4E is shared by the recovery list and both battle panels. */
static bool fighter_row(TextPage *page, unsigned row, const Hero *hero) {
  return hero->path < GROWTH_PATHS &&
         status_text(page,4,row,fighter_names[hero->path]) &&
         status_number(page,11,row,hero->hp) && status_number(page,16,row,hero->ki);
}

static void health_headings(TextPage *page) {
  for(unsigned i = 0; i < 7; i++)
    page->tiles[3][11+i] = 0x2400+(i < 2 ? status_headings[2][i] :
                                  i >= 5 ? status_headings[5][i-5] : 1);
}

/* $01:ABF2 shows the first three slots. $01:AD30 pages by slot,
 * so a vacant slot leaves a hole instead of moving the next name up. */
bool battle_roster_tiles(TextPage *page, const Encounter *fight, unsigned selected, bool detail) {
  if(!fight || selected >= ALLY_SLOTS || !draw_menu_window(page,detail ? 38 : 33,0)) return false;
  unsigned first = detail ? selected/BATTLE_ROWS*BATTLE_ROWS : 0;
  if(detail) {
    if(first) page->tiles[2][4] = 0x2926;
    for(unsigned i = first+BATTLE_ROWS; i < ALLY_SLOTS; i++)
      if(fight->heroes[i].active) page->tiles[9][4] = 0x2913;
  } else {
    health_headings(page);
    for(unsigned i = 0; i < 2; i++) page->tiles[3][21+i] = 0x2400+status_headings[6][i];
  }
  for(unsigned i = first; i < first+BATTLE_ROWS; i++) {
    const Hero *hero = &fight->heroes[i];
    unsigned row = 4+2*(i-first);
    if(!hero->active) continue;
    if(!fighter_row(page,row,hero)) return false;
    if(hero->path == PATH_GOKU) {
      if(fight->tactics.charging) page->tiles[row][8] = 0x2153;
      if(fight->tactics.surcharge) page->tiles[row][9] = 0x2152;
    }
    if(detail) {
      if(fight->round.allies[i].state == READY_TO_ACT) page->tiles[row][3] = 0x252f;
    } else {
      if(hero->power && !status_number(page,21,row,hero->power)) return false;
      if(fight->heroStatus[i].active) page->tiles[row][10] = 0x2130;
      if(fight->powerCards[i].card) page->tiles[row][28] = 0x2132;
    }
  }
  return true;
}

/* Dende's menu uses the party records directly ($01:F128). Card
 * recovery uses only fighters still participating in the battle. */
static bool recovery_row(const StatusParty *party, unsigned slot) {
  const Hero *hero = &party->heroes[slot];
  return party->battle && dende_command(party->battle) ? hero->active : hero_available(hero);
}

bool recovery_target_tiles(TextPage *page, const StatusParty *party, unsigned slot) {
  if(slot >= ALLY_SLOTS || !recovery_row(party,slot)) return false;
  unsigned count = 0;
  for(unsigned i = 0; i < ALLY_SLOTS; i++) count += recovery_row(party,i);
  if(!draw_menu_layout(page,LAYOUT_RECOVERY,count)) return false;
  health_headings(page);
  unsigned row = 4;
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    const Hero *member = &party->heroes[i];
    if(!recovery_row(party,i)) continue;
    if(!fighter_row(page,row,member)) return false;
    row += 2;
  }
  const Hero *hero = &party->heroes[slot];
  if(!party->rules.catalog || hero->type >= party->rules.catalog->typeCount) return false;
  unsigned school = party->rules.catalog->types[hero->type].school;
  if(school >= 8) return false;
  static const unsigned lines[] = {3,6,9,11}, headings[] = {0,2,5,6};
  for(unsigned i = 0; i < 4; i++)
    for(unsigned j = 0; j < 2; j++)
      page->tiles[lines[i]][21+j] = 0x2400+status_headings[headings[i]][j];
  status_digits(page,22,4,hero->level,2);
  school_badge(page,26,6,school);
  portrait_space(page,26,2);
  portrait_space(page,4,23);
  return status_vitals(page,22,7,12,hero);
}

const char load_question[] = "どのデータにしますか？";
const char damaged_save[] = "データが こわれました‼";

/* $01:B35D, B434 and B453 place the numbered badges seven rows apart.
 * The stored block origins advance eight rows and are overridden at draw time. */
void slot_badge(uint16_t tiles[8], unsigned slot) {
  const uint16_t badge[8] = {0x3560,0x3562,0x3564,0x7560,0xb560,0xb562,0x3574,0xf560};
  memcpy(tiles,badge,sizeof badge);
  tiles[2] += slot;
  tiles[6] += slot;
}

bool draw_save_preview(TextPage *page, unsigned slot, SaveStatus status, const Hero *heroes) {
  if(slot >= SAVE_SLOTS) return false;
  unsigned top = 6+7*slot;
  uint16_t badge[8];
  slot_badge(badge,slot);
  for(unsigned i = 0; i < 8; i++) page->tiles[top+i/4][26+i%4] = badge[i];
  const uint8_t headings[] = {0x8a,0x8b,1,1,1,0x8d,0x8e};
  if(!write_card_name(page,12,top+1,(TextSpan){headings,sizeof headings}) ||
     !write_card_name(page,21,top+1,(TextSpan){status_headings[6],2})) return false;
  if(status == SAVE_DAMAGED) return status_text(page,8,top+4,damaged_save);
  if(status == SAVE_ABSENT) return true;
  if(!heroes) return false;
  unsigned row = top+2;
  for(unsigned i = 0; i < 3; i++) {
    const Hero *hero = &heroes[i];
    if(!hero_available(hero)) continue;
    if(hero->path >= GROWTH_PATHS || !status_text(page,4,row,fighter_names[hero->path]) ||
       !status_number(page,12,row,hero->hp) || !status_number(page,17,row,hero->ki) ||
       (hero->power && !status_number(page,21,row,hero->power))) return false;
    row += 2;
  }
  return true;
}

/* $01:C845. Slots 11 and 12 share the second half of a tile strip. */
unsigned portrait_origin(unsigned slot) {
  if(slot >= 12) slot--;
  return 0x2000+32*(slot/2)+8*(slot%2);
}

const uint8_t portrait_palettes[PORTRAIT_SLOTS] = {6,6,7,6,6,6,6,6,7,7,7,7,7,6,6,5};

static bool changed_body(const Encounter *fight, unsigned slot) {
  return fight && fight->bodyChange.active && fight->bodyChange.ally == slot;
}

unsigned status_palette(const StatusParty *party, unsigned slot) {
  unsigned path = party->heroes[slot].path;
  bool marked = party->battle && party->battle->marked[slot];
  return portrait_palettes[marked || changed_body(party->battle,slot) ? 15 : path];
}

/* $01:B179 temporarily selects list $65 while printing the technique names.
 * The original school stays with the ally, and Ki costs use the current body. */
const MoveList *status_moves(const StatusParty *party, unsigned slot) {
  return &party->rules.moves[changed_body(party->battle,slot) ? F_PICCOLO101 : party->heroes[slot].type];
}

/* $01:A808 prints total XP and XP remaining as seven fixed digits. */
bool fighter_status_tiles(TextPage *page, const StatusParty *party, unsigned slot, unsigned selected) {
  if(slot >= ALLY_SLOTS) return false;
  const Hero *hero = &party->heroes[slot];
  const GrowthPath *growth = party->rules.growth;
  const MoveList *moves = status_moves(party,slot);
  unsigned ownerType = changed_body(party->battle,slot) ? party->battle->bodyChange.originalAlly : hero->type;
  unsigned school = party->rules.catalog->types[ownerType].school;
  if(!hero->active || hero->path >= GROWTH_PATHS || school >= 8) return false;
  status_header(page,3);
  if(hero_available(hero) && !status_values(page,6,3,hero)) return false;
  if(party->battle && party->battle->heroStatus[slot].active) page->tiles[3][11] = 0x2130;
  if(party->battle && party->battle->powerCards[slot].card) page->tiles[3][12] = 0x2132;
  portrait_space(page,6,22);
  if(!status_text(page,3,12,status_labels[0]) || !status_text(page,3,16,status_labels[1]) ||
     !status_text(page,16,10,status_labels[2]) || !status_text(page,19,5,status_labels[3])) return false;
  TextSpan owner;
  NameBuffer nameGlyphs;
  if(!encode_name(&owner,nameGlyphs.glyphs,sizeof nameGlyphs.glyphs,fighter_names[hero->path]) ||
     !write_card_name(page,16,4,owner)) return false;
  page->tiles[4][16+owner.size] = 0x241c; /* の */
  page->tiles[16][6] = 0x24ee;
  page->tiles[16][7] = 0x24ef;
  page->tiles[14][3] = 0x24eb;
  page->tiles[14][4] = 0x250e;
  page->tiles[10][20] = 0x248d;
  page->tiles[10][21] = 0x248e;
  status_digits(page,8,12,hero->rating,2);
  status_digits(page,6,14,hero->experience,7);
  const Level *next = hero_level(growth,hero->path,hero->level+1);
  unsigned left = next && !growth[hero->path].fixedStats ? next->experience-hero->experience : 0;
  status_digits(page,6,18,left,7);
  school_badge(page,6,26,school);
  const MoveList *body = &party->rules.moves[hero->type];
  unsigned costIndex = technique_index(body,selected);
  status_digits(page,26,10,costIndex ? body->entries[costIndex].kiCost : 0,3);
  /* $03:86F3 maps a zero technique to たたかえません. */
  if(!technique_index(moves,0))
    return status_text(page,17,14,technique_names[technique_name_index[0x44]]);
  for(unsigned row = 0; row < MAX_MOVES-1; row++) {
    unsigned index = technique_index(moves,row);
    if(!index) break;
    BattleMove move = moves->entries[index];
    NameBuffer name;
    TextSpan span;
    if(!dialogue_insert(&span,&name,0x2000 | move.id) ||
       !write_card_name(page,17,14+2*row,span)) return false;
  }
  return true;
}

static bool enemy_row(TextPage *page, const Enemy *enemy, unsigned x, unsigned y, bool stats) {
  NameBuffer name;
  TextSpan span;
  if(!dialogue_insert(&span,&name,0x8000|enemy->type) ||
     !write_card_name(page,x,y,span)) return false;
  if(stats) return status_number(page,x+8,y,enemy->hp);
  enemy_health_bar(&page->tiles[y][x+8],enemy);
  return true;
}

static bool has_scouter(unsigned card) {
  return card == CARD_SCOUTER_A || card == CARD_SCOUTER_B;
}

/* $01:AE52. Selecting a target shows HP even after A stops revealing cards. */
bool enemy_target_tiles(TextPage *page, const EnemyParty *party, unsigned scouter) {
  page->tiles[18][24] = 0x248a;
  page->tiles[18][25] = 0x248b;
  for(unsigned column = 0; column < ENEMY_SLOTS; column++) {
    const Enemy *enemy = &party->slots[enemy_at_column(column)];
    if(!enemy->present) continue;
    unsigned row = 19+2*column;
    for(unsigned x = 24; x < 27; x++) page->tiles[row][x] = 0x2401;
    if(!enemy_row(page,enemy,16,row,has_scouter(scouter))) return false;
  }
  return true;
}

/* $01:AF27. The roster is listed in screen order. Scouter A reveals
 * the first hand only, while B also reveals replacement cards. */
bool enemy_status_tiles(TextPage *page, const EnemyParty *party, unsigned scouter, bool laterRound) {
  bool stats = has_scouter(scouter);
  bool cards = stats && (!laterRound || scouter == CARD_SCOUTER_B);
  const uint16_t labels[] = {0x248a,0x248b,0x2401,0x2401,0x2401,0x248d,0x248e};
  memcpy(&page->tiles[3][12],labels,sizeof labels);
  page->tiles[3][22] = 0x248c;
  page->tiles[3][23] = 0x248b;
  for(unsigned column = 0; column < ENEMY_SLOTS; column++) {
    const Enemy *enemy = &party->slots[enemy_at_column(column)];
    if(!enemy->present) continue;
    unsigned row = 4+2*column;
    if(!enemy_row(page,enemy,4,row,stats)) return false;
    if(stats && !status_number(page,17,row,enemy->ki)) return false;
    if(enemy->power && !status_number(page,21,row,enemy->power)) return false;
    if(cards) {
      uint16_t tiles[6][4];
      if(!battle_card_tiles(tiles,enemy->card)) return false;
      for(unsigned y = 0; y < 6; y++)
        memcpy(&page->tiles[14+y][4+5*column],tiles[y],sizeof tiles[y]);
    }
  }
  return true;
}

bool draw_battle_card(BattleImage *image, const TextFont *font, BattleCard card,
                      unsigned left, unsigned top, uint16_t background) {
  uint16_t tiles[6][4];
  if(!image || !font || left > BATTLE_WIDTH-32 || top > BATTLE_HEIGHT-48 ||
     !battle_card_tiles(tiles, card)) return false;
  for(unsigned y = 0; y < 48; y++)
    for(unsigned x = 0; x < 32; x++) {
      unsigned cell = tiles[y/8][x/8];
      if((cell & 1023) >= FONT_TILES) return false;
      unsigned ink = font->pixels[cell & 1023][y%8][x%8];
      if(ink > 3) return false;
      image->color[top+y][left+x] = ink ? text_colors[(cell>>10)&7][ink] : background;
    }
  return true;
}

#include "snake_way.inc"

const uint16_t road_colors[2][8] = {
  {0,0x6b38,0x5ed5,0x5272,0,0x5ed5,0x5272,0x460f},
  {0,0x3bff,0x177f,0x06ff,0,0x7f7f,0,0}
};

/* Each road row repeats one tile. The clouds repeat a four-tile
 * pattern, with the mirrored pair on the left of the bottom row. */
SnakeTile snake_way_tile(SnakeLayer layer, unsigned row, unsigned col) {
  static const SnakeTile path[ROAD_ROWS] = {
    {1,0,false}, {2,0,false}, {3,1,false}, {4,1,false}
  };
  static const SnakeTile clouds[CLOUD_ROWS][4] = {
    {{5,0,false},{5,0,true}, {5,0,false},{5,0,true}},
    {{6,0,false},{7,0,false},{6,0,false},{7,0,false}},
    {{9,0,true}, {8,0,true}, {8,0,false},{9,0,false}}
  };
  if(layer == SNAKE_ROAD) {
    if(row >= ROAD_ROW && row < ROAD_ROW+ROAD_ROWS) return path[row-ROAD_ROW];
    return (SnakeTile){10,0,false};
  }
  if(row >= CLOUD_ROW && row < CLOUD_ROW+CLOUD_ROWS) return clouds[row-CLOUD_ROW][col%4];
  return (SnakeTile){0,1,false};
}

bool load_snake_way(uint8_t road[11][8][8], uint8_t goku[17][8][8]) {
  return road && goku && load_strips(road, 11, 4, snake_way, 2) &&
         read_sprite_block(GOKU_FLIGHT,goku,17) == 17;
}

#define RGB(r,g,b) ((r) | ((g)<<5) | ((b)<<10))
#include "capsule_tiles.inc"
#undef RGB

bool load_capsule_tiles(CapsuleTiles *tiles) {
  return load_strips(tiles->ship, 169, 16, capsuleRows, 22) &&
         load_strips(tiles->stars, 27, 16, starRows, 4);
}

static unsigned star_ink(uint8_t stars[27][8][8], unsigned x, unsigned y,
                           unsigned farX, unsigned farY) {
  /* $04:9D01 reads full tile words, so flagged cells are skipped.
   * Tile 24 is transparent. $04:9D2C repeats the first 16 distant rows. */
  unsigned near = y < 192 ? starChart[y/8][x/8] : 24;
  unsigned far = starChart[(farY/8)%16][farX/8];
  unsigned ink = stars[near >= 24 && near < 27 ? near : 24][y%8][x%8];
  if(!ink) ink = stars[far < 24 ? far : 0][farY%8][farX%8];
  return ink;
}

/* Scene 2. Both layers wrap at 256 pixels. The distant layer
 * starts half a step ahead of the nearer stars. */
bool draw_pod_scene(uint8_t screen[][256][3], unsigned frame) {
  uint8_t stars[27][8][8];
  if(!load_strips(stars, 27, 16, starRows, 4)) return false;
  unsigned near = frame/2, far = (frame+2)/4;
  memset(screen, 0, sizeof *screen);
  for(unsigned y = 1; y < 240; y++)
    for(unsigned x = 0; x < 256; x++)
      color_pixel(screen[y][x], starColors[star_ink(stars, (x-near)%256, (y-32)%256,
                                          (x-far)%256, (y+80)%256)]);
  return true;
}

/* The animation counter runs backwards. The hatch closes slowly,
 * then the landing gear retracts at one step every two frames. */
const uint8_t capsuleSteps[CAPSULE_STEPS] = {
  IN_FLIGHT,IN_FLIGHT,
  LEGS_FOLDING,LEGS_FOLDING,LEGS_FOLDING,LEGS_FOLDING,
  LEGS_FOLDING,LEGS_FOLDING,LEGS_FOLDING,LEGS_FOLDING,
  LEGS_FOLDING,LEGS_FOLDING,LEGS_FOLDING,LEGS_FOLDING,
  HATCH_CLOSED,HATCH_CLOSED,HATCH_CLOSED,HATCH_CLOSED,
  HATCH_CLOSED,HATCH_CLOSED,HATCH_CLOSED,HATCH_CLOSED,
  HATCH_CLOSED,HATCH_CLOSED,HATCH_CLOSED,HATCH_CLOSED,
  HATCH_BOUNCE,HATCH_BOUNCE,HATCH_CLOSED,HATCH_CLOSED,
  HATCH_BOUNCE,HATCH_BOUNCE,HATCH_CLOSED,HATCH_CLOSING,HATCH_CLOSING,
  HATCH_OPEN,HATCH_OPEN
};

static void paint_ship(uint8_t screen[][256][3], CapsuleTiles *tiles, const CapsulePose *group,
                       const uint16_t *palette, int drop) {
  for(unsigned i = group->count; i; i--) {
    const SpritePart *part = &group->parts[i-1];
    for(unsigned y = 0; y < 8; y++)
      for(unsigned x = 0; x < 8; x++) {
        unsigned col = part->attributes & 0x40 ? 7-x : x;
        unsigned ink = tiles->ship[part->tile][y][col];
        unsigned row = group->y+part->dy+y+drop+1;
        if(ink && row < 152)
          color_pixel(screen[row][group->x+part->dx+x],palette[ink]);
      }
  }
}

static void draw_ship(uint8_t screen[][256][3], CapsuleTiles *tiles, unsigned pose, int drop) {
  paint_ship(screen,tiles,&capsulePoses[pose],field_colors[13][2].colors,drop);
}

static unsigned shift_color(unsigned start, unsigned target, unsigned amount) {
  unsigned result = 0;
  for(unsigned bit = 0; bit < 15; bit += 5) {
    unsigned a = (start>>bit)&31, b = (target>>bit)&31;
    unsigned value = a+amount < b ? a+amount : b+amount < a ? a-amount : b;
    result |= value<<bit;
  }
  return result;
}

static unsigned ship_pose(unsigned age) {
  if(age < SHIP_HATCH) return HATCH_OPEN;
  if(age < SHIP_WINDOW) return capsuleSteps[(71-(age-SHIP_HATCH)/8)/2];
  if(age < SHIP_LIFTOFF) return HATCH_CLOSED;
  unsigned rise = age-SHIP_LIFTOFF;
  return capsuleSteps[rise >= 48 ? 0 : (47-rise)/2];
}

/* Rise faster as the launch pad falls away. In space both star layers
 * slow to a stop before turning left at different speeds. */
static bool launch_ship(uint8_t screen[][256][3], unsigned age, bool island, int firstShake) {
  const uint16_t (*map)[32] = island ? islandSky : launchSky;
  const uint16_t *palette = island ? islandLaunchColors : launchColors;
  CapsuleTiles tiles;
  uint8_t sky[SKY_TILES][8][8];
  if(!load_capsule_tiles(&tiles) || (age < SHIP_STARS && !load_sky_tiles(sky))) return false;
  unsigned rise = age < SHIP_LIFTOFF ? 0 : age-SHIP_LIFTOFF+1;
  unsigned height = rise <= 64 ? rise : rise < 87 ? 64+2*(rise-64) : 110;
  bool ignition = island ? age > 0 : age >= SHIP_IGNITION;
  bool shakeRight = firstShake > 0;
  int shake = ignition && (age&1) == shakeRight ? firstShake : 0;
  unsigned nearY = 384, farY = 768, nearX = 0, farX = shakeRight ? 0 : 4;
  for(unsigned t = SHIP_STARS+1; t < age && farY; t++) {
    nearY -= 1+nearY/64;
    farY -= 1+farY/32;
  }
  if(age >= SHIP_TURN) {
    unsigned distance = age-SHIP_TURN+1;
    if(age >= SHIP_CRUISE) distance += age-SHIP_CRUISE+1;
    nearX = 2*distance;
    farX += distance;
  }
  uint16_t colors[48];
  memcpy(colors,palette,(island ? 48 : 32)*sizeof *colors);
  if(age >= SHIP_SKY_FADE) {
    unsigned fade = age-SHIP_SKY_FADE+1;
    if(fade > 8) fade = 8;
    for(unsigned i = 0; i < 16; i++) {
      colors[i] = shift_color(colors[i]|0x7c00,palette[1],fade);
      if(age > SHIP_STARS+1)
        colors[i] = shift_color(colors[i],starColors[i],2*(age-SHIP_STARS-1));
    }
  }
  for(unsigned y = 24; y < 152; y++)
    for(unsigned x = 48; x < 208; x++) {
      unsigned color;
      if(age < SHIP_STARS) {
        unsigned v = (y+108-height)%256, u = (x+shake)%256;
        unsigned cell = map[v/8][u/8];
        unsigned col = (u&7) ^ (cell&0x4000 ? 7 : 0);
        unsigned ink = (cell&1023) < SKY_TILES ? sky[cell&1023][v%8][col] : 0;
        color = colors[((cell>>10)&3)*16+ink];
      } else if(age == SHIP_STARS) {
        /* The tile base switches one update before the map upload. */
        unsigned u = x-farX, v = y-2;
        unsigned tile = map[v/8][u/8]&1023;
        if(tile >= 27) return false;
        unsigned near = starChart[y/8][x/8];
        unsigned ink = tiles.stars[near >= 24 && near < 27 ? near : 24][y%8][x%8];
        color = colors[ink ? ink : tiles.stars[tile][v%8][u%8]];
      } else {
        unsigned ink = star_ink(tiles.stars,(x-nearX)%256,(y+nearY)%256,
                                (x-farX)%256,(y+farY)%256);
        color = colors[ink];
      }
      color_pixel(screen[y][x],color);
    }
  if(island) {
    if(rise <= 24) paint_ship(screen,&tiles,&namekianShip[1],shipColors+16,height);
    paint_ship(screen,&tiles,&namekianShip[0],shipColors+16,0);
    return true;
  }
  if(rise <= 24) draw_ship(screen,&tiles,SHIP_SHADOW,height);
  draw_ship(screen,&tiles,ship_pose(age),0);
  return true;
}

bool draw_capsule_launch(uint8_t screen[][256][3], unsigned age) {
  return launch_ship(screen,age,false,-4);
}

bool draw_island_launch(uint8_t screen[][256][3], unsigned age, int firstShake) {
  return launch_ship(screen,age,true,firstShake);
}

/* The blue channel brightens immediately but darkens gradually. */
static unsigned landing_color(unsigned start, unsigned target, unsigned amount) {
  if((start>>10) < (target>>10)) start = (start&1023)|(target&0x7c00);
  return shift_color(start,target,amount);
}

/* The star layers brake together, then descend at different rates.
 * The near layer never moves more slowly than the distant one. */
static void approach_namek(uint8_t screen[][256][3], CapsuleTiles *tiles, unsigned age,
                           unsigned distance) {
  unsigned nearY = 0, farY = 108;
  for(unsigned t = 192; t <= age; t++) {
    unsigned farStep = 1+farY/128, nearStep = 1+nearY/64;
    farY += farStep;
    nearY += nearStep > farStep ? nearStep : farStep;
  }
  uint16_t colors[16];
  for(unsigned i = 0; i < 16; i++)
    colors[i] = age > 351 ? landing_color(starColors[i],villageColors[1],age-351) : starColors[i];
  for(unsigned y = 24; y < 152; y++)
    for(unsigned x = 48; x < 208; x++) {
      unsigned ink = star_ink(tiles->stars,(x-2*distance)%256,(y+nearY)%256,
                              (x-distance)%256,(y+farY)%256);
      color_pixel(screen[y][x],colors[ink]);
    }
}

/* The legs absorb the impact as the scenery settles. The shadow stays
 * attached to the ground, including during the two-pixel bounce. */
static int landing_scroll(unsigned age) {
  static const int settle[] = {107,109,110,109,108,109,110,109,108,109,110};
  if(age < 416) return -24;
  if(age < 480) return -24+2*(int)(age-415);
  if(age < 484) return 104+(int)(age-479);
  if(age < 487) return 108;
  if(age < 487+sizeof settle/sizeof *settle) return settle[age-487];
  return 109;
}

static unsigned landing_pose(unsigned age) {
  if(age < 434) return IN_FLIGHT;
  if(age < 498) return capsuleSteps[(age-434)/2];
  if(age < 595) return HATCH_CLOSED;
  if(age >= 651) return HATCH_OPEN;
  return capsuleSteps[(65+(age-595)/8)/2];
}

static bool land_ship(uint8_t screen[][256][3], unsigned age, unsigned distance, bool firstTrip) {
  CapsuleTiles tiles;
  if(!load_capsule_tiles(&tiles)) return false;
  if(age < 384) {
    approach_namek(screen,&tiles,age,distance);
  } else {
    uint8_t sky[SKY_TILES][8][8];
    if(!load_sky_tiles(sky)) return false;
    unsigned colors[32];
    /* Sky color 12 stays green even after the rest of the palette returns. */
    for(unsigned i = 0; i < 32; i++) {
      colors[i] = villageColors[1];
      if(i != 12 && age >= 416) colors[i] = landing_color(colors[i],villageColors[i],2*(age-415));
    }
    int scroll = landing_scroll(age);
    for(unsigned y = 24; y < 152; y++)
      for(unsigned x = 48; x < 208; x++) {
        unsigned v = (y+scroll)%256;
        unsigned cell = namekLandingSky[v/8][x/8];
        unsigned tile = cell&1023;
        unsigned ink = tile < SKY_TILES ? sky[tile][v%8][x%8] : 0;
        color_pixel(screen[y][x],colors[((cell>>10)&1)*16+ink]);
      }
    if(age >= 457) {
      if(firstTrip) paint_ship(screen,&tiles,&namekianShip[3],shipColors+16,108-scroll);
      else draw_ship(screen,&tiles,SHIP_SHADOW,108-scroll);
    }
  }
  if(firstTrip) paint_ship(screen,&tiles,&namekianShip[2],shipColors+16,landing_pose(age) == HATCH_BOUNCE ? -2 : 0);
  else draw_ship(screen,&tiles,landing_pose(age),0);
  return true;
}

bool draw_capsule_landing(uint8_t screen[][256][3], unsigned age) {
  unsigned distance = age < 127 ? age*2 : age < 159 ? 254+age-127 : 286;
  return land_ship(screen,age,distance,false);
}

bool draw_first_landing(uint8_t screen[][256][3], unsigned elapsed, unsigned brake) {
  unsigned slow = brake && elapsed > brake ? elapsed-brake : 0;
  unsigned distance = 2*(elapsed-slow)+(slow < 32 ? slow : 32);
  return land_ship(screen,brake && elapsed >= brake ? 127+slow : 0,distance,true);
}

/* Other travel scenes show the closed ship. */
bool draw_capsule_scene(uint8_t screen[][256][3], unsigned tick) {
  CapsuleTiles tiles;
  uint8_t sky[SKY_TILES][8][8];
  if(!load_capsule_tiles(&tiles) || (tick < 192 && !load_sky_tiles(sky))) return false;
  for(unsigned y = 24; y < 152; y++) {
    for(unsigned x = 48; x < 208; x++) {
      unsigned color;
      if(tick < 192) {
        unsigned v = (y+128-2*tick/3)%256;
        unsigned cell = launchSky[v/8][x/8];
        unsigned u = (x&7) ^ (cell&0x4000 ? 7 : 0);
        unsigned ink = (cell&1023) < SKY_TILES ? sky[cell&1023][v%8][u] : 0;
        color = launchColors[((cell>>10)&1)*16+ink];
      } else {
        unsigned t = tick-192;
        unsigned near = (y-t)%256, far = (y-t/3)%256;
        color = starColors[star_ink(tiles.stars,x,near,x,far)];
      }
      color_pixel(screen[y][x], color);
    }
  }
  draw_ship(screen,&tiles,IN_FLIGHT,0);
  return true;
}
