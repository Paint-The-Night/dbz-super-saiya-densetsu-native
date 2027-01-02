#include "impact.h"
#include "impact_art.inc"

const uint8_t flight_arc[128] = {
  0, 6, 13, 19, 25, 31, 37, 44, 50, 56, 62, 68, 74, 80, 86, 92,
  98, 103, 109, 115, 120, 126, 131, 136, 142, 147, 152, 157, 162, 167, 171, 176,
  180, 185, 189, 193, 197, 201, 205, 208, 212, 215, 219, 222, 225, 228, 231, 233,
  236, 238, 240, 242, 244, 246, 247, 249, 250, 251, 252, 253, 254, 254, 255, 255,
  255, 255, 255, 254, 254, 253, 252, 251, 250, 249, 247, 246, 244, 242, 240, 238,
  236, 233, 231, 228, 225, 222, 219, 215, 212, 208, 205, 201, 197, 193, 189, 185,
  180, 176, 171, 167, 162, 157, 152, 147, 142, 136, 131, 126, 120, 115, 109, 103,
  98, 92, 86, 80, 74, 68, 62, 56, 50, 44, 37, 31, 25, 19, 13, 6,
};

/* Sprite paths use the raw eight-bit samples, even at the peaks. */
int flight_sine(unsigned angle) {
  int value = flight_arc[angle%128];
  return angle&128 ? -value : value;
}

/* $04:80A9 bypasses multiplication at the two peaks because 256
 * does not fit in the sample table. Truncate towards zero. */
static int scaled_sine(unsigned angle, uint16_t scale) {
  if(angle%128 == 64) return angle&128 ? -(int)scale : (int)scale;
  return flight_sine(angle)*scale/256;
}

FlightMatrix flight_matrix(unsigned angle, uint16_t horizontal, uint16_t vertical) {
  return (FlightMatrix){
     scaled_sine(angle+64,horizontal), scaled_sine(angle,horizontal),
    -scaled_sine(angle,vertical),      scaled_sine(angle+64,vertical)
  };
}

/* $04:8C50. On the frame that reaches the threshold the old step
 * still applies. The next frame uses the new step. */
const ZoomStage zoom_stages[ZOOM_CURVES][ZOOM_STAGES] = {
  [ZOOM_PLANET] = {{320,6},{240,8},{176,10},{96,12},{0,16}},
  [ZOOM_FIGHTER] = {{320,16},{272,8},{256,4},{240,2},{192,4},{160,8},{128,16},{0,24}},
  [ZOOM_IMPACT] = {{192,4},{160,6},{128,8},{64,12},{0,16}}
};

unsigned flight_scale(ZoomCurve curve, unsigned tick) {
  if((unsigned)curve >= ZOOM_CURVES) return 0;
  unsigned scale = curve == ZOOM_IMPACT ? 256 : 1024;
  unsigned hold = curve == ZOOM_IMPACT ? 17 : 1;
  if(tick <= hold) return scale;
  unsigned remaining = tick-hold;
  for(unsigned i = 0; i < ZOOM_STAGES; i++) {
    ZoomStage stage = zoom_stages[curve][i];
    if(!stage.step) break;
    unsigned frames = scale > stage.threshold ? (scale-stage.threshold+stage.step-1)/stage.step+1 : 1;
    if(frames > remaining) frames = remaining;
    if(frames*stage.step >= scale) return 0;
    scale -= frames*stage.step;
    remaining -= frames;
    if(!remaining) return scale;
  }
  return 0;
}

const ImpactSheet impactSheets[3] = {
  {36,planetTiles}, {189,coastTiles}, {135,cliffTiles}
};

const ImpactArt impactArt[IMPACT_VIEWS] = {
  [KAI_PLANET] = {0,0,0},
  [NAMEK_LAND] = {1,1,1},
  [NAMEK_WATER] = {1,2,1},
  [EARTH_LAND] = {1,1,2},
  [EARTH_WATER] = {1,2,2},
  [NAMEK_CLIFF] = {2,3,3},
  [EARTH_CLIFF] = {2,4,4}
};

const BattleField battleFields[MAP_COUNT] = {
  EARTH_FIELD, KAI_FIELD, NO_FIELD, NO_FIELD, NO_FIELD, EARTH_FIELD,
  NO_FIELD, KAI_FIELD, NAMEK_INTERIOR, NAMEK_FIELD, NAMEK_INTERIOR, NAMEK_FIELD,
  NAMEK_INTERIOR, NAMEK_INTERIOR, NAMEK_INTERIOR, NAMEK_INTERIOR, NAMEK_FIELD, NAMEK_INTERIOR,
  NAMEK_FIELD, NAMEK_INTERIOR, KAI_FIELD, NO_FIELD, NAMEK_FIELD, NAMEK_FIELD,
  NAMEK_FIELD, NAMEK_FIELD, NAMEK_INTERIOR, NAMEK_INTERIOR, NAMEK_INTERIOR, NAMEK_INTERIOR,
  NAMEK_INTERIOR, NAMEK_INTERIOR, NAMEK_INTERIOR, NAMEK_INTERIOR, NO_FIELD, NAMEK_INTERIOR,
  NAMEK_INTERIOR, NAMEK_INTERIOR, NAMEK_INTERIOR, NAMEK_INTERIOR, NAMEK_INTERIOR, NAMEK_INTERIOR,
  NAMEK_INTERIOR, NAMEK_INTERIOR, NAMEK_INTERIOR, NAMEK_INTERIOR, NAMEK_INTERIOR, EARTH_FIELD,
};

uint8_t map_environment(unsigned map) {
  static const uint8_t codes[] = {
    [EARTH_FIELD]=0, [NAMEK_FIELD]=1, [KAI_FIELD]=2, [NO_FIELD]=0x80, [NAMEK_INTERIOR]=0x81
  };
  return map < MAP_COUNT ? codes[battleFields[map]] : codes[NO_FIELD];
}

bool interior_map(unsigned map) {
  return map < MAP_COUNT && (battleFields[map] == NO_FIELD || battleFields[map] == NAMEK_INTERIOR);
}

/* $00:982C omits Fly on interior maps, on Kai's planet and in rooms. */
bool map_allows_flight(unsigned map, bool insideBuilding) {
  return !insideBuilding && map < MAP_COUNT &&
         (battleFields[map] == EARTH_FIELD || battleFields[map] == NAMEK_FIELD);
}

const BattleSurface battleSurfaces[SURFACE_CELLS] = {
  LAND_CELL, LAND_CELL, LAND_CELL, LAND_CELL, ROCK_CELL, ROCK_CELL, ROCK_CELL, LAND_CELL,
  LAND_CELL, ROCK_CELL, LAND_CELL, ROCK_CELL, LAND_CELL, ROCK_CELL, ROCK_CELL, ROCK_CELL,
  LAND_CELL, LAND_CELL, LAND_CELL, LAND_CELL, LAND_CELL, LAND_CELL, LAND_CELL, LAND_CELL,
  LAND_CELL, LAND_CELL, LAND_CELL, LAND_CELL, LAND_CELL, LAND_CELL, LAND_CELL, LAND_CELL,
  ROCK_CELL, LAND_CELL, ROCK_CELL, ROCK_CELL, ROCK_CELL, ROCK_CELL, ROCK_CELL, LAND_CELL,
  LAND_CELL, LAND_CELL, LAND_CELL, LAND_CELL, LAND_CELL, ROCK_CELL, LAND_CELL, LAND_CELL,
  LAND_CELL, ROCK_CELL, ROCK_CELL, LAND_CELL, ROCK_CELL, ROCK_CELL, ROCK_CELL, ROCK_CELL,
  ROCK_CELL, ROCK_CELL, ROCK_CELL, ROCK_CELL, ROCK_CELL, ROCK_CELL, ROCK_CELL, ROCK_CELL,
  LAND_CELL, ROCK_CELL, LAND_CELL, ROCK_CELL, ROCK_CELL, ROCK_CELL, ROCK_CELL, ROCK_CELL,
  LAND_CELL, LAND_CELL, ROCK_CELL, ROCK_CELL, ROCK_CELL, ROCK_CELL, ROCK_CELL, ROCK_CELL,
  ROCK_CELL, ROCK_CELL, ROCK_CELL, ROCK_CELL, ROCK_CELL, ROCK_CELL, ROCK_CELL, ROCK_CELL,
  ROCK_CELL, ROCK_CELL, ROCK_CELL, ROCK_CELL, ROCK_CELL, LAND_CELL, ROCK_CELL, LAND_CELL,
  ROCK_CELL, ROCK_CELL, LAND_CELL, ROCK_CELL, ROCK_CELL, ROCK_CELL, LAND_CELL, ROCK_CELL,
  ROCK_CELL, ROCK_CELL, ROCK_CELL, ROCK_CELL, LAND_CELL, LAND_CELL, LAND_CELL, LAND_CELL,
  ROCK_CELL, ROCK_CELL, LAND_CELL, ROCK_CELL, SEA_CELL, SEA_CELL, SEA_CELL, SEA_CELL,
  LAND_CELL, LAND_CELL, LAND_CELL, LAND_CELL, LAND_CELL, LAND_CELL, LAND_CELL, SEA_CELL,
  SEA_CELL, SEA_CELL, SEA_CELL, LAND_CELL, SEA_CELL, SEA_CELL, SEA_CELL, LAND_CELL,
  SEA_CELL, LAND_CELL, SEA_CELL, LAND_CELL, SEA_CELL, LAND_CELL, SEA_CELL, LAND_CELL,
  SEA_CELL, SEA_CELL, SEA_CELL, SEA_CELL, SEA_CELL, LAND_CELL, SEA_CELL, SEA_CELL,
  SEA_CELL, LAND_CELL, LAND_CELL, LAND_CELL, SEA_CELL, ROCK_CELL, SEA_CELL, LAND_CELL,
  SEA_CELL, ROCK_CELL, SEA_CELL, LAND_CELL, SEA_CELL, ROCK_CELL, SEA_CELL, LAND_CELL,
  SEA_CELL, LAND_CELL, SEA_CELL, ROCK_CELL, SEA_CELL, ROCK_CELL, SEA_CELL, ROCK_CELL,
  SEA_CELL, ROCK_CELL, SEA_CELL, ROCK_CELL, LAND_CELL, LAND_CELL, LAND_CELL, LAND_CELL,
  LAND_CELL, LAND_CELL, LAND_CELL, LAND_CELL, ROCK_CELL, ROCK_CELL, LAND_CELL, LAND_CELL,
  ROCK_CELL, ROCK_CELL, ROCK_CELL, LAND_CELL, LAND_CELL, ROCK_CELL, ROCK_CELL, ROCK_CELL,
  ROCK_CELL, ROCK_CELL, LAND_CELL, LAND_CELL, ROCK_CELL, ROCK_CELL, LAND_CELL, LAND_CELL,
  LAND_CELL, LAND_CELL, LAND_CELL, LAND_CELL, LAND_CELL, LAND_CELL, ROCK_CELL, SEA_CELL,
  SEA_CELL, SEA_CELL, SEA_CELL, LAND_CELL, LAND_CELL, LAND_CELL, LAND_CELL, LAND_CELL,
  LAND_CELL, LAND_CELL, ROCK_CELL, ROCK_CELL, ROCK_CELL, ROCK_CELL, ROCK_CELL, ROCK_CELL,
  ROCK_CELL, ROCK_CELL, ROCK_CELL, LAND_CELL, ROCK_CELL, ROCK_CELL, LAND_CELL, ROCK_CELL,
  ROCK_CELL, ROCK_CELL, LAND_CELL, LAND_CELL, ROCK_CELL, ROCK_CELL, ROCK_CELL, ROCK_CELL,
  ROCK_CELL, ROCK_CELL, ROCK_CELL, ROCK_CELL, ROCK_CELL, ROCK_CELL, ROCK_CELL, ROCK_CELL,
  ROCK_CELL, ROCK_CELL, ROCK_CELL, LAND_CELL, LAND_CELL, LAND_CELL, ROCK_CELL, LAND_CELL,
  ROCK_CELL, ROCK_CELL, ROCK_CELL, ROCK_CELL, ROCK_CELL, ROCK_CELL, ROCK_CELL, ROCK_CELL,
  ROCK_CELL, ROCK_CELL, LAND_CELL, LAND_CELL, ROCK_CELL, ROCK_CELL, ROCK_CELL, LAND_CELL,
  ROCK_CELL, LAND_CELL, LAND_CELL, ROCK_CELL, ROCK_CELL, LAND_CELL, ROCK_CELL, ROCK_CELL,
  ROCK_CELL, ROCK_CELL, ROCK_CELL, LAND_CELL, LAND_CELL, LAND_CELL, LAND_CELL, LAND_CELL,
  LAND_CELL, LAND_CELL, LAND_CELL, LAND_CELL, LAND_CELL, ROCK_CELL, SEA_CELL, SEA_CELL,
  SEA_CELL, SEA_CELL, SEA_CELL, LAND_CELL, LAND_CELL, SEA_CELL, SEA_CELL, SEA_CELL,
  LAND_CELL, LAND_CELL, SEA_CELL, SEA_CELL, LAND_CELL, SEA_CELL, SEA_CELL, SEA_CELL,
  LAND_CELL, LAND_CELL, LAND_CELL, LAND_CELL, LAND_CELL,
};

/* Each row covers six levels. Column zero is the high-rank entry
 * shared with the preceding row in the cartridge lookup. */
const uint8_t attackPatterns[8][8] = {
  {1,0,0,0,1,1,2,2}, {3,0,0,1,1,2,2,3},
  {3,0,1,1,2,2,3,3}, {4,0,1,2,7,3,3,4},
  {4,1,2,2,7,3,4,4}, {5,1,2,7,3,4,4,5},
  {5,2,7,3,7,4,5,5}, {6,2,3,7,4,5,5,6}
};

/* Airborne pair, grounded pair. King Kai's planet uses the last row. */
const uint8_t attackActions[9][4] = {
  {0,1,5,4}, {3,3,7,7}, {14,14,7,15}, {2,2,6,15}, {9,9,6,10},
  {13,13,8,10}, {11,11,12,12}, {2,3,6,7}, {5,5,7,8}
};

unsigned basic_action(BattleField field, BattleSurface surface, unsigned level,
                      unsigned rank, bool flying, unsigned sample) {
  if(field == KAI_FIELD) return attackActions[8][sample%4];
  if(!rank || rank > 8 || !level) return 0;
  unsigned row = level > 48 ? 7 : (level-1)/6;
  /* $05:AF89 merges the rank with the row offset. Rank eight
   * selects column zero of the odd row in each pair. */
  if(rank == 8) row |= 1;
  unsigned pattern = attackPatterns[row][rank%8];
  unsigned choice = 0;
  if(surface != SEA_CELL) choice = (flying ? 0 : 2) + (sample%256 >= 128);
  unsigned action = attackActions[pattern][choice];
  if(action == 13 && surface == SEA_CELL) return 11;
  if((field == NO_FIELD || field == NAMEK_INTERIOR) && (action == 5 || action == 8))
    return attackActions[pattern][choice+1];
  return action;
}

BattleSurface battle_surface(const Terrain *map, WorldPoint position) {
  unsigned x = position.x/256, y = position.y/256;
  if(map->indoors || x >= map->width || y >= map->height) return LAND_CELL;
  unsigned page = map->layout[y*map->width+x];
  /* Battles use the upper left landscape cell in each 32-pixel square. */
  unsigned cell = map_pages[page_sources[page]][(position.y%256)/32*2][(position.x%256)/32*2];
  return cell < SURFACE_CELLS ? battleSurfaces[cell] : LAND_CELL;
}

/* $01:842E samples the same cell as the battle backdrop. The
 * shadow is anchored eight pixels below the player over water. */
int flight_shadow_offset(BattleSurface surface) {
  switch(surface) {
    case SEA_CELL: return 8;
    case LAND_CELL: return 0;
    case ROCK_CELL: return -4;
  }
  return 0;
}

ImpactScene impact_scene(BattleField field, BattleSurface surface, unsigned action, bool left) {
  ImpactScene none = {IMPACT_VIEWS,STRAIGHT_DOWN};
  if(field != EARTH_FIELD && field != NAMEK_FIELD && field != KAI_FIELD) return none;
  switch(action) {
    case 3: case 8: {
      ImpactView view = KAI_PLANET;
      if(field == EARTH_FIELD) view = surface == SEA_CELL ? EARTH_WATER : EARTH_LAND;
      if(field == NAMEK_FIELD) view = surface == SEA_CELL ? NAMEK_WATER : NAMEK_LAND;
      return (ImpactScene){view,left ? SPIN_LEFT : SPIN_RIGHT};
    }
    case 1: case 4: case 6: case 10: case 12: case 13: case 15: case 20:
      return (ImpactScene){field == NAMEK_FIELD ? NAMEK_CLIFF : EARTH_CLIFF,STRAIGHT_DOWN};
    default: return none;
  }
}
