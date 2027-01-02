#ifndef ENGINE_FLIGHT_H
#define ENGINE_FLIGHT_H
#include "movement.h"

typedef enum { POSE_WALK, POSE_HOVER, POSE_FLY } PlayerGait;
/* Phase 0 or 1 selects a stride. Hover also has phase 2 for takeoff. */
uint8_t field_pose(PlayerGait gait, Facing facing, unsigned phase);

typedef struct {
  uint8_t pose;
  bool mirrorX, mirrorY;
} FlightAura;
FlightAura flight_aura(Facing facing, bool stopped);
bool flight_shadow_visible(bool stopped, unsigned tick, bool flightCard);

typedef enum { TAKE_OFF, LAND } FlightAction;
typedef enum { PREPARE, PAUSE, FIRST_LIFT, SECOND_LIFT, SETTLE, FINISH, COMPLETE } FlightPhase;
typedef struct {
  FlightAction action;
  FlightPhase phase;
  WorldPoint sprite;
  uint16_t targetY;
  uint8_t delay, pose;
} FlightAnimation;

typedef struct {
  uint8_t pressure, countdown;
} EncounterClock;

typedef struct {
  bool stop, slow, boost;
} FlightInput;

typedef struct {
  uint8_t groups[8];
} EncounterZone;

/* The sixth roll bypasses the interception check but still starts a fight. */
enum { BUBBLES_SKIPS = 5 };
typedef struct { uint8_t rollsLeft; } BubblesEffect;
typedef enum { NORMAL_ROLL, SKIP_FIGHT, ORDINARY_FIGHT } BubblesResult;
void use_bubbles(BubblesEffect *effect);
BubblesResult check_bubbles(BubblesEffect *effect);

typedef enum { NO_ENCOUNTER, ENCOUNTER_DUE } EncounterResult;

/* An animation tick runs instead of a normal field update. */
void animate_flight(FlightAnimation *animation, PlayerMotion *player, EncounterClock *clock,
                    bool oddFrame);
void control_flight(PlayerMotion *player, EncounterClock *clock, FlightInput input);
void pause_flight(PlayerMotion *player);

EncounterResult advance_encounter(EncounterClock *clock, const PlayerMotion *player,
                                  bool walking, uint8_t frame, bool enabled, bool indoors);
uint8_t encounter_group(const EncounterZone *zone, uint8_t frame);

typedef struct {
  PlayerMotion player;
  FollowCamera camera;
  EncounterClock clock;
  FlightAnimation animation;
  bool animating;
  uint8_t surface;
} FieldState;

bool start_field(FieldState *state, const Terrain *map, WorldPoint start, Facing facing);

typedef struct {
  Facing direction;
  bool action;
  FlightInput flight;
} FieldInput;

typedef struct {
  FieldStep step;
  EncounterResult encounter;
  uint8_t group;
} FieldResult;

/* Select takeoff on foot or landing in flight. The caller advances the
 * transition with tick_flight until it returns false before resuming movement. */
bool select_flight(FieldState *state, const FieldObjects *objects);
bool tick_flight(FieldState *state, bool oddFrame);

/* Supply a zone for normal outdoor encounters, NULL to suspend checks.
 * Scripted encounters and scene changes are handled by the caller. */
FieldResult tick_field(FieldState *state, const Terrain *map, const FieldObjects *objects,
                       FieldInput input, const EncounterZone *zone, uint8_t frame);

typedef struct {
  uint8_t left, right, top, bottom; /* inclusive page coordinates */
  uint8_t zone, pressure;
} EncounterRegion;

const EncounterRegion *find_region(const EncounterRegion *regions, size_t count, WorldPoint camera);
extern const uint8_t pursuit_rolls[8];
uint8_t flight_pursuit(const PlayerMotion *player, uint16_t seed, uint8_t pending);
void enter_region(EncounterClock *clock, const EncounterRegion *region, const PlayerMotion *player,
                  uint8_t *reinforcements);
#endif
