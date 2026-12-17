#ifndef ENGINE_MELEE_H
#define ENGINE_MELEE_H
#include "battle.h"
#include "landing.h"
#include "sprites.h"

/* The two fighters share each delay. A zero contact means no flash. */
typedef struct { uint8_t attack, guard, delay, contact; } MeleeStep;
typedef struct { const MeleeStep *steps; unsigned count; } Combination;
typedef struct { uint8_t x; int8_t y; } ContactOffset;
enum { COMBINATIONS = 5, CONTACT_SETS = 8, CONTACT_POINTS = 10 };
extern const Combination combinations[COMBINATIONS];
extern const uint8_t contact_sets[SHEET_COUNT];
extern const ContactOffset contact_offsets[CONTACT_SETS][CONTACT_POINTS];

typedef enum { DOWNWARD_STRIKE, SKY_LAUNCH, SIDE_KICK, DESCENDING_STRIKE } MeleeMove;
typedef struct {
  unsigned hero, enemy;
  BattleCard heroCard, enemyCard;
  unsigned hp, ki, power, enemyHp, enemyMaxHp;
  bool enemyAttacks;
  LandingStage stage;
  MeleeMove move;
} MeleeScene;

unsigned melee_duration(const MeleeScene *scene);
bool can_draw_melee(const MeleeScene *scene);
bool draw_melee(uint8_t screen[][256][3], const ChaseTiles *tiles, const LandingTiles *landing,
                const TextFont *font, const MeleeScene *scene, unsigned tick);
#endif
