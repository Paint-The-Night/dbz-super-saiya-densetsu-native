#include "battle_screen.h"
#include "field_art.h"
#include "actors.h"
#include "sprites.h"
#include "graphics.h"
#include "messages.h"
#include <string.h>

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

bool load_battle_sky(BattleImage *image) {
  uint8_t tiles[SKY_TILES][8][8];
  if(!image || !load_sky_tiles(tiles)) return false;
  memset(image, 0, sizeof *image);
  for(unsigned row = 0; row < SKY_ROWS; row++) {
    for(unsigned col = 0; col < 32; col++) {
      SkyCell cell = sky_map[row][col];
      if(cell.tile >= SKY_TILES || cell.palette < 4 || cell.palette > 5) return false;
      for(unsigned y = 0; y < 8; y++)
        for(unsigned x = 0; x < 8; x++) {
          unsigned ink = tiles[cell.tile][y][cell.mirror ? 7-x : x];
          image->color[8*row+y][8*col+x] = sky_colors[cell.palette-4][ink];
        }
    }
  }
  return true;
}

/* The alert and the enemy announcement wait independently for
 * input. The sky remains visible throughout both pauses. */
void advance_encounter_arrival(EncounterArrival *arrival, bool confirm) {
  unsigned tick = ++arrival->tick;
  if(arrival->dismiss) {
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
  bool second = arrival->reveal && tick >= arrival->reveal+2;
  unsigned start = second ? arrival->reveal+20 : ENCOUNTER_ALERT;
  if(tick >= start && (!arrival->dismiss || tick < arrival->dismiss+2)) {
    MessageBuffer encoded;
    if(!encode_message(&encoded,message_text(1,second ? 89 : 88))) return false;
    TextMessage text = {{encoded.bytes,encoded.size},8,24,true};
    TextSpan inserts[6] = {0};
    unsigned frames = print_text(&page,text,inserts,tick-start,UINT32_MAX);
    if(!frames) return false;
    unsigned blink = (tick+6)%16;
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

/* Scene 21. Keep the capsule centered as the city drops away. */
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
        unsigned ink = tiles.stars[nearStars[near/8][x/8]][near%8][x%8];
        if(!ink) ink = tiles.stars[distantStars[far/8][x/8]][far%8][x%8];
        color = starColors[ink];
      }
      color_pixel(screen[y][x], color);
    }
  }
  for(unsigned i = 0; i < sizeof capsule / sizeof capsule[0]; i++) {
    const SpritePart *part = &capsule[i];
    for(unsigned y = 0; y < 8; y++)
      for(unsigned x = 0; x < 8; x++) {
        unsigned ink = tiles.ship[part->tile][y][x];
        if(ink) color_pixel(screen[97+part->dy+y][134+part->dx+x], field_colors[13][2].colors[ink]);
      }
  }
  return true;
}
