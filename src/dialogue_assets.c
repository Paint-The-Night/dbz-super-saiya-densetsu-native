#include "dialogue_assets.h"

bool next_dialogue_cue(DialogueCue *cue, DialogueCursor *cursor) {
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
    if(step.kind != MESSAGE_LINE) return false;
    const char *text = message_text(next.bank, step.value);
    if(!text) return false;
    *cue = (DialogueCue){.kind=DIALOGUE_TEXT, .value=step.value, .text=text};
  }
  *cursor = next;
  return true;
}

bool dialogue_message(TextMessage *out, const DialogueCue *cue, unsigned bank, MessageBuffer *storage) {
  if(cue->kind != DIALOGUE_TEXT || bank >= 8 || !cue->text) return false;
  if(cue->text != message_text(bank, cue->value)) return false;
  if(bank == 7 && cue->value >= 8) return false;
  TextOrigin origin = bank == 7 ? special_origins[cue->value] : message_origins[bank];
  if(!encode_message(storage, cue->text)) return false;
  *out = (TextMessage){
    .source={storage->bytes, storage->size},
    .column=origin.column, .row=origin.row, .pairedPortrait=bank == 1
  };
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
                      DialogueState *state) {
  *result = (ActionResult){.effect=ACTION_CONTINUE};
  for(;;) {
    DialogueCursor next = *cursor;
    if(!next_dialogue_cue(cue, &next)) return false;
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
