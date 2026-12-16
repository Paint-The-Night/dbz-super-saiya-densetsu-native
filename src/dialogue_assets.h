#ifndef DIALOGUE_ASSETS_H
#define DIALOGUE_ASSETS_H
#include "engine/actors.h"
#include "engine/dialogue.h"
#include "engine/shop.h"
#include "engine/text.h"

enum { FIELD_SCRIPTS = 368 };
bool load_dialogue_book(DialogueBook *book, const uint8_t *rom);

typedef enum { DIALOGUE_TEXT, DIALOGUE_ACTION, DIALOGUE_END } CueKind;
typedef struct {
  CueKind kind;
  uint16_t value;
  const uint8_t *text; /* Encoded Japanese message, borrowed from the image. */
} DialogueCue;

typedef struct {
  unsigned script, position, bank;
  bool ended;
  DialogueChoice choice;
} DialogueCursor;

/* Start with just the selected script number. A menu or other action
 * can redirect playback. This reads the next sequential request. */
bool next_dialogue_cue(DialogueCue *cue, DialogueCursor *cursor, const uint8_t *rom);
const uint8_t *support_attributes(const uint8_t *rom);
bool load_card_names(TextSpan names[SUPPORT_TYPES], const uint8_t *rom);
bool load_card_shop(CardShop *shop, const uint8_t *rom, unsigned building);
unsigned training_sessions(const uint8_t *rom, unsigned map);
bool load_text_font(TextFont *font, const uint8_t *rom);
bool dialogue_message(TextMessage *out, const DialogueCue *cue, unsigned bank, const uint8_t *rom);
bool dialogue_insert(TextSpan *out, const uint8_t *rom, uint16_t token);

enum { PORTRAIT_SIZE = 32 };
typedef struct {
  Palette palette;
  uint8_t pixels[PORTRAIT_SIZE][PORTRAIT_SIZE]; /* Index zero is transparent. */
} Portrait;
bool load_portrait(Portrait *out, const uint8_t *rom, unsigned speaker);

/* Read up to the next message, presentation effect or host action.
 * A full inventory leaves the award pending for retry after replacement. */
bool advance_dialogue(DialogueCue *cue, ActionResult *result, DialogueCursor *cursor,
                      DialogueState *state, const uint8_t *rom);
ActionResult answer_dialogue(DialogueCursor *cursor, DialogueState *state, unsigned pressed);
#endif
