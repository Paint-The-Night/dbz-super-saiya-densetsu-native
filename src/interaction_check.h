#ifndef INTERACTION_CHECK_H
#define INTERACTION_CHECK_H
#include "engine/residents.h"

typedef struct {
  uint8_t map, object, kind, event, eventFlag, state, mode, scene, command, argument;
} InteractionState;

typedef struct {
  uint8_t bounds[64][2], walkerBounds[64][2], events[FIELD_CHARACTERS][2];
  InteractionState expected;
  Contact contact;
  bool pending, failed, walker;
  unsigned checked, skipped, walkerChecked, walkerSkipped;
} InteractionCheck;

void load_interactions(InteractionCheck *check, const uint8_t *validatedRom);
void predict_walker_contact(InteractionCheck *check, const uint8_t *ram);
void predict_contact(InteractionCheck *check, const uint8_t *ram);
void check_contact(InteractionCheck *check, const uint8_t *ram, bool carry);
FieldObjects read_field_objects(const InteractionCheck *check, const uint8_t *ram);
#endif
