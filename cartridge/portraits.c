#include "art.h"
#include "compress.h"
#include "engine/portraits.h"
#include "portrait_addresses.inc"
#include "portrait_colors.inc"
#include <string.h>

enum { PAIR_COUNT = sizeof pairs / sizeof pairs[0] };
_Static_assert(PAIR_COUNT + 2 <= MAX_PORTRAIT_SECTIONS, "portrait section limit");

/* $09:D200–E5FF consists of 20 pages of eight palettes each. */
enum { COLOR_BASE = 0xd200, COLOR_PAGES = 20, ROW_BYTES = PALETTE_COLORS*2 };
typedef uint8_t PortraitColors[COLOR_PAGES*256];

static void write_colors(uint8_t *out, const uint16_t inks[PALETTE_COLORS]) {
  for(unsigned j = 0; j < PALETTE_COLORS; j++) {
    out[2*j] = inks[j];
    out[2*j+1] = inks[j]>>8;
  }
}

static void extra_colors(PortraitColors colors) {
  memset(colors,0,sizeof(PortraitColors));
  /* Empty rows on the first and last pages retain a backdrop color. */
  const uint16_t blank[PALETTE_COLORS] = {0x10dc};
  for(unsigned row = 1; row < 8; row++) {
    if(row >= 2) write_colors(colors+row*ROW_BYTES,blank);
    write_colors(colors+sizeof(PortraitColors)-256+row*ROW_BYTES,blank);
  }
  for(unsigned i = 0; i < sizeof afterFrieza/sizeof *afterFrieza; i++)
    write_colors(colors+(0xd320-COLOR_BASE)+i*ROW_BYTES,afterFrieza[i]);
  for(unsigned i = 0; i < sizeof extraColors/sizeof *extraColors; i++)
    write_colors(colors+(0xda60-COLOR_BASE)+256*(i/3)+ROW_BYTES*(i%3),extraColors[i]);
}

size_t pack_portrait_sections(Section *sections) {
  static uint8_t blocks[PAIR_COUNT][PACKED_CAPACITY(1024)];
  static PortraitColors colors;
  bool assigned[sizeof colors/ROW_BYTES] = {0};
  /* menu.s indexes the same stream directory from three bases.
   * The half selectors restart at bit zero for each base. */
  enum {
    ACTOR_BYTES = (ACTOR_PALETTES+7)/8,
    STORY_SIDE_BYTES = (ACTOR_PALETTES-PORTRAIT_ELDER+7)/8,
    OBJECT_BYTES = (ACTOR_PALETTES-PORTRAIT_BALL_1+7)/8
  };
  static uint8_t records[5*ACTOR_PALETTES + ACTOR_BYTES + STORY_SIDE_BYTES + OBJECT_BYTES];
  uint8_t *graphics = records+2*ACTOR_PALETTES;
  uint8_t *sides = graphics+3*ACTOR_PALETTES;
  unsigned addresses[ACTOR_PALETTES] = {0};
  unsigned halves[ACTOR_PALETTES] = {0};
  size_t count = 0;

  for(unsigned i = 0; i < PAIR_COUNT; i++) {
    Portrait faces[2] = {0};
    for(unsigned side = 0; side < 2; side++) {
      unsigned drawing = pairs[i].drawing[side];
      if(drawing == NO_PORTRAIT) continue;
      if(drawing >= ACTOR_PALETTES || addresses[drawing] ||
         portrait_sources[drawing].drawing != drawing ||
         !load_portrait(&faces[side], drawing)) return 0;
      addresses[drawing] = pairs[i].address;
      halves[drawing] = side;
    }
    uint8_t raw[1024];
    if(!encode_portrait_pair(raw, &faces[0], &faces[1])) return 0;
    size_t length = pack_graphics(raw, sizeof raw, blocks[i]);
    unsigned address = pairs[i].address;
    if(!length || !(address&0x8000) || (address&65535)+length > 65536) return 0;
    size_t start = (address>>16)*32768u + (address&32767);
    sections[count++] = (Section){start, length, blocks[i]};
  }

  extra_colors(colors);
  memset(records, 0, sizeof records);
  for(unsigned i = 0; i < ACTOR_PALETTES; i++) {
    PortraitSource source = portrait_sources[i];
    if(source.drawing >= ACTOR_PALETTES || source.colors >= ACTOR_PALETTES) return 0;
    unsigned palette = palette_address[source.colors];
    unsigned address = addresses[source.drawing];
    if(palette < COLOR_BASE || palette >= COLOR_BASE+sizeof colors ||
       palette%ROW_BYTES || !address) return 0;
    records[2*i] = palette;
    records[2*i+1] = palette>>8;
    graphics[3*i] = address;
    graphics[3*i+1] = address>>8;
    graphics[3*i+2] = address>>16;
    unsigned side = halves[source.drawing];
    sides[i/8] |= side << (i%8);
    if(i >= PORTRAIT_ELDER) {
      unsigned story = i-PORTRAIT_ELDER;
      sides[ACTOR_BYTES+story/8] |= side << (story%8);
    }
    if(i >= PORTRAIT_BALL_1) {
      unsigned object = i-PORTRAIT_BALL_1;
      sides[ACTOR_BYTES+STORY_SIDE_BYTES+object/8] |= side << (object%8);
    }

    if(source.colors != i) continue;
    Palette inks;
    unsigned offset = palette-COLOR_BASE;
    if(assigned[offset/ROW_BYTES] || !actor_palette(&inks,i)) return 0;
    assigned[offset/ROW_BYTES] = true;
    write_colors(colors+offset,inks.colors);
  }
  sections[count++] = (Section){0x40000+COLOR_BASE,sizeof colors,colors};
  sections[count++] = (Section){0x12284, sizeof records, records};
  return count;
}
