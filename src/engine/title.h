#ifndef ENGINE_TITLE_H
#define ENGINE_TITLE_H
#include <stdbool.h>
#include <stdint.h>

extern const uint16_t titleDim[16], titleBright[16], titleSubtitleColors[13], titleSpriteColors[16];
extern const char titleLogo[109][200], titleSubtitle[40][161], titleBalls[16][161];
extern const char titleShine[32][8][9], titleFont[256][8][9];

enum { TITLE_CREDIT_WIDTH = 22, TITLE_PROMPT_WIDTH = 11 };
typedef struct {
  uint8_t credits[3][TITLE_CREDIT_WIDTH];
  uint8_t prompt[TITLE_PROMPT_WIDTH];
} TitleText;

enum { TITLE_OPTIONS = 22, TITLE_REVEAL = 16 };
extern const uint16_t title_menu_colors[19];
void title_options(uint8_t tiles[TITLE_OPTIONS]);
bool title_text(TitleText *text);
#endif
