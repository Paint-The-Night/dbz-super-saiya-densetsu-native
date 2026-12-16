#include "engine/growth.h"
#include "engine/roster.h"
#include "rom.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Headerless LoROM file offsets. Only the linker sections are read from
 * sections.bin. The C tables below have no access to the input image. */
enum { HEADER = 0x7fc0, CHECKSUM = HEADER+28, RANKS = 0xc28e,
       HERO_NAMES = 0x12bbe, NAME_TABLE = 0x130d9, GROWTH = 0x1413b, SHOPS = 0x1982f };

static void put_word(uint8_t *out, unsigned value) {
  out[0] = value;
  out[1] = value >> 8;
}

typedef struct {
  uint8_t heroes[8], names[0x13204-NAME_TABLE], shops[0x1994c-SHOPS];
} CardTables;

static bool pack_names(CardTables *out) {
  CardNames storage;
  if(!encode_card_names(&storage)) return false;
  size_t cursor = 2*SUPPORT_TYPES, shared = 0;
  for(unsigned i = 0; i < SUPPORT_TYPES; i++) {
    TextSpan name = storage.names[i];
    uint8_t *pointer = out->names+2*i;
    /* Goku and Gohan borrow the party name records. The two frog
     * items share one record. The two Launch records remain separate. */
    if(i == CARD_GOHAN || i == CARD_STORY_FROG) {
      unsigned alias = i == CARD_GOHAN ? CARD_STORY_GOHAN : CARD_FROG;
      if(name.size != storage.names[alias].size ||
         memcmp(name.data, storage.names[alias].data, name.size)) return false;
      memcpy(pointer, out->names+2*alias, 2);
      continue;
    }
    uint8_t *record;
    if(i == CARD_GOKU || i == CARD_STORY_GOHAN) {
      size_t offset = i == CARD_GOKU ? 0 : 4;
      if(name.size != 3) return false;
      record = out->heroes+offset;
      put_word(pointer, HERO_NAMES-0x8000+offset);
      shared += 4;
    } else {
      if(cursor+1+name.size > sizeof out->names) return false;
      record = out->names+cursor;
      put_word(pointer, NAME_TABLE-0x8000+cursor);
      cursor += 1+name.size;
    }
    record[0] = name.size;
    memcpy(record+1, name.data, name.size);
  }
  return cursor == sizeof out->names && shared == sizeof out->heroes;
}

static bool pack_shops(CardTables *out) {
  size_t cursor = MERCHANT_COUNT*3;
  unsigned address[STOCK_LISTS];
  for(unsigned i = 0; i < STOCK_LISTS; i++) {
    const StockList *stock = &stock_lists[i];
    if(!stock->count || stock->count > SUPPORT_CAPACITY ||
       cursor+stock->count+1 > sizeof out->shops) return false;
    address[i] = SHOPS-0x10000+cursor;
    memcpy(out->shops+cursor, stock->types, stock->count);
    cursor += stock->count;
    out->shops[cursor++] = 255;
  }
  for(unsigned i = 0; i < MERCHANT_COUNT; i++) {
    if(merchants[i].list >= STOCK_LISTS) return false;
    out->shops[i] = merchants[i].building;
    put_word(out->shops+MERCHANT_COUNT+2*i, address[merchants[i].list]);
  }
  return cursor == sizeof out->shops;
}

static void put_long(uint8_t *out, uint32_t value) {
  put_word(out, value);
  out[2] = value >> 16;
}

typedef struct {
  uint8_t identities[PATH_GUEST], limits[GROWTH_PATHS], records[0x151f6-GROWTH];
} GrowthTables;

static bool pack_growth(GrowthTables *out) {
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

typedef struct {
  uint8_t variation[16], stats[REV1_ENEMIES*14], moves[0x13f0b-0x137d2];
  uint8_t groups[REV1_GROUPS*ENEMY_SLOTS], patterns[MOVE_PATTERNS*(2+MOVE_CYCLE)];
} RosterTables;

static bool pack_roster(RosterTables *out) {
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

static int build(const uint8_t *original, uint8_t *image, size_t size, FILE *linked) {
  PlayerDeck deck = standard_player_deck();
  RosterTables roster;
  if(!pack_roster(&roster)) {
    fprintf(stderr, "Fighter data no longer fits the Rev 1 layout\n");
    return 0;
  }
  GrowthTables growth;
  if(!pack_growth(&growth)) {
    fprintf(stderr, "Character levels no longer fit the Rev 1 layout\n");
    return 0;
  }
  CardTables tables;
  if(!pack_names(&tables) || !pack_shops(&tables)) {
    fprintf(stderr, "Support cards no longer fit the Rev 1 layout\n");
    return 0;
  }
  const struct { size_t start, length; const uint8_t *data; } sections[] = {
    {0, 0x049c, NULL}, {0x06a0, 0x28, NULL}, {0x0887, 0x27, NULL},
    {0x0ae5, sizeof growth.identities, growth.identities},
    {HEADER, 64, NULL}, {0xc236, 0x58, NULL},
    {RANKS, sizeof deck.ranks, deck.ranks},
    {0xc584, sizeof support_attributes, support_attributes},
    {0xcb8b, sizeof support_prices, support_prices},
    {0xf7f2, sizeof roster.variation, roster.variation},
    {HERO_NAMES, sizeof tables.heroes, tables.heroes},
    {NAME_TABLE, sizeof tables.names, tables.names},
    {0x13214, sizeof roster.stats, roster.stats},
    {0x137d2, sizeof roster.moves, roster.moves},
    {0x13f0b, sizeof roster.groups, roster.groups},
    {GROWTH, sizeof growth.records, growth.records},
    {0x1850e, sizeof growth.limits, growth.limits},
    {0x1884b, sizeof technique_costs, technique_costs},
    {0x18fb5, sizeof roster.patterns, roster.patterns},
    {0x1903d, sizeof fighter_pattern, fighter_pattern},
    {SHOPS, sizeof tables.shops, tables.shops},
    {0x1f04f, sizeof training_sessions, training_sessions}
  };
  size_t cursor = 0, assembled = 0, generated = 0;
  for(unsigned i = 0; i < sizeof sections / sizeof sections[0]; i++) {
    size_t start = sections[i].start, length = sections[i].length;
    if(start < cursor || start >= size || length > size-start) return 0;
    memcpy(image+cursor, original+cursor, start-cursor);
    if(sections[i].data) {
      memcpy(image+start, sections[i].data, length);
      generated += length;
    } else {
      if(fread(image+start, 1, length, linked) != length) {
        fprintf(stderr, "Incomplete linked section at 0x%06zx\n", start);
        return 0;
      }
      assembled += length;
    }
    cursor = start+length;
  }
  if(fgetc(linked) != EOF || ferror(linked)) {
    fprintf(stderr, "Unexpected linked section layout\n");
    return 0;
  }
  memcpy(image+cursor, original+cursor, size-cursor);

  /* Each checksum/complement byte pair contributes 255 to the sum. */
  unsigned sum = 510;
  for(size_t i = 0; i < size; i++)
    if(i < CHECKSUM || i >= CHECKSUM+4) sum += image[i];
  put_word(image+CHECKSUM, ~sum);
  put_word(image+CHECKSUM+2, sum);

  char hash[65];
  dbz_sha256(image, size, hash);
  if(strcmp(hash, DBZ_ROM_SHA256) || memcmp(original, image, size)) {
    for(size_t i = 0; i < size; i++) {
      if(original[i] != image[i] && (i < CHECKSUM || i >= CHECKSUM+4)) {
        fprintf(stderr, "Mismatch at file offset 0x%06zx: expected %02x, built %02x\n",
                i, original[i], image[i]);
        break;
      }
    }
    fprintf(stderr, "Rebuild rejected, SHA-256 %s\n", hash);
    return 0;
  }
  printf("Partial rebuild of %zu bytes\n", size);
  printf("  %zu assembled code, 60 header and vectors, 4 checksum, %zu C tables\n",
         assembled-64, generated);
  printf("  %zu reconstructed, %zu copied from Rev 1\n",
         assembled+generated, size-assembled-generated);
  printf("Verified byte for byte, SHA-256 %s\n", hash);
  return 1;
}

int main(int argc, char **argv) {
  if(argc != 4) {
    fprintf(stderr, "Usage: dbz-rebuild original.sfc sections.bin new-output.sfc\n");
    return 1;
  }
  size_t size;
  uint8_t *original = dbz_read_rom(argv[1], &size);
  if(!original) return 1;
  FILE *linked = fopen(argv[2], "rb");
  uint8_t *image = malloc(size);
  if(!linked) perror(argv[2]);
  int ok = linked && image && build(original, image, size, linked);
  if(linked) fclose(linked);
  if(ok) {
    /* Never truncate the source image, including through a symlink. */
    FILE *out = fopen(argv[3], "wbx");
    if(!out) {
      perror(argv[3]);
      ok = 0;
    } else {
      ok = fwrite(image, 1, size, out) == size;
      if(fclose(out)) ok = 0;
      if(!ok) {
        fprintf(stderr, "Could not write %s\n", argv[3]);
        remove(argv[3]);
      }
    }
  }
  free(image);
  free(original);
  return ok ? 0 : 1;
}
