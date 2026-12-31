#include "text.h"

TextSpan amount_text(uint8_t digits[8], uint32_t amount) {
  /* The ROM stores the millions as a binary count, then reads its two
   * nibbles as glyphs. Preserve that behavior above 9,999,999. */
  amount &= 0xffffff;
  for(unsigned i = 8; i > 2; i--) {
    digits[i-1] = 0x80+amount%10;
    amount /= 10;
  }
  digits[1] = 0x80+(amount&15);
  digits[0] = 0x80+(amount>>4);
  unsigned first = 0;
  while(first < 7 && digits[first] == 0x80) first++;
  return (TextSpan){digits+first,8-first};
}

static bool put_glyph(TextPage *page, unsigned x, unsigned y, unsigned code, bool inserted) {
  if(x >= TEXT_COLUMNS || y >= TEXT_ROWS) return false;
  if(!inserted && code >= 0xc8 && code <= 0xcc) {
    static const uint16_t symbols[] = {0x250c,0x250d,0x250e,0x2550,0x2551};
    page->tiles[y][x] = symbols[code-0xc8];
    return true;
  }
  if(!inserted && code == 0xfc) {
    page->tiles[y][x] = 0x2532;
    return true;
  }
  /* Voiced kana use a separate mark on the preceding tile row. */
  if(code >= 0xa0 && code < (inserted ? 0xe8u : 0xe0u)) {
    if(!y) return false;
    page->tiles[y-1][x] = code < 0xd2 ? 0x2440 : 0x2441;
    if(code < 0xb9) code -= 0x97;
    else if(code < 0xd2) code -= 0x70;
    else if(code < 0xd7) code -= 0xb5;
    else code -= 0x7a;
  }
  page->tiles[y][x] = 0x2400 + code;
  return true;
}

/* Both printers consume an end command. The ordinary printer reads
 * three glyphs per accelerated frame, the insert printer reads two.
 * Spaces advance the cursor without using a glyph slot. */
typedef struct {
  unsigned frame, used, fast, speed;
} Printer;

static void next_frame(Printer *printer) {
  unsigned delay = printer->speed > 2 ? 2*(printer->speed-2) : 1;
  if(printer->frame >= printer->fast) delay = 1;
  else if(delay > printer->fast-printer->frame) delay = printer->fast-printer->frame;
  printer->frame += delay;
  printer->used = 0;
}

static void consume(Printer *printer, unsigned rate) {
  unsigned budget = rate;
  if(printer->frame < printer->fast && printer->speed)
    budget = printer->speed == 1 && rate == 3 ? 2 : 1;
  if(++printer->used == budget) next_frame(printer);
}

static TextStatus print_page(TextPage *page, TextMessage message, size_t *offset,
                             const TextSpan substitutions[6], Printer *printer, unsigned tick) {
  if(!page || !offset || !message.source.data || message.column >= TEXT_COLUMNS ||
     message.row >= TEXT_ROWS) return TEXT_INVALID;
  size_t start = *offset;
  unsigned x = message.column, y = message.row;
  const uint8_t *data = message.source.data;
  size_t size = message.source.size;
  size_t pos = *offset;
  while(pos < size) {
    unsigned code = data[pos++];
    if(code == 0xff || code == 0xfe || code == 0xfd) {
      if(code != 0xfd && pos >= size) return TEXT_INVALID;
      if(code == 0xff && data[pos] != 0xff) {
        next_frame(printer);
        x = message.column;
        y += 2;
        if(y >= TEXT_ROWS) return TEXT_INVALID;
        continue;
      }
      if(code != 0xfd) pos++;
      page->promptColumn = x;
      page->promptRow = y;
      *offset = pos;
      next_frame(printer);
      return code == 0xfe ? TEXT_NEXT_PAGE : code == 0xfd ? TEXT_PROMPT : TEXT_FINISHED;
    }
    if(code == 0xf4) {
      if(size-pos < (message.pairedPortrait ? 2u : 1u)) return TEXT_INVALID;
      if(printer->frame <= tick) {
        page->portrait = true;
        page->speaker = data[pos];
        if(message.pairedPortrait) page->side = data[pos+1];
      }
      pos += message.pairedPortrait ? 2 : 1;
      next_frame(printer);
    } else if(code >= 0xf6 && code <= 0xfb) {
      if(!substitutions) return TEXT_INVALID;
      TextSpan insert = substitutions[code-0xf6];
      if(!insert.data || insert.size > TEXT_COLUMNS-x) return TEXT_INVALID;
      /* A leading name is already selected at the first visible frame. */
      if(pos != start+1) next_frame(printer);
      for(size_t i = 0; i < insert.size; i++) {
        if(printer->frame <= tick && !put_glyph(page,x,y,insert.data[i],true)) return TEXT_INVALID;
        x++;
        consume(printer,2);
      }
      next_frame(printer);
    } else if(code == 1) {
      if(x == TEXT_COLUMNS) return TEXT_INVALID;
      x++;
    } else {
      if(code >= 0xe0 && code < 0xe8) return TEXT_INVALID;
      if(x >= TEXT_COLUMNS || (printer->frame <= tick && !put_glyph(page,x,y,code,false)))
        return TEXT_INVALID;
      x++;
      consume(printer,3);
    }
  }
  return TEXT_INVALID;
}

TextStatus layout_text(TextPage *page, TextMessage message, size_t *offset,
                       const TextSpan substitutions[6]) {
  if(!page) return TEXT_INVALID;
  TextPage next = {0};
  Printer printer = {0};
  TextStatus status = print_page(&next,message,offset,substitutions,&printer,UINT32_MAX);
  if(status != TEXT_INVALID) *page = next;
  return status;
}

unsigned print_text(TextPage *page, TextMessage message, const TextSpan substitutions[6],
                    unsigned tick, unsigned fast) {
  return print_text_speed(page,message,substitutions,tick,fast,2);
}

/* $01:CCE3 selects three, two or one glyph per update, then one
 * every two or four updates. Confirm switches to the fastest rate. */
unsigned print_text_speed(TextPage *page, TextMessage message, const TextSpan substitutions[6],
                          unsigned tick, unsigned fast, unsigned speed) {
  if(speed > 4) return 0;
  size_t offset = 0;
  Printer printer = {.fast=fast,.speed=speed,.frame=speed > 2 ? 2*(speed-2)-1 : 0};
  if(printer.frame > fast) printer.frame = fast;
  if(print_page(page,message,&offset,substitutions,&printer,tick) == TEXT_INVALID) return 0;
  return printer.frame;
}

void draw_text_row(uint8_t pixels[TEXT_COLUMNS*8], const TextFont *font,
                   const TextPage *page, unsigned y) {
  for(unsigned x = 0; x < TEXT_COLUMNS; x++) {
    unsigned tile = y < TEXT_ROWS*8 ? page->tiles[y/8][x] & 1023 : 0;
    for(unsigned i = 0; i < 8; i++)
      pixels[8*x+i] = tile && tile < FONT_TILES ? font->pixels[tile][y%8][i] : 0;
  }
}

PortraitPlacement place_portrait(const TextPage *page, bool paired, unsigned map,
                                 bool alternate) {
  unsigned speaker = page->speaker;
  if(map == 48 && alternate && speaker == 0x74) speaker = 0x93;
  if(paired) return (PortraitPlacement){speaker, page->side & 128 ? 208 : 16, 184};
  return (PortraitPlacement){speaker, 32, 160};
}

bool write_card_name(TextPage *page, unsigned x, unsigned y, TextSpan name) {
  if(!page || !name.data || x >= TEXT_COLUMNS || y >= TEXT_ROWS || !y ||
     name.size > TEXT_COLUMNS-x) return false;
  for(unsigned i = 0; i < name.size; i++)
    if(!put_glyph(page, x+i, y, name.data[i], true)) return false;
  return true;
}

bool draw_window(TextPage *page, unsigned left, unsigned top, unsigned width, unsigned height,
                 bool preserveInterior) {
  if(!page || width < 2 || height < 2 || width > TEXT_COLUMNS || height > TEXT_ROWS ||
     left > TEXT_COLUMNS-width || top > TEXT_ROWS-height) return false;
  static const uint16_t tiles[3][3] = {
    {0x2832,0x2833,0x2834}, {0x2835,0x2801,0x2836}, {0x283b,0x283c,0x283d}
  };
  for(unsigned y = 0; y < height; y++) {
    unsigned row = y == 0 ? 0 : y+1 == height ? 2 : 1;
    for(unsigned x = 0; x < width; x++) {
      unsigned col = x == 0 ? 0 : x+1 == width ? 2 : 1;
      if(!preserveInterior || row != 1 || col != 1)
        page->tiles[top+y][left+x] = tiles[row][col];
    }
  }
  return true;
}

void draw_text_box(TextPage *page, unsigned top, bool preserveInterior) {
  draw_window(page, 6, top, 20, 8, preserveInterior);
}

void draw_story_frame(TextPage *page, bool preserveInterior) {
  if(!page) return;
  for(unsigned y = 16; y < TEXT_ROWS; y++)
    for(unsigned x = 0; x < TEXT_COLUMNS; x++) page->tiles[y][x] = y < 22 ? 0 : 0x3d40;
  draw_text_box(page, 22, preserveInterior);
  /* Blank the four-by-four area directly to the right of the frame. */
  for(unsigned y = 23; y < 27; y++)
    for(unsigned x = 26; x < 30; x++) page->tiles[y][x] = 0x2400;
}
