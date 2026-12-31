#include "art.h"
#include "engine/travel.h"
#include "engine/flight.h"
#include "travel_addresses.inc"
#include <string.h>

static void word(uint8_t *p, unsigned value) {
  p[0] = value;
  p[1] = value >> 8;
}

static void point(uint8_t *p, WorldPoint value) {
  word(p, value.x);
  word(p+2, value.y);
}

bool pack_travel(Section out[TRAVEL_SECTIONS]) {
  static uint8_t travel[0xfd5f-0xfa2d], encounters[0xd812-0xd4a4];
  static const uint8_t shapes[] = {
    [DOOR]=0, [WEST_EDGE]=0x80, [EAST_EDGE]=0xc0, [NORTH_EDGE]=0x20, [SOUTH_EDGE]=0x30
  };
  for(unsigned i = 0; i < MAP_COUNT; i++) {
    TravelMap map = travel_maps[i];
    if(map.exits >= EXIT_LISTS || map.regions >= REGION_LISTS || map.firstRow > ENCOUNTER_ROWS)
      return false;
    word(travel+2*i, exit_address[map.exits]);
    word(encounters+2*i, region_address[map.regions]);
    memcpy(encounters+(0xd62a-0xd4a4)+4*i, map.pressure, 4);
    word(encounters+(0xd6ea-0xd4a4)+2*i, 0xd74a+8*map.firstRow);
  }
  for(unsigned i = 0; i < EXIT_LISTS; i++) {
    const MapExits *list = &map_exits[i];
    unsigned address = exit_address[i];
    if(list->count > EXIT_CAPACITY || address+10*list->count+2 > 0xfcdf) return false;
    uint8_t *p = travel+(address-0xfa2d);
    for(unsigned j = 0; j < list->count; j++, p+=10) {
      MapExit gate = list->entries[j];
      if((unsigned)gate.shape >= sizeof shapes || gate.destination >= MAP_COUNT) return false;
      point(p, gate.position);
      point(p+4, gate.arrival);
      p[8] = gate.destination;
      p[9] = shapes[gate.shape];
    }
    word(p, 0xffff);
  }
  for(unsigned i = 0; i < STORY_MAPS; i++) point(travel+(0xfcdf-0xfa2d)+4*i, story_starts[i]);
  for(unsigned i = 0; i < REGION_LISTS; i++) {
    const RegionList *list = &region_lists[i];
    unsigned address = region_address[i];
    if(list->count > REGION_LIMIT || address+5*list->count >= 0xd62a) return false;
    uint8_t *p = encounters+(address-0xd4a4);
    for(unsigned j = 0; j < list->count; j++, p+=5) {
      RegionArea area = list->entries[j];
      p[0] = area.left;
      p[1] = area.right;
      p[2] = area.top;
      p[3] = area.bottom;
      p[4] = area.zone;
    }
    *p = 255;
  }
  for(unsigned i = 0; i < ENCOUNTER_ROWS; i++)
    memcpy(encounters+(0xd74a-0xd4a4)+8*i, encounter_rows[i].groups, 8);

  /* Emit only referenced ranges. Unused runs between lists stay in the input. */
  /* The three directional pose tables share their generator with
   * the player. The four entries are down, up, left and right. */
  static uint8_t player[0x83cd-0x83a0];
  const uint8_t auraFlip[] = {0,0x80,0,0x40}, auraPose[] = {3,3,1,1};
  const uint8_t course[] = {4,8,2,1};
  memcpy(player,scroll_flags,sizeof scroll_flags);
  memcpy(player+4,auraFlip,sizeof auraFlip);
  for(unsigned i = 0; i < 4; i++) {
    for(unsigned phase = 0; phase < 2; phase++) {
      player[8+2*i+phase] = field_pose(POSE_WALK,i,phase);
      player[16+2*i+phase] = field_pose(POSE_FLY,i,phase);
    }
    for(unsigned phase = 0; phase < 3; phase++)
      player[29+3*i+phase] = field_pose(POSE_HOVER,i,phase);
  }
  memcpy(player+24,auraPose,sizeof auraPose);
  player[28] = 0;
  memcpy(player+41,course,sizeof course);
  out[0] = (Section){0x83a0, sizeof player, player};
  out[1] = (Section){0x154a4, 0xd519-0xd4a4, encounters};
  out[2] = (Section){0x1551a, 0xd548-0xd51a, encounters+(0xd51a-0xd4a4)};
  out[3] = (Section){0x15549, 0xd812-0xd549, encounters+(0xd549-0xd4a4)};
  out[4] = (Section){0x37a2d, 0xfabb-0xfa2d, travel};
  out[5] = (Section){0x37adb, 0xfbbd-0xfadb, travel+(0xfadb-0xfa2d)};
  out[6] = (Section){0x37bbf, 0xfd5f-0xfbbf, travel+(0xfbbf-0xfa2d)};
  return true;
}
