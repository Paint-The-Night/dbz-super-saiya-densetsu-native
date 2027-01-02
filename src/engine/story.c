#include "story.h"
#include "growth.h"

bool save_story_walkers(StoryCursor *cursor, const FieldObjects *field) {
  if(!cursor || !field) return false;
  for(unsigned i = 0; i < 2; i++) cursor->savedWalkers[i] = field->walkers[i].position;
  return true;
}

bool apply_story_actor(FieldObjects *field, StoryCommand cue, const InteractionQuery *player) {
  if(!field) return false;
  if(cue.op == STORY_SHOW_WALKER || cue.op == STORY_HIDE_WALKER) {
    if(cue.detail >= WALKER_SLOTS || cue.value >= 64) return false;
    /* Only the appearance changes. The replacement inherits the original
     * position, speaker identity and animation frame. */
    WorldObject *actor = &field->walkers[cue.detail];
    actor->occupied = cue.op == STORY_SHOW_WALKER;
    actor->kind = actor->occupied ? cue.value : 0;
    return true;
  }
  if(cue.op == STORY_FREEZE_CAST || cue.op == STORY_RESUME_WALKERS) {
    for(unsigned i = 0; i < 6; i++) field->fixedWalkers[i] = cue.op == STORY_FREEZE_CAST;
    return true;
  }
  if(cue.op == STORY_CLEAR_FROZEN_CAST) {
    for(unsigned i = 0; i < WALKER_SLOTS; i++) {
      WorldObject *walker = &field->walkers[i];
      if(walker->kind == cue.value || walker->kind == cue.detail) walker->occupied = false;
    }
    return true;
  }
  if(cue.op == STORY_FLANK_PLAYER) {
    if(!player) return false;
    WorldPoint p = player->position;
    field->walkers[0].position = (WorldPoint){p.x-8,p.y-24};
    field->walkers[1].position = (WorldPoint){p.x+8,p.y-24};
    return true;
  }
  if(cue.op == STORY_CLEAR_OBJECT) {
    if(cue.value >= WORLD_SLOTS) return false;
    field->objects[cue.value].occupied = false;
    return true;
  }
  if(cue.op == STORY_CLEAR_WALKERS || cue.op == STORY_REPLACE_KIND) {
    for(unsigned i = 0; i < WALKER_SLOTS; i++) {
      WorldObject *walker = &field->walkers[i];
      if(cue.op == STORY_CLEAR_WALKERS) walker->occupied = false;
      else if(walker->occupied && walker->kind == cue.value) walker->kind = cue.detail;
    }
    return true;
  }
  if(cue.op == STORY_REMOVE_ACTOR || cue.op == STORY_REMOVE_KIND ||
     cue.op == STORY_DISMISS_WALKERS) {
    for(unsigned i = 0; i < WALKER_SLOTS; i++) {
      if(field->walkers[i].occupied && field->walkers[i].kind == cue.value) {
        field->walkers[i].occupied = false;
        if(cue.op == STORY_REMOVE_ACTOR) break;
      }
    }
    return true;
  }
  if(cue.op == STORY_ACTOR_FRAME) {
    field->walkerFrames[0] = cue.value;
    return true;
  }
  if(cue.op != STORY_FACE_PLAYER || !player || (unsigned)player->facing >= FACE_NONE) return false;
  unsigned slot = find_speaker(player, field->walkers, false);
  if(slot == WALKER_SLOTS) return false;
  static const uint8_t towardPlayer[] = {2,0,6,4};
  uint8_t frame = towardPlayer[player->facing];
  field->walkerFrames[slot] = frame;
  /* The paired recruits turn together, whichever one was approached. */
  if(field->walkers[slot].kind == 22 && slot+1 < WALKER_SLOTS)
    field->walkerFrames[slot+1] = frame;
  if(field->walkers[slot].kind == 23 && slot)
    field->walkerFrames[slot-1] = frame;
  return true;
}

/* $03:EBC9 runs after the chapter flags are cleared. Flag 33 starts
 * Goku's arrival in event 78. Otherwise one of flags 0-5 delays it. */
void schedule_goku_return(uint8_t flags[32], uint8_t trainingTime) {
  if(trainingTime < 16) flags[4] |= 2;
  else {
    static const uint8_t thresholds[] = {18,20,25,36,46};
    unsigned stage = 0;
    while(stage < sizeof thresholds && trainingTime >= thresholds[stage]) stage++;
    flags[0] |= 1u << stage;
  }
  flags[1] = 6;
  flags[3] = 30;
}

void reset_chapter_flags(uint8_t flags[32]) {
  for(unsigned i = 0; i < 16; i++) flags[i] = 0;
}

bool begin_story(StoryCursor *cursor, const StoryProgram *program, unsigned event) {
  if(!cursor || !program || !program->commands || !program->entries ||
     event >= program->eventCount || program->entries[event] >= program->count) return false;
  *cursor = (StoryCursor){.event=event,.next=program->entries[event]};
  return true;
}

bool begin_side_event(StoryCursor *cursor, const StoryProgram *program, unsigned event) {
  if(!cursor) return false;
  StoryCursor side;
  if(!begin_story(&side, program, event)) return false;
  side.parentEvent = cursor->event;
  side.parentNext = cursor->next;
  *cursor = side;
  return true;
}

bool check_story_survivors(const EnemyParty *enemies, uint8_t flags[32]) {
  if(!enemies || !flags) return false;
  /* The second slot wins ties. The original tests HP alone. */
  if(enemies->slots[1].hp) flags[3] &= ~32u;
  else if(enemies->slots[2].hp) flags[3] &= ~16u;
  else return false;
  return true;
}

bool resolve_story_battle(StoryCursor *cursor, bool victory) {
  if(!cursor || !cursor->awaitingBattle) return false;
  if(victory) cursor->next = cursor->victory;
  cursor->awaitingBattle = false;
  return true;
}

/* Event 73 tracks Krillin, Yamcha, Tien and Chiaotzu in two sets of
 * recruitment flags. The completion check and the temporary battle roster
 * select their sets independently (story flags 29 and 35 respectively). */
static unsigned earth_recruits(const uint8_t flags[32], bool secondSet) {
  return (secondSet ? flags[3] >> 1 : flags[2]) & 15;
}

bool step_story(StoryCursor *cursor, const StoryProgram *program,
                uint8_t flags[32], StoryCommand *cue) {
  if(!cursor || !program || !program->commands || !flags || !cue || cursor->ended ||
     cursor->awaitingBattle || cursor->next >= program->count) return false;
  StoryCommand command = program->commands[cursor->next];
  if((unsigned)command.op >= STORY_OP_COUNT) return false;
  StoryCursor next = *cursor;
  next.next++;
  unsigned value = command.value;
  switch(command.op) {
    case STORY_UNKNOWN: return false;
    case STORY_END_SIDE_EVENT:
      next.event = next.parentEvent;
      next.next = next.parentNext;
      /* fall through */
    case STORY_EXIT_BUILDING:
    case STORY_END:
      next.ended = true;
      next.escape = ESCAPE_NORMAL;
      next.suppressOpening = false;
      break;
    case STORY_LOCK_CAMERA: next.cameraLocked = value != 0; break;
    case STORY_WALK_WITH_SCROLL:
      if(next.cameraLocked) command.op = STORY_WALK;
      next.cameraLocked = false;
      break;
    case STORY_WALK: case STORY_MOVE_ACTOR:
      next.cameraLocked = false;
      break;
    case STORY_TRAIN_PARTY: flags[19] |= 32; break;
    case STORY_SELECT_FIGHTERS:
      command.value = earth_recruits(flags, flags[4] & 8);
      break;
    case STORY_FLANK_PLAYER:
      next.inserts[0] = (flags[3]&16) ? 0x802e : 0x802b;
      break;
    case STORY_SET_RETURN_VIEW: flags[19] |= 4; break;
    case STORY_DISMISS_WALKERS:
      if((flags[19]&4) && next.levelGain >= 4) flags[0] |= 128;
      break;
    case STORY_SELECT_KIND: next.selectedKind = value; break;
    case STORY_REMOVE_KIND:
      if(!command.detail) command.value = next.selectedKind;
      break;
    case STORY_CHECK_PROGRESS:
      if(earth_recruits(flags, flags[3] & 32) == 15) flags[3] |= 1;
      break;
    case STORY_CHECK_CARD:
      next.inserts[0] = (next.inserts[0]&0xff00) | value;
      break;
    case STORY_SELECT_FLAGS: next.flagMask = value; break;
    case STORY_MERGE_FLAGS:
      if(command.detail >= 32) return false;
      flags[command.detail] |= next.flagMask;
      break;
    case STORY_HIDE_OBJECT_ON_RETURN: next.hideObjectOnReturn = value != 0; break;
    case STORY_FIELD_STAGE: next.fieldStage = value; break;
    case STORY_RESET_GRAVITY: next.gravityRow = 0; break;
    case STORY_GRAVITY_GOAL: next.gravityGoal = value; break;
    case STORY_GRAVITY_REMAINING:
      if(flags[16] > 10) return false;
      if(flags[16]) {
        next.number[0] = 128 + 10-flags[16];
        next.number[1] = 255;
      } else {
        next.number[0] = 129;
        next.number[1] = 128;
        next.number[2] = 255;
      }
      break;
    case STORY_BATTLE_STAGE: next.battleStage = value; break;
    case STORY_INTERLUDE: next.interlude = value; break;
    case STORY_RESET_INTERLUDE_PART: next.interludePart = 0; break;
    case STORY_SKIP_INTRO: next.skipIntro = value != 0; break;
    case STORY_INTRO_VARIANT: next.introVariant = value; break;
    case STORY_BATTLE_ANIMATION: next.battleAnimation = value; break;
    case STORY_RESTORE_BEFORE_BATTLE: next.restoreBeforeBattle = value != 0; break;
    case STORY_FIXED_BATTLE:
      next.escape = ESCAPE_BLOCKED;
      next.suppressOpening = true;
      break;
    case STORY_ESCAPE_RULE:
      if(value > ESCAPE_GUARANTEED) return false;
      next.escape = (EscapeRule)value;
      break;
    case STORY_OPENING_RULE: next.suppressOpening = value != 0; break;
    case STORY_SET_GROUP: next.group = value; break;
    case STORY_BATTLE_VARIANT: next.variant = value; break;
    case STORY_HERO_PATH: next.heroPath = value; break;
    case STORY_LEVEL_GAIN: next.levelGain = value; break;
    case STORY_INCREMENT_ATTEMPTS: next.attempts++; break;
    case STORY_TRAIN_HERO: case STORY_REMOVE_HERO:
      command.value = next.heroPath;
      command.detail = next.levelGain;
      break;
    case STORY_SET_NUMBER_DIGIT:
      if(command.detail >= sizeof next.number) return false;
      next.number[command.detail] = value;
      break;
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
    case STORY_SOLO_BATTLE: case STORY_REINFORCEMENTS:
      if(next.next >= program->count) return false;
      next.group = value;
      if(command.op == STORY_REINFORCEMENTS) {
        next.variant = 4;
        next.battleStage++;
      }
      next.awaitingBattle = true;
      next.victory = next.next;
      break;
    case STORY_SIDE_BATTLE:
      if(next.next >= program->count) return false;
      next.escape = ESCAPE_GUARANTEED;
      next.awaitingBattle = true;
      next.victory = next.next;
      break;
    case STORY_BATTLE: case STORY_TRAINING_BATTLE:
      if(command.op == STORY_BATTLE) {
        next.group = value;
        next.variant = command.detail;
      }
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
    case STORY_REJOIN_OPENING:
      if(value >= program->eventCount || command.target >= program->count) return false;
      next.event = value;
      next.next = command.target;
      next.variant = 0;
      break;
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
  /* Player paths stop at zero. Actor paths move on that last tick,
   * but the cartridge also treats a remaining count above 241 as
   * expired ($03:ADDF checks the decremented byte against 241). */
  bool finished = actor ? !motion->ticks || motion->ticks > 241 : motion->ticks <= 1;
  if(finished) {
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

bool begin_story_flight(FieldState *field, StoryCommand cue) {
  if(!field || field->animating || (unsigned)field->player.facing >= FACE_NONE ||
     (cue.op != STORY_TAKE_OFF && cue.op != STORY_LAND)) return false;
  field->animation = (FlightAnimation){
    .action=cue.op == STORY_TAKE_OFF ? TAKE_OFF : LAND, .pose=field->animation.pose
  };
  field->animating = true;
  return true;
}

bool tick_story_flight(FieldState *field, bool oddFrame) {
  if(!field || !field->animating) return false;
  bool active = tick_flight(field, oddFrame);
  /* Scene 9 finishes in moving flight. Manual takeoff waits for input. */
  if(!active && field->player.flying) field->player.stopped = false;
  return active;
}

bool tick_story_walk(StoryWalk *walk, const StoryPath *path, FollowCamera *camera,
                     const Terrain *map, unsigned frame) {
  if(!walk || (unsigned)walk->motion.facing >= FACE_NONE ||
     (walk->follow && (!camera || !map || !map->width || !map->height))) return false;
  StoryMotion before = walk->motion;
  if(!tick_story_motion(&walk->motion, path, false)) return false;
  walk->update = KEEP_TILES;
  if(before.moving && walk->follow) {
    *camera = (FollowCamera){.position=camera->position,
      .loadWest=before.facing == FACE_LEFT,
      .columnFirst=before.facing == FACE_LEFT || before.facing == FACE_RIGHT};
    walk->update = follow_player(camera, map, before.position);
  }
  if(before.moving && before.ticks > 1) {
    /* Left and right use the same pair of poses, mirrored by the renderer. */
    static const uint8_t poses[] = {4,6,8,8};
    walk->pose = poses[walk->motion.facing] + ((frame/4)&1);
  }
  return true;
}

static StorySegment approach_axis(int delta, Facing positive, Facing negative) {
  unsigned distance = delta < 0 ? -delta : delta;
  /* Discard fractional steps. The last tick ends the segment without moving. */
  return (StorySegment){delta < 0 ? negative : positive, 4, distance/4 + 1};
}

StoryPath approach_path(WorldPoint start, WorldPoint goal) {
  return (StoryPath){.count=2, .segments={
    approach_axis(goal.x-start.x, FACE_RIGHT, FACE_LEFT),
    approach_axis(goal.y-start.y, FACE_DOWN, FACE_UP)
  }};
}

bool tick_approach(StoryWalk *walk, const StoryPath *path, FollowCamera *camera,
                   const Terrain *map, unsigned frame, uint8_t *travelMode) {
  if(!walk || !travelMode) return false;
  walk->follow = walk->motion.ticks > 1;
  if(!tick_story_walk(walk, path, camera, map, frame)) return false;
  if(walk->motion.done) {
    *travelMode = 0;
    walk->motion.facing = FACE_UP;
    walk->pose = 6;
  }
  return true;
}

bool place_story_guest(StoryCast *cast, Facing facing) {
  if(!cast || cast->walking || (unsigned)facing >= FACE_NONE) return false;
  WorldPoint position = facing == FACE_UP ? (WorldPoint){104,88} : (WorldPoint){116,100};
  cast->actors[0] = (SceneActor){.present=true,.kind=41,.motion={.position=position}};
  return true;
}

bool place_above_player(StoryCast *cast, StoryCommand cue, WorldPoint player) {
  if(!cast || cast->walking || cue.op != STORY_ABOVE_PLAYER || cue.value > 63) return false;
  cast->actors[0] = (SceneActor){.present=true,.kind=cue.value,
                                .motion={.position={player.x,player.y-40}}};
  return true;
}

bool apply_cast_command(StoryCast *cast, StoryCommand cue) {
  if(!cast || cast->walking) return false;
  unsigned slot = cue.value;
  switch(cue.op) {
    case STORY_RESUME_WALKERS:
      cast->backgroundShade = 0;
      break;
    case STORY_FREEZE_CAST:
      if(cue.value > 63) return false;
      cast->backgroundShade = 12;
      cast->actors[0] = (SceneActor){.present=true,.kind=cue.value,.fixed=true,
                                    .pose=cue.detail,.motion={.position=cue.position}};
      break;
    case STORY_CLEAR_FROZEN_CAST:
      cast->actors[0].present = false;
      break;
    case STORY_STAGE_PAIR:
      cast->actors[0] = (SceneActor){.present=true,.kind=29,.motion={.position={656,1104}}};
      cast->actors[1] = (SceneActor){.present=true,.kind=39,.motion={.position={624,1136}}};
      break;
    case STORY_PLACE_ACTOR:
      if(cue.value > 63) return false;
      slot = 0;
      while(slot < SCENE_ACTORS && cast->actors[slot].present) slot++;
      if(slot == SCENE_ACTORS) return false;
      cast->actors[slot] = (SceneActor){.present=true,.kind=cue.value,
                                      .motion={.position=cue.position}};
      break;
    case STORY_CLEAR_SCENE_ACTOR:
      if(slot >= SCENE_ACTORS) return false;
      cast->actors[slot].present = false;
      break;
    case STORY_MOVE_ACTOR: {
      if(slot >= SCENE_ACTORS || !cast->actors[slot].present) return false;
      StoryMotion *motion = &cast->actors[slot].motion;
      *motion = (StoryMotion){.position=motion->position,.facing=motion->facing};
      cast->moving = slot;
      cast->walking = true;
      break;
    }
    case STORY_HIDE_SCREEN_ACTOR:
      if(slot >= ACTOR_SLOTS) return false;
      cast->visible[slot] = false;
      break;
    case STORY_SHARED_PALETTE:
      if(cue.value >= ACTOR_SLOTS) return false;
      cast->sharedPalette = cue.value;
      break;
    default: return false;
  }
  return true;
}

bool tick_cast(StoryCast *cast, const StoryPath *path) {
  if(!cast || !cast->walking || cast->moving >= SCENE_ACTORS) return false;
  StoryMotion *motion = &cast->actors[cast->moving].motion;
  if(!tick_story_motion(motion, path, true)) return false;
  cast->walking = !motion->done;
  return true;
}

const StoryFade sprite_fade = {.masks = {
  [FADE_OUT] = {0xff,0x55,0xff,0x55,0xaa,0x55,0xaa,0x55,0x00,0x55,0x00,0x11,0x00,0x11,0x00},
  [FADE_IN]  = {0x00,0x11,0x00,0x55,0x00,0x55,0x00,0x55,0xaa,0x55,0xaa,0x55,0xff,0x55,0xff}
}, .lead = {[FADE_OUT]=0x55, [FADE_IN]=0x11}};

/* $05:C20D counts down before masking the pending sprite upload. */
uint8_t actor_fade_mask(FadeDirection direction, unsigned remaining) {
  if((unsigned)direction > FADE_IN || remaining > STORY_FADE_FRAMES) return 0xff;
  if(remaining == STORY_FADE_FRAMES) return sprite_fade.lead[direction];
  return sprite_fade.masks[direction][STORY_FADE_FRAMES-1-remaining];
}

bool tick_story_art(StoryArt *art, const StoryFade *fade, uint8_t *out, size_t capacity) {
  if(!art || !fade || !out || !art->source || !art->length || capacity < art->length ||
     art->frame >= STORY_FADE_FRAMES || (unsigned)art->direction > FADE_IN) return false;
  uint8_t mask = fade->masks[art->direction][art->frame++];
  for(size_t i = 0; i < art->length; i++) out[i] = art->source[i] & mask;
  return true;
}

void begin_palette_flash(PaletteFlash *flash, const uint16_t colors[FLASH_COLORS]) {
  flash->active = true;
  flash->remaining = FLASH_FRAMES;
  for(unsigned i = 0; i < FLASH_COLORS; i++) flash->original[i] = colors[i];
}

bool tick_palette_flash(PaletteFlash *flash, uint16_t colors[FLASH_COLORS]) {
  if(!flash->active) return false;
  if(!flash->remaining) {
    flash->active = false;
    for(unsigned i = 0; i < FLASH_COLORS; i++) colors[i] = flash->original[i];
    return false;
  }
  flash->remaining--;
  if(flash->remaining%4) return false;
  bool white = flash->remaining%8 == 0;
  for(unsigned i = 0; i < FLASH_COLORS; i++)
    colors[i] = white ? 0x7fff : flash->original[i];
  return true;
}

bool apply_appearance(FieldAppearance *look, StoryCommand cue) {
  if(!look || cue.value > 255) return false;
  switch(cue.op) {
    case STORY_REGROUP_PICCOLO:
      look->overridePlayer = true;
      look->replacement = 2;
      look->savedFieldArt = look->fieldArt;
      break;
    case STORY_REINFORCEMENTS:
      look->overridePlayer = true;
      look->replacement = 0;
      look->savedFieldArt = 22;
      break;
    case STORY_SAVE_FIELD_ART:
      look->savedFieldArt = look->fieldArt;
      look->playerArt = look->replacement = 0;
      look->overridePlayer = true;
      break;
    case STORY_PLAYER_ART: look->playerArt = cue.value; break;
    case STORY_FIELD_ART: look->fieldArt = cue.value; break;
    case STORY_PLAYER_KIND: look->playerKind = cue.value; break;
    case STORY_OVERRIDE_PLAYER:
      look->overridePlayer = cue.detail != 0;
      look->replacement = cue.value;
      break;
    default: return false;
  }
  return true;
}

/* $03:F884. The first scene packs the occupied Earth fighters in slot
 * order. Even a fallen fighter can supply a line of dialogue here. */
bool stage_nail_cast(StoryCursor *story, StoryCast *cast, const Hero heroes[ALLY_SLOTS],
                     uint8_t flags[32]) {
  if(story->event != 52) return false;
  switch(story->fieldStage) {
    case 0: {
      static const uint8_t kinds[] = {
        [PATH_KRILLIN]=20, [PATH_TIEN]=22, [PATH_YAMCHA]=21,
        [PATH_CHIAOTZU]=23, [PATH_VEGETA]=19
      };
      static const WorldPoint positions[] = {
        {1916,844}, {1896,856}, {1940,852}, {1896,876}, {1940,876}
      };
      static const Facing facing[] = {FACE_DOWN, FACE_RIGHT, FACE_LEFT, FACE_RIGHT, FACE_LEFT};
      unsigned count = 0;
      *cast = (StoryCast){0};
      for(unsigned i = 0; i < 6; i++) {
        unsigned path = heroes[i].path;
        if(!heroes[i].active || path < PATH_KRILLIN || path > PATH_VEGETA) continue;
        if(count >= sizeof positions / sizeof *positions) return false;
        flags[0] |= 1u << path;
        cast->actors[count] = (SceneActor){.present=true,.kind=kinds[path],
          .motion={.position=positions[count],.facing=facing[count]}};
        count++;
      }
      cast->actors[count] = (SceneActor){.present=true,.kind=54,.motion.position={1916,860}};
      story->fieldStage++;
      return true;
    }
    case 1:
      *cast = (StoryCast){0};
      cast->actors[0] = (SceneActor){.present=true,.kind=29,.motion.position={888,552}};
      cast->actors[1] = (SceneActor){.present=true,.kind=39,.motion.position={904,552}};
      story->fieldStage++;
      return true;
    case 3:
      cast->actors[0].motion.position = (WorldPoint){640,1136};
      cast->actors[1].motion.position = (WorldPoint){640,1152};
      cast->actors[1].kind = 40;
      return true;
    default: return false;
  }
}

bool stage_story_field(const StoryCursor *story, FieldState *field,
                       FieldObjects *objects, StoryCast *cast) {
  if(!story || !field || !objects || !cast) return false;
  if(story->event == 26 && objects->map == 9) {
    if(story->hideObjectOnReturn) objects->objects[22].occupied = false;
    return true;
  }
  if(story->event == 52 && story->fieldStage == 4) {
    cast->actors[0] = (SceneActor){.present=true,.kind=41,.motion={.position={1920,864}}};
    field->camera.position = (WorldPoint){1792,768};
    field->player.position = (WorldPoint){1920,888};
    return true;
  }
  return false;
}

/* $03:F4AE. The second pair catches up if the party leaves the
 * landing area. In flight the script must first land the player. */
/* $02:D289 and the ordinary fight increment at $02:D247. Event 61
 * resets the battle count in its own script after the interruption. */
unsigned frieza_encounter(FriezaPursuit *pursuit, unsigned map, uint8_t flags[32], unsigned frame) {
  if(map == 22 && (flags[19]&1) && pursuit->battles >= 5) {
    flags[19] &= 0xfe;
    return 66;
  }
  if(map == 24 && (flags[0]&1) && !(flags[1]&1) && pursuit->battles >= 3 &&
     (pursuit->battles >= 5 || (frame&1))) {
    if(++pursuit->interceptions != 4) return 61;
    *pursuit = (FriezaPursuit){0};
    return 63;
  }
  pursuit->battles++;
  return 0;
}

/* $03:F561 checks the entire island page, even during flight. */
bool goku_reaches_frieza(WorldPoint p, const uint8_t flags[32]) {
  return (flags[1]&1) && p.x/256 == 8 && p.y/256 == 10;
}

NamekTrigger ginyu_field_event(WorldPoint p, uint8_t flags[32], bool flying, bool animating, bool busy) {
  if((flags[3]&128) && (flags[4]&4)) {
    if((flags[3]&4) && !busy) return (NamekTrigger){.event=52,.actor=17};
    return (NamekTrigger){0};
  }
  if(flying && animating) return (NamekTrigger){0};
  if(!(flags[3]&128)) {
    if(flags[4]&2 || (p.x >= 384 && p.x < 1408 && p.y >= 1536 && p.y < 2560)) return (NamekTrigger){0};
    if(flying) flags[1] |= 2;
    return (NamekTrigger){.event=49};
  }
  if(p.x < 1856 || p.x >= 2112 || p.y < 736 || p.y >= 992) return (NamekTrigger){0};
  if(flying) flags[1] |= 1;
  return (NamekTrigger){.event=50};
}

NamekTrigger namek_field_event(WorldPoint position, uint8_t flags[32], uint8_t timer) {
  NamekTrigger result = {.timer=timer};
  if(!(flags[0]&128) && position.x >= 808 && position.x < 960 &&
     position.y >= 256 && position.y < 400) {
    result.event = 22;
  } else if((flags[3]&0x60) == 0x40 && (flags[0]&1)) {
    result.event = 25;
    result.actor = 11;
  } else if((flags[3]&8) && (flags[0]&0x89) == 0x89) {
    if(position.x >= 312 && position.x < 360 && position.y >= 872 && position.y < 920) {
      if(!(flags[3]&1)) {
        flags[3] |= 1;
        result.event = 26;
      }
    } else if(++result.timer >= 128) {
      result.timer = 0;
      result.playSignal = true;
    }
  }
  return result;
}
