#ifndef FIELD_GAME_H
#define FIELD_GAME_H
#include "actor_assets.h"
#include "dialogue_assets.h"
#include "object_assets.h"

enum { FIELD_WIDTH = 256, FIELD_HEIGHT = 240 };
typedef uint8_t FieldScreen[FIELD_HEIGHT][FIELD_WIDTH][3];

typedef struct {
  DialogueCursor cursor;
  TextMessage message;
  TextSpan inserts[6];
  size_t offset;
  TextPage page;
  Portrait face;
  PortraitPlacement placement;
  bool more, visible;
  uint16_t offer, reward;
  uint8_t digits[3];
} ConversationView;

typedef struct {
  const uint8_t *rom;
  TerrainAssets terrain;
  TerrainArt background;
  ActorAssets actors;
  FieldSpriteArt sprites;
  FieldAppearance look;
  ActorPose poses[PLAYER_POSES];
  SpritePart parts[PLAYER_POSES][WORLD_PART_LIMIT];
  FieldState field;
  FieldObjects objects;
  DialogueBook book;
  TextFont font;
  ConversationView talk;
  SupportInventory inventory;
  uint16_t balance;
  uint8_t flags[STORY_BYTES];
  unsigned tick, pose;
  int building;
} FieldGame;

/* Keep the validated image and game in place for the entire session. */
bool start_field_game(FieldGame *game, const uint8_t *rom, size_t size);
typedef struct {
  Facing direction;
  bool interact, leave, toggleFlight;
  FlightInput flight;
} FieldControls;
bool step_field_game(FieldGame *game, FieldControls controls);
bool render_field_game(const FieldGame *game, FieldScreen screen);
#endif
