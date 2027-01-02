#include "art.h"
#include "engine/cast.h"
#include "engine/residents.h"
#include "pose_addresses.inc"
#include "resident_addresses.inc"
#include <string.h>

static void word(uint8_t *out, unsigned value) {
  out[0] = value;
  out[1] = value >> 8;
}

static bool write_frame(uint8_t *out, unsigned id) {
  if(!actor_shape(id) || pose_addresses[id] < 0x8000) return false;
  word(out, pose_addresses[id]);
  return true;
}

/* Ten unreferenced frames remain between the indexed poses.
 * Each walking pair shares a head and alternates its feet. */
#define WALK_FRAME(head, feet, attr) \
  {(const SpritePart[]){{0,0,feet+1,attr},{-8,0,feet,attr}, \
                        {0,-8,head+1,attr},{-8,-8,head,attr}},4,false}
static const ActorPose unusedPoses[] = {
  {(const SpritePart[]){{0,-6,63,0x68},{-8,-6,63,0x28},{0,0,167,0x26},{-8,0,166,0x26}},4,false},
  WALK_FRAME(0x90,0x92,0x28), WALK_FRAME(0x90,0x94,0x28),
  WALK_FRAME(0x96,0x98,0x28), WALK_FRAME(0x96,0x9a,0x28),
  {(const SpritePart[]){{-4,0,0x9d,0x28},{-4,-8,0x9c,0x28}},2,false},
  {(const SpritePart[]){{0,0,0x9f,0x28},{-8,0,0x9e,0x28},{-4,-8,0x9c,0x28}},3,false},
  WALK_FRAME(0x5a,0x5c,0x2a), WALK_FRAME(0x5a,0x5e,0x2a),
  WALK_FRAME(0x60,0x62,0x2c)
};
#undef WALK_FRAME

static size_t pack_poses(Section *out) {
  static uint8_t players[2*PLAYER_KINDS], screen[2*POSE_COUNT];
  static uint8_t frames[0x82fe - 0x806c];
  static uint8_t parts[ACTOR_SHAPES][2+4*WORLD_PART_LIMIT];
  for(unsigned i = 0; i < PLAYER_KINDS; i++) {
    unsigned start = i < PLAYER_SETS ? 0x8262+2*i*PLAYER_FRAMES : 0x80e0u+2*walker_start[i];
    word(players+2*i, start);
  }
  for(unsigned i = 0; i < WALKER_TYPES; i++)
    word(frames+2*i, 0x80e0u+2*walker_start[i]);
  unsigned cursor = 2*WALKER_TYPES;
  /* The final walker list uses the first four entries of player set 0. */
  for(unsigned i = 0; i < WALKER_POSES-4; i++, cursor+=2)
    if(!write_frame(frames+cursor, walker_frames[i])) return 0;
  if(memcmp(walker_frames+WALKER_POSES-4, player_frames[0], 4)) return 0;
  for(unsigned i = 0; i < PLAYER_SETS; i++)
    for(unsigned j = 0; j < PLAYER_FRAMES; j++, cursor+=2)
      if(!write_frame(frames+cursor, player_frames[i][j])) return 0;
  if(cursor != sizeof frames) return 0;
  for(unsigned i = 0; i < POSE_COUNT; i++)
    if(!write_frame(screen+2*i, screen_frames[i])) return 0;
  out[0] = (Section){0x10000, sizeof players, players};
  out[1] = (Section){0x1006c, sizeof frames, frames};
  out[2] = (Section){0x12264, sizeof screen, screen};

  /* The two references to scenery shapes are already emitted by field_art.c. */
  for(unsigned i = 0; i < ACTOR_SHAPES; i++) {
    const ActorPose *pose = actor_shape(i);
    size_t size = pack_pose(parts[i], pose);
    if(!size) return 0;
    out[3+i] = (Section){0x8000+pose_addresses[i], size, parts[i]};
  }
  static uint8_t encoded[sizeof unusedPoses/sizeof *unusedPoses][2+4*WORLD_PART_LIMIT];
  size_t count = 3+ACTOR_SHAPES;
  unsigned offset = 0x11250;
  for(unsigned i = 0; i < sizeof unusedPoses/sizeof *unusedPoses; i++) {
    if(i == 7) offset = 0x11528;
    if(i == 9) offset = 0x11ae8;
    size_t size = pack_pose(encoded[i], &unusedPoses[i]);
    if(!size) return 0;
    out[count++] = (Section){offset,size,encoded[i]};
    offset += size;
  }
  return count;
}

static bool pack_resident_lists(uint8_t *dst, unsigned base, const uint8_t *ids,
                                unsigned count, unsigned end) {
  for(unsigned i = 0; i < count; i++) {
    if(ids[i] >= RESIDENT_LISTS) return false;
    unsigned address = resident_address[ids[i]];
    const ResidentList *list = &resident_lists[ids[i]];
    if(address < base+2*count || address+list->count >= end || list->count > WALKER_SLOTS)
      return false;
    word(dst+2*i, address);
    uint8_t *start = dst+(address-base);
    memcpy(start, list->ids, list->count);
    start[list->count] = 255;
  }
  return true;
}

static bool pack_overlays(Section *out) {
  static uint8_t poses[4], entrance[26], data[0xefe1-0xef4e];
  word(poses,0x8fc8);
  if(!write_frame(poses+2,PLAYER_0_00) ||
     pack_pose(entrance,&entrance_pose) != sizeof entrance) return false;
  for(unsigned i = 0; i < OVERLAY_SITES; i++) {
    FieldOverlay site = overlay_sites[i];
    word(data+4*i,site.position.x | (site.shadow ? 0x8000 : 0));
    word(data+4*i+2,site.position.y);
  }
  uint8_t *directory = data+4*OVERLAY_SITES;
  unsigned at = 4*OVERLAY_SITES+2*OVERLAY_MAPS;
  unsigned address[OVERLAY_LISTS] = {0};
  for(unsigned i = 1; i < OVERLAY_LISTS; i++) {
    OverlayList list = overlay_lists[i];
    if(at+list.count >= sizeof data || list.first+list.count > OVERLAY_SITES) return false;
    /* An unreferenced single-site list precedes the last map list. */
    if(i == 6) {
      if(at+2+list.count >= sizeof data) return false;
      data[at++] = 3;
      data[at++] = 0xff;
    }
    address[i] = 0xef4e + at;
    for(unsigned j = 0; j < list.count; j++) data[at++] = list.first+j;
    /* Empty maps point to the terminator of the first list. */
    if(i == 1) address[0] = 0xef4e + at;
    data[at++] = 0xff;
  }
  if(at != sizeof data) return false;
  for(unsigned i = 0; i < OVERLAY_MAPS; i++)
    word(directory+2*i,address[map_overlays[i]]);
  out[0] = (Section){0x102fe,sizeof poses,poses};
  out[1] = (Section){0x10fc8,sizeof entrance,entrance};
  out[2] = (Section){0x16f4e,sizeof data,data};
  return true;
}

_Static_assert(ACTOR_SHAPES+20 <= MAX_CAST_SECTIONS, "cast section limit");
size_t pack_cast(Section *out) {
  size_t count = pack_poses(out);
  if(!count || !pack_overlays(out+count)) return 0;
  count += 3;
  static uint8_t field[0xed17-0xeaac], rooms[0xef4e - 0xed17], bounds[128];
  if(!pack_resident_lists(field, 0xeaac, map_resident_list, MAP_COUNT, 0xeb67) ||
     !pack_resident_lists(rooms, 0xed17, room_resident_list, BUILDING_COUNT, 0xeea2))
    return 0;
  for(unsigned i = 0; i < FIELD_CHARACTERS; i++) {
    Resident person = outdoor_residents[i];
    if(person.kind >= 64 || (person.frame != 0 && person.frame != 2)) return 0;
    uint8_t *record = field+(0xeb67-0xeaac)+5*i;
    record[0] = person.kind | (person.frame == 2 ? 128 : 0);
    word(record+1, person.position.x);
    word(record+3, person.position.y);
    field[0xeccf-0xeaac+i] = person.hideFlag;
  }
  for(unsigned i = 0; i < ROOM_CHARACTERS; i++) {
    Resident person = indoor_residents[i];
    if(person.position.x > 255 || person.position.y > 255 || person.frame) return 0;
    uint8_t *record = rooms+(0xeea2-0xed17)+3*i;
    record[0] = person.position.x;
    record[1] = person.position.y;
    record[2] = person.kind;
    rooms[0xef23-0xed17+i] = person.hideFlag;
  }
  for(unsigned i = 0; i < 64; i++) {
    bounds[2*i] = walker_bounds[i].halfWidth;
    bounds[2*i+1] = walker_bounds[i].halfHeight;
  }
  out[count++] = (Section){0x16aac, sizeof field, field};
  /* No room list points to the pair at $02:EE7E. */
  rooms[0xee7e - 0xed17] = 24;
  rooms[0xee7f - 0xed17] = 255;
  out[count++] = (Section){0x16d17, sizeof rooms, rooms};
  out[count++] = (Section){0x19a28, sizeof bounds, bounds};
  /* Eleven more event reads overlap instructions, which are not event data. */
  out[count++] = (Section){0x1f0e9, 61*2, (const uint8_t *)walker_events};
  return count;
}
