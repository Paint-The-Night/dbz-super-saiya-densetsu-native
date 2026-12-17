#ifndef ENGINE_SPLASH_H
#define ENGINE_SPLASH_H
#include "chase.h"

enum { SPLASH_FRAMES = 193 };
typedef struct {
  uint8_t debris[288][8][8], falling[12][8][8], shadow[2][8][8];
} SplashTiles;

extern const uint16_t islandsWest[21][32], islandsEast[21][32];
extern const uint16_t horizonWest[32][32], horizonEast[32][32];
extern const uint16_t islandColors[32], coastalSkyColors[32], sprayColors[16];

bool load_splash_tiles(SplashTiles *tiles);
bool draw_splash(uint8_t screen[][256][3], const ChaseTiles *coast, const SplashTiles *tiles,
                 const TextFont *font, unsigned fighter, unsigned damage, unsigned tick);
#endif
