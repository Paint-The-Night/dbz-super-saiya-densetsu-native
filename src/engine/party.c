#include "encounter.h"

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
    if(hero.active && hero.hp) party->previousOrder[party->previousCount++] = hero.path;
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
    if(hero->active && hero->hp && hero->path >= GROWTH_PATHS) return false;
  }
  return true;
}

bool save_party_power(uint32_t powers[GROWTH_PATHS], const Hero heroes[ALLY_SLOTS]) {
  if(!powers || !valid_power_paths(heroes)) return false;
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    const Hero *hero = &heroes[i];
    if(hero->active && hero->hp) powers[hero->path] = hero->power;
  }
  return true;
}

bool restore_party_power(Hero heroes[ALLY_SLOTS], const uint32_t powers[GROWTH_PATHS]) {
  if(!powers || !valid_power_paths(heroes)) return false;
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    Hero *hero = &heroes[i];
    if(hero->active && hero->hp) hero->power = powers[hero->path];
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

bool apply_story_battle_state(StoryBattleState *state, FieldParty *party,
                              StoryCommand cue, uint8_t *count, const Enemy *opponent) {
  if(!state || !party) return false;
  switch(cue.op) {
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
      Hero leader = party->saved[0];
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

bool apply_story_party(FieldParty *party, BattleRules rules, StoryCommand cue, uint8_t *count) {
  if(!party || !count) return false;
  FieldParty next = *party;
  unsigned path = cue.value;
  if(cue.op == STORY_REVIVE_LEADER) {
    party->heroes[0].active = true;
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
        if(!hero->active || !hero->hp || hero->path != path) continue;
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
        if(!hero.active || !hero.hp || hero.path != path) continue;
        for(unsigned j = i+1; j < ALLY_SLOTS; j++) next.heroes[j-1] = next.heroes[j];
        next.heroes[ALLY_SLOTS-1] = (Hero){0};
        if(path != 12) (*count)--;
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

bool begin_ki_training(FieldParty *party, unsigned slot) {
  if(!party || slot >= ALLY_SLOTS) return false;
  const Hero trainee = party->heroes[slot];
  if(!trainee.active || !trainee.hp || trainee.path >= 8) return false;
  FieldParty next = *party;
  if(!save_party(&next, false)) return false;
  next.heroes[0] = next.saved[trainee.path];
  *party = next;
  return true;
}

bool finish_ki_training(FieldParty *party) {
  if(!party || !party->heroes[0].active || party->heroes[0].path >= 8 ||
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
      if(recruit_hero(party, rules, 0, 1) != 0 || recruit_hero(party, rules, 2, 1) != 1)
        return -1;
      return 2;
    case 1: case 7: case 18: case 19: case 20: {
      unsigned path = map == 1 ? 2 : 0;
      if(!saved[path].active) return -1;
      heroes[0] = saved[path];
      if(map <= 7) heal(heroes);
      unsigned target = map == 7 ? (heroes[0].level < 4 ? 7 : 8) : 13;
      if((map <= 7 || !trained) && !train(heroes, rules, target)) return -1;
      return 1;
    }
    case 3:
      if(recruit_hero(party, rules, 1, 5) != 0) return -1;
      heal(&saved[2]);
      return 1;
    case 5:
      for(unsigned path = 3; path <= 6; path++)
        if(!create_hero(&saved[path], rules.growth, rules.catalog, path, 9)) return -1;
      if(!saved[1].active || !saved[2].active) return -1;
      heroes[0] = saved[1];
      heroes[1] = saved[2];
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
        if(!hero.active || !hero.hp) continue;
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

bool new_game_party(FieldParty *party, BattleRules rules, const PlayerDeck *deck) {
  if(!party || !deck) return false;
  FieldParty start = {0};
  RandomStreams opening = {0};
  refill_hand(&start.hand, deck, &opening, 0);
  if(enter_story_map(&start, rules, 0, false) != 2) return false;
  *party = start;
  return true;
}
