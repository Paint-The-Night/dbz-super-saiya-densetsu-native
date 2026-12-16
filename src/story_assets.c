#include "story_assets.h"
#include "engine/scenery.h"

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
  if(map >= 32) return false;
  *out = field_loss_rules[map];
  return true;
}

StoryProgram story_program(const StoryAssets *assets) {
  return (StoryProgram){assets->commands, REV1_COMMANDS, assets->entries, REV1_EVENTS};
}

const StoryAssets rev1_story = {
  .fade.masks = {
    [FADE_OUT] = {0xff, 0x55, 0xff, 0x55, 0xaa, 0x55, 0xaa, 0x55, 0x00, 0x55, 0x00, 0x11, 0x00, 0x11, 0x00},
    [FADE_IN] = {0x00, 0x11, 0x00, 0x55, 0x00, 0x55, 0x00, 0x55, 0xaa, 0x55, 0xaa, 0x55, 0xff, 0x55, 0xff},
  },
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
