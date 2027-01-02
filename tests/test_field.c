#include "engine/roster.h"
#include "engine/growth.h"
#include "engine/ending.h"
#include "field_game.h"
#include "rom.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(expr) do { if(!(expr)) { fprintf(stderr, "line %d: %s\n", __LINE__, #expr); exit(1); } } while(0)

static void check_card(BattleCard actual, BattleCard expected) {
  CHECK(actual.attack == expected.attack && actual.defense == expected.defense &&
        actual.suit == expected.suit);
}

/* Snapshots of the portable renderer. The CPU tests independently verify
 * the pose, window and sprite data used to assemble these frames. */
static void check_screen(const FieldGame *game, const char *expected) {
  static FieldScreen screen;
  char digest[65];
  CHECK(render_field_game(game, screen));
  dbz_sha256(&screen[0][0][0], sizeof screen, digest);
  CHECK(!strcmp(digest, expected));
}

static void reload_outdoors(FieldGame *game) {
  static FieldScreen before, after;
  Battery battery = {0}, again = {0};
  CHECK(render_field_game(game,before));
  CHECK(save_field(game,&battery,1));
  CHECK(start_field_game(game));
  CHECK(load_field(game,&battery,1));
  CHECK(render_field_game(game,after));
  CHECK(!memcmp(before,after,sizeof before));
  CHECK(save_field(game,&again,1));
  CHECK(!memcmp(&battery,&again,sizeof battery));
}

static void test_title_choice(void) {
  static FieldGame game;
  Battery battery = {0};
  FieldControls ok = {.direction=FACE_NONE,.interact=true}, idle = {.direction=FACE_NONE};
  CHECK(start_field_game(&game) && save_field(&game,&battery,2));
  CHECK(start_title(&game) && step_field_game(&game,ok));
  CHECK(offer_continue(&game,&battery) && !game.titleMenu.active);
  for(unsigned i = 0; i < 146; i++) CHECK(step_field_game(&game,idle));
  CHECK(offer_continue(&game,&battery) && game.titleMenu.active);
  for(unsigned i = 0; i < 16; i++) CHECK(step_field_game(&game,ok) && game.titleMenu.active);
  CHECK(step_field_game(&game,(FieldControls){.direction=FACE_LEFT}) && game.titleMenu.resume);
  CHECK(step_field_game(&game,(FieldControls){.leave=true}) && !game.titleMenu.active);
  CHECK(game.opening == TITLE_SCREEN && offer_continue(&game,&battery));
  CHECK(!game.titleMenu.resume);
  for(unsigned i = 0; i < 520; i++) CHECK(step_field_game(&game,idle));
  CHECK(step_field_game(&game,ok) && game.opening == RADITZ_ARRIVES);
}

static void test_load_menu(void) {
  static FieldGame game;
  static FieldScreen screen;
  Battery battery = {0};
  FieldControls ok = {.direction=FACE_NONE,.interact=true};
  FieldControls back = {.direction=FACE_NONE,.leave=true}, up = {.direction=FACE_UP};
  CHECK(start_field_game(&game));
  game.balance = 381;
  game.battle.party.heroes[0].hp = 17;
  CHECK(save_field(&game,&battery,2));
  CHECK(save_field(&game,&battery,1));
  SaveRecord bad;
  CHECK(read_save(&battery,1,&bad) == SAVE_PRIMARY);
  bad.progress[0xa0] = 255;
  CHECK(write_save(&battery,1,&bad));
  CHECK(start_title(&game) && step_field_game(&game,ok));
  CHECK(game.opening == TITLE_SCREEN);
  open_load_menu(&game,&battery);
  CHECK(game.loadMenu.status[0] == SAVE_ABSENT && game.loadMenu.status[1] == SAVE_DAMAGED);
  CHECK(game.loadMenu.status[2] == SAVE_PRIMARY && game.loadMenu.heroes[2][0].hp == 17);
  CHECK(render_field_game(&game,screen));
  CHECK(step_field_game(&game,ok) && !game.loadMenu.confirming);
  CHECK(step_field_game(&game,(FieldControls){.direction=FACE_DOWN}) && game.loadMenu.slot == 1);
  CHECK(step_field_game(&game,ok) && !game.loadMenu.confirming);
  CHECK(step_field_game(&game,back) && !game.loadMenu.active && game.opening == TITLE_SCREEN);
  battery.bytes[0xb00] ^= 1;
  open_load_menu(&game,&battery);
  CHECK(game.loadMenu.status[2] == SAVE_BACKUP);
  CHECK(step_field_game(&game,up) && game.loadMenu.slot == 2);
  CHECK(step_field_game(&game,up) && game.loadMenu.slot == 2);
  CHECK(game.loadMenu.cursor == 0);
  for(unsigned i = 0; i < 6; i++) CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE}));
  CHECK(game.loadMenu.cursor == 2);
  check_screen(&game,"130387a982b00d14a9b9f94d382548a6be63d011f1c2839abda36cca2fb0ee25");
  CHECK(step_field_game(&game,ok) && game.loadMenu.confirming);
  CHECK(render_field_game(&game,screen));
  for(unsigned i = 0; i < LOAD_QUESTION; i++) {
    CHECK(game.loadMenu.delay == LOAD_QUESTION-i);
    CHECK(step_field_game(&game,ok) && game.loadMenu.confirming);
  }
  CHECK(!game.loadMenu.delay);
  for(unsigned i = 0; i < 8; i++) CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE}));
  CHECK(game.loadMenu.arrow != 0);
  check_screen(&game,"adfef0690ca1384622c75d1dd77deb4b475782c1e282baa9710542e8e376a50b");
  CHECK(step_field_game(&game,up) && game.loadMenu.decline);
  CHECK(step_field_game(&game,ok) && !game.loadMenu.confirming && game.loadMenu.slot == 2);
  CHECK(step_field_game(&game,ok) && !game.loadMenu.decline);
  for(unsigned i = 0; i < LOAD_QUESTION; i++) CHECK(step_field_game(&game,ok));
  memset(&battery,0,sizeof battery);
  CHECK(step_field_game(&game,ok) && game.loadMenu.fadeOut);
  for(unsigned i = 1; i < SAVE_EXIT_FRAMES; i++) CHECK(step_field_game(&game,ok));
  CHECK(game.opening == PLAYING && !game.loadMenu.active);
  CHECK(!save_field(&game,&battery,0));
  CHECK(game.returnFromSave && render_field_game(&game,screen));
  for(unsigned i = 0; i < SAVE_MAP_BLACK+31; i++) CHECK(step_field_game(&game,ok));
  CHECK(game.returnFrame == SAVE_MAP_READY && save_field(&game,&battery,0));
  reload_outdoors(&game);
  CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE,.menu=true}));
  CHECK(game.fieldMenu && !game.returnFrame && !game.returnFromSave);
  CHECK(game.balance == 381 && game.battle.party.heroes[0].hp == 17);
}

static void test_field_saves(void) {
  static FieldGame game;
  Battery battery = {0};
  CHECK(start_field_game(&game));
  CHECK(!load_field(&game,&battery,0));
  CHECK(!save_field(&game,&battery,SAVE_SLOTS));
  /* A new card may not have been through the field menu yet. Changing
   * its permissions must not reset Porunga's spent wishes. */
  game.inventory = (SupportInventory){.count=2,
    .cards={{CARD_PORUNGA,0},{CARD_DRAGON_RADAR,0}},.wishes={0x60,0}};
  for(unsigned slot = 0; slot < SAVE_SLOTS; slot++) {
    game.balance = 111*slot+8;
    game.battle.party.heroes[0].hp = 20+slot;
    game.battle.party.hand.cards[slot] = (BattleCard){8,8,7};
    CHECK(save_field(&game,&battery,slot));
  }
  for(unsigned slot = 0; slot < SAVE_SLOTS; slot++) {
    CHECK(load_field(&game,&battery,slot));
    CHECK(game.balance == 111*slot+8 && game.battle.party.heroes[0].hp == 20+slot);
    CHECK(game.battle.party.hand.cards[slot].suit == 7);
    CHECK(game.inventory.count == 2 && game.inventory.wishes[0] == 0x60);
    CHECK(game.inventory.cards[0].attributes == (CARD_BATTLE|CARD_HAND_TARGET|CARD_GROUP|CARD_LOCKED));
    CHECK(game.inventory.cards[1].attributes == (CARD_FIELD|CARD_PROTECTED));
  }
  game.inventory.cards[1].type = SUPPORT_TYPES;
  CHECK(!save_field(&game,&battery,0));
  battery.bytes[0x100] ^= 1;
  CHECK(load_field(&game,&battery,0) && game.balance == 8);
  battery.bytes[0x1100] ^= 1;
  CHECK(!load_field(&game,&battery,0));
  SaveRecord bad;
  CHECK(read_save(&battery,1,&bad) == SAVE_PRIMARY);
  bad.progress[0xa0] = 255;
  CHECK(write_save(&battery,1,&bad));
  CHECK(!load_field(&game,&battery,1) && game.balance == 8);
  CHECK(start_field_battle(&game,0));
  CHECK(!save_field(&game,&battery,2));
  CHECK(load_field(&game,&battery,2) && game.battle.encounter.phase == NO_BATTLE);
}

static void visit_trainer(FieldGame *game, unsigned credits) {
  CHECK(start_field_game(game));
  Arrival door;
  CHECK(building_return(&door, 8));
  game->balance = credits;
  game->field.player.position = door.position;
  game->field.player.facing = FACE_UP;
  FieldControls confirm = {.direction=FACE_NONE,.interact=true};
  CHECK(step_field_game(game, confirm) && game->building == 8);
  CHECK(game->objects.walkers[0].id == 15);
  for(unsigned i = 0; i < 64; i++)
    CHECK(step_field_game(game, (FieldControls){.direction=FACE_UP}));
  CHECK(game->field.player.position.y == 115);
  /* Fix the input timing sample for the two consecutive wins below. */
  game->battle.rng = (RandomStreams){0};
  advance_wait(&game->battle.rng);
  CHECK(step_field_game(game, confirm) && game->talk.cursor.script == 29);
  CHECK(step_field_game(game, confirm) && game->talk.prompt == TRAIN_OFFER);
  CHECK(step_field_game(game, confirm) && game->talk.prompt == TRAIN_MENU);
}

static void walk_to_training_floor(FieldGame *game, unsigned event) {
  CHECK(game->event.active && game->event.cursor.event == event && !game->talk.visible);
  WorldPoint start = game->field.player.position;
  unsigned duration = event == 75 ? 229 : 235;
  for(unsigned i = 0; i < duration; i++) {
    CHECK(game->battle.encounter.phase == NO_BATTLE && !game->talk.visible);
    CHECK(step_field_game(game,(FieldControls){.direction=FACE_NONE}));
  }
  CHECK(game->field.player.position.x == start.x && game->field.player.position.y == start.y+63);
  CHECK(game->training.travelMode == 16);
  if(event == 75) {
    CHECK(game->battle.encounter.phase == ENTER_COMMANDS);
    CHECK(game->battle.encounter.storyEscape == ESCAPE_GUARANTEED);
    CHECK(game->battle.encounter.opening == STANDARD_OPENING);
  } else CHECK(game->talk.visible && game->talk.prompt == TRAIN_EXERCISE);
}

static void test_field_training(void) {
  static FieldGame game;
  static FieldScreen screen;
  FieldControls confirm = {.direction=FACE_NONE,.interact=true};
  FieldControls down = {.direction=FACE_DOWN};
  FieldControls cancel = {.direction=FACE_NONE,.leave=true};
  visit_trainer(&game, 0);
  CHECK(step_field_game(&game, down) && step_field_game(&game, confirm));
  CHECK(step_field_game(&game, down) && game.talk.prompt == TRAIN_QUESTION);
  CHECK(step_field_game(&game, confirm) && game.talk.selection == 0);
  CHECK(step_field_game(&game, down) && game.talk.selection == 3);
  CHECK(step_field_game(&game, confirm) && game.talk.prompt == TRAIN_HERO);
  CHECK(step_field_game(&game, cancel) && game.talk.prompt == TRAIN_MENU);
  CHECK(!game.talk.selection && game.training.sessionsLeft == 10);
  CHECK(step_field_game(&game, cancel) && game.talk.cursor.script == 330);
  CHECK(step_field_game(&game, confirm) && !game.talk.visible);
  visit_trainer(&game, 19);
  for(unsigned i = 0; i < 5; i++) CHECK(step_field_game(&game, confirm));
  CHECK(!game.talk.visible && game.balance == 19 && game.training.sessionsLeft == 10);
  visit_trainer(&game, 40);
  for(unsigned i = 0; i < 4; i++) CHECK(step_field_game(&game, confirm));
  CHECK(game.talk.prompt == TRAIN_CONFIRM && render_field_game(&game, screen));
  CHECK(step_field_game(&game, confirm) && game.balance == 30);
  walk_to_training_floor(&game,75);
  for(unsigned match = 1; match <= 2; match++) {
    CHECK(game.training.trainingMatch == match && game.training.sessionsLeft == 9);
    for(unsigned i = 0; i < 100 && game.battle.encounter.phase != NO_BATTLE; i++) {
      bool autoFight = game.battle.encounter.phase == ENTER_COMMANDS;
      CHECK(step_field_game(&game, (FieldControls){.direction=FACE_NONE,
                                                 .autoFight=autoFight,.interact=!autoFight}));
    }
    CHECK(game.talk.visible && game.talk.cursor.script == 331);
    CHECK(step_field_game(&game, confirm) && game.talk.prompt == TRAIN_AGAIN);
    CHECK(render_field_game(&game, screen));
    if(match == 2) CHECK(step_field_game(&game, down));
    else CHECK(step_field_game(&game, (FieldControls){.direction=FACE_NONE}));
    CHECK(step_field_game(&game, confirm));
  }
  CHECK(step_field_game(&game, confirm) && !game.talk.visible);
  CHECK(!game.event.active && !game.training.travelMode && !game.event.cursor.awaitingBattle);
  CHECK(game.field.player.position.y == 178);
  CHECK(game.balance == 50 && game.training.trainingMatch == 0 && game.building == 8);
  CHECK(step_field_game(&game, cancel) && game.building == -1 && game.training.sessionsLeft == 9);

  visit_trainer(&game, 20);
  for(unsigned i = 0; i < 5; i++) CHECK(step_field_game(&game, confirm));
  CHECK(game.balance == 10 && game.training.trainingMatch == 1);
  walk_to_training_floor(&game,75);
  FieldControls idle = {.direction=FACE_NONE};
  CHECK(game.battle.arrival.training && game.battle.arrival.active);
  for(unsigned i = 0; i < 100; i++) CHECK(step_field_game(&game,idle));
  CHECK(step_field_game(&game,confirm));
  for(unsigned i = 0; i < 22; i++) CHECK(step_field_game(&game,idle));
  CHECK(game.battle.prompt.step == BATTLE_OPTIONS && game.battle.prompt.cursor == OPTION_FIGHT);
  CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE,.cards=true}));
  CHECK(game.bag.mode == BAG_CLOSED && game.battle.prompt.step == BATTLE_OPTIONS);
  CHECK(step_field_game(&game,down) && game.battle.prompt.cursor == OPTION_RUN);
  CHECK(step_field_game(&game,confirm));
  CHECK(game.battle.encounter.phase == PARTY_ESCAPED);
  for(unsigned i = 0; i < 40; i++) CHECK(step_field_game(&game,idle));
  CHECK(step_field_game(&game,confirm));
  for(unsigned i = 1; i <= 27; i++) {
    CHECK(game.balance == (i < 11 ? 10 : 0));
    CHECK(game.training.sessionsLeft == 9);
    CHECK(step_field_game(&game,idle));
  }
  CHECK(!game.training.trainingMatch && game.returnFromTraining);
  for(unsigned i = 0; i < 200; i++) CHECK(step_field_game(&game,idle));
  CHECK(game.building == 8 && game.training.sessionsLeft == 9);
  CHECK(game.field.player.position.y == 168 && game.field.player.facing == FACE_DOWN);
  CHECK(!game.event.active && !game.training.travelMode);
  game.training.sessionsLeft = 0;
  for(unsigned i = 0; i < 64; i++)
    CHECK(step_field_game(&game,(FieldControls){.direction=FACE_UP}));
  CHECK(step_field_game(&game, confirm) && game.talk.cursor.script == 334);
  CHECK(step_field_game(&game, confirm) && !game.talk.visible);

  for(unsigned trial = 0; trial < 3; trial++) {
    bool low = trial == 1, miss = trial == 2;
    visit_trainer(&game, 0);
    Hero *heroes = game.battle.party.heroes;
    if(low) heroes[1].ki = 0;
    unsigned maximum = heroes[1].maxKi, current = heroes[1].ki;
    CHECK(step_field_game(&game, down) && step_field_game(&game, confirm));
    CHECK(game.talk.prompt == TRAIN_QUESTION && render_field_game(&game, screen));
    CHECK(step_field_game(&game, confirm));
    CHECK(game.talk.prompt == TRAIN_HERO && render_field_game(&game, screen));
    CHECK(step_field_game(&game, (FieldControls){.direction=FACE_RIGHT}));
    CHECK(step_field_game(&game, confirm));
    walk_to_training_floor(&game,79);
    CHECK(heroes[0].type == 1 && !heroes[1].active);
    FieldControls wait = {.direction=FACE_NONE};
    for(unsigned i = 0; i < (low ? 1 : 5); i++) {
      CHECK(game.talk.kiPage == i && !game.talk.exercise.frames);
      for(unsigned j = 0; j < 112; j++) CHECK(step_field_game(&game,wait));
      CHECK(render_field_game(&game,screen));
      CHECK(step_field_game(&game,confirm) && step_field_game(&game,wait));
    }
    if(!low) {
      CHECK(game.talk.kiPage == KI_COUNTDOWN);
      for(unsigned i = 0; i < 13; i++) CHECK(step_field_game(&game,wait));
      CHECK(game.talk.kiPage == KI_CHARGE);
      unsigned uploads = 0;
      for(unsigned i = 0; i < KI_EXERCISE_FRAMES; i++) {
        CHECK(step_field_game(&game, (FieldControls){.direction=FACE_NONE,.interact=!miss && i%12==0,
                                                   .autoFight=!miss && i%12==6}));
        if(game.talk.kiLoading) {
          uploads++;
          CHECK(step_field_game(&game,confirm) && game.talk.exercise.frames == i+1);
        }
      }
      CHECK(uploads == (miss ? 0 : 4));
      CHECK(game.talk.exercise.stage == (miss ? KI_MISSED : KI_GAINED));
      CHECK(game.talk.exercise.presses == (miss ? 0 : 50));
      CHECK(game.talk.exercise.aura == (miss ? 0 : 4));
      CHECK(game.talk.kiPage == KI_BURST);
      for(unsigned i = 0; i < (miss ? 191 : 211); i++) {
        CHECK(game.talk.kiPage == (i < 125 ? KI_BURST : KI_IMPACT));
        if(i == 40 || i == 150 || i == 190) CHECK(render_field_game(&game,screen));
        CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE}));
      }
      CHECK(game.talk.kiPage == KI_RESULT && render_field_game(&game,screen));
      CHECK(step_field_game(&game,confirm) && game.talk.kiPage == KI_RESULT);
      CHECK(game.talk.kiFast == 2);
      for(unsigned i = 0; i < 30; i++) CHECK(step_field_game(&game,wait));
      CHECK(step_field_game(&game,confirm));
      for(unsigned i = 0; i < (miss ? 2 : 1); i++) CHECK(step_field_game(&game,wait));
      CHECK(game.talk.kiPage == KI_COST && render_field_game(&game,screen));
      for(unsigned i = 0; i < 50; i++) CHECK(step_field_game(&game,wait));
      CHECK(render_field_game(&game,screen) && step_field_game(&game,confirm));
      for(unsigned i = 0; i < (miss ? 2 : 1); i++) CHECK(step_field_game(&game,wait));
    } else CHECK(game.talk.exercise.stage == KI_TOO_LOW);
    CHECK(game.talk.kiPage == KI_FADE);
    for(unsigned i = 0; i < 23; i++) CHECK(step_field_game(&game,wait));
    CHECK(render_field_game(&game,screen));
    static const FieldScreen black;
    CHECK(!memcmp(black,screen,sizeof screen));
    CHECK(step_field_game(&game,wait) && !game.talk.visible);
    CHECK(!game.event.active && !game.training.travelMode && !game.training.trainingAccess);
    CHECK(heroes[0].type == 0 && heroes[1].type == 1 && game.training.sessionsLeft == 9+low);
    CHECK(heroes[1].maxKi == maximum+(low || miss ? 0 : 5));
    CHECK(heroes[1].ki == current-(low ? 0 : miss ? maximum/10 : maximum/2));
    CHECK(game.returnFromTraining && game.field.player.position.y == 168);
    FieldControls up = {.direction=FACE_UP};
    for(unsigned i = 2; i <= 182; i++) {
      CHECK(step_field_game(&game,i == 50 ? cancel : up));
      CHECK(game.building == 8 && game.returnFromTraining);
      CHECK(game.field.player.position.y == 168);
    }
    CHECK(step_field_game(&game,up) && !game.returnFromTraining);
    CHECK(game.field.player.position.y == 167);
  }

  /* Earth trainer, Rev 1. Compare the playfield above the text box
   * after the camera stops, including the slowest burst's pauses. */
  static const struct { unsigned presses, tick; const char *hash; } impacts[] = {
    { 0,72,"e6b3202e2fb92957629a4372dea3501d44d10bf9298fa20409717b16c87a3e46"},
    { 9,72,"e49ab5cd10de26a7a907034102a762d41204463b8b2ab3ea7542d46636dbc5cb"},
    {21,71,"9caf7b5cbd3fafec2dbafdf01c0e72b2825608253a7535bc4c1d8eb083d5c4d8"},
    {35,66,"b27550b7f34a3571d89b046d3dfe6b9180c9c3568125d92a4bc6c7adae46c536"},
    {49,67,"ee297582618fc6081e3355b2c848a9fe43e2dc954ab62ac1ce66e8c19ca93056"},
  };
  for(unsigned i = 0; i < sizeof impacts/sizeof *impacts; i++) {
    char digest[65];
    CHECK(draw_ki_impact(screen,&game.pursuit.tiles,&game.battle.landing,EARTH_PLAIN_STAGE,
                         F_GOKU,ki_tier(impacts[i].presses),impacts[i].tick));
    dbz_sha256(&screen[0][0][0],168*sizeof screen[0],digest);
    CHECK(!strcmp(digest,impacts[i].hash));
  }
}

/* Route tests issue one action per settled page. The ROM comparison
 * in test_title_rom.c exercises every intermediate screen. */
static bool shop_action(FieldGame *game, FieldControls key) {
  if(!step_field_game(game,key)) return false;
  for(unsigned i = 0; i < 400; i++) {
    ConversationView *talk = &game->talk;
    if(!talk->visible || talk->service != CARD_SHOP ||
       (talk->merchant.ready && !talk->merchant.repeatDelay &&
        !talk->merchant.emptyDelay && !talk->merchant.closing)) return true;
    if(!step_field_game(game,(FieldControls){.direction=FACE_NONE})) return false;
  }
  return false;
}

static void visit_card_shop(FieldGame *game, unsigned credits) {
  CHECK(start_field_game(game));
  Arrival door;
  CHECK(building_return(&door, 7));
  game->balance = credits;
  game->field.player.position = door.position;
  game->field.player.facing = FACE_UP;
  FieldControls confirm = {.direction=FACE_NONE,.interact=true};
  CHECK(step_field_game(game, confirm) && game->building == 7);
  for(unsigned i = 0; i < 64; i++)
    CHECK(step_field_game(game, (FieldControls){.direction=FACE_UP}));
  CHECK(shop_action(game, confirm) && game->talk.prompt == SHOP_TRADE);
  CHECK(game->talk.cursor.script == 27 && game->shop.stock.count == 10);
}

static void visit_trader(FieldGame *game, unsigned building) {
  Arrival door;
  CHECK(building_return(&door,building));
  door.facing = FACE_UP;
  game->building = -1;
  CHECK(select_field_appearance(&game->look,door.map,-1,NULL,false));
  CHECK(load_saved_map(game,door));
  CHECK(step_field_game(game,(FieldControls){.direction=FACE_NONE,.interact=true}));
  CHECK(game->building == (int)building);
  for(unsigned tick = 0; tick < 70; tick++)
    CHECK(step_field_game(game,(FieldControls){.direction=FACE_UP}));
  if(building == 62) {
    /* Approach from the left side of the table. */
    for(unsigned i = 0; i < 50; i++) CHECK(step_field_game(game,(FieldControls){.direction=FACE_LEFT}));
    for(unsigned i = 0; i < 35; i++) CHECK(step_field_game(game,(FieldControls){.direction=FACE_UP}));
    for(unsigned i = 0; i < 46; i++) CHECK(step_field_game(game,(FieldControls){.direction=FACE_RIGHT}));
  }
}

static void speak_to_trader(FieldGame *game, unsigned script) {
  static FieldScreen screen;
  FieldControls confirm = {.direction=FACE_NONE,.interact=true};
  CHECK(step_field_game(game,confirm));
  bool seen = false;
  for(unsigned tick = 0; tick < 160 && (game->talk.visible || game->event.active); tick++) {
    if(game->talk.visible) {
      if(!seen) CHECK(game->talk.cursor.script == script);
      seen = true;
      CHECK(render_field_game(game,screen));
    }
    CHECK(step_field_game(game,(FieldControls){.direction=FACE_NONE,.interact=game->talk.visible}));
  }
  CHECK(seen && !game->talk.visible && !game->event.active);
}

static void test_medical_machine(void) {
  static FieldGame game;
  static FieldScreen screen;
  FieldControls up = {.direction=FACE_UP}, down = {.direction=FACE_DOWN};
  FieldControls yes = {.direction=FACE_NONE,.interact=true}, idle = {.direction=FACE_NONE};
  unsigned rooms = 0;
  for(unsigned b = 0; b < BUILDING_COUNT; b++) {
    if(scenery_records[b].kind != 12) continue;
    CHECK(start_field_game(&game));
    Arrival door;
    CHECK(building_return(&door,b));
    if(door.map == 16) game.flags[3] |= 128;
    door.facing = FACE_UP;
    CHECK(select_field_appearance(&game.look,door.map,-1,NULL,false));
    CHECK(load_saved_map(&game,door));
    /* Map 16 never places building 116 in its scenery list. */
    if(b == 116) {
      for(unsigned i = 0; i < WORLD_SLOTS; i++)
        CHECK(!game.objects.objects[i].occupied || game.objects.objects[i].id != b);
      continue;
    }
    CHECK(step_field_game(&game,yes) && game.building == (int)b);
    Hero *party = game.battle.party.heroes;
    party[0].hp = 1;
    party[0].ki = 0;
    party[1].hp = 0;
    party[1].ki = 0;
    for(unsigned i = 0; i < 80 && !game.talk.visible; i++) CHECK(step_field_game(&game,up));
    CHECK(game.event.active && game.event.cursor.event == 27);
    CHECK(game.talk.prompt == MEDICAL_OFFER && game.talk.cursor.script == 212);
    CHECK(render_field_game(&game,screen));
    CHECK(step_field_game(&game,up) && game.talk.cursor.choice.row == 0);
    CHECK(step_field_game(&game,down) && game.talk.cursor.choice.row == 1);
    CHECK(render_field_game(&game,screen));
    CHECK(step_field_game(&game,yes));
    CHECK(!game.talk.visible && !game.event.active && game.field.player.facing == FACE_DOWN);
    CHECK(party[0].hp == 1 && party[0].ki == 0);
    CHECK(step_field_game(&game,idle) && !game.event.active);
    for(unsigned i = 0; i < 8 && !game.talk.visible; i++) CHECK(step_field_game(&game,up));
    CHECK(game.talk.prompt == MEDICAL_OFFER && game.talk.cursor.choice.row == 0);
    CHECK(step_field_game(&game,yes) && game.event.active && !game.talk.visible);
    unsigned motor = 0, stopped = 0, heights = 0, before = 0, after = 0;
    for(unsigned tick = 0; tick < 440 && game.event.active; tick++) {
      CHECK(step_field_game(&game,idle));
      if(game.soundCue == CUE_MACHINE) motor++;
      if(game.soundCue == CUE_END_MACHINE) stopped++;
      if(!game.event.usingMachine) continue;
      unsigned y = game.objects.objects[0].position.y;
      if(game.event.machine.phase == LOWER_PLATFORM) CHECK(y == 48+heights++);
      if(game.event.machine.phase == WAIT_BEFORE_HEAL) {
        CHECK(party[0].hp == 1 && y == 88);
        before++;
      }
      if(game.event.machine.phase == WAIT_AFTER_HEAL) {
        CHECK(party[0].hp == party[0].maxHp && party[0].ki == party[0].maxKi);
        after++;
      }
      if(!rooms) CHECK(render_field_game(&game,screen));
    }
    CHECK(motor == 1 && stopped == 1);
    CHECK(!game.event.active && heights == 40 && before == 65 && after == 65);
    CHECK(game.field.player.position.x == 128 && game.field.player.position.y == 168);
    CHECK(!party[1].hp && !party[1].ki && game.objects.objects[0].position.y == 48);
    for(unsigned tick = 0; tick < 30 && game.building >= 0; tick++)
      CHECK(step_field_game(&game,down));
    CHECK(game.building == -1 && game.objects.map == door.map);
    rooms++;
  }
  CHECK(rooms == 31);
}

static void test_resident_trades(void) {
  static FieldGame game;
  CHECK(start_field_game(&game));
  visit_trader(&game,15);
  speak_to_trader(&game,38);
  visit_trader(&game,30);
  speak_to_trader(&game,178);
  visit_trader(&game,15);
  speak_to_trader(&game,37);
  game.inventory = (SupportInventory){.count=2,.cards={{CARD_STORY_LAUNCH,0},{CARD_TURTLE,0}}};
  speak_to_trader(&game,37);
  game.inventory.cards[game.inventory.count++].type = CARD_LAUNCH;
  speak_to_trader(&game,39);
  CHECK(game.inventory.count == 3 && game.inventory.cards[0].type == CARD_STORY_LAUNCH);
  CHECK(game.inventory.cards[1].type == CARD_TURTLE && game.inventory.cards[2].type == CARD_STORY_FROG);
  visit_trader(&game,30);
  speak_to_trader(&game,180);
  CHECK(game.inventory.count == 3 && game.inventory.cards[2].type == CARD_YAJIROBE);
  speak_to_trader(&game,181);
  CHECK(game.inventory.count == 3);

  CHECK(start_field_game(&game));
  visit_trader(&game,62);
  speak_to_trader(&game,284);
  game.inventory = (SupportInventory){.count=2,.cards={{CARD_SCOUTER_B,0},{CARD_TURTLE,0}}};
  speak_to_trader(&game,283);
  CHECK(game.inventory.count == 2 && game.inventory.cards[0].type == CARD_SCOUTER_B);
  game.inventory.count = SUPPORT_CAPACITY;
  game.inventory.cards[SUPPORT_CAPACITY-1].type = CARD_SCOUTER_A;
  speak_to_trader(&game,358);
  CHECK(game.inventory.count == SUPPORT_CAPACITY && game.inventory.cards[0].type == CARD_TURTLE);
  CHECK(game.inventory.cards[SUPPORT_CAPACITY-2].type == CARD_FROG);
  CHECK(game.inventory.cards[SUPPORT_CAPACITY-1].type == CARD_PICCOLO);
  CHECK(!game.objects.walkers[0].occupied);
  CHECK((game.flags[2] & 0x38) == 0x38);
}

static void test_counters(void) {
  static FieldGame game;
  static FieldScreen screen;
  FieldControls yes = {.direction=FACE_NONE,.interact=true};
  FieldControls down = {.direction=FACE_DOWN};
  unsigned shops = 0, trainers = 0, healers = 0;
  for(unsigned b = 0; b < BUILDING_COUNT; b++) {
    CardShop stock;
    bool shop = load_card_shop(&stock,b);
    FieldObjects residents;
    uint8_t flags[STORY_BYTES] = {1};
    CHECK(load_room_objects(&residents,b,flags));
    if(!residents.walkers[0].occupied) continue;
    unsigned speaker = residents.walkers[0].id;
    bool trainer = speaker == 15 || speaker == 26 || speaker == 30;
    bool healer = speaker == 3 || speaker == 23 || (speaker >= 33 && speaker <= 35);
    if(!shop && !trainer && !healer) continue;
    CHECK(start_field_game(&game));
    game.flags[0] = 1;
    game.balance = 400;
    game.training.sessionsLeft = 4;
    Arrival room;
    CHECK(building_arrival(&room,b,FACE_UP,false));
    CHECK(load_arrival(&game.terrain,&game.field,&game.exits,room,0));
    CHECK(load_room_art(&game.background,room.map));
    game.building = b;
    game.objects = residents;
    CHECK(select_field_appearance(&game.look,room.map,b,NULL,false));
    CHECK(load_field_sprites(&game.sprites,game.look));
    if(room.map == 54) game.field.player.position = (WorldPoint){128,112};
    else for(unsigned tick = 0; tick < 70; tick++)
      CHECK(step_field_game(&game,(FieldControls){.direction=FACE_UP}));
    CHECK(step_field_game(&game,yes) && game.talk.visible);
    if(b == 9) {
      for(unsigned i = 0; i < 8 && game.talk.more; i++) CHECK(step_field_game(&game,yes));
      CHECK(game.talk.prompt == CHOOSE_COUNTER_SERVICE && render_field_game(&game,screen));
      static FieldGame counter;
      counter = game;
      CHECK(step_field_game(&game,yes) && game.talk.cursor.script == 28);
      CHECK(game.talk.service == NO_SERVICE && game.talk.visible);
      game = counter;
      CHECK(step_field_game(&game,down) && step_field_game(&game,yes));
    }
    if(shop) {
      CHECK(shop_action(&game,(FieldControls){.direction=FACE_NONE}));
      CHECK(game.talk.prompt == SHOP_TRADE && game.talk.cursor.script == 27);
      CHECK(shop_action(&game,yes) && game.talk.prompt == SHOP_LIST);
      CHECK(game.shop.stock.count == stock.stock.count && render_field_game(&game,screen));
      CHECK(shop_action(&game,yes) && shop_action(&game,yes));
      unsigned type = stock.stock.cards[0].type;
      CHECK(game.inventory.count == 1 && game.inventory.cards[0].type == type);
      CHECK(game.balance == 400-stock.price[type]);
      shops++;
    } else if(trainer) {
      CHECK(game.talk.cursor.script == 29 && step_field_game(&game,yes));
      CHECK(game.talk.prompt == TRAIN_OFFER && step_field_game(&game,yes));
      CHECK(game.talk.prompt == TRAIN_MENU && render_field_game(&game,screen));
      for(unsigned i = 0; i < 5; i++) CHECK(step_field_game(&game,yes));
      CHECK(game.training.trainingMatch == 1 && game.training.sessionsLeft == 3);
      walk_to_training_floor(&game,75);
      trainers++;
    } else {
      CHECK(game.talk.cursor.script == (speaker == 3 ? 28 : speaker == 23 ? 40 : 44));
      Hero *leader = game.battle.party.heroes;
      leader->hp = 1;
      leader->ki = 0;
      for(unsigned i = 0; i < 6 && !game.talk.fadeFrame; i++) CHECK(step_field_game(&game,yes));
      CHECK(game.talk.fadeFrame && leader->hp == leader->maxHp && leader->ki == leader->maxKi);
      CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE,.leave=true}));
      CHECK(!game.talk.fadeFrame && game.talk.visible);
      CHECK(step_field_game(&game,yes) && !game.talk.visible);
      healers++;
    }
  }
  CHECK(shops == MERCHANT_COUNT && trainers == 18 && healers == 9);
}

/* Tapping while the merchant describes the stock must never spend
 * credits, even when the full text fits in just a few frames. */
static void test_shop_speed(void) {
  static FieldGame game;
  FieldControls confirm = {.direction=FACE_NONE,.interact=true};
  FieldControls idle = {.direction=FACE_NONE};
  unsigned previous = 0;
  for(unsigned speed = 0; speed <= 4; speed++) {
    unsigned normal = 0;
    for(unsigned fast = 0; fast < 2; fast++) {
      visit_card_shop(&game,40);
      game.messageSpeed = speed;
      CHECK(step_field_game(&game,confirm) && game.talk.prompt == SHOP_LIST);
      unsigned age = 0;
      while(!game.talk.merchant.ready) {
        CHECK(++age < 160);
        CHECK(step_field_game(&game,fast && age == 15 ? confirm : idle));
        CHECK(game.balance == 40 && !game.inventory.count);
      }
      CHECK(game.talk.prompt == SHOP_LIST && game.talk.cardSlot == 0);
      if(!fast) {
        CHECK(age >= previous);
        previous = normal = age;
      } else {
        CHECK(age <= normal);
        if(speed >= 2) CHECK(age < normal);
      }
      CHECK(step_field_game(&game,confirm) && game.inventory.count == 1 && game.balance == 30);
    }
  }
}

static void test_repeat_sale(void) {
  static FieldGame game;
  static FieldScreen screen;
  FieldControls confirm = {.direction=FACE_NONE,.interact=true};
  FieldControls down = {.direction=FACE_DOWN}, idle = {.direction=FACE_NONE};
  visit_card_shop(&game,40);
  game.inventory.count = 7;
  for(unsigned i = 0; i < game.inventory.count; i++)
    game.inventory.cards[i] = (SupportCard){i,support_attributes[i]};
  CHECK(shop_action(&game,down) && shop_action(&game,confirm));
  for(unsigned row = 0; row < 3; row++)
    CHECK(shop_action(&game,down) && shop_action(&game,idle));
  CHECK(game.talk.cardSlot == 6 && game.talk.selling);
  CHECK(shop_action(&game,down) && game.soundCue == CUE_MOVE && game.talk.cardSlot == 6);
  CHECK(shop_action(&game,confirm) && game.talk.prompt == SHOP_MORE);
  CHECK(game.inventory.count == 6 && game.balance == 40+support_prices[CARD_GRAND_ELDER]);
  CHECK(shop_action(&game,confirm) && game.talk.prompt == SHOP_LIST);
  CHECK(game.talk.cardSlot == 5 && render_field_game(&game,screen));
  CHECK(shop_action(&game,confirm) && game.inventory.count == 5);
  CHECK(game.balance == 40+support_prices[CARD_GRAND_ELDER]+support_prices[CARD_KING_KAI]);
}

static void test_field_shop(void) {
  static FieldGame game;
  static FieldScreen screen;
  FieldControls confirm = {.direction=FACE_NONE,.interact=true};
  FieldControls down = {.direction=FACE_DOWN}, idle = {.direction=FACE_NONE};
  FieldControls cancel = {.direction=FACE_NONE,.leave=true};
  visit_card_shop(&game, 40);
  CHECK(render_field_game(&game, screen));
  CHECK(shop_action(&game, confirm) && game.talk.prompt == SHOP_LIST);
  for(unsigned i = 0; i < 3; i++) {
    CHECK(shop_action(&game, down) && shop_action(&game, down));
    CHECK(shop_action(&game, idle));
  }
  CHECK(game.talk.cardSlot == 6 && render_field_game(&game, screen));
  CHECK(shop_action(&game, cancel) && game.talk.prompt == SHOP_TRADE);
  CHECK(shop_action(&game, confirm) && game.talk.cardSlot == 0);
  CHECK(shop_action(&game, (FieldControls){.direction=FACE_RIGHT}));
  CHECK(game.talk.cursor.script == 80 && render_field_game(&game, screen));
  CHECK(game.balance == 40 && !game.inventory.count);
  CHECK(shop_action(&game, confirm) && render_field_game(&game, screen));
  CHECK(game.talk.cursor.script == BOUGHT_CARD && game.balance == 34);
  CHECK(game.inventory.count == 1 && game.inventory.cards[0].type == 1);
  CHECK(shop_action(&game, confirm) && shop_action(&game, confirm));
  CHECK(game.talk.prompt == SHOP_MORE && render_field_game(&game, screen));
  CHECK(shop_action(&game, confirm) && game.talk.prompt == SHOP_LIST);
  CHECK(shop_action(&game, cancel) && game.talk.prompt == SHOP_TRADE);
  CHECK(shop_action(&game, down) && shop_action(&game, confirm));
  CHECK(game.talk.selling && game.talk.prompt == SHOP_LIST && game.talk.cursor.script == 69);
  CHECK(render_field_game(&game, screen) && shop_action(&game, confirm));
  CHECK(game.talk.prompt == SHOP_TRADE && game.balance == 40 && !game.inventory.count);
  CHECK(shop_action(&game, down) && shop_action(&game, confirm));
  CHECK(game.talk.cursor.script == 366 && game.talk.visible);
  CHECK(shop_action(&game, confirm) && !game.talk.visible);
  CHECK(shop_action(&game, cancel) && game.building == -1 && game.balance == 40);

  for(unsigned i = 0; i < 3; i++) {
    visit_card_shop(&game, 0);
    if(i == 1) game.inventory.count = SUPPORT_CAPACITY;
    if(i == 2) {
      game.inventory.count = 1;
      game.inventory.cards[0] = (SupportCard){CARD_DRAGON_RADAR,CARD_PROTECTED};
      CHECK(shop_action(&game, down));
    }
    SupportInventory before = game.inventory;
    CHECK(shop_action(&game, confirm) && shop_action(&game, confirm));
    CHECK(render_field_game(&game, screen));
    CHECK(game.talk.cursor.script == (i == 0 ? NOT_ENOUGH_CREDITS : i == 1 ? NO_CARD_SPACE : PROTECTED_CARD));
    CHECK(!game.balance && !memcmp(&game.inventory, &before, sizeof before));
    CHECK(shop_action(&game, confirm) && render_field_game(&game, screen));
    CHECK(game.talk.prompt == (i == 2 ? SHOP_LIST : SHOP_TRADE));
  }
}

static void test_field_recovery(void) {
  static FieldGame game;
  static FieldScreen screen;
  FieldControls open = {.direction=FACE_NONE,.cards=true};
  FieldControls confirm = {.direction=FACE_NONE,.interact=true};
  FieldControls back = {.direction=FACE_NONE,.leave=true};
  FieldControls right = {.direction=FACE_RIGHT};
  visit_card_shop(&game, 40);
  CHECK(shop_action(&game, confirm) && shop_action(&game, right));
  for(unsigned i = 0; i < 3; i++) CHECK(shop_action(&game, confirm));
  CHECK(game.talk.prompt == SHOP_MORE && game.inventory.count == 1);
  CHECK(shop_action(&game, back) && shop_action(&game, confirm));
  CHECK(shop_action(&game, back) && game.building == -1);
  unsigned tick = game.tick;
  CHECK(step_field_game(&game, open) && render_field_game(&game, screen));
  CHECK(step_field_game(&game, confirm) && game.bag.mode == BAG_BROWSE);
  CHECK(game.inventory.count == 1);
  Hero *heroes = game.battle.party.heroes;
  heroes[0].hp = 3;
  heroes[1].hp = 1;
  CHECK(step_field_game(&game, confirm) && game.bag.mode == BAG_TARGET);
  CHECK(step_field_game(&game, right) && game.bag.hero == 1);
  CHECK(step_field_game(&game, back) && game.inventory.count == 1 && heroes[1].hp == 1);
  CHECK(step_field_game(&game, confirm) && game.bag.hero == 0);
  CHECK(step_field_game(&game, confirm) && game.bag.mode == BAG_RECOVER);
  for(unsigned i = 1; i <= 5; i++) {
    CHECK(step_field_game(&game, back) && render_field_game(&game, screen));
    CHECK(heroes[0].hp == (i == 5 ? 53 : 3+11*i) && heroes[1].hp == 1);
    CHECK(game.inventory.count == (i < 5));
  }
  CHECK(game.tick == tick && game.bag.mode == BAG_BROWSE && game.balance == 34);
  CHECK(step_field_game(&game, back) && game.bag.mode == BAG_CLOSED);

  game.inventory = (SupportInventory){.count=3,.cards={{CARD_DRAGON_RADAR,CARD_FIELD|CARD_PROTECTED},{8,200},{25,210}}};
  heroes[0].hp = 0;
  heroes[1].ki = 0;
  CHECK(step_field_game(&game, open) && step_field_game(&game, confirm));
  CHECK(game.bag.mode == BAG_RADAR && game.inventory.count == 3);
  CHECK(step_field_game(&game,back) && step_field_game(&game,open));
  CHECK(game.bag.mode == BAG_BROWSE && game.inventory.count == 3);
  CHECK(step_field_game(&game, right) && step_field_game(&game, confirm));
  CHECK(game.bag.mode == BAG_TARGET && game.bag.hero == 1);
  CHECK(step_field_game(&game, confirm));
  for(unsigned n = 0; n < 10 && game.bag.mode == BAG_RECOVER; n++)
    CHECK(step_field_game(&game, confirm));
  CHECK(heroes[1].hp == heroes[1].maxHp && heroes[1].ki == heroes[1].maxKi);
  CHECK(!heroes[0].hp && game.inventory.count == 2 && game.bag.slot == 1);
  CHECK(game.inventory.cards[1].type == 25 && game.inventory.cards[1].attributes == 210);

  /* Use the final card via the field menu. A downed ally has no row,
   * and the full-health warning must not spend the card. */
  CHECK(start_field_game(&game));
  FieldControls menu = {.direction=FACE_NONE,.menu=true};
  FieldControls up = {.direction=FACE_UP}, idle = {.direction=FACE_NONE};
  heroes[0].hp = 0;
  heroes[1].hp = heroes[1].maxHp;
  game.inventory = (SupportInventory){.count=1,.cards={{FULL_HP_CARD,support_attributes[FULL_HP_CARD]}}};
  CHECK(step_field_game(&game,menu) && step_field_game(&game,up));
  CHECK(step_field_game(&game,idle) && step_field_game(&game,up));
  for(unsigned i = 0; i < 3; i++) CHECK(step_field_game(&game,confirm));
  CHECK(game.bag.mode == BAG_TARGET && game.bag.hero == 1);
  CHECK(step_field_game(&game,up) && game.bag.hero == 1);
  CHECK(step_field_game(&game,confirm) && game.bag.mode == BAG_NO_EFFECT);
  for(unsigned i = 0; i < 5; i++) CHECK(step_field_game(&game,idle) && render_field_game(&game,screen));
  CHECK(step_field_game(&game,back) && game.bag.mode == BAG_TARGET && game.inventory.count == 1);
  heroes[1].hp -= 12;
  CHECK(step_field_game(&game,confirm) && game.bag.mode == BAG_RECOVER);
  for(unsigned i = 0; i < 52; i++) CHECK(step_field_game(&game,idle) && render_field_game(&game,screen));
  CHECK(!game.inventory.count && game.bag.mode == BAG_CLOSED && !game.fieldMenu);
  CHECK(heroes[1].hp == heroes[1].maxHp && !heroes[0].hp);
}

static void walk_to(FieldGame *game, Facing direction, unsigned y) {
  for(unsigned i = 0; i < 512 && game->field.player.position.y != y; i++)
    CHECK(step_field_game(game, (FieldControls){.direction=direction}));
  CHECK(game->field.player.position.y == y);
}

static void recover_at_kais_house(FieldGame *game) {
  FieldControls confirm = {.direction=FACE_NONE,.interact=true};
  Hero *leader = game->battle.party.heroes;
  walk_to(game, FACE_DOWN, 112);
  for(unsigned i = 0; i < 68; i++) CHECK(step_field_game(game, (FieldControls){.direction=FACE_RIGHT}));
  walk_to(game, FACE_UP, 102);
  CHECK(step_field_game(game, confirm));
  CHECK(game->building == (leader->type == F_PICCOLO ? 22 : 21));
  /* Keep the fixed gravity and Kaioken battle rolls independent of
   * the walk to the counter and the length of the recovery fade. */
  walk_to(game, FACE_UP, 118);
  RandomStreams battleRolls = game->battle.rng;
  advance_waits(&battleRolls,2);
  walk_to(game, FACE_UP, 115);
  CHECK(step_field_game(game, confirm));
  CHECK(game->talk.visible && game->talk.cursor.script == 40);
  unsigned fade = 0;
  while(game->talk.visible) {
    CHECK(step_field_game(game, confirm));
    if(game->talk.fadeFrame) fade++;
  }
  CHECK(fade == ROBOT_RECOVERY_FRAMES);
  game->battle.rng = battleRolls;
  CHECK(leader->hp == leader->maxHp && leader->ki == leader->maxKi);
  CHECK(step_field_game(game, (FieldControls){.direction=FACE_NONE,.leave=true}));
  CHECK(game->building < 0 && game->objects.map == (leader->type == F_PICCOLO ? 1 : 7));
  walk_to(game, FACE_DOWN, 112);
  for(unsigned i = 0; i < 68; i++) CHECK(step_field_game(game, (FieldControls){.direction=FACE_LEFT}));
  walk_to(game, FACE_UP, 96);
  CHECK(game->field.player.position.x == 128);
}

/* First strike from the captured map 7 gravity battle. */
static void check_gravity_strike(const FieldBattle *battle) {
  Encounter fight = battle->encounter;
  RandomStreams rng = battle->rng;
  fight.heroes[0].power = 3150;
  fight.heroes[0].level = 8;
  fight.heroes[0].rating = 4;
  fight.hand.cards[0] = (BattleCard){5,5,1};
  fight.enemies.slots[0].card = (BattleCard){3,1,5};
  fight.round.enemies[0].card = fight.enemies.slots[0].card;
  CHECK(!choose_gravity_card(&fight, HAND_SIZE));
  CHECK(choose_gravity_card(&fight, 0));
  TurnResult turn;
  CHECK(play_turn(&fight, &rng, (TurnInput){.blockReactions=true}, &turn));
  CHECK(turn.actor.side == ALLY_TURN && turn.damage.damage == 9 && fight.enemies.slots[0].hp == 41);
  CHECK(play_turn(&fight, &rng, (TurnInput){.accuracy=15,.blockReactions=true}, &turn));
  CHECK(turn.actor.side == ENEMY_TURN && !turn.score && fight.gravityBonus);
  CHECK(turn.damage.damage == 14);
  CHECK(play_turn(&fight, &rng, (TurnInput){0}, &turn) && fight.phase == NEED_CARDS);
  PlayerHand hand = {.count=1,.cards={{8,4,5}}};
  BattleCard gravity[ENEMY_SLOTS] = {{1,3,3}};
  CHECK(begin_round(&fight, &hand, gravity) && choose_gravity_card(&fight, 0));
  CHECK(play_turn(&fight, &rng, (TurnInput){.blockReactions=true}, &turn));
  CHECK(turn.actor.side == ALLY_TURN && turn.damage.damage == 13 && fight.enemies.slots[0].hp == 28);

  /* On the fifth turn of the map 7 replay the hand is empty.
   * $01:F802 runs at frame 8708 and $01:C2AE at frame 8756. */
  fight.phase = NEED_CARDS;
  fight.hand.count = 0;
  for(unsigned i = 1; i < ENEMY_SLOTS; i++) fight.enemies.slots[i].type = 0;
  rng = (RandomStreams){0x9cf0,0xe14f};
  CHECK(deal_next_round(&fight,&battle->rules.deck,&rng,10832,0x29));
  CHECK(fight.hand.count == HAND_SIZE);
  const BattleCard expected[] = {{1,7,5},{6,5,2},{3,5,4},{6,1,6},{5,6,0}};
  for(unsigned i = 0; i < HAND_SIZE; i++) check_card(fight.hand.cards[i],expected[i]);
}

static void train_with_kai(FieldGame *game, bool early) {
  static FieldScreen screen;
  FieldControls confirm = {.direction=FACE_NONE,.interact=true};
  FieldControls wait = {.direction=FACE_NONE};
  Encounter *fight = &game->battle.encounter;
  Hero *goku = game->battle.party.heroes;
  for(unsigned i = 0; i < 16; i++)
    CHECK(step_field_game(game, (FieldControls){.direction=FACE_RIGHT}));
  walk_to(game, FACE_UP, 96);
  CHECK(game->field.player.position.x == 128);
  for(unsigned visit = 0; visit < 100; visit++) {
    if(game->training.trainingWins == 2) {
      /* Replay the hand and streams from a successful three-round
       * challenge. Earlier retries otherwise change both fixtures. */
      game->battle.party.hand = (PlayerHand){
        .count=5,.cards={{1,2,4},{8,3,6},{1,4,3},{6,5,5},{8,4,2}}
      };
      game->battle.rng = (RandomStreams){47453,15529};
    }
    if(game->training.trainingWins == 3) {
      /* Use the same sparring fixtures regardless of the number of
       * gravity attempts. Later invasion tests depend on this deal. */
      static const PlayerHand hands[] = {
        {.count=5,.cards={{1,5,6},{1,5,3},{1,3,5},{1,1,2},{2,4,5}}},
        {.count=5,.cards={{1,4,1},{1,8,3},{1,7,5},{1,8,5},{6,6,1}}}
      };
      game->battle.party.hand = hands[early];
      game->battle.rng = early ? (RandomStreams){61670,53475} : (RandomStreams){35890,1236};
      game->tick = 98;
    } else {
      unsigned delay = game->training.trainingWins == 2 ? 24 : visit;
      for(unsigned idle = 0; idle < delay; idle++) CHECK(step_field_game(game,wait));
    }
    CHECK(step_field_game(game, confirm));
    CHECK(game->event.active && game->event.cursor.event == 67);
    unsigned wins = game->training.trainingWins;
    for(unsigned tick = 0; tick < 80 && game->event.active && fight->phase == NO_BATTLE; tick++) {
      CHECK(step_field_game(game, game->talk.visible ? confirm : wait));
      if(game->talk.visible) CHECK(render_field_game(game, screen));
    }
    CHECK(fight->phase == ENTER_COMMANDS);
    uint8_t started = game->battle.trainingTime;
    if(wins < 3) {
      CHECK(fight->group == 26 && fight->menu.step == CHOOSE_CARD);
      if(!visit) {
        check_gravity_strike(&game->battle);
        BattlePrompt *prompt = &game->battle.prompt;
        FieldControls down = {.direction=FACE_DOWN};
        CHECK(step_field_game(game, down));
        CHECK(prompt->step == BATTLE_OPTIONS && prompt->cursor == OPTION_RUN);
        CHECK(step_field_game(game, confirm));
        for(unsigned n = 0; n < LESSON_CONFIRM; n++) CHECK(step_field_game(game, wait));
        CHECK(prompt->step == QUIT_LESSON && !prompt->cursor);
        CHECK(step_field_game(game, down));
        CHECK(step_field_game(game, confirm));
        CHECK(prompt->step == BATTLE_OPTIONS && prompt->cursor == OPTION_RUN);
        CHECK(step_field_game(game, (FieldControls){.direction=FACE_UP}));
        CHECK(step_field_game(game, confirm));
        for(unsigned n = 0; n < LESSON_PICK; n++) CHECK(step_field_game(game, wait));
        CHECK(prompt->step == PICK_CARD);
        CHECK(step_field_game(game, (FieldControls){.direction=FACE_NONE,.leave=true}));
        CHECK(prompt->step == BATTLE_OPTIONS && !prompt->cursor);
        CHECK(fight->hand.count == HAND_SIZE && game->battle.trainingTime == started);
      }
      CHECK(game->event.gravity.roundLimit == (wins == 0 ? 10 : wins == 1 ? 6 : 3));
    } else CHECK(fight->group == 27);
    for(unsigned tick = 0; tick < 500 && fight->phase < VICTORY; tick++) {
      CHECK(render_field_game(game, screen));
      CHECK(step_field_game(game, fight->phase == ENTER_COMMANDS
            ? (FieldControls){.direction=FACE_NONE,.autoFight=true} : confirm));
    }
    CHECK(fight->phase == VICTORY || fight->phase == DEFEAT);
    bool won = fight->phase == VICTORY;
    if(wins == 2) CHECK(won && game->event.rounds == 2);
    if(wins < 3 && !won && fight->heroes[0].hp)
      CHECK(game->event.rounds == game->event.gravity.roundLimit);
    unsigned extra = wins == 3 ? 0 : game->event.rounds;
    if(extra && extra == game->event.gravity.roundLimit) extra--;
    CHECK(game->battle.trainingTime == (uint8_t)(started+extra));
    uint16_t remaining = fight->heroes[0].hp;
    CHECK(step_field_game(game, confirm));
    CHECK(goku->hp == (remaining ? remaining : 6));
    for(unsigned tick = 0; tick < 20 && game->event.active; tick++)
      CHECK(step_field_game(game, wait));
    CHECK(!game->event.active && fight->phase == NO_BATTLE);
    if(wins == 3 && won) {
      CHECK((game->flags[0]&15) == 15);
      CHECK(step_field_game(game, confirm));
      /* Exercise both sides of the ROM's arrival threshold. */
      game->battle.trainingTime = early ? 15 : 16;
      static const unsigned scripts[] = {290,119,86,121,68,122,344,142,143,144,145};
      unsigned seen = 0, last = 0;
      for(unsigned tick = 0; tick < 2200 && game->event.active; tick++) {
        CHECK(step_field_game(game, game->talk.visible ? confirm : wait));
        if(game->talk.visible && game->talk.cursor.script != last) {
          last = game->talk.cursor.script;
          CHECK(seen < 11 && scripts[seen++] == last);
          CHECK(render_field_game(game, screen));
        }
      }
      CHECK(seen == (early ? 11 : 7) && !game->event.active && game->objects.map == 5);
      CHECK(game->look.playerKind == (early ? 0 : 2));
      CHECK(goku[2].active == early);
      if(early) CHECK(goku[2].type == F_GOKU57);
      CHECK(game->battle.party.saved[0].type == F_GOKU57);
      CHECK(goku->type == F_GOHAN && goku[1].type == F_PICCOLO);
      return;
    }
    CHECK(game->training.trainingWins == wins+(won && wins < 3));
    if(goku->hp <= 3*(goku->maxHp/10)) {
      CHECK(step_field_game(game, confirm));
      bool refused = false;
      for(unsigned tick = 0; tick < 50 && game->event.active; tick++) {
        CHECK(step_field_game(game, game->talk.visible ? confirm : wait));
        if(game->talk.visible && game->talk.cursor.script == 339) refused = true;
      }
      CHECK(refused && !game->event.active && fight->phase == NO_BATTLE);
    }
    recover_at_kais_house(game);
  }
  CHECK(false);
}

static void spar_with_piccolo(FieldGame *game, bool escape) {
  static FieldScreen screen;
  FieldControls confirm = {.direction=FACE_NONE,.interact=true};
  FieldControls wait = {.direction=FACE_NONE};
  FieldBattle *b = &game->battle;
  Encounter *fight = &b->encounter;
  Hero *gohan = b->party.heroes;
  Hero piccolo = b->party.saved[2];
  unsigned hp = piccolo.hp, ki = piccolo.ki;
  CHECK(!game->flags[0]);
  for(unsigned visit = 0; visit < 100; visit++) {
    walk_to(game, FACE_UP, 52);
    bool useMenu = escape && !visit;
    if(useMenu) {
      CHECK(step_field_game(game,(FieldControls){.direction=FACE_NONE,.menu=true}));
      for(unsigned i = 0; i < COMMAND_CURSOR; i++) CHECK(step_field_game(game,wait));
    }
    CHECK(step_field_game(game, confirm));
    CHECK(game->talk.visible && game->talk.cursor.script == 169);
    CHECK(game->talk.sparring.active == useMenu);
    for(unsigned tick = 0; tick < 360 && fight->phase == NO_BATTLE; tick++)
      CHECK(step_field_game(game, game->talk.visible ? confirm : wait));
    if(useMenu) {
      CHECK(b->arrival.active && b->arrival.sparring && !game->fieldMenu);
      for(unsigned i = 0; i < 300 && b->arrival.active; i++)
        CHECK(step_field_game(game,b->arrival.tick < ENCOUNTER_ALERT ? wait : confirm));
      CHECK(!b->arrival.active && b->prompt.step == BATTLE_OPTIONS);
    }
    CHECK(fight->phase == ENTER_COMMANDS && fight->group == 29 && game->event.cursor.event == 4);
    CHECK(fight->enemies.slots[0].type == F_PICCOLO && fight->enemies.slots[0].hp == hp);
    CHECK(fight->enemies.slots[0].ki == ki && fight->enemies.slots[0].power == piccolo.power);
    CHECK(render_field_game(game, screen));
    if(escape && !visit) {
      CHECK(step_field_game(game, (FieldControls){.direction=FACE_NONE,.escape=true}));
      CHECK(fight->phase == PARTY_ESCAPED);
    } else {
      for(unsigned i = 0; i < 600 && fight->phase < VICTORY; i++)
        CHECK(step_field_game(game, fight->phase == ENTER_COMMANDS
              ? (FieldControls){.direction=FACE_NONE,.autoFight=true} : confirm));
      CHECK(fight->phase == VICTORY || fight->phase == DEFEAT);
    }
    BattlePhase outcome = fight->phase;
    hp = fight->enemies.slots[0].hp;
    ki = fight->enemies.slots[0].ki;
    CHECK(step_field_game(game, confirm));
    unsigned last = 0, pages = 0;
    static const unsigned scripts[] = {170,171,117,88,118};
    for(unsigned tick = 0; tick < 120 && game->event.active; tick++) {
      CHECK(step_field_game(game, game->talk.visible || last == 88 || last == 118 ? confirm : wait));
      if(game->talk.visible && last != game->talk.cursor.script) {
        last = game->talk.cursor.script;
        CHECK(pages < 5 && last == scripts[pages++]);
        if(last == 88) {
          CHECK(step_field_game(game,confirm));
          CHECK(game->talk.cursor.script == 88 && game->chapter.playback.pageAge == 139);
          CHECK(render_field_game(game, screen));
          uint8_t path[32][FIELD_WIDTH][3];
          memcpy(path, screen+92, sizeof path);
          CHECK(step_field_game(game, wait) && render_field_game(game, screen));
          CHECK(memcmp(path, screen+92, sizeof path));
          for(unsigned y = 0; y < 32; y++)
            CHECK(!memcmp(path[y]+40, screen[92+y]+42, 160*3));
        }
        CHECK(render_field_game(game, screen));
      }
    }
    CHECK(!game->event.active && fight->phase == NO_BATTLE);
    if(outcome == VICTORY) {
      CHECK(pages == 5 && game->objects.map == 7 && gohan->type == F_GOKU && gohan->hp);
      CHECK(game->field.player.position.x == 112 && game->field.player.position.y == 128);
      CHECK(game->inventory.count == 1 && game->inventory.cards[0].type == CARD_PICCOLO);
      CHECK(b->party.saved[1].level == 9 && b->party.saved[2].hp == piccolo.hp);
      train_with_kai(game, escape);
      CHECK(render_field_game(game, screen));
      return;
    }
    CHECK(!pages && game->objects.map == 3 && b->attempts == visit+1);
    CHECK(b->story.savedOpponent.hp == hp && b->party.saved[2].hp == piccolo.hp);
    if(outcome == DEFEAT) {
      CHECK(gohan->hp == 6 && gohan->type == F_GOHAN);
      CHECK(step_field_game(game, confirm) && game->talk.cursor.script == 299);
      while(game->talk.visible) CHECK(step_field_game(game, confirm));
      walk_to(game, FACE_DOWN, 380);
      CHECK(step_field_game(game, confirm) && game->talk.cursor.script == 95);
      CHECK(step_field_game(game, confirm));
      CHECK(gohan->hp == gohan->maxHp && gohan->ki == gohan->maxKi);
      RandomStreams sparringRolls = game->battle.rng;
      CHECK(game->talk.flashFrame && step_field_game(game,(FieldControls){.direction=FACE_NONE,.leave=true}));
      game->battle.rng = sparringRolls;
      CHECK(!game->talk.visible);
    }
  }
  CHECK(false);
}

static void recruit_on_earth(FieldGame *game, bool approachTien, Hero trainedPiccolo) {
  static FieldScreen screen;
  FieldControls confirm = {.direction=FACE_NONE,.interact=true};
  FieldControls wait = {.direction=FACE_NONE};
  const unsigned speakers[] = {0,1,approachTien ? 2 : 3};
  unsigned initial = game->battle.party.heroes[2].active ? 3 : 2;
  const unsigned scripts[] = {137,138,139,141};
  unsigned seen = 0;
  CHECK(game->objects.map == 5 && game->inventory.count == 1);
  reload_outdoors(game);
  for(unsigned i = 0; i < 3; i++) {
    unsigned slot = speakers[i];
    WorldObject *npc = &game->objects.walkers[slot-i];
    CHECK(npc->occupied && npc->id == 50+slot);
    WorldPoint at = npc->position;
    game->field.player.position = (WorldPoint){at.x,at.y+24};
    game->field.camera.position = (WorldPoint){at.x-128,at.y-96};
    walk_to(game, FACE_UP, at.y+8+npc->halfHeight);
    CHECK(step_field_game(game, confirm));
    CHECK(game->event.active && game->event.cursor.event == 6+slot);
    unsigned last = 0;
    for(unsigned tick = 0; tick < 60 && game->event.active; tick++) {
      CHECK(step_field_game(game, game->talk.visible ? confirm : wait));
      if(game->talk.visible && game->talk.cursor.script != last) {
        last = game->talk.cursor.script;
        CHECK(seen < 4 && scripts[seen++] == last);
        CHECK(render_field_game(game, screen));
      }
    }
    CHECK(!game->event.active && !npc->occupied);
    CHECK(game->event.partyCount == initial+(i == 2 ? 4 : 1+i));
    CHECK(game->flags[2] == (i == 0 ? 1 : i == 1 ? 3 : 15));
    CHECK(load_field_objects(&game->objects, 5, game->flags));
    for(unsigned k = 0; k < WALKER_SLOTS; k++)
      if(game->objects.walkers[k].occupied)
        CHECK(game->objects.walkers[k].id > (i == 2 ? 53 : 50+i));
    if(i < 2) {
      /* Reloading packs the remaining walkers into the first free slots. */
      CHECK(game->objects.walkers[0].id == 51+i);
    }
  }
  CHECK(seen == 4 && game->inventory.count == 4);
  CHECK(game->inventory.cards[1].type == KI_10_CARD);
  CHECK(game->inventory.cards[2].type == CARD_GRANDPA && game->inventory.cards[3].type == CARD_FLIGHT);
  const unsigned types[] = {F_KRILLIN,F_YAMCHA,F_TIEN,F_CHIAOTZU};
  for(unsigned i = 0; i < 4; i++) {
    const Hero *hero = &game->battle.party.heroes[initial+i];
    CHECK(hero->type == types[i] && hero_available(hero));
    CHECK(hero->level == 8);
  }
  CHECK(step_field_game(game, (FieldControls){.direction=FACE_NONE,.cards=true}));
  CHECK(game->bag.mode == BAG_BROWSE && render_field_game(game, screen));
  CHECK(step_field_game(game, (FieldControls){.direction=FACE_NONE,.leave=true}));
  /* Use the original trained fighter for the fixed battle rolls below. */
  game->battle.party.heroes[1] = trainedPiccolo;
  game->battle.rng = (RandomStreams){.first=1001,.second=373};
  CHECK(start_field_battle(game, 18));
  Encounter *fight = &game->battle.encounter;
  CHECK(fight->phase == ENTER_COMMANDS);
  CHECK(step_field_game(game, (FieldControls){.direction=FACE_LEFT}));
  CHECK(fight->menu.cursor == initial+3 && render_field_game(game, screen));
  CHECK(step_field_game(game, confirm));
  CHECK(fight->menu.hero == initial+3 && fight->menu.step == CHOOSE_CARD);
  CHECK(step_field_game(game, (FieldControls){.direction=FACE_NONE,.leave=true}));
  for(unsigned tick = 0; tick < 300 && fight->phase < VICTORY; tick++) {
    CHECK(render_field_game(game, screen));
    CHECK(step_field_game(game, fight->phase == ENTER_COMMANDS
          ? (FieldControls){.direction=FACE_NONE,.autoFight=true} : confirm));
  }
  CHECK(fight->phase == VICTORY);
  CHECK(step_field_game(game, confirm) && fight->phase == NO_BATTLE);
}

static void meet_namekians(FieldGame *game, bool cargoFirst) {
  static FieldScreen screen;
  const FieldControls confirm = {.direction=FACE_NONE,.interact=true};
  const FieldControls wait = {.direction=FACE_NONE};
  const FieldControls back = {.direction=FACE_NONE,.leave=true};
  unsigned initial = game->event.partyCount;
  unsigned cards = game->inventory.count;
  CHECK(step_field_game(game, back));
  game->field.clock.countdown = 255;
  if(!cargoFirst) {
    game->field.player.position = (WorldPoint){2432,600};
    game->field.camera.position = (WorldPoint){2304,480};
    game->field.player.facing = FACE_UP;
    CHECK(step_field_game(game, confirm));
    CHECK(game->talk.visible && game->talk.cursor.script == 191);
    for(unsigned tick = 0; tick < 100 && game->battle.encounter.phase == NO_BATTLE; tick++)
      CHECK(step_field_game(game, game->talk.visible ? confirm : wait));
    CHECK(game->battle.encounter.group == 38 && game->event.cursor.event == 20);
    CHECK(render_field_game(game, screen));
    CHECK(step_field_game(game, (FieldControls){.direction=FACE_NONE,.escape=true}));
    CHECK(game->battle.encounter.phase == PARTY_ESCAPED);
    CHECK(step_field_game(game, confirm));
    for(unsigned tick = 0; tick < 20 && game->event.active; tick++) CHECK(step_field_game(game, wait));
    CHECK(!game->event.active && (game->flags[0]&16));
  }

  /* Enter the damaged house and walk around the left side of the table. */
  game->field.player.position = (WorldPoint){644,1732};
  game->field.player.facing = FACE_UP;
  CHECK(step_field_game(game, confirm) && game->building == 40);
  walk_to(game, FACE_UP, 150);
  for(unsigned i = 0; i < 48; i++) CHECK(step_field_game(game, (FieldControls){.direction=FACE_LEFT}));
  walk_to(game, FACE_UP, 104);
  for(unsigned i = 0; i < 40; i++) CHECK(step_field_game(game, (FieldControls){.direction=FACE_RIGHT}));
  walk_to(game, FACE_UP, 99);
  CHECK(game->field.player.position.x == 120 && step_field_game(game, confirm));
  CHECK(game->event.active && game->event.cursor.event == 19);
  for(unsigned tick = 0; tick < 120 && game->event.active; tick++) {
    CHECK(step_field_game(game, game->talk.visible ? confirm : wait));
    CHECK(render_field_game(game, screen));
  }
  CHECK(!game->event.active && (game->flags[0]&40) == 40);
  CHECK(game->battle.party.heroes[initial].type == F_CARGO);
  CHECK(game->event.partyCount == initial);
  CHECK(step_field_game(game, confirm) && !game->event.active);
  if(game->talk.visible) CHECK(step_field_game(game, confirm));
  CHECK(step_field_game(game, back) && game->objects.map == 9);

  game->field.player.position = (WorldPoint){2432,cargoFirst ? 600 : 588};
  game->field.camera.position = (WorldPoint){2304,480};
  game->field.player.facing = FACE_UP;
  CHECK(step_field_game(game, confirm));
  CHECK(game->talk.visible && game->talk.cursor.script == (cargoFirst ? 207u : 193u));
  bool offered = false;
  for(unsigned tick = 0; tick < 150 && (game->event.active || game->talk.visible); tick++) {
    if(game->talk.visible && game->talk.prompt == RESCUE_OFFER) {
      /* Replay the same question after checking the refusal branch. */
      static FieldGame question;
      question = *game;
      CHECK(step_field_game(game, (FieldControls){.direction=FACE_DOWN,.interact=true}));
      for(unsigned i = 0; i < 60 && game->event.active; i++)
        CHECK(step_field_game(game, game->talk.visible ? confirm : wait));
      CHECK(!game->event.active && (game->flags[2]&128) && !(game->flags[4]&1));
      CHECK(game->inventory.count == cards && game->event.partyCount == initial);
      CHECK(step_field_game(game, confirm) && game->talk.cursor.script == 52);
      *game = question;
    }
    if(game->talk.visible && game->talk.prompt == RESCUE_CARD) {
      CHECK(!cargoFirst && !offered && game->inventory.cards[1].type == KI_10_CARD);
      CHECK(step_field_game(game, confirm) && game->soundCue == CUE_CONFIRM);
      CHECK(game->talk.visible && game->inventory.count == cards);
      CHECK(step_field_game(game, back) && game->talk.visible);
      CHECK(step_field_game(game, (FieldControls){.direction=FACE_RIGHT}));
      CHECK(game->talk.rescue.slot == 1 && game->inventory.count == cards);
      CHECK(game->soundCue == CUE_MOVE);
      offered = true;
      CHECK(step_field_game(game, confirm) && game->soundCue == CUE_RESCUE);
      CHECK(!game->talk.visible && game->inventory.count == cards-1);
    } else CHECK(step_field_game(game, game->talk.visible ? confirm : wait));
    CHECK(render_field_game(game, screen));
  }
  CHECK(!game->event.active && !game->talk.visible && offered != cargoFirst);
  CHECK(game->event.partyCount == initial+2);
  CHECK(game->battle.party.heroes[initial].type == F_TSUMURI);
  CHECK(game->battle.party.heroes[initial+1].type == F_MAIMA);
  CHECK(game->battle.party.heroes[initial+2].type == F_CARGO);
  CHECK(game->inventory.count == cards+cargoFirst);
  CHECK(story_party_count(&game->battle.party) == initial+2);
  CHECK(step_field_game(game, (FieldControls){.direction=FACE_NONE,.cards=true}));
  CHECK(game->bag.mode == BAG_BROWSE && render_field_game(game, screen));
  CHECK(step_field_game(game, back));
  CHECK(game->inventory.cards[game->inventory.count-1].type == CARD_TWO_STAR);
  CHECK(load_field_objects(&game->objects, 9, game->flags));
  for(unsigned i = 0; i < WALKER_SLOTS; i++) {
    WorldObject *npc = &game->objects.walkers[i];
    CHECK(!npc->occupied || npc->id < 60 || npc->id > 63);
  }
}

static void rescue_dende(FieldGame *game, bool dodge) {
  static FieldScreen screen;
  const FieldControls wait = {.direction=FACE_NONE};
  if(game->bag.mode != BAG_CLOSED)
    CHECK(step_field_game(game, (FieldControls){.direction=FACE_NONE,.leave=true}));
  game->field.player.position = (WorldPoint){832,400};
  game->field.camera.position = (WorldPoint){704,280};
  game->field.clock.countdown = 255;
  CHECK(step_field_game(game, wait) && !game->event.active);
  CHECK(step_field_game(game, (FieldControls){.direction=FACE_UP}));
  CHECK(game->event.active && game->event.cursor.event == 22);
  /* RGB from the Rev 1 reference at 256 x 240, before the first shot. */
  static const char *const reference[] = {
    "9431f88219661c1193174e8fb68e56329eed533c694075ecbcb0e2161c3b9366",
    "d6f2f22766c601b24fe65450a62bee8965caed0fc7057c14114880cfa6925616",
    "88ce57ce36508c5fce98bffa970adef9963d13fd5be252d7815f1775b65216dc",
    "1597349d43d6a533b51af79c8193933c981d7d44a51fd6fa4291e1ac91208b45"
  };
  bool full = game->battle.party.heroes[ALLY_SLOTS-1].active;
  unsigned scripts[] = {99,100,346,347,dodge ? 348 : 349};
  unsigned line = 0, frames = 0, hp = 0, cards = game->inventory.count;
  for(unsigned tick = 0; tick < 4000 && game->event.active; tick++) {
    FieldControls input = wait;
    if(game->talk.visible) {
      input.interact = true;
      if(line < 5 && game->talk.cursor.script == scripts[line]) line++;
    }
    if(game->pursuit.active) {
      if(!frames) {
        CHECK(line == 4);
        game->battle.rng = (RandomStreams){0};
        hp = game->battle.party.heroes[0].hp;
        bool found = false;
        for(unsigned i = 0; i < ALLY_SLOTS; i++)
          if(game->battle.party.heroes[i].type == F_DENDE) found = true;
        CHECK(found);
        if(full) {
          CHECK(game->battle.party.heroes[0].type == F_DENDE);
          CHECK(game->battle.party.heroes[ALLY_SLOTS-1].type == F_CARGO);
        }
      }
      bool down = ((frames+111)/180)%2;
      if(dodge) input.directions = chase_directions(true, false, down, !down);
      frames++;
    }
    CHECK(step_field_game(game, input));
    if(!dodge && frames >= 129 && frames <= 429 && frames%100 == 29)
      check_screen(game, reference[(frames-129)/100]);
    if(!game->pursuit.active || frames%365 == 0) CHECK(render_field_game(game, screen));
  }
  CHECK(!game->event.active && line == 5 && frames == CHASE_FRAMES);
  CHECK(game->pursuit.race.hits == (dodge ? 0 : 23));
  CHECK(game->battle.party.heroes[0].hp == (dodge ? hp : 6));
  CHECK(game->inventory.count == cards+dodge);
  if(dodge) CHECK(game->inventory.cards[cards].type == CARD_GRAND_ELDER);
  CHECK((game->flags[0]&128) && (game->flags[19]&2));
  CHECK(game->field.player.position.x == 2688 && game->field.player.position.y == 2680);
  CHECK(game->field.camera.position.x == 2560 && game->field.camera.position.y == 2560);
  game->field.player.position = (WorldPoint){832,336};
  CHECK(step_field_game(game, wait) && !game->event.active);
}

static void face_cui(FieldGame *game, unsigned event, bool escape) {
  static FieldScreen screen;
  const FieldControls confirm = {.direction=FACE_NONE,.interact=true};
  Encounter *fight = &game->battle.encounter;
  bool intro = false, fought = false;
  for(unsigned i = 0; i < 600 && game->event.active; i++) {
    CHECK(game->event.cursor.event == event);
    FieldControls input = {.direction=FACE_NONE};
    if(game->talk.visible) {
      CHECK(game->talk.cursor.script == (event == 23 ? 202 : 206));
      intro = true;
      input = confirm;
    } else if(fight->phase != NO_BATTLE) {
      CHECK(fight->group == 36 && fight->enemies.slots[0].type == F_CUI);
      CHECK(fight->storyEscape == (event == 23 ? ESCAPE_GUARANTEED : ESCAPE_BLOCKED));
      fought = true;
      input = confirm;
      if(fight->phase == ENTER_COMMANDS) {
        input.interact = false;
        input.autoFight = !escape;
        input.escape = escape;
      }
      CHECK(fight->phase != DEFEAT);
    }
    CHECK(step_field_game(game, input));
    CHECK(render_field_game(game, screen));
  }
  CHECK(intro && fought && !game->event.active);
  CHECK((game->flags[3]&96) == (escape ? 0 : 96));
  CHECK(!game->event.cast.actors[0].present);
}

/* Walk the actual cave corridors. Suppress random encounters only. */
static void cave_walk(FieldGame *game, const WorldPoint route[], unsigned count) {
  for(unsigned i = 0; i < count; i++) {
    WorldPoint goal = route[i];
    for(unsigned j = 0; j < 1000; j++) {
      WorldPoint p = game->field.player.position;
      if(p.x == goal.x && p.y == goal.y) break;
      Facing d = p.x < goal.x ? FACE_RIGHT : p.x > goal.x ? FACE_LEFT :
                 p.y < goal.y ? FACE_DOWN : FACE_UP;
      game->field.clock.countdown = 255;
      CHECK(step_field_game(game, (FieldControls){.direction=d}));
      CHECK(game->objects.map == 10 && !game->event.active);
    }
    CHECK(game->field.player.position.x == goal.x && game->field.player.position.y == goal.y);
  }
}

static void six_star_cave(FieldGame *game, bool escape) {
  static FieldScreen screen;
  const FieldControls up = {.direction=FACE_UP}, wait = {.direction=FACE_NONE};
  if(game->bag.mode != BAG_CLOSED)
    CHECK(step_field_game(game, (FieldControls){.direction=FACE_NONE,.leave=true}));
  /* Raise the party for the combat test without relying on random encounters. */
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    Hero *hero = &game->battle.party.heroes[i];
    if(!hero->active || hero->path >= PATH_DENDE) continue;
    StoryCommand train = {.op=STORY_TRAIN_HERO,.value=hero->path,.detail=35-hero->level};
    CHECK(apply_story_party(&game->battle.party, battle_rules(&game->battle.rules),
                            train, &game->event.partyCount));
  }
  bool afterRescue = game->flags[0]&128;
  if(!afterRescue) {
    game->field.player.position = (WorldPoint){592,1352};
    game->field.camera.position = (WorldPoint){464,1232};
    game->field.clock.countdown = 255;
    for(unsigned i = 0; i < 8 && !game->event.active; i++) CHECK(step_field_game(game, up));
    CHECK(game->event.active);
    face_cui(game, 23, escape);
  } else CHECK(game->flags[3]&64);
  game->field.player.position = (WorldPoint){560,2212};
  game->field.camera.position = (WorldPoint){432,2092};
  for(unsigned i = 0; i < 8 && game->objects.map == 9; i++) CHECK(step_field_game(game, up));
  CHECK(game->objects.map == 10 && game->field.player.position.x == 896);
  CHECK(game->field.player.position.y == 32 && game->field.player.facing == FACE_DOWN);
  CHECK(render_field_game(game, screen));
  game->field.clock.countdown = 255;
  static const WorldPoint west[] = {
    {896,256},{640,256},{640,620},{620,620},{620,640},{404,640},
    {404,660},{384,660},{384,876},{404,876},{404,896},{620,896},
    {620,916},{640,916},{640,1104},{628,1104},{628,1520},
    {640,1520},{1408,1520},{1408,1280}
  };
  cave_walk(game, west, sizeof west / sizeof west[0]);
  unsigned hp = game->battle.party.heroes[0].hp;
  CHECK(step_field_game(game, up) && game->boulder.phase == BOULDER_START);
  if(afterRescue) {
    /* Shelter against the west wall while the rock passes. */
    cave_walk(game, (WorldPoint[]){{1408,1208},{1380,1208}}, 2);
    for(unsigned i = 0; i < 200 && game->boulder.phase != BOULDER_IDLE; i++)
      CHECK(step_field_game(game, wait));
    CHECK(game->boulder.phase == BOULDER_IDLE);
    cave_walk(game, (WorldPoint[]){{1396,1208},{1396,1167},{1380,1167},{1380,1159}}, 4);
  } else {
    for(unsigned i = 0; i < 220 && game->boulder.phase != BOULDER_HIT; i++) {
      CHECK(step_field_game(game, wait));
      if(i%12 == 0) CHECK(render_field_game(game, screen));
    }
    CHECK(game->boulder.phase == BOULDER_HIT && render_field_game(game, screen));
    CHECK(game->battle.party.heroes[0].hp == hp-hp/4);
    for(unsigned i = 0; i < 140 && game->boulder.phase != BOULDER_START; i++)
      CHECK(step_field_game(game, wait));
    CHECK(game->boulder.phase == BOULDER_START);
    for(unsigned i = 0; i < 380 && !(game->flags[2]&16); i++)
      CHECK(step_field_game(game, up));
  }
  CHECK(game->flags[2]&16);
  for(unsigned i = 0; i < 225 && game->boulder.phase != BOULDER_IDLE; i++)
    CHECK(step_field_game(game, wait));
  CHECK(game->boulder.phase == BOULDER_IDLE);
  if(afterRescue) {
    CHECK(game->battle.party.heroes[0].hp == hp);
    cave_walk(game, (WorldPoint[]){{1408,1159}}, 1);
  }
  static const WorldPoint east[] = {
    {1408,976},{1540,976},{1540,771},{1536,771},{1536,763},
    {1416,763},{1416,400},{1408,400}
  };
  cave_walk(game, east, sizeof east / sizeof east[0]);
  unsigned cards = game->inventory.count;
  for(unsigned i = 0; i < 8 && !game->event.active; i++) CHECK(step_field_game(game, up));
  CHECK(game->event.active && game->event.cursor.event == 24);
  for(unsigned i = 0; i < 40 && game->event.active; i++) {
    CHECK(step_field_game(game, (FieldControls){.direction=FACE_NONE,.interact=game->talk.visible}));
    CHECK(render_field_game(game, screen));
  }
  CHECK(!game->event.active && game->inventory.count == cards+1);
  CHECK(game->inventory.cards[cards].type == CARD_SIX_STAR && !game->objects.walkers[0].occupied);
  cave_walk(game, (WorldPoint[]){{1408,17}}, 1);
  CHECK(step_field_game(game, up) && game->objects.map == 9);
  CHECK(game->field.player.position.x == 560 && game->field.player.position.y == 2216);
  CHECK(step_field_game(game, wait) && game->event.active == escape);
  if(escape) face_cui(game, 25, false);
  CHECK(step_field_game(game, wait) && !game->event.active);
}

#define POINT_COUNT(path) (sizeof(path) / sizeof((path)[0]))

static void follow_corridor(FieldGame *game, unsigned destination, const WorldPoint *points, unsigned count) {
  unsigned map = game->objects.map;
  for(unsigned i = 0; i < count; i++) {
    WorldPoint goal = points[i];
    for(unsigned step = 0; step < 2000; step++) {
      WorldPoint p = game->field.player.position;
      if(p.x == goal.x && p.y == goal.y) break;
      Facing d = p.x < goal.x ? FACE_RIGHT : p.x > goal.x ? FACE_LEFT :
                 p.y < goal.y ? FACE_DOWN : FACE_UP;
      game->field.clock.countdown = 255;
      CHECK(step_field_game(game, (FieldControls){.direction=d}));
      if(game->objects.map != map) {
        CHECK(game->objects.map == destination && i+1 == count);
        return;
      }
      CHECK(p.x != game->field.player.position.x || p.y != game->field.player.position.y);
    }
    CHECK(game->field.player.position.x == goal.x && game->field.player.position.y == goal.y);
  }
  CHECK(game->objects.map == destination);
}

static void finish_scene(FieldGame *game, unsigned script) {
  static FieldScreen screen;
  bool seen = false;
  for(unsigned i = 0; i < 400 && (game->event.active || game->talk.visible); i++) {
    if(game->talk.visible && game->talk.cursor.script == script) seen = true;
    if(game->talk.visible || i%8 == 0) CHECK(render_field_game(game, screen));
    /* The subsequent Ginyu encounters use fixed command samples. */
    bool extraPage = game->talk.visible && game->talk.cursor.bank == 2 &&
                     (script == 224 || script == 225);
    bool flashing = game->talk.flashFrame != 0;
    RandomStreams rolls = game->battle.rng;
    CHECK(step_field_game(game, (FieldControls){.direction=FACE_NONE,.interact=game->talk.visible}));
    if(game->soundCue == CUE_END_SWITCH)
      CHECK(game->talk.visible && game->talk.cursor.bank == 2 && game->talk.cursor.position == 5);
    if(flashing || extraPage) game->battle.rng = rolls;
  }
  CHECK(seen && !game->event.active && !game->talk.visible);
}

static void namek_caves(FieldGame *game) {
  const FieldControls up = {.direction=FACE_UP};
  const FieldControls search = {.direction=FACE_UP,.interact=true};
  game->field.player.position = (WorldPoint){1164,1928};
  game->field.camera.position = (WorldPoint){1036,1808};
  unsigned cards = game->inventory.count;
  for(unsigned i = 0; i < 8 && !game->event.active; i++) CHECK(step_field_game(game, up));
  CHECK(game->event.active && game->event.cursor.event == 29);
  finish_scene(game, 217);
  CHECK(game->inventory.count == cards+1 && game->inventory.cards[cards].type == CARD_FOUR_STAR);
  CHECK((game->flags[0]&64) && !game->objects.walkers[1].occupied);
  game->field.player.position = (WorldPoint){820,1908};
  game->field.camera.position = (WorldPoint){692,1788};
  CHECK(step_field_game(game, search) && game->building == 59);
  unsigned before = game->balance;
  game->field.player.position = (WorldPoint){184,131};
  CHECK(step_field_game(game, search));
  finish_scene(game, 218);
  CHECK(game->balance == (before > 941 ? 999 : before+58) && (game->flags[2]&64));
  CHECK(step_field_game(game, search) && !game->event.active);
  finish_scene(game, 49);
  CHECK(game->balance == (before > 941 ? 999 : before+58));
  CHECK(step_field_game(game, (FieldControls){.direction=FACE_NONE,.leave=true}));
  CHECK(game->building < 0);
  game->field.player.position = (WorldPoint){304,2725};
  game->field.camera.position = (WorldPoint){176,2605};
  CHECK(step_field_game(game, up) && game->objects.map == 13);
  const WorldPoint south[] = {{1408,1167},{672,1167},{672,1140}};
  const WorldPoint middle[] = {{523,1148},{523,623},{648,623},{648,436}};
  const WorldPoint north[] = {{648,448},{507,448},{507,303},{568,303},{568,228}};
  const WorldPoint tablet[] = {{568,240},{772,240},{772,512},{1172,512},{1172,632},{1664,632},{1664,324}};
  const WorldPoint back[] = {{1664,632},{1291,632},{1291,752},{1035,752},{1035,1144},{1408,1144},{1408,1513}};
  const WorldPoint east[] = {
    {1664,1167},{1291,1167},{1291,783},{1540,783},{1540,640},
    {1908,640},{1908,832},{1899,832},{1899,932},{1920,931}};
  const WorldPoint west[] = {
    {1899,932},{1899,895},{1908,895},{1908,655},{1547,655},{1547,704},
    {1275,704},{1275,527},{395,527},{395,832},{363,832},{363,932},{384,931}};
  const WorldPoint open[] = {{384,896},{16,896}};
  const WorldPoint *paths[] = {south,middle,north};
  const unsigned lengths[] = {POINT_COUNT(south), POINT_COUNT(middle), POINT_COUNT(north)};
  const unsigned rooms[] = {36,38,41};
  for(unsigned i = 0; i < 3; i++) {
    follow_corridor(game, rooms[i], paths[i], lengths[i]);
    follow_corridor(game, rooms[i], (WorldPoint[]){{128,68}}, 1);
    if(i == 0) {
      CHECK(step_field_game(game, (FieldControls){.direction=FACE_NONE,.toggleFlight=true}));
      CHECK(!game->field.animating);
      CHECK(step_field_game(game, search));
      for(unsigned j = 0; j < 8 && game->talk.prompt != SWITCH_OFFER; j++)
        CHECK(step_field_game(game, (FieldControls){.direction=FACE_NONE,.interact=true}));
      CHECK(game->talk.prompt == SWITCH_OFFER);
      CHECK(step_field_game(game, (FieldControls){.direction=FACE_DOWN}));
      CHECK(step_field_game(game, (FieldControls){.direction=FACE_NONE,.interact=true}));
      CHECK(!game->event.active && !game->talk.visible && !game->training.recentMaps[0]);
    }
    CHECK(step_field_game(game, search));
    finish_scene(game, 224);
    CHECK(game->training.recentMaps[0] == rooms[i]);
    follow_corridor(game, 13, (WorldPoint[]){{128,233}}, 1);
    CHECK(!!(game->flags[19]&64) == (i == 2));
    if(i == 0) {
      /* Insert a wrong switch and repeat the first correct one. */
      follow_corridor(game, 35, (WorldPoint[]){{472,1148},{472,1140}}, 2);
      follow_corridor(game, 35, (WorldPoint[]){{128,68}}, 1);
      CHECK(step_field_game(game, search));
      finish_scene(game, 225);
      CHECK(game->training.recentMaps[0] == 35 && !(game->flags[19]&64));
      follow_corridor(game, 13, (WorldPoint[]){{128,233}}, 1);
      follow_corridor(game, 36, (WorldPoint[]){{672,1148},{672,1140}}, 2);
      follow_corridor(game, 36, (WorldPoint[]){{128,68}}, 1);
      CHECK(step_field_game(game, search));
      finish_scene(game, 224);
      CHECK(!game->training.recentMaps[2] && !(game->flags[19]&64));
      follow_corridor(game, 13, (WorldPoint[]){{128,233}}, 1);
    }
  }
  follow_corridor(game, 13, tablet, POINT_COUNT(tablet));
  CHECK(step_field_game(game, search));
  finish_scene(game, 59);
  CHECK(game->flags[0]&16);
  follow_corridor(game, 11, back, POINT_COUNT(back));
  CHECK(game->training.recentMaps[0] == 41);
  CHECK(step_field_game(game, (FieldControls){.direction=FACE_NONE}));
  for(unsigned i = 0; i < 3; i++) CHECK(!game->training.recentMaps[i]);
  CHECK(game->flags[19]&64);
  game->field.player.position = (WorldPoint){856,981};
  game->field.camera.position = (WorldPoint){728,861};
  CHECK(step_field_game(game, up) && game->objects.map == 12);
  follow_corridor(game, 12, east, POINT_COUNT(east));
  Hero *gohan = game->battle.party.heroes;
  gohan->hp = gohan->ki = 1;
  CHECK(step_field_game(game, search));
  finish_scene(game, 219);
  CHECK(gohan->hp == gohan->maxHp && gohan->ki == gohan->maxKi && (game->flags[2]&1));
  CHECK(step_field_game(game, search));
  finish_scene(game, 95);
  follow_corridor(game, 12, west, POINT_COUNT(west));
  /* Try the same spring without knowledge of the passphrase. */
  game->flags[0] &= ~16;
  CHECK(step_field_game(game, search));
  finish_scene(game, 221);
  CHECK(!(game->flags[19]&128));
  game->flags[0] |= 16;
  CHECK(step_field_game(game, search));
  finish_scene(game, 223);
  CHECK(game->flags[19]&128);
  follow_corridor(game, 15, open, POINT_COUNT(open));
}

static void western_guard(FieldGame *game) {
  static FieldScreen screen;
  const WorldPoint path[] = {{640,240},{523,240},{523,752}};
  CHECK(game->objects.walkers[0].occupied);
  follow_corridor(game, 15, path, POINT_COUNT(path));
  for(unsigned i = 0; i < 16 && !game->event.active; i++)
    CHECK(step_field_game(game, (FieldControls){.direction=FACE_DOWN}));
  CHECK(game->event.active && game->event.cursor.event == 40);
  Encounter *fight = &game->battle.encounter;
  bool fought = false;
  for(unsigned i = 0; i < 600 && game->event.active; i++) {
    FieldControls input = {.direction=FACE_NONE};
    if(fight->phase != NO_BATTLE) {
      CHECK(fight->group == 108 && fight->enemies.slots[0].type == F_APRICO);
      CHECK(fight->storyEscape == ESCAPE_BLOCKED && fight->phase != DEFEAT);
      fought = true;
      input.autoFight = fight->phase == ENTER_COMMANDS;
      input.interact = !input.autoFight;
    }
    CHECK(step_field_game(game, input));
    CHECK(render_field_game(game, screen));
  }
  CHECK(fought && !game->event.active && (game->flags[3]&64));
  CHECK(!game->objects.walkers[0].occupied);
}

static void meet_nail(FieldGame *game) {
  static FieldScreen screen;
  const WorldPoint path[] = {{523,664},{384,664},{384,436}};
  follow_corridor(game, 34, path, POINT_COUNT(path));
  CHECK(game->objects.walkers[0].occupied && game->objects.walkers[1].occupied);
  follow_corridor(game, 34, (WorldPoint[]){{128,200}}, 1);
  CHECK(!game->event.active);
  CHECK(step_field_game(game, (FieldControls){.direction=FACE_UP}));
  CHECK(game->event.active && game->event.cursor.event == 41);
  Encounter *fight = &game->battle.encounter;
  bool intro = false, fought = false, after = false;
  for(unsigned i = 0; i < 600 && game->event.active; i++) {
    FieldControls input = {.direction=FACE_NONE};
    if(game->talk.visible) {
      CHECK(game->talk.cursor.script == (fought ? 230 : 229));
      if(fought) after = true;
      else intro = true;
      input.interact = true;
    } else if(fight->phase != NO_BATTLE) {
      CHECK(intro && fight->group == 109 && fight->enemies.slots[0].type == F_NAIL103);
      CHECK(fight->storyEscape == ESCAPE_BLOCKED && fight->phase != DEFEAT);
      CHECK(game->flags[0]&8);
      CHECK(game->battle.party.saved[PATH_NAIL].type == F_NAIL);
      fought = true;
      input.autoFight = fight->phase == ENTER_COMMANDS;
      input.interact = !input.autoFight;
    }
    CHECK(step_field_game(game, input));
    CHECK(render_field_game(game, screen));
  }
  CHECK(after && !game->event.active);
  CHECK(!game->objects.walkers[0].occupied && !game->objects.walkers[1].occupied);
  follow_corridor(game, 15, (WorldPoint[]){{128,233}}, 1);
  CHECK(!game->objects.walkers[0].occupied);
  follow_corridor(game, 34, (WorldPoint[]){{384,436}}, 1);
  follow_corridor(game, 34, (WorldPoint[]){{128,180}}, 1);
  CHECK(!game->event.active && !game->objects.walkers[0].occupied);
  follow_corridor(game, 15, (WorldPoint[]){{128,233}}, 1);
  const WorldPoint leave[] = {
    {384,448},{500,448},{500,1520},{1012,1520},{1012,1071},
    {1228,1071},{1228,896},{1513,896}
  };
  follow_corridor(game, 19, leave, POINT_COUNT(leave));
  follow_corridor(game, 11, (WorldPoint[]){{128,489}}, 1);
  CHECK(game->field.player.position.x == 600 && game->field.player.position.y == 472);
}

static void grand_elder(FieldGame *game, bool metNail, bool krillinPresent) {
  static FieldScreen screen;
  FieldControls up = {.direction=FACE_UP};
  FieldControls wait = {.direction=FACE_NONE};
  FieldControls leave = {.direction=FACE_NONE,.leave=true};
  game->field.player.position = (WorldPoint){896,544};
  game->field.camera.position = (WorldPoint){768,424};
  unsigned level = game->battle.party.heroes[0].level;
  unsigned cards = game->inventory.count;
  CHECK(step_field_game(game, (FieldControls){.direction=FACE_UP,.interact=true}));
  CHECK(game->event.active && game->event.cursor.event == 44);
  bool greeting = false;
  for(unsigned i = 0; game->event.active && i < 32; i++) {
    if(game->talk.visible) {
      CHECK(game->talk.cursor.script == 231);
      greeting = true;
    }
    CHECK(step_field_game(game, (FieldControls){.direction=FACE_NONE,.interact=game->talk.visible}));
  }
  CHECK(greeting == metNail && game->building == 63);
  for(unsigned visit = 0; visit < 2; visit++) {
    for(unsigned i = 0; i < 60 && !game->event.active; i++) CHECK(step_field_game(game, up));
    CHECK(game->event.active && game->event.cursor.event == 42 && game->field.player.position.y == 119);
    for(unsigned i = 0; i < 150 && game->event.active; i++) {
      CHECK(step_field_game(game, wait));
      CHECK(render_field_game(game, screen));
    }
    CHECK(game->building == 50 && game->field.player.position.y == 120);
    CHECK(step_field_game(game, wait));
    if(!visit) {
      CHECK(game->event.active && game->event.cursor.event == 45);
      unsigned last = 0, pages = 0, flash = 0;
      unsigned expected[] = {232,233,krillinPresent ? 234u : 309u};
      for(unsigned i = 0; game->event.active && i < 400; i++) {
        if(game->talk.visible && last != game->talk.cursor.script) {
          last = game->talk.cursor.script;
          CHECK(pages < 3 && last == expected[pages++]);
        }
        if(game->event.flash.active && game->event.flash.remaining) flash++;
        CHECK(step_field_game(game, (FieldControls){.direction=FACE_NONE,.interact=game->talk.visible}));
        CHECK(render_field_game(game, screen));
      }
      CHECK(pages == 3 && flash == FLASH_FRAMES);
    }
    CHECK(!game->event.active && (game->flags[0]&12) == 12 && (game->flags[19]&32));
    CHECK(game->inventory.count == cards+1 && game->inventory.cards[cards].type == CARD_ONE_STAR);
    CHECK(game->battle.party.heroes[0].level == level+3 && game->battle.party.heroes[0].type == F_GOHAN66);
    unsigned nails = 0;
    for(unsigned i = 0; i < ALLY_SLOTS; i++) {
      Hero *hero = &game->battle.party.heroes[i];
      if(!hero->active) continue;
      CHECK(hero->path != PATH_DENDE && hero->path != PATH_GUEST);
      if(hero->path == PATH_NAIL) nails++;
    }
    CHECK(nails == 1);
    if(visit == 0) {
      for(unsigned i = 0; i < 12 && !game->event.active; i++)
        CHECK(step_field_game(game, (FieldControls){.direction=FACE_DOWN}));
      CHECK(game->event.active && game->event.cursor.event == 43);
      CHECK(game->field.player.position.y == 124);
    } else CHECK(step_field_game(game, leave));
    for(unsigned i = 0; i < 4 && game->event.active; i++) CHECK(step_field_game(game, wait));
    CHECK(game->building == 63);
  }
  CHECK(step_field_game(game, leave));
  CHECK(game->building < 0 && game->objects.map == 11);
  reload_outdoors(game);
  CHECK(step_field_game(game, (FieldControls){.direction=FACE_DOWN}));
  CHECK(game->event.active && game->event.cursor.event == 81);
  finish_scene(game, 354);
  CHECK(game->flags[3]&8);
  for(unsigned i = 0; i < ALLY_SLOTS; i++)
    CHECK(!game->battle.party.heroes[i].active || game->battle.party.heroes[i].path != PATH_NAIL);
  CHECK(step_field_game(game, wait) && !game->event.active);
}

static void check_ship_robot(FieldGame *game) {
  static FieldGame arrival;
  static FieldScreen screen, black;
  const FieldControls yes = {.direction=FACE_NONE,.interact=true};
  const FieldControls cancel = {.direction=FACE_NONE,.leave=true};
  const FieldControls down = {.direction=FACE_DOWN};
  const FieldControls idle = {.direction=FACE_NONE};
  arrival = *game;
  Hero *goku = game->battle.party.heroes;
  for(unsigned choice = 0; choice < 3; choice++) {
    *game = arrival;
    game->field.player.position = (WorldPoint){128,88};
    game->field.player.facing = FACE_UP;
    goku->hp = 6;
    goku->ki = 0;
    CHECK(step_field_game(game,yes) && game->talk.cursor.script == 291);
    CHECK(game->talk.visible && game->talk.prompt == ROBOT_OFFER);
    CHECK(render_field_game(game,screen));
    if(choice == 1) {
      CHECK(step_field_game(game,down) && game->talk.cursor.choice.row == 1);
      CHECK(render_field_game(game,screen));
    }
    CHECK(step_field_game(game,choice == 2 ? cancel : yes));
    if(choice) {
      CHECK(!game->event.active && game->talk.visible && game->talk.prompt == READING);
      CHECK(goku->hp == 6 && !goku->ki);
      CHECK(step_field_game(game,yes) && !game->talk.visible);
      continue;
    }
    CHECK(!game->talk.visible && game->event.active && game->event.cursor.event == 68);
    CHECK(goku->hp == goku->maxHp && goku->ki == goku->maxKi);
    for(unsigned frame = 1; frame <= ROBOT_RECOVERY_FRAMES; frame++) {
      CHECK(step_field_game(game,down) && !game->talk.visible);
      CHECK(game->field.player.position.y == 88);
      if(frame == 1 || frame == 60 || frame == ROBOT_RECOVERY_FRAMES) {
        CHECK(render_field_game(game,screen));
        CHECK((memcmp(black,screen,sizeof screen) == 0) == (frame == 60));
      }
    }
    CHECK(step_field_game(game,idle) && game->talk.visible && game->talk.cursor.script == 292);
    for(unsigned tick = 0; tick < 8 && game->event.active; tick++)
      CHECK(step_field_game(game,game->talk.visible ? yes : idle));
    CHECK(!game->talk.visible && !game->event.active && game->building == 159);
    CHECK(game->balance == arrival.balance && game->flags[16] == arrival.flags[16]);
  }
  *game = arrival;
}

/* Rev 1 full frames, including the two portraits, message and fade.
 * The pursuit capture substituted cue 25 at the same scene dispatcher. */
static void check_namek_scene(FieldGame *game, unsigned cue) {
  static FieldScreen screen;
  static FieldGame skipped;
  static uint8_t hashes[284*64+1];
  bool warning = cue == VEGETA_WARNING;
  unsigned frames = warning ? 111 : 284;
  CHECK(game->event.battleScene.cue == cue);
  skipped = *game;
  CHECK(step_field_game(&skipped,(FieldControls){.direction=FACE_NONE,.leave=true}));
  CHECK(!skipped.event.battleSceneFrame);
  for(unsigned frame = 1; frame <= frames; frame++) {
    unsigned expected = warning && frame >= 84 && frame <= 87 ? 84 : frame;
    CHECK(game->event.battleSceneFrame == expected && render_field_game(game,screen));
    dbz_sha256(&screen[0][0][0],sizeof screen,(char *)hashes+64*(frame-1));
    CHECK(step_field_game(game,(FieldControls){.direction=FACE_NONE,.interact=warning && frame == 87}));
  }
  char digest[65];
  dbz_sha256(hashes,64*frames,digest);
  CHECK(!strcmp(digest,warning ? "619f8bc59fdfe00d2550a9adb8f4e136286d52e8bb78236b7f6b5e5799a44630"
                              : "23b705c502d35b61b370e809c918c90fe0d217b6e09fadb86d9ddf1ebaa734e7"));
  CHECK(!game->event.battleSceneFrame);
  CHECK(!memcmp(&game->event.cursor,&skipped.event.cursor,sizeof game->event.cursor));
  CHECK(!memcmp(&game->battle.rng,&skipped.battle.rng,sizeof game->battle.rng));
  CHECK(!memcmp(&game->battle.encounter,&skipped.battle.encounter,sizeof game->battle.encounter));
}

static void check_form_change(FieldGame *game, BossChange kind) {
  static FieldScreen screen;
  static FieldGame skipped;
  static uint8_t hashes[FRIEZA_FINAL_FRAMES*64+1];
  FieldBattle *b = &game->battle;
  bool final = kind == FRIEZA_FINAL_FORM;
  CHECK(b->form.kind == kind && b->form.page == 1);
  skipped = *game;
  CHECK(step_field_game(&skipped,(FieldControls){.direction=FACE_NONE,.leave=true}));
  CHECK(!skipped.battle.form.kind);
  for(unsigned page = 1; page <= 2; page++) {
    CHECK(b->form.page == page && render_field_game(game,screen));
    CHECK(step_field_game(game,(FieldControls){.direction=FACE_NONE}));
    CHECK(b->form.page == page && !b->form.tick);
    CHECK(step_field_game(game,(FieldControls){.direction=FACE_NONE,.interact=true}));
  }
  for(unsigned tick = 0; tick < form_duration(kind); tick++) {
    CHECK(!b->form.page && b->form.tick == tick && b->form.kind == kind);
    CHECK(render_field_game(game,screen));
    SoundCue cue = CUE_SILENT;
    /* Action $2A on the enemy side. Compare the battle area
     * separately from the dialogue panel for all three changes. */
    dbz_sha256(&screen[0][0][0],168*sizeof screen[0],(char *)hashes+64*tick);
    if(final) {
      if(tick == 136) cue = CUE_AWAKENING;
      if(tick == 221) cue = CUE_END_AWAKENING;
      if(tick == 288) cue = CUE_FINAL_BLAST;
      if(tick == 180 || tick == 400) {
        static FieldGame midway;
        midway = *game;
        CHECK(step_field_game(&midway,(FieldControls){.direction=FACE_NONE,.leave=true}));
        CHECK(!midway.battle.form.kind);
        CHECK(midway.soundCue == (tick == 180 ? CUE_END_AWAKENING : CUE_STOP));
        CHECK(!memcmp(&midway.battle.encounter,&skipped.battle.encounter,sizeof b->encounter));
      }
    } else if(kind == FRIEZA_SECOND_FORM) {
      if(tick == 113) cue = CUE_ARMOR_BREAK;
      if(tick == 241) cue = CUE_AWAKENING;
      if(tick == 609) cue = CUE_END_AWAKENING;
      if(tick == 300) {
        static FieldGame midway;
        midway = *game;
        CHECK(step_field_game(&midway,(FieldControls){.direction=FACE_NONE,.leave=true}));
        CHECK(midway.soundCue == CUE_END_AWAKENING && !midway.battle.form.kind);
        CHECK(midway.talk.visible && midway.talk.cursor.script == 271);
      }
    } else if(tick == 61 || tick == 66) cue = CUE_FORM_CHANGE;
    CHECK(game->soundCue == cue);
    CHECK(step_field_game(game,(FieldControls){.direction=FACE_NONE,.autoFight=true}));
  }
  char digest[65];
  dbz_sha256(hashes,64*form_duration(kind),digest);
  if(final) {
    CHECK(!strcmp(digest,"ebdcf189152965e6d6e484bba5b237bd952484b75011e3b37303218fbeaac672"));
    CHECK(game->talk.visible == skipped.talk.visible && game->battle.encounter.roundCounter == 1);
    CHECK(!game->talk.visible || game->talk.cursor.script == 281);
  } else if(kind == FRIEZA_SECOND_FORM) {
    CHECK(!strcmp(digest,"c7edee5761ac6a6c16bd836fb747df4999e04db92f57d6c8e21b40421c30568c"));
    CHECK(game->talk.visible && game->talk.cursor.script == 271);
    CHECK(skipped.talk.visible && skipped.talk.cursor.script == 271);
  } else {
    CHECK(!strcmp(digest,"8e3f1c54fe643cfd472f556318bbf88a18799c3974b97e3a41c278f3d0df6ef6"));
  }
  CHECK(!b->form.kind && !memcmp(&b->rng,&skipped.battle.rng,sizeof b->rng));
  CHECK(!memcmp(&b->encounter,&skipped.battle.encounter,sizeof b->encounter));
}

static void face_zarbon(FieldGame *game) {
  static FieldScreen screen;
  const FieldControls up = {.direction=FACE_UP};
  game->field.player.position = (WorldPoint){600,469};
  game->field.camera.position = (WorldPoint){472,349};
  CHECK(step_field_game(game, up) && game->objects.map == 19);
  follow_corridor(game, 15, (WorldPoint[]){{128,24}}, 1);
  const WorldPoint north[] = {
    {1291,896},{1291,1024},{1035,1024},{1035,1520},
    {523,1520},{523,367},{640,367},{640,16}
  };
  const WorldPoint springs[] = {
    {372,896},{372,527},{1012,527},{1012,752},
    {1284,752},{1284,1144},{1664,1144},{1664,1513}
  };
  follow_corridor(game, 12, north, POINT_COUNT(north));
  follow_corridor(game, 11, springs, POINT_COUNT(springs));
  CHECK(game->objects.map == 11 && game->event.active && game->event.cursor.event == 46);
  CHECK(game->field.player.position.x == 856 && game->field.player.position.y == 984);
  Encounter *fight = &game->battle.encounter;
  unsigned group = 0, firstExperience = 0;
  bool warning = false;
  unsigned pages = 0, last = 0, approach = 0, descent = 0;
  for(unsigned i = 0; i < 2400 && game->event.active; i++) {
    FieldControls input = {.direction=FACE_NONE};
    if(game->event.battleSceneFrame) {
      CHECK(!warning && pages == 1);
      check_namek_scene(game,VEGETA_WARNING);
      warning = true;
      continue;
    }
    if(game->talk.visible) {
      if(last != game->talk.cursor.script) {
        last = game->talk.cursor.script;
        const unsigned scripts[] = {235,236,237,238,120,352};
        CHECK(pages < 6 && last == scripts[pages]);
        if(last == 238) {
          CHECK(game->objects.walkers[0].occupied && game->objects.walkers[0].id == 48+26);
          CHECK(game->field.player.position.x == 2676 && game->field.player.position.y == 2672);
        }
        pages++;
      }
      input.interact = true;
    } else if(fight->phase != NO_BATTLE) {
      CHECK(fight->storyEscape == ESCAPE_BLOCKED && fight->phase != DEFEAT);
      if(group != fight->group) {
        Enemy *zarbon = &fight->enemies.slots[0];
        CHECK(pages == 2);
        if(!group) {
          const ScriptedBattle *scene = &game->event.battleScene;
          CHECK(scene->kind == SCENE_PAIR && scene->action == 0x1b);
          CHECK(scene->hero == F_GOHAN && scene->enemy == F_VEGETA);
          CHECK(fight->group == 56 && zarbon->type == F_ZARBON && zarbon->hp == 232);
          firstExperience = fight->heroes[0].experience;
          unsigned vegeta = 0;
          for(unsigned j = 0; j < ALLY_SLOTS; j++)
            if(fight->heroes[j].active && fight->heroes[j].path == PATH_VEGETA)
              vegeta += fight->heroes[j].level;
          CHECK(vegeta == 25);
        } else {
          CHECK(group == 56 && fight->group == 57);
          check_form_change(game,ZARBON_CHANGE);
          CHECK(zarbon->type == F_ZARBONCHANGED && zarbon->hp == 320);
          CHECK(fight->heroes[0].experience > firstExperience);
        }
        group = fight->group;
      }
      input.autoFight = fight->phase == ENTER_COMMANDS;
      input.interact = !input.autoFight;
    }
    if(game->event.group.active) {
      if(game->objects.map == 11) approach++;
      else descent++;
    }
    CHECK(step_field_game(game, input));
    CHECK(render_field_game(game, screen));
  }
  CHECK(warning && group == 57 && pages == 6 && !game->event.active);
  CHECK(approach == 117 && descent == 97);
  CHECK(game->building == 159 && game->flags[16] == 5 && (game->flags[0]&2));
  CHECK(game->battle.party.heroes[0].type == F_GOKU57 && game->battle.party.heroes[0].level == 24);
  CHECK(game->battle.party.saved[PATH_VEGETA].active);
  check_ship_robot(game);
  for(unsigned i = 0; i < 9; i++) CHECK(step_field_game(game, up));
  CHECK(game->building == 158);
}

static void piccolos_training(FieldGame *game) {
  CHECK(game->battle.trainingTime == 0);
  static FieldScreen screen;
  const FieldControls confirm = {.direction=FACE_NONE,.interact=true};
  const FieldControls wait = {.direction=FACE_NONE};
  Encounter *fight = &game->battle.encounter;
  for(unsigned i = 0; i < 16; i++)
    CHECK(step_field_game(game, (FieldControls){.direction=FACE_RIGHT}));
  walk_to(game, FACE_UP, 96);
  game->battle.party.heroes[0].hp = 1;
  CHECK(step_field_game(game, confirm));
  bool refused = false;
  for(unsigned i = 0; i < 80 && game->event.active; i++) {
    CHECK(step_field_game(game, game->talk.visible ? confirm : wait));
    if(game->talk.visible && game->talk.cursor.script == 339) refused = true;
  }
  CHECK(refused && !game->event.active);
  recover_at_kais_house(game);
  bool escaped = false;
  for(unsigned visit = 0; visit < 25 && !(game->flags[0]&2); visit++) {
    CHECK(step_field_game(game, confirm));
    CHECK(game->event.active && game->event.cursor.event == 76);
    bool duel = game->training.trainingWins == 3;
    uint8_t elapsed = game->battle.trainingTime;
    for(unsigned tick = 0; tick < 80 && game->event.active && fight->phase == NO_BATTLE; tick++)
      CHECK(step_field_game(game, game->talk.visible ? confirm : wait));
    CHECK(fight->phase == ENTER_COMMANDS && fight->group == (duel ? 82 : 26));
    elapsed++;
    CHECK(game->battle.trainingTime == elapsed);
    if(duel) CHECK(fight->enemies.count == 2 && fight->storyEscape == ESCAPE_GUARANTEED);
    for(unsigned tick = 0; tick < 200 && game->event.active; tick++) {
      FieldControls input = confirm;
      if(fight->phase == ENTER_COMMANDS) {
        input.interact = false;
        input.escape = duel && !escaped;
        input.autoFight = !input.escape;
      }
      if(fight->phase == PARTY_ESCAPED) escaped = true;
      BattlePhase previous = fight->phase;
      CHECK(step_field_game(game, input) && render_field_game(game, screen));
      if(!duel && previous != ENTER_COMMANDS && fight->phase == ENTER_COMMANDS) elapsed++;
      CHECK(game->battle.trainingTime == elapsed);
    }
    CHECK(!game->event.active);
    if(game->battle.party.heroes[0].hp <= 3*(game->battle.party.heroes[0].maxHp/10))
      recover_at_kais_house(game);
  }
  CHECK(escaped && (game->flags[0]&3) == 3);
  static FieldGame beforeFarewell;
  beforeFarewell = *game;
  for(unsigned mask = 0; mask < 8; mask++) {
    *game = beforeFarewell;
    FieldParty *party = &game->battle.party;
    party->saved[PATH_KRILLIN].withdrawn = !(mask&4);
    party->saved[PATH_TSUMURI].withdrawn = !(mask&1);
    party->saved[PATH_MAIMA].withdrawn = !(mask&2);
    const unsigned goodbye[] = {215,216,306,307};
    const unsigned pages[] = {338,129,205,130,213,mask&4 ? 305u : 308u,214,goodbye[mask&3],215};
    unsigned last = 0, seen = 0;
    CHECK(step_field_game(game, confirm));
    for(unsigned tick = 0; tick < 700 && game->event.active; tick++) {
      if(game->talk.visible && last != game->talk.cursor.script) {
        last = game->talk.cursor.script;
        CHECK(seen < 9 && pages[seen++] == last);
      }
      CHECK(step_field_game(game, game->talk.visible ? confirm : wait));
      if(tick%8 == 0 || game->talk.visible) CHECK(render_field_game(game, screen));
    }
    CHECK(!game->event.active && last == 215 && game->objects.map == 11);
    CHECK(seen == (mask&3 ? 9u : 8u));
    CHECK(game->field.player.position.x == 2696 && game->field.player.position.y == 2688);
    CHECK(!game->field.player.flying && party->saved[PATH_PICCOLO].type == F_PICCOLO61);
    CHECK((game->flags[3]&7) == ((mask&3)<<1 | (mask>>2)));
  }
}

/* Move at the normal two pixels per frame, suppressing random encounters. */
static void fly_to(FieldGame *game, const WorldPoint *path, unsigned count) {
  FieldControls toggle = {.direction=FACE_NONE,.toggleFlight=true};
  CHECK(step_field_game(game, toggle));
  for(unsigned leg = 0; leg < count; leg++) {
    WorldPoint goal = path[leg];
    for(unsigned i = 0; i < 1000; i++) {
      WorldPoint at = game->field.player.position;
      if(at.x == goal.x && at.y == goal.y) break;
      Facing facing = at.x < goal.x ? FACE_RIGHT : at.x > goal.x ? FACE_LEFT :
                      at.y < goal.y ? FACE_DOWN : FACE_UP;
      if(game->battle.zoneId) game->field.clock.countdown = 255;
      CHECK(step_field_game(game, (FieldControls){.direction=facing}));
    }
    CHECK(game->field.player.position.x == goal.x && game->field.player.position.y == goal.y);
  }
}

static void fly_route(FieldGame *game, const WorldPoint *path, unsigned count) {
  fly_to(game, path, count);
  FieldControls toggle = {.direction=FACE_NONE,.toggleFlight=true};
  CHECK(step_field_game(game, toggle));
  for(unsigned i = 0; i < 120 && game->field.animating; i++)
    CHECK(step_field_game(game, (FieldControls){.direction=FACE_NONE}));
  CHECK(!game->field.animating && !game->field.player.flying);
}

/* Native 256x240 samples from Rev 1 with Goku, Gohan, Tien, Yamcha
 * and Chiaotzu surviving. Count scene updates, excluding DMA stalls. */
static void check_ending(FieldGame *game) {
  static const struct { unsigned tick; const char *digest; } frames[] = {
    { 169,"3df5c8e092066eb4e9c724be1be4304a1e730a6bf84c3de137396d1a16915644"},
    { 568,"2b17246d9759c14c0ab5ba9241125612d3fa4dc111bc37aaf53936125fb91953"},
    { 968,"ddfc7cbf398ea4e23f556296cf9e432334d172a26a87f31140061db9bb3d872b"},
    {1567,"ef9b6c519079a725f30efa0bb5dcba27e3a4433b3dad53cbb2e07ab32e982dde"},
    {2116,"99b94ec58505764b4dc448fa0a2df62fecdc3bd69246d65a38decfedb1d35a22"},
    {2616,"360e656aba0418840d3f7e43ef62dd3a999844481122d315ff6423a906c20a19"},
    {3515,"dc28c5e6fb044ac5f3c806fcbcf8a294525dda3519fb589e8a10281b859a6be0"},
    {3961,"377508ad23624872ac636fd6cb166f933629f168ea9a0a745d64a5cb5cae5ee8"},
    {4261,"91b867fd9ce5bc80616552fdeb5757735595f8f9741f16b62b1d3c25fa051c03"},
    {5711,"2cca2e55c5186658e5dbfc4a5ce42e13df6c981ec360f5512483b10c7feba9a6"},
    {7261,"b648e9b3f85a3273a91c28f11249c89bba092ef783f6b0cd54e3910d122f1827"},
    {8061,"080be4df5adcd91611ff6a61ed3e4276c575c4f42c040afbe0740536f416a1d9"},
    {END_TITLE_TICK,"293b4770b9f59f499286fa568dc1a22b00c77d2ddbc16581a4531d40af13d9c0"},
  };
  CreditPage page;
  CHECK(!draw_credits(page, CREDIT_PAGES));
  for(unsigned i = 0; i < CREDIT_PAGES; i++) CHECK(draw_credits(page, i));
  for(unsigned i = 0; i < ENDING_PASSAGES; i++) {
    uint8_t data[384];
    size_t length = encode_ending(data, sizeof data, i);
    CHECK(length > 1 && !data[length-1]);
    CHECK(!encode_ending(data, length-1, i));
  }
  CHECK(game->ending && !game->endingTick);
  /* Repeat with Piccolo and Krillin present for their individual passes. */
  game->endingCast = 0x7f;
  /* The final sign holds black, then advances one level every five frames. */
  static FieldScreen sign, faded;
  game->endingTick = END_TITLE_TICK;
  CHECK(render_field_game(game,sign));
  for(unsigned level = 0; level < 16; level++) {
    game->endingTick = END_TITLE_TICK-75+level*5;
    CHECK(render_field_game(game,faded));
    for(unsigned y = 0; y < FIELD_HEIGHT; y++)
      for(unsigned x = 0; x < FIELD_WIDTH; x++)
        for(unsigned c = 0; c < 3; c++)
          CHECK(faded[y][x][c] == sign[y][x][c]*level/15);
  }
  game->endingTick = 568;
  check_screen(game, "89225a9f8f81eb836c82dc72d92a4d164cb7853a068475fae6ebde4a42693f36");
  game->endingTick = 1068;
  check_screen(game, "090742e7ded886be48216dc4ec1b358c9902c27b4ac040d064c0a52a643a6ec8");
  game->endingTick = 0;
  game->endingCast = HOME_GOKU|HOME_GOHAN|HOME_YAMCHA|HOME_TIEN|HOME_CHIAOTZU;
  for(unsigned i = 0; i < POINT_COUNT(frames); i++) {
    while(game->endingTick < frames[i].tick) {
      TextPage text;
      if(game->endingTick >= 256) CHECK(ending_caption(&text, ENDING_VICTORY, game->endingTick-256));
      CHECK(step_field_game(game, (FieldControls){.direction=FACE_NONE}));
    }
    check_screen(game, frames[i].digest);
  }
  CHECK(step_field_game(game, (FieldControls){.direction=FACE_NONE,.interact=true}));
  CHECK(!game->ending && game->objects.map == 0);
}

static void check_super_saiyan(const FieldGame *original) {
  static FieldGame game;
  game = *original;
  Encounter *fight = &game.battle.encounter;
  CHECK(fight->startingAllies >= 3);
  bool vegeta = false;
  for(unsigned i = 1; i < ALLY_SLOTS; i++) {
    Hero *hero = &fight->heroes[i];
    if(!hero_available(hero)) continue;
    if(hero->path == PATH_VEGETA) {
      vegeta = true;
      continue;
    }
    hero->hp = 1;
    hero->power = 1;
  }
  for(unsigned i = 0; i < 300 && game.event.active; i++) {
    bool choose = fight->phase == ENTER_COMMANDS;
    Enemy *frieza = &fight->enemies.slots[0];
    if(fight->heroes[0].type == F_GOKU59) {
      frieza->hp = 1;
      frieza->power = 1;
    } else {
      frieza->hp = 1500;
      fight->heroes[0].hp = 5000;
      for(unsigned j = 1; j < ALLY_SLOTS; j++)
        if(fight->heroes[j].path == PATH_VEGETA) fight->heroes[j].hp = 5000;
    }
    CHECK(step_field_game(&game, (FieldControls){.direction=FACE_NONE,.autoFight=choose,.interact=!choose}));
  }
  CHECK(game.ending && !!(game.endingCast&VEGETA_CHALLENGE) == vegeta);
  CHECK(game.battle.party.heroes[0].type == F_GOKU59);
  if(!vegeta) return;
  /* The reference recording enabled the full cast. Restore the actual
   * party mask before playing through the duel. */
  static const struct { unsigned tick; const char *digest; } frames[] = {
    { 8161,"36c51aed5711722cceb5fdb72c0f39af83ffdf9ee32452c7eeca8b295fc944ae"},
    { 8761,"51e985842ed110de80f39a255b927e9f5dc98aec54bb874c7c8085cd596e170d"},
    { 9461,"f1b7f083e9ef3ea9f835178a1802d49947e8aca22d12c432a599030333f2ed20"},
    {10161,"cba337b9f32b61691572580b3c265c0a4a426782b4e0483828f94d653d144c65"},
    {10761,"5b762255fa1b9748b6aee7cfc82fe078ab8aef96b0b53383fcc9654148bc3890"},
    {10961,"2ad7fd79df083bf4b99ee31ce85ccb6cbfb75db9beba677f7953e2896a72bc96"},
    {11490,"c2deb5d2607003579a77b4bc13debe25b62b3fe707b0f2f9e8feafcab933ed13"},
    {11790,"71a305624b4fdd09339b71072b1f3af6455be51ff9fb59bd16156df2d435f6bc"},
    {11890,"220c116093ebe9710db9018832ac1a9f78e444dc5a3447f0d34d8a220df6419e"},
    {12890,"3ebda3a08257e451545d99e38c30d061424331c9bb789d5f51067cdec3ad2f5b"},
    {13190,"66414b760c69dc5d2ff8cae07c6be2c319fe5db0a2b54834e68be9ef8757a05f"},
    {13490,"270b49130805ee3545c9a78cab39211a4b018add78fb47781481e9116b483e0f"},
    {13890,"b1b9f5e90020ad7f8f38ad20e22fabe0af9d5aa7fdeef6f290e053f2cabc8c66"},
  };
  uint8_t cast = game.endingCast;
  game.endingCast = 0xff;
  for(unsigned i = 0; i < POINT_COUNT(frames); i++) {
    game.endingTick = frames[i].tick;
    check_screen(&game, frames[i].digest);
  }
  game.endingCast = cast;
  game.endingTick = 0;
  static FieldScreen screen;
  while(game.ending) {
    CHECK(game.endingTick < VEGETA_DUEL_TICK);
    if(game.endingTick >= STANDOFF_TICK && !(game.endingTick%16))
      CHECK(render_field_game(&game, screen));
    CHECK(step_field_game(&game, (FieldControls){.direction=FACE_NONE}));
  }
  CHECK(fight->group == 111 && fight->phase == ENTER_COMMANDS);
  CHECK(fight->enemies.slots[0].type == F_VEGETA75 && fight->storyEscape == ESCAPE_BLOCKED);
  for(unsigned i = 0; i < ALLY_SLOTS; i++)
    CHECK(!hero_available(&fight->heroes[i]) || fight->heroes[i].path != PATH_VEGETA);
  CHECK(render_field_game(&game, screen));
  fight->enemies.slots[0].power = fight->enemies.slots[0].hp = 1;
  for(unsigned i = 0; i < 150 && !game.ending; i++) {
    bool choose = fight->phase == ENTER_COMMANDS;
    CHECK(step_field_game(&game, (FieldControls){.direction=FACE_NONE,.autoFight=choose,.interact=!choose}));
  }
  CHECK(game.ending && game.endingTick == HOMECOMING_TICK);
  StarField flight;
  seed_stars(&flight,game.battle.rng.first);
  while(game.endingTick < RETURN_TITLE_TICK) {
    if(!(game.endingTick%16)) CHECK(render_field_game(&game, screen));
    CHECK(step_field_game(&game, (FieldControls){.direction=FACE_NONE}));
    unsigned age = game.endingTick-HOMECOMING_TICK;
    if(age >= SPACE_FLIGHT_START && age < SPACE_FLIGHT_END) {
      move_stars(&flight,(uint8_t)(0x3f0+age-SPACE_FLIGHT_START));
      CHECK(!memcmp(&flight,&game.stars,sizeof flight));
    }
  }
  check_screen(&game, "293b4770b9f59f499286fa568dc1a22b00c77d2ddbc16581a4531d40af13d9c0");
  CHECK(step_field_game(&game, (FieldControls){.direction=FACE_NONE,.interact=true}));
  CHECK(!game.ending && game.objects.map == 0);
}

static void bring_goku_back(FieldGame *game) {
  static FieldScreen screen;
  FieldBattle *battle = &game->battle;
  Encounter *fight = &battle->encounter;
  CHECK(fight->group == 110 && fight->phase == ENTER_COMMANDS && game->battle.encounter.roundCounter == 1);
  CHECK(game->event.cursor.battleStage == 3);
  /* Keep both sides alive until the switch. Leave Frieza wounded. */
  for(unsigned i = 0; i < 300 && !game->chapter.active; i++) {
    fight->enemies.slots[0].hp = 1500;
    for(unsigned j = 0; j < ALLY_SLOTS; j++)
      if(hero_available(&fight->heroes[j])) fight->heroes[j].hp = fight->heroes[j].maxHp;
    bool choose = fight->phase == ENTER_COMMANDS;
    CHECK(step_field_game(game, (FieldControls){.direction=FACE_NONE,.autoFight=choose,.interact=!choose}));
  }
  CHECK(game->chapter.active && game->talk.cursor.script == 135 && fight->phase == NO_BATTLE);
  CHECK(fight->roundCounter == 3);
  CHECK(battle->waitingFrieza.hp == 1500 && (game->flags[1]&1));
  unsigned chamber = 0;
  for(unsigned i = 0; i < 800 && game->chapter.active; i++) {
    if(game->talk.cursor.script == 102) chamber++;
    CHECK(render_field_game(game, screen));
    CHECK(step_field_game(game, (FieldControls){.direction=FACE_NONE,.interact=true}));
  }
  CHECK(chamber >= WAKE_TEXT+WAKE_PAUSE+WAKE_FLIGHT && !game->event.active && !game->chapter.active);
  Hero goku = battle->party.heroes[0];
  CHECK(goku.path == PATH_GOKU && goku.level == 47 && goku.hp == goku.maxHp);
  CHECK(!battle->party.heroes[1].active && battle->party.previousCount >= 1);
  CHECK(game->field.player.position.x == 1968 && game->field.player.position.y == 864);
  CHECK(!battle->zoneId && !game->field.clock.pressure && !battle->frieza.battles);
  reload_outdoors(game);
  const WorldPoint island[] = {{1968,1278},{1546,1278},{1546,1388},{1530,1388},
                               {1530,1528},{1660,1528},{1660,2560},{2048,2560}};
  fly_to(game, island, POINT_COUNT(island));
  CHECK(game->event.active && game->event.cursor.event == 64);
  bool reunion = false, joined = false;
  for(unsigned i = 0; i < 600 && game->event.active; i++) {
    if(game->talk.visible && game->talk.cursor.script == 282) reunion = true;
    bool choose = fight->phase == ENTER_COMMANDS;
    if(choose && !joined) {
      CHECK(reunion && fight->group == 86 && fight->heroes[0].path == PATH_GOKU);
      CHECK(fight->roundCounter == 1);
      CHECK(fight->enemies.slots[0].hp == 1500 && fight->enemies.slots[0].type == F_FRIEZA4);
      check_super_saiyan(game);
      for(unsigned j = 0; j < battle->party.previousCount; j++) {
        CHECK(fight->heroes[j+1].path == battle->party.previousOrder[j]);
        fight->heroes[j+1].power = 3000000;
      }
      joined = true;
    }
    CHECK(step_field_game(game, (FieldControls){.direction=FACE_NONE,.autoFight=choose,.interact=!choose}));
    CHECK(render_field_game(game, screen));
  }
  CHECK(joined && !game->event.active && !(game->flags[1]&1));
  check_ending(game);
}

static void pursue_frieza(FieldGame *game) {
  static FieldGame fourthForm;
  static FieldScreen screen;
  FieldBattle *battle = &game->battle;
  Encounter *fight = &battle->encounter;
  bool dende = false;
  for(unsigned j = 0; j < ALLY_SLOTS; j++)
    if(hero_available(&battle->party.heroes[j]) && battle->party.heroes[j].path == PATH_DENDE)
      dende = true;
  CHECK(game->flags[0]&1);
  for(unsigned visit = 1; visit <= 4; visit++) {
    /* Expedite the encounter clock, but earn each interruption by
     * completing ordinary field encounters through the command menu. */
    unsigned ordinary = 0;
    for(unsigned roll = 0; roll < 6 && !game->event.active; roll++) {
      game->field.clock.countdown = 0;
      game->field.clock.pressure = 15;
      game->tick = 1;
      CHECK(step_field_game(game, (FieldControls){.direction=FACE_DOWN}));
      if(game->event.active) break;
      CHECK(fight->phase != NO_BATTLE && battle->frieza.battles == ++ordinary);
      for(unsigned j = 0; j < ALLY_SLOTS; j++)
        if(fight->heroes[j].path < PATH_DENDE) fight->heroes[j].power = 3000000;
      for(unsigned i = 0; i < 500 && fight->phase != NO_BATTLE; i++) {
        bool choose = fight->phase == ENTER_COMMANDS;
        CHECK(fight->phase != DEFEAT);
        CHECK(step_field_game(game, (FieldControls){.direction=FACE_NONE,
                              .autoFight=choose,.interact=!choose}));
      }
      CHECK(fight->phase == NO_BATTLE);
    }
    CHECK(ordinary >= 3 && ordinary <= 5);
    CHECK(game->event.active && game->event.cursor.event == (visit == 4 ? 63u : 61u));
    unsigned last = 0, scenes = 0;
    bool transformed = false;
    for(unsigned i = 0; i < 2000 && game->event.active; i++) {
      if(battle->form.kind) {
        CHECK(visit == 4 && last == 85 && !transformed);
        check_form_change(game,FRIEZA_FINAL_FORM);
        transformed = true;
      }
      FieldControls input = {.direction=FACE_NONE,.interact=true};
      if(game->talk.visible) {
        unsigned script = game->talk.cursor.script;
        CHECK(script >= 279 && script <= 281);
        scenes |= 1u<<(script-279);
      } else if(game->event.intro.active) {
        input.interact = false;
      } else if(fight->phase != NO_BATTLE && !game->event.intro.active) {
        if(fight->group != last) {
          CHECK(fight->group == (visit < 4 ? 89u : last == 85 ? 110u : 85u));
          last = fight->group;
          if(last == 110) {
            fourthForm = *game;
            fight->enemies.slots[0].hp = 1;
          }
          for(unsigned j = 0; j < ALLY_SLOTS; j++) {
            if(last == 110) CHECK(fight->heroes[j].path != PATH_DENDE);
            if(fight->heroes[j].path < PATH_DENDE) fight->heroes[j].power = 3000000;
          }
        }
        CHECK(fight->phase != DEFEAT && fight->storyEscape == ESCAPE_BLOCKED);
        input.autoFight = fight->phase == ENTER_COMMANDS;
        input.interact = !input.autoFight;
      }
      CHECK(step_field_game(game, input));
      CHECK(render_field_game(game, screen));
    }
    CHECK(transformed == (visit == 4));
    CHECK(!game->event.active && last == (visit < 4 ? 89u : 110u));
    CHECK(!battle->frieza.battles && battle->frieza.interceptions == visit%4);
    CHECK(scenes == (visit < 4 ? 0u : dende ? 7u : 3u));
  }
  WorldPoint end = game->field.player.position;
  CHECK(abs(end.x-2176) < 4 && abs(end.y-2688) < 4);
  CHECK(game->field.player.facing == FACE_UP && !(game->flags[2]&0xc0));
  CHECK(game->ending);
  *game = fourthForm;
  bring_goku_back(game);
}

static void challenge_guards(FieldGame *game) {
  static FieldScreen screen;
  const WorldPoint route[] = {{1656,1278},{1546,1278},{1546,1388},{1530,1388},
                              {1530,1528},{1636,1528},{1636,1440}};
  fly_route(game, route, POINT_COUNT(route));
  for(unsigned i = 0; i < 50 && !game->event.active; i++)
    CHECK(step_field_game(game, (FieldControls){.direction=FACE_UP}));
  CHECK(game->event.active && game->event.cursor.event == 62);
  unsigned wave = 0, last = 0;
  bool transform = false, escaped = false;
  const unsigned groups[] = {75,70,72,89};
  for(unsigned i = 0; i < 1500 && game->event.active; i++) {
    FieldControls input = {.direction=FACE_NONE,.interact=true};
    Encounter *fight = &game->battle.encounter;
    if(game->talk.visible) {
      if(game->talk.cursor.script == 154) {
        CHECK(fight->group == 89 && fight->enemies.slots[0].type == F_FRIEZA100);
        transform = true;
      }
      if(game->talk.cursor.script == 278) escaped = true;
    } else if(fight->phase != NO_BATTLE) {
      if(fight->group != last) {
        CHECK(wave < 4 && groups[wave++] == fight->group);
        last = fight->group;
        for(unsigned j = 0; j < ALLY_SLOTS; j++)
          if(fight->heroes[j].path < PATH_DENDE) fight->heroes[j].power = 2500000;
      }
      CHECK(fight->phase != DEFEAT && fight->storyEscape == ESCAPE_BLOCKED);
      input.autoFight = fight->phase == ENTER_COMMANDS;
      input.interact = !input.autoFight;
    }
    CHECK(step_field_game(game, input));
    CHECK(render_field_game(game, screen));
  }
  CHECK(wave == 4 && transform && escaped && !game->event.active);
  CHECK((game->flags[2]&0xfc) == 0xfc);
}

static void meet_survivors(FieldGame *game, bool piccolo) {
  static FieldGame before, normal;
  static FieldScreen screen;
  FieldParty *party = &game->battle.party;
  const WorldPoint route[] = {{896,1280},{1532,1280},{1532,1274},{1540,1274},
                              {1540,1184},{1656,1184}};
  fly_route(game, route, POINT_COUNT(route));
  for(unsigned i = 0; i < 12; i++)
    CHECK(step_field_game(game, (FieldControls){.direction=FACE_UP}));
  CHECK(step_field_game(game, (FieldControls){.direction=FACE_NONE,.interact=true}));
  CHECK(game->talk.visible && game->talk.cursor.script == 262);
  before = *game;
  for(unsigned trial = 0; trial < (piccolo ? 3u : 1u); trial++) {
    *game = before;
    /* Force the earlier Nail flag only for the special level-48 form. */
    if(trial == 2) game->flags[19] |= 4;
    unsigned cards = game->inventory.count;
    bool asked = false, event = false;
    unsigned last = 0;
    for(unsigned i = 0; i < 700 && (game->talk.visible || game->event.active); i++) {
      FieldControls input = {.direction=FACE_NONE,.interact=true};
      if(game->event.active) {
        CHECK(game->event.cursor.event == 60);
        event = true;
      }
      if(game->talk.visible) last = game->talk.cursor.script;
      if(game->talk.prompt == DENDE_OFFER) {
        if(trial == 1 && !asked) input = (FieldControls){.direction=FACE_DOWN};
        asked = true;
      }
      CHECK(step_field_game(game, input));
      CHECK(render_field_game(game, screen));
    }
    CHECK(event && !game->event.active && !game->talk.visible && asked == piccolo);
    if(piccolo) {
      CHECK(last == (trial == 0 ? 268u : trial == 1 ? 270u : 269u));
      CHECK((game->flags[2]&3) == 3);
      CHECK(!game->objects.walkers[0].occupied && !game->objects.walkers[1].occupied);
      bool dende = false;
      for(unsigned i = 0; i < ALLY_SLOTS; i++)
        if(hero_available(&party->heroes[i]) && party->heroes[i].path == PATH_DENDE) dende = true;
      CHECK(dende == (trial == 1));
      CHECK(party->heroes[0].level == (trial == 0 ? 47 : trial == 1 ? 45 : 48));
      if(trial == 2) CHECK(party->heroes[0].type == F_PICCOLO62 && party->heroes[0].level == 48);
    } else {
      CHECK(last == 263 && game->inventory.count == cards+2);
      CHECK(game->inventory.cards[cards].type == CARD_GRAND_ELDER);
      CHECK(game->inventory.cards[cards+1].type == CARD_PICCOLO);
    }
    if(!trial) normal = *game;
  }
  *game = normal;
  challenge_guards(game);
  pursue_frieza(game);
}

static void return_to_frieza(FieldGame *game, bool fuse) {
  static FieldScreen screen;
  FieldParty *party = &game->battle.party;
  CHECK(step_field_game(game, (FieldControls){.direction=FACE_NONE,.toggleFlight=true}));
  for(unsigned i = 0; i < 1800 && !game->event.active; i++) {
    FieldControls input = {.direction=FACE_NONE};
    WorldPoint at = game->field.player.position;
    game->field.clock.countdown = 255;
    if(!game->field.animating) {
      if(!game->field.player.flying) {
        if(fuse && at.y <= 1136) input.interact = true;
        else input.direction = FACE_UP;
      } else if(at.y > 1152) input.direction = FACE_UP;
      else if(!fuse && at.y > 660) input.direction = at.x > 896 ? FACE_LEFT : FACE_UP;
      else if(at.x > (fuse ? 632 : 584)) input.direction = FACE_LEFT;
      else input.toggleFlight = true;
    }
    CHECK(step_field_game(game, input));
  }
  CHECK(game->event.active && game->event.cursor.event == (fuse ? 55 : 57));
  unsigned flicker = 0;
  bool first = false, second = false, transformed = false, landed = false, grew = false;
  for(unsigned i = 0; i < 1600 && game->event.active; i++) {
    FieldControls input = {.direction=FACE_NONE,.interact=true};
    Encounter *fight = &game->battle.encounter;
    if(game->battle.form.kind) {
      CHECK(first && !grew && fight->group == 84);
      check_form_change(game,FRIEZA_SECOND_FORM);
      grew = true;
    }
    if(game->event.walkerEffect.remaining) flicker++;
    if(game->talk.visible) {
      if(game->talk.cursor.script == 271) transformed = true;
      if(game->talk.cursor.script == 260 || game->talk.cursor.script == 314) {
        CHECK(game->talk.cursor.script == (fuse ? 260 : 314));
        CHECK(game->look.playerKind == 2);
        for(unsigned slot = 0; slot < WALKER_SLOTS; slot++) {
          const WorldObject *walker = &game->objects.walkers[slot];
          CHECK(!walker->occupied || (walker->id != 48+45 && walker->id != 48+46));
        }
      }
      if(game->talk.cursor.script == 261) landed = true;
    } else if(fight->phase != NO_BATTLE) {
      CHECK(fight->group == 83 || fight->group == 84);
      CHECK(fight->storyEscape == ESCAPE_BLOCKED && fight->phase != DEFEAT);
      if(fight->group == 83) {
        CHECK(fight->heroes[0].path == (fuse ? PATH_GOHAN : PATH_PICCOLO));
        if(!first) {
          const Hero *piccolo = &party->saved[PATH_PICCOLO];
          CHECK(piccolo->level == (fuse ? 43 : 37));
          CHECK(piccolo->power == (fuse ? 1001000u : 190000u));
        }
        first = true;
      } else {
        CHECK(fight->enemies.slots[0].type == F_FRIEZA2);
        second = true;
      }
      for(unsigned j = 0; j < ALLY_SLOTS; j++)
        if(fight->heroes[j].path < PATH_DENDE) fight->heroes[j].power = 1500000;
      input.autoFight = fight->phase == ENTER_COMMANDS;
      input.interact = !input.autoFight;
    }
    CHECK(step_field_game(game, input));
    CHECK(render_field_game(game, screen));
  }
  CHECK(first && second && grew && transformed && landed && !game->event.active);
  CHECK(flicker == (fuse ? 64u : 0u));
  CHECK(game->flags[2] == 0xc0 && !game->look.overridePlayer);
  CHECK(party->heroes[0].path == (fuse ? PATH_GOHAN : PATH_PICCOLO));
  CHECK(game->training.sessionsLeft == 15);
  CHECK(game->objects.map == 24 && game->field.player.position.x == 896 &&
        game->field.player.position.y == 2008);
  reload_outdoors(game);
  meet_survivors(game, !fuse);
}

static void face_frieza(FieldGame *game, bool vegeta) {
  static FieldScreen screen;
  FieldParty *party = &game->battle.party;
  if(!vegeta) {
    for(unsigned i = 0; i < ALLY_SLOTS; i++)
      if(party->heroes[i].path == PATH_VEGETA) party->heroes[i].hp = 0;
  }
  CHECK(step_field_game(game, (FieldControls){.direction=FACE_NONE,.toggleFlight=true}));
  for(unsigned i = 0; i < 1600 && !game->event.active; i++) {
    WorldPoint at = game->field.player.position;
    game->field.clock.countdown = 255;
    FieldControls input = {.direction=FACE_NONE};
    if(!game->field.animating) {
      if(at.y > 1200) input.direction = at.x < 1152 ? FACE_RIGHT : FACE_UP;
      else if(at.x > 896) input.direction = FACE_LEFT;
      else if(at.y > 580 || !game->field.player.flying) input.direction = FACE_UP;
      else input.toggleFlight = true;
    }
    CHECK(step_field_game(game, input));
  }
  CHECK(game->event.active && game->event.cursor.event == 54);
  CHECK(!game->field.player.flying);
  bool intro = false, fought = false, piccolo = false;
  static FieldGame beforeFight;
  for(unsigned i = 0; i < 600 && game->event.active; i++) {
    FieldControls input = {.direction=FACE_NONE,.interact=true};
    Encounter *fight = &game->battle.encounter;
    if(game->talk.visible) {
      if(game->event.cursor.event == 54) {
        CHECK(game->talk.cursor.script == (vegeta ? 252 : 367));
        intro = true;
      }
      if(game->talk.cursor.script == 257) piccolo = true;
    } else if(fight->phase != NO_BATTLE) {
      CHECK(fight->group == 83 && fight->storyEscape == ESCAPE_BLOCKED);
      CHECK(fight->enemies.slots[0].type == F_FRIEZA1);
      if(!fought) {
        beforeFight = *game;
        CHECK(fight->enemies.slots[0].hp == 500);
        /* A weak Gohan falls before his companions. */
        fight->heroes[0].hp = 1;
        for(unsigned j = 0; j < 100 && fight->phase != DEFEAT; j++) {
          bool autoFight = fight->phase == ENTER_COMMANDS;
          CHECK(step_field_game(game, (FieldControls){.direction=FACE_NONE,.autoFight=autoFight,
                                                     .interact=!autoFight}));
        }
        CHECK(fight->phase == DEFEAT && !fight->heroes[0].hp);
        *game = beforeFight;
        /* Match the boosted party used in the Rev 1 victory trace. */
        for(unsigned j = 0; j < ALLY_SLOTS; j++)
          if(fight->heroes[j].path < PATH_DENDE) fight->heroes[j].power = 1300000;
      }
      CHECK(fight->phase != DEFEAT);

      fought = true;
      input.autoFight = fight->phase == ENTER_COMMANDS;
      input.interact = !input.autoFight;
    }
    CHECK(step_field_game(game, input));
    CHECK(render_field_game(game, screen));
  }
  CHECK(intro && fought && piccolo && !game->event.active);
  CHECK(game->field.player.position.x == 2240 && game->field.player.position.y == 1256);
  CHECK(party->heroes[0].path == PATH_PICCOLO && hero_available(&party->heroes[0]));
  CHECK(game->look.overridePlayer && game->look.playerKind == 2);
  CHECK(story_party_count(party) == (vegeta ? 1 : 2));
  if(!vegeta) {
    CHECK(party->heroes[1].path == PATH_KRILLIN && hero_available(&party->heroes[1]));
    CHECK(party->heroes[1].hp == party->heroes[1].maxHp);
  }
  return_to_frieza(game, vegeta);
}

static void summon_porunga(FieldGame *game) {
  static FieldScreen screen;
  static FieldGame checkpoint;
  CHECK(step_field_game(game, (FieldControls){.direction=FACE_NONE}));
  CHECK(game->event.active && game->event.cursor.event == 52);
  checkpoint = *game;
  for(unsigned trial = 0; trial < 3; trial++) {
    *game = checkpoint;
    if(!trial) game->flags[3] |= 2; /* Extra visitor after the duel. */
    if(trial == 2) {
      for(unsigned i = 0; i < ALLY_SLOTS; i++) {
        Hero *member = &game->battle.party.heroes[i];
        if(member->path == PATH_KRILLIN) member->hp = 0;
      }
    }
    bool pursuit = false, duel = false, wish = false, landing = false, choice = false;
    bool ship = false, visitor = false, aftermath = false, returned = false;
    unsigned last = 0;
    for(unsigned i = 0; i < 2900 && game->event.active; i++) {
      FieldControls input = {.direction=FACE_NONE,.interact=true};
      Encounter *fight = &game->battle.encounter;
      if(game->event.battleSceneFrame) {
        CHECK(!pursuit && !duel);
        check_namek_scene(game,NAIL_PURSUIT);
        pursuit = true;
        continue;
      }
      if(fight->phase != NO_BATTLE) {
        const ScriptedBattle *scene = &game->event.battleScene;
        CHECK(scene->kind == SCENE_PAIR && scene->action == 0x1a);
        CHECK(scene->hero == F_NAIL && scene->enemy == F_FRIEZA1);
        CHECK(fight->group == 87 && fight->storyEscape == ESCAPE_BLOCKED);
        CHECK(fight->heroes[0].path == PATH_NAIL && !fight->heroes[1].active);
        CHECK(fight->enemies.slots[0].type == F_FRIEZA78);
        duel = true;
        input.autoFight = fight->phase == ENTER_COMMANDS;
        input.interact = !input.autoFight;
        if(fight->phase == DEFEAT) game->event.rounds = trial ? 6 : 5;
      }
      if(game->talk.visible && game->talk.cursor.script != last) {
        last = game->talk.cursor.script;
        const SceneActor *actors = game->event.cast.actors;
        if(game->event.cursor.fieldStage == 1 && !ship) {
          unsigned n = 0;
          while(n < SCENE_ACTORS && actors[n].present && actors[n].kind != 54) n++;
          CHECK(n == 5 && actors[n].motion.position.y == 860);
          CHECK(game->flags[0] & (1u << PATH_KRILLIN));
          ship = true;
        }
        if(last == 247) {
          CHECK(game->event.cursor.fieldStage == 2 && actors[1].kind == 39);
        }
        if(last == 248) {
          CHECK(game->event.cursor.fieldStage == 3 && actors[1].kind == 40);
          CHECK(actors[0].motion.position.y == 1136 && actors[1].motion.position.y == 1152);
          aftermath = true;
        }
        if(last == 361) {
          CHECK(actors[2].present && actors[2].kind == 7);
          visitor = true;
        }
        if(last == 313) {
          CHECK(game->event.cursor.fieldStage == 4 && actors[0].kind == 41);
          returned = true;
        }
        if(last == 172) wish = true;
      }
      if(game->talk.prompt == THIRD_WISH) {
        if(trial == 2 && !choice) input = (FieldControls){.direction=FACE_DOWN};
        choice = true;
      }
      if(game->event.cursor.event == 53) landing = true;
      CHECK(step_field_game(game, input));
      CHECK(render_field_game(game, screen));
    }
    CHECK(ship && aftermath && returned && visitor == !trial);
    CHECK(pursuit && duel && wish && landing && !game->event.active && choice == (trial != 0));
    CHECK(game->training.sessionsLeft == 12);
    CHECK(game->objects.map == 22 && game->field.player.position.x == 1136 &&
          game->field.player.position.y == 2480 && !game->field.player.flying);
    reload_outdoors(game);
    CHECK(game->battle.party.heroes[0].path == PATH_GOHAN);
    CHECK(game->battle.party.heroes[trial == 2 ? 5 : 6].path == PATH_DENDE);
    CHECK(game->inventory.count == checkpoint.inventory.count-7+(trial != 0));
    if(trial) CHECK(game->inventory.cards[game->inventory.count-1].type ==
                    (trial == 1 ? CARD_PORUNGA : CARD_TAIL));
    if(trial) face_frieza(game, trial == 1);
  }
}

static void defeat_copy_man(FieldGame *game, bool alternate) {
  static FieldScreen screen, empty, disguise;
  unsigned frames[2] = {0};
  unsigned rises = 0;
  bool fought = false, revealed = false, explained = false;
  unsigned awarded = 0, cards = game->inventory.count;
  for(unsigned i = 0; i < 1200 && game->event.active; i++) {
    FieldControls input = {.direction=FACE_NONE,.interact=true};
    Encounter *fight = &game->battle.encounter;
    if(fight->phase != NO_BATTLE) {
      CHECK(fight->group == 88 && fight->storyEscape == ESCAPE_BLOCKED);
      CHECK(fight->enemies.slots[0].type == F_FRIEZA99 && fight->phase != DEFEAT);
      fought = true;
      input.autoFight = fight->phase == ENTER_COMMANDS;
      input.interact = !input.autoFight;
    }
    if(game->objects.walkers[0].kind == 7) revealed = true;
    if(game->talk.visible && game->talk.cursor.script == 310) explained = true;
    if(game->talk.visible && game->talk.cursor.script == 242) {
      CHECK(game->talk.offer == 0x1022+awarded);
      CHECK(game->event.cursor.number[0] == 130+awarded);
      awarded++;
    }
    FieldEvent *event = &game->event;
    bool rising = event->walkerEffect.active && event->walkerEffect.remaining &&
                  event->walkerEffect.op == STORY_RAISE_WALKER;
    unsigned before = game->objects.walkers[0].position.y;
    unsigned frame = event->intro.fadeFrame;
    CHECK(step_field_game(game, input));
    CHECK(render_field_game(game, screen));
    if(rising) {
      CHECK(game->objects.walkers[0].position.y+6u == before);
      rises++;
    }
    if(event->intro.active && event->intro.fadeFrame && frame != event->intro.fadeFrame) {
      FadeDirection direction = event->intro.fadeDirection;
      CHECK(alternate && event->intro.enemies && fight->phase == NO_BATTLE);
      CHECK(direction == FADE_IN || direction == FADE_OUT);
      frames[direction]++;
      CHECK(event->intro.fadeFrame == frames[direction]);
      CHECK(event->intro.revealType == (direction == FADE_OUT ? F_FRIEZA99 : F_COPYMAN));
      const EnemyArt *art = &game->battle.art[0];
      unsigned mask = sprite_fade.masks[direction][frames[direction]-1];
      for(unsigned tile = 0; tile < art->count; tile++)
        for(unsigned y = 0; y < 8; y++)
          for(unsigned x = 0; x < 8; x++)
            CHECK(art->pixels[tile][y][x] == ((mask & (128u>>x)) ?
                  event->intro.original.pixels[tile][y][x] : 0));
      if(direction == FADE_OUT && frames[direction] == 1) memcpy(disguise,screen,sizeof disguise);
      if(direction == FADE_OUT && frames[direction] == STORY_FADE_FRAMES) {
        memcpy(empty,screen,sizeof empty);
        CHECK(memcmp(empty,disguise,sizeof empty));
      }
      if(direction == FADE_IN && frames[direction] == 1) CHECK(!memcmp(screen,empty,sizeof empty));
      if(direction == FADE_IN && frames[direction] == STORY_FADE_FRAMES)
        CHECK(memcmp(screen,empty,sizeof empty) && memcmp(screen,disguise,sizeof disguise));
    }
  }
  CHECK(!game->event.active && fought && revealed && explained);
  CHECK(rises == (alternate ? 96u : 0u) && !game->event.intro.active);
  CHECK(frames[FADE_IN] == (alternate ? STORY_FADE_FRAMES : 0));
  CHECK(frames[FADE_OUT] == frames[FADE_IN]);
  CHECK(awarded == 6 && game->inventory.count == cards+7);
  CHECK(game->inventory.cards[cards].type == TECHNIQUE_CARD);
  for(unsigned i = 0; i < 7; i++) {
    CHECK(game->inventory.cards[i ? cards+i : cards-1].type == CARD_ONE_STAR+i);
    CHECK(!game->objects.walkers[i].occupied);
  }
  CHECK((game->flags[3]&4) && (game->flags[1]&4));
}

static void collect_dragon_balls(FieldGame *game) {
  static FieldGame checkpoint;
  const WorldPoint entrance[] = {{1976,872},{1787,872},{1787,767},{1840,767},{1840,680}};
  const WorldPoint cave[] = {
    {384,240},{311,240},{311,256},{251,256},{251,512},{756,512},{756,1264},
    {523,1264},{523,1536},{352,1536},{352,1501}
  };
  const WorldPoint exitPath[] = {
    {352,1536},{516,1536},{516,1295},{756,1295},{756,527},{523,527},
    {523,295},{515,295},{515,255},{384,255},{384,16}
  };
  follow_corridor(game, 17, entrance, POINT_COUNT(entrance));
  follow_corridor(game, 17, cave, POINT_COUNT(cave));
  for(unsigned i = 0; i < 5 && !game->event.active; i++)
    CHECK(step_field_game(game, (FieldControls){.direction=FACE_UP}));
  CHECK(game->event.active && game->event.cursor.event == 51);
  CHECK(game->field.player.position.y == 1500);
  checkpoint = *game;
  game->flags[3] |= 2;
  defeat_copy_man(game,true);
  *game = checkpoint;
  defeat_copy_man(game,false);
  follow_corridor(game, 16, exitPath, POINT_COUNT(exitPath));
  CHECK(game->field.player.position.x == 1848 && game->field.player.position.y == 688);
  summon_porunga(game);
}

static void face_captain(FieldGame *game) {
  static FieldScreen screen;
  game->field.player.position = (WorldPoint){1920,896};
  game->field.camera.position = (WorldPoint){1792,776};
  CHECK(step_field_game(game, (FieldControls){.direction=FACE_NONE}));
  CHECK(game->event.active && game->event.cursor.event == 50);
  bool changed = false, duel = false, rematch = false, landing = false;
  unsigned corridor = 0, exterior = 0;
  unsigned group = game->flags[3]&16 ? 79 : 80;
  unsigned exteriorBudget = BOARD_TRANSFER+SHIP_EXIT+BOARD_TEXT+SHIP_EXTERIOR_TEXT;
  for(unsigned i = 0; i < 2000+exteriorBudget && game->event.active; i++) {
    FieldControls input = {.direction=FACE_NONE,.interact=true};
    Encounter *fight = &game->battle.encounter;
    if(game->talk.visible && game->talk.cursor.script == 365) landing = true;
    if(game->chapter.directScene == 17 && game->talk.cursor.script == 163 &&
       !game->talk.visible && game->tick) corridor++;
    if(game->chapter.directScene == 17 && game->talk.cursor.script == 165) exterior++;
    if(fight->phase != NO_BATTLE) {
      if(fight->group == 81) {
        if(!duel) {
          CHECK(fight->heroes[0].path == PATH_GOKU && !fight->heroes[1].active);
          CHECK(fight->enemies.slots[0].type == F_GINYU);
          /* Losing before the exchange sends the waiting party against
           * the original captain. Resume from the same duel afterward. */
          static FieldGame start;
          start = *game;
          fight->phase = DEFEAT;
          CHECK(step_field_game(game, input));
          CHECK(fight->group == group+25 && fight->heroes[0].path == PATH_GOHAN);
          CHECK(fight->enemies.slots[1].type == F_GINYU);
          CHECK(game->event.intro.active && game->talk.visible && game->talk.cursor.script == 364);
          for(unsigned page = 0; page < 16 && game->talk.visible; page++) {
            CHECK(render_field_game(game, screen));
            CHECK(step_field_game(game, input));
          }
          CHECK(!game->talk.visible && fight->phase == ENTER_COMMANDS);
          *game = start;
          duel = true;
        }
        if(fight->phase == BODY_CHANGED) {
          CHECK(fight->heroes[0].type == F_GINYU && fight->heroes[0].hp == 10);
          changed = true;
        }
      } else {
        CHECK(fight->group == group && fight->heroes[0].path == PATH_GOHAN);
        CHECK(fight->enemies.slots[1].type == F_GINYU98);
        CHECK(fight->enemies.slots[2].type == (group == 79 ? F_JEICE : F_BURTER));
        if(!rematch)
          CHECK(game->event.intro.active && game->talk.visible && game->talk.cursor.script == 363);
        rematch = true;
      }
      CHECK(fight->phase != DEFEAT && fight->storyEscape == ESCAPE_BLOCKED);
      input.autoFight = !game->talk.visible && fight->phase == ENTER_COMMANDS;
      input.interact = !input.autoFight;
    }
    /* Keep the recorded battle rolls independent of the number of
     * confirmation presses spent on the rematch introduction. */
    bool reading = game->talk.visible && game->talk.cursor.script == 363;
    RandomStreams rolls = game->battle.rng;
    CHECK(step_field_game(game, input));
    if(reading) game->battle.rng = rolls;
    CHECK(render_field_game(game, screen));
  }
  CHECK(duel && changed && rematch && !game->event.active);
  CHECK(landing == ((game->flags[2]&4) != 0) && corridor == 319);
  CHECK(exterior >= SHIP_EXTERIOR_TEXT+SHIP_EXIT);
  CHECK(game->field.player.position.x == 1976 && game->field.player.position.y == 856);
  unsigned held = game->inventory.count;
  CHECK(held >= 3 && game->inventory.cards[held-1].type == CARD_ONE_STAR);
  CHECK(game->inventory.cards[held-3].type == CARD_SCOUTER_B);
  CHECK(game->inventory.cards[held-2].type == (group == 79 ? FULL_RECOVERY_CARD : CARD_TURTLE));
  CHECK(game->battle.party.saved[PATH_GOKU].type == F_GOKU57);
  CHECK(game->battle.party.heroes[0].path == PATH_GOHAN && !(game->flags[1]&4));
}

static void face_second_pair(FieldGame *game) {
  static FieldGame checkpoint;
  static FieldScreen screen;
  checkpoint = *game;
  for(unsigned route = 0; route < 3; route++) {
    *game = checkpoint;
    if(route) {
      game->field.player.position.x = 383;
      game->field.camera.position.x = 255;
      game->field.player.flying = route == 2;
    }
    for(unsigned i = 0; i < 80 && !game->event.active; i++)
      CHECK(step_field_game(game, (FieldControls){.direction=route ? FACE_NONE : FACE_UP}));
    CHECK(game->event.active && game->event.cursor.event == (route ? 49 : 48));
    /* Vary the first command frame to cover all three survivor flags
     * with Vegeta's round-opening decisions enabled. */
    const unsigned delays[] = {6,6,4};
    unsigned wait = delays[route];
    bool fought = false, flanked = false, arrival = false;
    for(unsigned i = 0; i < 1200 && game->event.active; i++) {
      FieldControls input = {.direction=FACE_NONE,.interact=true};
      if(game->talk.visible && game->talk.cursor.script == 239) flanked = true;
      if(game->talk.visible && game->talk.cursor.script == 365) arrival = true;
      Encounter *fight = &game->battle.encounter;
      if(fight->phase != NO_BATTLE) {
        CHECK(fight->group == 78 && fight->storyEscape == ESCAPE_BLOCKED);
        if(fight->phase == ENTER_COMMANDS && wait) {
          wait--;
          CHECK(step_field_game(game, (FieldControls){.direction=FACE_NONE}));
          continue;
        }
        CHECK(fight->enemies.slots[1].type == F_JEICE && fight->enemies.slots[2].type == F_BURTER);
        CHECK(fight->heroes[6].active && fight->heroes[6].path == PATH_GOKU);
        CHECK(fight->phase != DEFEAT);
        fought = true;
        input.autoFight = fight->phase == ENTER_COMMANDS;
        input.interact = !input.autoFight;
      }
      CHECK(step_field_game(game, input));
      CHECK(render_field_game(game, screen));
    }
    /* These three input sequences leave Burter, neither, and Jeice. */
    const Enemy *enemies = game->battle.encounter.enemies.slots;
    CHECK((enemies[1].hp != 0) == (route == 2));
    CHECK((enemies[2].hp != 0) == (route == 0));
    CHECK((game->flags[3]&0x30) == (route == 0 ? 0x20 : route == 1 ? 0x30 : 0x10));
    CHECK(fought && !game->event.active && flanked == (route != 0) && arrival);
    CHECK(!game->field.player.flying && (game->flags[3]&0x88) == 0x88);
    if(route == 1) {
      /* Recreate the level 36 arrival branch with Goku still on the ship. */
      game->flags[2] ^= 6;
      game->flags[4] &= ~2u;
      game->battle.party.heroes[6] = (Hero){0};
    }
    face_captain(game);
    if(!route) collect_dragon_balls(game);
  }
}

static void face_ginyu(FieldGame *game) {
  static FieldGame checkpoint;
  static FieldScreen screen;
  CHECK(game->chapter.active && game->flags[3] == 0xb8 && (game->flags[2]&7) == 2);
  checkpoint = *game;
  for(int early = 1; early >= 0; early--) {
    *game = checkpoint;
    if(early) game->flags[2] ^= 3;
    bool fought = false;
    unsigned last = 0, pages = 0, frozen = 0;
    static const unsigned scripts[] = {132,150,197,198,199,200,201,105,355,356,357,159,160,365};
    for(unsigned i = 0; i < 2500 && game->event.active; i++) {
      FieldControls input = {.direction=FACE_NONE,.interact=true};
      if(game->talk.visible && last != game->talk.cursor.script) {
        last = game->talk.cursor.script;
        CHECK(pages < sizeof scripts / sizeof scripts[0] && last == scripts[pages]);
        pages++;
      }
      if(game->event.cast.backgroundShade) {
        const SceneActor *balls = &game->event.cast.actors[0];
        CHECK(balls->present && balls->motion.position.x == 900 && balls->motion.position.y == 1968);
        frozen++;
      }
      Encounter *fight = &game->battle.encounter;
      if(fight->phase != NO_BATTLE) {
        if(!fought) {
          CHECK(fight->storyEscape == ESCAPE_BLOCKED && fight->enemies.count == 2);
          CHECK(fight->group == 77);
          CHECK(fight->enemies.slots[1].type == F_RECOOME && fight->enemies.slots[2].type == F_GULDO);
          CHECK(fight->heroes[6].active == early);
          /* Delay auto by one frame to keep Chiaotzu alive for the
           * Jeice and Burter routes when Goku arrives late. */
          if(!early) CHECK(step_field_game(game,(FieldControls){.direction=FACE_NONE}));
          fought = true;
        }
        CHECK(fight->phase != DEFEAT);
        input.autoFight = fight->phase == ENTER_COMMANDS;
        input.interact = !input.autoFight;
      }
      CHECK(step_field_game(game, input));
      CHECK(render_field_game(game, screen));
    }
    CHECK(fought && !game->event.active && pages == (early ? 14 : 11));
    CHECK(frozen == 34 && game->flags[3] == 0x30 && (game->flags[2]&0xf8) == 0xf8);
    reload_outdoors(game);
    CHECK(game->objects.walkers[0].id == 79 && game->objects.walkers[1].id == 80);
    CHECK(game->battle.party.heroes[6].active == early);
  }
}

static void ship_training(FieldGame *game, bool second) {
  static FieldScreen screen;
  const FieldControls confirm = {.direction=FACE_NONE,.interact=true};
  const FieldControls up = {.direction=FACE_UP};
  for(unsigned i = 0; i < 14; i++) CHECK(step_field_game(game, (FieldControls){.direction=FACE_DOWN}));
  for(unsigned i = 0; i < 48; i++) CHECK(step_field_game(game, (FieldControls){.direction=FACE_RIGHT}));
  unsigned goal = second ? 10 : 5;
  bool reward = false;
  unsigned motorTicks = 0;
  for(unsigned visit = second ? 6 : 0; visit <= goal; visit++) {
    for(unsigned i = 0; i < 8 && !game->event.active; i++) CHECK(step_field_game(game, up));
    CHECK(game->field.player.position.x == 128 && game->field.player.position.y == 139);
    CHECK(game->event.active && game->event.cursor.event == 69);
    for(unsigned i = 0; i < 30 && game->talk.prompt != GRAVITY_SELECT; i++)
      CHECK(step_field_game(game, confirm));
    CHECK(game->talk.prompt == GRAVITY_SELECT && game->training.gravity == 10);
    if(!visit) {
      for(unsigned row = 1; row <= 10; row++) {
        CHECK(step_field_game(game, (FieldControls){.direction=FACE_DOWN}));
        CHECK(game->training.gravity == 10*(1+row%10));
        CHECK(step_field_game(game, (FieldControls){.direction=FACE_NONE}));
        static FieldGame selection;
        selection = *game;
        Encounter *fight = &game->battle.encounter;
        for(unsigned step = 0; step < 10 && fight->phase == NO_BATTLE; step++)
          CHECK(step_field_game(game, confirm));
        CHECK(fight->phase == ENTER_COMMANDS && fight->group == 91+row%10);
        CHECK(fight->enemies.slots[0].type == F_GRAVITY2+row%10);
        CHECK(render_field_game(game, screen));
        if(row == 9) {
          fight->heroes[0].hp = 0;
          fight->phase = DEFEAT;
          CHECK(step_field_game(game, confirm));
          CHECK(game->objects.map == 0 && game->battle.party.heroes[0].level == 1);
        }
        *game = selection;
      }
      CHECK(step_field_game(game, up) && game->training.gravity == 100);
    }
    CHECK(render_field_game(game, screen));
    bool fought = false;
    for(unsigned i = 0; i < 500 && game->event.active && !game->chapter.active; i++) {
      Encounter *fight = &game->battle.encounter;
      FieldControls input = confirm;
      if(game->talk.visible && game->talk.cursor.script == 341) {
        if(game->talk.soundDelay) motorTicks++;
        if(game->soundCue == CUE_END_MACHINE) {
          CHECK(game->talk.cursor.bank == 2 && game->talk.cursor.position == 6);
          reward = true;
        }
      }
      if(fight->phase != NO_BATTLE) {
        CHECK(fight->group == (visit ? 91 : 100));
        fought = true;
        if(fight->phase == ENTER_COMMANDS) {
          input.interact = false;
          input.escape = !visit;
          input.autoFight = visit != 0;
        }
        CHECK(fight->phase != DEFEAT);
      }
      /* Keep the subsequent command replay on its recorded battle rolls
       * while exercising the restored motor delay and final page. */
      bool rewardPause = game->talk.visible && game->talk.cursor.script == 341 &&
                         game->talk.cursor.position >= 5;
      RandomStreams rolls = game->battle.rng;
      CHECK(step_field_game(game, input));
      if(rewardPause) game->battle.rng = rolls;
      CHECK(render_field_game(game, screen));
    }
    CHECK(fought && (!game->event.active || (second && visit == 10 && game->chapter.active)));
    CHECK(game->flags[16] == visit && game->gravityLog.wins[0] == visit);
    if(visit < goal) {
      CHECK(game->building == 158 && game->field.player.position.y == 142);
      CHECK(game->battle.party.heroes[0].level == 14+2*visit);
    }
  }
  CHECK(reward == second && motorTicks == (second ? 97u : 0u));
  if(second) {
    const Hero *goku = &game->battle.party.saved[PATH_GOKU];
    CHECK(goku->level == 34 && goku->experience == 54315+10*70);
    CHECK(game->training.sessionsLeft == 12);
    CHECK(game->objects.map == 16 && game->building < 0);
    Battery duringScene = {0};
    CHECK(!save_field(game,&duringScene,0));
    CHECK(game->battle.party.heroes[0].type == F_GOHAN66);
    CHECK(game->battle.party.heroes[5].path == PATH_VEGETA);
    return;
  }
  CHECK(game->battle.party.saved[PATH_GOKU].level == 24);
  CHECK(game->training.sessionsLeft == 0);
  CHECK(game->objects.map == 1 && game->building < 0);
  CHECK(!game->battle.trainingTime && !game->training.trainingWins);
  for(unsigned path = PATH_KRILLIN; path <= PATH_CHIAOTZU; path++) {
    const Hero *hero = &game->battle.party.saved[path];
    if(hero->active) CHECK(!!(game->flags[0] & (1u << path)) == !hero_available(hero));
  }
  CHECK(game->field.player.position.x == 112 && game->field.player.position.y == 128);
  CHECK(game->battle.party.heroes[0].type == F_PICCOLO);
}

static void return_to_ship(FieldGame *game, bool yamcha) {
  static FieldScreen screen;
  const FieldControls wait = {.direction=FACE_NONE};
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    Hero *hero = &game->battle.party.heroes[i];
    if(hero->active && hero->path == 5) hero->withdrawn = !yamcha;
  }
  game->field.player.position = (WorldPoint){336,916};
  game->field.camera.position = (WorldPoint){208,800};
  game->field.clock.countdown = 255;
  CHECK(step_field_game(game, wait));
  CHECK(game->event.active && game->event.cursor.event == 26);
  const unsigned scripts[] = {yamcha ? 210u : 304u,211,350,126,351};
  unsigned pages = 0, last = 0;
  bool fought = false;
  for(unsigned i = 0; i < 2400 && game->event.active; i++) {
    Encounter *fight = &game->battle.encounter;
    FieldControls input = wait;
    if(game->talk.visible) {
      unsigned script = game->talk.cursor.script;
      if(script != last) {
        CHECK(pages < 5 && script == scripts[pages]);
        if(!pages) CHECK(game->event.burst.elapsed == 128 && !game->objects.objects[22].occupied);
        pages++;
        last = script;
      }
      input.interact = script != 126 || game->tick >= 240;
    } else if(fight->phase != NO_BATTLE) {
      CHECK(fight->group == 37 && fight->enemies.slots[0].type == F_DODORIA);
      CHECK(fight->storyEscape == ESCAPE_BLOCKED && fight->phase != DEFEAT);
      fought = true;
      input.autoFight = fight->phase == ENTER_COMMANDS;
      input.interact = !input.autoFight;
    }
    CHECK(step_field_game(game, input));
    CHECK(render_field_game(game, screen));
  }
  CHECK(fought && pages == 5 && !game->event.active);
  CHECK(game->objects.map == 62 && game->building == 159);
  CHECK(game->field.player.position.x == 76 && game->field.player.position.y == 112);
  check_ship_robot(game);
  Hero hero = game->battle.party.heroes[0];
  CHECK(hero.type == F_GOKU57 && hero.level == 14 && !game->battle.party.heroes[1].active);
  const FieldControls up = {.direction=FACE_UP};
  for(unsigned i = 0; i < 9; i++) {
    CHECK(game->building == 159);
    CHECK(step_field_game(game, up));
  }
  CHECK(game->building == 158 && game->objects.map == 61);
  CHECK(game->field.player.position.x == 80 && game->field.player.position.y == 128);
  CHECK(render_field_game(game, screen));
  CHECK(step_field_game(game, (FieldControls){.direction=FACE_NONE,.leave=true}));
  CHECK(game->building == 158);
  if(yamcha) {
    /* Undo the boosted Earth fixture so Piccolo reaches the same level
     * as the original training trace when the field switches to map 1. */
    FieldBattle *battle = &game->battle;
    CHECK(create_hero(&battle->party.saved[PATH_PICCOLO], battle->rules.growth,
                      &battle->rules.catalog, PATH_PICCOLO, 8));
    ship_training(game, false);
    CHECK(battle->party.heroes[0].level == 14 && battle->party.heroes[0].hp == 230);
    piccolos_training(game);
    /* Keep the separate Namek cave scenarios on their original deal. */
    battle->rng = (RandomStreams){53959,27825};
    battle->party.hand = (PlayerHand){.count=5,.cards={{1,2,3},{1,2,6},{3,1,1},{3,2,3},{1,7,3}}};
    static FieldGame beforeCaves;
    beforeCaves = *game;
    grand_elder(game, false, true);
    *game = beforeCaves;
    for(unsigned i = 0; i < ALLY_SLOTS; i++)
      if(game->battle.party.heroes[i].path == PATH_KRILLIN)
        game->battle.party.heroes[i].withdrawn = true;
    grand_elder(game, false, false);
    *game = beforeCaves;
    namek_caves(game);
    western_guard(game);
    meet_nail(game);
    grand_elder(game, true, true);
    face_zarbon(game);
    ship_training(game, true);
    face_ginyu(game);
    face_second_pair(game);
    return;
  }
  CHECK(step_field_game(game, up));
  CHECK(game->building == 159 && game->objects.map == 62);
}

/* Branch at the last turn of a long fight. Check the interruption
 * independently of the combat rolls needed to survive that long. */
static void check_midbattle_arrival(const FieldGame *start, unsigned stage) {
  static FieldGame trial;
  static FieldScreen screen;
  trial = *start;
  Encounter *fight = &trial.battle.encounter;
  unsigned count = trial.event.partyCount;
  unsigned cards = trial.inventory.count;
  CHECK(count < ALLY_SLOTS && !fight->heroes[count].active);
  fight->heroes[0].hp = 17;
  fight->heroes[0].ki = 4;
  unsigned first = stage == 6 ? 7 : 3;
  fight->roundCounter = first-1;
  fight->phase = NEED_CARDS;
  unsigned scripts[5] = {0}, last = 0, lines = 0;
  for(unsigned tick = 0; tick < 80 && fight->phase == NEED_CARDS; tick++) {
    CHECK(step_field_game(&trial,(FieldControls){.direction=FACE_NONE,.interact=true}));
    if(trial.talk.visible) {
      CHECK(render_field_game(&trial,screen));
      if(last != trial.talk.cursor.script) {
        CHECK(lines < 5);
        scripts[lines++] = last = trial.talk.cursor.script;
      }
    }
  }
  CHECK(trial.event.cursor.battleStage == stage+1 && !trial.talk.visible);
  unsigned n = 0;
  if(stage != 6) {
    CHECK(scripts[n++] == 147);
    if(stage != 8 && !(start->flags[0]&64)) CHECK(scripts[n++] == 148);
  }
  if(stage == 5) {
    CHECK(lines == n && trial.event.partyCount == count && fight->phase == ENTER_COMMANDS);
    check_midbattle_arrival(&trial,6);
    return;
  }
  CHECK(scripts[n++] == 143 && scripts[n++] == 144);
  CHECK(trial.event.partyCount == count+1);
  CHECK(fight->heroes[0].hp == 17 && fight->heroes[0].ki == 4);
  CHECK(fight->heroes[count].active && fight->heroes[count].path == PATH_GOKU);
  if(stage == 8) {
    CHECK(fight->phase == NO_BATTLE && !trial.event.cursor.awaitingBattle);
    CHECK(trial.inventory.count == cards && trial.event.cursor.next == trial.event.cursor.victory);
  } else {
    CHECK(scripts[n++] == 149 && fight->phase == ENTER_COMMANDS);
    CHECK(fight->menu.heroes[count].available && fight->roundCounter == first);
  }
  CHECK(lines == n);
}

static void invade_earth(FieldGame *game, unsigned delay, bool missing) {
  static FieldGame backup;
  static FieldScreen screen;
  backup = *game;
  Encounter *fight = &game->battle.encounter;
  FieldControls confirm = {.direction=FACE_NONE,.interact=true};
  FieldControls wait = {.direction=FACE_NONE};
  game->flags[0] = delay;
  if(delay == 32) game->inventory.cards[0].type = CARD_DRAGON_RADAR;
  game->field.player.position = (WorldPoint){1280,1120};
  game->field.camera.position = (WorldPoint){1184,972};
  for(unsigned i = 0; i < 32 && !game->event.active; i++)
    CHECK(step_field_game(game, (FieldControls){.direction=FACE_RIGHT}));
  CHECK(game->event.active && game->event.cursor.event == 73);
  unsigned waves = 0, lastStage = 255, scene = 0;
  unsigned survivors = 0;
  uint8_t order[ALLY_SLOTS] = {0};
  const unsigned scripts[] = {77,78,79,124,89,125,140};
  bool ambush = false, returned = false, firstDuelRound = true;
  /* Allow the retreat and both ship animations to run while dialogue input is held. */
  for(unsigned tick = 0; tick < 5300; tick++) {
    FieldControls action = game->talk.visible || fight->phase != NO_BATTLE ? confirm : wait;
    if(game->talk.visible) {
      unsigned script = game->talk.cursor.script;
      if(script == 144) returned = true;
      if(scene < sizeof scripts / sizeof scripts[0] && script == scripts[scene]) scene++;
    }
    if(fight->phase == ENTER_COMMANDS && !game->talk.visible) {
      unsigned stage = game->event.cursor.battleStage;
      action = (FieldControls){.direction=FACE_NONE,.autoFight=true};
      if(stage != lastStage) {
        lastStage = stage;
        CHECK(fight->storyEscape == ESCAPE_BLOCKED);
        if(game->event.cursor.event == 73) {
          CHECK(missing && !ambush && fight->group == 20);
          CHECK(game->event.partyCount == 4 && fight->heroes[0].type == F_KRILLIN);
          ambush = true;
        } else {
          CHECK(missing == ambush);
          if(stage == 3 || stage == 5 || stage == 8) check_midbattle_arrival(game,stage);
          if(stage == 4) {
            /* Keep Gohan alive against Nappa using only input timing.
             * The arrival wave and the ambush change the random stream. */
            unsigned frames = delay == 1 ? 1 : delay == 4 ? 17 : !delay && missing ? 5 : 0;
            for(unsigned i = 0; i < frames; i++) CHECK(step_field_game(game,wait));
          }
          CHECK(fight->group == (waves < 3 ? 18+waves : 21));
          if(!waves) {
            CHECK(game->event.partyCount == (missing ? 2u : 6u)+!delay);
            CHECK(fight->heroes[0].type == F_GOHAN && fight->heroes[1].type == F_PICCOLO);
          }
          if(stage == 10) {
            CHECK(waves == (delay == 32 ? 4 : 3));
            CHECK(game->event.partyCount == 1 && fight->heroes[0].type == F_GOKU57);
            if(delay == 2) {
              /* Replay the same command at full and low Ki. Both request
               * Kaioken, but only the first can pay its move cost. */
              static FieldGame trial;
              for(unsigned low = 0; low < 2; low++) {
                trial = *game;
                /* Guarantee a Ki card independently of the previous waves. */
                trial.battle.encounter.hand.cards[2].suit = 5;
                if(low) trial.battle.encounter.heroes[0].ki = 9;
                for(unsigned i = 0; i < 20; i++) {
                  bool choosing = trial.battle.encounter.phase == ENTER_COMMANDS;
                  CHECK(step_field_game(&trial,choosing ? action : confirm));
                  if(trial.battle.last.transformed) break;
                }
                CHECK(trial.battle.last.transformed && (trial.battle.last.move.id == 0x33) == !low);
              }
            }
            survivors = game->event.roster.departingCount;
            for(unsigned i = 0; i < survivors; i++) order[i] = game->event.roster.departing[i].path;
            CHECK(returned == (delay && delay != 32));
          } else {
            CHECK(returned == ((delay == 1 && waves >= 1) ||
                               ((delay == 2 || delay == 4) && waves >= 2)));
          }
          waves++;
          /* Exercise the full combat loop for early Goku and the second
           * wave arrival. Inject wins for the weaker late teams. */
          if(delay >= 8 || (stage == 10 && missing)) {
            fight->phase = VICTORY;
            action = confirm;
          }
        }
      }
    }
    /* Give Goku a winning command sequence against Vegeta's repeat
     * attacks on the routes that continue to Namek. */
    if((delay == 0 || delay == 4) && lastStage == 10 && action.autoFight) {
      unsigned frames = delay == 0 ? firstDuelRound : (firstDuelRound ? 20 : 16);
      firstDuelRound = false;
      for(unsigned i = 0; i < frames; i++) CHECK(step_field_game(game,wait));
    }
    if(fight->phase == DEFEAT && game->event.cursor.event == 17) {
      CHECK((delay == 1 || delay == 2) && lastStage == 10);
      CHECK(step_field_game(game, confirm) && game->objects.map == 0);
      *game = backup;
      return;
    }
    if(game->objects.map == 9 && !game->event.active) {
      CHECK(scene == sizeof scripts / sizeof scripts[0]);
      CHECK(game->field.player.position.x == 384 && game->field.player.position.y == 880);
      CHECK(game->field.player.facing == FACE_RIGHT && game->event.pass.passes == 2);
      CHECK(game->flags[0] == 64 && (game->flags[3]&128));
      unsigned before = backup.inventory.count;
      /* Vegeta removes the Tail when he reaches his pod. */
      CHECK(game->inventory.count == before+waves-3+(delay != 32));
      for(unsigned wave = 3; wave < waves; wave++)
        CHECK(game->inventory.cards[before+wave-3].type == CARD_VEGETA);
      unsigned slot = delay == 32 ? 0 : game->inventory.count-1;
      CHECK(game->inventory.cards[slot].type == CARD_DRAGON_RADAR);
      CHECK(survivors && game->event.partyCount == survivors);
      reload_outdoors(game);
      for(unsigned i = 0; i < survivors; i++) CHECK(game->battle.party.heroes[i].path == order[i]);
      CHECK(step_field_game(game, (FieldControls){.direction=FACE_NONE,.cards=true}));
      CHECK(game->bag.mode == BAG_BROWSE && render_field_game(game, screen));
      if(delay == 8 || delay == 16) meet_namekians(game, delay == 16);
      if(delay == 0 || delay == 4 || delay == 16) rescue_dende(game, delay == 4);
      if(delay == 4 || delay == 16) six_star_cave(game, true);
      if(delay == 4) {
        /* The six-star ball and Dende alone do not unlock the ship. */
        game->field.player.position = (WorldPoint){336,916};
        game->field.camera.position = (WorldPoint){208,800};
        CHECK(step_field_game(game, (FieldControls){.direction=FACE_NONE}));
        CHECK(!game->event.active && !(game->flags[3]&1));
      }
      if(delay == 16) {
        static FieldGame ready;
        ready = *game;
        return_to_ship(game, true);
        *game = ready;
        return_to_ship(game, false);
      }
      if(delay == 32) {
        static FieldGame landing;
        landing = *game;
        six_star_cave(game, false);
        *game = landing;
        six_star_cave(game, true);
      }
      *game = backup;
      return;
    }
    CHECK(step_field_game(game, action));
    CHECK(render_field_game(game, screen));
  }
  CHECK(false);
}

static void read_raditz_dialogue(FieldGame *game, unsigned script, unsigned pages) {
  static FieldScreen screen;
  FieldControls confirm = {.direction=FACE_NONE,.interact=true};
  Encounter *fight = &game->battle.encounter;
  Encounter before = *fight;
  /* Keep the combat samples in the existing route deterministic. */
  RandomStreams rolls = game->battle.rng;
  for(unsigned i = 0; i < pages; i++) {
    CHECK(game->event.intro.active && game->talk.visible && game->talk.cursor.script == script);
    CHECK(render_field_game(game, screen));
    CHECK(step_field_game(game, confirm));
    CHECK(!memcmp(&before, fight, sizeof before));
  }
  CHECK(!game->event.intro.active && !game->talk.visible);
  game->battle.rng = rolls;
  CHECK(step_field_game(game, confirm));
}

static void test_raditz_routes(void) {
  static FieldGame game;
  static FieldScreen screen;
  FieldControls confirm = {.direction=FACE_NONE,.interact=true};
  FieldControls wait = {.direction=FACE_NONE};
  for(unsigned approach = 0; approach < 2; approach++) {
    CHECK(start_field_game(&game));
    FieldBattle *battle = &game.battle;
    for(unsigned i = 0; i < 2; i++)
      CHECK(award_experience(&battle->party.heroes[i], battle->rules.growth, 2400) == LEVEL_UP);
    game.field.clock.countdown = 255;
    if(approach) {
      game.flags[0] |= 8;
      CHECK(give_support_card(&game.inventory, support_attributes, CARD_STORY_GOHAN, 0) == SUPPORT_ADDED);
      CHECK(step_field_game(&game, wait));
    } else {
      game.field.player.position = (WorldPoint){632,652};
      game.field.camera.position = (WorldPoint){504,532};
      for(unsigned i = 0; i < 12 && !game.event.active; i++)
        CHECK(step_field_game(&game, (FieldControls){.direction=FACE_UP}));
    }
    CHECK(game.event.active && game.event.cursor.event == 1+approach);
    unsigned warning = 0, pages = 0, moves = 0;
    for(unsigned i = 0; i < 170; i++) {
      if(battle->encounter.phase != NO_BATTLE && !game.event.intro.active) break;
      CHECK(render_field_game(&game, screen));
      if(game.event.intro.separating) {
        moves++;
        if(moves == 50) {
          static FieldScreen sky;
          game.event.cast.visible[1] = false;
          CHECK(render_field_game(&game, sky));
          game.event.cast.visible[1] = true;
          CHECK(memcmp(screen, sky, sizeof screen) != 0);
        }
      }
      if(game.talk.visible) {
        if(game.talk.cursor.script == 167) warning++;
        else {
          CHECK(game.talk.cursor.script == (approach ? 168 : 96));
          CHECK(game.talk.message.pairedPortrait && game.talk.page.portrait);
          pages++;
        }
      }
      CHECK(step_field_game(&game, game.talk.visible ? confirm : wait));
    }
    CHECK(warning == 2*approach && pages == (approach ? 6u : 9u));
    CHECK(moves == 94*approach && game.event.intro.fadeFrame == STORY_FADE_FRAMES*approach);
    CHECK(game.event.cursor.event == 1 && game.event.cursor.awaitingBattle);
    if(approach) {
      CHECK(game.flags[1] & 8);
      CHECK(game.field.player.position.x == 632 && game.field.player.position.y == 648);
      CHECK(game.field.camera.position.x == 504 && game.field.camera.position.y == 528);
    }
    game.flags[0] |= 7; /* Earlier Kame House gifts use the same local bits. */
    Encounter *fight = &battle->encounter;
    CHECK(fight->phase == ENTER_COMMANDS && fight->group == 5);
    CHECK(fight->enemies.slots[0].type == F_RADITZ && fight->enemies.slots[0].hp == 200);
    if(approach) {
      CHECK(!memcmp(&battle->art[0], &game.event.intro.original, sizeof(EnemyArt)));
      CHECK(support_menu_traits(CARD_STORY_GOHAN, true, fight->group) == (CARD_BATTLE|CARD_PROTECTED));
      CHECK(support_menu_traits(CARD_STORY_GOHAN, true, 14) & CARD_LOCKED);
    }
    CHECK(step_field_game(&game, (FieldControls){.direction=FACE_NONE,.escape=true}));
    CHECK(battle->failedEscape && fight->phase == ENTER_COMMANDS);
    if(!approach) {
      Encounter alone = *fight;
      RandomStreams rng = battle->rng;
      CHECK(battle_auto(&alone, NULL, &rng, 0));
      for(unsigned i = 0; i < 6 && alone.phase == TAKING_TURNS; i++) {
        TurnResult turn;
        CHECK(play_turn(&alone, &rng, (TurnInput){0}, &turn));
        CHECK(alone.enemies.slots[0].hp == 200);
      }
      CHECK(alone.phase == NEED_CARDS);
      CHECK(give_support_card(&game.inventory, support_attributes, CARD_STORY_GOHAN, 0) == SUPPORT_ADDED);
    }
    CHECK(step_field_game(&game, (FieldControls){.direction=FACE_NONE,.cards=true}));
    CHECK(game.bag.mode == BAG_BROWSE && render_field_game(&game, screen));
    CHECK(step_field_game(&game, confirm));
    CHECK(!game.inventory.count && game.bag.mode == BAG_CLOSED && fight->raditz.gohanPending);
    CHECK(!call_gohan(fight));
    unsigned ki = fight->heroes[0].ki;
    if(approach) {
      CHECK(step_field_game(&game, confirm));
      CHECK(fight->raditz.phase == GOKU_COMMITTED && fight->hand.count == HAND_SIZE);
      CHECK(fight->menu.cursor == 1 && step_field_game(&game, confirm));
      fight->hand.cards[0] = (BattleCard){8,8,7};
      CHECK(step_field_game(&game, confirm));
      /* Delay the grab until round two on a separate branch. Use the
       * animated card window to check that text waits for the slide. */
      static FieldGame later;
      later = game;
      later.battle.encounter.roundCounter = 1;
      later.battle.prompt = (BattlePrompt){.step=CARD_EFFECT};
      CHECK(step_field_game(&later, confirm));
      for(unsigned tick = 0; tick < 160 && !later.talk.visible; tick++) {
        CHECK(!later.battle.last.gohanAttack);
        CHECK(step_field_game(&later, wait));
      }
      CHECK(later.battle.prompt.step == PROMPT_CLOSED);
      read_raditz_dialogue(&later, 98, 2);
      CHECK(later.battle.last.gohanAttack);
      CHECK(step_field_game(&game, confirm));
      read_raditz_dialogue(&game, 97, 6);
    } else CHECK(step_field_game(&game, (FieldControls){.direction=FACE_NONE,.autoFight=true}));
    CHECK(battle->last.gohanAttack && battle->last.move.id == 0x3d);
    CHECK(fight->hand.count == HAND_SIZE-1 && fight->enemies.slots[0].hp == 200);
    CHECK(render_field_game(&game, screen));
    for(unsigned i = 0; i < 6 && fight->phase == TAKING_TURNS; i++) {
      CHECK(step_field_game(&game, confirm) && !battle->last.gohanAttack);
    }
    CHECK(fight->phase == ENTER_COMMANDS && fight->raditz.phase == RADITZ_HELD);
    CHECK(fight->heroes[0].ki == ki && fight->menu.cursor == 1);
    Encounter broken = *fight;
    RandomStreams rng = battle->rng;
    broken.heroes[0].hp = 1;
    CHECK(battle_auto(&broken, NULL, &rng, 0));
    broken.round.allies[1].state = ALREADY_ACTED;
    TurnResult struggle;
    CHECK(play_turn(&broken, &rng, (TurnInput){.accuracy=7}, &struggle));
    CHECK(struggle.struggle && struggle.damage.damage == 11 && struggle.gokuFell);
    CHECK(broken.raditz.phase == HOLD_BROKEN && broken.phase == DEFEAT);
    if(approach) {
      fight->hand.cards[0] = (BattleCard){8,8,5};
      CHECK(step_field_game(&game, confirm) && step_field_game(&game, confirm));
      CHECK(fight->menu.step == CHOOSE_TECHNIQUE);
      CHECK(step_field_game(&game, (FieldControls){.direction=FACE_DOWN}));
      CHECK(fight->menu.cursor == 1 && step_field_game(&game, confirm));
      if(fight->phase == ENTER_COMMANDS) CHECK(step_field_game(&game, confirm));
      read_raditz_dialogue(&game, 166, 5);
      if(battle->last.struggle) CHECK(step_field_game(&game, confirm));
      CHECK(battle->last.move.id == 9 && battle->last.gokuFell && fight->heroes[0].hp == 0);
      CHECK(battle->last.damage.damage == 65535 && fight->phase == VICTORY);
    }
    for(unsigned i = 0; i < 300 && fight->phase < VICTORY; i++) {
      bool autoFight = fight->phase == ENTER_COMMANDS;
      CHECK(step_field_game(&game, (FieldControls){.direction=FACE_NONE,
                            .autoFight=autoFight,.interact=!autoFight}));
    }
    CHECK(fight->phase == VICTORY && step_field_game(&game, confirm));
    static const unsigned scripts[] = {112,71,72,73,113,87,114,74,75,115,0,0,0,0,116};
    unsigned seen = 0, departure = 0, lookout = 0;
    for(unsigned i = 0; i < 4500 && game.event.active; i++) {
      bool reading = game.talk.visible;
      bool departing = !reading && game.talk.cursor.script == 87;
      CHECK(step_field_game(&game, reading || departing ? confirm : wait) && render_field_game(&game, screen));
      if(game.chapter.active && game.talk.cursor.script == 74 && !game.talk.visible &&
         game.chapter.playback.pageAge >= CLEARING_CLOSE) departure++;
      if(game.chapter.active && game.chapter.index == 3 && !game.chapter.narrating) lookout++;
      if(!reading && game.talk.visible) {
        CHECK(seen < sizeof scripts / sizeof *scripts && game.talk.cursor.script == scripts[seen]);
        if(scripts[seen] == 87) {
          CHECK(step_field_game(&game,confirm));
          CHECK(game.talk.cursor.script == 87 && game.chapter.playback.pageAge == 1);
          CHECK(game.chapter.playback.ready > POD_OPENING);
        }
        seen++;
      }
    }
    CHECK(seen == sizeof scripts / sizeof *scripts && !game.event.active && !game.chapter.active);
    CHECK(departure == PICCOLO_DEPARTURE && (lookout == 588 || lookout == 590));
    CHECK(game.objects.map == 3 && game.field.player.position.x == 128 && game.field.player.position.y == 56);
    CHECK(game.look.playerKind == 1 && battle->party.heroes[0].type == F_GOHAN);
    CHECK(battle->party.heroes[0].level == 5 && !battle->party.heroes[1].active);
    CHECK(battle->party.saved[2].type == F_PICCOLO && battle->party.saved[2].hp == battle->party.saved[2].maxHp);
    CHECK(game.enteringTrainingCave && game.returnFrame == MAP_RELOAD_FRAMES);
    for(unsigned i = 0; i < 32; i++) {
      CHECK(step_field_game(&game,(FieldControls){.direction=FACE_DOWN}));
      CHECK(game.field.player.position.y == 56 && !game.event.active);
    }
    CHECK(step_field_game(&game, (FieldControls){.direction=FACE_NONE,.cards=true}));
    CHECK(!game.enteringTrainingCave && !game.returnFrame);
    CHECK(game.bag.mode == BAG_BROWSE && render_field_game(&game, screen));
    CHECK(step_field_game(&game, (FieldControls){.direction=FACE_NONE,.leave=true}));
    CHECK(step_field_game(&game, (FieldControls){.direction=FACE_DOWN}));
    CHECK(game.field.player.position.y > 56 && render_field_game(&game, screen));
    spar_with_piccolo(&game, approach);
    /* The accelerated Raditz route brings back a level 10 Piccolo.
     * The invasion has started before the player can recruit anyone. */
    static FieldGame arrival;
    arrival = game;
    reload_outdoors(&game);
    CHECK(!(game.flags[3]&32));
    CHECK(step_field_game(&game,wait));
    CHECK(game.flags[2] == 15 && game.flags[3] == 32 && game.flags[4] == 8);
    CHECK(game.objects.walkers[0].id == 55 && game.objects.walkers[1].id == 54);
    reload_outdoors(&game);
    CHECK(game.objects.walkerFrames[2] == 6 && game.objects.walkerFrames[3] == 2);
    CHECK(enter_battle_region(&game) && !game.battle.zoneId && !game.field.clock.pressure);
    invade_earth(&game, approach ? 0 : 1, true);

    /* Exercise the earlier recruitment window with a level 8 Piccolo. */
    game = arrival;
    Hero trainedPiccolo = battle->party.heroes[1];
    CHECK(create_hero(&battle->party.heroes[1],battle->rules.growth,
                      &battle->rules.catalog,PATH_PICCOLO,8));
    CHECK(load_field_objects(&game.objects,5,game.flags) && enter_battle_region(&game));
    recruit_on_earth(&game, approach, trainedPiccolo);
    if(approach) invade_earth(&game, 0, false);
    else for(unsigned mask = 1; mask <= 32; mask *= 2) invade_earth(&game, mask, false);
  }
}

static void test_popo_rescue(void) {
  static FieldGame game;
  static FieldScreen screen;
  FieldControls confirm = {.direction=FACE_NONE,.interact=true};
  FieldControls wait = {.direction=FACE_NONE};
  FieldControls leave = {.direction=FACE_NONE,.leave=true};
  for(unsigned full = 0; full < 2; full++) {
    CHECK(start_field_game(&game));
    FieldBattle *b = &game.battle;
    for(unsigned i = 0; i < 2; i++)
      CHECK(create_hero(&b->party.heroes[i], b->rules.growth, &b->rules.catalog, i ? 2 : 0, 5));
    if(full) game.inventory.count = SUPPORT_CAPACITY;
    game.field.player.position = (WorldPoint){1420,884};
    game.field.player.facing = FACE_UP;
    game.field.clock.countdown = 255;
    CHECK(step_field_game(&game, confirm) && game.building == 4 && game.event.active);
    CHECK(game.objects.walkers[4].occupied && game.field.player.position.y == 168);
    CHECK(step_field_game(&game, wait) && game.talk.visible && game.talk.cursor.script == 24);
    unsigned pages = 0, fades = 0, delays = 0;
    while(game.talk.visible && pages < 12) {
      CHECK(render_field_game(&game, screen) && step_field_game(&game, confirm));
      pages++;
    }
    CHECK(pages == 4);
    for(unsigned i = 0; i < 100 && b->encounter.phase == NO_BATTLE; i++) {
      if(game.event.art.source) {
        CHECK(render_field_game(&game, screen));
        fades++;
      }
      if(game.event.delay) delays++;
      CHECK(step_field_game(&game, leave) && game.building == 4);
    }
    CHECK(fades == STORY_FADE_FRAMES && delays == 32 && game.field.player.position.y == 183);
    CHECK(game.event.cursor.awaitingBattle && game.event.cursor.group == 8);
    CHECK(b->encounter.phase == ENTER_COMMANDS && b->encounter.enemies.count == 4);
    CHECK(step_field_game(&game, (FieldControls){.direction=FACE_NONE,.escape=true}));
    CHECK(b->failedEscape && b->encounter.phase == ENTER_COMMANDS);
    CHECK(render_field_game(&game, screen));
    /* An immediate Auto loses Piccolo. Wait at the command window
     * for a sequence that rescues Popo with both heroes alive. */
    for(unsigned i = 0; i < 84; i++) CHECK(step_field_game(&game,wait));
    for(unsigned i = 0; i < 240 && b->encounter.phase < VICTORY; i++) {
      bool autoFight = b->encounter.phase == ENTER_COMMANDS;
      CHECK(step_field_game(&game, (FieldControls){.direction=FACE_NONE,
                            .autoFight=autoFight,.interact=!autoFight}));
    }
    CHECK(b->encounter.phase == VICTORY && step_field_game(&game, confirm));
    CHECK(!game.event.cursor.awaitingBattle && game.building == 4);
    CHECK(step_field_game(&game, wait) && step_field_game(&game, wait));
    CHECK(game.talk.visible && game.talk.cursor.script == 25 && game.talk.offer == 0x501a);
    bool replacement = false;
    for(unsigned i = 0; i < 16 && game.event.active; i++) {
      if(game.talk.prompt == REPLACE_CARD) replacement = true;
      CHECK(render_field_game(&game, screen) && step_field_game(&game, confirm));
    }
    CHECK(!game.event.active && !game.talk.visible && replacement == !!full);
    CHECK(game.inventory.count == (full ? SUPPORT_CAPACITY : 2));
    if(!full) CHECK(game.inventory.cards[0].type == REDRAW_CARD);
    CHECK(game.inventory.cards[game.inventory.count-1].type == CARD_STORY_GOHAN);
    CHECK(game.flags[0] == 8 && !game.objects.walkers[1].occupied);
    CHECK(step_field_game(&game, leave) && game.building == -1);
    game.field.player.facing = FACE_UP;
    CHECK(step_field_game(&game, confirm) && game.building == 4);
    CHECK(!game.event.active && !game.objects.walkers[1].occupied);
  }
}

static void test_cave_impostor(void) {
  static FieldGame game;
  static FieldScreen screen;
  FieldControls confirm = {.direction=FACE_NONE,.interact=true};
  FieldControls wait = {.direction=FACE_NONE};
  FieldControls up = {.direction=FACE_UP};
  CHECK(start_field_game(&game));
  FieldBattle *b = &game.battle;
  for(unsigned i = 0; i < 2; i++)
    CHECK(award_experience(&b->party.heroes[i], b->rules.growth, 1200) == LEVEL_UP);
  CHECK(give_support_card(&game.inventory, support_attributes, CARD_STORY_GOHAN, 0) == SUPPORT_ADDED);
  PlayerMotion *player = &game.field.player;
  FieldControls down = {.direction=FACE_DOWN};
  player->position = (WorldPoint){800,784};
  game.field.clock.countdown = 255;
  for(unsigned i = 0; i < 9; i++) CHECK(step_field_game(&game, down));
  CHECK(game.objects.map == 2 && game.objects.walkers[0].kind == 12);
  game.field.clock.countdown = 255;
  for(unsigned i = 0; i < 250 && !game.event.active; i++) CHECK(step_field_game(&game, down));
  CHECK(player->position.x == 640 && player->position.y == 265);
  CHECK(game.event.active && game.event.cursor.event == 3);
  CHECK(step_field_game(&game, wait) && step_field_game(&game, wait));
  CHECK(step_field_game(&game, wait) && game.talk.visible && game.talk.cursor.script == 103);
  for(unsigned i = 0; i < 5; i++) {
    CHECK(game.talk.visible && render_field_game(&game, screen));
    CHECK(step_field_game(&game, confirm));
  }
  CHECK(!game.talk.visible && step_field_game(&game, wait));
  Encounter *fight = &b->encounter;
  CHECK(fight->phase == ENTER_COMMANDS && fight->storyEscape == ESCAPE_BLOCKED);
  CHECK(fight->enemies.count == 1 && fight->enemies.slots[0].type == F_RADITZ96);
  CHECK(render_field_game(&game, screen));
  FieldControls bag = {.direction=FACE_NONE,.cards=true};
  CHECK(step_field_game(&game, bag) && game.bag.mode == BAG_BROWSE);
  CHECK(step_field_game(&game, confirm) && game.inventory.count == 1);
  CHECK(step_field_game(&game, bag) && game.bag.mode == BAG_CLOSED);
  for(unsigned i = 0; i < 240 && fight->phase < VICTORY; i++) {
    bool autoFight = fight->phase == ENTER_COMMANDS;
    CHECK(step_field_game(&game, (FieldControls){.direction=FACE_NONE,
                          .autoFight=autoFight,.interact=!autoFight}));
  }
  CHECK(fight->phase == VICTORY && step_field_game(&game, confirm));
  unsigned pages = 0, fades = 0;
  for(unsigned i = 0; i < 170 && game.event.active; i++) {
    if(game.event.art.source) fades++;
    if(game.talk.visible) {
      CHECK(game.talk.cursor.script == 104 && game.objects.walkers[0].occupied);
      CHECK(game.objects.walkers[0].kind == 7 && game.objects.walkers[0].position.y == 292);
      pages++;
    }
    CHECK(render_field_game(&game, screen));
    CHECK(step_field_game(&game, game.talk.visible ? confirm : wait));
  }
  CHECK(!game.event.active && fades == 3*STORY_FADE_FRAMES && pages == 3);
  CHECK((game.flags[1]&4) && !game.objects.walkers[0].occupied);
  CHECK(game.inventory.count == 2 && game.inventory.cards[0].type == CARD_STORY_GOHAN);
  CHECK(game.inventory.cards[1].type == CARD_GRANDPA);
  game.field.clock.countdown = 255;
  for(unsigned i = 0; i < 260 && game.objects.map == 2; i++) CHECK(step_field_game(&game, up));
  CHECK(game.objects.map == 0 && player->position.x == 800 && player->position.y == 784);
  for(unsigned i = 0; i < 9; i++) CHECK(step_field_game(&game, down));
  CHECK(game.objects.map == 2 && !game.objects.walkers[0].occupied);
}

static void test_exploding_chests(void) {
  static const unsigned traps[][2] = {
    {10,195},{10,198},{10,201},{12,204},{26,204},{15,208}
  };
  static FieldGame game;
  static FieldScreen screen;
  const FieldControls confirm = {.direction=FACE_NONE,.interact=true};
  const FieldControls idle = {.direction=FACE_NONE};
  for(unsigned n = 0; n < sizeof traps / sizeof *traps; n++) {
    unsigned map = traps[n][0], id = traps[n][1];
    WorldPoint at = scenery_records[id].position;
    at.y += 16;
    CHECK(start_field_game(&game));
    CHECK(select_field_appearance(&game.look,map,-1,NULL,false));
    CHECK(load_saved_map(&game,(Arrival){map,at,FACE_UP}));
    Hero *heroes = game.battle.party.heroes;
    heroes[0].type = F_GOHAN66;
    heroes[0].path = PATH_GOHAN;
    heroes[0].hp = n == 2 ? 6 : 100;
    heroes[1].hp = n == 1 ? 6 : 100;
    CHECK(step_field_game(&game,confirm));
    CHECK(game.talk.visible && game.talk.cursor.script == 61);
    unsigned amount = game.talk.quantity;
    CHECK(amount >= 10 && amount <= 50);
    CHECK(step_field_game(&game,confirm) && !game.talk.visible && game.event.active);
    CHECK(game.event.cursor.event == 71 && game.event.amount == amount);
    unsigned slot = game.event.object;
    WorldObject *object = &game.objects.objects[slot];
    CHECK(object->id == id && object->occupied && object->kind == 16);
    CHECK(step_field_game(&game,idle) && game.event.burst.active);
    unsigned sounds = 0;
    for(unsigned tick = 0; tick < 128; tick++) {
      CHECK(game.event.burst.elapsed == tick && object->occupied);
      CHECK(step_field_game(&game,idle) && render_field_game(&game,screen));
      if(game.soundCue == CUE_FIELD_BURST) sounds++;
    }
    CHECK(sounds == 16 && !object->occupied && !game.event.burst.active);
    CHECK(step_field_game(&game,idle) && game.talk.visible && game.talk.cursor.script == 295);
    CHECK(render_field_game(&game,screen));
    CHECK(heroes[0].hp == (n == 2 ? 6 : 100));
    CHECK(step_field_game(&game,confirm));
    for(unsigned i = 0; i < 5 && !game.event.damage.active; i++) CHECK(step_field_game(&game,idle));
    CHECK(game.event.damage.active);
    CHECK(heroes[0].hp == (n == 2 ? 0 : 100-amount));
    CHECK(heroes[1].hp == (n == 1 ? 0 : 100-amount));
    unsigned names = 0;
    for(unsigned i = 0; i < 20 && game.event.active; i++) {
      if(game.talk.visible) {
        CHECK(game.talk.cursor.script == 294 && render_field_game(&game,screen));
        names++;
      }
      CHECK(step_field_game(&game,game.talk.visible ? confirm : idle));
    }
    CHECK(names == (n == 1 || n == 2) && !game.event.active);
    if(n == 2) {
      CHECK(game.opening == GAME_OVER && game.objects.map == 0);
      continue;
    }
    CHECK(load_saved_map(&game,(Arrival){map,at,FACE_UP}));
    CHECK(!game.objects.objects[slot].occupied);
    CHECK(step_field_game(&game,confirm) && !game.event.active && heroes[0].hp == 100-amount);
  }
}

static void test_ship_doors(void) {
  static FieldGame game;
  static FieldScreen screen;
  for(unsigned right = 0; right < 2; right++) {
    CHECK(start_field_game(&game));
    /* Type 10 rejects ordinary entry. Exercise the indoor script
     * without making the ship accessible from the overworld. */
    Arrival door;
    CHECK(building_return(&door,133));
    door.facing = FACE_UP;
    CHECK(load_saved_map(&game,door));
    CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE,.interact=true}));
    CHECK(game.building < 0);
    CHECK(start_field_game(&game));
    Arrival room;
    CHECK(building_arrival(&room,133,FACE_UP,false) && room.map == 63);
    CHECK(load_arrival(&game.terrain,&game.field,&game.exits,room,0));
    CHECK(load_room_art(&game.background,room.map));
    CHECK(load_room_objects(&game.objects,133,game.flags));
    game.building = 133;
    game.flags[2] = 128;
    game.field.player.position = (WorldPoint){right ? 184 : 72,88};
    for(unsigned i = 0; i < 16 && !game.event.active; i++)
      CHECK(step_field_game(&game,(FieldControls){.direction=FACE_UP}));
    CHECK(game.event.active && game.event.cursor.event == 77);
    unsigned y = game.field.player.position.y;
    CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE}));
    if(!right) {
      CHECK(!game.event.active && game.building == 127 && game.objects.map == 55);
      CHECK(game.flags[18] == 133 && (game.flags[17]&1));
    } else {
      CHECK(game.field.player.position.y == y+2 && !(game.flags[2]&128));
      for(unsigned i = 0; i < 6 && !game.talk.visible; i++)
        CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE}));
      CHECK(game.talk.visible && game.talk.cursor.script == 342);
      CHECK(render_field_game(&game,screen));
      for(unsigned i = 0; i < 8 && game.event.active; i++)
        CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE,.interact=true}));
      CHECK(!game.event.active && game.building == 133);
    }
  }
}

static void test_cave_trap(void) {
  static FieldGame game;
  static FieldScreen screen;
  FieldControls talk = {.direction=FACE_NONE,.interact=true};
  FieldControls wait = {.direction=FACE_NONE};
  for(unsigned fatal = 0; fatal < 2; fatal++) {
    CHECK(start_field_game(&game));
    PlayerMotion *player = &game.field.player;
    player->position = (WorldPoint){856,880};
    game.field.clock.countdown = 255;
    for(unsigned i = 0; i < 8; i++)
      CHECK(step_field_game(&game, (FieldControls){.direction=FACE_UP}));
    CHECK(game.objects.map == 2);
    player->position = (WorldPoint){692,736};
    player->facing = FACE_UP;
    game.field.camera.position = (WorldPoint){564,624};
    Hero *heroes = game.battle.party.heroes;
    if(fatal) heroes[0].hp = 6;
    unsigned hp[] = {heroes[0].hp,heroes[1].hp};
    CHECK(step_field_game(&game, talk) && game.talk.cursor.script == 54);
    unsigned amount = game.talk.quantity;
    CHECK(amount >= 10 && amount <= 50);
    CHECK(step_field_game(&game, talk) && game.talk.prompt == SEARCH_OFFER);
    for(unsigned i = 0; i < 12; i++) CHECK(step_field_game(&game, wait));
    CHECK(step_field_game(&game, talk) && step_field_game(&game, talk));
    CHECK(game.event.active && game.event.amount == amount && !game.talk.visible);
    CHECK(step_field_game(&game, wait) && game.event.burst.active);
    for(unsigned i = 0; i < 128; i++) {
      CHECK(game.event.burst.elapsed == i);
      CHECK(step_field_game(&game, wait));
      if(i < 8) {
        static FieldScreen background;
        CHECK(render_field_game(&game, screen));
        game.event.burst.active = false;
        CHECK(render_field_game(&game, background));
        game.event.burst.active = true;
        CHECK(memcmp(screen, background, sizeof screen) != 0);
      }
    }
    CHECK(!game.event.burst.active && heroes[0].hp == hp[0]);
    CHECK(step_field_game(&game, wait) && game.talk.visible && game.talk.cursor.script == 300);
    CHECK(render_field_game(&game, screen) && step_field_game(&game, talk));
    CHECK(step_field_game(&game, wait) && game.event.cursor.event == 70);
    CHECK(step_field_game(&game, wait) && heroes[1].hp == hp[1]-amount);
    CHECK(heroes[0].hp == (fatal ? 0 : hp[0]-amount));
    if(fatal) {
      CHECK(step_field_game(&game, wait) && game.talk.visible && game.talk.cursor.script == 294);
      CHECK(render_field_game(&game, screen) && step_field_game(&game, talk));
    }
    for(unsigned i = 0; i < 5 && game.event.active; i++) CHECK(step_field_game(&game, wait));
    CHECK(!game.event.active && !game.talk.visible);
    if(fatal) CHECK(game.objects.map == 0 && heroes[0].hp > 6);
    else CHECK(step_field_game(&game, talk) && game.talk.cursor.script == 57);
  }
}

static void test_full_capsule(void) {
  static FieldGame game;
  static FieldScreen screen;
  FieldControls idle = {.direction=FACE_NONE}, confirm = {.direction=FACE_NONE,.interact=true};
  enum { USE_HEAL, DISCARD_OLD, ALL_PROTECTED };
  for(unsigned action = USE_HEAL; action <= ALL_PROTECTED; action++) {
    CHECK(start_field_game(&game));
    CHECK(select_field_appearance(&game.look,2,-1,NULL,false));
    CHECK(load_saved_map(&game,(Arrival){2,{344,616},FACE_UP}));
    for(unsigned i = 0; i < SUPPORT_CAPACITY; i++)
      CHECK(give_support_card(&game.inventory,support_attributes,
                              i && action != ALL_PROTECTED ? HP_50_CARD : CARD_DRAGON_RADAR,0) == SUPPORT_ADDED);
    SupportInventory before = game.inventory;
    CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE,.menu=true}));
    for(unsigned i = 0; i < 30; i++) CHECK(step_field_game(&game,idle));
    CHECK(step_field_game(&game,(FieldControls){.direction=FACE_DOWN}));
    CHECK(step_field_game(&game,confirm) && game.talk.search.active);
    for(unsigned i = 0; i < 120; i++) CHECK(step_field_game(&game,idle));
    CHECK(render_field_game(&game,screen) && game.talk.searched->kind == 16);
    CHECK(step_field_game(&game,confirm));
    for(unsigned i = 0; i < 8; i++) CHECK(step_field_game(&game,idle));
    CHECK(game.fieldMenu && game.talk.search.page == CAPSULE_WARNING);
    for(unsigned i = 0; i < 80; i++) CHECK(step_field_game(&game,idle));
    CHECK(step_field_game(&game,confirm) && game.talk.search.page == BAG_QUESTION);
    for(unsigned i = 0; i < 80; i++) CHECK(step_field_game(&game,idle));
    CHECK(step_field_game(&game,confirm));
    for(unsigned i = 0; i < 12; i++) CHECK(step_field_game(&game,idle));
    if(action == ALL_PROTECTED) {
      CHECK(game.talk.search.page == CARD_DECLINED && game.bag.mode == BAG_CLOSED);
      for(unsigned i = 0; i < 80; i++) CHECK(step_field_game(&game,idle));
      CHECK(step_field_game(&game,confirm));
      for(unsigned i = 0; i < 12; i++) CHECK(step_field_game(&game,idle));
      CHECK(!game.talk.visible && !game.fieldMenu && !memcmp(&game.inventory,&before,sizeof before));
      continue;
    }
    CHECK(game.talk.search.replacing && game.bag.mode == BAG_BROWSE && render_field_game(&game,screen));
    FieldControls down = {.direction=FACE_DOWN}, cancel = {.direction=FACE_NONE,.leave=true};
    CHECK(step_field_game(&game,cancel) && game.bag.mode == BAG_BROWSE);
    CHECK(step_field_game(&game,confirm) && game.bag.mode == BAG_ACTION);
    CHECK(step_field_game(&game,down));
    CHECK(step_field_game(&game,confirm) && game.bag.mode == BAG_WARNING);
    CHECK(step_field_game(&game,cancel) && game.bag.mode == BAG_ACTION);
    CHECK(step_field_game(&game,cancel) && game.bag.mode == BAG_BROWSE);
    CHECK(step_field_game(&game,confirm) && game.bag.mode == BAG_ACTION);
    CHECK(step_field_game(&game,confirm) && game.bag.mode == BAG_RADAR);
    CHECK(step_field_game(&game,cancel) && game.bag.mode == BAG_BROWSE);
    CHECK(!memcmp(&game.inventory,&before,sizeof before));
    CHECK(step_field_game(&game,down) && game.bag.slot == 1);
    CHECK(step_field_game(&game,confirm) && game.bag.mode == BAG_ACTION);
    if(action == DISCARD_OLD) {
      CHECK(step_field_game(&game,down));
      CHECK(step_field_game(&game,confirm) && game.bag.mode == BAG_DISCARD);
      CHECK(step_field_game(&game,confirm));
    } else {
      game.battle.party.heroes[0].hp = 1;
      CHECK(step_field_game(&game,confirm) && game.bag.mode == BAG_TARGET);
      CHECK(step_field_game(&game,confirm) && game.bag.mode == BAG_RECOVER);
      for(unsigned i = 0; i < 200 && game.bag.mode != BAG_CLOSED; i++) CHECK(step_field_game(&game,idle));
      CHECK(game.battle.party.heroes[0].hp > 1);
    }
    CHECK(game.bag.mode == BAG_CLOSED && !game.talk.search.replacing);
    CHECK(game.inventory.count == SUPPORT_CAPACITY && game.inventory.cards[0].type == CARD_DRAGON_RADAR);
    CHECK(game.inventory.cards[SUPPORT_CAPACITY-1].type == REDRAW_CARD);
    for(unsigned i = 0; i < 3; i++) CHECK(step_field_game(&game,idle));
    CHECK(!game.fieldMenu && render_field_game(&game,screen));
    CHECK(!game.talk.visible);
  }
}

static void test_cave_player(void) {
  test_full_capsule();
  static FieldGame game;
  static FieldScreen screen;
  CHECK(start_field_game(&game));
  PlayerMotion *player = &game.field.player;
  FieldControls talk = {.direction=FACE_NONE,.interact=true};
  const WorldPoint earth[] = {{856,880},{800,784}}, cave[] = {{1152,1240},{640,32}};
  const WorldPoint chests[] = {{344,616},{264,1032},{256,280}};
  const unsigned rewards[] = {REDRAW_CARD, MAX_ATTACK_CARD, CARD_FLIGHT};
  for(unsigned entrance = 0; entrance < 2; entrance++) {
    player->position = earth[entrance];
    game.field.clock.countdown = 255;
    for(unsigned i = 0; i < 8+entrance; i++)
      CHECK(step_field_game(&game, (FieldControls){.direction=entrance ? FACE_DOWN : FACE_UP}));
    CHECK(game.objects.map == 2 && game.building == -1 && game.battle.zoneId == 1);
    CHECK(field_command_menu(&game).window == INDOOR_WINDOW);
    CHECK(game.battle.zone.groups[0] == 1 && game.battle.zone.groups[7] == 4);
    CHECK(player->position.x == cave[entrance].x && player->position.y == cave[entrance].y);
    CHECK(render_field_game(&game, screen));
    game.field.clock.countdown = 255;
    for(unsigned i = 0; i < 3; i++) {
      player->position = chests[i];
      player->facing = FACE_UP;
      if(entrance) {
        CHECK(step_field_game(&game,(FieldControls){.menu=true,.direction=FACE_NONE}));
        CHECK(step_field_game(&game,(FieldControls){.direction=FACE_DOWN}));
      }
      CHECK(step_field_game(&game, talk) && game.talk.visible);
      CHECK(game.talk.cursor.script == (entrance ? 6u : 56u));
      CHECK(game.talk.searched->kind == 16 && render_field_game(&game, screen));
      CHECK(step_field_game(&game, talk) && !game.talk.visible);
      CHECK(game.inventory.count == (entrance ? 3 : i+1));
      CHECK(game.inventory.cards[i].type == rewards[i]);
    }
    player->position = (WorldPoint){1200,832};
    CHECK(step_field_game(&game, talk) && game.talk.visible);
    CHECK(step_field_game(&game, talk) && game.talk.prompt == SEARCH_OFFER);
    CHECK(render_field_game(&game, screen));
    if(!entrance) {
      CHECK(step_field_game(&game, (FieldControls){.direction=FACE_DOWN,.interact=true}));
      CHECK(!game.talk.visible && game.inventory.count == 3);
    } else {
      game.inventory.count = SUPPORT_CAPACITY;
      game.inventory.cards[0].attributes |= CARD_PROTECTED;
      game.inventory.cards[1].attributes = 0;
      for(unsigned i = 0; i < 3; i++) CHECK(step_field_game(&game, talk) && game.talk.visible);
      CHECK(game.talk.prompt == REPLACE_CARD && render_field_game(&game, screen));
      CHECK(step_field_game(&game, talk) && game.talk.visible);
      CHECK(step_field_game(&game, (FieldControls){.direction=FACE_RIGHT}));
      CHECK(step_field_game(&game, talk) && !game.talk.visible);
      CHECK(game.inventory.count == SUPPORT_CAPACITY && game.inventory.cards[0].type == REDRAW_CARD);
      CHECK(game.inventory.cards[SUPPORT_CAPACITY-1].type == HP_50_CARD);
    }
    player->position = cave[entrance];
    for(unsigned i = 0; i < 17-entrance; i++)
      CHECK(step_field_game(&game, (FieldControls){.direction=entrance ? FACE_UP : FACE_DOWN}));
    CHECK(game.objects.map == 0 && game.battle.zoneId == 3 && game.battle.zone.groups[0] == 10);
    CHECK(player->position.x == earth[entrance].x && player->position.y == earth[entrance].y);
    CHECK(render_field_game(&game, screen));
  }
}

/* tests/follow-up.inputs. Takeoff begins at frame 3042 and the
 * first northward step is at 3194. The picture follows the field
 * update by one frame, through the last scroll before the fight. */
/* Timing input from the frame wait in follow-up.inputs. At takeoff
 * the second stream has one draw left. Count the completed iterations
 * during ascent, hover and movement, less one per field update already
 * supplied by the host. No card ranks or battle draws are injected. */
static void sample_flight_clock(RandomStreams *rng, unsigned tick, bool later) {
  if(!tick) {
    *rng = (RandomStreams){0x05b1,0xf0dc};
    next_random(&rng->second);
  }
  if(tick == 59) advance_waits(rng,14673-60);
  if(tick == 151) advance_waits(rng,21343-92);
  if(tick == 273) advance_waits(rng,(later ? 23481 : 23507)-122);
}

typedef enum { HOST_CLOCK, ROM_CLOCK, ROM_LATE_START } FlightClock;
static void fly_to_kaiwareman(FieldGame *game, FlightClock clock) {
  unsigned firstStep = clock == ROM_LATE_START ? 153 : 152;
  static FieldScreen screen;
  uint8_t hashes[214*64+1];
  char digest[65];
  CHECK(start_field_game(game));
  for(unsigned tick = 0; tick < 274; tick++) {
    CHECK(game->battle.encounter.phase == NO_BATTLE);
    if(clock != HOST_CLOCK) sample_flight_clock(&game->battle.rng,tick,clock == ROM_LATE_START);
    CHECK(step_field_game(game,(FieldControls){.direction=tick >= firstStep ? FACE_UP : FACE_NONE,
                                                .toggleFlight=tick == 0}));
    unsigned steps = tick < firstStep ? 0 : tick-firstStep+1;
    unsigned y = 2688-2*steps;
    CHECK(game->field.player.position.y == y && game->field.player.position.x == 2160);
    CHECK(game->field.camera.position.y == (y > 2680 ? 2560 : y-120));
    CHECK(game->field.camera.position.x == 2032);
    CHECK(game->field.clock.pressure == (steps < (clock == ROM_LATE_START ? 1u : 2u) ? 2 : 3));
    if(clock != ROM_LATE_START && tick >= 59 && tick < 273) {
      CHECK(render_field_game(game,screen));
      dbz_sha256(&screen[0][0][0],sizeof screen,(char *)hashes+64*(tick-59));
    }
  }
  CHECK(game->battle.encounter.phase == ENTER_COMMANDS && game->battle.encounter.group == 0);
  if(clock == ROM_LATE_START) return;
  dbz_sha256(hashes,214*64,digest);
  CHECK(!strcmp(digest,"2c7abb7e8c971b9709b67eb2749ae2ed0b2882323ef0180138d0569868bf4c4b"));
}

static void test_field_player(void) {
  static FieldGame game;
  CHECK(start_field_game(&game));
  check_screen(&game, "98b76bbdb01d5a85fe382c3cf0f951342e721b9c0cb6a39b2dac93404744b629");
  for(unsigned i = 0; i < 32; i++)
    CHECK(step_field_game(&game, (FieldControls){.direction=i < 4 ? FACE_DOWN : FACE_RIGHT}));
  FieldControls talk = {.direction=FACE_NONE,.interact=true};
  for(unsigned visit = 0; visit < 2; visit++) {
    CHECK(step_field_game(&game, (FieldControls){.direction=FACE_UP,.interact=true}));
    CHECK(game.building == 0);
    if(!visit) check_screen(&game, "a77471f8f0d22912363f97d5d76681c2f99156d3374fc3e04b4c8ad4cff5f699");
    for(unsigned i = 0; i < 41; i++)
      CHECK(step_field_game(&game, (FieldControls){.direction=i < 9 ? FACE_LEFT : FACE_UP}));
    if(visit) CHECK(step_field_game(&game,(FieldControls){.menu=true,.direction=FACE_NONE}));
    CHECK(step_field_game(&game, talk));
    CHECK(game.talk.visible && game.talk.cursor.script == (visit ? 21u : 19u));
    if(!visit) check_screen(&game, "9311b5aeb5b87e3d6294960cc570c839df7bfbe5e29bb129c2e35ca5d474e3fd");
    unsigned pages = 0;
    while(game.talk.visible) {
      CHECK(++pages <= 6);
      CHECK(step_field_game(&game, talk));
    }
    CHECK(visit || pages == 6);
    CHECK(game.inventory.count == 1 && game.inventory.cards[0].type == 25);
    CHECK(step_field_game(&game, (FieldControls){.direction=FACE_NONE,.leave=true}));
    CHECK(game.building == -1 && game.field.player.position.x == 2188);
    reload_outdoors(&game);
  }
  CHECK(step_field_game(&game, (FieldControls){.direction=FACE_UP,.interact=true}));
  for(unsigned slot = 1; slot <= 2; slot++) {
    game.field.player.position = game.objects.walkers[slot].position;
    game.field.player.position.y += 16;
    game.field.player.facing = FACE_UP;
    CHECK(step_field_game(&game, talk) && game.talk.visible);
    CHECK(game.talk.cursor.script == 16+slot);
    for(unsigned i = 0; i < 6 && game.talk.visible; i++) CHECK(step_field_game(&game, talk));
    CHECK(!game.talk.visible && game.balance == 40);
  }
  CHECK(game.inventory.count == 2 && game.inventory.cards[1].type == 23);
  CHECK(start_field_game(&game));
  for(unsigned i = 0; i <= 120; i++)
    CHECK(step_field_game(&game, (FieldControls){.direction=i > 72 ? FACE_LEFT : FACE_NONE,
                                                .toggleFlight=i == 0}));
  CHECK(game.field.player.flying && game.field.player.position.x == 2064);
  reload_outdoors(&game);
  check_screen(&game, "735c11a315ed64d4285f0a58f5d01afa8fcffd08fbf4350ddf394cc92b34fcf4");
  CHECK(step_field_game(&game, (FieldControls){.direction=FACE_NONE,.flight.stop=true}));
  CHECK(game.field.player.stopped);
}

static void test_hand_items(void) {
  static FieldGame game;
  static FieldScreen screen;
  FieldControls open = {.direction=FACE_NONE,.cards=true};
  FieldControls confirm = {.direction=FACE_NONE,.interact=true};
  FieldControls back = {.direction=FACE_NONE,.leave=true};
  FieldControls right = {.direction=FACE_RIGHT};
  for(unsigned fighting = 0; fighting < 2; fighting++) {
    for(unsigned type = 0; type < SUPPORT_TYPES; type++) {
      if(!changes_hand(type)) continue;
      CHECK(start_field_game(&game));
      game.inventory = (SupportInventory){.count=2,.cards={{type,support_attributes[type]},{25,210}}};
      PlayerHand *field = &game.battle.party.hand;
      for(unsigned i = 0; i < HAND_SIZE; i++) field->cards[i] = (BattleCard){8,8,5};
      if(fighting) CHECK(start_field_battle(&game, 0));
      PlayerHand *hand = fighting ? &game.battle.encounter.hand : field;
      CHECK(step_field_game(&game, open) && game.bag.mode == BAG_BROWSE);
      if(type == CARD_GOKU) {
        if(!fighting) {
          CHECK(step_field_game(&game,confirm) && game.bag.mode == BAG_BROWSE);
          continue;
        }
        for(unsigned i = 0; i < HAND_SIZE; i++) hand->cards[i].suit = 7;
      }
      if(!affects_whole_hand(type)) {
        CHECK(step_field_game(&game, confirm) && game.bag.mode == BAG_BROWSE);
        CHECK(game.inventory.count == 2);
      }
      hand->cards[1] = hand->cards[4] = (BattleCard){1,2,3};
      CHECK(step_field_game(&game, confirm) && game.bag.mode == BAG_HAND);
      CHECK(step_field_game(&game, back) && game.bag.mode == BAG_BROWSE);
      CHECK(game.inventory.count == 2);
      CHECK(step_field_game(&game, confirm) && step_field_game(&game, right));
      CHECK(game.bag.change.slot == (affects_whole_hand(type) ? 0u : 4u));
      CHECK(step_field_game(&game, confirm) && game.bag.mode == BAG_CHANGING_HAND);
      for(unsigned i = 0; game.bag.mode == BAG_CHANGING_HAND; i++) {
        CHECK(i < 640 && game.inventory.count == 2);
        if(i%16 == 0) CHECK(render_field_game(&game, screen));
        CHECK(step_field_game(&game, back));
      }
      CHECK(game.inventory.count == 1 && game.inventory.cards[0].type == 25);
      if(type == CARD_TURTLE) {
        check_card(hand->cards[1], (BattleCard){2,1,3});
        check_card(hand->cards[4], (BattleCard){2,1,3});
      } else if(type == CARD_GOKU) {
        check_card(hand->cards[1], (BattleCard){1,2,3});
        check_card(hand->cards[4], (BattleCard){8,8,7});
        uint16_t tiles[6][4];
        CHECK(battle_card_tiles(tiles,hand->cards[4]));
        CHECK(tiles[2][1] == 0x391d && tiles[3][2] == 0x3920);
      } else if(type == REDRAW_CARD) {
        CHECK(hand->count == HAND_SIZE);
        CHECK(hand->cards[0].attack != 8 || hand->cards[0].defense != 8 || hand->cards[0].suit != 5);
      } else {
        check_card(hand->cards[1], (BattleCard){1,2,3});
        check_card(hand->cards[4], (BattleCard){type == MAX_ATTACK_CARD ? 8 : 1,
          type == MAX_DEFENSE_CARD ? 8 : 2, type == TECHNIQUE_CARD ? 5 : 3});
      }
      CHECK(step_field_game(&game, back) && game.bag.mode == BAG_CLOSED);
      if(fighting) {
        CHECK(game.battle.encounter.phase == ENTER_COMMANDS);
        check_card(field->cards[0], (BattleCard){8,8,5});
      } else {
        CHECK(start_field_battle(&game, 0));
        for(unsigned i = 0; i < HAND_SIZE; i++)
          check_card(game.battle.encounter.hand.cards[i], hand->cards[i]);
      }
    }
  }
}

static void test_game_over(void) {
  static FieldGame game;
  static FieldScreen screen;
  static char hashes[831*64+1];
  char digest[65];
  FieldControls idle = {.direction=FACE_NONE};
  CHECK(start_field_game(&game));
  /* Rev 1 battle loss, from the first black frame before the stars
   * through the looping sign. Seed immediately before the 32 draws. */
  game.battle.rng.first = 0x2a27;
  CHECK(begin_game_over(&game) && game.defeat.fighter == F_VEGETA);
  for(unsigned i = 0; i < 831; i++) {
    CHECK(game.opening == GAME_OVER && render_field_game(&game,screen));
    dbz_sha256(&screen[0][0][0],sizeof screen,hashes+64*i);
    CHECK(step_field_game(&game,idle));
  }
  dbz_sha256((uint8_t *)hashes,sizeof hashes-1,digest);
  CHECK(!strcmp(digest,"0b057a9dc1901ee44730ca2fb77ee89ff80f60ae50c67e5fa1bf5b0eca959df6"));
  CHECK(step_field_game(&game,(FieldControls){.menu=true,.direction=FACE_NONE}));
  CHECK(game.opening == TITLE_SCREEN && !game.openingTick);

  static const struct { unsigned foe, drawing; } variants[] = {
    {F_VEGETA75,F_VEGETA75}, {F_FRIEZA1,F_FRIEZA1}, {F_FRIEZA2,F_FRIEZA2},
    {F_FRIEZA3,F_FRIEZA3}, {F_FRIEZA4,F_FRIEZA4}, {F_FRIEZA99,F_FRIEZA1},
    {F_FRIEZA100,F_FRIEZA3}, {F_FRIEZA104,F_FRIEZA4}, {F_RADITZ,F_FRIEZA1}
  };
  for(unsigned i = 0; i < sizeof variants/sizeof *variants; i++) {
    game.objects.map = 9;
    game.battle.encounter.enemies.slots[0].type = variants[i].foe;
    CHECK(begin_game_over(&game) && game.defeat.fighter == variants[i].drawing);
    for(unsigned tick = 1; tick <= 730; tick++) {
      CHECK(step_field_game(&game,idle));
      if(tick == 140 || tick == 180 || tick == 640 || tick == 730)
        CHECK(render_field_game(&game,screen));
    }
  }
  game.training.travelMode = 16;
  CHECK(begin_game_over(&game) && game.defeat.fighter == F_FRIEZA1);
}

static void test_required_fighter(void) {
  static FieldGame game;
  Battery battery = {0};
  CHECK(start_field_game(&game));
  game.balance = 85;
  CHECK(save_field(&game,&battery,0));
  FieldControls next = {.direction=FACE_NONE,.interact=true};
  for(unsigned scene = 0; scene < 4; scene++) {
    if(scene == 0) {
      visit_trainer(&game,40);
      for(unsigned i = 0; i < 5; i++) CHECK(step_field_game(&game,next));
      walk_to_training_floor(&game,75);
    } else {
      CHECK(start_field_game(&game));
      game.objects.map = scene == 1 ? 2 : scene == 2 ? 22 : 25;
      CHECK(start_field_battle(&game,86));
    }
    /* The same knockout ends Earth training, the Earth cave fight and
     * the eastern Namek fight, but Goku can fight on in the final area. */
    Encounter *b = &game.battle.encounter;
    b->phase = TAKING_TURNS;
    b->orders.ready = true;
    b->heroes[1].hp = 1;
    b->heroStatus[1].active = true;
    unsigned foe = 0;
    while(foe < ENEMY_SLOTS && !b->enemies.slots[foe].present) foe++;
    CHECK(foe < ENEMY_SLOTS);
    b->pendingActor = (Turn){ENEMY_TURN,foe};
    b->activeMove = (ResolvedMove){1,16,255};
    b->targets.count = 1;
    b->targets.slots[0] = 1;
    b->round.allies[0].state = ALREADY_ACTED;
    b->round.allies[1].state = READY_TO_ACT;
    b->round.enemies[foe].state = READY_TO_ACT;
    b->orders.enemySpent[foe] = 7;
    CHECK(step_field_game(&game,next));
    CHECK(hero_available(&b->heroes[0]) && !b->heroes[1].hp);
    CHECK(b->phase == (scene == 3 ? TAKING_TURNS : DEFEAT));
    if(scene == 0) {
      for(unsigned i = 0; i < 20 && b->phase != NO_BATTLE; i++) CHECK(step_field_game(&game,next));
      CHECK(game.opening == GAME_OVER && !game.event.active && !game.training.trainingMatch);
      CHECK(step_field_game(&game,next) && game.opening == TITLE_SCREEN);
      FieldControls idle = {.direction=FACE_NONE};
      for(unsigned i = 0; i < 146; i++) CHECK(step_field_game(&game,idle));
      CHECK(offer_continue(&game,&battery) && game.titleMenu.active);
      for(unsigned i = 0; i < 16; i++) CHECK(step_field_game(&game,idle));
      CHECK(step_field_game(&game,(FieldControls){.direction=FACE_LEFT}) && game.titleMenu.resume);
      CHECK(step_field_game(&game,next) && game.loadMenu.active);
      for(unsigned i = 0; i < SLOT_INPUT_START; i++) CHECK(step_field_game(&game,idle));
      CHECK(step_field_game(&game,next) && game.loadMenu.confirming);
      for(unsigned i = 0; i < LOAD_QUESTION+SAVE_EXIT_FRAMES; i++) CHECK(step_field_game(&game,next));
      CHECK(game.opening == PLAYING && game.returnFromSave && game.balance == 85);
      CHECK(hero_available(&game.battle.party.heroes[1]));
    }
  }
}

static void test_awakening_speech(void) {
  static FieldGame game;
  static FieldScreen screen;
  CHECK(start_field_game(&game));
  game.objects.map = 25; /* Final battle on Namek, where Piccolo may fall. */
  CHECK(start_field_battle(&game,86));
  FieldControls next = {.direction=FACE_NONE,.interact=true};
  Encounter *b = &game.battle.encounter;
  CHECK(create_hero(&b->heroes[0],b->rules.growth,b->rules.catalog,PATH_GOKU,47));
  b->phase = TAKING_TURNS;
  b->orders.ready = true;
  b->heroes[1].hp = 1;
  b->heroStatus[1].active = true;
  b->pendingActor = (Turn){ENEMY_TURN,0};
  b->activeMove = (ResolvedMove){1,16,255};
  b->targets.count = 1;
  b->targets.slots[0] = 1;
  b->round.allies[1].state = READY_TO_ACT;
  b->round.enemies[0].state = READY_TO_ACT;
  b->orders.enemySpent[0] = 7;
  CHECK(step_field_game(&game,next));
  CHECK(!b->heroes[1].hp && b->fallenAllies == fallen_ally_bit(F_PICCOLO));
  CHECK(b->heroes[0].type != F_GOKU59 && !game.battle.awakening.line);

  /* Give Goku a queued Kaioken and two additional losses from earlier hits. */
  b->fallenAllies |= fallen_ally_bit(F_KRILLIN) | fallen_ally_bit(F_GOHAN);
  b->pendingActor = (Turn){ALLY_TURN,0};
  b->activeMove = (ResolvedMove){0x33,16,20};
  b->orders.heroes[0].transform = true;
  b->targets.slots[0] = b->nextTarget = 0;
  b->round.allies[0].state = READY_TO_ACT;
  unsigned hp = b->enemies.slots[0].hp;
  for(unsigned i = 0; i < 5 && !game.battle.awakening.line; i++) CHECK(step_field_game(&game,next));
  CHECK(b->heroes[0].type == F_GOKU59 && b->heroes[0].ki == 189 && b->heroes[0].hp == 800);
  CHECK(!b->fallenAllies && b->orders.allySpent[0] == 7 && b->enemies.slots[0].hp == hp);
  const unsigned lines[] = {285,286,286,287,288,289};
  RandomStreams before = game.battle.rng;
  for(unsigned i = 0; i < 6; i++) {
    AwakeningSpeech speech = game.battle.awakening;
    CHECK(speech.line == lines[i] && render_field_game(&game,screen));
    if(speech.line == ACCUSE_FRIEZA || speech.line == SUPER_SAIYAN) {
      static FieldScreen blank, first;
      memcpy(blank,screen,sizeof blank);
      for(unsigned frame = 1; frame <= 60; frame++) {
        CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE}));
        CHECK(render_field_game(&game,screen));
        CHECK(!memcmp(blank,screen,168*sizeof screen[0]));
        bool empty = !memcmp(blank+168,screen+168,72*sizeof screen[0]);
        CHECK(empty == (frame < 30));
        if(frame == 30) memcpy(first,screen,sizeof first);
      }
      CHECK(memcmp(first,screen,sizeof first));
    }
    if(speech.line == SHOUT_FRIEZA) {
      static FieldScreen normal;
      memcpy(normal,screen,sizeof normal);
      for(unsigned tick = 1; tick <= 146; tick++) {
        CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE}));
        CHECK(render_field_game(&game,screen));
        CHECK(game.soundCue == (tick == 30 ? CUE_AWAKENING : CUE_SILENT));
        if(tick == 29 || tick == 31) {
          static FieldGame skipped;
          skipped = game;
          CHECK(step_field_game(&skipped,(FieldControls){.direction=FACE_NONE,.leave=true}));
          CHECK(!skipped.battle.awakening.line && !skipped.battle.awakeningSound);
          CHECK(skipped.soundCue == (tick == 29 ? CUE_SILENT : CUE_END_AWAKENING));
        }
        bool gold = tick >= 126 || (tick >= 30 && (tick-30)%16 < 8);
        /* Compare the portrait separately from the animated backdrop. */
        bool same = true;
        for(unsigned y = 176; y < 208; y++)
          if(memcmp(&screen[y][16],&normal[y][16],32*3)) same = false;
        CHECK(same != gold);
      }
    }
    if(i == 1) CHECK(speech.first == F_GOHAN && speech.second == F_PICCOLO);
    if(i == 2) CHECK(speech.first == F_KRILLIN && speech.second == F_UNKNOWN82);
    CHECK(!memcmp(&game.battle.rng,&before,sizeof before));
    CHECK(step_field_game(&game,next));
  }
  CHECK(!game.battle.awakening.line);
  CHECK(game.soundCue == CUE_END_AWAKENING && !game.battle.awakeningSound);
}

static void test_frog_card(void) {
  static FieldGame game;
  static FieldScreen screen;
  const unsigned groups[] = {79,80,104,105,81};
  for(unsigned i = 0; i < 9; i++) {
    unsigned group = groups[i%5];
    CHECK(start_field_game(&game));
    CHECK(start_field_battle(&game,group));
    game.inventory = (SupportInventory){.count=4,
      .cards={{CARD_STORY_FROG,200},{CARD_FROG,201},{8,202},{CARD_FROG,203}},
      .wishes={0,0,1,0}};
    Encounter *b = &game.battle.encounter;
    if(i >= 5) game.inventory.count = 1; /* Only the story Frog remains. */
    unsigned slot = group == 81 ? 0 : 1;
    b->phase = TAKING_TURNS;
    Enemy *captain = &b->enemies.slots[slot];
    captain->hp = 1;
    b->round.allies[0].state = ALREADY_ACTED;
    captain->card = (BattleCard){.suit=5,.attack=9,.defense=4};
    b->round.enemies[slot] = (Initiative){.rating=200,.state=READY_TO_ACT,.card=captain->card};
    b->heroes[0].power = captain->power+1;
    Hero before = b->heroes[0];
    CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE,.interact=true}));
    CHECK(render_field_game(&game,screen));
    CHECK(game.battle.last.move.id == 0x2e && game.battle.last.actor.slot == slot);
    if(i >= 5) {
      CHECK(!game.battle.last.frogUsed && game.inventory.count == 1);
      CHECK(b->phase == TAKING_TURNS && !game.battle.last.damage.damage);
      /* With this deal, the two forms roll a hit and a miss respectively. */
      if(group == 79 || group == 80) {
        CHECK(game.battle.last.bodiesChanged && b->bodyChange.active);
        CHECK(captain->type == before.type && captain->hp == before.hp);
        CHECK(b->heroes[0].type == F_GINYU && b->heroes[0].hp == 10);
      } else {
        CHECK(!game.battle.last.bodiesChanged && !b->bodyChange.active);
        CHECK(!memcmp(&b->heroes[0],&before,sizeof before) && captain->hp == 1);
      }
      continue;
    }
    if(group == 81) {
      CHECK(b->phase == BODY_CHANGED && !game.battle.last.frogUsed && game.inventory.count == 4);
      continue;
    }
    CHECK(game.battle.last.frogUsed && !game.battle.last.announcement);
    CHECK(!memcmp(&b->heroes[0],&before,sizeof before));
    CHECK(!b->enemies.slots[slot].present && !b->enemies.slots[slot].hp);
    CHECK(b->phase == TAKING_TURNS && b->enemies.count == 1 && b->enemies.slots[2].present);
    CHECK(game.inventory.count == 3 && game.inventory.cards[0].type == CARD_STORY_FROG);
    CHECK(game.inventory.cards[1].type == 8 && game.inventory.wishes[1] == 1);
    CHECK(game.inventory.cards[2].type == CARD_FROG && game.inventory.cards[2].attributes == 203);
  }
}

static void test_radar_menu(void) {
  static FieldGame game;
  static FieldScreen screen;
  FieldControls open = {.direction=FACE_NONE,.cards=true};
  FieldControls confirm = {.direction=FACE_NONE,.interact=true};
  FieldControls idle = {.direction=FACE_NONE};
  FieldControls close = {.direction=FACE_NONE,.leave=true};
  CHECK(start_field_game(&game));
  game.inventory = (SupportInventory){0};
  CHECK(give_support_card(&game.inventory,support_attributes,CARD_DRAGON_RADAR,0) == SUPPORT_ADDED);
  CHECK(step_field_game(&game,open) && render_field_game(&game,screen));
  unsigned tick = game.tick;
  CHECK(step_field_game(&game,confirm) && game.bag.mode == BAG_RADAR);
  for(unsigned i = 0; i < 5; i++) {
    CHECK(game.bag.zoom == i%4 && render_field_game(&game,screen));
    RadarSignals dots = scan_radar(game.bag.radar,&game.inventory,game.bag.zoom);
    CHECK(dots.count == (i == 3));
    CHECK(step_field_game(&game,confirm) && game.bag.radarPress == 2);
    CHECK(game.soundCue == CUE_RADAR_ZOOM);
    CHECK(render_field_game(&game,screen));
    CHECK(step_field_game(&game,idle) && step_field_game(&game,idle));
  }
  CHECK(step_field_game(&game,close) && game.bag.mode == BAG_CLOSED && game.tick == tick);
  CHECK(game.inventory.count == 1 && game.inventory.cards[0].type == CARD_DRAGON_RADAR);
  game.field.player.position = (WorldPoint){856,864};
  CHECK(step_field_game(&game,idle) && game.objects.map == 2);
  reload_outdoors(&game);
  CHECK(step_field_game(&game,open) && step_field_game(&game,confirm));
  CHECK(game.bag.zoom == 0 && game.bag.radar.interior && game.bag.radar.entrance.x == 856);
  RadarSignals dots = scan_radar(game.bag.radar,&game.inventory,0);
  CHECK(dots.count == 1 && dots.points[0].x == 114 && dots.points[0].y == 113);
  CHECK(step_field_game(&game,close));
  CHECK(start_field_game(&game) && start_field_battle(&game,0));
  game.inventory = (SupportInventory){.count=1,.cards={{CARD_DRAGON_RADAR,CARD_FIELD|CARD_PROTECTED}}};
  CHECK(step_field_game(&game,open) && step_field_game(&game,confirm));
  CHECK(game.bag.mode == BAG_BROWSE && game.inventory.count == 1);
}

static void test_flight_card(void) {
  static FieldGame game;
  static FieldScreen screen;
  FieldControls open = {.direction=FACE_NONE,.cards=true};
  FieldControls confirm = {.direction=FACE_NONE,.interact=true};
  FieldControls idle = {.direction=FACE_NONE};
  for(unsigned trial = 0; trial < 3; trial++) {
    CHECK(start_field_game(&game));
    game.inventory = (SupportInventory){.count=2,.cards={{CARD_FLIGHT,CARD_FIELD},
                                                         {CARD_BUBBLES,CARD_FIELD}}};
    if(trial == 2) {
      game.field.player.position = (WorldPoint){856,864};
      CHECK(step_field_game(&game,idle) && game.objects.map == 2);
    }
    WorldPoint entry = game.field.player.position, camera = game.field.camera.position;
    game.field.player.position.x += 24;
    if(trial == 1) {
      CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE,.toggleFlight=true}));
      while(game.field.animating) CHECK(step_field_game(&game,idle));
      CHECK(game.field.player.flying);
    }
    reload_outdoors(&game);
    CHECK(step_field_game(&game,open) && render_field_game(&game,screen));
    CHECK(step_field_game(&game,confirm) && game.bag.mode == BAG_CLOSED);
    CHECK(game.event.active && game.event.cursor.event == 72);
    CHECK(game.inventory.count == 1 && game.inventory.cards[0].type == CARD_BUBBLES);
    bool takeoff = false, landing = false;
    for(unsigned tick = 0; game.event.active && tick < 320; tick++) {
      CHECK(step_field_game(&game,idle) && render_field_game(&game,screen));
      if(game.field.animating) {
        takeoff |= game.field.animation.action == TAKE_OFF;
        landing |= game.field.animation.action == LAND;
      }
    }
    CHECK(!game.event.active && landing && takeoff == (trial != 1));
    CHECK(!(game.flags[4]&1) && !game.field.player.flying && !game.field.animating);
    CHECK(game.field.player.position.x == entry.x && game.field.player.position.y == entry.y);
    CHECK(game.field.camera.position.x == camera.x && game.field.camera.position.y == camera.y);
    CHECK(game.objects.map == (trial == 2 ? 2 : 0));
    reload_outdoors(&game);
  }
  /* Simulate the portable format before it stored a Flight destination. */
  CHECK(start_field_game(&game));
  game.field.player.position.x += 32;
  WorldPoint saved = game.field.player.position;
  Battery battery = {0};
  SaveRecord record;
  CHECK(save_field(&game,&battery,0) && read_save(&battery,0,&record) == SAVE_PRIMARY);
  game.battle.pursuitReturns = 2;
  CHECK(save_field(&game,&battery,1) && load_field(&game,&battery,1));
  CHECK(game.battle.pursuitReturns == 2);
  memset(record.progress+0xbf,0,17);
  CHECK(write_save(&battery,0,&record) && load_field(&game,&battery,0));
  CHECK(!game.battle.pursuitReturns);
  Arrival landing;
  WorldPoint camera;
  CHECK(flight_destination(&game,&landing,&camera));
  CHECK(landing.position.x == saved.x && landing.position.y == saved.y);

  CHECK(start_field_game(&game) && building_return(&landing,8));
  game.field.player.position = landing.position;
  game.field.player.facing = FACE_UP;
  CHECK(step_field_game(&game,confirm) && game.building == 8);
  game.inventory = (SupportInventory){.count=1,.cards={{CARD_FLIGHT,CARD_FIELD}}};
  CHECK(step_field_game(&game,open) && step_field_game(&game,confirm));
  CHECK(game.event.active && game.event.cursor.event == 72);
  for(unsigned i = 0; game.event.active && i < 320; i++)
    CHECK(step_field_game(&game,idle) && render_field_game(&game,screen));
  CHECK(!game.event.active && game.building == -1 && game.objects.map == 0);
  CHECK(game.field.player.position.x == story_starts[0].x);
  CHECK(game.field.player.position.y == story_starts[0].y);

  /* Enter the linked cave system from either end and use the card in
   * the middle chamber. Both paths cross the same map before takeoff. */
  for(unsigned north = 0; north < 2; north++) {
    CHECK(start_field_game(&game));
    WorldPoint door = north ? (WorldPoint){600,460} : (WorldPoint){856,972};
    CHECK(load_saved_map(&game,(Arrival){11,door,FACE_UP}));
    CHECK(step_field_game(&game,idle) && game.objects.map == (north ? 19 : 12));
    game.field.player.position = north ? (WorldPoint){128,16} : (WorldPoint){16,896};
    CHECK(step_field_game(&game,idle) && game.objects.map == 15);
    game.inventory = (SupportInventory){.count=1,.cards={{CARD_FLIGHT,CARD_FIELD}}};
    reload_outdoors(&game);
    CHECK(step_field_game(&game,open) && step_field_game(&game,confirm));
    CHECK(game.event.active && !game.inventory.count);
    for(unsigned tick = 0; game.event.active && tick < 320; tick++)
      CHECK(step_field_game(&game,idle) && render_field_game(&game,screen));
    CHECK(!game.event.active && game.objects.map == (north ? 19 : 12));
    CHECK(game.field.player.position.x == (north ? 128 : 1664));
    CHECK(game.field.player.position.y == (north ? 480 : 1504));
    CHECK(game.field.camera.position.y == (north ? 256 : 1280));
    reload_outdoors(&game);
  }
  CHECK(start_field_game(&game) && start_field_battle(&game,0));
  game.inventory = (SupportInventory){.count=1,.cards={{CARD_FLIGHT,CARD_FIELD}}};
  CHECK(step_field_game(&game,open) && step_field_game(&game,confirm));
  CHECK(game.bag.mode == BAG_BROWSE && !game.event.active && game.inventory.count == 1);
}

static void test_field_commands(void) {
  static FieldGame game;
  static FieldScreen screen;
  FieldControls menu = {.direction=FACE_NONE,.menu=true};
  FieldControls ok = {.direction=FACE_NONE,.interact=true};
  FieldControls back = {.direction=FACE_NONE,.leave=true};
  FieldControls down = {.direction=FACE_DOWN}, up = {.direction=FACE_UP};
  FieldControls idle = {.direction=FACE_NONE}, right = {.direction=FACE_RIGHT};
  Battery battery = {0};
  CHECK(start_field_game(&game));
  CHECK(field_command_menu(&game).window == WALK_WINDOW);
  Arrival kai;
  CHECK(story_arrival(&kai,1) && select_field_appearance(&game.look,kai.map,-1,NULL,false));
  CHECK(load_saved_map(&game,kai));
  CHECK(field_command_menu(&game).window == INDOOR_WINDOW);
  CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE,.toggleFlight=true}));
  CHECK(!game.field.player.flying && !game.field.animating);

  /* Wrap in both directions and return from both indoor submenus. */
  CHECK(start_field_game(&game));
  BattlePrompt *p = &game.battle.prompt;
  Arrival door;
  CHECK(building_return(&door,8));
  game.field.player.position = door.position;
  game.field.player.facing = FACE_UP;
  CHECK(step_field_game(&game,ok) && game.building == 8);
  CHECK(step_field_game(&game,menu) && game.fieldMenu);
  CHECK(step_field_game(&game,up) && p->cursor == 3);
  CHECK(step_field_game(&game,ok) && p->step == FIELD_SETTINGS);
  CHECK(render_field_game(&game,screen));
  CHECK(step_field_game(&game,back) && p->step == FIELD_COMMANDS && p->cursor == 3);
  CHECK(step_field_game(&game,down) && p->cursor == 0);
  CHECK(step_field_game(&game,idle) && step_field_game(&game,down) && p->cursor == 1);
  CHECK(step_field_game(&game,idle) && step_field_game(&game,down) && p->cursor == 2);
  game.inventory = (SupportInventory){.count=1,.cards={{FULL_HP_CARD,support_attributes[FULL_HP_CARD]}}};
  CHECK(step_field_game(&game,ok) && game.bag.mode == BAG_BROWSE);
  for(unsigned i = 0; i < 16; i++) CHECK(step_field_game(&game,idle));
  CHECK(render_field_game(&game,screen));
  CHECK(step_field_game(&game,back) && game.fieldMenu && p->cursor == 2);
  CHECK(!game.field.player.flying && !game.field.animating);
  CHECK(start_field_game(&game));
  FieldParty *party = &game.battle.party;
  PlayerHand hand = party->hand;
  CHECK(step_field_game(&game,menu) && game.fieldMenu && p->step == FIELD_COMMANDS);
  CHECK(render_field_game(&game,screen));
  CHECK(!save_field(&game,&battery,0));
  CHECK(step_field_game(&game,up) && p->cursor == 4);
  CHECK(step_field_game(&game,ok) && p->step == FIELD_SETTINGS);
  CHECK(render_field_game(&game,screen));
  CHECK(step_field_game(&game,ok) && p->step == VIEW_HAND);
  CHECK(render_field_game(&game,screen));
  for(unsigned i = 0; i < HAND_REVEAL_TICKS; i++)
    CHECK(step_field_game(&game,i%2 ? back : ok) && p->step == VIEW_HAND);
  CHECK(render_field_game(&game,screen));
  CHECK(!memcmp(&hand,&party->hand,sizeof hand));
  CHECK(step_field_game(&game,back) && p->step == FIELD_SETTINGS);
  CHECK(step_field_game(&game,down) && step_field_game(&game,ok) && p->step == VIEW_STATS);
  CHECK(step_field_game(&game,back) && p->step == FIELD_SETTINGS && p->cursor == 1);
  CHECK(step_field_game(&game,down) && step_field_game(&game,ok) && p->step == SET_ORDER);
  CHECK(render_field_game(&game,screen));
  CHECK(step_field_game(&game,down) && p->cursor == 1);
  CHECK(step_field_game(&game,ok) && p->step == CONFIRM_ORDER);
  CHECK(render_field_game(&game,screen));
  CHECK(step_field_game(&game,back) && step_field_game(&game,back));
  CHECK(p->step == FIELD_SETTINGS && p->cursor == 2 && party->heroes[0].type == F_GOKU);
  CHECK(step_field_game(&game,ok) && step_field_game(&game,down));
  CHECK(step_field_game(&game,ok) && step_field_game(&game,ok) && !game.fieldMenu);
  CHECK(party->heroes[0].type == F_PICCOLO && party->heroes[1].type == F_GOKU);
  CHECK(step_field_game(&game,menu) && step_field_game(&game,up) && step_field_game(&game,ok));
  CHECK(step_field_game(&game,up) && step_field_game(&game,idle) && step_field_game(&game,up));
  CHECK(step_field_game(&game,ok) && p->step == SET_SPEED);
  CHECK(render_field_game(&game,screen));
  CHECK(step_field_game(&game,right) && step_field_game(&game,ok) && !game.fieldMenu);
  CHECK(game.messageSpeed == 3);
  CHECK(step_field_game(&game,menu) && step_field_game(&game,up) && step_field_game(&game,ok));
  CHECK(step_field_game(&game,up) && step_field_game(&game,ok) && p->step == CONFIRM_SAVE);
  CHECK(render_field_game(&game,screen));
  CHECK(step_field_game(&game,ok) && p->step == CHOOSE_SAVE_SLOT);
  CHECK(step_field_game(&game,down) && p->cursor == 1 && !game.saveRequest);
  CHECK(render_field_game(&game,screen));
  CHECK(step_field_game(&game,ok) && !game.fieldMenu && game.saveRequest == 2);
  finish_field_save(&game,false);
  CHECK(game.fieldMenu && !game.saveRequest && p->step == CHOOSE_SAVE_SLOT && p->cursor == 1);
  CHECK(step_field_game(&game,ok) && game.saveRequest == 2);
  CHECK(save_field(&game,&battery,game.saveRequest-1));
  finish_field_save(&game,true);
  CHECK(game.fieldMenu && !game.saveRequest && p->step == SAVE_COMPLETE);
  CHECK(render_field_game(&game,screen));
  finish_field_save(&game,false);
  CHECK(step_field_game(&game,back) && p->step == SAVE_COMPLETE);
  CHECK(step_field_game(&game,ok) && !game.fieldMenu);
  CHECK(step_field_game(&game,menu) && !game.saveRequest);
  CHECK(step_field_game(&game,up) && step_field_game(&game,idle) && step_field_game(&game,up));
  game.inventory.count = 0;
  CHECK(step_field_game(&game,ok) && game.fieldMenu && game.bag.mode == BAG_CLOSED);
  game.inventory.count = SUPPORT_CAPACITY;
  for(unsigned i = 0; i < SUPPORT_CAPACITY; i++)
    game.inventory.cards[i] = (SupportCard){FULL_HP_CARD,support_attributes[FULL_HP_CARD]};
  CHECK(step_field_game(&game,ok) && !game.fieldMenu && game.bag.mode == BAG_BROWSE);
  for(unsigned i = 0; i < 12; i++) CHECK(step_field_game(&game,idle));
  for(unsigned i = 0; i < SUPPORT_TYPES; i++) {
    game.inventory.cards[0] = (SupportCard){i,support_attributes[i]};
    CHECK(render_field_game(&game,screen));
  }
  CHECK(step_field_game(&game,up) && game.bag.slot == 0);
  for(unsigned i = 1; i <= SUPPORT_CAPACITY; i++) {
    CHECK(step_field_game(&game,idle) && step_field_game(&game,down));
    CHECK(game.bag.slot == (i == SUPPORT_CAPACITY ? i-1 : i) && render_field_game(&game,screen));
  }
  CHECK(step_field_game(&game,ok) && game.bag.mode == BAG_ACTION);
  CHECK(step_field_game(&game,down) && step_field_game(&game,ok) && game.bag.mode == BAG_DISCARD);
  CHECK(step_field_game(&game,down) && step_field_game(&game,ok) && game.bag.mode == BAG_ACTION);
  CHECK(game.inventory.count == SUPPORT_CAPACITY && step_field_game(&game,ok));
  CHECK(game.bag.mode == BAG_DISCARD && step_field_game(&game,ok));
  CHECK(game.inventory.count == SUPPORT_CAPACITY-1 && game.bag.slot == SUPPORT_CAPACITY-2);
  CHECK(step_field_game(&game,back) && game.bag.mode == BAG_CLOSED);
  CHECK(game.fieldMenu && p->step == FIELD_COMMANDS && p->cursor == 3);
  /* A battle-only card cannot be used here, but can be discarded.
   * Check the wish record when the next card shifts across a page. */
  game.inventory.count = 10;
  game.inventory.cards[8] = (SupportCard){CARD_KING_KAI,support_attributes[CARD_KING_KAI]};
  game.inventory.cards[9] = (SupportCard){CARD_PORUNGA,support_attributes[CARD_PORUNGA]};
  game.inventory.wishes[9] = wish_flags[0];
  CHECK(step_field_game(&game,ok));
  for(unsigned i = 0; i < 8; i++)
    CHECK(step_field_game(&game,down) && step_field_game(&game,idle));
  CHECK(game.bag.slot == 8 && step_field_game(&game,ok) && step_field_game(&game,ok));
  CHECK(game.bag.mode == BAG_WARNING && !game.bag.secondChoice && game.inventory.count == 10);
  CHECK(step_field_game(&game,back) && game.bag.mode == BAG_ACTION);
  CHECK(step_field_game(&game,down) && step_field_game(&game,ok) && game.bag.mode == BAG_DISCARD);
  CHECK(step_field_game(&game,ok) && game.inventory.count == 9 && game.bag.slot == 7);
  CHECK(game.inventory.cards[8].type == CARD_PORUNGA && game.inventory.wishes[8] == wish_flags[0]);
  CHECK(!game.inventory.wishes[9] && render_field_game(&game,screen));
  CHECK(step_field_game(&game,back) && game.fieldMenu);
  game.inventory = (SupportInventory){.count=1};
  game.inventory.cards[0] = (SupportCard){CARD_SCOUTER_A,support_attributes[CARD_SCOUTER_A]};
  CHECK(step_field_game(&game,ok) && step_field_game(&game,ok) && game.bag.mode == BAG_ACTION);
  CHECK(step_field_game(&game,ok) && game.bag.mode == BAG_SCOUTER && !game.inventory.count);
  CHECK(step_field_game(&game,ok) && game.bag.mode == BAG_CLOSED && render_field_game(&game,screen));
  CHECK(start_field_game(&game) && load_field(&game,&battery,1));
  CHECK(party->heroes[0].type == F_PICCOLO && game.messageSpeed == 3);
  CHECK(step_field_game(&game,menu) && step_field_game(&game,down));
  CHECK(step_field_game(&game,idle) && step_field_game(&game,down));
  CHECK(step_field_game(&game,ok) && !game.fieldMenu && game.field.animating);
  for(unsigned i = 0; i < 180 && game.field.animating; i++) CHECK(step_field_game(&game,idle));
  CHECK(game.field.player.flying && step_field_game(&game,menu));
  CHECK(render_field_game(&game,screen));
  CHECK(step_field_game(&game,up) && p->cursor == 2 && step_field_game(&game,ok));
  CHECK(p->step == FIELD_SETTINGS && step_field_game(&game,back) && p->cursor == 2);
  game.inventory.count = 1;
  game.inventory.cards[0] = (SupportCard){CARD_DRAGON_RADAR,support_attributes[CARD_DRAGON_RADAR]};
  CHECK(step_field_game(&game,up) && p->cursor == 1 && step_field_game(&game,ok));
  CHECK(game.bag.mode == BAG_BROWSE && render_field_game(&game,screen));
  CHECK(step_field_game(&game,back) && game.fieldMenu && game.bag.mode == BAG_CLOSED);
  CHECK(p->step == FIELD_COMMANDS && p->cursor == 1 && game.field.player.flying);
  CHECK(step_field_game(&game,menu) && !game.fieldMenu);
}

static void test_field_stats(void) {
  static FieldGame game;
  static FieldScreen screen;
  Battery battery = {0};
  FieldControls stats = {.direction=FACE_NONE,.autoFight=true};
  FieldControls ok = {.direction=FACE_NONE,.interact=true};
  FieldControls back = {.direction=FACE_NONE,.leave=true};
  FieldControls down = {.direction=FACE_DOWN};
  CHECK(start_field_game(&game));
  FieldBattle *b = &game.battle;
  BattlePrompt *p = &b->prompt;
  FieldParty party = b->party;
  WorldPoint start = game.field.player.position;
  unsigned tick = game.tick;
  /* Out-of-battle pages must ignore the previous encounter. */
  b->encounter.heroStatus[0].active = true;
  CHECK(step_field_game(&game,stats) && p->step == VIEW_STATS);
  CHECK(render_field_game(&game,screen));
  CHECK(!save_field(&game,&battery,0));
  CHECK(step_field_game(&game,down) && p->cursor == 3);
  CHECK(step_field_game(&game,down) && p->cursor == 3);
  CHECK(step_field_game(&game,ok) && p->step == VIEW_STATS);
  CHECK(step_field_game(&game,(FieldControls){.direction=FACE_UP}) && !p->cursor);
  CHECK(step_field_game(&game,ok) && p->step == FIGHTER_STATS);
  CHECK(render_field_game(&game,screen));
  CHECK(step_field_game(&game,down) && p->cursor == 1);
  CHECK(render_field_game(&game,screen));
  CHECK(step_field_game(&game,back) && p->step == VIEW_STATS);
  CHECK(step_field_game(&game,(FieldControls){.direction=FACE_RIGHT}) && p->cursor == 1);
  CHECK(step_field_game(&game,ok) && p->actor == 1);
  CHECK(render_field_game(&game,screen));
  CHECK(step_field_game(&game,back) && p->step == VIEW_STATS && p->cursor == 1);
  CHECK(step_field_game(&game,back) && !p->step);
  CHECK(step_field_game(&game,stats) && step_field_game(&game,ok) && step_field_game(&game,ok));
  CHECK(!p->step && step_field_game(&game,stats) && step_field_game(&game,stats) && !p->step);
  CHECK(game.field.player.position.x == start.x && game.field.player.position.y == start.y);
  CHECK(game.tick == tick && !memcmp(&party,&b->party,sizeof party));
  CHECK(save_field(&game,&battery,0));
}

static void test_dende_command(void) {
  static FieldGame game;
  static FieldScreen screen;
  FieldControls yes = {.direction=FACE_NONE,.interact=true};
  FieldControls back = {.direction=FACE_NONE,.leave=true};
  FieldControls idle = {.direction=FACE_NONE};
  FieldControls down = {.direction=FACE_DOWN}, up = {.direction=FACE_UP};
  for(unsigned compact = 0; compact < 2; compact++) {
    CHECK(start_field_game(&game));
    FieldBattle *battle = &game.battle;
    BattleAssets *assets = &battle->rules;
    CHECK(create_hero(&battle->party.heroes[2],assets->growth,&assets->catalog,PATH_DENDE,3));
    CHECK(start_field_battle(&game,0));
    Encounter *fight = &battle->encounter;
    if(!compact) battle->prompt = (BattlePrompt){.step=PICK_FIGHTER};
    Hero *target = &fight->heroes[1];
    target->hp = 6;
    target->ki = 0;
    PlayerHand hand = fight->hand;
    unsigned cards = game.inventory.count;
    CHECK(step_field_game(&game,up) && fight->menu.cursor == 2);
    CHECK(step_field_game(&game,yes) && fight->menu.step == DENDE_MESSAGE);
    CHECK(render_field_game(&game,screen));
    CHECK(step_field_game(&game,yes) && fight->menu.step == CHOOSE_PATIENT);
    CHECK(render_field_game(&game,screen));
    CHECK(step_field_game(&game,back) && fight->menu.step == DENDE_MESSAGE);
    CHECK(step_field_game(&game,back) && fight->menu.step == CHOOSE_HERO);
    CHECK(!fight->dendeUsed && fight->menu.cursor == 2);
    CHECK(step_field_game(&game,yes) && step_field_game(&game,yes));
    CHECK(step_field_game(&game,down) && fight->menu.cursor == 1);
    CHECK(step_field_game(&game,yes) && fight->menu.step == DENDE_HEALING);
    CHECK(step_field_game(&game,back) && target->hp == 17 && target->ki == 4);
    CHECK(render_field_game(&game,screen));
    for(unsigned i = 0; i < 100 && dende_command(fight); i++) CHECK(step_field_game(&game,idle));
    CHECK(target->hp == target->maxHp && target->ki == target->maxKi);
    CHECK(fight->dendeUsed && fight->menu.step == CHOOSE_HERO && !battle->canUndo);
    CHECK(game.inventory.count == cards && !memcmp(&hand,&fight->hand,sizeof hand));
    CHECK(step_field_game(&game,yes) && !can_heal_with_dende(fight));
    CHECK(render_field_game(&game,screen));
    CHECK(step_field_game(&game,yes) && fight->menu.step == CHOOSE_HERO);
    CHECK(step_field_game(&game,down) && !fight->menu.cursor);
    CHECK(step_field_game(&game,yes) && fight->menu.step == CHOOSE_CARD);
    /* No extra hand card or initiative turn is required for Dende. */
    for(unsigned i = 0; i < 2; i++) {
      if(i) CHECK(battle_confirm(fight,i));
      fight->hand.cards[0].suit = 7;
      CHECK(battle_confirm(fight,0) && battle_confirm(fight,0));
    }
    CHECK(fight->phase == TAKING_TURNS && fight->hand.count == hand.count-2);
    CHECK(fight->round.allies[2].state == UNCOMMITTED);
  }
}

static void test_fighter_pages(void) {
  static FieldGame game;
  static FieldScreen screen;
  CHECK(start_field_game(&game));
  FieldBattle *battle = &game.battle;
  BattleAssets *assets = &battle->rules;
  for(unsigned i = 0; i < ALLY_SLOTS; i++)
    CHECK(create_hero(&battle->party.heroes[i],assets->growth,&assets->catalog,i,1));
  CHECK(start_field_battle(&game,0));
  battle->prompt = (BattlePrompt){.step=PICK_FIGHTER};
  FieldControls idle = {.direction=FACE_NONE};
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    CHECK(battle->encounter.menu.cursor == i);
    CHECK(render_field_game(&game,screen));
    CHECK(step_field_game(&game,idle));
    CHECK(step_field_game(&game,(FieldControls){.direction=FACE_DOWN}));
  }
  CHECK(!battle->encounter.menu.cursor);
  CHECK(step_field_game(&game,idle));
  CHECK(step_field_game(&game,(FieldControls){.direction=FACE_UP}));
  CHECK(battle->encounter.menu.cursor == ALLY_SLOTS-1);
  CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE,.interact=true}));
  CHECK(battle->encounter.menu.hero == ALLY_SLOTS-1);
  CHECK(render_field_game(&game,screen));
}

static void test_battle_settings(void) {
  static FieldGame game;
  static FieldScreen screen;
  Battery battery = {0};
  FieldControls ok = {.direction=FACE_NONE,.interact=true};
  FieldControls back = {.direction=FACE_NONE,.leave=true};
  FieldControls down = {.direction=FACE_DOWN};
  FieldControls left = {.direction=FACE_LEFT};
  FieldControls idle = {.direction=FACE_NONE};
  CHECK(start_field_game(&game) && game.messageSpeed == 2);
  CHECK(start_field_battle(&game,5));
  FieldBattle *b = &game.battle;
  Encounter *fight = &b->encounter;
  b->prompt = (BattlePrompt){.step=BATTLE_OPTIONS,.cursor=3};
  RandomStreams before = b->rng;
  CHECK(step_field_game(&game,ok) && b->prompt.step == BATTLE_MENU && render_field_game(&game,screen));
  CHECK(step_field_game(&game,ok) && b->prompt.step == VIEW_STATS && render_field_game(&game,screen));
  CHECK(step_field_game(&game,down) && b->prompt.cursor == 3);
  CHECK(step_field_game(&game,ok) && b->prompt.step == VIEW_STATS);
  CHECK(step_field_game(&game,(FieldControls){.direction=FACE_UP}) && b->prompt.cursor == 0);
  CHECK(step_field_game(&game,ok) && b->prompt.step == FIGHTER_STATS && render_field_game(&game,screen));
  Encounter original = *fight;
  fight->bodyChange.active = true;
  fight->bodyChange.originalAlly = fight->heroes[0].type;
  fight->heroes[0].type = F_GINYU;
  fight->heroStatus[0].active = true;
  fight->powerCards[0].card = 5;
  CHECK(step_field_game(&game,down) && !b->prompt.cursor && render_field_game(&game,screen));
  CHECK(fight->heroes[0].type == F_GINYU);
  *fight = original;
  CHECK(step_field_game(&game,idle));
  CHECK(step_field_game(&game,down) && b->prompt.cursor == 1 && render_field_game(&game,screen));
  CHECK(step_field_game(&game,back) && b->prompt.step == VIEW_STATS && !b->prompt.cursor);
  CHECK(step_field_game(&game,(FieldControls){.direction=FACE_RIGHT}) && b->prompt.cursor == 1);
  CHECK(step_field_game(&game,ok) && b->prompt.actor == 1 && render_field_game(&game,screen));
  CHECK(step_field_game(&game,back) && b->prompt.cursor == 1);
  CHECK(step_field_game(&game,back) && b->prompt.step == BATTLE_MENU);
  CHECK(step_field_game(&game,down) && step_field_game(&game,ok) && b->prompt.step == SET_ORDER);
  CHECK(step_field_game(&game,down) && b->prompt.cursor == 1 && render_field_game(&game,screen));
  CHECK(step_field_game(&game,ok) && b->prompt.step == CONFIRM_ORDER && render_field_game(&game,screen));
  CHECK(fight->heroes[0].type == F_GOKU && b->prompt.order[0] == 1 && b->prompt.order[1] == 0);
  CHECK(step_field_game(&game,back) && b->prompt.step == SET_ORDER);
  CHECK(!b->prompt.chosen && fight->heroes[0].type == F_GOKU);
  uint8_t invalid[ALLY_SLOTS] = {1,1};
  CHECK(!reorder_party(fight,&b->party,invalid));
  CHECK(fight->heroes[0].type == F_GOKU);
  fight->heroes[1].hp = 11;
  fight->heroStatus[1] = (TurnStatus){SINGLE_DISABLE,2,true};
  fight->menu.charge = (HeldCharge){.active=true,.hero=1};
  CHECK(step_field_game(&game,down) && step_field_game(&game,ok) && step_field_game(&game,ok));
  CHECK(b->prompt.step == BATTLE_MENU && b->prompt.cursor == 1);
  CHECK(fight->heroes[0].type == F_PICCOLO && fight->heroes[0].hp == 11);
  CHECK(b->party.heroes[0].type == F_PICCOLO && fight->heroStatus[0].turnsLeft == 2);
  CHECK(fight->menu.charge.hero == 0 && fight->menu.heroes[0].path == fight->heroes[0].path);
  CHECK(step_field_game(&game,down) && step_field_game(&game,ok) && b->prompt.step == SET_SPEED);
  CHECK(b->prompt.cursor == 2 && render_field_game(&game,screen));
  CHECK(step_field_game(&game,left) && step_field_game(&game,back) && game.messageSpeed == 2);
  CHECK(step_field_game(&game,ok) && step_field_game(&game,left) && step_field_game(&game,idle));
  CHECK(step_field_game(&game,left) && step_field_game(&game,ok) && game.messageSpeed == 0);
  CHECK(step_field_game(&game,back) && b->prompt.step == BATTLE_OPTIONS && b->prompt.cursor == 3);
  CHECK(!memcmp(&before,&b->rng,sizeof before));
  /* Three allies distinguish backing up one choice from starting over. */
  fight->heroes[2] = fight->heroes[1];
  fight->heroes[2].type = F_GOHAN;
  b->prompt = (BattlePrompt){.step=SET_ORDER};
  CHECK(step_field_game(&game,ok) && b->prompt.chosen == 1);
  CHECK(step_field_game(&game,ok) && b->prompt.step == CONFIRM_ORDER);
  CHECK(step_field_game(&game,back) && b->prompt.chosen == 1 && b->prompt.cursor == 2);
  CHECK(step_field_game(&game,back) && b->prompt.chosen == 0);
  CHECK(step_field_game(&game,back) && b->prompt.step == BATTLE_MENU);
  CHECK(step_field_game(&game,back) && b->prompt.step == BATTLE_OPTIONS);
  fight->escapeLocked = true;
  CHECK(step_field_game(&game,(FieldControls){.direction=FACE_UP}) && b->prompt.cursor == OPTION_CARDS);
  CHECK(step_field_game(&game,down) && b->prompt.cursor == OPTION_MENU && render_field_game(&game,screen));
  CHECK(start_field_game(&game));
  unsigned previous = 0;
  for(unsigned speed = 0; speed < 5; speed++) {
    game.messageSpeed = speed;
    CHECK(save_field(&game,&battery,0));
    game.messageSpeed = 99;
    CHECK(load_field(&game,&battery,0) && game.messageSpeed == speed);
    VictoryPage page = {EXPERIENCE_WON,F_GOKU,100,0,speed};
    unsigned length = victory_frames(page,UINT32_MAX);
    CHECK(length > previous);
    CHECK(victory_frames(page,0) == victory_frames((VictoryPage){EXPERIENCE_WON,F_GOKU,100,0,0},UINT32_MAX));
    previous = length;
  }
}

static void test_scouter_menu(void) {
  /* A sparse formation, including a zero reading, must pause and then
   * advance to the other occupied slot. */
  EnemyParty pair = {.count=2,.slots={[1]={.present=true},[4]={.present=true,.power=22001}}};
  Scouter device = equip_scouter(CARD_SCOUTER_A);
  ScouterScan scan;
  CHECK(begin_scan(&scan,&device,&pair) && scan.slot == 1);
  for(unsigned tick = 0; tick < 97; tick++) {
    CHECK(scan.slot == 1 && !scan.complete);
    tick_scan(&scan,&device,&pair);
  }
  CHECK(scan.slot == 4 && !scan.power);
  for(unsigned tick = 0; tick < 100; tick++) tick_scan(&scan,&device,&pair);
  CHECK(scan.complete && scan.broken && scan.power == 21999 && !device.remaining);
  static FieldGame game;
  static FieldScreen screen;
  Battery battery = {0};
  FieldControls open = {.direction=FACE_NONE,.cards=true};
  FieldControls confirm = {.direction=FACE_NONE,.interact=true};
  FieldControls back = {.direction=FACE_NONE,.leave=true};
  for(unsigned card = CARD_SCOUTER_A; card <= CARD_SCOUTER_B; card++) {
    CHECK(start_field_game(&game));
    game.inventory = (SupportInventory){0};
    CHECK(give_support_card(&game.inventory,support_attributes,card,0) == SUPPORT_ADDED);
    CHECK(step_field_game(&game,open) && render_field_game(&game,screen));
    CHECK(step_field_game(&game,confirm) && game.bag.mode == BAG_SCOUTER);
    CHECK(!game.inventory.count && render_field_game(&game,screen));
    CHECK(step_field_game(&game,confirm) && step_field_game(&game,back));
    unsigned charges = card == CARD_SCOUTER_A ? 2 : 5;
    CHECK(game.scouter.remaining == charges && game.scouter.card == card);
    CHECK(save_field(&game,&battery,0));
    game.scouter = (Scouter){0};
    CHECK(load_field(&game,&battery,0) && game.scouter.remaining == charges);
    CHECK(start_field_battle(&game,5));
    FieldBattle *b = &game.battle;
    CHECK(b->scan.card == card && b->encounter.opening == STANDARD_OPENING);
    CHECK(game.scouter.remaining == charges-1 && render_field_game(&game,screen));
    RandomStreams before = b->rng;
    for(unsigned frame = 0; frame < 64; frame++) {
      CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE}));
      bool beep = frame >= 48 && !(game.frame&7);
      CHECK(game.soundCue == (beep ? CUE_SCAN : CUE_SILENT));
    }
    CHECK(b->scan.power && !b->scan.complete);
    CHECK(step_field_game(&game,confirm) && b->scan.complete && !b->scan.broken);
    CHECK(b->scan.power == b->encounter.enemies.slots[b->scan.slot].power);
    CHECK(render_field_game(&game,screen));
    CHECK(step_field_game(&game,confirm) && !b->scan.card);
    CHECK(b->encounter.scouter == card && !b->encounter.roundCounter);
    FieldControls info = {.direction=FACE_NONE,.toggleFlight=true};
    CHECK(step_field_game(&game,info) && b->enemyInfo && render_field_game(&game,screen));
    CHECK(step_field_game(&game,back) && !b->enemyInfo);
    CHECK(!memcmp(&before,&b->rng,sizeof before));
    b->encounter.phase = NEED_CARDS;
    CHECK(step_field_game(&game,confirm) && b->encounter.roundCounter);
    CHECK(b->encounter.phase == ENTER_COMMANDS && b->encounter.scouter == card);
    b->prompt = (BattlePrompt){.step=BATTLE_OPTIONS,.cursor=3};
    CHECK(step_field_game(&game,info) && b->enemyInfo && render_field_game(&game,screen));
    FieldControls hold = {.direction=FACE_NONE,.inspectEnemies=true};
    CHECK(step_field_game(&game,hold) && b->enemyInfo && game.soundCue == CUE_SILENT);
    CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE}) && !b->enemyInfo);
    CHECK(b->prompt.step == BATTLE_OPTIONS && b->prompt.cursor == 3);
    CHECK(load_field(&game,&battery,0));
    game.scouter.remaining = 1;
    CHECK(start_field_battle(&game,5) && step_field_game(&game,back));
    CHECK(!game.scouter.remaining && b->encounter.scouter == card);
    CHECK(step_field_game(&game,info) && b->enemyInfo && render_field_game(&game,screen));
    CHECK(load_field(&game,&battery,0) && start_field_battle(&game,5));
    b->encounter.enemies.slots[b->scan.slot].power = 500000;
    if(card == CARD_SCOUTER_B) {
      CHECK(step_field_game(&game,confirm) && game.soundCue == CUE_OVERLOAD);
      CHECK(b->scan.power == 299999 && b->scan.broken && render_field_game(&game,screen));
      for(unsigned frame = 1; frame <= 144; frame++) {
        CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE}));
        CHECK(game.soundCue == (frame == 48 ? CUE_BEAM_HIT : CUE_SILENT));
        if(frame == 48 || frame == 144) {
          CHECK(render_field_game(&game,screen));
          CHECK((screen[120][128][0] == 255 && screen[120][128][1] == 255 &&
                 screen[120][128][2] == 255) == (frame == 48));
        }
      }
    }
    CHECK(step_field_game(&game,back) && !game.scouter.card && !b->scan.card);
    CHECK(!b->encounter.scouter && step_field_game(&game,info) && b->enemyInfo);
    CHECK(render_field_game(&game,screen));
    CHECK(step_field_game(&game,back) && !b->enemyInfo);
    b->encounter.enemies.slots[0].type = F_FRIEZA1;
    CHECK(step_field_game(&game,info) && !b->enemyInfo && game.soundCue == CUE_DENIED);
  }
}

static void test_flight_pursuit(void) {
  static FieldGame game;
  CHECK(start_field_game(&game));
  game.field.player.flying = true;
  game.field.player.speed = (WorldPoint){4,4};
  game.field.clock = (EncounterClock){15,0};
  game.tick = 1;
  game.battle.rng.first = 1; /* The field wait advances to 22, selecting two fights. */
  FieldControls north = {.direction=FACE_UP};
  CHECK(step_field_game(&game,north));
  CHECK(game.battle.encounter.phase != NO_BATTLE && game.battle.pursuitReturns == 3);
  /* Exercise the same region refresh used after a battle. */
  game.battle.encounter.phase = NO_BATTLE;
  game.battle.arrival.active = false;
  CHECK(enter_battle_region(&game));
  CHECK(game.battle.pursuitReturns == 2 && !game.field.clock.countdown);
  use_bubbles(&game.bubbles);
  game.tick = 1;
  CHECK(step_field_game(&game,north));
  CHECK(game.bubbles.rollsLeft == BUBBLES_SKIPS && game.battle.pursuitReturns == 2);
  CHECK(game.battle.encounter.phase == NO_BATTLE);
  CHECK(enter_battle_region(&game));
  CHECK(game.battle.pursuitReturns == 1 && !game.field.clock.countdown);
  CHECK(enter_battle_region(&game));
  CHECK(!game.battle.pursuitReturns && game.field.clock.countdown == 91);
}

static void test_bubbles_menu(void) {
  static FieldGame game;
  static FieldScreen screen;
  Battery battery = {0};
  FieldControls open = {.direction=FACE_NONE,.cards=true};
  FieldControls confirm = {.direction=FACE_NONE,.interact=true};
  FieldControls back = {.direction=FACE_NONE,.leave=true};
  CHECK(start_field_game(&game));
  game.inventory = (SupportInventory){0};
  CHECK(give_support_card(&game.inventory,support_attributes,CARD_BUBBLES,0) == SUPPORT_ADDED);
  CHECK(step_field_game(&game,open) && render_field_game(&game,screen));
  CHECK(step_field_game(&game,confirm) && game.bag.mode == BAG_BUBBLES);
  CHECK(!game.inventory.count && render_field_game(&game,screen));
  CHECK(step_field_game(&game,back) && game.bag.mode == BAG_BUBBLES);
  CHECK(step_field_game(&game,confirm) && step_field_game(&game,back));
  CHECK(game.bag.mode == BAG_CLOSED && game.bubbles.rollsLeft == 6);
  for(unsigned roll = 0; roll < 6; roll++) {
    game.field.clock = (EncounterClock){15,0};
    game.tick = 1;
    CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE}));
    CHECK(game.bubbles.rollsLeft == 6-roll);
    game.tick = 1;
    CHECK(step_field_game(&game,(FieldControls){.direction=FACE_UP}));
    CHECK(game.bubbles.rollsLeft == 5-roll);
    CHECK((game.battle.encounter.phase == NO_BATTLE) == (roll < 5));
    if(roll == 2) {
      CHECK(save_field(&game,&battery,0));
      game.bubbles.rollsLeft = 0;
      CHECK(load_field(&game,&battery,0) && game.bubbles.rollsLeft == 3);
    }
  }
}

static void test_porunga_menu(void) {
  static FieldGame game;
  static FieldScreen screen;
  Battery battery = {0};
  FieldControls open = {.direction=FACE_NONE,.cards=true};
  FieldControls confirm = {.direction=FACE_NONE,.interact=true};
  FieldControls back = {.direction=FACE_NONE,.leave=true};
  FieldControls down = {.direction=FACE_DOWN};
  CHECK(start_field_game(&game));
  SupportInventory *bag = &game.inventory;
  *bag = (SupportInventory){0};
  for(unsigned i = 0; i < 2; i++)
    CHECK(give_support_card(bag,support_attributes,CARD_PORUNGA,0) == SUPPORT_ADDED);
  CHECK(step_field_game(&game,open) && step_field_game(&game,confirm));
  CHECK(game.bag.mode == BAG_BROWSE && step_field_game(&game,back));
  CHECK(start_field_battle(&game,0));
  Encounter *b = &game.battle.encounter;
  CHECK(step_field_game(&game,open) && step_field_game(&game,confirm));
  CHECK(game.bag.mode == BAG_WISH && render_field_game(&game,screen));
  CHECK(step_field_game(&game,confirm) && game.bag.mode == BAG_WISHING);
  for(unsigned i = 0; i < 485; i++) CHECK(step_field_game(&game,back));
  CHECK(game.bag.mode == BAG_WISH && game.bag.wish.kind == WISH_LEVEL);
  CHECK(!wish_available(bag,0,WISH_HAND) && wish_available(bag,1,WISH_HAND));
  for(unsigned i = 0; i < HAND_SIZE; i++) check_card(b->hand.cards[i],(BattleCard){8,8,5});
  CHECK(step_field_game(&game,back) && step_field_game(&game,back));
  b->phase = PARTY_ESCAPED;
  CHECK(step_field_game(&game,confirm) && save_field(&game,&battery,0));
  CHECK((bag->cards[0].attributes & CARD_LOCKED) && (bag->cards[1].attributes & CARD_LOCKED));
  bag->wishes[0] = 0;
  CHECK(load_field(&game,&battery,0) && !wish_available(bag,0,WISH_HAND));
  /* After a save and reload, the two copies show 100 and 150 points. */
  TextPage prices = {0};
  CHECK(draw_card_price(&prices,bag,0,0,0) && draw_card_price(&prices,bag,1,4,0));
  CHECK(prices.tiles[0][0] == 0x356d && prices.tiles[0][4] == 0x356d);
  CHECK(prices.tiles[0][1] == 0x3562 && prices.tiles[0][5] == 0x3568);
  CHECK(!draw_card_price(&prices,bag,bag->count,0,0));
  CHECK(!draw_card_price(&prices,bag,0,TEXT_COLUMNS-3,0));
  CHECK(!draw_card_price(&prices,bag,0,0,TEXT_ROWS-1));
  CHECK(start_field_battle(&game,0));
  CHECK(!(bag->cards[0].attributes & CARD_LOCKED) && !(bag->cards[1].attributes & CARD_LOCKED));
  CHECK(step_field_game(&game,open));
  CHECK(step_field_game(&game,confirm) && game.bag.wish.kind == WISH_LEVEL);
  CHECK(step_field_game(&game,confirm) && game.bag.mode == BAG_WISH_TARGET);
  CHECK(step_field_game(&game,back) && game.bag.mode == BAG_WISH);
  CHECK(wish_available(bag,0,WISH_LEVEL));
  CHECK(step_field_game(&game,down) && game.bag.wish.kind == WISH_ENEMIES);
  b->enemies.slots[0].hp = 7;
  CHECK(step_field_game(&game,confirm) && game.bag.mode == BAG_WISHING);
  for(unsigned i = 0; game.bag.mode == BAG_WISHING; i++) {
    CHECK(i < 180 && step_field_game(&game,back));
    if(i == 15) CHECK(render_field_game(&game,screen));
  }
  CHECK(b->enemies.slots[0].hp == 3 && game.bag.wish.kind == WISH_LEVEL);
  CHECK(step_field_game(&game,confirm) && step_field_game(&game,confirm));
  CHECK(game.bag.mode == BAG_WISHING);
  for(unsigned i = 0; game.bag.mode == BAG_WISHING; i++)
    CHECK(i < 20 && step_field_game(&game,back));
  CHECK(b->heroes[0].level == 2 && b->basePower == 500 && b->heroes[0].power == 500);
  CHECK(b->heroes[0].maxHp == 88 && b->heroes[0].hp == 80 && b->heroes[0].ki == 12);
  CHECK(game.bag.mode == BAG_BROWSE && bag->count == 1 && !bag->wishes[0]);
  bag->wishes[0] = wish_flags[WISH_LEVEL];
  CHECK(give_support_card(bag,support_attributes,CARD_PORUNGA,0) == SUPPORT_ADDED);
  bag->wishes[1] = wish_flags[WISH_ENEMIES];
  CHECK(discard_support_card(bag,0) && bag->wishes[0] == wish_flags[WISH_ENEMIES]);
}

static void test_shenron_menu(void) {
  static FieldGame game;
  static FieldScreen screen;
  FieldControls open = {.direction=FACE_NONE,.cards=true};
  FieldControls confirm = {.direction=FACE_NONE,.interact=true};
  FieldControls back = {.direction=FACE_NONE,.leave=true};
  for(unsigned fighting = 0; fighting <= 1; fighting++) {
    CHECK(start_field_game(&game));
    game.inventory = (SupportInventory){.count=2,.cards={
      {CARD_SHENRON,support_attributes[CARD_SHENRON]},{CARD_DRAGON_RADAR,CARD_PROTECTED}}};
    Hero *field = game.battle.party.heroes;
    field[0].hp = 4;
    field[1].hp = 9;
    field[0].ki = field[1].ki = 1;
    if(fighting) CHECK(start_field_battle(&game,0));
    Encounter *battle = &game.battle.encounter;
    Hero *heroes = fighting ? battle->heroes : field;
    CHECK(step_field_game(&game,open) && step_field_game(&game,confirm));
    CHECK(game.bag.mode == BAG_PARTY && render_field_game(&game,screen));
    CHECK(step_field_game(&game,back) && game.bag.mode == BAG_BROWSE);
    CHECK(game.inventory.count == 2 && heroes[0].hp == 4 && heroes[0].power == 416);
    CHECK(step_field_game(&game,confirm) && step_field_game(&game,confirm));
    CHECK(game.bag.mode == BAG_SHENRON && game.bag.hero == 0);
    CHECK(step_field_game(&game,back) && heroes[0].hp == 15 && heroes[1].hp == 9);
    for(unsigned tick = 0; game.bag.mode == BAG_SHENRON; tick++) {
      CHECK(tick < 24 && game.inventory.count == 2);
      CHECK(render_field_game(&game,screen) && step_field_game(&game,back));
    }
    CHECK(game.bag.mode == BAG_BROWSE && game.inventory.count == 1);
    CHECK(game.inventory.cards[0].type == CARD_DRAGON_RADAR);
    CHECK(heroes[0].hp == (fighting ? 88 : 80) && heroes[0].ki == 12);
    CHECK(heroes[1].hp == heroes[1].maxHp && heroes[1].ki == heroes[1].maxKi);
    CHECK(heroes[0].level == 1+fighting);
    if(fighting) {
      CHECK(battle->basePower == heroes[0].power && heroes[0].power == 500);
      CHECK(battle->menu.heroes[0].ki == 12 && battle->menu.heroes[1].ki == heroes[1].ki);
      CHECK(field[0].hp == 4 && field[1].hp == 9);
    }
  }
}

static void test_launch_menu(void) {
  static FieldGame game;
  static FieldScreen screen;
  FieldControls open = {.direction=FACE_NONE,.cards=true};
  FieldControls confirm = {.direction=FACE_NONE,.interact=true};
  FieldControls back = {.direction=FACE_NONE,.leave=true};
  CHECK(start_field_game(&game));
  game.inventory = (SupportInventory){.count=3};
  for(unsigned i = 0; i < 3; i++)
    game.inventory.cards[i] = (SupportCard){CARD_LAUNCH,support_attributes[CARD_LAUNCH]};
  CHECK(step_field_game(&game,open) && step_field_game(&game,confirm));
  CHECK(game.bag.mode == BAG_BROWSE && step_field_game(&game,back));
  CHECK(start_field_battle(&game,2));
  Encounter *b = &game.battle.encounter;
  CHECK(step_field_game(&game,open) && step_field_game(&game,confirm));
  CHECK(game.bag.mode == BAG_TARGET && step_field_game(&game,back));
  CHECK(game.inventory.count == 3 && !b->menu.heroes[0].forceAuto);
  CHECK(step_field_game(&game,confirm));
  CHECK(step_field_game(&game,(FieldControls){.direction=FACE_RIGHT}));
  CHECK(game.bag.hero == 1 && render_field_game(&game,screen));
  CHECK(step_field_game(&game,confirm) && game.inventory.count == 2);
  CHECK(b->menu.heroes[1].forceAuto && !b->menu.heroes[0].forceAuto);
  CHECK(step_field_game(&game,confirm) && game.bag.hero == 0);
  CHECK(step_field_game(&game,confirm) && game.inventory.count == 1);
  CHECK(step_field_game(&game,confirm) && game.bag.mode == BAG_BROWSE);
  CHECK(game.inventory.count == 1 && b->menu.heroes[0].forceAuto);
  CHECK(step_field_game(&game,back) && b->phase == ENTER_COMMANDS);
}

static void test_copy_man(void) {
  /* Rev 1 action $5F in the opening battle. Compare every pixel
   * for Goku, then change only the party record read by $D330
   * and compare from the palette switch for every other model. */
  static const struct { unsigned fighter, start, frames; const char *digest; } captures[] = {
    {F_GOKU,0,386,"1e4d8b59e795fb534e888d0b60cf9a92abacf8d781e2bd06e7ed673a49cb81dc"},
    {F_PICCOLO,236,386,"bdf6703487351f5b569c82495bf8247c3a830b0905011d1581b72a422f157383"},
    {F_GOHAN,236,372,"67c2295db0f680bc1f5ffb1706b3fe3f6e51b56bb82b83422132ce5dd7ebb7b7"},
    {F_KRILLIN,236,372,"60faecda6352c9c23af38c292869e946435c22ef73c2981079e1f211c6973418"},
    {F_TIEN,236,386,"594762e7a5fe212372946631bae16704104e287f1dde6ddce1637bc8edf43037"},
    {F_YAMCHA,236,386,"8fa290ac37ed9c3d08bea057892b93055196d759210405c519c9ba72b33697df"},
    {F_CHIAOTZU,236,372,"4d0e52957dae541847e94419776f27d6c351b39967afc748552157d03de097cb"},
    {F_VEGETA,236,372,"1a2a5f43cb973475bc76917d8d4d1c52dc88a745e8f8ff7282a3ed48b00f69b0"},
    {F_NAIL,236,386,"67e86ce794f08787c28a84054102049846aee3d4f3480435b2686894f464d6fa"},
    {F_GOHAN16,236,372,"44ce95c12636836dcc228ba394336ed9022d5c3c2b1c4a5eb5914d3b4f84f922"},
    {F_GINYU,236,388,"ad2d6768ca1296b1b2f8e3796977c833d83891083a1797965cd128b2f269f627"},
    {F_GOKU59,236,386,"8fe5d12fb3ba5ebf82f45864a055ab97d0867e58995ea83efd4da15dc62d9070"},
  };
  static FieldGame game;
  static FieldScreen screen;
  CHECK(start_field_game(&game));
  for(unsigned i = 0; i < sizeof captures/sizeof captures[0]; i++) {
    unsigned model = captures[i].fighter, duration = copy_man_duration(model);
    CHECK(duration == captures[i].frames);
    uint8_t hashes[388*64+1];
    unsigned size = 0;
    for(unsigned tick = captures[i].start; tick < duration; tick++) {
      CHECK(draw_copy_man(screen,&game.font,model,tick));
      dbz_sha256(&screen[0][0][0],sizeof screen,(char *)hashes+size);
      size += 64;
    }
    char digest[65];
    dbz_sha256(hashes,size,digest);
    CHECK(!strcmp(digest,captures[i].digest));
    CHECK(draw_copy_man(screen,&game.font,model,duration));
    CHECK(!draw_copy_man(screen,&game.font,model,duration+1));
  }
  CHECK(start_field_battle(&game,23));
  FieldBattle *state = &game.battle;
  Encounter *b = &state->encounter;
  CHECK(b->enemies.slots[0].type == F_COPYMAN);
  b->phase = TAKING_TURNS;
  b->orders.ready = true;
  b->pendingActor = (Turn){ENEMY_TURN,0};
  b->round.allies[0].card = (BattleCard){3,5,2};
  b->enemies.slots[0].card = (BattleCard){7,6,4};
  b->activeMove = (ResolvedMove){64,255,255};
  b->targets.count = 1;
  b->targets.slots[0] = 0;
  b->orders.enemySpent[0] = 7;
  CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE,.interact=true}));
  CHECK(state->copyFrames == 386 && b->enemies.slots[0].type == F_GOKU);
  FieldControls next = {.direction=FACE_NONE};
  CHECK(!state->introFrames);
  CHECK(render_field_game(&game,screen));
  static FieldGame skipped;
  skipped = game;
  for(unsigned i = 1; i <= 386; i++) {
    CHECK(step_field_game(&game,next));
    if(i == 100) CHECK(game.soundCue == CUE_AWAKENING);
    if(i == 286) CHECK(game.soundCue == CUE_END_AWAKENING);
  }
  CHECK(!state->copyFrames);
  check_screen(&game,"a4be18d802e6d10af83d7bef2a47eea6904eecb92efe6b1de56a32f4ff3c2780");
  CHECK(step_field_game(&skipped,(FieldControls){.direction=FACE_NONE,.leave=true}));
  CHECK(!skipped.battle.copyFrames && skipped.soundCue == CUE_STOP);
  CHECK(!memcmp(&skipped.battle.encounter,b,sizeof *b));
}

static void test_ginyu_rush(void) {
  /* Forced actions $40 and $47 against Gohan on map 11. Include every
   * row during the full-screen cut, otherwise omit the old status bar. */
  static const struct { unsigned enemy, grade, frames; const char *digest; } captures[] = {
    {F_GULDO,1,323,"9c247ee9e23207ef3528b6393d491e6731f55a4d80962210e9e899125378f207"},
    {F_GULDO,2,331,"fb76a296ffd955e8b8bd917b03c2efb0d671544887520c485224450067ca31c4"},
    {F_GULDO,3,349,"581627dfb161de0b0fe36982ed23513219dfa80b5eafab7e64a08a7779e921e7"},
    {F_GULDO,0,339,"dc5fc9d7f3629bdbe37264afcb9f2b8155a41241163a1e6c2d5f10856af51b76"},
    {F_BURTER,1,336,"4d656336f256398a02384d252a79bed305ed31ed3675abb422efb812732a6496"},
    {F_BURTER,2,344,"826db3cc8b00499875e7749c7bbd4bbd76b1a7c41e8428f369aa9b9c8fab0776"},
    {F_BURTER,3,362,"4ec776ba8de1c0aa3309036efefb021131f8ddb78e93e549d30c415f7fe0573e"},
    {F_BURTER,0,352,"e43ae9cf6d3ec1e9220b9fcd2d35cbd1d23c3c64882daaacdc5485f236710792"},
  };
  static FieldGame game;
  static FieldScreen screen;
  CHECK(start_field_game(&game));
  game.battle.encounter.phase = TAKING_TURNS;
  for(unsigned i = 0; i < sizeof captures/sizeof captures[0]; i++) {
    MeleeScene scene = {
      .move=GINYU_RUSH, .enemyAttacks=true, .grade=captures[i].grade,
      .hero=F_GOHAN, .enemy=captures[i].enemy,
      .heroCard={3,5,2}, .enemyCard={7,6,4}, .hp=170, .ki=52, .power=9000,
      .enemyHp=200, .enemyMaxHp=400
    };
    CHECK(can_draw_melee(&scene) && !melee_has_landing(scene.move));
    CHECK(melee_duration(&scene) == captures[i].frames);
    game.battle.melee = scene;
    uint8_t hashes[362*64+1];
    for(unsigned tick = 0; tick < captures[i].frames; tick++) {
      game.battle.meleeFrames = captures[i].frames-tick;
      CHECK(render_field_game(&game,screen));
      bool full = tick >= 59 && tick < (scene.enemy == F_GULDO ? 181u : 184u);
      dbz_sha256(&screen[0][0][0],(full ? 240 : 168)*sizeof screen[0],(char *)hashes+64*tick);
    }
    char digest[65];
    dbz_sha256(hashes,64*captures[i].frames,digest);
    CHECK(!strcmp(digest,captures[i].digest));
  }
  for(unsigned burter = 0; burter <= 1; burter++) {
    CHECK(start_field_game(&game));
    CHECK(start_field_battle(&game,0));
    Encounter *b = &game.battle.encounter;
    b->phase = TAKING_TURNS;
    b->orders.ready = true;
    b->pendingActor = (Turn){ENEMY_TURN,0};
    b->enemies.slots[0].type = burter ? F_BURTER : F_GULDO;
    b->round.allies[0].card = (BattleCard){3,5,2};
    b->enemies.slots[0].card = (BattleCard){7,6,4};
    b->activeMove = burter ? (ResolvedMove){40,16,30} : (ResolvedMove){33,255,12};
    b->targets.count = 1;
    b->targets.slots[0] = 0;
    b->round.allies[0].state = READY_TO_ACT;
    b->round.enemies[0].state = READY_TO_ACT;
    b->orders.enemySpent[0] = 7;
    FieldControls next = {.direction=FACE_NONE};
    CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE,.interact=true}));
    CHECK(game.battle.meleeFrames && game.battle.melee.move == GINYU_RUSH);
    CHECK(game.battle.melee.enemy == b->enemies.slots[0].type);
    while(game.battle.introFrames) CHECK(step_field_game(&game,next));
    CHECK(render_field_game(&game,screen));
    for(unsigned i = 0; i < 187+10*burter; i++) CHECK(step_field_game(&game,next));
    CHECK(game.soundCue == CUE_RUSH && render_field_game(&game,screen));
    CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE,.leave=true}));
    CHECK(!game.battle.meleeFrames && game.soundCue == CUE_STOP);
  }
}

static void test_ape_punch(void) {
  /* Rev 1 actions $6D–6F forced in the map 11 replay. The lower panel
   * belongs to the interrupted battle, so compare just the action. */
  static const struct { unsigned action; bool reverse; unsigned grade, frames; const char *digest; } captures[] = {
    {0x6d,false,1,155,"a2c91c1f724cf37a8f4d940ae3f58b7cea7ff3317a31015e304b3d7de19c892f"},
    {0x6d,false,2,178,"b1344bbe934736fb904c25ab2637103aa7df20bc167d291db883b619f94c83e0"},
    {0x6d,false,3,195,"380aa81f7f29617b0ad5aac5f630467dce06fc02a006f2d05d506d3bc2403013"},
    {0x6d,true,1,153,"a93cd0072469bfafc233b58aee2b641b930f9ff261f2d4c65abb6e238ab3c02f"},
    {0x6d,true,2,174,"0bf19d9c5635796d1db0733dc6a81939d45d0f70a57311b3120eeedd584676c9"},
    {0x6d,true,3,192,"522034ca85b3d3eb2ae3affebf293dcf65b39b620295cea775c98cc7e945b532"},
    {0x6d,false,0,209,"21a1534686a19872d1b213468e64bcc3d5db5cdc0741f0004da9fff29ecfe031"},
    {0x6d,true,0,193,"7552119c2dda47236c6aff41500cd1e1165aaaa3ec26959317c97c2d6cd7d5ea"},
    {0x6e,false,1,149,"c2748eacfada33fe6b23937b397422fed7da07a403fb8ff7ff6a40c10dbd5243"},
    {0x6e,false,2,190,"3151525816eb35129bdf8d8e73b15f49b1c716af980f107d6bd68e6b329da622"},
    {0x6e,false,3,213,"b070ae37d8aa667865686f880608c8f0195d6f51e4a78126a7eb89fd70406512"},
    {0x6e,false,0,241,"18f7ea743af9040eeac9f3752b2af134db9c300395d2188ab7faf7aa1ea97d25"},
    {0x6e,true,1,150,"0516c47f06dd0be74f7327a036b7d4deb515aa9edca214c3e36e3947f136fe27"},
    {0x6e,true,2,192,"7d720b8e89e678a2236003f45ebfad7054f2a2c7a259a06e751a2de9569688ff"},
    {0x6e,true,3,215,"aa42c1fe095b3382a4f35bfcb7bea968172566ccd93ba168a7cfa10429f3b8ed"},
    {0x6e,true,0,243,"78f85221047cacc905e4c5395745799f3ba8e3e332c967a217c11fd534ae2fab"},
    {0x6f,false,1,207,"d0c77f96861c7b594a8384e001413b6adfbf09e52fa4269a6035f2e198f13fb7"},
    {0x6f,false,2,258,"b3d67609fe5dde814b0fb1545fccc4a362d3692a28982342a513c681b3025285"},
    {0x6f,false,3,289,"bd071395f3d38b850d548b75327d8aa1d1755d6fbad9d031d5e1464dbcb032b1"},
    {0x6f,false,0,206,"6df9e0d03f7754607952a37fc0d28fa4ac00a8b27d3dc6009cedebaf0a597b76"},
    {0x6f,true,1,208,"94fe03dfd90643656088c959ef1156626f1abdbddaaed4d947a1995cdd0a3101"},
    {0x6f,true,2,259,"406c40beead3f864c7a4165ef8963c7679be3a332e71ff5c830641f5751447bc"},
    {0x6f,true,3,290,"82cad339cec6fb8759bd3ef0c64e4eb745e904075fd771e137cd949a7d356bf7"},
    {0x6f,true,0,207,"de16c57804630466ca26c486e25850df499d888ab3ac745fe0111234c694c8fa"}
  };
  static FieldGame game;
  static FieldScreen screen;
  CHECK(start_field_game(&game));
  for(unsigned i = 0; i < sizeof captures/sizeof captures[0]; i++) {
    bool duel = captures[i].action == 0x6f;
    bool rush = captures[i].action == 0x6e;
    bool reverse = captures[i].reverse;
    unsigned grade = captures[i].grade;
    bool dodge = grade == 0;
    MeleeScene scene = {
      .move=melee_move(captures[i].action,!dodge,grade), .grade=grade, .enemyAttacks=reverse,
      .hero=duel || rush == reverse ? F_GOHAN16 : F_GOHAN,
      .enemy=duel || rush != reverse ? F_VEGETA17 : F_VEGETA,
      .heroCard={3,5,2}, .enemyCard={7,6,4}, .hp=170, .ki=52, .power=9000,
      .enemyHp=200, .enemyMaxHp=400
    };
    CHECK(melee_involves_ape(scene.move) && melee_is_dodge(scene.move) == dodge && can_draw_melee(&scene));
    CHECK(!melee_has_landing(scene.move) && melee_duration(&scene) == captures[i].frames);
    uint8_t hashes[290*64+1];
    for(unsigned tick = 0; tick < captures[i].frames; tick++) {
      if(rush) {
        SoundCue expected = tick == 1 ? CUE_RUSH : tick == 94u+2*reverse ? CUE_END_RUSH : CUE_SILENT;
        CHECK(melee_sound(&scene,tick) == expected);
      }
      CHECK(draw_melee(screen,&game.pursuit.tiles,NULL,&game.font,&scene,tick));
      dbz_sha256(&screen[0][0][0],168*sizeof screen[0],(char *)hashes+64*tick);
    }
    char digest[65];
    dbz_sha256(hashes,64*captures[i].frames,digest);
    CHECK(!strcmp(digest,captures[i].digest));
  }
}

static void test_tail_menu(void) {
  static FieldGame game;
  static FieldScreen screen;
  FieldControls open = {.direction=FACE_NONE,.cards=true};
  FieldControls confirm = {.direction=FACE_NONE,.interact=true};
  FieldControls back = {.direction=FACE_NONE,.leave=true};
  FieldControls automatic = {.direction=FACE_NONE,.autoFight=true};
  CHECK(start_field_game(&game));
  game.inventory = (SupportInventory){.count=2,.cards={{CARD_TAIL,CARD_BATTLE},
                                                       {CARD_TAIL,CARD_BATTLE}}};
  CHECK(step_field_game(&game,open) && step_field_game(&game,confirm));
  CHECK(game.bag.mode == BAG_BROWSE && step_field_game(&game,back));
  Hero *hero = &game.battle.party.heroes[0];
  CHECK(create_hero(hero,game.battle.rules.growth,&game.battle.rules.catalog,PATH_GOHAN,12));
  unsigned base = hero->power;
  CHECK(start_field_battle(&game,0));
  Encounter *b = &game.battle.encounter;
  /* With only the opponent transformed, an ordinary attack selects
   * the two-pass rush. Skipping it must also stop the rush sound. */
  static FieldGame rush;
  rush = game;
  rush.battle.encounter.enemies.slots[0].type = F_VEGETA17;
  CHECK(step_field_game(&rush,automatic));
  CHECK(rush.battle.last.basicAction == 0x6e && rush.battle.meleeFrames);
  CHECK(rush.battle.melee.hero == F_GOHAN && rush.battle.melee.enemy == F_VEGETA17);
  CHECK(step_field_game(&rush,(FieldControls){.direction=FACE_NONE}));
  CHECK(rush.soundCue == CUE_RUSH && render_field_game(&rush,screen));
  CHECK(step_field_game(&rush,back) && !rush.battle.meleeFrames && rush.soundCue == CUE_STOP);
  CHECK(step_field_game(&game,open) && step_field_game(&game,confirm));
  CHECK(game.bag.mode == BAG_TAIL && render_field_game(&game,screen));
  CHECK(step_field_game(&game,back) && game.bag.mode == BAG_BROWSE && game.inventory.count == 2);
  CHECK(step_field_game(&game,confirm) && step_field_game(&game,confirm));
  CHECK(b->tail.pending && game.inventory.count == 1 && b->heroes[0].power == base);
  CHECK(step_field_game(&game,confirm) && game.bag.mode == BAG_BROWSE);
  CHECK(step_field_game(&game,back) && step_field_game(&game,automatic));
  CHECK(game.battle.last.greatApe && b->heroes[0].type == F_GOHAN16);
  CHECK(b->heroes[0].power == 10*base && render_field_game(&game,screen));
  /* Rev 1 action $5A, Gohan alone on the left. The captured range
   * begins just after the camera cut and ends before the fade. */
  static FieldGame skipped;
  skipped = game;
  CHECK(step_field_game(&skipped,back) && !skipped.battle.gohanChangeFrames);
  uint8_t hashes[GOHAN_CHANGE_FRAMES*64+1];
  for(unsigned tick = 0; tick < GOHAN_CHANGE_FRAMES; tick++) {
    if(tick) CHECK(game.soundCue == (tick == 123 ? CUE_APE_ROAR : tick == 261 ? CUE_STOP : CUE_SILENT));
    if(tick == 180) {
      skipped = game;
      CHECK(step_field_game(&skipped,back) && !skipped.battle.gohanChangeFrames);
      CHECK(skipped.soundCue == CUE_STOP);
    }
    CHECK(game.battle.gohanChangeFrames == GOHAN_CHANGE_FRAMES-tick);
    CHECK(render_field_game(&game,screen));
    /* The 66 to 77 variant has the same pixels in both captures. */
    static FieldScreen alternate;
    CHECK(draw_gohan_change(alternate,&game.font,F_GOHAN66,tick));
    CHECK(!memcmp(screen,alternate,sizeof screen));
    dbz_sha256(&screen[0][0][0],sizeof screen,(char *)hashes+64*tick);
    CHECK(step_field_game(&game,confirm));
  }
  char digest[65];
  dbz_sha256(hashes,sizeof hashes-1,digest);
  CHECK(!strcmp(digest,"f39bfcf3a3e5387f1905405cdfe91d17799790d3a04a5e84fcfd3a54fb0e612f"));
  CHECK(!game.battle.gohanChangeFrames && render_field_game(&game,screen));
  CHECK(!memcmp(&skipped.battle.encounter,b,sizeof *b));
  CHECK(!memcmp(&skipped.battle.rng,&game.battle.rng,sizeof game.battle.rng));
  Encounter escape = *b;
  FieldParty party = game.battle.party;
  RandomStreams rolls = game.battle.rng;
  escape.phase = PARTY_ESCAPED;
  escape.heroes[0].hp--;
  CHECK(return_to_field(&escape,&party,&game.battle.rules.deck,&rolls,0));
  CHECK(party.heroes[0].type == F_GOHAN && party.heroes[0].power == base);
  CHECK(party.heroes[0].hp == hero->hp-1);
  /* Give the second copy a large opponent. Let the ordinary turn
   * resolver choose the action and restore Gohan after victory. */
  skipped.battle.encounter.enemies.slots[0].type = F_VEGETA17;
  CHECK(step_field_game(&skipped,confirm));
  CHECK(skipped.battle.last.basicAction == 0x6f);
  CHECK(skipped.battle.melee.move == APE_DUEL && skipped.battle.meleeFrames);
  CHECK(skipped.battle.melee.hero == F_GOHAN16 && skipped.battle.melee.enemy == F_VEGETA17);
  CHECK(render_field_game(&skipped,screen));
  CHECK(step_field_game(&skipped,back) && !skipped.battle.meleeFrames);
  bool punched = false;
  for(unsigned tick = 0; tick < 1000 && b->phase != NO_BATTLE; tick++) {
    CHECK(b->phase != DEFEAT);
    if(game.battle.meleeFrames && game.battle.melee.move == APE_PUNCH) {
      CHECK(render_field_game(&game,screen));
      punched = true;
    }
    CHECK(step_field_game(&game,b->phase == ENTER_COMMANDS ? automatic : confirm));
  }
  CHECK(punched);
  CHECK(b->phase == NO_BATTLE && hero->type == F_GOHAN && hero->power == base);
  CHECK(game.inventory.count == 1 && game.inventory.cards[0].type == CARD_TAIL);
}

static void test_vegeta_card_menu(void) {
  static FieldGame game;
  static FieldScreen screen;
  FieldControls open = {.direction=FACE_NONE,.cards=true};
  FieldControls confirm = {.direction=FACE_NONE,.interact=true};
  FieldControls back = {.direction=FACE_NONE,.leave=true};
  FieldControls right = {.direction=FACE_RIGHT};
  FieldControls idle = {.direction=FACE_NONE};
  CHECK(start_field_game(&game));
  game.inventory = (SupportInventory){.count=2,.cards={{CARD_VEGETA,CARD_BATTLE},
                                                       {CARD_VEGETA,CARD_BATTLE}}};
  CHECK(step_field_game(&game,open) && step_field_game(&game,confirm));
  CHECK(game.bag.mode == BAG_BROWSE && game.inventory.count == 2 && step_field_game(&game,back));
  CHECK(start_field_battle(&game,0));
  Encounter *b = &game.battle.encounter;
  CHECK(play_launch(b,0));
  CHECK(step_field_game(&game,open) && render_field_game(&game,screen));
  CHECK(step_field_game(&game,confirm) && game.bag.mode == BAG_CLOSED);
  CHECK(b->menu.heroes[0].forceAuto && b->menu.heroes[2].available);
  CHECK(game.inventory.count == 1 && b->heroes[2].type == F_VEGETA74);
  CHECK(game.inventory.cards[0].attributes == (CARD_BATTLE|CARD_LOCKED));
  CHECK(b->heroes[2].power == 24000 && b->heroes[2].hp == 250 && b->heroes[2].ki == 58);
  CHECK(!game.battle.party.heroes[2].active && render_field_game(&game,screen));
  CHECK(step_field_game(&game,open) && step_field_game(&game,confirm));
  CHECK(game.bag.mode == BAG_BROWSE && game.inventory.count == 1);
  CHECK(step_field_game(&game,back) && step_field_game(&game,right));
  CHECK(step_field_game(&game,idle) && step_field_game(&game,right));
  CHECK(b->menu.cursor == 2 && step_field_game(&game,confirm));
  CHECK(b->menu.step == CHOOSE_CARD && render_field_game(&game,screen));
  CHECK(step_field_game(&game,back) && b->menu.step == CHOOSE_HERO);
  CHECK(b->heroes[2].active && game.inventory.count == 1);
  /* Auto assigns the strongest card to the guest. */
  for(unsigned i = 0; i < HAND_SIZE; i++) b->hand.cards[i] = (BattleCard){i ? 2 : 8,5,1};
  b->enemies.slots[0].card.attack = b->round.enemies[0].card.attack = 1;
  CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE,.autoFight=true}));
  CHECK(game.battle.last.attackerType == F_VEGETA74 && b->heroes[2].experience == 0);
  CHECK(render_field_game(&game,screen));
  for(unsigned tick = 0; tick < 250 && b->phase != NO_BATTLE; tick++) {
    CHECK(b->phase != DEFEAT);
    CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE,
          .interact=b->phase!=ENTER_COMMANDS,.autoFight=b->phase==ENTER_COMMANDS}));
  }
  CHECK(b->phase == NO_BATTLE && !game.battle.party.heroes[2].active);
  CHECK(!game.battle.party.saved[PATH_VEGETA].active);

  /* On Namek, the Vegeta card can borrow Cargo's place in a full party. */
  CHECK(start_field_game(&game));
  game.objects.map = 9;
  game.flags[0] |= 8;
  BattleAssets *assets = &game.battle.rules;
  FieldParty *party = &game.battle.party;
  for(unsigned i = 0; i < 8; i++)
    CHECK(create_hero(&party->heroes[i],assets->growth,&assets->catalog,i,i == PATH_VEGETA ? 17 : 1));
  party->heroes[8] = cargo_guest();
  party->heroes[8].hp = 1;
  game.inventory = (SupportInventory){.count=1,.cards={{CARD_VEGETA,CARD_BATTLE}}};
  CHECK(start_field_battle(&game,0));
  CHECK(step_field_game(&game,open) && step_field_game(&game,confirm));
  CHECK(!game.inventory.count && b->heroes[8].type == F_VEGETA74);
  CHECK(party->heroes[8].type == F_CARGO && render_field_game(&game,screen));
  b->phase = PARTY_ESCAPED;
  for(unsigned tick = 0; tick < 250 && b->phase != NO_BATTLE; tick++) CHECK(step_field_game(&game,confirm));
  CHECK(b->phase == NO_BATTLE);
  CHECK(party->heroes[8].type == F_CARGO && party->heroes[8].hp == 51);
}

static void test_yajirobe_menu(void) {
  static FieldGame game;
  static FieldScreen screen;
  FieldControls open = {.direction=FACE_NONE,.cards=true};
  FieldControls confirm = {.direction=FACE_NONE,.interact=true};
  FieldControls back = {.direction=FACE_NONE,.leave=true};
  CHECK(start_field_game(&game));
  game.inventory = (SupportInventory){.count=2,.cards={{CARD_YAJIROBE,CARD_BATTLE},
                                                       {CARD_YAJIROBE,CARD_BATTLE}}};
  CHECK(step_field_game(&game,open) && step_field_game(&game,confirm));
  CHECK(game.bag.mode == BAG_BROWSE && step_field_game(&game,back));
  CHECK(start_field_battle(&game,2));
  Encounter *b = &game.battle.encounter;
  CHECK(step_field_game(&game,open) && step_field_game(&game,confirm));
  CHECK(game.bag.mode == BAG_ENEMY && render_field_game(&game,screen));
  CHECK(step_field_game(&game,back) && !b->yajirobe.pending && game.inventory.count == 2);
  CHECK(step_field_game(&game,confirm) && step_field_game(&game,(FieldControls){.direction=FACE_LEFT}));
  CHECK(step_field_game(&game,confirm) && game.bag.mode == BAG_BROWSE);
  CHECK(game.inventory.count == 1 && b->yajirobe.pending && b->yajirobe.target == 4);
  CHECK(game.inventory.cards[0].attributes == (CARD_BATTLE|CARD_LOCKED));
  CHECK(step_field_game(&game,confirm) && game.bag.mode == BAG_BROWSE);
  CHECK(game.inventory.count == 1 && b->yajirobe.target == 4 && render_field_game(&game,screen));
  CHECK(step_field_game(&game,back));
  /* All other actors have rank 1 so even a tied helper goes first. */
  for(unsigned i = 0; i < HAND_SIZE; i++) b->hand.cards[i] = (BattleCard){1,2,3};
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
    b->enemies.slots[i].card.attack = b->round.enemies[i].card.attack = 1;
    b->enemies.slots[i].hp = b->enemies.slots[i].maxHp = 5000;
  }
  CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE,.autoFight=true}));
  CHECK(game.battle.last.actor.side == ASSIST_TURN && game.battle.last.target == 4);
  CHECK(!b->yajirobe.pending && b->phase == TAKING_TURNS && render_field_game(&game,screen));
  CHECK(b->round.allies[0].state == READY_TO_ACT && b->round.allies[1].state == READY_TO_ACT);
  CHECK(b->round.enemies[4].state == READY_TO_ACT);
  CHECK(step_field_game(&game,confirm) && game.battle.last.actor.side != ASSIST_TURN);
}

static void test_piccolo_menu(void) {
  static FieldGame game;
  static FieldScreen screen;
  FieldControls open = {.direction=FACE_NONE,.cards=true};
  FieldControls confirm = {.direction=FACE_NONE,.interact=true};
  FieldControls back = {.direction=FACE_NONE,.leave=true};
  CHECK(start_field_game(&game));
  game.inventory = (SupportInventory){.count=2,.cards={{CARD_PICCOLO,CARD_BATTLE},
                                                       {CARD_PICCOLO,CARD_BATTLE}}};
  CHECK(step_field_game(&game,open) && step_field_game(&game,confirm));
  CHECK(game.bag.mode == BAG_BROWSE && step_field_game(&game,back));
  CHECK(start_field_battle(&game,2));
  Encounter *b = &game.battle.encounter;
  CHECK(step_field_game(&game,open) && step_field_game(&game,confirm));
  CHECK(game.bag.mode == BAG_ENEMY && game.bag.enemyColumn == 0);
  CHECK(render_field_game(&game,screen) && step_field_game(&game,back));
  CHECK(game.inventory.count == 2 && game.bag.mode == BAG_BROWSE);
  for(unsigned use = 0; use < 2; use++) {
    CHECK(step_field_game(&game,confirm));
    if(!use) CHECK(step_field_game(&game,(FieldControls){.direction=FACE_RIGHT}));
    unsigned target = use ? 3 : 0;
    CHECK(enemy_at_column(game.bag.enemyColumn) == target);
    BattleCard old = b->enemies.slots[target].card;
    CHECK(step_field_game(&game,confirm) && game.bag.mode == BAG_PICCOLO);
    for(unsigned tick = 1; tick <= 96; tick++) {
      CHECK(game.inventory.count == 2-use);
      CHECK(step_field_game(&game,back));
      BattleCard expected = tick < 48 ? old : (BattleCard){1,1,1};
      check_card(b->enemies.slots[target].card,expected);
      check_card(b->round.enemies[target].card,expected);
      if(tick == 48) CHECK(render_field_game(&game,screen));
    }
    CHECK(!b->plans[target].moveIndex && b->plans[target].nextPosition == 0);
    CHECK(game.bag.mode == BAG_BROWSE && game.inventory.count == 1-use);
  }
  CHECK(!b->grandpaUsed && step_field_game(&game,back));
  CHECK(b->phase == ENTER_COMMANDS);
}

static void test_grandpa_menu(void) {
  static FieldGame game;
  static FieldScreen screen;
  FieldControls open = {.direction=FACE_NONE,.cards=true};
  FieldControls confirm = {.direction=FACE_NONE,.interact=true};
  FieldControls back = {.direction=FACE_NONE,.leave=true};
  CHECK(start_field_game(&game));
  game.inventory = (SupportInventory){.count=2,.cards={{CARD_GRANDPA,CARD_BATTLE},{CARD_GRANDPA,CARD_BATTLE}}};
  CHECK(step_field_game(&game,open) && step_field_game(&game,confirm));
  CHECK(game.bag.mode == BAG_BROWSE && step_field_game(&game,back));
  CHECK(start_field_battle(&game,2));
  Encounter *b = &game.battle.encounter;
  unsigned cursor = b->menu.cursor;
  game.battle.prompt.step = BATTLE_OPTIONS;
  CHECK(step_field_game(&game,open) && step_field_game(&game,confirm));
  CHECK(game.bag.mode == BAG_ENEMY && game.bag.enemyColumn == 0);
  CHECK(render_field_game(&game,screen));
  CHECK(step_field_game(&game,back) && game.inventory.count == 2);
  CHECK(step_field_game(&game,confirm) && game.bag.mode == BAG_ENEMY);
  CHECK(step_field_game(&game,(FieldControls){.direction=FACE_UP}) && game.bag.enemyColumn == 4);
  CHECK(step_field_game(&game,(FieldControls){.direction=FACE_LEFT}) && game.bag.enemyColumn == 2);
  CHECK(render_field_game(&game,screen));
  CHECK(step_field_game(&game,confirm) && game.bag.mode == BAG_BROWSE);
  CHECK(b->enemyStatus[0].active && b->enemyStatus[0].turnsLeft == 1);
  CHECK(!b->enemyStatus[3].active && !b->enemyStatus[4].active);
  CHECK(b->menu.cursor == cursor && game.inventory.count == 1);
  CHECK(game.inventory.cards[0].attributes == (CARD_BATTLE|CARD_LOCKED));
  CHECK(step_field_game(&game,confirm) && game.bag.mode == BAG_BROWSE);
  CHECK(step_field_game(&game,back) && step_field_game(&game,open));
  CHECK(step_field_game(&game,confirm) && game.bag.mode == BAG_BROWSE);
  CHECK(game.inventory.count == 1 && b->enemyStatus[0].turnsLeft == 1);
  CHECK(render_field_game(&game,screen));
  CHECK(step_field_game(&game,back) && b->phase == ENTER_COMMANDS);
  b->phase = NEED_CARDS;
  CHECK(step_field_game(&game,confirm) && b->phase == ENTER_COMMANDS);
  CHECK(!b->grandpaUsed && game.inventory.cards[0].attributes == CARD_BATTLE);
}

static void test_battle_items(void) {
  static FieldGame game;
  static FieldScreen screen;
  FieldControls open = {.direction=FACE_NONE,.cards=true};
  FieldControls confirm = {.direction=FACE_NONE,.interact=true};
  FieldControls back = {.direction=FACE_NONE,.leave=true};
  CHECK(start_field_game(&game));
  game.inventory = (SupportInventory){.count=1,.cards={{FULL_HP_CARD,200}}};
  Hero *field = game.battle.party.heroes;
  field[0].hp = 5;
  field[0].ki = 0;
  CHECK(start_field_battle(&game, 0));
  Encounter *battle = &game.battle.encounter;
  Hero *goku = &battle->heroes[0];
  PlayerHand hand = battle->hand;
  CHECK(step_field_game(&game, open) && game.bag.mode == BAG_BROWSE);
  CHECK(step_field_game(&game, confirm) && game.bag.mode == BAG_TARGET);
  CHECK(step_field_game(&game, back) && goku->maxHp == 80 && goku->hp == 5);
  CHECK(step_field_game(&game, confirm) && step_field_game(&game, confirm));
  CHECK(game.bag.mode == BAG_RECOVER && goku->maxHp == 88 && goku->level == 1);
  for(unsigned i = 0; i < 14; i++) {
    CHECK(step_field_game(&game, (FieldControls){.direction=FACE_NONE}));
    CHECK(render_field_game(&game, screen));
  }
  CHECK(game.bag.mode == BAG_BROWSE && game.inventory.count == 0);
  CHECK(goku->level == 2 && goku->hp == 88 && goku->ki == 16);
  CHECK(battle->basePower == goku->power && battle->menu.heroes[0].rating == goku->rating);
  CHECK(battle->menu.heroes[0].ki == 16 && field[0].hp == 5);
  CHECK(step_field_game(&game, back) && battle->phase == ENTER_COMMANDS);
  CHECK(battle->hand.count == hand.count);
  for(unsigned i = 0; i < hand.count; i++) check_card(battle->hand.cards[i], hand.cards[i]);
  CHECK(step_field_game(&game, (FieldControls){.direction=FACE_NONE,.autoFight=true}));
  CHECK(battle->phase == VICTORY && step_field_game(&game, confirm));
  CHECK(field[0].level == 2 && field[0].hp == 88 && field[0].ki == 16);

  CHECK(start_field_game(&game));
  game.inventory = (SupportInventory){.count=3,.cards={
    {CARD_KING_KAI,136},{CARD_GRAND_ELDER,136},{FULL_HP_CARD,200}}};
  CHECK(step_field_game(&game, open) && step_field_game(&game, confirm));
  CHECK(game.bag.mode == BAG_BROWSE && game.inventory.count == 3);
  CHECK(step_field_game(&game, back));
  field[0].hp = 5;
  CHECK(start_field_battle(&game,0));
  CHECK(step_field_game(&game, open) && step_field_game(&game, confirm));
  CHECK(game.bag.mode == BAG_TARGET && step_field_game(&game, back));
  CHECK(game.inventory.count == 3 && !battle->powerCards[0].card);
  for(unsigned i = 0; i < 2; i++) {
    CHECK(step_field_game(&game, confirm) && game.bag.mode == BAG_TARGET);
    CHECK(game.bag.hero == i && step_field_game(&game, confirm));
    CHECK(game.bag.mode == BAG_POWER && render_field_game(&game,screen));
    for(unsigned tick = 0; game.bag.mode == BAG_POWER; tick++)
      CHECK(tick < 64 && step_field_game(&game,back));
    CHECK(game.inventory.count == 2-i && game.bag.mode == BAG_BROWSE);
    CHECK(battle->heroes[i].power == field[i].power + field[i].power/(i ? 2 : 4));
  }
  CHECK(step_field_game(&game, confirm) && step_field_game(&game, confirm));
  for(unsigned tick = 0; game.bag.mode == BAG_RECOVER; tick++)
    CHECK(tick < 16 && step_field_game(&game,back));
  CHECK(goku->level == 1 && goku->hp == 80 && !game.inventory.count);
  CHECK(step_field_game(&game,back));
  static FieldGame won;
  won = game;
  CHECK(step_field_game(&won,(FieldControls){.direction=FACE_NONE,.autoFight=true}));
  CHECK(won.battle.encounter.phase == VICTORY && step_field_game(&won,confirm));
  CHECK(won.battle.party.heroes[0].power == 416 && won.battle.party.heroes[1].power == 408);
  battle->phase = PARTY_ESCAPED;
  CHECK(step_field_game(&game,confirm));
  CHECK(field[0].power == 416 && field[1].power == 408 && field[0].hp == 80);

  CHECK(start_field_game(&game) && start_field_battle(&game, 0));
  CHECK(step_field_game(&game, confirm) && battle->menu.step == CHOOSE_CARD);
  CHECK(step_field_game(&game, open) && game.bag.mode == BAG_CLOSED);
  visit_trainer(&game, 40);
  for(unsigned i = 0; i < 5; i++) CHECK(step_field_game(&game, confirm));
  walk_to_training_floor(&game,75);
  CHECK(game.training.trainingMatch && battle->phase == ENTER_COMMANDS);
  CHECK(step_field_game(&game, open) && game.bag.mode == BAG_CLOSED);
}

static void check_sequence_presses(FieldGame *game, unsigned frames, unsigned first, unsigned second,
                                   const char *expected);
static void check_sequence_input(FieldGame *game, unsigned frames, unsigned confirmTick, const char *expected) {
  check_sequence_presses(game,frames,confirmTick,0,expected);
}
static void check_sequence(FieldGame *game, unsigned frames, const char *expected) {
  check_sequence_input(game,frames,0,expected);
}

/* Reuse the encounter's actual position and scroll on return. */
static void check_map_return(const FieldGame *won) {
  static FieldGame game;
  static FieldScreen screen;
  static uint8_t hashes[278*64+1];
  char digest[65];
  CHECK(won->returnFrame == 1 && won->field.player.stopped);
  game = *won;
  CHECK(game.field.player.position.y == 2444 && game.field.camera.position.y == 2324);
  CHECK(game.field.player.position.x == 2160 && game.field.camera.position.x == 2032);
  for(unsigned j = 0; j < 278; j++) {
    CHECK(render_field_game(&game,screen));
    dbz_sha256(&screen[0][0][0],sizeof screen,(char *)hashes+64*j);
    CHECK(step_field_game(&game,(FieldControls){.direction=FACE_UP}));
    CHECK(game.field.player.position.y == 2444 && game.field.player.stopped);
  }
  dbz_sha256(hashes,278*64,digest);
  reload_outdoors(&game);
  CHECK(!strcmp(digest,"aa8c07c0589d4b9d5a89f9e85102729c80cd3886f1cbea4c101e6d2e75d11aeb"));
  CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE}));
  CHECK(step_field_game(&game,(FieldControls){.direction=FACE_UP}));
  CHECK(!game.returnFrame && !game.field.player.stopped && game.field.player.position.y == 2442);
  game = *won;
  for(unsigned j = 1; j < MAP_RETURN_FRAMES; j++)
    CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE}));
  CHECK(step_field_game(&game,(FieldControls){.direction=FACE_UP}));
  CHECK(!game.returnFrame && game.field.player.position.y == won->field.player.position.y-2);
  game = *won;
  CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE,.leave=true}));
  CHECK(!game.returnFrame && game.field.player.stopped);
}

/* Replay the final knockout tick with the reference reward seed.
 * Group 104 is substituted at the drop routine to exercise all slots. */
static void check_victory(const FieldGame *won, bool rush) {
  static const struct {
    unsigned group, sample, held, cards, frames;
    unsigned gokuXP, piccoloXP, piccoloSlot;
    const char *digest;
  } cases[] = {
    {0,83,0,1,215,0,0,1,"3d79435aa276ddf202e819835ec9b8b387ebeff29de3aa3ed17f0b8c2b3b9592"},
    {0,15,0,0,151,0,0,1,"33ae7ebd9de51865d49e4980a732959f4adbfabd4a4037246ed9dc7cff683999"},
    {0,83,0,1,277,65,0,1,"48192970be71131381d86d5aac5d3487098ae85766157f0d579e23b8c0aec648"},
    {0,83,0,1,120,0,0,1,"51351ec37e44660d8684f13306a9554f75f74de214b9ca6b6ba649fe1366b96b"},
    {0,83,24,0,151,0,0,1,"33ae7ebd9de51865d49e4980a732959f4adbfabd4a4037246ed9dc7cff683999"},
    {104,83,0,3,343,0,0,1,"31f492f41e489aa5f637ab75398faf550676a4e2af86a023574628352dcb8857"},
    {104,83,23,1,215,0,0,1,"209731a8c74404550eddc0aac9d4e6dc4e4da881bcba190c41da13366ec8a943"},
    {104,83,22,2,279,0,0,1,"c65e39565afc091a74f1aafaa576555b9098e131e8a9192de35e13541cc49e85"},
    {104,83,0,3,150,0,0,1,NULL},
    {0,83,0,1,340,65,75,1,"5721b799c17769ffc20dd80690f5f348a5e8ce3dc0140e17cf419dda920ab60d"},
    {0,83,0,1,276,0,75,1,"8a9f39f4501ba9efd148405ff0e37059f7e7bc8480e84ca6e85880ef97f634c1"},
    {0,15,0,0,276,65,75,1,"c63e02ba9e6e72fa1b0d8e5f0e938f4bfbf6193f225e61d3d4711c835dc5690d"},
    {0,83,0,1,340,321,331,1,"329866db4a446313a5a9c6cd32ef5e399219c783544bf8e6099439356eb21a4d"},
    {0,83,0,1,339,65,75,2,"ef5cf5f10647d2f0c58c73f20d09e0881edbe0a4a77a27835a1d5605476ba938"},
    {0,83,0,1,273,0,75,4,"a473b53d556fb84535f757e1d30e23c1d5712a7e9b396f025c336154d240cb81"},
    {0,15,0,0,269,65,75,8,"456b4bfb01aa7ba599a8af3a776e5af5cdcbfc4942a47b51eea74f122bd7d544"},
    {0,83,0,1,333,321,331,8,"f47d8e14101f83d9b05abad223bb593f0dd542c03d70211dc1ca8f7f2d07cdaa"},
  };
  static FieldGame game;
  static FieldScreen screen;
  CHECK(won->battle.victory.count);
  for(unsigned i = 0; i < (rush ? sizeof cases/sizeof cases[0] : 1u); i++) {
    game = *won;
    FieldBattle *b = &game.battle;
    b->victory = (VictorySequence){0};
    if(rush) b->rushFrames = 1;
    else b->beamFlightFrames = 1;
    b->encounter.group = cases[i].group;
    b->rng.first = cases[i].sample;
    unsigned slot = cases[i].piccoloSlot;
    if(slot != 1) {
      b->party.heroes[slot] = b->party.heroes[1];
      b->encounter.heroes[slot] = b->encounter.heroes[1];
      b->party.heroes[1] = b->encounter.heroes[1] = (Hero){0};
    }
    unsigned levels = 0;
    for(unsigned member = 0; member < 2; member++) {
      unsigned j = member ? slot : 0;
      unsigned xp = member ? cases[i].piccoloXP : cases[i].gokuXP;
      if(!xp) continue;
      Hero *hero = &b->encounter.heroes[j];
      hero->experience = xp;
      CHECK(award_experience(hero,b->rules.growth,b->encounter.rewards.experience) == LEVEL_UP);
      levels++;
    }
    unsigned held = game.inventory.count = cases[i].held;
    CHECK(step_field_game(&game,(FieldControls){0}));
    CHECK(b->victory.count == 2+cases[i].cards+levels);
    uint8_t hashes[343*64+1];
    for(unsigned j = 0; j < cases[i].frames; j++) {
      CHECK(render_field_game(&game,screen));
      dbz_sha256(&screen[0][0][0],sizeof screen,(char *)hashes+64*j);
      unsigned added = j < 124 ? 0 : 1+(j-124)/64;
      CHECK(game.inventory.count == held+(added < cases[i].cards ? added : cases[i].cards));
      CHECK(step_field_game(&game,(FieldControls){.interact=i != 3 && j%32 == 18}));
    }
    if(cases[i].digest) {
      char digest[65];
      dbz_sha256(hashes,cases[i].frames*64,digest);
      CHECK(!strcmp(digest,rush ? cases[i].digest :
                    "12b2b7f4d3f106a43bb8b3ef8a04d0143f3c2659356ecc9510586787da7eaa04"));
    }
    if(i == 3 || !cases[i].digest) {
      CHECK(b->encounter.phase == VICTORY);
      CHECK(step_field_game(&game,(FieldControls){.leave=true}));
    }
    CHECK(b->encounter.phase == NO_BATTLE && !b->victory.count);
    if(rush && !i) check_map_return(&game);
    CHECK(game.inventory.count == held+cases[i].cards);
    if(cases[i].gokuXP) CHECK(b->party.heroes[0].experience == cases[i].gokuXP+7);
    if(cases[i].piccoloXP) CHECK(b->party.heroes[slot].experience == cases[i].piccoloXP+7);
    static const unsigned rematch[] = {FULL_HP_CARD,MAX_ATTACK_CARD,MAX_DEFENSE_CARD};
    for(unsigned j = 0; j < cases[i].cards; j++)
      CHECK(game.inventory.cards[held+j].type == (cases[i].group ? rematch[j] : HP_25_CARD));
  }
}

/* Continue from the last frame of the guard close-up. The ROM runs
 * use 89 damage for the knockout and 19 for the surviving target. */
static void check_beam_rush(const FieldGame *afterCloseUp) {
  static FieldGame trial;
  for(unsigned i = 0; i < 3; i++) {
    trial = *afterCloseUp;
    FieldBattle *b = &trial.battle;
    b->rush = (FollowRush){.actor=F_GOKU,.target=F_KAIWAREMAN,.damage=i == 2 ? 19 : 89,
                           .defeated=i != 2,.source=AFTER_KAMEHAMEHA};
    b->rushFrames = follow_rush_duration(&b->rush);
    if(i == 0) {
      check_sequence_presses(&trial,282,45,269,"d3e325fb820ea0aa3c494c9a05456cab2aca02cd51f46c9b8ae1c3a44569bd2c");
      check_victory(&trial,true);
    } else if(i == 1) {
      check_sequence_input(&trial,374,45,"fb17af45ee2f5c4ca7737eab19692f652e31e357822dcea433af975b244214ec");
      CHECK(b->rushFrames && !b->rush.dismissTick);
      CHECK(step_field_game(&trial,(FieldControls){.leave=true}));
    } else {
      check_sequence_input(&trial,318,45,"41e04d4eace06f880a9497740fc55419ffe56c6bed2c83f21992f46799f65aa9");
    }
    CHECK(!b->rushFrames);
    CHECK(!memcmp(&b->rng,&afterCloseUp->battle.rng,sizeof b->rng));
    CHECK(!memcmp(&b->encounter,&afterCloseUp->battle.encounter,sizeof b->encounter));
  }
}

/* Preserve the resolved encounter while replaying each defensive
 * outcome. The accelerated guard leads into Goku's follow-up. */
static void check_beam_defenses(const FieldGame *released) {
  static const struct {
    Impact impact;
    unsigned frames, confirm;
    bool follow;
    const char *digest;
  } shots[] = {
    {ATTACK_MISSED,275,180,false,"5b10f152718e5aeb14c123893e4bdde7f4f8825e38b8268a25e6efc280904e0d"},
    {ATTACK_MISSED,287,0,false,"8b90993c722f7e713826c173ad002a6a456b9575590f0badfaba26a7b48b299e"},
    {GRADE_ZERO,263,0,false,"78548ac5cd91a70f9cce034436566ac5f89225b95126310eb421efc308436ca8"},
    {NO_DAMAGE,473,0,false,"7832da96abaf964f0953cdbb522a28bcd634888e67c1c3bf8a1f7802c30470a2"},
    {NO_DAMAGE,551,372,true,"12e034629db352ba020c211f85400f07e5cb157f9208df1f05377b8c959f7b63"}
  };
  static FieldGame trial;
  for(unsigned i = 0; i < sizeof shots/sizeof shots[0]; i++) {
    trial = *released;
    FieldBattle *shot = &trial.battle;
    shot->melee.beamImpact = shots[i].impact;
    shot->melee.beamFollowUp = shots[i].follow;
    shot->melee.damage = 0;
    shot->melee.defeated = false;
    CHECK(can_draw_beam_flight(&shot->melee));
    shot->beamFlightFrames = beam_flight_duration(&shot->melee);
    if(shots[i].follow) {
      shot->closeUp = FLY_GOKU;
      shot->closeUpFrames = BEAM_TO_CLOSE_UP+FOLLOW_UP_FRAMES;
    }
    check_sequence_input(&trial,shots[i].frames,shots[i].confirm,shots[i].digest);
    CHECK(!shot->beamFlightFrames && !shot->closeUpFrames);
    if(shots[i].follow) check_beam_rush(&trial);
    CHECK(!memcmp(&shot->rng,&released->battle.rng,sizeof shot->rng));
    CHECK(!memcmp(&shot->encounter,&released->battle.encounter,sizeof shot->encounter));
  }
}

/* Two confirm timings on the same approach. The first trace lets
 * the second prompt blink. The other reaches the command menu. */
static void check_battle_options(const FieldGame *game) {
  static FieldGame trial;
  static FieldScreen screen;
  FieldControls idle = {.direction=FACE_NONE};
  FieldControls down = {.direction=FACE_DOWN};
  FieldControls ok = {.direction=FACE_NONE,.interact=true};
  FieldControls back = {.direction=FACE_NONE,.leave=true};
  trial = *game;
  CHECK(step_field_game(&trial,idle) && step_field_game(&trial,down));
  CHECK(step_field_game(&trial,down) && trial.battle.prompt.cursor == 1);
  CHECK(step_field_game(&trial,ok) && trial.bag.mode == BAG_BROWSE);
  CHECK(render_field_game(&trial,screen));
  CHECK(step_field_game(&trial,back) && trial.bag.mode == BAG_CLOSED);

  trial = *game;
  CHECK(step_field_game(&trial,ok));
  for(unsigned i = 0; i < 4; i++) CHECK(step_field_game(&trial,idle));
  CHECK(trial.battle.prompt.step == FIGHT_MODE);
  CHECK(step_field_game(&trial,back) && trial.battle.prompt.step == BATTLE_OPTIONS);
  CHECK(step_field_game(&trial,ok));
  for(unsigned i = 0; i < 4; i++) CHECK(step_field_game(&trial,idle));
  CHECK(step_field_game(&trial,down) && trial.battle.prompt.cursor == 1);
  CHECK(step_field_game(&trial,ok) && !trial.battle.prompt.step);
  CHECK(!trial.battle.rejected && trial.battle.encounter.phase != ENTER_COMMANDS);
}

static void check_encounter_arrival(FieldGame *game) {
  static FieldGame early;
  early = *game;
  FieldBattle *battle = &game->battle;
  CHECK(battle->arrival.active && !battle->arrival.tick);
  check_sequence_input(&early,420,244,"7a42ed98cd0ca194f89bef909b812ce3e471eb1b7d5116d2e6968701f73a3f22");
  CHECK(early.battle.arrival.active && early.battle.arrival.reveal == 244);
  CHECK(!early.battle.arrival.dismiss);
  check_sequence_presses(game,619,564,596,"7180abadaef8490f6fa37ed1113e5ca3e5d88de4eebe0ef3f4315d9e97cfbbca");
  CHECK(!battle->arrival.active && battle->encounter.menu.step == CHOOSE_HERO);
  CHECK(!memcmp(&battle->rng,&early.battle.rng,sizeof battle->rng));
  CHECK(!memcmp(&battle->encounter,&early.battle.encounter,sizeof battle->encounter));
}

/* Follow the actual opening hand. Goku matches his school and Piccolo
 * picks the center enemy. Only accelerate while the attack text prints. */
static void check_manual_round(const FieldGame *start) {
  static FieldGame game;
  game = *start;
  Encounter *fight = &game.battle.encounter;
  check_sequence_presses(&game,64,1,33,"4aac9a450ab85025b71f2e3bd5ce667a213cfe8074fdbfd89a3b07821c89d5d5");
  CHECK(game.battle.prompt.step == SLIDE_HAND && fight->hand.count == 4);
  CHECK(fight->menu.targets[0] == AUTO_TARGET);
  check_sequence_presses(&game,64,1,33,"1ebb4f09ff4269d8ec20e779bf5c4e52565b9b4a7788cffbea27d89b81a4f840");
  CHECK(game.battle.prompt.step == PICK_FIGHTER && fight->menu.cursor == 1);
  check_sequence_presses(&game,68,1,33,"8e1bc8dcde639a69908163a6f6ff8bf1e7389c0744e1c2d270dce2b3f5f840bd");
  CHECK(game.battle.prompt.step == PICK_TARGET && fight->menu.cursor == 2);
  check_sequence_input(&game,104,1,"b32cf662453198372135a4ada56de95c18b6ad54ef3875dafe9108c5de1908c5");
  CHECK(fight->hand.count == 3 && fight->menu.targets[1] == 0);
  /* The host resolves the action at the next step. Replay the elapsed
   * waits from the opening roll to action selection at $05:AF84. */
  advance_waits(&game.battle.rng,224713);
  CHECK(game.battle.rng.first == 0x19ce && game.battle.rng.second == 0x3ae1);
  check_sequence_input(&game,143,57,"cb7dd7f725fa60e618c5a166f1cd507fb8ea3f15557517d5d2d7f92c32e1a801");
  CHECK(!game.battle.prompt.step && game.battle.last.attackerType == F_GOKU && !game.battle.last.move.id);
  check_sequence(&game,212,"43e2fad43add8b5d42e7f1b97d7eb34a1fbc2f62ddfbe8e384b39913deeaf91c");
  CHECK(game.battle.sceneLoadFrames == 33 && game.battle.last.damage.damage == 37);
  check_sequence(&game,354,"172778623badd0ed05cbc47692b8692f0fc7240ef84c47e3644048871de583c9");
  CHECK(game.battle.sceneLoadFrames == 16 && !game.battle.landingFrames);
  CHECK(fight->phase == VICTORY && game.battle.last.followedUp);
  CHECK(game.battle.last.reactionDamage.damage == 89 && game.battle.last.reactionHit.defeated);
  CHECK(game.battle.rng.first == 0x508e && game.battle.rng.second == 0x9d33);

  static FieldGame skip;
  skip = game;
  CHECK(step_field_game(&skip,(FieldControls){.direction=FACE_NONE,.leave=true}));
  CHECK(!skip.battle.sceneLoadFrames && !skip.battle.rushFrames && !skip.battle.closeUpFrames);
  CHECK(skip.battle.encounter.phase == VICTORY);
  CHECK(!memcmp(&skip.battle.rng,&game.battle.rng,sizeof skip.battle.rng));
  CHECK(step_field_game(&skip,(FieldControls){.direction=FACE_NONE,.interact=true}));
  CHECK(skip.battle.encounter.phase == NO_BATTLE);

  check_sequence(&game,124,"0375462ec1cb8659e294ffe4eb6cb5038fb2861623a656dc85b46389f07796e4");
  CHECK(game.battle.rushFrames == 229);
  check_sequence_input(&game,228,24,"50689b4d04db96a0915b1dfa3814fd06229fb14fb025142894d77d6eb0ef3f11");
  check_sequence_presses(&game,83,20,52,"ffaa2916d3729487433230059a654b97ca0d0c76ed14c19e92a1ae571985756e");
  check_sequence_presses(&game,69,1,33,"835b9a90937cd816b7878c7ed68cbf925d3785b03afa5760527ef0afd5eada20");
  CHECK(game.returnFrame == 1 && fight->phase == NO_BATTLE);
  /* The replacement hand depends on the frame of return. */
  CHECK(!memcmp(skip.battle.party.heroes,game.battle.party.heroes,sizeof game.battle.party.heroes));
  CHECK(!memcmp(&skip.inventory,&game.inventory,sizeof game.inventory));
  CHECK(skip.battle.party.hand.count == HAND_SIZE && game.battle.party.hand.count == HAND_SIZE);
  check_sequence(&game,220,"15037e9043bb8462755b2ce30cfb198ba81bb3c04a16bad5ab645cd784a314e9");
  CHECK(game.field.player.position.y == 2444 && game.field.player.stopped);
}

/* The inputs name the frame on which the press takes effect.
 * Each direction is held for two frames. */
static void check_cursor_motion(FieldGame *game, unsigned start, unsigned end, Facing direction,
                                unsigned move, unsigned repeat, unsigned confirm, unsigned again,
                                const char *expected) {
  static FieldScreen screen;
  char hashes[64*64+1], digest[65];
  CHECK(end > start && end-start <= 64);
  for(unsigned frame = start; frame < end; frame++) {
    CHECK(render_field_game(game,screen));
    dbz_sha256(&screen[0][0][0],sizeof screen,hashes+64*(frame-start));
    unsigned next = frame+1;
    bool held = next == move || next == move+1 || next == repeat || next == repeat+1;
    CHECK(step_field_game(game,(FieldControls){.direction=held ? direction : FACE_NONE,
                                               .interact=next == confirm || next == again}));
  }
  dbz_sha256((uint8_t *)hashes,(end-start)*64,digest);
  CHECK(!strcmp(digest,expected));
}

/* Follow disable.inputs through the result message, then play
 * Piccolo's command against the same enemy. */
static void check_solar_flare(FieldGame *game) {
  FieldBattle *battle = &game->battle;
  Encounter *fight = &battle->encounter;
  check_sequence_presses(game,64,1,33,"5ece76df4ef9626668fbaf702294f674744c14e1abae813ab3f4f78da162c43a");
  check_sequence_input(game,105,2,"1848c8628567951c61b658de38bf42ab8850cfe3e0a23ae8f646347093393dc3");
  /* Four directional presses account for four of the 222,924 draws
   * in the first stream. The second stops one draw short. */
  advance_waits(&battle->rng,222919);
  next_random(&battle->rng.first);
  next_random(&battle->rng.second);
  CHECK(battle->rng.first == 0x3ea5 && battle->rng.second == 0x0e72);
  static FieldGame trial;
  trial = *game;
  /* The second capture sets the low two bits at $05:A291. The 4912
   * draws preserve these bits, so vary them before resolving the turn. */
  trial.battle.rng.first |= 3;
  check_sequence(&trial,133,"ccd3dfc8c42de750675f933ce91bc12c9f8f48e25535c6d5dc98b7d1c5fe8296");
  CHECK(!trial.battle.last.disableTurns && !trial.battle.encounter.enemyStatus[0].active);
  check_sequence_input(&trial,336,244,"22df965fba2951fc93f7e15f8b128a0727a9ca16084bd4cf38d2b3177d66bc38");
  CHECK(!trial.battle.flareFrames && trial.battle.encounter.heroes[0].ki == 6);

  check_sequence(game,133,"ccd3dfc8c42de750675f933ce91bc12c9f8f48e25535c6d5dc98b7d1c5fe8296");
  CHECK(battle->last.move.id == 4 && battle->last.disableTurns == 2);
  trial = *game;
  for(unsigned frame = 4470; frame < 4617; frame++) {
    CHECK(step_field_game(&trial,(FieldControls){.direction=FACE_NONE}));
    CHECK(trial.soundCue == (frame == 4556 ? CUE_SOLAR_FLARE : CUE_SILENT));
  }
  CHECK(step_field_game(&trial,(FieldControls){.direction=FACE_NONE,.leave=true}));
  CHECK(trial.soundCue == CUE_STOP);
  CHECK(battle->rng.first == 0x00b5 && battle->rng.second == 0xd76b);
  CHECK(fight->enemyStatus[0].active && fight->enemyStatus[0].turnsLeft == 2);
  CHECK(fight->heroes[0].ki == 6 && fight->enemies.slots[0].hp == 45);
  trial = *game;
  CHECK(step_field_game(&trial,(FieldControls){.direction=FACE_NONE,.leave=true}));
  CHECK(!trial.battle.flareFrames && !memcmp(&trial.battle.encounter,fight,sizeof *fight));
  CHECK(!memcmp(&trial.battle.rng,&battle->rng,sizeof battle->rng));
  trial = *game;
  check_sequence(&trial,345,"b1e71a9057b16cebb917ade4c9b536422d170b43643ec73e7d6455ee3de06305");
  CHECK(!trial.battle.flareFrames);
  check_sequence_input(game,336,244,"11af3dfc9c4b3aa528127be7fda2b27998aa44badff172457ef60576213b8847");
  CHECK(!battle->flareFrames && !memcmp(&trial.battle.rng,&battle->rng,sizeof battle->rng));
  CHECK(!memcmp(&trial.battle.encounter,fight,sizeof *fight));
  CHECK(step_field_game(game,(FieldControls){.direction=FACE_NONE,.interact=true}));
  CHECK(battle->last.attackerType == F_PICCOLO && battle->last.damage.damage == 34);
  CHECK(fight->enemies.slots[0].hp == 11);
}

/* Frames in the four Rev 1 captures, measured from the same sky
 * frame at 4466. A targeted stop after a later sound has taken over
 * leaves that sound alone and produces no new playback event. */
static void check_barrage_sounds(const FieldGame *cast) {
  typedef struct { unsigned frame; SoundCue sound; } Cue;
  static const Cue common[] = {
    {4545,CUE_BARRAGE_CAST},{4586,CUE_BARRAGE_CAST},{4627,CUE_BARRAGE_CAST},
    {4668,CUE_BARRAGE_CAST},{4762,CUE_BARRAGE_FLIGHT},{4881,CUE_STOP},
    {4885,CUE_BARRAGE_FLIGHT}
  };
  static const Cue hit[] = {
    {4914,CUE_STOP},{4961,CUE_BARRAGE_FLIGHT},{4991,CUE_STOP},
    {5038,CUE_BARRAGE_FLIGHT},{5066,CUE_STOP},{5075,CUE_BEAM_HIT},{0}
  };
  static const Cue dodge[] = {
    {4945,CUE_STOP},{4949,CUE_BARRAGE_FLIGHT},{5009,CUE_STOP},
    {5013,CUE_BARRAGE_FLIGHT},{5040,CUE_DODGE},{5087,CUE_STOP},{0}
  };
  static const Cue deflect[] = {
    {4912,CUE_DEFLECT},{4967,CUE_BARRAGE_FLIGHT},{4994,CUE_DEFLECT},
    {5049,CUE_BARRAGE_FLIGHT},{5076,CUE_DEFLECT},{0}
  };
  static FieldGame replay;
  replay = *cast;
  Impact outcome = replay.battle.melee.beamImpact;
  const Cue *next = outcome == ATTACK_MISSED ? dodge : outcome == GRADE_ZERO ? deflect : hit;
  unsigned index = 0;
  for(unsigned frame = 4467; frame <= 5090; frame++) {
    CHECK(step_field_game(&replay,(FieldControls){.direction=FACE_NONE}));
    SoundCue expected = CUE_SILENT;
    if(index < sizeof common/sizeof common[0] && frame == common[index].frame)
      expected = common[index++].sound;
    if(frame == next->frame) expected = (next++)->sound;
    CHECK(replay.soundCue == expected);
  }
  CHECK(!next->frame && index == sizeof common/sizeof common[0]);
}

/* Isolate the three defensive animations using the same command
 * and status cards as the regular hit. The ROM overrides and frame
 * boundaries for each reference are in docs/portable.md. */
static void check_technique_defenses(const FieldGame *cast) {
  static const struct Defense {
    Impact impact;
    unsigned frames;
    const char *digest;
  } shockwave[] = {
    {ATTACK_MISSED,457,"06fa2110276b578c1b04bfaf4e9dd7d5d72cb25183ba30d6cc3a95e3b14cd24a"},
    {GRADE_ZERO,432,"9ee3201c4e03d71d74bf731d2c7d85ba9d9cb0c98d662d0650b53107471cf22a"},
    {NO_DAMAGE,405,"6ea8160ee396430aa9bc609ada3c3fcfc781abb93acea5f109877f7f48225018"}
  }, barrage[] = {
    {ATTACK_MISSED,770,"cd22a4a7e32da704546a301a0d03dc44a8b8999040dfc6802cbb7dc2795cd863"},
    {GRADE_ZERO,772,"dcf6c0e4e522c7b85e1b5387795c7e905c9bc1d305ed70b3d12814fc47c67d6e"},
    {NO_DAMAGE,903,"95e0d373463b0c580356c1b1fbb6dfc06188ddf4350980c957bd4545ede84655"}
  };
  static FieldGame trial;
  const bool rapid = cast->battle.melee.barrage;
  CHECK(rapid != cast->battle.melee.shockwave);
  const struct Defense *cases = rapid ? barrage : shockwave;
  CHECK(sizeof barrage == sizeof shockwave);
  for(unsigned i = 0; i < sizeof shockwave/sizeof shockwave[0]; i++) {
    trial = *cast;
    FieldBattle *b = &trial.battle;
    b->melee.beamImpact = cases[i].impact;
    b->melee.damage = 0;
    b->melee.defeated = false;
    CHECK(can_draw_beam_flight(&b->melee));
    if(rapid) b->beamFrames = barrage_duration(&b->melee);
    b->beamFlightFrames = beam_flight_duration(&b->melee);
    CHECK(b->beamFrames+b->beamFlightFrames == cases[i].frames);
    if(rapid) check_barrage_sounds(&trial);
    check_sequence(&trial,cases[i].frames,cases[i].digest);
    CHECK(!b->beamFrames && !b->beamFlightFrames && !b->victory.count);
    CHECK(!memcmp(&b->rng,&cast->battle.rng,sizeof b->rng));
    CHECK(!memcmp(&b->encounter,&cast->battle.encounter,sizeof b->encounter));
  }
}

/* Goku's second technique through the KO, experience and return to flight. */
static void check_energy_barrage(FieldGame *game) {
  FieldBattle *b = &game->battle;
  check_sequence_presses(game,64,1,33,"5ece76df4ef9626668fbaf702294f674744c14e1abae813ab3f4f78da162c43a");
  check_sequence_input(game,105,2,"1848c8628567951c61b658de38bf42ab8850cfe3e0a23ae8f646347093393dc3");
  /* $05:B7AC reads strength six frames before action selection. */
  advance_waits(&b->rng,222745);
  next_random(&b->rng.first);
  next_random(&b->rng.second);
  CHECK(b->rng.first == 0x847a && b->rng.second == 0xb8e8);
  /* Eleven extra first-stream draws at $05:B7AC keep the same
   * strength bonus. Only the later accuracy roll reaches $E1CF. */
  static FieldGame skipped;
  skipped = *game;
  for(unsigned i = 0; i < 11; i++) next_random(&skipped.battle.rng.first);
  CHECK(step_field_game(&skipped,(FieldControls){.direction=FACE_NONE}));
  CHECK(skipped.battle.last.score == 2 && skipped.battle.last.damage.damage == 206);
  check_sequence_input(game,130,57,"531e5d298fe467761e4e165272707f59bc7a1a75e7357720065205b97f5a23c0");
  CHECK(b->last.move.id == 3 && b->beamFrames == 650);
  /* Override only $14D3 after damage on frame 4456. Hold the same
   * attack, target and result while varying the number of hits. */
  static const struct { unsigned frames; const char *digest; } variants[] = {
    {761,"b2c4435cd79058de23d01bb94925960a7d1182ac328f2a46ef852de2257e3bad"},
    {774,"0ebfbc754bb8b6f3a8903af2a0445dd3db56cfb08e7bd74d1c71ecb6ffda7a1a"},
    {787,"17b9ada40459b5d1726745640885606506aba4be54a44212d00637f406a26770"},
    {797,"191dad2c1463c77eaed110159c38c08550f8381b0c50c4d9199a99a78c50d3fa"}
  };
  CHECK(b->last.techniqueBonus == 3 && b->melee.barrageHits == 3);
  for(unsigned i = 0; i < 4; i++) {
    skipped = *game;
    skipped.battle.melee.barrageHits = i+1;
    skipped.battle.beamFrames = barrage_duration(&skipped.battle.melee);
    CHECK(skipped.battle.beamFrames+137 == variants[i].frames);
    check_sequence(&skipped,variants[i].frames,variants[i].digest);
    CHECK(!memcmp(&b->rng,&skipped.battle.rng,sizeof b->rng));
  }
  check_barrage_sounds(game);
  CHECK(b->last.score == 3 && b->last.damage.damage == 206 && b->last.damage.grade == 4);
  check_technique_defenses(game);
  CHECK(b->encounter.heroes[0].ki == 8 && b->last.hit.defeated);
  skipped = *game;
  CHECK(step_field_game(&skipped,(FieldControls){.direction=FACE_NONE,.leave=true}));
  CHECK(!skipped.battle.beamFrames && !skipped.battle.beamFlightFrames);
  CHECK(b->rng.first == 0x02ab && b->rng.second == 0x5689);
  check_sequence(game,650,"0723eb295973affa717e66d4cd687eddf0d21d9c9eff6bc13424f60de8ee40c9");
  CHECK(!b->beamFrames && !memcmp(&b->rng,&skipped.battle.rng,sizeof b->rng));
  CHECK(!memcmp(&b->encounter,&skipped.battle.encounter,sizeof b->encounter));
  CHECK(step_field_game(&skipped,(FieldControls){.direction=FACE_NONE,.interact=true}));
  /* Alternate animation capture sets damage to 19 at $05:B9BD
   * and prevents a follow-up at $05:BB37. */
  static FieldGame survivor;
  survivor = *game;
  FieldBattle *hit = &survivor.battle;
  hit->melee.damage = 19;
  hit->melee.defeated = false;
  hit->beamFlightFrames = beam_flight_duration(&hit->melee);
  check_sequence(&survivor,255,"3f1f9c87488b881df5a69b7fe36526a5e4414271dd9eb916cd4ba5857a050222");
  CHECK(!hit->beamFlightFrames && !hit->victory.count);
  check_sequence_presses(game,218,173,205,"14cd8a9b2e533e9d31d790b2229e1bcb72a345fb685b340e6f66b9318ee4bb82");
  CHECK(b->victory.count == 2 && b->victory.backdrop == BARRAGE_VICTORY);
  check_sequence_presses(game,64,19,51,"c782f9d1d658ee88ee1d89ed324cefe424779748a054dce62e8f95883e456af0");
  check_sequence_presses(game,87,19,51,"8315e5fd75734aa131142f4f1511ede05120f84d36cbc04b85e94d6e37c7ee0a");
  CHECK(game->returnFrame == 1 && b->encounter.phase == NO_BATTLE);
  CHECK(!game->inventory.count && !skipped.inventory.count);
  CHECK(!memcmp(skipped.battle.party.heroes,b->party.heroes,sizeof b->party.heroes));
  check_sequence(game,442,"2f677662d501cfb129ff7ddbdcc809ef23a133898662ebe48dd11d2547893f6e");
  CHECK(game->field.player.stopped && game->field.player.position.y == 2444);
}

/* disable.inputs selects Taiyōken. Omit the second down press to
 * select the four-Ki energy attack instead. */
static void check_technique_cursor(const FieldGame *start, bool disable) {
  static FieldGame game;
  game = *start;
  check_cursor_motion(&game,4039,4103,FACE_DOWN,4050,disable ? 4062 : 0,4040,4072,
    disable ? "6a6301cd8be6e37ea071e13fc35cb7b4ae3a2c48f760bd04ec3731c5d384f7d7" :
              "9dfb1a35326c96ebf8eda9f9b256a6f40503533e43cb30a0b9c0da63d9eb9511");
  const CommandMenu *menu = &game.battle.encounter.menu;
  CHECK(game.battle.prompt.step == PICK_TARGET && menu->pendingMove);
  BattleMove selected = menu->heroes[menu->hero].moves->entries[menu->pendingMove];
  CHECK(technique_cost(menu,selected) == (disable ? 6u : 4u));
  check_sequence_presses(&game,64,1,33,
    disable ? "da8ea58ec39bc8a5d0e80fe159c7ce47e23f21832f115ee886d1298f79e2ad57" :
              "1aea91bac43d6cd80768c29e1acba7a9a42a115ced216814e8848aef240395bf");
  if(disable) check_solar_flare(&game);
  else check_energy_barrage(&game);
}

/* Piccolo follows Goku without another command. The two ROM captures
 * differ only in the confirm presses after the Shōgekiha message. */
static void check_piccolo_dive(FieldGame *game) {
  FieldBattle *b = &game->battle;
  CHECK(!b->beamFlightFrames && !b->closeUpFrames && b->last.attackerType == F_PICCOLO);
  CHECK(b->attackPanel.line == NEXT_ATTACK && b->melee.move == SHORT_FALL);
  CHECK(b->last.score == 3 && b->last.damage.damage == 34 && b->last.damage.grade == 3);
  CHECK(b->melee.enemyHp == 30 && b->last.hit.defeated && b->encounter.phase == VICTORY);
  CHECK(b->rng.first == 0x77a2 && b->rng.second == 0x8a99);
  static FieldGame waiting;
  waiting = *game;
  check_sequence(&waiting,504,"87137f76d09ac6acff2309855ab08d7512753061a5c5889330a7836342e1d367");
  check_sequence(&waiting,602,"8587386c5ba256287a957f93ef445c2346922b644a51503908d654b5bcfd43ac");
  CHECK(waiting.battle.meleeFrames && !waiting.battle.victory.count);
  check_sequence_presses(game,457,41,457,"2e712c75380ef3f7b94557d18bd3d8bce20fecde365722fc5d260f495170d05b");
  check_sequence_presses(game,64,32,64,"9da830dbcf98d63a08e5c874a81f04e1a6880ac5571cbb78a00a482b606c8ed1");
  CHECK(b->victory.count == 3 && b->victory.backdrop == SPLASH_VICTORY);
  check_sequence_presses(game,64,32,64,"52172dfdd6908c1984da0c8fd77ff862d50e0e4383dd31b81cab4c157253236a");
  check_sequence_presses(game,64,32,64,"c2e2f34564a5b25eaaca82fecba5f1acb34185c4f944da43b8e905d550dedfdb");
  check_sequence_input(game,68,32,"d741664dd2ebc44d1ade02655c70e72436dc22f0f931942e8d605b2872a20be2");
  CHECK(game->inventory.count == 1 && game->inventory.cards[0].type == 2);
  CHECK(b->encounter.phase == NO_BATTLE);
  check_sequence(game,389,"e9315c66634067437ebd7f37994f29488efc3b08b0a138b021d9d376957f56e2");
}

/* Give Kaiwareman 99 HP before combat so he survives the first 69
 * damage. Change only the first stream at technique setup. The ROM
 * handles both follow-up rolls and the resulting rewards itself. */
static void check_shockwave_chain(const FieldGame *command, bool rush) {
  static FieldGame game;
  game = *command;
  FieldBattle *b = &game.battle;
  b->encounter.enemies.slots[0].hp = b->encounter.enemies.slots[0].maxHp = 99;
  for(unsigned i = 0; i < (rush ? 7u : 24u); i++) next_random(&b->rng.first);
  FieldControls idle = {.direction=FACE_NONE};
  for(unsigned i = 0; i < 237; i++) {
    idle.interact = i == 0;
    CHECK(step_field_game(&game,idle));
  }
  CHECK(b->beamFrames == SHOCKWAVE_FRAMES && b->last.score == 3);
  CHECK(b->last.damage.damage == 69 && b->last.damage.grade == 3 && b->last.hit.hp == 30);
  CHECK(b->last.followedUp == rush && b->melee.beamFollowUp == rush);
  if(!rush) {
    CHECK(b->rng.first == 0x4d61 && b->rng.second == 0xa6b3);
    static FieldGame skipped;
    skipped = game;
    CHECK(step_field_game(&skipped,(FieldControls){.direction=FACE_NONE,.leave=true}));
    check_sequence_input(&game,427,340,"8012c9313b21e7545cc9c7ca62d99311d93fb2429bee98fd0255a0dc8b4038ca");
    CHECK(skipped.battle.last.attackerType == F_PICCOLO && skipped.battle.last.hit.defeated);
    CHECK(!memcmp(&skipped.battle.rng,&b->rng,sizeof b->rng));
    CHECK(step_field_game(&skipped,(FieldControls){.direction=FACE_NONE,.leave=true}));
    CHECK(step_field_game(&skipped,(FieldControls){.direction=FACE_NONE,.interact=true}));
    check_piccolo_dive(&game);
    CHECK(!memcmp(&skipped.inventory,&game.inventory,sizeof game.inventory));
    CHECK(!memcmp(skipped.battle.party.heroes,b->party.heroes,sizeof b->party.heroes));
    return;
  }
  CHECK(b->last.reactionDamage.damage == 110 && b->last.reactionHit.defeated);
  CHECK(b->rng.first == 0x989d && b->rng.second == 0xc3c8);
  check_sequence_presses(&game,564,340,564,"703f3760ecbb0a8931ff862c8d0ea2adaa296f85d5280ca2e1ea406079b6fa5f");
  check_sequence_presses(&game,224,192,224,"8f3e23bb78638e5f999cb1c2877baaf91d488575775c5bb98f898e2121d0441c");
  CHECK(b->victory.count == 2 && b->victory.backdrop == RUSH_VICTORY);
  check_sequence_presses(&game,64,32,64,"334dc470696f38d0d1271f7fee27c1ce179754dd7e4c78a054d794b611c68f61");
  check_sequence_presses(&game,68,32,64,"e420054502b177d3f1981f1f547b45d838d49893696b20acdaf77aec5ab85578");
  CHECK(!game.inventory.count && b->encounter.phase == NO_BATTLE);
  check_sequence(&game,513,"2927cd9f11ee9c29403b5b7d8c9162aa89b7d607f3c7d07c8fef36c3efbcb167");
}

/* Replay the two right presses in technique.inputs. The first arrives
 * while the card selector is still opening. */
static void check_technique_round(const FieldGame *start) {
  static FieldGame game;
  game = *start;
  check_cursor_motion(&game,3982,4039,FACE_RIGHT,4018,4030,4008,0,
                      "af72096c4a00c719e9c30ab7b0a4ac191a181c95625b199d0dfa514ab31b9760");
  check_technique_cursor(&game,false);
  check_technique_cursor(&game,true);
  FieldBattle *b = &game.battle;
  Encounter *fight = &b->encounter;
  CHECK(fight->menu.cursor == 2 && fight->hand.cards[2].suit == 5);
  check_sequence_presses(&game,64,1,33,"540d57fc732b44660c9e8db7c8682a9d74bafb73126ce17c5237bfba882d66d0");
  CHECK(b->prompt.step == PICK_TARGET && fight->menu.pendingMove == 1);
  check_sequence_presses(&game,64,1,33,"4be573b7ac934ca2c1229e47aa6f181ec6009986f6af4eedfd6339f62f91cfd5");
  CHECK(b->prompt.step == PICK_FIGHTER && fight->menu.cursor == 1);
  check_sequence_presses(&game,64,1,33,"5ece76df4ef9626668fbaf702294f674744c14e1abae813ab3f4f78da162c43a");
  /* $05:B7AC on frame 4336. Two right taps consumed two waits. */
  advance_waits(&b->rng,222507);
  next_random(&b->rng.first);
  CHECK(b->rng.first == 0x21a3 && b->rng.second == 0x63f9);
  check_shockwave_chain(&game,false);
  check_shockwave_chain(&game,true);
  check_sequence_input(&game,105,1,"0631677ccbb56dc080d94c9cfc8ad9a52e2b3113302044734d6198cb6397d42f");
  CHECK(!b->prompt.step && b->last.move.id == 1 && b->last.damage.damage == 69);
  CHECK(fight->heroes[0].ki == 10 && fight->phase == VICTORY);
  CHECK(b->rng.first == 0x4682 && b->rng.second == 0xf578);
  check_sequence(&game,132,"dca2770da392a49eb0a6159290f2b97c490acbf19407ba18cefd61d14cb80bba");
  CHECK(!b->introFrames && b->melee.shockwave && b->beamFrames == SHOCKWAVE_FRAMES);
  check_technique_defenses(&game);
  /* Original frames 4576, 4729 and 4731, relative to frame 4468. */
  static FieldGame audio;
  audio = game;
  for(unsigned i = 1; i <= 265; i++) {
    CHECK(step_field_game(&audio,(FieldControls){.direction=FACE_NONE}));
    CHECK(audio.soundCue == (i == 108 ? CUE_SHOCK_CHARGE :
                             i == 261 ? CUE_STOP : i == 263 ? CUE_SHOCK_HIT : CUE_SILENT));
  }
  static FieldGame skip;
  skip = game;
  CHECK(step_field_game(&skip,(FieldControls){.direction=FACE_NONE,.leave=true}));
  CHECK(!skip.battle.beamFrames && !skip.battle.beamFlightFrames);
  CHECK(skip.soundCue == CUE_STOP);
  CHECK(step_field_game(&skip,(FieldControls){.direction=FACE_NONE,.interact=true}));
  CHECK(skip.battle.encounter.phase == NO_BATTLE);
  check_sequence(&game,203,"98fdbbe5198eebccfc0768c76dbe3c950dcd6ebfa172a4dbaccd136d99de15e8");
  /* Alternate capture changes damage to 19 at $05:B9BD and forces
   * the follow-up roll at $05:BB37. Only replay the animation here. */
  static FieldGame follow;
  follow = game;
  FieldBattle *shot = &follow.battle;
  shot->melee.damage = 19;
  shot->melee.defeated = false;
  shot->melee.beamFollowUp = true;
  shot->beamFlightFrames = beam_flight_duration(&shot->melee);
  shot->closeUp = FLY_GOKU;
  shot->closeUpFrames = BEAM_TO_CLOSE_UP+FOLLOW_UP_FRAMES;
  shot->rush = (FollowRush){.actor=F_GOKU,.target=F_KAIWAREMAN,.damage=110,
                            .defeated=true,.source=AFTER_SHOCKWAVE};
  shot->rushFrames = follow_rush_duration(&shot->rush);
  check_sequence_input(&follow,311,137,"ed79022f703184efae30cc57eed8a8bcd46e2f032d0f5d79c68fd8eee756d174");
  CHECK(!shot->beamFlightFrames && !shot->closeUpFrames);
  check_sequence_presses(&follow,255,50,242,"5e7008dacf45b245cad00e3be5f8895aba8eb9bd5371fd436d28159e3e80433d");
  CHECK(!shot->rushFrames && shot->victory.backdrop == RUSH_VICTORY);
  CHECK(!memcmp(&shot->rng,&b->rng,sizeof shot->rng));

  check_sequence_presses(&game,182,137,169,"0444b2737d2d8082a960bb73953a54ed4049435975f4fc163e859466d6ccc8d6");
  CHECK(b->victory.count == 3 && !game.inventory.count);
  check_sequence_presses(&game,64,19,51,"c4bb010cd46fb6aaa205cbab6c622f9785c6ed336fd46fbadacd7b87e7968290");
  check_sequence_presses(&game,64,19,51,"0b3d6f7b990616b2ed2f2b31e2e10f6199be2b1cf834cad7fa01f962651dcd11");
  check_sequence_presses(&game,88,19,51,"aed64d243f5a2cf5224545ddb2998ddbc22323f4d0419d8b8cac5cbce4b95514");
  CHECK(game.inventory.count == 1 && game.inventory.cards[0].type == 2);
  CHECK(!memcmp(&skip.inventory,&game.inventory,sizeof game.inventory));
  CHECK(!memcmp(skip.battle.party.heroes,b->party.heroes,sizeof b->party.heroes));
  CHECK(game.returnFrame == 1 && fight->phase == NO_BATTLE);
  /* Release confirm after the support card to stay in flight. */
  check_sequence(&game,457,"6fc318a52ee4495721db6f6c2eadcd5f9f4adf250a970d009702c5a375d35a72");
  CHECK(game.field.player.stopped && game.field.player.position.y == 2444);
}

/* The ROM started both flights with the same wait interrupted during
 * takeoff. The variant holds still for one extra frame before heading
 * north. The clocks and deals are from $00:80EB and $01:F83C. */
static void check_flight_deal(bool later) {
  static FieldGame game;
  fly_to_kaiwareman(&game,later ? ROM_LATE_START : ROM_CLOCK);
  CHECK(game.battle.arrival.active && game.field.player.position.y == (later ? 2446 : 2444));
  BattleCard card = game.battle.encounter.enemies.slots[0].card;
  CHECK(card.attack == 1 && card.defense == (later ? 1 : 2) && card.suit == (later ? 3 : 4));
  /* Includes the opening roll following the five enemy cards. */
  CHECK(game.battle.rng.first == (later ? 0x144b : 0x8641));
  CHECK(game.battle.rng.second == (later ? 0x4307 : 0x3503));
  if(later) return;
  check_encounter_arrival(&game);
  check_sequence_presses(&game,47,9,41,"bc716215ac62c620986e0c2e21f7a764e23579646bfcfadc697b1a9293a0ddc9");
  check_technique_round(&game);
  check_sequence_input(&game,58,26,"4eeaf447ccc537e07a309a126f2b1668333af7fb0192c0398f4c65cb93e2dda9");
  check_manual_round(&game);
}

static void test_extended_defense(void) {
  /* Force $14cc/$14cd at $05:D209 and release input before flight.
   * Include the entire screen once the result replaces the setup panel.
   * Two replays go directly into another attack. */
  static const struct {
    unsigned target;
    Impact impact;
    unsigned result, reaction, cast, duration;
    bool followUp;
    const char *digest;
  } cases[] = {
    {F_GOKU,ATTACK_MISSED,275,167,112,386,false,"1ba2fa5630afa20542e935883a03a0e3f4ae05267fa6b9a0a4571881a4612e74"},
    {F_GOHAN,ATTACK_MISSED,260,167,112,371,false,"095ec7df1065678d24da5b8ff5b540f8203b7dc0f209b42d92fbb61d0c5e6ce7"},
    {F_FRIEZA3,ATTACK_MISSED,292,168,113,404,false,"7a89e7c75acb3024201a0e64a9de7b54dcffddc079e044484bcd1082a484ffa4"},
    {F_PICCOLO,ATTACK_MISSED,275,167,112,387,false,"991523fb705abd2619b2a4619d8597e9407dca6204aff3a832757e7750ad9dcb"},
    {F_VEGETA,ATTACK_MISSED,275,167,112,387,false,"5a15e7b620232d1fb763153d6ae1e8bcd90b1132eef63ff66a0419ed2c95e666"},
    {F_FRIEZA4,ATTACK_MISSED,275,167,112,387,false,"6cd48879cd71fcf4e1af9e49f36579ca282c04077aba938512e4575092dddaa1"},
    {F_GOKU,GRADE_ZERO,283,191,112,399,false,"431683619bb3696d44f1eed6029bc7d37023bfab06fb3f6db30f51a5598818a1"},
    {F_GOHAN,GRADE_ZERO,283,191,112,384,true,"937dcf7f5115a4589dfeb66797a3303faccb76ac5422978919fa6a758f44dbc0"},
    {F_FRIEZA3,GRADE_ZERO,292,200,113,394,true,"d7b8a983887045c22f4222204dc6b7fb14dee0bae98858ac3a2382772a86d5e5"},
    {F_PICCOLO,GRADE_ZERO,283,191,112,400,false,"5708aa608fe2aacc7aeb0882882c462b2fd63ed98b57a76962e226c9925d2e19"},
    {F_VEGETA,GRADE_ZERO,283,191,112,400,false,"e9b9deacb251520159166a03b12a7104e327c91c2fcd85e940cb1d4c0ae19513"},
    {F_FRIEZA4,GRADE_ZERO,283,191,112,400,false,"987614f6d042ca47fd34d041297abfeee218493af5a9ed4459505c075c265f4e"},
  };
  static FieldGame game;
  static FieldScreen screen;
  CHECK(start_field_game(&game));
  CHECK(load_chase_tiles(&game.pursuit.tiles));
  for(unsigned i = 0; i < sizeof cases/sizeof cases[0]; i++) {
    unsigned target = cases[i].target;
    MeleeScene scene = {
      .hero=F_GOKU59, .enemy=target, .heroCard={8,5,5}, .enemyCard={2,3,2},
      .beamImpact=cases[i].impact, .extendedBeam=true, .beamFollowUp=cases[i].followUp
    };
    CHECK(uses_extended_impact(5,SHEET_GOKU,6,target,fighter_sprites[target].sheet));
    CHECK(can_draw_beam_flight(&scene));
    unsigned remaining = beam_flight_duration(&scene);
    CHECK(remaining == cases[i].duration);
    uint8_t hashes[410*64+1];
    unsigned size = 0;
    for(unsigned tick = 0; tick < cases[i].duration; tick++) {
      CHECK(draw_beam_flight(screen,&game.pursuit.tiles,&game.font,&scene,(AttackPanel){0},tick));
      SoundCue sound = tick == 61 ? CUE_STOP : tick == cases[i].cast ? CUE_BARRAGE_CAST :
                       tick == cases[i].reaction ? (scene.beamImpact == GRADE_ZERO ? CUE_DEFLECT : CUE_DODGE) : CUE_SILENT;
      CHECK(extended_beam_sound(&scene,tick) == sound);
      dbz_sha256(&screen[0][0][0],(tick <= cases[i].result ? 168 : 240)*sizeof screen[0],(char *)hashes+size);
      size += 64;
      CHECK(advance_beam_flight(&scene,&remaining,false));
    }
    CHECK(!remaining);
    remaining = cases[i].duration-cases[i].result-4;
    CHECK(!advance_beam_flight(&scene,&remaining,true));
    CHECK(advance_beam_flight(&scene,&remaining,false));
    CHECK(advance_beam_flight(&scene,&remaining,true));
    CHECK(scene.confirmTick == cases[i].result+6);
    CHECK(beam_flight_duration(&scene) < cases[i].duration);
    char digest[65];
    dbz_sha256(hashes,size,digest);
    CHECK(!strcmp(digest,cases[i].digest));
  }
}

static void test_extended_impact(void) {
  test_extended_defense();
  /* Rev 1 opening fight with Super Saiyan Goku, school 6 and move 5
   * at $05:AA84. Compare the playfield through the result window.
   * The guard capture forces grade 1 before the first target branch. */
  static const struct {
    unsigned target;
    Impact impact;
    unsigned result, blast, cast;
    const char *digest;
  } cases[] = {
    {F_GOKU,DEAL_DAMAGE,589,283,112,"2afdffa61a2094176f1ebe9afcc8f710c576a48f45f2246b169debc1c2622191"},
    {F_PICCOLO,DEAL_DAMAGE,589,283,112,"93e1915d0e0a1b281bf3ef20f73e10d27a6904b347497d827dcc6a75d83315f7"},
    {F_GOHAN,DEAL_DAMAGE,586,281,112,"7c17a9e288be73bad3c27b74d5d604f4e320f7cab21a32f6faf71619b6bf4a28"},
    {F_VEGETA,DEAL_DAMAGE,589,283,112,"ffa46f7ba9a8974effddd0a7ff9e6e4bc8e6e50d496b5768a0750590d1b3c4f1"},
    {F_FRIEZA3,DEAL_DAMAGE,599,293,113,"c44c26d8eed03f1735bd03dc2c4de6e0ee539cc2a1b580abbf840830eb0945c3"},
    {F_FRIEZA4,DEAL_DAMAGE,589,283,112,"9b8c6766d4f462506d6c8230bc9b9f5cc27e8605043c4d1a269e5a5e66864e87"},
    {F_GOKU,NO_DAMAGE,589,283,112,"9d6783ea97d531e2f8a629211303ff9dc42a36ed5e474bc218cb052ca40cbeb2"},
  };
  static FieldGame game;
  static FieldScreen screen;
  CHECK(start_field_game(&game));
  CHECK(load_chase_tiles(&game.pursuit.tiles));
  for(unsigned i = 0; i < sizeof cases/sizeof cases[0]; i++) {
    unsigned target = cases[i].target;
    MeleeScene scene = {
      .hero=F_GOKU59, .enemy=target, .heroCard={8,5,5}, .enemyCard={2,3,2},
      .beamImpact=cases[i].impact, .extendedBeam=true, .damage=cases[i].impact == DEAL_DAMAGE ? 29 : 0
    };
    CHECK(uses_extended_impact(5,SHEET_GOKU,6,target,fighter_sprites[target].sheet));
    CHECK(can_draw_beam_flight(&scene));
    uint8_t hashes[600*64+1];
    unsigned size = 0;
    for(unsigned tick = 0; tick <= cases[i].result; tick++) {
      CHECK(draw_beam_flight(screen,&game.pursuit.tiles,&game.font,&scene,(AttackPanel){0},tick));
      SoundCue sound = tick == 61 ? CUE_STOP : tick == cases[i].cast ? CUE_BARRAGE_CAST :
                       tick == cases[i].blast-50 ? CUE_FINAL_BLAST : CUE_SILENT;
      CHECK(extended_beam_sound(&scene,tick) == sound);
      /* The player uses the Goku replay's smoke positions for all six
       * sheets. Exclude the cloud only during those 63 frames. */
      if(target != F_GOKU && tick >= cases[i].blast+211 && tick < cases[i].blast+274)
        for(unsigned y = 48; y < 144; y++) memset(&screen[y][80],0,96*sizeof screen[y][0]);
      dbz_sha256(&screen[0][0][0],168*sizeof screen[0],(char *)hashes+size);
      size += 64;
    }
    char digest[65];
    dbz_sha256(hashes,size,digest);
    CHECK(!strcmp(digest,cases[i].digest));
  }
}

/* Keep the opening fight's stats and replace the two forms. This
 * checks turn resolution, playback and skip without a story setup. */
static void check_extended_turn(const FieldGame *opening) {
  static FieldGame game;
  static FieldScreen screen;
  game = *opening;
  FieldBattle *state = &game.battle;
  Encounter *b = &state->encounter;
  b->heroes[0].type = F_GOKU59;
  b->heroes[0].ki = b->heroes[0].maxKi = 150;
  b->enemies.slots[0].type = F_FRIEZA4;
  state->prompt.step = 0;
  b->phase = TAKING_TURNS;
  b->orders.ready = true;
  b->pendingActor = (Turn){ALLY_TURN,0};
  b->round.allies[0].card = (BattleCard){8,6,5};
  b->enemies.slots[0].card = (BattleCard){2,3,2};
  b->activeMove = (ResolvedMove){5,16,85};
  b->targets.count = 1;
  b->targets.slots[0] = 0;
  b->orders.allySpent[0] = 7;
  CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE,.interact=true}));
  CHECK(state->melee.extendedBeam && state->beamFlightFrames);
  FieldControls wait = {.direction=FACE_NONE};
  CHECK(state->introFrames == 127 && state->beamFrames == KAMEHAMEHA_FRAMES);
  for(unsigned tick = 0; tick < 127+KAMEHAMEHA_FRAMES; tick++)
    CHECK(step_field_game(&game,wait));
  for(unsigned tick = 0; tick < 589; tick++) {
    CHECK(render_field_game(&game,screen));
    CHECK(step_field_game(&game,wait));
    CHECK(game.soundCue == extended_beam_sound(&state->melee,tick+1));
  }
  CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE,.leave=true}));
  CHECK(!state->beamFlightFrames && game.soundCue == CUE_STOP);
}

/* Select the technique through the field menu. The ROM captures replace
 * the move at $05:AA84, before it selects the corresponding line. */
static void test_kamehameha(void) {
  static FieldGame game;
  fly_to_kaiwareman(&game,HOST_CLOCK);
  check_encounter_arrival(&game);
  check_extended_turn(&game);
  check_battle_options(&game);
  check_sequence_presses(&game,47,9,41,"bc716215ac62c620986e0c2e21f7a764e23579646bfcfadc697b1a9293a0ddc9");
  check_sequence_input(&game,58,26,"4eeaf447ccc537e07a309a126f2b1668333af7fb0192c0398f4c65cb93e2dda9");
  FieldBattle *b = &game.battle;
  Encounter *fight = &b->encounter;
  FieldControls confirm = {.direction=FACE_NONE,.interact=true};
  CHECK(fight->menu.step == CHOOSE_CARD && b->prompt.step == PICK_CARD);
  static FieldGame undo;
  undo = game;
  CHECK(step_field_game(&undo,(FieldControls){.direction=FACE_NONE,.leave=true}));
  CHECK(undo.battle.prompt.step == PICK_FIGHTER && undo.battle.encounter.menu.step == CHOOSE_HERO);
  CHECK(step_field_game(&undo,(FieldControls){.direction=FACE_DOWN}));
  CHECK(undo.battle.encounter.menu.cursor == 1);
  static FieldScreen portrait;
  CHECK(render_field_game(&undo,portrait));
  fight->hand.cards[0] = (BattleCard){8,5,5};
  CHECK(step_field_game(&game,confirm) && fight->menu.step == CHOOSE_TECHNIQUE);
  FieldControls idle = {.direction=FACE_NONE};
  for(unsigned i = 0; i < 5; i++) CHECK(step_field_game(&game,idle));
  CHECK(b->prompt.step == PICK_TECHNIQUE);
  undo = game;
  CHECK(step_field_game(&undo,(FieldControls){.direction=FACE_NONE,.leave=true}));
  CHECK(undo.battle.prompt.step == PICK_FIGHTER && undo.battle.encounter.menu.step == CHOOSE_HERO);
  for(unsigned i = 0; i < 3; i++) {
    CHECK(step_field_game(&game,(FieldControls){.direction=FACE_DOWN}));
    CHECK(step_field_game(&game,idle) && fight->menu.cursor == i+1);
    CHECK(render_field_game(&game,portrait));
  }
  CHECK(step_field_game(&game,confirm) && fight->menu.step == CHOOSE_TARGET);
  for(unsigned i = 0; i < 16; i++) CHECK(step_field_game(&game,idle));
  CHECK(b->prompt.step == PICK_TARGET);
  /* Pick Goku's target, then confirm Piccolo, his card and target. */
  for(unsigned tick = 0; tick < 288 && b->prompt.step; tick++) {
    bool press = tick == 0 || tick == 96 || tick == 128 || tick == 160;
    CHECK(step_field_game(&game,press ? confirm : idle));
  }
  CHECK(!b->prompt.step);
  CHECK(b->last.move.id == 5);
  CHECK(b->beamFrames == KAMEHAMEHA_FRAMES && b->introFrames == 127);
  /* Rev 1 follow-up.inputs, move 5 selected at frame 4340. */
  static FieldGame playback;
  playback = game;
  for(unsigned frame = 4341; frame <= 4943; frame++) {
    CHECK(step_field_game(&playback,idle));
    SoundCue expected = CUE_SILENT;
    switch(frame) {
      case 4685: expected = CUE_BEAM_ORB; break;
      case 4751: case 4915: expected = CUE_STOP; break;
      case 4754: expected = CUE_BEAM_FLIGHT; break;
      case 4942: expected = CUE_BEAM_HIT; break;
    }
    CHECK(playback.soundCue == expected);
  }
  CHECK(!memcmp(&playback.battle.rng,&b->rng,sizeof b->rng));
  CHECK(b->beamFlightFrames == beam_flight_duration(&b->melee));
  CHECK(b->melee.hp == 80 && b->melee.ki == 12 && b->melee.power == 416);
  CHECK(b->melee.enemy == F_KAIWAREMAN && b->melee.enemyHp == 45 && b->melee.enemyMaxHp == 45);
  CHECK(b->melee.heroCard.attack == 8);
  CHECK(b->last.hit.defeated && b->melee.defeated && fight->phase == VICTORY);
  CHECK(fight->heroes[0].ki == 4);
  static const unsigned actors[] = {F_GOKU,F_GOKU57,F_GOKU58,F_GOKU59,F_GOKU60,F_GOKU};
  static FieldGame trial;
  /* Rev 1 frame 4340, move 5, actor 59. Changing the active school
   * as well as the actor selects the alternate face in all five cuts. */
  trial = game;
  trial.battle.attackPanel.actor = F_GOKU59;
  trial.battle.last.accuracy.attacker.school = 6;
  check_sequence(&trial,484,"d4a63d188eaff4c90359fa2f832c8b9e75793befb7bb0236fbf523785d038d9c");
  for(unsigned i = 0; i < 6; i++) {
    trial = game;
    trial.battle.attackPanel.actor = actors[i];
    if(i == 5) trial.battle.landingStage = NAMEK_SEA_STAGE;
    const char *expected = i == 5 ? "f3e369da252a90c73522bc2ef9b2c469fda5920f3547ddd32c829d2851b68b5c" :
                           i >= 3 ? "c210238aaeac1793939a87dc91a0a7f4b6639d315ecd8c0a3d2dfcaa1294e602" :
                                    "11b8f289cd72682816c1b2c48c18dabc093d2e5ec4b3de2bc27be418b2ef7848";
    check_sequence_input(&trial,484,i%2 ? 0 : 56,expected);
    CHECK(!trial.battle.introFrames && !trial.battle.beamFrames);
    CHECK(trial.battle.beamFlightFrames == beam_flight_duration(&b->melee));
    if(i < 4) {
      /* The capture forced the move with ordinary cards. The first two
       * runs leave the enemy alive. The menu attack already defeats it. */
      FieldBattle *shot = &trial.battle;
      shot->attackPanel.actor = F_GOKU;
      shot->melee.heroCard = (BattleCard){5,5,1};
      shot->melee.enemyCard = (BattleCard){1,2,4};
      if(!i) check_beam_defenses(&trial);
      if(i < 2) {
        shot->melee.defeated = false;
        shot->melee.damage = 37;
        shot->beamFlightFrames = beam_flight_duration(&shot->melee);
        CHECK(shot->beamFlightFrames == 475);
        if(i == 0)
          check_sequence_input(&trial,466,372,"6de61ffe0efa924af84c218f7af58709826bbd5f563123b2c66f737c57c7e7c0");
        else
          check_sequence(&trial,475,"c86538805b5ab86959af4544ad1f0af88a4740cf7341df1b39d77a503e95d6d2");
      } else if(i == 2) {
        check_sequence_presses(&trial,417,373,404,"48444617d812fd5b12d37e0544887dc189d0c491f1052bd231d0c14bdb7700ea");
        check_victory(&trial,false);
      } else {
        check_sequence(&trial,476,"d0a6a99493a5f701ea32ecca0cdfd01205c81b3bea7591db6e8fe6ca8ad0f761");
        CHECK(shot->beamFlightFrames && !shot->melee.dismissTick);
        CHECK(step_field_game(&trial,confirm) && shot->beamFlightFrames == 13);
        for(unsigned j = 0; j < 13; j++)
          CHECK(step_field_game(&trial,(FieldControls){.direction=FACE_NONE}));
      }
      CHECK(!shot->beamFlightFrames);
    }
    CHECK(!memcmp(&trial.battle.rng,&b->rng,sizeof b->rng));
    CHECK(!memcmp(&trial.battle.encounter,fight,sizeof *fight));
  }
  CHECK(step_field_game(&game,(FieldControls){.leave=true}));
  CHECK(!b->introFrames && !b->beamFrames && !b->beamFlightFrames && fight->heroes[0].ki == 4);
}

/* One uninterrupted run from frame 4340 through 4693. Confirm
 * during printing changes the duration without consuming a roll. */
/* The first 178 frames of each shot in the follow-up replay.
 * Keep the full timeline, including silence, so extra hits fail too. */
static void check_melee_sounds(const FieldGame *start) {
  static const unsigned actions[] = {0,1,3,4,5,7,8,13,14,15,19,20};
  static const unsigned grades[] = {0,2,4,5}; /* 5 denotes a miss */
  static FieldGame replay;
  uint8_t commands[12*4*2*178] = {0};
  unsigned count = 0;
  for(unsigned a = 0; a < 12; a++) {
    unsigned action = actions[a];
    for(unsigned g = 0; g < 4; g++) {
      for(unsigned enemy = 0; enemy < 2; enemy++) {
        replay = *start;
        FieldBattle *battle = &replay.battle;
        MeleeScene *scene = &battle->melee;
        battle->introFrames = 0;
        scene->enemyAttacks = enemy;
        scene->grounded = action == 15 || action == 20;
        scene->powerStrike = action >= 19;
        scene->grade = grades[g] == 5 ? 0 : grades[g];
        scene->move = melee_move(action,grades[g] != 5,scene->grade);
        battle->meleeFrames = melee_duration(scene);
        for(unsigned tick = 1; tick < 178 && battle->meleeFrames > 1; tick++) {
          CHECK(step_field_game(&replay,(FieldControls){.direction=FACE_NONE}));
          commands[count+tick] = replay.soundCue;
        }
        count += 178;
      }
    }
  }
  char digest[65];
  dbz_sha256(commands,count,digest);
  CHECK(!strcmp(digest,"f8b21f931725696d653abc601d42dfb14f108a8dde41f29ce9ddf2ed935b8205"));
}

/* Compare the pursuit through the last rush stop, then compare each
 * cliff dive separately from the first blank through the second crash. */
static void check_pursuit_sounds(const FieldGame *start) {
  static const unsigned actions[] = {2,6,9,10,11,12};
  static FieldGame replay;
  uint8_t commands[6*6*2*310] = {0};
  unsigned count = 0;
  for(unsigned a = 0; a < 6; a++) {
    unsigned action = actions[a];
    for(unsigned grade = 0; grade <= 5; grade++) {
      for(unsigned enemy = 0; enemy < 2; enemy++) {
        replay = *start;
        FieldBattle *battle = &replay.battle;
        MeleeScene *scene = &battle->melee;
        battle->introFrames = 0;
        scene->enemyAttacks = enemy;
        scene->grounded = !(action & 1) && action != 2;
        scene->grade = grade == 5 ? 0 : grade;
        scene->move = melee_move(action,grade != 5,scene->grade);
        battle->meleeFrames = melee_duration(scene);
        for(unsigned tick = 1; tick < 310 && battle->meleeFrames > 1; tick++) {
          CHECK(step_field_game(&replay,(FieldControls){.direction=FACE_NONE}));
          commands[count+tick] = replay.soundCue;
        }
        count += 310;
      }
    }
  }
  char digest[65];
  dbz_sha256(commands,count,digest);
  CHECK(!strcmp(digest,"904790e7d3df6b83a1288ba52a320344fa1367c88830ce5075b9322af9fa0ccb"));

  static const unsigned cliffs[] = {1,4,6,10,12};
  for(unsigned a = 0; a < 5; a++) {
    for(unsigned enemy = 0; enemy < 2; enemy++) {
      replay = *start;
      FieldBattle *b = &replay.battle;
      b->introFrames = 0;
      b->melee.move = melee_move(cliffs[a],true,4);
      b->allyTarget = b->melee.enemyAttacks = enemy;
      b->fallingFighter = enemy ? F_GOKU : F_KAIWAREMAN;
      b->meleeFrames = 1;
      b->impact = (ImpactScene){EARTH_CLIFF,STRAIGHT_DOWN};
      b->impactFrames = IMPACT_FRAMES;
      b->landingFrames = cliff_duration(b->fallingFighter,enemy);
      unsigned early = enemy && cliffs[a] >= 10;
      for(unsigned frame = 0; frame <= 175; frame++) {
        CHECK(step_field_game(&replay,(FieldControls){.direction=FACE_NONE}));
        CHECK(!!b->sceneLoadFrames == (frame < 27 || (frame >= 124 && frame < 155)));
        SoundCue expected = CUE_SILENT;
        if(frame == 27 || frame == 160-early) expected = CUE_STOP;
        if(frame == 28) expected = CUE_DIVE;
        if(frame == 80 || frame == 175-early) expected = CUE_CRASH;
        CHECK(replay.soundCue == expected);
      }
    }
  }
}

static void test_attack_transition(void) {
  static FieldGame game;
  CHECK(start_field_game(&game));
  FieldBattle *b = &game.battle;
  CHECK(load_chase_tiles(&game.pursuit.tiles) && load_landing_tiles(&b->landing));
  game.field.player.flying = true;
  b->encounter.phase = TAKING_TURNS;
  b->attackPanel = (AttackPanel){KI_RISE,F_GOKU,F_KAIWAREMAN,0,true,0,{0}};
  b->attackStart = game.tick;
  b->introFrames = attack_intro_duration(b->attackPanel);
  b->melee = (MeleeScene){.hero=F_GOKU,.enemy=F_KAIWAREMAN,.heroCard={5,5,1},
    .enemyCard={1,2,4},.hp=80,.ki=12,.power=416,.enemyHp=45,.enemyMaxHp=45,
    .move=DOWNWARD_STRIKE,.stage=EARTH_SEA_STAGE,.grade=4,.damage=37};
  b->meleeFrames = melee_duration(&b->melee);
  check_melee_sounds(&game);
  check_pursuit_sounds(&game);
  RandomStreams rolls = b->rng;
  check_sequence_input(&game,354,56,"13a534d4e03466ded23cec38b6b8683299f61d1edca3770b217f55add83567b0");
  CHECK(!b->introFrames && !b->meleeFrames && !memcmp(&rolls,&b->rng,sizeof rolls));
}

/* Goku and Kaiwareman, from the empty sky to the card transition.
 * Compare both speeds, both directions and both plain and boosted text. */
static void test_attack_intro(void) {
  static FieldScreen screen;
  static LandingTiles landing;
  static ChaseTiles coast;
  static uint8_t hashes[2625*64+1];
  TextFont font;
  CHECK(load_chase_tiles(&coast) && load_landing_tiles(&landing) && load_text_font(&font));
  for(unsigned ground = 0; ground < 2; ground++) {
    unsigned offset = 0;
    for(unsigned i = 0; i < 18; i++) {
      if(ground && i >= 8 && i < 12) continue;
      LandingStage stage = i < 8 ? (ground ? EARTH_PLAIN_STAGE : EARTH_SEA_STAGE) : i/2-3;
      bool enemy = i/2 == 1 || i/2 == 3;
      bool plain = i >= 2 && i < 8;
      AttackPanel panel = {plain ? 0 : KI_RISE,enemy ? F_KAIWAREMAN : F_GOKU,
                           enemy ? F_GOKU : F_KAIWAREMAN,0,!enemy,0,{0}};
      unsigned frames = attack_intro_duration(panel);
      CHECK(frames == (plain ? 144 : 155));
      for(unsigned tick = 0; tick < frames; tick++) {
        if(!(i%2) && tick == 56) {
          CHECK(accelerate_attack_panel(&panel,tick));
          frames = attack_intro_duration(panel);
          CHECK(frames == (plain ? 137 : 142));
        }
        CHECK(draw_attack_intro(screen,&coast,&landing,&font,stage,ground,panel,tick,
                                tick+ATTACK_WINDOW_CLEAR >= frames,0));
        dbz_sha256(&screen[0][0][0],sizeof screen,(char *)hashes+offset);
        offset += 64;
      }
    }
    char digest[65];
    dbz_sha256(hashes,offset,digest);
    CHECK(!strcmp(digest,ground ? "f0bc4dca64158676977dfa639d8b49be0af52742227851dfaf167e7b712ff2a8"
                                : "ada370285902cb86bbe4b5b234742d80553bfcc6392546577a4fdb3dd6a0af1c"));
  }
}

/* First hundred panel frames starting at 4340 of follow-up.inputs.
 * Compare two confirm timings, no input and an early held button. */
static void test_attack_text(void) {
  static const unsigned lines[] = {149,13,14,15,182,16,183};
  static uint8_t hashes[14*100*64+1];
  static FieldScreen screen;
  TextFont font;
  CHECK(load_text_font(&font));
  const char *expected[] = {
    "f7acdbf57d07d5168e33f3f78538d53b13ff88b8283b00d099525109b5584d92",
    "c0986eae3dee75f03e211ec733d711d33f62701417cadef1f6bc98c3e0b03307",
    "3249ae78f5abd6228d894451133fd8b5f384a9156f39cc3060258ae4e3d86379"
  };
  for(unsigned run = 0; run < 3; run++) {
    unsigned offset = 0;
    for(unsigned i = 0; i < 14; i++) {
      AttackPanel panel = {lines[i/2],F_GOKU,F_KAIWAREMAN,i/2 == 2 ? 2 : 3,true,0,{0}};
      unsigned press = run == 0 ? 56 : run == 1 ? (i == 4 ? 33 : 54) : 1;
      for(unsigned tick = 0; tick < 100; tick++) {
        if(!(i%2) && tick == press) accelerate_attack_panel(&panel,tick);
        CHECK(draw_attack_panel(screen,&font,panel,tick,false));
        dbz_sha256(&screen[168][0][0],72*sizeof screen[0],(char *)hashes+offset);
        offset += 64;
      }
    }
    char digest[65];
    dbz_sha256(hashes,offset,digest);
    CHECK(!strcmp(digest,expected[run]));
  }
}

/* Vary the style at the start of the follow-up in tests/follow-up.inputs.
 * Exercise both streak colors, the pulse and the final bank. */
static void test_follow_up_art(void) {
  static const unsigned samples[] = {1,8,32,60,72,81,85};
  static FieldScreen screen;
  uint8_t hashes[FLYER_COUNT*(sizeof samples/sizeof samples[0])*64+1];
  char digest[65];
  unsigned offset = 0;
  for(unsigned id = 0; id < FLYER_COUNT; id++)
    for(unsigned i = 0; i < sizeof samples/sizeof samples[0]; i++) {
      CHECK(render_follow_up(screen,(Flyer)id,samples[i]));
      dbz_sha256(&screen[0][0][0],sizeof screen,(char *)hashes+offset);
      offset += 64;
    }
  dbz_sha256(hashes,offset,digest);
  CHECK(!strcmp(digest,"d23084feac4353e27dc4ab399e28aa98fbdd90a02ffa2d7e490f9171c6cd144a"));
  CHECK(!render_follow_up(screen,FLYER_COUNT,0));
  CHECK(!render_follow_up(screen,FLY_GOKU,FOLLOW_UP_FRAMES));
}

/* Action zero, grade two, frames 4661–4686. Keep the target alive
 * and change the damage at $14CF before the message starts. */
static void test_damage_digits(void) {
  static const unsigned values[] = {4,37,543,1234};
  static FieldScreen screen;
  static TextFont font;
  uint8_t hashes[4*26*64+1];
  unsigned offset = 0;
  char digest[65];
  CHECK(load_text_font(&font));
  for(unsigned i = 0; i < 4; i++) {
    for(unsigned j = 0; j < 26; j++) {
      CHECK(damage_panel(screen,&font,F_KAIWAREMAN,values[i],106+j,32,true,false));
      dbz_sha256(&screen[168][0][0],72*sizeof screen[0],(char *)hashes+offset);
      offset += 64;
    }
  }
  dbz_sha256(hashes,offset,digest);
  CHECK(!strcmp(digest,"419a03cd556ca7e8110b0da1aa03f138e05e4d756185aa450d501c8a1a0afdd7"));
}

/* Replay the Earth water and cliff landings with a different target on each side.
 * Keep damage at 37 and replay the confirm pulses. */
static void test_falling_fighters(void) {
  static const unsigned samples[] = {1,2,5,6,16,17,24,25,120,145,184};
  static const unsigned crashSamples[] = {8,11,19,24,28,35,41,51,57,78,116,120};
  static uint8_t hashes[REV1_ENEMIES*(sizeof crashSamples/sizeof crashSamples[0])*64+1];
  static FieldScreen screen;
  static TextFont font;
  static ChaseTiles coast;
  static LandingTiles tiles;
  CHECK(load_text_font(&font) && load_chase_tiles(&coast) && load_landing_tiles(&tiles));
  unsigned offset, total;
  char digest[65];
  const char *expected[] = {
    "6f9fc1531c4aa0909622a2c207a43426daed34bfa645665d7584bfab714106c0",
    "c1917c07bf67405a786859a7b0a1fabb048822e7576c4a8dfcd58fbee3d0201e"
  };
  const char *kai[] = {
    "588b5a58ecf7cb79a8a389db0f045ccbc06eb3ccde0274fbbfb93f5f05cbc37a",
    "66e1a9d4b8e7dba416c8c6e8694ff9d74a637188a2a027f4aa7b8ced20f2d113"
  };
  for(unsigned scene = 0; scene < 4; scene++) {
    unsigned side = scene%2;
    bool allyTarget = side == 1;
    LandingStage stage = scene < 2 ? EARTH_SEA_STAGE : KAI_HOUSE_STAGE;
    offset = total = 0;
    for(unsigned id = 0; id < REV1_ENEMIES; id++) {
      unsigned frames = landing_duration(stage,id,allyTarget);
      if(!frames) continue;
      total += frames;
      CHECK(!draw_landing(screen,&coast,&tiles,&font,stage,id,allyTarget,37,frames));
      for(unsigned i = 0; i < sizeof samples/sizeof samples[0]; i++) {
        CHECK(draw_landing(screen,&coast,&tiles,&font,stage,id,allyTarget,37,samples[i]));
        dbz_sha256(&screen[0][0][0],sizeof screen,(char *)hashes+offset);
        offset += 64;
      }
    }
    CHECK(!landing_duration(stage,REV1_ENEMIES,allyTarget));
    static const unsigned totals[] = {17506,17400,17018,17036};
    CHECK(total == totals[scene]);
    dbz_sha256(hashes,offset,digest);
    CHECK(!strcmp(digest,scene < 2 ? expected[side] : kai[side]));
  }

  const char *crashes[] = {
    "ccffbc617febd9971d964428a847e9817e80d6bde25857501f9a02b4f3add3c6",
    "de603f77b899ba0e1429a424d5a0f3943032629d32690338e8523a9390fd5350"
  };
  CHECK(load_cliff_tiles(&tiles.cliff));
  for(unsigned side = 0; side < 2; side++) {
    bool allyTarget = side == 1;
    offset = total = 0;
    for(unsigned id = 0; id < REV1_ENEMIES; id++) {
      unsigned frames = cliff_duration(id,allyTarget);
      if(!frames) continue;
      total += frames;
      CHECK(!draw_cliff(screen,&coast,&tiles,&font,EARTH_PLAIN_STAGE,id,allyTarget,37,frames));
      for(unsigned i = 0; i < sizeof crashSamples/sizeof crashSamples[0]; i++) {
        CHECK(draw_cliff(screen,&coast,&tiles,&font,EARTH_PLAIN_STAGE,id,allyTarget,37,crashSamples[i]));
        dbz_sha256(&screen[0][0][0],sizeof screen,(char *)hashes+offset);
        offset += 64;
      }
    }
    CHECK(total == (allyTarget ? 17413 : 17381) && !cliff_duration(REV1_ENEMIES,allyTarget));
    dbz_sha256(hashes,offset,digest);
    CHECK(!strcmp(digest,crashes[side]));
  }
}

/* Reload frame 4340 and vary both cards and the two HP readings. The
 * panel is already populated by frame 4495, before damage is applied. */
static void test_melee_panel(void) {
  static FieldScreen screen;
  static ChaseTiles coast;
  TextFont font;
  CHECK(load_chase_tiles(&coast) && load_text_font(&font));
  uint8_t hashes[46*64+1];
  for(unsigned i = 0; i <= 45; i++) {
    MeleeScene scene = {
      .hero=F_GOKU, .enemy=F_KAIWAREMAN, .hp=i, .power=900000,
      .enemyHp=i, .enemyMaxHp=45,
      .heroCard={1+i%8,1+(2*i)%8,i%7},
      .enemyCard={1+(i+1)%8,1+(2*i+1)%8,(i+1)%7}
    };
    CHECK(draw_melee(screen,&coast,NULL,&font,&scene,13));
    dbz_sha256(&screen[168][0][0],72*sizeof screen[0],(char *)hashes+64*i);
  }
  char digest[65];
  dbz_sha256(hashes,46*64,digest);
  CHECK(!strcmp(digest,"0e677bd8a7d126fea9b362815306664096b1d82a1dbadb0eee2cd9fdec624b6d"));
}

static void test_impact_art(void) {
  /* Vary the stage and spin immediately before the impact in follow-up.inputs. */
  static const unsigned frames[] = {0,1,18,33,49,56,63,64,88,96};
  static FieldScreen screen;
  uint8_t hashes[3*IMPACT_VIEWS*(sizeof frames/sizeof frames[0])*64+1];
  unsigned offset = 0;
  for(unsigned motion = STRAIGHT_DOWN; motion <= SPIN_LEFT; motion++)
    for(unsigned view = 0; view < IMPACT_VIEWS; view++)
      for(unsigned i = 0; i < sizeof frames/sizeof frames[0]; i++) {
        CHECK(render_impact(screen,(ImpactScene){view,motion},frames[i]));
        dbz_sha256(&screen[0][0][0],sizeof screen,(char *)hashes+offset);
        offset += 64;
      }
  char digest[65];
  dbz_sha256(hashes,offset,digest);
  CHECK(!strcmp(digest,"2fde6e4a565c3f917201d85b4b045ae4d617074263a5e004f0ba65fd6c3dee9e"));
  CHECK(!render_impact(screen,(ImpactScene){IMPACT_VIEWS,SPIN_LEFT},0));
  CHECK(!render_impact(screen,(ImpactScene){EARTH_WATER,SPIN_LEFT},IMPACT_FRAMES));
  CHECK(impact_scene(NAMEK_FIELD,SEA_CELL,8,false).view == NAMEK_WATER);
  CHECK(impact_scene(EARTH_FIELD,LAND_CELL,15,false).view == EARTH_CLIFF);
  CHECK(impact_scene(NAMEK_FIELD,ROCK_CELL,20,false).view == NAMEK_CLIFF);
  CHECK(impact_scene(KAI_FIELD,LAND_CELL,3,false).view == KAI_PLANET);
  CHECK(impact_scene(NO_FIELD,SEA_CELL,3,false).view == IMPACT_VIEWS);
  CHECK(impact_scene(EARTH_FIELD,SEA_CELL,7,false).view == IMPACT_VIEWS);
}

static void test_namek_water(void) {
  static FieldGame game;
  static Battery battery;
  static const uint16_t highlights[] = {0x26e9,0x36ac,0x31e9,0x36ac};
  CHECK(start_field_game(&game));
  CHECK(load_saved_map(&game,(Arrival){11,{600,460},FACE_UP}));
  game.field.player.flying = true;
  game.field.player.stopped = true;
  for(unsigned tick = 1; tick <= 32; tick++) {
    CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE}));
    CHECK(game.objects.map == 11 && game.field.player.flying);
    CHECK(game.background.colors[4][12] == highlights[(tick+7)/8%4]);
    if(tick == 12) {
      CHECK(save_field(&game,&battery,1));
      CHECK(start_field_game(&game) && load_field(&game,&battery,1));
      CHECK(game.background.colors[4][12] == 0x31e9);
    }
  }
}

static void test_field_scenery(void) {
  static FieldGame game;
  static FieldScreen screen;
  static BattleImage expected;
  static const struct {
    unsigned map;
    bool flying;
    int script;
    BattleScene scene;
  } cases[] = {
    {0,false,-1,EARTH_GROUND}, {0,true,-1,EARTH_SKY},
    {7,false,-1,KAI_GROUND}, {9,false,-1,NAMEK_GROUND},
    {9,true,-1,NAMEK_SKY}, {2,false,-1,CAVE_GROUND},
    {0,false,4,NAMEK_GROUND}, {9,false,3,CAVE_GROUND}
  };
  for(unsigned i = 0; i < sizeof cases/sizeof cases[0]; i++) {
    CHECK(start_field_game(&game));
    game.objects.map = cases[i].map;
    game.field.player.flying = cases[i].flying;
    game.event.active = cases[i].script >= 0;
    if(game.event.active) game.event.cursor.variant = cases[i].script;
    CHECK(start_field_battle(&game,17));
    CHECK(load_battle_scene(&expected,cases[i].scene,cases[i].map));
    CHECK(!memcmp(&expected,&game.battle.backdrop,sizeof expected));
    CHECK(render_field_game(&game,screen));
    /* Formation shadows and command windows must not dirty the cached scene. */
    CHECK(!memcmp(&expected,&game.battle.backdrop,sizeof expected));
  }
}

static void test_field_battles(void) {
  CHECK(battle_flyer(F_GOKU59) == FLY_GOKU_SUPER);
  CHECK(battle_flyer(F_VEGETA75) == FLY_VEGETA_SUPER);
  CHECK(battle_flyer(F_FRIEZA4) == FLY_FRIEZA_FINAL);
  CHECK(battle_flyer(F_SAIBAMAN) == FLYER_COUNT && battle_flyer(REV1_ENEMIES) == FLYER_COUNT);
  unsigned checked = 0, impacts = 0, landings[2] = {0}, combinations = 0;
  static FieldGame game;
  static FieldScreen screen;
  CHECK(start_field_game(&game));
  FieldBattle *state = &game.battle;
  Encounter *fight = &state->encounter;

  /* Reconstructed independently from BG2 in victory.inputs frame 4080.
   * Hash the first 22 rows of tiles as little-endian RGB555 pixels. */
  static uint8_t pixels[176*256*2];
  for(unsigned y = 0; y < 176; y++)
    for(unsigned x = 0; x < 256; x++) {
      unsigned color = state->backdrop.color[y][x];
      pixels[2*(256*y+x)] = color;
      pixels[2*(256*y+x)+1] = color>>8;
    }
  char digest[65];
  dbz_sha256(pixels, sizeof pixels, digest);
  CHECK(!strcmp(digest, "ac1e75b1c69c94d5d7d1cd613b80690263078d8d06c028648f9831113fcfb1c2"));
  uint16_t tiles[6][4];
  CHECK(battle_card_tiles(tiles, state->party.hand.cards[0]));
  for(unsigned y = 0; y < 6; y++)
    for(unsigned x = 0; x < 4; x++) {
      pixels[8*y+2*x] = tiles[y][x];
      pixels[8*y+2*x+1] = tiles[y][x]>>8;
    }
  dbz_sha256(pixels, 48, digest);
  CHECK(!strcmp(digest, "797bafcaedb0edd0598aedf001e73cb811931df684138ceb041333131d1d3862"));
  CHECK(!battle_card_tiles(tiles, (BattleCard){0}));

  FieldControls confirm = {.direction=FACE_NONE,.interact=true};
  for(unsigned tick = 0; tick < 194; tick++) {
    CHECK(fight->phase == NO_BATTLE);
    CHECK(step_field_game(&game, (FieldControls){.direction=tick >= 72 ? FACE_UP : FACE_NONE,
                                                .toggleFlight=tick == 0}));
  }
  CHECK(fight->phase == ENTER_COMMANDS && fight->group == 0);
  CHECK(game.field.player.position.y == 2444 && fight->enemies.slots[0].hp == 45);
  CHECK(state->arrival.active && render_field_game(&game, screen));
  CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE,.leave=true}));
  CHECK(!state->arrival.active && fight->menu.step == CHOOSE_HERO);
  CHECK(render_field_game(&game, screen));
  /* Frame 4692 has a level-one flying Goku, rank five and an odd spin roll. */
  BattleSurface surface = battle_surface(&game.terrain.map,game.field.player.position);
  WorldPoint ocean = game.field.player.position;
  CHECK(surface == SEA_CELL);
  unsigned strike = basic_action(EARTH_FIELD,surface,1,5,true,0);
  CHECK(strike == 3);
  CHECK(melee_move(strike,true,0) == GUARDED_STRIKE);
  CHECK(melee_move(strike,true,1) == GUARDED_STRIKE);
  CHECK(melee_move(strike,true,2) == RECOVERING_FALL);
  CHECK(melee_move(strike,true,3) == SHORT_FALL);
  CHECK(melee_move(strike,true,4) == DOWNWARD_STRIKE);
  for(unsigned action = 14; action <= 15; action++) {
    CHECK(melee_move(action,true,0) == GUARDED_KICK);
    CHECK(melee_move(action,true,1) == GUARDED_KICK);
  }
  CHECK(melee_move(16,false,0) == MELEE_MOVES);
  CHECK(melee_move(16,true,4) == MELEE_MOVES);
  for(unsigned action = 0; action < 16; action++) {
    CHECK(melee_is_dodge(melee_move(action,false,4)));
    for(unsigned grade = 0; grade <= 4; grade++) {
      MeleeMove move = melee_move(action,true,grade);
      CHECK(melee_is_guard(move) == (grade < 2));
      CHECK(move != MELEE_MOVES && !melee_is_dodge(move));
      if(grade < 4) CHECK(!melee_has_landing(move));
    }
  }
  static const struct { unsigned action; MeleeMove move; } sharedHits[] = {
    {0,AIR_COMBO}, {2,AIR_CHASE}, {5,CLIMBING_STRIKE}, {7,RISING_KICK}, {9,AIR_CHARGE},
    {11,AIR_DOUBLE_STRIKE}, {14,FLYING_KICK}, {15,FLYING_KICK},
    {19,FLYING_KICK}, {20,FLYING_KICK}
  };
  for(unsigned i = 0; i < sizeof sharedHits/sizeof sharedHits[0]; i++) {
    unsigned action = sharedHits[i].action;
    CHECK(melee_move(action,true,3) == sharedHits[i].move);
    CHECK(melee_move(action,true,4) == sharedHits[i].move);
    CHECK(melee_move(action,true,2) == sharedHits[i].move);
    CHECK(!melee_has_landing(sharedHits[i].move));
  }
  state->impact = impact_scene(EARTH_FIELD,surface,strike,true);
  state->impactFrames = IMPACT_FRAMES;
  /* Action 3. Frames 4482–4693 on the attack, 4481–4694 on defense.
   * Each row follows the LandingStage order up to the King Kai scene. */
  static const char *const meleeDigests[] = {
    "43e2fad43add8b5d42e7f1b97d7eb34a1fbc2f62ddfbe8e384b39913deeaf91c",
    "77740968739231de75af247748e1e7d5c88222d9733465e488edc07344d1b6f0",
    "def8570ed64eb162e3d239222dfffd4b6d653b238aa5ae00c904d670c4718fc9",
    "ef3478950592a097443531e242e0b1ddc8b530410442b3ec42aa9525266880e6",
    "1f4a1d81bc38b8b4381d1977ffb0d9d42eb57bdea8b2858939d21eb47f90c17e",
    "a6bb108902bba24b219e3fbf40a96164d84e495f9c3b212ac7ea44231b87395e",
    "1cb55677a66500eff60c482faf8cf85513e9adfc8d827a3312cb2d26f210ae56",
    "18e5c041b2fd4d7588297ed27123dcd9c553b3dff67e583901808da0566e0ff7",
    "7f20adf19e5564e108d96ed8fe2b9a2f6d4300ff10ec9648a4155a060ccad313",
    "42f50e86bd494ac0316857e1431260d6e85511e99be630e156ace90ec06b3192",
    "c97cca9a6d56906c1d218f233e80f50fb0ca65d4b6d059d1350e11d60375b62a",
    "7a4dac2ee77dd22cb5643771b81659ba641ede12c5e65a63f776cfc7dcd54e46",
  };
  CHECK(load_chase_tiles(&game.pursuit.tiles) && load_landing_tiles(&state->landing));
  state->melee = (MeleeScene){.hero=F_GOKU,.enemy=F_KAIWAREMAN,.heroCard={5,5,1},
    .enemyCard={1,2,4},.hp=80,.ki=12,.power=416,.enemyHp=45,.enemyMaxHp=45};
  static const char *const launchDigests[] = {
    "8aab6208f3c0c97dd4d93b0802b1d60685bf0d8aca7494be93c272bf53440ee7",
    "b336d6345e9bfcede1c8d88fb22d7463a0399d5d6cde1ad321ce3e8c2e973ed7",
    "3a772cf27fbff1fd5e3f4f83f157e4a5d282c6c92aa8cc93a7d383817e552568",
    "bc9505877542a79b685c5bf1d08d75508b88f77cbebe632245890e07f4aa68af",
    "de897178a8f3ce8779cbfd723f07e7fc7116a59467f3275446f9202562fbdd04",
    "740f1f5ecf2de378de12da6790c02ac32c988a1014eb55d2ccee849a25321cf7",
    "58574274f9f6babe56ddc45e9401ad9aa2fbf4e2a2f83ce840eaddad99018bf1",
    "1b25f554787ad63f51a52100bfd399878573ed6734a67ee8469ebb38538e93d6",
    "aef5569302d1f43feb590204f6a8098dad02d79c3ed5a2ab46f58d2b8bcad5a7",
    "64ec09ad4f599414554dbb66f867a9b047e29275dab4f11abe1f00c9b49dcde5",
    "4d56257e8c5a9a6ed1b6b841dd79308fac94f64cb4baf2c49b88df4e17f34a17",
    "e41fab059d46a4fed2f0984b7a4928129df60158c71e494342a9ab6052fe4c19",
    "0cf62437cbfb2b90488836c413ef31bd90c564f6f7bc88a4166266b022aebe74",
    "e69fc0075165edd6aab41b7d2288a2b8db99c722e17401738e1d24ba1bf38ed0",
  };
  static const char *const kickDigests[] = {
    "a91b3a142543b5233a8e5e3cebc45596878b9700bfddc3d479722be021a72e07",
    "9cfe52ea4d74ce265d07e8f8aa3b56b7251d33518fe2ec69dae1e34380d47f93",
    "b4e49120b6fba5533117290155142e5dd825712541042217aaaf3916cca94424",
    "9cfe52ea4d74ce265d07e8f8aa3b56b7251d33518fe2ec69dae1e34380d47f93",
    "4b58e6fca88374c2795cb4d82d581591351405d25c22d2596b67c46884bf5d01",
    "72fab37b243292f97bf47039b0734034565932ea88259f0b81831c1bde371193",
    "029f2dd1ef9e79909e5b13b9b7c7e504b20884f6d697814738e500c5d8cfc4bf",
    "72fab37b243292f97bf47039b0734034565932ea88259f0b81831c1bde371193",
  };
  static const char *const descendingDigests[] = {
    "9318682712db9df9e3b3cf89b56bac5da4b34fe7f1ac5316e5649c4d113a275c",
    "abe20caa857f8f82d165d445a94d4cbd20ab86b477b6572b8620fe57d153ed23",
    "5af454047247bc1ffdcb7eb1d5dd39d7c41c089d39e2b0cb5717317d06d7b7a2",
    "1dfac10d947febfdcc498c53668929bdbe9f000562293b69b6bfde8c35196de4",
    "7c6805818b14090a0f57c582dca2cbf2be7f09530882fcef96368906fd4d7c73",
    "5e197fa83fd99c935c8ac7965bc0637458865e6acdb941138ee81f5d9f3fc76b",
    "4344e799b604c63e034c0634360f51b3d8fbb80fe247078e166763f5da10cc32",
    "520ad0df7e1885c3b6b9a442614a758edc1532b8ed14fcb3677fd322854c13a9",
  };
  static const char *const chaseDigests[] = {
    "8ca995c2a929b0e3e81ff8567372cfc41a31ee6edc869b52d16b93bf738e7983",
    "c432db3dd5db6a790c8b9136ce01a7a08a1cbed57a9ec52190cb0b0973afc1f0",
    "cc0089f713b9d9e51759e630c6c7e15fe7622bc8602fa71dff2c41b060458e65",
    "c432db3dd5db6a790c8b9136ce01a7a08a1cbed57a9ec52190cb0b0973afc1f0",
    "27e273367c8c843cb86568ce9a9c7d8e27afea1a196fac0fdcb08b4a1de5d9b1",
    "26005af2d0ec5d329ad694f5be0e21a2bba41bc5f00d76b3a3856c11dd2e8211",
    "b254c07e4af5079645f108a6a1209f7e11888120a833642a9e8a1df74a2a44e3",
    "26005af2d0ec5d329ad694f5be0e21a2bba41bc5f00d76b3a3856c11dd2e8211",
  };
  static const char *const chargeDigests[] = {
    "77390ce0fb00ac1ebff507ab572d15dac1b1cb2255f37eeed4a86efaa021994d",
    "6c3032200b511a23df1841a72477275cbda4b56c7ba033cec56b8c169fa8607c",
    "025042d915a6f39cc677c9b3ae8a664708ba76170b92c91d3aeb7c208ee7bf40",
    "6c3032200b511a23df1841a72477275cbda4b56c7ba033cec56b8c169fa8607c",
    "97005254a59f4089e9cc5533c96d90eef291c638aab13029a2004f00f9574b41",
    "b7e4402cd3e6dc355bea7bcb9e09ff82fb300575501c2e108a5deb7eca46e9db",
    "eda0b7fa52985aa85909fae0c4427309ba6c1ea6da258795ced5f064d83a86cb",
    "b7e4402cd3e6dc355bea7bcb9e09ff82fb300575501c2e108a5deb7eca46e9db",
  };
  static const char *const dropDigests[] = {
    "7d0add99a190d7d8767c46c1717342cdff61f57d0a9b74709a05f305419e4759",
    "8dd2b9ccd6af4ec7848a2be683742739cc9aef152bba2c55ec4fd8d28a1f2e6b",
    "a022a70904841d2ae7bc6f6211ddb0b353b589ab595d8809b3a5b70bc2d3a672",
    "aebc63f2c25cfef7dfb2babc2889597c3e367125c5e631efe8a2e9ab5e382a13",
    "3a1502c6da302398687a2d425302e9837f407ee48a07a58e637bdc79021f8797",
    "f77a5eb333aec22324b42051bfd0019e1189e5a9829993814d2fb0fc92bcbd84",
    "b6f936ebb3932f8a53282bc41640075d91d2e1d218a36888aa56630297b1ab92",
    "73fe1045c69c72befa1f3d65601930b800d6cdde6a142324ab65a031056e0909",
  };
  static const char *const flyingDigests[] = {
    "f704db397adb778054ad3f7be461d99d9474e477dd275893779d1de45fe307e0",
    "c0978f461eeca4d18a20ca44292f1f5234abaf345575f1efc78cd2543be5db81",
    "21ce808266ef33a529852d857bc8e1ff58053d814eb74e0953b2a937150fb142",
    "b8ee4883af00e8b62b117f1e5e564806ece826a66f1dea9905dc807dd18212c1",
    "e47fa48b984f6a3c74953a27797081bcf7b8f4e62bb397448ea2e19ffd48fe2e",
    "eb8e6b6625231d49b2c600e6b7f78332dc5b934be761a4e8e8f8f69a28b2d6ee",
    "8e0caebc6775df0518d4ed21aeaa5e93e707caf39ce955ccb07d55cdd54b4b64",
    "100705e293b86eae1c2b02ed102cb244e19eece9b99fccfd65f863c0eebe1eb8",
  };
  static const char *const doubleDigests[] = {
    "e3cbc68361f8df4ede4894bba5c8c2150c55935242a8bec594f208e9ec0f809e",
    "d64929bfa9aace301d3ecfb887409453732d3888412f88f6fffea7d3152a7529",
    "ea03445c5ddbe4c9f6b2bca7a0599eecf2924d6981774e66c64064ab73c39aef",
    "d64929bfa9aace301d3ecfb887409453732d3888412f88f6fffea7d3152a7529",
    "3a350983abd4ace57cdac58e96b700c0e8d59c3688041df913e01d0722eaa1ff",
    "e597b449c7b45843388fa7a6b59605ce68fbace3ae58beb05b13367c13c62ab7",
    "e02f0a2d54ec749d87a1702abf2a54a07c9a75bb5ff8745b778d0b5a01414785",
    "e597b449c7b45843388fa7a6b59605ce68fbace3ae58beb05b13367c13c62ab7",
  };
  static const char *const groundKick[] = {
    "32ab526841c43c8cb376b8bfc284c30f97ba9b954d4cd77502afded31f443fb7",
    "38f76a5652da66d1f50fe20a2cb32fc484731730edf3a3a3807e1718e9d1f9f8",
    "71090ed9d0cf324c479edf745e202ce86ff8da1e828999c26bbb2786e1ebc926",
    "6d57d53d5d2f366dc3ad1c04fc9a7a5d1fa088635957cd28bf7fc787a5359e5b",
    "429c4f30f4de7ff94a1c9dac99c4c8d20525945b3c55d6713bc177bdb71d66eb",
    "d736e5dd788e200cbfa18447af9c67cecdb6cd00f9be135c95ba35fd46b638e8",
    "0dbedea07cc9233d1abdcd11f2a213eaaa43b07282d6624fbe79e41bf35e6756",
    "c87c8f71d3af79f5f3f10cbe375ede8201e012845cde992a5fddf3310aee3887",
  };
  static const char *const groundChase[] = {
    "3dcd7f9ac8f34c322702b2ed6a6181c1ef7244b2b55eef6b98b3aabdda492958",
    "185a3b01ce1de8c998fc9fd8df4424c26eec5cd9511724eff6fdf0961987b372",
    "5b58d7066a3077dba4927f26eacb1fbab20f8df3e02e7e7e5643eb4a8f443a52",
    "34ea383d8fc85a5d4b905ba92e6af6147ad6b1595ce2e6f34d8edd58b4e27920",
    "fb3f10463ad89ba9a0e23031549496bd761fd924effd74c59dc8315dc9763a0d",
    "8569e6276331b4073edc7b1992da91b570a7a4184fe8418820128b398b279c5c",
    "80cf4970665846413e2cefec51136692e3ae4d5ae1afc4afd2de1672933c616b",
    "3f2662a59c71ed78af1dcb0ea93b22ca62d9aa811adf8f2cc319b18e19da3796",
  };
  static const char *const groundCharge[] = {
    "44257095aa0e55eafe014386d0a665d17efd0b53dcd33aca6f32aad28782d6b9",
    "ba0f72d310b888117b1c80161aebe5225d956ec24be93b60ebca8e2a29dc898b",
    "85601c900ef2da421f6026bc3b519462ee62b4a41cd5c361895627e58a6ee8a2",
    "493a5c4177d90e8291a78bc1eba16f868a239d2773922f60e74889e5f76c5824",
    "643bec193a0f38a10c0e15958a72b15ddf47442d4849a00cdf52f075a78711db",
    "8175786fd0bdfb6e108f9630b615b70e8de2b02384a84c076fe04e4f3d7d8b7a",
    "ebb2444d69a0ecf9139d5c151e570a7e907805250b4c99298c6269607dbdb51a",
    "e91ff1ad3ef470d7482da95e42a61e852012fe351935992beae1e17289ece89f",
  };
  static const char *const groundDouble[] = {
    "6babddcb21cae04a5ec5de4e69dfc605eccfd2e15ca1ae9bb0063ec251988c42",
    "0a47a2d7bed2cf2c0c1235650f9da5817c41bf9d4d0f99b2879975e49652c8a3",
    "5279125eec31dc0201247d40d2afdc87f02b3137364727854138848fc11d6f56",
    "f2b21ddf25b0c754cf5ec3d5440b2d2496bac903f68e27c1d9f1bbdf7f3385f0",
    "9b11404f948bb27003d46d1d72d8b9545e98831effe063eb5cd0bce241811593",
    "1874f051d65704652aafd1192fba3d1a1f4156e1edc13a1f049ac51e31741188",
    "9c8810db7f0bf291ec92c68659c75eff12c795f9134ee249fe3c3ab882e22872",
    "fcf4bbfc15d5b0bedd2ecac0b0b99394e768119024a54bd709eea8f1a1c5d680",
  };
  static const char *const lightClimbDigests[] = {
    "9455b720aa8bb78906b2c1bc8f0f7d48ab402524bb42d0baabe81f25647559a6",
    "9ec2a4ce66de44425af25cb8d53f3cc0ecdd472fa691555bd57153419b64a1bd",
    "e3e4aaac05f20c8e9a44ac2386f03cee65fb40f011bb04e37f51a94db4839fdd",
    "5998b471d12ac1487070ada62fd78259a76d8b2903acd1e41bdeb74d52e6d1d9",
    "f63b4f7c0fd41ae5e25ba1740d435e48b7cc33f9bcf93e75e4d3111b2da0646b",
    "9967ee9f54f6a62c15eee5c889441f591c525873310d28325897613386cf63db",
    "aa192fa739a9eafb0ba915dcd9a6a2d82b906caa8bb07d8ff2e1cf4c07b2abe1",
    "6a9a8afbb9fa5b0233fa3a47c844f52c7f8703030648e2fea5c1b78d76764147",
    "7679534f7d6401ac4707a835bb407ffc1404680103ca0de1bb3398ae24c221af",
    "46e3e9e9fd44b7574112d15bd3cb2dc156e161f7bf808d6266e7c42548fb4d40",
  };
  static const char *const climbingDigests[] = {
    "28d266ce6cb4b892cb186b65a4d9cd9ce874d1ac42a88ff85acd110498acd19c",
    "689a0b59f5fde95ad214302cd44b9965314a3ba13fb261bc83445828890b3dc8",
    "ea0b446000027935def01a87e4e799c6d983ae69fa812ac28da7f7f97e53f9b4",
    "bcf47b5926f2ebb8cd4f1721672455cef5d8e396bb2f78ec9b4c60d214c92ab7",
    "f63b4f7c0fd41ae5e25ba1740d435e48b7cc33f9bcf93e75e4d3111b2da0646b",
    "9967ee9f54f6a62c15eee5c889441f591c525873310d28325897613386cf63db",
    "aa192fa739a9eafb0ba915dcd9a6a2d82b906caa8bb07d8ff2e1cf4c07b2abe1",
    "6a9a8afbb9fa5b0233fa3a47c844f52c7f8703030648e2fea5c1b78d76764147",
    "7679534f7d6401ac4707a835bb407ffc1404680103ca0de1bb3398ae24c221af",
    "b86080e312224058b44f279b1824f2af507e57504dbcaf88aca16042003ceffe",
  };
  static const char *const airComboDigests[] = {
    "0a40b6c37eaf1c408b2fad82627a16f3e94ff56bff55ea15111d69d960cb7491",
    "61f027fa08f3dae1cf4f385809bead1c36df4172bca999552d39e870ee45e727",
    "ad4909b5094e73c62e109c05e408d5dc2888480ecba36df7cf58f23ef1011623",
    "6afe1e1159d9acec556ce857a543736fe2ed8ab10d06dd12b5da6759d3f04bea",
    "7226315d43d69253aa4a540e38f1d7e10b3d27cba4efec7d3b73a47fa220d8d8",
    "6afe1e1159d9acec556ce857a543736fe2ed8ab10d06dd12b5da6759d3f04bea",
    "a44bb5396f395d3d070ddba47a23f7c96b5b9f5f001805aa47b200b77d3b4498",
    "f9455ec8ad98dfe352f16773410a339cf861ddc887f94428ffb72cd92cf40f97",
    "c9156f6efe3cfdce8092ec4081c30e193b038b6a738db42204a23ed9223266fb",
    "1f5be207f972c28a6383707443939b2a48727f55b96922b4f9ce5062b1a21bd0",
    "35ba0bd2b95876fb96e3ac575be3486caca68ca8da7c400c2b1b2ecf5475d8ee",
    "1f5be207f972c28a6383707443939b2a48727f55b96922b4f9ce5062b1a21bd0",
  };
  static const char *const airKickDigests[] = {
    "cc6e69a620a9bbf805dde58d638cdb2e681ed00f2146cf76f2f7ad2b802c5d13",
    "894bc4e35139aa7b39a929903d61cd5eccdf5e415941fcf26df6531e508997a1",
    "bcfe07350c5c9b46b2d3a3e8fbe49ee648d0b5e255ae9025ec7a2b2aff3a4013",
    "7aa58d288c59db9d1873cc67b6591e2a25b400c91c8716f55dfb9b2d20423cdd",
    "bd5cf72f16150514e113cc29e451bba6ee491d0ffb54af4be3b55977edf8c22e",
    "7aa58d288c59db9d1873cc67b6591e2a25b400c91c8716f55dfb9b2d20423cdd",
    "3419964db2d67c37aec6d198dd82447c896dd9c134c1cc9cb584a3a09b54f11e",
    "dd2045db6834738cf7d1ee1d4d44cce583cfd4c5aa3644fdcaa30b06db52e412",
    "0f460e42c445b722ca0b5f0d78d026ccfcad29551b6e08a6258565c413b7e1d4",
    "852bf069eb355f1b939edda2cfe89188abd6a5a90922f967bdf4f021577b065d",
    "ed5428c45eaee10b52036e130257243d5a2100784b9f19c76e4ceeefe8856e92",
    "852bf069eb355f1b939edda2cfe89188abd6a5a90922f967bdf4f021577b065d",
  };
  static const char *const dodgeDigests[] = {
    "e4ca2a0b394afcaa43f8b6a3f006e8f050b3d39eee5ae1ff337533a5758c1e39",
    "819cedaac5cd49925d51bc2c948cad56e01c80eca753c05ba97a2f52890999bc",
    "335be1c1b30d31529e50a5098a6a7e261e752db55875d8e52f6a46b049c76a84",
    "4edf3e3078a3d550d553c0c6ebf240771a020816dbe8b07b0c0d42ed29f9ee03",
    "335be1c1b30d31529e50a5098a6a7e261e752db55875d8e52f6a46b049c76a84",
    "4edf3e3078a3d550d553c0c6ebf240771a020816dbe8b07b0c0d42ed29f9ee03",
    "59b48eec53711d3019201630b1255b8384a8ab774056e5526f65472a6e873a3f",
    "03264b6acb961b170a094d280e3e228167b7fc411fb0300950d6c01e220272b4",
    "6bc61784218128c150fef8d18b93f1c39d7d97a8d3e8c28251a7cd88ee40e20c",
    "eeb93b361be74fe41b50a1bb4df2c4d307036fc7890ce3fb278ae77bfec001e8",
    "6bc61784218128c150fef8d18b93f1c39d7d97a8d3e8c28251a7cd88ee40e20c",
    "eeb93b361be74fe41b50a1bb4df2c4d307036fc7890ce3fb278ae77bfec001e8",
  };
  static const char *const groundDodgeDigests[] = {
    "d8c3245ea10768d5ebb74a92a63c916a6e10de0f02d45b76b1ffda0b4f30f471",
    "c9b2fad1035934865facffdd3e1edd4729f41041e5a7892697e6a6e19ef67bb0",
    "cd7b7e83dcb4923b5ffb7b0ed7d6272ab3d5bb658b00352aca3f7cabd4391b74",
    "6338c0fcbbeed3cc0510de994bd33d15c329a994262ad22028bbd9416125b93e",
    "da6f88ec1b5141b627f6cab24a4e14b7c3e48cc126ededf5f5408d1714a010ad",
    "f32c1d2fec98693bc681630bd2b638dd96a30d1187406e311c12a5a70c76f323",
    "2cabe7539b4fe3cf76856eb0608bc38803e4cfeaff4bd754186b640f92b0c73f",
    "3ba53eff0a7dea2ccac3c0bbd54eaa4b621c950c0dcf20b2fcb486076afc2787",
    "3aefbfd3c7635cca3c26911506fd4d0579ac999ebaf50e9e7b1feed21abb92d3",
    "19ae98df3baa3105a84928f3f46b1f2bd46d5e79ec3c7a05af1332f028696de2",
  };
  static const char *const riseDodgeDigests[] = {
    "895a02471f0bfb68c971d4d30577d219f5119e4af107fe6252a11c85033c2793",
    "a9f6e68c6f5ba96a44ecbfbd5025f4a16035872248b13a95750ef337d591c2d5",
    "80b50f846c5e87bfe3a708f18c9208deb670443e187e0a37795f2d8b7b60aa19",
    "912b65aea7d7c197699344c21db0ce81940e8ea0401b2dbfca39773374f2b85d",
    "6b7c85071d4fdcfdfb56efeca22ab928de145405b41356bf7e0c3e8939c8d989",
    "061ebb444c264c7c368fa31171a29c2e6a317ebec862a9a2e8f713db9359d490",
    "b38630b4c7edbdcdb31609aa913a800e71de7d5cb2feca9263ca97bae997f9b9",
    "c09803033b5e115da42467e75406f2fcd401120049935f9647fc8293fe03af7e",
    "e3042a8c5aad5753dd2adae59969a4b9c65ab16e0af7450873fb0826908b32f0",
    "207196a4374ffe3da6d783786fc63edcb5603df4ef3421c09c609592b6b4ef1c",
  };
  static const char *const launchDodgeDigests[] = {
    "d8c3245ea10768d5ebb74a92a63c916a6e10de0f02d45b76b1ffda0b4f30f471",
    "c9b2fad1035934865facffdd3e1edd4729f41041e5a7892697e6a6e19ef67bb0",
    "cd7b7e83dcb4923b5ffb7b0ed7d6272ab3d5bb658b00352aca3f7cabd4391b74",
    "6338c0fcbbeed3cc0510de994bd33d15c329a994262ad22028bbd9416125b93e",
    "5c063547a0e3f2877aa57d786699835cf8ff0cb2cb35824813d3a521678e278b",
    "f32c1d2fec98693bc681630bd2b638dd96a30d1187406e311c12a5a70c76f323",
    "2cabe7539b4fe3cf76856eb0608bc38803e4cfeaff4bd754186b640f92b0c73f",
    "3ba53eff0a7dea2ccac3c0bbd54eaa4b621c950c0dcf20b2fcb486076afc2787",
    "3aefbfd3c7635cca3c26911506fd4d0579ac999ebaf50e9e7b1feed21abb92d3",
    "19ae98df3baa3105a84928f3f46b1f2bd46d5e79ec3c7a05af1332f028696de2",
  };
  static const char *const dropDodgeDigests[] = {
    "f8852687ff0aa5d891b8b511690a089b08f38642ae5091af50bd66f2fd649688",
    "382a1ceccc7f78d89b7b9aba0d63e400100b1fa66a1ccb16031082a31e66672c",
    "62ad26d91aafccedc9eda99c60591571f2a18b33a3dbeb07ee9558c16482dda3",
    "382a1ceccc7f78d89b7b9aba0d63e400100b1fa66a1ccb16031082a31e66672c",
    "1b1c60747cb05a57d5d825a8e84549205d2d51c49a068160adf72bb3bd3bb376",
    "ebb7b19db4a924910206831e37f6a7a470956b52c8a1c974c713e46c63943be2",
    "64605103b99fea81f1578076b8fd3c8fb4674cefac81cfcdb792856feacfe09a",
    "ebb7b19db4a924910206831e37f6a7a470956b52c8a1c974c713e46c63943be2",
  };
  static const char *const airKickDodgeDigests[] = {
    "84ae3876d01bdfe631920a496c4d566ec44beb1baf2270d276f35cb65e27320e",
    "4139b05761e52abcf4cc9edd1f6e92036fcfcb20dc564412f8731c4f61bbfe2c",
    "2e8a44009076535ad12d15152344e9af17a0abc2f454aa3b52c248bc4c31e74b",
    "f7971bd37b372b45420f9db1487f5c3bac4651cb4370715dc7157470366256cd",
    "2e8a44009076535ad12d15152344e9af17a0abc2f454aa3b52c248bc4c31e74b",
    "f7971bd37b372b45420f9db1487f5c3bac4651cb4370715dc7157470366256cd",
    "a20d50b552b63ad95610ef5ab915c3479cc34f7b5a6f1ffd1a56e2a6a859f9fb",
    "3c4309b4a171105918d7b198651b754dc9c72e5330b0e5dbb1c5bad905799b34",
    "9f3e431e3e971f343728ea4489c4ad4fa52fc42cb25235ef61716b29f4f36361",
    "7cd3eec2182a3807f97a5797b19c1394504a3edc68030ae7692acca425d3c8a9",
    "9f3e431e3e971f343728ea4489c4ad4fa52fc42cb25235ef61716b29f4f36361",
    "7cd3eec2182a3807f97a5797b19c1394504a3edc68030ae7692acca425d3c8a9",
  };
  static const char *const groundKickDodgeDigests[] = {
    "002740fde95d1c5d1427b9ade99d189ce07ccb979fe6051ee978a244d92f7105",
    "82b0fed6020ed0f34ef51d0ec2e3aa5ae469cc7fa7a4cb5d4c36c2340c5006dc",
    "dc8a860dccfbbae6a438ae8c36c97d4394f3bf91b59699d111a4e9e64eda1dc1",
    "091b6a6ae2432a93d0aaa04be0a6b7d87cc2d0e70523f03e86c0e18ce1290591",
    "5ee5ba25c11bb4f19b7dc565d00e3ac35decc303212ad4720ee0020a1a1588fd",
    "bbcac70c789fe987508c013019ef8d4877ae51c1ff153772dfec235f6def69cd",
    "a8f9626857c7563a1cc43a15601355f763c0b01ae918b370a0794bca2d4a97cd",
    "64cb29e34e096fcd0a4c03c653270488e374ad4b46b848c6d42c674a8ca62485",
  };
  static const char *const airChaseMiss[] = {
    "0c46cad04094d36eddc7b48620d03385fee0c1e98ef389a39a16ef583bd91992",
    "0445539844d92637cd2fd363ba5bbc2612b1c7f9f210788ddb0ea0666e1af558",
    "4db8c2634954fae2743cb2d67a4c61c9f06aeb8603a6566e0ae597e7eb3ac842",
    "93904b25fd10aa8e686b43f7184e7b58a57b63250a06b5a9b9ada4fa78760232",
    "2f8fa8142fba1d396bec71125d8aa5e43ab69000f614c935b047e5b29c24d6a9",
    "93904b25fd10aa8e686b43f7184e7b58a57b63250a06b5a9b9ada4fa78760232",
    "37932a2ab88da2ceb57e86a89427ec144a96c6ce3622544870edbbf976a1bd17",
    "997e3b977798cf29586d63f87c6d4d9bbd361b603572e66ea109a207f42e4fc7",
    "c5e8784f198565f04b0157f472495eda45ab041f970b968073bcfd92a65166bb",
    "a1a59c3b1fd086439dc6933c91dc80eeac866e07d82bd789494538f0726b066f",
    "a6e2a12c58d49b367dc3098c378a654b131f6c4ef8600112fc8d1cf130bda260",
    "a1a59c3b1fd086439dc6933c91dc80eeac866e07d82bd789494538f0726b066f",
  };
  static const char *const groundChaseMiss[] = {
    "6e8a4eef9e64fccdfb36974af51253d46bca5d741677d1f221a0877917aea1ee",
    "4bfbff7dbc2b2fa52b12e606599ee2e362e40e0bf58896134dc75520d32897a0",
    "e1ec4f1501306aa603d8efd11bec23e41de3f17e030eb9d823edb390bbc3c51f",
    "6a9ed130011f9e6ae7af1c868c6689a3a4fe72227c5349cc55969b22dd5112b8",
    "ccfc805cb5db93e88f45f119ad273ec58cc42915954bc52e514bc19f104c4e3c",
    "cdf273e9c265ca633ec0b7702a413d26da7c2d06fe6c61d358fe388aa83d5bb5",
    "2c60f7321785761b8ecb3c502218a1cc5f17856bbad98f3f0292a70f13a789d4",
    "72d9dd93c1e08063e950c6e2d9b249147eb6b0a5518758874b3ebde445f07562",
  };
  static const char *const airChargeMiss[] = {
    "4d2c62f1a62a95520976efe22666a04988b6d2c88f3f14d0f3304c87145ce689",
    "2454d040a6150b5fd44dc26aa926720a969d9d3b47cb78d0f6d22b64b9425964",
    "6053709be1c90394734cfc539d91853ea379b67ddf265aa907d202223b9b2766",
    "cb7c1573ee2396a4e5b426980e4173adf83c6a325b9c591bf1daa0e721e20f80",
    "4283e26230d86e62cb0a2ca17ec7249a9489c9a0f6aa64b87e6431608fd64456",
    "cb7c1573ee2396a4e5b426980e4173adf83c6a325b9c591bf1daa0e721e20f80",
    "c997d4297bb7f03ade9e8a052432ddf0cde62fe90dd56b9d9f490511383742b2",
    "486232a987b2dac1d3501423c5af3035e5465f08ec215d96447e8df9940c61ae",
    "5fc13b66d44d81e6f70d6b157928d7f5f5cdf0238b1e09d486234f61daff44e2",
    "4d72973e2923d95f4d7d95cc9b4e202d43dd622d5b7ef38168baebafe1a6fdd7",
    "64ba4433b579c940224a79e598be168e3d698b488e8c1bdb9e7edade080f2398",
    "4d72973e2923d95f4d7d95cc9b4e202d43dd622d5b7ef38168baebafe1a6fdd7",
  };
  static const char *const groundChargeMiss[] = {
    "744afbb8686562e97c079b5e79edfe872f84f4eeeaf53a844a8434c1baa709d4",
    "a49ed341416fc10b0a5c8710a1b31bffc20e9552caca9346bb61e77b93645cc2",
    "174203bfb06ed33abd7bb559dc9fd7f290e4e7f5e884709225f6bae811a2e1be",
    "6930335de03331d2e2e3ec13ab437e1757a14cd4220625f937f53ef0f6c9aeee",
    "d18cd9c4a4bbc8e013a21d725e414b8a9635bce3449d1e4dcf3de3a286e6dbbc",
    "a4e116b5cbc42d51bbf0bc310391fe25c6f8c52639202e5d23bf85d79b687571",
    "3ac15cbc413637e1f3fbd11a5003e129a2543a03282bb499e906e92cfdff1f6f",
    "49e6a7530d021dfdecb78cd0ad76b7c76c90d349a415607cd97e2145b8ace373",
  };
  static const char *const airDoubleMiss[] = {
    "6753abdfbfca8240db5b09b53487abbc89a6f97d0d51aca5642de647ad6c25c5",
    "67a9d357b051791f545a9b665ab67c3308ae5afa45d639b556bdd628a6a664d7",
    "bca07f0fc752582ed6aef26640cc1221e833dee1f75a6f01cf996e05943cc604",
    "8aa723491b3b7df87681ace88fc53fd4b28ba431915a39a69d9fb3a2e1ecd94b",
    "08c78f3731171f164d0716ce7a5bfa6c8b058c03b8e8cbfa19e7ac9c75cffb98",
    "8aa723491b3b7df87681ace88fc53fd4b28ba431915a39a69d9fb3a2e1ecd94b",
    "c81010351b1a87c10aae90afe46eaa5925c882e3e7016f48c7a4f95b23d1a81f",
    "ea30a5948cd69473cfd27a2185636ea9d256355f4e3ca835ceae6514c296f1cf",
    "fc5ac8cbb26defe37ef3515a5f1029bfb92924aea4b434fe98015c02a60f4f5b",
    "1a3135b435e574b9f39f55cc0bb4d311c1a502331ffbcca66e2e2dbef526ed3f",
    "bdae683b9c22d57fe7583edc9f49678aa46b6ce52783a7c777a12ed9b5c65579",
    "1a3135b435e574b9f39f55cc0bb4d311c1a502331ffbcca66e2e2dbef526ed3f",
  };
  static const char *const groundDoubleMiss[] = {
    "ffc367cd441b2a4686d1289d60ec1134c3133d332ef43d7bb9b6d34cb3c94cc1",
    "efc13226b7739139fa9c57ea4cb3a293f9fdca72fa393ec77a51569cf01a0279",
    "c65b5053e2d19cd6827cd87445553bfba82013a101d54dab2f59cd04d93ffc8b",
    "a1834dc9ce66fc3960a873d3ec80842383d62157669c53c9ad49786bd6655e92",
    "5b0706537af749981e782b03d3ae55cb762b8349476da064fb7d2644c03159de",
    "a993be1c834724d132315c6213a6f2777d9ade2795ea8ba1eeefa87143647272",
    "9afa54b770f505eb2583d9bc2349f1a8e94d518fd84eb292cb1840f64074deae",
    "3c1836e331bf341736931002ec9aeb7b8c0ce1423252597b4673a13da3cc6ef7",
  };
  static const char *const airKickGuard[] = {
    "03e03461517886296ef0a9af5865fcb7695db7fc34e1db198028d00c4d201ef0",
    "b61aea41e18343a634719a287d0a148f54c380daf9d2d8d950bae975ef50dbdd",
    "d82a43e19d06be691bf6d7d97cce9477f8d456901e048d2531b66f4d1bc186b3",
    "75c4f3d642eccecdc5f0cd90cdeadf65be3a5f019b763a519a5406622bd51c89",
    "d82a43e19d06be691bf6d7d97cce9477f8d456901e048d2531b66f4d1bc186b3",
    "75c4f3d642eccecdc5f0cd90cdeadf65be3a5f019b763a519a5406622bd51c89",
    "0e6b42e2e9f28e03f7d369c456bed49f91e8e7ef4a12793bf86e76b4798aeed7",
    "e470a90f1ffc717c3234267a286d605db0a80ef2734706a2ab3e936490c3b367",
    "1dc899417687cdb401c0839e45a388bc5ec5f210aad488a28711426707e1516f",
    "80699e25cb0146d856d952b8326ff3bd306837a4db1cbb85f2c0aa7332d8ae58",
    "1dc899417687cdb401c0839e45a388bc5ec5f210aad488a28711426707e1516f",
    "80699e25cb0146d856d952b8326ff3bd306837a4db1cbb85f2c0aa7332d8ae58",
  };
  static const char *const groundKickGuard[] = {
    "de67a68a5f8e36e6296d730b72edb5eae90bac915566df4d3bbeda864ab8131a",
    "39d5d980ec43c759c2e580cf6e7cb8e60c13d77c590054c8e85efc031c6c3e36",
    "43d35d9138046c9d5d1e070c1b18937d52527831299f0881899cce00e5571e5b",
    "d090a84fb8b835955ff463e8b772ff0503b9a424f0d12423f7c69fdb463edadc",
    "d1dd5ac5e86f09c64ab2fd702aa6654e7bdcd6de95ae35211e259049202afc86",
    "076eb39851187115a157e7e78df6b72d4dafdee9085a963cb0df3d6e34e4136d",
    "121e363694a5569052e8bb7353a51da5f0fd04213486e912e0c43579c9448d91",
    "f44a773795c21400a19cb06c0443ed7177cef35f3bd25b01ead9b283a366cf58",
  };
  static const char *const guardedDigests[] = {
    "9da46a42a039a30ffd7e5889dab0f5eb216068f5fe0d4b72ac786a4c2d3fad37",
    "c035e193dc953f76bc974f9dabce7277069e7357533a4c15f5981456a908425a",
    "7d34ae83fef06e927b70f2246353ea660bf783d183d4eecaac14340805dbd79b",
    "dc96a37377e2116966c2d6e310b49f0ab302d90c6d2598fba230d00d5b97bbec",
    "7d34ae83fef06e927b70f2246353ea660bf783d183d4eecaac14340805dbd79b",
    "dc96a37377e2116966c2d6e310b49f0ab302d90c6d2598fba230d00d5b97bbec",
    "38b735aa85dd2f89b02fdf19aaa5500557db50b130e6067bba70f1de078c27df",
    "8dfd8a99d30f1e72ed8520103c4740493df01af678165e2621ea7a4153d7fd9b",
    "3a6f64bf837e34c2225fd9a4dbb53677ff465ea15af3c4c3321675f8bb2b4839",
    "f36474a2dd63ffdfab440cecb9b052facad0f947e91eb9f803533586ed91fdd7",
    "3a6f64bf837e34c2225fd9a4dbb53677ff465ea15af3c4c3321675f8bb2b4839",
    "f36474a2dd63ffdfab440cecb9b052facad0f947e91eb9f803533586ed91fdd7",
  };
  static const char *const recoveryDigests[] = {
    "02f81490400c6969496a2effe23fb99e394f32f2b184a3524036c130f6f3e75f",
    "4789058edf0e3da191b93253f6704c7ab648d9df517f50f18217f7863a2a27b6",
    "da734db2ab93a274ba7b6198042ecf5b46abf2032ad33ecf7a1ed572e5d13c48",
    "6bad99ede4db9298dd5067fd0a180b701580ea62cefda91bd0afd8abd44271e6",
    "d414a27a23f069e36e5a4310a7f966ae4efa585d44470180f3a7b94e1acfb1fb",
    "d70af3d51428d7cd40c7f4262628b4b13fbd84a9855f9bc60d95670f7d560df6",
    "6499fc977355f1f0cd995fd7879bd704a3082dd3a2bde6cb279704e973b4a889",
    "e7bb56561b584395165cd6e5698572fc922c0d4f6a26680496ea438c3a43f7b6",
    "4519355bba9711f6194dcfe3c8c2a66938b17eb66d4faa69d160513872a38ecc",
    "fcdb9643dbd1008404189028e2822383a19d63726f7e1edbe3e2a8b557c84c6f",
    "dbce7593a76a6affa0442c8c8a2daee4185585c7d455e2d2d73dc0c3af6837f0",
    "0909e1cb1758f40f51cc5bfffc8a3f26f803f2c37208eeb9b76f85ce3a272077",
  };
  static const char *const shortFallDigests[] = {
    "28abc38c22bcf7005f781df9a98b3c4b976b79655c21168fc18d0f010de5e1e2",
    "1663ab18afd7dfe1045b7b3464f85f4a32ed0534948169f2d7ae989673c71d54",
    "6eec893b61ffdd19f1e84be9614fa73c5f30aefabdb7cfb81081b4249c61d91e",
    "950759d5a6538f6cc562819ea91e7a6c0b601c8dae961500e55c33494567db8a",
    "5dd219cddd74336556a68e9d40c4a3038eacd7845a533b85ec0eb67aa56aa911",
    "4a9e83ec15971f62cfa961423915d09beb7dd4e9c2632e0857cf3c28b6f48353",
    "c5d4703375dfcb5a118691726022640d8171a8d79773d230739d83bd3786de48",
    "bc31cf00e15cd960e6ca5af7f68713d89e2b45fdd36d9149d0307da064c1f754",
    "d4278e3e324cf38959cbd55228f378071d6acfe506a3924893a6b1d880ccd36d",
    "39143af674472abfd0fe4102b348c1ccf763e061427b57fb6bf2682a52ff5dc1",
    "a71c29d334ff02c37a6ab2f5415c1e0e16957a9ad9f194281af4e06ca06c3d45",
    "e5cf16d76487cc2ca8c5af86da5366d3a8d957bb97d9db422a3083d393e1677e",
  };
  static const char *const recoverCombo[] = {
    "b4901c04604af26464970170db2d08eb8e92d780be8a02ee06f013baa0678713",
    "00213d542c4aed8ab30ab203bfdefc88a7d9b30630a7d1faa04fe67acc299356",
    "10c577004e5560b838b3811b439c3c5ad38ce40e078081d1cd942e6262bb42fa",
    "ef216214b69ad52b20d3d090cbbbf33e9d489b7ea50048feb5b4786bbc2605f1",
    "4fc7fbd7f8c7501a943235e9bf60f5e5922dfaf9fdd4da139432e686905f1e6f",
    "ef216214b69ad52b20d3d090cbbbf33e9d489b7ea50048feb5b4786bbc2605f1",
    "acf178201b54d1e6ef1e8670e218010d9f2cdd66d92fd6dcd619fe473de863d1",
    "4498369007dcf61d7ff4d4789fd3c67cbcaea2ab1e1c147baa9807744584660a",
    "1b8e9f4b71a99826db14c7c9348d85e9a553ffcf3da0d21e4041c1cea79a449b",
    "05868cd1416d6f006a01a265a598bc41ba3a6e7ccd607db7bcf06c1599194cb3",
    "7ac00f229d992a6ee25b8d46cbdf65c0584c1de2ba40abbaf5127382a872a306",
    "05868cd1416d6f006a01a265a598bc41ba3a6e7ccd607db7bcf06c1599194cb3",
  };
  static const char *const recoverClimb[] = {
    "f98caf10979a7332403bf15774495a205b710466dc655e8953e41a259b081e2c",
    "0b31ddf66f712afdb1b786d1ca262d48b2afe9efa14ebf93c0d0fb769230f144",
    "3e2908dc134e68b14a3d3cb5d4747f940ceeabcca3e8f643999c1d4cc26ff2cc",
    "ed15fd7ffd1ccd9943a9f8ceed1961525a3f181749559f895a0601ddde963bbd",
    "fe6ab989adb453882ff2a97c5407e3ffc3de3bb18eff986bae28c18308ba7298",
    "70a5a4efee6b15a06505c8112ef83080ed3b859af63ef4bff3605e8af9817dae",
    "14c7ad0b875d0201d912ac5de58b2a8d3b5d4e9c48b57743208da96711854eff",
    "e3942aad592e09bbef07ea63c76a97ce368b10367ad9745234ac1571b35ba675",
    "6d735ac1a55f66636180cf0963747e52ac521e297f5d4982c62065e27577e3dd",
    "e30519f91064839f113d8460aaf8c11402fbffe55aedb8a836452458a80287aa",
  };
  static const char *const recoverRise[] = {
    "5fc9c3cedfb686a8df97fa1f26d14bf190621ef4c04c2b6d22323ecef8c173a7",
    "0b359a968695f0cac12a3eee0be4f76d25e845f1fb9ff17fef358708d0ce9fd7",
    "76730aafb1b68c2df84c7379ec589524c6edd239327e0bef20602969df418395",
    "ba4445f461aa616d77fa73e7d89ce4350d21cb999c4a2153770b317f35f6ae83",
    "4b5f5987551d87c7d7970d705e8a3df531dffb6448f8ffc1cd792b84fb13766c",
    "100e60a1ade6fb6424748cfca6c910a1ab629a535cbe0cdba8d5a211530a0eaa",
    "9c8df0fbb924fff3e724208345885c732f343f7be9be43f5d4316c1c9d95e3bb",
    "39f0a404238ffdf9c9f70d7002648585d69c98e7e70ff15baf37a331db7126a1",
    "ef3f56bce22315320248f1c930b8caee260987b2227432093c76083261e45c01",
    "79077dff2eabd978e391b27bc9b785ecb26fa17be03b5387f5d6ee921d746bc5",
  };
  static const char *const recoverAirKick[] = {
    "877228d89b9aade946aaea4e2190ddce8a41a8db0fe80d8567af1f1369c6ceab",
    "fb72be4a54b7f0e15a3265af20bd2ebd2985620e7a2a6831a2c462c98b07f52e",
    "a822cc65b6732c0597e76971695ea3fe3ba2e67b1349768b9da4e8ec27fd660b",
    "6f013891416137f73a42728497417f5cd0c44bbef72325c72f868aaab2055849",
    "50886dc68dd9913f833c0df06e9f6b22d5952044daa386f72b073e1f69e9f3d6",
    "6f013891416137f73a42728497417f5cd0c44bbef72325c72f868aaab2055849",
    "698649be71604b9f4a4fa88c8b6354fd4936cdfa0415830418a0d39441c1377e",
    "9bbd9336100d0af30ba05751c2671bb0e3cffdd8d0ee175c02948302a69c4ab2",
    "6b32a462e36cd9911cff3b1399267d177fadbb01874c02bc6ca9d26e739d7ebc",
    "4c566023335f2cedbd0f9ec4a5aa13dd28d3a8412edf5293aa98b04868c47c91",
    "ae1a30debe602681f1123faf98d2ea48327e80b00282801a8a97a0f26afb468e",
    "4c566023335f2cedbd0f9ec4a5aa13dd28d3a8412edf5293aa98b04868c47c91",
  };
  static const char *const recoverGroundKick[] = {
    "555a4dfd0e152d8f1f2560b66e217844e7a5c618886adf8abb768b74d6a9ab31",
    "f778331851135b1a56ac4a6756632d4f73c3e05366e5a55342f646c7daf7ab38",
    "7aeea1e2daeb6257bde71058089f396451d0a9e3f4671e77318f6fec5842b478",
    "d945b97b323877536fa05ab35e8fed0531d85a74412a1266e4942b17d60c22b9",
    "e0de1c08167f7b7b428f4d109eb52cf9d82c6ce3607dd0506d402477537028aa",
    "cf51fa690606317d1384e655399971d23655292c896e82fc40ec6f6ce8caff9b",
    "6e34d6355d54fe6f6585e76625134475849cb39530ff9c633d2e11a2fda56642",
    "f8610e2d5536c690d0015f9a5eff67ae0d5b1489b3a9893e5ca5683a607c9d49",
  };
  static const char *const lightChase[] = {
    "033a0c2fd300f9779c0a9e971f42bafa091fbc18bbce841b78e04e351ec9ab9f",
    "23a871eb95983da4b6d59b49454696a8ce87fd109aa62de75fee243ae90ef48d",
    "4f858e37f81d8813225868e6fa2f70c585356484c4a35bff5561b1eef1ce7915",
    "e8d0bf64a3dd8f42ba6113c37310e375f587b109e62d91a3281f7689c7df7522",
    "422e73496821dd51fd54910c99e8d686e13f86d31a97623694eea3caa2771300",
    "e8d0bf64a3dd8f42ba6113c37310e375f587b109e62d91a3281f7689c7df7522",
    "84f5444b64a6f8b46f5cb6a945141e67ac0369aa130ea71bcb63275016e3f73f",
    "4a537c04b3de67abab59c09862aceaaebbc0a18667a56bd901e72c9cdae16044",
    "8e6caf377c658cb1be498d71c51bfada3172a6a154a2e5e44cd01704338db4fb",
    "036d8b76d3f081e0fc21e4bf3302fb751930014809597ece9c99429ab1d4cea1",
    "46e77a553eabf332fbe44632a0731c27da7c3384ede94ea55f647b35b2e4e181",
    "036d8b76d3f081e0fc21e4bf3302fb751930014809597ece9c99429ab1d4cea1",
  };
  static const char *const lightCharge[] = {
    "def611124c304dc79546d7fc2f8cfa0c483bb6508f6b69a299ca40a9f8d7b117",
    "24e3682e178dc1fb07a81b551ed2916222654f36ee70bd74941d0f35561989dd",
    "719d265bc520a794bd8f9ba6dc8a67ee8c27f626e092613ccfd08e24ebb88b4e",
    "6cd6414e48c2fc590e3204ca5acb5a33206d6731915e88bba4b64940138c20fd",
    "46c481273b8bc5aab5b4d6719d823fbbaedf264ff20946c637528a745b7c8abd",
    "6cd6414e48c2fc590e3204ca5acb5a33206d6731915e88bba4b64940138c20fd",
    "3d733cdfc223bc44055952f13c0543a37944c240d935414c163d09c4b2d7a7d7",
    "6372671b45eab669368f8a04e2497fba66f8499c9c48f52d2f7a022bf667b4fd",
    "c6a5de6beef403fb292f7a6645039f27d6447ac6fbf372e2859e03d632371a0e",
    "6f002eab20f8c0d80813c871ebd66ad15bc24deb26594c84626d81d4789bd725",
    "28ad27abd7aa5089cdfd8d2041d6bd0ec329c953048aa8465af257c39b6ceb29",
    "6f002eab20f8c0d80813c871ebd66ad15bc24deb26594c84626d81d4789bd725",
  };
  static const char *const lightDouble[] = {
    "14db38e685f0d27a44bbc0a808784cc264bb7cec6439bafc7b8eca092d4aa44d",
    "d3a4cc450b207bc2d3cea9f7c565bdbcbba0a389f22708013fcf4973376c0f27",
    "97871cba3d725479f136d3a77b094290b72913c09058486a6b634c3c255fe672",
    "e6eab5e2897c743b23407185adec83155bfb3e99dd568239266075eb29b41d45",
    "d07863383a21cad9a92cf76b5b5a881a988b59d1c788a49a81bd985f65a13694",
    "e6eab5e2897c743b23407185adec83155bfb3e99dd568239266075eb29b41d45",
    "c408b35a1fc9a2894a20dcf0d85fc62e2a6345191094536e3edd714a71498c91",
    "c9954d5560d0047a29f26cdd8da55c3d5e767593dd37c301034af3fd88de8e12",
    "cf820fdab1bde772d64a5001248314dae56c37fad2a56ce505dd9e4b30762bfc",
    "9d564bfb0bb99be3138c72a774d144b36b5fc66d1c0b97fb584855614bc983ca",
    "cecdfcdb766b3e02acfb7a29ec7aafd8c3d2da6cfb254e5fb84a97372b28b9ec",
    "9d564bfb0bb99be3138c72a774d144b36b5fc66d1c0b97fb584855614bc983ca",
  };
  static const char *const airChaseDigests[] = {
    "0e5e744034bf989b9876964affc60fd8d7fc46a717764eb47b0004da73ab1e2c",
    "8195ab73573af649e9036c1e8a8035d8dca2ebef567446b8f97671831ad738e7",
    "09ac923d15960fc594f8ea120ac99272ee8d9d7d34666f785e522243a449ea29",
    "6217617d57cfbef3e86ec2e3447c29dd83e168bcc53aeaaf78a9ed2e8b123add",
    "ad93f7742766a17a40db2073ffbc92d53d87849482f3b1533c812124042eb3de",
    "6217617d57cfbef3e86ec2e3447c29dd83e168bcc53aeaaf78a9ed2e8b123add",
    "b7da9c6ba0679135ff7e5dfc7b0188385622b592186f4a1191d48bc7fe8552ca",
    "8da2d12c09caa3f08535ccc816a0b135ed2a96226bfe2b0a67a00ae3d1fc2140",
    "a8968bc6a51f00ad2d379d3af5de87ddeeb1d68cb77dde247a84b47f409f1d65",
    "fdb56a6bd980c31ebad21b6f18d51a41b60d14fbf00cfd24db4183a1adab2f2a",
    "39991ecffd0e74d4fa274cee4f11d038e6a3e38efa669135930d874810bf910b",
    "fdb56a6bd980c31ebad21b6f18d51a41b60d14fbf00cfd24db4183a1adab2f2a",
  };
  static const char *const airChargeDigests[] = {
    "a819e09b904aaac39d6f06b85fa2e71596cb6d9f4ed9b61420ffb28f00ead0bb",
    "9545ac2c7f1164c304a16785d83a4abd91b214a7c50e7f21ea5ba0580ade5540",
    "85a2dfeb00397f628b7ef781531fa9077c2d6cf5e8bcc81761da54dee360f082",
    "df8cfeb8d31b955607cf49c5ce378867b868146e797126c285e768dd21d97e6a",
    "a61f35e3ff9968212c7302311eeb8643782c096bf83c39c1b01fdb0b95285b31",
    "df8cfeb8d31b955607cf49c5ce378867b868146e797126c285e768dd21d97e6a",
    "0c19b1f6f4743273a8129f54eeac2c9271c6eab0ef7943c0d37c27223500079d",
    "6750b12792d1e13a313c178ffa0194abb680666caa66bdd1708831d505f16305",
    "ab2cc72bc38e81cce0efae276e774ae06c11c7e827a7be28098eb3bb374bbaa4",
    "777796cf869eefda3e820793e3649a1e0302b9b1e1329e955097ba75c58a5da5",
    "5fdfafd345b0c6bbfa6f628aa670a850fb1da8c6ae51fbc663f1b8f6717f72b4",
    "777796cf869eefda3e820793e3649a1e0302b9b1e1329e955097ba75c58a5da5",
  };
  static const char *const airDoubleDigests[] = {
    "fabcd9aa0e717f2488105c31f7e3ed6e7593ad947f1815206f1c6bec3323dc81",
    "ab1104a69569242a18cdff5163a7ba4e349c2d939b8afd9ed1967a6185cc5fc9",
    "ab37eae8c2fe7af8de8afe29eb8998f536b3031ea89a686fad7b685a1972217c",
    "727f77b8a48ad1023607b762ddc00c343cf72da3b8ec19e01f9f7908dad2eed5",
    "fd88cb0d80d5863b8ff3311f8c5eb582f07578f53494aaef42e26bc1f2748303",
    "727f77b8a48ad1023607b762ddc00c343cf72da3b8ec19e01f9f7908dad2eed5",
    "eb265d3821f92a0722c614b6f7e633c4f567b78032edc9d6afd6aff972a0d52f",
    "4a8783888a2eb847c9f262b829d7265eb598cb0df4fe50fcddc2808073786126",
    "4420d2b12b3856617db03cb0b744e6349ead15935ee40342647d67238e8edfc6",
    "a585564be6d65808346ec592b9707ebf7d12a5caca73ddb2880bcb964c5eaef9",
    "f7b360f755d3101635dd742bae01b93a1b340cf4c97b516a44518d6470384cbc",
    "a585564be6d65808346ec592b9707ebf7d12a5caca73ddb2880bcb964c5eaef9",
  };
  static const char *const risingDigests[] = {
    "785ee230c0c157344daf14ffe0fd9f36fcacf154730708770de9ada90605c04b",
    "603459319ae5c52e8384f293868fcc9c828aab0754d443bf9fd94843777dcd61",
    "1551bf7fa533e644451c4105683c52593764690a65e8edd62e044a707ee5694e",
    "99206432e2a8327a3bedba44e35b0592c628078468e72e4e3fcf9f35c4cf95d1",
    "5345af7301c57bca9f70956af986de70ce70435c79325ff855c6327a5919a0bc",
    "bcb1d5fef9a57b96f72662e49f6d59192cb97fe1542268bdea5c67be2a5ab2b8",
    "268e3ab6a126e1dbf072499a84b6b02efdb1ef9da68088be61e9a41de90df2a4",
    "e06678f6a7d9ff55ce7c6dbce2aa0e2b139278d583bb9f9f74c6efeec94425ac",
    "0c97eab441c2555edbca7adea1b0c7fb0c922c43326202bf991b93dada019774",
    "4bf5a67c0a4b92ed105e997ceab7d861e53979dc717af2dd396fbceeceb33ce4",
  };
  static const char *const groundLaunch[] = {
    "8e1a9ae07d5f3597504295325e47ee29e03a4c943e740d6e5fe7ff4029b35853",
    "d26e67c5ec897ded5167b2ee0ca900b9467b0fb269536d4f47b7e8980b7ed8ea",
    "88973f110e917e72c4c13bbcce569910c68797be84ea552b4d5139e406de2b01",
    "e13ba9244fed55d4a3194c164761298d7e9b87502e85c1ed0e12f3533ce264b0",
    "8aa65418fccf6b4563afcb3098a26cd6f8ecb8bbea5915bc49d5faa595c17285",
    "30600fa7f9c8784d14f796873352ad144e1e8cf448b9d1a352ee38e38f62643a",
    "49dec24564a65146513cc81db146d1a2cb7f0e72ea7980012271b3b7f25c577c",
    "09a49d742c3d0e65a88911376e422f7dae94affcce4f5b435b5e5e44e7d95cf6",
    "292ecefbf8d91e8d36f337547d72480ea1aa4c78ba44ab5f59f48f2bc72c388a",
    "59e10ce4d8bfe0c0c53f8be276802051c9b8bdd9d65570e0d7f2b19bcd20a771",
  };
  static const LandingStage landStages[] = {
    EARTH_PLAIN_STAGE, NAMEK_SHORE_STAGE, NAMEK_HILL_STAGE, NAMEK_ROCK_STAGE, KAI_HOUSE_STAGE
  };
  static const struct {
    MeleeMove move;
    unsigned duration[2], stages;
    const char *const *digests;
    bool grounded;
  } moves[] = {
    {DOWNWARD_STRIKE,{212,214},KAI_HOUSE_STAGE,meleeDigests,false},
    {SKY_LAUNCH,{402,402},LANDING_STAGES,launchDigests,false},
    {SIDE_KICK,{156,156},4,kickDigests,false},
    {DESCENDING_STRIKE,{158,158},4,descendingDigests,false},
    {CHASE_STRIKE,{331,332},4,chaseDigests,false},
    {BODY_CHARGE,{271,272},4,chargeDigests,false},
    {DROP_STRIKE,{322,325},4,dropDigests,false},
    {FLYING_KICK,{180,180},4,flyingDigests,true},
    {DOUBLE_STRIKE,{341,341},4,doubleDigests,false},
    {AIR_COMBO,{278,278},6,airComboDigests,false},
    {CLIMBING_STRIKE,{280,280},5,climbingDigests,true},
    {FLYING_KICK,{180,180},6,airKickDigests,false},
    {UPWARD_DODGE,{178,178},6,dodgeDigests,false},
    {UPWARD_DODGE,{207,207},5,groundDodgeDigests,true},
    {RISING_KICK_DODGE,{207,207},5,riseDodgeDigests,true},
    {LAUNCH_DODGE,{207,207},5,launchDodgeDigests,true},
    {DROP_DODGE,{178,178},4,dropDodgeDigests,false},
    {FLYING_KICK_DODGE,{179,180},6,airKickDodgeDigests,false},
    {FLYING_KICK_DODGE,{208,209},4,groundKickDodgeDigests,true},
    {CHASE_DODGE,{454,454},6,airChaseMiss,false},
    {CHASE_DODGE,{472,472},4,groundChaseMiss,true},
    {CHARGE_DODGE,{367,367},6,airChargeMiss,false},
    {CHARGE_DODGE,{396,396},4,groundChargeMiss,true},
    {DOUBLE_DODGE,{455,455},6,airDoubleMiss,false},
    {DOUBLE_DODGE,{472,472},4,groundDoubleMiss,true},
    {GUARDED_STRIKE,{264,264},6,guardedDigests,false},
    {GUARDED_KICK,{120,120},6,airKickGuard,false},
    {GUARDED_KICK,{120,120},4,groundKickGuard,true},
    {RECOVERING_FALL,{336,336},6,recoveryDigests,false},
    {SHORT_FALL,{346,346},6,shortFallDigests,false},
    {AIR_CHASE,{460,460},6,airChaseDigests,false},
    {AIR_CHARGE,{376,376},6,airChargeDigests,false},
    {AIR_DOUBLE_STRIKE,{444,444},6,airDoubleDigests,false},
    {RISING_KICK,{340,340},5,risingDigests,true},
    {SKY_LAUNCH,{431,431},5,groundLaunch,true},
    {SIDE_KICK,{156,156},4,groundKick,true},
    {CHASE_STRIKE,{331,332},4,groundChase,true},
    {BODY_CHARGE,{271,272},4,groundCharge,true},
    {DOUBLE_STRIKE,{341,341},4,groundDouble,true}
  };
  state->melee.damage = 37;
  RandomStreams beforeMelee = state->rng;
  /* The descending combo and drop start in flight. The other attacks
   * start on land. Only the launch also occurs on King Kai’s planet. */
  static const struct {
    unsigned action, grade, frames;
    const char *digests[10];
  } landHits[] = {
    {6,2,438,{
      "b571e7342d4c7b99423419f5bcc6f980372f3c6af6e0a10d1257450e16185965",
      "9c4c0404649cfe2904972794bc5f7bcf195f452e12717cca86960c2ceecb36af",
      "695ff9c64799d18ccc2756e029bcec0197ee09b7fc5c2f40b02010af57c9263e",
      "08f381c1537dcfae02cdae0d1f1b761ef3c6ea2b36cdc94af592cfc9e9b20d57",
      "aee3edfa14f87ec1b6b4df1781df4f0f5354e4217b161117835f4ea514f58c8f",
      "337670596ead4a80f203a27ed7a3944aabbd6ab85b9fae3c8b2e5ae7d268bad6",
      "ade5b7e152c9b97193cc2dc08c635bb24ccf40c325fcc31e039f774b9c99059d",
      "861b0cd8fbfc3aa0aae4cfc039aeac4c5525c0e5c9e162f86a193b785ec68d86",
    }},
    {10,2,376,{
      "51faf398562ad6d9ff82e89ece8d8dcbf70d405fe09b5ef117d1d684ec8eb880",
      "bbcec593f11d9353284d5364d4ab7d4056eb4460ce0905119e32ea5b84e335b1",
      "267d7a636728af2ca7203770ac8f79809074ca19d1043f2e6008100fa70cba5b",
      "b709804af20ceb3c0738e39127269f6785d6a7e4a3dabe597fff76ac18543e0e",
      "97633c079363195d161773bf8c2dfbae56ef972dd27f70a188d39ba42bea2838",
      "e6bba802768ab61bb03b830396a1f80eb7f047c8d556e9e72077ae39b5639f8b",
      "5ac4f0d47c2f6945a96956edc066cb18dc38f32f0461dc152c9b8809616aced8",
      "ab97dd211e11d86313c8b6e2cfda438f4982ffef93b5a198e9e37fd91a59358a",
    }},
    {12,2,444,{
      "807478f70ab97e670bcdd6638a223de994ddb336b78757ea9c5fa2ce88b7de5e",
      "d463add291eec58b64c3548eef4edd2ecdd80b455f79e2f97387e9bcf847e9ca",
      "e3d21a7e3aca7b1324834fd90065521f090f3e444d35746c8d14cc4c4ff9c0b7",
      "4b9998bd6d2a76b0fc983deaf248bc4996c37cecfe506ccb4b57d7488314e37e",
      "5d05cd187ccc9b833f26533cef0a2c1ba3a28ce24c229a62ddc24f36cf3376cf",
      "d2178d3579923fee2fa786ffa3959dd37f46853ab26ccdde7500a7641fa9b659",
      "21fa21bed9476787f8a1fa4db398d868f5328c3b8b02fb75cba90e2bf656006b",
      "3db156ab6dcfb645d758674eb2a3843661e00762a6eea41d13c9547ccf45239f",
    }},
    {4,2,270,{
      "d654aae20bbc272d632171e94f345e30de13752dc0fdf4b585813da51b5ed15b",
      "4e9f4b5662ef5ec2379a5e18992f2400c06c49f0929e612d99e8f0838373aa39",
      "36fe143b03d90acf32933e69f3db6c528ad90f51c9009a946c970524a5ae405a",
      "444dde8d9d2cc2afecc7c061d7a9d540f85ab13f98c2e3f73d7c30c27bb78dc1",
      "6edd806ed77cf306fa3534c38eef933d8dc0bd44c5eda174618e178856d4724a",
      "2fd0e83cb9a8757a8e0ef0292a96eaaba461eb8b0052597ffe0709812230ccd4",
      "325b744c830b6a331d34d738705092aa481465d561f7910c9c4e54c6d245a974",
      "3857ee5d4a6750e2423e97ab7434d017d353181c07d9896397dbd36a22c801e0",
    }},
    {1,2,272,{
      "8f2f30d64c9b78436894a57785d0228a31cc97b85d48f54c963bdb894275bfbd",
      "3767db06165068c0727c534b9723f993d1bfde4f6a13d06b2cbb2b9196891bf9",
      "2f27284be3767600611100718ad9a549a352aa561f9aecb7d26f682f26e81b3f",
      "ad1995d981dd7b6630a728b569558be8fe3928c51b1a70f128ce313061347bf0",
      "e45a359ab02d7e5340c02b6556dd4b880bcde5164f40466f2e1701c61abc5a3b",
      "308e4669f04a5fe60d0a3e7d6005629785b4258947652a6b23f18103d9ff1a8b",
      "d683d89f643dafc3c2a717a19c9c22b0cec5f24ac7d996ce5789f8a3ae294e92",
      "27e9217cf60df722564d14435c130ee8793d58bbdfd7c9638732e3bfffe64e0f",
    }},
    {6,3,460,{
      "5c6fef5e5d96a451d4689143f065e373f4d7051d5de922436732626052da9822",
      "6434ea211ab9e08269597c4704ffb1a4ca08afc3cb7b34415ef9b7174c7690fa",
      "3d5f9a355247a6d052b9a613c8133f139cac9cb329db3e295ac5a02b7ded130a",
      "4dda27dada65027792fd23cae0add536716822ec0ad1cf8c75306d66a80ab5cf",
      "d8c7cd2501af3dcc73157642a7557bbe6b475b809b4185be7a3591fb66182e29",
      "e836a9eb226aceb6059417156861b3fb682f993002b15afba8834e6ee7064b79",
      "155f1dac8778070e3a248912fbe778cf0413113a645de86280f3fb0346453fc8",
      "98d53527f5b95ef9f0b3caecf960e2eb4561b12fa2b86ab4780e93d1c4043d88",
    }},
    {10,3,376,{
      "3426261d5a818358fb2c32d543cbff49045f26784addf9eaa09c59cc0236a4a2",
      "f7859a6bd4fcdf0a3ff5593b4e29750dd11f6c68367de355e8ee94e0c44df13b",
      "b29778b0f769aa27428dc472fbae59682570c8c18be2587ce4a78a277d0d8c3f",
      "fb7bdfb9664f9d1cc4cae950d84cd85d80629d7a5085adf18407bca0848c3256",
      "aa176a9b00df885cd2754ea891463f63d48bd663f9f7d2107f9db7d53a84e4c1",
      "6f0be65135a1ed07a3da2a78e486d390fc93515e7da4a8c1f8996259d2649e93",
      "4dba09ef0e882172c13360e8078a81371251ff53aaae1b911d00be93de69a7be",
      "7ce43ff9c2c90e2772af1e2ff5c0dff9980731291425acbea909961dc2ca835b",
    }},
    {12,3,442,{
      "2fa1e28eceb9de5866c306f61d4f33aae788b5d5ca1e2e05aa93b15c1cdf272b",
      "d8458b940624625bf4e1b8bb65040e67d06d338efbe1b5110da6fe66e34e3154",
      "2b0be8e5df3ef6716ad1de1454e428b8eae87cb993779fcaea4a728775f5d3c2",
      "96a95856389f442faad95909a4931600cd675d72df53e1b6a8f1d9db57adeabd",
      "01ccf9da6da5bc3219d6f2e3178c6400f6b1f8c625cf2c7eb8031b2a637c4622",
      "9f41d1469e4ebddf97a996c329e6b2fb0750c4daf255f31e867d4b067aa9854b",
      "91531dae9296f9d8c5b8e8475d5f7dc4a78364a8cb6118fc11810295051e182a",
      "9ba5a86299ca9fd970a8af6d83e26fe561c5bc58e5f1df9d988da29c58dfd653",
    }},
    {4,3,278,{
      "62ecdcf29e8c1e0926241e0d889115435a0ecc9572e22559c164adb11ab78787",
      "c239ddd56b579d5b6b0ad901a9eeb758b42f8780dcc23cbdc909484f2a044fd1",
      "2003dbaa7043e1e8103537adc81b203745bfe720df7c6f8ab8bbbd3c1e5a5af6",
      "a74bcc75975f88f74d30f4ec02ed5336eb065bfb9832378c07a6812a9a27b4f0",
      "090598f239f9287cccf6ed1408ebc9effaaa3606910beaa8bef4e70c38b2aa91",
      "c2db55639cd870923b2d5a7a7fc60bb707bbf134a301023bad00c0a566aabdab",
      "566090ab92e8ad246438e5f7208f905e63da43b1f9aea4596dee3941307b6d84",
      "5bd4d1729ad6d455c7171aad2271e747f3a3d459b25f1a89bdf70e7f9c994ea6",
    }},
    {1,3,280,{
      "2f9ef112508a1e4ae07b7bb853a99ab578353f0245b104e918713d10dff15a39",
      "3bb0859e9ab9bf42dd638b31a8109b499cdab8339cbcb74670d775a21ef3743f",
      "1f5b0950e000a7329b412d6ef8a2c6ae3c370a07c6783f9dd6f41939b13ed7a5",
      "1d31253359fc4c8cdf31181b3cd11f2dee984a95efd1a49c2fa3953891dd793f",
      "e0b8467222725cbdaf26498dda45f3ef5b4f3756b3d56bb232d91d98a5e6f3a7",
      "695665a051d9e2ee79f91f5c65edd76348885bd3178fde872ebeb8c3ef65fe27",
      "d8427fe988f68af67cfc0488d6fbe97d9843e24dca770bddeacf2ea3a793ab7c",
      "8a6f95cab3913ddfda4ee5a88c1fcff80bb3408ece78372d2867c886b9987db4",
    }},
    {13,2,432,{
      "729ca9c4935d6c9684eee643683c7c47dc0196bc90351557d520ac59840fdcf4",
      "d2aca2bb4bee3a689f0d827c3350a4a9554c557d06618e0694780e5f4b64704c",
      "a5f6cb16c28bf4c91a1de9d15b878364e22e594c248af27290c2c3fd21614246",
      "28ed5b9913d34dff08f285307ff50213504ebdd73aa3ff9c9be9ea8b3eef0e03",
      "a9fd92908952294678098d3df883974fca9bbe7957baa170bbe63ccf8b6f1ee6",
      "0e8ba8a7a7bc86a6a7af41177209381016149f1f5fffbc611c174fc9bace9a40",
      "f179751b2227c540a91acb5907c7abaa90fc030d1257244ba161a5290cf66155",
      "aac067e729e84e3f329c62e7735501f2a6d707b34efe757ea7cf240efa2f5810",
    }},
    {8,2,554,{
      "8967773ef673e3fd9ff53f2bca03b52391f0b6d0f3fb816001fd00f33215cda9",
      "cdaaeda156187415de77510cbd9755fd3413c4289b39001c35625e313d0f2886",
      "e92c13ff120abadd41f7d5e65722a2c0a4bf172a3947a073e2a0f6525e24d3ab",
      "6203f673347a872f14f8c4da39bb6c291d10b17ac03743178578da1f179bb7bf",
      "2cc26b089f0c351010d2cd2a8306ff924d49c902810c2019887d543428ddb992",
      "d8297340a47ec09d791825137b673bec08e21d9bd7c9c7c5ee98575678cb8c62",
      "32ded671ebf9e5b9bffda419d689ef9d8358cdb21a6090e5ac5ee2887a189914",
      "6e966332a99d8a36e274a9be5d57c342d6fda5e6eac88452b43350fa914e2795",
      "b47dae3293dfe925c4318d16bfa4f16d2be7ec5cadfc158af2fbaf22f7c4b317",
      "b45e2ba279b117a474c16515e63b4e35a77dd1a29afd98abbbb5c47fcc051f07",
    }},
    {13,3,432,{
      "11a41ca9038ceb3a0c0134a8d4fe16c7fe8ab3cee65bf8364dfdfb4b6edbd9b1",
      "5f8b5425723aa84513693c369902a7cfbeb571edf5d4ae4d3a14c37f8ae08f09",
      "539740ca086fe33678556fcd6ffb33a322eacef8dfe20cc5bd5cb2f1489bd5ec",
      "cac52e9d1628eb385805c705e888f9abeac7cad2bf65450258303e585612ab3f",
      "c5c0eaac4adb5dbaa63593f6276b04d3c77373f35ac13ea2a0bbda7f562d944b",
      "4ec4b7d65df0f29a52c86393059e771f72f7f9c0f0413873c74ce78f1577d5e9",
      "ebf8a574387668994a68685a156a49c19ba2bc5000537641e8e34509815be0c7",
      "0156c18e1f81082e27f58505bf59cc5856c8d336890ef784350306e72656017f",
    }},
    {8,3,568,{
      "afcf90ce0bd2287787cc6654690a05538eb82512ff8ff907d4a9534167f372ed",
      "9214842cde0cf211c435d3f2e8928b52fb945e51856db71e1b3e209917fc0c18",
      "a25b81a12dd0a47242a62f43a6272a93f23fd34550ac97d441b838407907b40d",
      "9a9b070004e641148aa94ba51a3143b78be832baf969d54c5b4e13d71b1dbda6",
      "058d6bc3113f6a603b8816469796334908e97597130258d276f91d2aa2753780",
      "2808619899473b8fbb6824ef2e5e38ab06a79e6c51b46c1ce518806dd98297d4",
      "c8f65e945598d5a400fa253900386d47e8c02bafde0e63155b03f433ba2614ae",
      "77900c4402e74d5e6aee299c8dbda8a0b5fe6e38872dec609ad9ef382db18ef2",
      "afca2e63f162e712dfd9f9a605cf2113ee9b192be0515eebe0aed75b042c6dc9",
      "df10edb25f95ed0c2d982efbd8976cf8643f7090d382027d7ea7f8600f6da929",
    }},
  };
  for(unsigned i = 0; i < sizeof landHits/sizeof landHits[0]; i++) {
    unsigned action = landHits[i].action;
    state->melee.grade = landHits[i].grade;
    state->melee.move = melee_move(action,true,state->melee.grade);
    state->melee.grounded = action != 1 && action != 13;
    unsigned stages = action == 8 ? 5 : 4;
    CHECK(!melee_has_landing(state->melee.move));
    state->impactFrames = 0;
    for(unsigned j = 0; j < 2*stages; j++) {
      state->melee.enemyAttacks = j >= stages;
      state->melee.stage = landStages[j%stages];
      CHECK(can_draw_melee(&state->melee));
      state->meleeFrames = melee_duration(&state->melee);
      unsigned duration = landHits[i].frames;
      if(action == 8 && state->melee.grade == 2 && (state->melee.enemyAttacks || state->melee.stage == KAI_HOUSE_STAGE))
        duration = 540;
      CHECK(state->meleeFrames == duration);
      check_sequence(&game,state->meleeFrames,landHits[i].digests[j]);
      CHECK(!state->meleeFrames && !state->impactFrames);
      CHECK(!memcmp(&beforeMelee,&state->rng,sizeof beforeMelee));
    }
  }
  /* Grade zero can shift individual scroll writes or the cut to the next scene.
   * Repeat only the traces whose reference pixels change between grades. */
  static const struct {
    unsigned action, grade, stages, frames[12];
    const char *digests[12];
  } blocks[] = {
    {13,1,4,{279,279,279,279,277,279,279,279},{
      "138373219e61cb6f569abdef3c3680c5e3ebc59a31d701460dc6c9f75de7708a",
      "7b901436b7750c20115cd1b18688d8f99d0797a4cb77ffd626a5c39455e5a606",
      "d27ff65f18002eda25e0166ecfc50528d901971688e9e9f5c052f2a19448f3a6",
      "7b901436b7750c20115cd1b18688d8f99d0797a4cb77ffd626a5c39455e5a606",
      "c16b6dc5cd1d65ca88ada5b3d682f1786cc0e4140e1d2092251e846fa747e855",
      "52d822f44fa36877fc715df9499c5743707bc9d0481dbf15b8c544f7bc492471",
      "552a18f4e0f671d6c732c49e45c3f9fdc674df8fd29537f746bbfa7702ef73c0",
      "52d822f44fa36877fc715df9499c5743707bc9d0481dbf15b8c544f7bc492471",
    }},
    {0,1,6,{212,212,212,212,212,212,212,212,212,212,212,212},{
      "8bc53a8d8484530faef94f859170b169dd31417555757313ef8b0eae9924f9be",
      "84ab9ec3c809e4550146e4e5cdc4304a0e14cdb37da91f00503d0b7fc0b8fae2",
      "d641553b4816c7d762e2baaf515959b678f9f6c56684b2386c633c0194d3625d",
      "161684a35766aa587e554e5abc3f0314f37f334b9813db68da3ef3f8c12caf03",
      "d641553b4816c7d762e2baaf515959b678f9f6c56684b2386c633c0194d3625d",
      "161684a35766aa587e554e5abc3f0314f37f334b9813db68da3ef3f8c12caf03",
      "fe8ae0a9da7455e9ff61d8f80bf7f3c4698e2ef579e19953ab00b83b0b1054d6",
      "8c9d6d788bb2f3e2355f025db8ccadd0afc0f7eb4c9227373d7099911a0e31a7",
      "5a8136a188dc2db9ee76dd6aaea9375b9b1ca99d5c0574282d846b32ae9a2cfc",
      "10a5fd594bc8a96c86fc509e4bb9795449065f938b78022a86560dc8829e8914",
      "5a8136a188dc2db9ee76dd6aaea9375b9b1ca99d5c0574282d846b32ae9a2cfc",
      "10a5fd594bc8a96c86fc509e4bb9795449065f938b78022a86560dc8829e8914",
    }},
    {4,1,4,{212,212,212,212,212,212,212,212},{
      "defb90e45d2b1ec2645409a2001e264e35e490c9433f8cc4a77965457a6343ad",
      "381f992c24cff25d8831f04002279ea3f496c15711af70c596130ef47e8043ee",
      "6f28daa97733391097b17397b77575c49b409d2d03982a7216befca4b143a58b",
      "d939da6615e10df564d60e751c7d4ac4ff767a89e796a8ed499d2f06db4da412",
      "54b2ca618d82ad1d51697701551c341bfbdab9da2ac217647aa699fecb6bf9f2",
      "6580e7d11b3927d7720f70e8ab35abb7268cd53a05bbfd11cf169757b8a087c2",
      "3ba716b1fd23f4d8bacc57ac86867da89f3fd12f3634254fef9af47592bb8218",
      "40bcd29e4ec3218ebd360d8410b80300bbd521eac1346c9e27d21d493c998f0f",
    }},
    {5,1,5,{214,214,214,214,214,214,214,214,214,214},{
      "c2fabd10f3054a0be93ba0002af03c571426e58098095839bd510c2cac7342f9",
      "d8f22d8ab6ea175be2833c494069b364bda30c19c4c37450df920232745b5b24",
      "73229b297e913a0fb4a1d5a1bdd98b6c3761a1dcbd7bc25ebaa82728193061b4",
      "0d4b68f1531c6ba95f1ec1b6b65392cc956773b06d9eabc536462a244eb4eb3e",
      "ddbd508288973275a026045923e1b9c48cac1863dd7e8e05410806c73d61f959",
      "75660e90f8f5eaaf7a9b36b3b93b9bd666139d8ea0658fc7412a2901f19ad44a",
      "f506050c47037ee7688bd5920f9cd586ef8651b6e379b25fb8390c680b96d6ad",
      "e1323375dc54ba756a1ffd16f8792d875c82974ffdde8e4eca98ce6a985a3a7e",
      "f0716ca5807168d098e891c1bb037f9bb61992a31367de945ccb5b85d992d618",
      "c86871039d679912c4dc34b2b9755d0a9622205a8656deac9f3a42fe2f4c3bda",
    }},
    {1,1,4,{214,214,214,214,214,214,214,214},{
      "f254289fc926b7ca1bb4066371ecc93f074246d425551abfd657537b421fefd9",
      "19dc0c4b5a904b4316498a20f1a748f13f327d7b37ad1c41ada38196fdeae296",
      "7180049e7f9767be3f8f4643f5dafffb0439e392b481de07021f5dafea9dfdc0",
      "941799a82b983eb4100eef9e6fc275e1d41d49cbd406de28d35ac7468175860a",
      "17f0b26e5b00ddb38e7e0e72c447b0f1e0fbd9a4d78cf16549d6b9ffaaf6995d",
      "aa03b701c313597e8078c6de2a393d655ce032a0b0b34bc45da54fcb160aa941",
      "a88197e7e9e697a2e3dbfd6d6f06971a7416eb3cc68d2859252dd4a18eb165cb",
      "d7ede7c4eb21835b4ceae2e8a497b54459137659dfafd94e5045698bb3d04168",
    }},
    {7,1,5,{246,246,246,246,246,246,246,246,246,246},{
      "eb592de01e7ab07ba7d9f0c037ed91253ca99b0c1cdc1f76c6b533468c9a76eb",
      "1802db828eb92ffc40ca6c5bc057fd0c6a7f12a8f87905e41f3b2517899faada",
      "de74fb91816009b38e64f762e42583b606a7f1a6adc6562b19e2a5255c5ce5d6",
      "b99d1073a99e4a0ba19604bcc48821b05d84a88a2ac00b0db2a507d8e1650135",
      "3bd6ba50657c1567190366236a2bc7915106d8132eba68dcec1d24f7e62993ea",
      "578762e14c1fde22814bfb265b882ff35dd463b3f83008efd5c8cc05c6dcddbc",
      "43c0cf138682c8c49116bd1969090693e618cde1bb2d04ed66e9268dae9afcb3",
      "da9d86bbfff940544e87671b7ec0ed084805e494381a4f473b256afa9e13a70e",
      "f71f78932ba7f7d7035b1a6833acd3bc2337f33bfed20f53caec8dbc9e5b0dc0",
      "cb03f53ab00853389eb8620983d49572aa5b7dee68165193be4e3fc702939a0c",
    }},
    {5,0,5,{214,214,214,214,214,214,214,214,214,214},{
      "19ed949acd51850d89a0ff7a4b9f615877368e0e5815122807d82c25d3fe8cd3",
      "df02ce1ab31148bc8462b7a15a5ea2480254d6924b6eb0b88204f3be280e864e",
      "b23cb33d24da5af4264b1387bb17ce9db43b7276b3c1c1318550e6c9e06574dd",
      "f5ffdef050ec1ffab49af97b6b06c751e9974f443845558bb91f02df6b60e375",
      NULL,
      "cfda729b61fef0d6a3e5e04b089e23af679d929a4a741d7ceaf9b771dae1f1a1",
      NULL,
      "142f38a56564d5921cfce86745f397c4a54935d6b7f7951e279cca8f8957dd4f",
      "d30ce13719895b7cdbd4ce36fa79d4bb6290974e710bff6fdba039fbb7437ab4",
      "9379926d57b8bb8265ecb718322aff5053ce62c83c2e48094349d160b62995f0",
    }},
    {1,0,4,{214,214,214,214,214,214,214,214},{
      NULL,
      NULL,
      NULL,
      NULL,
      NULL,
      "81f6e592303dde42db87088310ac303252b221bcfb4be1f65329084ee9de6705",
      "cf90a1895e5f551e65022c3fb20733689b8271b4ddc2be71915e5bbbaaf412b6",
      NULL,
    }},
    {2,1,6,{404,404,406,406,406,406,406,404,404,406,406,406},{
      "ae5454adc61f6f0e704911a775e464d761e7f5bcb00da81d35e5876e9f29771a",
      "7a38fcff6832aa4258c42373618af1b0e07f47deabcb601e9142330ff28a57d8",
      "201c8742079a8213e1e18dfa3f27a9cee796558b5144e2a32e5840881d19f5eb",
      "42d83c3ab33424f318449a0530d23ead8919a64bcf552d65c321ecb866ac0ae8",
      "30a339ec38aa041cae8ab188749f0abae63c8d808e9ada2fa721c8b5847084d4",
      "42d83c3ab33424f318449a0530d23ead8919a64bcf552d65c321ecb866ac0ae8",
      "17bb167fecad3055e629fe7e900d4fcbd8e8117d83d941f551498a0e1ddd8a42",
      "7d03f1d89989901bdc5e325a99903797f952dca0506444890c1b7b4530ff3780",
      "49d2d97c131989f24c27226ef87a18ed72aeb4074cdd16c8dff6412f727083ae",
      "80b7d8718451ae201145b95e33434e745a407ddad345cf0bf685bde9afa99f38",
      "d05fe57b0fa8c7f2b5ff352676e49481ba28a206ca64ce13646801e2b301ee4b",
      "80b7d8718451ae201145b95e33434e745a407ddad345cf0bf685bde9afa99f38",
    }},
    {6,1,4,{404,406,404,406,406,406,406,406},{
      "196f364ae4f63ff580c7b1273cdbea36584c0d25f7eb1ebc54ab569aec9f14da",
      "5879133ad19b9c97d0de73c5ec24fca837a2816f71c8d2c6b2d48b407e7bf2eb",
      "364a5ce4e10a9549832c48d50edf8b343d3bb0abe9ca31346082e6cd6fa3ca0c",
      "23dbdaab747b6e48fcb13c5310a3412a931c95f86728d992559b13a85f3cf8c9",
      "42fb86ea16766e2221fe2fa048c2ea7123f9824c0ccef7b154e325af5fafe3c3",
      "ac47788b9502e73dbfaca4bf99bb21e73bd97ee0a599c51b3cdca65a988cb694",
      "d4299fe8da5ffb678f192a95de632e0db2cdffc76f28b4c3d5183d4bb12d00bd",
      "b102f5c093823549279b8bb843f43e0a088cb280c2afc1a890239a1bc563d50f",
    }},
    {9,1,6,{318,318,318,318,316,318,316,316,316,314,316,316},{
      "fbb096d80555e257507001705a0c16971173d7a99f9c2ec8bac17aebde95384d",
      "beee8196fc3fa333a455ee465ae7d6a38973608a76f20c949029a00675f902f0",
      "d5fa86a3949032458d6e71ce64598669f7f66f270e57e0104d6f174a60960ba6",
      "89b609403d50971978623671caeb1415ab6f7b1dfbc1b234b2a723ed33308eea",
      "c544175fdac0e440c87016ca9b36ea72e9812677394bd2cfb3be24e723903eeb",
      "89b609403d50971978623671caeb1415ab6f7b1dfbc1b234b2a723ed33308eea",
      "111ad145e33d6eb1a0f9b43b003c7df645defd3fd84eef81ea6ba80cbfea6d4b",
      "6075b30911d9d9817f6d1338fffd14fbbd86a55db4a41e950e5628a9b27e6afc",
      "fa415012d0c22cf8e6a00bbf580f220cf7a9d70122902bfc519b1ecc4084c437",
      "92e991dd7d5430bebea86a063d401a3753c42766e5a44644eae9065b80c1c6f8",
      "a85044460541cfcd9b519ba45b59b78a6abc210912d2351e6013dbfe83ac123e",
      "2275333352d7194cf38d2bffe311ce763405949309a521c37be157af33623065",
    }},
    {10,1,4,{318,318,316,316,316,316,316,316},{
      "a78cb3fc094e258076d5e114b204424089c0dfc7b4070798baff3fc7f76b433e",
      "6288edfb9bb325f2abc8d0cbf95affc1c318f84eed36bc6181673f9877dd26c4",
      "f516452e6e36ba5d2c5469e0be1bebef9c56bf55ab9a9233385cbeb7abf5402d",
      "66cdc7107fe60afd00a72e6fb88a6ba2ac9b0fe79dfb903a73f07304bf3d2aea",
      "49c1a91e198e107c51076667dd1fda402abeebdc1dd57cfd5c312fde7d2fcfb7",
      "5e0cff1f2430a2fff4d627ac070e07feaac92e55dd41e37755724a36b55f1703",
      "422f0c177d41c82840fbac57ed52050d49d451c3de485b27817824422fcd0f0e",
      "cdfa43a36c221cdadfdea2f7db8ee53f22641dc19dd7af65b7c8dcc16c633567",
    }},
    {11,1,6,{410,410,410,410,410,410,408,408,408,408,408,408},{
      "01c09cc67c303877ad069ad11c664b6c448848b2bceb4d030f9c3542aac3b7ba",
      "8cec54cd536d695cdaf2ada584137d49a215cdd36e54ac5a31ff40736b1eb2dc",
      "557a5f8d84653a0eeba231c1f43d8192e6f0ff3f74a4de9003d8a3e12de216fd",
      "b1ecadf5622407ae51491e516cc22bcd81b2bd6d5557d366dce1f2049c0746ac",
      "65af738c9aa9df0deb0ac3c55dc510514cac006c7d26da326bf5915117e386e8",
      "b1ecadf5622407ae51491e516cc22bcd81b2bd6d5557d366dce1f2049c0746ac",
      "1666f3d28dbaa013e11ae22fadd29ff0d7a1ab694f56075d573173912d4b24e6",
      "ba2de22e78f7c0c8d0d88fa738c5a258dbff4a73f0412d9166cd8e0d895620b9",
      "c48f04760debc65599a084e4c31a2e66408e79147cb3711e18adaaae286f7849",
      "5b2ac4848b6643fd7a19f014181910160edf8bda38ca547b6e6897faa3841144",
      "caed76de88ee04681e52fdbaacb02cb31aed168e896f9d48de7d856cbef9711a",
      "5b2ac4848b6643fd7a19f014181910160edf8bda38ca547b6e6897faa3841144",
    }},
    {12,1,4,{408,410,410,410,408,408,408,408},{
      "4a02a255a8325c3669b6d8fd1b776f482302e5c1692aee8c86e6e972081205b5",
      "ad142902ac4eb92fc7f30c153b0927aa70a872c41015e6f4a241f96ff6297861",
      "191ab4ebc9fbe436c8f9063507665995b4919d0271aafbc6f54af53ee4eb4af5",
      "4b6b6eeef7b2ad80e1641a66198315ffe3d56775321bea99ad211c737a208207",
      "105ba5b7b0c754f0473f9d889822dc31c9e7c08e08b49f8d5e06de0055a7f27d",
      "d72f6b39626d6f8fc20f74db2030050370d07bbef25f72a1e901a2f312535501",
      "857a2e9493f3d0ee9b234dbd9cbcfc9ca89f275a851c72d32fb2bf34725d711e",
      "4891574e7cb48941a58560ab47e23db0afa4fec95b8908a54e4d987d94ccb827",
    }},
    {8,1,5,{429,429,429,429,429,426,424,426,426,414},{
      "5d06ccc1e1bb02ca93f82c9e8c7ee61d4c44df6a610d6caa5aae71f6b96d005a",
      "692f2b0b9eae0930de9c69c1a1c60ccfb0f21f8d7118af4f4145a7c3d920e749",
      "84d1aa3aab9183faabfa86bbddd7035780a68842698e1c8fef8dd3d35481250d",
      "e920d6dd582edf9632a24646d778b7b398a4debd8e60fafee3e2164ab93b81f5",
      "88bb55aa333f50a89ab346282ec9a8cb6415c469e3c68e0cb4710e30025524f0",
      "a585fdcd774678e3acbf773fe8c6fbb177b0fa2d14e8a9bad561756805ef09a0",
      "73d16db3cc657798e90a9888befce578eccc4c5721efaf3a730dbb78872e5687",
      "748cbde1b230a9692ad17012e31a759a1c2a8c54c98bb7d392c5e45f7417316b",
      "bcb42bb53afaa6be0657b15fd632b242ae0fab5537281e701c893215094c623d",
      "5f84ba6d8314ebc8df4acf4be7baaa4aebb41c19ea22435d729e58135957d06c",
    }},
    {2,0,6,{0,406,0,0,0,0,0,0,0,0,0,0},{
      NULL,
      "ee39c9ca1ec6d33fa695ab417777d01c3b91f58c2b5432a5e93bcc76be821176",
      NULL,
      NULL,
      NULL,
      NULL,
      NULL,
      NULL,
      NULL,
      NULL,
      NULL,
      NULL,
    }},
    {9,0,6,{0,0,316,0,0,0,0,0,0,0,0,0},{
      NULL,
      NULL,
      "d0ae66f221e59180cea89c026029cab62c3aeca906ac5d721844bb294ea48b86",
      NULL,
      NULL,
      NULL,
      NULL,
      NULL,
      NULL,
      NULL,
      NULL,
      NULL,
    }},
    {11,0,6,{0,0,0,0,0,0,0,0,0,0,406,0},{
      NULL,
      NULL,
      NULL,
      NULL,
      NULL,
      NULL,
      NULL,
      NULL,
      NULL,
      NULL,
      "6c7bb115a47350b5ef882de1910c7edaa59e732c83100dc1bf9345b154eccda0",
      NULL,
    }},
    {12,0,4,{0,0,0,0,0,0,406,0},{
      NULL,
      NULL,
      NULL,
      NULL,
      NULL,
      NULL,
      "f88aef22de2e81d02cce6d39a2f34aded83c41e5020e68b6f93c711ff81ff047",
      NULL,
    }},
    {8,0,5,{0,0,0,0,0,424,0,0,0,0},{
      NULL,
      NULL,
      NULL,
      NULL,
      NULL,
      "bba8014f988709950b3611a9b2a4b0797c08a45341afafa9665a256bd0f3e8d7",
      NULL,
      NULL,
      NULL,
      NULL,
    }},
  };
  for(unsigned i = 0; i < sizeof blocks/sizeof blocks[0]; i++) {
    unsigned action = blocks[i].action, stages = blocks[i].stages;
    state->melee.grade = blocks[i].grade;
    state->melee.move = melee_move(action,true,state->melee.grade);
    CHECK(state->melee.move == melee_move(action,true,0));
    CHECK(melee_is_guard(state->melee.move));
    CHECK(!melee_has_landing(state->melee.move));
    state->melee.grounded = (action >= 4 && action <= 8) || action == 10 || action == 12;
    state->impactFrames = 0;
    for(unsigned j = 0; j < 2*stages; j++) {
      if(!blocks[i].digests[j]) continue;
      state->melee.enemyAttacks = j >= stages;
      state->melee.stage = stages <= 5 ? landStages[j%stages] : (LandingStage)(j%stages);
      CHECK(can_draw_melee(&state->melee));
      state->meleeFrames = melee_duration(&state->melee);
      CHECK(state->meleeFrames == blocks[i].frames[j]);
      check_sequence(&game,state->meleeFrames,blocks[i].digests[j]);
      CHECK(!state->meleeFrames && !state->impactFrames);
      CHECK(!memcmp(&beforeMelee,&state->rng,sizeof beforeMelee));
    }
  }
  for(unsigned i = 0; i < sizeof moves/sizeof moves[0]; i++) {
    state->melee.move = moves[i].move;
    state->melee.grounded = moves[i].grounded;
    bool hasLanding = melee_has_landing(moves[i].move);
    state->impactFrames = hasLanding ? IMPACT_FRAMES : 0;
    for(unsigned j = 0; j < 2*moves[i].stages; j++) {
      unsigned stage = j%moves[i].stages;
      state->melee.grade = melee_is_guard(moves[i].move) ? 1 : 4;
      state->melee.enemyAttacks = j >= moves[i].stages;
      state->melee.stage = moves[i].stages <= 5 ? landStages[stage] : (LandingStage)stage;
      CHECK(can_draw_melee(&state->melee));
      state->meleeFrames = melee_duration(&state->melee);
      unsigned duration = moves[i].duration[state->melee.enemyAttacks];
      if(moves[i].move == SHORT_FALL && (stage == EARTH_SEA_STAGE || stage == NAMEK_SEA_STAGE))
        duration = 396;
      CHECK(state->meleeFrames == duration);
      check_sequence(&game,state->meleeFrames,moves[i].digests[j]);
      if(moves[i].move == CLIMBING_STRIKE) {
        state->melee.grade = 3;
        state->meleeFrames = duration;
        check_sequence(&game,duration,lightClimbDigests[j]);
      }
      const char *const *lighter = NULL;
      switch(moves[i].move) {
        case AIR_COMBO: lighter = recoverCombo; duration = 270; break;
        case CLIMBING_STRIKE: lighter = recoverClimb; duration = 272; break;
        case RISING_KICK: lighter = recoverRise; break;
        case FLYING_KICK:
          lighter = moves[i].grounded ? recoverGroundKick : recoverAirKick;
          duration = 154;
          break;
        case AIR_CHASE: lighter = lightChase; duration = 438; break;
        case AIR_CHARGE: lighter = lightCharge; break;
        case AIR_DOUBLE_STRIKE: lighter = lightDouble; break;
        default: break;
      }
      if(lighter) {
        state->melee.grade = 2;
        state->meleeFrames = melee_duration(&state->melee);
        CHECK(state->meleeFrames == duration);
        check_sequence(&game,duration,lighter[j]);
      }
      CHECK(!state->meleeFrames && state->impactFrames == (hasLanding ? IMPACT_FRAMES : 0));
      CHECK(!memcmp(&beforeMelee,&state->rng,sizeof beforeMelee));
    }
  }
  CHECK(!draw_melee(screen,&game.pursuit.tiles,&state->landing,&game.font,&state->melee,
                    melee_duration(&state->melee)));
  state->melee.move = DOWNWARD_STRIKE;
  state->melee.stage = KAI_HOUSE_STAGE;
  CHECK(!can_draw_melee(&state->melee));
  state->melee.stage = EARTH_SEA_STAGE;
  state->melee.enemy = F_DENDE;
  CHECK(!can_draw_melee(&state->melee));
  check_sequence(&game,IMPACT_FRAMES,"666b2cd399e1d3b8b26c1e0d2926e2d263360a478f8f707339a040e35ea74b45");
  CHECK(!state->impactFrames && fight->phase == ENTER_COMMANDS);
  /* Frames 4855 through 5047, after the cartridge loads the coastal scene. */
  CHECK(load_chase_tiles(&game.pursuit.tiles) && load_landing_tiles(&state->landing));
  state->fallingFighter = fight->enemies.slots[0].type;
  state->last.damage.damage = 37;
  RandomStreams beforeLanding = state->rng;
  /* Replay the same turn with different field flags and map pages before
   * the backgrounds are loaded. Compare from the first visible frame through the cut. */
  static const struct { ImpactView view; unsigned page; const char *digest; } stages[] = {
    {EARTH_WATER,0,"c751669b6b4e710537da9f09783d7e03938c8ad7d11d89ef5d7ee02e663ca1c6"},
    {EARTH_LAND,0,"c16bf4dc94da3c14a8acd7fec2fc75ebc1f18c920264d32cad643ec8fa96b0f8"},
    {NAMEK_WATER,0,"09353e79dd45559dfb8518aa6866c8d1438b4fdedbf928377d4ab4df9e8b78b4"},
    {NAMEK_LAND,0,"cc5ea02c3dad6e5e935e22d88f3e537275811ae986289e59e67088631f885691"},
    {NAMEK_LAND,21,"ffa656ad81b25c5713c2f0f4661fc2c37ce20cca3c037db40ce111dfa5ff52d0"},
    {NAMEK_LAND,2,"8be2fb2db9cd6702d3116167eb5dfe0aee09f15ce83b1eeb37cc8377c8f4d94b"},
    {EARTH_CLIFF,0,"c771edf43bcdccf86004d0baf73dcb5beafe832d3361e0b1cad038bce6a09ff9"},
    {NAMEK_CLIFF,0,"2c4009a74029f26f181c5aa2f9c968cad246deb8416b81ae8a4fed28358e4f81"},
    {NAMEK_CLIFF,21,"ceeb8a55fafa896fadfdbda509b809ac4786e221c483fff126c61cf945b2a29f"},
    {NAMEK_CLIFF,2,"c470c71d581b11f78651dd17277e168752658743dcc1da4f5a54db75eebe12d1"}
  };
  CHECK(landing_stage(KAI_PLANET,0) == KAI_HOUSE_STAGE);
  CHECK(load_cliff_tiles(&state->landing.cliff));
  for(unsigned i = 0; i < sizeof stages/sizeof stages[0]; i++) {
    state->impact.view = stages[i].view;
    state->landingStage = landing_stage(stages[i].view,stages[i].page);
    bool cliff = cliff_impact(state->impact.view);
    state->landingFrames = cliff ? cliff_duration(state->fallingFighter,state->allyTarget)
                                 : landing_duration(state->landingStage,state->fallingFighter,state->allyTarget);
    CHECK(state->landingFrames == (cliff ? 188 : 193));
    check_sequence(&game,state->landingFrames,stages[i].digest);
    CHECK(!state->landingFrames && !memcmp(&beforeLanding,&state->rng,sizeof beforeLanding));
  }
  /* Reverse the attacking side and exchange combat stats at the action
   * selection read. The hit still deals 37 damage, this time to Goku. */
  static const char *allyHits[] = {
    "ce4def625a2faffba6a89037a0c0398d388a2243497a2b0a79a8d911013a5bb1",
    "5c7d203e13b178afd28ef19dd8b4feec841e43540d1430dfbeba350703c5751c",
    "de8a5c377fe3ecd0061fc8177e67420fa0928d14010032affb17574af175308f",
    "9800fc59c196c23d157ebd25ddb4749ab6692f707c64acf9449c22b746f2df07",
    "c3e9d6e018a0459473c2cc79b56f78bf095e9d900cb17e62f919ba585618e06f",
    "b56aa3033b3078be5cbb284e20bd0f7fc751a16a03356d500de68c9ea6bbd14c",
    "ed8515851b2ad6cb841c8f68d0685634fb4ce3f134fd4ce06b1da29ae4e3928b",
    "e284ec4fe6484765d7c907847eb4e151501e5eea4b1109c5413ac2b2d9b058e2",
    "110213837ec451055fa6ad12915e7e960528afd0e780952c5ae1d0690f89fb0b",
    "6095c9e627e6a8809de00ebc208d027f71bbcce58b70948379426d2d81b7269b",
  };
  state->allyTarget = true;
  state->fallingFighter = F_GOKU;
  for(unsigned i = 0; i < sizeof allyHits/sizeof allyHits[0]; i++) {
    state->impact.view = stages[i].view;
    state->landingStage = landing_stage(stages[i].view,stages[i].page);
    bool cliff = cliff_impact(state->impact.view);
    state->landingFrames = cliff ? cliff_duration(state->fallingFighter,true)
                                 : landing_duration(state->landingStage,state->fallingFighter,true);
    CHECK(state->landingFrames == (cliff ? 188 : 191));
    check_sequence(&game,state->landingFrames,allyHits[i]);
    CHECK(!state->landingFrames && !memcmp(&beforeLanding,&state->rng,sizeof beforeLanding));
  }
  /* Landscape 10, action 8, with the same two combatants. */
  static const char *house[] = {
    "80fa989eacb15118fa7e51ff4cc851772a575f0b7136b4dc549b034fda40525d",
    "515e4f9d40e8df5b63d3ce76a6247bd65a67bcdee97d8b807164df0a988a255d"
  };
  state->impact = impact_scene(KAI_FIELD,LAND_CELL,basic_action(KAI_FIELD,LAND_CELL,1,5,false,3),true);
  CHECK(state->impact.view == KAI_PLANET);
  state->landingStage = landing_stage(state->impact.view,0);
  for(unsigned side = 0; side < 2; side++) {
    state->allyTarget = side == 1;
    state->fallingFighter = side ? F_GOKU : F_KAIWAREMAN;
    state->landingFrames = landing_duration(state->landingStage,state->fallingFighter,state->allyTarget);
    CHECK(state->landingFrames == 188-side);
    check_sequence(&game,state->landingFrames,house[side]);
    CHECK(!state->landingFrames && !memcmp(&beforeLanding,&state->rng,sizeof beforeLanding));
  }
  state->allyTarget = false;
  state->impact.view = EARTH_WATER;
  state->last.damage.damage = 0;
  /* Follow-up rushes in both directions, including the position and
   * timing of one through four damage digits and both knockout messages. */
  CHECK(can_draw_follow_rush(F_GOKU,F_KAIWAREMAN));
  CHECK(!can_draw_follow_rush(REV1_ENEMIES,F_KAIWAREMAN));
  CHECK(!can_draw_follow_rush(F_GOKU,REV1_ENEMIES));
  static const struct {
    unsigned actor, target, damage, frames;
    bool reverse, defeated;
    const char *digest;
  } rushes[] = {
    {F_GOKU,F_KAIWAREMAN,7,282,false,false,"7b5616bc8d902f15dd7300dccca8f507fe2301e14a5311cc1737aa62bc9a5379"},
    {F_GOKU,F_KAIWAREMAN,89,283,false,false,"0e02009f69eebad74b5220cf6f9305ab9fb84abadf59385a898a8be35ea53eaa"},
    {F_GOKU,F_KAIWAREMAN,543,284,false,false,"e56b1dc17c1a50bdc19f9027432946463ee706368fc5735fca46db17a3185381"},
    {F_GOKU,F_KAIWAREMAN,1234,285,false,false,"0819a995c8d5a6e2f433ae2bf174178834325c38bb429faae338f7329117865b"},
    {F_GOKU,F_KAIWAREMAN,89,229,false,true,"2bcade265befbe44ec4db9fa6fe9aa4ea7cf495ba1f7855f9d3ec1f51d364e87"},
    {F_KAIWAREMAN,F_GOKU,7,280,true,false,"1d797e7eae8257ff1ed8ef420f28c13335e9673094a7867f0a9518edf972e9d6"},
    {F_KAIWAREMAN,F_GOKU,89,281,true,false,"fef29a308a123b377c0ac0ae98041827a354e89aa9ef5a6f1377602cf3f1f526"},
    {F_KAIWAREMAN,F_GOKU,543,282,true,false,"a9464e5c4b35ab4e21ed63c453599ed09dae010bcfb8eb07363ed259f5ff3a68"},
    {F_KAIWAREMAN,F_GOKU,1234,283,true,false,"95ffaf8c944ff97d7adad91a82146f05d28da16df6e62b484c5252e5ba9e36c0"},
    {F_KAIWAREMAN,F_GOKU,74,287,true,true,"30b7b87483140e485a8f29889afa56020a5516a065f0a3a4e5b428a0a638b5aa"},
    /* Swap the fighter IDs as well to keep the close-up on an enemy rush. */
    {F_GOKU,F_KAIWAREMAN,1234,286,true,false,"a9202a47a67593394d11bc7c7294165f81475f72ee3e2221871362b8edac15ac"},
    {F_GOKU,F_KAIWAREMAN,74,290,true,true,"597d52dcff1a466b6c0ada22ff3907c34ff15d72c48049a16ecc95c8ad1e8982"},
  };
  for(unsigned i = 0; i < sizeof rushes/sizeof rushes[0]; i++) {
    state->rush = (FollowRush){rushes[i].actor,rushes[i].target,rushes[i].damage,
                               rushes[i].reverse,rushes[i].defeated,0,0,AFTER_MELEE,0};
    state->rushFrames = follow_rush_duration(&state->rush);
    CHECK(state->rushFrames == rushes[i].frames);
    unsigned press = rushes[i].actor == F_GOKU ? 24 : 19;
    check_sequence_input(&game,state->rushFrames,press,rushes[i].digest);
    CHECK(!state->rushFrames && !memcmp(&beforeLanding,&state->rng,sizeof beforeLanding));
  }
  /* Confirm during the damage result with and without an earlier
   * tap during the announcement. Stop on the background page switch. */
  static const struct {
    bool enemy;
    unsigned damage, press, frames;
    const char *digest[2];
  } accelerated[] = {
    {false,7,185,269,{
      "853b0c1cdebfc60d461fee1539c2e7226e89c9dea07ee76c42e5510c665e5666",
      "1540c6efa9e62e4cdbed6129246774d2e418f82f6a2e6648ed5b76725e2421f7"}},
    {false,89,189,271,{
      "dcd16087fe961028537f6654d83c5d8da418780f6d4b5fb9b9d20dbcb75ea204",
      "f36909b7c2a5e44ff62a14474415749135a7713adfe4b79be72b0a97a2301ee4"}},
    {false,543,195,274,{
      "5b4d4177aeeeea2b1ca1ef208742fe20b589ec9b07a918da5e759bf63e1efb01",
      "97c59eb1b239e965a3faf1746e5b71ad1bb3fa257b42804bf32decaefb135a10"}},
    {false,1234,202,278,{
      "afa2449a67e78c4873e2024a0e59ab5c49908bf06875d5385955d90691b90165",
      "d3fb174e744c2c8fd22f055eb2bdb0ce21d75fec83fd7bb80a633b06dc39f4da"}},
    {true,7,186,268,{
      "76165aefe5a85f02a87f3e353b6e777a3643ebc9f292be74fc103757be82c343",
      "dae057443230eb23efdc17bc82bcd5b55983262d516c9994361f722b2c881448"}},
    {true,89,190,271,{
      "70cdc73517fff9b3b17b5b1ad79a65ff767267b362042b0577b4fa57f0990a26",
      "4a887230a6113ff6922c41b016fe46a0647b5b7be6fb76c081c399d03c276dd3"}},
    {true,543,196,274,{
      "649ab7a35fef220ea66759fd2e0f008c6d28e0e09a967e62a53c7b3c3caedf8b",
      "586ae7143445e0900207008ee18518ac325b832635605ba13790a29d07deed05"}},
    {true,1234,203,278,{
      "feaae1defad464ddeea2b9767c6db3c478d94c38c41a7df721f346616618fda1",
      "dea031e7588722bdacd88d1c1607551350e55b297a6617f0d4c1e8f005e11552"}},
  };
  for(unsigned i = 0; i < sizeof accelerated/sizeof accelerated[0]; i++) {
    bool enemy = accelerated[i].enemy;
    for(unsigned early = 0; early < 2; early++) {
      state->rush = (FollowRush){enemy ? F_KAIWAREMAN : F_GOKU,enemy ? F_GOKU : F_KAIWAREMAN,
                                 accelerated[i].damage,enemy,false,0,0,AFTER_MELEE,0};
      state->rushFrames = follow_rush_duration(&state->rush);
      CHECK(state->rushFrames > accelerated[i].frames);
      unsigned announcement = early ? (enemy ? 19 : 24) : 0;
      check_sequence_presses(&game,accelerated[i].frames,announcement,accelerated[i].press,
                             accelerated[i].digest[early]);
      CHECK(state->rush.announcementTick == announcement);
      CHECK(state->rush.damageTick == accelerated[i].press);
      CHECK(!state->rushFrames && !memcmp(&beforeLanding,&state->rng,sizeof beforeLanding));
    }
  }
  /* Replay both sides of the counter after a guarded hit. Set $14CD
   * and $14CF to the grade and damage before the announcement. */
  static const struct {
    bool enemy;
    unsigned grade, damage, frames, announcement, result;
    const char *digest;
  } counters[] = {
    {true,0,0,305,0,0,"98752b7968fe13129391ca96bee3e241b1f20e5df1472afe24d439e9bc26e28b"},
    {false,0,0,290,0,208,"4cfa7c1b950f44b3446236229516a3f201a09835cbf4be742dce969f4cae78af"},
    {true,1,0,302,0,0,"63f021401a27aab1397b2036bfbbe166c4e332e76591b0b3d2780319c25e82fe"},
    {false,1,0,289,0,208,"c059b3653a8fab993d9574d6f0fca51ce11e7687f6a838d7a79a745517b01422"},
    {true,4,39,367,0,0,"759e00c62baa425cda6f6f5c72ee7b76d6ee476912a9ef0687b3c895eb3fdf05"},
    {false,4,39,354,0,272,"a880e000fadf3e106a27772cb1486f9402da5d0e114b510e8c06c1ad6a90348c"},
    {true,2,4,343,0,268,"26e59ad70dba9eaaff36651bc0df75d56f10f9b581e6e5fea869acc02ba7178f"},
    {false,2,5,345,0,272,"1edafb74b6925ef8f66b8fe1e5b02f985ef34d5c9fa614217aaa360ed4d6cacc"},
    {true,3,37,367,0,0,"63a83c8e2efa584d3603244173ca48a4e67fc8db18a47778f4663af0f4c55e40"},
    {false,3,37,354,0,272,"586552847738515d2fb3927ba284e7bcab0c109b7aac78c2bb400ef8ec620f76"},
    {true,2,99,350,0,0,"8cead3c996d33f537d413c476ea9ce96fb597c6ca1d89e429795db0a517d7cfc"},
    {false,2,99,315,0,0,"5b8a307011eb08cb42cd0a84bda7693c3fef1447a0870b8f6dfc45dbaa6b798a"},
    {true,4,99,373,0,0,"750c1ac35602990dc89f58063c5b534ade564cfa99a440869f8b561139d4a342"},
    {false,4,99,315,0,0,"c4c5e90f266b8f5b58eaf10e9af219fb2cd09e9fe8889b82aa4bc28362ddc001"},
    /* Normal speed, confirm on the first frame, or confirm three
     * frames after the result starts. End at the page switch. */
    {false,0,0,305,0,0,"2f1cfab27c811aa91750d34d454f68b062f4355e2264600d12fcf65eb3cd3c47"},
    {false,1,0,302,0,0,"4280d5d7d69451ce5babb85c8f1bef24e4d4545f77d22e47c886700634de7808"},
    {false,2,5,349,0,0,"7161f99fcdd3f90070b94a99c6308ec4ae96c1fc74abdb6721e1bab8c9f51b6e"},
    {false,4,39,367,0,0,"1209146ea9cbd841eafc4577dde646a4068e9054f82464285cd9841b904195b6"},
    {false,0,0,302,1,0,"9764823ef223be2d1fab4999b3406becc76f022eca52a0f3885d8aef9696e93c"},
    {false,1,0,299,1,0,"caa3bb1f6ba16598b4e2a375701d4806196bd9a66fb50f225ddfb96c313bb719"},
    {false,2,5,346,1,0,"cfade6054004c3b1943d01223c6697797090d2db6f848dddb0f111900ee706fc"},
    {false,4,39,364,1,0,"86474212d72970053c14eee1f2eb1ab1647c414db1f1867dbd8d5777cb0bac1b"},
    {false,0,0,292,0,213,"33d99499b9e2d7a2ad7c6f947fc6b44c4c37d79b61819d3168425ca960dd8abd"},
    {false,1,0,291,0,213,"ebc0b23042f5cf32df68128b7953d669de718f41a8a116fdadd52edf753d2d58"},
    {false,2,5,338,0,259,"0e0ac7d21520bfebc847db0f61db9d8b15e45bb7d694302f8d546257a96c33bf"},
    {false,4,39,356,0,276,"17b474e622c5aeb6e494b7deffd75a459fb47bdf2dc9f61761d30f28345e0a10"},
    {true,2,4,349,0,0,"361663df6401a1e6e9046cdc7f758b62dc0256bfdf6b1536aa1ada4813464a2e"},
    {true,0,0,300,1,0,"2a2c6ce36923f232446435938e6dabbabec221e13efb92b390a2671da6453016"},
    {true,1,0,297,1,0,"b886b361c66bffcfb14e6ec0469236d788427111bfe52241c6c2d03b73adb620"},
    {true,2,4,344,1,0,"4a7a42fb9d692685be3b2a57584ace6601d730ff4fb15042109aa6cdd4614f28"},
    {true,4,39,362,1,0,"2b43e631dca8f760a285fbb8190ee584f9da7f80852a281eeeb0ea43ce015df9"},
    {true,0,0,294,0,216,"7302e19c20beae1355318bca1001d05399807f080b7e4af69bb5b25e49e89051"},
    {true,1,0,293,0,216,"38d927fdec22dc5bf7a68508482f4ca42790c3cc72e00296c784762d70cf4dd6"},
    {true,2,4,340,0,262,"b9b2e8fbfe9ad26101a72e801feca75b7f3acf5b3743b2d76c428bd887dae859"},
    {true,4,39,358,0,279,"d804b1ecc04f6630515334ec131d9afdb469c742d7790d1d862a0d1fb21622c4"},
    /* Confirm during both messages, relative to the earlier strike. */
    {false,0,0,289,1,210,"c2df71450a84c79012dfc6f7cc7f1445de938496dff482629fe955b2bda29e9c"},
    {false,1,0,288,1,210,"63fbc39237c8ed01b3b1ec6561b75908d80c856bda9fa335557f6fcfd69bfe53"},
    {false,2,5,335,1,256,"54936376ced4534a3a1c4ebe3050cde3c73773a6193dab80518138eaae29a445"},
    {false,4,39,353,1,273,"cb115e3b7f4a959b1a86f3cd1617914bbb31a22878345b67abb2a4df7ec9f2cb"},
    {true,0,0,289,1,211,"ac506981dc008b097287bdd93718d26b690f8a3a945b34e8ea505b4391517b25"},
    {true,1,0,288,1,211,"bb458b4e26d61c4b99066499751c0b8b33188926a64421d0d5e435ebfc38cc85"},
    {true,2,4,335,1,257,"541db9e3ed82b18601a9e1aa826cc2297beb3a2442be2fa336b1b4a05cf61734"},
    {true,4,39,353,1,274,"a60374164d363137543a7f406a9cd2eb641ed1d4d2b3c7f54b17409e6907b60d"},
  };
  for(unsigned i = 0; i < sizeof counters/sizeof counters[0]; i++) {
    state->counter = (MeleeScene){
      .hero=F_GOKU, .enemy=F_KAIWAREMAN, .heroCard={5,5,1}, .enemyCard={1,2,4},
      .hp=80, .ki=12, .power=416, .enemyHp=45, .enemyMaxHp=45,
      .stage=EARTH_SEA_STAGE, .move=melee_move(0,true,counters[i].grade), .grade=counters[i].grade,
      .damage=counters[i].damage, .enemyAttacks=counters[i].enemy, .defeated=counters[i].damage == 99
    };
    state->counterFrames = counter_duration(&state->counter);
    CHECK(state->counterFrames >= counters[i].frames);
    check_sequence_presses(&game,counters[i].frames,counters[i].announcement,counters[i].result,
                           counters[i].digest);
    CHECK(state->counter.counterAnnouncementTick == counters[i].announcement);
    CHECK(state->counter.confirmTick == counters[i].result);
    CHECK(counter_duration(&state->counter) == counters[i].frames);
    CHECK(!state->counterFrames && !memcmp(&beforeLanding,&state->rng,sizeof beforeLanding));
    CHECK(!draw_counter(screen,&game.pursuit.tiles,&state->landing,&game.font,&state->counter,counters[i].frames));
  }
  /* Replace the action at $05:AF84 before loading the shot.
   * The two sides retain their original cards and panel stats. */
  static const struct {
    unsigned action, grade;
    bool hit, enemy, grounded;
    unsigned frames;
    const char *digest;
  } punches[] = {
    {19,4,true,false,false,180,"48ab3cdd9f1df738c1f06b8c4cc8ecfdde3f0722e597ac4526ac4c06870faee5"},
    {20,4,true,false,true,180,"3596a4446f4278d9caf14c1e1459782c75d39985c237bd5e82c31842e746b097"},
    {19,4,true,true,false,180,"8ad25cf3fa9c0cdbe700d43113496d2c47d7053cae8eee45b84282bd82cf7e44"},
    {20,4,true,true,true,180,"4e65593e94fd0ddb0686f6de49adb34a11c13c1f86014c217a3bfd2a5bad9425"},
    {19,2,true,false,false,154,"bd82b01594f8c925be773c4250266c33d450939699a92234700627aaa702c13e"},
    {20,2,true,false,true,154,"24f34711100004bb9d8eeeac27a32013ce7f60e68ff93962c47b140fb8f751db"},
    {19,2,true,true,false,154,"cf99ed0f939039990519fdc3e0af28e6133336c807d5dade27e9197f54934b39"},
    {20,2,true,true,true,154,"223e6ee2d601b8ded28bfc7245bf35c5dd2f317013f1ab08f9b5cce0cc24bb00"},
    {19,1,true,false,false,120,"b63441c008811550925d53c625097cc426385dcd20430c7a7e1449f9a2894c56"},
    {20,1,true,false,true,120,"db585557d5a3a7cde7f4092441bd764c8a78b67cfd2d4e037d42273968874cca"},
    {19,1,true,true,false,120,"e83ebc0bd669b3ad02899cf234f628dfd2fea5024f6f9a29f29b65e937a46084"},
    {20,1,true,true,true,120,"f0230bdeb1784ce8069d13a7200dc8e566de07c5a49ff86ce1c4bcbbbb8d32b4"},
    {19,4,false,false,false,179,"a9f40b3dde686697b652aaa02181253863d9901051d92b0721b41511e0ff78e0"},
    {20,4,false,false,true,208,"be32c798a182e3f4fdf5251cf3ad9a8d08f9171c6315f179247f81db3dee6aee"},
    {19,4,false,true,false,180,"02a5a43d9564a08e7cb7136715b5d0951f57b49a60ee5b85b00f2710ae4173aa"},
    {20,4,false,true,true,209,"b7270e78e12e8349dbe909739187f92b8852bc15b5c39bf15cf887f67372300e"},
  };
  for(unsigned i = 0; i < sizeof punches/sizeof punches[0]; i++) {
    state->melee = (MeleeScene){
      .hero=F_GOKU, .enemy=F_KAIWAREMAN, .heroCard={5,5,1}, .enemyCard={1,2,4},
      .hp=80, .ki=12, .power=416, .enemyHp=45, .enemyMaxHp=45,
      .stage=EARTH_SEA_STAGE, .enemyAttacks=punches[i].enemy, .grounded=punches[i].grounded,
      .grade=punches[i].grade, .damage=37, .powerStrike=true,
      .move=melee_move(punches[i].action,punches[i].hit,punches[i].grade)
    };
    CHECK(can_draw_melee(&state->melee));
    state->meleeFrames = melee_duration(&state->melee);
    CHECK(state->meleeFrames == punches[i].frames);
    check_sequence(&game,state->meleeFrames,punches[i].digest);
    CHECK(!state->meleeFrames && !memcmp(&beforeLanding,&state->rng,sizeof beforeLanding));
  }
  /* Frame hashes through the page switch. Each set starts from the
   * same encounter. Only pass taps inside the message input window. */
  static const struct {
    bool ground;
    struct { unsigned grade, press, duration; const char *digest; } shots[5];
  } kicks[] = {
    /* Five hits in flight */
    {false,{
      {4,104,180,"b8c46e5905cf61c2add9791de563d84eed9d196836a3c18279fb91f1c4386f3e"},
      {4,112,185,"13b98c74a79dd09fcd05e8a08a5c04e23e306d76cde801c9c2d3cafbea8af301"},
      {4,113,186,"472f52b1260b9898a80b3a993248e40751f7a452b989a5086ef286d0c8482fd9"},
      {4,113,186,"c254501e44e4464a510629791f4ca89a93afbc72f06fceaaa475b39967d0f827"},
      {4,113,186,"c0ecf818c0e553b7dee88b4e72e84142a5c9dd105b48f73495b3329496c41ba0"},
    }},
    /* Five hits on the ground */
    {true,{
      {4,104,180,"ccacd77f40216d751e9ccbae8a23294dd3881dc7f692d356437e3ecc03ca0057"},
      {4,112,185,"8e30c433441e4d9f5445bbdabe72fb783cc257bd95d30d4957afc92ba689ea7d"},
      {4,113,186,"9a33609577c4d998302074ec59d750f8cebb9fda013b1fd96e69c1133daa3da1"},
      {4,113,186,"42c226a819dc9a8bba5abd7de6f9e1ec3495968597b6f3f474dd13793bf40020"},
      {4,113,186,"06f564d51cd05d2442fde336f00847c57e646486b6309ffe6d81b7c512d141e5"},
    }},
    /* Guard, hit, dodge and two hits in flight */
    {false,{
      {1,0,137,"67805bd2773447da5b7d7213b4be77e011a4e8474dcdeed6aabcfd7e95c19cf2"},
      {4,102,179,"d9a407446d859940c06772a3026b2ff0d5043a1204b131143b320fdfae2d10b3"},
      {5,0,191,"71746a97770b8dd8789717e704403104364229ae9a5d6922c67c0fe92afaa937"},
      {4,115,187,"c6b38edc93a04c737360b322cea616be78bd4892dcea42e3357fd3f46027e497"},
      {4,96,177,"8d5cfdccf2e9cc6f53acc45302d2a013924a72048f9fc6af97d7b0188f96aaaa"},
    }},
    /* The same sequence on the ground */
    {true,{
      {1,0,137,"e2e5b207a97cc0b385d9a6178a12d30e59528a1186a6cbba4c9f3bfe1f58b130"},
      {4,102,179,"dbcb27cb14b66cb07150f8450036db986a75dd75f75c5d78df873441c33d4989"},
      {5,0,220,"1759087e6a72a46360863be887377cbeccdfa403c2e9f54ff8fa72a6638bba6b"},
      {4,102,179,"d6c4f8647306a6dec5eb98c089dc4c10aa9de258e7a0feb30db306d0bab3cd75"},
      {4,92,175,"72d004cc51ddd63ea9b9c940c7ad2b9f9f0d221b2873c966c8dd36533e5e0ab6"},
    }},
    /* Five guards */
    {false,{
      {1,0,137,"67805bd2773447da5b7d7213b4be77e011a4e8474dcdeed6aabcfd7e95c19cf2"},
      {1,0,137,"20549a76a424572f2909264ecb1725a5ff599f3e2d66fc011ecaf03f76c7df80"},
      {1,51,128,"a989f7334e90163e5025f2ed425606b71b765f159a3f7a4b12c631e40aac3d21"},
      {1,60,134,"be592199ae79876cd3594cc2abb500aafa8d21175fe6a5f723425fc351d43ae9"},
      {1,62,135,"bd0f885f9a3759d954e90df8e4621df7b7f037bbe57f9f5134f891e3d627361a"},
    }},
    /* Five dodges */
    {false,{
      {5,104,182,"32bc334881fda0939012875f64f8c928c3cf8d24212aa6981ee93bfd27848eaa"},
      {5,0,191,"20f7d9f26a3bb5e3c665ee1a049683d5e5633e8f6c827a0fffba1c3b975bbf4c"},
      {5,100,180,"0afe5f2620fb86f745dad8c2e6440ea174f4122bb3193c0da574ef7a8c51f3e3"},
      {5,0,191,"20f7d9f26a3bb5e3c665ee1a049683d5e5633e8f6c827a0fffba1c3b975bbf4c"},
      {5,114,188,"520c07532a52e81db7d8e5ae6ba7579bd1fb88cd91e82a652c0347fce469e16c"},
    }},
    /* Five light hits */
    {false,{
      {2,72,157,"c34d7400172ee6f514c373e28a2fe79ec31a059d49f3b029b3f75c16b8606bc5"},
      {2,75,158,"06ec188a3cbc0aa0c7d746c8c0afc284a689200db93f855544ab43b88d90185a"},
      {2,87,163,"54790af41856e762a6fb940e2aab53a43d211331481f00218614b77100d2847d"},
      {2,80,160,"8844124254d25b1a6d36fd1ca10b3af92eb46fc0a03fa5b436428256621f0614"},
      {2,89,164,"f9a80d3db0ab6a5fffde671000172a6d5854dc27a3a526866aacdfcc92dbc36c"},
    }},
  };
  for(unsigned set = 0; set < sizeof kicks/sizeof kicks[0]; set++) {
    state->melee = (MeleeScene){
      .hero=F_GOKU, .enemy=F_KAIWAREMAN, .heroCard={5,5,1}, .enemyCard={1,2,4},
      .hp=80, .ki=12, .power=416, .enemyHp=45, .enemyMaxHp=45,
      .stage=EARTH_SEA_STAGE, .grounded=kicks[set].ground, .damage=37, .groupKick=true
    };
    for(unsigned i = 0; i < 5; i++) {
      unsigned grade = kicks[set].shots[i].grade;
      state->melee.grade = grade;
      state->melee.move = melee_move(kicks[set].ground ? 15 : 14,grade != 5,grade);
      state->melee.confirmTick = 0;
      state->meleeFrames = melee_duration(&state->melee);
      check_sequence_input(&game,kicks[set].shots[i].duration,kicks[set].shots[i].press,
                           kicks[set].shots[i].digest);
      CHECK(state->melee.confirmTick == kicks[set].shots[i].press && !state->meleeFrames);
      CHECK(melee_duration(&state->melee) == kicks[set].shots[i].duration);
      CHECK(!memcmp(&beforeLanding,&state->rng,sizeof beforeLanding));
      state->melee.cameraOffset = next_kick_offset(&state->melee);
    }
  }
  CHECK(next_kick_offset(&(MeleeScene){.move=GUARDED_KICK}) == 256);
  CHECK(next_kick_offset(&(MeleeScene){.move=FLYING_KICK_DODGE,.cameraOffset=96}) == 352);
  unsigned experience = state->party.heroes[0].experience;
  CHECK(step_field_game(&game, confirm) && fight->menu.step == CHOOSE_CARD);
  CHECK(step_field_game(&game, (FieldControls){.direction=FACE_RIGHT}));
  CHECK(fight->menu.cursor == 1);
  CHECK(step_field_game(&game, (FieldControls){.direction=FACE_NONE,.leave=true}));
  CHECK(fight->menu.step == CHOOSE_HERO && fight->hand.count == HAND_SIZE);
  for(unsigned step = 0; step < 24 && fight->phase != VICTORY; step++) {
    CHECK(step_field_game(&game, confirm));
    CHECK(render_field_game(&game, screen));
  }
  CHECK(fight->phase == VICTORY && fight->rewards.experience == 7);
  CHECK(step_field_game(&game, confirm) && fight->phase == NO_BATTLE);
  CHECK(game.field.player.flying && game.field.player.stopped && game.field.player.position.y == 2444);
  CHECK(state->party.heroes[0].experience == experience+7 && state->party.hand.count == HAND_SIZE);

  CHECK(start_field_game(&game));
  FieldParty initial = state->party;
  WorldPoint land = game.field.player.position;
  unsigned victories = 0, retreats = 0, escapes = 0, failures = 0;
  bool partyCliff = false, partyWater = false, testedShockwave = false;
  unsigned exchanges = 0, replies = 0, powerAttacks = 0, groupKicks = 0;
  static const unsigned groups[] = {0,1,2,3,4,10,11,12};
  for(unsigned i = 0; i < sizeof groups/sizeof groups[0]; i++) {
    for(unsigned seed = 0; seed < 64; seed++) {
      state->party = initial;
      state->rng = (RandomStreams){seed*1001,seed*373};
      bool testCliff = i == 0 && seed%2 == 1;
      bool overWater = i < 3 && !testCliff;
      game.field.player.position = overWater ? ocean : land;
      game.field.player.flying = overWater;
      CHECK(start_field_battle(&game, groups[i]));
      /* Boost group zero across all rolls so both power punches and
       * ordinary heavy hits occur on the coast. */
      if(groups[i] == 0) fight->enemies.slots[0].power = 10000;
      CHECK(render_field_game(&game, screen));
      if(seed%4 == 0 && fight->phase == ENTER_COMMANDS) {
        CHECK(step_field_game(&game, (FieldControls){.direction=FACE_NONE,.escape=true}));
        if(state->failedEscape) failures++;
      }
      for(unsigned step = 0; step < 180 && fight->phase < VICTORY; step++) {
        FieldControls action = confirm;
        action.autoFight = fight->phase == ENTER_COMMANDS;
        CHECK(step_field_game(&game, action));
        if(state->counterFrames) {
          CHECK(state->last.countered && state->counter.defeated == state->last.reactionHit.defeated);
          CHECK(state->meleeFrames && !state->rushFrames && !state->closeUpFrames);
          CHECK(state->counter.enemyAttacks != state->melee.enemyAttacks);
          CHECK(state->counter.damage == state->last.reactionDamage.damage);
          CHECK(state->counterFrames == counter_duration(&state->counter));
          if(!replies++) {
            Encounter before;
            memcpy(&before,fight,sizeof before);
            RandomStreams rolls = state->rng;
            unsigned frames = state->counterFrames;
            while(state->meleeFrames) CHECK(step_field_game(&game,(FieldControls){0}));
            CHECK(state->counterFrames == frames && render_field_game(&game,screen));
            CHECK(step_field_game(&game,(FieldControls){.leave=true}));
            CHECK(!state->counterFrames && !memcmp(&before,fight,sizeof before));
            CHECK(!memcmp(&rolls,&state->rng,sizeof rolls));
          }
        }
        if(state->rushFrames) {
          CHECK(state->last.followedUp);
          CHECK((state->rush.source != AFTER_MELEE) == (state->last.move.id != 0));
          if(state->rush.source != AFTER_MELEE) {
            CHECK(state->last.move.id == (state->melee.shockwave ? 1 : 5));
            CHECK(state->beamFlightFrames == beam_flight_duration(&state->melee));
            CHECK(state->beamFlightFrames && state->melee.beamFollowUp);
          }
          CHECK(state->rush.enemyAttacks == (state->last.actor.side == ENEMY_TURN));
          CHECK(state->rush.damage == state->last.reactionDamage.damage);
          CHECK(state->rush.defeated == state->last.reactionHit.defeated);
          CHECK(state->rushFrames == follow_rush_duration(&state->rush));
          CHECK((state->closeUpFrames != 0) == (battle_flyer(state->rush.actor) != FLYER_COUNT));
        }
        if(state->meleeFrames) {
          const TurnResult *turn = &state->last;
          unsigned slot = turn->actor.slot;
          unsigned level = turn->actor.side == ALLY_TURN ? fight->heroes[slot].level :
                                                            fight->enemies.slots[slot].level;
          unsigned base = basic_action(EARTH_FIELD,battle_surface(&game.terrain.map,game.field.player.position),
                                       level,turn->accuracy.attacker.card.attack,game.field.player.flying,
                                       turn->actionRoll);
          CHECK(state->melee.groupKick == (fight->targets.count > 1));
          if(fight->nextTarget == 1) CHECK(!state->melee.cameraOffset);
          if(fight->targets.count > 1) {
            CHECK(state->basicAction == (game.field.player.flying ? 14 : 15));
            CHECK(!turn->followedUp && !turn->countered);
            groupKicks |= turn->moreTargets ? 1 : 2;
          } else {
            CHECK(state->basicAction == finish_basic_action(base,game.field.player.flying,false,
                                                          &turn->accuracy,turn->actionRoll));
          }
          CHECK(state->melee.powerStrike == (state->basicAction >= 19));
          if(state->melee.powerStrike) {
            CHECK(!state->impactFrames && !state->landingFrames);
            powerAttacks++;
          }
          CHECK(state->melee.move == melee_move(state->basicAction,turn->score != 0,turn->damage.grade));
          CHECK(state->melee.grounded == !game.field.player.flying);
          CHECK(state->melee.stage == state->landingStage && can_draw_melee(&state->melee));
          CHECK(cliff_impact(state->impact.view) ==
                (state->melee.move == SIDE_KICK || state->melee.move == DESCENDING_STRIKE ||
                 state->melee.move == CHASE_STRIKE || state->melee.move == DOUBLE_STRIKE ||
                 state->melee.move == BODY_CHARGE || state->melee.move == DROP_STRIKE));
          CHECK(state->meleeFrames == melee_duration(&state->melee));
          CHECK(state->melee.heroCard.attack == (state->allyTarget ? turn->accuracy.target.card.attack :
                                                                    turn->accuracy.attacker.card.attack));
          CHECK(state->melee.enemyCard.attack == (state->allyTarget ? turn->accuracy.attacker.card.attack :
                                                                     turn->accuracy.target.card.attack));
          if(!state->melee.groupKick && state->melee.stage < KAI_HOUSE_STAGE)
            CHECK(state->introFrames == attack_intro_duration(state->attackPanel));
          CHECK(state->melee.enemyAttacks == state->allyTarget && render_field_game(&game,screen));
          CHECK(melee_is_dodge(state->melee.move) == !state->last.score);
          CHECK(melee_is_guard(state->melee.move) == (state->last.score && state->last.damage.grade < 2));
          if(!melee_has_landing(state->melee.move)) {
            CHECK(!state->impactFrames && !state->landingFrames);
            CHECK(state->melee.damage == state->last.damage.damage);
            CHECK(step_field_game(&game,(FieldControls){.leave=true}));
            CHECK(!state->meleeFrames && !state->closeUpFrames && !state->counterFrames);
          }
          exchanges++;
        }
        if(state->impactFrames) {
          CHECK(state->last.damage.grade == 4 && state->impactFrames == IMPACT_FRAMES);
          impacts++;
          if(state->landingFrames) {
            unsigned target = state->last.target;
            CHECK(state->allyTarget == (state->last.actor.side == ENEMY_TURN));
            CHECK(state->fallingFighter == (state->allyTarget ? fight->heroes[target].type
                                                               : fight->enemies.slots[target].type));
            landings[state->allyTarget]++;
          }
          bool newScene = state->allyTarget
            ? (cliff_impact(state->impact.view) ? !partyCliff : !partyWater)
            : landings[0] == 1;
          if((state->landingFrames && newScene) ||
             (state->closeUpFrames && (!combinations || checked < 2))) {
            unsigned queued = state->closeUpFrames;
            Encounter snapshot;
            memcpy(&snapshot,fight,sizeof snapshot);
            RandomStreams rolls = state->rng;
            if(queued) combinations++;
            unsigned melee = state->introFrames+state->meleeFrames;
            for(unsigned tick = 0; tick < melee; tick++)
              CHECK(step_field_game(&game,(FieldControls){0}));
            CHECK(!state->meleeFrames && state->impactFrames == IMPACT_FRAMES);
            bool coast = state->landingFrames && state->impact.view == EARTH_WATER;
            bool cliff = state->landingFrames && cliff_impact(state->impact.view);
            CHECK(state->sceneLoadFrames == (coast ? 33u : cliff ? 27u : 0u));
            unsigned dive = state->sceneLoadFrames+IMPACT_FRAMES;
            for(unsigned tick = 0; tick < dive; tick++)
              CHECK(step_field_game(&game,(FieldControls){0}));
            CHECK(!state->impactFrames && state->closeUpFrames == queued);
            CHECK(state->sceneLoadFrames == (coast || cliff ? 31u : 0u));
            while(state->sceneLoadFrames) CHECK(step_field_game(&game,(FieldControls){0}));
            if(state->landingFrames) {
              if(state->allyTarget && state->impact.view == EARTH_CLIFF) partyCliff = true;
              if(state->allyTarget && state->impact.view == EARTH_WATER) partyWater = true;
              unsigned duration = cliff_impact(state->impact.view)
                ? cliff_duration(state->fallingFighter,state->allyTarget)
                : landing_duration(state->landingStage,state->fallingFighter,state->allyTarget);
              CHECK(state->landingFrames == duration && state->landingStage < LANDING_STAGES);
              CHECK(render_field_game(&game,screen));
              for(unsigned tick = 0; tick < duration; tick++)
                CHECK(step_field_game(&game,(FieldControls){0}));
              CHECK(!state->landingFrames && state->closeUpFrames == queued);
              CHECK(!memcmp(&snapshot,fight,sizeof snapshot));
              CHECK(!memcmp(&rolls,&state->rng,sizeof rolls));
            }
          } else {
            CHECK(step_field_game(&game,(FieldControls){.leave=true}));
            CHECK(!state->meleeFrames && !state->impactFrames && !state->landingFrames && !state->closeUpFrames);
          }
        }
        if(state->closeUpFrames && state->melee.beamFollowUp) {
          CHECK(state->last.followedUp && state->closeUpFrames == FOLLOW_UP_FRAMES+BEAM_TO_CLOSE_UP);
          if(state->melee.shockwave && !testedShockwave) {
            static FieldGame trial;
            trial = game;
            FieldBattle *shot = &trial.battle;
            FieldControls idle = {.direction=FACE_NONE};
            while(shot->introFrames || shot->beamFrames || shot->beamFlightFrames)
              CHECK(step_field_game(&trial,idle));
            static const FieldScreen black = {0};
            for(unsigned i = 0; i < BEAM_TO_CLOSE_UP; i++) {
              CHECK(render_field_game(&trial,screen) && !memcmp(screen,black,sizeof screen));
              CHECK(step_field_game(&trial,idle));
            }
            CHECK(shot->closeUpFrames == FOLLOW_UP_FRAMES);
            for(unsigned i = 0; i < FOLLOW_UP_FRAMES; i++) {
              CHECK(render_field_game(&trial,screen));
              CHECK(step_field_game(&trial,idle));
            }
            CHECK(!shot->closeUpFrames && render_field_game(&trial,screen));
            testedShockwave = true;
          }
        } else if(state->closeUpFrames && state->closeUp == FLY_GOKU && checked < 2) {
          CHECK(state->last.followedUp && state->closeUpFrames == FOLLOW_UP_FRAMES);
          /* The close-up can be queued during an announcement or
           * Taiyōken, or a transfer after landing. Compare visible frames. */
          while(state->introFrames || state->flareFrames || state->sceneLoadFrames)
            CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE}));
          CHECK(state->closeUpFrames == FOLLOW_UP_FRAMES);
          Encounter before;
          memcpy(&before,fight,sizeof before);
          RandomStreams rolls = state->rng;
          if(!checked) {
            /* tests/follow-up.inputs, frames 5064 through 5149. */
            check_sequence(&game,FOLLOW_UP_FRAMES,
              "810cdc614909c819b45ebbe4e94c07c24277eb28f8d5f61faf06ff67d505730d");
            if(state->rushFrames) {
              CHECK(state->rush.actor == F_GOKU && render_field_game(&game,screen));
              CHECK(step_field_game(&game,(FieldControls){.leave=true}));
            }
          } else CHECK(step_field_game(&game,(FieldControls){.leave=true}));
          CHECK(!state->closeUpFrames && !state->rushFrames && !memcmp(&before,fight,sizeof before));
          CHECK(rolls.first == state->rng.first && rolls.second == state->rng.second);
          checked++;
        }
      }
      if(fight->phase == VICTORY) victories++;
      else if(fight->phase == PARTY_ESCAPED) escapes++;
      else if(fight->phase == ENEMY_FLED) retreats++;
      else CHECK(fight->phase == DEFEAT);
      bool lost = fight->phase == DEFEAT;
      CHECK(step_field_game(&game, confirm) && fight->phase == NO_BATTLE);
      if(lost) {
        CHECK(game.opening == GAME_OVER);
        CHECK(start_field_game(&game));
      }
    }
  }
  CHECK(groupKicks == 3);
  CHECK(testedShockwave && partyCliff && partyWater && exchanges && replies && powerAttacks);
  CHECK(victories && retreats && escapes && failures && impacts && landings[0] && combinations && checked == 2);
}

/* Hash the sequence of lowercase RGB frame digests so the test needs
 * no external image files. */
static void check_sequence_presses(FieldGame *game, unsigned frames, unsigned first, unsigned second,
                                   const char *expected) {
  static FieldScreen screen;
  static uint8_t hashes[1025*64+1];
  char digest[65];
  CHECK(frames <= 1025);
  for(unsigned tick = 0; tick < frames; tick++) {
    CHECK(render_field_game(game,screen));
    dbz_sha256(&screen[0][0][0],sizeof screen,(char *)hashes+64*tick);
    CHECK(step_field_game(game,(FieldControls){.direction=FACE_NONE,.interact=tick+1 == first || tick+1 == second}));
  }
  dbz_sha256(hashes,frames*64,digest);
  if(strcmp(digest,expected)) fprintf(stderr,"Expected sequence %s, got %s\n",expected,digest);
  CHECK(!strcmp(digest,expected));
}

static void test_cloud_flight(void) {
  static FieldGame game;
  CHECK(start_title(&game) && game.opening == CLOUD_FLIGHT);
  /* Frames 190–1214, then 1215–1726 up to the idle demo transition. */
  check_sequence(&game,1025,"e261bb16427bca709e6e7b61992bfecadecc08ca59c5998e1256dad36ffdee8a");
  CHECK(game.opening == TITLE_SCREEN && !game.openingTick);
  check_sequence(&game,512,"2741cc9dac91d56612b0f9c1739869133515c2f07c2ba48c031b3482cba32e9f");
  CHECK(game.opening == TITLE_RECAP);
  /* All 3,543 recap frames followed by the next set of clouds. */
  check_sequence(&game,1025,"cb11ed817cf18b8ac04933459c1db9596fcf1d448e51adce6e724000bf42f9c7");
  check_sequence(&game,1025,"d83aac0d651f019d179d6d5b8fb0e8aaa426665f3461d786a3c3765601f9c7f9");
  check_sequence(&game,1025,"30954af4365f43f2ba72e9004dedca128fad0b3e26a168792a20ef8621da97dc");
  check_sequence(&game,468,"bf8fcaedbd0e585717c3d2cae0fc495c905fb5aa27aaf2a1fb7296fe70b4abe4");
  CHECK(game.opening == CLOUD_FLIGHT && !game.openingTick);
  check_sequence(&game,30,"25e4f298a69a59f9bffe2d4fbdcfde963c092151f3afccb9da8b1fd340306a4c");
}

/* Cartridge captures with tests/start-game.inputs, skipping the flight. */
static void test_opening(void) {
  static FieldGame game;
  static FieldScreen screen;
  Battery battery = {0};
  const FieldControls confirm = {.interact=true}, idle = {0};
  static const struct { int frame; const char *hash; } samples[] = {
    {340,"358d05b6fb7de4e2240e77ffce5ce824f66bbcb090b3e5ea99b6a9241614bf5e"},
    {370,"ce4e180604a7f67d2c5dbf3e02584da386cc53977c0ba1cee8ea239000aa0c56"},
    {380,"22c06d819fcdcc62776d421154de3f4f0e55e479dc43e26e2b73200619c52e3a"},
    {390,"d948ede32a124bc9826cf4ac97d39d80a34aed491444014921df3f85c4fb5904"},
    {410,"027a1d71fc4401aa9e0cd8c9540e5937aa5e1ce2ed132b83f0256486f7dc4ce6"},
    {450,"4b497785370fd106f7e8b70511dbfcd98aafd3f9dfb0116ec882b15beb0e94b0"},
    {500,"12e545acfee4cd9f7cdf5d3c7231dbea876d7a88ba6065915fbe7ba901de7023"},
    {510,"6d5aca44ad7dda2370b8158e10f1e1fe257439ee28aebe30f1a43b5ceef5f4d6"},
    {630,"8dcdf9fb946acdf5451e20aecd3da2805ec9978278ea577b47efe0a6b862ad8d"},
    {650,"ea0c529404180a47b9b293a89af2d1694c506340b5be10baebabb31d3e15b926"},
    {710,"57b31e49927e57ec0610bb5485e7d5223b9733170d504c2499d14cd81a8b7227"},
    {720,"3e302e2150ba1a9884ef3ac4e42eb0fb183f66712ddc6c51bce208cbcfc39031"},
    {800,"875224dbb168882bf79f888edd5cc8f3b1bb744a2cbf24cc2540b1a5bb95b089"},
    {880,"49e70542cbae1d45f1c0020fb6b3b7390c8acd471e4aa5346fdb283fe1d5a968"},
    {940,"dd00bf959b843dc29352f7294a9e436d16937b23ebfbe9a76f1a437faf3cb8a4"},
    {970,"c08e3a1cc1fd8aa83750f27d74ee717b5e255f501f048ffba21b7dfac3f51cd0"},
    {1000,"e04f482ae022a6c81602e6044de5a7767bf33a88d6a638185030c46a7a60d698"},
    {1100,"88b64efcac437babc12aea87e92fef1de59fb87358b3c34f03220ec670475015"},
    {1180,"0e4c34702f3168e0ea65fcaba60146e1f9feed890c670787605f24af4f4f62fd"},
    {1280,"9ae9e342190c004b2bcf963e33d85309a5e98ff3c0ec1f565c45c9cda61a2933"},
    {1480,"82a45c1ea9cf97fbe1b190da604d3ea7606db340656e481be1c069bd508ef5ca"},
    {1510,"b779407223b4bf618f37610085c0a887ba1864b6f320e0709587f16e21dcfd65"},
    {1530,"35f8e60a5ea35389204608693e892ff4c224feefe58b72f0bf7bf2a0b82a3b31"},
    {1590,"382dfd9753b943b1ce22ac3cceb395cd94194ca2f72fd02a2445871fec2bdeab"},
  };
  CHECK(start_title(&game));
  CHECK(!save_field(&game,&battery,0));
  CHECK(step_field_game(&game,confirm) && game.opening == TITLE_SCREEN);
  unsigned sample = 0;
  for(int frame = 336; frame <= 1594; frame++) {
    if(frame == 600) frame = 630;
    if(frame == 1500) frame = 1506;
    bool advance = frame == 630 || frame == 900 || frame == 1200 || frame == 1506;
    if(frame != 336) CHECK(step_field_game(&game,advance ? confirm : idle));
    CHECK(render_field_game(&game,screen));
    if(sample < sizeof samples/sizeof samples[0] && samples[sample].frame == frame)
      check_screen(&game,samples[sample++].hash);
  }
  CHECK(sample == sizeof samples/sizeof samples[0]);
  CHECK(step_field_game(&game,idle) && game.opening == PLAYING);
  check_screen(&game,"98b76bbdb01d5a85fe382c3cf0f951342e721b9c0cb6a39b2dac93404744b629");
  CHECK(save_field(&game,&battery,0));
  CHECK(start_title(&game));
  CHECK(load_field(&game,&battery,0) && game.opening == PLAYING);
}

/* Action $2A with fighter 55, through the last diamond frame. */
static void test_frieza_charge(void) {
  static uint8_t screen[168][256][3];
  uint8_t hashes[64*FRIEZA_CHARGE_FRAMES+1];
  for(unsigned tick = 0; tick < FRIEZA_CHARGE_FRAMES; tick++) {
    CHECK(draw_frieza_charge(screen,tick));
    dbz_sha256(&screen[0][0][0],sizeof screen,(char *)hashes+64*tick);
  }
  CHECK(!draw_frieza_charge(screen,FRIEZA_CHARGE_FRAMES));
  char digest[65];
  dbz_sha256(hashes,sizeof hashes-1,digest);
  CHECK(!strcmp(digest,"1e4cfd7c7179624c4ffb1fe9d4506e28bbeff9e42d0a1824cbadc5a4cbef6f54"));
}

int main(void) {
  test_flight_pursuit();
  test_frieza_charge();
  test_cloud_flight();
  test_opening();
  test_title_choice();
  test_load_menu();
  test_field_saves();
  test_cave_player();
  test_ship_doors();
  test_exploding_chests();
  test_cave_trap();
  test_cave_impostor();
  test_popo_rescue();
  test_raditz_routes();
  test_field_player();
  test_field_training();
  test_medical_machine();
  test_resident_trades();
  test_counters();
  test_repeat_sale();
  test_shop_speed();
  test_field_shop();
  test_field_recovery();
  check_flight_deal(false);
  check_flight_deal(true);
  test_extended_impact();
  test_kamehameha();
  test_attack_transition();
  test_attack_intro();
  test_attack_text();
  test_follow_up_art();
  test_melee_panel();
  test_impact_art();
  test_damage_digits();
  test_falling_fighters();
  test_namek_water();
  test_field_scenery();
  test_field_battles();
  test_hand_items();
  test_game_over();
  test_required_fighter();
  test_awakening_speech();
  test_frog_card();
  test_radar_menu();
  test_flight_card();
  test_field_commands();
  test_field_stats();
  test_dende_command();
  test_fighter_pages();
  test_battle_settings();
  test_scouter_menu();
  test_bubbles_menu();
  test_porunga_menu();
  test_shenron_menu();
  test_launch_menu();
  test_copy_man();
  test_ginyu_rush();
  test_ape_punch();
  test_tail_menu();
  test_vegeta_card_menu();
  test_yajirobe_menu();
  test_piccolo_menu();
  test_grandpa_menu();
  test_battle_items();
  return 0;
}
