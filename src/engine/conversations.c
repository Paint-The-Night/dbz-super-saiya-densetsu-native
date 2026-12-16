#include "conversations.h"

#define Say(script) (&(const ReplyRule){SAY_SCRIPT,script,NULL,NULL})
#define Mark(flag,after) (&(const ReplyRule){MARK_VISIT,flag,after,NULL})
#define Branch(flag,fresh,seen) (&(const ReplyRule){CHECK_VISIT,flag,fresh,seen})
#define FirstVisit(flag,first,repeat) Branch(flag,Mark(flag,Say(first)),Say(repeat))
#include "replies.inc"
#undef FirstVisit
#undef Branch
#undef Mark
#undef Say

/* Expand each path into a predicate on the flags at the start of the
 * conversation. A visit recorded earlier on this path is already visible. */
static bool expand(Conversation *out, const ReplyRule *rule, Reply path) {
  if(!rule) return false;
  if(rule->kind == SAY_SCRIPT) {
    if(out->count >= MAX_REPLIES || (rule->value >= FIELD_SCRIPTS && rule->value != NO_DIALOGUE))
      return false;
    path.script = rule->value;
    out->replies[out->count++] = path;
    return true;
  }
  if(rule->value >= 32) return false;
  uint32_t flag = UINT32_C(1) << rule->value;
  if(rule->kind == MARK_VISIT) {
    path.setFlags |= flag;
    return expand(out, rule->next, path);
  }
  path.acceptanceFlag = rule->value;
  if(!(path.setFlags & flag)) {
    Reply fresh = path;
    fresh.forbidden |= flag;
    if(!expand(out, rule->next, fresh)) return false;
    path.required |= flag;
  }
  return expand(out, rule->visited, path);
}

bool load_dialogue_book(DialogueBook *book) {
  if(!book) return false;
  *book = (DialogueBook){0};
  for(unsigned i = 0; i < DIALOGUE_SPEAKERS; i++)
    if(speaker_index[i] >= SPEAKER_RULES ||
       !expand(&book->speakers[i], speaker_rules[speaker_index[i]], (Reply){0})) return false;
  for(unsigned i = 0; i < SEARCH_OBJECTS; i++)
    if(search_index[i] >= SEARCH_RULES ||
       !expand(&book->scenery[i], search_rules[search_index[i]], (Reply){0})) return false;
  return true;
}

#define Bank(id) {SELECT_BANK,id}
#define Line(id) {MESSAGE_LINE,id}
#define Act(action) {RUN_ACTION,action}
#define End {END_SCRIPT,0}
#define SCRIPT(id,...) [id] = {(const ScriptStep[]){__VA_ARGS__}, \
                              sizeof((const ScriptStep[]){__VA_ARGS__}) / sizeof(ScriptStep)}
static const FieldScript scripts[FIELD_SCRIPTS] = {
#include "scripts.inc"
};
#undef SCRIPT
#undef End
#undef Act
#undef Line
#undef Bank

unsigned script_owner(unsigned script) {
  return script >= 109 && script <= 111 ? 108 : script;
}

const FieldScript *field_script(unsigned script) {
  return script < FIELD_SCRIPTS ? &scripts[script_owner(script)] : NULL;
}

bool script_step(ScriptStep *out, unsigned script, unsigned position) {
  const FieldScript *source = field_script(script);
  if(!out || !source) return false;
  if(script_owner(script) == 108 && position >= source->count) {
    /* Sequential readers continue into 112. Playback normally starts an event. */
    position -= source->count;
    source = &scripts[112];
  }
  if(position >= source->count) return false;
  *out = source->steps[position];
  return true;
}

const TextOrigin message_origins[TEXT_BANKS] = {
  {12,23}, {8,24}, {9,20}, {4,23}, {17,4}, {9,20}, {4,24}, {12,24}
};
const TextOrigin special_origins[8] = {
  {4,4}, {16,6}, {16,6}, {16,23}, {12,23}, {12,23}, {16,23}, {12,24}
};
