#ifndef ACTOR_ASSETS_H
#define ACTOR_ASSETS_H
#include "actor_palette.h"
#include "engine/story.h"
#include <stddef.h>

enum { POSE_COUNT = 16, PARTS_PER_POSE = 4 };
enum { WORLD_POSES = 31, WORLD_PART_LIMIT = 60 };
enum { WALKER_TYPES = 58, WALKER_POSES = 197 };
typedef struct {
  unsigned walkerStart[WALKER_TYPES + 1];
  SpritePart walkerParts[WALKER_POSES][WORLD_PART_LIMIT];
  ActorPose walkerPoses[WALKER_POSES];
  SpritePart worldParts[WORLD_POSES][WORLD_PART_LIMIT];
  uint8_t worldCounts[WORLD_POSES];
  bool worldLarge[WORLD_POSES];
  SpritePart parts[POSE_COUNT][PARTS_PER_POSE];
  bool large[POSE_COUNT];
  Palette palettes[ACTOR_PALETTES];
} ActorAssets;

/* Decode the Rev 1 actor tables once in their final location. Do not move the struct. Keep assets alive while actors use them. */
bool load_actor_assets(ActorAssets *assets, const uint8_t *rom, size_t size);
bool decode_actor(Actor *actor, const ActorAssets *assets, const uint8_t record[4],
                  uint8_t pose);
bool show_screen_actor(StoryCast *cast, const ActorAssets *assets, StoryCommand cue);
bool draw_story_cast(ActorFrame *frame, const ActorAssets *assets, const StoryCast *cast,
                     WorldPoint camera, unsigned tick, bool sharePalette);
/* Append scenery and animated characters in field drawing order. */
bool draw_field_objects(ActorFrame *frame, const ActorAssets *assets, const FieldObjects *field,
                        WorldView view, unsigned tick);
#endif
