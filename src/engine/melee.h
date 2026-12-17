#ifndef ENGINE_MELEE_H
#define ENGINE_MELEE_H
#include "battle.h"
#include "chase.h"

/* One airborne exchange ending in a downward strike. */
typedef struct {
  unsigned hero, enemy;
  BattleCard heroCard, enemyCard;
  unsigned hp, ki, power, enemyHp, enemyMaxHp;
  bool enemyAttacks;
} MeleeScene;

unsigned melee_duration(const MeleeScene *scene);
bool can_draw_melee(const MeleeScene *scene);
bool draw_melee(uint8_t screen[][256][3], const ChaseTiles *tiles, const TextFont *font,
                const MeleeScene *scene, unsigned tick);
#endif
