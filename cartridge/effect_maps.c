#include "engine/ape_art.h"
#include "art.h"
#include "compress.h"
#include "engine/effect_maps.h"
#include <string.h>

static void word(uint8_t *dst, unsigned value) {
  dst[0] = value;
  dst[1] = value >> 8;
}

/* The graphics decoder expands eight low bytes followed by eight high bytes. */
size_t pack_battle_layer(const uint16_t *cells, size_t count, uint8_t *packed) {
  uint8_t raw[2*BACKDROP_CELLS];
  if(!count || count > BACKDROP_CELLS || count%8) return 0;
  for(unsigned i = 0; i < count; i++) {
    unsigned at = i/8*16+i%8;
    raw[at] = cells[i];
    raw[at+8] = cells[i]>>8;
  }
  return pack_graphics(raw,2*count,packed);
}

static size_t encode_screen(unsigned id, uint8_t *dst, size_t capacity) {
  uint16_t screen[EFFECT_ROWS][EFFECT_COLUMNS] = {0};
  uint16_t cells[EFFECT_ROWS*EFFECT_COLUMNS];
  uint8_t packed[PACKED_CAPACITY(sizeof screen)];
  if(!apply_battle_effect(screen,id)) return 0;
  memcpy(cells,screen,sizeof cells);
  size_t size = pack_battle_layer(cells,EFFECT_ROWS*EFFECT_COLUMNS,packed);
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

static const unsigned backdropOffsets[BATTLE_BACKDROPS] = {
  0x006fe3,0xb86ac,0xb87fb,0xb8aea,0xb8c2f,0xb8d3e,0xb9033,0xb91d4,0xb92ee
};

Section pack_backdrop(BattleBackdrop id) {
  uint16_t cells[BACKDROP_CELLS];
  static uint8_t packed[BATTLE_BACKDROPS][PACKED_CAPACITY(sizeof cells)];
  size_t count = battle_backdrop(id,cells);
  if(!count) return (Section){0};
  return (Section){backdropOffsets[id],pack_battle_layer(cells,count,packed[id]),packed[id]};
}

/* Effect IDs select shared graphics independently of their layouts.
 * Unidentified sheets retain a bank/address suffix. */
static void pack_effect_sheets(Section *directory, Section *lookup) {
  enum Sheet {
    Cliff, Spray, Rush, Rocks, Radial, Scene0EB1,
    Diagonal, Flight, Sprite0CEF, Energy, Sprite0CE4, Sprite0CE6,
    Training, Beam, Beam0EEE, Sprite0FED, Sprite0FF8, Scene0EC5,
    Explosion, ApeBody, ApeArm, Smoke, Sprite0FEC, ApeFace,
    ApeFaceAlt, ApeBodyAlt, ApeArmAlt,
    SheetCount
  };
  static const unsigned address[SheetCount] = {
    [Cliff] = 0x0ed7b5,
    [Spray] = 0x0ebac3,
    [Rush] = 0x0ea1f0,
    [Rocks] = 0x0eddc6,
    [Radial] = 0x0ea6eb,
    [Scene0EB1] = 0x0eb1e3,
    [Diagonal] = 0x0eba2c,
    [Flight] = 0x0e8000,
    [Sprite0CEF] = 0x0cef10,
    [Energy] = 0x0ce194,
    [Sprite0CE4] = 0x0ce4a0,
    [Sprite0CE6] = 0x0ce6d4,
    [Training] = 0x0e997d,
    [Beam] = 0x0ee4f2,
    [Beam0EEE] = 0x0eee45,
    [Sprite0FED] = 0x0fed9a,
    [Sprite0FF8] = 0x0ff820,
    [Scene0EC5] = 0x0ec57c,
    [Explosion] = 0x0e91f0,
    [ApeBody] = 0x0e867e,
    [ApeArm] = 0x0e8c93,
    [Smoke] = 0x0cdb00,
    [Sprite0FEC] = 0x0fec79,
    [ApeFace] = 0x0fd730,
    [ApeFaceAlt] = 0x0fdeed,
    [ApeBodyAlt] = 0x0e8a1c,
    [ApeArmAlt] = 0x0e8eed,
  };
  /* Each entry starts a run that lasts until the next effect ID. */
  static const struct { uint8_t first, sheet; } runs[] = {
    {0x00,Cliff}, {0x02,Spray}, {0x04,Rush}, {0x06,Rocks},
    {0x07,Diagonal}, {0x09,Radial}, {0x0a,Diagonal}, {0x0c,Radial},
    {0x0d,Diagonal}, {0x0f,Scene0EB1}, {0x10,Flight}, {0x1c,Rush},
    {0x1f,Diagonal}, {0x20,Sprite0CEF}, {0x21,Energy}, {0x24,Sprite0CEF},
    {0x25,Sprite0CE4}, {0x28,Training}, {0x2d,Energy}, {0x30,Beam},
    {0x3c,Beam0EEE}, {0x48,Sprite0FED}, {0x4e,Beam}, {0x4f,Sprite0FF8},
    {0x51,Scene0EC5}, {0x65,Sprite0CE6}, {0x67,Energy}, {0x69,Sprite0CE6},
    {0x6a,Energy}, {0x6b,Sprite0CEF}, {0x6c,Sprite0CE6}, {0x6e,Sprite0CEF},
    {0x6f,Sprite0CE6}, {0x70,Energy}, {0x74,Sprite0CEF}, {0x75,Energy},
    {0x76,Flight}, {0x77,Energy}, {0x78,Rocks}, {0x7b,Sprite0CE4},
    {0x7d,Energy}, {0x7f,Sprite0CEF}, {0x80,Cliff}, {0x81,Energy},
    {0x83,Explosion}, {0x8a,Flight}, {0x8c,Energy}, {0x8e,Sprite0CE6},
    {0x8f,Energy}, {0x90,Sprite0CE6}, {0x91,ApeBody}, {0x92,ApeBodyAlt},
    {0x93,ApeArm}, {0x94,ApeArmAlt}, {0x95,Smoke}, {0x96,Sprite0FEC},
    {0x97,ApeFace}, {0x98,ApeFaceAlt}, {0x99,Smoke}, {0x9a,Flight},
    {0x9b,Energy},
  };
  static uint8_t pointers[3*SheetCount], sheets[0x9c];
  for(unsigned i = 0; i < SheetCount; i++) {
    word(pointers+3*i,address[i]);
    pointers[3*i+2] = address[i] >> 16;
  }
  unsigned run = 0;
  for(unsigned id = 0; id < sizeof sheets; id++) {
    if(run+1 < sizeof runs/sizeof *runs && id == runs[run+1].first) run++;
    sheets[id] = runs[run].sheet;
  }
  *directory = (Section){0x2e0b1,sizeof pointers,pointers};
  *lookup = (Section){0xe92b2,sizeof sheets,sheets};
}

bool pack_effect_maps(Section out[EFFECT_MAP_SECTIONS]) {
  static uint8_t early[0xbba59-0xb969c], late[0xf4b06-0xf40c6];
  if(!encode_bank(early,sizeof early,0x969c,FIRST_EFFECT_MAP,0x50) ||
     !encode_bank(late,sizeof late,0xc0c6,0x51,LAST_EFFECT_MAP)) return false;
  out[0] = (Section){0xb969c,sizeof early,early};
  out[1] = (Section){0xf40c6,sizeof late,late};
  static uint8_t directory[3*BATTLE_BACKDROPS];
  for(unsigned i = 0; i < BATTLE_BACKDROPS; i++) {
    unsigned offset = backdropOffsets[i];
    word(directory+3*i,0x8000 | (offset & 0x7fff));
    directory[3*i+2] = offset/0x8000;
  }
  out[2] = (Section){0x2f886,sizeof directory,directory};
  /* The recap and melee sections already include the other four maps. */
  const BattleBackdrop extra[] = {COLUMN_BANDS,HORIZONTAL_BANDS,OFFSET_BURST,DIAGONAL_BAND,COLOR_RINGS};
  for(unsigned i = 0; i < sizeof extra/sizeof *extra; i++) {
    out[3+i] = pack_backdrop(extra[i]);
    if(!out[3+i].length) return false;
  }
  pack_effect_sheets(&out[8],&out[9]);
  return true;
}


/* Seven sprite layouts (five faces and two detached parts), followed
 * by the two body/arm pairs. Each directory uses bank-local pointers. */
static bool pack_ape_layouts(uint8_t *out, size_t capacity) {
  size_t pos = 2*APE_LAYOUTS;
  for(unsigned i = 0; i < APE_LAYOUTS; i++) {
    const ApeLayout *layout = &apeLayouts[i];
    if(pos+2+4*layout->count > capacity) return false;
    word(out+2*i,0xba59+pos);
    out[pos++] = layout->size == 16;
    for(unsigned j = 0; j < layout->count; j++) {
      ApePiece piece = layout->pieces[j];
      out[pos++] = piece.y;
      word(out+pos,piece.tile);
      pos += 2;
      out[pos++] = piece.x;
    }
    out[pos++] = 0x80;
  }
  size_t directory = pos;
  pos += 2*APE_LAYERS;
  if(pos > capacity) return false;
  for(unsigned i = 0; i < APE_LAYERS; i++) {
    const BattleEffectMap *map = &apeMaps[i];
    word(out+directory+2*i,0xba59+pos);
    for(unsigned y = 0; y < map->height; y++) {
      const BattleEffectRow *row = &map->rows[y];
      if(pos+4+2*row->count > capacity) return false;
      word(out+pos,2*((map->top+y)*EFFECT_COLUMNS+row->left));
      pos += 2;
      for(unsigned x = 0; x < row->count; x++,pos += 2) word(out+pos,row->tiles[x]);
      word(out+pos,y+1 == map->height ? 0xffff : 0xfffe);
      pos += 2;
    }
  }
  if(pos+32 != capacity) return false;
  for(unsigned i = 0; i < 16; i++) word(out+pos+2*i,apeFaceColors[i]);
  return true;
}

bool pack_ape_art(Section out[APE_SECTIONS]) {
  static uint8_t layouts[0xbc179-0xbba59], colors[128];
  static uint8_t sheets[6][PACKED_CAPACITY(32*APE_SHEET_TILES)];
  const unsigned offsets[] = {0x7067e,0x70a1c,0x70c93,0x70eed,0x7d730,0x7deed};
  if(!pack_ape_layouts(layouts,sizeof layouts)) return false;
  out[0] = (Section){0xbba59,sizeof layouts,layouts};
  for(unsigned i = 0; i < 64; i++) word(colors+2*i,apeBodyColors[i]);
  out[1] = (Section){0x46d80,sizeof colors,colors};
  SpriteTile tiles[APE_SHEET_TILES];
  for(unsigned i = 0; i < 6; i++) {
    unsigned count = i < APE_LAYERS ? load_ape_layer(tiles,i) : load_ape_face(tiles,i == 4);
    size_t length = compress_tiles(tiles,count,i < APE_LAYERS ? 2 : 4,sheets[i]);
    if(!length) return false;
    out[2+i] = (Section){offsets[i],length,sheets[i]};
  }
  return true;
}
