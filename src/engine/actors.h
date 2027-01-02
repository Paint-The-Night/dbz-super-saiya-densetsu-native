#ifndef ENGINE_ACTORS_H
#define ENGINE_ACTORS_H
#include "world.h"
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

void draw_wrapped_pose(ActorFrame *frame, const ActorPose *pose, int originX, int originY,
               unsigned palette, bool alternateTiles, int bottom, bool mirror, bool invert);
void draw_pose_flipped(ActorFrame *frame, const ActorPose *pose, int originX, int originY,
               unsigned palette, bool alternateTiles, int bottom, bool mirror, bool invert);
void draw_pose(ActorFrame *frame, const ActorPose *pose, int originX, int originY,
               unsigned palette, bool alternateTiles, int bottom, bool mirror);

/* A null slot is vacant. A shared palette overrides the destination index
 * for all active actors. Later slots overwrite earlier colors. */
void draw_actors(ActorFrame *frame, const Actor *slots[ACTOR_SLOTS],
                 bool useSharedPalette, uint8_t sharedPalette);
enum { WORLD_SLOTS = 32, WORLD_VIEW_LIMIT = 255 };
typedef struct {
  WorldPoint position;
  const ActorPose *pose; /* NULL for a vacant slot. */
} WorldActor;

typedef struct {
  WorldPoint camera;
  bool clipParts; /* Clip each sprite independently for partially visible poses. */
  uint8_t bottom;
} WorldView;

void draw_world_pose(ActorFrame *frame, const ActorPose *pose, WorldPoint position,
                     WorldView view, bool alternateTiles);
void draw_world(ActorFrame *frame, const WorldActor slots[WORLD_SLOTS], WorldView view);

enum { WALKER_SLOTS = 16, WALKER_MIRROR_FRAME = 6, WALKER_PERIOD = 16 };
typedef struct {
  WorldPoint position;
  const ActorPose *poses;
  unsigned poseCount;
  unsigned frame;
  bool fixed, primaryTiles;
} Walker;

/* Returns false if an active actor requests a missing frame. */
bool draw_walkers(ActorFrame *frame, const Walker slots[WALKER_SLOTS],
                  WorldPoint camera, unsigned tick);
#endif
