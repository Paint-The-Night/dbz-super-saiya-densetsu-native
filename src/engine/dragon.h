#ifndef ENGINE_DRAGON_H
#define ENGINE_DRAGON_H
#include "sprites.h"
#include "text.h"

typedef enum { SHENRON, PORUNGA } Dragon;
enum { SHENRON_TILES = 160, PORUNGA_TILES = 179, DRAGON_FACES = 83 };
enum {
  WHISKERS_A, WHISKERS_B, JAW_A, JAW_B, RIGHT_HORN, LEFT_HORN, CROWN, ISLAND_FLASH,
  DRAGON_POSES
};
typedef struct {
  uint8_t x, y, count;
  uint16_t tiles[12];
} DragonRow;
typedef struct { int8_t x, y; uint8_t tile; bool mirror; } DragonPart;
typedef struct { const DragonPart *parts; unsigned count; } DragonPose;

extern const uint16_t shenronColors[48], porungaColors[48], faceColors[32];
extern const DragonRow *const dragonMaps[4];
extern const unsigned dragonRows[4];
extern const DragonPose dragonPoses[DRAGON_POSES];
bool load_dragon_tiles(Dragon dragon, SpriteTile body[PORUNGA_TILES], SpriteTile faces[DRAGON_FACES]);
bool draw_dragon(uint8_t screen[][256][3], const TextFont *font, Dragon dragon, unsigned tick);
#endif
