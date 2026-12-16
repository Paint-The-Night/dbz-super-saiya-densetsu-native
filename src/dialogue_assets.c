#include "actor_palette.h"
#include "engine/graphics.h"
#include "dialogue_assets.h"
#include "lorom.h"

static unsigned word(const uint8_t *p) { return p[0] + 256u*p[1]; }

/* Expand the speaker and scenery branches into reply conditions.
 * Visited flags apply only along the branch that sets them. */
static bool read_replies(Conversation *out, const uint8_t *rom, unsigned start,
                         unsigned offset, Reply path, unsigned depth) {
  unsigned limit = start < 0x19fd7 ? 0x19fd7 : 0x1a3a8;
  if(offset >= limit || depth > 12) return false;
  unsigned command = rom[offset];
  uint32_t flag = UINT32_C(1) << (command & 31);
  if(command & 128) {
    if(offset+3 > limit) return false;
    path.acceptanceFlag = command & 31;
    unsigned target = 0x10000 + word(rom+offset+1);
    if(target <= offset || target-start > 255) return false;
    if(!(path.setFlags & flag)) {
      Reply unset = path;
      unset.forbidden |= flag;
      if(!read_replies(out, rom, start, offset+3, unset, depth+1)) return false;
      path.required |= flag;
    }
    return read_replies(out, rom, start, target, path, depth+1);
  }
  if(command & 64) {
    path.setFlags |= flag;
    return read_replies(out, rom, start, offset+1, path, depth+1);
  }
  if(command != 32 || offset+3 > limit || out->count == MAX_REPLIES) return false;
  path.script = word(rom+offset+1);
  out->replies[out->count++] = path;
  return true;
}

bool load_dialogue_book(DialogueBook *book, const uint8_t *rom) {
  for(unsigned i = 0; i < DIALOGUE_SPEAKERS; i++) {
    unsigned start = 0x10000 + word(rom+0x19df1+2*i);
    if(start < 0x19ec1 || start >= 0x19fd7) return false;
    Conversation *speaker = &book->speakers[i];
    *speaker = (Conversation){0};
    if(!read_replies(speaker, rom, start, start, (Reply){0}, 0)) return false;
  }
  for(unsigned i = 0; i < SEARCH_OBJECTS; i++) {
    unsigned start = 0x10000 + word(rom+0x1a24b+2*i);
    if(start < 0x1a2b1 || start >= 0x1a3a8) return false;
    book->scenery[i] = (Conversation){0};
    if(!read_replies(&book->scenery[i], rom, start, start, (Reply){0}, 0)) return false;
  }
  return true;
}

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
  unsigned start = word(rom + 0x38000 + 2*cursor->script);
  if(start < 0x82e0 || start >= 0x8f16 || cursor->position >= (0x8f16-start)/2) return false;
  unsigned offset = 0x30000 + start + 2*cursor->position;
  unsigned code = word(rom+offset);
  DialogueCursor next = *cursor;
  next.position++;
  if((code >> 12) == 13) {
    next.bank = code & 255;
    if(next.bank >= 8 || offset+4 > 0x38f16) return false;
    code = word(rom+offset+2);
    next.position++;
  }
  if(code == 0xffff) {
    next.ended = true;
    *cue = (DialogueCue){.kind=DIALOGUE_END};
  } else if((code >> 12) == 14) {
    *cue = (DialogueCue){.kind=DIALOGUE_ACTION, .value=code & 0xfff};
  } else {
    const uint8_t *text = message(rom, next.bank, code);
    if(!text) return false;
    *cue = (DialogueCue){.kind=DIALOGUE_TEXT, .value=code, .text=text};
  }
  *cursor = next;
  return true;
}

bool dialogue_message(TextMessage *out, const DialogueCue *cue, unsigned bank, const uint8_t *rom) {
  if(cue->kind != DIALOGUE_TEXT || bank >= 8 || !cue->text) return false;
  if(cue->text != message(rom, bank, cue->value)) return false;
  if(bank == 7 && cue->value >= 8) return false;
  unsigned origin = bank == 7 ? word(rom + 0x38f06 + 2*cue->value)
                              : word(rom + 0xccb4 + 2*bank);
  size_t remaining = 32768 - ((size_t)(cue->text-rom) % 32768);
  *out = (TextMessage){
    .source={cue->text, remaining < 256 ? remaining : 256},
    .column=origin/2%32, .row=origin/64, .pairedPortrait=bank == 1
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

bool load_text_font(TextFont *font, const uint8_t *rom) {
  uint8_t tiles[FONT_TILES*TILE_BYTES];
  if(unpack_graphics(rom+0x40000, 32768, tiles, sizeof tiles) != sizeof tiles ||
     !interleave_tiles(tiles, sizeof tiles)) return false;
  for(unsigned i = 0; i < FONT_TILES; i++) {
    for(unsigned y = 0; y < 8; y++) {
      const uint8_t *row = tiles + i*TILE_BYTES + 2*y;
      for(unsigned x = 0; x < 8; x++) {
        unsigned mask = 128u >> x;
        font->pixels[i][y][x] = !!(row[0]&mask) + 2*!!(row[1]&mask);
      }
    }
  }
  return true;
}

const uint8_t *support_attributes(const uint8_t *rom) {
  return rom + 0xc584;
}

bool load_portrait(Portrait *out, const uint8_t *rom, unsigned speaker) {
  if(!actor_palette(&out->palette, rom, speaker)) return false;
  unsigned address = lorom_pointer(rom + 0x123b4 + 3*speaker);
  size_t available = 65536 - (address & 65535);
  const uint8_t *packed = lorom_span(rom, address, available);
  uint8_t pair[1024];
  if(unpack_graphics(packed, available, pair, sizeof pair) != sizeof pair ||
     !interleave_tiles(pair, sizeof pair)) return false;

  /* $01:C987 loads two strips of eight tiles per face. Each strip
   * supplies one tile row of all four 16x16 quadrants. */
  unsigned face = (rom[0x1257c + speaker/8] >> (speaker%8)) & 1;
  for(unsigned row = 0; row < 4; row++) {
    for(unsigned col = 0; col < 4; col++) {
      unsigned strip = row%2;
      unsigned tile = 16*strip + 8*face + 4*(row/2) + col;
      uint8_t pixels[8][8];
      decode_tile_4bpp(pair + tile*32, pixels);
      for(unsigned y = 0; y < 8; y++)
        for(unsigned x = 0; x < 8; x++)
          out->pixels[8*row+y][8*col+x] = pixels[y][x];
    }
  }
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
      *result = apply_dialogue_action(state, next.script, cue->value, support_attributes(rom));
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

bool load_card_shop(CardShop *shop, const uint8_t *rom, unsigned building) {
  /* $03:97C5 looks up the building, then follows a bank-local list
   * of card types. Several shops share a stock list. */
  unsigned index = 0;
  while(index < 34 && rom[0x1982f+index] != building) index++;
  if(index == 34) return false;
  unsigned start = word(rom+0x19851+2*index);
  if(start < 0x9895 || start >= 0x994c) return false;
  CardShop result = {0};
  for(unsigned i = 0; i < SUPPORT_TYPES; i++) result.price[i] = rom[0xcb8b+i];
  for(unsigned p = start; p < 0x994c; p++) {
    unsigned type = rom[0x10000+p];
    if(type == 255) {
      if(!result.stock.count) return false;
      *shop = result;
      return true;
    }
    if(type >= SUPPORT_TYPES || result.stock.count == SUPPORT_CAPACITY) return false;
    result.stock.cards[result.stock.count++] = (SupportCard){type,support_attributes(rom)[type]};
  }
  return false;
}

unsigned training_sessions(const uint8_t *rom, unsigned map) {
  return map < 32 ? rom[0x1f04f+map] : 0;
}

bool load_card_names(TextSpan names[SUPPORT_TYPES], const uint8_t *rom) {
  if(!names || !rom) return false;
  for(unsigned i = 0; i < SUPPORT_TYPES; i++) {
    unsigned address = 0x020000 + word(rom+0x130d9+2*i);
    const uint8_t *record = lorom_span(rom, address, 1);
    if(!record || !record[0] || record[0] > 8 || !lorom_span(rom, address, 1+record[0]))
      return false;
    names[i] = (TextSpan){record+1,record[0]};
  }
  return true;
}
