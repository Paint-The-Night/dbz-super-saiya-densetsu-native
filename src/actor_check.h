#ifndef ACTOR_CHECK_H
#define ACTOR_CHECK_H
#include "actor_assets.h"
#include "interaction_check.h"

typedef struct ActorCheck {
  ActorAssets assets;
  InteractionCheck interaction;
  ActorFrame expected;
  unsigned first, checked, skipped, occupied;
  unsigned world_checked, world_skipped;
  unsigned walker_checked, walker_skipped;
  enum { SLOT_PASS, WORLD_PASS, WALKER_PASS } pass;
  bool pending, failed;
} ActorCheck;

void predict_walkers(ActorCheck *check, const uint8_t *ram);
void predict_world(ActorCheck *check, const uint8_t *ram);
void predict_actors(ActorCheck *check, const uint8_t *ram);
void check_actors(ActorCheck *check, const uint8_t *ram);
#endif
