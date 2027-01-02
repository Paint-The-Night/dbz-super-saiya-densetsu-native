#include "art.h"
#include "compress.h"
#include "engine/field_art.h"
#include "scenery_addresses.inc"
#include <string.h>

static void word(uint8_t *out, unsigned value) {
  out[0] = value;
  out[1] = value >> 8;
}

size_t pack_pose(uint8_t *out, const ActorPose *pose) {
  if(!pose || !pose->count || pose->count > WORLD_PART_LIMIT) return 0;
  uint8_t *dst = out;
  *dst++ = pose->large;
  for(unsigned j = 0; j < pose->count; j++) {
    SpritePart part = pose->parts[j];
    if(part.dy == -128) return 0;
    *dst++ = part.dy;
    *dst++ = part.tile;
    *dst++ = part.attributes;
    *dst++ = part.dx;
  }
  *dst++ = 0x80;
  return dst-out;
}

static bool pack_sets(Section *out) {
  static uint8_t compressed[FIELD_SHEETS][PACKED_CAPACITY(MAX_FIELD_TILES*32)];
  static uint8_t table[0x85ec-0x8302];
  unsigned addresses[FIELD_SHEETS], lengths[FIELD_SHEETS];
  unsigned address = 0x8000;
  for(unsigned i = 0; i < FIELD_SHEETS; i++) {
    SpriteTile tiles[MAX_FIELD_TILES];
    lengths[i] = field_sheet(i, tiles);
    size_t bytes = compress_tiles(tiles, lengths[i], 4, compressed[i]);
    if(!bytes) return false;
    /* The original packing leaves four unused runs in this bank. */
    if(i == 6) address += 7;
    if(i == 8) address += 20;
    if(i == 18) address += 19;
    if(i == 29) address += 5;
    /* The last literal of sheet 6 doubles as the length byte of sheet 7. */
    if(i == 7) {
      Section *previous = &out[i-1];
      if(previous->data[previous->length-1] != compressed[i][0]) return false;
      previous->length--;
      address--;
    }
    if(address+bytes > 65536) return false;
    addresses[i] = address;
    out[i] = (Section){0x70000+address, bytes, compressed[i]};
    address += bytes;
  }
  unsigned cursor = 2*FIELD_ART_SETS;
  for(unsigned i = 0; i < FIELD_ART_SETS; i++) {
    const FieldSet *set = &field_sets[i];
    if(set->count > sizeof set->transfers || cursor+set->count >= 0x83c4-0x8302) return false;
    word(table+2*i, 0x8302+cursor);
    memcpy(table+cursor, set->transfers, set->count);
    cursor += set->count;
    table[cursor++] = 255;
  }
  if(cursor != 0x83c4-0x8302) return false;
  for(unsigned i = 0; i < FIELD_TRANSFERS; i++) {
    FieldTransfer block = field_transfers[i];
    if(block.sheet >= FIELD_SHEETS || block.first+block.count > lengths[block.sheet])
      return false;
    word(table+cursor, addresses[block.sheet]);
    word(table+cursor+2, block.destination*16);
    cursor += 4;
  }
  for(unsigned i = FIELD_SHEETS; i < FIELD_TRANSFERS; i++) {
    word(table+cursor, field_transfers[i].count*32);
    word(table+cursor+2, field_transfers[i].first*32);
    cursor += 4;
  }
  for(unsigned i = 0; i < MAP_COUNT; i++) {
    table[cursor++] = outdoor_art[i].player;
    table[cursor++] = outdoor_art[i].field;
  }
  if(cursor + sizeof indoor_art + (MAP_COUNT+BUILDING_COUNT)/2 != sizeof table) return false;
  memcpy(table+cursor, indoor_art, sizeof indoor_art);
  cursor += sizeof indoor_art;
  for(unsigned map = 0; map < MAP_COUNT; map += 2)
    table[cursor++] = field_palette_slot(map,-1) | (field_palette_slot(map+1,-1)<<4);
  for(int room = 0; room < BUILDING_COUNT; room += 2)
    table[cursor++] = field_palette_slot(0,room) | (field_palette_slot(0,room+1)<<4);
  out[FIELD_SHEETS] = (Section){0x10302, sizeof table, table};
  return true;
}

enum { FIELD_FIXED = 11 };
_Static_assert(FIELD_SHEETS + FIELD_SCHEMES + WORLD_POSES + SCENERY_LISTS + FIELD_FIXED
               <= MAX_FIELD_SECTIONS, "field section limit");

size_t pack_field_art(Section *out) {
  static uint8_t palettes[FIELD_SCHEMES][256], colors[3*FIELD_ART_SETS];
  static uint8_t poses[WORLD_POSES][2+4*WORLD_PART_LIMIT], shapes[2*WORLD_POSES];
  /* The final scenery slot has no pose pointer. Its room is zero
   * and its collision box is one 16 by 16 square. */
  static uint8_t rooms[WORLD_POSES+1], maps[BUILDING_COUNT];
  static uint8_t bounds[2*(WORLD_POSES+1)] = {[2*WORLD_POSES]=8,8};
  static uint8_t records[5*SCENERY_COUNT], pointers[2*SCENERY_LISTS];
  static uint8_t lists[SCENERY_LISTS][WORLD_SLOTS+1];
  if(!pack_sets(out)) return 0;
  size_t count = FIELD_SHEETS+1;
  for(unsigned i = 0; i < FIELD_SCHEMES; i++) {
    for(unsigned p = 0; p < ACTOR_SLOTS; p++)
      for(unsigned j = 0; j < PALETTE_COLORS; j++)
        word(palettes[i]+32*p+2*j, field_colors[i][p].colors[j]);
    size_t offset = i == 22 ? 0x45c00 : 0x8ea00+256*i;
    out[count++] = (Section){offset, 256, palettes[i]};
  }
  for(unsigned i = 0; i < FIELD_ART_SETS; i++) {
    unsigned id = field_scheme[i];
    if(id >= FIELD_SCHEMES) return 0;
    word(colors+3*i, id == 22 ? 0xdc00 : 0xea00+256*id);
    colors[3*i+2] = id == 22 ? 8 : 17;
  }
  out[count++] = (Section){0x37945, sizeof colors, colors};
  for(unsigned i = 0; i < WORLD_POSES; i++) {
    SceneryKind kind = scenery_kinds[i];
    rooms[i] = kind.room;
    bounds[2*i] = kind.halfWidth;
    bounds[2*i+1] = kind.halfHeight;
    word(shapes+2*i, pose_address[i]);
    unsigned source = 0;
    while(pose_address[source] != pose_address[i]) source++;
    const ActorPose *pose = &scenery_poses[i];
    if(source != i) {
      if(pose->parts != scenery_poses[source].parts) return 0;
      continue;
    }
    size_t size = pack_pose(poses[i], pose);
    if(!size) return 0;
    out[count++] = (Section){0x8000+pose_address[i], size, poses[i]};
  }
  out[count++] = (Section){0x1002e, sizeof shapes, shapes};
  out[count++] = (Section){0x163fb, sizeof rooms, rooms};
  out[count++] = (Section){0x19aa8, sizeof bounds, bounds};
  /* The last five bytes before the map loader are unused and zero. */
  static uint8_t changeFlags[32];
  _Static_assert(sizeof scenery_flags <= sizeof changeFlags, "scenery flag capacity");
  memcpy(changeFlags,scenery_flags,sizeof scenery_flags);
  out[count++] = (Section){0x192af, sizeof changeFlags, changeFlags};
  for(unsigned i = 0; i < SCENERY_COUNT; i++) {
    SceneryRecord object = scenery_records[i];
    records[5*i] = object.kind;
    word(records+5*i+1, object.position.x);
    word(records+5*i+3, object.position.y);
    if(i < BUILDING_COUNT) maps[i] = object.returnMap;
  }
  out[count++] = (Section){0x16629, sizeof records, records};
  out[count++] = (Section){0x3798d, sizeof maps, maps};
  for(unsigned i = 0; i < SCENERY_LISTS; i++) {
    unsigned source = scenery_sources[i];
    if(source >= SCENERY_LISTS) return 0;
    word(pointers+2*i, list_address[source]);
    if(source != i) continue;
    const SceneryList *list = &scenery_lists[i];
    if(list->count > WORLD_SLOTS) return 0;
    memcpy(lists[i], list->ids, list->count);
    lists[i][list->count] = 255;
    out[count++] = (Section){0x8000+list_address[i], list->count+1, lists[i]};
  }
  static const uint8_t unusedList[] = {175,255};
  out[count++] = (Section){0x16611, sizeof unusedList, unusedList};
  out[count++] = (Section){0x164c8, sizeof pointers, pointers};
  return count;
}
