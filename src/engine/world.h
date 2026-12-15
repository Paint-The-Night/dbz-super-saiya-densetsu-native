#ifndef ENGINE_WORLD_H
#define ENGINE_WORLD_H
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

typedef struct { uint16_t x, y; } WorldPoint;
typedef enum { FACE_DOWN, FACE_UP, FACE_LEFT, FACE_RIGHT, FACE_NONE } Facing;

typedef enum { DOOR, WEST_EDGE, EAST_EDGE, NORTH_EDGE, SOUTH_EDGE } ExitShape;
typedef struct {
  WorldPoint position, arrival;
  uint8_t destination;
  ExitShape shape;
} MapExit;

typedef struct {
  uint8_t map, previous, saved;
  WorldPoint arrival;
  bool preserveSaved;
} Travel;

/* Return the first matching opening in map order. */
const MapExit *find_exit(WorldPoint player, const MapExit *exits, size_t count);
void take_exit(Travel *travel, const MapExit *exit, uint8_t storyFlags);
uint8_t map_variant(uint8_t map, uint8_t storyFlags);
#endif
