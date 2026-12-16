#ifndef DIALOGUE_ASSETS_H
#define DIALOGUE_ASSETS_H
#include "engine/portraits.h"
#include "engine/messages.h"
#include "engine/shop.h"
#include "engine/text.h"

typedef enum { DIALOGUE_TEXT, DIALOGUE_ACTION, DIALOGUE_END } CueKind;
typedef struct {
  CueKind kind;
  uint16_t value;
  const char *text; /* UTF-8 source with presentation tags. */
} DialogueCue;

typedef struct {
  unsigned script, position, bank;
  bool ended;
  DialogueChoice choice;
} DialogueCursor;

/* Start with just the selected script number. A menu or other action
 * can redirect playback. This reads the next sequential request. */
bool next_dialogue_cue(DialogueCue *cue, DialogueCursor *cursor);
/* Keep storage alive for the lifetime of the returned TextMessage. */
bool dialogue_message(TextMessage *out, const DialogueCue *cue, unsigned bank, MessageBuffer *storage);
bool dialogue_insert(TextSpan *out, const uint8_t *rom, uint16_t token);

/* Read up to the next message, presentation effect or host action.
 * A full inventory leaves the award pending for retry after replacement. */
bool advance_dialogue(DialogueCue *cue, ActionResult *result, DialogueCursor *cursor,
                      DialogueState *state);
ActionResult answer_dialogue(DialogueCursor *cursor, DialogueState *state, unsigned pressed);
#endif
