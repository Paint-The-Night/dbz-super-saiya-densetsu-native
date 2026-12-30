#include "radar.h"
#include "graphics.h"
#include "radar_art.inc"

const uint8_t radar_maps[MAP_COUNT] = {
  1,0,1,0,0,0,0,0, 0,2,3,4,4,4,0,4,
  5,6,0,4,0,0,0,0, 0,0,4,4,0,0,0,0,
  4,4,4,4,4,4,4,4, 4,4,4,4,4,4,4,4
};

const BallLocation radar_sites[7][4] = {
  [1] = {{4,{616,616}}},
  [2] = {{2,{2432,584}}, {6,{560,2196}}, {1,{904,320}}},
  [3] = {{6,{1408,384}}},
  [4] = {{1,{896,544}}, {4,{1152,1920}}},
  [5] = {{1,{1920,896}}},
  [6] = {{2,{256,1280}}}
};

const uint8_t radar_radius[24] = {
  27,27,27,27,27,26,26,26,25,25,25,24,24,23,22,22,21,20,19,18,17,16,14,13
};

static bool carrying(const SupportInventory *bag, unsigned stars) {
  for(unsigned i = 0; i < bag->count; i++)
    if(bag->cards[i].type == CARD_ONE_STAR+stars-1) return true;
  return false;
}

/* $1A:F2D5 complements a negative distance before shifting it. A target
 * one pixel west therefore rounds toward the center, just like one east. */
static void plot(RadarSignals *signals, WorldPoint center, WorldPoint target, unsigned zoom) {
  int dx = (int)target.x-center.x, dy = (int)target.y-center.y;
  unsigned x = (dx < 0 ? ~dx : dx) >> (4+zoom);
  unsigned y = (dy < 0 ? ~dy : dy) >> (4+zoom);
  if(y >= 24 || x+3 >= radar_radius[y]) return;
  signals->points[signals->count++] = (WorldPoint){dx < 0 ? 128-x : 128+x,
                                                   dy < 0 ? 128-y : 128+y};
}

RadarSignals scan_radar(RadarLocation at, const SupportInventory *bag, unsigned zoom) {
  RadarSignals signals = {0};
  if(at.map >= MAP_COUNT || !bag || bag->count > SUPPORT_CAPACITY || zoom >= RADAR_LEVELS)
    return signals;
  /* These rooms fill only the local list. The scan selects the outdoor
   * list unless the seventh local slot is populated. */
  if(at.indoors && (at.roomLayout == 51 || at.roomLayout == 52)) return signals;
  bool outside = !at.indoors && !at.interior;
  WorldPoint center = outside || (at.map == 10 && !at.indoors) ? at.player : at.entrance;
  /* The one-star ball moves during the Ginyu events. Map 17 can show
   * the entrance and the distant signal at the same time. */
  if(at.map == 16 || at.map == 17) {
    bool moved = at.story & 0x40;
    if(at.map == 17) {
      if(at.story & 4) plot(&signals,center,at.entrance,zoom);
      else if(moved) {
        plot(&signals,at.player,(WorldPoint){352,1456},zoom);
        plot(&signals,at.player,at.player,zoom);
      } else plot(&signals,center,(WorldPoint){1920,896},zoom);
    } else {
      plot(&signals,center,moved ? (WorldPoint){1840,688} : (WorldPoint){1920,896},zoom);
      if(moved && (at.indoors || carrying(bag,1))) plot(&signals,center,center,zoom);
    }
    return signals;
  }
  const BallLocation *sites = radar_sites[radar_maps[at.map]];
  for(unsigned i = 0; sites[i].stars; i++) {
    if(i == 2 && (at.progress & 2)) continue;
    WorldPoint target = carrying(bag,sites[i].stars) ? center : sites[i].position;
    plot(&signals,center,target,zoom);
  }
  return signals;
}

bool load_radar_tiles(uint8_t tiles[RADAR_TILES][8][8]) {
  return load_strips(tiles,RADAR_TILES,16,radar_pixels,6);
}

static void draw_piece(uint8_t screen[][256][3], const uint16_t *colors,
                       uint8_t tile[8][8], int x, int y, unsigned flips) {
  for(int row = 0; row < 8; row++)
    for(int col = 0; col < 8; col++) {
      unsigned ink = tile[flips&128 ? 7-row : row][flips&64 ? 7-col : col];
      if(ink && ink < 14) color_pixel(screen[y+row][x+col],colors[ink]);
    }
}

void draw_radar(uint8_t screen[][256][3], RadarSignals signals, unsigned zoom,
                bool pressed, bool flash) {
  uint8_t tiles[RADAR_TILES][8][8];
  if(zoom >= RADAR_LEVELS || signals.count > RADAR_SIGNALS || !load_radar_tiles(tiles)) return;
  const uint16_t *colors = radar_colors[zoom];
  /* First sprite wins where the pressed button overlaps its stem. */
  for(unsigned i = 64; i-- > 0;) {
    RadarPiece piece = radar_faces[pressed][i];
    draw_piece(screen,colors,tiles[piece.tile],128+piece.x,128+piece.y,piece.flips);
  }
  if(flash) for(unsigned i = 0; i < signals.count; i++) {
    WorldPoint p = signals.points[i];
    if(p.x < 4 || p.x > 252 || p.y < 4 || p.y > 236) continue;
    draw_piece(screen,colors,tiles[34],p.x-4,p.y-4,0);
  }
  draw_piece(screen,colors,tiles[35],124,124,0);
}
