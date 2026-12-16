#include "interaction.h"

static WorldPoint probe_point(WorldPoint origin, Facing facing) {
  switch(facing) {
    case FACE_NONE: break;
    case FACE_DOWN:  origin.y += 4; break;
    case FACE_UP:    origin.y -= 8; break;
    case FACE_LEFT:  origin.x -= 4; break;
    case FACE_RIGHT: origin.x += 4; break;
  }
  return origin;
}

static bool in_range(uint16_t position, uint16_t probe, uint8_t radius) {
  /* The interval includes -radius and excludes +radius. Map edges wrap. */
  return (uint16_t)(position - probe + radius) < (uint8_t)(2 * radius);
}

static unsigned first_overlap(const InteractionQuery *query,
                              const WorldObject *slots, unsigned count) {
  if(query->disabled) return count;
  WorldPoint probe = probe_point(query->position, query->facing);
  for(unsigned i = 0; i < count; i++) {
    const WorldObject *object = &slots[i];
    if(object->occupied && in_range(object->position.x, probe.x, object->halfWidth) &&
       in_range(object->position.y, probe.y, object->halfHeight)) return i;
  }
  return count;
}

Contact find_contact(const InteractionQuery *query, const WorldObject slots[WORLD_SLOTS]) {
  unsigned i = first_overlap(query, slots, WORLD_SLOTS);
  if(i == WORLD_SLOTS) return (Contact){CONTACT_NONE, i, 0};
  const WorldObject *object = &slots[i];

  /* Map exits take priority over the normal action-button rules. */
  if(object->kind == 25 && (query->facing == FACE_UP || query->facing == FACE_RIGHT))
    return (Contact){CONTACT_MAP, i, 21};
  if(object->kind == 26) return (Contact){CONTACT_MAP, i, 20};
  if(object->passive || object->id >= 160 || !query->action || object->kind == 10)
    return (Contact){CONTACT_BLOCKED, i, 0};
  if(object->kind == 5 && query->map == 11) return (Contact){CONTACT_EVENT, i, 44};
  return (Contact){CONTACT_OBJECT, i, object->id};
}

Contact find_walker_contact(const InteractionQuery *query,
                            const WorldObject slots[WALKER_SLOTS],
                            const WalkerEvent events[WALKER_SLOTS], bool eventBusy) {
  unsigned i = first_overlap(query, slots, WALKER_SLOTS);
  if(i == WALKER_SLOTS) return (Contact){CONTACT_NONE, i, 0};
  if(eventBusy || !events[i].enabled) return (Contact){CONTACT_BLOCKED, i, 0};
  return (Contact){CONTACT_EVENT, i, events[i].event};
}

bool landing_clear(WorldPoint position, const WorldObject objects[WORLD_SLOTS],
                   const WorldObject walkers[WALKER_SLOTS]) {
  for(unsigned i = 0; i < WORLD_SLOTS; i++) {
    /* Landing checks use the type-zero radius regardless of the object type. */
    if(objects[i].occupied &&
       in_range(objects[i].position.x, position.x, 12) &&
       in_range(objects[i].position.y, position.y, 12)) return false;
  }
  InteractionQuery query = {.position = position, .facing = FACE_NONE};
  return first_overlap(&query, walkers, WALKER_SLOTS) == WALKER_SLOTS;
}

unsigned find_speaker(const InteractionQuery *query, const WorldObject walkers[WALKER_SLOTS],
                      bool acrossCounter) {
  InteractionQuery search = *query;
  if(acrossCounter) {
    switch(search.facing) {
      case FACE_DOWN: search.position.y += 16; break;
      case FACE_UP: search.position.y -= 16; break;
      case FACE_LEFT: search.position.x -= 16; break;
      case FACE_RIGHT: search.position.x += 16; break;
      case FACE_NONE: break;
    }
  }
  return first_overlap(&search, walkers, WALKER_SLOTS);
}

unsigned find_search_object(const InteractionQuery *query, const WorldObject objects[WORLD_SLOTS]) {
  WorldPoint probe = probe_point(query->position, query->facing);
  for(unsigned i = 0; i < WORLD_SLOTS; i++) {
    const WorldObject *object = &objects[i];
    if(!object->occupied || object->id < FIRST_SEARCH_OBJECT ||
       object->id >= FIRST_SEARCH_OBJECT + SEARCH_OBJECTS) continue;
    if(in_range(object->position.x, probe.x, 12) &&
       in_range(object->position.y, probe.y, 12)) return i;
  }
  return WORLD_SLOTS;
}
