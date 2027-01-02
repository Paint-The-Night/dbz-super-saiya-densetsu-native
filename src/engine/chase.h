#ifndef ENGINE_CHASE_H
#define ENGINE_CHASE_H
#include "dialogue.h"
#include "text.h"

enum { CHASE_FRAMES = 3543, CHASE_PATTERNS = 28, CHASE_POSES = 6 };
typedef struct {
  uint8_t patterns[CHASE_PATTERNS], bob[128];
  uint16_t panel[6][14];
  SpritePart parts[CHASE_POSES][16];
  unsigned counts[CHASE_POSES];
  bool large[CHASE_POSES];
} ChaseArt;

extern const ChaseArt dodoria_chase;

typedef struct {
  unsigned frame;
  WorldPoint player, opponent;
  uint8_t shotX, shotY, pattern, age, hits, brightness;
  uint8_t sounds[2];
  uint16_t nearScroll, farScroll;
  TextPage panel;
} Chase;

void begin_chase(Chase *race);
/* One frame, including entry and exit fades. Held buttons use Button indices.
 * Supply an empty sprite frame for drawing, or NULL for simulation alone. */
bool tick_chase(Chase *race, const ChaseArt *art, RandomStreams *rng, unsigned held,
                ActorFrame *sprites);

/* The original indexes the party by damage when checking for an exemption.
 * A host with extra saved fields can supply their values for that lookup. */
typedef bool (*ChaseExemption)(const Hero *heroes, unsigned damage, void *context);
bool finish_chase(const Chase *race, DialogueState *view, uint8_t flags[32],
                  ChaseExemption exempt, void *context);

typedef struct {
  uint8_t shore[256][8][8], sky[243][8][8];
  uint8_t flyers[31][8][8], blasts[92][8][8];
} ChaseTiles;

extern const uint16_t shoreLeft[21][32], shoreRight[21][32];
extern const uint16_t upperSky[32][32], skyLeft[32][32], skyRight[32][32];
extern const uint16_t shoreColors[32], skyColors[32], flyerColors[32];
bool load_chase_tiles(ChaseTiles *tiles);
unsigned landscape_ink(const uint8_t tiles[][8][8], unsigned cell, unsigned x, unsigned y);
unsigned chase_color(const ChaseTiles *tiles, const Chase *race, unsigned x, unsigned y);

typedef struct {
  uint8_t guards[201][8][8], pod[109][8][8];
} VillageTiles;

extern const uint16_t villageSky[22][32], villageColors[64], podColors[16];
/* The village and Ginyu Force share a background sheet. */
typedef struct { uint8_t x,y,count; uint16_t cells[10]; } SceneStrip;
typedef struct { uint8_t x,y; const SpritePart *parts; unsigned count; } ForceMember;
enum { FORCE_TILES = 105, FORCE_ROWS = 23, VILLAGE_ROWS = 14 };
extern const SceneStrip forceRows[FORCE_ROWS], villageRows[VILLAGE_ROWS];
extern const ForceMember forceMembers[3];
extern const uint16_t forceFrontColors[48], forceBackColors[32];
bool load_force_tiles(uint8_t tiles[][8][8]);
bool draw_force_scene(uint8_t screen[][256][3], unsigned elapsed);
bool load_village_tiles(VillageTiles *tiles);
enum { POD_UPPER = 61, POD_PIECES = 113 };
extern const SpritePart friezaPod[POD_PIECES];
bool draw_village_scene(uint8_t screen[][256][3], unsigned clock);
#endif
