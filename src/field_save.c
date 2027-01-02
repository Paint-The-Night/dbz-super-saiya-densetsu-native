#include "field_game.h"
#include "engine/roster.h"
#include <string.h>

/* Rev 1 stores heroes by growth path and the marching order separately.
 * The portable player also needs the pre-event roster, exact field clock
 * and motion state. Keep its files separate from emulator batteries. */
enum { HERO_SIZE = 32, EXTRA = GROWTH_PATHS*HERO_SIZE, MARKER = 0x3e0 };
typedef struct {
  uint8_t version[4], tick[4], frame[4], random[4], facing, course, speed[4], pose;
  uint8_t pressure, countdown, signal, surface, look[6], loadedPlayer, loadedField;
  uint8_t active[ALLY_SLOTS], saved[GROWTH_PATHS][19];
  uint8_t order[ALLY_SLOTS], previousCount, enemyTypes[ENEMY_SLOTS];
  uint8_t powers[GROWTH_PATHS][3], companions[5], companionCount, attempts, trainingTime;
  uint8_t friezaHp[2], friezaMax[2], battles, interceptions;
  uint8_t wins, travelMode, gravity, history[3], exercises[GRAVITY_ROWS];
  uint8_t arrival[4], camera[4], savedArrival[4], savedCamera[4];
  uint8_t walkers[WALKER_SLOTS][8];
  uint8_t boulder[6], occupied[WORLD_SLOTS], hoverPhase;
  /* Two three-bit masks per byte. Earlier files have zeroes in this space. */
  uint8_t wishes[SUPPORT_CAPACITY/2];
  uint8_t bubblesRolls, resumePhase, mapCycle;
} FieldExtra;
_Static_assert(EXTRA+sizeof(FieldExtra) <= MARKER, "field data overlaps save marker");

static void put(uint8_t *p, unsigned n, uint32_t value) {
  for(unsigned i = 0; i < n; i++) p[i] = value >> (8*i);
}

static uint32_t get(const uint8_t *p, unsigned n) {
  uint32_t value = 0;
  for(unsigned i = 0; i < n; i++) value |= (uint32_t)p[i] << (8*i);
  return value;
}

static void put_point(uint8_t *p, WorldPoint at) {
  put(p,2,at.x);
  put(p+2,2,at.y);
}

static WorldPoint point(const uint8_t *p) {
  return (WorldPoint){get(p,2),get(p+2,2)};
}

static void store_hero(uint8_t *p, const Hero *hero) {
  if(!hero->active) return;
  p[0] = hero_available(hero) ? 0xc0 : 0x80;
  p[1] = hero->type;
  p[2] = hero->level;
  put(p+3,2,hero->hp);
  put(p+5,2,hero->ki);
  put(p+7,3,hero->power);
  put(p+10,2,hero->maxHp);
  put(p+12,2,hero->maxKi);
  p[14] = hero->rating;
  put(p+15,3,hero->experience);
  p[18] = hero->withdrawn;
}

static bool read_hero(Hero *hero, const uint8_t *p, unsigned path) {
  if(!p[0]) {
    *hero = (Hero){0};
    return true;
  }
  if(p[1] >= REV1_ENEMIES || p[2] > MAX_LEVEL || path >= GROWTH_PATHS) return false;
  *hero = (Hero){.active=true,.path=path,.type=p[1],.level=p[2],.hp=get(p+3,2),
    .ki=get(p+5,2),.power=get(p+7,3),.maxHp=get(p+10,2),.maxKi=get(p+12,2),
    .rating=p[14],.experience=get(p+15,3),.withdrawn=p[18]!=0};
  return p[0] == (hero_available(hero) ? 0xc0 : 0x80);
}

bool save_field(const FieldGame *game, Battery *battery, unsigned slot) {
  if(!game || !battery || slot >= SAVE_SLOTS || game->building >= 0 || game->opening || game->ending ||
     (game->returnFrame && game->returnFrame < (game->returnFromSave ? SAVE_MAP_READY : MAP_RETURN_FRAMES)) ||
     game->event.active || game->chapter.active || game->talk.visible || game->pursuit.active ||
     game->fieldMenu || game->battle.prompt.step == VIEW_STATS || game->battle.prompt.step == FIGHTER_STATS ||
     game->bag.mode != BAG_CLOSED || game->field.animating || game->boulder.phase >= BOULDER_HIT ||
     game->battle.encounter.phase != NO_BATTLE) return false;
  const FieldBattle *battle = &game->battle;
  const FieldParty *party = &battle->party;
  const PlayerMotion *motion = &game->field.player;
  const DialogueState *training = &game->training;
  if(game->inventory.count > SUPPORT_CAPACITY || party->hand.count != HAND_SIZE) return false;
  SaveRecord record = {0};
  FieldExtra extra = {.version={'D','B','Z',1}};
  uint8_t *progress = record.progress;
  for(unsigned i = 0; i < GROWTH_PATHS; i++) {
    store_hero(extra.saved[i], &party->saved[i]);
    put(extra.powers[i],3,battle->story.basePowers[i]);
    uint8_t *hero = record.roster+i*HERO_SIZE;
    store_hero(hero,&party->saved[i]);
    hero[28] = i;
  }
  unsigned living = 0;
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    const Hero *hero = &party->heroes[i];
    if(!hero->active) continue;
    if(hero->path >= GROWTH_PATHS) return false;
    for(unsigned j = 0; j < i; j++) if(extra.active[j] == hero->path+1) return false;
    extra.active[i] = hero->path+1;
    store_hero(record.roster+hero->path*HERO_SIZE,hero);
    if(hero_available(hero)) progress[0x90+living++] = hero->path;
  }
  if(!living) return false;
  /* The portable Hero derives these two attributes from the fighter type.
   * Rev 1 copies them into each full 32-byte roster entry. */
  for(unsigned path = 0; path < GROWTH_PATHS; path++) {
    uint8_t *entry = record.roster+path*HERO_SIZE;
    if(!entry[0]) continue;
    if(entry[1] >= REV1_ENEMIES) return false;
    const FighterStats *stats = &fighter_stats[entry[1]];
    entry[23] = stats->defense;
    entry[27] = stats->school;
  }
  progress[0x90+living] = 255;
  progress[0xbb] = living;
  for(unsigned i = 0; i < game->inventory.count; i++) {
    if(game->inventory.cards[i].type == CARD_PORUNGA)
      extra.wishes[i/2] |= (game->inventory.wishes[i]>>5) << (4*(i%2));
    progress[2*i] = game->inventory.cards[i].type;
    /* Store the permissions Continue will rebuild, even for a newly
     * received card that has never appeared in a menu. */
    if(progress[2*i] >= SUPPORT_TYPES) return false;
    progress[2*i+1] = support_menu_traits(progress[2*i],false,0);
  }
  progress[0xd0] = game->messageSpeed;
  progress[0xd1] = 1; /* Older portable saves left this pair blank. */
  progress[0xb2] = game->inventory.count;
  put(progress+0xb4,2,game->balance);
  for(unsigned i = 0; i < HAND_SIZE; i++) {
    BattleCard card = party->hand.cards[i];
    uint8_t *p = progress+0x43+6*i;
    p[0] = card.attack;
    p[1] = card.defense;
    p[2] = card.suit;
  }
  memcpy(progress+0x70,game->flags,STORY_BYTES);
  progress[0xa0] = game->objects.map;
  if(game->scouter.remaining) {
    Scouter fresh = equip_scouter(game->scouter.card);
    if(game->scouter.remaining > fresh.remaining) return false;
    progress[0xae] = 0x81+fresh.remaining-game->scouter.remaining;
    progress[0xaf] = fresh.card;
  }
  put_point(progress+0xa2,motion->position);
  put_point(progress+0xa6,game->field.camera.position);
  put_point(progress+0xaa,motion->position);
  /* The upper bit enables the airborne player layer. The low bit
   * alone only restores the flying movement mode and shadow. */
  progress[0xbc] = (motion->flying ? 0x81 : 0) | (motion->stopped<<5);
  if(motion->flying && motion->speed.x == 4) progress[0xbc] |= 0x40;
  put_point(progress+0xde,game->radarEntrance);
  put_point(progress+0xc0,game->flightOrigin.position);
  put_point(progress+0xc8,game->flightOrigin.camera);
  progress[0xe5] = game->flightOrigin.previousMap;
  progress[0xf0] = game->flightOrigin.savedMap;
  put_point(progress+0xc4,game->outdoorEntry);
  put_point(progress+0xcc,game->outdoorCamera);
  /* Low nibble retains the save version (2 added the radar origin).
   * A field save can have up to two pursuit returns still pending. */
  progress[0xbf] = 2 | (battle->pursuitReturns << 4);
  progress[0xe4] = training->sessionsLeft;
  extra.facing = motion->facing;
  extra.course = motion->course;
  put_point(extra.speed,motion->speed);
  extra.pose = game->pose;
  extra.mapCycle = game->mapCycle;
  /* Older saves have zero in this unused byte. Save only the
   * repeating water and hover cycle once controls are unlocked. */
  if(game->returnFromSave)
    extra.resumePhase = 1+(game->returnFrame-SAVE_MAP_READY)%32;
  else if(game->returnFrame && motion->flying && motion->stopped)
    extra.hoverPhase = 1+(game->returnFrame-MAP_RETURN_FRAMES)%32;
  extra.bubblesRolls = game->bubbles.rollsLeft;
  extra.pressure = game->field.clock.pressure;
  extra.countdown = game->field.clock.countdown;
  extra.surface = game->field.surface;
  extra.signal = game->signalTimer;
  put(extra.tick,4,game->tick);
  put(extra.frame,4,game->frame);
  put(extra.random,2,battle->rng.first);
  put(extra.random+2,2,battle->rng.second);
  const FieldAppearance *look = &game->look;
  /* Rev 1 also records the current map appearance in the progress block.
   * The extension retains pending overrides and the last loaded art. */
  progress[0xd2] = look->playerArt;
  progress[0xd3] = look->fieldArt;
  progress[0xe2] = look->playerKind;
  progress[0xe3] = game->pose;
  progress[0xe7] = map_environment(game->objects.map);
  uint8_t appearance[] = {look->playerArt,look->fieldArt,look->playerKind,look->savedFieldArt,
                          look->overridePlayer,look->replacement};
  memcpy(extra.look,appearance,sizeof appearance);
  extra.loadedPlayer = game->sprites.loadedPlayer;
  extra.loadedField = game->sprites.loadedField;
  memcpy(extra.order,party->previousOrder,sizeof extra.order);
  extra.previousCount = party->previousCount;
  memcpy(extra.enemyTypes,party->enemyTypes,sizeof extra.enemyTypes);
  memcpy(extra.companions,battle->piccoloAllies,sizeof extra.companions);
  extra.companionCount = battle->piccoloAllyCount;
  extra.attempts = battle->attempts;
  extra.trainingTime = battle->trainingTime;
  put(extra.friezaHp,2,battle->waitingFrieza.hp);
  put(extra.friezaMax,2,battle->waitingFrieza.maxHp);
  extra.battles = battle->frieza.battles;
  extra.interceptions = battle->frieza.interceptions;
  extra.wins = training->trainingWins;
  extra.travelMode = training->travelMode;
  extra.gravity = training->gravity;
  memcpy(extra.history,training->recentMaps,sizeof extra.history);
  memcpy(extra.exercises,game->gravityLog.wins,sizeof extra.exercises);
  put_point(extra.arrival,training->arrival);
  put_point(extra.camera,training->camera);
  put_point(extra.savedArrival,training->savedArrival);
  put_point(extra.savedCamera,training->savedCamera);
  for(unsigned i = 0; i < WALKER_SLOTS; i++) {
    const WorldObject *walker = &game->objects.walkers[i];
    uint8_t *p = extra.walkers[i];
    put_point(p,walker->position);
    p[4] = walker->kind;
    p[5] = walker->occupied;
    p[6] = game->objects.walkerFrames[i];
    p[7] = game->objects.fixedWalkers[i];
  }
  for(unsigned i = 0; i < WORLD_SLOTS; i++)
    extra.occupied[i] = game->objects.objects[i].occupied;
  extra.boulder[0] = game->boulder.phase;
  put(extra.boulder+1,2,game->boulder.y);
  extra.boulder[3] = game->boulder.fraction;
  extra.boulder[4] = game->boulder.pose;
  extra.boulder[5] = game->boulder.delay;
  memcpy(record.roster+EXTRA,&extra,sizeof extra);
  return write_save(battery,slot,&record);
}

static bool restore(FieldGame *game, const SaveRecord *record) {
  FieldExtra extra;
  memcpy(&extra,record->roster+EXTRA,sizeof extra);
  const uint8_t *progress = record->progress;
  if(memcmp(extra.version,"DBZ\1",4) || extra.facing > FACE_RIGHT || extra.course > FACE_NONE ||
     extra.pose >= PLAYER_POSES || extra.previousCount > ALLY_SLOTS || extra.companionCount > 5 ||
     extra.boulder[0] > BOULDER_ROLL || progress[0xb2] > SUPPORT_CAPACITY ||
     !start_field_game(game)) return false;

  FieldBattle *battle = &game->battle;
  FieldParty *party = &battle->party;
  *party = (FieldParty){0};
  for(unsigned i = 0; i < GROWTH_PATHS; i++) {
    if(!read_hero(&party->saved[i],extra.saved[i],i)) return false;
    battle->story.basePowers[i] = get(extra.powers[i],3);
  }
  unsigned living = 0;
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    if(!extra.active[i]) continue;
    unsigned path = extra.active[i]-1;
    if(path >= GROWTH_PATHS) return false;
    for(unsigned j = 0; j < i; j++) if(extra.active[i] == extra.active[j]) return false;
    const uint8_t *p = record->roster+path*HERO_SIZE;
    Hero *hero = &party->heroes[i];
    if(p[28] != path || !read_hero(hero,p,path) || !hero->active) return false;
    if(hero_available(hero) && progress[0x90+living++] != path) return false;
  }
  if(!living || living != progress[0xbb] || progress[0x90+living] != 255) return false;
  game->event.partyCount = story_party_count(party);
  for(unsigned i = 0; i < extra.previousCount; i++)
    if(extra.order[i] >= GROWTH_PATHS) return false;
  memcpy(party->previousOrder,extra.order,sizeof extra.order);
  party->previousCount = extra.previousCount;
  for(unsigned i = 0; i < ENEMY_SLOTS; i++)
    if(extra.enemyTypes[i] >= REV1_ENEMIES && extra.enemyTypes[i] != EMPTY_ENEMY) return false;
  memcpy(party->enemyTypes,extra.enemyTypes,sizeof extra.enemyTypes);
  for(unsigned i = 0; i < extra.companionCount; i++)
    if(extra.companions[i] >= GROWTH_PATHS) return false;
  memcpy(battle->piccoloAllies,extra.companions,sizeof extra.companions);
  battle->piccoloAllyCount = extra.companionCount;
  battle->attempts = extra.attempts;
  battle->trainingTime = extra.trainingTime;
  battle->waitingFrieza.hp = get(extra.friezaHp,2);
  battle->waitingFrieza.maxHp = get(extra.friezaMax,2);
  battle->frieza = (FriezaPursuit){extra.battles,extra.interceptions};
  battle->rng = (RandomStreams){get(extra.random,2),get(extra.random+2,2)};

  if(progress[0xd1]) {
    if(progress[0xd0] >= 5) return false;
    game->messageSpeed = progress[0xd0];
  }
  game->inventory.count = progress[0xb2];
  for(unsigned i = 0; i < game->inventory.count; i++) {
    if(progress[2*i] >= SUPPORT_TYPES) return false;
    game->inventory.cards[i] = (SupportCard){progress[2*i],progress[2*i+1]};
    unsigned spent = (extra.wishes[i/2] >> (4*(i%2))) & 7;
    if(spent == 7 || (spent && progress[2*i] != CARD_PORUNGA)) return false;
    game->inventory.wishes[i] = spent<<5;
  }
  game->balance = get(progress+0xb4,2);
  party->hand.count = HAND_SIZE;
  for(unsigned i = 0; i < HAND_SIZE; i++) {
    const uint8_t *p = progress+0x43+6*i;
    if(!p[0] || p[0] > 8 || !p[1] || p[1] > 8 || p[2] > 7) return false;
    party->hand.cards[i] = (BattleCard){p[0],p[1],p[2]};
  }
  memcpy(game->flags,progress+0x70,STORY_BYTES);
  DialogueState *training = &game->training;
  training->sessionsLeft = progress[0xe4];
  training->trainingWins = extra.wins;
  training->travelMode = extra.travelMode;
  training->gravity = extra.gravity;
  memcpy(training->recentMaps,extra.history,sizeof extra.history);
  memcpy(game->gravityLog.wins,extra.exercises,sizeof extra.exercises);
  training->arrival = point(extra.arrival);
  training->camera = point(extra.camera);
  training->savedArrival = point(extra.savedArrival);
  training->savedCamera = point(extra.savedCamera);

  Arrival start = {progress[0xa0],point(progress+0xa2),extra.facing};
  game->look = (FieldAppearance){extra.look[0],extra.look[1],extra.look[2],
                                 extra.look[3],extra.look[4]!=0,extra.look[5]};
  /* A story command can queue the next player without changing the
   * tiles on screen. Restore the displayed set before the pending one. */
  FieldAppearance pending = game->look;
  game->look.playerArt = extra.loadedPlayer;
  game->look.fieldArt = extra.loadedField;
  if(!load_saved_map(game,start) ||
     !load_portrait(&battle->portraits[0],party->heroes[0].type)) return false;
  game->look = pending;
  FieldState *field = &game->field;
  field->camera.position = point(progress+0xa6);
  game->radarEntrance = point(progress+0xde);
  battle->pursuitReturns = progress[0xbf] >> 4;
  if(battle->pursuitReturns > 2) return false;
  if((progress[0xbf]&15) < 2) game->radarEntrance = start.position;
  if(progress[0xbf]) {
    game->outdoorEntry = point(progress+0xc4);
    game->outdoorCamera = point(progress+0xcc);
    if(progress[0xe5] >= MAP_COUNT || progress[0xf0] >= MAP_COUNT) return false;
    game->flightOrigin = (FieldReturn){.position=point(progress+0xc0),.camera=point(progress+0xc8),
      .previousMap=progress[0xe5],.savedMap=progress[0xf0]};
  } else {
    game->outdoorEntry = start.position;
    game->outdoorCamera = field->camera.position;
    game->flightOrigin = (FieldReturn){.position=start.position,.camera=field->camera.position,
      .previousMap=start.map,.savedMap=start.map};
  }
  field->player.speed = point(extra.speed);
  field->player.course = extra.course;
  field->player.flying = progress[0xbc]&1;
  field->player.stopped = progress[0xbc]&32;
  if(field->player.speed.x > 4 || field->player.speed.y > 4 ||
     field->camera.position.x/256 >= game->terrain.map.width ||
     field->camera.position.y/256 >= game->terrain.map.height) return false;
  if(extra.bubblesRolls > BUBBLES_SKIPS+1) return false;
  game->bubbles.rollsLeft = extra.bubblesRolls;
  game->scouter = (Scouter){0};
  if(progress[0xae]) {
    Scouter device = equip_scouter(progress[0xaf]);
    unsigned used = progress[0xae]-0x81;
    if(used >= device.remaining) return false;
    device.remaining -= used;
    game->scouter = device;
  }
  field->clock = (EncounterClock){extra.pressure,extra.countdown};
  field->surface = extra.surface;
  game->signalTimer = extra.signal;
  game->tick = get(extra.tick,4);
  game->frame = get(extra.frame,4);
  game->pose = extra.pose;
  if(extra.mapCycle > 32) return false;
  game->mapCycle = extra.mapCycle;
  if(game->mapCycle)
    fill_terrain_window(&game->mapWindow,&game->terrain.map,field->camera.position);
  if(extra.resumePhase) {
    if(extra.resumePhase > 32 || extra.hoverPhase || (field->player.flying && !field->player.stopped))
      return false;
    game->returnFromSave = true;
    game->returnFrame = SAVE_MAP_READY + extra.resumePhase-1;
    game->returnHeld = FACE_NONE;
  } else if(extra.hoverPhase) {
    if(extra.hoverPhase > 32 || !field->player.flying || !field->player.stopped) return false;
    game->returnFrame = MAP_RETURN_FRAMES + extra.hoverPhase-1;
    game->returnHeld = FACE_NONE;
  }
  if(field->player.flying || game->returnFromSave || game->mapCycle)
    animate_map_water(&game->background,start.map,field_art_frame(game));
  for(unsigned i = 0; i < WALKER_SLOTS; i++) {
    const uint8_t *p = extra.walkers[i];
    WorldObject *walker = &game->objects.walkers[i];
    walker->position = point(p);
    walker->kind = p[4];
    walker->occupied = p[5];
    game->objects.walkerFrames[i] = p[6];
    game->objects.fixedWalkers[i] = p[7];
  }
  for(unsigned i = 0; i < WORLD_SLOTS; i++)
    game->objects.objects[i].occupied = extra.occupied[i];
  game->boulder = (CaveBoulder){extra.boulder[0],get(extra.boulder+1,2),extra.boulder[3],
                                extra.boulder[4],extra.boulder[5]};
  return true;
}

static bool validate_record(const SaveRecord *record, Hero *heroes) {
  /* Assets borrow pointers within their own FieldGame. Validate in
   * isolation and reconstruct in place once the player accepts. */
  static FieldGame trial;
  static FieldScreen preview;
  if(!restore(&trial,record) || !render_field_game(&trial,preview)) return false;
  if(heroes) memcpy(heroes,trial.battle.party.heroes,ALLY_SLOTS*sizeof *heroes);
  return true;
}

bool load_field(FieldGame *game, const Battery *battery, unsigned slot) {
  SaveRecord record;
  SaveStatus status = read_save(battery,slot,&record);
  if(!game || (status != SAVE_PRIMARY && status != SAVE_BACKUP)) return false;
  return validate_record(&record,NULL) && restore(game,&record);
}

/* Keep the records shown on screen stable even if another tab saves. */
void open_load_menu(FieldGame *game, const Battery *battery) {
  if(game->opening != TITLE_SCREEN || game->loadMenu.active) return;
  memset(&game->loadMenu,0,sizeof game->loadMenu);
  game->loadMenu.active = true;
  /* The M shortcut opens the list immediately. */
  game->loadMenu.age = SLOT_INPUT_START;
  game->loadMenu.arrow = 0x2927;
  game->loadMenu.held = FACE_NONE;
  for(unsigned i = 0; i < SAVE_SLOTS; i++) {
    SaveRecord *record = &game->loadMenu.records[i];
    SaveStatus status = read_save(battery,i,record);
    if((status == SAVE_PRIMARY || status == SAVE_BACKUP) &&
       !validate_record(record,game->loadMenu.heroes[i])) status = SAVE_DAMAGED;
    game->loadMenu.status[i] = status;
  }
}

static void return_to_slots(LoadMenu *menu) {
  menu->confirming = false;
  menu->delay = 0;
  menu->cursor = menu->slot;
  menu->arrow = 0x2927;
}

/* $01:D206 sends the cursor to the screen every eighth tick.
 * Direction changes are accepted between uploads. */
static void show_load_cursor(LoadMenu *menu, unsigned selection) {
  if(menu->age%8) return;
  menu->cursor = selection;
  menu->arrow = 0x2927+(((menu->age-SLOT_FADE_START)/8)&1);
}

/* $03:E933 restores a stopped hover on aerial saves. The quick-load
 * shortcut keeps the saved motion exactly, including an active flight. */
static bool resume_slot(FieldGame *game) {
  SaveRecord record = game->loadMenu.records[game->loadMenu.slot];
  if(!restore(game,&record)) return false;
  PlayerMotion *player = &game->field.player;
  player->facing = FACE_DOWN;
  if(player->flying) {
    player->stopped = true;
    player->course = FACE_NONE;
    unsigned speed = record.progress[0xbc]&64 ? 4 : 2;
    player->speed = (WorldPoint){speed,speed};
  }
  /* The title reload takes 79 black frames before the first scanline
   * of the map fade. Reuse the battle return's map animation. */
  game->mapCycle = 0;
  game->returnFrame = MAP_RELOAD_FRAMES-SAVE_MAP_BLACK+1;
  game->returnFromSave = true;
  game->returnHeld = FACE_NONE;
  return true;
}

/* $03:E8BA selects a record. $03:E90F confirms from the party grid. */
bool step_load_menu(FieldGame *game, FieldControls key) {
  LoadMenu *menu = &game->loadMenu;
  if(menu->fadeOut) {
    if(++menu->fadeOut == SAVE_EXIT_FRAMES) return resume_slot(game);
    return true;
  }
  bool moved = key.direction != menu->held;
  menu->held = key.direction;
  menu->age++;
  if(key.leave || key.menu) {
    if(menu->confirming && !key.menu) return_to_slots(menu);
    else {
      menu->active = false;
      menu->delay = 0;
      game->openingTick = 0;
    }
    return true;
  }
  if(menu->age < SLOT_INPUT_START) return true;
  if(menu->delay) {
    menu->delay--;
    unsigned elapsed = LOAD_QUESTION-menu->delay;
    if(elapsed == 1) show_load_cursor(menu,menu->slot);
    /* The frame counter pauses while the cartridge reloads the layers. */
    if(elapsed >= 34 && elapsed < PARTY_FADE_START-1) menu->age--;
    if(elapsed == PARTY_FADE_START) menu->arrow = 0;
    return true;
  }
  show_load_cursor(menu,menu->confirming ? menu->decline : menu->slot);
  if(moved && (key.direction == FACE_UP || key.direction == FACE_DOWN)) {
    if(menu->confirming) menu->decline = !menu->decline;
    else menu->slot = (menu->slot+(key.direction == FACE_UP ? SAVE_SLOTS-1 : 1))%SAVE_SLOTS;
    game->soundCue = CUE_MOVE;
    return true;
  }
  if(!key.interact) return true;
  SaveStatus status = menu->status[menu->slot];
  if(status != SAVE_PRIMARY && status != SAVE_BACKUP) return true;
  game->soundCue = CUE_CONFIRM;
  if(!menu->confirming) {
    menu->confirming = true;
    menu->delay = LOAD_QUESTION;
    menu->decline = false;
  } else if(menu->decline) {
    return_to_slots(menu);
  } else {
    menu->fadeOut = 1;
  }
  return true;
}
