#include "rev1_battle.h"
#include <string.h>

static void put_word(uint8_t *out, unsigned value) {
  out[0] = value;
  out[1] = value >> 8;
}

static void put_long(uint8_t *out, uint32_t value) {
  put_word(out, value);
  out[2] = value >> 16;
}

bool pack_growth(GrowthTables *out) {
  const unsigned base = 0xc13b;
  size_t cursor = 2*GROWTH_PATHS;
  for(unsigned i = 0; i < GROWTH_PATHS; i++) {
    const GrowthPath *path = &standard_growth[i];
    if(i < PATH_GUEST) out->identities[i] = path->heroType;
    out->limits[i] = path->maximum;
    /* The cartridge stores full tables even for the three heroes capped
     * at 47. Fixed allies and the story guest point back to Goku. */
    unsigned count = i <= PATH_VEGETA ? MAX_LEVEL : i == PATH_DENDE ? 3 : 0;
    if(path->maximum > count || path->formLevel > count ||
       cursor + 11*count > sizeof out->records) return false;
    put_word(out->records + 2*i, base + (count ? cursor : 2*GROWTH_PATHS));
    for(unsigned j = 0; j < count; j++) {
      const Level *row = &path->levels[j];
      if(row->powerGain > 0xffffff || row->experience > 0xffffff) return false;
      uint8_t *p = out->records + cursor;
      put_long(p, row->powerGain);
      put_long(p+3, row->experience);
      put_word(p+6, row->maxHp);
      put_word(p+8, row->kiGain);
      p[10] = row->rating;
      cursor += 11;
    }
  }
  return cursor == sizeof out->records;
}

bool pack_roster(RosterTables *out) {
  for(unsigned i = 0; i < 8; i++) put_word(out->variation + 2*i, power_variation[i]);
  for(unsigned i = 0; i < REV1_GROUPS; i++) {
    for(unsigned j = 0; j < ENEMY_SLOTS; j++) {
      unsigned id = standard_groups[i].type[j];
      if(id != EMPTY_ENEMY && id >= REV1_ENEMIES) return false;
      out->groups[i*ENEMY_SLOTS+j] = id;
    }
  }
  for(unsigned i = 0; i < MOVE_PATTERNS; i++) {
    unsigned offset = 2*MOVE_PATTERNS + i*MOVE_CYCLE;
    put_word(out->patterns + 2*i, 0x8fb5 + offset);
    memcpy(out->patterns + offset, move_patterns[i], MOVE_CYCLE);
  }

  size_t cursor = 2*REV1_ENEMIES;
  for(unsigned i = 0; i < REV1_ENEMIES; i++) {
    const FighterStats *stats = &fighter_stats[i];
    if(stats->power > 0xffffff || stats->experience > 0xffffff) return false;
    uint8_t *p = out->stats + 14*i;
    p[0] = stats->school;
    p[1] = stats->level;
    put_word(p+2, stats->hp);
    put_long(p+4, stats->power);
    put_word(p+7, stats->ki);
    p[9] = stats->defense;
    p[10] = stats->rating;
    put_long(p+11, stats->experience);

    MoveList resolved;
    if(!standard_moves(&resolved, i)) return false;
    unsigned owner = technique_owner(i);
    uint8_t *pointer = out->moves + 2*i;
    if(owner < i) {
      memcpy(pointer, out->moves + 2*owner, 2);
      continue;
    }
    const TechniqueSet *set = fighter_techniques(i);
    unsigned count = set->count;
    if(owner != i || cursor + 1 + 4*count > sizeof out->moves) return false;
    put_word(pointer, 0xb7d2 + cursor);
    out->moves[cursor++] = count;
    /* The cartridge stores parallel arrays for IDs, parameters and strengths. */
    for(unsigned j = 0; j < count; j++) {
      Technique move = set->moves[j];
      out->moves[cursor+j] = move.id;
      out->moves[cursor+count+j] = move.parameter;
      put_word(out->moves + cursor + 2*count + 2*j, move.strength);
    }
    cursor += 4*count;
  }
  return cursor == sizeof out->moves;
}

/* $03:8808 and $03:881D compute byte offsets even when the search
 * at $03:8838 advances by more than 255 rows. */
static MoveParameters read_parameters(const uint8_t *list, unsigned row) {
  uint8_t parameter = 1 + list[0] + row;
  uint8_t strength = 1 + 2 * (list[0] + row);
  return (MoveParameters){list[parameter], list[strength], true};
}

/* Missing IDs cause an unbounded family lookup in Rev 1. Only the low
 * byte of the resulting row contributes to the parameters. Recreate the
 * adjacent move, formation and level tables once at setup. */
bool rev1_move_extras(MoveExtras extras[REV1_ENEMIES]) {
  RosterTables roster;
  GrowthTables growth;
  if(!pack_roster(&roster) || !pack_growth(&growth)) return false;
  uint8_t data[sizeof roster.moves + sizeof roster.groups + sizeof growth.records];
  memcpy(data, roster.moves, sizeof roster.moves);
  memcpy(data+sizeof roster.moves, roster.groups, sizeof roster.groups);
  memcpy(data+sizeof roster.moves+sizeof roster.groups, growth.records, sizeof growth.records);

  /* Scan backwards so each fighter sees the nearest match after its
   * count byte. Two non-technique values first occur in later code,
   * at $02:DC8F and $02:D90F. Only their positions matter here. */
  const unsigned base = 0xb7d2;
  unsigned match[256] = {[0x9b]=0xdc8f, [0xd9]=0xd90f};
  unsigned end = sizeof data;
  for(unsigned i = REV1_ENEMIES; i-- > 0;) {
    unsigned owner = technique_owner(i);
    if(owner < i) continue;
    unsigned address = roster.moves[2*i] + 256u*roster.moves[2*i+1];
    unsigned start = address-base;
    if(start > sizeof data-256 || start >= end) return false;
    while(end > start+1) {
      end--;
      match[data[end]] = base+end;
    }
    const uint8_t *list = data+start;
    for(unsigned family = 0; family < 256; family++) {
      if(match[family] <= address) return false;
      extras[i].families[family] = read_parameters(list, match[family]-address-1);
    }
    for(unsigned j = 0; j < 2; j++)
      extras[i].extraTiers[j] = read_parameters(list, list[0]+j);
  }
  for(unsigned i = 0; i < REV1_ENEMIES; i++)
    if(technique_owner(i) < i) extras[i] = extras[technique_owner(i)];
  return true;
}
