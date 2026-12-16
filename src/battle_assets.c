#include "engine/profiles.h"
#include "engine/growth.h"
#include "battle_assets.h"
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
  }
  return true;
}

bool load_story_enemy(EnemyArt *art, EnemySprite *sprite, const BattleAssets *assets,
                      StoryCommand cue) {
  if(!art || !sprite || !assets || cue.op != STORY_ENEMY_ART ||
     cue.value >= REV1_ENEMIES) return false;
  return compose_enemy(&assets->types[cue.value].shape, sprite) &&
         load_enemy_art(art, cue.value);
}
