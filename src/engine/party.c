#include "roster.h"
#include "growth.h"
#include "encounter.h"
#include "residents.h"

static unsigned active_level(const FieldParty *party, unsigned path) {
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    const Hero *hero = &party->heroes[i];
    if(hero_available(hero) && hero->path == path) return hero->level;
  }
  return 0;
}

/* $02:D428 runs after region lookup. The Earth level check ends
 * immediately if Goku is absent, even if Piccolo is available. */
bool suppress_field_encounters(unsigned map, const FieldParty *party, const uint8_t flags[32],
                               FriezaPursuit *pursuit) {
  if(map == 24 && (flags[1]&1)) {
    pursuit->battles = 0;
    return true;
  }
  if(map == 0 || map == 2) {
    unsigned level = active_level(party, PATH_GOKU);
    return level && (level >= 5 || active_level(party, PATH_PICCOLO) >= 4);
  }
  if(map == 5) return (flags[3]&0x60) == 0x20;
  return map >= 32;
}

/* $03:F300. Piccolo has priority even when Gohan has already reached
 * level ten. Only a missing or unavailable Piccolo allows the fallback. */
bool prepare_invasion(const FieldParty *party, FieldObjects *field, uint8_t flags[32]) {
  if(field->map != 5 || (flags[3]&0x20)) return false;
  unsigned piccolo = active_level(party,PATH_PICCOLO);
  if(piccolo ? piccolo < 9 : active_level(party,PATH_GOHAN) < 10) return false;

  /* Keep the participation bits only for allies already recruited.
   * Hide all four recruitment sites and switch to the invasion roster. */
  unsigned recruited = flags[2]&15;
  flags[3] &= 0xe1 | (recruited << 1);
  flags[3] |= 0x20;
  flags[4] = 8;
  flags[2] |= 15;
  refresh_walkers(field,-1,flags);
  apply_entry_poses(field, -1, -1, flags);
  return true;
}

bool raditz_approaches(const FieldParty *party, const uint8_t flags[32]) {
  bool rescuedPopo = flags[0] & (1u << 3);
  bool alreadyApproached = flags[1] & (1u << 3);
  return rescuedPopo && !alreadyApproached &&
         (active_level(party, PATH_GOKU) >= 5 || active_level(party, PATH_PICCOLO) >= 4);
}

unsigned recruit_hero(FieldParty *party, BattleRules rules, unsigned path, unsigned level) {
  if(!party) return ALLY_SLOTS;
  unsigned slot = 0;
  while(slot < ALLY_SLOTS && party->heroes[slot].active) slot++;
  if(slot == ALLY_SLOTS) slot = 0;
  if(!create_hero(&party->heroes[slot], rules.growth, rules.catalog, path, level))
    return ALLY_SLOTS;
  return slot;
}

static void heal(Hero *hero) {
  hero->withdrawn = false;
  hero->hp = hero->maxHp;
  hero->ki = hero->maxKi;
}

/* $03:851B increments the target before clamping to the level cap.
 * Below the cap even an already trained hero gains one level. */
static bool train(Hero *hero, BattleRules rules, unsigned target) {
  if(!rules.growth || hero->path >= GROWTH_PATHS) return false;
  unsigned cap = rules.growth[hero->path].maximum;
  if(hero->level >= cap) return true;
  do {
    const Level *row = hero_level(rules.growth, hero->path, hero->level+1);
    if(!row) return false;
    hero->level++;
    hero->power = (hero->power + row->powerGain) & 0xffffff;
    hero->maxKi += row->kiGain;
    hero->experience = row->experience;
    hero->rating = row->rating;
    hero->maxHp = row->maxHp;
  } while(hero->level <= target && hero->level < cap);
  heal(hero);
  return true;
}

static void save_order(FieldParty *party) {
  party->previousCount = 0;
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    Hero hero = party->heroes[i];
    if(hero_available(&hero)) party->previousOrder[party->previousCount++] = hero.path;
  }
}

bool snapshot_party(FieldParty *party, bool keepOrder) {
  if(!party) return false;
  for(unsigned i = 0; i < ALLY_SLOTS; i++)
    if(party->heroes[i].active && party->heroes[i].path >= GROWTH_PATHS) return false;
  if(!keepOrder) save_order(party);
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    Hero hero = party->heroes[i];
    if(!hero.active) continue;
    party->saved[hero.path] = hero;
  }
  return true;
}

static bool valid_power_paths(const Hero heroes[ALLY_SLOTS]) {
  if(!heroes) return false;
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    const Hero *hero = &heroes[i];
    if(hero_available(hero) && hero->path >= GROWTH_PATHS) return false;
  }
  return true;
}

bool save_party_power(uint32_t powers[GROWTH_PATHS], const Hero heroes[ALLY_SLOTS]) {
  if(!powers || !valid_power_paths(heroes)) return false;
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    const Hero *hero = &heroes[i];
    if(hero_available(hero)) powers[hero->path] = hero->power;
  }
  return true;
}

bool restore_party_power(Hero heroes[ALLY_SLOTS], const uint32_t powers[GROWTH_PATHS]) {
  if(!powers || !valid_power_paths(heroes)) return false;
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    Hero *hero = &heroes[i];
    if(hero_available(hero)) hero->power = powers[hero->path];
  }
  return true;
}

bool load_story_opponent(Enemy *enemy, const StoryBattleState *state) {
  if(!enemy || !state || !state->savedOpponent.active) return false;
  const Hero *saved = &state->savedOpponent;
  /* Keep the formation's position and card. */
  enemy->present = true;
  enemy->type = saved->type;
  enemy->level = saved->level;
  enemy->hp = saved->hp;
  enemy->ki = saved->ki;
  enemy->power = saved->power;
  enemy->maxHp = saved->maxHp;
  enemy->maxKi = saved->maxKi;
  enemy->rating = saved->rating;
  return true;
}

static unsigned marching_slot(const FieldParty *party, unsigned path) {
  for(unsigned i = 0; i < party->previousCount; i++)
    if(party->previousOrder[i] == path) return i;
  return party->previousCount;
}

/* $03:C5D2 swaps the saved order before rebuilding the line behind Piccolo.
 * $03:C695 saves his trained power and gathers only those outside the line. */
static bool gather_allies(StoryBattleState *state, FieldParty *party,
                          StoryOp scene, uint8_t *count) {
  static const uint8_t priority[] = {
    PATH_GOHAN, PATH_KRILLIN, PATH_TIEN, PATH_YAMCHA, PATH_CHIAOTZU, PATH_VEGETA, PATH_DENDE
  };
  FieldParty next = *party;
  if(!snapshot_party(&next, false)) return false;
  unsigned piccolo = marching_slot(&next, PATH_PICCOLO);
  unsigned size = 0;
  if(scene == STORY_LEAD_WITH_PICCOLO) {
    if(piccolo == next.previousCount) return false;
    next.previousOrder[piccolo] = next.previousOrder[0];
    next.previousOrder[0] = PATH_PICCOLO;
    for(unsigned i = 0; i < next.previousCount; i++)
      next.heroes[i] = next.saved[next.previousOrder[i]];
    size = 1;
  } else {
    if(piccolo < next.previousCount)
      state->basePowers[PATH_PICCOLO] = next.saved[PATH_PICCOLO].power;
    for(unsigned i = 0; i < ALLY_SLOTS; i++) next.heroes[i] = (Hero){0};
  }
  for(unsigned i = 0; i < sizeof priority; i++) {
    unsigned path = priority[i];
    if(scene == STORY_GATHER_ALLIES && marching_slot(&next, path) < next.previousCount)
      continue;
    if(hero_available(&next.saved[path])) next.heroes[size++] = next.saved[path];
  }
  *count = size;
  *party = next;
  return true;
}

static bool solo_leader(StoryBattleState *state, FieldParty *party, uint8_t *count) {
  if(!snapshot_party(party, false)) return false;
  state->reserveCount = 0;
  Hero leader = {0};
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    Hero hero = party->heroes[i];
    party->heroes[i] = (Hero){0};
    if(!hero_available(&hero)) continue;
    if(hero.path == PATH_GOKU) leader = hero;
    else state->reserves[state->reserveCount++] = hero;
  }
  party->heroes[0] = leader;
  *count = leader.active;
  return true;
}

bool apply_story_battle_state(StoryBattleState *state, FieldParty *party,
                              StoryCommand cue, uint8_t *count, const Enemy *opponent) {
  if(!state || !party) return false;
  switch(cue.op) {
    case STORY_SOLO_LEADER:
      return count && solo_leader(state, party, count);
    case STORY_LEAD_WITH_PICCOLO: case STORY_GATHER_ALLIES:
      return count && gather_allies(state, party, cue.op, count);
    case STORY_SELECT_OPPONENT:
      if(cue.value >= GROWTH_PATHS) return false;
      state->savedOpponent = party->saved[cue.value];
      break;
    case STORY_SAVE_OPPONENT:
      if(!opponent) return false;
      /* The battle setup at $03:D633 replaces the path field with 1.
       * This record is only used for rematches, never for recruitment. */
      state->savedOpponent = (Hero){
        .active=opponent->present,.type=opponent->type,.path=1,.level=opponent->level,
        .hp=opponent->hp,.ki=opponent->ki,.power=opponent->power,
        .maxHp=opponent->maxHp,.maxKi=opponent->maxKi,.rating=opponent->rating
      };
      break;
    case STORY_RETURN_LEADER: {
      if(!count) return false;
      unsigned slot = 0;
      while(slot < ALLY_SLOTS && party->heroes[slot].active) slot++;
      if(slot == ALLY_SLOTS) return true;
      Hero leader = party->saved[PATH_GOKU];
      if(!leader.active || leader.path >= GROWTH_PATHS) return false;
      party->heroes[slot] = leader;
      state->basePowers[leader.path] = leader.power;
      (*count)++;
      break;
    }
    case STORY_RESTORE_POWER:
      return restore_party_power(party->heroes, state->basePowers);
    default: return false;
  }
  return true;
}

static int restore_order(FieldParty *party, bool omitLeader);

static bool refresh_ratings(FieldParty *party, BattleRules rules) {
  if(!rules.growth) return false;
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    Hero *hero = &party->heroes[i];
    if(!hero_available(hero)) continue;
    if(!refresh_hero_rating(hero, rules.growth)) return false;
  }
  return true;
}

/* The Elder's table ends at Chiaotzu. The unused Goku and Piccolo
 * slots contain zero in the original seven-byte table. */
const uint8_t elder_forms[PATH_CHIAOTZU+1] = {
  [PATH_GOHAN]=F_GOHAN66, [PATH_KRILLIN]=F_KRILLIN67, [PATH_TIEN]=F_TIEN71,
  [PATH_YAMCHA]=F_YAMCHA72, [PATH_CHIAOTZU]=F_CHIAOTZU73
};

static bool train_party(FieldParty *party, BattleRules rules, unsigned gain) {
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    Hero *hero = &party->heroes[i];
    if(!hero->active || hero->path == PATH_NAIL || hero->path >= PATH_DENDE) continue;
    if(hero->path >= sizeof elder_forms) return false;
    hero->type = elder_forms[hero->path];
    bool withdrawn = !hero_available(hero);
    if(!train(hero, rules, hero->level+gain)) return false;
    hero->withdrawn = withdrawn;
  }
  return refresh_ratings(party, rules);
}

static bool fuse_piccolo(FieldParty *party, BattleRules rules, StoryCommand cue) {
  if(!rules.growth || cue.value >= GROWTH_PATHS) return false;
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    Hero *hero = &party->heroes[i];
    if(!hero_available(hero) || hero->path != cue.value) continue;
    if(!enter_hero_form(hero, rules.growth, cue.detail)) return false;
    return refresh_ratings(party, rules);
  }
  return false;
}

const uint8_t reserve_forms[PATH_CHIAOTZU+1] = {
  [PATH_PICCOLO]=F_PICCOLO61, [PATH_KRILLIN]=F_KRILLIN65, [PATH_TIEN]=F_TIEN68,
  [PATH_YAMCHA]=F_YAMCHA69, [PATH_CHIAOTZU]=F_CHIAOTZU70
};

bool train_story_reserves(StoryBattleState *state, FieldParty *party, BattleRules rules) {
  if(!state || !party || !rules.growth) return false;
  FieldParty next = *party;
  StoryBattleState training = *state;
  if(!save_party_power(training.basePowers, next.heroes) || !snapshot_party(&next, true))
    return false;
  Hero *mentor = &next.saved[PATH_PICCOLO];
  if(!mentor->active || !mentor->level) return false;
  mentor->type = reserve_forms[PATH_PICCOLO];
  next.previousCount = 0;
  for(unsigned path = PATH_KRILLIN; path <= PATH_CHIAOTZU; path++)
    if(!hero_available(&next.saved[path])) next.previousOrder[next.previousCount++] = path;
  for(unsigned i = 0; i < ALLY_SLOTS; i++) next.heroes[i] = (Hero){0};
  for(unsigned i = 0; i < next.previousCount; i++) {
    unsigned path = next.previousOrder[i];
    Hero *hero = &next.heroes[i];
    *hero = next.saved[path];
    if(!hero->active) continue;
    if(hero->path != path) return false;
    hero->type = reserve_forms[path];
    if(!train(hero, rules, mentor->level-1)) return false;
    hero->withdrawn = true;
  }
  if(!save_party_power(training.basePowers, next.heroes) || !refresh_ratings(&next, rules) ||
     !snapshot_party(&next, true)) return false;
  *state = training;
  *party = next;
  return true;
}

/* $03:EF29. Empty slots survive in order, including a space left by
 * a departing guest. A second casualty on the same path replaces the
 * first in the reserve roster. */
unsigned remove_fallen_heroes(FieldParty *party) {
  unsigned dest = 0;
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    Hero hero = party->heroes[i];
    if(hero.active && !hero_available(&hero) && hero.path < GROWTH_PATHS)
      party->saved[hero.path] = hero;
    else
      party->heroes[dest++] = hero;
  }
  unsigned lost = ALLY_SLOTS-dest;
  while(dest < ALLY_SLOTS) party->heroes[dest++] = (Hero){0};
  return lost;
}

uint8_t story_party_count(const FieldParty *party) {
  uint8_t count = 0;
  for(unsigned i = 0; i < ALLY_SLOTS; i++)
    if(party->heroes[i].active && party->heroes[i].path != PATH_GUEST) count++;
  return count;
}

bool apply_story_party(FieldParty *party, BattleRules rules, StoryCommand cue, uint8_t *count) {
  if(!party || !count) return false;
  FieldParty next = *party;
  unsigned path = cue.value;
  if(cue.op == STORY_TRAIN_PARTY || cue.op == STORY_FUSE_PICCOLO) {
    bool ok = cue.op == STORY_TRAIN_PARTY ? train_party(&next, rules, cue.value)
                                          : fuse_piccolo(&next, rules, cue);
    if(ok) *party = next;
    return ok;
  }
  if(cue.op == STORY_RECRUIT_PAIR) {
    unsigned slot = 0;
    while(slot < ALLY_SLOTS && hero_available(&party->heroes[slot]) &&
          party->heroes[slot].path != PATH_GUEST) slot++;
    if(slot == ALLY_SLOTS) return true;
    /* Insert ahead of the guest. The original assumes three free
     * records starting here. Reject an invalid custom party safely. */
    if(slot+2 >= ALLY_SLOTS) return false;
    next.heroes[slot+2] = party->heroes[slot];
    for(unsigned i = 0; i < 2; i++) {
      Hero *hero = &next.heroes[slot+i];
      if(!create_hero(hero, rules.growth, rules.catalog, PATH_TSUMURI+i, 1)) return false;
      hero->experience = 0;
    }
    *party = next;
    *count += 2;
    return true;
  }
  if(cue.op == STORY_ADD_GUEST) {
    unsigned slot = 0;
    while(slot+1 < ALLY_SLOTS && party->heroes[slot].active) slot++;
    party->heroes[slot] = (Hero){.active=true,.path=PATH_GUEST,.type=F_CARGO,.rating=1,
                                .hp=51,.maxHp=51,.ki=6,.maxKi=6};
    return true;
  }
  if(cue.op == STORY_SELECT_FIGHTERS) {
    static const uint8_t paths[] = {PATH_KRILLIN, PATH_YAMCHA, PATH_TIEN, PATH_CHIAOTZU};
    if(cue.value > 15 || !snapshot_party(&next, false)) return false;
    unsigned size = 0;
    for(unsigned i = 0; i < ALLY_SLOTS; i++) next.heroes[i] = (Hero){0};
    for(unsigned i = 0; i < sizeof paths; i++) {
      if(cue.value & (1u<<i)) continue;
      Hero hero = next.saved[paths[i]];
      hero.path = paths[i];
      next.heroes[size++] = hero;
    }
    *party = next;
    *count = size;
    return true;
  }
  if(cue.op == STORY_RECALL_PARTY) {
    for(unsigned i = 0; i < 4 && next.heroes[i].active; i++) next.heroes[i].withdrawn = true;
    if(!snapshot_party(&next, true)) return false;
    for(unsigned i = 0; i < ALLY_SLOTS; i++) next.heroes[i] = (Hero){0};
    int size = restore_order(&next, false);
    if(size < 0) return false;
    *party = next;
    *count = size;
    return true;
  }
  if(cue.op == STORY_REVIVE_LEADER) {
    party->heroes[0].active = true;
    party->heroes[0].withdrawn = false;
    if(!party->heroes[0].hp) party->heroes[0].hp = cue.value;
    return true;
  }
  if(cue.op != STORY_SAVE_ORDER && path >= GROWTH_PATHS) return false;
  switch(cue.op) {
    case STORY_RESET_FORM:
      /* Field heroes keep no transient turn flags. Only the first
       * living hero on this path changes form. */
      for(unsigned i = 0; i < ALLY_SLOTS; i++) {
        Hero *hero = &next.heroes[i];
        if(!hero_available(hero) || hero->path != path) continue;
        hero->type = cue.detail;
        break;
      }
      break;
    case STORY_RECRUIT:
      if(recruit_hero(&next, rules, path, cue.detail) == ALLY_SLOTS) return false;
      (*count)++;
      break;
    case STORY_RESTORE_HERO: {
      unsigned slot = 0;
      while(slot < ALLY_SLOTS && next.heroes[slot].active) slot++;
      if(slot == ALLY_SLOTS || !next.saved[path].active) return false;
      next.heroes[slot] = next.saved[path];
      (*count)++;
      break;
    }
    case STORY_SNAPSHOT_PARTY:
      return snapshot_party(party, false);
    case STORY_MOVE_GUEST_BACK:
      if(!snapshot_party(&next, false)) return false;
      for(unsigned i = 0; i+1 < next.previousCount; i++) {
        if(next.previousOrder[i] != path) continue;
        next.previousOrder[i] = next.previousOrder[i+1];
        next.previousOrder[i+1] = path;
        for(unsigned j = 0; j < next.previousCount; j++)
          next.heroes[j] = next.saved[next.previousOrder[j]];
        break;
      }
      break;
    case STORY_SAVE_ORDER:
      save_order(&next);
      break;
    case STORY_TRAIN_HERO:
      for(unsigned i = 0; i < ALLY_SLOTS; i++) {
        Hero *hero = &next.heroes[i];
        if(!hero->active || hero->path != path) continue;
        if(!train(hero, rules, hero->level + cue.detail)) return false;
        break;
      }
      break;
    case STORY_REMOVE_HERO:
      if(!snapshot_party(&next, true)) return false;
      for(unsigned i = 0; i < ALLY_SLOTS; i++) {
        Hero hero = next.heroes[i];
        if(!hero_available(&hero) || hero.path != path) continue;
        for(unsigned j = i+1; j < ALLY_SLOTS; j++) next.heroes[j-1] = next.heroes[j];
        next.heroes[ALLY_SLOTS-1] = (Hero){0};
        if(path != PATH_GUEST) (*count)--;
        break;
      }
      break;
    default: return false;
  }
  *party = next;
  return true;
}

static bool save_party(FieldParty *party, bool keepOrder) {
  if(!snapshot_party(party, keepOrder)) return false;
  for(unsigned i = 0; i < ALLY_SLOTS; i++) party->heroes[i] = (Hero){0};
  return true;
}

static int restore_order(FieldParty *party, bool omitLeader) {
  unsigned count = 0;
  if(party->previousCount > ALLY_SLOTS) return -1;
  for(unsigned i = 0; i < party->previousCount; i++) {
    unsigned path = party->previousOrder[i];
    if(path >= GROWTH_PATHS || !party->saved[path].active) return -1;
    if(omitLeader && !path) {
      omitLeader = false;
      continue;
    }
    party->previousOrder[count] = path;
    party->heroes[count++] = party->saved[path];
  }
  party->previousCount = count;
  return count;
}

/* $03:FD64 uses flag 28 even if the previous fight left no survivor. */
unsigned ginyu_rematch(FieldParty *party, uint8_t flags[32], bool changed) {
  FieldParty next = *party;
  for(unsigned i = 0; i < ALLY_SLOTS; i++) next.heroes[i] = (Hero){0};
  if(restore_order(&next, true) <= 0) return 0;
  unsigned group = changed ? 79 : 104;
  if(!(flags[3]&16)) group++;
  flags[1] |= 8;
  flags[3] |= 0x30;
  *party = next;
  return group;
}

bool begin_ki_training(FieldParty *party, unsigned slot) {
  if(!party || slot >= ALLY_SLOTS) return false;
  const Hero trainee = party->heroes[slot];
  if(!hero_available(&trainee) || trainee.path > PATH_VEGETA) return false;
  FieldParty next = *party;
  if(!save_party(&next, false)) return false;
  next.heroes[0] = next.saved[trainee.path];
  *party = next;
  return true;
}

bool finish_ki_training(FieldParty *party) {
  if(!party || !party->heroes[0].active || party->heroes[0].path > PATH_VEGETA ||
     !party->previousCount || party->previousCount > ALLY_SLOTS) return false;
  for(unsigned i = 1; i < ALLY_SLOTS; i++)
    if(party->heroes[i].active) return false;
  unsigned index = 0;
  while(index < party->previousCount && party->previousOrder[index] != party->heroes[0].path)
    index++;
  if(index == party->previousCount) return false;
  FieldParty next = *party;
  if(!save_party(&next, true) || restore_order(&next, false) < 0) return false;
  *party = next;
  return true;
}

static int assemble_party(FieldParty *party, BattleRules rules, unsigned map, bool trained) {
  Hero *saved = party->saved, *heroes = party->heroes;
  switch(map) {
    case 0: case 2:
      if(recruit_hero(party, rules, PATH_GOKU, 1) != 0 ||
         recruit_hero(party, rules, PATH_PICCOLO, 1) != 1)
        return -1;
      return 2;
    case 1: case 7: case 18: case 19: case 20: {
      unsigned path = map == 1 ? PATH_PICCOLO : PATH_GOKU;
      if(!saved[path].active) return -1;
      heroes[0] = saved[path];
      if(map <= 7) heal(heroes);
      unsigned target = map == 7 ? (heroes[0].level < 4 ? 7 : 8) : 13;
      if((map <= 7 || !trained) && !train(heroes, rules, target)) return -1;
      return 1;
    }
    case 3:
      if(recruit_hero(party, rules, PATH_GOHAN, 5) != 0) return -1;
      heal(&saved[PATH_PICCOLO]);
      return 1;
    case 5:
      for(unsigned path = PATH_KRILLIN; path <= PATH_CHIAOTZU; path++)
        if(!create_hero(&saved[path], rules.growth, rules.catalog, path, 9)) return -1;
      if(!saved[PATH_GOHAN].active || !saved[PATH_PICCOLO].active) return -1;
      heroes[0] = saved[PATH_GOHAN];
      heroes[1] = saved[PATH_PICCOLO];
      heal(&heroes[0]);
      heal(&heroes[1]);
      if(!train(&heroes[1], rules, 7)) return -1;
      return 2;
    case 8: case 9: case 22: case 24:
      return restore_order(party, map == 8 || map == 9);
    case 11: case 12: case 13: case 14: case 15: {
      static const uint8_t paths[] = {1,3,4,5,6,11,12};
      unsigned count = 0;
      for(unsigned i = 0; i < sizeof paths; i++) {
        Hero hero = saved[paths[i]];
        if(!hero_available(&hero)) continue;
        heroes[count] = hero;
        if(paths[i] != 12) count++;
      }
      return count;
    }
    case 16: case 17: {
      static const uint8_t paths[] = {1,3,4,5,6,7};
      unsigned count = 0;
      for(unsigned i = 0; i < sizeof paths; i++) {
        Hero hero = saved[paths[i]];
        if(!hero.active) continue;
        heroes[i] = hero;
        count++;
      }
      return count;
    }
    default:
      return 0;
  }
}

int enter_story_map(FieldParty *party, BattleRules rules, unsigned map, bool trained) {
  if(!party || map >= 32) return -1;
  FieldParty next = *party;
  if(!save_party(&next, map == 22)) return -1;
  int count = assemble_party(&next, rules, map, trained);
  if(count >= 0) *party = next;
  return count;
}

void namek_farewell(const FieldParty *party, StoryCursor *story, uint8_t flags[32]) {
  for(unsigned i = 0; i < 2; i++) {
    bool present = hero_available(&party->saved[PATH_TSUMURI+i]);
    story->inserts[i] = 0x8000 | (present ? F_TSUMURI+i : F_UNKNOWN82);
    if(present) {
      flags[0] = 1;
      flags[3] |= 2u << i;
    }
  }
}

bool board_capsule(FieldParty *party, BattleRules rules, uint8_t flags[32]) {
  if(!party || !flags) return false;
  FieldParty next = *party;
  next.saved[PATH_GOKU].withdrawn = false;
  if(enter_story_map(&next, rules, 20, flags[16] != 0) != 1) return false;
  if(flags[16]) flags[0] |= 2;
  *party = next;
  return true;
}

bool new_game_party(FieldParty *party, BattleRules rules, const PlayerDeck *deck) {
  if(!party || !deck) return false;
  FieldParty start = {0};
  RandomStreams opening = {0};
  refill_hand(&start.hand, deck, &opening, 0);
  if(enter_story_map(&start, rules, 0, false) != 2) return false;
  *party = start;
  return true;
}

bool swap_story_roster(StoryRoster *roster, FieldParty *party, uint8_t *count,
                       const uint32_t powers[GROWTH_PATHS], WorldPoint position,
                       WorldPoint arrival) {
  if(!party || !roster || !count || roster->incomingCount > ALLY_SLOTS) return false;
  FieldParty next = *party;
  if(powers && !restore_party_power(next.heroes, powers)) return false;
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    Hero *hero = &next.heroes[i];
    switch(hero->type) {
      case 16: hero->type = 9; break;
      case 17: hero->type = 15; break;
      case 77: hero->type = 66; break;
    }
  }
  if(!snapshot_party(&next, true)) return false;
  roster->position = position;
  roster->arrival = arrival;
  roster->departingCount = 0;
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    Hero hero = next.heroes[i];
    if(!hero_available(&hero)) continue;
    /* A living Goku replaces the incoming team. The other fighters
     * stay together in their original order on the departing side. */
    if(hero.path == PATH_GOKU) {
      roster->incoming[0] = hero;
      roster->incomingCount = 1;
      for(unsigned j = 1; j < ALLY_SLOTS; j++) roster->incoming[j] = (Hero){0};
      continue;
    }
    roster->departing[roster->departingCount++] = hero;
  }
  for(unsigned i = roster->departingCount; i < ALLY_SLOTS; i++)
    roster->departing[i] = (Hero){0};
  for(unsigned i = 0; i < ALLY_SLOTS; i++) next.heroes[i] = roster->incoming[i];
  *party = next;
  *count = roster->incomingCount;
  return true;
}

bool prepare_solo_battle(FieldParty *party, BattleRules rules, uint8_t *count) {
  if(!party || !count) return false;
  FieldParty next = *party;
  if(!save_party(&next, true) ||
     !create_hero(&next.heroes[0], rules.growth, rules.catalog, PATH_NAIL, 36)) return false;
  *party = next;
  *count = 1;
  return true;
}

/* $03:E190 checks the counter for the upcoming deal. The third
 * form (group 85) is exempt even if its fight lasts four rounds. */
bool goku_recovery_due(const StoryCursor *story, const Encounter *fight) {
  return story->event == 63 && story->battleStage == 3 &&
         fight->group != 85 && fight->roundCounter + 1 == 4;
}

/* Save the survivors in field order before switching to Goku alone.
 * The reunion reads this order even after intervening field battles. */
bool recover_goku(FieldParty *party, const Encounter *fight) {
  FieldParty next = *party;
  for(unsigned i = 0; i < ALLY_SLOTS; i++) next.heroes[i] = fight->heroes[i];
  if(!save_party(&next, false) || next.previousCount >= ALLY_SLOTS) return false;
  Hero goku = next.saved[PATH_GOKU];
  if(!goku.active || goku.path != PATH_GOKU || !train(&goku, fight->rules, 46)) return false;
  heal(&goku);
  next.heroes[0] = goku;
  *party = next;
  return true;
}

bool prepare_reinforcements(StoryBattleState *state, FieldParty *party, uint8_t *count,
                            const uint8_t *order, unsigned size) {
  if(!state || !party || !count || size >= ALLY_SLOTS || (size && !order)) return false;
  FieldParty next = *party;
  if(!save_party(&next, true) || !next.saved[PATH_GOKU].active) return false;
  next.heroes[0] = next.saved[PATH_GOKU];
  for(unsigned i = 0; i < size; i++) {
    if(order[i] >= GROWTH_PATHS || !next.saved[order[i]].active) return false;
    next.heroes[i+1] = next.saved[order[i]];
  }
  if(!save_party_power(state->basePowers, next.heroes)) return false;
  *party = next;
  *count = size+1;
  return true;
}

uint8_t prepare_frieza_arrival(const FieldParty *party, uint8_t flags[32], uint8_t companions[5]) {
  uint8_t count = 0;
  for(unsigned path = PATH_KRILLIN; path <= PATH_VEGETA; path++) {
    const Hero *hero = &party->saved[path];
    if(hero->active && !hero_available(hero)) companions[count++] = path;
  }
  flags[2] = 0;
  flags[3] = flags[19]&1 ? 0x2e : 0x0e;
  return count;
}

bool regroup_piccolo(FieldParty *party, BattleRules rules, uint8_t *count,
                     const uint8_t *companions, unsigned size,
                     const uint32_t powers[PICCOLO_POWER_ROWS]) {
  if(!party || !count || !powers || size >= ALLY_SLOTS || (size && !companions)) return false;
  FieldParty next = *party;
  if(!save_party(&next, true)) return false;
  next.previousCount = size+1;
  next.previousOrder[0] = PATH_PICCOLO;
  for(unsigned i = 0; i < size; i++) next.previousOrder[i+1] = companions[i];
  for(unsigned i = 0; i <= size; i++) {
    unsigned path = next.previousOrder[i];
    if(path >= GROWTH_PATHS || !next.saved[path].active) return false;
    heal(&next.saved[path]);
  }
  if(restore_order(&next, false) < 0 || !refresh_ratings(&next, rules)) return false;
  unsigned row = next.heroes[0].level - PICCOLO_FIRST_LEVEL;
  if(row >= PICCOLO_POWER_ROWS) return false;
  /* The new power belongs to the field copy until the next save. */
  next.heroes[0].power = powers[row];
  *party = next;
  *count = size+1;
  return true;
}

static bool party_defeated(const Hero heroes[ALLY_SLOTS], FieldLossRule rule, unsigned group,
                           const BattleRound *round,
                           const EnemyParty *enemies, const EnemyCatalog *catalog) {
  bool living = false, found[10] = {0}, down[10] = {0};
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    const Hero *hero = &heroes[i];
    if(!hero->active) continue;
    living |= hero_available(hero);
    unsigned id = catalog->types[hero->type].identity;
    if(id < 10 && !found[id]) {
      found[id] = true;
      down[id] = !hero_available(hero);
    }
  }
  if(!living) return true;
  switch(rule) {
    case LOSS_PARTY_WIPE: return false; /* At least one living hero. */
    case LOSS_NO_READY_HERO:
      /* $05:B663 counts only living heroes with a committed action. */
      for(unsigned i = 0; round && i < ALLY_SLOTS; i++)
        if(hero_available(&heroes[i]) && round->allies[i].state != UNCOMMITTED)
          return false;
      return true;
    case LOSS_GOKU_OR_PICCOLO:
      return down[1] || (down[0] && (group != 5 || enemies->slots[0].present));
    case LOSS_GOHAN: return down[9];
    case LOSS_GOKU_OR_GOHAN: return down[0] || down[9];
    case LOSS_GOHAN_OR_PICCOLO: return down[9] || down[1];
    case LOSS_GOKU: return down[0];
    case LOSS_PICCOLO: return down[1];
    case LOSS_GOHAN_WITHOUT_GOKU: return down[9] && (!found[0] || down[0]);
    case LOSS_GOKU_AND_GOHAN: return down[0] && down[9];
    case LOSS_GROUP_38: {
      bool first = false, second = false;
      for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
        const Enemy *enemy = &enemies->slots[i];
        if(!enemy->present) continue;
        unsigned id = catalog->types[enemy->type].identity;
        first |= id == 35;
        second |= id == 36;
      }
      return down[9] || !first || !second;
    }
  }
  return false;
}

/* $05:9FA8 uses the same roster test as field damage. The command
 * marker survives spending the last action point in a round. */
bool battle_lost(const Encounter *battle) {
  return party_defeated(battle->heroes,battle->lossRule,battle->group,&battle->round,
                        &battle->enemies,battle->rules.catalog);
}

bool begin_field_damage(FieldDamage *damage, FieldParty *party, unsigned amount,
                        StoryCommand cue, FieldLossRule rule, const BattleRound *round,
                        const EnemyParty *enemies,
                        const EnemyCatalog *catalog, unsigned group) {
  if(!damage || !party || !enemies || !catalog || !catalog->types || amount > UINT16_MAX ||
     cue.op != STORY_FIELD_DAMAGE || (unsigned)rule > LOSS_GROUP_38) return false;
  for(unsigned i = 0; i < ENEMY_SLOTS; i++)
    if(enemies->slots[i].present && enemies->slots[i].type >= catalog->typeCount) return false;
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    const Hero *hero = &party->heroes[i];
    if(hero->active && (hero->type >= catalog->typeCount || hero->path >= GROWTH_PATHS))
      return false;
  }
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    Hero *hero = &party->heroes[i];
    if(!hero->active || hero->path == PATH_GUEST) continue;
    uint16_t left = hero->hp-amount;
    if(left >= 6 && left <= INT16_MAX) hero->hp = left;
    else if(hero->path == PATH_DENDE) {
      if(!hero->hp) hero->withdrawn = true;
      hero->hp = 6;
    }
    else hero->hp = 0;
  }
  /* $03:C955 only calls the defeat check when opening a fallen hero's
   * message. A harmless hit cannot trigger a battle-specific loss rule. */
  *damage = (FieldDamage){.active=true,.message=cue.value};
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    const Hero *hero = &party->heroes[i];
    if(hero->active && !hero_available(hero)) {
      damage->gameOver = party_defeated(party->heroes, rule, group, round, enemies, catalog);
      break;
    }
  }
  return true;
}

bool tick_field_damage(FieldDamage *damage, StoryCursor *story, FieldParty *party,
                       uint8_t *count, bool dialogueBusy) {
  if(!damage || !story || !party || !count || !damage->active) return false;
  if(damage->waiting) {
    if(!dialogueBusy) damage->waiting = false;
    return false;
  }
  while(damage->next < ALLY_SLOTS) {
    const Hero *hero = &party->heroes[damage->next++];
    if(!hero->active || hero_available(hero)) continue;
    story->inserts[0] = 0x8000+hero->type;
    damage->waiting = true;
    return true;
  }
  /* Wait for the last name to leave the dialogue window. */
  unsigned lost = remove_fallen_heroes(party);
  *count = lost < *count ? *count-lost : 0;
  damage->active = false;
  return false;
}
