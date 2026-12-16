#include "battle_assets.h"
#include "engine/graphics.h"
#include "lorom.h"
#include <string.h>

static unsigned word(const uint8_t *p) { return p[0] + 256u * p[1]; }

/* $03:8808 and $03:881D compute byte offsets even when the search
 * at $03:8838 advances by more than 255 rows. */
static MoveParameters read_parameters(const uint8_t *list, unsigned row) {
  uint8_t parameter = 1 + list[0] + row;
  uint8_t strength = 1 + 2 * (list[0] + row);
  return (MoveParameters){list[parameter], list[strength], true};
}

/* Bound the original first-match search to the containing ROM bank.
 * Decode once so the battle loop never needs the original byte layout. */
static bool load_move_extras(MoveExtras *extras, const uint8_t *rom, unsigned address) {
  unsigned length = 65536 - (address & 65535);
  const uint8_t *list = lorom_span(rom, address, length);
  if(!list || length < 256) return false;
  *extras = (MoveExtras){0};
  for(unsigned i = 0; i < 2; i++)
    extras->extraTiers[i] = read_parameters(list, list[0] + i);
  for(unsigned i = 1; i < length; i++) {
    MoveParameters *entry = &extras->families[list[i]];
    if(!entry->available) *entry = read_parameters(list, i-1);
  }
  return true;
}

BattleRules battle_rules(const BattleAssets *assets) {
  return (BattleRules){&assets->catalog, assets->moves, assets->kiCosts, assets->growth,
                       &assets->boosts};
}

bool load_battle_assets(BattleAssets *assets, const uint8_t *rom) {
  /* $02:D8B4 compares building IDs, then indexes $02:D915. */
  for(unsigned i = 0; i < TRAINING_HOUSES; i++)
    assets->training.buildings[i] = rom[0x158b5 + i*6];
  for(unsigned row = 0; row <= TRAINING_HOUSES; row++) {
    for(unsigned i = 0; i < TRAINING_CHOICES; i++) {
      unsigned group = rom[0x15915 + row*TRAINING_CHOICES + i];
      if(group >= REV1_GROUPS) return false;
      assets->training.groups[row][i] = group;
    }
  }
  memcpy(assets->boosts.factors, rom + 0xe8e7b, sizeof assets->boosts.factors);
  memcpy(assets->deck.ranks, rom + 0xc28e, sizeof assets->deck.ranks);
  memcpy(assets->kiCosts, rom + 0x1884b, sizeof assets->kiCosts);
  memcpy(assets->identities, rom + 0x68200, sizeof assets->identities);
  for(unsigned i = 0; i < GROWTH_PATHS; i++) {
    GrowthPath *path = &assets->growth[i];
    *path = (GrowthPath){.minimum = i == 7 ? 17 : 0, .maximum = rom[0x1850e + i]};
    /* Twelve recruitment identities precede code at $00:8AF1. Path
     * twelve has a growth pointer but no corresponding identity. */
    path->heroType = i < 12 ? rom[0xae5+i] : EMPTY_ENEMY;
    if(i < 12 && path->heroType >= REV1_ENEMIES) return false;
    path->fixedStats = i >= 8 && i <= 10;
    if(path->maximum > MAX_LEVEL) return false;
    unsigned address = 0x020000 + word(rom + 0x1413b + 2*i);
    /* Scene 102 reads Piccolo's final row directly even though normal
     * growth stops one level earlier. */
    if(i == 2) path->formLevel = 48;
    unsigned rows = path->formLevel ? path->formLevel : path->maximum;
    const uint8_t *p = lorom_span(rom, address, 11 * rows);
    if(!p) return false;
    for(unsigned j = 0; j < rows; j++, p += 11) {
      path->levels[j] = (Level){
        .powerGain=word(p) + 65536u*p[2], .experience=word(p+3) + 65536u*p[5],
        .maxHp=word(p+6), .kiGain=word(p+8), .rating=p[10]
      };
    }
  }
  assets->catalog = (EnemyCatalog){.types = assets->types, .typeCount = REV1_ENEMIES};
  for(unsigned i = 0; i < 8; i++)
    assets->catalog.variation[i] = word(rom + 0xf7f2 + i * 2);
  for(unsigned i = 0; i < REV1_GROUPS; i++) {
    for(unsigned j = 0; j < ENEMY_SLOTS; j++) {
      uint8_t type = rom[0x13f0b + ENEMY_SLOTS * i + j];
      if(type != EMPTY_ENEMY && type >= REV1_ENEMIES) return false;
      assets->groups[i].type[j] = type;
    }
  }
  for(unsigned i = 0; i < REV1_ENEMIES; i++) {
    unsigned moves = 0x020000 + word(rom + 0x137d2 + 2*i);
    const uint8_t *list = lorom_span(rom, moves, 1);
    if(!list || !list[0] || list[0] > MAX_MOVES ||
       !lorom_span(rom, moves, 4 * list[0] + 1)) return false;
    MoveList *set = &assets->moves[i];
    set->count = list[0];
    if(!load_move_extras(&assets->extras[i], rom, moves)) return false;
    set->extras = &assets->extras[i];
    unsigned pattern = rom[0x1903d + i];
    if(pattern > 16) return false;
    unsigned sequence = 0x030000 + word(rom + 0x18fb5 + 2*pattern);
    const uint8_t *cycle = lorom_span(rom, sequence, MOVE_CYCLE);
    if(!cycle) return false;
    for(unsigned j = 0; j < MOVE_CYCLE; j++) {
      set->cycle[j] = cycle[j] == 0xff ? 0 : cycle[j];
      if(set->cycle[j] >= set->count) return false;
    }
    for(unsigned j = 0; j < set->count; j++) {
      /* Rev 1 reads only the first byte of each two-byte strength entry. */
      set->entries[j] = (BattleMove){
        .id=list[1+j], .kiCost=rom[0x1884b + list[1+j]],
        .parameter=list[1+set->count+j], .strength=list[1+2*set->count+2*j]
      };
    }
    const uint8_t *p = rom + 0x13214 + i * 14;
    static const TargetRule strategies[] = {
      TARGET_RANDOM, TARGET_RANDOM, TARGET_FRONT, TARGET_RANDOM,
      TARGET_HIGH_HP, TARGET_STRONGEST, TARGET_RANDOM, TARGET_LOW_HP,
      TARGET_WEAKEST, TARGET_LEADER, TARGET_FORM_NINE, TARGET_STRONGER
    };
    unsigned targetProfile = rom[0x68370+i];
    if((targetProfile & 15) >= 12 || (targetProfile >> 4) >= 12) return false;
    EnemyType *type = &assets->types[i];
    *type = (EnemyType){
      .identity=assets->identities[i] & 127,
      .targeting={strategies[targetProfile & 15], strategies[targetProfile >> 4]},
      .school=p[0], .level=p[1], .hp=word(p+2), .power=word(p+4) + 65536u*p[6],
      .ki=word(p+7), .defense=p[9], .rating=p[10],
      .experience=word(p+11) + 65536u*p[13], .noSchoolBonus=(assets->identities[i]&128)!=0
    };
    const uint8_t *anchor = rom + 0xfd79 + 2 * i;
    type->anchor = (EnemyPosition){anchor[0], anchor[1]};
    unsigned sizeClass = rom[0xfca7 + i];
    if(sizeClass >= 9) return false;
    for(unsigned slot = 0; slot < ENEMY_SLOTS; slot++) {
      const uint8_t *pos = rom + 0xfc2d + 2 * (slot * 9 + sizeClass);
      if(slot < SPRITE_SLOTS) type->positions[slot] = (EnemyPosition){pos[0], pos[1]};
      else {
        unsigned tile = word(pos) / 2;
        type->positions[slot] = (EnemyPosition){tile % BACKDROP_SIDE, tile / BACKDROP_SIDE};
      }
    }
    unsigned address = word(rom + 0x12597 + 2 * i);
    if(address) {
      if(address < 0x8000 || address > 0xfffe) return false;
      const uint8_t *shape = rom + 0x8000 + address;
      unsigned length = shape[0] * shape[1];
      if(!length || shape[0] > SHAPE_SIDE || shape[1] > SHAPE_SIDE ||
         address + 2 + length > 0x10000) return false;
      type->shape.width = shape[0];
      type->shape.height = shape[1];
      memcpy(type->shape.tiles, shape + 2, length);
    }
    const uint8_t *profile = rom + 0x6829e + i * 2;
    /* A high flag selects the default distributions and unrestricted suit. */
    unsigned rule = profile[0] >= 16 ? 0 : profile[0];
    unsigned weights = profile[0] >= 16 ? 0 : profile[1];
    if(rule > OWN_OR_FIVE || weights / 16 >= 5 || weights % 16 >= 5) return false;
    type->cards.rule = rule;
    memcpy(type->cards.attack, rom + 0xe8cd0 + CARD_WEIGHTS * (weights / 16), CARD_WEIGHTS);
    memcpy(type->cards.defense, rom + 0xe8cd0 + CARD_WEIGHTS * (weights % 16), CARD_WEIGHTS);
    memcpy(type->cards.suits, rom + 0xe8d70, SUIT_WEIGHTS);
  }
  return true;
}

bool load_enemy_art(EnemyArt *art, const uint8_t *rom, unsigned type) {
  art->count = 0;
  if(type >= REV1_ENEMIES) return false;
  const uint8_t *entry = rom + 0xf4b06 + 4 * type;
  const uint8_t *palette = lorom_span(rom, lorom_pointer(entry), 32);
  if(!palette) return false;

  /* The standing pose is animation entry 23. Its list of compressed
   * blocks uses 16-bit addresses relative to the list's own bank. */
  unsigned poses = lorom_pointer(rom + 0xa8060 + 6 * entry[3]);
  const uint8_t *table = lorom_span(rom, poses, 24 * 3);
  if(!table) return false;
  unsigned list = lorom_pointer(table + 23 * 3);
  uint8_t tiles[64 * 32];
  size_t used = 0;
  for(;; list += 2) {
    const uint8_t *item = lorom_span(rom, list, 2);
    if(!item) return false;
    unsigned offset = word(item);
    if(!offset) break;
    const uint8_t *block = lorom_span(rom, (list & 0xff0000) + offset, 2);
    if(!block) return false;
    size_t length = unpack_graphics(block, 65536 - offset, tiles + used, sizeof tiles - used);
    if(!length || !interleave_tiles(tiles + used, length)) return false;
    used += length;
  }
  if(!used || used % 32) return false;
  for(unsigned i = 0; i < 16; i++) art->colors[i] = word(palette + 2*i);
  art->count = used / 32;
  for(unsigned i = 0; i < art->count; i++)
    decode_tile_4bpp(tiles + 32*i, art->pixels[i]);
  return true;
}

bool load_story_enemy(EnemyArt *art, EnemySprite *sprite, const BattleAssets *assets,
                      const uint8_t *rom, StoryCommand cue) {
  if(!art || !sprite || !assets || !rom || cue.op != STORY_ENEMY_ART ||
     cue.value >= REV1_ENEMIES) return false;
  return compose_enemy(&assets->types[cue.value].shape, sprite) &&
         load_enemy_art(art, rom, cue.value);
}

bool load_battle_sky(BattleImage *image, const uint8_t *rom) {
  /* The flight scene uses the first 22 rows. The command panel covers
   * the remaining rows, which reference a different graphics bank. */
  uint8_t tiles[439*32], map[2048];
  if(!image || !rom ||
     unpack_graphics(rom+0x483fa, 0x7c06, tiles, sizeof tiles) != sizeof tiles ||
     !interleave_tiles(tiles, sizeof tiles) ||
     unpack_graphics(rom+0x561d0, 0x1e30, map, sizeof map) != sizeof map) return false;
  memset(image, 0, sizeof *image);
  for(unsigned row = 0; row < 22; row++) {
    for(unsigned col = 0; col < 32; col++) {
      unsigned cell = word(map+2*(32*row+col));
      unsigned tile = cell & 1023, palette = (cell >> 10) & 7;
      if(tile >= sizeof tiles/32 || palette < 4 || palette > 5) return false;
      uint8_t pixels[8][8];
      decode_tile_4bpp(tiles+32*tile, pixels);
      const uint8_t *colors = rom+0x45f84+32*(palette-4);
      for(unsigned y = 0; y < 8; y++) {
        for(unsigned x = 0; x < 8; x++) {
          unsigned ink = pixels[cell & 0x8000 ? 7-y : y][cell & 0x4000 ? 7-x : x];
          image->color[8*row+y][8*col+x] = word(colors+2*ink);
        }
      }
    }
  }
  return true;
}

bool battle_card_tiles(uint16_t tiles[6][4], const uint8_t *rom, BattleCard card) {
  if(!tiles || !rom || !card.attack || card.attack > 8 || !card.defense ||
     card.defense > 8 || card.suit > 6) return false;
  const uint8_t *attack = rom+0x15c66+8*(card.attack-1);
  const uint8_t *defense = rom+0x15ca6+8*(card.defense-1);
  const uint8_t *suit = rom+0x15ce6+12*card.suit;
  for(unsigned y = 0; y < 6; y++)
    for(unsigned x = 0; x < 4; x++) tiles[y][x] = 0x2c00 | rom[0x15d3a+4*y+x];
  for(unsigned i = 0; i < 4; i++) {
    tiles[i/2][i%2] = 0x2c00 | attack[i];
    tiles[2+i/2][1+i%2] = word(suit+2*i);
    tiles[4+i/2][2+i%2] = 0x2c00 | defense[i];
  }
  return true;
}
