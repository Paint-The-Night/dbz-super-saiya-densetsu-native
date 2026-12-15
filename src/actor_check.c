#include "actor_check.h"

static unsigned word(const uint8_t *p) {
  return p[0] + 256u * p[1];
}

static ActorFrame *begin_frame(ActorCheck *check, const uint8_t *ram, unsigned offset) {
  ActorFrame *frame = &check->expected;
  for(unsigned p = 0; p < ACTOR_SLOTS; p++)
    for(unsigned j = 0; j < PALETTE_COLORS; j++)
      frame->palettes[p].colors[j] = word(ram + 0x300 + 32*p + 2*j);
  frame->paletteUpdates = ram[0x715];
  check->first = frame->count = offset / 4;
  return frame;
}

void predict_walkers(ActorCheck *check, const uint8_t *ram) {
  Walker slots[WALKER_SLOTS] = {0};
  unsigned offset = word(ram + 0x55);
  check->pending = false;
  if(offset % 4 || offset > 4 * SPRITE_LIMIT) {
    check->walker_skipped++;
    return;
  }
  for(unsigned i = 0; i < WALKER_SLOTS; i++) {
    const uint8_t *record = ram + 0x1180 + 7*i;
    if(!(record[0] & 128)) continue;
    unsigned type = record[0] & 63;
    if(type >= WALKER_TYPES) {
      check->walker_skipped++;
      return;
    }
    unsigned first = check->assets.walkerStart[type];
    slots[i] = (Walker){
      .position = {word(record+2), word(record+4)},
      .poses = &check->assets.walkerPoses[first],
      .poseCount = check->assets.walkerStart[type+1] - first,
      .frame = record[6] & 127, .fixed = (record[6] & 128) != 0
    };
  }
  WorldPoint camera = {word(ram+0x33), word(ram+0x35)};
  if(!draw_walkers(begin_frame(check, ram, offset), slots, camera, ram[0x4f])) {
    check->walker_skipped++;
    return;
  }
  check->pass = WALKER_PASS;
  check->pending = true;
}

void predict_world(ActorCheck *check, const uint8_t *ram) {
  WorldActor slots[WORLD_SLOTS] = {0};
  ActorPose poses[WORLD_SLOTS];
  unsigned offset = word(ram + 0x55);
  check->pending = false;
  if(offset % 4 || offset > 4 * SPRITE_LIMIT) {
    check->world_skipped++;
    return;
  }
  ActorFrame *frame = begin_frame(check, ram, offset);
  for(unsigned i = 0; i < WORLD_SLOTS; i++) {
    const uint8_t *record = ram + 0x1000 + 6*i;
    if(!(record[0] & 0x80)) continue;
    unsigned id = record[0] & 31;
    if(id >= WORLD_POSES) {
      check->world_skipped++;
      return;
    }
    poses[i] = (ActorPose){check->assets.worldParts[id], check->assets.worldCounts[id],
                           check->assets.worldLarge[id]};
    slots[i] = (WorldActor){{word(record+2), word(record+4)}, &poses[i]};
  }
  WorldView view = {{word(ram+0x33), word(ram+0x35)}, (ram[0x1e7] & 0x80) != 0, ram[0x0e]};
  draw_world(frame, slots, view);
  check->pass = WORLD_PASS;
  check->pending = true;
}

/* Observe a routine without consuming any emulated bus cycles. */
void predict_actors(ActorCheck *check, const uint8_t *ram) {
  Actor actors[ACTOR_SLOTS];
  const Actor *slots[ACTOR_SLOTS] = {0};
  unsigned offset = word(ram + 0x55);
  check->pending = false;
  if(offset % 4 || offset > 4 * SPRITE_LIMIT) {
    check->skipped++;
    return;
  }
  bool occupied = false;
  for(unsigned i = 0; i < ACTOR_SLOTS; i++) {
    const uint8_t *record = ram + 0xd00 + 4*i;
    if(!(record[0] & 0x80)) continue;
    if(!decode_actor(&actors[i], &check->assets, record, ram[0xd40+i])) {
      check->skipped++;
      return;
    }
    slots[i] = &actors[i];
    occupied = true;
  }
  ActorFrame *frame = begin_frame(check, ram, offset);
  check->pass = SLOT_PASS;
  draw_actors(frame, slots, !ram[0x61] && ram[0xd86] < 128, ram[0xd85]);
  check->pending = true;
  check->occupied += occupied;
}

static bool matches(const ActorCheck *check, const uint8_t *ram) {
  const ActorFrame *frame = &check->expected;
  if(frame->paletteUpdates != ram[0x715] || frame->count * 4 != word(ram + 0x55))
    return false;
  for(unsigned p = 0; p < ACTOR_SLOTS; p++)
    for(unsigned j = 0; j < PALETTE_COLORS; j++)
      if(frame->palettes[p].colors[j] != word(ram + 0x300 + 32*p + 2*j))
        return false;
  for(unsigned i = check->first; i < frame->count; i++) {
    const Sprite *sprite = &frame->sprites[i];
    const uint8_t *entry = ram + 0x400 + 4*i;
    unsigned high = (ram[0x600 + i/4] >> (2*(i%4))) & 3;
    int x = (int)entry[0] - ((high & 1) ? 256 : 0);
    if(sprite->x != x || sprite->large != (bool)(high & 2) ||
       sprite->y != entry[1] || sprite->tile != entry[2] ||
       sprite->attributes != entry[3]) return false;
  }
  return true;
}

void check_actors(ActorCheck *check, const uint8_t *ram) {
  if(!check->pending) return;
  check->pending = false;
  if(check->pass == WORLD_PASS) check->world_checked++;
  else if(check->pass == WALKER_PASS) check->walker_checked++;
  else check->checked++;
  if(!matches(check, ram)) check->failed = true;
}
