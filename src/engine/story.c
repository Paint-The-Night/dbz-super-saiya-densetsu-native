#include "story.h"

bool begin_story(StoryCursor *cursor, const StoryProgram *program, unsigned event) {
  if(!cursor || !program || !program->commands || !program->entries ||
     event >= program->eventCount || program->entries[event] >= program->count) return false;
  *cursor = (StoryCursor){.event=event,.next=program->entries[event]};
  return true;
}

bool resolve_story_battle(StoryCursor *cursor, bool victory) {
  if(!cursor || !cursor->awaitingBattle) return false;
  if(victory) cursor->next = cursor->victory;
  cursor->awaitingBattle = false;
  return true;
}

bool step_story(StoryCursor *cursor, const StoryProgram *program,
                uint8_t flags[32], StoryCommand *cue) {
  if(!cursor || !program || !program->commands || !flags || !cue || cursor->ended ||
     cursor->awaitingBattle || cursor->next >= program->count) return false;
  StoryCommand command = program->commands[cursor->next];
  if((unsigned)command.op > STORY_MAP_CHANGE) return false;
  StoryCursor next = *cursor;
  next.next++;
  unsigned value = command.value;
  switch(command.op) {
    case STORY_UNKNOWN: return false;
    case STORY_END: next.ended = true; break;
    case STORY_IF_FLAG:
      if(value >= 256 || command.target >= program->count) return false;
      if(flags[value/8] & (1u<<(value%8))) next.next = command.target;
      break;
    case STORY_SET_FLAG: case STORY_CLEAR_FLAG:
      if(value >= 256) return false;
      if(command.op == STORY_SET_FLAG) flags[value/8] |= 1u<<(value%8);
      else flags[value/8] &= ~(1u<<(value%8));
      break;
    case STORY_SET_FLAGS:
      if(command.detail >= 32 || value > 255) return false;
      flags[command.detail] = value;
      break;
    case STORY_BATTLE:
      if(command.target >= program->count) return false;
      next.awaitingBattle = true;
      next.victory = command.target;
      break;
    case STORY_JUMP: case STORY_CALL:
      if(command.target >= program->count) return false;
      if(command.op == STORY_CALL) {
        if(value >= 2) return false;
        next.returns[value] = next.next;
        next.hasReturn[value] = true;
      }
      next.next = command.target;
      break;
    case STORY_RETURN:
      if(value >= 2 || !next.hasReturn[value]) return false;
      next.next = next.returns[value];
      break;
    case STORY_INSERT:
      if(command.detail >= 3) return false;
      next.inserts[command.detail] = value;
      break;
    case STORY_SET_INSERT_BYTE: {
      unsigned slot = command.detail/2;
      if(slot >= 3 || value > 255) return false;
      unsigned shift = (command.detail%2)*8;
      next.inserts[slot] = (next.inserts[slot] & ~(255u<<shift)) | (value<<shift);
      break;
    }
    case STORY_CHANGE_EVENT:
      if(!program->entries || value >= program->eventCount ||
         program->entries[value] >= program->count) return false;
      next.event = value;
      next.next = program->entries[value];
      break;
    default: break; /* Host cue, including dialogue, animation and audio. */
  }
  *cue = command;
  *cursor = next;
  return true;
}

bool tick_story_motion(StoryMotion *motion, const StoryPath *path, bool actor) {
  if(!motion || !path || motion->done || path->count > STORY_PATH_SEGMENTS ||
     motion->segment > path->count) return false;
  if(motion->segment == path->count) {
    motion->done = true;
    return true;
  }
  const StorySegment *part = &path->segments[motion->segment];
  if(!part->duration || (unsigned)part->direction > FACE_RIGHT) return false;
  if(!motion->moving) {
    motion->moving = true;
    motion->ticks = part->duration;
    return true;
  }
  /* A player stops at zero. A scene actor also moves on the zero tick. */
  if(motion->ticks <= (actor ? 0u : 1u)) {
    motion->moving = false;
    motion->segment++;
    return true;
  }
  motion->ticks--;
  motion->facing = part->direction;
  switch(part->direction) {
    case FACE_DOWN: motion->position.y += part->speed; break;
    case FACE_UP: motion->position.y -= part->speed; break;
    case FACE_LEFT: motion->position.x -= part->speed; break;
    case FACE_RIGHT: motion->position.x += part->speed; break;
    default: return false;
  }
  return true;
}
