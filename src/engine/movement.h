#ifndef ENGINE_MOVEMENT_H
#define ENGINE_MOVEMENT_H
#include "terrain.h"
#include "interaction.h"

typedef struct {
  WorldPoint position, speed;
  Facing facing, course;
  bool flying, stopped;
} PlayerMotion;

typedef struct {
  bool blocked, stopFlight, enter;
  unsigned probes;
  uint8_t surface, event;
} TerrainContact;

/* D-pad priority is right, left, down, up. */
Facing direction_pressed(bool right, bool left, bool down, bool up);
TerrainContact check_ground(const Terrain *map, const PlayerMotion *player, bool ignoreObstacles);
bool advance_player(PlayerMotion *player, const Terrain *map, Facing input);

typedef struct {
  WorldObject objects[WORLD_SLOTS], walkers[WALKER_SLOTS];
  WalkerEvent events[WALKER_SLOTS];
  uint8_t walkerFrames[WALKER_SLOTS];
  bool fixedWalkers[WALKER_SLOTS];
  uint8_t map;
  bool eventBusy, ignoreObstacles;
} FieldObjects;

typedef struct {
  TerrainContact ground;
  Contact contact;
  bool walker, moved, followed;
  TerrainUpdate update;
} FieldStep;

/* One walking or flight update, ending before sprite drawing. */
FieldStep update_field(PlayerMotion *player, FollowCamera *camera, const Terrain *map,
                       const FieldObjects *objects, Facing input, bool action);
#endif
