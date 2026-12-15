#ifndef ENGINE_ACTORS_H
#define ENGINE_ACTORS_H
#include <stdint.h>
#include <stdbool.h>

enum { ACTOR_SLOTS = 8, PALETTE_COLORS = 16, SPRITE_LIMIT = 128 };
typedef struct { uint16_t colors[PALETTE_COLORS]; } Palette;
typedef struct {
  int8_t dx, dy;
  uint8_t tile, attributes;
} SpritePart;

typedef struct {
  const SpritePart *parts;
  unsigned count;
  bool large;
} ActorPose;

typedef struct {
  const Palette *palette;
  ActorPose pose;
  uint8_t x, y;
  uint8_t paletteIndex;
  bool alternateTiles;
} Actor;

typedef struct {
  int x;
  uint8_t y, tile, attributes;
  bool large;
} Sprite;

typedef struct {
  Palette palettes[ACTOR_SLOTS];
  uint8_t paletteUpdates;
  Sprite sprites[SPRITE_LIMIT];
  unsigned count;
} ActorFrame;

/* A null slot is vacant. A shared palette overrides the destination index
 * for all active actors. Later slots overwrite earlier colors. */
void draw_actors(ActorFrame *frame, const Actor *slots[ACTOR_SLOTS],
                 bool useSharedPalette, uint8_t sharedPalette);
#endif
