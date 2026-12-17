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
  FLY_TSUMURI,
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
  FLY_GURIN,
  FLY_STROCK,
  FLY_DODORIA,
  FLY_GOMAN,
  FLY_APRICO,
  FLY_ZARBON,
  FLY_ZARBON_TRANSFORMED,
  FLY_AVOCADO,
  FLY_MANDARIN,
  FLY_NAIL,
  FLY_MAIMA,
  FLY_GULDO,
  FLY_ZERA,
  FLY_PURIN,
  FLY_RECOOME,
  FLY_AASU,
  FLY_SOFUTO,
  FLY_BURTER,
  FLY_MARIGAN,
  FLY_JAN,
  FLY_JEICE,
  FLY_PANIRA,
  FLY_MUSU,
  FLY_GINYU,
  FLY_MIRUGA,
  FLY_RAKUTO,
  FLY_FRIEZA_FIRST,
  FLY_FRIEZA_SECOND,
  FLY_FRIEZA_THIRD,
  FLY_FRIEZA_FINAL,
  FLYER_COUNT
} Flyer;

typedef struct {
  uint16_t lineColor;
  int bankAngle; /* Signed turn in 1/256 revolutions. */
  unsigned drawing, colorCount;
  uint16_t colors[16]; /* Slot zero is transparent. */
} FlightStyle;

enum { FLIGHT_DRAWINGS = 24 };
extern const FlightDrawing flightDrawings[FLIGHT_DRAWINGS];
extern const FlightStyle flightStyles[FLYER_COUNT];
/* FLYER_COUNT means this fighter has no close-up. */
Flyer battle_flyer(unsigned fighter);
#endif
