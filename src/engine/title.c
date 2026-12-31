#include "title.h"
#include "title_art.inc"
#include <stddef.h>

/* The title font has a copyright mark, a centered dot and a single
 * double-exclamation tile. Spaces leave the underlying layer visible. */
static bool encode(uint8_t *out, size_t width, const char *line) {
  for(size_t i = 0; i < width; i++) {
    unsigned c = (unsigned char)*line++;
    if(c >= 'A' && c <= 'F') out[i] = 0xda+c-'A';
    else if(c >= 'G' && c <= 'Z') out[i] = 0xea+c-'G';
    else if(c >= '0' && c <= '9') out[i] = 0x80+c-'0';
    else if(c == ' ') out[i] = 0;
    else if(c == '/') out[i] = 0xff;
    else if(c == '.') out[i] = 0x8b;
    else if(c == '@') out[i] = 0xfe;
    else if(c == '!' && *line++ == '!') out[i] = 0x3f;
    else return false;
  }
  return !*line;
}

/* $00:AAE1 uses the two-row alphabet. Each bottom tile is 16
 * positions beyond the corresponding top tile, except for spaces. */
void title_options(uint8_t tiles[TITLE_OPTIONS]) {
  static const char options[] = "GAME START    CONTINUE";
  for(unsigned i = 0; i < TITLE_OPTIONS; i++) {
    char c = options[i];
    tiles[i] = c == ' ' ? 1 : (c <= 'P' ? 0x90 : 0xa0)+c-'A';
  }
}

/* $00:AFE1 loads colors starting at index 1. The title menu uses
 * palette one for the lettering and palette four for the arrow. */
const uint16_t title_menu_colors[19] = {
  0,0x0c7f,0x7fff,0x7c00, 0,0x7e8f,0x7fb7,0x7c00,
  0x67bf,0x015f,0x0010,0x7c00, 0,0x03f3,0x0288,0x4786, 0,0x10bf,0x079f
};

bool title_text(TitleText *text) {
  if(!text) return false;
  *text = (TitleText){0};
  return encode(text->credits[0],TITLE_CREDIT_WIDTH,"@ BIRD STUDIO/SHUEISHA") &&
         encode(text->credits[1],TITLE_CREDIT_WIDTH,"FUJI TV.TOEI ANIMATION") &&
         encode(text->credits[2],17,"    @ BANDAI 1992") &&
         encode(text->prompt,TITLE_PROMPT_WIDTH,"PUSH START!!");
}
