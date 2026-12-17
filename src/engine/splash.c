#include "splash.h"
#include "battle_screen.h"
#include "portraits.h"
#include "graphics.h"
#include "names.h"
#include "sprites.h"
#include "splash_art.inc"

bool load_splash_tiles(SplashTiles *tiles) {
  return load_strips(tiles->debris,288,4,debris,36) &&
         load_strips(tiles->falling,12,16,tumbling,2) &&
         load_strips(tiles->shadow,2,4,shadow,1);
}

static void draw_coast(uint8_t screen[][256][3], const ChaseTiles *coast, unsigned tick) {
  unsigned shake = ((tick >= 34 && tick < 45) || (tick >= 57 && tick < 67) ||
                    (tick >= 71 && tick < 75) || (tick >= 79 && tick < 83)) ? 2 : 0;
  for(unsigned y = 0; y < 168; y++) {
    /* The initial camera move starts mid-scan, one line earlier on the near plane. */
    unsigned near = (y+256-(tick == 0 || (tick == 1 && y < 146) ? 13 : 8)-shake)%256;
    unsigned far = (y+(tick == 0 || (tick == 1 && y < 147) ? 332 : tick <= 2 ? 338 : 344)-shake)%256;
    for(unsigned x = 0; x < 256; x++) {
      unsigned ink = near < 168 ? landscape_ink(coast->shore,islandsEast[near/8][x/8],x,near) : 0;
      unsigned color = ink ? islandColors[ink] :
          coastalSkyColors[landscape_ink(coast->sky,horizonEast[far/8][x/8],x,far)];
      color_pixel(screen[y][x],y ? color : 0);
    }
  }
}

static void draw_fall(uint8_t screen[][256][3], const SplashTiles *tiles,
                      const uint16_t *colors, int tick) {
  int top = tick < 17 ? 9*(tick-8)+3 : tick == 24 ? 91 : 84;
  for(int y = 0; y < 32; y++) {
    if(y+top <= 0) continue;
    unsigned row = 31-y, width = row < 16 ? 32 : 16;
    unsigned start = row < 16 ? row/8*4 : 8+(row-16)/8*2;
    for(unsigned x = 0; x < width; x++) {
      unsigned ink = tiles->falling[start+x/8][row%8][x%8];
      if(ink) color_pixel(screen[y+top][130-width/2+x],colors[ink]);
    }
  }
  if(tick >= 17)
    for(unsigned y = 0; y < 8; y++)
      for(unsigned x = 0; x < 16; x++)
        if(tiles->shadow[x/8][y][x%8]) {
          color_pixel(screen[y+131][112+x],0x18c6);
          color_pixel(screen[y+131][143-x],0x18c6);
        }
}

static unsigned spray_palette(unsigned tick) {
  if(tick >= 96) return 1;
  if(tick >= 65) return (3+(tick-65)/2)%4;
  if(tick >= 57) return 2;
  if(tick >= 54) return 1;
  if(tick >= 45) return 0;
  if(tick >= 37) return 3;
  return tick >= 34 ? 2 : 1;
}

static void draw_spray(uint8_t screen[][256][3], const SplashTiles *tiles, unsigned tick) {
  unsigned phase = tick >= 57 ? 3 : (tick-27)/10;
  const uint16_t *colors = sprayColors+4*spray_palette(tick);
  for(unsigned y = 0; y < 120; y++)
    for(unsigned x = 0; x < 40; x++) {
      unsigned tile = spray[phase][y/8][x/8];
      /* Two shared slots have been overwritten by the time the plume breaks. */
      if(!tile || tile == 256) continue;
      unsigned ink = tile == 258 ? 2 : tiles->debris[tile][y%8][x%8];
      if(ink) {
        color_pixel(screen[y+40][88+x],colors[ink]);
        color_pixel(screen[y+40][167-x],colors[ink]);
      }
    }
}

static bool damage_message(TextPage *page, unsigned fighter, unsigned damage, unsigned age) {
  NameBuffer storage;
  TextSpan name;
  if(!dialogue_insert(&name,&storage,0x8000|fighter) || name.size > 8) return false;
  unsigned column = 8+name.size, delay = name.size+1;
  if(age < name.size) name.size = age+1;
  if(!write_card_name(page,8,24,name)) return false;
  if(age < delay) return true;
  page->tiles[24][column++] = 0x241d; /* は */

  /* The damage occupies at least three columns, including leading spaces. */
  unsigned divisor = 1;
  while(damage/divisor >= 10) divisor *= 10;
  if(divisor < 100) column++, delay++;
  if(divisor < 10) column++, delay++;
  while(divisor && column < 24) {
    if(age < ++delay) return true;
    page->tiles[24][column++] = 0x2480+(damage/divisor)%10;
    divisor /= 10;
  }
  delay += 2;
  if(age < delay) return true;
  page->tiles[24][column] = 0x241c; /* の */
  delay += 2;
  if(age < delay) return true;
  /* ダメージをうけた！！ */
  static const uint8_t phrase[] = {0xc3,0x65,0x43,0xbf,0x30,6,12,19};
  unsigned count = 3*(age-delay+1);
  if(!write_card_name(page,8,26,(TextSpan){phrase,count < 8 ? count : 8})) return false;
  if(count >= 9) page->tiles[26][16] = 0x2551;
  if(count >= 10) page->tiles[26][17] = 0x2551;
  return true;
}

bool draw_splash(uint8_t screen[][256][3], const ChaseTiles *coast, const SplashTiles *tiles,
                 const TextFont *font, unsigned fighter, unsigned damage, unsigned tick) {
  if(tick >= SPLASH_FRAMES || fighter >= REV1_ENEMIES ||
     fighter_sprites[fighter].sheet != SHEET_KAIWAREMAN) return false;
  draw_coast(screen,coast,tick);
  if(tick >= 6 && tick <= 24)
    draw_fall(screen,tiles,fighter_colors[fighter_sprites[fighter].colors],tick);
  if(tick >= 27) draw_spray(screen,tiles,tick);
  TextPage page = {0};
  draw_text_box(&page,22,false);
  if(tick >= 106 && tick < 184 && !damage_message(&page,fighter,damage,tick-106)) return false;
  for(unsigned y = 168; y < 240; y++) {
    uint8_t row[256];
    draw_text_row(row,font,&page,y+8);
    for(unsigned x = 0; x < 256; x++) {
      unsigned palette = (page.tiles[y/8+1][x/8]>>10)&7;
      color_pixel(screen[y][x],row[x] ? text_colors[palette][row[x]] : text_colors[7][3]);
    }
  }
  if(tick >= 98) {
    Portrait face;
    if(!load_portrait(&face,fighter)) return false;
    for(unsigned y = 0; y < 32; y++)
      for(unsigned x = 0; x < 32; x++)
        color_pixel(screen[176+y][208+x],face.palette.colors[face.pixels[y][x]]);
  }
  return true;
}
