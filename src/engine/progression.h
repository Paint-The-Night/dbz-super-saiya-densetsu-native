#ifndef ENGINE_PROGRESSION_H
#define ENGINE_PROGRESSION_H
#include "battle.h"

typedef struct {
  EnemyFormation opponents;
  uint32_t experience;
} BattleRewards;

enum { CARD_DROP_SLOTS = 3, NO_CARD_DROP = 0xff };
typedef struct { uint8_t cards[CARD_DROP_SLOTS]; } CardDrops;
CardDrops victory_cards(unsigned group, unsigned sample);

/* Scripted battle exits 16 through 30 select the next field state. */
enum { FIRST_BATTLE_EXIT = 16, BATTLE_EXITS = 15 };
extern const uint8_t battle_exit_states[BATTLE_EXITS];
typedef struct {
  unsigned state, result;
  bool advance, playSound;
} BattleExit;
bool scripted_battle_exit(BattleExit *out, unsigned scene, unsigned savedResult);

void begin_rewards(BattleRewards *rewards, const EnemyParty *party);
bool count_defeat(BattleRewards *rewards, const EnemyCatalog *catalog, unsigned slot);

enum { GROWTH_PATHS = 13, MAX_LEVEL = 48 };
typedef struct {
  uint32_t experience, powerGain;
  uint16_t maxHp, kiGain;
  uint8_t rating;
} Level;
typedef struct {
  uint8_t minimum, maximum, heroType;
  bool fixedStats;
  uint8_t formLevel; /* Optional stat row beyond normal progression. */
  Level levels[MAX_LEVEL];
} GrowthPath;

typedef struct {
  bool active;
  uint8_t type, path, level, rating;
  uint32_t experience, power;
  uint16_t hp, maxHp, ki, maxKi;
  /* Story events can withdraw a fighter without draining their HP. */
  bool withdrawn;
} Hero;

static inline bool hero_available(const Hero *hero) {
  return hero->active && hero->hp && !hero->withdrawn;
}

enum { VEGETA_WARNING = 22, NAIL_PURSUIT = 25 };
enum { WARNING_TEXT = 72, WARNING_PROMPT = 84, WARNING_CLEAR = 88,
       WARNING_FADE = 97, PURSUIT_FADE = 270, SCENE_FADE_FRAMES = 15 };

/* The field can consume a cue without creating any battle actors. */
typedef enum { SCENE_PASS, SCENE_CANCEL, SCENE_PAIR, SCENE_EXERCISE } ScriptedBattleKind;
typedef struct {
  ScriptedBattleKind kind;
  uint8_t cue, step, line;
  uint16_t damage;
  uint8_t action, hero, enemy, guest, guestX, guestY;
  uint8_t result, savedResult, score, grade;
  bool enemyFirst;
} ScriptedBattle;

typedef enum { BATTLE_SCRIPT_END, BATTLE_SCRIPT_ACTION, BATTLE_SCRIPT_LINE } BattleScriptStep;
BattleScriptStep advance_scripted_battle(ScriptedBattle *scene, const Hero party[ALLY_SLOTS]);

/* Selections use party slot numbers, with EMPTY_ENEMY for empty entries. */
bool prepare_scripted_battle(ScriptedBattle *out, unsigned cue, bool exercise,
                             const Hero party[ALLY_SLOTS], const uint8_t selections[3],
                             uint8_t previousResult);

/* Fusion and Super Saiyan replace stats from a form-only row, preserving XP. */
bool enter_hero_form(Hero *hero, const GrowthPath paths[GROWTH_PATHS], uint8_t type);

/* Create a new party member from the requested level's row. A recruit
 * starts with full HP and Ki. Existing saves use their stored totals. */
bool create_hero(Hero *hero, const GrowthPath paths[GROWTH_PATHS], const EnemyCatalog *catalog,
                 unsigned path, unsigned level);
/* Recompute the battle rating after a scene or a return to the field.
 * A form-only level is valid here but cannot be acquired by recruitment. */
bool refresh_hero_rating(Hero *hero, const GrowthPath paths[GROWTH_PATHS]);
const Level *hero_level(const GrowthPath paths[GROWTH_PATHS], unsigned path, unsigned level);

/* Training grants at least one level below the cap, even at or above
 * the goal. At the cap it leaves current HP, Ki and experience alone. */
bool train_to_level(Hero *hero, const GrowthPath paths[GROWTH_PATHS], unsigned goal);

typedef enum { INVALID_GROWTH, NO_LEVEL_CHANGE, LEVEL_UP } GrowthResult;
/* Each eligible hero receives the full award. Level entries are indexed
 * from zero, while a hero's first level is one. */
GrowthResult award_experience(Hero *hero, const GrowthPath paths[GROWTH_PATHS], uint32_t amount);
#endif
