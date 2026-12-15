#ifndef TERRAIN_CHECK_H
#define TERRAIN_CHECK_H
#include "terrain_assets.h"
#include "flight_check.h"
#include "engine/movement.h"

typedef struct TerrainCheck {
  TerrainAssets assets;
  FlightCheck flight;
  PlayerMotion expectedPlayer;
  FollowCamera expectedCamera;
  FieldStep expectedStep;
  bool fieldPending;
  unsigned fields;
  PlayerMotion player;
  TerrainContact contact;
  unsigned headings, steps, collisions, probes;
  uint8_t course, scrollFlags;
  bool turning, stepping, probing;
  FollowCamera follow;
  WorldPoint oldPosition;
  TerrainUpdate update;
  MapExits exits;
  Travel travel;
  uint8_t variant;
  bool following, loading, testing, transition;
  unsigned moves, lists, attempts, transitions;
  TerrainRow row;
  TerrainColumn column;
  WorldPoint camera;
  uint16_t tile;
  unsigned initialColumn, queue, tiles, rows, columns, cameras, skipped;
  bool initializing, fetching, streamingRow, streamingColumn, positioning, failed;
} TerrainCheck;

void observe_terrain(TerrainCheck *check, unsigned pc, const uint8_t *rom,
                     const uint8_t *ram, bool mapped);
void observe_motion(TerrainCheck *check, unsigned pc, const uint8_t *rom,
                    const uint8_t *ram, bool mapped, bool carry);
void predict_field(TerrainCheck *check, const uint8_t *rom, const uint8_t *ram,
                   const FieldObjects *objects);
void check_field(TerrainCheck *check, const uint8_t *ram);
#endif
