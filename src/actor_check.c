#include "actor_check.h"

static unsigned word(const uint8_t *p) {
  return p[0] + 256u * p[1];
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
  ActorFrame *frame = &check->expected;
  for(unsigned p = 0; p < ACTOR_SLOTS; p++)
    for(unsigned j = 0; j < PALETTE_COLORS; j++)
      frame->palettes[p].colors[j] = word(ram + 0x300 + 32*p + 2*j);
  frame->paletteUpdates = ram[0x715];
  check->first = frame->count = offset / 4;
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
  check->checked++;
  if(!matches(check, ram)) check->failed = true;
}
