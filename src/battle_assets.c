#include "battle_assets.h"
#include <string.h>

static unsigned word(const uint8_t *p) { return p[0] + 256u * p[1]; }

bool load_battle_assets(BattleAssets *assets, const uint8_t *rom) {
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
    const uint8_t *p = rom + 0x13214 + i * 14;
    EnemyType *type = &assets->types[i];
    *type = (EnemyType){
      .school=p[0], .level=p[1], .hp=word(p+2), .power=word(p+4) + 65536u*p[6],
      .ki=word(p+7), .attribute=p[9], .rating=p[10]
    };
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
