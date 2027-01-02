#ifndef ENGINE_RESIDENTS_H
#define ENGINE_RESIDENTS_H
#include "scenery.h"

enum {
  FIELD_CHARACTERS = 72, ROOM_CHARACTERS = 43, RESIDENT_LISTS = 54,
  ALWAYS_VISIBLE = 255, ALWAYS_ENABLED = 255, DISABLED_EVENT = 254
};
typedef struct {
  uint8_t kind;
  WorldPoint position;
  uint8_t hideFlag, frame;
} Resident;
typedef struct { uint8_t halfWidth, halfHeight; } WalkerBounds;
typedef struct { uint8_t count, ids[WALKER_SLOTS]; } ResidentList;

extern const Resident outdoor_residents[FIELD_CHARACTERS], indoor_residents[ROOM_CHARACTERS];
extern const WalkerBounds walker_bounds[64];
extern const uint8_t walker_events[FIELD_CHARACTERS][2];
extern const uint8_t map_resident_list[MAP_COUNT], room_resident_list[BUILDING_COUNT];
extern const ResidentList resident_lists[RESIDENT_LISTS];
/* Automatic event on room entry. Zero is a valid event. */
int room_entry_event(unsigned building, const uint8_t flags[STORY_BYTES]);
WalkerEvent decode_walker_event(const uint8_t pair[2], const uint8_t flags[STORY_BYTES]);
/* After loading residents, apply the story poses for this destination.
 * Use -1 for outdoors or for no active event, respectively. */
void apply_entry_poses(FieldObjects *field, int building, int event, const uint8_t flags[STORY_BYTES]);
/* Rebuild walkers without undoing changes to scenery or field controls.
 * Pass -1 for the current outdoor map, otherwise use the building ID. */
bool refresh_walkers(FieldObjects *field, int building,
                     const uint8_t flags[STORY_BYTES]);
bool load_field_objects(FieldObjects *out, unsigned map,
                        const uint8_t flags[STORY_BYTES]);
bool load_room_objects(FieldObjects *out, unsigned building,
                       const uint8_t flags[STORY_BYTES]);
#endif
