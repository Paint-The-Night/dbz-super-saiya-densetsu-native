#ifndef ENGINE_FLIGHT_LAYOUT_H
#define ENGINE_FLIGHT_LAYOUT_H
#include "flyers.h"

/* The order of the tiles matters while the next fighter loads. */
enum { FLIGHT_LITERAL = 0x80, FLIGHT_REPEAT, FLIGHT_ASCENDING, FLIGHT_GAP = 255, FLIGHT_MAX_TILES = 76 };

typedef struct { uint8_t mode, length, indices[14]; } FlightRun;
typedef struct { uint8_t left; FlightRun runs[3]; } FlightStrip;
typedef struct { unsigned count; FlightStrip rows[10]; } FlightSheet;

extern const FlightSheet flyerSheets[FLIGHT_DRAWINGS];
#endif
