#include "field_game.h"
#include "engine/ending.h"
#include "engine/graphics.h"
#include <string.h>
#include "ending_art.inc"
#include "homecoming_art.inc"

static void paint_strip(FieldScreen screen, int left, int top, unsigned width, unsigned height,
                        const char *pixels, const uint16_t *colors) {
  for(unsigned y = 0; y < height; y++, pixels += width+1) {
    int dy = top+(int)y;
    if(dy < 0 || dy >= FIELD_HEIGHT) continue;
    for(unsigned x = 0; x < width; x++) {
      int dx = left+(int)x;
      if(dx >= 0 && dx < FIELD_WIDTH && pixels[x] != '.')
        color_pixel(screen[dy][dx], colors[pixels[x]-'A']);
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
  TextPage text = {0};
  if(tick >= HOMECOMING_TICK) {
    unsigned age = tick-HOMECOMING_TICK;
    if(age < 108) return true;
    EndingPassage passage = age < 864 ? ENDING_FAREWELL : age < 1780 ? ENDING_RIVALS : ENDING_PEACE;
    unsigned start = age < 864 ? 108 : age < 1780 ? 864 : 1780;
    if(!ending_caption(&text, passage, age-start)) return false;
  } else if(tick >= 8160) {
    if(!ending_caption(&text, ENDING_CHALLENGE, tick-8160)) return false;
  } else if(tick < 256 || tick >= 7680) return true;
  else if(tick < 3840) {
    if(!ending_caption(&text, ENDING_VICTORY, tick-256)) return false;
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

static void standoff(FieldScreen screen, unsigned tick, unsigned shift, uint8_t cast) {
  if(cast&HOME_GOKU) PAINT(hoverGoku,101-(int)shift,41+bob(tick+16)/2);
  if(cast&HOME_GOHAN) PAINT(hoverGohan,96-(int)shift,63+bob(tick));
  int y = 48+bob(tick+70)/2;
  if(tick >= 10368) PAINT(goldVegeta,251-(int)shift,y);
  else PAINT(hoverVegeta,251-(int)shift,y);
}

/* The star field wraps at the edge of the 256-pixel screen.
 * Each wrap advances the row deterministically until the original
 * random timing is available. */
static void star_field(FieldScreen screen, unsigned elapsed) {
  static const uint16_t colors[] = {0x7fff,0x7f64,0x7de4};
  static const struct { uint8_t x, y, speed, tile; } stars[] = {
    {154,177,4,3}, {132,203,3,2}, {255,32,2,1}, {137,27,1,0},
    {146,158,4,5}, {188,29,3,4}, {119,13,2,3}, {65,161,1,2},
    {138,63,4,1}, {244,232,3,0}, {239,78,2,5}, {130,100,4,3},
    {44,230,3,2}, {103,35,2,1}, {177,84,1,0}
  };
  for(unsigned i = 0; i < sizeof stars/sizeof *stars; i++) {
    unsigned distance = stars[i].x + elapsed*stars[i].speed/2;
    unsigned left = (distance+3)%256;
    unsigned top = (stars[i].y+4+97*(distance/256))%256;
    unsigned width = stars[i].tile < 3 ? 2 : 1;
    for(unsigned y = top; y < top+width; y++)
      for(unsigned x = left; x < left+width; x++)
        if(x >= 53 && x < 203 && y >= 29 && y < 147)
          color_pixel(screen[y][x], colors[stars[i].tile%3]);
  }
}

static void homecoming(FieldScreen screen, int age) {
  if(age >= 1638 && age < 1778) {
    PAINT(distantIsland,24,16);
    int top = 7+(age-1638)/4;
    unsigned clipped = top < 21 ? 21-top : 0;
    paint_strip(screen,64,top+(int)clipped,16,16-clipped,capsuleDistant[clipped],
                capsuleDistantColors);
    return;
  }
  bool earth = age >= 1778;
  if(age < 850 || earth) {
    int scroll = earth ? age-1883 : 664-age;
    if(scroll > 109) scroll = 109;
    if(scroll < (earth ? -3 : -28)) scroll = earth ? -3 : -28;
    for(int y = 29; y < 147; y++)
      for(int x = 0; x < 150; x++) {
        uint16_t ink = earth ? earthSkyColors[earthSky[y+scroll][x]-'A']
                             : namekSkyColors[namekSky[y+scroll][x]-'A'];
        color_pixel(screen[y][53+x], ink);
      }
    if(age < 364 || age >= 2339) PAINT(capsuleParked,88,65);
    else {
      if(scroll >= 85) PAINT(landingShadow,95,(earth ? 232 : 231)-scroll);
      if(age < 588 || age >= 1891) {
        PAINT(capsuleLift,96,earth && age < 2000 ? 67 : 65);
      } else if(age < 620 || age >= 1859) {
        PAINT(capsuleGear,96,earth ? age-1814 : 65);
      } else {
        int rise = earth ? 1879-age : 2*(age-693);
        if(rise < 0) rise = 0;
        if(rise < 100) PAINT(capsuleFlight,96,65-rise);
      }
    }
  } else {
    star_field(screen, age-850);
    PAINT(capsuleFlight,96,65);
  }
  for(int y = 0; y < 24; y++) memset(screen[y],0,sizeof screen[y]);
  for(int y = 152; y < 160; y++) memset(screen[y],0,sizeof screen[y]);
  PAINT(shipFrame,48,24);
}

bool render_ending(const FieldGame *game, FieldScreen screen) {
  memset(screen, 0, sizeof(FieldScreen));
  unsigned tick = game->endingTick;
  if(tick >= ending_duration(game->endingCast)) {
    PAINT(endTitle,24,88);
    return true;
  }
  if(tick >= HOMECOMING_TICK) {
    unsigned age = tick-HOMECOMING_TICK;
    if(age >= 2805) return true;
    homecoming(screen, age);
    return captions(game, screen, tick);
  }
  bool challenge = (game->endingCast&VEGETA_CHALLENGE) && tick >= STANDOFF_TICK;
  if(!challenge && tick >= 8206) return true;
  unsigned shift = tick > 8062 ? (tick-8062)/2 : 0;
  if(shift > 48) shift = 48;
  unsigned extra = tick > 7936 ? tick-7936+1 : 0;
  unsigned foreground = challenge ? 126+shift : 2*tick+extra;
  unsigned background = challenge ? 319+shift : tick+extra;
  for(unsigned y = 0; y < 126; y++)
    for(unsigned x = 29; x < 227; x++) {
      char near = coast[y][(x+foreground)%512];
      char far = horizon[y][(x+background)%512];
      unsigned color = near != '.' ? coastColors[near-'A'] :
                       far != '.' ? horizonColors[far-'A'] : 0x0fa8;
      color_pixel(screen[29+y][x], color);
    }
  if(challenge) standoff(screen, tick, shift, game->endingCast);
  else fly_home(screen, tick, game->endingCast);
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
