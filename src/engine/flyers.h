#ifndef DBZ_FLYERS_H
#define DBZ_FLYERS_H
#include <stdint.h>

/* Coordinates on the 256 pixel square used for zooms and rotation. */
typedef struct {
  int left, top, width, height;
  const char *pixels;
} FlightDrawing;

typedef enum {
  FLY_GOKU,
  FLY_GOKU_SUPER,
  FLY_PICCOLO,
  FLY_PICCOLO_ALT1,
  FLY_RADITZ,
  FLY_GOHAN,
  FLY_GOHAN_SUPER,
  FLY_KRILLIN,
  FLY_TIEN,
  FLY_YAMCHA,
  FLY_CHIAOTZU,
  FLY_NAPPA,
  FLY_VEGETA,
  FLY_VEGETA_SUPER,
  FLY_CUI,
  FLY_CUI_ALT1,
  FLY_CUI_ALT2,
  FLY_DODORIA,
  FLY_DODORIA_ALT1,
  FLY_DODORIA_ALT2,
  FLY_ZARBON,
  FLY_ZARBON_TRANSFORMED,
  FLY_ZARBON_TRANSFORMED_ALT1,
  FLY_ZARBON_TRANSFORMED_ALT2,
  FLY_NAMEKIAN,
  FLY_NAMEKIAN_ALT1,
  FLY_GULDO,
  FLY_GULDO_ALT1,
  FLY_GULDO_ALT2,
  FLY_RECOOME,
  FLY_RECOOME_ALT1,
  FLY_RECOOME_ALT2,
  FLY_BURTER,
  FLY_BURTER_ALT1,
  FLY_BURTER_ALT2,
  FLY_JEICE,
  FLY_JEICE_ALT1,
  FLY_JEICE_ALT2,
  FLY_GINYU,
  FLY_GINYU_ALT1,
  FLY_GINYU_ALT2,
  FLY_FRIEZA_FIRST,
  FLY_FRIEZA_SECOND,
  FLY_FRIEZA_THIRD,
  FLY_FRIEZA_FINAL,
  FLYER_COUNT
} Flyer;

typedef struct {
  unsigned drawing, colorCount;
  uint16_t colors[16]; /* Slot zero is transparent. */
} FlightStyle;

enum { FLIGHT_DRAWINGS = 24 };
extern const FlightDrawing flightDrawings[FLIGHT_DRAWINGS];
extern const FlightStyle flightStyles[FLYER_COUNT];
#endif
