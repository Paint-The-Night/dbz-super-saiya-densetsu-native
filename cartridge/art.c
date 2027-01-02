#include "compress.h"
#include "engine/battle_screen.h"
#include "engine/landing.h"
#include "art.h"
#include <string.h>

/* The original cartridge places the blocks in several banks. The game
 * engine itself uses only the names in sprites.h. */
#include "sprite_addresses.inc"
#include "offset_addresses.inc"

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
  if((planes != 2 && planes != 4) || !count || count > sizeof data/(8*planes)) return 0;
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
  static uint8_t shapes[0x12a94-0x12597], entries[(REV1_ENEMIES+1)*4];
  static uint8_t palettes[COLOR_SET_COUNT][32], compressed[TILE_BLOCK_COUNT][MAX_PACKED];
  static uint8_t lists[DRAWING_COUNT][2*(MAX_POSE_BLOCKS+1)], pointers[SHEET_COUNT][3*SHEET_SLOTS];
  static uint8_t directory[6*SHEET_COUNT];
  unsigned sources[DRAWING_COUNT] = {0};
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
  /* Bubbles has a sprite entry but no ordinary enemy shape or stats. */
  uint8_t *bubbles = entries+4*REV1_ENEMIES;
  write16(bubbles,palette_address[COLORS_BUBBLES]);
  bubbles[2] = palette_address[COLORS_BUBBLES]>>16;
  bubbles[3] = SHEET_BUBBLES;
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

  /* Standalone blocks outside the indexed pose lists. */
  static const struct {
    unsigned address, count;
    char rows[24][9];
  } extra[] = {
    {0x10f25d, 2, {
      "AAAKAAAB","JJJAJAJA","AAAJAAJA","AAAAAAJA",
      "AJJJEAAA","JAAAKKKK","AABBAAAA","ABBBBBBB",
      "BBCA....","DCDA....","CCDA....","AAA.....",
      "........","AAA.....","KKKA....","AAAA....",
    }},
    {0x17d6d6, 2, {
      "....ALKK","...ALKKK","..ALKKKK","..ALKKKK",
      ".ALKLKKK",".AKKLLLL","ALKKKLLL","AKKKKKLL",
      "KKKKLLA.","KKKLLLA.","KKKLLA..","KLLLA...",
      "LLLA....","LAA.....","A.......","A.......",
    }},
    {0x1ced85, 3, {
      "FFGGFGFA","FFGGGFAF","GGGGGAAG","GGGAAGFA",
      "AAAAGGGF","..ALAGGF",".ALLAGGG",".ALLAGGG",
      "FFEEFA..","FFEEGA..","EEEGGA..","GFFAAA..",
      "FFAGA...","FGGGA...","GGAA....","AA......",
      ".ALMLAAA",".ALLMLA.","..ALMMA.","..ALMA..",
      "...AMA..","....A...","........","........",
    }},
    {0x1ff25a, 2, {
      "DDDDDEA.","DDDBDDBA","DBBEDDEA","EEEEDDEA",
      "AAEDEEEA","AEDEEAA.","EEEAALHA","AAAKKLHA",
      "KKKKLGA.","KKKFGGA.","KKKGGA..","KKFGGA..",
      "KKGGA...","KGGGA...","LGGA....","AAA.....",
    }},
    {0x1ff2de, 3, {
      "..AAAAA.","AAEEEEEA","EEDDDDDD","DDDDDDDD",
      "DDEEEDDD","EEEEEEED","EEAAAEEE","AA...AAA",
      "........","........","........","........",
      ".......A","......AE",".....AAA","....AAKK",
      ".AEBDDDD",".AEBBDDD","AEDEDDEE","ADBBEEDD",
      "EDDDDEEE","DEDDEEAA","AEEEAA..","KAEEA...",
    }},
  };
  enum { EXTRA_COUNT = sizeof extra / sizeof *extra };
  static uint8_t packed[EXTRA_COUNT][PACKED_CAPACITY(96)];
  for(unsigned i = 0; i < EXTRA_COUNT; i++) {
    SpriteTile tiles[3];
    for(unsigned j = 0; j < extra[i].count; j++)
      if(!read_indexed_tile(tiles[j],(const char *)extra[i].rows+8*9*j,9)) return 0;
    size_t size = compress_tiles(tiles,extra[i].count,4,packed[i]);
    if(!size) return 0;
    sections[count++] = section(extra[i].address,size,packed[i]);
  }

  /* A single block is addressed directly. Multi-part drawings use a
   * zero-terminated list of pointers in the same bank as the blocks. */
  for(unsigned i = 1; i < DRAWING_COUNT; i++) {
    const FighterPose *pose = &drawings[i];
    if(!pose->count || pose->count > MAX_POSE_BLOCKS) return 0;
    unsigned list = pose_lists[i];
    if((pose->count > 1) != (list != 0)) return 0;
    for(unsigned j = 0; j < pose->count; j++) {
      if(pose->blocks[j] >= TILE_BLOCK_COUNT) return 0;
      unsigned block = tile_address[pose->blocks[j]];
      if(!list) sources[i] = block;
      else {
        if((block>>16) != (list>>16)) return 0;
        write16(lists[i]+2*j,block);
      }
    }
    if(list) {
      sources[i] = list;
      write16(lists[i]+2*pose->count,0);
      sections[count++] = section(list,2*(pose->count+1),lists[i]);
    }
  }
  for(unsigned i = 0; i < SHEET_COUNT; i++) {
    unsigned sheet = base_fighter_sheet(i);
    unsigned tiles = sheet_address[sheet], layout = layout_address[sheet];
    if(!tiles || !layout) return 0;
    write16(directory+6*i,tiles);
    directory[6*i+2] = tiles>>16;
    write16(directory+6*i+3,layout);
    directory[6*i+5] = layout>>16;
    if(sheet != i) continue;
    unsigned size = 0;
    for(unsigned j = 0; j < SHEET_SLOTS; j++) {
      unsigned drawing = fighter_sheets[i][j];
      if(!drawing) continue;
      if(drawing >= DRAWING_COUNT || size != 3*j || !sheet_address[i]) return 0;
      write16(pointers[i]+size,sources[drawing]);
      pointers[i][size+2] = sources[drawing]>>16;
      size += 3;
    }
    if(!size) return 0;
    sections[count++] = section(tiles,size,pointers[i]);
  }
  sections[count++] = section(0x158060,sizeof directory,directory);

  /* Each run stores the last tile first. Explicit entries interleave
   * the tile number between the two coordinates. */
  static uint8_t positions[POSE_LAYOUT_COUNT][1+3*MAX_POSE_RUNS+4*MAX_POSE_PLACEMENTS];
  static uint8_t links[SHEET_COUNT][SHEET_SLOTS][2];
  for(unsigned i = 1; i < POSE_LAYOUT_COUNT; i++) {
    const PoseLayout *layout = &pose_layouts[i];
    if(!pose_fits(layout,MAX_POSE_TILES)) return 0;
    uint8_t *bytes = positions[i];
    size_t used = 0;
    unsigned first = 0, mode = 0x84;
    for(unsigned r = 0; first < layout->count && r < MAX_POSE_RUNS; r++) {
      PoseRun run = layout->runs[r];
      if(!run.count) return 0;
      unsigned next = run.flips ? 0x83 : run.mirror ? 0x81 : 0x84;
      if(next != mode) bytes[used++] = next;
      mode = next;
      if(!run.references) {
        bytes[used++] = 0x82;
        bytes[used++] = run.count-1;
      }
      for(unsigned j = run.count; j > 0; j--) {
        PoseOffset point = layout->tiles[first+j-1];
        bytes[used++] = point.y;
        if(run.references) bytes[used++] = run.references[j-1];
        if(run.flips) bytes[used++] = 0x30 | (run.flips[j-1]<<6);
        bytes[used++] = point.x;
      }
      first += run.count;
    }
    bytes[used++] = 0x80;
    sections[count++] = section(offset_address[i],used,bytes);
  }
  for(unsigned i = 0; i < SHEET_COUNT; i++)
    for(unsigned j = 0; j < SHEET_SLOTS; j++) {
      unsigned id = pose_indices[i][j];
      if(!id) continue;
      if(id >= POSE_LAYOUT_COUNT || (offset_address[id]>>16) != (layout_address[i]>>16))
        return 0;
      write16(links[i][j],offset_address[id]);
      sections[count++] = section(layout_address[i]+2*j,2,links[i][j]);
    }
  /* These uploads have no corresponding drawing. Raditz points at
   * a terminator. Four other sheets end at a directory boundary. */
  static const uint8_t empty[] = {0x80};
  static const struct { unsigned sheet, slot, next; } boundaries[] = {
    {SHEET_RADITZ,27,SHEET_KAIWAREMAN}, {SHEET_RECOOME,28,SHEET_BUBBLES},
    {SHEET_BURTER,26,SHEET_JEICE}, {SHEET_JEICE,28,SHEET_GINYU},
    {SHEET_FRIEZA2,27,SHEET_FRIEZA3}
  };
  for(unsigned n = 0; n < sizeof boundaries/sizeof *boundaries; n++) {
    unsigned sheet = boundaries[n].sheet, slot = boundaries[n].slot;
    unsigned dest = layout_address[boundaries[n].next];
    if(sheet == SHEET_RADITZ) sections[count++] = section(--dest,1,empty);
    write16(links[sheet][slot],dest);
    sections[count++] = section(layout_address[sheet]+2*slot,2,links[sheet][slot]);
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

/* $02:E44B maps each outdoor area to a standing scene. Other sequences
 * also use the two pointer lists, including the launch and village. */
static bool pack_battle_scenes(Section *out) {
  static const unsigned mapAddresses[] = {
    0x0ad200,0x0ad3b7,0x0ad5d4,0x0ad7c8,0x0ad9b7,0x0adae6,
    0x0adc4d,0x0addc4,0x0ae09e,0x0ae1d0,0x0cf822
  };
  static const unsigned paletteAddresses[] = {
    0x08dd84,0x08de04,0x08de84,0x08df04,0x08df84,
    0x08df84,0x08df84,0x08df84,0x08e004,0x0cfa80
  };
  static const struct { uint8_t colors, layout; } scenes[BATTLE_SCENES] = {
    [EARTH_GROUND]={4,5}, [KAI_GROUND]={8,8}, [EARTH_SKY]={4,9},
    [CAVE_GROUND]={0,7}, [NAMEK_GROUND]={2,6}, [NAMEK_SKY]={2,4}, [GRAVITY_ROOM]={9,10}
  };
  static uint8_t tables[0xe4c8-0xe44b], colors[2][128];
  unsigned n = 0;
  for(unsigned map = 0; map < MAP_COUNT; map++) tables[n++] = map_battle_scene[map];
  for(unsigned scene = 0; scene < BATTLE_SCENES; scene++) {
    tables[n++] = scenes[scene].colors;
    tables[n++] = scenes[scene].layout;
  }
  for(unsigned i = 0; i < 2; i++) {
    unsigned count = i ? sizeof paletteAddresses/sizeof *paletteAddresses : sizeof mapAddresses/sizeof *mapAddresses;
    const unsigned *addresses = i ? paletteAddresses : mapAddresses;
    for(unsigned j = 0; j < count; j++) {
      write16(tables+n,addresses[j]);
      tables[n+2] = addresses[j]>>16;
      n += 3;
    }
  }
  if(n != sizeof tables) return false;
  out[0] = section(0x02e44b,n,tables);

  /* Three unused palette rows follow each of these single-color sets. */
  for(unsigned i = 0; i < 16; i++) {
    write16(colors[0]+2*i,kaiBattleColors[i]);
    write16(colors[1]+2*i,gravityColors[i]);
  }
  out[1] = section(paletteAddresses[8],128,colors[0]);
  out[2] = section(paletteAddresses[9],128,colors[1]);

  SpriteTile tiles[GRAVITY_TILES];
  static uint8_t chamber[PACKED_CAPACITY(GRAVITY_TILES*32)];
  if(!load_gravity_tiles(tiles)) return false;
  out[3] = section(0x0cf233,compress_tiles(tiles,GRAVITY_TILES,4,chamber),chamber);
  if(!out[3].length) return false;

  /* Earth sky and Namek sky are packed with the scrolling map and
   * village scene respectively. Each remaining layout has 22 rows. */
  static const BattleScene layouts[] = {EARTH_GROUND,KAI_GROUND,CAVE_GROUND,NAMEK_GROUND,GRAVITY_ROOM};
  uint8_t page[SKY_ROWS*64];
  static uint8_t packed[sizeof layouts/sizeof *layouts][PACKED_CAPACITY(sizeof page)];
  for(unsigned i = 0; i < sizeof layouts/sizeof *layouts; i++) {
    const uint16_t (*cells)[32] = battle_scene_layout(layouts[i]);
    if(!cells) return false;
    for(unsigned y = 0; y < SKY_ROWS; y++)
      for(unsigned x = 0; x < 32; x++) write16(page+y*64+2*x,cells[y][x]);
    unsigned address = mapAddresses[scenes[layouts[i]].layout];
    out[4+i] = section(address,pack_graphics(page,sizeof page,packed[i]),packed[i]);
    if(!out[4+i].length) return false;
  }
  return true;
}

/* Palette 3 in the standing scene directory and the five color pages
 * following King Kai's scene. Preserve the separate backdrop colors.
 * Their use in the story has not been established. */
static void pack_extra_scene_colors(Section *out) {
  static const uint16_t colors[][16] = {
    {0x3ff0,0x636d,0x5b2b,0x52ea,0x4b09,0x42a6,0x3e46,0x4b3f,
     0x2a7d,0x1e1a,0x1a3b,0x0dd8,0x0266,0x2394,0x43fb,0x67ff},
    {0,0x7fff,0x53bf,0x435e,0x02df},
    {0x7f73,0x33b0,0x274d,0x1aea,0x0372,0x02ad,0x01a7,0x3f3f,
     0x2ebb,0x2258,0x15b4,0x0d50,0x7e28,0x7ecc,0x7fdc,0x7fff},
    {0x7f7f,0x036e,0x030b,0x02a8,0x0dd8,0x1a3b,0x269e,0x1288,
     0x0a25,0x01c2,0,0,0,0,0x177f,0x3bff},
    {0x7f75,0x3268,0x2605,0,0x0dd5,0x1a38,0x36ff,0x2ebd,
     0x267b,0x2a5c,0x2a3a,0x2a18,0,0,0x739c,0x7fff}
  };
  static const uint16_t scene[] = {0,0,0x53bf,0x36fb,0x02df,0x7fff};
  static uint8_t single[128], pages[6][256];
  for(unsigned i = 0; i < sizeof scene/sizeof *scene; i++) write16(single+2*i,scene[i]);
  memset(pages[0]+128,0xff,128);
  for(unsigned i = 0; i < sizeof colors/sizeof *colors; i++)
    for(unsigned ink = 0; ink < 16; ink++)
      write16(pages[i+1]+2*ink,colors[i][ink]);
  out[0] = section(0x08df04,sizeof single,single);
  out[1] = section(0x08e084,sizeof pages,(const uint8_t *)pages);
}

bool pack_screen_sections(Section sections[SCREEN_SECTIONS]) {
  static uint8_t cards[0x15d52-0x15c62], fontData[PACKED_CAPACITY(FONT_TILES*16)];
  static uint8_t skyData[PACKED_CAPACITY(SKY_TILES*32)], mapData[PACKED_CAPACITY(2048)];
  static uint8_t skyColors[128], textColors[64];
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
  static uint8_t wild[12];
  card_header(wild, 2, 2);
  for(unsigned j = 0; j < 4; j++)
    write16(wild+4+2*j, 0x2000 | suit_symbols[7].palette<<10 | suit_symbols[7].tiles[j]);
  sections[6] = section(0x02dfbf, sizeof wild, wild);
  sections[0] = section(0x02dc62, sizeof cards, cards);
  sections[1] = section(0x088000, fontSize, fontData);
  sections[2] = section(0x08dd44, sizeof textColors, textColors);
  sections[3] = section(0x08df84, sizeof skyColors, skyColors);
  sections[4] = section(0x0983fa, skySize, skyData);
  sections[5] = section(0x0ae1d0, mapSize, mapData);
  static uint8_t formation[PACKED_CAPACITY(FORMATION_TILES*32)];
  if(!load_formation_tiles(tiles)) return false;
  size_t baseSize = compress_tiles(tiles,FORMATION_TILES,4,formation);
  if(!baseSize) return false;
  sections[16] = section(0x08eb84,baseSize,formation);
  pack_extra_scene_colors(sections+17);
  return pack_battle_scenes(sections+7);
}
