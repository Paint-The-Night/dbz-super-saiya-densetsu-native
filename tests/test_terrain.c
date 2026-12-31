#include "engine/travel.h"
#include "engine/flight.h"
#include "engine/cast.h"
#include "engine/residents.h"
#include <stdio.h>
#include <stdlib.h>

#define CHECK(expr) do { if(!(expr)) { fprintf(stderr, "line %d: %s\n", __LINE__, #expr); exit(1); } } while(0)

static void test_field(void) {
  static TerrainPage page;
  const uint8_t ids[4] = {0};
  Terrain map = {2,2,ids,&page,false};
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

static void test_room(void) {
  static TerrainPage page;
  const uint8_t layout[] = {0};
  Terrain room = {1,1,layout,&page,true};
  FieldState state;
  CHECK(start_field(&state, &room, (WorldPoint){128,168}, FACE_RIGHT));
  CHECK(!start_field(&state, &room, (WorldPoint){256,168}, FACE_RIGHT));
  CHECK(!state.camera.position.x && !state.camera.position.y);
  FieldObjects objects = {0};
  EncounterZone zone = {0};
  state.clock.pressure = 15;
  page.collision[21][17] = 0x43;
  FieldResult result = tick_field(&state, &room, &objects, (FieldInput){.direction=FACE_RIGHT},
                                  &zone, 0);
  CHECK(result.step.ground.blocked && !result.step.moved && state.player.position.x == 128);
  CHECK(result.step.contact.kind == CONTACT_EVENT && result.step.contact.target == 0x45);
  CHECK(result.encounter == NO_ENCOUNTER && state.clock.countdown == 59);
  page.collision[21][17] = 0x41;
  CHECK(check_ground(&room, &state.player, false).blocked);
  CHECK(!check_ground(&room, &state.player, false).event);
  CHECK(!check_ground(&room, &state.player, true).blocked);
  page.collision[21][17] = 0x40;
  room.indoors = false;
  CHECK(!check_ground(&room, &state.player, false).event);
}

static void test_flight(void) {
  FieldState state = {
    .player = {.position = {192,256}, .speed = {1,1}, .facing = FACE_LEFT, .course = FACE_NONE},
    .camera.position = {64,136}
  };
  FieldObjects scene = {0};
  const EncounterRegion regions[] = {{0,0,0,1,2,1}, {0,1,0,1,3,2}};
  CHECK(find_region(regions, 2, state.camera.position) == regions);
  CHECK(!find_region(regions, 2, (WorldPoint){512,0}));
  uint8_t remaining = 0;
  enter_region(&state.clock, regions, &state.player, &remaining);
  CHECK(state.clock.pressure == 1);

  CHECK(select_flight(&state, &scene));
  CHECK(!select_flight(&state, &scene));
  unsigned ticks = 0;
  while(state.animating) {
    tick_flight(&state, ticks % 2);
    CHECK(++ticks < 80);
  }
  CHECK(ticks == 59 && state.player.flying && state.player.stopped);
  CHECK(state.player.speed.y == 2 && state.clock.pressure == 2);
  CHECK(state.animation.sprite.y == 231 && state.player.position.y == 256);
  control_flight(&state.player, &state.clock, (FlightInput){.boost=true});
  CHECK(state.player.course == FACE_LEFT && state.player.speed.x == 4);
  CHECK(state.clock.pressure == 3);
  control_flight(&state.player, &state.clock, (FlightInput){.slow=true});
  CHECK(state.player.speed.x == 2 && state.clock.pressure == 2);

  state.surface = WALK_BARRIER;
  CHECK(!select_flight(&state, &scene));
  state.surface = OPEN_GROUND;
  scene.objects[0] = (WorldObject){.occupied=true, .position={180,256}};
  CHECK(!select_flight(&state, &scene));
  scene.objects[0].position.x = 204;
  CHECK(select_flight(&state, &scene));
  ticks = 0;
  while(state.animating) {
    tick_flight(&state, ticks % 2);
    CHECK(++ticks < 80);
  }
  CHECK(!state.player.flying && state.animation.sprite.y == 256);
  CHECK(state.clock.pressure == 1 && state.player.speed.x == 1);

  CHECK(advance_encounter(&state.clock, &state.player, true, 1, true, false) == NO_ENCOUNTER);
  CHECK(!state.clock.countdown);
  CHECK(advance_encounter(&state.clock, &state.player, true, 2, true, false) == NO_ENCOUNTER);
  CHECK(state.clock.countdown == 59 && state.clock.pressure == 2);
  remaining = 2;
  enter_region(&state.clock, regions, &state.player, &remaining);
  CHECK(remaining == 1 && state.clock.pressure == 15 && !state.clock.countdown);
  CHECK(advance_encounter(&state.clock, &state.player, true, 14, true, false) == ENCOUNTER_DUE);
  enter_region(&state.clock, regions, &state.player, &remaining);
  CHECK(!remaining && state.clock.countdown == 91);
}

static void test_landscapes(void) {
  static TerrainPage pages[PAGE_IDS];
  static TerrainArt art;
  Terrain map;
  for(unsigned id = 0; id < LAYOUT_IDS; id++) {
    CHECK(build_landscape(&map, pages, id));
    CHECK(map.indoors == (id >= MAP_COUNT));
    CHECK(map.layout == layouts[layout_sources[id]].pages);
    if(map.indoors) CHECK(load_room_art(&art, id));
    for(unsigned i = 0; i < map.width*map.height; i++) {
      const TerrainPage *page = &map.pages[map.layout[i]];
      for(unsigned y = 0; y < PAGE_TILES; y++)
        for(unsigned x = 0; x < PAGE_TILES; x++)
          CHECK((page->tiles[y][x] & 1023) < (map.indoors ? ROOM_TILES : EARTH_TILES));
    }
  }
  CHECK(!build_landscape(&map, pages, LAYOUT_IDS));
  CHECK(!load_room_art(&art, 0) && !load_room_art(&art, LAYOUT_IDS));
  CHECK(build_landscape(&map, pages, 0) && map.width == 9 && map.height == 11);
  CHECK(load_earth_art(&art));
}

static void test_scenery(void) {
  FieldObjects field = {0};
  uint8_t flags[STORY_BYTES] = {0};
  for(unsigned i = 0; i < SCENERY_LISTS; i++) CHECK(load_scenery(&field, i, flags));
  CHECK(!load_scenery(&field, SCENERY_LISTS, flags));
  CHECK(load_scenery(&field, 0, flags));
  const WorldObject *trainer = &field.objects[8];
  CHECK(trainer->occupied && trainer->kind == 2 && trainer->id == 8);
  CHECK(trainer->position.x == 660 && trainer->position.y == 356);
  CHECK(scenery_kinds[trainer->kind].room == 0);
  for(unsigned id = 0; id < BUILDING_COUNT; id++) {
    CHECK(scenery_records[id].returnMap < MAP_COUNT);
    CHECK(scenery_records[id].kind < WORLD_POSES);
    CHECK(scenery_kinds[scenery_records[id].kind].room < ROOM_LAYOUTS);
  }
  FieldSpriteArt art = {0};
  for(unsigned i = 0; i < FIELD_ART_SETS; i++) {
    FieldAppearance look = {.fieldArt=i, .playerArt=0};
    CHECK(load_field_sprites(&art, look));
    CHECK(art.palettes[0].colors[1] == field_colors[field_scheme[i]][0].colors[1]);
    CHECK(art.palettes[7].colors[1] == field_colors[0][7].colors[1]);
  }
  CHECK(!load_field_sprites(&art, (FieldAppearance){.fieldArt=FIELD_ART_SETS}));
}

static void test_residents(void) {
  ActorAssets actors;
  CHECK(load_actor_assets(&actors));
  CHECK(actor_shape(SCENERY_22) == &scenery_poses[22]);
  CHECK(actor_shape(SCENERY_28) == &scenery_poses[28]);
  CHECK(!actor_shape(SCENERY_28+1));
  for(unsigned i = 0; i < BUILDING_COUNT; i++) {
    FieldObjects field;
    uint8_t flags[STORY_BYTES] = {0};
    CHECK(load_room_objects(&field, i, flags));
    CHECK(field.map == MAP_COUNT+scenery_kinds[scenery_records[i].kind].room);
    for(unsigned phase = 0; phase < 2; phase++) {
      ActorFrame frame = {0};
      CHECK(draw_field_objects(&frame, &actors, &field, (WorldView){0}, phase*WALKER_PERIOD));
    }
    flags[0] = 255;
    CHECK(refresh_walkers(&field, i, flags));
  }
  FieldObjects shop, trainer;
  uint8_t flags[STORY_BYTES] = {0};
  CHECK(load_room_objects(&shop, 7, flags) && load_room_objects(&trainer, 8, flags));
  CHECK(shop.map == trainer.map && shop.walkers[0].id != trainer.walkers[0].id);
  CHECK(trainer.walkers[0].occupied && trainer.walkers[0].position.y == 87);
}

static void test_travel(void) {
  Arrival start;
  MapExits gates;
  EncounterRegions areas;
  EncounterZone zone;
  for(unsigned map = 0; map < MAP_COUNT; map++) {
    CHECK(story_arrival(&start, map) == (map < STORY_MAPS));
    CHECK(load_exits(&gates, map) && load_regions(&areas, map));
    for(unsigned i = 0; i < gates.count; i++) CHECK(gates.entries[i].destination < MAP_COUNT);
    for(unsigned i = 0; i < areas.count; i++) {
      unsigned id = areas.entries[i].zone;
      CHECK(load_encounter_zone(&zone, map, id) == (id != 0));
    }
  }
  CHECK(!load_regions(&areas, MAP_COUNT) && !load_exits(&gates, MAP_COUNT));
  CHECK(!load_encounter_zone(&zone, 0, 4) && !load_encounter_zone(&zone, MAP_COUNT, 1));
  CHECK(load_encounter_zone(&zone, 2, 1) && zone.groups[0] == 1 && zone.groups[7] == 4);
}

int main(void) {
  test_travel();
  test_residents();
  test_scenery();
  test_landscapes();
  test_flight();
  test_field();
  test_room();
  TerrainPage pages[2];
  for(unsigned p = 0; p < 2; p++)
    for(unsigned y = 0; y < 32; y++)
      for(unsigned x = 0; x < 32; x++)
        pages[p].tiles[y][x] = 1 + p * 1024 + y * 32 + x;
  const uint8_t layout[] = {0,1,1,0,1,0};
  Terrain map = {3,2,layout,pages,false};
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

  /* The first tile of page 1 shares a slot with the tile 256 pixels
   * above it. Keep the old contents until the camera requests a row. */
  TerrainWindow window;
  const uint8_t alternating[] = {0,1,1,1,0,0};
  Terrain alternatingMap = {3,2,alternating,pages,false};
  fill_terrain_window(&window,&alternatingMap,(WorldPoint){4,0});
  FollowCamera follow = {.position={4,18}};
  scroll_terrain_window(&window,&alternatingMap,&follow,KEEP_TILES);
  CHECK(window.tiles[0] == 1);
  follow.position.y = 20;
  scroll_terrain_window(&window,&alternatingMap,&follow,UPDATE_ROW);
  CHECK(window.tiles[0] == 1025 && window.tiles[1025] == 2);
  follow.position = (WorldPoint){248,8};
  scroll_terrain_window(&window,&alternatingMap,&follow,UPDATE_COLUMN);
  CHECK(window.tiles[0] == 1025 && window.tiles[32] == 1057);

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
