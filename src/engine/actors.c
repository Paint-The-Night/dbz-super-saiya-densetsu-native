#include "actors.h"

static void draw_pose(ActorFrame *frame, const Actor *actor, unsigned palette) {
  /* The anchor is one pixel below the pose origin, with byte wrap. */
  int originY = (uint8_t)(actor->y - 1);
  for(unsigned i = 0; i < actor->pose.count && frame->count < SPRITE_LIMIT; i++) {
    const SpritePart *part = &actor->pose.parts[i];
    int y = originY + part->dy;
    int x = actor->x + part->dx;
    if(y < 0 || y >= 240 || x > 255) continue;

    /* Palette bits toggle the part's base color selection. */
    uint8_t attributes = part->attributes ^ (palette << 1);
    if(actor->alternateTiles) attributes |= 1;
    frame->sprites[frame->count++] = (Sprite){
      .x = x, .y = (uint8_t)y, .tile = part->tile,
      .attributes = attributes, .large = actor->pose.large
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
    draw_pose(frame, actor, palette);
  }
}
