#include "compress.h"
#include "engine/battle_screen.h"
#include "art.h"
#include <string.h>

/* The original cartridge places the blocks in several banks. The game
 * engine itself uses only the names in sprites.h. */
#include "sprite_addresses.inc"

enum { MAX_RAW = MAX_BLOCK_TILES*32, MAX_PACKED = PACKED_CAPACITY(MAX_RAW) };

static void write16(uint8_t *p, unsigned value) {
  p[0] = value;
  p[1] = value >> 8;
}

bool read_indexed_tile(SpriteTile tile, const char *pixels, unsigned stride) {
  for(unsigned y = 0; y < 8; y++)
    for(unsigned x = 0; x < 8; x++) {
      char ink = pixels[y*stride+x];
      if(ink != '.' && (ink < 'A' || ink > 'O')) return false;
      tile[y][x] = ink == '.' ? 0 : ink-'A'+1;
    }
  return true;
}

size_t compress_tiles(SpriteTile *tiles, unsigned count, unsigned planes, uint8_t *output) {
  uint8_t data[SKY_TILES*32] = {0};
  if(!count || count > SKY_TILES || (planes != 2 && planes != 4)) return 0;
  /* The game interleaves planes after expanding a block. */
  for(unsigned t = 0; t < count; t++)
    for(unsigned plane = 0; plane < planes; plane++)
      for(unsigned y = 0; y < 8; y++)
        for(unsigned x = 0; x < 8; x++)
          data[(planes*t+plane)*8+y] |= ((tiles[t][y][x] >> plane) & 1) << (7-x);
  return pack_graphics(data, count*planes*8, output);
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
  static uint8_t hits[2][SHEET_COUNT][3], parts[2][SHEET_COUNT][6];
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
    SpriteTile tiles[MAX_BLOCK_TILES];
    unsigned length = read_sprite_block(i, tiles, MAX_BLOCK_TILES);
    size_t size = compress_tiles(tiles, length, 4, compressed[i]);
    if(!size) return 0;
    sections[count++] = section(tile_address[i], size, compressed[i]);
  }

  /* Entry 23 selects the standing list. Alternate Gohan and Vegeta
   * sheets reuse the original pointer and list, so emit each once. */
  for(unsigned i = 0; i < SHEET_COUNT; i++) {
    if(!standing_address[i].list) continue;
    /* Sideways and falling poses use either a direct pointer or a
     * bank-local list of two blocks followed by a zero terminator. */
    for(unsigned k = 0; k < 2; k++) {
      const FighterPose *pose = k ? &falling_poses[i] : &crash_poses[i];
      unsigned source = k ? falling_lists[i] : crash_lists[i];
      if(source) {
        if(pose->count != 2) return 0;
        for(unsigned j = 0; j < 2; j++) {
          unsigned block = tile_address[pose->blocks[j]];
          if((block>>16) != (source>>16)) return 0;
          write16(parts[k][i]+2*j,block);
        }
        sections[count++] = section(source,6,parts[k][i]);
      } else {
        if(pose->count != 1) return 0;
        source = tile_address[pose->blocks[0]];
      }
      write16(hits[k][i],source);
      hits[k][i][2] = source>>16;
      sections[count++] = section(standing_address[i].table+(3+k)*3,3,hits[k][i]);
    }
    const FighterPose *pose = &standing_poses[i];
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

/* Each card component starts with its width and height minus one,
 * followed by two reserved zero bytes. */
static void card_header(uint8_t *dst, unsigned width, unsigned height) {
  dst[0] = width-1;
  dst[1] = height-1;
  dst[2] = dst[3] = 0;
}

bool pack_screen_sections(Section sections[SCREEN_SECTIONS]) {
  static uint8_t cards[0x15d52-0x15c62], fontData[PACKED_CAPACITY(FONT_TILES*16)];
  static uint8_t skyData[PACKED_CAPACITY(SKY_TILES*32)], mapData[PACKED_CAPACITY(2048)];
  static uint8_t skyColors[64], textColors[64];
  TextFont font;
  SpriteTile tiles[SKY_TILES];
  uint8_t map[2048];
  if(!load_text_font(&font) || !load_sky_tiles(tiles)) return false;
  size_t fontSize = compress_tiles(font.pixels, FONT_TILES, 2, fontData);
  size_t skySize = compress_tiles(tiles, SKY_TILES, 4, skyData);
  for(unsigned y = 0; y < 32; y++)
    for(unsigned x = 0; x < 32; x++) {
      SkyCell cell = sky_map[y][x];
      if(cell.tile >= 1024 || cell.palette >= 8) return false;
      write16(map+2*(32*y+x), cell.tile | cell.palette<<10 | (cell.mirror ? 0x4000 : 0));
    }
  size_t mapSize = pack_graphics(map, sizeof map, mapData);
  if(!fontSize || !skySize || !mapSize) return false;
  for(unsigned i = 0; i < 32; i++) {
    write16(textColors+2*i, text_colors[i/4][i%4]);
    write16(skyColors+2*i, sky_colors[i/16][i%16]);
  }

  uint8_t *p = cards;
  for(unsigned i = 0; i < 16; i++, p += 8) {
    card_header(p, 2, 2);
    memcpy(p+4, i < 8 ? attack_symbols[i] : defense_symbols[i-8], 4);
  }
  for(unsigned i = 0; i < 7; i++, p += 12) {
    card_header(p, 2, 2);
    for(unsigned j = 0; j < 4; j++)
      write16(p+4+2*j, 0x2000 | suit_symbols[i].palette<<10 | suit_symbols[i].tiles[j]);
  }
  card_header(p, 4, 6);
  memcpy(p+4, card_frame, sizeof card_frame);
  sections[0] = section(0x02dc62, sizeof cards, cards);
  sections[1] = section(0x088000, fontSize, fontData);
  sections[2] = section(0x08dd44, sizeof textColors, textColors);
  sections[3] = section(0x08df84, sizeof skyColors, skyColors);
  sections[4] = section(0x0983fa, skySize, skyData);
  sections[5] = section(0x0ae1d0, mapSize, mapData);
  return true;
}
