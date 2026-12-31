#ifndef ENGINE_TEXT_H
#define ENGINE_TEXT_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum { TEXT_COLUMNS = 32, TEXT_ROWS = 32, FONT_TILES = 384 };
typedef struct { uint8_t pixels[FONT_TILES][8][8]; } TextFont;
bool load_text_font(TextFont *font);
typedef struct { const uint8_t *data; size_t size; } TextSpan;

/* A 24-bit amount as Rev 1 glyphs, without a terminator. */
TextSpan amount_text(uint8_t digits[8], uint32_t amount);

typedef struct {
  TextSpan source;
  unsigned column, row;
  bool pairedPortrait;
} TextMessage;

typedef struct {
  uint16_t tiles[TEXT_ROWS][TEXT_COLUMNS];
  bool portrait;
  uint8_t speaker, side;
  unsigned promptColumn, promptRow;
} TextPage;

typedef enum { TEXT_INVALID, TEXT_NEXT_PAGE, TEXT_FINISHED, TEXT_PROMPT } TextStatus;
/* Pass zero for the first offset. Substitutions are in token order
 * ($F6 through $FB) and exclude the terminator. */
TextStatus layout_text(TextPage *page, TextMessage message, size_t *offset,
                       const TextSpan substitutions[6]);
/* Draw the first page over an existing window through tick, counting
 * from the first visible glyph. Return its duration or zero on error. */
unsigned print_text_speed(TextPage *page, TextMessage message, const TextSpan substitutions[6],
                          unsigned tick, unsigned fast, unsigned speed);
/* The merchant window defers a lone glyph before a line break on
 * accelerated pages. This changes the upload, not the page duration. */
unsigned print_shop_text(TextPage *page, TextMessage message, const TextSpan substitutions[6],
                         unsigned tick, unsigned fast, unsigned speed);
unsigned print_text(TextPage *page, TextMessage message, const TextSpan substitutions[6],
                    unsigned tick, unsigned fast);
void draw_story_frame(TextPage *page, bool preserveInterior);
enum { MENU_WINDOWS = 80, MENU_LAYOUTS = 49 };
typedef struct { uint8_t x, y, width, height; bool variable; } MenuWindow;
typedef struct { uint8_t count, windows[4]; } MenuLayout;
typedef struct { uint8_t x, y, count; bool variable; } MenuCursor;
extern const MenuCursor menu_cursors[MENU_WINDOWS];
enum {
  WALK_WINDOW = 0, FIELD_WINDOW = 1, ORDER_WINDOW = 2, ORDER_CONFIRM_WINDOW = 4,
  SPEED_WINDOW = 5, SAVE_WINDOW = 6, FLY_WINDOW = 10, INVENTORY_WINDOW = 11,
  CARD_ACTION_WINDOW = 14, TECHNIQUE_WINDOW = 19, RECOVERY_WINDOW = 20, DISCARD_WINDOW = 25,
  SETTINGS_WINDOW = 36, SLOT_WINDOW = 64, INDOOR_WINDOW = 71
};
bool draw_menu_cursor(TextPage *page, unsigned window, unsigned choice, bool blink);
extern const MenuWindow menu_windows[MENU_WINDOWS];
extern const MenuLayout menu_layouts[MENU_LAYOUTS];
typedef enum {
  LAYOUT_INVENTORY = 2, LAYOUT_FIELD = 3, LAYOUT_CARD_ACTION = 4, LAYOUT_HAND_TARGET = 5, LAYOUT_RECOVERY = 6, LAYOUT_DISCARD = 7,
  LAYOUT_PROTECTED = 15, LAYOUT_NO_EFFECT = 17, LAYOUT_STATS = 8, LAYOUT_REORDER = 9, LAYOUT_SPEED = 10,
  LAYOUT_SAVE = 11, LAYOUT_FIGHTER = 12, LAYOUT_SAVED = 13, LAYOUT_ORDER_CONFIRM = 14, LAYOUT_SETTINGS = 21,
  LAYOUT_TECHNIQUES = 29, LAYOUT_CARD_EFFECT = 38, LAYOUT_SAVE_SLOTS = 43
} MenuLayoutId;
/* Variable windows take one two-tile row per visible party member or card. */
bool draw_menu_window(TextPage *page, unsigned window, unsigned rows);
bool draw_menu_layout(TextPage *page, unsigned layout, unsigned rows);
bool draw_window(TextPage *page, unsigned left, unsigned top, unsigned width, unsigned height,
                 bool preserveInterior);
void draw_text_box(TextPage *page, unsigned top, bool preserveInterior);
bool write_card_name(TextPage *page, unsigned x, unsigned y, TextSpan name);
void draw_text_row(uint8_t pixels[TEXT_COLUMNS*8], const TextFont *font,
                   const TextPage *page, unsigned y);

typedef struct { unsigned speaker, x, y; } PortraitPlacement;
/* Top left in text-layer coordinates, before cropping for display. */
PortraitPlacement place_portrait(const TextPage *page, bool paired, unsigned map,
                                 bool alternate);
#endif
