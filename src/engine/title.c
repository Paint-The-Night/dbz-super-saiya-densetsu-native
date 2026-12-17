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

bool title_text(TitleText *text) {
  if(!text) return false;
  *text = (TitleText){0};
  return encode(text->credits[0],TITLE_CREDIT_WIDTH,"@ BIRD STUDIO/SHUEISHA") &&
         encode(text->credits[1],TITLE_CREDIT_WIDTH,"FUJI TV.TOEI ANIMATION") &&
         encode(text->credits[2],17,"    @ BANDAI 1992") &&
         encode(text->prompt,TITLE_PROMPT_WIDTH,"PUSH START!!");
}
