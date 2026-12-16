#ifndef ENGINE_STORY_H
#define ENGINE_STORY_H

#include "world.h"

/* Commands use indices into the decoded program. No ROM addresses or
 * processor state are needed to write a new story. */
typedef enum {
  STORY_UNKNOWN, STORY_END, STORY_DIALOGUE, STORY_SOUND, STORY_MUSIC,
  STORY_IF_FLAG, STORY_SET_FLAG, STORY_CLEAR_FLAG, STORY_DELAY,
  STORY_BATTLE, STORY_JUMP, STORY_CLEAR_WINDOW, STORY_WALK,
  STORY_SCENE, STORY_RECRUIT, STORY_INSERT, STORY_CALL, STORY_RETURN,
  STORY_SAVE_VIEW, STORY_RESTORE_VIEW, STORY_ACTOR_ART, STORY_WALK_WITH_SCROLL,
  STORY_EFFECT, STORY_REMOVE_ACTOR, STORY_RESTORE_HERO, STORY_KEEP_WINDOW,
  STORY_CHANGE_EVENT, STORY_SAVE_ORDER, STORY_TRAVEL_MODE, STORY_SET_GROUP,
  STORY_SET_MAP, STORY_ESCAPE_RULE, STORY_OPENING_RULE, STORY_SET_ACTOR,
  STORY_RESET_TRAINING, STORY_RESET_SESSIONS, STORY_SET_INSERT_BYTE,
  STORY_SET_FLAGS, STORY_SET_REWARD, STORY_SET_BUILDING, STORY_FACE,
  STORY_PLACE_ACTOR, STORY_MOVE_ACTOR, STORY_MAP_CHANGE
} StoryOp;

typedef struct {
  StoryOp op;
  uint16_t value, target;
  uint8_t detail;
  WorldPoint position;
} StoryCommand;

typedef struct {
  const StoryCommand *commands;
  size_t count;
  const uint16_t *entries;
  size_t eventCount;
} StoryProgram;

typedef struct {
  unsigned event, next;
  unsigned returns[2];
  bool hasReturn[2], ended, awaitingBattle;
  unsigned victory;
  uint16_t inserts[3];
} StoryCursor;

/* Fetch one command per call. The host runs each cue before requesting
 * another. A battle requires an explicit result. Unknown instructions
 * leave the cursor at the unsupported command. */
bool begin_story(StoryCursor *cursor, const StoryProgram *program, unsigned event);
bool step_story(StoryCursor *cursor, const StoryProgram *program,
                uint8_t flags[32], StoryCommand *cue);
bool resolve_story_battle(StoryCursor *cursor, bool victory);

enum { STORY_PATH_SEGMENTS = 5 };
typedef struct { Facing direction; uint8_t speed, duration; } StorySegment;
typedef struct { StorySegment segments[STORY_PATH_SEGMENTS]; unsigned count; } StoryPath;
typedef struct {
  WorldPoint position;
  Facing facing;
  unsigned segment, ticks;
  bool moving, done;
} StoryMotion;

/* Advance one scene update after the movement command is initialized.
 * Loading a segment and changing direction each take their own updates. */
bool tick_story_motion(StoryMotion *motion, const StoryPath *path, bool actor);
#endif
