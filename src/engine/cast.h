#ifndef ENGINE_CAST_H
#define ENGINE_CAST_H
#include "portraits.h"
#include "field_art.h"

enum {
  PLAYER_SETS = 3, PLAYER_KINDS = 23, PLAYER_POSES = 25, PLAYER_FRAMES = 26,
  POSE_COUNT = 16, WALKER_TYPES = 58, WALKER_POSES = 197
};
enum ActorShape {
#include "pose_ids.inc"
  ACTOR_SHAPES, SCENERY_22 = ACTOR_SHAPES, SCENERY_28
};
extern const uint8_t player_frames[PLAYER_SETS][PLAYER_FRAMES];
extern const uint8_t walker_start[WALKER_TYPES+1], walker_frames[WALKER_POSES];
extern const uint8_t screen_frames[POSE_COUNT];

typedef struct {
  ActorPose walkerPoses[WALKER_POSES];
  Palette palettes[ACTOR_PALETTES];
} ActorAssets;

const ActorPose *actor_shape(unsigned id);
bool load_player_poses(ActorPose poses[PLAYER_POSES], unsigned kind);
bool load_actor_assets(ActorAssets *assets);
bool decode_actor(Actor *actor, const ActorAssets *assets, const uint8_t record[4],
                  uint8_t pose);
bool load_opening_pair(Actor pair[2], const ActorAssets *assets);
bool replace_screen_leader(StoryCast *cast, const ActorAssets *assets, StoryCommand cue);
/* Portrait, screen position and tile row for a mid-battle conversation. */
StoryCommand invasion_portrait(unsigned script);
bool show_screen_actor(StoryCast *cast, const ActorAssets *assets, StoryCommand cue);
bool draw_story_cast(ActorFrame *frame, const ActorAssets *assets, const StoryCast *cast,
                     WorldPoint camera, unsigned tick, bool sharePalette);
/* Small foreground sprites placed separately from solid scenery. */
enum { OVERLAY_MAPS = 32, OVERLAY_SITES = 15, OVERLAY_LISTS = 7 };
typedef struct { WorldPoint position; bool shadow; } FieldOverlay;
typedef struct { uint8_t first, count; } OverlayList;
extern const FieldOverlay overlay_sites[OVERLAY_SITES];
extern const OverlayList overlay_lists[OVERLAY_LISTS];
extern const uint8_t map_overlays[OVERLAY_MAPS];
extern const ActorPose entrance_pose;
void draw_field_overlays(ActorFrame *frame, unsigned map, WorldPoint camera);

/* Append scenery and animated characters in field drawing order. */
bool draw_field_objects(ActorFrame *frame, const ActorAssets *assets, const FieldObjects *field,
                        WorldView view, unsigned tick);

/* Load steps 0 and 1 for the opening pair, step 0 for a single actor. */
bool load_screen_tiles(uint8_t tiles[FIELD_SPRITE_BYTES], StoryCommand cue, unsigned step);

#endif
