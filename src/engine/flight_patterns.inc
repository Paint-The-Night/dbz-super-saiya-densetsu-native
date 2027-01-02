/* $17:8000. Heads run left to right. Each trail row in this file
 * supplies one vertical column, from the top of the beam down. */
static const uint16_t narrowHead[] = {
  4, 5, H(4), 0, 0, 0,
  6, 7, 8, 9, 10, 10,
  V(6), V(7), V(8), V(9), V(10), V(10),
  V(4), V(5), HV(4), V(0), 0, 0,
};
static const uint16_t narrowTrail[] = {
  0, 10, V(10), 0,
};

static const uint16_t wideHead[] = {
  11, 12, 13, 14, 15, 0,
  16, 1, 1, 1, 17, 18,
  V(16), V(1), V(1), V(1), V(17), V(18),
  V(11), V(12), V(13), V(14), V(15), 0,
};
static const uint16_t wideTrail[] = {
  0, 18, V(18), 0,
};

static const uint16_t pointedHead[] = {
  19, 20, 21, 0, 0, 0,
  22, 23, 24, 25, 10, 10,
  V(22), V(23), V(24), V(25), V(10), V(10),
  V(19), V(20), V(21), V(0), 0, 0,
};
static const uint16_t pointedTrail[] = {
  0, 10, V(10), 0,
};

static const uint16_t roundHead[] = {
  0, 0, 26, 0, 0, 0,
  27, 28, 29, 30, 31, 32,
  33, 1, 1, 1, 34, 35,
  V(33), V(1), V(1), V(1), V(34), V(35),
  V(27), V(28), V(29), V(30), V(31), V(32),
  V(0), V(0), V(26), V(0), V(0), V(0),
};
static const uint16_t roundTrail[] = {
  0, 0, 36, V(36), 0, 0,
};

static const uint16_t giantHead[] = {
  0, 0, 37, 38, 39, 40, 0, 0, 0, 0,
  41, 42, 43, 44, 45, 46, 47, 48, 0, 0,
  49, 50, 1, 1, 1, 51, 52, 53, 54, 55,
  56, 1, 1, 1, 1, 1, 1, 57, 58, 59,
  V(56), V(1), V(1), V(1), V(1), V(1), V(1), V(57), V(58), V(59),
  V(49), V(50), V(1), V(1), V(1), V(51), V(52), V(53), V(54), V(55),
  V(41), V(42), V(43), V(44), V(45), V(46), V(47), V(48), V(0), V(0),
  V(0), V(0), V(37), V(38), V(39), V(40), V(0), V(0), V(0), V(0),
};
static const uint16_t giantTrail[] = {
  0, 0, 0, 59, V(59), 0, 0, 0,
};

static const uint16_t pulsingHead[] = {
  11, 12, 13, 14, 15, 0,
  16, 1, 1, 1, 17, 18,
  V(16), V(1), V(1), V(1), V(17), V(18),
  V(11), V(12), V(13), V(14), V(15), V(0),
};
static const uint16_t pulsingTrail[] = {
  60, 66, 73, 78, 84, 0,
  61, 67, 74, 79, 0, 0,
  62, 68, 18, 80, 85, 0,
  63, 69, 75, 81, 86, 0,
  0, 70, 76, V(18), 0, 0,
  64, 71, 18, 82, 87, 0,
  65, 72, 77, 83, 88, 0,
};

static const uint16_t slenderHead[] = {
  89, 90, 91, 92, 93, 94, 95, 96,
  97, 98, 99, 100, 101, 102, 103, 104,
};
static const uint16_t slenderTrail[] = {
  90, 98,
  91, 99,
  92, 100,
  93, 101,
  94, 102,
  95, 103,
  96, 104,
};

static const uint16_t twinHead[] = {
  105, 106, 107, 108, 107, 108,
  V(105), V(106), 109, 110, 109, 110,
};
static const uint16_t twinTrail[] = {
  107, 109,
  108, 110,
};
static const uint16_t twinReverse[] = {
  H(108), H(110),
  H(107), H(109),
};

static const uint16_t orbHead[] = {
  0, 0, 119, 120, 121, H(121), H(120), H(119), 0, 0,
  0, 122, 123, 124, 125, H(125), H(124), H(123), H(122), 0,
  126, 127, 128, 1, 1, H(1), H(1), H(128), H(127), H(126),
  129, 130, 1, 1, 1, H(1), H(1), H(1), H(130), H(129),
  131, 132, 1, 1, 1, H(1), H(1), H(1), 133, 134,
  V(131), V(132), V(1), V(1), V(1), HV(1), HV(1), HV(1), V(133), V(134),
  V(129), V(130), V(1), V(1), V(1), HV(1), HV(1), HV(1), HV(130), HV(129),
  V(126), V(127), V(128), V(1), V(1), HV(1), HV(1), HV(128), HV(127), HV(126),
  V(0), V(122), V(123), V(124), V(125), HV(125), HV(124), HV(123), HV(122), V(0),
  V(0), V(0), V(119), V(120), V(121), HV(121), HV(120), HV(119), V(0), V(0),
};
static const uint16_t orbTrail[] = {
  0, 0, 0, 0, 135, V(135), 0, 0, 0, 0,
};

static const uint16_t upperHead[] = {
  0, 0, 0, 0, 0, 0,
  0, 136, 0, 137, 138, 139,
  140, 141, 142, 2, 143, 144,
};
static const uint16_t upperTrail[] = {
  0, 0, 0, 0, 149, 155,
  0, 0, 0, 145, 150, 2,
  0, 0, 0, 146, 151, 2,
  0, 0, 0, 147, 152, 156,
  0, 0, 0, 0, 0, 142,
  0, 0, 0, 0, 137, 2,
  0, 0, 0, 0, 138, 143,
  0, 0, 0, 0, 139, 144,
};

static const uint16_t lowerHead[] = {
  0, 0, 0, 145, 146, 147,
  0, 148, 149, 150, 151, 152,
  153, 154, 155, 2, 2, 156,
};
static const uint16_t lowerTrail[] = {
  0, 0, 0, 0, 0, 142,
  0, 0, 0, 0, 137, 2,
  0, 0, 0, 0, 138, 143,
  0, 0, 0, 0, 139, 144,
  0, 0, 0, 0, 149, 155,
  0, 0, 0, 145, 150, 2,
  0, 0, 0, 146, 151, 2,
  0, 0, 0, 147, 152, 156,
};

static const FlightPattern patterns[FLIGHT_PATTERNS] = {
  [0] = {9, 6, 4, narrowHead, 4, 1, narrowTrail},
  [1] = {9, 6, 4, wideHead, 4, 1, wideTrail},
  [2] = {9, 6, 4, pointedHead, 4, 1, pointedTrail},
  [3] = {8, 6, 6, roundHead, 6, 1, roundTrail},
  [4] = {7, 10, 8, giantHead, 8, 1, giantTrail},
  [5] = {9, 6, 4, pulsingHead, 6, 7, pulsingTrail},
  [6] = {10, 8, 2, slenderHead, 2, 7, slenderTrail},
  [7] = {10, 6, 2, twinHead, 2, 2, twinTrail},
  [9] = {6, 10, 10, orbHead, 10, 1, orbTrail},
  [10] = {11, 6, 3, upperHead, 6, 8, upperTrail},
  [11] = {11, 6, 3, lowerHead, 6, 8, lowerTrail},
};
/* Slot $18 points directly to tiles without an origin or terminator. */
const uint16_t flightTip[6][4] = {
  {112, 113, H(113), H(112)},
  {114, 1, H(1), H(114)},
  {115, 1, H(1), H(115)},
  {116, 1, H(1), H(116)},
  {117, 118, H(118), H(117)},
  {111, H(111)},
};

static const BattleEffectRow shortBeam[] = {
  ROW(14, H(26)),
  ROW(11, H(32), H(31), H(30), H(29), H(28), H(27)),
  ROW(0, 36, 36, 36, 36, 36, 36, 36, 36, 36, 36, 36, H(35), H(34), H(1), H(1), H(1), H(33)),
  ROW(0, V(36), V(36), V(36), V(36), V(36), V(36), V(36), V(36), V(36), V(36), V(36), HV(35), HV(34), HV(1), HV(1), HV(1), HV(33)),
  ROW(11, HV(32), HV(31), HV(30), HV(29), HV(28), HV(27)),
  ROW(14, HV(26)),
};

static const BattleEffectRow longBeam[] = {
  ROW(13, 119, 120, 121, H(121), H(120), H(119)),
  ROW(12, 122, 123, 124, 125, H(125), H(124), H(123), H(122)),
  ROW(11, 126, 127, 128, 1, 1, H(1), H(1), H(128), H(127), H(126)),
  ROW(11, 129, 130, 1, 1, 1, H(1), H(1), H(1), H(130), H(129)),
  ROW(0, 135, 135, 135, 135, 135, 135, 135, 135, 135, 135, 135, H(134), H(133), 1, 1, 1, H(1), H(1), H(1), H(132), H(131)),
  ROW(0, V(135), V(135), V(135), V(135), V(135), V(135), V(135), V(135), V(135), V(135), V(135), HV(134), HV(133), V(1), V(1), V(1), HV(1), HV(1), HV(1), HV(132), HV(131)),
  ROW(11, V(129), V(130), V(1), V(1), V(1), HV(1), HV(1), HV(1), HV(130), HV(129)),
  ROW(11, V(126), V(127), V(128), V(1), V(1), HV(1), HV(1), HV(128), HV(127), HV(126)),
  ROW(12, V(122), V(123), V(124), V(125), HV(125), HV(124), HV(123), HV(122)),
  ROW(13, V(119), V(120), V(121), HV(121), HV(120), HV(119)),
};
