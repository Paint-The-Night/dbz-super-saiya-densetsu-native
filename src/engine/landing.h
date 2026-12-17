#ifndef ENGINE_LANDING_H
#define ENGINE_LANDING_H
#include "chase.h"
#include "impact.h"

typedef enum {
  EARTH_SEA_STAGE, EARTH_PLAIN_STAGE, NAMEK_SEA_STAGE, NAMEK_SHORE_STAGE,
  NAMEK_HILL_STAGE, NAMEK_ROCK_STAGE, LANDING_STAGES
} LandingStage;

LandingStage landing_stage(ImpactView view, unsigned page);

typedef struct {
  uint8_t debris[288][8][8], shadow[2][8][8];
} LandingTiles;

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

unsigned landing_duration(unsigned fighter);
bool load_landing_tiles(LandingTiles *tiles);
bool draw_landing(uint8_t screen[][256][3], const ChaseTiles *coast, const LandingTiles *tiles,
                 const TextFont *font, LandingStage stage, unsigned fighter,
                  unsigned damage, unsigned tick);
#endif
