#include "engine/landing.h"
#include "engine/ape_art.h"
#include "art.h"
#include "compress.h"
#include "engine/effect_maps.h"
#include "engine/melee.h"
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

static size_t encode_row(uint8_t *dst, size_t capacity, const BattleEffectMap *map, unsigned y) {
  const BattleEffectRow *row = &map->rows[y];
  size_t length = 4+2*row->count;
  if(length > capacity) return 0;
  word(dst,2*((map->top+y)*EFFECT_COLUMNS+row->left));
  for(unsigned x = 0; x < row->count; x++) word(dst+2+2*x,row->tiles[x]);
  word(dst+length-2,y+1 == map->height ? 0xffff : 0xfffe);
  return length;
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
      size_t length = encode_row(dst+cursor,capacity-cursor,map,y);
      if(!length) return false;
      cursor += length;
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

/* The engine and cartridge use the same effect-to-sheet mapping. */
static bool pack_effect_sheets(Section *out) {
  static const unsigned address[FX_SHEET_COUNT] = {
    [FX_CLIFF] = 0x0ed7b5,
    [FX_SPRAY] = 0x0ebac3,
    [FX_RUSH] = 0x0ea1f0,
    [FX_ROCKS] = 0x0eddc6,
    [FX_RADIAL] = 0x0ea6eb,
    [FX_SWIRLS] = 0x0eb1e3,
    [FX_DIAGONAL] = 0x0eba2c,
    [FX_FLIGHT] = 0x0e8000,
    [FX_STREAKS] = 0x0cef10,
    [FX_ENERGY] = 0x0ce194,
    [FX_ORBS] = 0x0ce4a0,
    [FX_SHARDS] = 0x0ce6d4,
    [FX_TRAINING] = 0x0e997d,
    [FX_BEAM] = 0x0ee4f2,
    [FX_SPIRAL] = 0x0eee45,
    [FX_IMPACT] = 0x0fed9a,
    [FX_LIGHTNING] = 0x0ff820,
    [FX_APPROACH] = 0x0ec57c,
    [FX_EXPLOSION] = 0x0e91f0,
    [FX_APE_BODY] = 0x0e867e,
    [FX_APE_ARM] = 0x0e8c93,
    [FX_SMOKE] = 0x0cdb00,
    [FX_FRAGMENTS] = 0x0fec79,
    [FX_APE_FACE] = 0x0fd730,
    [FX_APE_FACE_ALT] = 0x0fdeed,
    [FX_APE_BODY_ALT] = 0x0e8a1c,
    [FX_APE_ARM_ALT] = 0x0e8eed,
  };
  static uint8_t pointers[3*FX_SHEET_COUNT], sheets[EFFECT_COUNT];
  for(unsigned i = 0; i < FX_SHEET_COUNT; i++) {
    word(pointers+3*i,address[i]);
    pointers[3*i+2] = address[i] >> 16;
  }
  for(unsigned id = 0; id < EFFECT_COUNT; id++) sheets[id] = effect_sheet(id);
  out[0] = (Section){0x2e0b1,sizeof pointers,pointers};
  out[1] = (Section){0xe92b2,sizeof sheets,sheets};

  /* The other sheets are packed alongside their scene or fighter. */
  static const EffectSheet sheetsToPack[] = {
    FX_SWIRLS, FX_STREAKS, FX_ORBS, FX_SHARDS, FX_SPIRAL,
    FX_IMPACT, FX_LIGHTNING, FX_APPROACH, FX_FRAGMENTS
  };
  enum { COUNT = sizeof sheetsToPack/sizeof *sheetsToPack };
  _Static_assert(19+COUNT == EFFECT_MAP_SECTIONS, "effect section count");
  static uint8_t packed[COUNT][PACKED_CAPACITY(MAX_EFFECT_TILES*16)];
  SpriteTile tiles[MAX_EFFECT_TILES];
  for(unsigned i = 0; i < COUNT; i++) {
    EffectSheet sheet = sheetsToPack[i];
    const EffectArt *art = effect_art(sheet);
    if(!art || art->count > MAX_EFFECT_TILES || art->count*art->planes > MAX_EFFECT_TILES*2)
      return false;
    for(unsigned t = 0; t < art->count; t++)
      if(!read_indexed_tile(tiles[t],(const char *)art->tiles[t],9)) return false;
    size_t size = compress_tiles(tiles,art->count,art->planes,packed[i]);
    if(!size) return false;
    unsigned offset = (address[sheet] >> 16)*0x8000 + (address[sheet] & 0x7fff);
    out[2+i] = (Section){offset,size,packed[i]};
  }
  return true;
}

/* The two directories point into the same bank. Each head starts at
 * its position in a 32-column screen, then wraps at the right edge. */
static bool pack_flight_patterns(Section *out) {
  static uint8_t data[0x86ac-0x8000];
  unsigned cursor = 4*FLIGHT_PATTERNS;
  for(unsigned slot = 0; slot < FLIGHT_PATTERNS; slot++) {
    unsigned id = NARROW_SHOT+slot;
    if(id == 0x18) continue;
    const FlightPattern *pattern = flight_pattern(id,false);
    if(!pattern || !pattern->width || pattern->width > 32) return false;
    unsigned count = pattern->width*pattern->height;
    if(cursor+4+count*2 > sizeof data) return false;
    word(data+2*slot,0x8000+cursor);
    word(data+cursor,2*(32*(pattern->top+1)-pattern->width));
    cursor += 2;
    for(unsigned i = 0; i < count; i++, cursor += 2) word(data+cursor,pattern->head[i]);
    word(data+cursor,0xffff);
    cursor += 2;
    word(data+2*(FLIGHT_PATTERNS+slot),0x8000+cursor);
    for(unsigned side = 0; side <= (id == 0x17); side++) {
      const FlightPattern *flight = flight_pattern(id,side);
      count = flight->period*flight->trailHeight;
      if(cursor+4+count*2 > sizeof data) return false;
      word(data+cursor,2*flight->trailHeight);
      word(data+cursor+2,flight->period);
      cursor += 4;
      for(unsigned i = 0; i < count; i++, cursor += 2) word(data+cursor,flight->trail[i]);
    }
    if(id == 0x19) {
      /* Two stationary layouts use the ordinary row-list format. */
      for(unsigned large = 0; large < 2; large++) {
        if(cursor != (large ? 0x464 : 0x3ec)) return false;
        const BattleEffectMap *map = stationary_beam(large);
        for(unsigned y = 0; y < map->height; y++) {
          size_t length = encode_row(data+cursor,sizeof data-cursor,map,y);
          if(!length) return false;
          cursor += length;
        }
      }
    }
  }
  /* The last pair of pointers selects two raw groups of 20 and 2 tiles. */
  if(cursor+44 != sizeof data) return false;
  word(data+2*8,0x8000+cursor);
  word(data+2*(FLIGHT_PATTERNS+8),0x8000+cursor+40);
  for(unsigned i = 0; i < 22; i++) word(data+cursor+2*i,flightTip[i/4][i%4]);
  *out = (Section){0xb8000,sizeof data,data};
  return true;
}

/* Both landing animations start with the same splash. The other
 * six frames use separate row lists, with blank rows pointing back
 * to the shared empty glow strip. */
static bool pack_landings(Section *out) {
  static uint8_t debris[0x91b5-0x8ed4], rocks[0x93ed-0x92b1];
  unsigned next = 0x9018-0x8ed4;
  for(unsigned water = 0; water < 2; water++) {
    unsigned table = water ? 0x8f8c-0x8ed4 : 0;
    for(unsigned phase = 0; phase < 4; phase++) {
      unsigned start = phase ? table+8+44*(phase-water) : 8;
      word(debris+table+phase*2,0x8ed4+start);
      if(water && !phase) continue;
      for(unsigned y = 0; y < 22; y++) {
        uint16_t cells[12];
        unsigned count = debris_row(!water,phase,y,cells);
        word(debris+start+2*y,count ? 0x8ed4+next : 0x8c39);
        if(!count) continue;
        if(next+1+count > sizeof debris) return false;
        debris[next++] = 16-count;
        for(unsigned x = 0; x < count; x++) debris[next++] = cells[x] & 255;
      }
    }
  }
  if(next != sizeof debris) return false;
  out[0] = (Section){0x80ed4,sizeof debris,debris};
  out[1] = (Section){0x811b5,sizeof cliffFace,&cliffFace[0][0]};
  next = 2*ROCK_LAYOUTS;
  for(unsigned i = 0; i < ROCK_LAYOUTS; i++) {
    const RockLayout *rock = &rockLayouts[i];
    if(next+2+4*rock->count > sizeof rocks) return false;
    word(rocks+2*i,0x92b1+next);
    rocks[next++] = 1; /* 16-pixel pieces */
    for(int j = 0; j < rock->count; j++) {
      RockPiece piece = rock->pieces[j];
      rocks[next++] = piece.y;
      rocks[next++] = piece.tile;
      rocks[next++] = i < FIRST_CHIP ? 0x30 : 0x10;
      rocks[next++] = piece.x;
    }
    rocks[next++] = 0x80;
  }
  out[2] = (Section){0x812b1,sizeof rocks,rocks};
  return next == sizeof rocks;
}

static void pack_rush(Section *out) {
  static uint8_t data[4*15+16];
  memcpy(data,rushAura,sizeof rushAura);
  /* A single eight-cell column trails the reflected halves. */
  for(unsigned y = 0; y < 8; y++) {
    unsigned tile = rushAura[y < 4 ? y : 7-y][14];
    word(data+sizeof rushAura+2*y,tile && y >= 4 ? tile|0x8000 : tile);
  }
  *out = (Section){0x80cf0,sizeof data,data};
}

/* The original sprite lists are stored in a different order from
 * their directory. The seven smoke poses precede the energy balls. */
static bool pack_effect_poses(Section *out) {
  static const uint8_t order[] = {
    39,29,30,31,32,33,34,35,0,1,2,3,4,5,6,7,8,9,10,11,
    12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,38,36,37
  };
  _Static_assert(sizeof order == EFFECT_POSES, "effect pose count");
  static uint8_t data[0x81c];
  size_t cursor = 2*EFFECT_POSES;
  for(unsigned i = 0; i < EFFECT_POSES; i++) {
    unsigned id = order[i];
    const ActorPose *pose = &effectPoses[id];
    if(!pose->count || cursor+4*pose->count+2 > sizeof data) return false;
    word(data+2*id,0x8000+cursor);
    data[cursor++] = pose->large;
    for(unsigned j = 0; j < pose->count; j++) {
      SpritePart part = pose->parts[j];
      data[cursor++] = part.dy;
      data[cursor++] = part.tile;
      data[cursor++] = part.attributes;
      data[cursor++] = part.dx;
    }
    data[cursor++] = 0x80;
  }
  *out = (Section){0xd8000,sizeof data,data};
  return cursor == sizeof data;
}

static void pack_rock_motion(Section *out) {
  static uint8_t flight[5*ROCK_COUNT], delays[ROCK_COUNT], positions[1+5*ROCK_COUNT];
  positions[0] = 0x80;
  for(unsigned i = 0; i < ROCK_COUNT; i++) {
    const RockMotion *rock = &rockMotion[i];
    flight[5*i] = 2*rock->layout;
    word(flight+5*i+1,rock->dy);
    word(flight+5*i+3,rock->dx);
    delays[i] = rock->delay;
    positions[1+5*i] = i < FIRST_CHIP ? 0xfe : 0xff;
    word(positions+2+5*i,rock->y);
    word(positions+4+5*i,rock->x);
  }
  out[0] = (Section){0xe8968,sizeof flight,flight};
  out[1] = (Section){0xe89f8,sizeof delays,delays};
  out[2] = (Section){0xe8a0d,sizeof positions,positions};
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
  pack_rock_motion(out+14);
  /* The recap and melee sections already include the other four maps. */
  const BattleBackdrop extra[] = {COLUMN_BANDS,HORIZONTAL_BANDS,OFFSET_BURST,DIAGONAL_BAND,COLOR_RINGS};
  for(unsigned i = 0; i < sizeof extra/sizeof *extra; i++) {
    out[3+i] = pack_backdrop(extra[i]);
    if(!out[3+i].length) return false;
  }
  pack_rush(out+8);
  return pack_landings(out+9) && pack_flight_patterns(out+12) &&
         pack_effect_poses(out+13) && pack_effect_sheets(out+17);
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
  static uint8_t layouts[0xbc179-0xbba59], colors[256];
  static uint8_t sheets[6][PACKED_CAPACITY(32*APE_SHEET_TILES)];
  const unsigned offsets[] = {0x7067e,0x70a1c,0x70c93,0x70eed,0x7d730,0x7deed};
  if(!pack_ape_layouts(layouts,sizeof layouts)) return false;
  out[0] = (Section){0xbba59,sizeof layouts,layouts};
  for(unsigned i = 0; i < 4; i++) word(colors+2*i,burst_colors[0][i]);
  for(unsigned i = 0; i < 64; i++) word(colors+128+2*i,apeBodyColors[i]);
  out[1] = (Section){0x46d00,sizeof colors,colors};
  SpriteTile tiles[APE_SHEET_TILES];
  for(unsigned i = 0; i < 6; i++) {
    unsigned count = i < APE_LAYERS ? load_ape_layer(tiles,i) : load_ape_face(tiles,i == 4);
    size_t length = compress_tiles(tiles,count,i < APE_LAYERS ? 2 : 4,sheets[i]);
    if(!length) return false;
    out[2+i] = (Section){offsets[i],length,sheets[i]};
  }
  return true;
}
