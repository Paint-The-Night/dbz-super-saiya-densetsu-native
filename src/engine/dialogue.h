#ifndef ENGINE_DIALOGUE_H
#define ENGINE_DIALOGUE_H
#include "encounter.h"
#include "input.h"
#include "interaction.h"

enum { DIALOGUE_SPEAKERS = 103, MAX_REPLIES = 6, NO_DIALOGUE = 65535 };
/* The robot and recovery counters hold the screen black between fades. */
enum { RECOVERY_FADE_FRAMES = 1+15+17, ROBOT_HOLD_FRAMES = 64,
       ROBOT_RECOVERY_FRAMES = 1+2*RECOVERY_FADE_FRAMES+ROBOT_HOLD_FRAMES,
       HEAL_FLASH_FRAMES = 96 };
unsigned healing_flash(unsigned frame, unsigned elapsed);
unsigned recovery_brightness(unsigned frame);

typedef struct {
  uint32_t required, forbidden, setFlags;
  uint16_t script;
  uint8_t acceptanceFlag;
} Reply;

typedef struct {
  Reply replies[MAX_REPLIES];
  unsigned count;
} Conversation;

typedef struct {
  Conversation speakers[DIALOGUE_SPEAKERS];
  Conversation scenery[SEARCH_OBJECTS];
} DialogueBook;

typedef struct {
  uint16_t presentPaths, leaderHp;
  const SupportInventory *inventory;
} TalkContext;

typedef struct {
  unsigned slot;
  uint16_t script, inserts[2];
  uint8_t event, acceptanceFlag;
  bool showQuantity, requestService, clearColor;
} TalkResult;

/* Select a script and apply its first-visit flags. An empty search uses
 * the game's fallback line. A silent interaction can still start an event. */
bool talk_to_character(TalkResult *out, const DialogueBook *book, const InteractionQuery *query,
                       const WorldObject walkers[WALKER_SLOTS], bool acrossCounter,
                       TalkContext context, uint8_t flags[4]);
typedef enum { INVALID_SUPPORT_CARD, SUPPORT_FULL, SUPPORT_ADDED } SupportResult;

/* Landing dialogue checks five slots, even with a larger team. */
/* Return from the second capsule voyage. Goku's level selects the
 * confrontation in which he arrives. */
void prepare_ginyu_force(uint8_t flags[32], unsigned gokuLevel, SupportInventory *cards);
void set_landing_flags(uint8_t flags[32], const Hero heroes[ALLY_SLOTS],
                       const SupportInventory *cards);
SupportResult give_support_card(SupportInventory *inventory, const uint8_t attributes[SUPPORT_TYPES],
                                unsigned type, unsigned scene);

/* Returns inventory->count when absent. */
unsigned find_support_card(const SupportInventory *inventory, unsigned type);
bool discard_support_card(SupportInventory *inventory, unsigned slot);

/* Borrow the party and inventory from the field. Only actions that use
 * them require those pointers. The offer is the first named insert. */
typedef struct {
  Hero *heroes; /* ALLY_SLOTS */
  SupportInventory *inventory;
  WorldObject *searched; /* Keep the field loaded while the script runs. */
  uint16_t offer, balance, reward;
  unsigned selectedCard;
  uint8_t scene, map, acceptanceFlag, quantity;
  bool indoors, enemiesVisible;
  uint8_t textTimer;
  uint8_t recentMaps[3], battleRound, trainingWins, travelMode;
  uint8_t building, contactKind, zone, battleCount, battleMode;
  uint8_t stake, trainingAccess, gravity, sessionsLeft, trainingMatch;
  uint16_t prize;
  BattleOpening opening;
  bool suppressOpening;
  const uint32_t *basePowers; /* GROWTH_PATHS entries for enemy retreat. */
  SupportInventory *rescueCards;
  uint8_t *rescueFlags; /* Byte 4 of the story flags, containing flag 32. */
  FieldParty *fieldParty; /* Action 50 also needs the saved roster. */
  uint8_t partyCount;
  WorldPoint arrival, camera, savedArrival, savedCamera;
  uint8_t *flags; /* Same four story bytes used by talk_to_character. */
} DialogueState;

/* After assembling the chapter party, before applying scene-specific flags. */
void initialize_chapter(DialogueState *training, const FieldParty *party, unsigned map,
                        uint8_t flags[32], uint8_t *trainingTime);

typedef struct {
  enum { LOWER_PLATFORM, WAIT_BEFORE_HEAL, HEAL_FADE_OUT, RESTORE_PARTY,
         WAIT_AFTER_HEAL, HEAL_FADE_IN, LEAVE_PLATFORM, HEALING_DONE } phase;
  unsigned delay, fadeRemaining;
  uint8_t sound, transition;
} HealingScene;

/* Run with the cartridge's normal speed-one brightness transitions. */
void advance_machine(HealingScene *scene, WorldPoint *player, WorldObject *platform,
                     Hero heroes[ALLY_SLOTS]);
unsigned machine_brightness(const HealingScene *scene);

/* Tick from zero initialization. The host reports when each fade ends. */
void tick_healing_scene(HealingScene *scene, WorldPoint *player, WorldObject *platform,
                        Hero heroes[ALLY_SLOTS], bool fading);

typedef enum { INTRO_HOLD, INTRO_ADVANCE, INTRO_RESTART, INTRO_SKIP } IntroProgress;
typedef struct {
  uint16_t script; /* NO_DIALOGUE when no window opens. */
  IntroProgress progress;
  bool drawWindow;
} BattleIntro;

/* Pass NULL for an ordinary encounter. A few story events also use the
 * party roster or update the first name insert and animation selection. */
bool select_battle_intro(BattleIntro *out, StoryCursor *story, const Hero heroes[ALLY_SLOTS]);

/* After manual card selection, before the first turn of the round. */
unsigned raditz_round_dialogue(const Encounter *battle);

typedef struct {
  unsigned script;
  bool join, endBattle;
} InvasionCue;

/* Poll between rounds, then again after each conversation closes. */
InvasionCue invasion_interlude(StoryCursor *story, unsigned round, uint8_t flags[32]);

typedef struct {
  WorldPoint sprite;
  uint8_t pose, building;
  bool ascending;
} RoomAscent;

bool begin_room_ascent(RoomAscent *ascent, DialogueState *view, PlayerMotion *player,
                       StoryCommand cue);
/* True requests the transition. Resume the event after it finishes. */
bool tick_room_ascent(RoomAscent *ascent, DialogueState *view);

typedef struct {
  WorldPoint position, camera;
  uint8_t previousMap, savedMap;
  bool resetCamera;
} FieldReturn;

bool restore_field_map(DialogueState *view, const FieldReturn *origin);
bool lock_story_arrival(DialogueState *view, StoryCursor *story,
                        FieldAppearance *look, StoryCommand cue);
bool choose_story_room(DialogueState *view, StoryCursor *story, WorldPoint *player,
                       uint8_t flags[32], StoryCommand cue);

/* Pass the full persistent flag array. A membership test uses the
 * active roster, including fallen heroes only when detail is zero. */
bool apply_story_condition(DialogueState *state, StoryCommand cue, uint8_t flags[32]);
bool begin_fly_in(GroupScene *scene, StoryCast *cast, SupportInventory *cards, StoryCommand cue);
bool finish_solo_battle(StoryCursor *story, DialogueState *view, FieldState *field,
                        StoryCommand cue);
bool prepare_side_battle(StoryCursor *story, bool alternate);
/* Apply event changes to the same arrival and camera used by dialogue. */
bool apply_story_view(DialogueState *state, StoryCommand cue);
void center_return_view(DialogueState *state, WorldPoint player);
void capture_story_view(DialogueState *state, const FieldState *field);

enum { GRAVITY_ROWS = 10, TIMED_TRAINING_BOUTS = 3 };
extern const uint8_t training_round_limits[TIMED_TRAINING_BOUTS];
typedef struct { uint8_t wins[GRAVITY_ROWS]; } GravityLog;

typedef struct {
  uint8_t roundLimit, maximum[3], music;
} TimedTraining;

bool prepare_timed_training(TimedTraining *out, StoryCursor *story,
                            const DialogueState *state, unsigned playerKind, StoryCommand cue);

/* Keep the log and story flags across visits. The menu supplies the
 * selected multiplier and the event sets the five or ten win target. */
bool select_gravity(StoryCursor *story, unsigned multiplier);
bool record_gravity_win(GravityLog *log, const StoryCursor *story, uint8_t flags[32]);
bool award_gravity_training(StoryCursor *story, const GravityLog *log,
                            const uint16_t rewards[GRAVITY_ROWS], Hero *leader,
                            const GrowthPath paths[GROWTH_PATHS]);
void check_training_hp(const Hero *leader, uint8_t flags[32]);

/* Script 63. Return the next script or NO_DIALOGUE while choosing. */
uint16_t choose_training(DialogueState *state, unsigned *row, unsigned pressed);

typedef enum { PICK_TRAINEE, INVALID_TRAINEE, CANCEL_KI, START_KI } TraineeResult;
/* After script 64, move around the party grid. On START_KI, slot
 * identifies the trainee for event 79. */
TraineeResult choose_trainee(DialogueState *state, unsigned *slot, unsigned pressed);

enum { KI_EXERCISE_FRAMES = 300, KI_TIERS = 5 };
extern const uint8_t ki_gain[KI_TIERS], ki_cost_percent[KI_TIERS];
typedef enum { KI_NOT_STARTED, KI_RUNNING, KI_TOO_LOW, KI_MISSED, KI_GAINED } KiStage;
typedef struct {
  KiStage stage;
  unsigned frames;
  uint8_t presses, gain, aura, nextAura;
  uint16_t spent;
} KiExercise;

/* Use after begin_ki_training, with heroes pointing to the solo roster.
 * Pass newly pressed buttons once per exercise frame. A positive return
 * is the new visual tier (1 through 4), zero means no change. */
unsigned ki_tier(unsigned presses);
bool start_ki_exercise(KiExercise *exercise, const DialogueState *state);
unsigned tick_ki_exercise(KiExercise *exercise, unsigned pressed);
bool resolve_ki_exercise(KiExercise *exercise, DialogueState *state);

/* Battle training. A win returns the next script, with the tenth win
 * paying out automatically. Earlier wins offer a choice in script 331. */
uint8_t training_fee(const Hero heroes[ALLY_SLOTS]);
unsigned training_digits(uint8_t digits[3], unsigned credits);
bool enter_battle_training(DialogueState *state);
uint16_t win_training_match(DialogueState *state);
bool flee_battle_training(DialogueState *state);

/* Returns NO_DIALOGUE on a miss so the caller can check special terrain. */
uint16_t search_scenery(DialogueState *state, const DialogueBook *book,
                        const InteractionQuery *query, WorldObject objects[WORLD_SLOTS],
                        uint8_t randomByte);

typedef struct {
  uint16_t script;
  uint8_t event;
  bool clearColor;
} SearchResult;
/* Pass the surface from check_ground and NO_DIALOGUE outside buildings. */
SearchResult search_terrain(const InteractionQuery *query, unsigned surface,
                            unsigned building, const uint8_t flags[4]);

/* Action numbers in the field script data. */
typedef enum {
  BATTLE_INTRO = 0,
  REFRESH_WINDOW = 1,
  CHECK_OPENING = 2,
  ENEMY_RETREAT = 3,
  CONFIRM_OFFER = 4,
  OPEN_SEARCH_OBJECT = 5,
  CONFIRM_TRAINING = 6,
  CHECK_STAKE = 7,
  SHOW_BALANCE = 8,
  CHOOSE_TRADE = 9,
  SHOW_SHOP_RESULT = 10,
  CHOOSE_SERVICE = 11,
  GIVE_SUPPORT_CARD = 12,
  HEAL_WITH_FADE = 13,
  HEAL_WITH_FLASH = 14,
  START_STORY_BATTLE = 15,
  START_EVENT_5 = 16,
  START_SCRIPT_EVENT = 17,
  HIDE_COMPANIONS = 18,
  START_EVENT_4 = 19,
  PAY_REWARD = 20,
  TRADE_LAUNCH = 21,
  TRADE_STORY_FROG = 22,
  START_EVENT_20 = 23,
  START_EVENT_21 = 24,
  CONFIRM_RESCUE = 25,
  RESUME_EVENT = 26,
  CONFIRM_MEDICAL_MACHINE = 27,
  CONFIRM_MAP_EVENT = 28,
  ACKNOWLEDGE = 29,
  START_EVENT_60 = 30,
  CONFIRM_FLAG_3 = 31,
  FRIEZA_TRANSFORM = 32,
  RESTORE_FIELD_VIEW = 33,
  RESUME_FIELD = 34,
  CHANGE_LEADER_FORM = 36,
  CONFIRM_HEALING = 37,
  START_EVENT_70 = 38,
  CONSUME_SELECTED_CARD = 39,
  OPEN_AND_START_EVENT = 40,
  SEARCH_EVENT = 41,
  CHOOSE_NEXT_MATCH = 42,
  END_BATTLE_TRAINING = 43,
  CHECK_TRAINING = 44,
  CHOOSE_GRAVITY = 45,
  INITIAL_GRAVITY = 46,
  PLAY_TIMED_SOUND = 47,
  PLAY_SOUND = 48,
  COMPLETE_BATTLE_TRAINING = 49,
  SAVE_STORY_PARTY = 50,
  END_FLIGHT = 51
} DialogueAction;

typedef enum {
  ACTION_UNHANDLED, ACTION_INVALID, ACTION_CONTINUE, ACTION_CLOSE,
  ACTION_REPLACE_CARD, ACTION_HEAL_FADE, ACTION_HEAL_FLASH,
  ACTION_EVENT, ACTION_HIDE_COMPANIONS, ACTION_LAND, ACTION_CHOICE, ACTION_REDIRECT, ACTION_TRAIN,
  ACTION_BALANCE, ACTION_BUY, ACTION_SELL, ACTION_NEXT_MATCH, ACTION_EXIT_TRAINING,
  ACTION_BATTLE_INTRO, ACTION_REFRESH_WINDOW, ACTION_ENEMY_FLED, ACTION_START_BATTLE,
  ACTION_RESUME_EVENT, ACTION_CANCEL_EVENT, ACTION_TRANSFORM, ACTION_RESUME_FIELD, ACTION_SOUND
} DialogueEffect;
typedef struct {
  DialogueEffect effect;
  uint8_t sound, delay, nextSound;
  uint8_t event;
  uint16_t script;
} ActionResult;

typedef struct {
  unsigned action; /* Zero when no question is pending. */
  unsigned row;
} DialogueChoice;

ActionResult choose_reply(DialogueChoice *choice, DialogueState *state, unsigned pressed);

ActionResult apply_dialogue_action(DialogueState *state, unsigned script, unsigned action,
                                   const uint8_t attributes[SUPPORT_TYPES]);
#endif
