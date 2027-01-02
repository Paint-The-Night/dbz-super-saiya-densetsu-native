#include "field_game.h"
#include "engine/ending.h"
#include "engine/impact.h"
#include "engine/title.h"
#include "engine/graphics.h"
#include <string.h>
#include "ending_art.inc"
#include "end_sign.inc"
#include "homecoming_art.inc"

#include "field_strip.h"

static unsigned bob(unsigned tick) {
  unsigned phase = (tick*2)&255;
  return phase < 128 ? flight_arc[phase] >> 6 : 0;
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
      unsigned ink = tile >= 0x90 ? (unsigned)(titleFont[tile][y%8][x%8]-'0') :
        tile == 0x8a ? (unsigned)(creditGlyph[y%8][x%8]-'0') : game->font.pixels[tile][y%8][x%8];
      color_pixel(screen[y][x], colors[(cell>>10)&3][ink]);
    }
  }
  return true;
}

static void standoff(FieldScreen screen, unsigned tick, unsigned shift, uint8_t cast) {
  if(cast&HOME_GOKU) PAINT(hoverGoku,101-(int)shift,41+bob(tick+16)/2);
  if(cast&HOME_GOHAN) PAINT(hoverGohan,96-(int)shift,63+bob(tick));
  ChallengerColors colors = challenger_colors(tick);
  int x = 251-(int)shift;
  int y = 48+bob(tick+70+(colors == CHALLENGER_FLASH ? 4 : colors == CHALLENGER_GOLD ? 2 : 0))/2;
  if(colors == CHALLENGER_GOLD) PAINT(goldVegeta,x,y);
  else if(colors == CHALLENGER_FLASH) {
    uint16_t white[sizeof hoverVegetaColors/sizeof *hoverVegetaColors];
    for(unsigned i = 0; i < sizeof white/sizeof *white; i++) white[i] = 0x7fff;
    paint_strip(screen,x,y,sizeof hoverVegeta[0]-1,sizeof hoverVegeta/sizeof hoverVegeta[0],
                (const char *)hoverVegeta,white);
  } else PAINT(hoverVegeta,x,y);
}

static void homecoming(FieldScreen screen, int age, const StarField *stars) {
  if(age >= SPACE_FLIGHT_END && age < EARTH_ARRIVAL) {
    PAINT(distantIsland,24,16);
    int top = 7+(age-SPACE_FLIGHT_END)/4;
    unsigned clipped = top < 21 ? 21-top : 0;
    paint_strip(screen,64,top+(int)clipped,16,16-clipped,capsuleDistant[clipped],
                capsuleDistantColors);
    return;
  }
  bool earth = age >= EARTH_ARRIVAL;
  if(age < SPACE_FLIGHT_START || earth) {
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
    paint_stars(screen,stars);
    for(unsigned y = 0; y < FIELD_HEIGHT; y++) {
      if(y < 29 || y >= 147) memset(screen[y],0,sizeof screen[y]);
      else {
        memset(screen[y],0,53*3);
        memset(screen[y]+203,0,(FIELD_WIDTH-203)*3);
      }
    }
    PAINT(capsuleFlight,96,65);
  }
  for(int y = 0; y < 24; y++) memset(screen[y],0,sizeof screen[y]);
  for(int y = 152; y < 160; y++) memset(screen[y],0,sizeof screen[y]);
  PAINT(shipFrame,48,24);
}

bool render_ending(const FieldGame *game, FieldScreen screen) {
  memset(screen, 0, sizeof(FieldScreen));
  unsigned tick = game->endingTick;
  if(tick >= ending_duration(game->endingCast)-END_SIGN_FRAMES) {
    /* Each letter consists of eight-pixel cells. The inset crosses
     * the middle four rows, leaving the gaps between letters clear. */
    for(unsigned y = 0; y < 64; y++)
      for(unsigned x = 0; x < 216; x++) {
        char cell = endLayout[y/8][x/8];
        if(cell != ' ') color_pixel(screen[88+y][24+x],endTitleColors[cell == '+' ? 13 : 11]);
      }
    paint_strip(screen,96,104,88,32,(const char *)endInset,endTitleColors);
    return true;
  }
  if(tick >= HOMECOMING_TICK) {
    unsigned age = tick-HOMECOMING_TICK;
    if(age >= 2805) return true;
    homecoming(screen, age, &game->stars);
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
  if(ending_mosaic(tick,game->endingCast)) return captions(game,screen,tick);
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
