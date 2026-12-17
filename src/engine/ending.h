#ifndef ENGINE_ENDING_H
#define ENGINE_ENDING_H
#include "text.h"
#include "progression.h"

enum {
  HOME_GOKU = 1, HOME_GOHAN = 2, HOME_PICCOLO = 4, HOME_KRILLIN = 8,
  HOME_YAMCHA = 16, HOME_TIEN = 32, HOME_CHIAOTZU = 64, VEGETA_CHALLENGE = 128
};
extern const uint8_t closing_roles[8];
uint8_t select_ending_cast(Hero heroes[ALLY_SLOTS]);

typedef enum {
  ENDING_VICTORY, ENDING_CHALLENGE, ENDING_FAREWELL, ENDING_RIVALS, ENDING_PEACE,
  ENDING_PASSAGES
} EndingPassage;

enum { END_TITLE_TICK = 8300 };
enum { CREDIT_PAGES = 15, CREDIT_ROWS = 8, CREDIT_COLUMNS = 24 };
typedef uint16_t CreditPage[CREDIT_ROWS][CREDIT_COLUMNS];
size_t encode_ending(uint8_t *out, size_t capacity, EndingPassage passage);
bool draw_credits(CreditPage tiles, unsigned page);
extern const uint8_t ending_arc[128];
bool victory_caption(TextPage *page, unsigned tick);
#endif
