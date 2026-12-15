#include "world.h"

/* Opening coordinates include the positive endpoint. */
static bool near_center(int player, int center, int radius) {
  return player > center - radius && player <= center + radius;
}

const MapExit *find_exit(WorldPoint player, const MapExit *exits, size_t count) {
  for(size_t i = 0; i < count; i++) {
    const MapExit *gate = &exits[i];
    WorldPoint p = gate->position;
    switch(gate->shape) {
      case DOOR:
        if(near_center(player.x, p.x, 8) && near_center(player.y, p.y, 8)) return gate;
        break;
      case WEST_EDGE: case EAST_EDGE:
        if((player.x > p.x) == (gate->shape == EAST_EDGE) &&
           near_center(player.y, p.y, 8)) return gate;
        break;
      case NORTH_EDGE: case SOUTH_EDGE:
        if((player.y > p.y) == (gate->shape == SOUTH_EDGE) &&
           near_center(player.x, p.x, 16)) return gate;
        break;
    }
  }
  return NULL;
}

void take_exit(Travel *travel, const MapExit *exit, uint8_t storyFlags) {
  travel->previous = travel->map;
  travel->arrival = exit->arrival;
  travel->map = travel->previous == 22 && (storyFlags & 0x40) ? 11 : exit->destination;
  if(!travel->preserveSaved) travel->saved = travel->map;
}

uint8_t map_variant(uint8_t map, uint8_t storyFlags) {
  if(map == 12 && (storyFlags & 0x80)) return 26;
  if(map == 13 && (storyFlags & 0x40)) return 27;
  if(map == 15 && (storyFlags & 0x20)) return 8;
  return map;
}
