#include "text.h"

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

TextStatus layout_text(TextPage *page, TextMessage message, size_t *offset,
                       const TextSpan substitutions[6]) {
  if(!page || !offset || !message.source.data || message.column >= TEXT_COLUMNS ||
     message.row >= TEXT_ROWS) return TEXT_INVALID;
  TextPage next = {0};
  unsigned x = message.column, y = message.row;
  const uint8_t *data = message.source.data;
  size_t size = message.source.size;
  size_t pos = *offset;
  while(pos < size) {
    unsigned code = data[pos++];
    if(code == 0xff || code == 0xfe || code == 0xfd) {
      if(code != 0xfd && pos >= size) return TEXT_INVALID;
      if(code == 0xff && data[pos] != 0xff) {
        x = message.column;
        y += 2;
        if(y >= TEXT_ROWS) return TEXT_INVALID;
        continue;
      }
      if(code != 0xfd) pos++;
      next.promptColumn = x;
      next.promptRow = y;
      *offset = pos;
      *page = next;
      return code == 0xfe ? TEXT_NEXT_PAGE : code == 0xfd ? TEXT_PROMPT : TEXT_FINISHED;
    }
    if(code == 0xf4) {
      if(size-pos < (message.pairedPortrait ? 2u : 1u)) return TEXT_INVALID;
      next.portrait = true;
      next.speaker = data[pos++];
      if(message.pairedPortrait) next.side = data[pos++];
    } else if(code >= 0xf6 && code <= 0xfb) {
      if(!substitutions) return TEXT_INVALID;
      TextSpan insert = substitutions[code-0xf6];
      if(!insert.data || insert.size > TEXT_COLUMNS-x) return TEXT_INVALID;
      for(size_t i = 0; i < insert.size; i++)
        if(!put_glyph(&next, x++, y, insert.data[i], true)) return TEXT_INVALID;
    } else if(code == 1) {
      if(x == TEXT_COLUMNS) return TEXT_INVALID;
      x++;
    } else {
      if(code >= 0xe0 && code < 0xe8) return TEXT_INVALID;
      if(!put_glyph(&next, x++, y, code, false)) return TEXT_INVALID;
    }
  }
  return TEXT_INVALID;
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
