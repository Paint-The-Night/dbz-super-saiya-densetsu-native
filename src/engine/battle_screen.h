#ifndef ENGINE_BATTLE_SCREEN_H
#define ENGINE_BATTLE_SCREEN_H
#include "encounter.h"
#include "actors.h"
#include "save.h"
#include "text.h"

enum { SKY_TILES = 439, SKY_ROWS = 22 };
typedef struct { uint16_t tile; uint8_t palette; bool mirror; } SkyCell;
typedef struct { uint16_t tiles[4]; uint8_t palette; } SuitSymbol;

extern const SkyCell sky_map[32][32];
extern const uint16_t sky_colors[2][16], text_colors[8][4];
extern const uint8_t attack_symbols[8][4], defense_symbols[8][4], card_frame[6][4];
extern const SuitSymbol suit_symbols[8];

typedef enum { SNAKE_ROAD, SNAKE_CLOUDS } SnakeLayer;
typedef struct { uint8_t tile, palette; bool mirror; } SnakeTile;
enum { ROAD_ROW = 9, ROAD_ROWS = 4, CLOUD_ROW = 14, CLOUD_ROWS = 3 };
SnakeTile snake_way_tile(SnakeLayer layer, unsigned row, unsigned col);
extern const uint16_t road_colors[2][8];
bool load_snake_way(uint8_t road[11][8][8], uint8_t goku[17][8][8]);
bool load_sky_tiles(uint8_t tiles[SKY_TILES][8][8]);
typedef enum {
  EARTH_GROUND, KAI_GROUND, EARTH_SKY, CAVE_GROUND, NAMEK_GROUND, NAMEK_SKY,
  GRAVITY_ROOM, BATTLE_SCENES
} BattleScene;

enum { GRAVITY_TILES = 114 };
extern const BattleScene map_battle_scene[MAP_COUNT];
extern const uint16_t kaiBattleColors[16], gravityColors[16];
BattleScene select_battle_scene(unsigned map, bool flying, bool gravity, int storyScene);
bool load_gravity_tiles(uint8_t tiles[GRAVITY_TILES][8][8]);
const uint16_t (*battle_scene_layout(BattleScene scene))[32];
bool load_battle_scene(BattleImage *image, BattleScene scene, unsigned map);
bool load_battle_sky(BattleImage *image);

/* The Scouter draws two alternating sights and a four-phase meter. */
extern const uint16_t scouter_sights[2][16], scouter_arrows[2][4];
extern const uint8_t scouter_meter[4][3];
enum { SCOUTER_TARGETS = 83 };
typedef struct { int8_t x,y; } ScouterScroll;
extern const ScouterScroll scouter_scroll[2][SCOUTER_TARGETS];
void tint_scouter_sky(BattleImage *image);
void paint_scouter(BattleImage *image, const TextFont *font, const TextPage *page,
                   unsigned fighter, bool background);
void scouter_reading(TextPage *page, EnemyPosition center, bool background,
                     uint32_t power, unsigned tick);

enum { ENCOUNTER_SKY = 181, ENCOUNTER_ALERT = 221 };
typedef struct {
  bool active;
  unsigned tick, reveal, dismiss;
  bool training, sparring;
  unsigned leader;
} EncounterArrival;
void advance_encounter_arrival(EncounterArrival *arrival, bool confirm);
bool draw_arrival_window(uint8_t screen[][256][3], const TextFont *font,
                         const EncounterArrival *arrival);
/* The caller supplies the window so the tile contents can also be
 * compared against the standalone cartridge drawing routine. */
typedef enum { MAIN_LABELS, FIGHT_LABELS, MENU_LABELS, SPEED_LABELS, ORDER_LABELS, LOCKED_LABELS,
               WALK_LABELS, FIELD_LABELS, FLY_LABELS, SLOT_LABELS, SAVED_LABELS, LOAD_LABELS,
               PARTY_SIZE_LABELS, CARD_USE_LABELS, CARD_ACTION_LABELS, DEBUG_LABELS,
               SOUND_TEST_LABELS, KI_BP_LABELS, CANNOT_USE_LABELS, CANNOT_DROP_LABELS,
               NO_EFFECT_LABELS, SPIRIT_BOMB_LABELS, INDOOR_LABELS, PRACTICE_LABELS,
               CONFIRM_LABELS, LOW_KI_LABELS, MATCH_LABELS, DAMAGED_DATA_LABELS } BattleLabels;
enum { MENU_LABEL_BYTES = 4+7*10 };
/* One final interval elapses after the fifth face before dismissal. */
enum { HAND_REVEAL_INTERVAL = 17, HAND_REVEAL_TICKS = HAND_REVEAL_INTERVAL*(HAND_SIZE+1) };
extern const uint16_t field_card_back[6][4];
bool hand_item_tiles(TextPage *page, const PlayerHand *hand, const HandChange *change);
bool field_hand_tiles(TextPage *page, const PlayerHand *hand, unsigned age);
extern const char *const menu_questions[2];
unsigned encode_battle_labels(uint8_t out[MENU_LABEL_BYTES], BattleLabels labels);
bool draw_battle_labels(TextPage *page, BattleLabels labels);
extern const char load_question[], damaged_save[];
void slot_badge(uint16_t tiles[8], unsigned slot);
bool draw_save_preview(TextPage *page, unsigned slot, SaveStatus status, const Hero *heroes);
extern const char *const status_labels[4];
/* Field and battle pages share the layout. Only a live encounter
 * supplies temporary effects and the Body Change substitution. */
typedef struct {
  const Hero *heroes;
  BattleRules rules;
  const Encounter *battle;
} StatusParty;
void status_grid_frame(TextPage *page, bool inBattle);
extern const uint8_t status_headings[7][2], fallen_figures[8][7];
unsigned status_neighbor(unsigned slot, bool vertical, bool backwards);
enum { BATTLE_ROWS = 3 };
bool battle_roster_tiles(TextPage *page, const Encounter *fight, unsigned selected, bool detail);
bool recovery_target_tiles(TextPage *page, const StatusParty *party, unsigned slot);
bool party_status_tiles(TextPage *page, const StatusParty *party);
enum { PORTRAIT_SLOTS = 16 };
extern const uint8_t portrait_palettes[PORTRAIT_SLOTS];
unsigned portrait_origin(unsigned slot);
unsigned status_palette(const StatusParty *party, unsigned slot);
const MoveList *status_moves(const StatusParty *party, unsigned slot);
bool fighter_status_tiles(TextPage *page, const StatusParty *party, unsigned slot, unsigned selected);
bool enemy_target_tiles(TextPage *page, const EnemyParty *party, unsigned scouter);
bool enemy_status_tiles(TextPage *page, const EnemyParty *party, unsigned scouter, bool laterRound);
bool battle_card_tiles(uint16_t tiles[6][4], BattleCard card);
bool draw_battle_card(BattleImage *image, const TextFont *font, BattleCard card,
                      unsigned left, unsigned top, uint16_t background);

enum {
  HATCH_OPEN, HATCH_CLOSING, HATCH_CLOSED, LEGS_FOLDING, IN_FLIGHT,
  HATCH_BOUNCE, SHIP_SHADOW, CAPSULE_POSES, CAPSULE_STEPS = 37
};
enum {
  SHIP_CLOCK = 175, SHIP_HATCH = 67, SHIP_WINDOW = 131, SHIP_TEXT = 139,
  SHIP_IGNITION = 196, SHIP_SKY_FADE = 289, SHIP_TURN = 531,
  SHIP_LIFTOFF = 211, SHIP_STARS = 306, SHIP_CRUISE = 595,
  LANDING_WINDOW = 513, LANDING_TEXT = 521, LANDING_FADE = 653
};
typedef struct { uint8_t x,y; const SpritePart *parts; unsigned count; } CapsulePose;
extern const uint16_t islandSky[32][32], islandLaunchColors[48], shipColors[32];
extern const CapsulePose namekianShip[4];
extern const CapsulePose capsulePoses[CAPSULE_POSES];
extern const uint8_t capsuleSteps[CAPSULE_STEPS];
extern const uint16_t namekLandingSky[32][32];
bool draw_capsule_landing(uint8_t screen[][256][3], unsigned age);
bool draw_first_landing(uint8_t screen[][256][3], unsigned elapsed, unsigned brake);
bool draw_island_launch(uint8_t screen[][256][3], unsigned age, int firstShake);
bool draw_capsule_launch(uint8_t screen[][256][3], unsigned age);
typedef struct {
  uint8_t ship[169][8][8], stars[27][8][8];
} CapsuleTiles;
extern const uint16_t starChart[24][32];
extern const uint16_t starColors[16], launchColors[32], launchSky[32][32];
bool load_capsule_tiles(CapsuleTiles *tiles);
bool draw_pod_stars(uint8_t screen[][256][3], unsigned frame, unsigned clock);
bool draw_pod_scene(uint8_t screen[][256][3], unsigned frame);
bool draw_capsule_scene(uint8_t screen[][256][3], unsigned tick);
#endif
