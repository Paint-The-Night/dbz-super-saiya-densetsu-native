#include "art.h"
#include <string.h>

/* The original cartridge places the blocks in several banks. The game
 * engine itself uses only the names in sprites.h. */
#include "sprite_addresses.inc"

enum { MAX_RAW = MAX_BLOCK_TILES*32, MAX_PACKED = 2+MAX_RAW+MAX_RAW/8,
       LOOKAHEAD = 18, HISTORY = MAX_RAW+LOOKAHEAD };

static void write16(uint8_t *p, unsigned value) {
  p[0] = value;
  p[1] = value >> 8;
}

/* One search tree per leading byte. Store indices plus one so that
 * zero denotes an empty branch. No eviction is needed here because
 * every standing sprite block fits inside the 4095-byte window. */
typedef struct {
  uint8_t bytes[HISTORY+LOOKAHEAD];
  unsigned root[256], child[HISTORY][2];
} Dictionary;

typedef struct { unsigned length, distance; } Match;

static Match insert(Dictionary *dict, unsigned at) {
  const uint8_t *key = dict->bytes+at;
  unsigned *link = &dict->root[key[0]];
  Match best = {0};
  while(*link) {
    unsigned other = *link-1;
    const uint8_t *candidate = dict->bytes+other;
    unsigned length = 1;
    while(length < LOOKAHEAD && key[length] == candidate[length]) length++;
    /* Keep the first equal-length match along the search path. Replace
     * a complete match with the newer occurrence for subsequent runs. */
    if(length > best.length) best = (Match){length, at-other};
    if(length == LOOKAHEAD) {
      memcpy(dict->child[at], dict->child[other], sizeof dict->child[at]);
      break;
    }
    link = &dict->child[other][key[length] > candidate[length]];
  }
  *link = at+1;
  return best;
}

static size_t compress_tiles(unsigned block, uint8_t output[MAX_PACKED]) {
  SpriteTile tiles[MAX_BLOCK_TILES];
  unsigned count = read_sprite_block(block, tiles, MAX_BLOCK_TILES);
  if(!count) return 0;
  Dictionary dict = {0};
  uint8_t *data = dict.bytes+LOOKAHEAD;
  /* The decompressor interleaves planes after expanding a block.
   * Write eight rows of each plane in the pre-interleave order. */
  for(unsigned t = 0; t < count; t++)
    for(unsigned plane = 0; plane < 4; plane++)
      for(unsigned y = 0; y < 8; y++)
        for(unsigned x = 0; x < 8; x++)
          data[32*t+8*plane+y] |= ((tiles[t][y][x] >> plane) & 1) << (7-x);

  unsigned length = count*32, cursor = 0;
  write16(output, length);
  size_t used = 2;
  /* Seed the dictionary with zero prefixes from shortest to longest. */
  for(unsigned i = LOOKAHEAD; i > 0; i--) insert(&dict, i-1);
  while(cursor < length) {
    size_t flags = used++;
    output[flags] = 0;
    for(unsigned bit = 1; bit <= 128 && cursor < length; bit *= 2) {
      Match match = insert(&dict, cursor+LOOKAHEAD);
      if(match.length > length-cursor) match.length = length-cursor;
      if(match.length < 3) {
        output[flags] |= bit;
        output[used++] = data[cursor++];
      } else {
        write16(output+used, match.distance*16 + match.length-3);
        used += 2;
        for(unsigned i = 1; i < match.length; i++) insert(&dict, cursor+LOOKAHEAD+i);
        cursor += match.length;
      }
    }
  }
  return used;
}

static Section section(unsigned address, size_t length, const uint8_t *bytes) {
  size_t start = (address>>16)*32768u + (address&32767);
  return (Section){start, length, bytes};
}

/* The builder consumes the returned sections before the next call. */
size_t pack_sprite_sections(Section *sections) {
  static uint8_t shapes[0x12a94-0x12597], entries[REV1_ENEMIES*4];
  static uint8_t palettes[COLOR_SET_COUNT][32], compressed[TILE_BLOCK_COUNT][MAX_PACKED];
  static uint8_t lists[SHEET_COUNT][2*(MAX_POSE_BLOCKS+1)], pointers[SHEET_COUNT][3];
  unsigned shapeAddress[SHAPE_COUNT] = {0};
  size_t cursor = 2*REV1_ENEMIES, count = 0;
  for(unsigned i = 1; i < SHAPE_COUNT; i++) {
    const EnemyShape *shape = &fighter_shapes[i];
    unsigned length = shape->width*shape->height;
    if(!length || length > sizeof shape->tiles || cursor+length+2 > sizeof shapes) return 0;
    shapeAddress[i] = 0xa597+cursor;
    shapes[cursor++] = shape->width;
    shapes[cursor++] = shape->height;
    memcpy(shapes+cursor, shape->tiles, length);
    cursor += length;
  }
  if(cursor != sizeof shapes) return 0;
  for(unsigned i = 0; i < REV1_ENEMIES; i++) {
    FighterSprite sprite = fighter_sprites[i];
    if(sprite.shape >= SHAPE_COUNT || sprite.colors >= COLOR_SET_COUNT ||
       sprite.sheet >= SHEET_COUNT) return 0;
    write16(shapes+2*i, shapeAddress[sprite.shape]);
    unsigned palette = palette_address[sprite.colors];
    write16(entries+4*i, palette);
    entries[4*i+2] = palette>>16;
    entries[4*i+3] = sprite.sheet;
  }
  sections[count++] = section(0x02a597, sizeof shapes, shapes);
  sections[count++] = section(0x1ecb06, sizeof entries, entries);
  for(unsigned i = 1; i < COLOR_SET_COUNT; i++) {
    for(unsigned j = 0; j < 16; j++) write16(palettes[i]+2*j, fighter_colors[i][j]);
    sections[count++] = section(palette_address[i], 32, palettes[i]);
  }
  for(unsigned i = 0; i < TILE_BLOCK_COUNT; i++) {
    size_t size = compress_tiles(i, compressed[i]);
    if(!size) return 0;
    sections[count++] = section(tile_address[i], size, compressed[i]);
  }

  /* Entry 23 selects the standing list. Alternate Gohan and Vegeta
   * sheets reuse the original pointer and list, so emit each once. */
  for(unsigned i = 0; i < SHEET_COUNT; i++) {
    if(!standing_address[i].list) continue;
    const StandingPose *pose = &standing_poses[i];
    unsigned list = standing_address[i].list;
    if(!pose->count || pose->count > MAX_POSE_BLOCKS) return 0;
    write16(pointers[i], list);
    pointers[i][2] = list>>16;
    sections[count++] = section(standing_address[i].table+23*3, 3, pointers[i]);
    for(unsigned j = 0; j < pose->count; j++) {
      if(pose->blocks[j] >= TILE_BLOCK_COUNT) return 0;
      unsigned tile = tile_address[pose->blocks[j]];
      if((tile>>16) != (list>>16)) return 0;
      write16(lists[i]+2*j, tile);
    }
    write16(lists[i]+2*pose->count, 0);
    sections[count++] = section(list, 2*(pose->count+1), lists[i]);
  }
  return count;
}
