#include "dialogue_assets.h"
#include "lorom.h"

static unsigned word(const uint8_t *p) { return p[0] + 256u*p[1]; }

static const uint8_t *message(const uint8_t *rom, unsigned bank, unsigned index) {
  static const unsigned sizes[] = {42,338,366,167,9,2,2,16};
  if(bank >= sizeof sizes / sizeof *sizes || index >= sizes[bank]) return NULL;
  unsigned table = lorom_pointer(rom + 0x38f16 + 3*bank);
  const uint8_t *entry = lorom_span(rom, table, 2*(index+1));
  if(!entry) return NULL;
  return lorom_span(rom, (table & 0xff0000) + word(entry+2*index), 1);
}

bool next_dialogue_cue(DialogueCue *cue, DialogueCursor *cursor, const uint8_t *rom) {
  if(cursor->choice.action || cursor->ended || cursor->script >= FIELD_SCRIPTS) return false;
  DialogueCursor next = *cursor;
  ScriptStep step;
  if(!script_step(&step, next.script, next.position++)) return false;
  if(step.kind == SELECT_BANK) {
    next.bank = step.value;
    if(next.bank >= TEXT_BANKS || !script_step(&step, next.script, next.position++)) return false;
  }
  if(step.kind == END_SCRIPT) {
    next.ended = true;
    *cue = (DialogueCue){.kind=DIALOGUE_END};
  } else if(step.kind == RUN_ACTION) {
    *cue = (DialogueCue){.kind=DIALOGUE_ACTION, .value=step.value};
  } else {
    if(step.kind != MESSAGE_LINE || !rom) return false;
    const uint8_t *text = message(rom, next.bank, step.value);
    if(!text) return false;
    *cue = (DialogueCue){.kind=DIALOGUE_TEXT, .value=step.value, .text=text};
  }
  *cursor = next;
  return true;
}

bool dialogue_message(TextMessage *out, const DialogueCue *cue, unsigned bank, const uint8_t *rom) {
  if(cue->kind != DIALOGUE_TEXT || bank >= 8 || !cue->text) return false;
  if(cue->text != message(rom, bank, cue->value)) return false;
  if(bank == 7 && cue->value >= 8) return false;
  TextOrigin origin = bank == 7 ? special_origins[cue->value] : message_origins[bank];
  size_t remaining = 32768 - ((size_t)(cue->text-rom) % 32768);
  *out = (TextMessage){
    .source={cue->text, remaining < 256 ? remaining : 256},
    .column=origin.column, .row=origin.row, .pairedPortrait=bank == 1
  };
  return true;
}

bool dialogue_insert(TextSpan *out, const uint8_t *rom, uint16_t token) {
  unsigned table;
  if(token & 0x8000) table = 0x2ace8;
  else if(token & 0x4000) table = 0x2b0d9;
  else if(token & 0x2000) table = 0x2aea6;
  else if(token & 0x1000) table = 0x2b204;
  else return false;
  const uint8_t *entry = lorom_span(rom, table + 2*(token & 127), 2);
  if(!entry) return false;
  unsigned address = 0x20000 + word(entry);
  const uint8_t *data = lorom_span(rom, address, 1);
  if(!data || *data > TEXT_COLUMNS || !lorom_span(rom, address, 1+*data)) return false;
  *out = (TextSpan){data+1,*data};
  return true;
}

static bool ends_dialogue(ActionResult result) {
  switch(result.effect) {
    case ACTION_CLOSE: case ACTION_EVENT: case ACTION_HIDE_COMPANIONS:
    case ACTION_ENEMY_FLED: case ACTION_START_BATTLE: case ACTION_RESUME_EVENT:
    case ACTION_CANCEL_EVENT: case ACTION_RESUME_FIELD: case ACTION_TRANSFORM:
    case ACTION_EXIT_TRAINING: case ACTION_NEXT_MATCH: case ACTION_TRAIN:
    case ACTION_BUY: case ACTION_SELL: return true;
    case ACTION_HEAL_FADE: return result.event != 0;
    default: return false;
  }
}

bool advance_dialogue(DialogueCue *cue, ActionResult *result, DialogueCursor *cursor,
                      DialogueState *state, const uint8_t *rom) {
  *result = (ActionResult){.effect=ACTION_CONTINUE};
  for(;;) {
    DialogueCursor next = *cursor;
    if(!next_dialogue_cue(cue, &next, rom)) return false;
    if(cue->kind == DIALOGUE_ACTION) {
      *result = apply_dialogue_action(state, next.script, cue->value, support_attributes);
      if(result->effect == ACTION_INVALID) return false;
      if(result->effect == ACTION_REDIRECT) next = (DialogueCursor){.script=result->script};
      if(result->effect == ACTION_CHOICE) next.choice.action = cue->value;
      if(result->effect == ACTION_REPLACE_CARD) return true;
      if(result->effect == ACTION_CONTINUE) {
        *cursor = next;
        continue;
      }
      if(ends_dialogue(*result)) next.ended = true;
    }
    *cursor = next;
    return true;
  }
}

ActionResult answer_dialogue(DialogueCursor *cursor, DialogueState *state, unsigned pressed) {
  ActionResult result = choose_reply(&cursor->choice, state, pressed);
  if(result.effect == ACTION_REDIRECT)
    *cursor = (DialogueCursor){.script=result.script};
  else if(ends_dialogue(result)) cursor->ended = true;
  return result;
}
