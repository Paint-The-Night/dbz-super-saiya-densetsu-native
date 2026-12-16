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
  uint16_t offsets[REV1_COMMANDS]; /* Bank offsets for differential tests. */
} StoryAssets;

bool field_loss_rule(FieldLossRule *out, const uint8_t *rom, unsigned map, int building,
                     unsigned group);
bool load_story_assets(StoryAssets *assets, const uint8_t *rom, size_t size);
StoryProgram story_program(const StoryAssets *assets);
#endif
