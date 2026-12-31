#include "art.h"
#include "compress.h"
#include "engine/effect_maps.h"
#include <string.h>

static void word(uint8_t *dst, unsigned value) {
  dst[0] = value;
  dst[1] = value >> 8;
}

/* The graphics decoder expands eight low bytes followed by eight high bytes. */
static size_t encode_screen(unsigned id, uint8_t *dst, size_t capacity) {
  uint16_t screen[EFFECT_ROWS][EFFECT_COLUMNS] = {0};
  uint8_t raw[sizeof screen], packed[PACKED_CAPACITY(sizeof screen)];
  if(!apply_battle_effect(screen,id)) return 0;
  for(unsigned y = 0; y < EFFECT_ROWS; y++) {
    for(unsigned x = 0; x < EFFECT_COLUMNS; x++) {
      unsigned index = y*EFFECT_COLUMNS*2 + x/8*16 + x%8;
      raw[index] = screen[y][x];
      raw[index+8] = screen[y][x] >> 8;
    }
  }
  size_t size = pack_graphics(raw,sizeof raw,packed);
  if(size > capacity) return 0;
  memcpy(dst,packed,size);
  return size;
}

static bool encode_bank(uint8_t *dst, size_t capacity, unsigned base, unsigned first, unsigned last) {
  size_t cursor = 2*(last-first+1);
  for(unsigned slot = first; slot <= last; slot++) {
    /* In bank $1E, $56 immediately follows $51 on the cartridge. */
    unsigned id = slot;
    if(slot == 0x52) id = 0x56;
    else if(slot >= 0x53 && slot <= 0x56) id--;
    if(id >= 0x34 && id <= 0x36) continue;
    const BattleEffectMap *map = battle_effect_map(id);
    if(!map) return false;
    word(dst+2*(id-first),base+cursor);
    if(map->compressed) {
      size_t size = encode_screen(id,dst+cursor,capacity-cursor);
      if(!size) return false;
      cursor += size;
      continue;
    }
    for(unsigned y = 0; y < map->height; y++) {
      const BattleEffectRow *row = &map->rows[y];
      /* Three shorter stages enter the same drawing partway through. */
      if(id == 0x37) {
        for(unsigned stage = 0x34; stage <= 0x36; stage++)
          if(battle_effect_map(stage)->rows == row) word(dst+2*(stage-first),base+cursor);
      }
      if(cursor+4+2*row->count > capacity) return false;
      word(dst+cursor,2*((map->top+y)*EFFECT_COLUMNS+row->left));
      cursor += 2;
      for(unsigned x = 0; x < row->count; x++, cursor += 2)
        word(dst+cursor,row->tiles[x]);
      word(dst+cursor,y+1 == map->height ? 0xffff : 0xfffe);
      cursor += 2;
    }
  }
  return cursor == capacity;
}

bool pack_effect_maps(Section out[EFFECT_MAP_SECTIONS]) {
  static uint8_t early[0xbba59-0xb969c], late[0xf4b06-0xf40c6];
  if(!encode_bank(early,sizeof early,0x969c,FIRST_EFFECT_MAP,0x50) ||
     !encode_bank(late,sizeof late,0xc0c6,0x51,LAST_EFFECT_MAP)) return false;
  out[0] = (Section){0xb969c,sizeof early,early};
  out[1] = (Section){0xf40c6,sizeof late,late};
  return true;
}
