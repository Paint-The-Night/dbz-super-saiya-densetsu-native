#ifndef STORY_ASSETS_H
#define STORY_ASSETS_H
#include "engine/story.h"

enum { REV1_EVENTS = 83, REV1_PATHS = 16, REV1_COMMANDS = 1389 };
typedef struct {
  StoryFade fade;
  StoryPath paths[REV1_PATHS];
  StoryCommand commands[REV1_COMMANDS];
  uint16_t entries[REV1_EVENTS];
  uint16_t offsets[REV1_COMMANDS]; /* Bank offsets for differential tests. */
} StoryAssets;

/* For actor art, supply scratch space. For a screen effect, supply the
 * current 2048-byte screen block. Keep tiles alive until the fade ends. */
bool load_story_art(StoryArt *art, StoryCommand cue, const uint8_t *rom, size_t size,
                    uint8_t *tiles, size_t capacity);
bool load_story_assets(StoryAssets *assets, const uint8_t *rom, size_t size);
StoryProgram story_program(const StoryAssets *assets);
#endif
