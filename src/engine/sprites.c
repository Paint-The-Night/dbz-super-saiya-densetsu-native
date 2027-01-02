#include "sprites.h"
#include "graphics.h"
#include "recap.h"
#include <string.h>

/* The tile layout, palette and animation sheet can each be shared
 * independently. For example, Yamcha uses Goku's layout. */
const FighterSprite fighter_sprites[REV1_ENEMIES] = {
  [F_GOKU] = {SHAPE_GOKU, COLORS_GOKU, SHEET_GOKU},
  [F_PICCOLO] = {SHAPE_PICCOLO, COLORS_PICCOLO, SHEET_PICCOLO},
  [F_RADITZ] = {SHAPE_RADITZ, COLORS_RADITZ, SHEET_RADITZ},
  [F_KAIWAREMAN] = {SHAPE_KAIWAREMAN, COLORS_KAIWAREMAN, SHEET_KAIWAREMAN},
  [F_KYUKONMAN] = {SHAPE_KAIWAREMAN, COLORS_KYUKONMAN, SHEET_KAIWAREMAN},
  [F_COPYMAN] = {SHAPE_KAIWAREMAN, COLORS_COPYMAN, SHEET_KAIWAREMAN},
  [F_SAIBAMAN] = {SHAPE_KAIWAREMAN, COLORS_SAIBAMAN, SHEET_KAIWAREMAN},
  [F_TENNENMAN] = {SHAPE_KAIWAREMAN, COLORS_TENNENMAN, SHEET_KAIWAREMAN},
  [F_JINKOMAN] = {SHAPE_KAIWAREMAN, COLORS_JINKOMAN, SHEET_KAIWAREMAN},
  [F_GOHAN] = {SHAPE_GOHAN, COLORS_GOHAN, SHEET_GOHAN},
  [F_KRILLIN] = {SHAPE_KRILLIN, COLORS_KRILLIN, SHEET_KRILLIN},
  [F_TIEN] = {SHAPE_TIEN, COLORS_TIEN, SHEET_TIEN},
  [F_YAMCHA] = {SHAPE_GOKU, COLORS_YAMCHA, SHEET_YAMCHA},
  [F_CHIAOTZU] = {SHAPE_CHIAOTZU, COLORS_CHIAOTZU, SHEET_CHIAOTZU},
  [F_NAPPA] = {SHAPE_NAPPA, COLORS_NAPPA, SHEET_NAPPA},
  [F_VEGETA] = {SHAPE_VEGETA, COLORS_VEGETA, SHEET_VEGETA},
  [F_GOHAN16] = {SHAPE_GOHAN16, COLORS_GOHAN, SHEET_GOHAN16},
  [F_VEGETA17] = {SHAPE_GOHAN16, COLORS_VEGETA, SHEET_VEGETA17},
  [F_APPULE] = {SHAPE_APPULE, COLORS_APPULE, SHEET_APPULE},
  [F_LEMON] = {SHAPE_APPULE, COLORS_LEMON, SHEET_APPULE},
  [F_ORLEN] = {SHAPE_APPULE, COLORS_ORLEN, SHEET_APPULE},
  [F_BANAN] = {SHAPE_BANAN, COLORS_BANAN, SHEET_BANAN},
  [F_GUREPPU] = {SHAPE_BANAN, COLORS_GUREPPU, SHEET_BANAN},
  [F_PEACH] = {SHAPE_BANAN, COLORS_PEACH, SHEET_BANAN},
  [F_CUI] = {SHAPE_APPULE, COLORS_CUI, SHEET_CUI},
  [F_GURIN] = {SHAPE_APPULE, COLORS_GURIN, SHEET_CUI},
  [F_STROCK] = {SHAPE_APPULE, COLORS_STROCK, SHEET_CUI},
  [F_DODORIA] = {SHAPE_DODORIA, COLORS_DODORIA, SHEET_DODORIA},
  [F_GOMAN] = {SHAPE_DODORIA, COLORS_GOMAN, SHEET_DODORIA},
  [F_APRICO] = {SHAPE_DODORIA, COLORS_APRICO, SHEET_DODORIA},
  [F_ZARBON] = {SHAPE_ZARBON, COLORS_ZARBON, SHEET_ZARBON},
  [F_ZARBONCHANGED] = {SHAPE_ZARBONCHANGED, COLORS_ZARBON, SHEET_ZARBONCHANGED},
  [F_AVOCADO] = {SHAPE_ZARBONCHANGED, COLORS_AVOCADO, SHEET_ZARBONCHANGED},
  [F_MANDARIN] = {SHAPE_ZARBONCHANGED, COLORS_MANDARIN, SHEET_ZARBONCHANGED},
  [F_NAIL] = {SHAPE_PICCOLO, COLORS_NAIL, SHEET_NAIL},
  [F_TSUMURI] = {SHAPE_PICCOLO, COLORS_TSUMURI, SHEET_PICCOLO},
  [F_MAIMA] = {SHAPE_PICCOLO, COLORS_MAIMA, SHEET_NAIL},
  [F_GULDO] = {SHAPE_GULDO, COLORS_GULDO, SHEET_GULDO},
  [F_ZERA] = {SHAPE_GULDO, COLORS_ZERA, SHEET_GULDO},
  [F_PURIN] = {SHAPE_GULDO, COLORS_PURIN, SHEET_GULDO},
  [F_RECOOME] = {SHAPE_RECOOME, COLORS_RECOOME, SHEET_RECOOME},
  [F_AASU] = {SHAPE_RECOOME, COLORS_AASU, SHEET_RECOOME},
  [F_SOFUTO] = {SHAPE_RECOOME, COLORS_SOFUTO, SHEET_RECOOME},
  [F_BURTER] = {SHAPE_BURTER, COLORS_BURTER, SHEET_BURTER},
  [F_MARIGAN] = {SHAPE_BURTER, COLORS_MARIGAN, SHEET_BURTER},
  [F_JAN] = {SHAPE_BURTER, COLORS_JAN, SHEET_BURTER},
  [F_JEICE] = {SHAPE_JEICE, COLORS_JEICE, SHEET_JEICE},
  [F_PANIRA] = {SHAPE_JEICE, COLORS_PANIRA, SHEET_JEICE},
  [F_MUSU] = {SHAPE_JEICE, COLORS_MUSU, SHEET_JEICE},
  [F_GINYU] = {SHAPE_GINYU, COLORS_GINYU, SHEET_GINYU},
  [F_MIRUGA] = {SHAPE_GINYU, COLORS_MIRUGA, SHEET_GINYU},
  [F_RAKUTO] = {SHAPE_GINYU, COLORS_RAKUTO, SHEET_GINYU},
  [F_KINGKAI] = {SHAPE_KINGKAI, COLORS_KINGKAI, SHEET_KINGKAI},
  [F_FRIEZA1] = {SHAPE_FRIEZA1, COLORS_FRIEZA1, SHEET_FRIEZA1},
  [F_FRIEZA2] = {SHAPE_FRIEZA2, COLORS_FRIEZA2, SHEET_FRIEZA2},
  [F_FRIEZA3] = {SHAPE_FRIEZA3, COLORS_FRIEZA3, SHEET_FRIEZA3},
  [F_FRIEZA4] = {SHAPE_FRIEZA4, COLORS_FRIEZA4, SHEET_FRIEZA4},
  [F_GOKU57] = {SHAPE_GOKU, COLORS_GOKU, SHEET_GOKU},
  [F_GOKU58] = {SHAPE_GOKU, COLORS_GOKU, SHEET_GOKU},
  [F_GOKU59] = {SHAPE_GOKU, COLORS_GOKU59, SHEET_GOKU},
  [F_GOKU60] = {SHAPE_GOKU, COLORS_GOKU59, SHEET_GOKU},
  [F_PICCOLO61] = {SHAPE_PICCOLO, COLORS_PICCOLO, SHEET_PICCOLO},
  [F_PICCOLO62] = {SHAPE_PICCOLO, COLORS_PICCOLO, SHEET_PICCOLO},
  [F_GOHAN63] = {SHAPE_GOHAN, COLORS_GOHAN63, SHEET_GOHAN},
  [F_KRILLIN64] = {SHAPE_KRILLIN, COLORS_KRILLIN, SHEET_KRILLIN},
  [F_KRILLIN65] = {SHAPE_KRILLIN, COLORS_KRILLIN, SHEET_KRILLIN},
  [F_GOHAN66] = {SHAPE_GOHAN, COLORS_GOHAN, SHEET_GOHAN},
  [F_KRILLIN67] = {SHAPE_KRILLIN, COLORS_KRILLIN, SHEET_KRILLIN},
  [F_TIEN68] = {SHAPE_TIEN, COLORS_TIEN, SHEET_TIEN},
  [F_YAMCHA69] = {SHAPE_GOKU, COLORS_YAMCHA, SHEET_YAMCHA},
  [F_CHIAOTZU70] = {SHAPE_CHIAOTZU, COLORS_CHIAOTZU, SHEET_CHIAOTZU},
  [F_TIEN71] = {SHAPE_TIEN, COLORS_TIEN, SHEET_TIEN},
  [F_YAMCHA72] = {SHAPE_GOKU, COLORS_YAMCHA, SHEET_YAMCHA},
  [F_CHIAOTZU73] = {SHAPE_CHIAOTZU, COLORS_CHIAOTZU, SHEET_CHIAOTZU},
  [F_VEGETA74] = {SHAPE_VEGETA, COLORS_VEGETA, SHEET_VEGETA},
  [F_VEGETA75] = {SHAPE_VEGETA, COLORS_VEGETA75, SHEET_VEGETA},
  [F_GOHAN76] = {SHAPE_GOHAN16, COLORS_GOHAN, SHEET_GOHAN16},
  [F_GOHAN77] = {SHAPE_GOHAN16, COLORS_GOHAN, SHEET_GOHAN16},
  [F_FRIEZA78] = {SHAPE_FRIEZA1, COLORS_FRIEZA1, SHEET_FRIEZA1},
  [F_VEGETA79] = {SHAPE_GOHAN16, COLORS_VEGETA, SHEET_VEGETA17},
  [F_VEGETA80] = {SHAPE_VEGETA, COLORS_VEGETA, SHEET_VEGETA},
  [F_RADITZ81] = {SHAPE_RADITZ, COLORS_RADITZ, SHEET_RADITZ},
  [F_UNKNOWN82] = {SHAPE_RADITZ, COLORS_RADITZ, SHEET_RADITZ},
  [F_YAJIROBE] = {SHAPE_GOHAN16, COLORS_YAJIROBE, SHEET_YAJIROBE},
  [F_CARGO] = {NO_SHAPE, NO_COLORS, SHEET_GOKU},
  [F_GRAVITY1] = {NO_SHAPE, NO_COLORS, SHEET_GOKU},
  [F_GRAVITY2] = {NO_SHAPE, NO_COLORS, SHEET_GOKU},
  [F_GRAVITY3] = {NO_SHAPE, NO_COLORS, SHEET_GOKU},
  [F_GRAVITY4] = {NO_SHAPE, NO_COLORS, SHEET_GOKU},
  [F_GRAVITY5] = {NO_SHAPE, NO_COLORS, SHEET_GOKU},
  [F_GRAVITY6] = {NO_SHAPE, NO_COLORS, SHEET_GOKU},
  [F_GRAVITY7] = {NO_SHAPE, NO_COLORS, SHEET_GOKU},
  [F_GRAVITY8] = {NO_SHAPE, NO_COLORS, SHEET_GOKU},
  [F_GRAVITY9] = {NO_SHAPE, NO_COLORS, SHEET_GOKU},
  [F_GRAVITY10] = {NO_SHAPE, NO_COLORS, SHEET_GOKU},
  [F_GRAVITY11] = {NO_SHAPE, NO_COLORS, SHEET_GOKU},
  [F_RADITZ96] = {SHAPE_RADITZ, COLORS_RADITZ, SHEET_RADITZ},
  [F_DENDE] = {NO_SHAPE, COLORS_DENDE, SHEET_DENDE},
  [F_GINYU98] = {SHAPE_GOKU, COLORS_GOKU, SHEET_GOKU},
  [F_FRIEZA99] = {SHAPE_FRIEZA1, COLORS_FRIEZA1, SHEET_FRIEZA1},
  [F_FRIEZA100] = {SHAPE_FRIEZA3, COLORS_FRIEZA3, SHEET_FRIEZA3},
  [F_PICCOLO101] = {SHAPE_PICCOLO, COLORS_PICCOLO, SHEET_PICCOLO},
  [F_GOHAN102] = {SHAPE_GOHAN, COLORS_GOHAN, SHEET_GOHAN},
  [F_NAIL103] = {SHAPE_PICCOLO, COLORS_NAIL, SHEET_NAIL},
  [F_FRIEZA104] = {SHAPE_FRIEZA4, COLORS_FRIEZA4, SHEET_FRIEZA4},
};

const FighterPose drawings[DRAWING_COUNT] = {
#define POSE(name, ...) [name] = {sizeof((unsigned[]){__VA_ARGS__})/sizeof(unsigned), {__VA_ARGS__}},
#include "fighter_poses.inc"
#undef POSE
};

const uint16_t fighter_sheets[SHEET_COUNT][SHEET_SLOTS] = {
#include "fighter_sheets.inc"
};

const PoseLayout pose_layouts[POSE_LAYOUT_COUNT] = {
#define LAYOUT(name, count, ...) [name] = {count, {__VA_ARGS__}, {{count,NULL,false,NULL}}},
#include "pose_offsets.inc"
#undef LAYOUT
  [POS_FRIEZA4_30] = {
    .count=4, .runs={
      {.count=4, .references=(const uint8_t[]){0,0,0,0}, .flips=(const uint8_t[]){0,POSE_FLIP_X,POSE_FLIP_Y,POSE_FLIP_X|POSE_FLIP_Y}}
    },
    .tiles={
      {-8,-8},{0,-8},{-8,0},{0,0},
    }
  },
  [POS_BUBBLES_0] = {
    .count=16, .runs={
      {.count=14},
      {.count=2, .references=(const uint8_t[]){14,15}}
    },
    .tiles={
      {-20,-16},{-12,-16},{-4,-16},{4,-16},{12,-16},{-20,-8},{-12,-8},{-4,-8},
      {4,-8},{12,-8},{-12,0},{-4,0},{4,0},{4,8},{4,-4},{12,-4},
    }
  },
  [POS_BUBBLES_1] = {
    .count=16, .runs={
      {.count=14, .mirror=true},
      {.count=2, .references=(const uint8_t[]){14,15}}
    },
    .tiles={
      {12,-16},{4,-16},{-4,-16},{-12,-16},{-20,-16},{12,-8},{4,-8},{-4,-8},
      {-12,-8},{-20,-8},{4,0},{-4,0},{-12,0},{-12,8},{4,-4},{12,-4},
    }
  },
  [POS_BUBBLES_2] = {
    .count=15, .runs={
      {.count=8, .references=(const uint8_t[]){0,1,2,5,6,7,10,11}},
      {.count=5, .references=(const uint8_t[]){1,0,6,5,10}, .mirror=true},
      {.count=2, .references=(const uint8_t[]){14,15}}
    },
    .tiles={
      {-20,-20},{-12,-20},{-4,-20},{-20,-12},{-12,-12},{-4,-12},{-12,-4},{-4,-4},
      {4,-20},{12,-20},{4,-12},{12,-12},{4,-4},{4,-8},{12,-8},
    }
  },
  [POS_BUBBLES_3] = {
    .count=17, .runs={
      {.count=9, .references=(const uint8_t[]){2,3,4,7,8,9,11,12,13}},
      {.count=6, .references=(const uint8_t[]){4,3,9,8,12,13}, .mirror=true},
      {.count=2, .references=(const uint8_t[]){14,15}}
    },
    .tiles={
      {-4,-16},{4,-16},{12,-16},{-4,-8},{4,-8},{12,-8},{-4,0},{4,0},
      {-12,8},{-20,-16},{-12,-16},{-20,-8},{-12,-8},{-12,0},{4,8},{4,-4},
      {12,-4},
    }
  },
  [POS_PICCOLO_29] = {
    .count=67, .runs={{7,(const uint8_t[]){17,17,17,17,17,17,17}},{60,NULL}},
    .tiles={
      {40,-8},{48,-8},{40,0},{48,0},{40,8},{-56,0},{-40,0},{-48,-16},
      {-40,-16},{-32,-16},{-24,-16},{-16,-16},{-8,-16},{0,-16},{8,-16},{16,-16},
      {24,-16},{32,-16},{40,-16},{48,-16},{56,-16},{-64,-8},{-56,-8},{-48,-8},
      {-40,-8},{-32,-8},{-24,-8},{-16,-8},{-8,-8},{0,-8},{8,-8},{16,-8},
      {24,-8},{32,-8},{56,-8},{64,-8},{-72,0},{-64,0},{-48,0},{-32,0},
      {-24,0},{-16,0},{-8,0},{0,0},{8,0},{16,0},{24,0},{32,0},
      {56,0},{64,0},{-72,8},{-64,8},{-56,8},{-48,8},{-40,8},{-32,8},
      {-24,8},{-16,8},{-8,8},{0,8},{8,8},{16,8},{24,8},{32,8},
      {48,8},{56,8},{64,8},
    }
  },
  [POS_GOHAN_19] = {
    .count=10, .runs={{9,NULL},{1,(const uint8_t[]){6},true,NULL}},
    .tiles={
      {-9,-15},{-1,-15},{-9,-7},{-1,-7},{-17,1},{-9,1},{-17,9},{-1,1},
      {7,1},{7,9},
    }
  },
  [POS_VEGETA_33] = {
    .count=52, .runs={{50,NULL},{2,(const uint8_t[]){11,11}}},
    .tiles={
      {-16,-32},{-8,-32},{0,-32},{8,-32},{16,-32},{24,-32},{-40,-24},{-32,-24},
      {-24,-24},{-16,-24},{-8,-24},{0,-24},{16,-24},{24,-24},{-48,-16},{-40,-16},
      {-32,-16},{-24,-16},{-16,-16},{-8,-16},{0,-16},{16,-16},{-48,-8},{-40,-8},
      {-32,-8},{-24,-8},{-16,-8},{-8,-8},{0,-8},{8,-8},{16,-8},{-48,0},
      {-40,0},{-32,0},{-24,0},{-16,0},{-8,0},{0,0},{8,0},{16,0},
      {-48,8},{-40,8},{-32,8},{-24,8},{-16,8},{-8,8},{-32,16},{-24,16},
      {-16,16},{-8,16},{8,-24},{8,-16},
    }
  },
  [POS_VEGETA_34] = {
    .count=54, .runs={{43,NULL},{11,(const uint8_t[]){11,23,34,10,22,33,9,21,32,8,20},true,NULL}},
    .tiles={
      {-32,-16},{-24,-16},{-16,-16},{-8,-16},{0,-16},{8,-16},{16,-16},{24,-16},
      {-64,-8},{-56,-8},{-48,-8},{-40,-8},{-32,-8},{-24,-8},{-16,-8},{-8,-8},
      {0,-8},{8,-8},{16,-8},{24,-8},{-64,0},{-56,0},{-48,0},{-40,0},
      {-32,0},{-24,0},{-16,0},{-8,0},{0,0},{8,0},{16,0},{24,0},
      {-56,8},{-48,8},{-40,8},{-32,8},{-24,8},{-16,8},{-8,8},{0,8},
      {8,8},{16,8},{24,8},{32,-8},{32,0},{32,8},{40,-8},{40,0},
      {40,8},{48,-8},{48,0},{48,8},{56,-8},{56,0},
    }
  },
  [POS_JEICE_12] = {
    .count=23, .runs={{22,NULL},{1,(const uint8_t[]){17},true,NULL}},
    .tiles={
      {-8,-26},{-16,-18},{-8,-18},{0,-18},{8,-18},{-24,-10},{-16,-10},{-8,-10},
      {0,-10},{8,-10},{-16,-2},{-8,-2},{0,-2},{8,-2},{16,-2},{24,-2},
      {0,6},{8,6},{24,6},{-16,6},{-8,6},{-16,14},{16,6},
    }
  },
  [POS_GINYU_29] = {
    .count=69, .runs={{64,NULL},{5,(const uint8_t[]){6,6,3,43,47}}},
    .tiles={
      {-72,-16},{-64,-16},{-56,-16},{-48,-16},{-40,-16},{-32,-16},{-24,-16},{-16,-16},
      {-8,-16},{0,-16},{8,-16},{16,-16},{24,-16},{40,-16},{48,-16},{56,-16},
      {-64,-8},{-56,-8},{-48,-8},{-40,-8},{-32,-8},{-24,-8},{-16,-8},{-8,-8},
      {0,-8},{8,-8},{16,-8},{24,-8},{40,-8},{48,-8},{56,-8},{64,-8},
      {-56,0},{-48,0},{-40,0},{-32,0},{-24,0},{-16,0},{-8,0},{0,0},
      {8,0},{16,0},{24,0},{32,0},{40,0},{48,0},{64,0},{72,0},
      {-56,8},{-48,8},{-40,8},{-32,8},{-24,8},{-16,8},{-8,8},{0,8},
      {8,8},{16,8},{32,8},{40,8},{48,8},{56,8},{64,8},{72,8},
      {32,-16},{32,-8},{56,0},{24,8},{72,8},
    }
  },
  [POS_KINGKAI_24] = {
    .count=22, .runs={{18,(const uint8_t[]){5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22}},{4,NULL}},
    .tiles={
      {-15,-18},{-7,-18},{1,-18},{9,-18},{-23,-10},{-15,-10},{-7,-10},{1,-10},
      {9,-10},{-23,-2},{-15,-2},{-7,-2},{1,-2},{9,-2},{-15,6},{-7,6},
      {1,6},{9,6},{-15,-26},{-7,-26},{1,-26},{9,-26},
    }
  },
  [POS_FRIEZA1_22] = {
    .count=1, .runs={{1,(const uint8_t[]){0}}},
    .tiles={
      {-4,-4},
    }
  },
  [POS_FRIEZA1_30] = {
    .count=1, .runs={{1,(const uint8_t[]){1}}},
    .tiles={
      {-4,-4},
    }
  },
  [POS_FRIEZA1_31] = {
    .count=1, .runs={{1,(const uint8_t[]){2}}},
    .tiles={
      {-4,-4},
    }
  },
  [POS_FRIEZA1_32] = {
    .count=1, .runs={{1,(const uint8_t[]){3}}},
    .tiles={
      {-4,-4},
    }
  },
  [POS_FRIEZA1_33] = {
    .count=1, .runs={{1,(const uint8_t[]){4}}},
    .tiles={
      {-4,-4},
    }
  },
  [POS_FRIEZA1_34] = {
    .count=1, .runs={{1,(const uint8_t[]){5}}},
    .tiles={
      {-4,-4},
    }
  },
  [POS_FRIEZA1_35] = {
    .count=1, .runs={{1,(const uint8_t[]){6}}},
    .tiles={
      {-4,-4},
    }
  },
  [POS_FRIEZA3_27] = {
    .count=78, .runs={{2,(const uint8_t[]){4,4}},{37,NULL},{5,(const uint8_t[]){34,35,36,4,4},true,NULL},{34,NULL,true,NULL}},
    .tiles={
      {-32,-9},{-32,7},{-72,-17},{-64,-17},{-56,-17},{-48,-17},{-40,-17},{-32,-17},
      {-24,-17},{-16,-17},{-8,-17},{-80,-9},{-72,-9},{-64,-9},{-56,-9},{-48,-9},
      {-40,-9},{-24,-9},{-16,-9},{-8,-9},{-80,-1},{-72,-1},{-64,-1},{-56,-1},
      {-48,-1},{-40,-1},{-32,-1},{-24,-1},{-16,-1},{-8,-1},{-80,7},{-72,7},
      {-64,7},{-56,7},{-48,7},{-40,7},{-24,7},{-16,7},{-8,7},{16,7},
      {8,7},{0,7},{24,7},{24,-9},{64,-17},{56,-17},{48,-17},{40,-17},
      {32,-17},{24,-17},{16,-17},{8,-17},{0,-17},{72,-9},{64,-9},{56,-9},
      {48,-9},{40,-9},{32,-9},{16,-9},{8,-9},{0,-9},{72,-1},{64,-1},
      {56,-1},{48,-1},{40,-1},{32,-1},{24,-1},{16,-1},{8,-1},{0,-1},
      {72,7},{64,7},{56,7},{48,7},{40,7},{32,7},
    }
  },
  /* The face cut-in starts with eleven hair tiles. The remaining
   * rows use explicit tile numbers and omit the twelfth hair tile. */
  [POS_GOKU_37] = {
    .count=43, .runs={{11,NULL},{32,(const uint8_t[]){
      12,13,14,15,16,17,18,19,20,21,
      22,23,24,25,26,27,28,29,
      30,31,32,33,34,35,36,37,38,39,40,41,42,43
    }}},
    .tiles={
      {-48,-16},{-40,-16},{-32,-16},{-24,-16},{-16,-16},{-8,-16},
      {0,-16},{8,-16},{16,-16},{24,-16},{32,-16},
      {-40,-8},{-32,-8},{-24,-8},{-16,-8},{-8,-8},{0,-8},{8,-8},{16,-8},{24,-8},{32,-8},
      {-32,0},{-24,0},{-16,0},{-8,0},{0,0},{8,0},{16,0},{24,0},
      {-56,8},{-48,8},{-40,8},{-32,8},{-24,8},{-16,8},{-8,8},
      {0,8},{8,8},{16,8},{24,8},{32,8},{40,8},{48,8}
    }
  }
};

bool pose_fits(const PoseLayout *layout, unsigned supplied) {
  if(!layout || !supplied || !layout->count || layout->count > MAX_POSE_PLACEMENTS)
    return false;
  /* Some uploads include additional tiles for effects such as armor. */
  unsigned total = 0;
  for(unsigned r = 0; r < MAX_POSE_RUNS; r++) {
    PoseRun run = layout->runs[r];
    if(run.count > layout->count-total) return false;
    if(run.references) {
      for(unsigned i = 0; i < run.count; i++)
        if(run.references[i] >= supplied) return false;
    } else if(run.count > supplied) return false;
    total += run.count;
  }
  if(total != layout->count) return false;
  return true;
}

const uint16_t pose_indices[SHEET_COUNT][SHEET_SLOTS] = {
#include "pose_layouts.inc"
};

const PoseLayout *fighter_pose_layout(unsigned sheet, unsigned slot) {
  if(sheet >= SHEET_COUNT || slot >= SHEET_SLOTS) return NULL;
  sheet = base_fighter_sheet(sheet);
  if(!fighter_sheets[sheet][slot]) return NULL;
  if(sheet == SHEET_NAIL) sheet = SHEET_PICCOLO;
  unsigned index = pose_indices[sheet][slot];
  return index && index < POSE_LAYOUT_COUNT ? &pose_layouts[index] : NULL;
}

/* Tile numbers index the concatenated blocks in the standing pose. */
#define GAP EMPTY_TILE
const EnemyShape fighter_shapes[SHAPE_COUNT] = {
  [SHAPE_RADITZ] = {7, 6, {
    GAP,   0,   1,   2,   3,   4, GAP,
    GAP,   5,   6,   7,   8,   9, GAP,
    GAP,  10,  11,  12,  13,  14, GAP,
    GAP,  15,  16,  21,  23,  24, GAP,
    GAP,  17,  18,  22,  25,  26,  27,
     19,  20, GAP, GAP, GAP,  28,  29,
  }},
  [SHAPE_KAIWAREMAN] = {5, 4, {
    GAP, GAP,   0,   1, GAP,
    GAP,   2,   3,   4,   5,
    GAP,   6,   7,  11, GAP,
      8,   9,  10,  12,  13,
  }},
  [SHAPE_NAPPA] = {7, 7, {
    GAP,   0,   1,   2,   3,   4, GAP,
    GAP,   5,   6,   7,   8,   9, GAP,
    GAP,  10,  11,  12,  13,  14, GAP,
    GAP,  15,  16,  22,  24,  25, GAP,
    GAP,  17,  18,  23,  26,  27,  28,
     19,  20, GAP, GAP, GAP,  29,  30,
     21, GAP, GAP, GAP, GAP, GAP,  31,
  }},
  [SHAPE_APPULE] = {5, 6, {
    GAP,   0,   1,   2,   3,
    GAP,   4,   5,   6,   7,
    GAP,   8,   9,  10,  11,
    GAP,  12,  13,  14,  15,
     19,  20, GAP,  16,  17,
     21, GAP, GAP, GAP,  18,
  }},
  [SHAPE_BANAN] = {7, 6, {
    GAP,   0,   1,   2,   3,   4, GAP,
    GAP,   5,   6,   7,   8,   9, GAP,
    GAP,  10,  11,  12,  13,  14, GAP,
    GAP,  15,  20,  21,  22,  23, GAP,
    GAP,  16,  17, GAP, GAP,  24,  25,
     18,  19, GAP, GAP, GAP, GAP,  26,
  }},
  [SHAPE_DODORIA] = {7, 6, {
    GAP,   0,   1,   2,   3,   4, GAP,
    GAP,   5,   6,   7,   8,   9, GAP,
    GAP,  10,  11,  12,  13,  14, GAP,
    GAP,  15,  20,  21,  23,  24, GAP,
    GAP,  16,  17,  22,  25,  26,  27,
     18,  19, GAP, GAP, GAP,  28,  29,
  }},
  [SHAPE_ZARBON] = {7, 6, {
    GAP,   0,   1,   7,   8,   9, GAP,
    GAP,   2,   3,   4,  10,  11, GAP,
    GAP,   5,   6,  12,  13,  14, GAP,
    GAP,  15,  16,  17,  18,  19, GAP,
    GAP,  20,  21,  22,  23,  29, GAP,
     27,  28,  24,  25,  26,  30,  31,
  }},
  [SHAPE_ZARBONCHANGED] = {7, 6, {
    GAP,   0,   1,   6,   7,   8, GAP,
    GAP,   2,   3,   9,  10,  11, GAP,
    GAP,   4,   5,  12,  13,  14, GAP,
    GAP,  15,  16,  17,  18,  19, GAP,
    GAP,  30,  20,  21,  22,  23,  24,
     31,  32,  25,  26,  27,  28,  29,
  }},
  [SHAPE_GULDO] = {5, 5, {
    GAP,   0,   1,   2,   3,
      4,   5,   6,   7,   8,
      9,  10,  11,  12,  13,
     14,  15,  16,  18,  19,
     17, GAP, GAP, GAP,  20,
  }},
  [SHAPE_RECOOME] = {9, 9, {
    GAP, GAP, GAP, GAP,   0,   1, GAP, GAP, GAP,
    GAP,   2,   3,   4,   5,   6,   7,   8, GAP,
    GAP,   9,  10,  11,  12,  13,  14,  15, GAP,
    GAP,  16,  17,  18,  19,  20,  21,  22, GAP,
    GAP, GAP,  23,  24,  25,  28,  29, GAP, GAP,
    GAP,  30,  31,  26,  27,  38,  39,  40, GAP,
    GAP,  32,  33, GAP, GAP, GAP,  41,  42, GAP,
     34,  35,  36, GAP, GAP, GAP,  43,  44,  45,
     37, GAP, GAP, GAP, GAP, GAP, GAP,  46,  47,
  }},
  [SHAPE_BURTER] = {9, 8, {
    GAP,   0,   1,   2,   3,   4,   5,   6, GAP,
    GAP, GAP,   7,   8,   9,  10,  11,  12, GAP,
    GAP, GAP,  13,  14,  15,  16,  17,  18, GAP,
    GAP, GAP,  19,  20,  21,  22,  23, GAP, GAP,
    GAP,  32,  33,  34, GAP,  24,  25,  26, GAP,
    GAP,  35,  36, GAP, GAP, GAP,  27,  28, GAP,
     37,  38,  39, GAP, GAP, GAP, GAP,  29,  30,
     40, GAP, GAP, GAP, GAP, GAP, GAP, GAP,  31,
  }},
  [SHAPE_JEICE] = {6, 7, {
    GAP, GAP,   0,   1, GAP, GAP,
    GAP,   2,   3,   4,   5, GAP,
    GAP,   6,   7,   8,   9, GAP,
    GAP,  10,  11,  12,  13, GAP,
     16,  17,  14,  15,  21, GAP,
     18,  19, GAP, GAP,  22,  23,
     20, GAP, GAP, GAP, GAP,  24,
  }},
  [SHAPE_GINYU] = {7, 7, {
      0,   1,   2,   3,   4,   5, GAP,
      6,   7,   8,   9,  10,  11, GAP,
     12,  13,  14,  15,  16,  17, GAP,
    GAP,  18,  19,  20,  22,  23, GAP,
     30,  31,  21, GAP,  24,  25,  26,
     32,  33, GAP, GAP, GAP,  27,  28,
     34, GAP, GAP, GAP, GAP, GAP,  29,
  }},
  [SHAPE_FRIEZA1] = {5, 5, {
    GAP,   0,   1,   2,   3,
    GAP,   4,   5,   6,   7,
      8,   9,  10,  11, GAP,
     12,  13,  16,  17,  18,
     14,  15, GAP, GAP,  19,
  }},
  [SHAPE_FRIEZA2] = {8, 8, {
    GAP, GAP, GAP,   0, GAP,   3, GAP, GAP,
    GAP, GAP, GAP,   1,   2,   4,   5, GAP,
    GAP, GAP,   6,   7,  10,  14,  15, GAP,
    GAP, GAP,   8,   9,  11,  16,  17, GAP,
    GAP, GAP, GAP,  12,  13,  18,  19, GAP,
     20,  21,  22,  23,  24,  25,  26,  27,
    GAP, GAP,  28,  29,  30,  31,  32,  33,
    GAP,  34,  35, GAP, GAP, GAP, GAP,  36,
  }},
  [SHAPE_FRIEZA3] = {8, 8, {
    GAP, GAP, GAP,   0,   1,   2, GAP, GAP,
    GAP, GAP,   9,  10,   3,  11,  12,  13,
    GAP, GAP,  14,  15,   4,  16,  17, GAP,
    GAP, GAP,  18,  19,   5,  20,  21,  22,
     26,  27,  23,   6,   7,   8,  24,  25,
    GAP, GAP,  28,  29,  30,  31,  38,  39,
    GAP, GAP,  32,  33,  34,  35,  40,  41,
    GAP,  36,  37, GAP, GAP, GAP, GAP,  42,
  }},
  [SHAPE_FRIEZA4] = {7, 5, {
    GAP, GAP,   0,   1,   2, GAP, GAP,
    GAP, GAP,   3,   4,   5,   6, GAP,
    GAP, GAP,   7,   8,   9,  10, GAP,
     11,  12,  13,  14,  15,  16, GAP,
    GAP,  19,  20, GAP, GAP,  17,  18,
  }},
  [SHAPE_KINGKAI] = {5, 5, {
    GAP,   0,   1,   2,   3,
    GAP,   4,   5,   6,   7,
      8,   9,  10,  11,  12,
    GAP,  13,  14,  15,  16,
    GAP,  17,  18,  19,  20,
  }},
  [SHAPE_GOKU] = {7, 6, {
    GAP, GAP,   0,   1,   2, GAP, GAP,
    GAP, GAP,   3,   4,   5,   6, GAP,
    GAP,   7,   8,   9,  10,  11, GAP,
    GAP,  12,  13,  18,  19,  20, GAP,
    GAP,  14,  15, GAP,  21,  22,  23,
     16,  17, GAP, GAP, GAP,  24,  25,
  }},
  [SHAPE_GOHAN] = {4, 4, {
    GAP,   0,   2, GAP,
    GAP,   1,   3, GAP,
      4,   5,   8,   9,
      6,   7, GAP,  10,
  }},
  [SHAPE_PICCOLO] = {7, 6, {
    GAP, GAP,   0,   1,   2, GAP, GAP,
    GAP,   3,   5,   6,   7,  11, GAP,
    GAP,   4,   8,   9,  10,  12, GAP,
    GAP,  13,  14,  19,  20,  21, GAP,
    GAP,  15,  16, GAP,  22,  23,  24,
     17,  18, GAP, GAP, GAP,  25,  26,
  }},
  [SHAPE_KRILLIN] = {4, 5, {
    GAP,   0,   1, GAP,
      2,   3,   4,   5,
      6,   7,  11,  12,
      8,   9,  13,  14,
     10, GAP, GAP,  15,
  }},
  [SHAPE_TIEN] = {7, 6, {
    GAP, GAP, GAP,   0,   1, GAP, GAP,
    GAP, GAP,   2,   3,   4,   5, GAP,
    GAP,   6,   7,   8,   9,  10, GAP,
    GAP,  11,  12,  17,  18,  19, GAP,
    GAP,  13,  14, GAP,  20,  21,  22,
     15,  16, GAP, GAP, GAP,  23,  24,
  }},
  [SHAPE_CHIAOTZU] = {4, 4, {
    GAP,   0,   1, GAP,
    GAP,   2,   3,   4,
      5,   6,   9,  10,
      7,   8, GAP,  11,
  }},
  [SHAPE_VEGETA] = {5, 6, {
    GAP, GAP,   0,   1, GAP,
    GAP,   3,   2,   4,   5,
    GAP,   6,   7,   8,   9,
    GAP,  10,  11,  12,  13,
    GAP,  14,  15,  18,  19,
     16,  17, GAP,  20,  21,
  }},
  [SHAPE_GOHAN16] = {4, 4, {
     32,  33,  34,  35,
     48,  49,  50,  51,
     36,  37,  38,  39,
     52,  53,  54,  55,
  }},
};
#undef GAP

#define RGB(r,g,b) ((r) | ((g)<<5) | ((b)<<10))
const uint16_t fighter_colors[COLOR_SET_COUNT][16] = {
  [COLORS_GURIN] = {
    RGB(31,26,31), RGB( 0, 0, 0), RGB(17,31,28), RGB(11,25,22),
    RGB( 5,19,16), RGB(27,22,20), RGB(24,18,17), RGB(21,15,14),
    RGB(15, 8, 7), RGB(11, 4, 3), RGB(31,31,31), RGB(21,21,21),
    RGB(15,15,15), RGB(24,19,31), RGB(21,16,28), RGB( 6, 9,14),
  },
  [COLORS_STROCK] = {
    RGB(31,26,31), RGB( 0, 0, 0), RGB(24,24, 0), RGB(17,17, 0),
    RGB(11,11, 0), RGB(24,14, 8), RGB(20,10, 4), RGB(16, 6, 0),
    RGB(17,12,21), RGB(13, 8,17), RGB(31,31,31), RGB(21,21,21),
    RGB(15,15,15), RGB(14,11,28), RGB(10, 7,24), RGB( 6, 9,14),
  },
  [COLORS_DODORIA] = {
    RGB(26,22,31), RGB( 0, 0, 0), RGB(31,18,31), RGB(29,14,27),
    RGB(27,10,23), RGB(28,21,10), RGB(24,17, 6), RGB(20,13, 2),
    RGB(18,14,27), RGB(14,10,23), RGB(31,31,31), RGB(21,21,21),
    RGB(15,15,15), RGB(10,11,18), RGB( 6, 8,11), RGB(28,12, 8),
  },
  [COLORS_GOMAN] = {
    RGB(26,22,31), RGB( 0, 0, 0), RGB(19,31,31), RGB(13,25,25),
    RGB( 7,19,19), RGB(31,17,13), RGB(28,12, 8), RGB(24, 8, 4),
    RGB(18,14,27), RGB(14,10,23), RGB(31,31,31), RGB(21,21,21),
    RGB(15,15,15), RGB(11,18,31), RGB( 7,14,27), RGB(28,12, 8),
  },
  [COLORS_APRICO] = {
    RGB(26,22,31), RGB( 0, 0, 0), RGB(31,27,20), RGB(25,21,14),
    RGB(19,15, 8), RGB(27,22,20), RGB(24,18,17), RGB(21,15,14),
    RGB(11,18,31), RGB( 7,14,27), RGB(31,31,31), RGB(21,21,21),
    RGB(15,15,15), RGB(15,21,14), RGB(11,17,10), RGB(28,12, 8),
  },
  [COLORS_ZARBON] = {
    RGB(11,18,31), RGB( 0, 0, 0), RGB(27,31,29), RGB(19,23,21),
    RGB(13,17,15), RGB(28,21,10), RGB(24,17, 6), RGB(20,13, 2),
    RGB(31,31,31), RGB(21,21,21), RGB(14,15,22), RGB(10,11,18),
    RGB( 6, 7,14), RGB(28,24,31), RGB(24,20,27), RGB( 9,27,12),
  },
  [COLORS_AVOCADO] = {
    RGB(27,31,31), RGB( 0, 0, 0), RGB(31,23,16), RGB(25,17, 9),
    RGB(18,10, 2), RGB(28,21,10), RGB(24,17, 6), RGB(20,13, 2),
    RGB(31,31,31), RGB(21,21,21), RGB(31, 0, 0), RGB(26, 0, 0),
    RGB(21, 0, 0), RGB(20,18,31), RGB(16,14,27), RGB(27,25, 2),
  },
  [COLORS_MANDARIN] = {
    RGB(27,31,31), RGB( 0, 0, 0), RGB(31,21,21), RGB(25,15,15),
    RGB(19, 9, 9), RGB(27,31,24), RGB(23,27,20), RGB(20,23,17),
    RGB(31,31,31), RGB(21,21,21), RGB( 0,21,21), RGB( 0,18,18),
    RGB( 0,15,15), RGB( 0,10,21), RGB( 0, 6,17), RGB(14,19,27),
  },
  [COLORS_KINGKAI] = {
    RGB(31,31,24), RGB( 0, 0, 0), RGB(24,28,31), RGB(17,21,24),
    RGB(11,15,18), RGB(31,10,14), RGB(27, 6,10), RGB(23, 2, 6),
    RGB(31,27,27), RGB(27,23,23), RGB(31,31,31), RGB(21,21,21),
    RGB( 9,21,14), RGB(15,15,15), RGB(12,12,12), RGB(31,26, 0),
  },
  [COLORS_JAN] = {
    RGB(31,19,25), RGB( 0, 0, 0), RGB(31,31,31), RGB(21,21,21),
    RGB(15,15,15), RGB(23,21,19), RGB(20,18,16), RGB(17,15,13),
    RGB(12,14,12), RGB( 8,10, 8), RGB(31,31,31), RGB(21,21,21),
    RGB(15,15,15), RGB( 9, 7,15), RGB(23,30,31), RGB(16,21,26),
  },
  [COLORS_MARIGAN] = {
    RGB(31,19,25), RGB( 0, 0, 0), RGB(25,26, 0), RGB(19,20, 0),
    RGB(13,14, 0), RGB(31,24,14), RGB(27,20,10), RGB(23,16, 6),
    RGB(23,12, 7), RGB(20, 8, 3), RGB(31,31,31), RGB(21,21,21),
    RGB(15,15,15), RGB(31,31, 7), RGB(31,13, 0), RGB(25, 7, 0),
  },
  [COLORS_JEICE] = {
    RGB(28,29,29), RGB( 0, 0, 0), RGB(31,11,16), RGB(26, 6,11),
    RGB(21, 0, 6), RGB(28,21,10), RGB(24,17, 6), RGB(20,13, 2),
    RGB( 6, 8,11), RGB( 0, 2, 4), RGB(31,31,31), RGB(21,21,21),
    RGB(15,15,15), RGB(31,31,31), RGB(21,21,21), RGB(15,15,15),
  },
  [COLORS_PANIRA] = {
    RGB(28,29,29), RGB( 0, 0, 0), RGB(26,29,31), RGB(20,23,25),
    RGB(14,17,19), RGB(31,19,17), RGB(27,15,13), RGB(23,11, 9),
    RGB(27, 5, 0), RGB(22, 0, 0), RGB(31,31,31), RGB(21,21,21),
    RGB(15,15,15), RGB(20,31, 0), RGB(16,26, 0), RGB(11,21, 0),
  },
  [COLORS_YAJIROBE] = {
    RGB(31,26,31), RGB( 0, 0, 0), RGB(31,23,16), RGB(25,17, 9),
    RGB(18,10, 2), RGB( 8,18,21), RGB( 5,15,18), RGB( 2,12,15),
    RGB( 6, 8,10), RGB( 4, 6, 8), RGB( 2, 4, 6), RGB(27,26,19),
    RGB(23,13, 0), RGB(25,25,25), RGB(21,22,23), RGB(31,31,31),
  },
  [COLORS_DENDE] = {
    RGB(31,31,24), RGB( 0, 0, 0), RGB(13,28,16), RGB( 4,19, 7),
    RGB(28,18, 5), RGB(22,12, 0), RGB(10,25,10), RGB( 4,17, 4),
    RGB(31,31,31), RGB(21,21,21), RGB( 0, 0, 0), RGB( 0, 0, 0),
    RGB( 0, 0, 0), RGB( 0, 0, 0), RGB( 0, 0, 0), RGB( 0, 0, 0),
  },
  [COLORS_KRILLIN] = {
    RGB( 0, 0,31), RGB( 0, 0, 0), RGB(31,23,16), RGB(25,17, 9),
    RGB(18,10, 2), RGB(31,29, 0), RGB(31,24, 0), RGB(31,17, 0),
    RGB(11,15,28), RGB( 7, 8,20), RGB(31,31,31), RGB(21,21,21),
    RGB(31, 0, 0), RGB(28,14,12), RGB( 0, 0, 0), RGB( 0, 0, 0),
  },
  [COLORS_TIEN] = {
    RGB( 0, 0,31), RGB( 0, 0, 0), RGB(31,23,16), RGB(25,17, 9),
    RGB(18,10, 2), RGB(10,25,10), RGB( 4,17, 4), RGB( 0,12, 0),
    RGB(31, 6, 4), RGB(28, 6, 4), RGB(31,28, 0), RGB(26,22, 0),
    RGB(31,31,31), RGB(21,21,21), RGB(15,15,15), RGB( 0, 0, 0),
  },
  [COLORS_YAMCHA] = {
    RGB( 0, 0,31), RGB( 0, 0, 0), RGB(31,23,16), RGB(25,17, 9),
    RGB(18,10, 2), RGB(31,29, 0), RGB(31,24, 0), RGB(31,17, 0),
    RGB(11,15,28), RGB( 7, 8,20), RGB(31,31,31), RGB(21,21,21),
    RGB(28,14,12), RGB(31, 0, 0), RGB( 0, 0, 0), RGB( 0, 0, 0),
  },
  [COLORS_CHIAOTZU] = {
    RGB( 0, 0,31), RGB( 0, 0, 0), RGB(31,31,31), RGB(21,21,21),
    RGB(15,15,15), RGB(10,25,10), RGB( 4,17, 4), RGB( 0,12, 0),
    RGB(31, 6, 4), RGB(28, 6, 4), RGB(31,28, 0), RGB(26,22, 0),
    RGB(26,30,31), RGB(19,22,26), RGB(13,16,22), RGB( 0, 0, 0),
  },
  [COLORS_MUSU] = {
    RGB(28,29,29), RGB( 0, 0, 0), RGB(31,23,16), RGB(25,17, 9),
    RGB(18,10, 2), RGB(28,18, 5), RGB(23,13, 0), RGB(19,10, 0),
    RGB( 9,13, 4), RGB( 5, 9, 0), RGB(31,31,31), RGB(21,21,21),
    RGB(15,15,15), RGB(17,18,31), RGB(14,15,28), RGB( 9,10,23),
  },
  [COLORS_NAIL] = {
    RGB(31,31,24), RGB( 0, 0, 0), RGB(13,28,16), RGB( 4,19, 7),
    RGB(30, 8, 3), RGB(21,21,21), RGB(31,31,31), RGB(15,15,15),
    RGB(12,18,26), RGB( 7,13,21), RGB(31,24, 0), RGB(24,17, 0),
    RGB(28,18, 5), RGB(23,13, 0), RGB(31,31,31), RGB(21,21,21),
  },
  [COLORS_FRIEZA4] = {
    RGB(23,21,27), RGB( 0, 0, 0), RGB(31,31,31), RGB(21,21,21),
    RGB(15,15,15), RGB(27,25,30), RGB(20, 8,30), RGB(16, 4,26),
    RGB(21, 6, 9), RGB(31,30, 7), RGB( 9, 9, 9), RGB( 0, 0, 0),
    RGB( 0, 0, 0), RGB( 0, 0, 0), RGB( 0, 0, 0), RGB( 0, 0, 0),
  },
  [COLORS_CUI] = {
    RGB(31,26,31), RGB( 0, 0, 0), RGB(23,22,31), RGB(17,16,25),
    RGB(11,10,19), RGB(31,24, 0), RGB(27,20, 0), RGB(23,16, 0),
    RGB( 6,10,14), RGB( 3, 7,11), RGB(31,31,31), RGB(21,21,21),
    RGB(15,15,15), RGB(17,27,17), RGB(14,24,14), RGB( 6, 9,14),
  },
  [COLORS_PEACH] = {
    RGB(31,28,25), RGB( 0, 0, 0), RGB(31,24,31), RGB(25,18,25),
    RGB(19,12,19), RGB(22,18, 0), RGB(18,14, 0), RGB(14,10, 0),
    RGB(17,17,23), RGB(13,13,18), RGB(10,13,16), RGB( 7,10,13),
    RGB( 0, 0, 0), RGB(31,31,31), RGB(21,21,21), RGB(10,19, 0),
  },
  [COLORS_ORLEN] = {
    RGB(28,29,29), RGB( 0, 0, 0), RGB(31,23, 0), RGB(25,17, 0),
    RGB(19,11, 0), RGB(24,14, 8), RGB(20,10, 4), RGB(16, 6, 0),
    RGB( 9,14,19), RGB( 5,10,15), RGB(31,31,31), RGB(21,21,21),
    RGB(15,15,15), RGB(31,31,31), RGB(21,21,21), RGB(22,10,14),
  },
  [COLORS_BANAN] = {
    RGB(31,28,25), RGB( 0, 0, 0), RGB(28,28,31), RGB(21,21,24),
    RGB(16,16,19), RGB(28,21,10), RGB(24,17, 6), RGB(20,13, 2),
    RGB( 9,15,23), RGB( 6,12,20), RGB(10,12,21), RGB( 7, 9,18),
    RGB( 2, 4,13), RGB(31,31,31), RGB(21,21,21), RGB(31,26, 4),
  },
  [COLORS_GUREPPU] = {
    RGB(31,28,25), RGB( 0, 0, 0), RGB(27,31,24), RGB(21,25,18),
    RGB(16,19,13), RGB(28,18, 2), RGB(23,14, 2), RGB(19,10, 0),
    RGB( 4, 6,13), RGB( 0, 2, 9), RGB(29,13,15), RGB(26,10,12),
    RGB(22, 6, 8), RGB(31,31,31), RGB(21,21,21), RGB(20,11,25),
  },
  [COLORS_GINYU] = {
    RGB(27,31,31), RGB( 0, 0, 0), RGB(31,24,31), RGB(25,18,25),
    RGB(19,12,19), RGB(28,21,10), RGB(24,17, 6), RGB(20,13, 2),
    RGB( 5, 7, 9), RGB( 0, 2, 4), RGB(31,31,31), RGB(21,21,21),
    RGB(15,15,15), RGB( 6,10,13), RGB(28,14,12), RGB( 0, 0, 0),
  },
  [COLORS_MIRUGA] = {
    RGB(27,31,31), RGB( 0, 0, 0), RGB(18,16,10), RGB(13,11, 5),
    RGB( 8, 6, 0), RGB(31,25,19), RGB(27,21,15), RGB(22,17,11),
    RGB(11, 6, 0), RGB( 8, 3, 0), RGB(31,31,31), RGB(21,21,21),
    RGB(15,15,15), RGB(15,16,17), RGB(28,14,12), RGB( 0, 0, 0),
  },
  [COLORS_RAKUTO] = {
    RGB(27,31,31), RGB( 0, 0, 0), RGB(31,31,17), RGB(25,25,11),
    RGB(19,19, 5), RGB(24,14, 8), RGB(20,10, 4), RGB(16, 6, 0),
    RGB( 7,12, 8), RGB( 4, 9, 5), RGB(31,31,31), RGB(21,21,21),
    RGB(15,15,15), RGB(13, 4,13), RGB(28,14,12), RGB( 0, 0, 0),
  },
  [COLORS_FRIEZA1] = {
    RGB(23,21,27), RGB( 0, 0, 0), RGB(31,26,31), RGB(24,18,24),
    RGB(31,19,24), RGB(25,13,18), RGB(28,21,10), RGB(24,17, 6),
    RGB(20,13, 2), RGB(10,11,18), RGB( 6, 8,11), RGB(31,31,31),
    RGB(21,21,21), RGB(27,25,30), RGB(20, 8,30), RGB(16, 4,26),
  },
  [COLORS_FRIEZA2] = {
    RGB(23,21,27), RGB( 0, 0, 0), RGB(31,26,31), RGB(24,18,24),
    RGB(31,19,24), RGB(25,13,18), RGB(28,21,10), RGB(24,17, 6),
    RGB(15,15,15), RGB(10,11,18), RGB( 6, 8,11), RGB(31,31,31),
    RGB(21,21,21), RGB(27,25,30), RGB(20, 8,30), RGB(16, 4,26),
  },
  [COLORS_FRIEZA3] = {
    RGB(23,21,27), RGB( 0, 0, 0), RGB(31,26,31), RGB(24,18,24),
    RGB(31,19,24), RGB(25,13,18), RGB(28,21,10), RGB(24,17, 6),
    RGB(15,15,15), RGB(10,11,18), RGB( 6, 8,11), RGB(31,31,31),
    RGB(21,21,21), RGB(27,25,30), RGB(20, 8,30), RGB(16, 4,26),
  },
  [COLORS_MAIMA] = {
    RGB(25,31,25), RGB( 0, 0, 0), RGB(13,28,16), RGB( 4,19, 7),
    RGB(30, 8, 3), RGB(30,26,15), RGB(26,22,11), RGB(23,19, 8),
    RGB(31,31,31), RGB(21,21,21), RGB(31,24, 0), RGB(24,17, 0),
    RGB(28,18, 5), RGB(23,13, 0), RGB( 9,16,25), RGB( 6,13,22),
  },
  [COLORS_GULDO] = {
    RGB(31,26,31), RGB( 0, 0, 0), RGB(18,27,21), RGB(11,20,14),
    RGB( 5,14, 8), RGB(28,21,10), RGB(24,17, 6), RGB(20,13, 2),
    RGB( 6, 8,11), RGB( 0, 2, 4), RGB(31,31,31), RGB(21,21,21),
    RGB(15,15,15), RGB( 0, 0, 0), RGB(28,14,12), RGB(28,14,12),
  },
  [COLORS_NAPPA] = {
    RGB( 0, 0,31), RGB( 0, 0, 0), RGB(31,23,16), RGB(25,17, 9),
    RGB(18,10, 2), RGB(28,21,10), RGB(24,17, 6), RGB(20,13, 2),
    RGB( 7, 9,15), RGB( 4, 6,11), RGB(31,31,31), RGB(21,21,21),
    RGB(15,15,15), RGB(16,10, 0), RGB( 0, 0, 0), RGB( 0, 0, 0),
  },
  [COLORS_VEGETA] = {
    RGB( 0, 0,31), RGB( 0, 0, 0), RGB(31,23,16), RGB(25,17, 9),
    RGB(18,10, 2), RGB(28,21,10), RGB(24,17, 6), RGB(20,13, 2),
    RGB(11,15,28), RGB( 7, 8,20), RGB( 2, 3,14), RGB(31,31,31),
    RGB(21,21,21), RGB(15,15,15), RGB( 0, 0, 0), RGB( 0, 0, 0),
  },
  [COLORS_VEGETA75] = {
    RGB( 0, 0,31), RGB( 0, 0, 0), RGB(31,23,16), RGB(25,17, 9),
    RGB(18,10, 2), RGB(28,21,10), RGB(24,17, 6), RGB(20,13, 2),
    RGB(11,15,28), RGB( 7, 8,20), RGB( 2, 3,14), RGB(31,31,31),
    RGB(21,21,21), RGB(15,15,15), RGB(31,31, 0), RGB(31,14, 4),
  },
  [COLORS_LEMON] = {
    RGB(28,29,29), RGB( 0, 0, 0), RGB(16,27, 0), RGB(10,21, 0),
    RGB( 4,15, 0), RGB(31,25,19), RGB(27,21,15), RGB(22,17,11),
    RGB(14, 9,18), RGB(10, 5,14), RGB(31,31,31), RGB(21,21,21),
    RGB(15,15,15), RGB(13,21,30), RGB( 9,17,26), RGB(31,15, 0),
  },
  [COLORS_APPULE] = {
    RGB(28,29,29), RGB( 0, 0, 0), RGB(27,25,31), RGB(21,18,25),
    RGB(15,12,19), RGB(28,21,10), RGB(24,17, 6), RGB(20,13, 2),
    RGB( 9,11,20), RGB( 4, 6,15), RGB(31,31,31), RGB(21,21,21),
    RGB(15,15,15), RGB(31,31,31), RGB(21,21,21), RGB(31,26, 2),
  },
  [COLORS_GOKU] = {
    RGB( 0, 0,31), RGB( 0, 0, 0), RGB(31,23,16), RGB(25,17, 9),
    RGB(18,10, 2), RGB(31,29, 0), RGB(31,22, 0), RGB(31,16, 0),
    RGB(11,15,28), RGB( 7, 8,20), RGB(31, 9, 0), RGB(31,27, 5),
    RGB(31,31,31), RGB( 0, 0, 0), RGB( 0, 0, 0), RGB( 0, 0, 0),
  },
  [COLORS_GOKU59] = {
    RGB( 0, 0,31), RGB( 0, 0, 0), RGB(31,23,16), RGB(25,17, 9),
    RGB(18,10, 2), RGB(31,29, 0), RGB(31,24, 0), RGB(31,17, 0),
    RGB(10,14,23), RGB( 5,10,19), RGB(31, 9, 0), RGB(31,27, 5),
    RGB(31,31,31), RGB( 0, 0,31), RGB(31,31,20), RGB(24,20, 2),
  },
  [COLORS_PICCOLO] = {
    RGB(31,31,24), RGB( 0, 0, 0), RGB(13,28,16), RGB( 4,19, 7),
    RGB(30, 8, 3), RGB(21,16,27), RGB(15,10,21), RGB( 9, 4,15),
    RGB(12,18,26), RGB( 7,13,21), RGB(31,24, 0), RGB(24,17, 0),
    RGB(28,18, 5), RGB(23,13, 0), RGB(31,31,31), RGB(21,21,21),
  },
  [COLORS_TSUMURI] = {
    RGB(25,31,25), RGB( 0, 0, 0), RGB(13,28,16), RGB( 4,19, 7),
    RGB(30, 8, 3), RGB(28,18, 5), RGB(23,13, 0), RGB(19, 9, 0),
    RGB(31,31,31), RGB(25,25,25), RGB(31,24, 0), RGB(24,17, 0),
    RGB(28,26,19), RGB(25,23,16), RGB(31,31,31), RGB(25,25,25),
  },
  [COLORS_RADITZ] = {
    RGB( 0, 0,31), RGB( 0, 0, 0), RGB(31,23,16), RGB(25,17, 9),
    RGB(18,10, 2), RGB(28,21,10), RGB(24,17, 6), RGB(20,13, 2),
    RGB( 7, 9,15), RGB( 4, 6,11), RGB(31,31,31), RGB(21,21,21),
    RGB(15,15,15), RGB(12,24, 0), RGB(14,30, 0), RGB(18,30,21),
  },
  [COLORS_SAIBAMAN] = {
    RGB(31,27,31), RGB( 0, 0, 0), RGB(26,31, 6), RGB(21,25, 0),
    RGB(15,19, 0), RGB(18,25, 6), RGB(13,20, 0), RGB( 8,14, 0),
    RGB(27,30,30), RGB(31,11,12), RGB(31, 0, 0), RGB( 0, 0, 0),
    RGB( 0, 0, 0), RGB( 0, 0, 0), RGB( 0, 0, 0), RGB( 0, 0, 0),
  },
  [COLORS_TENNENMAN] = {
    RGB(31,27,31), RGB( 0, 0, 0), RGB(31,24,28), RGB(25,18,22),
    RGB(19,12,16), RGB(19,24,29), RGB(13,18,23), RGB( 7,12,17),
    RGB(31,15, 0), RGB(31,31, 0), RGB(31, 0, 0), RGB( 0, 0, 0),
    RGB( 0, 0, 0), RGB( 0, 0, 0), RGB( 0, 0, 0), RGB( 0, 0, 0),
  },
  [COLORS_JINKOMAN] = {
    RGB(31,27,31), RGB( 0, 0, 0), RGB(29,29,29), RGB(23,23,23),
    RGB(17,17,17), RGB(14,14,14), RGB(10,10,10), RGB( 6, 6, 6),
    RGB(27,29,31), RGB(20,24,31), RGB( 0, 0, 0), RGB( 0, 0, 0),
    RGB( 0, 0, 0), RGB( 0, 0, 0), RGB( 0, 0, 0), RGB( 0, 0, 0),
  },
  [COLORS_KYUKONMAN] = {
    RGB(31,27,31), RGB( 0, 0, 0), RGB(31,25, 5), RGB(26,19, 0),
    RGB(21,13, 0), RGB(31,20, 9), RGB(27,16, 5), RGB(23,12, 1),
    RGB(27,29,31), RGB(31, 6,10), RGB( 9, 4, 1), RGB( 0, 0, 0),
    RGB( 0, 0, 0), RGB( 0, 0, 0), RGB( 0, 0, 0), RGB( 0, 0, 0),
  },
  [COLORS_KAIWAREMAN] = {
    RGB(31,27,31), RGB( 0, 0, 0), RGB(22,27,31), RGB(17,22,26),
    RGB(11,16,20), RGB( 9,17,30), RGB( 3,11,24), RGB( 0, 6,19),
    RGB(27,29,31), RGB( 0,26,31), RGB( 7,10,13), RGB( 0, 0, 0),
    RGB( 0, 0, 0), RGB( 0, 0, 0), RGB( 0, 0, 0), RGB( 0, 0, 0),
  },
  [COLORS_COPYMAN] = {
    RGB(31,27,31), RGB( 0, 0, 0), RGB( 6, 6, 6), RGB(10,10,10),
    RGB(14,14,14), RGB( 6, 6, 6), RGB(10,10,10), RGB(14,14,14),
    RGB(23,23,23), RGB(31,31, 0), RGB( 0, 0, 0), RGB( 0, 0, 0),
    RGB( 0, 0, 0), RGB( 0, 0, 0), RGB( 0, 0, 0), RGB( 0, 0, 0),
  },
  [COLORS_GOHAN] = {
    RGB(31,31,24), RGB( 0, 0, 0), RGB(31,23,16), RGB(25,17, 9),
    RGB(18,10, 2), RGB(21,16,27), RGB(15,10,21), RGB( 9, 4,15),
    RGB(31, 8, 1), RGB(26, 5, 1), RGB(31,31,31), RGB(21,21,21),
    RGB(28,18, 5), RGB(23,13, 0), RGB( 0, 0, 0), RGB( 0, 0, 0),
  },
  [COLORS_GOHAN63] = {
    RGB( 0, 0,31), RGB( 0, 0, 0), RGB(31,23,16), RGB(25,17, 9),
    RGB(18,10, 2), RGB(10,25,10), RGB( 6,19, 6), RGB( 3,16, 3),
    RGB(31, 6, 4), RGB(28, 6, 4), RGB(31,28, 0), RGB(26,22, 0),
    RGB(31,31,31), RGB(21,21,21), RGB(15,15,15), RGB(16,10, 0),
  },
  [COLORS_PURIN] = {
    RGB(31,26,31), RGB( 0, 0, 0), RGB(31,26,13), RGB(26,21, 8),
    RGB(21,16, 3), RGB(15,11, 7), RGB(12, 8, 4), RGB( 9, 5, 1),
    RGB( 5, 7,10), RGB( 2, 4, 7), RGB(31,31,31), RGB(21,21,21),
    RGB(15,15,15), RGB( 0, 0, 0), RGB(25,11,11), RGB( 0, 0, 0),
  },
  [COLORS_ZERA] = {
    RGB(31,26,31), RGB( 0, 0, 0), RGB(31,16,23), RGB(25,10,17),
    RGB(19, 4,11), RGB(24,15, 8), RGB(21,12, 5), RGB(18, 9, 2),
    RGB(10,12,25), RGB( 6, 8,20), RGB(31,31,31), RGB(21,21,21),
    RGB(15,15,15), RGB( 0, 0, 0), RGB(28,14,12), RGB( 0, 0, 0),
  },
  [COLORS_RECOOME] = {
    RGB(27,25,30), RGB( 0, 0, 0), RGB(31,27,20), RGB(25,21,14),
    RGB(19,15, 8), RGB(28,21,10), RGB(24,17, 6), RGB(20,13, 2),
    RGB( 6, 8,11), RGB( 0, 2, 4), RGB(31,31,31), RGB(21,21,21),
    RGB(15,15,15), RGB(31,15, 0), RGB(27, 0, 0), RGB(28,14,12),
  },
  [COLORS_AASU] = {
    RGB(27,25,30), RGB( 0, 0, 0), RGB(31,21,27), RGB(25,15,21),
    RGB(19, 9,15), RGB(31,24,14), RGB(27,20,10), RGB(23,16, 6),
    RGB(17,12,21), RGB(13, 8,17), RGB(31,31,31), RGB(21,21,21),
    RGB(15,15,15), RGB(17,12, 5), RGB(12, 7, 0), RGB(28,14,12),
  },
  [COLORS_SOFUTO] = {
    RGB(27,25,30), RGB( 0, 0, 0), RGB(27,31,31), RGB(21,25,25),
    RGB(15,19,19), RGB(28,18, 5), RGB(23,13, 0), RGB(19,10, 0),
    RGB(21,14,25), RGB(18,11,22), RGB(31,31,31), RGB(21,21,21),
    RGB(15,15,15), RGB(24,31,23), RGB(20,27,19), RGB(28,14,12),
  },
  [COLORS_BUBBLES] = {0x7f5f,0,0x00eb,0x0190,0x367a,0x21d5,0x0d30,0x08fa},
  [COLORS_BURTER] = {
    RGB(31,19,25), RGB( 0, 0, 0), RGB(19,25,31), RGB(13,19,25),
    RGB( 7,13,19), RGB(28,21,10), RGB(24,17, 6), RGB(20,13, 2),
    RGB( 6, 8,11), RGB( 0, 2, 4), RGB(31,31,31), RGB(21,21,21),
    RGB(15,15,15), RGB(31, 0, 0), RGB(31,31, 7), RGB(26,23, 4),
  },
};
#undef RGB

static const char *const pixel_rows[TILE_BLOCK_COUNT][8] = {
#include "fighter_tiles.inc"
#include "action_tiles.inc"
};

/* The recap shows the front view last. The sheet starts with it.
 * Skip transparent tiles except for the spacer in the back view. */
static unsigned read_turn(unsigned angle, SpriteTile *tiles, unsigned capacity) {
  const char (*image)[33] = recapGoku[(angle+6)%7];
  unsigned count = 0;
  for(unsigned y = 0; y < 56; y += 8)
    for(unsigned x = 0; x < 32; x += 8) {
      SpriteTile tile;
      bool visible = angle == 6 && y == 24 && x == 0;
      for(unsigned row = 0; row < 8; row++)
        for(unsigned col = 0; col < 8; col++) {
          char ink = image[y+row][x+col];
          if(ink != '.' && (ink < 'A' || ink > 'O')) return 0;
          tile[row][col] = ink == '.' ? 0 : ink-'A'+1;
          if(ink != '.') visible = true;
        }
      if(!visible) continue;
      if(count >= capacity) return 0;
      memcpy(tiles[count++],tile,sizeof tile);
    }
  return count;
}

unsigned read_sprite_block(unsigned block, SpriteTile *tiles, unsigned capacity) {
  if(!tiles || block >= TILE_BLOCK_COUNT) return 0;
  if(block >= GOKU_TURN_0 && block <= GOKU_TURN_6)
    return read_turn(block-GOKU_TURN_0,tiles,capacity);
  if(capacity > MAX_BLOCK_TILES) capacity = MAX_BLOCK_TILES;
  return read_tile_strip(pixel_rows[block], tiles, capacity, 16);
}

unsigned base_fighter_sheet(unsigned sheet) {
  if(sheet == SHEET_GOHAN16) return SHEET_GOHAN;
  if(sheet == SHEET_VEGETA17) return SHEET_VEGETA;
  return sheet;
}

unsigned read_fighter_pose(unsigned sheet, unsigned slot, SpriteTile *tiles, unsigned capacity) {
  if(!tiles || sheet >= SHEET_COUNT || slot >= SHEET_SLOTS) return 0;
  sheet = base_fighter_sheet(sheet);
  unsigned drawing = fighter_sheets[sheet][slot];
  if(!drawing || drawing >= DRAWING_COUNT) return 0;
  const FighterPose *pose = &drawings[drawing];
  unsigned used = 0;
  for(unsigned i = 0; i < pose->count; i++) {
    unsigned size = read_sprite_block(pose->blocks[i],tiles+used,capacity-used);
    if(!size) return 0;
    used += size;
  }
  return used;
}

bool upload_pose(PoseBank *bank, unsigned sheet, unsigned slot) {
  if(!bank) return false;
  unsigned count = read_fighter_pose(sheet,slot,bank->tiles,MAX_POSE_TILES);
  if(!count) return false;
  if(count > bank->loaded) bank->loaded = count;
  return true;
}

bool load_enemy_art(EnemyArt *art, unsigned type) {
  if(!art) return false;
  art->count = 0;
  if(type >= REV1_ENEMIES) return false;
  FighterSprite sprite = fighter_sprites[type];
  if(!sprite.shape || !sprite.colors || sprite.colors >= COLOR_SET_COUNT ||
     sprite.sheet >= SHEET_COUNT) return false;
  unsigned used = read_fighter_pose(sprite.sheet,POSE_STAND,art->pixels,64);
  if(!used) return false;
  memcpy(art->colors, fighter_colors[sprite.colors], sizeof art->colors);
  art->count = used;
  return true;
}
