#include "art.h"
#include "engine/conversations.h"

static void word(uint8_t *p, unsigned n) {
  p[0] = n;
  p[1] = n >> 8;
}

typedef struct {
  uint8_t *data;
  unsigned position, size, base;
} Writer;

static bool emit_rule(Writer *out, const ReplyRule *rule) {
  if(!rule || out->position >= out->size) return false;
  uint8_t *p = out->data + out->position;
  if(rule->kind == MARK_VISIT) {
    *p = 0x40 | rule->value;
    out->position++;
    return emit_rule(out, rule->next);
  }
  if(out->size-out->position < 3) return false;
  out->position += 3;
  if(rule->kind == SAY_SCRIPT) {
    *p = 0x20;
    word(p+1, rule->value);
    return true;
  }
  *p = 0x80 | rule->value;
  const ReplyRule *first = rule->next;
  /* Speakers 95 and 96 share a three-way choice. Its two forward
   * targets appear in test order, with the outer target first. */
  if(first->kind == CHECK_VISIT && first->next->kind == SAY_SCRIPT &&
     first->visited->kind == SAY_SCRIPT && rule->visited->kind == SAY_SCRIPT) {
    if(out->size-out->position < 3) return false;
    uint8_t *inner = out->data+out->position;
    *inner = 0x80 | first->value;
    out->position += 3;
    if(!emit_rule(out, first->next)) return false;
    word(p+1, out->base+out->position);
    if(!emit_rule(out, rule->visited)) return false;
    word(inner+1, out->base+out->position);
    return emit_rule(out, first->visited);
  }
  if(!emit_rule(out, first)) return false;
  word(p+1, out->base+out->position);
  return emit_rule(out, rule->visited);
}

static bool rules(Writer out, const ReplyRule *const *roots, unsigned count,
                  const uint8_t *index, unsigned entries) {
  out.position = entries*2;
  for(unsigned i = 0; i < count; i++) {
    for(unsigned j = 0; j < entries; j++)
      if(index[j] == i) word(out.data+2*j, out.base+out.position);
    if(!emit_rule(&out, roots[i])) return false;
  }
  return out.position == out.size;
}

static void origins(uint8_t *out, const TextOrigin *positions) {
  for(unsigned i = 0; i < 8; i++) word(out+2*i, 64*positions[i].row+2*positions[i].column);
}

bool pack_conversations(Section out[CONVERSATION_SECTIONS]) {
  static uint8_t speakers[0x9fd7-0x9df1], scenery[0xa3a8-0xa24b];
  static uint8_t scripts[0x8f16-0x8000], windows[16];
  DialogueBook book;
  if(!load_dialogue_book(&book) ||
     !rules((Writer){speakers,0,sizeof speakers,0x9df1}, speaker_rules, SPEAKER_RULES,
            speaker_index, sizeof speaker_index) ||
     !rules((Writer){scenery,0,sizeof scenery,0xa24b}, search_rules, SEARCH_RULES,
            search_index, sizeof search_index)) return false;
  unsigned pos = 2*FIELD_SCRIPTS;
  for(unsigned i = 0; i < FIELD_SCRIPTS; i++) {
    unsigned owner = script_owner(i);
    if(owner < i) {
      scripts[2*i] = scripts[2*owner];
      scripts[2*i+1] = scripts[2*owner+1];
      continue;
    }
    word(scripts+2*i, 0x8000+pos);
    const FieldScript *script = field_script(i);
    for(unsigned j = 0; j < script->count; j++) {
      ScriptStep step = script->steps[j];
      unsigned code = step.value;
      switch(step.kind) {
        case SELECT_BANK: code |= 0xd000; break;
        case MESSAGE_LINE: break;
        case RUN_ACTION: code |= 0xe000; break;
        case END_SCRIPT: code = 0xffff; break;
        default: return false;
      }
      if(pos+2 > sizeof scripts-16) return false;
      word(scripts+pos, code);
      pos += 2;
    }
  }
  if(pos != sizeof scripts-16) return false;
  origins(scripts+pos, special_origins);
  origins(windows, message_origins);
  out[0] = (Section){0xccb4, sizeof windows, windows};
  out[1] = (Section){0x19df1, sizeof speakers, speakers};
  out[2] = (Section){0x1a24b, sizeof scenery, scenery};
  out[3] = (Section){0x38000, sizeof scripts, scripts};
  return true;
}
