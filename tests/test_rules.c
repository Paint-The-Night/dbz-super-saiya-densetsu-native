#include "engine/actors.h"
#include "engine/random.h"
#include "engine/graphics.h"
#include <string.h>
#include <stdio.h>

#define CHECK(expr) do { if(!(expr)) { fprintf(stderr, "line %d: %s\n", __LINE__, #expr); return 1; } } while(0)

int main(void) {
  /* Two literals followed by a distance-two overlapping run. */
  uint8_t packed[] = {8, 0, 3, 'A', 'B', 0x23, 0};
  uint8_t out[32];
  CHECK(unpack_graphics(packed, sizeof packed, out, sizeof out) == 8);
  CHECK(!memcmp(out, "ABABABAB", 8));
  for(size_t n = 0; n < sizeof packed; n++)
    CHECK(!unpack_graphics(packed, n, out, sizeof out));
  CHECK(!unpack_graphics(packed, sizeof packed, out, 7));
  packed[5] = 3;
  CHECK(!unpack_graphics(packed, sizeof packed, out, sizeof out));
  packed[5] = 0x24;
  CHECK(!unpack_graphics(packed, sizeof packed, out, sizeof out));
  packed[5] = 0x43;
  CHECK(unpack_graphics(packed, sizeof packed, out, sizeof out) == 8);
  CHECK(!memcmp(out, "AB\0\0AB\0\0", 8));
  for(unsigned i = 0; i < sizeof out; i++) out[i] = i;
  CHECK(!interleave_tiles(out, 31));
  CHECK(interleave_tiles(out, sizeof out));
  CHECK(out[0] == 0 && out[1] == 8 && out[14] == 7 && out[17] == 24);

  RandomStreams streams = {0, 65535};
  EffectSlot effect = {0};
  seed_effect(&effect, &streams);
  CHECK(streams.first == 102 && streams.second == 77);
  CHECK(effect.counter == 5 && effect.variant == 0xa1);
  CHECK(effect.x == 142 && effect.y == 85);
  seed_effect(&effect, &streams);
  CHECK(streams.first == 102 && streams.second == 77);

  Palette red = {{31}}, blue = {{31744}};
  SpritePart parts[] = {{-16, -16, 5, 0x30}, {0, 0, 2, 0x30}, {16, 0, 1, 0x30}};
  Actor a = {&red, {parts, 3, true}, 0, 17, 2, true};
  Actor b = {&blue, {parts, 3, false}, 255, 241, 4, false};
  const Actor *slots[ACTOR_SLOTS] = {&a, NULL, &b};
  ActorFrame frame = {.paletteUpdates = 255};
  draw_actors(&frame, slots, true, 3);
  CHECK(frame.paletteUpdates == 1 && frame.palettes[3].colors[0] == 31744);
  CHECK(frame.count == 4 && frame.sprites[0].x == -16 && frame.sprites[0].y == 0);
  CHECK(frame.sprites[0].attributes == 0x37 && frame.sprites[0].large);
  CHECK(frame.sprites[3].x == 239 && frame.sprites[3].y == 224);
  CHECK(!frame.sprites[3].large);
  frame.count = SPRITE_LIMIT - 1;
  draw_actors(&frame, slots, false, 0);
  CHECK(frame.count == SPRITE_LIMIT && frame.sprites[SPRITE_LIMIT-1].tile == 5);
  CHECK(frame.palettes[2].colors[0] == 31 && frame.palettes[4].colors[0] == 31744);
  return 0;
}
