#ifndef ENGINE_STORY_H
#define ENGINE_STORY_H

#include "flight.h"
#include "progression.h"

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
  STORY_SET_MAP, STORY_ESCAPE_RULE, STORY_OPENING_RULE, STORY_HIDE_WALKER, STORY_SHOW_WALKER,
  STORY_RESET_TRAINING, STORY_RESET_SESSIONS, STORY_SET_INSERT_BYTE,
  STORY_SET_FLAGS, STORY_SET_REWARD, STORY_SET_BUILDING, STORY_FACE,
  STORY_PLACE_ACTOR, STORY_MOVE_ACTOR, STORY_MAP_CHANGE,
  STORY_FIXED_BATTLE, STORY_TRAIN_HERO, STORY_REMOVE_HERO,
  STORY_HERO_PATH, STORY_LEVEL_GAIN, STORY_BATTLE_VARIANT, STORY_PLAYER_POSE,
  STORY_CLEAR_PORTRAIT, STORY_CLEAR_SCENE_ACTOR, STORY_ACTOR_FRAME,
  STORY_SET_NUMBER_DIGIT, STORY_RESET_RESULT, STORY_RESET_FLIGHT_PHASE,
  STORY_LOAD_BACKDROP, STORY_TRAINING_BATTLE, STORY_INCREMENT_ATTEMPTS,
  STORY_TRANSITION, STORY_PREPARE_TRANSITION, STORY_SCENE_ART,
  STORY_FACE_PLAYER, STORY_SCREEN_EFFECT, STORY_SHOW_SCREEN_ACTOR,
  STORY_HIDE_SCREEN_ACTOR, STORY_SHARED_PALETTE,
  STORY_LOCK_CAMERA, STORY_LEAVE_ROOM, STORY_CLEAR_OBJECT, STORY_CLEAR_CONTACT,
  STORY_RESET_ZONE, STORY_RESET_BATTLE_COUNT, STORY_RESET_BATTLE_MODE,
  STORY_PLAYER_ART, STORY_FIELD_ART, STORY_OVERRIDE_PLAYER, STORY_PLAYER_KIND,
  STORY_TAKE_OFF, STORY_LAND, STORY_BATTLE_STAGE, STORY_INTERLUDE,
  STORY_RESET_INTERLUDE_PART, STORY_SKIP_INTRO, STORY_INTRO_VARIANT,
  STORY_BATTLE_ANIMATION, STORY_RESTORE_BEFORE_BATTLE,
  STORY_RESET_GRAVITY, STORY_GRAVITY_GOAL, STORY_GRAVITY_WIN,
  STORY_GRAVITY_REWARD, STORY_GRAVITY_REMAINING, STORY_CHECK_TRAINING_HP,
  STORY_SELECT_KIND, STORY_REMOVE_KIND, STORY_SELECT_FLAGS, STORY_MERGE_FLAGS,
  STORY_HIDE_OBJECT_ON_RETURN, STORY_FIELD_STAGE, STORY_RESET_TEXT_TIMER,
  STORY_HIDE_ENEMIES, STORY_CAPTURE_VIEW, STORY_NOOP,
  STORY_REPLACE_KIND, STORY_CLEAR_WALKERS, STORY_RECORD_MAP,
  STORY_SNAPSHOT_PARTY, STORY_MOVE_GUEST_BACK, STORY_CHECK_MEMBER,
  STORY_CHECK_PROGRESS, STORY_TIMED_TRAINING, STORY_COUNT_WIN, STORY_TRADE_PAIR,
  STORY_REMOVE_DRAGON_BALLS, STORY_CHECK_CARD,
  STORY_FLANK_PLAYER, STORY_SET_RETURN_VIEW, STORY_SAVE_FIELD_ART,
  STORY_CENTER_RETURN_VIEW, STORY_DISMISS_WALKERS, STORY_STAGE_PAIR,
  STORY_FLASH_PALETTE, STORY_SAVE_WALKERS,
  STORY_ABOVE_PLAYER, STORY_ENTER_BUILDING, STORY_EXIT_BUILDING,
  STORY_FREEZE_CAST, STORY_CLEAR_FROZEN_CAST, STORY_RESUME_WALKERS,
  STORY_SELECT_OPPONENT, STORY_SAVE_OPPONENT, STORY_REVIVE_LEADER,
  STORY_RETURN_LEADER, STORY_KI_EXERCISE, STORY_RESTORE_POWER,
  STORY_RESET_FORM, STORY_ADD_GUEST, STORY_RECRUIT_PAIR, STORY_SOLO_LEADER,
  STORY_LEAD_WITH_PICCOLO, STORY_GATHER_ALLIES, STORY_SELECT_FIGHTERS,
  STORY_RECALL_PARTY, STORY_TRAIN_PARTY, STORY_FUSE_PICCOLO,
  STORY_TRAIN_RESERVES, STORY_FIELD_BURST, STORY_OBJECT_BURST,
  STORY_TRAINING_BURST, STORY_RAISE_WALKER, STORY_FLICKER_WALKER,
  STORY_COUNT_LINES, STORY_GUEST_LINE,
  STORY_ASCEND_TO_ROOM, STORY_LOCKED_ARRIVAL, STORY_RETURN_TO_MAP,
  STORY_ROOM_FORK, STORY_END_SIDE_EVENT,
  STORY_SHOW_ENEMIES, STORY_REFRESH_ROOM_CAST, STORY_REFRESH_FIELD_CAST,
  STORY_CHECK_SURVIVORS, STORY_SIDE_BATTLE,
  STORY_REJOIN_OPENING, STORY_SEPARATE_PAIR, STORY_REPLACE_SCREEN_LEADER,
  STORY_FLY_IN, STORY_DESCEND_GROUP, STORY_SHAKE_AND_SCATTER,
  STORY_DIALOGUE_FRAME, STORY_OFFER_CARD,
  STORY_SWAP_ROSTER, STORY_SOLO_BATTLE, STORY_REINFORCEMENTS,
  STORY_REGROUP_PICCOLO, STORY_FIELD_DAMAGE,
  STORY_DIAGONAL_PASS, STORY_HEALING_SCENE,
  STORY_WALK_TO_POINT,
  STORY_ENEMY_ART,
  STORY_CHASE,
  STORY_OP_COUNT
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
  unsigned parentEvent, parentNext;
  unsigned returns[2];
  bool hasReturn[2], ended, awaitingBattle;
  unsigned victory;
  EscapeRule escape;
  bool suppressOpening, cameraLocked;
  uint8_t group, variant, heroPath, levelGain, attempts;
  uint8_t battleStage, interlude, interludePart, introVariant, battleAnimation;
  bool skipIntro, restoreBeforeBattle;
  uint8_t gravityRow, gravityGoal;
  uint8_t selectedKind, flagMask, fieldStage;
  bool hideObjectOnReturn;
  uint8_t number[3];
  uint16_t inserts[3];
  WorldPoint savedWalkers[2];
} StoryCursor;

/* Facing and flanking use the player query. Saving positions also
 * needs the event cursor, so it has a separate entry point. */
bool save_story_walkers(StoryCursor *cursor, const FieldObjects *field);
bool apply_story_actor(FieldObjects *field, StoryCommand cue, const InteractionQuery *player);

/* Fetch one command per call. The host runs each cue before requesting
 * another. A battle requires an explicit result. Unknown instructions
 * leave the cursor at the unsupported command. */
/* Clear local story flags on chapter changes, retaining campaign flags. */
void schedule_goku_return(uint8_t flags[32], uint8_t trainingTime);
void reset_chapter_flags(uint8_t flags[32]);
bool begin_story(StoryCursor *cursor, const StoryProgram *program, unsigned event);
bool begin_side_event(StoryCursor *cursor, const StoryProgram *program, unsigned event);
bool step_story(StoryCursor *cursor, const StoryProgram *program,
                uint8_t flags[32], StoryCommand *cue);
/* A survivor in the second or third enemy slot triggers a field refresh. */
bool check_story_survivors(const EnemyParty *enemies, uint8_t flags[32]);
bool resolve_story_battle(StoryCursor *cursor, bool victory);

enum { STORY_PATH_SEGMENTS = 5 };
typedef struct { Facing direction; uint8_t speed; uint16_t duration; } StorySegment;
typedef struct { StorySegment segments[STORY_PATH_SEGMENTS]; unsigned count; } StoryPath;
typedef struct {
  WorldPoint position;
  Facing facing;
  unsigned segment, ticks;
  bool moving, done;
} StoryMotion;

typedef struct {
  StoryMotion motion;
  uint8_t pose;
  TerrainUpdate update;
  bool follow;
} StoryWalk;

/* Event 63 starts with the current player position, pose and facing.
 * Call tick_approach until motion.done becomes true. */
StoryPath approach_path(WorldPoint start, WorldPoint goal);
bool tick_approach(StoryWalk *walk, const StoryPath *path, FollowCamera *camera,
                   const Terrain *map, unsigned frame, uint8_t *travelMode);

/* Scripted flight skips the input and landing-clearance checks. */
bool begin_story_flight(FieldState *field, StoryCommand cue);
bool tick_story_flight(FieldState *field, bool oddFrame);

/* Supply a camera and terrain bounds only when follow is enabled. */
bool tick_story_walk(StoryWalk *walk, const StoryPath *path, FollowCamera *camera,
                     const Terrain *map, unsigned frame);

typedef struct {
  uint8_t playerArt, fieldArt, playerKind, savedFieldArt;
  bool overridePlayer;
  uint8_t replacement;
} FieldAppearance;

bool apply_appearance(FieldAppearance *look, StoryCommand cue);

enum { FLASH_COLORS = 64, FLASH_FRAMES = 112 };
typedef struct {
  uint16_t original[FLASH_COLORS];
  unsigned remaining;
  bool active;
} PaletteFlash;

/* Tick while active. True requests a palette upload. The last tick
 * restores the original colors in memory without another upload. */
void begin_palette_flash(PaletteFlash *flash, const uint16_t colors[FLASH_COLORS]);
bool tick_palette_flash(PaletteFlash *flash, uint16_t colors[FLASH_COLORS]);

enum { STORY_FADE_FRAMES = 15 };
typedef enum { FADE_OUT, FADE_IN } FadeDirection;
typedef struct {
  uint8_t masks[2][STORY_FADE_FRAMES];
  uint8_t lead[2]; /* Extra first step for a 16-tick actor fade. */
} StoryFade;
extern const StoryFade sprite_fade;
uint8_t actor_fade_mask(FadeDirection direction, unsigned remaining);
typedef struct {
  const uint8_t *source;
  size_t length;
  unsigned destination; /* Byte offset in graphics memory. */
  FadeDirection direction;
  unsigned frame;
} StoryArt;

/* The source stays intact across all 15 steps. Output must be disjoint. */
bool tick_story_art(StoryArt *art, const StoryFade *fade, uint8_t *out, size_t capacity);

enum { SCENE_ACTORS = 7 };
typedef struct {
  bool present;
  uint8_t kind;
  StoryMotion motion;
  bool fixed;
  uint8_t pose;
  bool primaryTiles;
} SceneActor;

typedef struct {
  bool occupied, primaryTiles;
  uint8_t kind;
  WorldPoint position;
} SceneScenery;

enum { SCENE_SCENERY = 4 };
typedef struct {
  SceneScenery scenery[SCENE_SCENERY];
  SceneActor actors[SCENE_ACTORS];
  unsigned moving;
  bool walking;
  Actor screen[ACTOR_SLOTS];
  bool visible[ACTOR_SLOTS];
  uint8_t sharedPalette, backgroundShade;
} StoryCast;

typedef struct {
  unsigned passes, steps;
  uint8_t sound;
  bool done;
} DiagonalPass;

void tick_diagonal_pass(DiagonalPass *scene, StoryCast *cast, StoryWalk *player);

typedef struct {
  StoryOp op;
  unsigned elapsed, object;
  uint16_t attributes;
  uint8_t sound;
  bool active;
} StoryBurst;

bool begin_burst(StoryBurst *burst, StoryOp op, StoryCast *cast,
                 const FieldObjects *field, unsigned object);
void tick_burst(StoryBurst *burst, StoryCast *cast, FieldObjects *field,
                unsigned frame, uint8_t playerKind, uint8_t variant);

typedef struct {
  StoryOp op;
  unsigned remaining;
  uint16_t savedX;
  bool active;
} WalkerEffect;

bool begin_walker_effect(WalkerEffect *effect, StoryOp op, StoryCast *cast, WorldPoint player);
void tick_walker_effect(WalkerEffect *effect, FieldObjects *field, WorldPoint *player,
                        unsigned frame);

typedef struct {
  uint16_t script;
  unsigned line, count;
} StoryLines;

/* Open the first line on success. Call next_story_line only after
 * the window closes. True requests another copy with new inserts. */
bool begin_story_lines(StoryLines *lines, StoryCommand cue, StoryCursor *story, StoryCast *cast);
bool next_story_line(StoryLines *lines, StoryCursor *story);

typedef struct {
  unsigned frame;
  bool done;
} ScreenSeparation;

/* Start with a zeroed sequence and two prepared actors. The first two
 * updates stage slots 1 and 2. Both become visible on the third. */
void tick_screen_separation(ScreenSeparation *sequence, StoryCast *cast, const Actor pair[2]);

typedef struct {
  unsigned elapsed;
  uint16_t savedCameraX;
  uint8_t sound;
  bool active, waiting;
} GroupScene;

/* The descent pauses when waiting becomes true. Signal readiness after
 * the host starts the transition requested by the command. */
void begin_group_descent(GroupScene *scene, StoryCast *cast);
void tick_group_descent(GroupScene *scene, StoryCast *cast, StoryCursor *story, bool ready);
void begin_scatter(GroupScene *scene, WorldPoint camera);
void tick_scatter(GroupScene *scene, StoryCast *cast, WorldPoint *camera, unsigned frame);
void tick_fly_in(GroupScene *scene, StoryCast *cast, unsigned frame);

/* Paths and actor art are supplied by the host. The first clear slot
 * ends the scene's world-space drawing pass, even if later slots exist. */
bool place_story_guest(StoryCast *cast, Facing facing);
bool place_above_player(StoryCast *cast, StoryCommand cue, WorldPoint player);
bool apply_cast_command(StoryCast *cast, StoryCommand cue);
bool tick_cast(StoryCast *cast, const StoryPath *path);

/* Apply the event-specific changes after loading the destination map. */
bool stage_nail_cast(StoryCursor *story, StoryCast *cast, const Hero heroes[ALLY_SLOTS],
                     uint8_t flags[32]);
bool stage_story_field(const StoryCursor *story, FieldState *field,
                       FieldObjects *objects, StoryCast *cast);

/* Advance one scene update after the movement command is initialized.
 * Loading a segment and changing direction each take their own updates. */
bool tick_story_motion(StoryMotion *motion, const StoryPath *path, bool actor);

typedef struct {
  uint8_t event, actor, timer;
  bool playSignal;
} NamekTrigger;

typedef struct { uint8_t battles, interceptions; } FriezaPursuit;
/* Called for ordinary encounter rolls, before starting the selected group. */
unsigned frieza_encounter(FriezaPursuit *pursuit, unsigned map, uint8_t flags[32], unsigned frame);

bool goku_reaches_frieza(WorldPoint p, const uint8_t flags[32]);

NamekTrigger ginyu_field_event(WorldPoint p, uint8_t flags[32], bool flying, bool animating, bool busy);
NamekTrigger namek_field_event(WorldPoint position, uint8_t flags[32], uint8_t timer);

typedef struct {
  enum { BOULDER_IDLE, BOULDER_START, BOULDER_ROLL, BOULDER_HIT, BOULDER_RECOVER } phase;
  uint16_t y;
  uint8_t fraction, pose, delay;
} CaveBoulder;

void tick_cave_boulder(CaveBoulder *rock, WorldPoint player, unsigned tick,
                       Hero heroes[ALLY_SLOTS], uint8_t flags[32]);
#endif
