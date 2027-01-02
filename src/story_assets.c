#include "story_assets.h"
#include "engine/scenery.h"

/* Each narration can change the next scene, field map or story event.
 * Unspecified destinations retain their prior values. */
const Narration narrations[NARRATION_COUNT] = {
  [ 0] = {112, PLAY_SCENE, 1, KEEP_CURRENT, KEEP_CURRENT},
  [ 1] = {113, PLAY_SCENE, 2, KEEP_CURRENT, KEEP_CURRENT},
  [ 2] = {114, PLAY_SCENE, 3, KEEP_CURRENT, KEEP_CURRENT},
  [ 3] = {115, PLAY_SCENE, 4, KEEP_CURRENT, KEEP_CURRENT},
  [ 4] = {116, RETURN_TO_FIELD, KEEP_CURRENT, 3, KEEP_CURRENT},
  [ 5] = {117, PLAY_SCENE, 20, KEEP_CURRENT, KEEP_CURRENT},
  [ 6] = {118, RETURN_TO_FIELD, KEEP_CURRENT, 7, KEEP_CURRENT},
  [ 7] = {119, PLAY_SCENE, 8, KEEP_CURRENT, KEEP_CURRENT},
  [ 8] = {120, RETURN_TO_FIELD, KEEP_CURRENT, 20, KEEP_CURRENT},
  [ 9] = {121, PLAY_SCENE, 6, KEEP_CURRENT, KEEP_CURRENT},
  [10] = {122, RETURN_TO_FIELD, KEEP_CURRENT, 5, KEEP_CURRENT},
  [11] = {123, RETURN_TO_FIELD, KEEP_CURRENT, KEEP_CURRENT, KEEP_CURRENT},
  [12] = {124, PLAY_SCENE, 9, KEEP_CURRENT, KEEP_CURRENT},
  [13] = {125, PLAY_SCENE, 5, KEEP_CURRENT, KEEP_CURRENT},
  [14] = {126, RETURN_TO_FIELD, KEEP_CURRENT, KEEP_CURRENT, KEEP_CURRENT},
  [15] = {127, 10, KEEP_CURRENT, KEEP_CURRENT, KEEP_CURRENT},
  [16] = {128, RETURN_TO_FIELD, KEEP_CURRENT, 7, KEEP_CURRENT},
  [17] = {129, PLAY_SCENE, 11, KEEP_CURRENT, KEEP_CURRENT},
  [18] = {130, PLAY_SCENE, 12, KEEP_CURRENT, KEEP_CURRENT},
  [19] = {131, RETURN_TO_FIELD, KEEP_CURRENT, 20, KEEP_CURRENT},
  [20] = {132, PLAY_SCENE, 15, KEEP_CURRENT, KEEP_CURRENT},
  [21] = {133, PLAY_SCENE, 18, KEEP_CURRENT, KEEP_CURRENT},
  [22] = {134, 0, KEEP_CURRENT, KEEP_CURRENT, 56},
  [23] = {135, PLAY_SCENE, 25, KEEP_CURRENT, KEEP_CURRENT},
  [24] = {136, 0, KEEP_CURRENT, KEEP_CURRENT, KEEP_CURRENT},
  [25] = {245, 1, KEEP_CURRENT, KEEP_CURRENT, KEEP_CURRENT},
  [26] = {256, 0, KEEP_CURRENT, KEEP_CURRENT, KEEP_CURRENT},
  [27] = {128, 10, KEEP_CURRENT, KEEP_CURRENT, KEEP_CURRENT},
  [28] = {128, 10, KEEP_CURRENT, KEEP_CURRENT, KEEP_CURRENT},
  [29] = {128, 10, KEEP_CURRENT, KEEP_CURRENT, KEEP_CURRENT},
  [30] = {128, 10, KEEP_CURRENT, KEEP_CURRENT, KEEP_CURRENT},
  [31] = {128, 10, KEEP_CURRENT, KEEP_CURRENT, KEEP_CURRENT},
};

const FieldLossRule field_loss_rules[32] = {
  [ 0] = LOSS_GOKU_OR_PICCOLO,
  [ 1] = LOSS_NO_READY_HERO,
  [ 2] = LOSS_GOKU_OR_PICCOLO,
  [ 3] = LOSS_NO_READY_HERO,
  [ 4] = LOSS_NO_READY_HERO,
  [ 5] = LOSS_GOKU_OR_GOHAN,
  [ 6] = LOSS_NO_READY_HERO,
  [ 7] = LOSS_NO_READY_HERO,
  [ 8] = LOSS_GOHAN,
  [ 9] = LOSS_GOHAN,
  [10] = LOSS_GOHAN,
  [11] = LOSS_GOHAN,
  [12] = LOSS_GOHAN,
  [13] = LOSS_GOHAN,
  [14] = LOSS_NO_READY_HERO,
  [15] = LOSS_GOHAN,
  [16] = LOSS_GOKU_OR_GOHAN,
  [17] = LOSS_GOHAN,
  [18] = LOSS_NO_READY_HERO,
  [19] = LOSS_NO_READY_HERO,
  [20] = LOSS_GOKU,
  [21] = LOSS_GOKU,
  [22] = LOSS_GOHAN_OR_PICCOLO,
  [23] = LOSS_PICCOLO,
  [24] = LOSS_GOHAN_WITHOUT_GOKU,
  [25] = LOSS_GOKU_AND_GOHAN,
  [26] = LOSS_GOHAN,
  [27] = LOSS_GOHAN,
  [28] = LOSS_NO_READY_HERO,
  [29] = LOSS_NO_READY_HERO,
  [30] = LOSS_NO_READY_HERO,
  [31] = LOSS_NO_READY_HERO,
};

bool field_loss_rule(FieldLossRule *out, unsigned map, int building, unsigned group) {
  if(!out || building < -1 || building >= BUILDING_COUNT) return false;
  if(group == 38) {
    *out = LOSS_GROUP_38;
    return true;
  }
  if(building >= 0) map = scenery_records[building].returnMap;
  if(map >= MAP_COUNT) return false;
  *out = field_loss_rules[map & 31];
  return true;
}

StoryProgram story_program(const StoryAssets *assets) {
  return (StoryProgram){assets->commands, REV1_COMMANDS, assets->entries, REV1_EVENTS};
}

const StoryAssets rev1_story = {
  .piccoloPowers = {170000, 175000, 180000, 185000, 190000, 200000, 203000, 210000},
  .gravityRewards = {70, 100, 150, 250, 400, 600, 850, 1000, 1300, 1600},
  .paths = {
    [ 0] = {{{FACE_RIGHT,1,16}, {FACE_DOWN,1,80}}, 2},
    [ 1] = {{{FACE_RIGHT,1,24}, {FACE_DOWN,1,80}}, 2},
    [ 2] = {{{FACE_LEFT,4,80}, {FACE_DOWN,4,112}, {FACE_RIGHT,4,64}, {FACE_DOWN,4,62}, {FACE_RIGHT,4,163}}, 5},
    [ 3] = {{{FACE_DOWN,1,112}}, 1},
    [ 4] = {{{FACE_UP,4,80}}, 1},
    [ 5] = {{{FACE_UP,1,31}, {FACE_DOWN,1,2}}, 2},
    [ 6] = {{{FACE_UP,4,49}, {FACE_UP,1,1}}, 2},
    [ 7] = {{{FACE_DOWN,1,144}}, 1},
    [ 8] = {{{FACE_RIGHT,4,224}, {FACE_RIGHT,4,224}, {FACE_RIGHT,4,10}, {FACE_DOWN,4,224}, {FACE_DOWN,4,200}}, 5},
    [ 9] = {{{FACE_DOWN,4,56}}, 1},
    [10] = {{{FACE_DOWN,1,136}}, 1},
    [11] = {{{FACE_UP,4,160}, {FACE_LEFT,4,160}}, 2},
    [12] = {{{FACE_UP,4,49}}, 1},
    [13] = {{{FACE_UP,6,48}}, 1},
    [14] = {{{FACE_DOWN,1,16}}, 1},
    [15] = {{{FACE_DOWN,1,64}}, 1},
  },
  .entries = {
       0,   27,   15,   38,   58,   83,   83,   90,   97,   97,
     214,  221,  221,  238,  251,  255,  255,  109,  273,  313,
     336,  344,  371,  402,  412,  420,  432,  470,  476,  515,
     521,  530,  538,  558,  564,  570,  576,  582,  587,  593,
     599,  607,  622,  624,  626,  632,  664,  696,  745,  734,
     763,  804,  837,  941,  947,  954,  980,  986,  991, 1011,
    1014, 1084, 1090, 1122, 1136, 1146, 1168, 1177, 1224, 1227,
    1260, 1263, 1269, 1287, 1305, 1309, 1314, 1357, 1361, 1368,
    1372, 1379,    0,
  },
  .commands = {
#include "engine/story_commands.inc"
  }
};

/* Scene setup selects the cast and scenery independently. */
const uint8_t chapterCastIndex[12] = {0,0,1,2,3,4,5,6,7,8,9,0};
const uint8_t chapterSceneryIndex[8] = {0,1,2,3,4,5,6,0};
const ChapterGroup chapterCast[10] = {
  {4,{{50,136,128,0},{20,160,132,0x82},{14,144,124,0x80},{13,128,104,0x80}}},
  {1,{{19,112,96,0x80}}},
  [SAIYAN_PAIR] = {2,{{19,128,124,0x80},{11,112,108,0x80}}},
  {1,{{18,128,96,0}}},
  {1,{{113,320,44,0}}},
  {1,{{51,120,118,0x82}}},
  {1,{{51,120,158,0x82}}},
  {1,{{51,128,110,0x80}}},
  {1,{{41,112,116,0x80}}},
  {2,{{52,288,104,0x82},{24,128,48,0}}}
};
const ChapterGroup chapterScenery[7] = {
  {2,{{22,336,112,0},{22,320,96,0}}},
  [FALLING_PODS] = {2,{{22,208,16,0},{22,192,0,0}}},
  [LANDED_PODS] = {2,{{22,128,128,0},{22,112,112,0}}},
  {1,{{22,904,736,0}}},
  {1,{{23,368,608,0}}},
  {1,{{10,1976,848,0}}},
  {2,{{27,128,64,0},{30,128,84,0}}}
};
const uint16_t arrivalSoil[4] = {0x0172,0x0cee,0x0029,0x579f};

/* Initial camera settings for the two halves of the approach. */
const ApproachCamera saiyanCameras[2] = {
  {0,1024,64,224,-32,80},
  {0,960,96,352,-32,216}
};

/* $04:C0B0 and $04:C688. Each introduction uses the fighter's
 * regular flight drawing, starting pivot and one shared zoom curve. */
const ForceEntry forceEntries[FORCE_COUNT] = {
  {FLY_GULDO,768,192,96}, {FLY_RECOOME,640,0,-32},
  {FLY_BURTER,640,288,128}, {FLY_JEICE,640,-64,128},
  {FLY_GINYU,1024,128,128}
};
const ZoomStage forceZoom[FORCE_ZOOM_STEPS] = {
  {320,16},{288,8},{256,3},{224,1},{208,4},{192,12},{0,24}
};

ForceCamera begin_force_camera(unsigned member) {
  const ForceEntry *entry = &forceEntries[member];
  int angle = flightStyles[entry->flyer].bankAngle;
  return (ForceCamera){.scale=entry->scale,.angle=angle,
                       .pending=flight_matrix(angle,entry->scale,entry->scale),
                       .x=entry->x,.y=entry->y};
}

/* One tick separates the pivot update from display. The rotation and
 * zoom are computed before moving, so they reach the screen one tick later. */
void step_force_camera(ForceCamera *c, unsigned member) {
  c->tick++;
  if(!c->scale) {
    c->transition++;
    return;
  }
  c->display = c->pending;
  c->pending = flight_matrix(c->angle,c->scale,c->scale);
  c->pivotX = c->x;
  c->pivotY = c->y;
  c->scrollY = c->pan;
  if(c->scale == 224) {
    if(c->pause++ < 64) {
      if(c->pause > 1 && !(c->tick&0x33))
        c->pan += (c->tick&12) == 0 || (c->tick&12) == 12 ? -1 : 1;
    } else c->scale--;
    return;
  }
  if(c->scale >= 256 || c->scale < 240 || !(c->tick&1)) {
    /* Select the next step before applying the current one. */
    ZoomStage stage = forceZoom[c->zoomStage];
    if(c->scale <= stage.threshold) c->zoomStage++;
    c->scale -= stage.step;
    if(c->scale <= 0) {
      c->scale = 0;
      return;
    }
  }
  c->pan = 16;
  switch(forceEntries[member].flyer) {
    case FLY_GULDO:
      if(c->scale < 288) { c->x--; c->y += 2; }
      break;
    case FLY_RECOOME:
    case FLY_BURTER: {
      bool left = forceEntries[member].flyer == FLY_RECOOME;
      if(!c->angle) {
        c->x += left ? -3 : 3;
        if(!left) c->y -= 3;
        break;
      }
      bool moveX = left ? c->x < 128 : c->x >= 128;
      bool moveY = c->y < 128;
      if(moveX) c->x += left ? 4 : -4;
      if(moveY) c->y += 4;
      if(!moveX && !moveY && c->scale < 240) c->angle += left ? 1 : -1;
      break;
    }
    case FLY_JEICE:
      c->pan = 32;
      if(c->scale >= 224) c->y -= 3;
      else if(c->x < 120) c->x += 4;
      break;
    case FLY_GINYU:
      if(c->scale < 224) c->angle += 12;
      break;
    default: break;
  }
}

const ChapterPlayer chapterPlayers[12] = {
  {608,712,2,8,3}, {888,1416,2,8,3}, {880,904,0,7,1}, {904,2008,1,6,1},
  {392,648,0,4,0}, {1984,896,1,6,1}, {128,168,1,6,1}, {128,152,1,6,1},
  {2000,856,1,4,0}, {1280,248,1,4,0}, {800,1140,0,1,4}, {128,120,0,4,0}
};

/* Four turns through the ship, then the height of the chamber lid. */
const uint16_t recoveryStops[5] = {152,104,88,72,88};

enum { CARRY_WAIT = 32, CARRY_FADE = 32, CHAMBER_LOAD = 37, CHAMBER_WAIT = 32 };

RecoveryTiming recovery_timing(void) {
  const ChapterPlayer *start = &chapterPlayers[RECOVERY_HALL];
  unsigned distance = start->x-recoveryStops[3]+start->y-recoveryStops[2];
  unsigned fade = CARRY_WAIT+distance+2;
  unsigned chamber = fade+CARRY_FADE+CHAMBER_LOAD;
  unsigned lid = chapterScenery[chapterSceneryIndex[RECOVERY_SCENERY]].members[0].y;
  return (RecoveryTiming){fade,chamber,chamber+CHAMBER_WAIT+2*(recoveryStops[4]-lid)};
}

/* The outdoor walk leaves the eighth step due when the corridor opens.
 * A turn overrides the walking pose until the next step. */
CarryPose recovery_pose(unsigned tick) {
  const ChapterPlayer *start = &chapterPlayers[RECOVERY_HALL];
  CarryPose carry = {start->x,start->y,start->pose,0};
  for(unsigned step = 0; step+CARRY_WAIT+1 < tick && carry.leg < 4; step++) {
    unsigned *axis = carry.leg%2 ? &carry.x : &carry.y;
    unsigned standing = carry.leg%2 ? 8 : 6;
    if(step%8 == 0) carry.pose = standing+1-(step/8)%2;
    if(--*axis == recoveryStops[carry.leg]) {
      carry.leg++;
      carry.pose = carry.leg%2 ? 8 : 6;
    }
  }
  return carry;
}
