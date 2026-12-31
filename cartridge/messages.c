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
  static uint8_t windows[7*MENU_WINDOWS], layouts[2*MENU_LAYOUTS+0x77];
  for(unsigned i = 0; i < MENU_WINDOWS; i++) {
    const MenuWindow *w = &menu_windows[i];
    windows[4*i] = w->width;
    windows[4*i+1] = w->height | (w->variable ? 128 : 0);
    word(windows+4*i+2,2*(TEXT_COLUMNS*w->y+w->x));
    const MenuCursor *cursor = &menu_cursors[i];
    uint8_t *record = windows+4*MENU_WINDOWS+3*i;
    record[0] = cursor->count | (cursor->variable ? 128 : 0);
    word(record+1,2*(TEXT_COLUMNS*cursor->y+cursor->x));
  }
  unsigned layoutSize = 2*MENU_LAYOUTS;
  for(unsigned i = 0; i < MENU_LAYOUTS; i++) {
    const MenuLayout *group = &menu_layouts[i];
    if(group->count > sizeof group->windows || layoutSize+1+group->count > sizeof layouts) return false;
    word(layouts+2*i,0xe322+layoutSize);
    layouts[layoutSize++] = group->count;
    memcpy(layouts+layoutSize,group->windows,group->count);
    layoutSize += group->count;
  }
  if(layoutSize != sizeof layouts) return false;
  out[2] = (Section){0x160f2, sizeof windows, windows};
  out[3] = (Section){0x16322, sizeof layouts, layouts};
  return pos == menuStart;
}
