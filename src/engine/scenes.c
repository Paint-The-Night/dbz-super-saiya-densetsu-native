#include "story.h"
#include "growth.h"
#include "scenery.h"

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
    /* Field loading compacts the list when Frieza is hidden. */
    unsigned slot = field->walkers[0].id == 48+44 ? 0 : 1;
    field->walkers[slot].occupied = visible;
    if(visible) field->walkers[slot].kind = 40;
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

void tick_fly_in(GroupScene *scene, StoryCast *cast, unsigned frame) {
  if(!scene || !cast || !scene->active) return;
  SceneActor *actors = cast->actors;
  SceneActor *lead = &actors[0];
  /* The other two actors flash on even field frames throughout the
   * approach and the following 48-frame hold plus its release tick. */
  if(scene->elapsed < 32) {
    for(unsigned i = 0; i < 3; i++) actors[i].motion.position.x -= 4;
    if(lead->motion.position.x < 876) {
      lead->fixed = true;
      lead->pose = 0;
      actors[2].pose = 5;
    }
  }
  if(scene->elapsed++ < 32+49) {
    actors[1].present = actors[2].present = frame%2 == 0;
    return;
  }
  actors[2].present = false;
  lead->pose = 1;
  if(++lead->motion.position.y >= 984) {
    lead->kind = 19;
    lead->pose = 4;
    actors[1].present = false;
    scene->active = false;
  }
}

void begin_group_descent(GroupScene *scene, StoryCast *cast) {
  if(!scene || !cast) return;
  static const unsigned heights[] = {672,688,704,688,672};
  for(unsigned i = 0; i < 5; i++)
    cast->actors[i] = (SceneActor){.present=true,.kind=5,.fixed=true,.pose=2,
      .motion={.position={1856+32*i,heights[i]}}};
  *scene = (GroupScene){.active=true};
}

void tick_group_descent(GroupScene *scene, StoryCast *cast, StoryCursor *story, bool ready) {
  if(!scene || !cast || !story || !scene->active) return;
  if(!scene->waiting) {
    for(unsigned i = 0; i < 5; i++) cast->actors[i].motion.position.y += 2;
    scene->elapsed++;
    scene->waiting = cast->actors[2].motion.position.y >= 896;
  } else if(ready) {
    for(unsigned i = 0; i < 5; i++) cast->actors[i].present = false;
    story->ended = true;
    scene->waiting = scene->active = false;
  }
}

void begin_scatter(GroupScene *scene, WorldPoint camera) {
  if(scene) *scene = (GroupScene){.savedCameraX=camera.x,.active=true};
}

void tick_scatter(GroupScene *scene, StoryCast *cast, WorldPoint *camera, unsigned frame) {
  if(!scene || !cast || !camera || !scene->active) return;
  unsigned tick = scene->elapsed++;
  scene->sound = 0;
  if(tick < 64) {
    camera->x = (scene->savedCameraX & 0xfffe) | ((frame/2)&1);
    if(frame%4 == 0) scene->sound = 18;
  } else if(tick == 64) {
    camera->x = scene->savedCameraX;
    scene->sound = 128;
  } else if(tick == 65) {
    for(unsigned i = 0; i < 4; i++)
      cast->actors[i+2] = (SceneActor){.present=true,.kind=7,.fixed=true,.pose=2+i,
        .motion={.position={648+8*(i%2),1144+8*(i/2)}}};
  } else if(tick < 82) {
    for(unsigned i = 0; i < 4; i++) {
      WorldPoint *point = &cast->actors[i+2].motion.position;
      point->x += i%2 ? 4 : -4;
      point->y += i/2 ? 4 : -4;
    }
  } else {
    for(unsigned i = 2; i < 6; i++) cast->actors[i].present = false;
    scene->active = false;
  }
}

void tick_diagonal_pass(DiagonalPass *scene, StoryCast *cast, StoryWalk *player) {
  scene->sound = 0;
  if(scene->done) return;
  SceneScenery *sprite = &cast->scenery[0];
  if(scene->passes == 2) {
    player->motion.facing = FACE_RIGHT;
    player->pose = 8;
    scene->done = true;
  } else if(!scene->steps) {
    sprite->occupied = true;
    sprite->primaryTiles = false;
    sprite->kind = 22;
    sprite->position = scene->passes ? (WorldPoint){256,768} : (WorldPoint){288,736};
    scene->sound = 16;
    scene->steps = 67;
  } else {
    /* The second position advances even when the slot is empty. */
    for(unsigned i = 0; i < 2; i++) {
      cast->scenery[i].position.x += 4;
      cast->scenery[i].position.y += 4;
    }
    if(!--scene->steps) {
      sprite->occupied = false;
      scene->passes++;
    }
  }
}

/* The east tunnel starts a rolling boulder. On impact even a withdrawn
 * party member takes damage. Only empty slots and Cargo are skipped. */
static void boulder_damage(Hero heroes[ALLY_SLOTS]) {
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    Hero *hero = &heroes[i];
    if(!hero->active || hero->path == PATH_GUEST) continue;
    unsigned hp = hero->hp - hero->hp/4;
    hero->hp = hp < 6 || hp >= 32768 ? 6 : hp;
  }
}

void tick_cave_boulder(CaveBoulder *rock, WorldPoint player, unsigned tick,
                       Hero heroes[ALLY_SLOTS], uint8_t flags[32]) {
  const unsigned corridor = 1408, start = 1024, safe = 1160, entrance = 1280;
  if(rock->phase == BOULDER_IDLE) {
    if(player.x >= 1280 && player.y < entrance && !(flags[2]&16)) {
      rock->phase = BOULDER_START;
      rock->pose = 0;
      rock->y = start;
    }
    return;
  }
  if(rock->phase == BOULDER_START) {
    rock->phase = BOULDER_ROLL;
    return;
  }
  if(rock->phase == BOULDER_RECOVER) {
    if(rock->delay) {
      rock->delay--;
      return;
    }
    rock->phase = BOULDER_IDLE;
    if(player.y < safe) flags[2] |= 16;
    else if(player.y < entrance) {
      rock->phase = BOULDER_START;
      rock->y = start;
    }
    return;
  }
  SceneryKind bounds = scenery_kinds[28];
  if(rock->phase == BOULDER_ROLL &&
     (uint16_t)(corridor-player.x+bounds.halfWidth) < 2*bounds.halfWidth &&
     (uint16_t)(rock->y-player.y+bounds.halfHeight) < 2*bounds.halfHeight) {
    rock->phase = BOULDER_HIT;
    boulder_damage(heroes);
  }
  /* Speed is one and a half pixels per update. Preserve the fraction
   * on a retry, including when the last whole step was discarded. */
  unsigned previous = rock->y;
  unsigned distance = rock->fraction + 384;
  rock->fraction = distance%256;
  rock->y += distance/256;
  rock->pose = (tick/4)%4;
  if(rock->phase == BOULDER_ROLL && player.y < safe) flags[2] |= 16;
  if(rock->y <= player.y+160) return;
  if(rock->phase == BOULDER_HIT) {
    rock->phase = BOULDER_RECOVER;
    rock->delay = 1;
    rock->y = previous;
  } else rock->phase = BOULDER_IDLE;
}
