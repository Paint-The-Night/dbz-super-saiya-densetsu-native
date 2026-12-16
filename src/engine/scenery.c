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
