#include "ending.h"
#include "names.h"
#include "random.h"
#include "growth.h"
#include "roster.h"
#include <string.h>

/* $02:D9D9 maps alternate battle records to the same title animation. */
const uint8_t defeat_opponents[DEFEAT_OPPONENTS] = {
  F_FRIEZA1, F_FRIEZA2, F_FRIEZA3, F_FRIEZA4,
  F_FRIEZA99, F_FRIEZA100, F_FRIEZA104, F_VEGETA75
};
const uint8_t defeat_scenes[DEFEAT_OPPONENTS] = {2,3,4,5,2,4,5,1};
const uint8_t defeat_cast[DEFEAT_SCENES] = {
  F_VEGETA, F_VEGETA75, F_FRIEZA1, F_FRIEZA2, F_FRIEZA3, F_FRIEZA4
};

uint8_t namek_defeat_scene(uint8_t enemy) {
  for(unsigned i = 0; i < DEFEAT_OPPONENTS; i++)
    if(enemy == defeat_opponents[i]) return defeat_scenes[i];
  return 2; /* First-form Frieza. */
}

typedef struct {
  unsigned page, x, y;
  enum { SMALL, LARGE } size;
  const char *text;
} CreditLine;
#include "ending_text.inc"

size_t encode_ending(uint8_t *out, size_t capacity, EndingPassage passage) {
  if(!out || (unsigned)passage >= ENDING_PASSAGES) return 0;
  size_t used = 0;
  const char *line = passages[passage];
  while(*line) {
    const char *end = strchr(line, '\n');
    char buffer[3*CREDIT_COLUMNS+1];
    if(!end || (size_t)(end-line) >= sizeof buffer) return 0;
    if(end != line) {
      memcpy(buffer, line, end-line);
      buffer[end-line] = 0;
      TextSpan text;
      if(!encode_name(&text, out+used, capacity-used, buffer) || text.size > CREDIT_COLUMNS) return 0;
      for(size_t i = 0; i < text.size; i++)
        if(out[used+i] == 0xfc) out[used+i] = 0x8a;
      used += text.size;
    }
    if(used == capacity) return 0;
    out[used++] = 0xff;
    line = end+1;
  }
  if(used == capacity) return 0;
  out[used++] = 0;
  return used;
}

const uint8_t closing_roles[8] = {
  HOME_GOKU, HOME_GOHAN, HOME_PICCOLO, HOME_KRILLIN,
  HOME_TIEN, HOME_YAMCHA, HOME_CHIAOTZU, VEGETA_CHALLENGE
};

/* $00:96A9 withdraws Vegeta unless the active Goku finished in form 59. */
uint8_t select_ending_cast(Hero heroes[ALLY_SLOTS]) {
  bool transformed = false;
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    if(hero_available(&heroes[i]) && heroes[i].path == PATH_GOKU) {
      transformed = heroes[i].type == F_GOKU59;
      break;
    }
  }
  uint8_t cast = 0;
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    Hero *hero = &heroes[i];
    if(!hero_available(hero) || hero->path > PATH_VEGETA) continue;
    if(hero->path == PATH_VEGETA && !transformed) hero->withdrawn = true;
    else cast |= closing_roles[hero->path];
  }
  return cast;
}

/* $00:B243 alternates Vegeta's ordinary and all-white palettes. */
ChallengerColors challenger_colors(unsigned tick) {
  if(tick < 10304) return CHALLENGER_NORMAL;
  if(tick < 10400) return tick%4 < 2 ? CHALLENGER_NORMAL : CHALLENGER_FLASH;
  return CHALLENGER_GOLD;
}

/* $00:BB72 hides the sprites, then increases the block size every
 * four frames until the battle takes over. Zero means no transition. */
unsigned ending_mosaic(unsigned tick, uint8_t cast) {
  if(!(cast&VEGETA_CHALLENGE) || tick < 11168 || tick >= VEGETA_DUEL_TICK) return 0;
  return 1+(tick-11168+1)/4;
}

static unsigned scene_light(unsigned age, unsigned length) {
  if(age < 15) return age;
  unsigned left = length-age;
  if(left <= 16) return left == 1 ? 1 : left-2;
  return 15;
}

/* $00:BAF9 fades each homecoming shot separately. The portable player
 * counts displayed frames, excluding the cartridge's transfer waits. */
unsigned ending_light(unsigned tick, uint8_t cast) {
  unsigned end = ending_duration(cast);
  if(tick >= end) return 15;
  if(tick >= end-END_SIGN_FRAMES) {
    unsigned remaining = end-tick;
    return remaining > 75 ? 0 : 15-(remaining+4)/5;
  }
  if(tick < 15) return tick;
  if(!(cast&VEGETA_CHALLENGE)) return tick < 8192 ? 15 : 8206-tick;
  if(tick < HOMECOMING_TICK) return 15;
  unsigned age = tick-HOMECOMING_TICK;
  if(age < SPACE_FLIGHT_START) return scene_light(age,SPACE_FLIGHT_START);
  if(age < SPACE_FLIGHT_END)
    return scene_light(age-SPACE_FLIGHT_START+1,SPACE_FLIGHT_END-SPACE_FLIGHT_START+1);
  if(age < EARTH_ARRIVAL)
    return scene_light(age-SPACE_FLIGHT_END+1,EARTH_ARRIVAL-SPACE_FLIGHT_END+1);
  if(age < EARTH_ARRIVAL+15) return age-EARTH_ARRIVAL+1;
  return age < 2790 ? 15 : 2804-age;
}

/* $00:B42D and $00:A898 visit slots backwards. A horizontal wrap
 * consumes one draw, so changing this order changes the next row. */
void seed_stars(StarField *stars, uint16_t seed) {
  stars->seed = seed;
  for(unsigned i = FLIGHT_STARS; i-- > 0;) {
    stars->y[i] = next_random(&stars->seed);
    stars->x[i] = next_random(&stars->seed);
  }
}

void move_stars(StarField *stars, unsigned tick) {
  for(unsigned i = FLIGHT_STARS; i-- > 0;) {
    unsigned speed = 2*(1+i%4);
    if(tick >= 256) speed *= 8;
    unsigned x = stars->x[i]+(speed+tick%4)/4;
    stars->x[i] = (uint8_t)x;
    if(x >= 256) stars->y[i] = next_random(&stars->seed);
  }
}

static unsigned letter(char c, bool large) {
  if(c >= 'A' && c <= 'Z') {
    if(large) return (c <= 'P' ? 0x490 : 0x4a0) + c-'A';
    return (c <= 'F' ? 0xda : 0xe4) + c-'A';
  }
  if(large) {
    const char *marks = "-.*/";
    const char *mark = strchr(marks, c);
    return mark ? 0x4bc + (unsigned)(mark-marks) : 0;
  }
  if(c >= '0' && c <= '9') return 0x80 + c-'0';
  switch(c) {
    case '~': return 0xccb;
    case '@': return 0xfe; /* Copyright symbol. */
    case '/': return 0xff;
    case '.': return 0x42;
    default: return 0;
  }
}

bool draw_credits(CreditPage tiles, unsigned page) {
  if(!tiles || page >= CREDIT_PAGES) return false;
  for(unsigned y = 0; y < CREDIT_ROWS; y++)
    for(unsigned x = 0; x < CREDIT_COLUMNS; x++) tiles[y][x] = 1;
  for(unsigned i = 0; i < sizeof staff / sizeof *staff; i++) {
    const CreditLine *line = &staff[i];
    if(line->page != page) continue;
    bool large = line->size == LARGE;
    if(line->y + large >= CREDIT_ROWS) return false;
    unsigned x = line->x;
    for(const char *p = line->text; *p; p++, x++) {
      if(x >= CREDIT_COLUMNS) return false;
      if(*p == ' ') continue;
      if(large && *p == ',') {
        tiles[line->y+1][x] = 0x4cc;
        continue;
      }
      unsigned tile = letter(*p, large);
      if(!tile) return false;
      tiles[line->y][x] = tile;
      if(large && *p != '-') tiles[line->y+1][x] = tile+16;
    }
  }
  return true;
}

/* One character every eight ticks. A second line break holds the
 * finished page for 128 ticks before the next passage starts. */
bool ending_caption(TextPage *page, EndingPassage passage, unsigned elapsed) {
  uint8_t bytes[384];
  size_t n = encode_ending(bytes, sizeof bytes-1, passage);
  if(!page || !n) return false;
  memset(page, 0, sizeof *page);
  size_t start = 0;
  for(size_t i = 0; i < n; i++) {
    if(bytes[i] != 255 || (bytes[i+1] && bytes[i+1] != 255)) continue;
    unsigned hold = 8*(unsigned)(i-start)+128;
    if(elapsed < hold) {
      size_t count = elapsed/8+1;
      if(count > i-start) count = i-start;
      if(count && bytes[start+count-1] == 255) count--;
      bytes[start+count] = bytes[start+count+1] = 255;
      TextMessage message = {{bytes+start,count+2},4,21,false};
      size_t offset = 0;
      if(layout_text(page, message, &offset, NULL) != TEXT_FINISHED) return false;
      for(unsigned y = 20; y < 29; y++)
        for(unsigned x = 4; x < 28; x++) page->tiles[y][x] &= 255;
      return true;
    }
    elapsed -= hold;
    if(!bytes[i+1]) return true;
    i++;
    start = i+1;
    if(elapsed < 8) return true;
    elapsed -= 8;
  }
  return true;
}

const uint8_t ending_arc[128] = {
  0, 6, 13, 19, 25, 31, 37, 44, 50, 56, 62, 68, 74, 80, 86, 92,
  98, 103, 109, 115, 120, 126, 131, 136, 142, 147, 152, 157, 162, 167, 171, 176,
  180, 185, 189, 193, 197, 201, 205, 208, 212, 215, 219, 222, 225, 228, 231, 233,
  236, 238, 240, 242, 244, 246, 247, 249, 250, 251, 252, 253, 254, 254, 255, 255,
  255, 255, 255, 254, 254, 253, 252, 251, 250, 249, 247, 246, 244, 242, 240, 238,
  236, 233, 231, 228, 225, 222, 219, 215, 212, 208, 205, 201, 197, 193, 189, 185,
  180, 176, 171, 167, 162, 157, 152, 147, 142, 136, 131, 126, 120, 115, 109, 103,
  98, 92, 86, 80, 74, 68, 62, 56, 50, 44, 37, 31, 25, 19, 13, 6,
};
