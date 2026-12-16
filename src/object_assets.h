#ifndef OBJECT_ASSETS_H
#define OBJECT_ASSETS_H
#include "terrain_assets.h"

enum { STORY_BYTES = 32, FIELD_CHARACTERS = 72 };
WalkerEvent decode_walker_event(const uint8_t pair[2], const uint8_t flags[STORY_BYTES]);
/* Rebuild walkers without undoing changes to scenery or field controls.
 * Pass -1 for the current outdoor map, otherwise use the building ID. */
bool refresh_walkers(FieldObjects *field, const uint8_t *rom, int building,
                     const uint8_t flags[STORY_BYTES]);
bool load_field_objects(FieldObjects *out, const uint8_t *rom, unsigned map,
                        const uint8_t flags[STORY_BYTES]);
bool load_room_objects(FieldObjects *out, const uint8_t *rom, unsigned building,
                       const uint8_t flags[STORY_BYTES]);
#endif
