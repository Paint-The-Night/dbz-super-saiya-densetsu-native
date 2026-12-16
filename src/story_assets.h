#ifndef STORY_ASSETS_H
#define STORY_ASSETS_H
#include "engine/dialogue.h"

enum { REV1_EVENTS = 83, REV1_PATHS = 16, REV1_COMMANDS = 1389 };
typedef struct {
  StoryFade fade;
  uint32_t piccoloPowers[PICCOLO_POWER_ROWS];
  uint16_t gravityRewards[GRAVITY_ROWS];
  StoryPath paths[REV1_PATHS];
  StoryCommand commands[REV1_COMMANDS];
  uint16_t entries[REV1_EVENTS];
} StoryAssets;

extern const StoryAssets rev1_story;

enum { NARRATION_COUNT = 32, KEEP_CURRENT = 255, RETURN_TO_FIELD = 6, PLAY_SCENE = 7 };
typedef struct {
  uint16_t script;
  uint8_t mode, scene, map, event;
} Narration;
extern const Narration narrations[NARRATION_COUNT];
extern const FieldLossRule field_loss_rules[32];
bool field_loss_rule(FieldLossRule *out, unsigned map, int building,
                     unsigned group);
StoryProgram story_program(const StoryAssets *assets);
#endif
