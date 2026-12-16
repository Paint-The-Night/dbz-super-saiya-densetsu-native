#include "object_assets.h"
#include "lorom.h"

static unsigned word(const uint8_t *p) { return p[0] + 256u*p[1]; }

static const uint8_t *object_list(const uint8_t *rom, unsigned table, unsigned index,
                                  unsigned limit) {
  unsigned address = word(rom + table + 2*index);
  return lorom_span(rom, 0x020000 + address, limit+1);
}

static bool flag_set(const uint8_t flags[STORY_BYTES], unsigned bit) {
  return bit < 8*STORY_BYTES && (flags[bit/8] & (1u << (bit%8)));
}

WalkerEvent decode_walker_event(const uint8_t pair[2], const uint8_t flags[STORY_BYTES]) {
  unsigned flag = pair[0];
  return (WalkerEvent){
    .enabled=flag == 255 || (flag != 254 && !flag_set(flags, flag)), .event=pair[1]
  };
}

/* The objects at $02:E629 include buildings and scenery. A changed
 * object keeps its slot even when its story flag removes it. */
static bool load_scenery(FieldObjects *field, const uint8_t *rom, unsigned list,
                         const uint8_t flags[STORY_BYTES]) {
  const uint8_t *ids = object_list(rom, 0x164c8, list, WORLD_SLOTS);
  if(!ids) return false;
  for(unsigned slot = 0; slot < WORLD_SLOTS; slot++) {
    unsigned id = ids[slot];
    if(id == 255) return true;
    if(id >= 231) return false;
    const uint8_t *record = rom + 0x16629 + 5*id;
    unsigned kind = record[0] & 31;
    if(kind == 15) {
      if(id < 184 || id > 210) return false;
      unsigned variant = id - 184;
      if(flag_set(flags, rom[0x192af+variant])) {
        if(variant == 11 || variant == 14 || variant == 17 || variant == 20 || variant == 24)
          continue;
        kind++;
      }
    }
    const uint8_t *bounds = rom + 0x19aa8 + 2*kind;
    field->objects[slot] = (WorldObject){
      .occupied=true, .passive=kind >= 18, .kind=kind, .id=id,
      .position={word(record+1),word(record+3)}, .halfWidth=bounds[0], .halfHeight=bounds[1]
    };
  }
  return ids[WORLD_SLOTS] == 255;
}

static bool load_characters(FieldObjects *field, const uint8_t *rom, unsigned list,
                            const uint8_t flags[STORY_BYTES], bool indoors) {
  const uint8_t *ids = object_list(rom, indoors ? 0x16d17 : 0x16aac, list, WALKER_SLOTS);
  if(!ids) return false;
  unsigned slot = 0;
  for(unsigned i = 0; i < WALKER_SLOTS; i++) {
    unsigned id = ids[i];
    if(id == 255) return true;
    if(id >= (indoors ? 43 : FIELD_CHARACTERS)) return false;
    unsigned hidden = rom[(indoors ? 0x16f23 : 0x16ccf) + id];
    if(hidden != 255 && flag_set(flags, hidden)) continue;
    WorldObject *actor = &field->walkers[slot];
    actor->occupied = true;
    if(indoors) {
      const uint8_t *record = rom + 0x16ea2 + 3*id;
      actor->id = id;
      actor->position = (WorldPoint){record[0],record[1]};
      actor->kind = record[2];
    } else {
      const uint8_t *record = rom + 0x16b67 + 5*id;
      actor->id = 48 + id;
      actor->position = (WorldPoint){word(record+1),word(record+3)};
      actor->kind = record[0] & 63;
      field->walkerFrames[slot] = (record[0] & 128) ? 2 : 0;
      /* $03:F0A7 indexes all 72 IDs. The last eleven pairs overlap
       * the following routine, so preserve their observed byte values. */
      field->events[slot] = decode_walker_event(rom + 0x1f0e9 + 2*id, flags);
    }
    const uint8_t *bounds = rom + 0x19a28 + 2*actor->kind;
    actor->halfWidth = bounds[0];
    actor->halfHeight = bounds[1];
    slot++;
  }
  return ids[WALKER_SLOTS] == 255;
}

bool refresh_walkers(FieldObjects *field, const uint8_t *rom, int building,
                     const uint8_t flags[STORY_BYTES]) {
  if(!field || !rom || !flags || building < -1 || building >= BUILDING_COUNT) return false;
  if(building < 0 && field->map >= MAP_COUNT) return false;
  FieldObjects next = {0};
  unsigned list = building < 0 ? field->map : (unsigned)building;
  if(!load_characters(&next, rom, list, flags, building >= 0)) return false;
  for(unsigned i = 0; i < WALKER_SLOTS; i++) {
    field->walkers[i] = next.walkers[i];
    field->events[i] = next.events[i];
    field->walkerFrames[i] = next.walkerFrames[i];
    field->fixedWalkers[i] = next.fixedWalkers[i];
  }
  return true;
}

bool load_field_objects(FieldObjects *out, const uint8_t *rom, unsigned map,
                        const uint8_t flags[STORY_BYTES]) {
  if(map >= MAP_COUNT) return false;
  FieldObjects field = {.map=map};
  if(!load_scenery(&field, rom, map, flags) ||
     !load_characters(&field, rom, map, flags, false)) return false;
  *out = field;
  return true;
}

bool load_room_objects(FieldObjects *out, const uint8_t *rom, unsigned building,
                       const uint8_t flags[STORY_BYTES]) {
  Arrival room;
  if(!building_arrival(&room, rom, building, FACE_DOWN, false)) return false;
  FieldObjects field = {.map=room.map, .eventBusy=true};
  unsigned kind = rom[0x16629 + 5*building] & 31;
  unsigned list = 49;
  if(kind == 4) list = 48;
  else if(kind == 12) list = 50;
  else if(building == 158) list = 21;
  else if(building == 159) list = 20;
  if(!load_scenery(&field, rom, list, flags) ||
     !load_characters(&field, rom, building, flags, true)) return false;
  *out = field;
  return true;
}
