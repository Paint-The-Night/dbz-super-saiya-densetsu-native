#include "field_game.h"
#include "engine/ending.h"
#include "engine/graphics.h"
#include <string.h>
#include "ending_art.inc"

static void paint_strip(FieldScreen screen, int left, int top, unsigned width, unsigned height,
                        const char *pixels, const uint16_t *colors) {
  for(unsigned y = 0; y < height; y++, pixels += width+1) {
    for(unsigned x = 0; x < width; x++) {
      int dx = left+(int)x;
      if(dx >= 0 && dx < FIELD_WIDTH && pixels[x] != '.')
        color_pixel(screen[top+y][dx], colors[pixels[x]-'A']);
    }
  }
}

#define PAINT(name,x,y) paint_strip(screen, x, y, sizeof name[0]-1, sizeof name/sizeof name[0], \
                                    (const char *)name, name##Colors)

static unsigned bob(unsigned tick) {
  unsigned phase = (tick*2)&255;
  return phase < 128 ? ending_arc[phase] >> 6 : 0;
}

/* The distance remaining determines the speed. The low two bits of
 * the timer spread fractional steps across consecutive frames. */
static unsigned approach(unsigned start, unsigned distance, unsigned tick) {
  unsigned x = 0;
  for(unsigned t = start; t <= tick && x < distance; t++)
    x += (((distance-x)/4 + 1) + (t&3))/4;
  return x;
}

static void fly_home(FieldScreen screen, unsigned tick, uint8_t cast) {
  if(tick < 128 || tick >= 8144) return;
  int x = approach(128,112,tick);
  if(tick >= 8000) {
    for(unsigned t = 8000; t <= tick && x < 256; t++)
      x += ((x-112)/4 + 1 + (t&3))/4;
  }
  if(x >= 256) return;
  if(cast&HOME_GOKU) PAINT(lead,x-33,49+bob(tick+16)/2);
  if(cast&HOME_GOHAN) PAINT(wing,x-33,71+bob(tick));

  if(tick < 512 || tick >= 3072) return;
  unsigned pass = HOME_PICCOLO << (tick/512-1), age = tick%512;
  if(!(cast&pass)) return;
  if(!age || age > 177) return;
  int guest = approach(1,128,age);
  for(unsigned t = 112; t <= age && guest < 300; t++)
    guest += ((guest-128)/4 + 1 + (t&3))/4;
  if(guest >= 300) return;
  int y = 95+bob(tick);
  if(pass == HOME_PICCOLO) PAINT(piccolo,guest-34,y);
  if(pass == HOME_KRILLIN) PAINT(krillin,guest-28,y+6);
  if(pass == HOME_YAMCHA) PAINT(yamcha,guest-35,y);
  if(pass == HOME_TIEN) PAINT(tien,guest-35,y+2);
  if(pass == HOME_CHIAOTZU) PAINT(chiaotzu,guest-26,y+7);
}

static bool captions(const FieldGame *game, FieldScreen screen, unsigned tick) {
  static const uint16_t colors[][4] = {
    {0,0,0xc7f,0x7fff}, {0,0,0x7e8f,0x7fb7}, {0}, {0,0,0x3f3,0x288}
  };
  if(tick < 256 || tick >= 7680) return true;
  TextPage text = {0};
  if(tick < 3840) {
    if(!victory_caption(&text, tick)) return false;
  } else {
    CreditPage page;
    if(!draw_credits(page, (tick-3840)/256)) return false;
    for(unsigned i = 0; i < CREDIT_ROWS; i++)
      memcpy(&text.tiles[i+21][4], page[i], sizeof page[i]);
  }
  for(unsigned y = 160; y < 232; y++) {
    for(unsigned x = 32; x < 224; x++) {
      unsigned cell = text.tiles[y/8][x/8];
      unsigned tile = cell&255;
      if(tile <= 1) continue;
      unsigned ink = closingFont[tile][0][0] ?
        (unsigned)(closingFont[tile][y%8][x%8]-'0') : game->font.pixels[tile][y%8][x%8];
      color_pixel(screen[y][x], colors[(cell>>10)&3][ink]);
    }
  }
  return true;
}

bool render_ending(const FieldGame *game, FieldScreen screen) {
  memset(screen, 0, sizeof(FieldScreen));
  unsigned tick = game->endingTick;
  if(tick >= END_TITLE_TICK) {
    PAINT(endTitle,24,88);
    return true;
  }
  if(tick >= 8206) return true;
  unsigned extra = tick > 7936 ? tick-7936+1 : 0;
  for(unsigned y = 0; y < 126; y++)
    for(unsigned x = 29; x < 227; x++) {
      char near = coast[y][(x+2*tick+extra)%512];
      char far = horizon[y][(x+tick+extra)%512];
      unsigned color = near != '.' ? coastColors[near-'A'] :
                       far != '.' ? horizonColors[far-'A'] : 0x0fa8;
      color_pixel(screen[29+y][x], color);
    }
  fly_home(screen, tick, game->endingCast);
  for(unsigned y = 29; y < 155; y++) {
    memset(screen[y], 0, 24*3);
    memset(&screen[y][232], 0, 24*3);
  }
  PAINT(topRim,24,24);
  PAINT(lowerRim,24,155);
  PAINT(leftEdge,24,29);
  PAINT(rightEdge,227,29);
  /* The four corners overlap the transparent opening by three pixels. */
  static const char corners[6][7] = {"DDDDDO","DD.DDD","D....D","DD..LL","DDDLLO","ODDLOO"};
  for(unsigned row = 0; row < 6; row++)
    for(unsigned col = 0; col < 6; col++) {
      char ink = corners[row][col];
      if(ink != '.') color_pixel(screen[(row<3 ? 29 : 149)+row][(col<3 ? 29 : 221)+col],
                                 ink == 'D' ? 0x10 : ink == 'L' ? 0x67bf : 0x15f);
    }
  return captions(game, screen, tick);
}
