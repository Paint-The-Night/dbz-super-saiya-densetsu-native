#include "engine/profiles.h"
#include "engine/growth.h"
#include "battle_assets.h"
#include "rev1_battle.h"
#include <string.h>

BattleRules battle_rules(const BattleAssets *assets) {
  return (BattleRules){&assets->catalog, assets->moves, assets->kiCosts, assets->growth,
                       &assets->boosts};
}

bool load_battle_assets(BattleAssets *assets) {
  if(!assets || !rev1_move_extras(assets->extras)) return false;
  assets->training = training_opponents;
  assets->boosts = standard_boosts;
  assets->deck = standard_player_deck();
  memcpy(assets->kiCosts, technique_costs, sizeof assets->kiCosts);
  memcpy(assets->growth, standard_growth, sizeof assets->growth);
  assets->catalog = (EnemyCatalog){.types = assets->types, .typeCount = REV1_ENEMIES};
  memcpy(assets->catalog.variation, power_variation, sizeof power_variation);
  memcpy(assets->groups, standard_groups, sizeof standard_groups);
  for(unsigned i = 0; i < REV1_ENEMIES; i++) {
    if(!standard_moves(&assets->moves[i], i)) return false;
    assets->moves[i].extras = &assets->extras[i];
    EnemyType *type = &assets->types[i];
    if(!standard_fighter(type, i)) return false;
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
