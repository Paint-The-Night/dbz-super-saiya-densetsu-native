#include "residents.h"
#include "residents.inc"

static bool flag_set(const uint8_t flags[STORY_BYTES], unsigned bit) {
  return bit < 8*STORY_BYTES && (flags[bit/8] & (1u << (bit%8)));
}

int room_entry_event(unsigned building, const uint8_t flags[STORY_BYTES]) {
  if(building == 4 && !flag_set(flags, 3)) return 0;
  if(building == 9 && !flag_set(flags, 0)) return 4;
  return -1;
}

WalkerEvent decode_walker_event(const uint8_t pair[2], const uint8_t flags[STORY_BYTES]) {
  unsigned flag = pair[0];
  return (WalkerEvent){
    .enabled=flag == ALWAYS_ENABLED || (flag != DISABLED_EVENT && !flag_set(flags, flag)), .event=pair[1]
  };
}

static bool load_characters(FieldObjects *field, unsigned list,
                            const uint8_t flags[STORY_BYTES], bool indoors) {
  unsigned source = indoors ? room_resident_list[list] : map_resident_list[list];
  if(source >= RESIDENT_LISTS) return false;
  const ResidentList *people = &resident_lists[source];
  if(people->count > WALKER_SLOTS) return false;
  unsigned slot = 0;
  for(unsigned i = 0; i < people->count; i++) {
    unsigned id = people->ids[i];
    if(id >= (indoors ? ROOM_CHARACTERS : FIELD_CHARACTERS)) return false;
    Resident person = indoors ? indoor_residents[id] : outdoor_residents[id];
    if(person.hideFlag != ALWAYS_VISIBLE && flag_set(flags, person.hideFlag)) continue;
    if(person.kind >= 64) return false;
    WalkerBounds bounds = walker_bounds[person.kind];
    field->walkers[slot] = (WorldObject){
      .occupied=true, .kind=person.kind, .id=indoors ? id : 48+id,
      .position=person.position, .halfWidth=bounds.halfWidth, .halfHeight=bounds.halfHeight
    };
    field->walkerFrames[slot] = person.frame;
    if(!indoors) field->events[slot] = decode_walker_event(walker_events[id], flags);
    slot++;
  }
  return true;
}

/* $03:D2F2 runs after the resident list is built. Refreshes within a
 * scene can set their own poses without replaying these entry cues. */
void apply_entry_poses(FieldObjects *field, int building, int event, const uint8_t flags[STORY_BYTES]) {
  if(event == 72) return;
  if(building >= 0) {
    if(building == 50 && flag_set(flags, 2) && field->walkers[0].occupied) {
      field->walkerFrames[0] = 2;
      field->fixedWalkers[0] = true;
    }
  } else if(field->map == 5 && flag_set(flags, 29)) {
    static const uint8_t poses[] = {6,2,6,0};
    for(unsigned i = 0; i < WALKER_SLOTS; i++) {
      unsigned kind = field->walkers[i].kind & 31;
      if(field->walkers[i].occupied && kind >= 20 && kind <= 23) {
        field->walkerFrames[i] = poses[kind-20];
        field->fixedWalkers[i] = false;
      }
    }
  } else if(field->map == 16 && event >= 0 && event != 46 && !flag_set(flags, 14)) {
    for(unsigned i = 0; i < WALKER_SLOTS; i++) {
      if(!field->walkers[i].occupied || field->walkers[i].kind != 54) continue;
      field->walkerFrames[i] = 2;
      field->fixedWalkers[i] = true;
      break;
    }
  }
}

bool refresh_walkers(FieldObjects *field, int building,
                     const uint8_t flags[STORY_BYTES]) {
  if(!field || !flags || building < -1 || building >= BUILDING_COUNT) return false;
  if(building < 0 && field->map >= MAP_COUNT) return false;
  FieldObjects next = {0};
  unsigned list = building < 0 ? field->map : (unsigned)building;
  if(!load_characters(&next, list, flags, building >= 0)) return false;
  for(unsigned i = 0; i < WALKER_SLOTS; i++) {
    field->walkers[i] = next.walkers[i];
    field->events[i] = next.events[i];
    field->walkerFrames[i] = next.walkerFrames[i];
    field->fixedWalkers[i] = next.fixedWalkers[i];
  }
  return true;
}

bool load_field_objects(FieldObjects *out, unsigned map,
                        const uint8_t flags[STORY_BYTES]) {
  if(!out || !flags || map >= MAP_COUNT) return false;
  FieldObjects field = {.map=map};
  if(!load_scenery(&field, map, flags) ||
     !load_characters(&field, map, flags, false)) return false;
  *out = field;
  return true;
}

bool load_room_objects(FieldObjects *out, unsigned building,
                       const uint8_t flags[STORY_BYTES]) {
  Arrival room;
  if(!out || !flags || !building_arrival(&room, building, FACE_DOWN, false)) return false;
  FieldObjects field = {.map=room.map, .eventBusy=true};
  unsigned kind = scenery_records[building].kind;
  unsigned list = 49;
  if(kind == 4) list = 48;
  else if(kind == 12) list = 50;
  else if(building == 158) list = 21;
  else if(building == 159) list = 20;
  if(!load_scenery(&field, list, flags) ||
     !load_characters(&field, building, flags, true)) return false;
  *out = field;
  return true;
}
