#include "names.h"
#include "names.inc"

bool dialogue_insert(TextSpan *out, NameBuffer *storage, uint16_t token) {
  if(!out || !storage) return false;
  unsigned id = token & 127;
  const char *text;
  if(token & 0x8000) {
    if(id >= REV1_ENEMIES || fighter_name_index[id] >= FIGHTER_NAMES) return false;
    text = fighter_names[fighter_name_index[id]];
  } else if(token & 0x4000) {
    if(id >= SUPPORT_TYPES) return false;
    text = card_names[id];
  } else if(token & 0x2000) {
    if(id >= NAMED_TECHNIQUES || technique_name_index[id] >= TECHNIQUE_NAMES) return false;
    text = technique_names[technique_name_index[id]];
  } else if(token & 0x1000) {
    if(id >= LABEL_NAMES) return false;
    text = label_names[id];
  } else return false;
  return encode_name(out, storage->glyphs, sizeof storage->glyphs, text);
}
