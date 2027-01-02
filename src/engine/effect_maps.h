#ifndef DBZ_EFFECT_MAPS_H
#define DBZ_EFFECT_MAPS_H
#include "actors.h"
#include <stdbool.h>
#include <stdint.h>

/* The sprite directory is separate from background effect IDs. */
enum { ENERGY_BALL_SIZES = 7, CLOUD_FIRST = 0x1d, PUFF_FIRST = 0x20, EFFECT_POSES = 40 };
extern const ActorPose effectPoses[EFFECT_POSES];

enum { EFFECT_COLUMNS = 32, EFFECT_ROWS = 23, FIRST_EFFECT_MAP = 0x30, LAST_EFFECT_MAP = 0x64 };
typedef struct {
  uint8_t left, count;
  uint16_t tiles[EFFECT_COLUMNS];
} BattleEffectRow;

typedef struct {
  uint8_t top, height;
  const BattleEffectRow *rows;
  bool compressed;
} BattleEffectMap;

typedef enum {
  FX_CLIFF, FX_SPRAY, FX_RUSH, FX_ROCKS, FX_RADIAL, FX_SWIRLS,
  FX_DIAGONAL, FX_FLIGHT, FX_STREAKS, FX_ENERGY, FX_ORBS, FX_SHARDS,
  FX_TRAINING, FX_BEAM, FX_SPIRAL, FX_IMPACT, FX_LIGHTNING, FX_APPROACH,
  FX_EXPLOSION, FX_APE_BODY, FX_APE_ARM, FX_SMOKE, FX_FRAGMENTS, FX_APE_FACE,
  FX_APE_FACE_ALT, FX_APE_BODY_ALT, FX_APE_ARM_ALT,
  FX_SHEET_COUNT
} EffectSheet;

enum { EFFECT_COUNT = 0x9c, MAX_EFFECT_TILES = 441, KAMEHAMEHA_RELEASE = 0x30 };
enum { BEAM_TILES = 246 };
extern const char beamTiles[BEAM_TILES][8][9];
typedef struct {
  const char (*tiles)[8][9];
  unsigned count, planes;
} EffectArt;
EffectSheet effect_sheet(unsigned id);
/* Sheets owned by other scene loaders return NULL here. */
const EffectArt *effect_art(EffectSheet sheet);
/* Resolve the starting effect ID to the map visible at a zero-based tick. */
unsigned battle_effect_frame(unsigned id, unsigned tick);
/* Draw one isolated layer on transparent ink 0, before palette lookup. */
bool battle_effect_scanline(uint8_t ink[256], unsigned id, unsigned y);

/* Flight heads are right-aligned tile rows. Trails are stored as
 * vertical columns in the order in which the scrolling layer needs them. */
enum { NARROW_SHOT = 0x10, WIDE_SHOT = 0x11, ROUND_SHOT = 0x13, FLIGHT_PATTERNS = 12 };
typedef struct {
  unsigned top, width, height;
  const uint16_t *head;
  unsigned trailHeight, period;
  const uint16_t *trail;
} FlightPattern;
const FlightPattern *flight_pattern(unsigned id, bool alternateTrail);
const BattleEffectMap *stationary_beam(bool large);
extern const uint16_t flightTip[6][4];
void vertical_beam_map(uint16_t page[32][32], bool upward);
/* Age zero is the first scroll update after uploading the page. */
bool vertical_beam_scroll(bool upward, unsigned age, int *scroll);

const BattleEffectMap *battle_effect_map(unsigned id);
/* Cells outside each run survive. A zero inside a run explicitly clears a tile. */
bool apply_battle_effect(uint16_t screen[EFFECT_ROWS][EFFECT_COLUMNS], unsigned id);
#endif
