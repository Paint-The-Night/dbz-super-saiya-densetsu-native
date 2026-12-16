#include "actor_assets.h"
#include <string.h>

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

bool load_chase_art(ChaseArt *art, const uint8_t *rom, size_t size) {
  if(!art || !rom || size != 0x100000) return false;
  /* The last two bands extend into the bytes following the pattern table. */
  memcpy(art->patterns, rom+0x4259, sizeof art->patterns);
  for(unsigned i = 0; i < 128; i++)
    art->bob[i] = i < 64 ? rom[0x201fe + 2*i] >> 6 : 0;
  for(unsigned y = 0; y < 6; y++)
    for(unsigned x = 0; x < 14; x++)
      art->panel[y][x] = word(rom+0x4413+2*(14*y+x));
  const unsigned poses[] = {0xc53b,0xc4bb,0xc4f9,
    word(rom+0x7a73),word(rom+0x7a75),word(rom+0x7a77)};
  for(unsigned i = 0; i < CHASE_POSES; i++) {
    art->counts[i] = load_pose(rom, poses[i], art->parts[i], 16, &art->large[i]);
    if(!art->counts[i]) return false;
  }
  return true;
}
