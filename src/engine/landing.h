#ifndef ENGINE_LANDING_H
#define ENGINE_LANDING_H
#include "chase.h"
#include "actors.h"
#include "battle.h"
#include "impact.h"

typedef enum {
  EARTH_SEA_STAGE, EARTH_PLAIN_STAGE, NAMEK_SEA_STAGE, NAMEK_SHORE_STAGE,
  NAMEK_HILL_STAGE, NAMEK_ROCK_STAGE, KAI_HOUSE_STAGE, LANDING_STAGES
} LandingStage;

/* The cartridge scrolls the foreground over a two-by-two sky.
 * Each pair is ordered west, east. Short pages end in empty rows. */
enum { BATTLE_LANDSCAPES = 15, GRAVITY_LANDSCAPE = 11, GRAVITY_FLOOR_TILES = 107,
       INTERIOR_MAPS = 35, LANDSCAPE_CHOICES = 20 };
typedef struct {
  const uint16_t *groundColors, *skyColors;
  const uint16_t (*pages[6])[32];
  unsigned skyRows;
  const uint16_t *effectPalette; /* Dust or spray on impact, if available. */
} BattleLandscape;
extern const uint8_t landingIndex[LANDING_STAGES], interiorChoices[INTERIOR_MAPS];
extern const uint8_t landscapeChoices[LANDSCAPE_CHOICES];
extern const uint16_t extraSkyWest[32][32], extraSkyEast[32][32];
unsigned battle_landscape(BattleField field, bool water, bool gravity, unsigned map, unsigned page);
bool landscape_layers(BattleLandscape *layers, unsigned index);
bool load_gravity_floor(uint8_t tiles[GRAVITY_FLOOR_TILES][8][8]);

static inline bool cliff_impact(ImpactView view) {
  return view == EARTH_CLIFF || view == NAMEK_CLIFF;
}

enum { ROCK_LAYOUTS = 15, FIRST_CHIP = 11 };
typedef struct { int x, y; unsigned tile; } RockPiece;
typedef struct { int count; RockPiece pieces[9]; } RockLayout;
extern const RockLayout rockLayouts[ROCK_LAYOUTS];
enum { ROCK_COUNT = 21 };
typedef struct { int x, y, dx, dy; unsigned delay, layout; } RockMotion;
extern const RockMotion rockMotion[ROCK_COUNT];
/* World coordinates before camera translation. Tier 2 is normal speed. */
bool rock_position(unsigned index, int tick, unsigned tier, int *x, int *y);
extern const uint8_t cliffFace[12][21];
unsigned debris_row(bool cloud, unsigned phase, unsigned y, uint16_t cells[12]);

/* Three temporary effects, four shadow sizes and an empty drawing. */
enum { FIRST_SHADOW = 3, EMPTY_SHADOW = 7, GROUND_EFFECTS = 8 };
extern const ActorPose ground_effects[GROUND_EFFECTS];
unsigned timed_ground_layout(unsigned effect, unsigned remaining);
unsigned shadow_layout(unsigned fighter, int height);
bool show_battle_shadows(unsigned action, unsigned scene, bool specialView);

LandingStage landing_stage(ImpactView view, unsigned page);

typedef struct {
  uint8_t base[136][8][8], rocks[188][8][8];
} CliffTiles;

extern const uint16_t cliffBaseColors[4], earthRocks[16], namekRocks[16];
bool load_cliff_tiles(CliffTiles *tiles);

enum { FORMATION_TILES = 9 };
bool load_formation_tiles(uint8_t tiles[FORMATION_TILES][8][8]);

typedef struct {
  CliffTiles cliff;
  uint8_t lawn[115][8][8];
  uint8_t debris[288][8][8], shadow[2][8][8];
} LandingTiles;

typedef struct {
  unsigned groundX, groundY, skyX, skyY;
  bool showGround, showSky;
} BattleCamera;
BattleCamera battle_camera(unsigned index, bool flying);
bool draw_battle_view(uint8_t screen[][256][3], const ChaseTiles *coast,
                      const LandingTiles *tiles, unsigned index, BattleCamera camera);

/* Render 256 by 168 pixels with independent foreground and sky offsets. */
bool draw_battle_landscape(uint8_t screen[][256][3], const ChaseTiles *coast,
                           const LandingTiles *tiles, unsigned index,
                           unsigned groundX, unsigned groundY, unsigned skyX, unsigned skyY);

extern const uint16_t islandsWest[21][32], islandsEast[21][32];
extern const uint16_t horizonWest[32][32], horizonEast[32][32];
extern const uint16_t islandColors[32], coastalSkyColors[32], sprayColors[16];

extern const uint16_t earthPlainWest[21][32];
extern const uint16_t earthPlainEast[21][32];
extern const uint16_t earthSkyWest[32][32];
extern const uint16_t earthSkyEast[32][32];
extern const uint16_t namekSeaWest[32][32];
extern const uint16_t namekSeaEast[32][32];
extern const uint16_t namekHillWest[32][32];
extern const uint16_t namekHillEast[32][32];
extern const uint16_t namekPlainWest[21][32];
extern const uint16_t namekPlainEast[21][32];
extern const uint16_t namekRockWest[32][32];
extern const uint16_t namekRockEast[32][32];
extern const uint16_t earthPlainColors[32];
extern const uint16_t namekIslandColors[32];
extern const uint16_t namekSprayColors[16];
extern const uint16_t dustColors[16];

extern const uint16_t kaiWest[21][32];
extern const uint16_t kaiEast[21][32];
extern const uint16_t kaiGroundColors[32];
extern const uint16_t kaiSkyColors[32];

/* Both cliff approaches pause for a pose change after four steps.
 * The second shot picks up the target just beyond the opposite edge. */
static inline int sideways_displacement(int age) {
  if(age < 0) return 0;
  return age < 21 ? 9*(age+1-(age >= 4)) : 9*(age-37)-23;
}

/* In the reverse shot the target takes three frames longer to reach
 * the cliff. The camera cuts 34 frames before the end in both shots. */
static inline unsigned drop_duration(bool reverse) { return reverse ? 325 : 322; }
static inline unsigned drop_cut(bool reverse) { return drop_duration(reverse)-34; }
enum { DROP_COMBO_FRAMES = 432 };
static inline bool drop_stopped(unsigned tick, bool reverse, unsigned grade) {
  return (grade == 2 && tick >= 320u+3*reverse) || (grade == 3 && tick >= 324u+reverse);
}
int drop_stop_position(unsigned tick, bool reverse, unsigned grade);
int drop_displacement(unsigned tick, bool reverse);
bool draw_drop_view(uint8_t screen[][256][3], const ChaseTiles *coast, const LandingTiles *tiles,
                    LandingStage stage, unsigned hero, unsigned enemy, bool reverse, unsigned tick, unsigned grade);
/* Once the defender stops, shake two pixels every other frame. */
static inline int recoil_position(unsigned age, bool reverse) {
  int shake = age < 18 && age%4 < 2 ? 2 : 0;
  return 122+(reverse ? -shake : shake);
}

/* Brake to half speed for the last 18 pixels of a light hit. */
static inline int recovery_position(unsigned age, bool reverse) {
  return age < 4 ? 104+(9*age+reverse)/2 : 122;
}

int kick_position(bool striking, bool reverse, unsigned tick, bool recover);
static inline int missed_kick_position(unsigned tick, bool reverse) {
  return kick_position(true,reverse,tick >= 14 ? tick-1 : tick,false);
}
void draw_formation_shadows(BattleImage *image, const EnemyParty *party);
bool draw_ground_view(uint8_t screen[][256][3], const ChaseTiles *coast, const LandingTiles *tiles,
                      LandingStage stage, unsigned hero, unsigned enemy, bool reverse, unsigned tick, bool recover, unsigned offset);
void ground_shadow(uint8_t screen[][256][3], const LandingTiles *tiles,
                   unsigned fighter, bool enemy, bool reverse, int x, unsigned height);
void elevated_shadow(uint8_t screen[][256][3], const LandingTiles *tiles,
                     unsigned fighter, bool enemy, bool reverse, int x, unsigned height, int rise);
bool draw_retreat_view(uint8_t screen[][256][3], const ChaseTiles *coast, const LandingTiles *tiles,
                       LandingStage stage, bool land, bool descent);
void draw_training_rocks(uint8_t screen[][256][3], const CliffTiles *tiles, LandingStage stage,
                         int wall, int offset, bool bouldersVisible, unsigned tier, unsigned tick);
bool draw_pursuit_view(uint8_t screen[][256][3], const ChaseTiles *coast,
                      LandingStage stage, int scroll, int ground, bool grounded);
typedef enum { KICK_LEVEL, KICK_DESCENT, KICK_CLIMB, KICK_CLIMB_LIGHT, KICK_AIR } KickCamera;
bool draw_kick_view(uint8_t screen[][256][3], const ChaseTiles *coast, const LandingTiles *tiles,
                    LandingStage stage, unsigned hero, unsigned enemy, bool allyTarget,
                    KickCamera camera, bool grounded, unsigned tick, unsigned grade);
enum { KICK_FRAMES = 156, CLIMB_FRAMES = 280, LAUNCH_FRAMES = 402, GROUND_RISE_FRAMES = 29, AIRBORNE_PAN_FRAMES = 27 };
typedef enum { OUTSIDE_CAVE, CAVE_OPENING, CAVE_REPLY, CAVE_COUNTER } CaveAttack;
bool draw_cave_rise(uint8_t screen[][256][3], const ChaseTiles *coast, const LandingTiles *tiles,
                    unsigned hero, unsigned enemy, bool reverse, unsigned tick, CaveAttack attack);
bool draw_launch_rise(uint8_t screen[][256][3], const ChaseTiles *coast, const LandingTiles *tiles,
                      LandingStage stage, unsigned hero, unsigned enemy, bool reverse, unsigned tick,
                      bool quick);
bool draw_pursuit_rise(uint8_t screen[][256][3], const ChaseTiles *coast, LandingStage stage,
                       unsigned skyX, unsigned groundX, bool grounded, bool chase,
                       bool reverse, int time);
bool draw_dodge_rise(uint8_t screen[][256][3], const ChaseTiles *coast, const LandingTiles *tiles,
                     LandingStage stage, unsigned hero, unsigned enemy, bool reverse,
                     unsigned tick, unsigned jump, bool launch, bool kickRun, bool powerStrike, unsigned run, unsigned offset);
bool draw_launch_view(uint8_t screen[][256][3], const ChaseTiles *coast, const LandingTiles *tiles,
                      LandingStage stage, unsigned target, bool allyTarget, bool grounded, unsigned tick, bool shortLanding, unsigned offset);

typedef enum { RECOVER_ABOVE_GROUND, HIT_GROUND, HIT_WATER } FallResult;
bool draw_launch_landing(uint8_t screen[][256][3], const ChaseTiles *coast, const LandingTiles *tiles,
                         LandingStage stage, bool recover, bool ally, unsigned age);
typedef enum { OPENING_VIEW, REUSED_VIEW, FAST_REUSED_VIEW } AttackView;
bool draw_short_fall(uint8_t screen[][256][3], const ChaseTiles *coast, const LandingTiles *tiles,
                     LandingStage stage, FallResult result, bool allyTarget, unsigned age, unsigned offset, AttackView view);

/* Frame zero holds the combat view. Frames 1 through 27 follow the target. */
bool draw_airborne_view(uint8_t screen[][256][3], const ChaseTiles *coast, const LandingTiles *tiles,
                        LandingStage stage, unsigned target, bool allyTarget, unsigned frame, unsigned offset, AttackView view);

bool draw_cliff(uint8_t screen[][256][3], const ChaseTiles *coast, const LandingTiles *tiles,
                const TextFont *font, LandingStage stage, unsigned fighter, bool allyTarget,
                unsigned damage, unsigned tick);
unsigned cliff_duration(unsigned fighter, bool allyTarget);
unsigned landing_duration(LandingStage stage, unsigned fighter, bool allyTarget);
bool load_landing_tiles(LandingTiles *tiles);
bool dodge_panel(uint8_t screen[][256][3], const TextFont *font, unsigned fighter,
                 unsigned tick, bool allyTarget, unsigned fast, unsigned clear);
enum { RUSH_ANNOUNCEMENT = 19 };
unsigned rush_announcement_frames(unsigned actor, unsigned target, unsigned fast);
bool follow_rush_panel(uint8_t screen[][256][3], const TextFont *font, unsigned actor,
                       unsigned target, bool reverse, bool direct, unsigned tick, unsigned fast);
unsigned counter_announcement_frames(unsigned actor, unsigned fast);
unsigned cancellation_frames(unsigned fighter, unsigned fast);
bool cancel_attack_panel(uint8_t screen[][256][3], const TextFont *font, unsigned fighter,
                         unsigned tick, bool allyTarget, unsigned fast, bool message);
unsigned beam_defeat_frames(unsigned target, unsigned fast);
typedef enum { BEAM_PROMPT, ENERGY_WAVE_PROMPT, SHOCKWAVE_PROMPT, BARRAGE_PROMPT, SPLASH_PROMPT } DefeatPrompt;
bool beam_defeat_panel(uint8_t screen[][256][3], const TextFont *font, unsigned target,
                       unsigned age, unsigned fast, bool message, DefeatPrompt prompt);
bool counter_defeat_panel(uint8_t screen[][256][3], const TextFont *font, unsigned target,
                          bool ally, bool light, unsigned age, bool message);
bool counter_panel(uint8_t screen[][256][3], const TextFont *font, unsigned actor,
                   unsigned tick, unsigned duration, unsigned fast);
bool rush_damage_panel(uint8_t screen[][256][3], const TextFont *font, unsigned target,
                       unsigned damage, bool reverse, unsigned age, unsigned fast, bool message);
typedef struct {
  unsigned line, actor, target, factor;
  bool ally;
  unsigned confirmTick; /* First frame of faster printing, zero for normal speed. */
  BattleNames names;
} AttackPanel;
enum { NEXT_ATTACK = 93, ATTACK_WINDOW_CLEAR = 14 };
enum { ZARBON_LINE = 314, FRIEZA_CHANGE_LINE = 248, FRIEZA_FINAL_LINE = 257 };
bool draw_saiyan_flight(uint8_t screen[][256][3], const ChaseTiles *coast, unsigned tick, unsigned departure, bool clearing);
void draw_pod_descent(uint8_t screen[][256][3], const ChaseTiles *coast, unsigned tick);
void draw_rocky_plain(uint8_t screen[][256][3], const ChaseTiles *coast, unsigned pan);
bool draw_warning_panel(uint8_t screen[][256][3], const TextFont *font, unsigned hero,
                        unsigned enemy, bool faces, unsigned age, bool prompt);
bool draw_change_panel(uint8_t screen[][256][3], const TextFont *font, unsigned face, unsigned palette);
bool draw_copy_panel(uint8_t screen[][256][3], const TextFont *font,
                     unsigned fighter, unsigned tick, bool portrait, bool finished);
bool draw_form_panel(uint8_t screen[][256][3], const TextFont *font,
                     unsigned fighter, unsigned number);
bool draw_training_panel(uint8_t screen[][256][3], const TextFont *font, unsigned line, unsigned amount,
                         unsigned age, unsigned fast);
unsigned training_release_frames(unsigned fast);
enum {
  KI_GAIN_LINE = 189, KI_START_LINE = 190, KI_MISS_LINE = 193, KI_LOW_LINE = 197,
  KI_FIRST_COST_LINE = 198, KI_LAST_COST_LINE = 202, KI_OVERVIEW_LINE = 209,
  KI_INSTRUCTION_LINE = 211, KI_BUTTONS_LINE, KI_READY_LINE, KI_RELEASE_LINE
};
bool draw_awakening_panel(uint8_t screen[][256][3], const TextFont *font,
                          AwakeningSpeech speech, unsigned face, unsigned age, unsigned delay);
unsigned attack_intro_duration(AttackPanel panel);
bool accelerate_attack_panel(AttackPanel *panel, unsigned tick);
bool draw_attack_panel(uint8_t screen[][256][3], const TextFont *font,
                       AttackPanel panel, unsigned tick, bool clearText);
unsigned result_message_frames(unsigned fighter, unsigned damage, bool dodge, unsigned fast);
unsigned flare_message_frames(unsigned fighter, bool blinded, unsigned fast);
bool flare_panel(uint8_t screen[][256][3], const TextFont *font, unsigned fighter,
                 bool blinded, unsigned tick, unsigned fast, bool message);
bool panel_portrait(uint8_t screen[][256][3], unsigned fighter, bool allyTarget);
bool draw_empty_result(uint8_t screen[][256][3], const TextFont *font,
                       unsigned fighter, bool portrait, bool allyTarget);

bool damage_panel(uint8_t screen[][256][3], const TextFont *font,
                         unsigned fighter, unsigned damage, unsigned tick,
                         unsigned fastAge, bool message, bool allyTarget);
bool draw_landing(uint8_t screen[][256][3], const ChaseTiles *coast, const LandingTiles *tiles,
                 const TextFont *font, LandingStage stage, unsigned fighter, bool allyTarget,
                  unsigned damage, unsigned tick);
enum { SOLO_WIN = 95, TEAM_WIN, EXPERIENCE_WON, CARD_WON = 100, LEVEL_REACHED };
typedef struct { unsigned line, hero, value, slot, speed; } VictoryPage;
unsigned victory_frames(VictoryPage page, unsigned fast);
bool victory_panel(uint8_t screen[][256][3], const TextFont *font, VictoryPage page,
                   unsigned elapsed, unsigned start, unsigned fast, unsigned blink,
                   unsigned previousHero, bool portrait);
/* The training lawn uses the west page with a stationary sky. */
void draw_training_lawn(uint8_t screen[][256][3], const ChaseTiles *coast, const LandingTiles *tiles);
bool gravity_panel(uint8_t screen[][256][3], const TextFont *font, unsigned fighter,
                   unsigned line, unsigned age, bool hero, bool planet);
bool draw_lookout(uint8_t screen[][256][3], const ChaseTiles *coast, const TextFont *font,
                  unsigned pass, unsigned age, unsigned clock, unsigned wait, bool cleared);
#endif
