#ifndef FLIGHT_CHECK_H
#define FLIGHT_CHECK_H
#include "engine/flight.h"

typedef struct {
  bool locating;
  uint8_t zone, reinforcements;
  unsigned regions;
  FlightAnimation animation;
  PlayerMotion player;
  EncounterClock clock;
  EncounterResult result;
  uint8_t mode, course, group;
  bool animating, controlling, counting, pausing, selecting, failed;
  unsigned animations, controls, ticks, due, groups, pauses, skipped;
} FlightCheck;

void observe_flight(FlightCheck *c, unsigned site, const uint8_t *rom, const uint8_t *ram,
                    bool mapped);
#endif
