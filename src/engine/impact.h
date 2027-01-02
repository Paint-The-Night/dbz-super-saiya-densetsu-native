#ifndef DBZ_IMPACT_H
#define DBZ_IMPACT_H
#include "landscape.h"

typedef enum {
  KAI_PLANET, NAMEK_LAND, NAMEK_WATER, EARTH_LAND, EARTH_WATER,
  NAMEK_CLIFF, EARTH_CLIFF, IMPACT_VIEWS
} ImpactView;

/* One turn is 256 steps. A scale of 256 samples one pixel per pixel. */
extern const uint8_t flight_arc[128];
int flight_sine(unsigned angle);
typedef struct { int xx, xy, yx, yy; } FlightMatrix;
FlightMatrix flight_matrix(unsigned angle, uint16_t horizontal, uint16_t vertical);

typedef enum { ZOOM_PLANET, ZOOM_FIGHTER, ZOOM_IMPACT, ZOOM_CURVES } ZoomCurve;
enum { ZOOM_STAGES = 8 };
typedef struct { uint16_t threshold; uint8_t step; } ZoomStage;
extern const ZoomStage zoom_stages[ZOOM_CURVES][ZOOM_STAGES];
unsigned flight_scale(ZoomCurve curve, unsigned tick);

typedef enum { STRAIGHT_DOWN, SPIN_RIGHT, SPIN_LEFT } DiveMotion;
typedef struct { ImpactView view; DiveMotion motion; } ImpactScene;
typedef enum { EARTH_FIELD, NAMEK_FIELD, KAI_FIELD, NO_FIELD, NAMEK_INTERIOR } BattleField;
typedef enum { SEA_CELL = 1, LAND_CELL, ROCK_CELL } BattleSurface;
enum { IMPACT_FRAMES = 97, SURFACE_CELLS = 325 };
typedef struct { unsigned count; const char (*tiles)[8][9]; } ImpactSheet;
typedef struct { unsigned sheet, layout, palette; } ImpactArt;

extern const BattleField battleFields[MAP_COUNT];
/* The high bit of the environment at $02:E41B marks interior maps.
 * Building layouts occupy a separate range above the map table. */
uint8_t map_environment(unsigned map);
bool interior_map(unsigned map);
bool map_allows_flight(unsigned map, bool insideBuilding);
extern const BattleSurface battleSurfaces[SURFACE_CELLS];
extern const ImpactSheet impactSheets[3];
extern const ImpactArt impactArt[IMPACT_VIEWS];
extern const uint8_t impactLayouts[5][32][32];
extern const uint16_t impactColors[5][16];

extern const uint8_t attackPatterns[8][8], attackActions[9][4];
unsigned basic_action(BattleField field, BattleSurface surface, unsigned level,
                      unsigned rank, bool flying, unsigned sample);
BattleSurface battle_surface(const Terrain *map, WorldPoint position);
int flight_shadow_offset(BattleSurface surface);
/* View requested by the impact command itself. The defender skips this
 * command for actions 15 and 20. Check melee_has_landing before playback. */
ImpactScene impact_scene(BattleField field, BattleSurface surface, unsigned action, bool left);
#endif
