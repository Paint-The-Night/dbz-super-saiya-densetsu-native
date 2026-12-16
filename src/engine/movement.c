#include "movement.h"

Facing direction_pressed(bool right, bool left, bool down, bool up) {
  if(right) return FACE_RIGHT;
  if(left) return FACE_LEFT;
  if(down) return FACE_DOWN;
  if(up) return FACE_UP;
  return FACE_NONE;
}

bool advance_player(PlayerMotion *player, const Terrain *map, Facing input) {
  if(player->flying) {
    if(input != FACE_NONE) {
      player->course = input;
      player->stopped = false;
    }
    if(player->stopped) return false;
    input = player->course;
  }

  /* The original checks the margin before applying the entire step. */
  WorldPoint *p = &player->position;
  switch(input) {
    case FACE_RIGHT:
      if(p->x >= map->width * 256 - 16) return false;
      p->x += player->speed.x;
      break;
    case FACE_LEFT:
      if(p->x < 16) return false;
      p->x -= player->speed.x;
      break;
    case FACE_DOWN:
      if(p->y >= map->height * 256 - 16) return false;
      p->y += player->speed.y;
      break;
    case FACE_UP:
      if(p->y < 16) return false;
      p->y -= player->speed.y;
      break;
    case FACE_NONE: return false;
  }
  return true;
}

static bool blocks_slope(Surface shape, WorldPoint at, Facing facing) {
  unsigned x = at.x % 8, y = at.y % 8;
  switch(shape) {
    case LOWER_HALF_UP: return facing != FACE_UP || y >= 4;
    case LOWER_HALF_DOWN: return facing == FACE_UP || y >= 4;
    case RISING_DIAGONAL: return facing == FACE_UP || facing == FACE_LEFT ? x + y < 8 : x + y >= 7;
    case FALLING_DIAGONAL: return facing == FACE_DOWN || facing == FACE_LEFT ? y >= x : x >= y;
    case WEST_SEAM: return facing == FACE_RIGHT || x == 0;
    case EAST_SEAM: return facing == FACE_LEFT || x == 7;
    default: return true;
  }
}

static void probe(const Terrain *map, WorldPoint at, Facing facing, bool flying,
                  bool ignoreObstacles, TerrainContact *contact) {
  unsigned x = at.x / 256, y = at.y / 256;
  contact->probes++;
  if(x >= map->width || y >= map->height) {
    contact->blocked = true;
    return;
  }
  const TerrainPage *page = &map->pages[map->layout[y * map->width + x]];
  unsigned rule = page->collision[at.y % 256 / 8][at.x % 256 / 8];
  contact->surface = rule;
  if(rule >= LOWER_HALF_UP) {
    contact->blocked = !ignoreObstacles && blocks_slope(rule, at, facing);
  } else if(rule == FLIGHT_BARRIER) {
    contact->blocked = true;
    contact->stopFlight = flying;
  } else if(rule == ENTRANCE) {
    contact->enter = !flying;
    contact->blocked = flying;
  } else if(rule >= 0x40 && rule <= 0x45) {
    static const uint8_t events[] = {0x1b,0,0x2b,0x45,0,0x4d};
    contact->blocked = !ignoreObstacles;
    if(map->indoors && contact->blocked) contact->event = events[rule-0x40];
  } else if(rule == WALK_BARRIER) {
    contact->blocked = !ignoreObstacles;
  }
}

TerrainContact check_ground(const Terrain *map, const PlayerMotion *player, bool ignoreObstacles) {
  TerrainContact result = {0};
  WorldPoint at = player->position;
  Facing facing = player->facing;
  if(facing == FACE_LEFT || facing == FACE_RIGHT) {
    at.x += facing == FACE_LEFT ? -8 : 8;
    probe(map, at, facing, player->flying, ignoreObstacles, &result);
  } else if(facing != FACE_NONE) {
    at.y += facing == FACE_UP ? -4 : 4;
    at.x += 4;
    probe(map, at, facing, player->flying, ignoreObstacles, &result);
    if(!result.blocked) {
      at.x -= 8;
      probe(map, at, facing, player->flying, ignoreObstacles, &result);
    }
  }
  return result;
}

FieldStep update_field(PlayerMotion *player, FollowCamera *camera, const Terrain *map,
                       const FieldObjects *objects, Facing input, bool action) {
  FieldStep step = {0};
  if(input != FACE_NONE) player->facing = input;
  step.ground = check_ground(map, player, objects->ignoreObstacles || player->flying);
  if(step.ground.stopFlight) player->stopped = true;
  if(step.ground.event)
    step.contact = (Contact){.kind=CONTACT_EVENT, .target=step.ground.event};
  if(step.ground.blocked) return step;

  InteractionQuery query = {player->position, player->facing, objects->map, player->flying, action};
  step.contact = find_walker_contact(&query, objects->walkers, objects->events, objects->eventBusy);
  if(step.contact.kind != CONTACT_NONE) {
    step.walker = true;
    return step;
  }
  step.contact = find_contact(&query, objects->objects);
  if(step.contact.kind != CONTACT_NONE && step.contact.kind != CONTACT_MAP) return step;

  step.moved = advance_player(player, map, input);
  *camera = (FollowCamera){.position = camera->position};
  if(step.moved) {
    camera->loadWest = player->facing == FACE_LEFT;
    camera->columnFirst = camera->loadWest || player->facing == FACE_RIGHT;
  }
  step.update = follow_player(camera, map, player->position);
  step.followed = true;
  return step;
}
