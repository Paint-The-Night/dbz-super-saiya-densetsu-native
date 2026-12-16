#include "interaction_check.h"
#include <string.h>

static WorldPoint position(const uint8_t *p) {
  return (WorldPoint){p[0] + 256u*p[1], p[2] + 256u*p[3]};
}

static InteractionState state(const uint8_t *ram) {
  return (InteractionState){
    .map = ram[0x1a0], .object = ram[0x1bd], .kind = ram[0xd87],
    .event = ram[0x1d8], .eventFlag = ram[0x1648], .state = ram[0x24],
    .mode = ram[0x25], .scene = ram[0x716], .command = ram[0x1306],
    .argument = ram[0x1308]
  };
}

void load_interactions(InteractionCheck *check, const uint8_t *validatedRom) {
  memcpy(check->bounds, validatedRom + 0x19aa8, sizeof check->bounds);
  memcpy(check->walkerBounds, validatedRom + 0x19a28, sizeof check->walkerBounds);
  memcpy(check->events, validatedRom + 0x1f0e9, sizeof check->events);
}

static InteractionQuery query_from_ram(const uint8_t *ram) {
  return (InteractionQuery){
    .position = position(ram+0x1a2), .facing = ram[0xd59] & 3, .map = ram[0x1a0],
    .disabled = ram[0x1bc] & 1, .action = (ram[0x44] & 15) == 8
  };
}

static void read_walker_slots(const InteractionCheck *check, const uint8_t *ram,
                              WorldObject *slots, WalkerEvent *events) {
  for(unsigned i = 0; i < WALKER_SLOTS; i++) {
    const uint8_t *record = ram + 0x1180 + 7*i;
    unsigned index = record[0] & 63;
    slots[i] = (WorldObject){
      .occupied = (record[0] & 128) != 0, .kind=index, .id = record[1], .position = position(record+2),
      .halfWidth = check->walkerBounds[index][0], .halfHeight = check->walkerBounds[index][1]
    };
    unsigned entry = record[1] - 0x30u;
    if(entry >= FIELD_CHARACTERS) continue;
    events[i] = decode_walker_event(check->events[entry], ram + 0x170);
  }
}

void predict_walker_contact(InteractionCheck *check, const uint8_t *ram) {
  WorldObject slots[WALKER_SLOTS];
  WalkerEvent events[WALKER_SLOTS] = {0};
  read_walker_slots(check, ram, slots, events);
  InteractionQuery query = query_from_ram(ram);
  bool busy = (ram[0x1a1] | ram[0x1648]) & 128;
  check->contact = find_walker_contact(&query, slots, events, busy);
  check->walker = true;
  check->pending = true;
  if(check->contact.kind != CONTACT_NONE && slots[check->contact.slot].id - 0x30u >= FIELD_CHARACTERS) {
    check->pending = false;
    check->walkerSkipped++;
    return;
  }
  check->expected = state(ram);
  if(check->contact.kind == CONTACT_EVENT) {
    check->expected.event = check->contact.target;
    check->expected.eventFlag = 128;
  }
}

static void read_world_slots(const InteractionCheck *check, const uint8_t *ram,
                              WorldObject *slots) {
  for(unsigned i = 0; i < WORLD_SLOTS; i++) {
    const uint8_t *record = ram + 0x1000 + 6*i;
    unsigned index = record[0] & 63;
    slots[i] = (WorldObject){
      .occupied = (record[0] & 128) != 0, .passive = (record[0] & 64) != 0,
      .kind = record[0] & 31, .id = record[1], .position = position(record+2),
      .halfWidth = check->bounds[index][0], .halfHeight = check->bounds[index][1]
    };
  }
}

void predict_contact(InteractionCheck *check, const uint8_t *ram) {
  WorldObject slots[WORLD_SLOTS];
  read_world_slots(check, ram, slots);
  InteractionQuery query = query_from_ram(ram);
  check->walker = false;
  check->pending = true;
  check->contact = find_contact(&query, slots);
  InteractionState *out = &check->expected;
  *out = state(ram);
  switch(check->contact.kind) {
    case CONTACT_OBJECT:
      out->object = check->contact.target;
      out->kind = ram[0x1000 + 6*check->contact.slot] & 63;
      out->command = 0x84;
      out->argument = 0;
      out->state = 1;
      out->mode = 3;
      out->scene = 0xa1;
      break;
    case CONTACT_MAP:
      out->map = check->contact.target;
      out->state = 0;
      out->mode = 3;
      out->scene = 0xa1;
      break;
    case CONTACT_EVENT:
      out->event = check->contact.target;
      out->eventFlag = 0x80;
      break;
    default: break;
  }
}

void check_contact(InteractionCheck *check, const uint8_t *ram, bool carry) {
  if(!check->pending) return;
  check->pending = false;
  if(check->walker) check->walkerChecked++;
  else check->checked++;
  InteractionState actual = state(ram);
  bool expectedCarry = check->contact.kind == CONTACT_NONE || check->contact.kind == CONTACT_MAP;
  if(carry != expectedCarry || memcmp(&actual, &check->expected, sizeof actual))
    check->failed = true;
}

FieldObjects read_field_objects(const InteractionCheck *check, const uint8_t *ram) {
  FieldObjects field = {
    .map = ram[0x1a0], .eventBusy = (ram[0x1a1] | ram[0x1648]) & 128,
    .ignoreObstacles = ram[0x1bc] & 15
  };
  read_walker_slots(check, ram, field.walkers, field.events);
  for(unsigned i = 0; i < WALKER_SLOTS; i++) field.walkerFrames[i] = ram[0x1186 + 7*i] & 127;
  read_world_slots(check, ram, field.objects);
  return field;
}
