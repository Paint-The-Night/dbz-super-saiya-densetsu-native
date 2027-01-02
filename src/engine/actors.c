#include "actors.h"

static int wrapped_delta(uint16_t value, uint16_t origin) {
  uint16_t delta = (uint16_t)(value - origin);
  return delta < 32768 ? (int)delta : (int)delta - 65536;
}

/* The sprite engine reflects offsets in one byte before adding the
 * screen position. A distant piece can wrap to the opposite side. */
static int reflected_offset(int offset) {
  int reflected = -8-offset;
  return reflected < -128 ? reflected+256 : reflected;
}

void draw_pose(ActorFrame *frame, const ActorPose *pose, int originX, int originY,
               unsigned palette, bool alternateTiles, int bottom, bool mirror) {
  draw_pose_flipped(frame,pose,originX,originY,palette,alternateTiles,bottom,mirror,false);
}

static void place_pose(ActorFrame *frame, const ActorPose *pose, int originX, int originY,
               unsigned palette, bool alternateTiles, int bottom, bool mirror, bool invert, bool wrap) {
  for(unsigned i = 0; i < pose->count && frame->count < SPRITE_LIMIT; i++) {
    const SpritePart *part = &pose->parts[i];
    int y = originY + (invert ? reflected_offset(part->dy) : part->dy);
    /* Mirror around the origin, accounting for the tile's width. */
    int x = originX + (mirror ? reflected_offset(part->dx) : part->dx);
    if(wrap) {
      x = (uint8_t)x;
      y = (uint8_t)y;
      /* The last sixteen rows wrap around to the top of the screen. */
      if(y >= bottom && y < 240) continue;
    } else if(y < 0 || y >= bottom || x < -256 || x > 255) continue;

    /* Palette bits toggle the part's base color selection. */
    uint8_t attributes = part->attributes ^ (palette << 1);
    if(alternateTiles) attributes |= 1;
    if(mirror) attributes ^= 0x40;
    if(invert) attributes ^= 0x80;
    frame->sprites[frame->count++] = (Sprite){
      .x = x, .y = (uint8_t)y, .tile = part->tile,
      .attributes = attributes, .large = pose->large
    };
  }
}

void draw_pose_flipped(ActorFrame *frame, const ActorPose *pose, int originX, int originY,
               unsigned palette, bool alternateTiles, int bottom, bool mirror, bool invert) {
  place_pose(frame,pose,originX,originY,palette,alternateTiles,bottom,mirror,invert,false);
}

void draw_wrapped_pose(ActorFrame *frame, const ActorPose *pose, int originX, int originY,
               unsigned palette, bool alternateTiles, int bottom, bool mirror, bool invert) {
  place_pose(frame,pose,originX,originY,palette,alternateTiles,bottom,mirror,invert,true);
}

void draw_actors(ActorFrame *frame, const Actor *slots[ACTOR_SLOTS],
                 bool useSharedPalette, uint8_t sharedPalette) {
  for(unsigned i = 0; i < ACTOR_SLOTS; i++) {
    const Actor *actor = slots[i];
    if(!actor) continue;
    unsigned palette = (useSharedPalette ? sharedPalette : actor->paletteIndex) % ACTOR_SLOTS;
    frame->palettes[palette] = *actor->palette;
    frame->paletteUpdates++;
    /* This slot format anchors the pose one pixel below its origin. */
    draw_pose(frame, &actor->pose, actor->x, (uint8_t)(actor->y - 1),
              palette, actor->alternateTiles, 240, false);
  }
}

void draw_world_pose(ActorFrame *frame, const ActorPose *pose, WorldPoint position,
                     WorldView view, bool alternateTiles) {
  /* World coordinates wrap. A position just beyond 65535 can be visible. */
  int x = wrapped_delta(position.x, view.camera.x);
  int y = wrapped_delta(position.y, view.camera.y);
  if(!view.clipParts && (x < 0 || y < 0 || x >= WORLD_VIEW_LIMIT || y >= WORLD_VIEW_LIMIT))
    return;
  draw_pose(frame, pose, x, y, 0, alternateTiles, view.clipParts ? view.bottom : 240, false);
}

void draw_world(ActorFrame *frame, const WorldActor slots[WORLD_SLOTS], WorldView view) {
  for(unsigned i = 0; i < WORLD_SLOTS; i++)
    if(slots[i].pose) draw_world_pose(frame, slots[i].pose, slots[i].position, view, true);
}

bool draw_walkers(ActorFrame *frame, const Walker slots[WALKER_SLOTS],
                  WorldPoint camera, unsigned tick) {
  unsigned phase = (tick / WALKER_PERIOD) % 2;
  for(unsigned i = 0; i < WALKER_SLOTS; i++) {
    const Walker *actor = &slots[i];
    if(!actor->poses) continue;
    int x = wrapped_delta(actor->position.x, camera.x);
    int y = wrapped_delta(actor->position.y, camera.y);
    if(x < 0 || y < 0 || x >= WORLD_VIEW_LIMIT || y >= WORLD_VIEW_LIMIT) continue;

    unsigned pose = actor->frame + (actor->fixed ? 0 : phase);
    if(pose >= actor->poseCount) return false;
    draw_pose(frame, &actor->poses[pose], x, y, 0, !actor->primaryTiles, 240,
              actor->frame >= WALKER_MIRROR_FRAME);
  }
  return true;
}
