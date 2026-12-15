#include "actors.h"

static int wrapped_delta(uint16_t value, uint16_t origin) {
  uint16_t delta = (uint16_t)(value - origin);
  return delta < 32768 ? (int)delta : (int)delta - 65536;
}

static void draw_pose(ActorFrame *frame, const ActorPose *pose, int originX, int originY,
                      unsigned palette, bool alternateTiles, int bottom) {
  for(unsigned i = 0; i < pose->count && frame->count < SPRITE_LIMIT; i++) {
    const SpritePart *part = &pose->parts[i];
    int y = originY + part->dy;
    int x = originX + part->dx;
    if(y < 0 || y >= bottom || x < -256 || x > 255) continue;

    /* Palette bits toggle the part's base color selection. */
    uint8_t attributes = part->attributes ^ (palette << 1);
    if(alternateTiles) attributes |= 1;
    frame->sprites[frame->count++] = (Sprite){
      .x = x, .y = (uint8_t)y, .tile = part->tile,
      .attributes = attributes, .large = pose->large
    };
  }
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
              palette, actor->alternateTiles, 240);
  }
}

void draw_world(ActorFrame *frame, const WorldActor slots[WORLD_SLOTS], WorldView view) {
  for(unsigned i = 0; i < WORLD_SLOTS; i++) {
    const WorldActor *actor = &slots[i];
    if(!actor->pose) continue;
    /* World coordinates wrap. A position just beyond 65535 can be visible. */
    int x = wrapped_delta(actor->position.x, view.camera.x);
    int y = wrapped_delta(actor->position.y, view.camera.y);
    if(!view.clipParts && (x < 0 || y < 0 || x >= WORLD_VIEW_LIMIT || y >= WORLD_VIEW_LIMIT))
      continue;
    draw_pose(frame, actor->pose, x, y, 0, true, view.clipParts ? view.bottom : 240);
  }
}
