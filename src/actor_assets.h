#ifndef ACTOR_ASSETS_H
#define ACTOR_ASSETS_H
#include "engine/portraits.h"
#include "engine/field_art.h"
#include "engine/chase.h"
#include <stddef.h>

enum { PLAYER_POSES = 25 };
enum { POSE_COUNT = 16, PARTS_PER_POSE = 4 };
enum { WALKER_TYPES = 58, WALKER_POSES = 197 };
typedef struct {
  unsigned walkerStart[WALKER_TYPES + 1];
  SpritePart walkerParts[WALKER_POSES][WORLD_PART_LIMIT];
  ActorPose walkerPoses[WALKER_POSES];
  SpritePart parts[POSE_COUNT][PARTS_PER_POSE];
  bool large[POSE_COUNT];
  Palette palettes[ACTOR_PALETTES];
} ActorAssets;

bool load_player_poses(ActorPose poses[PLAYER_POSES], SpritePart parts[PLAYER_POSES][WORLD_PART_LIMIT], const uint8_t *rom,
                        unsigned kind);
bool load_chase_art(ChaseArt *art, const uint8_t *rom, size_t size);

/* Decode the Rev 1 actor tables once in their final location. Do not move the struct. Keep assets alive while actors use them. */
bool load_actor_assets(ActorAssets *assets, const uint8_t *rom, size_t size);
bool decode_actor(Actor *actor, const ActorAssets *assets, const uint8_t record[4],
                  uint8_t pose);
bool load_opening_pair(Actor pair[2], const ActorAssets *assets);
bool replace_screen_leader(StoryCast *cast, const ActorAssets *assets, StoryCommand cue);
bool show_screen_actor(StoryCast *cast, const ActorAssets *assets, StoryCommand cue);
bool draw_story_cast(ActorFrame *frame, const ActorAssets *assets, const StoryCast *cast,
                     WorldPoint camera, unsigned tick, bool sharePalette);
/* Append scenery and animated characters in field drawing order. */
bool draw_field_objects(ActorFrame *frame, const ActorAssets *assets, const FieldObjects *field,
                        WorldView view, unsigned tick);

/* Load steps 0 and 1 for the opening pair, step 0 for a single actor. */
bool load_screen_tiles(uint8_t tiles[FIELD_SPRITE_BYTES], StoryCommand cue, unsigned step);

#endif
