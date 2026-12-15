#include "engine/movement.h"
#include <stdio.h>
#include <stdlib.h>

#define CHECK(expr) do { if(!(expr)) { fprintf(stderr, "line %d: %s\n", __LINE__, #expr); exit(1); } } while(0)

static void test_field(void) {
  static TerrainPage page;
  const uint8_t ids[4] = {0};
  Terrain map = {2,2,ids,&page};
  FieldObjects scene = {0};
  PlayerMotion player = {.position = {192,160}, .speed = {3,4}, .course = FACE_NONE};
  FollowCamera camera = {.position = {64,40}};
  CHECK(direction_pressed(true,true,true,true) == FACE_RIGHT);
  CHECK(direction_pressed(false,true,true,true) == FACE_LEFT);
  CHECK(direction_pressed(false,false,true,true) == FACE_DOWN);
  CHECK(direction_pressed(false,false,false,false) == FACE_NONE);

  page.collision[20][25] = WALK_BARRIER;
  FieldStep step = update_field(&player, &camera, &map, &scene, FACE_RIGHT, false);
  CHECK(step.ground.blocked && !step.followed && player.position.x == 192);
  player.flying = true;
  step = update_field(&player, &camera, &map, &scene, FACE_RIGHT, false);
  CHECK(step.moved && player.position.x == 195 && camera.position.x == 67);
  step = update_field(&player, &camera, &map, &scene, FACE_NONE, false);
  CHECK(step.moved && player.position.x == 198 && step.update == UPDATE_COLUMN);
  page.collision[20][25] = FLIGHT_BARRIER;
  step = update_field(&player, &camera, &map, &scene, FACE_NONE, false);
  CHECK(!step.moved && player.stopped && player.position.x == 198);
  step = update_field(&player, &camera, &map, &scene, FACE_LEFT, false);
  CHECK(step.moved && !player.stopped && player.position.x == 195);

  player.flying = false;
  scene.objects[0] = scene.walkers[0] = (WorldObject){
    .occupied = true, .position = {195,152}, .halfWidth = 8, .halfHeight = 8, .id = 7
  };
  scene.events[0] = (WalkerEvent){true, 42};
  step = update_field(&player, &camera, &map, &scene, FACE_UP, true);
  CHECK(step.walker && step.contact.target == 42 && !step.moved);
  scene.walkers[0].occupied = false;
  step = update_field(&player, &camera, &map, &scene, FACE_UP, true);
  CHECK(!step.walker && step.contact.target == 7 && !step.moved);

  MapExit gates[] = {{{192,160},{32,40},2,DOOR}, {{192,160},{40,32},3,EAST_EDGE}};
  CHECK(!find_exit((WorldPoint){184,160}, gates, 2));
  CHECK(find_exit((WorldPoint){200,160}, gates, 2) == gates);
  CHECK(find_exit((WorldPoint){201,160}, gates, 2) == gates + 1);
  Travel travel = {.map=22, .saved=7, .preserveSaved=true};
  take_exit(&travel, gates, 0x40);
  CHECK(travel.previous == 22 && travel.map == 11 && travel.saved == 7);
  CHECK(travel.arrival.x == 32 && travel.arrival.y == 40);
  CHECK(map_variant(12, 128) == 26 && map_variant(13, 64) == 27 && map_variant(15, 32) == 8);
}

int main(void) {
  test_field();
  TerrainPage pages[2];
  for(unsigned p = 0; p < 2; p++)
    for(unsigned y = 0; y < 32; y++)
      for(unsigned x = 0; x < 32; x++)
        pages[p].tiles[y][x] = 1 + p * 1024 + y * 32 + x;
  const uint8_t layout[] = {0,1,1,0,1,0};
  Terrain map = {3,2,layout,pages};
  CHECK(terrain_tile(&map,(WorldPoint){255,255}) == 1024);
  CHECK(terrain_tile(&map,(WorldPoint){256,255}) == 2017);
  CHECK(!terrain_tile(&map,(WorldPoint){768,0}));
  CHECK(!terrain_tile(&map,(WorldPoint){0,65535}));
  WorldPoint camera = terrain_camera(&map,(WorldPoint){100,120});
  CHECK(!camera.x && !camera.y);
  camera = terrain_camera(&map,(WorldPoint){647,383});
  CHECK(camera.x == 511 && camera.y == 255);
  camera = terrain_camera(&map,(WorldPoint){648,384});
  CHECK(camera.x == 504 && camera.y == 248);

  TerrainRow row;
  terrain_row(&map,(WorldPoint){252,23},true,&row);
  CHECK(row.count == 3);
  CHECK(row.runs[0].destination == 63 && row.runs[0].count == 1);
  CHECK(row.runs[1].destination == 1056 && row.runs[1].count == 32);
  CHECK(row.runs[2].destination == 32 && row.runs[2].count == 1);
  CHECK(row.tiles[0] == 64 && row.tiles[1] == 1057 && row.tiles[33] == 1057);
  terrain_row(&map,(WorldPoint){4,16},false,&row);
  CHECK(row.count == 2 && row.runs[0].count == 32 && row.runs[1].first == 32);
  CHECK(row.tiles[0] == 1 && row.tiles[33] == 1026);
  terrain_row(&map,(WorldPoint){0,0},true,&row);
  for(unsigned i = 0; i < ROW_TILES; i++) CHECK(!row.tiles[i]);

  WorldPoint first = terrain_column_start((WorldPoint){11, 15}, 0);
  WorldPoint last = terrain_column_start((WorldPoint){12, 15}, INITIAL_COLUMNS - 1);
  CHECK(first.x == 8 && first.y == 8 && last.x == 280 && last.y == 16);
  TerrainColumn col;
  terrain_column(&map,(WorldPoint){512,248},&col);
  CHECK(col.destination == 0 && col.tiles[31] == 2017 && col.tiles[0] == 1);

  TerrainArt art = {0};
  art.colors[2][3] = 31;
  art.colors[2][4] = 31 * 32;
  art.pixels[9][7][0] = 3;
  art.pixels[9][0][0] = 4;
  pages[0].tiles[0][0] = 0xc809;
  pages[0].tiles[0][1] = 0x0809;
  uint8_t rgb[7] = {0,0,0,0,0,0,123};
  terrain_scanline(&map, &art, (WorldPoint){7,0}, 2, rgb);
  CHECK(rgb[0] == 255 && !rgb[1] && !rgb[2]);
  CHECK(!rgb[3] && rgb[4] == 255 && !rgb[5] && rgb[6] == 123);
}
