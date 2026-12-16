#include "art.h"
#include "engine/growth.h"
#include "engine/profiles.h"
#include "rom.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Headerless LoROM file offsets. Only the linker sections are read from
 * sections.bin. The C sections below have no access to the input image. */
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

typedef struct {
  uint8_t identities[REV1_ENEMIES], cards[REV1_ENEMIES*2], targets[REV1_ENEMIES];
  uint8_t sizes[REV1_ENEMIES], anchors[REV1_ENEMIES*2];
  uint8_t positions[ENEMY_SLOTS*SIZE_CLASSES*2], ranks[RANK_SETS*CARD_WEIGHTS];
  uint8_t boosts[BOOST_LEVELS*ATTACK_RANKS], groups[(TRAINING_HOUSES+1)*TRAINING_CHOICES];
} ProfileTables;

static bool pack_profiles(ProfileTables *out) {
  static const uint8_t targetCode[] = {
    [TARGET_RANDOM]=1, [TARGET_FRONT]=2, [TARGET_HIGH_HP]=4, [TARGET_LOW_HP]=7,
    [TARGET_STRONGEST]=5, [TARGET_WEAKEST]=8, [TARGET_LEADER]=9,
    [TARGET_FORM_NINE]=10, [TARGET_STRONGER]=11
  };
  for(unsigned i = 0; i < REV1_ENEMIES; i++) {
    EnemyType fighter;
    if(!standard_fighter(&fighter, i)) return false;
    out->identities[i] = fighter.identity | (fighter.noSchoolBonus ? 128 : 0);
    out->sizes[i] = fighter_layouts[i].size;
    out->anchors[2*i] = fighter.anchor.x;
    out->anchors[2*i+1] = fighter.anchor.y;

    const BattleProfile *profile = &battle_profiles[i];
    if((unsigned)profile->first > TARGET_STRONGER || (unsigned)profile->second > TARGET_STRONGER ||
       (unsigned)profile->suit > OWN_OR_FIVE) return false;
    if(profile->defaultCards && (profile->attack || profile->defense || profile->suit)) return false;
    if(profile->defaultTargets && (profile->first || profile->second)) return false;
    out->cards[2*i] = profile->defaultCards ? 16 : profile->suit;
    out->cards[2*i+1] = 16*profile->attack + profile->defense;
    out->targets[i] = profile->defaultTargets ? 0 :
        targetCode[profile->first] + 16*targetCode[profile->second];
  }

  for(unsigned size = 0; size < SIZE_CLASSES; size++) {
    for(unsigned slot = 0; slot < ENEMY_SLOTS; slot++) {
      EnemyPosition pos = battle_positions[size][slot];
      uint8_t *p = out->positions + 2*(slot*SIZE_CLASSES+size);
      if(slot < SPRITE_SLOTS) {
        p[0] = pos.x;
        p[1] = pos.y;
      } else {
        if(pos.x >= BACKDROP_SIDE || pos.y >= BACKDROP_SIDE) return false;
        put_word(p, 2*(pos.y*BACKDROP_SIDE+pos.x));
      }
    }
  }
  for(unsigned i = 0; i < RANK_SETS; i++)
    if(!enemy_ranks(i, out->ranks + i*CARD_WEIGHTS)) return false;
  memcpy(out->boosts, standard_boosts.factors, sizeof out->boosts);
  memcpy(out->groups, training_opponents.groups, sizeof out->groups);
  return true;
}

static int by_offset(const void *left, const void *right) {
  const Section *a = left, *b = right;
  return (a->start > b->start) - (a->start < b->start);
}

static int build(const uint8_t *original, uint8_t *image, size_t size, FILE *linked) {
  PlayerDeck deck = standard_player_deck();
  ProfileTables profiles;
  if(!pack_profiles(&profiles)) {
    fprintf(stderr, "Invalid fighter profile or placement\n");
    return 0;
  }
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
  const Section fixed[] = {
    {0, 0x049c, NULL}, {0x06a0, 0x28, NULL}, {0x0887, 0x27, NULL},
    {0x0ae5, sizeof growth.identities, growth.identities},
    {HEADER, 64, NULL}, {0xc236, 0x58, NULL},
    {RANKS, sizeof deck.ranks, deck.ranks},
    {0xc584, sizeof support_attributes, support_attributes},
    {0xcb8b, sizeof support_prices, support_prices},
    {0xf7f2, sizeof roster.variation, roster.variation},
    {0xfc2d, sizeof profiles.positions, profiles.positions},
    {0xfca7, sizeof profiles.sizes, profiles.sizes},
    {0xfd79, sizeof profiles.anchors, profiles.anchors},
    {HERO_NAMES, sizeof tables.heroes, tables.heroes},
    {NAME_TABLE, sizeof tables.names, tables.names},
    {0x13214, sizeof roster.stats, roster.stats},
    {0x137d2, sizeof roster.moves, roster.moves},
    {0x13f0b, sizeof roster.groups, roster.groups},
    {GROWTH, sizeof growth.records, growth.records},
    {0x158a5, 0x70, NULL},
    {0x15915, sizeof profiles.groups, profiles.groups},
    {0x1850e, sizeof growth.limits, growth.limits},
    {0x1884b, sizeof technique_costs, technique_costs},
    {0x18fb5, sizeof roster.patterns, roster.patterns},
    {0x1903d, sizeof fighter_pattern, fighter_pattern},
    {SHOPS, sizeof tables.shops, tables.shops},
    {0x1f04f, sizeof training_sessions, training_sessions},
    {0x68200, sizeof profiles.identities, profiles.identities},
    {0x6829e, sizeof profiles.cards, profiles.cards},
    {0x68370, sizeof profiles.targets, profiles.targets},
    {0xe8cd0, sizeof profiles.ranks, profiles.ranks},
    {0xe8d70, sizeof enemy_suits, enemy_suits},
    {0xe8e7b, sizeof profiles.boosts, profiles.boosts}
  };
  enum { FIXED_COUNT = sizeof fixed / sizeof fixed[0] };
  Section sections[FIXED_COUNT + MAX_ART_SECTIONS + SCREEN_SECTIONS + MAX_PORTRAIT_SECTIONS + LANDSCAPE_SECTIONS + MAX_FIELD_SECTIONS + MAX_CAST_SECTIONS + TRAVEL_SECTIONS + CONVERSATION_SECTIONS + MESSAGE_SECTIONS];
  memcpy(sections, fixed, sizeof fixed);
  size_t artCount = pack_sprite_sections(sections+FIXED_COUNT);
  if(!artCount) {
    fprintf(stderr, "Cannot encode fighter sprites\n");
    return 0;
  }
  if(!pack_screen_sections(sections+FIXED_COUNT+artCount)) {
    fprintf(stderr, "Cannot encode battle screen graphics\n");
    return 0;
  }
  artCount += SCREEN_SECTIONS;
  size_t portraits = pack_portrait_sections(sections+FIXED_COUNT+artCount);
  if(!portraits) {
    fprintf(stderr, "Cannot encode actor portraits\n");
    return 0;
  }
  artCount += portraits;
  if(!pack_landscapes(sections+FIXED_COUNT+artCount)) {
    fprintf(stderr, "Cannot encode landscapes\n");
    return 0;
  }
  artCount += LANDSCAPE_SECTIONS;
  size_t field = pack_field_art(sections+FIXED_COUNT+artCount);
  if(!field) {
    fprintf(stderr, "Cannot encode field sprites and scenery\n");
    return 0;
  }
  artCount += field;
  size_t cast = pack_cast(sections+FIXED_COUNT+artCount);
  if(!cast) {
    fprintf(stderr, "Cannot encode actor poses and residents\n");
    return 0;
  }
  artCount += cast;
  if(!pack_travel(sections+FIXED_COUNT+artCount)) {
    fprintf(stderr, "Cannot encode travel and encounter tables\n");
    return 0;
  }
  artCount += TRAVEL_SECTIONS;
  if(!pack_conversations(sections+FIXED_COUNT+artCount)) {
    fprintf(stderr, "Cannot encode dialogue branches and scripts\n");
    return 0;
  }
  artCount += CONVERSATION_SECTIONS;
  if(!pack_messages(sections+FIXED_COUNT+artCount)) {
    fprintf(stderr, "Cannot encode Japanese dialogue\n");
    return 0;
  }
  artCount += MESSAGE_SECTIONS;
  qsort(sections, FIXED_COUNT+artCount, sizeof *sections, by_offset);
  size_t cursor = 0, assembled = 0, generated = 0;
  for(unsigned i = 0; i < FIXED_COUNT+artCount; i++) {
    size_t start = sections[i].start, length = sections[i].length;
    if(start < cursor || start >= size || length > size-start) {
      fprintf(stderr, "Overlapping or out-of-range section at 0x%06zx\n", start);
      return 0;
    }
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

  /* training.s reserves each immediate operand with its house index.
   * Check the instruction layout before resolving the building IDs. */
  for(unsigned i = 0; i < TRAINING_HOUSES; i++) {
    uint8_t *compare = image + 0x158b4 + i*6;
    if(compare[0] != 0xc9 || compare[1] != i) {
      fprintf(stderr, "Invalid training house operand %u\n", i);
      return 0;
    }
    compare[1] = training_opponents.buildings[i];
  }
  assembled -= TRAINING_HOUSES;
  generated += TRAINING_HOUSES;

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
  printf("  %zu assembled code, 60 header and vectors, 4 checksum, %zu C tables and graphics\n",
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
