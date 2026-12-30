#ifndef ENGINE_RADAR_H
#define ENGINE_RADAR_H

#include "support.h"
#include "world.h"
#include "landscape.h"

enum { RADAR_LEVELS = 4, RADAR_TILES = 36, RADAR_SIGNALS = 7 };
typedef struct {
  WorldPoint player, entrance;
  unsigned map; /* Outdoor map, even when inside a building. */
  bool indoors, interior;
  unsigned roomLayout;
  uint8_t story, progress;
} RadarLocation;

typedef struct {
  WorldPoint points[RADAR_SIGNALS];
  unsigned count;
} RadarSignals;

typedef struct { uint8_t stars; WorldPoint position; } BallLocation;
typedef struct { int8_t x, y; uint8_t tile, flips; } RadarPiece;
extern const uint8_t radar_maps[MAP_COUNT], radar_radius[24];
extern const BallLocation radar_sites[7][4];
extern const RadarPiece radar_faces[2][64];
extern const uint16_t radar_colors[RADAR_LEVELS][14];

RadarSignals scan_radar(RadarLocation location, const SupportInventory *bag, unsigned zoom);
bool load_radar_tiles(uint8_t tiles[RADAR_TILES][8][8]);
void draw_radar(uint8_t screen[][256][3], RadarSignals signals, unsigned zoom,
                bool pressed, bool flash);
#endif
