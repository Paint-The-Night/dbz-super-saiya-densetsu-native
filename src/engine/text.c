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
  bool batch;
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
      /* When a fast update consists of one glyph and a line
       * break, the tile appears with the following row's first batch.
       * The printer still consumes the glyph on its original tick. */
      bool pending = printer->batch && printer->frame == tick && printer->frame >= printer->fast &&
                     !printer->used && pos+1 < size && data[pos] == 0xff && data[pos+1] != 0xff;
      if(x >= TEXT_COLUMNS || (!pending && printer->frame <= tick && !put_glyph(page,x,y,code,false)))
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
static unsigned print_timed(TextPage *page, TextMessage message, const TextSpan substitutions[6],
                            unsigned tick, unsigned fast, unsigned speed, bool batch) {
  if(speed > 4) return 0;
  size_t offset = 0;
  Printer printer = {.batch=batch,.fast=fast,.speed=speed,.frame=speed > 2 ? 2*(speed-2)-1 : 0};
  if(printer.frame > fast) printer.frame = fast;
  if(print_page(page,message,&offset,substitutions,&printer,tick) == TEXT_INVALID) return 0;
  return printer.frame;
}

unsigned print_text_speed(TextPage *page, TextMessage message, const TextSpan substitutions[6],
                          unsigned tick, unsigned fast, unsigned speed) {
  return print_timed(page,message,substitutions,tick,fast,speed,false);
}

unsigned print_batched_text(TextPage *page, TextMessage message, const TextSpan substitutions[6],
                         unsigned tick, unsigned fast, unsigned speed) {
  return print_timed(page,message,substitutions,tick,fast,speed,true);
}

void draw_text_row(uint8_t pixels[TEXT_COLUMNS*8], const TextFont *font,
                   const TextPage *page, unsigned y) {
  for(unsigned x = 0; x < TEXT_COLUMNS; x++) {
    unsigned cell = y < TEXT_ROWS*8 ? page->tiles[y/8][x] : 0;
    unsigned tile = cell & 1023;
    unsigned row = cell & 0x8000 ? 7-y%8 : y%8;
    for(unsigned i = 0; i < 8; i++) {
      unsigned col = cell & 0x4000 ? 7-i : i;
      pixels[8*x+i] = tile && tile < FONT_TILES ? font->pixels[tile][row][col] : 0;
    }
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

/* $02:E0F2 stores sizes and byte offsets into a 32-column tile map.
 * The size routine skips window 41 and computes variable heights from
 * the item count, including a 20-tile frame for nine members in window 20. */
const MenuWindow menu_windows[MENU_WINDOWS] = {
  [0] = {2,18,8,11,false},  [1] = {10,17,10,12,false},  [2] = {2,2,9,20,true},
  [3] = {20,2,9,20,true},  [4] = {17,21,13,8,false},  [5] = {17,21,13,8,false},
  [6] = {17,21,13,8,false},  [7] = {14,2,12,6,false},  [8] = {2,18,28,12,false},
  [9] = {2,21,28,8,false},  [10] = {2,21,8,8,false},  [11] = {2,2,10,18,true},
  [12] = {10,21,20,8,false},  [13] = {14,4,10,8,false},  [14] = {20,11,7,6,false},
  [15] = {2,2,28,25,false},  [16] = {2,2,12,18,false},  [17] = {15,2,11,6,false},
  [18] = {15,8,15,4,false},  [19] = {15,12,15,17,false},  [20] = {2,2,18,19,true},
  [21] = {20,2,10,12,false},  [22] = {2,22,8,8,false},  [23] = {8,2,22,9,false},
  [24] = {14,17,12,4,false},  [25] = {17,21,13,8,false},  [26] = {14,4,16,6,false},
  [27] = {17,10,13,8,false},  [28] = {10,22,20,8,false},  [29] = {6,22,20,8,false},
  [30] = {6,22,20,8,false},  [31] = {0,0,0,0,false},  [32] = {6,22,20,8,false},
  [33] = {2,2,28,8,false},  [34] = {2,19,8,10,false},  [35] = {2,23,8,6,false},
  [36] = {10,21,9,8,false},  [37] = {10,21,20,8,false},  [38] = {2,2,9,8,false},
  [39] = {10,2,20,8,false},  [40] = {14,17,16,12,false},  [41] = {0,0,0,0,false},
  [42] = {2,2,28,12,false},  [43] = {11,14,19,8,false},  [44] = {14,16,16,6,false},
  [45] = {14,10,16,16,false},  [46] = {14,25,16,4,false},  [47] = {24,2,6,8,false},
  [48] = {14,6,16,4,false},  [49] = {11,14,19,8,false},  [50] = {11,18,16,4,false},
  [51] = {2,2,28,10,false},  [52] = {14,4,16,6,false},  [53] = {14,21,16,8,false},
  [54] = {10,21,20,8,false},  [55] = {2,21,8,8,false},  [56] = {2,17,8,12,false},
  [57] = {6,22,20,8,false},  [58] = {2,19,8,10,false},  [59] = {6,2,20,8,false},
  [60] = {16,2,13,26,false},  [61] = {3,3,26,17,false},  [62] = {6,3,20,16,false},
  [63] = {11,14,19,8,false},  [64] = {17,17,9,12,false},  [65] = {17,2,13,4,false},
  [66] = {2,6,28,8,false},  [67] = {2,13,28,8,false},  [68] = {2,20,28,8,false},
  [69] = {14,23,16,6,false},  [70] = {10,22,20,8,false},  [71] = {2,20,8,9,false},
  [72] = {6,22,20,8,false},  [73] = {2,21,8,8,false},  [74] = {2,2,28,8,false},
  [75] = {10,21,20,8,false},  [76] = {11,14,19,8,false},  [77] = {6,2,20,4,false},
  [78] = {2,21,8,8,false},  [79] = {9,8,14,6,false},
};

/* $02:E232. Variable lists use the current party, card or technique
 * count. The message speed slider advances by two columns per choice. */
const MenuCursor menu_cursors[MENU_WINDOWS] = {
  [0] = {3,19,5,false},  [1] = {11,19,5,false},  [2] = {3,4,9,true},
  [3] = {20,4,9,false},  [4] = {24,25,2,false},  [5] = {19,26,5,false},
  [6] = {24,25,2,false},  [10] = {3,23,3,false},  [11] = {3,4,8,true},
  [12] = {15,6,3,false},  [13] = {3,24,3,false},  [14] = {21,13,2,false},
  [19] = {16,14,8,true},  [20] = {3,4,9,true},  [23] = {10,3,5,false},
  [25] = {24,25,2,false},  [26] = {28,8,0,false},  [27] = {28,16,0,false},
  [31] = {3,2,10,false},  [34] = {3,21,4,false},  [35] = {3,25,2,false},
  [36] = {11,23,3,false},  [38] = {3,4,3,true},  [40] = {15,19,5,false},
  [43] = {24,18,2,false},  [44] = {28,20,0,false},  [45] = {15,12,0,true},
  [49] = {24,18,2,false},  [50] = {24,20,0,false},  [52] = {28,8,0,false},
  [53] = {28,27,0,false},  [55] = {3,23,3,false},  [56] = {3,19,5,false},
  [57] = {8,25,0,false},  [58] = {3,21,4,false},  [59] = {3,22,4,false},
  [60] = {3,22,4,false},  [63] = {24,20,0,false},  [64] = {20,23,3,false},
  [71] = {3,21,4,false},  [73] = {3,23,3,false},  [75] = {24,25,2,false},
  [76] = {24,18,2,false},  [78] = {3,23,3,false},
};

bool draw_menu_cursor(TextPage *page, unsigned window, unsigned choice, bool blink) {
  if(!page || window >= MENU_WINDOWS) return false;
  const MenuCursor *cursor = &menu_cursors[window];
  unsigned count = cursor->count;
  if(cursor->variable && !count) count = 7; /* Visible technique rows during card selection. */
  if(choice >= count) return false;
  bool horizontal = window == SPEED_WINDOW;
  unsigned x = cursor->x+(horizontal ? 2*choice : 0);
  unsigned y = cursor->y+(horizontal ? 0 : 2*choice);
  if(x >= TEXT_COLUMNS || y >= TEXT_ROWS) return false;
  page->tiles[y][x] = (horizontal ? 0x2929 : 0x2927)+blink;
  return true;
}

/* $01:BE70 opens all windows in a group in drawing order. */
const MenuLayout menu_layouts[MENU_LAYOUTS] = {
  [0] = {1,{8}},  [1] = {1,{9}},  [2] = {4,{11,12,13,24}},  [3] = {1,{1}},
  [4] = {1,{14}},  [5] = {2,{23,22}},  [6] = {3,{20,21,22}},  [7] = {1,{25}},
  [8] = {1,{15}},  [9] = {2,{2,3}},  [10] = {1,{5}},  [11] = {1,{6}},
  [12] = {4,{16,17,18,19}},  [13] = {1,{7}},  [14] = {1,{4}},  [15] = {1,{26}},
  [16] = {1,{22}},  [17] = {1,{27}},  [18] = {1,{32}},  [19] = {2,{34,33}},
  [20] = {1,{35}},  [21] = {1,{36}},  [22] = {1,{37}},  [23] = {2,{38,39}},
  [24] = {1,{40}},  [25] = {1,{41}},  [26] = {1,{42}},  [27] = {1,{43}},
  [28] = {1,{44}},  [29] = {2,{45,46}},  [30] = {1,{46}},  [31] = {3,{40,22,47}},
  [32] = {2,{40,48}},  [33] = {1,{49}},  [34] = {1,{50}},  [35] = {2,{51,22}},
  [36] = {2,{52,22}},  [37] = {1,{28}},  [38] = {1,{53}},  [39] = {1,{54}},
  [40] = {2,{56,33}},  [41] = {1,{57}},  [42] = {1,{58}},  [43] = {1,{64}},
  [44] = {1,{70}},  [45] = {2,{73,74}},  [46] = {1,{75}},  [47] = {1,{76}},
  [48] = {2,{78,33}},
};

bool draw_menu_window(TextPage *page, unsigned window, unsigned rows) {
  if(!page || window >= MENU_WINDOWS) return false;
  const MenuWindow *w = &menu_windows[window];
  if(!w->width) return true;
  if(w->variable && (!rows || rows > (window == 11 ? 8u : 9u))) return false;
  unsigned height = w->variable ? 2+2*rows : w->height;
  return draw_window(page,w->x,w->y,w->width,height,false);
}

bool draw_menu_layout(TextPage *page, unsigned layout, unsigned rows) {
  if(!page || layout >= MENU_LAYOUTS) return false;
  const MenuLayout *group = &menu_layouts[layout];
  for(unsigned i = 0; i < group->count; i++)
    if(!draw_menu_window(page,group->windows[i],rows)) return false;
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
