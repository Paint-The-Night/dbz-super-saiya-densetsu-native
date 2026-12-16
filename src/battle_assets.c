#include "engine/profiles.h"
#include "engine/growth.h"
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
  assets->training = training_opponents;
  assets->boosts = standard_boosts;
  assets->deck = standard_player_deck();
  memcpy(assets->kiCosts, technique_costs, sizeof assets->kiCosts);
  /* The reference checker masks incoming IDs to seven bits. Preserve
   * the adjacent bytes for indices outside the fighter roster. */
  memcpy(assets->identities + REV1_ENEMIES, rom + 0x68200 + REV1_ENEMIES,
         sizeof assets->identities - REV1_ENEMIES);
  memcpy(assets->growth, standard_growth, sizeof assets->growth);
  assets->catalog = (EnemyCatalog){.types = assets->types, .typeCount = REV1_ENEMIES};
  memcpy(assets->catalog.variation, power_variation, sizeof power_variation);
  memcpy(assets->groups, standard_groups, sizeof standard_groups);
  for(unsigned i = 0; i < REV1_ENEMIES; i++) {
    if(!standard_moves(&assets->moves[i], i)) return false;
    /* Only out-of-list technique searches still depend on adjacent ROM data. */
    unsigned moves = 0x020000 + word(rom + 0x137d2 + 2*i);
    if(!load_move_extras(&assets->extras[i], rom, moves)) return false;
    assets->moves[i].extras = &assets->extras[i];
    EnemyType *type = &assets->types[i];
    if(!standard_fighter(type, i)) return false;
    assets->identities[i] = type->identity | (type->noSchoolBonus ? 128 : 0);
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
