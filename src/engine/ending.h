#ifndef ENGINE_ENDING_H
#define ENGINE_ENDING_H
#include "text.h"
#include "progression.h"

enum {
  HOME_GOKU = 1, HOME_GOHAN = 2, HOME_PICCOLO = 4, HOME_KRILLIN = 8,
  HOME_YAMCHA = 16, HOME_TIEN = 32, HOME_CHIAOTZU = 64, VEGETA_CHALLENGE = 128
};
enum { DEFEAT_OPPONENTS = 8, DEFEAT_SCENES = 6 };
extern const uint8_t defeat_opponents[DEFEAT_OPPONENTS];
extern const uint8_t defeat_scenes[DEFEAT_OPPONENTS];
extern const uint8_t defeat_cast[DEFEAT_SCENES];
uint8_t namek_defeat_scene(uint8_t enemy);

extern const uint8_t closing_roles[8];
uint8_t select_ending_cast(Hero heroes[ALLY_SLOTS]);

typedef enum {
  ENDING_VICTORY, ENDING_CHALLENGE, ENDING_FAREWELL, ENDING_RIVALS, ENDING_PEACE,
  ENDING_PASSAGES
} EndingPassage;

enum {
  STANDOFF_TICK = 8000, END_SIGN_FRAMES = 80 + 16*5,
  END_TITLE_TICK = 8207 + END_SIGN_FRAMES,
  VEGETA_DUEL_TICK = 11229, HOMECOMING_TICK = 11230,
  EARTH_ARRIVAL = 1778,
  RETURN_TITLE_TICK = HOMECOMING_TICK + 2805 + END_SIGN_FRAMES
};

static inline unsigned ending_duration(uint8_t cast) {
  return cast&VEGETA_CHALLENGE ? RETURN_TITLE_TICK : END_TITLE_TICK;
}
typedef enum { CHALLENGER_NORMAL, CHALLENGER_FLASH, CHALLENGER_GOLD } ChallengerColors;
ChallengerColors challenger_colors(unsigned tick);
unsigned ending_light(unsigned tick, uint8_t cast);
unsigned ending_mosaic(unsigned tick, uint8_t cast);

/* The ship crosses the star field at the ordinary speed, even after
 * 256 ticks. Game over uses the full timer to accelerate the stars. */
enum { FLIGHT_STARS = 16, SPACE_FLIGHT_END = 1638,
       SPACE_FLIGHT_START = SPACE_FLIGHT_END-768 };
typedef struct {
  uint8_t x[FLIGHT_STARS], y[FLIGHT_STARS];
  uint16_t seed;
} StarField;
void seed_stars(StarField *stars, uint16_t seed);
void move_stars(StarField *stars, unsigned tick);

enum { CREDIT_PAGES = 15, CREDIT_ROWS = 8, CREDIT_COLUMNS = 24 };
typedef uint16_t CreditPage[CREDIT_ROWS][CREDIT_COLUMNS];
size_t encode_ending(uint8_t *out, size_t capacity, EndingPassage passage);
bool draw_credits(CreditPage tiles, unsigned page);
extern const uint8_t ending_arc[128];
bool ending_caption(TextPage *page, EndingPassage passage, unsigned elapsed);
#endif
