#include "dialogue.h"
#include "growth.h"

static uint32_t prepare_reply(unsigned id, TalkContext context, uint32_t flags, TalkResult *out) {
  switch(id) {
    case 0: out->inserts[0] = 0x4000 | CARD_TURTLE; break;
    case 1: out->showQuantity = true; break;
    case 2: out->inserts[0] = 0x5000 | CARD_DRAGON_RADAR; break;
    case 9: out->inserts[0] = 0x5000 | CARD_STORY_GOHAN; break;
    case 15: case 26: case 30: out->requestService = true; break;
    case 17: case 18: case 19: case 20:
      if(!(context.presentPaths & (1u<<5)) && (flags & (UINT32_C(1)<<17))) flags |= UINT32_C(1)<<21;
      else flags &= ~(UINT32_C(1)<<21);
      out->inserts[0] = 0x4000 | KI_10_CARD;
      break;
    case 21:
      if(context.inventory && find_support_card(context.inventory, CARD_LAUNCH) < context.inventory->count)
        flags |= 1u<<13;
      out->inserts[0] = 0x4000 | CARD_STORY_FROG;
      break;
    case 25: out->inserts[0] = 0x4000 | KI_10_CARD; break;
    case 31: out->inserts[0] = 0x4000 | CARD_PICCOLO; break;
    case 32: case 33: case 34: case 35: case 36: case 37: case 38: case 40:
      out->inserts[0] = 0x4000 | CARD_YAJIROBE;
      break;
    case 41: out->event = 0x41; break;
    case 56:
      if(context.leaderHp < 14) flags |= 4;
      else flags &= ~UINT32_C(4);
      break;
    case 60: case 61:
      out->inserts[0] = context.presentPaths & (1u<<11) ? 0x8061 : 0x8052;
      out->inserts[1] = context.presentPaths & (1u<<12) ? 0x8054 : 0x8052;
      break;
    case 92:
      out->clearColor = true;
      out->event = 0x37;
      break;
  }
  return flags;
}

static uint32_t story_bits(const uint8_t flags[4]) {
  uint32_t story = 0;
  for(unsigned i = 0; i < 4; i++) story |= (uint32_t)flags[i] << (8*i);
  return story;
}

static const Reply *select_reply(const Conversation *conversation, uint32_t story, uint8_t flags[4]) {
  if(conversation->count > MAX_REPLIES) return NULL;
  for(unsigned i = 0; i < conversation->count; i++) {
    const Reply *reply = &conversation->replies[i];
    if((story & reply->required) != reply->required || (story & reply->forbidden)) continue;
    story |= reply->setFlags;
    for(unsigned j = 0; j < 4; j++) flags[j] = story >> (8*j);
    return reply;
  }
  return NULL;
}

uint16_t search_scenery(DialogueState *state, const DialogueBook *book,
                        const InteractionQuery *query, WorldObject objects[WORLD_SLOTS],
                        uint8_t randomByte) {
  unsigned slot = find_search_object(query, objects);
  if(slot == WORLD_SLOTS || !state->flags) return NO_DIALOGUE;
  unsigned id = objects[slot].id;
  uint32_t story = story_bits(state->flags);
  DialogueState next = *state;
  next.searched = &objects[slot];
  next.offer = next.quantity = next.reward = 0;
  next.selectedCard = SUPPORT_CAPACITY;
  switch(id) {
    case 160: case 165: next.offer = 0x4000 | HP_50_CARD; break;
    case 161: case 163: case 168: case 172:
    case 195: case 198: case 201: case 204: case 208: {
      static const uint8_t quantities[] = {10,10,10,20,20,30,40,50};
      next.quantity = quantities[randomByte % 8];
      break;
    }
    case 167: case 173: case 192: next.offer = 0x4000 | CARD_SHENRON; break;
    case 170: next.offer = 0x4000 | CARD_YAJIROBE; break;
    case 171: {
      const SupportInventory *inventory = state->inventory;
      if(!inventory || inventory->count > SUPPORT_CAPACITY) return NO_DIALOGUE;
      /* The original checks slot zero before testing the count. An
       * empty inventory therefore offers card zero from a cleared slot. */
      if(!inventory->count) {
        next.offer = 0x4000 | FULL_HP_CARD;
        next.selectedCard = 0;
        break;
      }
      for(unsigned i = 0; i < inventory->count; i++) {
        if(inventory->cards[i].attributes & CARD_PROTECTED) continue;
        next.offer = 0x4000 + inventory->cards[i].type;
        next.selectedCard = i;
        break;
      }
      if(next.selectedCard == SUPPORT_CAPACITY) story |= 1u<<14;
      break;
    }
    case 184: next.offer = 0x4000 | REDRAW_CARD; break;
    case 185: next.offer = 0x4000 | MAX_ATTACK_CARD; break;
    case 186: case 188: case 206: next.offer = 0x4000 | CARD_FLIGHT; break;
    case 187: next.offer = 0x4000 | CARD_KING_KAI; break;
    case 189: case 197: case 203: next.offer = 0x4000 | FULL_RECOVERY_CARD; break;
    case 193: next.offer = 0x4000 | FULL_HP_CARD; break;
    case 194: next.quantity = next.reward = 40; break;
    case 199: case 207: next.offer = 0x4000 | CARD_GRANDPA; break;
    case 200: next.offer = 0x4000 | CARD_GOKU; break;
    case 202: next.offer = 0x4000 | TECHNIQUE_CARD; break;
    case 205: next.offer = 0x4000 | CARD_SCOUTER_B; break;
    case 209: next.offer = 0x4000 | CARD_PICCOLO; break;
    case 210: next.offer = 0x4000 | CARD_GRAND_ELDER; break;
  }
  const Reply *reply = select_reply(&book->scenery[id-FIRST_SEARCH_OBJECT], story, state->flags);
  if(!reply) return NO_DIALOGUE;
  next.acceptanceFlag = reply->acceptanceFlag;
  *state = next;
  return reply->script;
}

SearchResult search_terrain(const InteractionQuery *query, unsigned surface,
                            unsigned building, const uint8_t flags[4]) {
  if(surface == 0x40) {
    if(query->map != 12) return (SearchResult){.script=95};
    if(query->position.x/256 != 7)
      return (SearchResult){.script=NO_DIALOGUE, .event=32, .clearColor=true};
    if(!(flags[2]&1))
      return (SearchResult){.script=NO_DIALOGUE, .event=31, .clearColor=true};
    return (SearchResult){.script=95};
  }
  unsigned x = query->position.x % 256, y = query->position.y % 256;
  if(building == 40 && !(flags[0]&8)) {
    bool right = query->facing == FACE_RIGHT && x >= 104 && x < 112 && y >= 84 && y < 100;
    bool up = query->facing == FACE_UP && x >= 112 && x < 128 && y < 100;
    if(right || up) return (SearchResult){.script=NO_DIALOGUE, .event=19};
  }
  if(building == 59 && x >= 128 && surface == 0x41 && !(flags[2]&64))
    return (SearchResult){.script=NO_DIALOGUE, .event=30};
  return (SearchResult){.script=6};
}

bool talk_to_character(TalkResult *out, const DialogueBook *book, const InteractionQuery *query,
                       const WorldObject walkers[WALKER_SLOTS], bool acrossCounter,
                       TalkContext context, uint8_t flags[4]) {
  if(context.inventory && context.inventory->count > SUPPORT_CAPACITY) return false;
  unsigned slot = find_speaker(query, walkers, acrossCounter);
  TalkResult result = {.slot=slot, .script=NO_DIALOGUE};
  if(slot == WALKER_SLOTS) {
    result.script = 49;
  } else {
    unsigned id = walkers[slot].id;
    if(id == 103 || id == 108) {
      result.event = id == 103 ? 0x43 : 0x4c;
    } else {
      if(id >= DIALOGUE_SPEAKERS) return false;
      uint32_t story = prepare_reply(id, context, story_bits(flags), &result);
      const Reply *reply = select_reply(&book->speakers[id], story, flags);
      if(!reply) return false;
      result.script = reply->script;
      result.acceptanceFlag = reply->acceptanceFlag;
    }
  }
  *out = result;
  return true;
}

SupportResult give_support_card(SupportInventory *inventory, const uint8_t attributes[SUPPORT_TYPES],
                                unsigned type, unsigned scene) {
  if(type >= SUPPORT_TYPES || inventory->count > SUPPORT_CAPACITY) return INVALID_SUPPORT_CARD;
  if(inventory->count == SUPPORT_CAPACITY) return SUPPORT_FULL;
  uint8_t traits = support_traits(attributes, type, scene);
  inventory->wishes[inventory->count] = 0;
  inventory->cards[inventory->count++] = (SupportCard){type, traits};
  return SUPPORT_ADDED;
}

bool discard_support_card(SupportInventory *inventory, unsigned slot) {
  if(!inventory || inventory->count > SUPPORT_CAPACITY || slot >= inventory->count) return false;
  for(unsigned i = slot + 1; i < inventory->count; i++) {
    inventory->cards[i-1] = inventory->cards[i];
    inventory->wishes[i-1] = inventory->wishes[i];
  }
  inventory->wishes[inventory->count-1] = 0;
  inventory->cards[--inventory->count] = (SupportCard){0};
  return true;
}

/* $01:D98D starts the darkening on the first tick after confirmation.
 * Each fade has a setup tick, 15 brightness changes and a 17-tick wait. */
unsigned recovery_brightness(unsigned frame) {
  if(frame <= 2) return 15;
  if(frame < 17) return 17-frame;
  unsigned brighten = 2+RECOVERY_FADE_FRAMES+ROBOT_HOLD_FRAMES;
  if(frame <= brighten) return 0;
  return frame-brighten < 15 ? frame-brighten : 15;
}

/* $01:D782 adds a fixed color to the terrain every fourth field tick.
 * Return a mask of RGB channels, retaining the last color between ticks. */
unsigned healing_flash(unsigned frame, unsigned elapsed) {
  if(elapsed <= frame%4 || elapsed > HEAL_FLASH_FRAMES) return 0;
  static const unsigned channels[] = {1,2,3,4};
  return channels[frame/4%4];
}

static void heal_party(Hero heroes[ALLY_SLOTS]) {
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    Hero *hero = &heroes[i];
    if(!hero_available(hero)) continue;
    hero->hp = hero->maxHp;
    hero->ki = hero->maxKi;
  }
}

void advance_machine(HealingScene *scene, WorldPoint *player, WorldObject *platform,
                     Hero heroes[ALLY_SLOTS]) {
  if(scene->fadeRemaining) scene->fadeRemaining--;
  tick_healing_scene(scene, player, platform, heroes, scene->fadeRemaining != 0);
  if(scene->transition) scene->fadeRemaining = RECOVERY_FADE_FRAMES;
}

unsigned machine_brightness(const HealingScene *scene) {
  if(scene->phase == WAIT_AFTER_HEAL || scene->phase == HEAL_FADE_IN) return 0;
  if(scene->phase != RESTORE_PARTY && scene->phase != LEAVE_PLATFORM) return 15;
  unsigned elapsed = RECOVERY_FADE_FRAMES-scene->fadeRemaining;
  unsigned level = elapsed <= 1 ? 0 : elapsed > 15 ? 15 : elapsed-1;
  return scene->phase == RESTORE_PARTY ? 15-level : level;
}

void tick_healing_scene(HealingScene *scene, WorldPoint *player, WorldObject *platform,
                        Hero heroes[ALLY_SLOTS], bool fading) {
  scene->sound = scene->transition = 0;
  switch(scene->phase) {
    case LOWER_PLATFORM: {
      player->x = (player->x & 0xff00) | 128;
      uint8_t height = platform->position.y + 1;
      platform->position.y = (platform->position.y & 0xff00) | height;
      if(height >= 88) {
        scene->sound = 145;
        scene->delay = 65;
        scene->phase = WAIT_BEFORE_HEAL;
      }
      break;
    }
    case WAIT_BEFORE_HEAL:
      if(!--scene->delay) scene->phase = HEAL_FADE_OUT;
      break;
    case HEAL_FADE_OUT:
      scene->transition = 0x81;
      scene->phase = RESTORE_PARTY;
      break;
    case RESTORE_PARTY:
      if(fading) break;
      heal_party(heroes);
      scene->delay = 65;
      scene->phase = WAIT_AFTER_HEAL;
      break;
    case WAIT_AFTER_HEAL:
      if(!--scene->delay) scene->phase = HEAL_FADE_IN;
      break;
    case HEAL_FADE_IN:
      platform->position.y = (platform->position.y & 0xff00) | 48;
      player->y = 168;
      scene->transition = 0x41;
      scene->phase = LEAVE_PLATFORM;
      break;
    case LEAVE_PLATFORM:
      if(!fading) scene->phase = HEALING_DONE;
      break;
    case HEALING_DONE: break;
  }
}

/* $03:DD0F. Before the hold, the first two rounds have different
 * conversations. Once Goku has grabbed Raditz the game checks Piccolo's
 * selected technique slot, before resolving it to an attack ID. */
unsigned raditz_round_dialogue(const Encounter *battle) {
  if(battle->raditz.phase != RADITZ_HELD) {
    if(battle->roundCounter == 0) return 97;
    if(battle->roundCounter == 1) return 98;
    return NO_DIALOGUE;
  }
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    const Hero *hero = &battle->heroes[i];
    if(hero->path == PATH_PICCOLO && hero_available(hero))
      return battle->menu.moveIndices[i] == 4 ? 166 : NO_DIALOGUE;
  }
  return NO_DIALOGUE;
}

/* $03:DD83. Goku can catch up during the Saibamen, Nappa or Vegeta
 * fight. Nappa has separate warning and arrival sequences. The field
 * renderer advances by conversation, combining the portrait load steps. */
InvasionCue invasion_interlude(StoryCursor *story, unsigned round, uint8_t flags[32]) {
  enum { SAIBAMEN = 3, NAPPA_WARNING = 5, NAPPA_ARRIVAL = 6, VEGETA = 8 };
  static const uint16_t saibamen[] = {147,148,143,144,149};
  static const uint16_t warning[] = {147,148};
  static const uint16_t arrival[] = {143,144,149};
  static const uint16_t vegeta[] = {147,143,144};
  const InvasionCue resume = {.script=NO_DIALOGUE};
  if(story->event != 17 || round < 3) return resume;
  const uint16_t *scripts;
  unsigned count;
  switch(story->battleStage) {
    case SAIBAMEN:
      if(!(flags[0]&2)) return resume;
      scripts = saibamen;
      count = 5;
      break;
    case NAPPA_WARNING:
      scripts = warning;
      count = 2;
      break;
    case NAPPA_ARRIVAL:
      if(round < 7) return resume;
      scripts = arrival;
      count = 3;
      break;
    case VEGETA:
      scripts = vegeta;
      count = 3;
      break;
    default: return resume;
  }
  while(story->interlude < count) {
    unsigned script = scripts[story->interlude++];
    if(script == 148 && (flags[0]&64)) continue; /* Piccolo is absent. */
    return (InvasionCue){.script=script,.join=script == 149};
  }
  bool solo = story->battleStage == VEGETA;
  if(story->battleStage != NAPPA_WARNING) {
    flags[0] &= ~2u;
    if(story->battleStage == NAPPA_ARRIVAL) flags[0] &= ~8u;
    story->skipIntro = false;
  }
  story->interlude = story->interludePart = 0;
  story->battleStage++;
  return (InvasionCue){.script=NO_DIALOGUE,.join=solo,.endBattle=solo};
}

static bool has_intro_hero(const Hero *heroes, unsigned path, bool living) {
  for(unsigned i = 0; i < ALLY_SLOTS; i++)
    if(heroes[i].active && heroes[i].path == path && (!living || hero_available(&heroes[i]))) return true;
  return false;
}

/* The Saiyan battles share one event. Two interludes can supply their
 * own dialogue, in which case the battle skips its usual introduction. */
static bool saiyan_intro(BattleIntro *intro, const StoryCursor *story) {
  switch(story->battleStage) {
    case 0: case 2: case 3:
      if(story->skipIntro) break;
      intro->script = 152;
      intro->drawWindow = true;
      return true;
    case 4: case 5:
      if(story->interlude & 128) break;
      intro->script = 153;
      intro->drawWindow = true;
      return true;
    case 1: case 8: return true;
    case 6: case 7: break;
    case 9: case 10: case 11:
      *intro = (BattleIntro){NO_DIALOGUE, INTRO_HOLD, false};
      return true;
    default: return false;
  }
  *intro = (BattleIntro){NO_DIALOGUE, INTRO_SKIP, false};
  return true;
}

bool select_battle_intro(BattleIntro *out, StoryCursor *story, const Hero heroes[ALLY_SLOTS]) {
  if(!out) return false;
  BattleIntro intro = {.script=0,.progress=INTRO_ADVANCE};
  if(!story || story->ended) {
    *out = intro;
    return true;
  }
  switch(story->event) {
    case 1:
      intro.script = story->introVariant & 128 ? 168 : 96;
      story->introVariant = 0;
      break;
    case 2: intro = (BattleIntro){NO_DIALOGUE, INTRO_HOLD, false}; break;
    case 17:
      if(!saiyan_intro(&intro, story)) return false;
      break;
    case 23: intro.script = 202; break;
    case 46: intro.script = 236; break;
    case 50:
      if(story->group != 81) intro.script = story->group < 104 ? 363 : 364;
      break;
    case 54:
      if(!heroes) return false;
      intro.script = has_intro_hero(heroes, 7, true) ? 252 : 367;
      story->battleAnimation = 26;
      break;
    case 58:
      if(story->group == 84) intro.script = 271;
      break;
    case 62:
      if(story->group == 84) intro.script = 276;
      break;
    case 63:
      intro.progress = INTRO_RESTART;
      switch(story->battleStage) {
        case 0: intro = (BattleIntro){279, INTRO_HOLD, false}; break;
        case 1: intro.script = 280; break;
        case 2:
          if(!heroes) return false;
          intro.script = has_intro_hero(heroes, 11, false) ? 281 : NO_DIALOGUE;
          break;
        case 3: case 4: intro = (BattleIntro){NO_DIALOGUE, INTRO_HOLD, false}; break;
        default: return false;
      }
      break;
    case 66:
      intro.script = 285;
      story->battleAnimation = 26;
      break;
    case 73: intro = (BattleIntro){297, INTRO_RESTART, false}; break;
    case 75:
      if(!heroes) return false;
      story->inserts[0] = 0x8000 + heroes[0].type;
      intro = (BattleIntro){333, INTRO_RESTART, false};
      break;
    default:
      if(story->event >= 80) return false;
      break;
  }
  *out = intro;
  return true;
}

void center_return_view(DialogueState *state, WorldPoint player) {
  state->arrival = player;
  state->camera = (WorldPoint){player.x-128,player.y-120};
}

void capture_story_view(DialogueState *state, const FieldState *field) {
  state->arrival = field->player.position;
  state->camera = field->camera.position;
}

unsigned find_support_card(const SupportInventory *inventory, unsigned type) {
  for(unsigned i = 0; i < inventory->count; i++)
    if(inventory->cards[i].type == type) return i;
  return inventory->count;
}

static void remove_dragon_balls(SupportInventory *cards) {
  for(unsigned type = CARD_ONE_STAR; type <= CARD_SEVEN_STAR; type++) {
    unsigned slot = find_support_card(cards, type);
    if(slot < cards->count) discard_support_card(cards, slot);
  }
}

/* $03:EA1E resets the local flags and the training allowance on every
 * chapter change. The elapsed time survives the flight back to Earth. */
void initialize_chapter(DialogueState *training, const FieldParty *party, unsigned map,
                        uint8_t flags[32], uint8_t *trainingTime) {
  reset_chapter_flags(flags);
  training->sessionsLeft = map < TRAINING_MAPS ? training_sessions[map] : 0;
  training->trainingWins = 0;
  switch(map) {
    case 1:
      /* $03:EAFB checks the four saved fighters, including those who
       * did not make it back into the marching order. */
      for(unsigned i = PATH_KRILLIN; i <= PATH_CHIAOTZU; i++) {
        const Hero *hero = &party->saved[i];
        if(!hero_available(hero) && hero->path < GROWTH_PATHS)
          flags[hero->path/8] |= 1u << (hero->path%8);
      }
      *trainingTime = 0;
      break;
    case 3: case 7:
      *trainingTime = 0;
      break;
    case 5:
      schedule_goku_return(flags, *trainingTime);
      break;
    case 24:
      flags[2] = 0xc0;
      break;
  }
}

void prepare_ginyu_force(uint8_t flags[32], unsigned gokuLevel, SupportInventory *cards) {
  flags[3] = 0xb8;
  flags[2] |= gokuLevel < 34 ? 1 : gokuLevel < 36 ? 2 : 4;
  remove_dragon_balls(cards);
}

void set_landing_flags(uint8_t flags[32], const Hero heroes[ALLY_SLOTS],
                       const SupportInventory *cards) {
  if(find_support_card(cards, CARD_DRAGON_RADAR) < cards->count) flags[0] = 1;
  for(unsigned i = 0; i < 5; i++) {
    const Hero *hero = &heroes[i];
    if(hero_available(hero)) flags[hero->path/8] |= 1u << (hero->path%8);
  }
}

static bool record_map(DialogueState *state, uint8_t flags[32]) {
  uint8_t *recent = state->recentMaps;
  recent[2] = recent[1];
  recent[1] = recent[0];
  recent[0] = state->map;
  /* Rebuild flags 35..41 before dropping the oldest duplicate. */
  flags[4] &= 7;
  flags[5] &= 252;
  for(unsigned i = 0; i < 3; i++) {
    unsigned map = recent[i];
    if(map) flags[map/8] |= 1u<<(map%8);
  }
  if(recent[0] == recent[2]) recent[2] = 0;
  else if(recent[0] == recent[1]) recent[1] = 0;
  else if(recent[1] == recent[2]) recent[2] = 0;
  for(unsigned i = 0; i < 3; i++)
    if(recent[i] != 36 && recent[i] != 38 && recent[i] != 41) return true;
  flags[0] |= 1;
  flags[19] |= 64;
  return true;
}

bool apply_story_condition(DialogueState *state, StoryCommand cue, uint8_t flags[32]) {
  if(!state || !flags) return false;
  if(cue.op == STORY_RECORD_MAP) return record_map(state, flags);
  if(cue.op == STORY_CHECK_MEMBER) {
    if(!state->heroes || cue.target >= 256) return false;
    for(unsigned i = 0; i < ALLY_SLOTS; i++) {
      const Hero *hero = &state->heroes[i];
      if(hero->active && hero->path == cue.value && (!cue.detail || hero_available(hero))) {
        flags[cue.target/8] |= 1u<<(cue.target%8);
        return true;
      }
    }
    /* Only the path-three query clears a previous success on failure. */
    if(cue.target == 24) flags[3] &= ~1u;
    return true;
  }
  if(cue.op == STORY_COUNT_WIN) {
    if(++state->trainingWins >= TIMED_TRAINING_BOUTS) flags[0] |= 1;
    return true;
  }
  SupportInventory *cards = state->inventory;
  if(!cards || cards->count > SUPPORT_CAPACITY) return false;
  switch(cue.op) {
    case STORY_TRADE_PAIR:
      if(find_support_card(cards, CARD_SCOUTER_A) < cards->count && find_support_card(cards, CARD_SCOUTER_B) < cards->count) {
        discard_support_card(cards, find_support_card(cards, CARD_SCOUTER_A));
        discard_support_card(cards, find_support_card(cards, CARD_SCOUTER_B));
        flags[2] |= 16;
      }
      break;
    case STORY_REMOVE_DRAGON_BALLS:
      remove_dragon_balls(cards);
      if(state->battleRound >= 6) flags[0] |= 1;
      break;
    case STORY_CHECK_CARD:
      if(find_support_card(cards, cue.value) < cards->count) flags[0] |= 1;
      else flags[0] &= ~1u;
      break;
    default: return false;
  }
  return true;
}

bool prepare_side_battle(StoryCursor *story, bool alternate) {
  if(!story || !story->awaitingBattle || story->escape != ESCAPE_GUARANTEED) return false;
  story->variant = alternate ? 4 : 0;
  return true;
}

bool apply_story_view(DialogueState *state, StoryCommand cue) {
  if(!state) return false;
  switch(cue.op) {
    case STORY_RESET_TEXT_TIMER: state->textTimer = 0; break;
    case STORY_SIDE_BATTLE: state->travelMode = 0; break;
    case STORY_SHOW_ENEMIES: state->enemiesVisible = true; break;
    case STORY_HIDE_ENEMIES: state->enemiesVisible = false; break;
    case STORY_SAVE_VIEW:
      state->savedArrival = state->arrival;
      state->savedCamera = state->camera;
      break;
    case STORY_RESTORE_VIEW:
      state->arrival = state->savedArrival;
      state->camera = state->savedCamera;
      break;
    case STORY_TRAVEL_MODE: state->travelMode = cue.value; break;
    case STORY_REJOIN_OPENING:
    case STORY_STAGE_PAIR: case STORY_SET_RETURN_VIEW: case STORY_MAP_CHANGE:
      if(cue.op == STORY_STAGE_PAIR) state->travelMode = cue.value;
      if(cue.op == STORY_MAP_CHANGE) state->map = cue.value;
      state->camera = cue.position;
      state->arrival = (WorldPoint){cue.position.x+128, cue.position.y+120};
      break;
    case STORY_SET_MAP: state->map = cue.value; break;
    case STORY_ENTER_BUILDING:
      state->building = cue.value;
      state->indoors = true;
      break;
    case STORY_EXIT_BUILDING:
      state->building = cue.value;
      state->contactKind = 3;
      break;
    case STORY_SET_BUILDING: state->building = cue.value; break;
    case STORY_LEAVE_ROOM: state->indoors = false; break;
    case STORY_CLEAR_CONTACT: state->contactKind = 0; break;
    case STORY_RESET_ZONE: state->zone = 0; break;
    case STORY_RESET_BATTLE_MODE: state->battleMode = 0; break;
    case STORY_RESET_BATTLE_COUNT: state->battleCount = 0; break;
    case STORY_RESET_TRAINING: state->trainingAccess = 0; break;
    case STORY_RESET_SESSIONS: state->sessionsLeft = 0; break;
    case STORY_SET_REWARD: state->reward = cue.value; break;
    default: return false;
  }
  return true;
}

const uint8_t training_round_limits[TIMED_TRAINING_BOUTS] = {10, 6, 3};

bool prepare_timed_training(TimedTraining *out, StoryCursor *story,
                            const DialogueState *state, unsigned playerKind, StoryCommand cue) {
  if(!out || !story || !state || cue.op != STORY_TIMED_TRAINING ||
     state->trainingWins >= TIMED_TRAINING_BOUTS) return false;
  unsigned limit = training_round_limits[state->trainingWins];
  story->group = 26;
  story->variant = 1;
  story->inserts[0] = playerKind ? 0x8001 : 0x8000;
  unsigned n = 0;
  if(limit >= 10) story->number[n++] = 129;
  story->number[n++] = 128+limit%10;
  story->number[n] = 255;
  *out = (TimedTraining){.roundLimit=limit,.maximum={129,128,255},.music=cue.value};
  return true;
}

bool select_gravity(StoryCursor *story, unsigned multiplier) {
  if(!story || multiplier < 10 || multiplier > 100 || multiplier%10) return false;
  story->gravityRow = multiplier/10-1;
  story->group = 91+story->gravityRow;
  return true;
}

bool record_gravity_win(GravityLog *log, const StoryCursor *story, uint8_t flags[32]) {
  if(!log || !story || !flags || story->gravityRow >= GRAVITY_ROWS ||
     !story->gravityGoal || story->gravityGoal > 10 || flags[16] >= 10) return false;
  log->wins[story->gravityRow]++;
  if(++flags[16] >= story->gravityGoal) flags[0] |= 1;
  return true;
}

bool award_gravity_training(StoryCursor *story, const GravityLog *log,
                            const uint16_t rewards[GRAVITY_ROWS], Hero *leader,
                            const GrowthPath paths[GROWTH_PATHS]) {
  if(!story || !log || !rewards || !leader || !leader->active || !paths) return false;
  uint16_t experience = 0;
  for(unsigned i = 0; i < GRAVITY_ROWS; i++)
    experience += log->wins[i] * rewards[i];
  Hero next = *leader;
  if(award_experience(&next, paths, experience) == INVALID_GROWTH) return false;
  *leader = next;
  story->number[0] = 128 + leader->level/10;
  story->number[1] = 128 + leader->level%10;
  story->number[2] = 255;
  return true;
}

void check_training_hp(const Hero *leader, uint8_t flags[32]) {
  /* The multiplier receives only the low byte of the truncated quotient. */
  unsigned threshold = 3*((leader->maxHp/10)%256);
  if(leader->hp > threshold) flags[1] |= 1;
  else flags[1] &= ~1u;
}

uint16_t choose_training(DialogueState *state, unsigned *row, unsigned pressed) {
  if(*row > 1) return NO_DIALOGUE;
  if(pressed & ((1u<<PAD_DOWN) | (1u<<PAD_UP))) *row ^= 1;
  if(pressed & (1u<<PAD_A)) {
    bool ki = *row == 1;
    if(!ki && !state->heroes) return NO_DIALOGUE;
    *row = 0;
    if(ki) return 64;
    state->stake = training_fee(state->heroes);
    return 65;
  }
  if(pressed & (1u<<PAD_B)) {
    state->trainingAccess = 0;
    return 330;
  }
  return NO_DIALOGUE;
}

TraineeResult choose_trainee(DialogueState *state, unsigned *slot, unsigned pressed) {
  if(*slot >= ALLY_SLOTS || !state->heroes) return INVALID_TRAINEE;
  unsigned x = *slot % 3, y = *slot / 3;
  if(pressed & (1u<<PAD_RIGHT)) x = (x+1)%3;
  else if(pressed & (1u<<PAD_LEFT)) x = (x+2)%3;
  else if(pressed & (1u<<PAD_DOWN)) y = (y+1)%3;
  else if(pressed & (1u<<PAD_UP)) y = (y+2)%3;
  *slot = 3*y+x;
  if(pressed & (1u<<PAD_A)) {
    const Hero *hero = &state->heroes[*slot];
    if(!hero_available(hero) || hero->path >= 8) return INVALID_TRAINEE;
    state->trainingAccess = 0x60;
    return START_KI;
  }
  if(pressed & (1u<<PAD_B)) {
    *slot = 3*y;
    return CANCEL_KI;
  }
  return PICK_TRAINEE;
}

/* $05:9366 and $05:936B. The miss consumes Ki too. */
const uint8_t ki_gain[KI_TIERS] = {0,1,2,3,5};
const uint8_t ki_cost_percent[KI_TIERS] = {10,20,30,40,50};

unsigned ki_tier(unsigned presses) {
  if(presses >= 49) return 4;
  if(presses >= 35) return 3;
  if(presses >= 21) return 2;
  return presses >= 9;
}

bool start_ki_exercise(KiExercise *exercise, const DialogueState *state) {
  if(!state->heroes || !state->sessionsLeft || exercise->stage != KI_NOT_STARTED) return false;
  const Hero *hero = state->heroes;
  if(!hero_available(hero) || hero->path >= 8) return false;
  *exercise = (KiExercise){.stage=hero->ki < hero->maxKi/2 ? KI_TOO_LOW : KI_RUNNING};
  return true;
}

unsigned tick_ki_exercise(KiExercise *exercise, unsigned pressed) {
  if(exercise->stage != KI_RUNNING || exercise->frames >= KI_EXERCISE_FRAMES) return 0;
  /* A threshold schedules a new aura for the next exercise frame.
   * The displayed tier survives an eight-bit score wrap. */
  exercise->aura = exercise->nextAura;
  exercise->frames++;
  unsigned buttons = (1u<<PAD_A) | (1u<<PAD_B) | (1u<<PAD_X) | (1u<<PAD_Y);
  if(!(pressed & buttons)) return 0;
  /* Rev 1 counts one press per frame in a single byte. */
  unsigned old = ki_tier(exercise->presses);
  unsigned tier = ki_tier(++exercise->presses);
  if(tier > old) exercise->nextAura = tier;
  return tier > old ? tier : 0;
}

bool resolve_ki_exercise(KiExercise *exercise, DialogueState *state) {
  if(exercise->stage != KI_RUNNING || exercise->frames != KI_EXERCISE_FRAMES ||
     !state->sessionsLeft || !state->heroes) return false;
  Hero *hero = state->heroes;
  unsigned tier = ki_tier(exercise->presses);
  /* The cost uses the maximum before the award. */
  unsigned cost = (uint32_t)hero->maxKi * ki_cost_percent[tier] / 100;
  if(!hero_available(hero) || hero->path >= 8 || hero->ki < cost) return false;
  exercise->stage = tier ? KI_GAINED : KI_MISSED;
  exercise->gain = ki_gain[tier];
  exercise->spent = cost;
  hero->ki -= cost;
  hero->maxKi += exercise->gain;
  state->sessionsLeft--;
  return true;
}

uint8_t training_fee(const Hero heroes[ALLY_SLOTS]) {
  unsigned highest = 0;
  for(unsigned i = 0; i < ALLY_SLOTS; i++)
    if(hero_available(&heroes[i]) && heroes[i].level > highest) highest = heroes[i].level;
  if(highest > 40) return 50;
  return highest ? 10*((highest+9)/10) : 10;
}

unsigned training_digits(uint8_t digits[3], unsigned credits) {
  if(credits > 999) return 0;
  unsigned n = 0;
  if(credits >= 100) digits[n++] = 0x80 + credits/100;
  digits[n++] = 0x80 + credits/10%10;
  digits[n++] = 0x80 + credits%10;
  return n;
}

bool enter_battle_training(DialogueState *state) {
  if(!state->sessionsLeft || !state->stake || state->trainingMatch ||
     state->balance < 2u*state->stake) return false;
  state->balance -= state->stake;
  state->sessionsLeft--;
  state->trainingMatch = 1;
  state->prize = 0;
  return true;
}

static void collect_training_prize(DialogueState *state) {
  state->prize = state->stake + state->trainingMatch*state->stake/2;
  unsigned total = state->balance + state->prize;
  state->balance = total > 999 ? 999 : total;
  state->trainingMatch = 0;
}

uint16_t win_training_match(DialogueState *state) {
  if(!state->trainingMatch || state->trainingMatch > 10) return NO_DIALOGUE;
  if(state->trainingMatch < 10) return 331;
  collect_training_prize(state);
  return 332;
}

bool flee_battle_training(DialogueState *state) {
  if(!state->trainingMatch || state->balance < state->stake) return false;
  state->balance -= state->stake;
  state->trainingAccess = 0;
  state->trainingMatch = 0;
  return true;
}

ActionResult apply_dialogue_action(DialogueState *state, unsigned script, unsigned action,
                                   const uint8_t attributes[SUPPORT_TYPES]) {
  const ActionResult invalid = {.effect=ACTION_INVALID};
  SupportInventory *inventory = state->inventory;
  switch(action) {
    case BATTLE_INTRO:
      state->enemiesVisible = true;
      return (ActionResult){.effect=ACTION_BATTLE_INTRO};
    case REFRESH_WINDOW: return (ActionResult){.effect=ACTION_REFRESH_WINDOW};
    case CHECK_OPENING:
      if(state->suppressOpening || state->opening == STANDARD_OPENING)
        return (ActionResult){.effect=ACTION_CONTINUE};
      return (ActionResult){.effect=ACTION_REDIRECT, .script=state->opening == POWER_OPENING ? 11 : 12};
    case ENEMY_RETREAT:
      if(!restore_party_power(state->heroes, state->basePowers)) return invalid;
      return (ActionResult){.effect=ACTION_ENEMY_FLED};
    case START_STORY_BATTLE: return (ActionResult){.effect=ACTION_START_BATTLE};
    case RESUME_EVENT: return (ActionResult){.effect=ACTION_RESUME_EVENT};
    case FRIEZA_TRANSFORM:
      state->scene = 89;
      return (ActionResult){.effect=ACTION_TRANSFORM};
    case RESTORE_FIELD_VIEW:
      state->arrival = state->savedArrival;
      state->camera = state->savedCamera;
      return (ActionResult){.effect=ACTION_RESUME_FIELD};
    case RESUME_FIELD: return (ActionResult){.effect=ACTION_RESUME_FIELD};
    case CHANGE_LEADER_FORM:
      if(!state->heroes) return invalid;
      state->heroes[0].type = 0x39;
      return (ActionResult){.effect=ACTION_CONTINUE};
    case PLAY_TIMED_SOUND:
      return (ActionResult){.effect=ACTION_SOUND,.sound=0x11,.delay=97,.nextSound=0x91};
    case PLAY_SOUND: return (ActionResult){.effect=ACTION_SOUND,.sound=0x92};
    case SAVE_STORY_PARTY:
      if(!inventory || inventory->count > SUPPORT_CAPACITY ||
         !snapshot_party(state->fieldParty, state->partyCount == 1)) return invalid;
      for(unsigned i = 0; i < inventory->count; i++) {
        if(inventory->cards[i].type == CARD_TAIL) {
          discard_support_card(inventory, i);
          break;
        }
      }
      return (ActionResult){.effect=ACTION_CONTINUE};
    case END_BATTLE_TRAINING: case COMPLETE_BATTLE_TRAINING:
      state->trainingAccess = 0;
      return (ActionResult){.effect=ACTION_EXIT_TRAINING};
    case SHOW_BALANCE: case SHOW_SHOP_RESULT:
      return (ActionResult){.effect=ACTION_BALANCE};
    case CHOOSE_NEXT_MATCH: case CHOOSE_TRADE: case CONFIRM_TRAINING: case CHOOSE_GRAVITY:
    case CONFIRM_RESCUE: case CONFIRM_MEDICAL_MACHINE:
    case CONFIRM_OFFER: case CHOOSE_SERVICE: case CONFIRM_MAP_EVENT:
    case ACKNOWLEDGE: case CONFIRM_FLAG_3: case CONFIRM_HEALING:
      return (ActionResult){.effect=ACTION_CHOICE};
    case OPEN_SEARCH_OBJECT: case OPEN_AND_START_EVENT:
      if(!state->searched || !state->searched->occupied) return invalid;
      state->searched->kind = 16;
      if(action == OPEN_AND_START_EVENT) return (ActionResult){.effect=ACTION_EVENT, .event=71};
      return (ActionResult){.effect=ACTION_CONTINUE};
    case SEARCH_EVENT: return (ActionResult){.effect=ACTION_EVENT, .event=74};
    case CHECK_STAKE:
      if(state->balance >= (uint8_t)(state->stake*2))
        return (ActionResult){.effect=ACTION_REDIRECT, .script=66};
      state->trainingAccess = 0;
      return (ActionResult){.effect=ACTION_CONTINUE};
    case CHECK_TRAINING:
      if(state->sessionsLeft) return (ActionResult){.effect=ACTION_CONTINUE};
      state->trainingAccess = 0;
      return (ActionResult){.effect=ACTION_REDIRECT, .script=334};
    case INITIAL_GRAVITY:
      state->gravity = 10;
      return (ActionResult){.effect=ACTION_CONTINUE};
    case GIVE_SUPPORT_CARD:
      if(!inventory || !attributes) return invalid;
      switch(give_support_card(inventory, attributes, state->offer & 255, state->scene)) {
        case SUPPORT_ADDED: return (ActionResult){.effect=ACTION_CLOSE};
        case SUPPORT_FULL: return (ActionResult){.effect=ACTION_REPLACE_CARD};
        default: return invalid;
      }
    case HEAL_WITH_FADE: case HEAL_WITH_FLASH:
      if(!state->heroes) return invalid;
      heal_party(state->heroes);
      return (ActionResult){.effect=action == HEAL_WITH_FADE ? ACTION_HEAL_FADE : ACTION_HEAL_FLASH};
    case START_EVENT_5: return (ActionResult){.effect=ACTION_EVENT, .event=5};
    case START_SCRIPT_EVENT:
      if(script < 108 || script > 111) return invalid;
      return (ActionResult){.effect=ACTION_EVENT, .event=script-102};
    case HIDE_COMPANIONS: return (ActionResult){.effect=ACTION_HIDE_COMPANIONS};
    case START_EVENT_4: return (ActionResult){.effect=ACTION_EVENT, .event=4};
    case PAY_REWARD: {
      uint16_t total = state->balance + state->reward;
      state->balance = total > 999 ? 999 : total;
      return (ActionResult){.effect=ACTION_CLOSE};
    }
    case TRADE_LAUNCH: case TRADE_STORY_FROG: {
      if(!inventory || inventory->count > SUPPORT_CAPACITY) return invalid;
      unsigned type = action == TRADE_LAUNCH ? CARD_LAUNCH : CARD_STORY_FROG;
      unsigned slot = find_support_card(inventory, type);
      if(slot < inventory->count) discard_support_card(inventory, slot);
      return (ActionResult){.effect=ACTION_CONTINUE};
    }
    case START_EVENT_20: return (ActionResult){.effect=ACTION_EVENT, .event=20};
    case START_EVENT_21: return (ActionResult){.effect=ACTION_EVENT, .event=21};
    case START_EVENT_60: return (ActionResult){.effect=ACTION_EVENT, .event=60};
    case START_EVENT_70: return (ActionResult){.effect=ACTION_EVENT, .event=70};
    case CONSUME_SELECTED_CARD:
      if(!state->flags || !inventory) return invalid;
      if(!discard_support_card(inventory, state->selectedCard) &&
         !(state->searched && state->searched->id == 171 && !inventory->count &&
           !state->selectedCard)) return invalid;
      state->flags[1] |= 1u << 6;
      return (ActionResult){.effect=ACTION_CONTINUE};
    case END_FLIGHT: return (ActionResult){.effect=ACTION_LAND};
    default: return (ActionResult){.effect=ACTION_UNHANDLED};
  }
}

ActionResult choose_reply(DialogueChoice *choice, DialogueState *state, unsigned pressed) {
  const ActionResult invalid = {.effect=ACTION_INVALID};
  if(!choice->action) return invalid;
  unsigned rows = choice->action == CHOOSE_GRAVITY ? 10 : 2;
  if(choice->row >= rows) return invalid;
  bool confirm = pressed & (1u<<PAD_A);
  bool cancel = pressed & (1u<<PAD_B);
  bool down = pressed & (1u<<PAD_DOWN);
  bool up = pressed & (1u<<PAD_UP);
  /* The gravity selector checks A first. Binary prompts move first.
   * Down wins when both directions arrive on the same frame. */
  unsigned row = choice->row;
  if((up || down) && !(rows == 10 && confirm))
    row = (row + (down ? 1 : rows-1)) % rows;
  if(rows == 10 && !confirm && (up || down)) {
    state->gravity = (row+1)*10;
    state->scene = 91+row;
  }
  if(!confirm) {
    if(choice->action == CHOOSE_TRADE && cancel) {
      *choice = (DialogueChoice){0};
      return (ActionResult){.effect=ACTION_CONTINUE};
    }
    bool cancellable = choice->action == CONFIRM_TRAINING || choice->action == CONFIRM_HEALING;
    if(!cancellable || !cancel) {
      choice->row = row;
      return (ActionResult){.effect=ACTION_CHOICE};
    }
    row = 1;
  }
  bool second = row == 1;
  ActionResult result = {.effect=ACTION_CONTINUE};
  switch(choice->action) {
    case CONFIRM_OFFER:
      if(second) result.effect = ACTION_CLOSE;
      else if(state->acceptanceFlag) {
        if(!state->flags) return invalid;
        unsigned flag = state->acceptanceFlag % 32;
        state->flags[flag/8] |= 1u << (flag%8);
      }
      break;
    case CONFIRM_TRAINING:
      if(second) state->trainingAccess = 0;
      else result.effect = ACTION_TRAIN;
      break;
    case CHOOSE_GRAVITY: break;
    case CHOOSE_NEXT_MATCH:
      if(!state->trainingMatch || state->trainingMatch >= 10 || state->prize) return invalid;
      if(second) collect_training_prize(state);
      else {
        state->trainingMatch++;
        result.effect = ACTION_NEXT_MATCH;
      }
      break;
    case CHOOSE_TRADE:
      if(!second) result.effect = ACTION_BUY;
      else if(state->balance >= 999) {
        choice->row = row;
        return (ActionResult){.effect=ACTION_CHOICE};
      } else if(!state->inventory) return invalid;
      else if(state->inventory->count) result.effect = ACTION_SELL;
      else {
        result.effect = ACTION_REDIRECT;
        result.script = 366;
      }
      break;
    case CHOOSE_SERVICE:
      result.effect = ACTION_REDIRECT;
      result.script = second ? 27 : 28;
      break;
    case CONFIRM_RESCUE: {
      SupportInventory *cards = state->inventory;
      if(!second && (!cards || cards->count > SUPPORT_CAPACITY)) return invalid;
      bool available = false;
      if(!second) {
        /* The ROM tests the first slot even with an empty inventory. */
        unsigned slots = cards->count ? cards->count : 1;
        for(unsigned i = 0; i < slots; i++) {
          unsigned type = cards->cards[i].type;
          if(rescue_card(type)) {
            available = true;
            break;
          }
        }
      }
      if(available) {
        if(!state->rescueCards) return invalid;
        *state->rescueCards = *cards;
      } else {
        if(!state->rescueFlags) return invalid;
        *state->rescueFlags |= 1;
      }
      result.effect = ACTION_CLOSE;
      break;
    }
    case CONFIRM_MEDICAL_MACHINE:
      result.effect = second ? ACTION_CANCEL_EVENT : ACTION_RESUME_EVENT;
      break;
    case CONFIRM_MAP_EVENT:
      result.effect = second ? ACTION_CLOSE : ACTION_EVENT;
      if(!second) result.event = state->map - 2;
      break;
    case ACKNOWLEDGE: break;
    case CONFIRM_FLAG_3:
      if(second) {
        if(!state->flags) return invalid;
        state->flags[0] |= 8;
      }
      break;
    case CONFIRM_HEALING:
      if(!second) {
        if(!state->heroes) return invalid;
        heal_party(state->heroes);
        result.effect = ACTION_HEAL_FADE;
        result.event = 68;
      }
      break;
    default: return invalid;
  }
  *choice = (DialogueChoice){0};
  return result;
}

bool begin_room_ascent(RoomAscent *ascent, DialogueState *view, PlayerMotion *player,
                       StoryCommand cue) {
  if(!ascent || !view || !player || cue.op != STORY_ASCEND_TO_ROOM) return false;
  *ascent = (RoomAscent){.sprite=player->position,.pose=6,.building=cue.value,.ascending=true};
  view->travelMode = (view->travelMode & 0xf0) | 2;
  player->facing = FACE_UP;
  return true;
}

bool tick_room_ascent(RoomAscent *ascent, DialogueState *view) {
  if(!ascent || !view || !ascent->ascending) return false;
  /* The sprite wraps inside its current 256-pixel strip. */
  uint8_t y = ascent->sprite.y - 1;
  ascent->sprite.y = (ascent->sprite.y & 0xff00) | y;
  if(y >= 4) return false;
  ascent->ascending = false;
  view->indoors = true;
  view->building = ascent->building;
  return true;
}

bool restore_field_map(DialogueState *view, const FieldReturn *origin) {
  if(!view || !origin) return false;
  switch(view->map) {
    case 8: case 15: case 12: case 26: case 19: case 34:
      view->map = origin->savedMap;
      view->camera = view->map == 19 ? (WorldPoint){0,256} : (WorldPoint){1536,1280};
      view->arrival = (WorldPoint){view->camera.x+128,view->camera.y+224};
      break;
    default:
      if(view->map >= 32 && view->map < 48) view->map = origin->previousMap;
      view->arrival = origin->position;
      view->camera = origin->resetCamera ? (WorldPoint){0} : origin->camera;
      break;
  }
  return true;
}

bool lock_story_arrival(DialogueState *view, StoryCursor *story,
                        FieldAppearance *look, StoryCommand cue) {
  if(!view || !story || !look || cue.op != STORY_LOCKED_ARRIVAL) return false;
  view->map = cue.value;
  view->arrival = cue.position;
  view->camera = (WorldPoint){cue.position.x-128,cue.position.y-128};
  story->cameraLocked = true;
  look->fieldArt = 17;
  return true;
}

bool choose_story_room(DialogueState *view, StoryCursor *story, WorldPoint *player,
                       uint8_t flags[32], StoryCommand cue) {
  if(!view || !story || !player || !flags || cue.op != STORY_ROOM_FORK) return false;
  if(player->x & 128) {
    flags[2] &= 127;
    player->y = (player->y & 0xff00) | (uint8_t)(player->y+2);
  } else {
    flags[17] |= 1;
    flags[18] = view->building;
    view->building = cue.value;
    view->contactKind = 12;
    story->ended = true;
  }
  return true;
}

bool begin_fly_in(GroupScene *scene, StoryCast *cast, SupportInventory *cards, StoryCommand cue) {
  if(!scene || !cast || !cards || cards->count > SUPPORT_CAPACITY || cue.op != STORY_FLY_IN)
    return false;
  unsigned slot = find_support_card(cards, cue.value);
  if(slot < cards->count) discard_support_card(cards, slot);
  cast->actors[0] = (SceneActor){.present=true,.kind=52,
    .motion={.position={1000,948},.facing=FACE_UP}};
  cast->actors[1] = (SceneActor){.present=true,.kind=3,.primaryTiles=true,
    .fixed=true,.pose=2,.motion={.position={1256,984}}};
  cast->actors[2] = (SceneActor){.present=true,.kind=52,.primaryTiles=true,
    .fixed=true,.pose=4,.motion={.position={1000,948}}};
  *scene = (GroupScene){.active=true};
  return true;
}

bool finish_solo_battle(StoryCursor *story, DialogueState *view, FieldState *field,
                        StoryCommand cue) {
  if(!story || !view || !field || cue.op != STORY_SOLO_BATTLE ||
     !resolve_story_battle(story, true)) return false;
  field->camera.position = cue.position;
  view->arrival = (WorldPoint){cue.position.x+128,cue.position.y+120};
  field->player.position = view->arrival;
  view->travelMode = 0;
  story->fieldStage = 3;
  story->variant = 4;
  return true;
}
