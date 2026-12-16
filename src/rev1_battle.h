#ifndef DBZ_REV1_BATTLE_H
#define DBZ_REV1_BATTLE_H
#include "engine/growth.h"
#include "engine/roster.h"

/* The cartridge writer and the Rev 1 technique compatibility rules
 * share the on-cartridge ordering. Gameplay uses ordinary MoveLists. */
enum { GROWTH = 0x1413b };
typedef struct {
  uint8_t identities[PATH_GUEST], limits[GROWTH_PATHS], records[0x151f6-GROWTH];
} GrowthTables;
typedef struct {
  uint8_t variation[16], stats[REV1_ENEMIES*14], moves[0x13f0b-0x137d2];
  uint8_t groups[REV1_GROUPS*ENEMY_SLOTS], patterns[MOVE_PATTERNS*(2+MOVE_CYCLE)];
} RosterTables;

bool pack_growth(GrowthTables *out);
bool pack_roster(RosterTables *out);
bool rev1_move_extras(MoveExtras extras[REV1_ENEMIES]);
#endif
