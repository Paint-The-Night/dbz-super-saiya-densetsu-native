#include "story.h"

/* The original places each spark relative to the same object. At the
 * world boundaries, wrapping one coordinate shifts the next by one. */
static void object_sparks(WorldPoint points[4], WorldPoint origin) {
  unsigned x = origin.x, y = origin.y;
  unsigned right = x + 1;
  unsigned bottom = y + 9 + (right > UINT16_MAX);
  unsigned left = x + (bottom > UINT16_MAX);
  unsigned top = y + (left >= 11);
  unsigned far = x + 10 + (top >= 5);
  points[0] = origin;
  points[1] = (WorldPoint){right,bottom};
  points[2] = (WorldPoint){left-11,top-5};
  points[3] = (WorldPoint){far,y-3+(far > UINT16_MAX)};
}

bool begin_burst(StoryBurst *burst, StoryOp op, StoryCast *cast,
                 const FieldObjects *field, unsigned object) {
  if(!burst || !cast) return false;
  WorldPoint points[] = {{344,884},{344,904},{328,890},{324,902}};
  if(op != STORY_FIELD_BURST) {
    if((op != STORY_OBJECT_BURST && op != STORY_TRAINING_BURST) ||
       !field || object >= WORLD_SLOTS) return false;
    object_sparks(points, field->objects[object].position);
    /* Slot zero must be occupied for the drawing pass to reach the sparks. */
    SceneActor *anchor = &cast->actors[0];
    anchor->present = true;
    anchor->kind = 0;
    anchor->motion.position.x = (anchor->motion.position.x & 0xff00) | 240;
  }
  for(unsigned i = 0; i < 4; i++) {
    SceneActor *spark = &cast->actors[i+1];
    spark->present = true;
    spark->kind = 53;
    spark->motion.position = points[i];
  }
  *burst = (StoryBurst){.op=op,.object=object,.active=true};
  return true;
}

void tick_burst(StoryBurst *burst, StoryCast *cast, FieldObjects *field,
                unsigned frame, uint8_t playerKind, uint8_t variant) {
  if(!burst || !cast || !field || !burst->active) return;
  bool training = burst->op == STORY_TRAINING_BURST;
  burst->attributes = training ? (playerKind == 1 ? 0x8014 : 0x8018)
                    : burst->op == STORY_OBJECT_BURST ? 0x8016 : 0x8030;
  burst->sound = variant != 72 && frame%8 == 0 ? 14 : 0;
  for(unsigned i = 1; i <= 4; i++) {
    unsigned clock = i == 1 || i == 4 ? frame : burst->elapsed;
    cast->actors[i].fixed = true;
    cast->actors[i].pose = clock/2 % 4;
  }
  if(++burst->elapsed == 128) {
    for(unsigned i = 1; i <= 4; i++) cast->actors[i].present = false;
    field->objects[22].occupied = false;
    if(burst->op == STORY_OBJECT_BURST) field->objects[burst->object].occupied = false;
    burst->active = false;
  }
}

bool begin_walker_effect(WalkerEffect *effect, StoryOp op, StoryCast *cast, WorldPoint player) {
  if(!effect || !cast || (op != STORY_RAISE_WALKER && op != STORY_FLICKER_WALKER)) return false;
  bool flicker = op == STORY_FLICKER_WALKER;
  if(flicker) cast->backgroundShade = 12;
  *effect = (WalkerEffect){.op=op,.remaining=flicker ? 64 : 96,.savedX=player.x,.active=true};
  return true;
}

void tick_walker_effect(WalkerEffect *effect, FieldObjects *field, WorldPoint *player,
                        unsigned frame) {
  if(!effect || !field || !player || !effect->active) return;
  /* One final update after the last movement releases the script. */
  effect->active = effect->remaining != 0;
  if(effect->active) effect->remaining--;
  if(effect->op == STORY_RAISE_WALKER) {
    if(effect->active) field->walkers[0].position.y -= 6;
  } else {
    bool visible = !effect->active || (frame & 2);
    field->walkers[1].occupied = visible;
    if(visible) field->walkers[1].kind = 40;
    player->x = (player->x & 255) | (visible ? effect->savedX & 0xff00 : 0);
  }
}

bool begin_story_lines(StoryLines *lines, StoryCommand cue, StoryCursor *story, StoryCast *cast) {
  if(!lines || !story || !cast) return false;
  if(cue.op == STORY_COUNT_LINES) {
    story->inserts[0] = 0x1022;
    story->number[0] = 130;
    story->number[1] = 255;
  } else if(cue.op == STORY_GUEST_LINE) {
    cast->actors[0].present = true;
    cast->actors[0].kind = cue.detail;
    cast->actors[0].motion.position = cue.position;
  } else return false;
  *lines = (StoryLines){.script=cue.value,.line=1,.count=cue.op == STORY_COUNT_LINES ? 6 : 1};
  return true;
}

bool next_story_line(StoryLines *lines, StoryCursor *story) {
  if(!lines || !story || lines->line >= lines->count) return false;
  lines->line++;
  story->inserts[0]++;
  story->number[0]++;
  return true;
}

void tick_screen_separation(ScreenSeparation *sequence, StoryCast *cast, const Actor pair[2]) {
  if(!sequence || !cast || !pair || sequence->done) return;
  unsigned frame = sequence->frame++;
  if(frame < 2) {
    cast->screen[1+frame] = pair[frame];
    return;
  }
  cast->visible[1] = cast->visible[2] = true;
  unsigned speed = frame < 82 ? 1 : 4;
  cast->screen[1].x -= speed;
  cast->screen[2].x += speed;
  sequence->done = cast->screen[2].x >= 192;
}
