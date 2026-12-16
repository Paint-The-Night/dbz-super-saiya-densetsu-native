#include "dialogue_assets.h"
#include "engine/battle_screen.h"
#include "rom.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Stack the pages, keeping horizontal placement and one tile of
 * padding above and below each page. */
static unsigned print_page(FILE *file, const TextFont *font, const TextPage *page,
                           PortraitPlacement at,
                           const Portrait *face) {
  unsigned first = TEXT_ROWS, last = 0;
  for(unsigned y = 0; y < TEXT_ROWS; y++) {
    for(unsigned x = 0; x < TEXT_COLUMNS; x++) {
      if(!page->tiles[y][x]) continue;
      if(y < first) first = y;
      last = y;
    }
  }
  if(face) {
    unsigned bottom = (at.y+PORTRAIT_SIZE-1)/8;
    if(at.y/8 < first) first = at.y/8;
    if(bottom > last) last = bottom;
  }
  if(first == TEXT_ROWS) return 0;
  unsigned height = (last-first+3)*8;
  if(!file) return height;
  for(unsigned y = 0; y < height; y++) {
    uint8_t pixels[256], rgb[256*3];
    unsigned line = first*8+y-8;
    draw_text_row(pixels, font, page, line);
    for(unsigned x = 0; x < 256; x++) {
      unsigned index = pixels[x] ? pixels[x] : 1;
      unsigned color = text_colors[1][index];
      if(face && line-at.y < PORTRAIT_SIZE && x-at.x < PORTRAIT_SIZE) {
        unsigned ink = face->pixels[line-at.y][x-at.x];
        if(ink) color = face->palette.colors[ink];
      }
      for(unsigned c = 0; c < 3; c++) {
        unsigned value = (color >> (5*c)) & 31;
        rgb[3*x+c] = (value << 3) | (value >> 2);
      }
    }
    if(fwrite(rgb, 1, sizeof rgb, file) != sizeof rgb) return 0;
  }
  return height;
}

static unsigned preview(FILE *file, const uint8_t *rom, const TextFont *font, unsigned script,
                        unsigned token) {
  DialogueCursor cursor = {.script=script};
  static const uint8_t placeholder[] = {0x7d,0x7d};
  TextSpan insert[6];
  for(unsigned i = 0; i < 6; i++) insert[i] = (TextSpan){placeholder,sizeof placeholder};
  CardNames cards;
  if((token & 0xf000) == 0x4000 && (token & 127) < SUPPORT_TYPES) {
    if(!encode_card_names(&cards)) return 0;
    insert[5] = cards.names[token & 127];
  } else if(token && (!rom || !dialogue_insert(&insert[5], rom, token))) return 0;
  unsigned height = 0;
  while(!cursor.ended) {
    DialogueCue cue;
    if(!next_dialogue_cue(&cue, &cursor)) return 0;
    if(cue.kind != DIALOGUE_TEXT) continue;
    MessageBuffer encoded;
    TextMessage message;
    if(!dialogue_message(&message, &cue, cursor.bank, &encoded)) return 0;
    size_t offset = 0;
    TextStatus status;
    do {
      TextPage page;
      status = layout_text(&page, message, &offset, insert);
      if(status == TEXT_INVALID) return 0;
      PortraitPlacement at = place_portrait(&page, message.pairedPortrait, 0, false);
      Portrait face;
      if(page.portrait && !load_portrait(&face, at.speaker)) return 0;
      unsigned rows = print_page(file, font, &page, at,
                                 page.portrait ? &face : NULL);
      if(!rows && file && ferror(file)) return 0;
      height += rows;
    } while(status == TEXT_NEXT_PAGE);
  }
  return height;
}

int main(int argc, char **argv) {
  char *end = NULL;
  unsigned long script = (argc == 4 || argc == 5) ? strtoul(argv[2], &end, 10) : FIELD_SCRIPTS;
  if(script >= FIELD_SCRIPTS || !end || end == argv[2] || *end) {
    fprintf(stderr, "Usage: dbz-dialogue --script|rev1.sfc script-number output.ppm [first-insert-hex]\n");
    return 1;
  }
  unsigned long token = argc == 5 ? strtoul(argv[4], &end, 16) : 0;
  if(argc == 5 && (!token || token > 65535 || *end)) return 1;
  size_t size;
  bool standalone = !strcmp(argv[1], "--script");
  uint8_t *rom = standalone ? NULL : dbz_read_rom(argv[1], &size);
  TextFont font;
  unsigned height = (standalone || rom) && load_text_font(&font) ? preview(NULL, rom, &font, script, token) : 0;
  FILE *out = height ? fopen(argv[3], "wbx") : NULL;
  bool ok = out && fprintf(out, "P6\n256 %u\n255\n", height) > 0 &&
            preview(out, rom, &font, script, token) == height;
  if(out && fclose(out)) ok = false;
  if(!height) fprintf(stderr, "No text pages decoded. Check the script and insert. Other name tables require Rev 1.\n");
  else if(!ok) fprintf(stderr, "Cannot write new file %s\n", argv[3]);
  free(rom);
  return ok ? 0 : 1;
}
