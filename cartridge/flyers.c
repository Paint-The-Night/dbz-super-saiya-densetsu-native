#include "art.h"
#include "compress.h"
#include "engine/flyers.h"
#include "engine/effect_maps.h"
#include "engine/impact.h"
#include "engine/melee.h"
#include "engine/roster.h"
#include <string.h>

enum { LITERAL = 0x80, REPEAT, ASCENDING, GAP = 255, MAX_TILES = 76 };

typedef struct { uint8_t mode, length, indices[14]; } Run;
typedef struct { uint8_t left; Run runs[3]; } Strip;
typedef struct { unsigned count; Strip rows[10]; } Sheet;

static const Sheet sheets[FLIGHT_DRAWINGS] = {
#include "flight_rows.inc"
};

static void word(uint8_t *out, unsigned value) {
  out[0] = value;
  out[1] = value>>8;
}

static void pointer(uint8_t *out, unsigned offset) {
  word(out,0x8000 | (offset & 0x7fff));
  out[2] = offset>>15;
}

/* Recover the shared tiles from the full drawing. Repeated references
 * must agree, and gaps and margins must be transparent. */
static bool split_drawing(unsigned id, SpriteTile *tiles, uint8_t **layout) {
  const FlightDrawing *art = &flightDrawings[id];
  const Sheet *sheet = &sheets[id];
  bool used[MAX_TILES] = {0};
  if(sheet->count > MAX_TILES || art->height > 80 || art->width > 112 ||
     art->height%8 || art->width%8) return false;
  uint8_t *dest = *layout;
  for(int y = 0; y < art->height; y += 8) {
    const Strip *row = &sheet->rows[y/8];
    uint8_t map[14];
    memset(map,GAP,sizeof map);
    unsigned col = row->left;
    *dest++ = art->left/4+2*col;
    *dest++ = (art->top+y)/8;
    for(unsigned r = 0; r < 3; r++) {
      const Run *run = &row->runs[r];
      if(!run->length) break;
      if(col+run->length > (unsigned)art->width/8) return false;
      *dest++ = run->length;
      *dest++ = run->mode;
      if(run->mode != LITERAL) *dest++ = run->indices[0];
      for(unsigned i = 0; i < run->length; i++) {
        if(run->mode == LITERAL) map[col++] = *dest++ = run->indices[i];
        else map[col++] = run->indices[0]+(run->mode == ASCENDING ? i : 0);
      }
    }
    for(int x = 0; x < art->width; x += 8) {
      unsigned index = map[x/8];
      SpriteTile tile, empty = {0};
      if(!read_indexed_tile(tile,art->pixels+y*(art->width+1)+x,art->width+1)) return false;
      if(index == GAP) {
        if(memcmp(tile,empty,sizeof tile)) return false;
      } else {
        if(index >= sheet->count || (used[index] && memcmp(tile,tiles[index],sizeof tile)))
          return false;
        memcpy(tiles[index],tile,sizeof tile);
        used[index] = true;
      }
    }
  }
  *dest++ = 0xff;
  *dest++ = 0xff;
  *layout = dest;
  return true;
}

bool pack_flyers(Section out[FLYER_SECTIONS]) {
  static uint8_t lookup[6*FLYER_COUNT], drawings[3*FLIGHT_DRAWINGS], palettes[3*FLYER_COUNT];
  static uint8_t layouts[FLIGHT_DRAWINGS*(10*(2+3*2+14)+2)];
  static uint8_t packed[FLIGHT_DRAWINGS][PACKED_CAPACITY(MAX_TILES*32)];
  static uint8_t bank[21*32], extra[24*32];
  uint8_t *layout = layouts;
  unsigned starts[FLIGHT_DRAWINGS];
  size_t address = 0x90000, size = 0, tail = 0;
  for(unsigned i = 0; i < FLIGHT_DRAWINGS; i++) {
    SpriteTile tiles[MAX_TILES] = {0};
    starts[i] = 0xda58+(layout-layouts);
    if(!split_drawing(i,tiles,&layout)) return false;
    pointer(drawings+3*i,address);
    size_t length = compress_tiles(tiles,sheets[i].count,4,packed[i]);
    if(!length) return false;
    out[6+i] = (Section){address,length,packed[i]};
    /* Odd lengths have an unrelated byte before the next even address. */
    address += length+(length&1);
  }
  /* The first 21 palettes follow the drawings in bank 12. */
  for(unsigned i = 0; i < FLYER_COUNT; i++) {
    const FlightStyle *style = &flightStyles[i];
    if(style->drawing >= FLIGHT_DRAWINGS || style->colorCount > 16) return false;
    word(lookup+2*i,0x913f+3*style->drawing);
    word(lookup+2*(FLYER_COUNT+i),starts[style->drawing]);
    word(lookup+2*(2*FLYER_COUNT+i),0x919f+3*i);
    pointer(palettes+3*i,i < 21 ? address+size : 0x9a0d4+tail);
    uint8_t *colors = i < 21 ? bank+size : extra+tail;
    for(unsigned j = 0; j < style->colorCount; j++) word(colors+2*j,style->colors[j]);
    if(i < 21) size += 2*style->colorCount;
    else tail += 2*style->colorCount;
  }
  /* Four directories share three curves. Unused directory slots
   * point at the byte immediately following the curve. */
  static uint8_t zoom[0x8d8d-0x8d17];
  const ZoomCurve curves[] = {ZOOM_PLANET,ZOOM_FIGHTER,ZOOM_FIGHTER,ZOOM_IMPACT};
  unsigned start = 0x8d57;
  for(unsigned i = 0; i < 4; i++) {
    if(i == 2) {
      memcpy(zoom+32,zoom+16,16);
      continue;
    }
    for(unsigned j = 0; j < ZOOM_STAGES; j++) {
      ZoomStage stage = zoom_stages[curves[i]][j];
      word(zoom+16*i+2*j,start);
      if(!stage.step) continue;
      if(start+3 > 0x8d8d) return false;
      uint8_t *entry = zoom+(start-0x8d17);
      word(entry,stage.threshold);
      entry[2] = stage.step;
      start += 3;
    }
  }
  if(start != 0x8d8d) return false;
  out[9+FLIGHT_DRAWINGS] = (Section){0x20d17,sizeof zoom,zoom};
  static uint8_t lines[FLYER_COUNT];
  for(unsigned i = 0; i < FLYER_COUNT; i++) lines[i] = flightStyles[i].lineColor ? 0xff : 0;
  out[8+FLIGHT_DRAWINGS] = (Section){0x20fc2,sizeof lines,lines};
  static uint8_t angles[FLYER_COUNT];
  for(unsigned i = 0; i < FLYER_COUNT; i++) angles[i] = flightStyles[i].bankAngle;
  out[7+FLIGHT_DRAWINGS] = (Section){0x20a8f,sizeof angles,angles};
  static uint8_t selection[REV1_ENEMIES];
  for(unsigned i = 0; i < REV1_ENEMIES; i++) {
    Flyer id = battle_flyer(i);
    selection[i] = id == FLYER_COUNT ? 0xff : id;
  }
  out[6+FLIGHT_DRAWINGS] = (Section){0xe8c67,sizeof selection,selection};
  out[0] = (Section){0x20fef,sizeof lookup,lookup};
  out[1] = (Section){0x2113f,sizeof drawings,drawings};
  out[2] = (Section){0x2119f,sizeof palettes,palettes};
  out[3] = (Section){0x25a58,layout-layouts,layouts};
  out[4] = (Section){address,size,bank};
  out[5] = (Section){0x9a0d4,tail,extra};
  return true;
}

/* The aerial landscapes use the same compression and pointer format
 * as the attackers. Only the low byte of each map cell reaches VRAM. */
/* The cartridge stores the two sides separately, each preceded by five
 * local pointers. Only the guard stream issues contact flashes. */
static bool pack_combinations(Section *out) {
  enum { SHOW_POSE = 3, WAIT = 1, CONTACT = 0x22, END = 0 };
  static uint8_t data[0x92b2-0x8fec];
  size_t at = 0;
  for(unsigned i = 0; i < CONTACT_SETS; i++) {
    for(unsigned j = 0; j < CONTACT_POINTS; j++) {
      ContactOffset point = contact_offsets[i][j];
      data[at++] = point.x;
      data[at++] = (uint8_t)point.y;
    }
  }
  for(unsigned guard = 0; guard < 2; guard++) {
    size_t directory = at;
    at += 2*COMBINATIONS;
    if(at > sizeof data) return false;
    for(unsigned i = 0; i < COMBINATIONS; i++) {
      const Combination *combo = &combinations[i];
      word(data+directory+2*i,0x8fec+at);
      for(unsigned j = 0; j < combo->count; j++) {
        MeleeStep step = combo->steps[j];
        bool spark = guard && step.contact;
        if(at+(spark ? 6 : 4) >= sizeof data || step.contact > CONTACT_POINTS) return false;
        if(spark) {
          data[at++] = CONTACT;
          data[at++] = step.contact;
        }
        data[at++] = SHOW_POSE;
        data[at++] = guard ? step.guard : step.attack;
        data[at++] = WAIT;
        data[at++] = step.delay;
      }
      if(at >= sizeof data) return false;
      data[at++] = END;
    }
  }
  if(at != sizeof data) return false;
  out[0] = (Section){0x2dfc2,sizeof contact_sets,contact_sets};
  out[1] = (Section){0xe8fec,sizeof data,data};
  return true;
}

/* Small effects overwrite a centered rectangle of the 32-column
 * background. Each row starts with a byte offset and omits blank
 * margins. Interior blanks still overwrite the underlying tiles. */
static size_t write_burst_rows(uint8_t *out, const uint16_t *map, unsigned width) {
  size_t length = 0;
  for(unsigned row = 0; row < width; row++) {
    const uint16_t *cells = map+row*width;
    unsigned left = 0, right = width;
    while(left < right && !cells[left]) left++;
    while(right > left && !cells[right-1]) right--;
    if(left == right) return 0;
    unsigned position = (12-width/2+row)*32 + 16-width/2+left;
    word(out+length,2*position);
    length += 2;
    for(unsigned x = left; x < right; x++, length += 2) word(out+length,cells[x]);
    word(out+length,row+1 == width ? 0xffff : 0xfffe);
    length += 2;
  }
  return length;
}

static bool pack_burst_rows(Section *out) {
  static uint8_t rows[4][16*(16+2)*2], directory[14];
  const uint16_t *maps[] = {smallOrbMap,orbMap,smallBurstMap,middleBurstMap};
  const unsigned widths[] = {6,10,12,16};
  /* The third, sixth and seventh entries point to compressed maps. */
  const unsigned offsets[] = {0x81a39,0x81a91,0x81b69,0x813fb,0x814e3,0x81693,0x81825};
  for(unsigned i = 0; i < 7; i++) word(directory+2*i,0x8000+(offsets[i]&0x7fff));
  out[0] = (Section){0x813ed,sizeof directory,directory};
  for(unsigned i = 0; i < 4; i++) {
    unsigned index = i < 2 ? i : i+1;
    size_t length = write_burst_rows(rows[i],maps[i],widths[i]);
    if(length != offsets[index+1]-offsets[index]) return false;
    out[i+1] = (Section){offsets[index],length,rows[i]};
  }
  return true;
}

static bool pack_effect_layouts(Section *out) {
  enum { BLANK = 0x8c39, SECOND = 0x8d3c };
  static uint8_t directory[BLANK-0x8add], roundRows[0x8cf0-BLANK], otherRows[0x8ed4-SECOND];
  unsigned entry = 0, used = 1;
  roundRows[0] = 32;
  for(unsigned i = 0; i < sizeof effectLayouts/sizeof effectLayouts[0]; i++) {
    const EffectLayout *layout = &effectLayouts[i];
    uint8_t *data = layout->round ? roundRows : otherRows;
    unsigned capacity = layout->round ? sizeof roundRows : sizeof otherRows;
    unsigned base = layout->round ? BLANK : SECOND;
    if(i == 4) {
      if(used != sizeof roundRows) return false;
      used = 0;
    }
    unsigned starts[20], count = 0;
    for(; count < 20 && layout->rows[count].edge; count++) {
      uint8_t cells[16];
      unsigned width = glow_row(i,layout->top+count,cells);
      if(!width || used+1+width > capacity) return false;
      starts[count] = base+used;
      data[used++] = 16-width;
      memcpy(data+used,cells,width);
      used += width;
    }
    /* The final handler starts one word past an unused blank pointer. */
    if(i == 8) {
      word(directory+entry,BLANK);
      entry += 2;
    }
    unsigned height = layout->top+count*(layout->round ? 2 : 1);
    if(i == 0) height++; /* The widest circle includes a blank bottom row. */
    if(entry+2*(height+1) > sizeof directory) return false;
    for(unsigned y = 0; y < height; y++) {
      unsigned row = y-layout->top;
      unsigned offset = BLANK;
      if(row < count) offset = starts[row];
      else if(layout->round && row < 2*count) offset = starts[2*count-row-1];
      word(directory+entry,offset);
      entry += 2;
    }
    word(directory+entry,0);
    entry += 2;
  }
  out[0] = (Section){0x80add,sizeof directory,directory};
  out[1] = (Section){0x80c39,sizeof roundRows,roundRows};
  out[2] = (Section){0x80d3c,sizeof otherRows,otherRows};
  return entry == sizeof directory && used == sizeof otherRows;
}

/* Adjacent four-color groups share their boundary band. The
 * diamond gradients are numbered inwards from the edge. */
static void pack_gradient(uint8_t *dst, uint16_t base, const uint16_t *bands, bool inward) {
  static const uint8_t order[4][3] = {{0,1,2},{4,3,2},{4,5,6},{8,7,6}};
  for(unsigned group = 0; group < 4; group++) {
    word(dst+8*group,base);
    for(unsigned j = 0; j < 3; j++) {
      unsigned index = order[group][j];
      word(dst+8*group+2+2*j,bands[inward ? RUSH_BANDS-1-index : index]);
    }
  }
}

/* Bank 08 reserves a 256-byte page for each effect, even for a
 * single four-color palette. Page F0 repeats the blue radial cycle
 * also stored with the other three cycles in bank 10. */
static Section effect_palettes(const uint8_t blueCycle[32]) {
  static uint8_t pages[12][256];
  static const uint16_t accents[][4] = {
    {0,0x7fff,0x7fda,0x7736}, {0,0x3fff,0x2f7f,0x1eff},
    {0,0x7f33,0x7fff,0x7f77}, {0,0x0266,0x3bfc,0x2394},
    {0,0x473f,0x2abe,0x21f9}, {0,0x0194,0x2abe,0x21f9},
    {0x7f73,0x3f3f,0x32dd,0x269b}
  };
  const uint16_t *rows[] = {
    burst_colors[0], burst_colors[1], accents[0], accents[1], accents[2],
    accents[3], burst_colors[0], accents[4], accents[5], accents[6], burst_colors[0]
  };
  const unsigned offsets[] = {0,8,0x100,0x500,0x600,0x700,0x800,0x900,0x908,0xa00,0xb00};
  for(unsigned i = 0; i < sizeof rows/sizeof *rows; i++)
    for(unsigned ink = 0; ink < 4; ink++)
      word(pages[offsets[i]/256]+offsets[i]%256+2*ink,rows[i][ink]);
  memcpy(pages[2],blueCycle,32);

  /* F1 and F2 share the same seven gradients. F2 sets the backdrop
   * color and adds a reversed pass with a different last row. */
  static const uint16_t gold[][3] = {
    {0x7fff,0x3fff,0x03ff}, {0x02ff,0x037f,0x03ff},
    {0x02ff,0x027f,0x01ff}, {0x007f,0x017f,0x01ff},
    {0x027f,0x017f,0x01ff}, {0x037f,0x3fff,0x03ff},
    {0x027f,0x037f,0x02ff}, {0x037f,0x027f,0x02ff}
  };
  static const unsigned reverse[] = {3,2,1,0,5,4,7};
  for(unsigned i = 0; i < 7; i++) {
    uint8_t *row = pages[4]+8*i;
    word(row,0x6198);
    word(row+64,0x6198);
    for(unsigned ink = 0; ink < 3; ink++) {
      word(row+2+2*ink,gold[i][ink]);
      word(row+66+2*ink,gold[reverse[i]][ink]);
    }
    memcpy(pages[3]+8*i+2,row+2,6);
  }
  return (Section){0x46e00,sizeof pages,(const uint8_t *)pages};
}

bool pack_impacts(Section out[IMPACT_SECTIONS]) {
  static uint8_t sheets[3][PACKED_CAPACITY(189*32)], maps[5][PACKED_CAPACITY(2048)];
  enum { VIEW_SLOTS = 11 };
  static uint8_t pointers[8*3], palettePointers[5*3], selections[3][2*VIEW_SLOTS];
  static uint8_t colors[158], surfaces[SURFACE_CELLS], fields[MAP_COUNT];
  size_t address = 0x98000;
  for(unsigned i = 0; i < 3; i++) {
    SpriteTile tiles[189];
    const ImpactSheet *sheet = &impactSheets[i];
    if(sheet->count > 189) return false;
    for(unsigned t = 0; t < sheet->count; t++)
      if(!read_indexed_tile(tiles[t],(const char *)sheet->tiles[t],9)) return false;
    size_t length = compress_tiles(tiles,sheet->count,4,sheets[i]);
    if(!length) return false;
    pointer(pointers+3*i,address);
    out[i] = (Section){address,length,sheets[i]};
    address += length;
  }
  address = 0x9a45e;
  for(unsigned i = 0; i < 5; i++) {
    uint8_t raw[2048] = {0};
    for(unsigned cell = 0; cell < 1024; cell++)
      raw[2*cell] = impactLayouts[i][cell/32][cell%32];
    /* Two unused high bytes survive in the original land layout. */
    if(i == 1) raw[2*720+1] = raw[2*721+1] = 1;
    size_t length = pack_graphics(raw,sizeof raw,maps[i]);
    if(!length) return false;
    pointer(pointers+3*(3+i),address);
    out[3+i] = (Section){address,length,maps[i]};
    address += length+(length&1);
  }
  /* The last four slots repeat the last sheet and layout. Their
   * palette address is one past the palette table, so never expose
   * them as playable views. */
  for(unsigned i = 0; i < VIEW_SLOTS; i++) {
    ImpactArt art = i < IMPACT_VIEWS ? impactArt[i] : (ImpactArt){2,4,5};
    word(selections[0]+2*i,0x9187+3*art.sheet);
    word(selections[1]+2*i,0x9190+3*art.layout);
    word(selections[2]+2*i,0x9226+3*art.palette);
  }
  for(unsigned i = 0; i < 3; i++)
    out[8+i] = (Section){0x210fd+sizeof selections[i]*i,sizeof selections[i],selections[i]};
  /* King Kai's first color is also the last color of final-form Frieza.
   * His last color starts the following palette. Emit each word once. */
  if(impactColors[0][0] != flightStyles[FLY_FRIEZA_FINAL].colors[9] ||
     impactColors[0][15] != impactColors[1][0]) return false;
  for(unsigned i = 0; i < 5; i++) {
    unsigned start = i ? 32*i-2 : 0;
    pointer(palettePointers+3*i,0x9a3c0+start);
    for(unsigned j = 0; j < 16; j++) word(colors+start+2*j,impactColors[i][j]);
  }
  for(unsigned i = 0; i < SURFACE_CELLS; i++) surfaces[i] = battleSurfaces[i];
  for(unsigned i = 0; i < MAP_COUNT; i++) fields[i] = map_environment(i);
  out[11] = (Section){0x21187,sizeof pointers,pointers};
  out[12] = (Section){0x21226,sizeof palettePointers,palettePointers};
  out[13] = (Section){0x9a3c2,sizeof colors-2,colors+2};
  out[14] = (Section){0x86d8,sizeof surfaces,surfaces};
  out[15] = (Section){0x1641b,sizeof fields,fields};
  out[16] = (Section){0xe9568,sizeof attackPatterns,(const uint8_t *)attackPatterns};
  out[17] = (Section){0xe95a9,sizeof attackActions,(const uint8_t *)attackActions};
  SpriteTile tiles[MELEE_EFFECT_TILES];
  static uint8_t effects[PACKED_CAPACITY(MELEE_EFFECT_TILES*16)];
  for(unsigned i = 0; i < MELEE_EFFECT_TILES; i++)
    if(!read_indexed_tile(tiles[i],(const char *)meleeEffects[i],9)) return false;
  out[20] = (Section){0x721f0,compress_tiles(tiles,MELEE_EFFECT_TILES,2,effects),effects};
  /* Each cycle occupies three four-color palettes and a blank fourth. */
  static uint8_t cycles[AURA_COLORS][32], choices[SHEET_COUNT-1];
  for(unsigned i = 0; i < AURA_COLORS; i++)
    for(unsigned phase = 0; phase < 3; phase++)
      for(unsigned ink = 0; ink < 4; ink++)
        word(cycles[i]+8*phase+2*ink,rush_colors[i][phase][ink]);
  for(unsigned i = 0; i < SHEET_COUNT-1; i++)
    choices[i] = 16*fighter_effects[i].rush+fighter_effects[i].accent;
  out[21] = (Section){0x809fd,sizeof cycles,(const uint8_t *)cycles};
  out[22] = (Section){0xe95cd,sizeof choices,choices};
  /* Each pair of gradients stores both bright palettes before the dim ones. */
  static uint8_t gradients[RUSH_GRADIENTS][2][32];
  for(unsigned i = 0; i < RUSH_GRADIENTS; i++) {
    const RushGradient *g = &rush_gradients[i];
    for(unsigned dim = 0; dim < 2; dim++)
      pack_gradient(gradients[i/2*2+dim][i%2],g->streak,g->bands[dim],false);
  }
  static uint8_t diamonds[DIAMOND_COLORS][3][32];
  for(unsigned i = 0; i < DIAMOND_COLORS; i++)
    for(unsigned phase = 0; phase < 3; phase++)
      pack_gradient(diamonds[i][phase],0x6198,diamond_colors[i][phase],true);
  out[49] = (Section){0x8043d,sizeof diamonds,(const uint8_t *)diamonds};
  out[23] = (Section){0x802bd,sizeof gradients,(const uint8_t *)gradients};
  out[24] = pack_backdrop(RUSH_LINES);
  SpriteTile beam[RADIAL_TILES];
  static uint8_t diagonal[PACKED_CAPACITY(DIAGONAL_TILES*16)];
  static uint8_t blast[PACKED_CAPACITY(BEAM_TILES*16)];
  for(unsigned i = 0; i < DIAGONAL_TILES; i++)
    if(!read_indexed_tile(beam[i],(const char *)diagonalTiles[i],9)) return false;
  out[25] = (Section){0x73a2c,compress_tiles(beam,DIAGONAL_TILES,2,diagonal),diagonal};
  for(unsigned i = 0; i < BEAM_TILES; i++)
    if(!read_indexed_tile(beam[i],(const char *)beamTiles[i],9)) return false;
  out[26] = (Section){0x764f2,compress_tiles(beam,BEAM_TILES,2,blast),blast};
  out[27] = pack_backdrop(DIAGONAL_LINES);
  static uint8_t projectile[PACKED_CAPACITY(PROJECTILE_TILES*16)];
  for(unsigned i = 0; i < PROJECTILE_TILES; i++)
    if(!read_indexed_tile(beam[i],(const char *)projectileTiles[i],9)) return false;
  out[28] = (Section){0x70000,compress_tiles(beam,PROJECTILE_TILES,2,projectile),projectile};
  static uint8_t burst[PACKED_CAPACITY(BURST_TILES*16)], radial[PACKED_CAPACITY(RADIAL_TILES*16)];
  for(unsigned i = 0; i < BURST_TILES; i++)
    if(!read_indexed_tile(beam[i],(const char *)burstTiles[i],9)) return false;
  out[29] = (Section){0x711f0,compress_tiles(beam,BURST_TILES,2,burst),burst};
  for(unsigned i = 0; i < RADIAL_TILES; i++)
    if(!read_indexed_tile(beam[i],(const char *)radialTiles[i],9)) return false;
  out[30] = (Section){0x726eb,compress_tiles(beam,RADIAL_TILES,2,radial),radial};
  uint16_t wide[744];
  wide_explosion(wide);
  out[31] = pack_backdrop(RADIAL_LINES);
  const uint16_t *burstMaps[] = {raysMap,largeBurstMap,wide};
  const size_t sizes[] = {sizeof raysMap,sizeof largeBurstMap,sizeof wide};
  const unsigned addresses[] = {0x81b69,0x81693,0x81825};
  static uint8_t packedMaps[3][PACKED_CAPACITY(sizeof raysMap)];
  for(unsigned i = 0; i < 3; i++) {
    size_t length = pack_battle_layer(burstMaps[i],sizes[i]/2,packedMaps[i]);
    if(!length) return false;
    out[32+i] = (Section){addresses[i],length,packedMaps[i]};
  }
  static uint8_t smoke[PACKED_CAPACITY(SMOKE_TILES*32)];
  for(unsigned i = 0; i < SMOKE_TILES; i++)
    if(!read_indexed_tile(beam[i],(const char *)smokeTiles[i],9)) return false;
  out[35] = (Section){0x65b00,compress_tiles(beam,SMOKE_TILES,4,smoke),smoke};
  static uint8_t radialCycles[RADIAL_PALETTES][32];
  for(unsigned i = 0; i < RADIAL_PALETTES; i++)
    for(unsigned phase = 0; phase < 4; phase++)
      for(unsigned ink = 0; ink < 4; ink++)
        word(radialCycles[i]+8*phase+2*ink,radial_ink(i,phase,ink));
  out[36] = (Section){0x803bd,sizeof radialCycles,(const uint8_t *)radialCycles};
  static uint8_t clouds[32];
  for(unsigned i = 0; i < 8; i++) {
    word(clouds+2*i,smoke_colors[i]);
    word(clouds+16+2*i,smoke_glow[i]);
  }
  out[42] = effect_palettes(radialCycles[RADIAL_BLUE]);
  out[43] = (Section){0x80abd,sizeof clouds,clouds};
  static uint8_t aura[PACKED_CAPACITY(KI_AURA_TILES*16)];
  for(unsigned i = 0; i < KI_AURA_TILES; i++)
    if(!read_indexed_tile(beam[i],(const char *)kiAuraTiles[i],9)) return false;
  out[47] = (Section){0x7197d,compress_tiles(beam,KI_AURA_TILES,2,aura),aura};
  static uint8_t auraColors[4*32];
  for(unsigned accent = 0; accent < 4; accent++)
    for(unsigned phase = 0; phase < 4; phase++)
      for(unsigned ink = 0; ink < 3; ink++)
        word(auraColors+32*(3-accent)+8*phase+2*(ink+1),kiAuraColors[accent][phase][ink]);
  out[48] = (Section){0x8083d,sizeof auraColors,auraColors};
  return out[31].length && out[47].length && pack_effect_layouts(out+44) && out[35].length && out[29].length && out[30].length && out[25].length && out[26].length && out[27].length && out[28].length &&
         out[24].length && out[20].length && pack_combinations(out+18) && pack_burst_rows(out+37);
}
