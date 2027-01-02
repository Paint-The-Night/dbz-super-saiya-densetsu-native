#ifndef FIELD_GAME_H
#define FIELD_GAME_H
#include "engine/effect_audio.h"
#include "engine/ending.h"
#include "engine/cast.h"
#include "engine/flyers.h"
#include "story_assets.h"
#include "engine/impact.h"
#include "engine/radar.h"
#include "engine/landing.h"
#include "engine/melee.h"
#include "engine/recap.h"
#include "engine/save.h"
#include "engine/chase.h"
#include "engine/input.h"
#include "terrain_assets.h"
#include "engine/recovery.h"
#include "battle_assets.h"
#include "dialogue_assets.h"
#include "engine/residents.h"

enum {
  KI_TEXT_START = 11, KI_TEXT_HOLD = 60, KI_RELEASE_DELAY = 31,
  KI_PAN_DELAY = 3, KI_RESULT_FRAME = 86,
  MAP_RELOAD_FRAMES = 160, MAP_FADE_FRAMES = 15,
  LESSON_BLACK = MAP_FADE_FRAMES+1, LESSON_REVEAL = LESSON_BLACK+224,
  LESSON_DEAL = LESSON_REVEAL-9,
  LESSON_TEXT = LESSON_REVEAL+40, LESSON_NEXT = 11, LESSON_MENU = 14,
  LESSON_LOAD = 41, LESSON_RESUME = 39, LESSON_CONFIRM = 4, LESSON_PICK = 9, LESSON_QUIT_FADE = 4, LESSON_RETURN = 23,
  MAP_RETURN_FRAMES = MAP_RELOAD_FRAMES + MAP_FADE_FRAMES + 15,
  KI_DOOR_HOLD = 3, KI_ENTRY_BLACK = 146,
  MATCH_DOOR_HOLD = 6, MATCH_ENTRY_BLACK = 137,
  MATCH_LOAD_START = 38, MATCH_GROUP_DRAW = 66, MATCH_LOAD_END = 150,
  MATCH_RESUME_FRAMES = 7, MATCH_SHOW_PLAYER = 3,
  RUN_MESSAGE_START = 12, RUN_FINE = 11, RUN_FADE_HOLD = 12,
  TRAINING_ROOM_BLACK = 151, TRAINING_ROOM_READY = MAP_RETURN_FRAMES + 1,
  SAVE_MAP_READY = MAP_RETURN_FRAMES + 2, TRAINING_CAVE_READY = MAP_RETURN_FRAMES + 2,
  SAVE_MAP_BLACK = 79,
  SAVE_EXIT_FRAMES = 17,
  COMMAND_DIM = 18, COMMAND_WINDOW = 21, COMMAND_PORTRAITS = 22, COMMAND_CURSOR = 28,
  SPAR_OPEN = 13, SPAR_PAGE = 3, SPAR_MESSAGE = 12,
  SPAR_FADE = 42, SPAR_BLACK = SPAR_FADE + MAP_FADE_FRAMES,
  SPAR_LOAD = 74, SPAR_LOAD_FRAMES = 107, SPAR_SKY = 195, SPAR_RETURN = 11,
  SPAR_ENEMY_DEAL = 29, SPAR_CLOCK_RESET = 36, SPAR_REVEAL = 38,
  SPAR_REFILL = 77, SPAR_CARD_ENTRY = 88, SPAR_COMMANDS = 94,
  SEARCH_WINDOW = 2, SEARCH_OPEN = 9, SEARCH_SPRITE = 11, SEARCH_TEXT = 10,
  SEARCH_ACCEPT = 8, SEARCH_CLOSE = 10,
  FLIGHT_MENU_START = 1, FLIGHT_MENU_SPRITE = 3
};
/* Dialogue scripts used in the injured Namekians' branch of event 21. */
enum { CARGO_PLEA = 193, AID_QUESTION, AID_REFUSED, AID_ACCEPTED };
enum { FIELD_WIDTH = 256, FIELD_HEIGHT = 240 };
typedef uint8_t FieldScreen[FIELD_HEIGHT][FIELD_WIDTH][3];

/* Follow-up pages use their indices in message bank 3. */
typedef enum {
  SEARCH_RESULT, CAPSULE_WARNING = 42, BAG_QUESTION = 43, CARD_DECLINED = 44
} CapsulePage;

typedef struct {
  DialogueCursor cursor;
  TextMessage message;
  MessageBuffer encoded;
  TextSpan inserts[6];
  NameBuffer names[2];
  size_t offset;
  TextPage page;
  Portrait face;
  PortraitPlacement placement;
  bool more, visible;
  unsigned fadeFrame, flashFrame;
  unsigned soundDelay;
  SoundCue nextSound;
  uint16_t offer, reward;
  WorldObject *searched;
  uint8_t digits[3], amount[3], quantity, acceptanceFlag, selectedCard;
  enum { NO_SERVICE, CARD_SHOP, TRAINING_HOUSE } service;
  enum { READING, CHOOSE_COUNTER_SERVICE, THIRD_WISH, DENDE_OFFER, ROBOT_OFFER, MEDICAL_OFFER, SWITCH_OFFER, GRAVITY_SELECT, SEARCH_OFFER, RESCUE_OFFER, RESCUE_CARD, REPLACE_CARD, TRAIN_OFFER, TRAIN_MENU, TRAIN_CONFIRM, TRAIN_AGAIN,
         TRAIN_QUESTION, TRAIN_HERO, TRAIN_EXERCISE, SHOP_TRADE, SHOP_LIST, SHOP_MORE } prompt;
  unsigned selection;
  Facing held;
  CardOffer rescue;
  KiExercise exercise;
  unsigned trainerAge, commandHold;
  struct {
    bool active, opening, closing, pending;
    unsigned age, first, fast;
    TextMessage line;
  } sparring;
  struct {
    bool active, opening, acknowledged, replacing, closing;
    CapsulePage page;
    unsigned age, first, fast, closeAge, displayedRow;
  } search;
  unsigned kiAge, kiFast, kiClear, kiStart, kiBlink;
  VictoryPage kiMessage;
  bool kiLoading;
  enum { KI_OVERVIEW, KI_INSTRUCTIONS, KI_RELEASE, KI_READY, KI_START, KI_COUNTDOWN, KI_CHARGE, KI_BURST, KI_IMPACT, KI_RESULT, KI_COST, KI_FADE } kiPage;
  bool selling, shopCursorPhase;
  struct {
    unsigned age, first, fast, clock, displayedRow;
    unsigned previousType, moveAge, repeatDelay, priceAt;
    bool opening, returning, refused, ready;
    bool fromList, closing, holdClock;
    unsigned closeAge, emptyDelay;
  } merchant;
  unsigned cardSlot;
} ConversationView;

typedef struct {
  VictoryPage pages[2 + CARD_DROP_SLOTS + ALLY_SLOTS];
  unsigned count, index, elapsed, start, fast, clear, fade, blink;
  CardDrops pending;
  VictoryBackdrop backdrop;
} VictorySequence;

enum { STATS_RETURN_MENU = 50, STATS_RETURN_MAP = 67 };

typedef struct {
  enum { PROMPT_CLOSED, BATTLE_OPTIONS, FIGHT_MODE, PICK_FIGHTER, PICK_CARD,
         CARD_EFFECT, PICK_TECHNIQUE, PICK_TARGET, SLIDE_HAND, QUIT_LESSON, BATTLE_MENU, VIEW_STATS, FIGHTER_STATS,
         SET_ORDER, CONFIRM_ORDER, SET_SPEED, FIELD_COMMANDS, FIELD_SETTINGS, VIEW_HAND,
         CONFIRM_SAVE, CHOOSE_SAVE_SLOT, SAVE_COMPLETE } step, next;
  unsigned age, cursor, delay, card, actor, slideStart, slideEnd;
  unsigned moveDelay, cursorTick, previousOption;
  uint8_t order[ALLY_SLOTS], chosen;
  bool returning, lessonReturn, cardCursorDark, redrawOnConfirm;
  Facing direction;
} BattlePrompt;

typedef struct {
  BattlePrompt prompt;
  EncounterArrival arrival;
  ScouterScan scan;
  unsigned overloadFrames;
  bool enemyInfo;
  VictorySequence victory;
  BattleAssets rules;
  FieldParty party;
  StoryBattleState story;
  uint8_t attempts, trainingTime;
  uint8_t piccoloAllies[5], piccoloAllyCount;
  Encounter encounter, beforeSelection;
  EncounterRegions regions;
  EncounterZone zone;
  RandomStreams rng;
  FriezaPursuit frieza;
  Enemy waitingFrieza;
  unsigned zoneId;
  uint8_t pursuitReturns;
  TurnResult last;
  unsigned attackStart, introFrames, copyFrames, flareFrames, beamFrames, beamFlightFrames;
  AttackPanel attackPanel;
  unsigned gohanChangeFrames;
  FormScene form;
  AwakeningSpeech awakening;
  bool awakeningSound;
  MeleeScene melee;
  unsigned basicAction, meleeFrames, gravityFrames;
  ImpactScene impact;
  unsigned impactFrames, sceneLoadFrames;
  LandingTiles landing;
  LandingStage landingStage;
  unsigned landingFrames, fallingFighter;
  bool allyTarget;
  uint8_t sparringReturn, sparringDeal;
  bool pendingCaveHit;
  uint16_t pendingKi;
  Flyer closeUp;
  unsigned closeUpFrames;
  FollowRush rush;
  unsigned rushFrames;
  MeleeScene counter;
  unsigned counterFrames;
  unsigned runAge, runFast, runExit;
  bool resolved, canUndo, rejected, failedEscape;
  Facing held;
  BattleImage backdrop;
  EnemyArt art[ENEMY_SLOTS];
  Portrait portraits[2];
} FieldBattle;

/* The first shot after a refill holds the empty panel while loading. */
static inline unsigned cave_intro_hold(const FieldBattle *battle) {
  return battle->arrival.sparring && battle->encounter.roundCounter &&
         (battle->encounter.round.enemies[0].state == READY_TO_ACT || battle->last.move.id == MOVE_ENERGY_WAVE) ? 13 : 0;
}

static inline unsigned attack_load_frames(const FieldBattle *battle) {
  if(battle->encounter.group == 26) return LESSON_LOAD;
  return battle->arrival.sparring ? 42 : 45;
}

typedef struct {
  StoryCursor cursor;
  unsigned battleSceneFrame; /* One-based while the event waits for playback. */
  ScriptedBattle battleScene;
  TimedTraining gravity;
  struct {
    EnemyParty gravity;
    unsigned tick, first, fast, clear, exit, waitPhase;
    bool skipped, earlyPoll, shortWait;
  } lesson;
  StoryCommand soloBattle;
  unsigned rounds;
  StoryRoster roster;
  GroupScene group;
  DiagonalPass pass;
  bool passing;
  StoryCast cast;
  StoryBurst burst;
  StoryWalk walk;
  StoryPath approach;
  struct {
    bool active, separating, fading, enemies;
    unsigned pendingScript; /* Wait for the hand to finish sliding. */
    ScreenSeparation separation;
    Actor pair[2];
    FieldSpriteArt sprites;
    unsigned fadeFrame;
    FadeDirection fadeDirection;
    uint8_t revealType;
    EnemyArt original;
  } intro;
  StoryArt art;
  WalkerEffect walkerEffect;
  StoryLines lines;
  RoomAscent lift;
  PaletteFlash flash;
  uint8_t tiles[66*32]; /* Largest scripted transfer is sheet 2. */
  unsigned delay, path, nextScene, nextMap;
  bool walking;
  FieldDamage damage;
  unsigned object;
  uint8_t amount, partyCount;
  unsigned recoveryFrames, trainingEntryFrame;
  HealingScene machine;
  bool usingMachine;
  bool active;
} FieldEvent;

/* Continue first fades the slot list in. A valid selection fades it
 * out, builds the party page, then starts the confirmation countdown. */
enum {
  SLOT_FADE_START = 24, SLOT_INPUT_START = 56,
  PARTY_FADE_START = 58, PARTY_SETTLED = 89, LOAD_QUESTION = PARTY_SETTLED+65
};
typedef struct {
  bool active, confirming, decline;
  unsigned slot, age, delay, fadeOut;
  unsigned cursor;
  uint16_t arrow;
  Facing held;
  SaveStatus status[SAVE_SLOTS];
  SaveRecord records[SAVE_SLOTS];
  Hero heroes[SAVE_SLOTS][ALLY_SLOTS];
} LoadMenu;

typedef enum { LIST_READY, DROP_CARD, KEEP_CARD, DISMISS_WARNING, CLOSE_ACTION, CLOSE_TARGET, DISMISS_NO_EFFECT, CLOSE_HAND, DISMISS_HAND_WARNING } InventoryRedraw;

enum {
  NAMEK_WINDOW = 2, NAMEK_OPENING = 12, NAMEK_EXIT = 216,
  ARRIVAL_WINDOW = 307, ARRIVAL_OPENING = 317, ARRIVAL_FADE = 40, ARRIVAL_BLACK = 55,
  ARRIVAL_APPROACH = 98, ARRIVAL_EXIT = 304,
  FLIGHT_WINDOW = 33, FLIGHT_OPENING = 41, FLIGHT_DEPART = 10, FLIGHT_FADE = 98, FLIGHT_FIELD = 217,
  RETURN_BLACK = 21, RETURN_ZOOM = 37, RETURN_SKY = 242, RETURN_SETUP = 274,
  RETURN_SHADOW = 62, RETURN_STANCE = 63, RETURN_MAP_BLACK = 154,
  NAMEK_FIRST_LINE = 19, NAMEK_AFTER_PASS = 13, NAMEK_CLOSE = 13,
  RADAR_WINDOW = 5, RADAR_TEXT = 13, RADAR_AWARD = 9, RADAR_CLOSE = 12, RADAR_RESUME = 15,
  WARNING_WINDOW = 6, WARNING_OPENING = 16, WARNING_PAGE = 4, WARNING_MESSAGE = 12, WARNING_CLOSE = 11,
  POD_WINDOW = 170, POD_OPENING = 180, POD_NEXT_PAGE = 5, POD_NEW_MESSAGE = 13,
  CHAPTER_BLINK_PHASE = 3, CHAPTER_BLINK_PERIOD = 8, POD_EXIT_FRAMES = 158, POD_CLOCK = 55,
  SNAKE_WINDOW = 71, SNAKE_OPENING = 79, SNAKE_NEW_MESSAGE = 11, SNAKE_DEPART = 43,
  PLANET_OPENING = 18, PLANET_FADE = 13, PLANET_ZOOM = 74, PLANET_ZOOM_LENGTH = 148,
  BOARD_WINDOW = 65, BOARD_TEXT = 75, BOARD_WALK = 10, BOARD_FADE = 49, BOARD_TRANSFER = 123,
  RECOVERY_NOTICE = 9, RECOVERY_LOAD = 96, WAKE_WINDOW = 33, WAKE_TEXT = 43,
  WAKE_MAP_LOAD = 38, WAKE_LID = 12, WAKE_TRAVEL = 48, WAKE_PAUSE = 64, WAKE_FLIGHT = 40, WAKE_BLACK = 32,
  CHAMBER_OPENING = 11, CHAMBER_PAGE = 4, CHAMBER_CLOSE = 9,
  CHAMBER_FADE = 10, CHAMBER_RETURN = 95,
  SHIP_MAP_LOAD = 53, SHIP_EXTERIOR_WINDOW = 34, SHIP_EXTERIOR_TEXT = 44, SHIP_NEW_SPEAKER = 12,
  SHIP_FADE = 109, SHIP_EXIT = 156,
  FORCE_CLOCK = 182, FORCE_OPENING = 10, FORCE_EXIT = 120,
  RADITZ_WINDOW = 128, RADITZ_WALK = 34,
  CLEARING_WINDOW = 97, CLEARING_TEXT_DELAY = 11, CLEARING_PAGE = 5, CLEARING_MESSAGE = 13,
  CLEARING_CLOSE = 10, PICCOLO_DEPARTURE = 148, CLEARING_FADE = 77, CLEARING_EXIT = 132,
  LOOKOUT_FADE = 134, LOOKOUT_BLACK = LOOKOUT_FADE+14, LOOKOUT_EXIT = 176,
  PLANET_FIELD = 286
};

static inline bool raditz_narration(unsigned script) {
  return script >= 112 && script <= 116;
}

static inline bool voyage_narration(unsigned script) {
  return script == 124 || script == 125;
}

typedef struct {
  enum { WISH_IDLE, WISH_CALL, WISH_CLEAR, WISH_SUMMON } wish;
  unsigned motion, pageAge, printStart, duration, ready, fast;
  unsigned sceneClock, poseTransfers;
  bool pendingClear;
  ForceCamera force;
  unsigned growthStart, growthStep;
  int flightX;
  unsigned fadeStart, flightStart;
  size_t offset;
  bool clearEarly;
  TextPage previous;
  Portrait speaker;
} ChapterPlayback;

typedef struct {
  FieldEvent event;
  SoundCue soundCue;
  CaveBoulder boulder;
  FieldBattle battle;
  struct {
    Chase race;
    ChaseTiles tiles;
    ActorFrame frame;
    bool active;
  } pursuit;
  TerrainAssets terrain;
  MapExits exits;
  TerrainArt background;
  TerrainWindow mapWindow;
  ActorAssets actors;
  FieldSpriteArt sprites;
  FieldAppearance look;
  ActorPose poses[PLAYER_POSES];
  FieldState field;
  WorldPoint radarEntrance;
  FieldReturn flightOrigin;
  WorldPoint outdoorEntry, outdoorCamera;
  FieldObjects objects;
  DialogueBook book;
  TextFont font;
  ConversationView talk;
  /* Event 21 keeps the question and the chosen card visible while
   * the two injured Namekians stand up. */
  struct {
    bool active, ready, grid, answered;
    enum { AID_MESSAGE, AID_PAGE, AID_WINDOW, AID_CLOSING, AID_RETURN } phase;
    unsigned age, clock, fast, row, firstGlyph;
    TextPage offer;
    Portrait previous;
  } aid;
  DialogueState training;
  GravityLog gravityLog;
  CardShop shop;
  CardNames cardNames;
  SupportInventory inventory;
  BubblesEffect bubbles;
  Scouter scouter;
  uint8_t messageSpeed;
  bool fieldMenu, commandClosing, closingAfterSettings;
  /* The old portraits remain in video memory while the party changes. */
  Hero menuPortraits[ALLY_SLOTS];
  BattlePrompt previousMenu;
  unsigned settingsExit, menuHold;
  /* The command window stays on screen while changing altitude. */
  unsigned flightMenuAge;
  unsigned saveRequest; /* Selected slot plus one, for the host to handle this frame. */
  struct {
    enum { BAG_CLOSED, BAG_BROWSE, BAG_ACTION, BAG_DISCARD, BAG_WARNING, BAG_RADAR, BAG_TAIL, BAG_BUBBLES, BAG_SCOUTER, BAG_TARGET, BAG_NO_EFFECT, BAG_PARTY, BAG_SHENRON,
           BAG_WISH, BAG_WISH_TARGET, BAG_WISHING, BAG_ENEMY, BAG_PICCOLO,
           BAG_POWER, BAG_RECOVER, BAG_HAND, BAG_HAND_WARNING, BAG_CHANGING_HAND } mode;
    unsigned slot, hero, enemyColumn, piccoloTicks;
    bool fromMenu, secondChoice, movedCursor;
    unsigned cursorAge, refreshTicks;
    unsigned previousSlot, listDelay, closingTicks;
    bool previousBlink;
    /* The window stack is redrawn over several video frames. */
    InventoryRedraw redraw;
    unsigned redrawTicks;
    bool heldBlink, heldChoice;
    SupportInventory beforeDrop;
    Facing held;
    struct {
      unsigned previousHero, portraitDelay, age, hold;
      bool closing;
    } target;
    BattleRecovery recovery;
    PartyRecovery partyRecovery;
    RadarLocation radar;
    unsigned zoom, radarPress;
    WishEffect wish;
    HandChange change;
    unsigned dealDelay;
    bool handFinished;
  } bag;
  uint16_t balance;
  uint8_t flags[STORY_BYTES], signalTimer;
  Recap recap;
  uint16_t cloudSeed;
  StarField stars;
  struct {
    uint8_t fighter, uploadWait;
    int centerX, scale;
    struct { uint8_t age, radius, angle; } spark[5];
  } defeat;
  enum { PLAYING, CLOUD_FLIGHT, TITLE_SCREEN, TITLE_RECAP, RADITZ_ARRIVES, OPENING_STORY, RADITZ_DEPARTS, GAME_OVER } opening;
  LoadMenu loadMenu;
  struct {
    bool active, resume, moving;
    Facing held;
    unsigned age;
  } titleMenu;
  unsigned openingTick, pageTick, openingPage;
  struct RaditzCamera {
    int scale, angle, centerX, panX, panY;
    unsigned motion, zoomStage, hold;
    bool growing;
  } raditzCamera;
  bool ending;
  uint8_t endingCast;
  unsigned endingTick;
  unsigned tick, pose, frame, returnFrame;
  bool returnFromSave, returnFromTraining, enteringTrainingCave;
  unsigned matchResume;
  /* After a map fade, retain its 32-frame visual cycle independently
   * of the saved encounter clock. Zero means no fade has run. */
  uint8_t mapCycle;
  Facing returnHeld;
  struct {
    bool active, narrating;
    /* Field encounter counter minus the scene clock, modulo 256. */
    uint8_t encounterOffset;
    ChapterPlayback playback;
    unsigned index, line, directScene;
  } chapter;
  int building;
} FieldGame;

/* Cards and settings are always the last two rows. */
typedef struct {
  unsigned window;
  BattleLabels labels;
  unsigned rows;
} FieldCommandMenu;
FieldCommandMenu field_command_menu(const FieldGame *game);

/* The list holds the initial arrow for two blink intervals.
 * Movement starts with the alternate arrow. */
static inline bool inventory_blink(const FieldGame *game) {
  unsigned age = game->bag.cursorAge;
  return age < 16 ? game->bag.movedCursor : ((age/8)%2 == game->bag.movedCursor);
}

/* The warning starts in event 78. An early return continues in event 10. */
static inline bool invasion_event(const FieldGame *game) {
  unsigned event = game->event.cursor.event;
  return game->event.active && game->objects.map == 5 && (event == 78 || event == 10);
}

static inline bool namek_arrival(const FieldGame *game) {
  return game->event.active && !game->chapter.active && game->objects.map == 9 &&
         game->event.cursor.event == 18;
}

static inline bool landing_dialogue(const FieldGame *game) {
  unsigned script = game->talk.cursor.script;
  return namek_arrival(game) && ((script >= 182 && script <= 187) || script == 302 || script == 303);
}

static inline bool invasion_warning(const FieldGame *game) {
  unsigned script = game->talk.cursor.script;
  return invasion_event(game) && (script == 344 || script == 142);
}

static inline bool goku_reunion(const FieldGame *game) {
  unsigned script = game->talk.cursor.script;
  return game->event.active && game->event.cursor.event == 10 &&
         game->event.intro.active && script >= 143 && script <= 145;
}

/* During free flight the first eight-tick pose change occurs on
 * tick one. The return from battle restarts the cycle at the fade. */
static inline unsigned field_art_frame(const FieldGame *game) {
  if(game->returnFrame > MAP_RELOAD_FRAMES) return game->returnFrame-1-MAP_RELOAD_FRAMES;
  if(game->mapCycle) return game->mapCycle-1;
  return game->tick + (game->field.player.flying ? 7 : 0);
}

/* Keep the game in place for the entire session. */
bool start_field_game(FieldGame *game);
bool flight_destination(const FieldGame *game, Arrival *landing, WorldPoint *camera);
bool save_field(const FieldGame *game, Battery *battery, unsigned slot);
bool load_field(FieldGame *game, const Battery *battery, unsigned slot);
bool load_saved_map(FieldGame *game, Arrival start);
typedef struct {
  Facing direction;
  bool interact, leave, toggleFlight, inspectEnemies, autoFight, escape, cards, menu; /* A doubles as Stats in the field. */
  FlightInput flight;
  unsigned directions;
} FieldControls;
unsigned chase_directions(bool right, bool left, bool down, bool up);
StatusParty status_party(const FieldBattle *battle);
bool can_target_hero(const FieldGame *game, unsigned card, unsigned slot);
void finish_field_save(FieldGame *game, bool success);
bool offer_continue(FieldGame *game, const Battery *battery);
void open_load_menu(FieldGame *game, const Battery *battery);
bool step_load_menu(FieldGame *game, FieldControls controls);
bool step_field_game(FieldGame *game, FieldControls controls);
bool start_title(FieldGame *game);
bool begin_game_over(FieldGame *game);
void step_opening(FieldGame *game, FieldControls controls);
enum { FOLLOW_UP_FRAMES = 86, BEAM_TO_CLOSE_UP = 16 };
bool render_beam_follow_up(FieldScreen screen, Flyer id, unsigned remaining);
bool render_impact(FieldScreen screen, ImpactScene scene, unsigned tick);
bool render_rush_close_up(FieldScreen screen, unsigned fighter, unsigned tick);
bool render_cave_follow_up(FieldScreen screen, Flyer id, unsigned tick);
bool render_follow_up(FieldScreen screen, Flyer id, unsigned tick);
void paint_force_entry(FieldScreen screen, unsigned member, const ForceCamera *camera);
void paint_saiyan_approach(FieldScreen screen, unsigned tick);
void paint_goku_return(FieldScreen screen, unsigned tick);
bool paint_planet_approach(FieldScreen screen, unsigned tick);
bool render_opening(const FieldGame *game, FieldScreen screen);
void paint_page(const FieldGame *game, FieldScreen screen, const ConversationView *talk);
void paint_stars(FieldScreen screen, const StarField *field);
bool render_ending(const FieldGame *game, FieldScreen screen);
bool render_field_game(const FieldGame *game, FieldScreen screen);
unsigned training_escape_text(const FieldGame *game, TextPage *page, unsigned tick);
bool finish_field_training(FieldGame *game, BattlePhase outcome);
bool load_battle_region(FieldGame *game);
bool enter_battle_region(FieldGame *game);
bool start_capsule_launch(FieldGame *game);
bool start_frieza_transformation(FieldGame *game);
bool start_goku_recovery(FieldGame *game);
bool show_battle_dialogue(FieldGame *game, unsigned script);
bool show_fight_intro(FieldGame *game);
bool start_field_battle(FieldGame *game, unsigned group);
bool step_field_battle(FieldGame *game, FieldControls controls);
#endif
