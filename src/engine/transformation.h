#ifndef ENGINE_TRANSFORMATION_H
#define ENGINE_TRANSFORMATION_H
#include "sprites.h"

/* Frieza's second-to-third form transformation. */
enum {
  FORM_BODY_TILES = 87, FORM_PART_TILES = 374, FORM_ROWS = 13,
  FORM_GROUPS = 21, FORM_STAGES = 8, FORM_STEPS = 56, FORM_FINAL = 54,
  FORM_CLOCK = 175, FORM_MESSAGE_DELAY = 9, FORM_PAGE_DELAY = 2
};
typedef struct { uint8_t x,y,count,tiles[10]; } FormRow;
typedef struct { int8_t x,y; uint16_t tile; } FormPiece;
typedef struct {
  uint8_t x,y;
  bool large;
  uint8_t priority;
  const FormPiece *pieces;
  unsigned count;
} FormGroup;
typedef struct { unsigned count; uint8_t groups[6]; } FormStage;
extern const bool formFlash[8];
extern const FormGroup formGroups[FORM_GROUPS];
extern const FormRow formRows[FORM_ROWS];
extern const FormStage formStages[FORM_STAGES];
extern const uint8_t formSteps[FORM_STEPS], formSounds[FORM_STEPS], footCycle[8];
extern const uint16_t formBodyColors[16], formPartsColors[16];
bool load_transformation_tiles(SpriteTile *body, SpriteTile *parts);
bool draw_transformation(uint8_t screen[][256][3], unsigned clock, unsigned step);
#endif
