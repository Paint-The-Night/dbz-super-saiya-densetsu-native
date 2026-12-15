#include "actor_assets.h"

static unsigned word(const uint8_t *p) {
  return p[0] + 256u * p[1];
}

bool load_actor_assets(ActorAssets *assets, const uint8_t *rom, size_t size) {
  if(!rom || size != 0x100000) return false;
  *assets = (ActorAssets){0};
  const uint8_t *bank2 = rom + 2 * 0x8000;
  for(unsigned i = 0; i < POSE_COUNT; i++) {
    unsigned address = word(bank2 + 0x2264 + 2*i);
    if(address < 0x8000 || address > 0xffee) return false;
    const uint8_t *data = bank2 + (address - 0x8000);
    if(data[17] != 0x80) return false;
    assets->large[i] = data[0] & 1;
    for(unsigned j = 0; j < PARTS_PER_POSE; j++) {
      const uint8_t *part = data + 1 + 4*j;
      if(part[0] == 0x80) return false;
      assets->parts[i][j] = (SpritePart){
        .dy = (int8_t)part[0], .tile = part[1],
        .attributes = part[2], .dx = (int8_t)part[3]
      };
    }
  }

  /* Three entry points into one pointer list. The opening selects index
   * 0x83 from the first base, beyond the second base. */
  for(unsigned i = 0; i < ACTOR_PALETTES; i++) {
    unsigned address = word(bank2 + 0x2284 + 2*i);
    if(address < 0x8000 || address > 0xffe0) return false;
    const uint8_t *colors = rom + 9 * 0x8000 + (address - 0x8000);
    for(unsigned j = 0; j < PALETTE_COLORS; j++)
      assets->palettes[i].colors[j] = word(colors + 2*j);
  }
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
