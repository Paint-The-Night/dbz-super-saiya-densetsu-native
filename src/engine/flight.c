#include "flight.h"

static void increase_pressure(EncounterClock *clock) {
  if(clock->pressure < 15) clock->pressure++;
}

/* $01:83A8 and $01:83BD. Right-facing art mirrors the left pose. */
uint8_t field_pose(PlayerGait gait, Facing facing, unsigned phase) {
  unsigned row = facing == FACE_RIGHT ? FACE_LEFT : facing;
  switch(gait) {
    case POSE_WALK: return 4 + 2*row + phase;
    case POSE_HOVER: return 10 + 3*row + phase;
    case POSE_FLY: return 19 + 2*row + phase;
  }
  return 0;
}

/* $01:8136 uses a round aura while hovering and a trailing one
 * while moving. The vertical trail points up in the source art. */
FlightAura flight_aura(Facing facing, bool stopped) {
  bool vertical = facing == FACE_DOWN || facing == FACE_UP;
  return (FlightAura){stopped ? 2 : vertical ? 3 : 1, facing == FACE_RIGHT, facing == FACE_UP};
}

/* $01:81D3 skips the travel shadow during the flight card sequence.
 * Takeoff and landing use their own ground sprite. */
bool flight_shadow_visible(bool stopped, unsigned tick, bool flightCard) {
  return !flightCard && (stopped || (tick&1));
}

void animate_flight(FlightAnimation *a, PlayerMotion *player, EncounterClock *clock,
                    bool oddFrame) {
  bool rising = a->action == TAKE_OFF;
  switch(a->phase) {
    case PREPARE:
      a->sprite = player->position;
      a->targetY = player->position.y;
      if(rising) {
        a->targetY -= 24;
        increase_pressure(clock);
      } else {
        a->sprite.y -= 24;
        a->pose = field_pose(POSE_HOVER,player->facing,2);
      }
      a->phase = PAUSE;
      break;

    case PAUSE:
      if(!rising && clock->pressure > 1) clock->pressure--;
      if(++a->delay >= 16) {
        a->delay = 0;
        a->phase = FIRST_LIFT;
      }
      break;

    case FIRST_LIFT:
      if(rising) {
        /* The takeoff passes the threshold before changing pose. */
        a->sprite.y--;
        if(a->sprite.y < (uint16_t)(a->targetY + 16)) {
          a->pose = field_pose(POSE_HOVER,player->facing,0);
          a->phase = SECOND_LIFT;
        }
      } else if(oddFrame) {
        a->sprite.y++;
        if(a->sprite.y >= (uint16_t)(a->targetY - 8)) {
          a->pose = field_pose(POSE_WALK,player->facing,0);
          a->phase = SECOND_LIFT;
        }
      }
      break;

    case SECOND_LIFT:
      if(!oddFrame) break;
      if(rising) a->sprite.y -= 2;
      else a->sprite.y++;
      if(rising ? a->sprite.y < a->targetY : a->sprite.y == a->targetY) {
        a->targetY = 0;
        a->phase = SETTLE;
      }
      break;

    case SETTLE:
      if(++a->delay >= (rising ? 16 : 2)) {
        a->delay = 0;
        a->phase = FINISH;
      }
      break;

    case FINISH:
      player->flying = rising;
      player->stopped = rising;
      player->course = FACE_NONE;
      player->speed = rising ? (WorldPoint){2,2} : (WorldPoint){1,1};
      if(!rising) a->pose = field_pose(POSE_WALK,player->facing,0);
      a->phase = COMPLETE;
      break;

    case COMPLETE: break;
  }
}

void pause_flight(PlayerMotion *player) {
  if(player->flying) player->stopped = true;
}

void control_flight(PlayerMotion *player, EncounterClock *clock, FlightInput input) {
  if(!player->flying) return;
  if(input.stop) {
    pause_flight(player);
  } else if(input.slow) {
    clock->pressure--;
    player->speed = (WorldPoint){2,2};
    player->course = player->facing;
  }
  if(input.boost && player->speed.x != 4) {
    increase_pressure(clock);
    player->speed = (WorldPoint){4,4};
    player->course = player->facing;
  }
}

void use_bubbles(BubblesEffect *effect) {
  effect->rollsLeft = BUBBLES_SKIPS+1;
}

/* $02:D289 checks Bubbles only after an encounter roll succeeds.
 * $02:D33C returns carry set on rolls one through five. */
BubblesResult check_bubbles(BubblesEffect *effect) {
  if(!effect->rollsLeft) return NORMAL_ROLL;
  return --effect->rollsLeft ? SKIP_FIGHT : ORDINARY_FIGHT;
}

EncounterResult advance_encounter(EncounterClock *clock, const PlayerMotion *player,
                                  bool walking, uint8_t frame, bool enabled, bool indoors) {
  if(!enabled || frame % 2) return NO_ENCOUNTER;
  if(player->flying ? player->stopped : !walking) return NO_ENCOUNTER;
  if(clock->countdown) {
    clock->countdown--;
    return NO_ENCOUNTER;
  }
  clock->countdown = 59;
  if(!clock->pressure || indoors) return NO_ENCOUNTER;
  if(clock->pressure > frame % 16) return ENCOUNTER_DUE;
  increase_pressure(clock);
  return NO_ENCOUNTER;
}

uint8_t encounter_group(const EncounterZone *zone, uint8_t frame) {
  return zone->groups[frame % 8];
}

bool select_flight(FieldState *state, const FieldObjects *objects) {
  if(state->animating) return false;
  bool landing = state->player.flying;
  if(landing && (state->surface != OPEN_GROUND ||
      !landing_clear(state->player.position, objects->objects, objects->walkers))) return false;
  state->animation = (FlightAnimation){
    .action = landing ? LAND : TAKE_OFF, .phase = PREPARE, .pose = state->animation.pose
  };
  state->animating = true;
  return true;
}

bool tick_flight(FieldState *state, bool oddFrame) {
  if(!state->animating) return false;
  animate_flight(&state->animation, &state->player, &state->clock, oddFrame);
  state->animating = state->animation.phase != COMPLETE;
  return state->animating;
}

FieldResult tick_field(FieldState *state, const Terrain *map, const FieldObjects *objects,
                       FieldInput input, const EncounterZone *zone, uint8_t frame) {
  FieldResult result = {0};
  if(state->animating) return result;
  PlayerMotion *player = &state->player;
  result.step = update_field(player, &state->camera, map, objects, input.direction, input.action);
  state->surface = result.step.ground.surface;
  control_flight(player, &state->clock, input.flight);
  bool walking = input.direction != FACE_NONE;
  bool canEncounter = zone && !result.step.ground.enter && result.step.contact.kind != CONTACT_MAP &&
                      result.step.contact.kind != CONTACT_OBJECT;
  result.encounter = advance_encounter(&state->clock, player, walking, frame, canEncounter, map->indoors);
  if(result.encounter == ENCOUNTER_DUE) result.group = encounter_group(zone, frame);
  return result;
}

const EncounterRegion *find_region(const EncounterRegion *regions, size_t count, WorldPoint camera) {
  unsigned x = camera.x / 256, y = camera.y / 256;
  for(size_t i = 0; i < count; i++) {
    const EncounterRegion *region = &regions[i];
    if(region->left <= x && x <= region->right && region->top <= y && y <= region->bottom)
      return region;
  }
  return NULL;
}

/* $02:D262 samples the current first stream without advancing it.
 * Count the return from this fight as well as the follow-up fights.
 * The final return restores the normal delay instead of chaining. */
const uint8_t pursuit_rolls[8] = {0,0,0,0,1,1,2,1};

uint8_t flight_pursuit(const PlayerMotion *player, uint16_t seed, uint8_t pending) {
  if(pending || !player->flying || player->speed.x != 4) return pending;
  unsigned fights = pursuit_rolls[seed % 8];
  return fights ? fights+1 : 0;
}

void enter_region(EncounterClock *clock, const EncounterRegion *region, const PlayerMotion *player,
                  uint8_t *reinforcements) {
  if(*reinforcements) {
    (*reinforcements)--;
    clock->countdown = *reinforcements ? 0 : 91;
    clock->pressure = 15;
    return;
  }
  clock->pressure = region->pressure;
  if(clock->pressure && player->flying)
    clock->pressure += player->speed.x == 4 ? 2 : 1;
}

/* $00:92FB computes the scroll restored at $00:8CBD after the
 * initial tile uploads. At the last page the low byte is cleared. */
static unsigned arrival_scroll(unsigned position, unsigned center, unsigned pages) {
  unsigned scroll = position > center ? position - center : 0;
  return scroll / 256 + 1 >= pages ? scroll - scroll % 256 : scroll;
}

bool start_field(FieldState *state, const Terrain *map, WorldPoint start, Facing facing) {
  if((unsigned)facing > FACE_RIGHT) return false;
  if(start.x / 256 >= map->width || start.y / 256 >= map->height) return false;
  *state = (FieldState){
    .player = {.position=start, .speed={1,1}, .facing=facing, .course=FACE_NONE},
    .camera.position={arrival_scroll(start.x, 128, map->width),
                      arrival_scroll(start.y, 120, map->height)}
  };
  return true;
}
