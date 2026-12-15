#include "engine/terrain.h"
#include <stdio.h>
#include <stdlib.h>

#define CHECK(expr) do { if(!(expr)) { fprintf(stderr, "line %d: %s\n", __LINE__, #expr); exit(1); } } while(0)

int main(void) {
  TerrainPage pages[2];
  for(unsigned p = 0; p < 2; p++)
    for(unsigned y = 0; y < 32; y++)
      for(unsigned x = 0; x < 32; x++)
        pages[p].tiles[y][x] = 1 + p * 1024 + y * 32 + x;
  const uint8_t layout[] = {0,1,1,0,1,0};
  Terrain map = {3,2,layout,pages};
  CHECK(terrain_tile(&map,(MapPoint){255,255}) == 1024);
  CHECK(terrain_tile(&map,(MapPoint){256,255}) == 2017);
  CHECK(!terrain_tile(&map,(MapPoint){768,0}));
  CHECK(!terrain_tile(&map,(MapPoint){0,65535}));
  MapPoint camera = terrain_camera(&map,(MapPoint){100,120});
  CHECK(!camera.x && !camera.y);
  camera = terrain_camera(&map,(MapPoint){647,383});
  CHECK(camera.x == 511 && camera.y == 255);
  camera = terrain_camera(&map,(MapPoint){648,384});
  CHECK(camera.x == 504 && camera.y == 248);

  TerrainRow row;
  terrain_row(&map,(MapPoint){252,23},true,&row);
  CHECK(row.count == 3);
  CHECK(row.runs[0].destination == 63 && row.runs[0].count == 1);
  CHECK(row.runs[1].destination == 1056 && row.runs[1].count == 32);
  CHECK(row.runs[2].destination == 32 && row.runs[2].count == 1);
  CHECK(row.tiles[0] == 64 && row.tiles[1] == 1057 && row.tiles[33] == 1057);
  terrain_row(&map,(MapPoint){4,16},false,&row);
  CHECK(row.count == 2 && row.runs[0].count == 32 && row.runs[1].first == 32);
  CHECK(row.tiles[0] == 1 && row.tiles[33] == 1026);
  terrain_row(&map,(MapPoint){0,0},true,&row);
  for(unsigned i = 0; i < ROW_TILES; i++) CHECK(!row.tiles[i]);

  MapPoint first = terrain_column_start((MapPoint){11, 15}, 0);
  MapPoint last = terrain_column_start((MapPoint){12, 15}, INITIAL_COLUMNS - 1);
  CHECK(first.x == 8 && first.y == 8 && last.x == 280 && last.y == 16);
  TerrainColumn col;
  terrain_column(&map,(MapPoint){512,248},&col);
  CHECK(col.destination == 0 && col.tiles[31] == 2017 && col.tiles[0] == 1);

  TerrainArt art = {0};
  art.colors[2][3] = 31;
  art.colors[2][4] = 31 * 32;
  art.pixels[9][7][0] = 3;
  art.pixels[9][0][0] = 4;
  pages[0].tiles[0][0] = 0xc809;
  pages[0].tiles[0][1] = 0x0809;
  uint8_t rgb[7] = {0,0,0,0,0,0,123};
  terrain_scanline(&map, &art, (MapPoint){7,0}, 2, rgb);
  CHECK(rgb[0] == 255 && !rgb[1] && !rgb[2]);
  CHECK(!rgb[3] && rgb[4] == 255 && !rgb[5] && rgb[6] == 123);
}
