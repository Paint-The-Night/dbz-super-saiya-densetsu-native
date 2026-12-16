#ifndef ENGINE_CONVERSATIONS_H
#define ENGINE_CONVERSATIONS_H
#include "dialogue.h"

enum { FIELD_SCRIPTS = 368, SPEAKER_RULES = 39, SEARCH_RULES = 28, TEXT_BANKS = 8 };
typedef struct ReplyRule {
  enum { SAY_SCRIPT, MARK_VISIT, CHECK_VISIT } kind;
  unsigned value;
  const struct ReplyRule *next, *visited;
} ReplyRule;

/* The cartridge retains a pointer for speaker 103 although it triggers an event. */
extern const uint8_t speaker_index[DIALOGUE_SPEAKERS+1], search_index[SEARCH_OBJECTS];
extern const ReplyRule *const speaker_rules[SPEAKER_RULES], *const search_rules[SEARCH_RULES];
bool load_dialogue_book(DialogueBook *book);

typedef struct {
  enum { SELECT_BANK, MESSAGE_LINE, RUN_ACTION, END_SCRIPT } kind;
  uint16_t value;
} ScriptStep;
typedef struct { const ScriptStep *steps; unsigned count; } FieldScript;
typedef struct { uint8_t column, row; } TextOrigin;
extern const TextOrigin message_origins[TEXT_BANKS], special_origins[8];
unsigned script_owner(unsigned script);
const FieldScript *field_script(unsigned script);
bool script_step(ScriptStep *out, unsigned script, unsigned position);
#endif
