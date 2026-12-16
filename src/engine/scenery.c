#include "scenery.h"
#include <string.h>
#include "scenery_data.inc"
#include "scenery_poses.inc"

/* A changed object keeps its slot even if the story removes it. */
bool load_scenery(FieldObjects *field, unsigned list, const uint8_t flags[STORY_BYTES]) {
  if(!field || !flags || list >= SCENERY_LISTS || scenery_sources[list] >= SCENERY_LISTS)
    return false;
  const SceneryList *scene = &scenery_lists[scenery_sources[list]];
  if(scene->count > WORLD_SLOTS) return false;
  memset(field->objects, 0, sizeof field->objects);
  for(unsigned slot = 0; slot < scene->count; slot++) {
    unsigned id = scene->ids[slot];
    if(id >= SCENERY_COUNT) return false;
    SceneryRecord object = scenery_records[id];
    unsigned kind = object.kind;
    if(id >= FIRST_CHANGING_OBJECT && id < FIRST_CHANGING_OBJECT+CHANGING_OBJECTS) {
      unsigned variant = id-FIRST_CHANGING_OBJECT;
      unsigned bit = scenery_flags[variant];
      if(flags[bit/8] & (1u << (bit%8))) {
        if(variant == 11 || variant == 14 || variant == 17 || variant == 20 || variant == 24)
          continue;
        kind++;
      }
    }
    if(kind >= WORLD_POSES) return false;
    SceneryKind bounds = scenery_kinds[kind];
    field->objects[slot] = (WorldObject){
      .occupied=true, .passive=kind >= 18, .kind=kind, .id=id,
      .position=object.position, .halfWidth=bounds.halfWidth, .halfHeight=bounds.halfHeight
    };
  }
  return true;
}

bool building_arrival(Arrival *out, unsigned building,
                      Facing facing, bool eventActive) {
  if(building >= BUILDING_COUNT) return false;
  unsigned kind = scenery_records[building].kind;
  unsigned layout = scenery_kinds[kind].room;
  if(layout >= ROOM_LAYOUTS) return false;
  WorldPoint position = {128,168};
  if(building == 50) position.y = 120;
  if(building == 158 || building == 159) {
    facing = FACE_DOWN;
    if(building == 159) position = (WorldPoint){76,112};
    else position = eventActive ? (WorldPoint){128,142} : (WorldPoint){80,128};
  }
  *out = (Arrival){MAP_COUNT + layout, position, facing};
  return true;
}

bool building_return(Arrival *out, unsigned building) {
  if(building >= BUILDING_COUNT) return false;
  unsigned map = scenery_records[building].returnMap;
  if(map >= MAP_COUNT) return false;
  WorldPoint door = scenery_records[building].position;
  door.y += 16;
  *out = (Arrival){map, door, FACE_DOWN};
  return true;
}
