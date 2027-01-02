#ifndef ENGINE_GROWTH_H
#define ENGINE_GROWTH_H
#include "progression.h"

enum {
  PATH_GOKU, PATH_GOHAN, PATH_PICCOLO, PATH_KRILLIN, PATH_TIEN,
  PATH_YAMCHA, PATH_CHIAOTZU, PATH_VEGETA, PATH_NAIL, PATH_TSUMURI,
  PATH_MAIMA, PATH_DENDE, PATH_GUEST
};

extern const uint8_t elder_forms[PATH_CHIAOTZU+1];
extern const uint8_t reserve_forms[PATH_CHIAOTZU+1];
extern const GrowthPath standard_growth[GROWTH_PATHS];
#endif
