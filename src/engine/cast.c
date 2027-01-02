#include "cast.h"
#include <string.h>

enum { SECOND_PAGE = 1, FRONT = 16, MIRROR_X = 64, MIRROR_Y = 128 };
#define PART(x,y,tile,palette,flags) {x, y, tile, 32 | ((palette)<<1) | (flags)}
#define SHAPE(id,large) [id] = {parts_##id, sizeof parts_##id / sizeof *parts_##id, large}
#include "actor_poses.inc"
#include "pose_lists.inc"

const ActorPose *actor_shape(unsigned id) {
  if(id == SCENERY_22) return &scenery_poses[22];
  if(id == SCENERY_28) return &scenery_poses[28];
  return id < ACTOR_SHAPES ? &shapes[id] : NULL;
}

bool load_player_poses(ActorPose poses[PLAYER_POSES], unsigned kind) {
  if(!poses || kind >= PLAYER_KINDS) return false;
  /* The first three kinds have dedicated lists. The others use a
   * window starting at the corresponding walker type. */
  if(kind >= PLAYER_SETS && walker_start[kind]+PLAYER_POSES > WALKER_POSES) return false;
  const uint8_t *frames = kind < PLAYER_SETS ? player_frames[kind] : walker_frames+walker_start[kind];
  for(unsigned i = 0; i < PLAYER_POSES; i++) {
    const ActorPose *pose = actor_shape(frames[i]);
    if(!pose) return false;
    poses[i] = *pose;
  }
  return true;
}

bool load_actor_assets(ActorAssets *assets) {
  if(!assets) return false;
  for(unsigned i = 0; i < WALKER_POSES; i++) {
    const ActorPose *pose = actor_shape(walker_frames[i]);
    if(!pose) return false;
    assets->walkerPoses[i] = *pose;
  }
  /* Three entry points into one pointer list. The opening selects index
   * 0x83 from the first base, beyond the second base. */
  for(unsigned i = 0; i < ACTOR_PALETTES; i++)
    if(!actor_palette(&assets->palettes[i], i)) return false;
  return true;
}

bool decode_actor(Actor *actor, const ActorAssets *assets, const uint8_t record[4],
                  uint8_t pose) {
  uint8_t flags = record[0];
  pose &= 0x7f;
  if(!(flags & 0x80) || pose >= POSE_COUNT) return false;
  /* The first two dispatch paths use the same palette table. */
  unsigned index = record[1];
  if(!(flags & 0x60)) {
    if(flags & 0x10) index += PORTRAIT_ELDER;
    else index = (index & 0x7f) + PORTRAIT_BALL_1;
  }
  if(index >= ACTOR_PALETTES) return false;
  *actor = (Actor){
    .x = record[3], .y = record[2], .alternateTiles = flags & 1,
    .paletteIndex = (flags >> 1) & 7,
    .palette = &assets->palettes[index],
    .pose = *actor_shape(screen_frames[pose])
  };
  return true;
}

static bool make_walker(Walker *walker, const ActorAssets *assets, unsigned kind,
                        WorldPoint position, unsigned frame) {
  if(kind >= WALKER_TYPES) return false;
  unsigned first = walker_start[kind];
  *walker = (Walker){.position=position, .poses=assets->walkerPoses+first,
                     .poseCount=walker_start[kind+1]-first, .frame=frame};
  return true;
}

/* $03:99B3 loads up to eight foreground sprites for a map. A set
 * high bit on X selects the small shadow on the first sprite sheet. */
const FieldOverlay overlay_sites[OVERLAY_SITES] = {
  {{856,852},false}, {{800,792},true}, {{560,2196},false},
  {{304,2708},false}, {{856,964},false}, {{600,452},false},
  {{472,1124},false}, {{672,1124},false}, {{400,916},false},
  {{648,420},false}, {{1096,308},false}, {{952,212},false},
  {{568,212},false}, {{1840,660},false}, {{392,420},false}
};
const OverlayList overlay_lists[OVERLAY_LISTS] = {
  {0,0}, {0,2}, {2,1}, {3,3}, {6,7}, {13,1}, {14,1}
};
const uint8_t map_overlays[OVERLAY_MAPS] = {
  [0]=1, [8]=6, [9]=2, [11]=3, [13]=4, [15]=6, [16]=5, [25]=5, [27]=4
};

static const SpritePart entrance_parts[] = {
  PART( 0,  4,207,4,MIRROR_X), PART( 0,-4,206,4,MIRROR_X), PART( 0,-12,205,4,MIRROR_X),
  PART(-8,  4,207,4,0),        PART(-8,-4,206,4,0),        PART(-8,-12,205,4,0)
};
const ActorPose entrance_pose = {entrance_parts,6,false};

/* $03:994C clips the anchor first, then clips each part vertically. */
void draw_field_overlays(ActorFrame *frame, unsigned map, WorldPoint camera) {
  if(map >= OVERLAY_MAPS) return;
  OverlayList list = overlay_lists[map_overlays[map]];
  for(unsigned i = 0; i < list.count; i++) {
    FieldOverlay site = overlay_sites[list.first+i];
    uint16_t x = site.position.x-camera.x, y = site.position.y-camera.y;
    if(x >= WORLD_VIEW_LIMIT || y >= WORLD_VIEW_LIMIT) continue;
    const ActorPose *pose = site.shadow ? actor_shape(PLAYER_0_00) : &entrance_pose;
    draw_pose(frame,pose,x,y,0,!site.shadow,240,false);
  }
}

bool draw_field_objects(ActorFrame *frame, const ActorAssets *assets, const FieldObjects *field,
                        WorldView view, unsigned tick) {
  WorldActor scenery[WORLD_SLOTS] = {0};
  Walker walkers[WALKER_SLOTS] = {0};
  for(unsigned i = 0; i < WORLD_SLOTS; i++) {
    const WorldObject *object = &field->objects[i];
    if(!object->occupied) continue;
    unsigned kind = object->kind;
    if(kind >= WORLD_POSES) return false;
    scenery[i] = (WorldActor){object->position, &scenery_poses[kind]};
  }
  for(unsigned i = 0; i < WALKER_SLOTS; i++) {
    const WorldObject *actor = &field->walkers[i];
    if(!actor->occupied) continue;
    if(!make_walker(&walkers[i], assets, actor->kind, actor->position, field->walkerFrames[i]))
      return false;
    walkers[i].fixed = field->fixedWalkers[i];
  }
  unsigned start = frame->count;
  draw_world(frame, scenery, view);
  if(draw_walkers(frame, walkers, view.camera, tick)) {
    draw_field_overlays(frame,field->map,view.camera);
    return true;
  }
  frame->count = start;
  return false;
}

static Actor screen_actor(const ActorAssets *assets, unsigned palette, unsigned index,
                          unsigned pose, WorldPoint position) {
  return (Actor){
    .palette=&assets->palettes[palette], .paletteIndex=index,
    .pose=*actor_shape(screen_frames[pose]),
    .alternateTiles=true, .x=position.x, .y=position.y
  };
}

bool load_opening_pair(Actor pair[2], const ActorAssets *assets) {
  if(!pair || !assets) return false;
  pair[0] = screen_actor(assets, 0, 5, 0, (WorldPoint){192,112});
  pair[1] = screen_actor(assets, 1, 4, 1, (WorldPoint){64,112});
  return true;
}

bool replace_screen_leader(StoryCast *cast, const ActorAssets *assets, StoryCommand cue) {
  if(!cast || !assets || cue.op != STORY_REPLACE_SCREEN_LEADER ||
     cue.position.x > 255 || cue.position.y > 255) return false;
  cast->screen[0] = screen_actor(assets, 0, 0, 2, cue.position);
  cast->visible[0] = true;
  return true;
}

StoryCommand invasion_portrait(unsigned script) {
  StoryCommand cue = {.op=STORY_SHOW_SCREEN_ACTOR,.position={32,200}};
  switch(script) {
    case 147: case 143: cue.value = 9; break;
    case 148: case 144:
      cue.value = script == 148 ? 1 : 0;
      cue.target = 1;
      cue.detail = 6;
      break;
    case 149:
      cue.value = 15;
      cue.position.x = 224;
      break;
    default: cue.op = STORY_UNKNOWN;
  }
  return cue;
}

bool show_screen_actor(StoryCast *cast, const ActorAssets *assets, StoryCommand cue) {
  if(!cast || !assets || cue.op != STORY_SHOW_SCREEN_ACTOR || cue.value >= ACTOR_PALETTES ||
     cue.target >= POSE_COUNT || cue.detail >= ACTOR_SLOTS ||
     cue.position.x > 255 || cue.position.y > 255) return false;
  unsigned slot = 0;
  while(slot < ACTOR_SLOTS && cast->visible[slot]) slot++;
  if(slot == ACTOR_SLOTS) return false;
  cast->screen[slot] = screen_actor(assets, cue.value, cue.detail, cue.target, cue.position);
  cast->visible[slot] = true;
  return true;
}

bool draw_story_cast(ActorFrame *frame, const ActorAssets *assets, const StoryCast *cast,
                     WorldPoint camera, unsigned tick, bool sharePalette) {
  if(!frame || !assets || !cast) return false;
  Walker walkers[WALKER_SLOTS] = {0};
  for(unsigned i = 0; i < SCENE_ACTORS; i++) {
    const SceneActor *actor = &cast->actors[i];
    if(!actor->present) break;
    if(!make_walker(&walkers[i], assets, actor->kind, actor->motion.position,
                    actor->fixed ? actor->pose : 2u*actor->motion.facing)) return false;
    walkers[i].fixed = actor->fixed;
    walkers[i].primaryTiles = actor->primaryTiles;
  }
  unsigned start = frame->count;
  if(!draw_walkers(frame, walkers, camera, tick)) {
    frame->count = start;
    return false;
  }
  /* Story scenery is packed. An empty slot terminates the entire list. */
  for(unsigned i = 0; i < SCENE_SCENERY; i++) {
    const SceneScenery *object = &cast->scenery[i];
    if(!object->occupied) break;
    if(object->kind >= WORLD_POSES) {
      frame->count = start;
      return false;
    }
    draw_world_pose(frame, &scenery_poses[object->kind], object->position,
                    (WorldView){.camera=camera}, !object->primaryTiles);
  }
  const Actor *slots[ACTOR_SLOTS] = {0};
  for(unsigned i = 0; i < ACTOR_SLOTS; i++)
    if(cast->visible[i]) slots[i] = &cast->screen[i];
  draw_actors(frame, slots, sharePalette, cast->sharedPalette);
  return true;
}

/* Each screen character occupies one half of two consecutive tile rows.
 * The source half is selected per character, independently of the slot. */
bool load_screen_tiles(uint8_t tiles[FIELD_SPRITE_BYTES], StoryCommand cue, unsigned step) {
  if(!tiles) return false;
  unsigned id, dest;
  if(cue.op == STORY_SEPARATE_PAIR && step < 2) {
    id = step;
    dest = 0x2000+step*256;
  } else if(cue.op == STORY_REPLACE_SCREEN_LEADER && !step) {
    id = 0;
    dest = 0x2400;
  } else if(cue.op == STORY_SHOW_SCREEN_ACTOR && !step && cue.target < 2) {
    id = cue.value;
    dest = 0x2000+cue.target*256;
  } else return false;
  Portrait face;
  uint8_t data[512];
  if(id >= 16 || !load_portrait(&face, id) || !portrait_tiles(data, &face)) return false;
  /* The two screen strips contain rows 0 and 2, then 1 and 3. */
  for(unsigned row = 0; row < 4; row++)
    memcpy(tiles+dest+512*(row%2)+128*(row/2), data+128*row, 128);
  return true;
}
