#include "art.h"
#include "engine/battle_screen.h"
#include <string.h>

/* $02:DA16 indexes both font strings and full tile maps. The drawing
 * routine chooses the element size. It is not stored in the header. */
enum { BLOCKS = 80, INDEX = 0x15a16, WINDOWS = 0x160f2 };

static bool tile_map(unsigned id) {
  return id == 15 || (id >= 32 && id <= 38) || id == 41 || id == 44 ||
         id == 45 || id == 47 || id == 49 || (id >= 58 && id <= 64) ||
         id == 67 || (id >= 70 && id <= 72);
}

static void word(uint8_t *out, unsigned value) {
  out[0] = value;
  out[1] = value >> 8;
}

static void tiles(uint8_t *block, unsigned width, unsigned height, const uint16_t *cells) {
  block[0] = width-1;
  block[1] = height-1;
  word(block+2,0);
  for(unsigned i = 0; i < width*height; i++) word(block+4+2*i,cells[i]);
}

static void fill(uint8_t *block, unsigned width, unsigned height, unsigned glyph) {
  block[0] = width-1;
  block[1] = height-1;
  word(block+2,0);
  memset(block+4,glyph,width*height);
}

/* The two card warnings share the same text at separate addresses.
 * Keep the duplicate to preserve the indices used by both menus. */
static bool make_block(uint8_t block[MENU_LABEL_BYTES], unsigned id) {
  static const BattleLabels labels[BLOCKS] = {
    [5]=PARTY_SIZE_LABELS, [7]=CARD_USE_LABELS, [8]=CARD_ACTION_LABELS,
    [9]=DEBUG_LABELS, [10]=SOUND_TEST_LABELS, [43]=KI_BP_LABELS,
    [50]=CANNOT_USE_LABELS, [51]=CANNOT_DROP_LABELS, [52]=NO_EFFECT_LABELS,
    [65]=NO_EFFECT_LABELS, [68]=SPIRIT_BOMB_LABELS, [74]=INDOOR_LABELS,
    [75]=PRACTICE_LABELS, [76]=CONFIRM_LABELS, [77]=LOW_KI_LABELS,
    [78]=MATCH_LABELS, [79]=DAMAGED_DATA_LABELS
  };
  if(labels[id]) return encode_battle_labels(block,labels[id]) != 0;
  switch(id) {
    case 15: { /* Right edge of the status window. */
      uint16_t edge[24];
      for(unsigned row = 0; row < 8; row++) {
        edge[3*row] = edge[3*row+1] = row == 7 ? 0x283c : 0x2401;
        edge[3*row+2] = row == 7 ? 0x283d : 0x2836;
      }
      tiles(block,3,8,edge);
      word(block+2,2*(22*32+17));
      break;
    }
    case 40: fill(block,4,6,1); break;
    case 42: fill(block,4,6,0); break;
    case 44: case 47: {
      uint16_t frame[] = {0x2d17,0,0,0x2c95,0x2ca2,0,0,0x2d18};
      if(id == 47)
        for(unsigned i = 0; i < 4; i++) frame[1+i%2+4*(i/2)] = 0x2121+i;
      tiles(block,4,2,frame);
      break;
    }
    case 45: {
      static const uint16_t badge[] = {0x3560,0x3561,0x3562,0x7560,0xb560,0xb561,0x3572,0x3573};
      tiles(block,4,2,badge);
      break;
    }
    case 46: fill(block,4,4,0); break;
    case 56: case 57: fill(block,id == 56 ? 4 : 1,6,0x40); break;
    case 62: case 63: case 64: {
      uint16_t icon[4];
      for(unsigned i = 0; i < 4; i++)
        icon[i] = id == 64 ? 0x2114 : (id == 62 ? 0x2d19 : 0x2d4c)+i;
      tiles(block,2,2,icon);
      break;
    }
    default: return false;
  }
  return true;
}

/* Append the remaining blocks and derive all 80 pointers from the
 * dimensions of the generated blocks, including card art, status
 * headings and save badges already supplied by the other packers. */
bool pack_menu_sections(Section *sections, size_t count) {
  static uint8_t pointers[2*BLOCKS], extra[MENU_SECTIONS-1][MENU_LABEL_BYTES];
  unsigned used = 0;
  size_t offset = INDEX+sizeof pointers;
  for(unsigned id = 0; id < BLOCKS; id++) {
    word(pointers+2*id,offset-0x8000);
    const uint8_t *block = NULL;
    size_t available = 0;
    for(size_t i = 0; i < count; i++) {
      const Section *s = &sections[i];
      if(offset < s->start || offset-s->start >= s->length) continue;
      if(!s->data) return false;
      block = s->data+(offset-s->start);
      available = s->length-(offset-s->start);
      break;
    }
    bool append = !block;
    if(append) {
      if(used >= MENU_SECTIONS-1 || !make_block(extra[used],id)) return false;
      block = extra[used];
      available = sizeof extra[used];
    }
    if(available < 4) return false;
    size_t length = 4+(block[0]+1)*(block[1]+1)*(tile_map(id) ? 2 : 1);
    if(length > available) return false;
    if(append) sections[count+used++] = (Section){offset,length,block};
    offset += length;
  }
  if(used != MENU_SECTIONS-1 || offset != WINDOWS) return false;
  sections[count+used] = (Section){INDEX,sizeof pointers,pointers};
  return true;
}
