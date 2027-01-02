#include "field_art.h"
#include "graphics.h"
#include <string.h>

#include "field_sets.inc"
#include "field_tiles.inc"
#define RGB(r,g,b) ((r) | ((g)<<5) | ((b)<<10))
#include "field_colors.inc"

unsigned field_sheet(unsigned id, uint8_t tiles[MAX_FIELD_TILES][8][8]) {
  if(id >= FIELD_SHEETS || !tiles) return 0;
  unsigned first = sheets[id].first, count = sheets[id].count;
  unsigned rows = (count+7)/8;
  if(count > MAX_FIELD_TILES || first+rows > sizeof strips / sizeof *strips) return 0;
  return load_strips(tiles, count, 16, strips+first, rows) ? count : 0;
}

/* The field compositor and fades both consume native four-plane tiles. */
static size_t write_tiles(uint8_t *out, size_t capacity, FieldTransfer block) {
  uint8_t pixels[MAX_FIELD_TILES][8][8];
  unsigned count = field_sheet(block.sheet, pixels);
  if(block.first > count || block.count > count-block.first || block.count > capacity/32)
    return 0;
  encode_sprite_tiles(out, pixels+block.first, block.count);
  return block.count*32;
}

void encode_sprite_tiles(uint8_t *out, uint8_t pixels[][8][8], unsigned count) {
  memset(out, 0, count*32);
  for(unsigned i = 0; i < count; i++) {
    for(unsigned y = 0; y < 8; y++)
      for(unsigned x = 0; x < 8; x++) {
        unsigned ink = pixels[i][y][x];
        for(unsigned plane = 0; plane < 4; plane++)
          out[32*i + 16*(plane/2) + 2*y + plane%2] |= ((ink>>plane)&1) << (7-x);
      }
  }
}

static bool load_sprite_set(FieldSpriteArt *art, unsigned set) {
  if(set >= FIELD_ART_SETS) return false;
  const FieldSet *list = &field_sets[set];
  if(list->count > sizeof list->transfers) return false;
  for(unsigned i = 0; i < list->count; i++) {
    unsigned id = list->transfers[i];
    if(id >= FIELD_TRANSFERS) return false;
    FieldTransfer block = field_transfers[id];
    if(block.destination >= FIELD_SPRITE_BYTES/32) return false;
    unsigned offset = block.destination*32;
    if(!write_tiles(art->tiles+offset, FIELD_SPRITE_BYTES-offset, block)) return false;
  }
  return true;
}

bool load_field_palettes(Palette out[ACTOR_SLOTS], FieldAppearance look) {
  if(!out || look.playerArt >= FIELD_ART_SETS || look.fieldArt >= FIELD_ART_SETS) return false;
  for(unsigned i = 0; i < ACTOR_SLOTS; i++) {
    unsigned scheme = field_scheme[i < 4 ? look.fieldArt : look.playerArt];
    if(scheme >= FIELD_SCHEMES) return false;
    out[i] = field_colors[scheme][i];
  }
  return true;
}

bool load_field_sprites(FieldSpriteArt *out, FieldAppearance look) {
  if(!out) return false;
  FieldSpriteArt art = *out;
  if(!load_sprite_set(&art, look.playerArt) || !load_sprite_set(&art, look.fieldArt) ||
     !load_field_palettes(art.palettes, look)) return false;
  art.loadedPlayer = look.playerArt;
  art.loadedField = look.fieldArt;
  *out = art;
  return true;
}

/* $00:86C8. Indoor scenes use their building even on a shared map. */
uint8_t field_palette_slot(unsigned map, int building) {
  if(building >= 0) return building < BUILDING_COUNT ? building_slots[building] : 0;
  return map < MAP_COUNT ? map_slots[map] : 0;
}

bool select_field_appearance(FieldAppearance *look, unsigned map,
                             int building, const StoryCursor *event, bool keepPlayer) {
  if(!look) return false;
  FieldAppearance next = *look;
  bool indoors = building >= 0;
  bool scripted = event && !event->ended && event->event != 72;
  /* $00:877E keeps scripted sets unless an override requests a reload.
   * Event 72 uses the ordinary field selection path. */
  bool replace = next.overridePlayer && (scripted || (!indoors && !keepPlayer));
  if(replace) next.playerArt = next.playerKind = next.replacement;
  if(!scripted || replace) {
    if(indoors) {
      if(building >= BUILDING_COUNT) return false;
      next.fieldArt = indoor_art[building];
    } else {
      if(map >= MAP_COUNT) return false;
      if(!replace && !keepPlayer) next.playerArt = next.playerKind = outdoor_art[map].player;
      next.fieldArt = outdoor_art[map].field;
    }
  }
  if(next.playerArt >= FIELD_ART_SETS || next.fieldArt >= FIELD_ART_SETS) return false;
  *look = next;
  return true;
}

bool load_story_art(StoryArt *art, StoryCommand cue,
                    uint8_t *tiles, size_t capacity) {
  if(!art || !tiles || cue.detail > FADE_IN) return false;
  if(cue.op == STORY_SCREEN_EFFECT) {
    if(capacity < 2048) return false;
    *art = (StoryArt){.source=tiles,.length=2048,.destination=0x820,.direction=cue.detail};
    return true;
  }
  if(cue.op != STORY_ACTOR_ART || cue.value > 34) return false;
  FieldTransfer block = field_transfers[cue.value];
  unsigned dest = block.destination*32;
  size_t length = write_tiles(tiles, capacity, block);
  if(!length || dest+length > 65536) return false;
  *art = (StoryArt){.source=tiles,.length=length,.destination=dest,.direction=cue.detail};
  return true;
}

static void paint_sprite(uint8_t screen[][256][3], unsigned height, const FieldSpriteArt *art, Sprite sprite) {
  const Palette *palette = &art->palettes[(sprite.attributes >> 1) & 7];
  unsigned size = sprite.large ? 16 : 8;
  unsigned base = (sprite.attributes & 1) * 256;
  for(unsigned ty = 0; ty < size; ty += 8) {
    for(unsigned tx = 0; tx < size; tx += 8) {
      unsigned tile = (sprite.tile + 16*(ty/8) + tx/8) % 256;
      uint8_t pixels[8][8];
      decode_tile_4bpp(art->tiles+32*(base+tile), pixels);
      for(unsigned y = 0; y < 8; y++) {
        unsigned row = sprite.y + (sprite.attributes & 128 ? size-1-ty-y : ty+y);
        if(row >= height) continue;
        for(unsigned x = 0; x < 8; x++) {
          unsigned col = sprite.x + (sprite.attributes & 64 ? size-1-tx-x : tx+x);
          if(col < 256 && pixels[y][x])
            color_pixel(screen[row][col], palette->colors[pixels[y][x]]);
        }
      }
    }
  }
}

void paint_field_sprites(uint8_t screen[][256][3], unsigned height,
                         const FieldSpriteArt *art, const ActorFrame *frame) {
  for(unsigned i = frame->count; i-- > 0;)
    paint_sprite(screen, height, art, frame->sprites[i]);
}
