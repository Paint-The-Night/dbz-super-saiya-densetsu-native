#ifndef ACTOR_CHECK_H
#define ACTOR_CHECK_H
#include "actor_assets.h"

typedef struct ActorCheck {
  ActorAssets assets;
  ActorFrame expected;
  unsigned first, checked, skipped, occupied;
  bool pending, failed;
} ActorCheck;

void predict_actors(ActorCheck *check, const uint8_t *ram);
void check_actors(ActorCheck *check, const uint8_t *ram);
#endif
