#include "art.h"
#include "engine/messages.h"
#include <string.h>

static void word(uint8_t *p, unsigned n) {
  p[0] = n;
  p[1] = n >> 8;
}

bool pack_messages(Section out[MESSAGE_SECTIONS]) {
  /* Bank 2 is stored separately in $06. The other directories share
   * bank $07 and may point at the same text across different menus. */
  static uint8_t dialogue[0xd109-0x8000], menus[0xd79e - 0x8f16];
  uint16_t address[MESSAGE_COUNT];
  unsigned split = message_banks[2].count*2, pos = split;
  unsigned menuStart = 3*TEXT_BANKS;
  for(unsigned i = 0; i < TEXT_BANKS; i++)
    if(i != 2) menuStart += 2*message_banks[i].count;
  unsigned firstMenu = message_banks[0].ids[0];
  for(unsigned i = 0; i < MESSAGE_COUNT; i++) {
    if(i == firstMenu) {
      if(pos != sizeof dialogue) return false;
      pos = menuStart;
    }
    bool separate = i < firstMenu;
    MessageBuffer encoded;
    if(!encode_message(&encoded, japanese_messages[i]) ||
       pos+encoded.size > (separate ? sizeof dialogue : sizeof menus)) return false;
    /* Message 26 starts on the second page of message 25. */
    if(i == 26) {
      if(encoded.size > pos-split || memcmp(dialogue+pos-encoded.size, encoded.bytes, encoded.size))
        return false;
      pos -= encoded.size;
    }
    address[i] = (separate ? 0x8000 : 0x8f16) + pos;
    memcpy((separate ? dialogue : menus)+pos, encoded.bytes, encoded.size);
    pos += encoded.size;
  }
  if(pos != sizeof menus) return false;
  pos = 3*TEXT_BANKS;
  for(unsigned i = 0; i < TEXT_BANKS; i++) {
    const MessageBank *bank = &message_banks[i];
    word(menus+3*i, i == 2 ? 0x8000 : 0x8f16+pos);
    menus[3*i+2] = i == 2 ? 6 : 7;
    uint8_t *p = i == 2 ? dialogue : menus+pos;
    for(unsigned j = 0; j < bank->count; j++) {
      unsigned id = bank->ids[j];
      if(id >= MESSAGE_COUNT || (id < firstMenu) != (i == 2)) return false;
      word(p+2*j, address[id]);
    }
    if(i != 2) pos += 2*bank->count;
  }
  out[0] = (Section){0x30000, sizeof dialogue, dialogue};
  out[1] = (Section){0x38f16, sizeof menus, menus};
  static uint8_t boxes[8];
  for(unsigned i = 0; i < 2; i++) {
    DialogueWindow box = dialogue_windows[i];
    boxes[4*i] = box.width;
    boxes[4*i+1] = box.height;
    word(boxes+4*i+2, 64*box.top+2*box.left);
  }
  out[2] = (Section){0x16112, sizeof boxes, boxes};
  return pos == menuStart;
}
