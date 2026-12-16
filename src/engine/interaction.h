#ifndef ENGINE_INTERACTION_H
#define ENGINE_INTERACTION_H

#include "actors.h"

typedef struct {
  WorldPoint position;
  uint8_t halfWidth, halfHeight;
  uint8_t kind, id;
  bool occupied, passive;
} WorldObject;

typedef struct {
  WorldPoint position;
  Facing facing;
  uint8_t map;
  bool disabled, action;
} InteractionQuery;

typedef enum {
  CONTACT_NONE, CONTACT_BLOCKED, CONTACT_OBJECT, CONTACT_EVENT, CONTACT_MAP
} ContactKind;

typedef struct {
  ContactKind kind;
  unsigned slot;
  uint8_t target;
} Contact;

/* The first overlapping object consumes the attempt, even when passive. */
Contact find_contact(const InteractionQuery *query, const WorldObject slots[WORLD_SLOTS]);

typedef struct {
  bool enabled;
  uint8_t event;
} WalkerEvent;

Contact find_walker_contact(const InteractionQuery *query,
                            const WorldObject slots[WALKER_SLOTS],
                            const WalkerEvent events[WALKER_SLOTS], bool eventBusy);
bool landing_clear(WorldPoint position, const WorldObject objects[WORLD_SLOTS],
                   const WorldObject walkers[WALKER_SLOTS]);
unsigned find_speaker(const InteractionQuery *query, const WorldObject walkers[WALKER_SLOTS],
                      bool acrossCounter);
enum { FIRST_SEARCH_OBJECT = 160, SEARCH_OBJECTS = 51 };
unsigned find_search_object(const InteractionQuery *query, const WorldObject objects[WORLD_SLOTS]);
#endif
