#include "portraits.h"
#include "graphics.h"
#include <string.h>

/* Each row identifies a drawing and a palette by the first speaker
 * that uses it. These references go directly to the art, without
 * traversing a chain of speaker aliases. */
const PortraitSource portrait_sources[ACTOR_PALETTES] = {
  [F_GOKU] = {F_GOKU, F_GOKU},
  [F_PICCOLO] = {F_PICCOLO, F_PICCOLO},
  [F_RADITZ] = {F_RADITZ, F_RADITZ},
  [F_KAIWAREMAN] = {F_KAIWAREMAN, F_KAIWAREMAN},
  [F_KYUKONMAN] = {F_KAIWAREMAN, F_KYUKONMAN},
  [F_COPYMAN] = {F_KAIWAREMAN, F_COPYMAN},
  [F_SAIBAMAN] = {F_KAIWAREMAN, F_SAIBAMAN},
  [F_TENNENMAN] = {F_KAIWAREMAN, F_TENNENMAN},
  [F_JINKOMAN] = {F_KAIWAREMAN, F_JINKOMAN},
  [F_GOHAN] = {F_GOHAN, F_GOKU},
  [F_KRILLIN] = {F_KRILLIN, F_GOKU},
  [F_TIEN] = {F_TIEN, F_GOKU},
  [F_YAMCHA] = {F_YAMCHA, F_GOKU},
  [F_CHIAOTZU] = {F_CHIAOTZU, F_GOKU},
  [F_NAPPA] = {F_NAPPA, F_NAPPA},
  [F_VEGETA] = {F_VEGETA, F_GOKU},
  [F_GOHAN16] = {F_GOHAN16, F_GOHAN16},
  [F_VEGETA17] = {F_VEGETA17, F_VEGETA17},
  [F_APPULE] = {F_APPULE, F_APPULE},
  [F_LEMON] = {F_APPULE, F_LEMON},
  [F_ORLEN] = {F_APPULE, F_ORLEN},
  [F_BANAN] = {F_BANAN, F_BANAN},
  [F_GUREPPU] = {F_BANAN, F_GUREPPU},
  [F_PEACH] = {F_BANAN, F_PEACH},
  [F_CUI] = {F_CUI, F_CUI},
  [F_GURIN] = {F_CUI, F_GURIN},
  [F_STROCK] = {F_CUI, F_STROCK},
  [F_DODORIA] = {F_DODORIA, F_DODORIA},
  [F_GOMAN] = {F_DODORIA, F_GOMAN},
  [F_APRICO] = {F_DODORIA, F_APRICO},
  [F_ZARBON] = {F_ZARBON, F_ZARBON},
  [F_ZARBONCHANGED] = {F_ZARBONCHANGED, F_ZARBON},
  [F_AVOCADO] = {F_ZARBONCHANGED, F_AVOCADO},
  [F_MANDARIN] = {F_ZARBONCHANGED, F_MANDARIN},
  [F_NAIL] = {F_NAIL, F_PICCOLO},
  [F_TSUMURI] = {F_TSUMURI, F_PICCOLO},
  [F_MAIMA] = {F_MAIMA, F_PICCOLO},
  [F_GULDO] = {F_GULDO, F_GULDO},
  [F_ZERA] = {F_GULDO, F_ZERA},
  [F_PURIN] = {F_GULDO, F_PURIN},
  [F_RECOOME] = {F_RECOOME, F_RECOOME},
  [F_AASU] = {F_RECOOME, F_AASU},
  [F_SOFUTO] = {F_RECOOME, F_SOFUTO},
  [F_BURTER] = {F_BURTER, F_BURTER},
  [F_MARIGAN] = {F_BURTER, F_MARIGAN},
  [F_JAN] = {F_BURTER, F_JAN},
  [F_JEICE] = {F_JEICE, F_JEICE},
  [F_PANIRA] = {F_JEICE, F_PANIRA},
  [F_MUSU] = {F_JEICE, F_MUSU},
  [F_GINYU] = {F_GINYU, F_GINYU},
  [F_MIRUGA] = {F_GINYU, F_MIRUGA},
  [F_RAKUTO] = {F_GINYU, F_RAKUTO},
  [F_KINGKAI] = {F_KINGKAI, F_KINGKAI},
  [F_FRIEZA1] = {F_FRIEZA1, F_FRIEZA1},
  [F_FRIEZA2] = {F_FRIEZA2, F_FRIEZA1},
  [F_FRIEZA3] = {F_FRIEZA3, F_FRIEZA1},
  [F_FRIEZA4] = {F_FRIEZA4, F_FRIEZA1},
  [F_GOKU57] = {F_GOKU, F_GOKU},
  [F_GOKU58] = {F_GOKU, F_GOKU},
  [F_GOKU59] = {F_GOKU59, F_GOKU},
  [F_GOKU60] = {F_GOKU59, F_GOKU},
  [F_PICCOLO61] = {F_PICCOLO, F_PICCOLO},
  [F_PICCOLO62] = {F_PICCOLO, F_PICCOLO},
  [F_GOHAN63] = {F_GOHAN63, F_GOKU},
  [F_KRILLIN64] = {F_VEGETA, F_GOKU},
  [F_KRILLIN65] = {F_KRILLIN, F_GOKU},
  [F_GOHAN66] = {F_GOHAN, F_GOKU},
  [F_KRILLIN67] = {F_KRILLIN, F_GOKU},
  [F_TIEN68] = {F_TIEN, F_GOKU},
  [F_YAMCHA69] = {F_YAMCHA, F_GOKU},
  [F_CHIAOTZU70] = {F_CHIAOTZU, F_GOKU},
  [F_TIEN71] = {F_TIEN, F_GOKU},
  [F_YAMCHA72] = {F_YAMCHA, F_GOKU},
  [F_CHIAOTZU73] = {F_CHIAOTZU, F_GOKU},
  [F_VEGETA74] = {F_VEGETA, F_GOKU},
  [F_VEGETA75] = {F_VEGETA75, F_GOKU},
  [F_GOHAN76] = {F_GOHAN16, F_GOHAN76},
  [F_GOHAN77] = {F_GOHAN16, F_GOHAN16},
  [F_FRIEZA78] = {F_FRIEZA1, F_FRIEZA1},
  [F_VEGETA79] = {F_VEGETA17, F_VEGETA79},
  [F_VEGETA80] = {F_VEGETA, F_GOKU},
  [F_RADITZ81] = {F_RADITZ, F_RADITZ},
  [F_UNKNOWN82] = {F_RADITZ, F_RADITZ},
  [F_YAJIROBE] = {F_YAJIROBE, F_YAJIROBE},
  [F_CARGO] = {F_CARGO, F_PICCOLO},
  [F_GRAVITY1] = {F_GRAVITY1, F_GRAVITY1},
  [F_GRAVITY2] = {F_GRAVITY1, F_GRAVITY1},
  [F_GRAVITY3] = {F_GRAVITY1, F_GRAVITY1},
  [F_GRAVITY4] = {F_GRAVITY1, F_GRAVITY1},
  [F_GRAVITY5] = {F_GRAVITY1, F_GRAVITY1},
  [F_GRAVITY6] = {F_GRAVITY1, F_GRAVITY1},
  [F_GRAVITY7] = {F_GRAVITY1, F_GRAVITY1},
  [F_GRAVITY8] = {F_GRAVITY1, F_GRAVITY1},
  [F_GRAVITY9] = {F_GRAVITY1, F_GRAVITY1},
  [F_GRAVITY10] = {F_GRAVITY1, F_GRAVITY1},
  [F_GRAVITY11] = {F_GRAVITY1, F_GRAVITY1},
  [F_RADITZ96] = {F_RADITZ, F_RADITZ},
  [F_DENDE] = {F_CARGO, F_PICCOLO},
  [F_GINYU98] = {F_GOKU, F_GOKU},
  [F_FRIEZA99] = {F_FRIEZA1, F_FRIEZA1},
  [F_FRIEZA100] = {F_FRIEZA3, F_FRIEZA1},
  [F_PICCOLO101] = {F_KRILLIN, F_PICCOLO},
  [F_GOHAN102] = {F_GOHAN63, F_GOKU},
  [F_NAIL103] = {F_NAIL, F_PICCOLO},
  [F_FRIEZA104] = {F_FRIEZA4, F_FRIEZA1},
  [PORTRAIT_ELDER] = {PORTRAIT_ELDER, PORTRAIT_ELDER},
  [PORTRAIT_ROSHI] = {PORTRAIT_ROSHI, PORTRAIT_ROSHI},
  [PORTRAIT_LAVENDER_HAIR_107] = {PORTRAIT_LAVENDER_HAIR_107, PORTRAIT_LAVENDER_HAIR_107},
  [PORTRAIT_POPO] = {PORTRAIT_POPO, PORTRAIT_POPO},
  [PORTRAIT_PUAR] = {PORTRAIT_PUAR, PORTRAIT_PUAR},
  [PORTRAIT_KING_KAI_ALT] = {F_KINGKAI, F_KINGKAI},
  [PORTRAIT_GURU] = {PORTRAIT_GURU, PORTRAIT_GURU},
  [PORTRAIT_MASTER] = {PORTRAIT_MASTER, PORTRAIT_MASTER},
  [PORTRAIT_CAT_113] = {PORTRAIT_CAT_113, PORTRAIT_CAT_113},
  [PORTRAIT_BLONDE_114] = {PORTRAIT_BLONDE_114, PORTRAIT_BLONDE_114},
  [PORTRAIT_SEER_115] = {PORTRAIT_SEER_115, PORTRAIT_SEER_115},
  [PORTRAIT_SOLDIER] = {PORTRAIT_SOLDIER, PORTRAIT_SOLDIER},
  [PORTRAIT_CHICHI] = {PORTRAIT_CHICHI, PORTRAIT_CHICHI},
  [PORTRAIT_OOLONG] = {PORTRAIT_OOLONG, PORTRAIT_OOLONG},
  [PORTRAIT_SHENRON] = {PORTRAIT_SHENRON, PORTRAIT_SHENRON},
  [PORTRAIT_PORUNGA] = {PORTRAIT_PORUNGA, PORTRAIT_PORUNGA},
  [PORTRAIT_RED_SCOUTER] = {PORTRAIT_RED_SCOUTER, PORTRAIT_RED_SCOUTER},
  [PORTRAIT_GREEN_SCOUTER] = {PORTRAIT_GREEN_SCOUTER, PORTRAIT_GREEN_SCOUTER},
  [PORTRAIT_YAJIROBE_ALT] = {F_YAJIROBE, F_YAJIROBE},
  [PORTRAIT_VEGETA_ALT] = {F_VEGETA, F_GOKU},
  [PORTRAIT_MOON] = {PORTRAIT_MOON, PORTRAIT_MOON},
  [PORTRAIT_BUBBLES] = {PORTRAIT_BUBBLES, PORTRAIT_BUBBLES},
  [PORTRAIT_FLASH] = {PORTRAIT_FLASH, PORTRAIT_FLASH},
  [PORTRAIT_RADAR] = {PORTRAIT_RADAR, PORTRAIT_RADAR},
  [PORTRAIT_DRAGON] = {PORTRAIT_DRAGON, PORTRAIT_DRAGON},
  [PORTRAIT_DOG] = {PORTRAIT_DOG, PORTRAIT_DOG},
  [PORTRAIT_WARRIOR] = {PORTRAIT_WARRIOR, PORTRAIT_WARRIOR},
  [PORTRAIT_BLUE_HAIR_132] = {PORTRAIT_BLUE_HAIR_132, PORTRAIT_BLONDE_114},
  [PORTRAIT_GOKU_ALT] = {F_GOKU, F_GOKU},
  [PORTRAIT_PICCOLO_ALT] = {F_PICCOLO, F_PICCOLO},
  [PORTRAIT_SAIBAMAN_ALT] = {F_KAIWAREMAN, F_SAIBAMAN},
  [PORTRAIT_CHILD_136] = {PORTRAIT_CHILD_136, PORTRAIT_WARRIOR},
  [PORTRAIT_DRAGON_ALT] = {PORTRAIT_DRAGON, PORTRAIT_DRAGON},
  [PORTRAIT_BALL_1] = {PORTRAIT_BALL_1, PORTRAIT_BALL_1},
  [PORTRAIT_BALL_2] = {PORTRAIT_BALL_2, PORTRAIT_BALL_1},
  [PORTRAIT_BALL_3] = {PORTRAIT_BALL_3, PORTRAIT_BALL_1},
  [PORTRAIT_BALL_4] = {PORTRAIT_BALL_4, PORTRAIT_BALL_1},
  [PORTRAIT_BALL_5] = {PORTRAIT_BALL_5, PORTRAIT_BALL_1},
  [PORTRAIT_BALL_6] = {PORTRAIT_BALL_6, PORTRAIT_BALL_1},
  [PORTRAIT_BALL_7] = {PORTRAIT_BALL_7, PORTRAIT_BALL_1},
  [PORTRAIT_NAMEKIAN_145] = {PORTRAIT_NAMEKIAN_145, PORTRAIT_NAMEKIAN_145},
  [PORTRAIT_NAMEKIAN_146] = {PORTRAIT_NAMEKIAN_146, PORTRAIT_NAMEKIAN_146},
  [PORTRAIT_NAMEKIAN_147] = {PORTRAIT_NAMEKIAN_147, PORTRAIT_NAMEKIAN_147},
  [PORTRAIT_DOG_148] = {PORTRAIT_DOG, PORTRAIT_WARRIOR},
  [PORTRAIT_GRAVITY_ALT] = {F_GRAVITY1, F_GRAVITY1},
  [PORTRAIT_MACHINE] = {PORTRAIT_MACHINE, PORTRAIT_MACHINE},
  [PORTRAIT_DRAGON_151] = {PORTRAIT_DRAGON_151, PORTRAIT_DRAGON_151},
};

#define RGB(r,g,b) ((r) | ((g)<<5) | ((b)<<10))
static const Palette palettes[ACTOR_PALETTES] = {
  [F_GOKU] = {{
    RGB( 0, 0,31), RGB( 0, 0, 0), RGB(31,31,31), RGB(31,26,21),
    RGB(31,22,14), RGB(26,15, 9), RGB(22,11, 2), RGB(16, 8, 2),
    RGB(31,26, 5), RGB(31,22, 0), RGB(31,16, 0), RGB(31, 0, 0),
    RGB(25,25,25), RGB(16,16,16), RGB( 5, 9,31), RGB(31,31, 5),
  }},
  [F_PICCOLO] = {{
    RGB(31,31,24), RGB( 0, 0, 0), RGB(31,31,31), RGB(22,31,16),
    RGB(19,27,12), RGB(15,24, 7), RGB( 4,19, 7), RGB( 6,14, 6),
    RGB(31,26, 5), RGB(31,22, 0), RGB(31,16, 0), RGB(31, 0, 0),
    RGB(25,25,25), RGB(16,16,16), RGB(21,16,27), RGB(15,10,21),
  }},
  [F_FRIEZA1] = {{
    RGB(23,21,27), RGB( 0, 0, 0), RGB(27,27,27), RGB(11,11,11),
    RGB(31,19,24), RGB(25,13,18), RGB(17,17,17), RGB( 7, 4,15),
    RGB(31, 0, 0), RGB(19,10,13), RGB(14, 7,10), RGB(31,31,31),
    RGB(21,21,21), RGB(27,25,30), RGB(20, 8,30), RGB(16, 4,26),
  }},
  [F_KINGKAI] = {{
    RGB(31,31,24), RGB( 0, 0, 0), RGB(24,28,31), RGB(17,21,24),
    RGB(11,15,18), RGB(31,10,14), RGB(27, 6,10), RGB(17, 2, 6),
    RGB(31,27,27), RGB(27,23,23), RGB(31,31,31), RGB(21,21,21),
    RGB( 9,21,14), RGB( 9,10,17), RGB( 6, 7,11), RGB(31,26, 0),
  }},
  [PORTRAIT_ELDER] = {{
    RGB(31,31,24), RGB( 0, 0, 0), RGB(22,31,16), RGB(15,24, 7),
    RGB(31,31,31), RGB(12,18,26), RGB( 8,14,22), RGB(19,14,26),
    RGB(31,22,31), RGB(18,24,31), RGB(19,27,12), RGB( 4,10,18),
    RGB( 4,19, 7), RGB( 6,14, 6), RGB(25,25,25), RGB(16,16,16),
  }},
  [PORTRAIT_ROSHI] = {{
    RGB(17,31,31), RGB( 0, 0, 0), RGB(31,26,21), RGB(31,22,14),
    RGB(26,15, 9), RGB(31,31,31), RGB(21,21,21), RGB(31,26, 0),
    RGB(28,20, 0), RGB(31, 5, 0), RGB(13,25, 4), RGB(10,16, 3),
    RGB(14,14,14), RGB(22,11, 2), RGB(16, 8, 2), RGB( 7,11, 3),
  }},
  [PORTRAIT_LAVENDER_HAIR_107] = {{
    RGB(25,31,31), RGB( 0, 0, 0), RGB(31,26,21), RGB(31,22,14),
    RGB(26,15, 9), RGB(31,31,31), RGB(21,21,21), RGB(29,23,31),
    RGB(24,16,28), RGB(15, 9,18), RGB(25, 9,12), RGB(31, 9,13),
    RGB(31,16,20), RGB(13,26,31), RGB(22,11, 2), RGB(16, 8, 2),
  }},
  [PORTRAIT_SOLDIER] = {{
    RGB(31,26,31), RGB( 0, 0, 0), RGB(31,26,21), RGB(31,22,14),
    RGB(26,15, 9), RGB(27, 6, 2), RGB(31,31,31), RGB(31,16,14),
    RGB(23, 3, 0), RGB(19,19,31), RGB(22,11, 2), RGB(16, 8, 2),
    RGB(27,13, 9), RGB(24,24,24), RGB(16,16,16), RGB( 8, 8, 8),
  }},
  [F_YAJIROBE] = {{
    RGB(31,26,31), RGB( 0, 0, 0), RGB(31,26,21), RGB(31,22,14),
    RGB(26,15, 9), RGB( 8,18,21), RGB(27,13,11), RGB(22,11, 2),
    RGB(16, 8, 2), RGB(31,31,31), RGB( 5,13,16), RGB(13,23,26),
    RGB(21,10, 7), RGB(14,14,14), RGB( 8, 8, 8), RGB( 0, 0, 0),
  }},
  [PORTRAIT_OOLONG] = {{
    RGB(31,26,31), RGB( 0, 0, 0), RGB(31,26,21), RGB(31,22,14),
    RGB(26,15, 9), RGB(31,22,27), RGB(27, 6, 2), RGB( 9,10,22),
    RGB(23,31,27), RGB(22,11, 2), RGB(16, 8, 2), RGB(31,29,31),
    RGB(24,17,21), RGB(31,31,31), RGB( 0, 0, 0), RGB( 0, 0, 0),
  }},
  [PORTRAIT_POPO] = {{
    RGB(31,25,31), RGB( 0, 0, 0), RGB(13,16,18), RGB(30,10,13),
    RGB(31,31,31), RGB(21,21,21), RGB(31,30, 5), RGB( 9,16,23),
    RGB(18,31,31), RGB(28,13, 8), RGB(31,25,25), RGB( 7,10,23),
    RGB(31,21, 5), RGB(16, 8, 4), RGB(26,26,26), RGB(13,13,13),
  }},
  [PORTRAIT_PUAR] = {{
    RGB(25,31,25), RGB( 0, 0, 0), RGB(11,15,21), RGB( 6,10,16),
    RGB(29,29,22), RGB(21,21,14), RGB(31,31,31), RGB(31, 6,10),
    RGB(15,19,24), RGB(18,23,28), RGB(25,25,17), RGB(25,25,25),
    RGB(16,16,16), RGB(31,31,26), RGB( 4, 6,10), RGB(14,14, 9),
  }},
  [PORTRAIT_MASTER] = {{
    RGB(31,31,31), RGB( 0, 0, 0), RGB(31,26,21), RGB(31,22,14),
    RGB(26,15, 9), RGB(31,31,31), RGB(21,21,21), RGB( 6,19, 6),
    RGB(10,16, 3), RGB(31,15, 0), RGB(31,27, 0), RGB(31, 9,13),
    RGB( 0,25,31), RGB(22,11, 2), RGB(16, 8, 2), RGB( 6,11, 2),
  }},
  [PORTRAIT_CAT_113] = {{
    RGB(31,28,28), RGB( 0, 0, 0), RGB( 7,19,23), RGB( 3,15,19),
    RGB( 0,12,16), RGB(31,31,31), RGB(24,17, 6), RGB(21,14, 3),
    RGB(31,31, 6), RGB(21,21,21), RGB(31,22,15), RGB(17, 8, 2),
    RGB(27,27,27), RGB(15,26,29), RGB(13,13,13), RGB(24,14, 8),
  }},
  [PORTRAIT_SEER_115] = {{
    RGB(25,26,29), RGB( 0, 0, 0), RGB(31,14,18), RGB(25, 8,12),
    RGB(31,31,31), RGB(21,21,21), RGB(31,27, 0), RGB(23,17,27),
    RGB(17,11,21), RGB(31,31, 6), RGB(31,20,25), RGB(16, 5, 7),
    RGB(12, 6,13), RGB(26,21,29), RGB(14,14,14), RGB( 7, 7, 7),
  }},
  [F_GOHAN16] = {{
    RGB(31,26,31), RGB( 0, 0, 0), RGB(11, 3, 0), RGB(16, 8, 0),
    RGB(20,12, 0), RGB(31, 6, 0), RGB(26,19,13), RGB(21,14, 8),
    RGB(16,11, 6), RGB(11, 7, 4), RGB(31,31,31), RGB(21,21,21),
    RGB(22,24,31), RGB(31,19,19), RGB(25,12,19), RGB(29,24,18),
  }},
  [F_VEGETA17] = {{
    RGB(31,26,31), RGB( 0, 0, 0), RGB(11, 3, 0), RGB(16, 8, 0),
    RGB(20,12, 0), RGB(31, 6, 0), RGB(26,19,13), RGB(21,14, 8),
    RGB(16,11, 6), RGB(11, 7, 4), RGB(31,31,31), RGB(21,21,21),
    RGB(22,24,31), RGB(31,19,19), RGB(25,12,19), RGB(29,24,18),
  }},
  [PORTRAIT_SHENRON] = {{
    RGB(31,27,31), RGB( 0, 0, 0), RGB(31,28,23), RGB(25,22,17),
    RGB(19,16,11), RGB(15,25, 3), RGB(12,18, 0), RGB( 6,13, 0),
    RGB(10,18,31), RGB(22,30, 8), RGB(31,16,20), RGB(31, 6, 0),
    RGB(12,22, 3), RGB(25,30,17), RGB(21,21,21), RGB(31,31,31),
  }},
  [PORTRAIT_PORUNGA] = {{
    RGB(31,27,31), RGB( 0, 0, 0), RGB(31,28,23), RGB(25,22,17),
    RGB(19,16,11), RGB(15,25, 3), RGB(12,18, 0), RGB( 6,13, 0),
    RGB(13, 8, 4), RGB(18,30, 2), RGB(31,16,20), RGB(31, 6, 0),
    RGB(12,22, 3), RGB(25,30,17), RGB(21,21,21), RGB(31,31,31),
  }},
  [PORTRAIT_BUBBLES] = {{
    RGB(31,26,31), RGB( 0, 0, 0), RGB(11, 7, 0), RGB(16,12, 0),
    RGB(29,22,17), RGB(21,14, 8), RGB(16, 9, 3), RGB( 9,10,22),
    RGB(26,19,13), RGB(31,26,22), RGB( 0, 0, 0), RGB( 0, 0, 0),
    RGB( 0, 0, 0), RGB( 0, 0, 0), RGB( 0, 0, 0), RGB( 0, 0, 0),
  }},
  [PORTRAIT_CHICHI] = {{
    RGB(31,31,24), RGB( 0, 0, 0), RGB(31,26,21), RGB(31,22,14),
    RGB(26,15, 9), RGB(31,31,10), RGB(31,31,31), RGB(13,24,29),
    RGB(28,14,12), RGB(22,11, 2), RGB(16, 8, 2), RGB(23,23,23),
    RGB(15,15,15), RGB( 8, 8, 8), RGB(31,20,10), RGB(31, 6, 0),
  }},
  [PORTRAIT_BLONDE_114] = {{
    RGB(31,31,24), RGB( 0, 0, 0), RGB(31,27,22), RGB(31,23,15),
    RGB(27,16,10), RGB(31,31,31), RGB(30, 8, 3), RGB(18, 4, 0),
    RGB( 4, 9,19), RGB(28,14,12), RGB(31,21, 0), RGB(31,31,10),
    RGB( 3, 5,13), RGB(22,11, 2), RGB(16, 8, 2), RGB(15,15,15),
  }},
  [PORTRAIT_RADAR] = {{
    RGB( 0,31,26), RGB( 0, 0, 0), RGB(31,31,31), RGB(21,21,21),
    RGB(15,15,15), RGB( 8,13,24), RGB(14,21, 0), RGB( 9,16, 0),
    RGB( 3, 9, 0), RGB(10,10,10), RGB(31,31,10), RGB(31,19,19),
    RGB(15,21,27), RGB( 0, 0, 0), RGB( 0, 0, 0), RGB( 0, 0, 0),
  }},
  [PORTRAIT_GURU] = {{
    RGB(31,31,24), RGB( 0, 0, 0), RGB(22,31,16), RGB( 4,19, 7),
    RGB(31,21,22), RGB( 6,14, 6), RGB(28,18, 5), RGB(19,27,12),
    RGB(15,24, 7), RGB(31,31,31), RGB(31,26,28), RGB( 0, 0, 0),
    RGB( 0, 0, 0), RGB( 0, 0, 0), RGB( 0, 0, 0), RGB( 0, 0, 0),
  }},
  [PORTRAIT_NAMEKIAN_145] = {{
    RGB(31,31,24), RGB( 0, 0, 0), RGB(22,31,16), RGB(15,24, 7),
    RGB(31,31,31), RGB(20,20,20), RGB(19,17,23), RGB(19,27,12),
    RGB( 4,19, 7), RGB( 6,14, 6), RGB(26,26,26), RGB(12,12,12),
    RGB( 0, 0, 0), RGB( 0, 0, 0), RGB( 0, 0, 0), RGB( 0, 0, 0),
  }},
  [PORTRAIT_NAMEKIAN_146] = {{
    RGB(31,31,24), RGB( 0, 0, 0), RGB(22,31,16), RGB(15,24, 7),
    RGB(31,31,31), RGB(12,18,26), RGB( 8,14,22), RGB(30, 8, 3),
    RGB(19,27,12), RGB( 4,19, 7), RGB( 6,14, 6), RGB(26,26,26),
    RGB( 4, 9,15), RGB(15,22,29), RGB( 6,11,17), RGB( 0, 0, 0),
  }},
  [PORTRAIT_NAMEKIAN_147] = {{
    RGB(31,31,24), RGB( 0, 0, 0), RGB(22,31,16), RGB(15,24, 7),
    RGB(31,31,31), RGB(19,14,23), RGB(28,18, 5), RGB(23,13, 0),
    RGB(19,27,12), RGB( 4,19, 7), RGB( 6,14, 6), RGB(26,26,26),
    RGB(31,23,12), RGB(19,10, 0), RGB(14, 5, 0), RGB( 0, 0, 0),
  }},
  [PORTRAIT_GREEN_SCOUTER] = {{
    RGB(25,28,21), RGB( 0, 0, 0), RGB(25,31,22), RGB(19,30,12),
    RGB(31,31,31), RGB(21,21,21), RGB(15,15,15), RGB(31, 0, 0),
    RGB(31,13,18), RGB(15,28, 7), RGB( 4,24, 7), RGB( 6,20, 6),
    RGB( 9, 9, 9), RGB(26,26,26), RGB(23, 0, 0), RGB( 0, 0, 0),
  }},
  [PORTRAIT_RED_SCOUTER] = {{
    RGB(25,28,21), RGB( 0, 0, 0), RGB(30, 0, 0), RGB(30,13,15),
    RGB(31,31,31), RGB(21,21,21), RGB(15,15,15), RGB(23,13, 0),
    RGB(21,21,31), RGB(23, 0, 0), RGB(15, 0, 0), RGB(31,21,23),
    RGB( 9, 9, 9), RGB(26,26,26), RGB(16, 7, 0), RGB( 0, 0, 0),
  }},
  [PORTRAIT_BALL_1] = {{
    RGB(27,31,31), RGB( 0, 0, 0), RGB(25, 7, 0), RGB(27, 7, 0),
    RGB(31,11, 0), RGB(31,15, 0), RGB(31,18, 0), RGB(31,21, 0),
    RGB(31,25, 0), RGB(31,31, 0), RGB(31,31,17), RGB(31,31,31),
    RGB(15,11,31), RGB( 7, 4,25), RGB(11, 7,31), RGB( 0, 0, 0),
  }},
  [F_GRAVITY1] = {{
    RGB(21,27,31), RGB( 0, 0, 0), RGB(20,29,13), RGB(25,31,18),
    RGB(31,31,31), RGB(26,26,26), RGB(20,20,20), RGB(31, 0, 0),
    RGB(15,24, 0), RGB( 8,15, 7), RGB(20,14, 1), RGB(31,27,17),
    RGB(31,23,11), RGB(31,16, 4), RGB(29,18,22), RGB(15,27, 9),
  }},
  [PORTRAIT_MACHINE] = {{
    RGB(31,27, 3), RGB( 0, 0, 0), RGB(27,28,29), RGB(24,25,26),
    RGB(18,18,18), RGB( 7,12,26), RGB( 3, 8,21), RGB(21,27,31),
    RGB(28, 3, 3), RGB(21,16,29), RGB(16, 8,27), RGB(12, 6,20),
    RGB(10,11,12), RGB(19, 0, 0), RGB(23, 6, 0), RGB(31,31,31),
  }},
  [PORTRAIT_MOON] = {{
    RGB(31,26,31), RGB( 0, 0, 0), RGB(11, 7, 0), RGB(16,12, 0),
    RGB(20,16, 0), RGB(27, 6, 2), RGB(31,27,21), RGB(26,22,16),
    RGB(20,16,10), RGB(21,25,28), RGB(31,31,31), RGB( 2, 9,20),
    RGB( 2, 7,17), RGB( 5,12,23), RGB(17,22,25), RGB(25,28,31),
  }},
  [PORTRAIT_FLASH] = {{
    RGB(31,21, 8), RGB( 0, 0, 0), RGB(31,31,31), RGB(22,27,31),
    RGB(16,31,15), RGB(27,29,31), RGB( 4, 9,19), RGB(30, 8, 3),
    RGB(17,22,28), RGB(12,28,13), RGB( 8,23, 9), RGB(15,30,16),
    RGB(24,31,21), RGB( 6,19, 7), RGB( 0, 0, 0), RGB( 0, 0, 0),
  }},
  [PORTRAIT_DOG] = {{
    RGB(31,19,31), RGB( 0, 0, 0), RGB(31,29,21), RGB(24,21,13),
    RGB(21,14, 7), RGB(16, 9, 2), RGB(24,11, 9), RGB(17,15, 7),
    RGB(22,16,10), RGB(31,31,31), RGB(27,27,31), RGB(27,31,27),
    RGB(10, 5, 2), RGB(27,20,11), RGB(18, 8, 6), RGB(21,21,26),
  }},
  [PORTRAIT_DRAGON] = {{
    RGB(31,31,25), RGB( 0, 0, 0), RGB(18,28,25), RGB( 8,20,17),
    RGB( 5,16,14), RGB(27,29,31), RGB(31,15, 0), RGB(31,18,22),
    RGB(14,25,23), RGB( 4,11, 8), RGB(24,31,28), RGB( 0, 0, 0),
    RGB( 0, 0, 0), RGB( 0, 0, 0), RGB( 0, 0, 0), RGB( 0, 0, 0),
  }},
  [PORTRAIT_DRAGON_151] = {{
    RGB(28,31,23), RGB( 0, 0, 0), RGB(27,23, 0), RGB(17,14, 0),
    RGB(11, 8, 0), RGB(31,31,31), RGB(25,25,25), RGB(27,16,13),
    RGB( 7,22,31), RGB(24,20, 0), RGB(31,27, 0), RGB( 0, 0, 0),
    RGB( 0, 0, 0), RGB( 0, 0, 0), RGB( 0, 0, 0), RGB( 0, 0, 0),
  }},
  [F_RADITZ] = {{
    RGB( 0, 0,31), RGB( 0, 0, 0), RGB(31,31,31), RGB(31,26,21),
    RGB(31,22,14), RGB(26,15, 9), RGB(22,11, 2), RGB(16, 8, 2),
    RGB(22,31,16), RGB(19,27,12), RGB(15,24, 7), RGB( 4,19, 7),
    RGB(25,25,25), RGB(16,16,16), RGB( 6,14, 6), RGB(31,31, 5),
  }},
  [F_NAPPA] = {{
    RGB( 0, 0,31), RGB( 0, 0, 0), RGB(31,31,31), RGB(31,26,21),
    RGB(31,22,14), RGB(26,15, 9), RGB(22,11, 2), RGB(16, 8, 2),
    RGB(22,31,16), RGB(19,27,12), RGB(15,24, 7), RGB( 4,19, 7),
    RGB(25,25,25), RGB(16,16,16), RGB(31,17,11), RGB(23, 9, 9),
  }},
  [F_SAIBAMAN] = {{
    RGB(31,27,31), RGB( 0, 0, 0), RGB(26,31, 6), RGB(21,25, 0),
    RGB(15,19, 0), RGB(18,25, 6), RGB(13,20, 0), RGB( 8,14, 0),
    RGB(27,30,30), RGB(31,11,12), RGB(31, 0, 0), RGB(23, 0, 0),
    RGB(22,11,12), RGB(31,31,17), RGB( 4,11, 0), RGB( 3, 7, 4),
  }},
  [F_TENNENMAN] = {{
    RGB(31,27,31), RGB( 0, 0, 0), RGB(31,24,28), RGB(25,18,22),
    RGB(19,12,16), RGB(19,24,29), RGB(13,18,23), RGB( 7,12,17),
    RGB(31,15, 0), RGB(31,31, 0), RGB(31, 0, 0), RGB(23, 0, 0),
    RGB(27,21, 0), RGB(31,26,31), RGB(12, 7,11), RGB( 5, 8,13),
  }},
  [F_JINKOMAN] = {{
    RGB(31,27,31), RGB( 0, 0, 0), RGB(29,29,29), RGB(23,23,23),
    RGB(17,17,17), RGB(14,14,14), RGB(10,10,10), RGB( 6, 6, 6),
    RGB(27,29,31), RGB(20,24,31), RGB(31, 0, 0), RGB(23, 0, 0),
    RGB(12,18,24), RGB(31,31,31), RGB( 5, 5, 5), RGB( 3, 3, 3),
  }},
  [F_KYUKONMAN] = {{
    RGB(31,27,31), RGB( 0, 0, 0), RGB(31,25, 5), RGB(26,19, 0),
    RGB(21,13, 0), RGB(31,20, 9), RGB(27,16, 5), RGB(23,12, 1),
    RGB(27,29,31), RGB(31,11,12), RGB(31, 0, 0), RGB(23, 0, 0),
    RGB(22,11,12), RGB(31,31,17), RGB(15, 8, 0), RGB(19, 9, 1),
  }},
  [F_KAIWAREMAN] = {{
    RGB(31,27,31), RGB( 0, 0, 0), RGB(22,27,31), RGB(17,22,26),
    RGB(11,16,20), RGB( 9,17,30), RGB( 3,11,24), RGB( 0, 6,19),
    RGB(27,29,31), RGB( 0,26,31), RGB(10,10,16), RGB( 6, 6,11),
    RGB( 0,21,31), RGB(27,31,31), RGB( 3, 7,13), RGB( 0, 4,11),
  }},
  [F_COPYMAN] = {{
    RGB(31,27,31), RGB(17,17,17), RGB( 0, 0, 0), RGB( 0, 0, 0),
    RGB( 7, 7, 7), RGB( 0, 0, 0), RGB( 0, 0, 0), RGB( 7, 7, 7),
    RGB( 0, 0, 0), RGB(31,31, 0), RGB(31, 0, 0), RGB(23, 0, 0),
    RGB(27,21, 0), RGB( 0, 0, 0), RGB(13,13,13), RGB(10,10,10),
  }},
  [F_CUI] = {{
    RGB(31,26,31), RGB( 0, 0, 0), RGB(23,22,31), RGB(20,15,28),
    RGB(14,10,21), RGB(29, 7, 5), RGB(22,31,16), RGB(19,27,12),
    RGB(15,24, 7), RGB( 4,19, 7), RGB(31,31,31), RGB(25,25,25),
    RGB(30,28,31), RGB(10, 6,12), RGB(16,16,16), RGB( 6,14, 6),
  }},
  [F_GURIN] = {{
    RGB(31,26,31), RGB( 0, 0, 0), RGB(14,29,26), RGB(11,25,22),
    RGB( 5,15,11), RGB(31, 6, 4), RGB(31,26,31), RGB(30,18,18),
    RGB(30, 0, 0), RGB(26, 4, 0), RGB(31,31,31), RGB(25,25,25),
    RGB(29,31,30), RGB( 3, 9, 6), RGB(16,16,16), RGB(18, 4, 0),
  }},
  [F_STROCK] = {{
    RGB(31,26,31), RGB( 0, 0, 0), RGB(24,24, 0), RGB(17,17, 0),
    RGB(11,11, 0), RGB(25,14,19), RGB(29,31,30), RGB(18,30,31),
    RGB(14,23,31), RGB( 9,17,27), RGB(31,31,31), RGB(25,25,25),
    RGB(30,30, 0), RGB( 5, 6, 0), RGB(16,16,16), RGB( 6, 9,20),
  }},
  [F_APPULE] = {{
    RGB(28,29,29), RGB( 0, 0, 0), RGB(27,25,31), RGB(21,18,25),
    RGB(15,12,19), RGB(28,21,10), RGB(13,13,13), RGB( 9, 9, 9),
    RGB( 9,11,20), RGB( 8, 5,13), RGB(31,31,31), RGB(25,25,25),
    RGB(16,16,16), RGB(30,28,31), RGB(31,26, 2), RGB(28,14,12),
  }},
  [F_LEMON] = {{
    RGB(28,29,29), RGB( 0, 0, 0), RGB(16,27, 0), RGB(10,21, 0),
    RGB( 4,15, 0), RGB(24, 9, 0), RGB(13,13,13), RGB( 9, 9, 9),
    RGB(23,18,27), RGB( 2,10, 0), RGB(31,31,31), RGB(25,25,25),
    RGB(16,16,16), RGB(23,31,19), RGB(31,15, 0), RGB(20,14,25),
  }},
  [F_ORLEN] = {{
    RGB(28,29,29), RGB( 0, 0, 0), RGB(31,23, 0), RGB(25,17, 0),
    RGB(19,11, 0), RGB(17, 7,12), RGB(13,13,13), RGB( 9, 9, 9),
    RGB(16,22,31), RGB(13, 5, 0), RGB(31,31,31), RGB(25,25,25),
    RGB(16,16,16), RGB(31,31,14), RGB(22,10,14), RGB(23,18,27),
  }},
  [F_BANAN] = {{
    RGB(31,28,25), RGB( 0, 0, 0), RGB(28,28,31), RGB(21,21,24),
    RGB(16,16,19), RGB(22,31,16), RGB(16,16,16), RGB(15,24, 7),
    RGB( 4,19, 7), RGB( 6,14, 6), RGB(31,31, 8), RGB(30,23, 4),
    RGB(27,16, 0), RGB(31,31,31), RGB(21,21,21), RGB(10,10,14),
  }},
  [F_GUREPPU] = {{
    RGB(31,28,25), RGB( 0, 0, 0), RGB(27,31,24), RGB(18,23,14),
    RGB(16,19,13), RGB(25,27,30), RGB(16,16,16), RGB(18,18,31),
    RGB(10,14,22), RGB( 2, 5,20), RGB(26,17,31), RGB(20,11,25),
    RGB(14, 5,19), RGB(31,31,31), RGB(21,21,21), RGB( 8,12, 7),
  }},
  [F_PEACH] = {{
    RGB(31,28,25), RGB( 0, 0, 0), RGB(31,24,31), RGB(25,18,25),
    RGB(19,12,19), RGB(31,24,24), RGB(16,16,16), RGB(30,10, 8),
    RGB(26, 4, 0), RGB(16, 0, 0), RGB(16,25, 0), RGB(10,19, 0),
    RGB( 4,13, 0), RGB(31,31,31), RGB(21,21,21), RGB(12, 7,11),
  }},
  [F_DODORIA] = {{
    RGB(26,22,31), RGB( 0, 0, 0), RGB(31,18,31), RGB(29,14,27),
    RGB(27,10,23), RGB(16,30, 6), RGB(10, 7,17), RGB(13, 4,12),
    RGB(18,14,27), RGB(14,10,23), RGB(31,31,31), RGB(25,25,25),
    RGB(16,16,16), RGB(31,24,31), RGB(21, 6,17), RGB(25, 3, 8),
  }},
  [F_GOMAN] = {{
    RGB(26,22,31), RGB( 0, 0, 0), RGB(19,31,31), RGB(13,25,25),
    RGB( 7,19,19), RGB(31,17,13), RGB(10, 7,17), RGB( 3, 9, 9),
    RGB(18,14,27), RGB(14,10,23), RGB(31,31,31), RGB(25,25,25),
    RGB(16,16,16), RGB(26,31,31), RGB( 5,16,16), RGB(25, 3, 8),
  }},
  [F_APRICO] = {{
    RGB(26,22,31), RGB( 0, 0, 0), RGB(31,27,20), RGB(25,21,14),
    RGB(19,15, 8), RGB(16,13,31), RGB( 4,10,19), RGB(12, 8, 4),
    RGB(11,18,31), RGB( 7,14,27), RGB(31,31,31), RGB(25,25,25),
    RGB(16,16,16), RGB(31,30,26), RGB(16,12, 6), RGB(25, 3, 8),
  }},
  [F_ZARBON] = {{
    RGB(25,28,21), RGB( 0, 0, 0), RGB(27,31,29), RGB(19,23,21),
    RGB(22,31,16), RGB(19,27,12), RGB(15,24, 7), RGB( 4,19, 7),
    RGB(31,31,31), RGB(25,25,25), RGB(16,16,16), RGB(23,27,25),
    RGB(14,10,31), RGB(30,18, 6), RGB( 3,23, 5), RGB( 6,15,13),
  }},
  [F_AVOCADO] = {{
    RGB(26,22,31), RGB( 0, 0, 0), RGB(31,25,20), RGB(25,17, 9),
    RGB(31,29, 5), RGB(31,22, 5), RGB(27,20,12), RGB(27,14,12),
    RGB(31,31,31), RGB(25,25,25), RGB(16,16,16), RGB(28,20,12),
    RGB( 6,30, 0), RGB(11, 0,31), RGB(31,24, 5), RGB(19,11, 7),
  }},
  [F_MANDARIN] = {{
    RGB(26,22,31), RGB( 0, 0, 0), RGB(31,21,21), RGB(25,15,15),
    RGB(28,14,11), RGB(23,30,31), RGB(18,23,31), RGB(14,19,27),
    RGB(31,31,31), RGB(25,25,25), RGB(16,16,16), RGB(25,18,18),
    RGB(31,31,12), RGB(24,10,27), RGB(23,25,31), RGB(20, 9, 9),
  }},
  [F_GULDO] = {{
    RGB(31,26,31), RGB( 0, 0, 0), RGB(18,27,21), RGB(11,20,14),
    RGB( 5,14, 8), RGB(28,21,10), RGB(24,17, 6), RGB(20,13, 2),
    RGB( 6, 8,11), RGB( 0, 3, 6), RGB(31,31,31), RGB(25,25,25),
    RGB(16,16,16), RGB(20,14,31), RGB(16,12,24), RGB(23,31,22),
  }},
  [F_ZERA] = {{
    RGB(31,26,31), RGB( 0, 0, 0), RGB(31,16,23), RGB(25,10,17),
    RGB(19, 4,11), RGB(24,15, 8), RGB(21,12, 5), RGB(18, 9, 2),
    RGB(10,12,25), RGB( 6, 8,20), RGB(31,31,31), RGB(25,25,25),
    RGB(16,16,16), RGB(18,27,21), RGB(11,20,14), RGB(31,22,27),
  }},
  [F_PURIN] = {{
    RGB(31,26,31), RGB( 0, 0, 0), RGB(31,26,13), RGB(24,18, 8),
    RGB(19,13, 3), RGB(15,11, 7), RGB(12, 8, 4), RGB( 9, 5, 1),
    RGB( 5, 7,10), RGB( 2, 4, 7), RGB(31,31,31), RGB(25,25,25),
    RGB(16,16,16), RGB(31,16,23), RGB(25,10,17), RGB(31,29,19),
  }},
  [F_RECOOME] = {{
    RGB(27,25,30), RGB( 0, 0, 0), RGB(31,26,21), RGB(31,22,14),
    RGB(26,15, 9), RGB(22,31,16), RGB(22,11, 2), RGB(15,24, 7),
    RGB( 4,19, 7), RGB( 6,14, 6), RGB(31,31,31), RGB(25,25,25),
    RGB(16,16,16), RGB(31,15, 0), RGB(27, 0, 0), RGB(16, 8, 2),
  }},
  [F_AASU] = {{
    RGB(27,25,30), RGB( 0, 0, 0), RGB(31,21,27), RGB(25,15,21),
    RGB(19, 9,15), RGB(30,22,24), RGB(16, 8,13), RGB(26, 4, 0),
    RGB(21, 4, 0), RGB(11, 4, 0), RGB(31,31,31), RGB(25,25,25),
    RGB(16,16,16), RGB(21,16, 9), RGB(12, 7, 0), RGB(12, 6,10),
  }},
  [F_SOFUTO] = {{
    RGB(27,25,30), RGB( 0, 0, 0), RGB(27,31,31), RGB(21,25,25),
    RGB(15,19,19), RGB(31,27,31), RGB( 9,15,15), RGB(25,20,27),
    RGB(21,14,25), RGB(15, 7,19), RGB(31,31,31), RGB(25,25,25),
    RGB(16,16,16), RGB(22,31,16), RGB( 4,19, 7), RGB( 5, 9, 9),
  }},
  [F_BURTER] = {{
    RGB(31,19,25), RGB( 0, 0, 0), RGB(19,25,31), RGB(13,19,25),
    RGB( 7,13,19), RGB(22,31,16), RGB( 4, 7,12), RGB(15,24, 7),
    RGB( 4,19, 7), RGB( 6,14, 6), RGB(31,31,31), RGB(25,25,25),
    RGB(16,16,16), RGB(31, 0, 0), RGB(31,26, 7), RGB(25,16, 7),
  }},
  [F_MARIGAN] = {{
    RGB(31,19,25), RGB( 0, 0, 0), RGB(25,26, 0), RGB(19,20, 0),
    RGB(13,14, 0), RGB(31,18,25), RGB( 7, 9, 0), RGB(31, 0, 0),
    RGB(21, 4, 0), RGB(13, 4, 0), RGB(31,31,31), RGB(25,25,25),
    RGB(16,16,16), RGB(31,31, 0), RGB(31,13, 0), RGB(25, 7, 0),
  }},
  [F_JAN] = {{
    RGB(31,19,25), RGB( 0, 0, 0), RGB(27,27,27), RGB(21,21,21),
    RGB(15,15,15), RGB(23,30,31), RGB( 8, 8, 8), RGB(14,19,27),
    RGB( 8,12,20), RGB( 4, 7,11), RGB(31,31,31), RGB(25,25,25),
    RGB(16,16,16), RGB( 9, 7,21), RGB(23,30,31), RGB(16,21,26),
  }},
  [F_JEICE] = {{
    RGB(28,29,29), RGB( 0, 0, 0), RGB(31,11,16), RGB(26, 6,11),
    RGB(21, 0, 6), RGB(22,31,16), RGB(31,18,23), RGB(15,24, 7),
    RGB( 4,19, 7), RGB( 6,14, 6), RGB(31,31,31), RGB(25,25,25),
    RGB(31,31,31), RGB(16,16,16), RGB( 6, 8,11), RGB(12, 0, 4),
  }},
  [F_PANIRA] = {{
    RGB(28,29,29), RGB( 0, 0, 0), RGB(26,29,31), RGB(17,21,22),
    RGB(14,17,19), RGB(30,26,29), RGB(29,31,31), RGB(31, 4, 0),
    RGB(21, 4, 0), RGB(16, 0, 0), RGB(21,31, 8), RGB(15,24, 7),
    RGB(31,31,31), RGB(16,16,16), RGB( 6, 8,11), RGB( 8,10,11),
  }},
  [F_MUSU] = {{
    RGB(28,29,29), RGB( 0, 0, 0), RGB(31,22,14), RGB(26,15, 9),
    RGB(22,11, 2), RGB(23,30,31), RGB(31,26,21), RGB(14,19,27),
    RGB( 8,14,27), RGB( 4, 8,18), RGB(17,18,31), RGB(11,12,25),
    RGB(31,31,31), RGB(16,16,16), RGB( 6, 8,11), RGB(16, 8, 2),
  }},
  [F_GINYU] = {{
    RGB(27,31,31), RGB( 0, 0, 0), RGB(31,27,30), RGB(25,18,25),
    RGB(19,12,19), RGB(14, 8,14), RGB(31, 9, 0), RGB(22,31,16),
    RGB(19,27,12), RGB(15,24, 7), RGB(31,31,31), RGB(25,25,25),
    RGB(16,16,16), RGB( 4,19, 7), RGB( 6,14, 6), RGB(28,23,27),
  }},
  [F_MIRUGA] = {{
    RGB(27,31,31), RGB( 0, 0, 0), RGB(21,18,12), RGB(13,11, 5),
    RGB(10, 8, 0), RGB( 5, 3, 0), RGB(19,12,19), RGB(30,21,23),
    RGB(30, 7,12), RGB(31, 4, 0), RGB(31,31,31), RGB(25,25,25),
    RGB(16,16,16), RGB(23, 4, 0), RGB(14, 4, 0), RGB(16,14, 9),
  }},
  [F_RAKUTO] = {{
    RGB(27,31,31), RGB( 0, 0, 0), RGB(31,31,17), RGB(25,25,11),
    RGB(19,19, 5), RGB(13,13, 5), RGB(26, 4, 0), RGB(23,30,31),
    RGB(18,23,31), RGB(14,19,27), RGB(31,31,31), RGB(25,25,25),
    RGB(16,16,16), RGB( 7,12,27), RGB( 5, 8,17), RGB(28,28,14),
  }},
  [F_GOHAN76] = {{
    RGB(31,26,31), RGB( 0, 0, 0), RGB(31,23, 5), RGB(31,26, 5),
    RGB(31,29,20), RGB(31, 6, 0), RGB(26,19,13), RGB(21,14, 8),
    RGB(16,11, 6), RGB(11, 7, 4), RGB(31,31,31), RGB(21,21,21),
    RGB(22,24,31), RGB(31,19,19), RGB(25,12,19), RGB(29,24,18),
  }},
  [F_VEGETA79] = {{
    RGB(31,26,31), RGB( 0, 0, 0), RGB(31,23, 5), RGB(31,26, 5),
    RGB(31,29,20), RGB(31, 6, 0), RGB(26,19,13), RGB(21,14, 8),
    RGB(16,11, 6), RGB(11, 7, 4), RGB(31,31,31), RGB(21,21,21),
    RGB(22,24,31), RGB(31,19,19), RGB(25,12,19), RGB(29,24,18),
  }},
  [PORTRAIT_WARRIOR] = {{
    RGB( 0, 0,31), RGB( 0, 0, 0), RGB(31,31,31), RGB(31,26,21),
    RGB(31,22,14), RGB(26,15, 9), RGB(22,11, 2), RGB(16, 8, 2),
    RGB( 9,23,10), RGB( 4,19, 7), RGB( 6,14, 6), RGB( 3, 9, 3),
    RGB(25,25,25), RGB(15,15,15), RGB(31,26, 5), RGB(31,22, 0),
  }},
};
#undef RGB

static const char *const drawings[ACTOR_PALETTES][PORTRAIT_SIZE] = {
#include "portrait_pixels.inc"
};

bool actor_palette(Palette *out, unsigned index) {
  if(!out || index >= ACTOR_PALETTES) return false;
  unsigned colors = portrait_sources[index].colors;
  if(colors >= ACTOR_PALETTES || portrait_sources[colors].colors != colors) return false;
  *out = palettes[colors];
  return true;
}

bool load_portrait(Portrait *out, unsigned speaker) {
  if(!out || !actor_palette(&out->palette, speaker)) return false;
  unsigned drawing = portrait_sources[speaker].drawing;
  if(drawing >= ACTOR_PALETTES) return false;
  const char *inks = ".123456789ABCDEF";
  for(unsigned y = 0; y < PORTRAIT_SIZE; y++) {
    const char *row = drawings[drawing][y];
    if(!row || strlen(row) != PORTRAIT_SIZE) return false;
    for(unsigned x = 0; x < PORTRAIT_SIZE; x++) {
      const char *ink = strchr(inks, row[x]);
      if(!ink) return false;
      out->pixels[y][x] = ink-inks;
    }
  }
  return true;
}

bool portrait_tiles(uint8_t tiles[512], const Portrait *face) {
  if(!face || !tiles) return false;
  memset(tiles, 0, 512);
  for(unsigned y = 0; y < PORTRAIT_SIZE; y++) {
    for(unsigned x = 0; x < PORTRAIT_SIZE; x++) {
      unsigned ink = face->pixels[y][x];
      if(ink >= PALETTE_COLORS) return false;
      uint8_t *tile = tiles + 32*(4*(y/8)+x/8);
      for(unsigned plane = 0; plane < 4; plane++)
        tile[16*(plane/2)+2*(y%8)+plane%2] |= ((ink>>plane)&1) << (7-x%8);
    }
  }
  return true;
}

bool portrait_from_tiles(Portrait *out, const uint8_t tiles[512], const Palette *palette) {
  if(!out || !tiles || !palette) return false;
  out->palette = *palette;
  for(unsigned i = 0; i < 16; i++) {
    uint8_t pixels[8][8];
    decode_tile_4bpp(tiles+32*i, pixels);
    for(unsigned y = 0; y < 8; y++)
      memcpy(&out->pixels[8*(i/4)+y][8*(i%4)], pixels[y], 8);
  }
  return true;
}

bool encode_portrait_pair(uint8_t data[1024], const Portrait *first, const Portrait *second) {
  if(!data) return false;
  const Portrait *faces[2] = {first, second};
  for(unsigned side = 0; side < 2; side++) {
    uint8_t tiles[512] = {0};
    if(faces[side] && !portrait_tiles(tiles, faces[side])) return false;
    for(unsigned row = 0; row < 4; row++) {
      /* Each face takes half of each 16-tile strip. Within a strip,
       * the upper two quadrants precede the lower two. */
      unsigned dest = 16*(row%2) + 8*side + 4*(row/2);
      for(unsigned col = 0; col < 4; col++) {
        const uint8_t *tile = tiles+32*(4*row+col);
        uint8_t *out = data+32*(dest+col);
        for(unsigned plane = 0; plane < 4; plane++)
          for(unsigned y = 0; y < 8; y++)
            out[plane*8+y] = tile[16*(plane/2)+2*y+plane%2];
      }
    }
  }
  return true;
}
