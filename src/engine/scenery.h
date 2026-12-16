#ifndef ENGINE_SCENERY_H
#define ENGINE_SCENERY_H
#include "landscape.h"
#include "story.h"

enum {
  BUILDING_COUNT = 160, SCENERY_COUNT = 231, SCENERY_LISTS = 51,
  WORLD_POSES = 31, WORLD_PART_LIMIT = 60, STORY_BYTES = 32, NO_RETURN = 255,
  FIRST_CHANGING_OBJECT = 184, CHANGING_OBJECTS = 27
};
typedef struct { uint8_t kind; WorldPoint position; uint8_t returnMap; } SceneryRecord;
typedef struct { uint8_t halfWidth, halfHeight, room; } SceneryKind;
typedef struct { uint8_t count, ids[WORLD_SLOTS]; } SceneryList;
extern const SceneryRecord scenery_records[SCENERY_COUNT];
extern const SceneryKind scenery_kinds[WORLD_POSES];
extern const SceneryList scenery_lists[SCENERY_LISTS];
extern const uint8_t scenery_sources[SCENERY_LISTS], scenery_flags[CHANGING_OBJECTS];
extern const ActorPose scenery_poses[WORLD_POSES];

bool load_scenery(FieldObjects *field, unsigned list, const uint8_t flags[STORY_BYTES]);

typedef struct { unsigned map; WorldPoint position; Facing facing; } Arrival;
bool building_arrival(Arrival *out, unsigned building,
                      Facing facing, bool eventActive);
/* Ordinary return through the door. Scripted relocations supply their own coordinates. */
bool building_return(Arrival *out, unsigned building);
#endif
