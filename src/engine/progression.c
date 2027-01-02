#include "roster.h"
#include "growth.h"
#include "progression.h"

/* $05:B131. A winning entry resets the draw to 15. This still
 * permits a second guaranteed card when both weights are 16. */
CardDrops victory_cards(unsigned group, unsigned sample) {
  CardDrops result = {{NO_CARD_DROP,NO_CARD_DROP,NO_CARD_DROP}};
  if(group >= REV1_GROUPS) return result;
  unsigned draw = sample%16, count = 0;
  for(unsigned i = 0; i < 2; i++) {
    CardDrop entry = card_drops[group][i];
    if(draw < entry.weight) {
      result.cards[count++] = entry.card;
      draw = 15;
    } else draw -= entry.weight;
  }
  if(group == 54 && !count) result.cards[0] = HP_25_CARD;
  if(group == 104) result.cards[2] = MAX_DEFENSE_CARD;
  return result;
}

/* $05:92A4 advances when the current action or dialogue finishes.
 * The displayed fighter changes independently of the party order. */
static const Hero *available_hero(const Hero party[ALLY_SLOTS], unsigned index) {
  if(!party) return NULL;
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    if(!hero_available(&party[i])) continue;
    if(!index) return &party[i];
    index--;
  }
  return NULL;
}

BattleScriptStep advance_scripted_battle(ScriptedBattle *scene, const Hero party[ALLY_SLOTS]) {
  if(!scene || scene->kind != SCENE_PAIR) return BATTLE_SCRIPT_END;
  unsigned step = scene->step;
  if(scene->cue == 19) {
    switch(step) {
      case 0: scene->action = 4; scene->score = 0; break;
      case 1: scene->line = 4; break;
      case 2: scene->action = 0x1f; break;
      case 3: scene->line = 0; scene->enemyFirst = false; break;
      case 4: scene->action = 8; scene->score = scene->grade = 4; break;
      case 5: scene->action = 0x1f; break;
      case 6: scene->action = 0x65; scene->enemyFirst = true; break;
      case 7: scene->action = 0x66; break;
      default: return BATTLE_SCRIPT_END;
    }
    scene->step++;
    return step == 1 || step == 3 ? BATTLE_SCRIPT_LINE : BATTLE_SCRIPT_ACTION;
  }
  if(scene->cue != 23 || step >= 14) return BATTLE_SCRIPT_END;

  /* Nappa attacks up to four heroes. The fourth response goes
   * directly to the exit without the usual recovery action. */
  static const uint8_t attacks[] = {0x22,0x05,0x0a,0x3b};
  switch(step%4) {
    case 0:
      scene->action = attacks[step/4];
      scene->score = scene->grade = 4;
      scene->damage = 0xffff;
      break;
    case 1: scene->line = 2; break;
    case 2: scene->action = 0x1f; break;
    case 3: {
      const Hero *next = available_hero(party,step/4+1);
      if(!next) return BATTLE_SCRIPT_END;
      scene->hero = next->type;
      scene->line = 0;
      break;
    }
  }
  scene->step++;
  return step%2 ? BATTLE_SCRIPT_LINE : BATTLE_SCRIPT_ACTION;
}

/* $05:C468. The two defaults are real sprite records. Several scenes
 * change just one of them, even when both are present on screen. */
bool prepare_scripted_battle(ScriptedBattle *out, unsigned cue, bool exercise,
                             const Hero party[ALLY_SLOTS], const uint8_t selections[3],
                             uint8_t previousResult) {
  if(!out) return false;
  ScriptedBattle scene = {.kind=SCENE_PAIR, .hero=F_TSUMURI, .enemy=F_DODORIA,
                       .guest=EMPTY_ENEMY, .result=2, .score=3, .grade=3};
  if(exercise) {
    if(!party) return false;
    scene.kind = SCENE_EXERCISE;
    scene.hero = party[0].type;
    scene.action = 0x7c;
    scene.score = scene.grade = 0;
  } else if(cue < FIRST_BATTLE_EXIT || cue == 26 || cue == 27) {
    scene = (ScriptedBattle){.kind=SCENE_PASS};
  } else switch(cue) {
    case 16:
      scene.action = 0x63;
      scene.hero = F_TIEN;
      scene.enemy = F_YAMCHA;
      break;
    case 17: case 21:
      scene.action = cue == 17 ? 0x60 : 0x61;
      scene.enemyFirst = true;
      break;
    case 18:
      scene.action = 0x64;
      scene.enemyFirst = true;
      scene.hero = F_GOHAN;
      scene.guest = F_DENDE;
      scene.guestX = 64;
      scene.guestY = 104;
      break;
    case 19: case 23:
      scene.action = 0x1f;
      scene.enemyFirst = true;
      scene.result = 0;
      if(cue == 19) {
        scene.hero = F_VEGETA;
        scene.enemy = F_ZARBON;
      } else {
        const Hero *lead = available_hero(party,0);
        if(!lead) return false;
        scene.hero = lead->type;
        scene.enemy = F_NAPPA;
      }
      break;
    case 20:
      scene.action = 0x62;
      scene.hero = F_GOKU;
      break;
    case VEGETA_WARNING:
      scene.action = 0x1b;
      scene.hero = F_GOHAN;
      scene.enemy = F_VEGETA;
      break;
    case 24:
      scene = (ScriptedBattle){.kind=SCENE_CANCEL};
      break;
    case NAIL_PURSUIT:
      scene.action = 0x1a;
      scene.hero = F_NAIL;
      scene.enemy = F_FRIEZA1;
      break;
    case 28: case 29:
      scene.action = cue == 28 ? 0x67 : 0x6a;
      scene.hero = F_PICCOLO;
      break;
    case 30: {
      if(!party || !selections) return false;
      unsigned i = 0;
      while(i < 3 && selections[i] == EMPTY_ENEMY) i++;
      if(i == 3 || selections[i] >= ALLY_SLOTS) return false;
      scene.action = 0x6c;
      scene.hero = party[selections[i]].type;
      scene.savedResult = previousResult;
      break;
    }
    default: return false;
  }
  if(scene.kind == SCENE_PAIR) scene.cue = cue;
  *out = scene;
  return true;
}

/* $05:C41F. The last exit restores the pending result instead of
 * playing the return sound. State seven advances the event counter. */
const uint8_t battle_exit_states[BATTLE_EXITS] = {
  7,7,7,7,7, 0,0,0,0,0, 8,8,0,0,2
};

bool scripted_battle_exit(BattleExit *out, unsigned scene, unsigned savedResult) {
  unsigned index = scene-FIRST_BATTLE_EXIT;
  if(!out || index >= BATTLE_EXITS) return false;
  unsigned state = battle_exit_states[index];
  bool restore = index == BATTLE_EXITS-1;
  *out = (BattleExit){.state=state, .result=restore ? savedResult : 0,
                      .advance=state == 7, .playSound=!restore};
  return true;
}

void begin_rewards(BattleRewards *rewards, const EnemyParty *party) {
  rewards->experience = 0;
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
    const Enemy *enemy = &party->slots[i];
    rewards->opponents.type[i] = enemy->present ? enemy->type : EMPTY_ENEMY;
  }
}

bool count_defeat(BattleRewards *rewards, const EnemyCatalog *catalog, unsigned slot) {
  if(slot >= ENEMY_SLOTS) return false;
  unsigned type = rewards->opponents.type[slot];
  if(type == EMPTY_ENEMY || type >= catalog->typeCount) return false;
  rewards->experience = (rewards->experience + catalog->types[type].experience) & 0xffffff;
  return true;
}

const Level *hero_level(const GrowthPath paths[GROWTH_PATHS], unsigned path, unsigned level) {
  if(!paths || path >= GROWTH_PATHS || !level || level > MAX_LEVEL) return NULL;
  /* The fixed-stat recruits share the first experience table but cannot
   * gain levels. Their advancement cap is zero. */
  const GrowthPath *table = paths[path].fixedStats ? &paths[PATH_GOKU] : &paths[path];
  if(level > table->maximum) return NULL;
  return &table->levels[level-1];
}

bool refresh_hero_rating(Hero *hero, const GrowthPath paths[GROWTH_PATHS]) {
  if(!hero || !paths || hero->path >= GROWTH_PATHS) return false;
  if(hero->type == F_CARGO) {
    hero->rating = 1;
    return true;
  }
  const GrowthPath *path = &paths[hero->path];
  unsigned level = hero->level < path->minimum ? path->minimum : hero->level;
  if(!level || level > MAX_LEVEL) return false;
  const Level *row = level == path->formLevel ? &path->levels[level-1]
                                              : hero_level(paths, hero->path, level);
  if(!row) return false;
  hero->level = level;
  hero->rating = row->rating;
  return true;
}

bool enter_hero_form(Hero *hero, const GrowthPath paths[GROWTH_PATHS], uint8_t type) {
  if(!hero || !paths || hero->path >= GROWTH_PATHS || !hero_available(hero)) return false;
  const GrowthPath *path = &paths[hero->path];
  if(!path->formLevel || path->formLevel > MAX_LEVEL) return false;
  const Level *row = &path->levels[path->formLevel-1];
  hero->type = type;
  hero->level = path->formLevel;
  hero->power = row->powerGain;
  hero->hp = hero->maxHp = row->maxHp;
  hero->ki = hero->maxKi = row->kiGain;
  hero->rating = row->rating;
  return true;
}

bool create_hero(Hero *hero, const GrowthPath paths[GROWTH_PATHS], const EnemyCatalog *catalog,
                 unsigned path, unsigned level) {
  if(!hero || !paths || !catalog || !catalog->types || path >= GROWTH_PATHS) return false;
  const GrowthPath *growth = &paths[path];
  if(growth->heroType >= catalog->typeCount) return false;
  if(level < growth->minimum) level = growth->minimum;
  const Level *row = hero_level(paths, path, level);
  if(!row) return false;
  Hero recruit = {.active=true, .type=growth->heroType, .path=path, .level=level,
                  .power=row->powerGain, .rating=row->rating, .experience=row->experience,
                  .maxHp=row->maxHp, .maxKi=row->kiGain};
  if(growth->fixedStats) {
    const EnemyType *stats = &catalog->types[recruit.type];
    recruit.level = stats->level;
    recruit.power = stats->power;
    recruit.rating = stats->rating;
    recruit.maxHp = stats->hp;
    recruit.maxKi = stats->ki;
  }
  recruit.hp = recruit.maxHp;
  recruit.ki = recruit.maxKi;
  *hero = recruit;
  return true;
}

/* Training and earned experience use the same level rows. Power and Ki
 * accumulate, while each row supplies the new HP ceiling and rating. */
static void gain_level(Hero *hero, const Level *row) {
  hero->level++;
  hero->power = (hero->power + row->powerGain) & 0xffffff;
  hero->hp = hero->maxHp = row->maxHp;
  hero->maxKi += row->kiGain;
  hero->ki = hero->maxKi;
  hero->rating = row->rating;
}

bool train_to_level(Hero *hero, const GrowthPath paths[GROWTH_PATHS], unsigned goal) {
  if(!hero || !paths || hero->path >= GROWTH_PATHS) return false;
  const GrowthPath *path = &paths[hero->path];
  if(path->maximum > MAX_LEVEL) return false;
  if(hero->level >= path->maximum) return true;
  if(goal > path->maximum) goal = path->maximum;
  do {
    const Level *next = &path->levels[hero->level];
    gain_level(hero, next);
    hero->experience = next->experience;
  } while(hero->level < goal);
  return true;
}

GrowthResult award_experience(Hero *hero, const GrowthPath paths[GROWTH_PATHS], uint32_t amount) {
  if(!hero->active || hero->type == F_VEGETA74) return NO_LEVEL_CHANGE;
  if(hero->path >= GROWTH_PATHS) return INVALID_GROWTH;
  const GrowthPath *path = &paths[hero->path];
  if(path->maximum > MAX_LEVEL || path->minimum > path->maximum) return INVALID_GROWTH;
  hero->experience = (hero->experience + amount) & 0xffffff;
  if(hero->level >= path->maximum) return NO_LEVEL_CHANGE;
  if(hero->level < path->minimum) hero->level = path->minimum;
  unsigned start = hero->level;
  while(hero->level < path->maximum) {
    const Level *next = &path->levels[hero->level];
    /* The game tests the sign of the 24-bit difference, including wrap. */
    uint32_t difference = (next->experience - hero->experience) & 0xffffff;
    if(difference && difference < 0x800000) break;
    gain_level(hero, next);
  }
  return hero->level > start ? LEVEL_UP : NO_LEVEL_CHANGE;
}
