#ifndef ACTOR_ASSETS_H
#define ACTOR_ASSETS_H
#include "engine/actors.h"
#include <stddef.h>

enum { POSE_COUNT = 16, PARTS_PER_POSE = 4, ACTOR_PALETTES = 152 };
enum { WORLD_POSES = 31, WORLD_PART_LIMIT = 60 };
typedef struct {
  SpritePart worldParts[WORLD_POSES][WORLD_PART_LIMIT];
  uint8_t worldCounts[WORLD_POSES];
  bool worldLarge[WORLD_POSES];
  SpritePart parts[POSE_COUNT][PARTS_PER_POSE];
  bool large[POSE_COUNT];
  Palette palettes[ACTOR_PALETTES];
} ActorAssets;

/* Decode the Rev 1 actor tables once. Keep assets alive while actors use them. */
bool load_actor_assets(ActorAssets *assets, const uint8_t *rom, size_t size);
bool decode_actor(Actor *actor, const ActorAssets *assets, const uint8_t record[4],
                  uint8_t pose);
#endif
