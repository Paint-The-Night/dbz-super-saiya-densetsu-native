#ifndef ENGINE_BACKDROPS_H
#define ENGINE_BACKDROPS_H
#include <stdint.h>
#include <stddef.h>

typedef enum {
  LIGHT_COLUMNS, RUSH_LINES, RADIAL_LINES, COLUMN_BANDS, HORIZONTAL_BANDS,
  OFFSET_BURST, DIAGONAL_LINES, DIAGONAL_BAND, COLOR_RINGS, BATTLE_BACKDROPS
} BattleBackdrop;

enum { BACKDROP_CELLS = 32*32 };
/* Returns the number of cells written, including any partial final row. */
size_t battle_backdrop(BattleBackdrop id, uint16_t cells[BACKDROP_CELLS]);
#endif
