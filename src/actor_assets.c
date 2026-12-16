#include "actor_assets.h"

static unsigned word(const uint8_t *p) {
  return p[0] + 256u * p[1];
}

static unsigned load_pose(const uint8_t *bank, unsigned address, SpritePart *parts,
                          unsigned capacity, bool *large) {
  if(address < 0x8000) return 0;
  unsigned offset = address - 0x8000;
  *large = bank[offset++] & 1;
  for(unsigned i = 0; offset < 0x8000; i++, offset += 4) {
    const uint8_t *part = bank + offset;
    if(part[0] == 0x80) return i;
    if(offset > 0x7ffc || i >= capacity) return 0;
    parts[i] = (SpritePart){
      .dy = (int8_t)part[0], .tile = part[1],
      .attributes = part[2], .dx = (int8_t)part[3]
    };
  }
  return 0;
}

bool load_actor_assets(ActorAssets *assets, const uint8_t *rom, size_t size) {
  if(!rom || size != 0x100000) return false;
  *assets = (ActorAssets){0};
  const uint8_t *bank2 = rom + 2 * 0x8000;
  for(unsigned i = 0; i < POSE_COUNT; i++) {
    unsigned address = word(bank2 + 0x2264 + 2*i);
    if(load_pose(bank2, address, assets->parts[i], PARTS_PER_POSE,
                 &assets->large[i]) != PARTS_PER_POSE) return false;
  }
  for(unsigned i = 0; i < WORLD_POSES; i++) {
    unsigned address = word(bank2 + 0x2e + 2*i);
    assets->worldCounts[i] = load_pose(bank2, address, assets->worldParts[i],
                                      WORLD_PART_LIMIT, &assets->worldLarge[i]);
    if(!assets->worldCounts[i]) return false;
  }

  /* $02:806C points into a contiguous set of pose lists at $02:80E0. */
  for(unsigned i = 0; i < WALKER_TYPES; i++) {
    unsigned address = word(bank2 + 0x6c + 2*i);
    if(address < 0x80e0 || address >= 0x826a || address % 2) return false;
    assets->walkerStart[i] = (address - 0x80e0) / 2;
    if(i && assets->walkerStart[i] <= assets->walkerStart[i-1]) return false;
  }
  assets->walkerStart[WALKER_TYPES] = WALKER_POSES;
  for(unsigned i = 0; i < WALKER_POSES; i++) {
    ActorPose *pose = &assets->walkerPoses[i];
    pose->parts = assets->walkerParts[i];
    pose->count = load_pose(bank2, word(bank2 + 0xe0 + 2*i),
                            assets->walkerParts[i], WORLD_PART_LIMIT, &pose->large);
    if(!pose->count) return false;
  }

  /* Three entry points into one pointer list. The opening selects index
   * 0x83 from the first base, beyond the second base. */
  for(unsigned i = 0; i < ACTOR_PALETTES; i++)
    if(!actor_palette(&assets->palettes[i], rom, i)) return false;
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
    if(flags & 0x10) index += (0xa356 - 0xa284) / 2;
    else index = (index & 0x7f) + (0xa398 - 0xa284) / 2;
  }
  if(index >= ACTOR_PALETTES) return false;
  *actor = (Actor){
    .x = record[3], .y = record[2], .alternateTiles = flags & 1,
    .paletteIndex = (flags >> 1) & 7,
    .palette = &assets->palettes[index],
    .pose = {assets->parts[pose], PARTS_PER_POSE, assets->large[pose]}
  };
  return true;
}

static bool make_walker(Walker *walker, const ActorAssets *assets, unsigned kind,
                        WorldPoint position, unsigned frame) {
  if(kind >= WALKER_TYPES) return false;
  unsigned first = assets->walkerStart[kind];
  *walker = (Walker){.position=position, .poses=assets->walkerPoses+first,
                     .poseCount=assets->walkerStart[kind+1]-first, .frame=frame};
  return true;
}

bool draw_field_objects(ActorFrame *frame, const ActorAssets *assets, const FieldObjects *field,
                        WorldView view, unsigned tick) {
  WorldActor scenery[WORLD_SLOTS] = {0};
  ActorPose poses[WORLD_SLOTS];
  Walker walkers[WALKER_SLOTS] = {0};
  for(unsigned i = 0; i < WORLD_SLOTS; i++) {
    const WorldObject *object = &field->objects[i];
    if(!object->occupied) continue;
    unsigned kind = object->kind;
    if(kind >= WORLD_POSES) return false;
    poses[i] = (ActorPose){assets->worldParts[kind], assets->worldCounts[kind],
                           assets->worldLarge[kind]};
    scenery[i] = (WorldActor){object->position, &poses[i]};
  }
  for(unsigned i = 0; i < WALKER_SLOTS; i++) {
    const WorldObject *actor = &field->walkers[i];
    if(!actor->occupied) continue;
    if(!make_walker(&walkers[i], assets, actor->kind, actor->position, field->walkerFrames[i]))
      return false;
  }
  unsigned start = frame->count;
  draw_world(frame, scenery, view);
  if(draw_walkers(frame, walkers, view.camera, tick)) return true;
  frame->count = start;
  return false;
}

bool show_screen_actor(StoryCast *cast, const ActorAssets *assets, StoryCommand cue) {
  if(!cast || !assets || cue.op != STORY_SHOW_SCREEN_ACTOR || cue.value >= ACTOR_PALETTES ||
     cue.target >= POSE_COUNT || cue.detail >= ACTOR_SLOTS ||
     cue.position.x > 255 || cue.position.y > 255) return false;
  unsigned slot = 0;
  while(slot < ACTOR_SLOTS && cast->visible[slot]) slot++;
  if(slot == ACTOR_SLOTS) return false;
  cast->screen[slot] = (Actor){
    .palette=&assets->palettes[cue.value], .paletteIndex=cue.detail,
    .pose={assets->parts[cue.target], PARTS_PER_POSE, assets->large[cue.target]},
    .alternateTiles=true, .x=cue.position.x, .y=cue.position.y
  };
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
                    2u*actor->motion.facing)) return false;
  }
  unsigned start = frame->count;
  if(!draw_walkers(frame, walkers, camera, tick)) {
    frame->count = start;
    return false;
  }
  const Actor *slots[ACTOR_SLOTS] = {0};
  for(unsigned i = 0; i < ACTOR_SLOTS; i++)
    if(cast->visible[i]) slots[i] = &cast->screen[i];
  draw_actors(frame, slots, sharePalette, cast->sharedPalette);
  return true;
}
