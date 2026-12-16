#ifndef ENGINE_PORTRAITS_H
#define ENGINE_PORTRAITS_H
#include "actors.h"
#include "roster.h"

/* The first 105 speaker indices coincide with the battle roster.
 * The remaining entries include story actors, objects and alternate art. */
enum {
  PORTRAIT_ELDER = REV1_ENEMIES,
  PORTRAIT_ROSHI, PORTRAIT_LAVENDER_HAIR_107, PORTRAIT_POPO,
  PORTRAIT_PUAR, PORTRAIT_KING_KAI_ALT, PORTRAIT_GURU,
  PORTRAIT_MASTER, PORTRAIT_CAT_113, PORTRAIT_BLONDE_114,
  PORTRAIT_SEER_115, PORTRAIT_SOLDIER, PORTRAIT_CHICHI,
  PORTRAIT_OOLONG, PORTRAIT_SHENRON, PORTRAIT_PORUNGA,
  PORTRAIT_RED_SCOUTER, PORTRAIT_GREEN_SCOUTER, PORTRAIT_YAJIROBE_ALT,
  PORTRAIT_VEGETA_ALT, PORTRAIT_MOON, PORTRAIT_BUBBLES,
  PORTRAIT_FLASH, PORTRAIT_RADAR, PORTRAIT_DRAGON,
  PORTRAIT_DOG, PORTRAIT_WARRIOR, PORTRAIT_BLUE_HAIR_132,
  PORTRAIT_GOKU_ALT, PORTRAIT_PICCOLO_ALT, PORTRAIT_SAIBAMAN_ALT,
  PORTRAIT_CHILD_136, PORTRAIT_DRAGON_ALT, PORTRAIT_BALL_1,
  PORTRAIT_BALL_2, PORTRAIT_BALL_3, PORTRAIT_BALL_4,
  PORTRAIT_BALL_5, PORTRAIT_BALL_6, PORTRAIT_BALL_7,
  PORTRAIT_NAMEKIAN_145, PORTRAIT_NAMEKIAN_146, PORTRAIT_NAMEKIAN_147,
  PORTRAIT_DOG_148, PORTRAIT_GRAVITY_ALT, PORTRAIT_MACHINE,
  PORTRAIT_DRAGON_151,
  ACTOR_PALETTES, NO_PORTRAIT = 255, PORTRAIT_SIZE = 32
};

typedef struct {
  Palette palette;
  uint8_t pixels[PORTRAIT_SIZE][PORTRAIT_SIZE];
} Portrait;

/* A speaker can borrow the drawing and colors from different records. */
typedef struct { uint8_t drawing, colors; } PortraitSource;
extern const PortraitSource portrait_sources[ACTOR_PALETTES];

bool actor_palette(Palette *out, unsigned index);
bool load_portrait(Portrait *out, unsigned speaker);

/* Convert a face to or from sixteen row-major SNES 4bpp tiles. */
bool portrait_tiles(uint8_t tiles[512], const Portrait *face);
bool portrait_from_tiles(Portrait *out, const uint8_t tiles[512], const Palette *palette);
/* Produce the graphics compressor input. A null face reserves a blank half. */
bool encode_portrait_pair(uint8_t data[1024], const Portrait *first, const Portrait *second);
#endif
