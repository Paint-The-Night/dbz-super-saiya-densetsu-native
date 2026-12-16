#include "messages.h"
#include "names.h"
#include <string.h>
#include "messages.inc"
#include "message_glyphs.inc"

/* Windows 8 and 9 for dialogue banks 2 and 3. */
const DialogueWindow dialogue_windows[2] = {{2,18,28,12}, {2,21,28,8}};

#define BANK(list) {list, sizeof list / sizeof *list}
const MessageBank message_banks[TEXT_BANKS] = {
  BANK(bank0), BANK(bank1), BANK(bank2), BANK(bank3),
  BANK(bank4), BANK(bank5), BANK(bank6), BANK(bank7)
};
#undef BANK

const char *message_text(unsigned bank, unsigned index) {
  if(bank >= TEXT_BANKS || index >= message_banks[bank].count) return NULL;
  unsigned id = message_banks[bank].ids[index];
  return id < MESSAGE_COUNT ? japanese_messages[id] : NULL;
}

static bool append(MessageBuffer *out, unsigned value) {
  if(out->size >= sizeof out->bytes) return false;
  out->bytes[out->size++] = value;
  return true;
}

static bool tag(MessageBuffer *out, const char **source) {
  const char *p = *source;
  if(!strncmp(p,"page}",5)) {
    *source += 5;
    return append(out, 0xfe) && append(out, 0xff);
  }
  if(!strncmp(p,"prompt}",7)) {
    *source += 7;
    return append(out, 0xfd);
  }
  if(!strncmp(p,"shout}",6)) {
    *source += 6;
    return append(out, 0xcb);
  }
  enum { FACE, LEFT_FACE, RIGHT_FACE, INSERT } kind;
  if(!strncmp(p,"face:",5)) { kind = FACE; p += 5; }
  else if(!strncmp(p,"left:",5)) { kind = LEFT_FACE; p += 5; }
  else if(!strncmp(p,"right:",6)) { kind = RIGHT_FACE; p += 6; }
  else if(!strncmp(p,"insert:",7)) { kind = INSERT; p += 7; }
  else return false;
  if(*p < '0' || *p > '9') return false;
  unsigned id = 0;
  while(*p >= '0' && *p <= '9') {
    id = 10*id + (*p++ - '0');
    if(id > 255) return false;
  }
  if(*p != '}') return false;
  *source = p+1;
  if(kind == INSERT) return id < 6 && append(out, 0xf6+id);
  return append(out, 0xf4) && append(out, id) &&
         (kind == FACE || append(out, kind == RIGHT_FACE ? 128 : 0));
}

static unsigned glyph_code(const char *text) {
  /* The inventory font uses $E8 for the scouter A. Each printable
   * character in the game alphabet occupies three UTF-8 bytes. */
  unsigned code = 0;
  while(code < 256 && strncmp(text, glyphs[code], 3)) code++;
  return code;
}

bool encode_name(TextSpan *span, uint8_t *out, size_t capacity, const char *name) {
  if(!span || !out || !name || !*name) return false;
  size_t count = 0;
  while(*name) {
    if(count == capacity) return false;
    unsigned code = *name == ' ' ? 1 : glyph_code(name);
    if(code >= 256) return false;
    out[count++] = code;
    name += code == 1 ? 1 : 3;
  }
  *span = (TextSpan){out,count};
  return true;
}

bool encode_message(MessageBuffer *out, const char *text) {
  if(!out || !text) return false;
  out->size = 0;
  while(*text) {
    if(*text == '{') {
      text++;
      if(!tag(out, &text)) return false;
    } else if(*text == ' ' || *text == '\n') {
      if(!append(out, *text++ == ' ' ? 1 : 0xff)) return false;
    } else {
      unsigned code = glyph_code(text);
      if(code == 256 || !append(out, code)) return false;
      text += 3;
    }
  }
  return append(out, 0xff) && append(out, 0xff);
}
