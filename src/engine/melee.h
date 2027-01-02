#ifndef ENGINE_MELEE_H
#define ENGINE_MELEE_H
#include "actors.h"
#include "effect_audio.h"
#include "combat.h"
#include "landing.h"
#include "sprites.h"
#include "random.h"

/* The two battle status windows share row fragments. */
enum { STATUS_CELLS = 96 };
extern const uint16_t status_cells[STATUS_CELLS];
extern const uint8_t status_start[8], status_column[8];
void battle_status_layout(uint16_t page[8][32]);

/* Great Apes use a separate scrolling layer in place of a fighter pose. */
typedef struct {
  int x, y;
  unsigned travelFrames;
  bool mirrored, gohan, defender, visible, entering;
} GreatApe;

GreatApe great_ape_layer(unsigned fighter, bool rightSide, bool defender, bool reverse);
void place_great_ape(GreatApe *ape, int x, int y);
void enter_great_ape(GreatApe *ape, int y);
bool move_great_ape(GreatApe *ape, bool retreat, uint8_t speed, uint8_t distance, uint8_t tempo);
bool lower_great_ape(GreatApe *ape, unsigned stop, unsigned frame);

enum { DIAGONAL_TILES = 28, PROJECTILE_TILES = 157 };
enum { BURST_TILES = 238, RADIAL_TILES = 374, SMOKE_TILES = 136 };
extern const uint16_t burst_colors[2][4], smoke_colors[8], smoke_glow[8];
extern const char smokeTiles[SMOKE_TILES][8][9];
extern const char burstTiles[BURST_TILES][8][9], radialTiles[RADIAL_TILES][8][9];
enum { RADIAL_RED, RADIAL_VIOLET, RADIAL_GREEN, RADIAL_BLUE, RADIAL_PALETTES };
uint16_t radial_ink(unsigned palette, unsigned phase, unsigned ink);
extern const uint16_t smallOrbMap[36], orbMap[100], smallBurstMap[144], middleBurstMap[256];
void wide_explosion(uint16_t map[744]);
extern const uint16_t radialMap[704], raysMap[744], largeBurstMap[744];
extern const char projectileTiles[PROJECTILE_TILES][8][9];
extern const char diagonalTiles[DIAGONAL_TILES][8][9];
extern const uint16_t diagonalMap[22][32];

/* $05:F8B2 expands each half-row into a centered 32-tile strip.
 * Edge tiles run consecutively. Tile 1 fills the center, and the
 * right half reflects the left. Round effects reuse their upper
 * rows in reverse order below the midpoint. */
typedef struct { uint8_t edge, fill; } EffectRow;
typedef struct {
  uint8_t top, firstTile;
  bool round;
  EffectRow rows[20];
} EffectLayout;

enum { KI_AURA_TILES = 187, KI_AURA_FIRST = 4, KI_AURA_STAGES = 4 };
extern const EffectLayout effectLayouts[9];
extern const uint8_t rushAura[4][15];
unsigned glow_row(unsigned layout, unsigned y, uint8_t cells[16]);
extern const uint16_t kiAuraColors[4][4][3];
extern const char kiAuraTiles[KI_AURA_TILES][8][9];
enum { KI_PAN_FRAMES = 42 };
bool draw_ki_intro(uint8_t screen[][256][3], const ChaseTiles *coast, const LandingTiles *landing,
                   LandingStage stage, unsigned fighter, unsigned age, unsigned step);
bool draw_ki_impact(uint8_t screen[][256][3], const ChaseTiles *coast, const LandingTiles *landing,
                    LandingStage stage, unsigned fighter, unsigned tier, unsigned tick);
bool draw_ki_charge(uint8_t screen[][256][3], const ChaseTiles *coast, const LandingTiles *landing,
                    LandingStage stage, unsigned fighter, unsigned tier, unsigned tick, unsigned phase);

enum { MELEE_EFFECT_TILES = 110 };
extern const char meleeEffects[MELEE_EFFECT_TILES][8][9];

/* The two fighters share each delay. A zero contact means no flash. */
typedef struct { uint8_t attack, guard, delay, contact; } MeleeStep;
typedef struct { const MeleeStep *steps; unsigned count; } Combination;
typedef struct { uint8_t x; int8_t y; } ContactOffset;
enum { COMBINATIONS = 5, CONTACT_SETS = 8, CONTACT_POINTS = 10 };
extern const Combination combinations[COMBINATIONS];
extern const uint8_t contact_sets[SHEET_COUNT];
extern const ContactOffset contact_offsets[CONTACT_SETS][CONTACT_POINTS];

typedef struct {
  unsigned attack, guard, previousAttack, point, flashAge;
  bool shortFlash, finished;
} CombinationFrame;
CombinationFrame combination_frame(const Combination *sequence, unsigned tick, unsigned uploadFrames);
bool melee_contact(EnemyPosition *out, unsigned sheet, unsigned point, bool targetLeft,
                   int x, int y);
SoundCue strike_sound(unsigned pose, bool oddFrame);

enum { EFFECT_FAMILIES = 3, EFFECT_VARIANTS = 17 };
typedef struct { uint8_t fighter, variant; } EffectChoice;
typedef struct { const EffectChoice *choices; unsigned count; uint8_t fallback; } EffectFamily;
extern const EffectFamily attack_effects[EFFECT_FAMILIES];
extern const uint8_t attack_effect_ids[EFFECT_VARIANTS];
bool select_attack_effect(uint8_t *out, uint8_t command, unsigned attacker, unsigned actor);

/* The last Vegeta sheet uses a roster override instead of a table entry. */
typedef enum { GOLD_AURA, BLUE_AURA, VIOLET_AURA, AURA_COLORS } AuraColor;
typedef struct { AuraColor rush; uint8_t accent; } FighterEffects;
extern const FighterEffects fighter_effects[SHEET_COUNT-1];
enum { RUSH_GRADIENTS = 4, RUSH_BANDS = 9 };
typedef struct {
  uint16_t streak;
  uint16_t bands[2][RUSH_BANDS];
} RushGradient;
typedef struct { uint8_t start, length; } RushStreak;
extern const RushStreak rush_streaks[22];
extern const RushGradient rush_gradients[RUSH_GRADIENTS];
extern const uint16_t rush_colors[AURA_COLORS][3][4];

typedef enum {
  DOWNWARD_STRIKE, SKY_LAUNCH, SIDE_KICK, DESCENDING_STRIKE, CHASE_STRIKE,
  DOUBLE_STRIKE, BODY_CHARGE, DROP_STRIKE, FLYING_KICK, RISING_KICK,
  CLIMBING_STRIKE, AIR_COMBO, AIR_CHASE, AIR_CHARGE, AIR_DOUBLE_STRIKE,
  DESCENDING_COMBO, DROP_COMBO, LAUNCH_COMBO, RECOVERING_FALL, SHORT_FALL, GUARDED_STRIKE, GUARDED_KICK,
  GUARDED_COMBO, GUARDED_DESCENT, GUARDED_SIDE_KICK, GUARDED_CLIMB, GUARDED_RISE, GUARDED_DROP,
  GUARDED_CHASE, GUARDED_CHARGE, GUARDED_DOUBLE, GUARDED_LAUNCH,
  UPWARD_DODGE,
  RISING_KICK_DODGE, LAUNCH_DODGE, DROP_DODGE, FLYING_KICK_DODGE,
  CHASE_DODGE, CHARGE_DODGE, DOUBLE_DODGE, APE_PUNCH, APE_PUNCH_DODGE,
  APE_RUSH, APE_RUSH_DODGE, APE_DUEL, APE_DUEL_DODGE, GINYU_RUSH, MELEE_MOVES
} MeleeMove;
typedef struct {
  unsigned hero, enemy;
  BattleCard heroCard, enemyCard;
  unsigned hp, ki, power, enemyHp, enemyMaxHp;
  bool enemyAttacks;
  LandingStage stage;
  MeleeMove move;
  unsigned damage;
  bool grounded;
  unsigned grade;
  bool defeated, powerStrike;
  uint8_t cave; /* CaveAttack */
  unsigned cameraOffset; /* Relative to the first shot on the 512-pixel map. */
  AttackView view;
  bool groupKick;
  unsigned confirmTick;  /* First confirm during the result, zero if none. */
  unsigned counterAnnouncementTick;
  Impact beamImpact;
  bool beamFollowUp, shockwave, barrage, highJump, extendedBeam, energyWave;
  unsigned barrageHits;
  unsigned trainingAction, openingAction;
  unsigned dismissTick; /* Confirm at the knockout prompt. */
} MeleeScene;

typedef struct {
  unsigned remaining;
  bool leaving, reload;
} FighterFade;
/* Return true when a freshly loaded drawing can be masked this tick. */
bool tick_fighter_fade(FighterFade *fade, unsigned opponentSheet, uint8_t *mask);

typedef enum { NORMAL_POSE, RED_FLASH, KI_FLASH, KNOCKOUT_FLASH } PoseLight;
PoseLight fighter_light(unsigned fighter, bool gokuBoost, bool active, bool strong);
enum { FIGHTER_FLASH_COUNT = 3 };
typedef struct { uint16_t add, outline; } FighterFlash;
extern const FighterFlash fighter_flashes[FIGHTER_FLASH_COUNT];
/* A normal light restores the original palette immediately. Return
 * true when the display needs a palette upload. */
bool tick_fighter_flash(Palette *current, const Palette *original, PoseLight light, unsigned frame);

typedef struct {
  unsigned fighter, pose, x, y;
  bool mirror, visible;
  FighterSprite sprite;
} FighterStart;

/* The hero and opponent keep their starting sides even on an enemy turn. */
bool place_battle_fighter(FighterStart *out, const MeleeScene *scene, bool enemy,
                          unsigned action, unsigned substitute, bool gravity);
enum { FIRST_ADJUSTED_POSE = 6, ADJUSTED_POSES = 12, ALIGNMENT_SHEETS = 32 };
extern const uint8_t poseDirections[ADJUSTED_POSES], poseDistances[ALIGNMENT_SHEETS];
PoseOffset battle_pose_offset(unsigned sheet, unsigned pose, bool mirrored);
FighterSprite battle_sprite(unsigned fighter, unsigned action, unsigned pose);

/* MELEE_MOVES means the outcome has no reconstructed animation yet. */
enum { GINYU_WINDUP = 59 };
MeleeMove melee_move(unsigned action, bool hit, unsigned grade);
/* For moves with a paired exchange, before the individual finish. */
const Combination *melee_opening(MeleeMove move);
bool melee_involves_ape(MeleeMove move);
bool melee_is_guard(MeleeMove move);
bool melee_is_dodge(MeleeMove move);
bool melee_has_landing(MeleeMove move);
enum { DASH_START = 8, DASH_KICK = 12, DASH_PUNCH = 7 };
unsigned dash_strike_pose(bool powerStrike);
bool accelerate_kick_message(MeleeScene *scene, unsigned tick);
unsigned next_kick_offset(const MeleeScene *scene);
SoundCue melee_sound(const MeleeScene *scene, unsigned tick);
unsigned melee_duration(const MeleeScene *scene);
typedef enum { AFTER_MELEE, AFTER_KAMEHAMEHA, AFTER_SHOCKWAVE, AFTER_CAVE_KICK } RushSource;
typedef struct {
  unsigned actor, target, damage;
  bool enemyAttacks, defeated;
  unsigned announcementTick, damageTick; /* First confirm in each message. */
  RushSource source;
  unsigned dismissTick;
} FollowRush;
bool advance_follow_rush(FollowRush *rush, unsigned *remaining, bool confirm);
unsigned follow_rush_duration(const FollowRush *rush);
bool can_draw_follow_rush(unsigned actor, unsigned target);
bool draw_follow_rush(uint8_t screen[][256][3], const TextFont *font, const FollowRush *rush, unsigned tick);
bool accelerate_counter_message(MeleeScene *scene, unsigned tick);
unsigned counter_duration(const MeleeScene *scene);
bool draw_counter(uint8_t screen[][256][3], const ChaseTiles *tiles, const LandingTiles *landing,
                  const TextFont *font, const MeleeScene *scene, unsigned tick);
enum { AWAKENING_CUTS = 13, AWAKENING_HOLD = 30 };
typedef struct { uint8_t fighter, pose, frames; } AwakeningPose;
typedef struct {
  uint8_t x, y, pose, textDelay;
} AwakeningStage;
AwakeningStage awakening_stage(unsigned line);
extern const AwakeningPose awakening_cuts[AWAKENING_CUTS];
AwakeningPose awakening_pose(unsigned line, unsigned age);
bool draw_awakening(uint8_t screen[][256][3], const ChaseTiles *tiles, const LandingTiles *landing,
                    LandingStage stage, const TextFont *font, AwakeningSpeech speech, unsigned age);
bool draw_cave_intro(uint8_t screen[][256][3], const ChaseTiles *tiles,
                     const LandingTiles *landing, const TextFont *font,
                     AttackPanel panel, unsigned tick, bool clearText);
bool draw_attack_intro(uint8_t screen[][256][3], const ChaseTiles *tiles,
                       const LandingTiles *landing, const TextFont *font, LandingStage stage,
                       bool grounded, AttackPanel panel, unsigned tick, bool clearText, unsigned offset);
/* $05:903F selects this speech before action $2A. The two text pages
 * precede the timed part of the scene and wait for confirmation. */
enum {
  ZARBON_WINDUP = 60, FORM_INTERVAL = 5,
  ZARBON_SWITCHES = 5, FORM_HOLD = 60,
  ZARBON_SCRIPT_TICKS = ZARBON_WINDUP + FORM_INTERVAL*ZARBON_SWITCHES + FORM_HOLD,
  ZARBON_RAYS = ZARBON_WINDUP+2, ZARBON_FRAMES = 100+FORM_HOLD,
  FRIEZA_STAGES = 4, FRIEZA_STAGE_CUTS = 9,
  FRIEZA_SHAKE = 63, FRIEZA_TREMBLE = 40, FRIEZA_BREAK = 113, FRIEZA_GLOW = 242, FRIEZA_GROWTH_START = 273,
  FRIEZA_RELOAD = 610, FRIEZA_REVEAL = 616, FRIEZA_CHANGE_FRAMES = 676
};
enum { DIAMOND_GOLD, DIAMOND_SILVER, DIAMOND_VIOLET, DIAMOND_GREEN, DIAMOND_COLORS };
extern const uint16_t diamond_colors[DIAMOND_COLORS][3][RUSH_BANDS];
AwakeningPose frieza_growth(unsigned stage, unsigned cut);
enum { FRIEZA_CHARGE_FRAMES = 299, FRIEZA_FINAL_FRAMES = 677,
       FINAL_AURA_START = 136, FINAL_AURA_END = 221, FINAL_BLAST_SOUND = 288 };
bool draw_frieza_charge(uint8_t screen[][256][3], unsigned tick);
unsigned zarbon_form(unsigned tick);
typedef enum { NO_CHANGE, ZARBON_CHANGE, FRIEZA_SECOND_FORM, FRIEZA_FINAL_FORM } BossChange;
enum { GOHAN_CHANGE_FRAMES = 263 };
unsigned copy_man_duration(unsigned model);
bool draw_copy_man(uint8_t screen[][256][3], const TextFont *font, unsigned model, unsigned tick);
bool draw_gohan_change(uint8_t screen[][256][3], const TextFont *font, unsigned fighter, unsigned tick);

typedef struct { BossChange kind; unsigned page, tick; } FormScene;
unsigned form_duration(BossChange kind);
SoundCue form_sound(FormScene scene);
bool draw_namek_pair(uint8_t screen[][256][3], const ChaseTiles *coast, const LandingTiles *tiles,
                     unsigned hero, unsigned enemy, bool pursuit, unsigned frame);
bool draw_form_change(uint8_t screen[][256][3], const TextFont *font,
                      const BattleImage *backdrop, FormScene scene);

/* Moves $08 and $0A share a cast. Alternate records can reuse an
 * actor's artwork without inheriting a fighter-specific entrance. */
typedef enum {
  CAST_STANDARD, CAST_NAPPA, CAST_SOFUTO, CAST_VEGETA, CAST_DODORIA,
  CAST_ZARBON, CAST_GINYU, CAST_FRIEZA, CAST_FINAL_FORM, CAST_STYLE_COUNT
} CastStyle;
typedef struct { bool bySheet; unsigned id; CastStyle style; } CastRule;
enum { CAST_RULES = 10 };
extern const CastRule cast_rules[CAST_RULES];
CastStyle projectile_cast(unsigned fighter, unsigned sheet);
bool uses_extended_impact(unsigned move, unsigned sheet, unsigned school,
                          unsigned defender, unsigned defenderSheet);

typedef enum { BEAM_LEFT, BEAM_RIGHT, BEAM_CLOSEUPS } BeamStyle;
typedef struct { uint8_t x, y, charge, release, backdrop; } BeamEntrance;
BeamStyle beam_style(unsigned sheet);
BeamEntrance beam_entrance(BeamStyle style);
enum { BEAM_CLOSEUP_COUNT = 5, BEAM_CLOSEUP_POSE = 37, BEAM_HOLD = 10,
       BEAM_CAST_X = 64, BEAM_CAST_Y = 136, BEAM_WINDUP = 30,
       FLARE_REACTIONS = 7, FLARE_HOLD = 4, FLARE_WINDUP = 60,
       SHOCK_WINDUP = 80, PALM_READY = 23, PALM_RELEASE = 24 };
/* Append the impact animation to the sprite list in cartridge draw order. */
void draw_clocked_sprites(ActorFrame *frame, unsigned effect, unsigned action,
                          unsigned fighter, uint16_t start, unsigned age);
void draw_impact_sprites(ActorFrame *frame, unsigned effect, bool fromRight,
                         unsigned fighterPose, unsigned age);
typedef struct { int x, y; unsigned pose; bool mirror; } ProjectileSprite;
/* Lanes 0 and 3 are centered. Lane 1 is high and 2 is low. */
bool projectile_sprite_frame(ProjectileSprite *shot, unsigned effect, bool fromRight,
                             unsigned lane, uint16_t age);
typedef struct { int x, y; unsigned pose; } ChargeSprite;
typedef struct {
  unsigned age;
  ChargeSprite center;
  EffectSlot puffs[2];
} BattleSmoke;
/* Start with zeroed state. A successful tick supplies the current drawing. */
bool tick_smoke(BattleSmoke *smoke, RandomStreams *rng, bool outerPuffs);
enum { BEAM_CHARGE = 0x9b };
/* Position before camera translation and layout in effectPoses. */
bool charge_sprite_frame(ChargeSprite *sprite, unsigned effect, unsigned action,
                         unsigned sheet, unsigned age);
typedef struct { int x, y; unsigned size; } EnergyBall;
typedef enum { HELD_BALL = 0x21, PULSING_BALL, THROWN_BALL } BallStyle;
/* Coordinates are relative to the battle layer, before the display offset. */
bool energy_ball_frame(EnergyBall *ball, BallStyle style, unsigned action, unsigned sheet,
                       unsigned pose, bool right, unsigned age);
unsigned flare_reaction(unsigned step);
SoundCue kamehameha_sound(unsigned tick);
enum { BARRAGE_HIGH = 88, BARRAGE_LOW = 104 };
enum { ENERGY_WAVE_FRAMES = 261 };
bool draw_energy_wave(uint8_t screen[][256][3], const ChaseTiles *tiles, const TextFont *font,
                      AttackPanel panel, unsigned tick);
enum { KAMEHAMEHA_FRAMES = 357, SHOCKWAVE_FRAMES = 203 };
SoundCue barrage_sound(const MeleeScene *scene, unsigned age);
unsigned barrage_duration(const MeleeScene *scene);
bool draw_energy_barrage(uint8_t screen[][256][3], const ChaseTiles *tiles, const TextFont *font,
                         const MeleeScene *scene, AttackPanel panel, unsigned tick);
unsigned solar_flare_duration(const MeleeScene *scene, bool blinded);
bool accelerate_solar_flare(MeleeScene *scene, bool blinded, unsigned *remaining);
bool draw_solar_flare(uint8_t screen[][256][3], const TextFont *font, const MeleeScene *scene,
                      AttackPanel panel, bool blinded, unsigned remaining);
bool draw_shockwave(uint8_t screen[][256][3], const TextFont *font, LandingStage stage,
                    AttackPanel panel, unsigned tick);
bool draw_kamehameha(uint8_t screen[][256][3], const ChaseTiles *tiles, const TextFont *font,
                     LandingStage stage, AttackPanel panel, unsigned school, unsigned tick);
SoundCue extended_beam_sound(const MeleeScene *scene, unsigned tick);
unsigned beam_flight_duration(const MeleeScene *scene);
bool advance_splash_defeat(MeleeScene *scene, unsigned *remaining, bool confirm);
bool advance_beam_flight(MeleeScene *scene, unsigned *remaining, bool confirm);
bool can_draw_beam_flight(const MeleeScene *scene);
bool draw_beam_flight(uint8_t screen[][256][3], const ChaseTiles *tiles, const TextFont *font,
                      const MeleeScene *scene, AttackPanel panel, unsigned tick);
bool can_draw_melee(const MeleeScene *scene);
bool draw_melee(uint8_t screen[][256][3], const ChaseTiles *tiles, const LandingTiles *landing,
                const TextFont *font, const MeleeScene *scene, unsigned tick);
typedef enum { BEAM_VICTORY, RUSH_VICTORY, SHOCKWAVE_VICTORY, BARRAGE_VICTORY, SPLASH_VICTORY } VictoryBackdrop;
void victory_backdrop(uint8_t screen[][256][3], VictoryBackdrop backdrop);
enum { GRAVITY_HIGH_FRAMES = 286, GRAVITY_JUMP_FRAMES = 296, GRAVITY_PRESS_FRAMES = 363 };
unsigned gravity_strike_frames(const MeleeScene *scene);
bool draw_gravity_strike(uint8_t screen[][256][3], const ChaseTiles *coast, const LandingTiles *tiles,
                         const TextFont *font, const MeleeScene *s, unsigned tick);
unsigned sparring_ticks(unsigned pass, unsigned age);
bool draw_sparring(uint8_t screen[][256][3], unsigned pass, unsigned age);
#endif
