/* Compare Continue and the game-over scene with Rev 1. */
#include "engine/growth.h"
#include "engine/transformation.h"
#include "engine/roster.h"
#include "field_game.h"
#include "rom.h"
#include "snes.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(expr) do { if(!(expr)) { fprintf(stderr,"line %d: %s\n",__LINE__,#expr); exit(1); } } while(0)

static Facing movement(unsigned frame) {
  if(frame >= 1210 && frame < 1226) return FACE_RIGHT;
  if(frame >= 1240 && frame < 1256) return FACE_UP;
  if(frame >= 1260 && frame < 1290) return FACE_LEFT;
  if(frame >= 1290 && frame < 1322) return FACE_DOWN;
  return FACE_NONE;
}

typedef enum { WALK, CAVE_WALK, CAVE_CAPSULE, SEARCH_CAPSULE, FAST_CAPSULE, FULL_CAPSULE, REPLACE_CAPSULE, HEAL_CAPSULE,
               CRUISE, BOOST, CHANGE_ALTITUDE, DISCARD_CARD, KEEP_RADAR, PAGE_CARDS,
               DROP_LAST, CANCEL_DROP, LOCKED_USE, HEAL, RESTORE_KI, RESTORE_BOTH,
               CANCEL_HEAL, FULL_HEALTH, ATTACK_UP, DEFENSE_UP, MAKE_TECHNIQUE,
               CANCEL_UPGRADE, MAXED_OUT, SWAP_HAND, REDEAL, REDEAL_LATE } Route;

static bool hand_route(Route route) {
  return route >= ATTACK_UP && route <= REDEAL_LATE;
}

static unsigned use_frame(Route route) {
  return route == REDEAL_LATE ? 1500 : 1480;
}

static bool recovery_route(Route route) {
  return route == HEAL || route == RESTORE_KI || route == RESTORE_BOTH ||
         route == CANCEL_HEAL || route == FULL_HEALTH;
}

static FieldControls inventory_menu(unsigned frame, Route route) {
  FieldControls key = {.direction=FACE_NONE};
  key.menu = frame == 1200;
  if(frame == 1240 || frame == 1260) key.direction = FACE_UP;
  if(hand_route(route)) {
    if(frame == 1360) key.direction = FACE_DOWN;
    if(frame == 1530 && route != SWAP_HAND) key.direction = FACE_RIGHT;
    key.interact = frame == 1280 || frame == 1400 || frame == use_frame(route) ||
                   (frame == 1580 && route != CANCEL_UPGRADE && route != SWAP_HAND);
    key.leave = (frame == 1580 && route == CANCEL_UPGRADE) || (frame == 1640 && route == MAXED_OUT);
    return key;
  }
  if(recovery_route(route)) {
    if(frame == 1360 || (frame == 1530 && route != FULL_HEALTH)) key.direction = FACE_DOWN;
    key.interact = frame == 1280 || frame == 1400 || frame == 1480 ||
                   (frame == 1580 && route != CANCEL_HEAL) || (frame == 1620 && route == FULL_HEALTH);
    key.leave = route == CANCEL_HEAL && (frame == 1600 || frame == 1660);
    return key;
  }
  if(route == PAGE_CARDS) {
    if(frame == 1320) key.direction = FACE_UP;
    if(frame >= 1340 && frame <= 1520 && frame%20 == 0) key.direction = FACE_DOWN;
    key.interact = frame == 1280;
    key.leave = frame == 1580 || frame == 1650;
    return key;
  }
  if((frame == 1360 && route != DROP_LAST) || (route == KEEP_RADAR && frame == 1380) ||
     (route != LOCKED_USE && frame == 1440) || (route == CANCEL_DROP && frame == 1510)) key.direction = FACE_DOWN;
  if(route == CANCEL_DROP || route == LOCKED_USE) key.leave = frame == 1600 || frame == 1660;
  key.interact = frame == 1280 || frame == 1400 || frame == 1480 || frame == 1540;
  return key;
}

static FieldControls flight_menu(unsigned frame) {
  FieldControls key = {.direction=FACE_NONE};
  key.menu = frame == 1200 || frame == 1370 || frame == 1512;
  key.leave = frame == 1552;
  if(frame == 1230 || frame == 1250) key.direction = FACE_DOWN;
  key.interact = frame == 1270 || frame == 1400;
  return key;
}

static void check_deal(const PlayerHand *hand, const uint8_t *ram) {
  CHECK(hand->count == HAND_SIZE);
  for(unsigned i = 0; i < HAND_SIZE; i++) {
    const uint8_t *face = ram + 0x143 + 6*i;
    CHECK(hand->cards[i].attack == face[0]);
    CHECK(hand->cards[i].defense == face[1]);
    CHECK(hand->cards[i].suit == face[2]);
  }
}

static void compare_screen(Snes *snes, FieldScreen screen, unsigned frame) {
  static uint8_t pixels[512*480*4];
  snes_setPixels(snes,pixels);
  for(unsigned y = 0; y < FIELD_HEIGHT; y++)
    for(unsigned x = 0; x < FIELD_WIDTH; x++) {
      const uint8_t *p = pixels+8*(512*y+x);
      for(unsigned c = 0; c < 3; c++) {
        if(screen[y][x][c] != p[3-c]) {
          fprintf(stderr,"Frame %u at (%u,%u), channel %u: C %u, ROM %u\n",
                  frame,x,y,c,screen[y][x][c],p[3-c]);
          exit(1);
        }
      }
    }
}

/* Search twice with room, or decline or replace a card with a full bag. */
static FieldControls capsule_search(unsigned frame, Route route) {
  FieldControls key = {.direction=FACE_NONE};
  if(frame >= 1200 && frame < 1204) key.direction = FACE_UP;
  if((route == REPLACE_CAPSULE || route == HEAL_CAPSULE) && frame > 1510) {
    key.interact = frame == 1590 || frame == 1660 || frame == 1720 || frame == 1780;
    if(route == REPLACE_CAPSULE && frame == 1690) key.direction = FACE_DOWN;
    return key;
  }
  if(frame == 1210) key.menu = true;
  if(frame == 1510) {
    if(route == REPLACE_CAPSULE || route == HEAL_CAPSULE || route == FULL_CAPSULE) key.interact = true;
    else key.menu = true;
    return key;
  }
  if(frame == 1260 || frame == 1560) key.direction = FACE_DOWN;
  key.interact = (route == FAST_CAPSULE && (frame == 1314 || frame == 1605)) ||
                 frame == 1290 || frame == 1430 || frame == 1590 || frame == 1730;
  return key;
}

static void compare_continue(const uint8_t *rom, size_t size, Route route) {
  bool flying = route == CRUISE || route == BOOST;
  bool boost = route == BOOST;
  bool altitude = route == CHANGE_ALTITUDE;
  Snes *snes = snes_init();
  CHECK(rom && snes && snes_loadRom(snes,rom,size));
  static FieldGame game;
  static FieldScreen screen;
  Battery battery = {0};
  CHECK(start_field_game(&game));
  bool full = route == FULL_CAPSULE || route == REPLACE_CAPSULE || route == HEAL_CAPSULE;
  bool searching = route == SEARCH_CAPSULE || route == FAST_CAPSULE || full;
  if(route == CAVE_WALK) {
    /* Keep the Earth cave entrance in view through scrolling and reload. */
    game.field.player.position = (WorldPoint){856,916};
    game.field.camera.position = (WorldPoint){728,796};
  } else if(route == CAVE_CAPSULE) {
    /* The capsule at (344,600) starts four pixels beyond the left edge.
     * Its right half comes into view again as the player walks west. */
    CHECK(select_field_appearance(&game.look,2,-1,NULL,false));
    CHECK(load_saved_map(&game,(Arrival){2,{476,600},FACE_DOWN}));
    CHECK(game.field.camera.position.x == 348);
  } else if(searching) {
    CHECK(select_field_appearance(&game.look,2,-1,NULL,false));
    CHECK(load_saved_map(&game,(Arrival){2,{344,620},FACE_DOWN}));
    CHECK(game.objects.objects[3].id == 184);
    if(route == HEAL_CAPSULE) game.battle.party.heroes[0].hp = 3;
    if(full) {
      game.inventory.count = SUPPORT_CAPACITY;
      for(unsigned i = 0; i < SUPPORT_CAPACITY; i++)
        game.inventory.cards[i] = (SupportCard){i%10,support_attributes[i%10]};
    }
  }
  bool radar = route == KEEP_RADAR;
  bool paging = route == PAGE_CARDS;
  bool locked = route == LOCKED_USE;
  bool healing = recovery_route(route);
  if(healing) {
    game.battle.party.heroes[0].hp = route == FULL_HEALTH ? 80 : 3;
    game.battle.party.heroes[1].hp = 5;
    if(route == RESTORE_KI || route == RESTORE_BOTH) game.battle.party.heroes[1].ki = 1;
  }
  bool upgrade = hand_route(route);
  bool redeal = route == REDEAL || route == REDEAL_LATE;
  if(upgrade)
    for(unsigned i = 0; i < HAND_SIZE; i++)
      game.battle.party.hand.cards[i] = (BattleCard){route == MAXED_OUT && i == 1 ? 8 : i+1,7-i,i};
  bool inventory = upgrade || healing || paging || radar || locked || route == DISCARD_CARD ||
                   route == CANCEL_DROP || route == DROP_LAST;
  if(inventory) {
    game.inventory.count = route == DROP_LAST ? 1 : 10;
    for(unsigned i = 0; i < game.inventory.count; i++) {
      unsigned type = i == 2 ? CARD_DRAGON_RADAR : i;
      if(upgrade && i == 1) {
        type = route == DEFENSE_UP ? MAX_DEFENSE_CARD : route == MAKE_TECHNIQUE ? TECHNIQUE_CARD :
               route == SWAP_HAND ? CARD_TURTLE : redeal ? REDRAW_CARD : MAX_ATTACK_CARD;
      }
      if(locked && i == 1) type = CARD_KING_KAI;
      if(route == RESTORE_KI && i == 1) type = KI_10_CARD;
      if(route == RESTORE_BOTH && i == 1) type = FULL_RECOVERY_CARD;
      game.inventory.cards[i] = (SupportCard){type,support_attributes[type]};
    }
  }
  if(flying)
    for(unsigned i = 0; i <= 120; i++)
      CHECK(step_field_game(&game,(FieldControls){.direction=i>72?FACE_LEFT:FACE_NONE,.toggleFlight=i==0}));
  if(boost) control_flight(&game.field.player,&game.field.clock,(FlightInput){.boost=true});
  CHECK(save_field(&game,&battery,2));
  if(full) {
    /* Supply flags from a battle menu. Both versions must recompute
     * the field locks on Continue, before anyone opens the inventory. */
    SaveRecord record;
    CHECK(read_save(&battery,2,&record) == SAVE_PRIMARY);
    for(unsigned i = 0; i < SUPPORT_CAPACITY; i++) {
      CHECK(record.progress[2*i+1] == support_menu_traits(i%10,false,0));
      record.progress[2*i+1] = support_menu_traits(i%10,true,0);
    }
    CHECK(write_save(&battery,2,&record));
  }
  CHECK(snes_loadBattery(snes,battery.bytes,sizeof battery));
  CHECK(start_title(&game));
  FieldControls ok = {.direction=FACE_NONE,.interact=true}, idle = {.direction=FACE_NONE};
  CHECK(step_field_game(&game,ok));
  /* Start skips Nimbus. The cartridge processes the next Start 186
   * title ticks later, then uploads the new tile map during vblank. */
  for(unsigned i = 0; i < 186; i++) CHECK(step_field_game(&game,idle));
  CHECK(offer_continue(&game,&battery) && game.titleMenu.active);
  /* Continue, wrap upward to slot three, inspect its party. The
   * corresponding C inputs follow the visible cartridge updates. */
  WorldPoint at = {0};
  unsigned last = inventory ? 1610 : altitude ? 1620 : 1339;
  if(route == CAVE_CAPSULE) last = 1410;
  if(searching) last = route == HEAL_CAPSULE ? 1900 : 1799;
  if(healing || paging || locked || route == CANCEL_DROP) last = 1700;
  RandomStreams animationStart = {0};
  if(upgrade) last = route == SWAP_HAND ? 2200 :
                     route == CANCEL_UPGRADE || route == MAXED_OUT ? 1730 : 1900;
  for(unsigned frame = 0; frame <= last; frame++) {
    FieldControls command = inventory ? inventory_menu(frame,route) : altitude ? flight_menu(frame) : idle;
    if(route == CAVE_CAPSULE && frame == 1340) command.menu = true;
    if(searching) command = capsule_search(frame,route);
    Facing direction = altitude || inventory || searching ? command.direction : movement(frame);
    snes_setButtonState(snes,1,0,command.leave);
    snes_setButtonState(snes,1,3,frame == 320 || frame == 540 || frame == 601);
    snes_setButtonState(snes,1,7,frame == 580 || direction == FACE_RIGHT);
    snes_setButtonState(snes,1,4,frame == 690 || direction == FACE_UP);
    snes_setButtonState(snes,1,5,frame == 900 || frame == 930 || direction == FACE_DOWN);
    snes_setButtonState(snes,1,6,direction == FACE_LEFT);
    snes_setButtonState(snes,1,8,frame == 720 || frame == 960 || command.menu || command.interact);
    snes_runFrame(snes);
    int16_t samples[2*534];
    snes_setSamples(snes,samples,533);
    if(frame < 542) continue;
    if(redeal && frame == use_frame(route)+4) {
      const uint8_t *r = snes->ram;
      CHECK(r[0x51] == 2);
      animationStart = (RandomStreams){r[0x2f]+256*r[0x30],r[0x31]+256*r[0x32]};
    }
    if(frame > 542) {
      FieldControls key = frame == 581 ? (FieldControls){.direction=FACE_RIGHT} : idle;
      if(frame == 602 || frame == 721 || frame == 961) key = ok;
      if(frame == 691) key.direction = FACE_UP;
      if(frame == 901 || frame == 931) key.direction = FACE_DOWN;
      /* The field updates coordinates on the next tick and presents
       * the new scroll and sprites on the following video frame. */
      if(searching && frame >= 1202) key = capsule_search(frame-2,route);
      else if(inventory && frame >= 1202) key = inventory_menu(frame-2,route);
      else if(altitude && frame >= 1202) key = flight_menu(frame-2);
      else if(frame >= 1212) key.direction = movement(frame-2);
      if(route == CAVE_CAPSULE && frame == 1342) key.menu = true;
      CHECK(step_field_game(&game,key));
      if(upgrade) {
        /* Match only the starting seeds. The C player presents the
         * input two frames later and computes all five cards itself. */
        if(redeal && frame == use_frame(route)+6) {
          CHECK(game.bag.mode == BAG_CHANGING_HAND && !game.bag.dealDelay);
          CHECK(game.bag.change.elapsed == 0);
          game.battle.rng = animationStart;
        }
        if(redeal && frame == use_frame(route)+6+REDRAW_DEAL_TICK) {
          CHECK(game.bag.change.elapsed == REDRAW_DEAL_TICK);
          check_deal(&game.battle.party.hand,snes->ram);
        }
        if(frame == 1560 && route < SWAP_HAND) CHECK(game.bag.change.slot == 1);
        if(frame == 1610 && route == MAXED_OUT) CHECK(game.bag.mode == BAG_HAND_WARNING);
        if(frame == last) {
          bool used = route != CANCEL_UPGRADE && route != MAXED_OUT;
          CHECK(game.inventory.count == (used ? 9 : 10));
          if(used) CHECK(game.bag.mode == BAG_CLOSED && !game.fieldMenu);
          if(route == CANCEL_UPGRADE) CHECK(game.bag.mode == BAG_ACTION);
          if(route == MAXED_OUT) CHECK(game.bag.mode == BAG_HAND && game.bag.change.slot == 1);
          CHECK(game.battle.party.hand.count == HAND_SIZE);
          if(redeal) check_deal(&game.battle.party.hand,snes->ram);
          else for(unsigned i = 0; i < HAND_SIZE; i++) {
            BattleCard card = game.battle.party.hand.cards[i];
            bool maxAttack = i == 1 && (route == ATTACK_UP || route == MAXED_OUT);
            CHECK(card.attack == (route == SWAP_HAND ? 7-i : maxAttack ? 8 : i+1));
            CHECK(card.defense == (route == SWAP_HAND ? i+1 : route == DEFENSE_UP && i == 1 ? 8 : 7-i));
            CHECK(card.suit == (route == MAKE_TECHNIQUE && i == 1 ? 5 : i));
          }
        }
      } else if(healing) {
        if(frame == 1520) CHECK(game.bag.mode == BAG_TARGET && game.bag.hero == 0);
        if(frame == 1560) CHECK(game.bag.hero == (route != FULL_HEALTH));
        if(frame == 1610 && route == FULL_HEALTH) CHECK(game.bag.mode == BAG_NO_EFFECT);
        if(frame == last) {
          const Hero *piccolo = &game.battle.party.heroes[1];
          bool used = route != CANCEL_HEAL && route != FULL_HEALTH;
          CHECK(game.inventory.count == (used ? 9 : 10));
          CHECK(piccolo->hp == (route == HEAL ? 55 : route == RESTORE_BOTH ? 77 : 5));
          CHECK(piccolo->ki == (route == RESTORE_KI ? 11 : 12));
          if(used) CHECK(game.bag.mode == BAG_CLOSED && !game.fieldMenu);
          if(route == CANCEL_HEAL) CHECK(game.bag.mode == BAG_BROWSE);
          if(route == FULL_HEALTH) CHECK(game.bag.mode == BAG_TARGET);
        }
      } else if(paging) {
        if(frame == 1498) CHECK(game.bag.slot == 8);
        if(frame == 1578) CHECK(game.bag.slot == 9 && game.inventory.count == 10);
        if(frame == 1610) CHECK(game.fieldMenu && game.battle.prompt.cursor == 3);
        if(frame == last) CHECK(!game.fieldMenu && game.bag.mode == BAG_CLOSED);
      } else if(inventory) {
        if(frame == 1530) CHECK(game.bag.mode == (radar || locked ? BAG_WARNING : BAG_DISCARD));
        if(frame == 1580 && (radar || locked || route == CANCEL_DROP)) {
          CHECK(game.bag.mode == BAG_ACTION && game.bag.secondChoice == !locked);
        }
        if(frame == last) {
          if(route == DROP_LAST) {
            CHECK(!game.inventory.count && game.bag.mode == BAG_CLOSED);
            CHECK(game.fieldMenu && game.battle.prompt.cursor == 0);
          } else if(locked || route == CANCEL_DROP) {
            CHECK(game.inventory.count == 10);
            CHECK(game.inventory.cards[1].type == (locked ? CARD_KING_KAI : HP_50_CARD));
            CHECK(game.fieldMenu && game.battle.prompt.cursor == 3);
          } else {
            CHECK(game.inventory.count == (radar ? 10 : 9));
            CHECK(game.inventory.cards[radar ? 2 : 1].type == CARD_DRAGON_RADAR);
            CHECK(game.bag.mode == (radar ? BAG_ACTION : BAG_BROWSE));
          }
        }
      } else if(searching) {
        if(frame >= 1200) {
          CHECK(game.flags[0] == snes->ram[0x170]);
          CHECK(game.objects.objects[3].kind == (snes->ram[0x1012]&31));
          CHECK(game.inventory.count == snes->ram[0x1b2]);
          CHECK(game.inventory.count == (full ? SUPPORT_CAPACITY : (frame >= 1440)));
          if(full) {
            /* The cartridge commits one frame before the displayed confirmation. */
            unsigned award = route == REPLACE_CAPSULE ? 1781 : route == HEAL_CAPSULE ? 1838 : UINT32_MAX;
            bool swapped = frame >= award;
            for(unsigned i = 0; i < SUPPORT_CAPACITY; i++) {
              unsigned type = swapped ? (i+1 == SUPPORT_CAPACITY ? REDRAW_CARD : (i+1)%10) : i%10;
              CHECK(type == snes->ram[0x100+2*i]);
              CHECK(support_menu_traits(type,false,0) == snes->ram[0x101+2*i]);
              if(frame == award) type = i%10;
              CHECK(game.inventory.cards[i].type == type);
              CHECK(game.inventory.cards[i].attributes == support_menu_traits(type,false,0));
            }
          } else if(game.inventory.count) {
            CHECK(game.inventory.cards[0].type == REDRAW_CARD);
            CHECK(game.inventory.cards[0].type == snes->ram[0x100]);
            CHECK(game.inventory.cards[0].attributes == snes->ram[0x101]);
          }
        }
        if(frame == last) {
          CHECK(!game.fieldMenu && !game.talk.visible && game.bag.mode == BAG_CLOSED);
          if(route == HEAL_CAPSULE) CHECK(game.battle.party.heroes[0].hp == 80);
        }
      } else if(altitude) {
        if(frame == 1300 || frame == 1430) CHECK(game.field.animating);
        if(frame == 1350) CHECK(game.field.player.flying && game.field.player.stopped);
        if(frame == last) CHECK(!game.field.player.flying && !game.field.animating && !game.fieldMenu);
      } else if(frame == 1211) {
        CHECK(game.opening == PLAYING && game.field.player.flying == flying);
        CHECK(!flying || game.field.player.stopped);
        CHECK(!flying || game.field.player.speed.x == (boost ? 4 : 2));
        at = game.field.player.position;
      } else if(frame == 1212) {
        CHECK(!game.returnFromSave && !game.returnFrame);
        CHECK(game.field.player.position.x > at.x);
      }
    }
    if(!inventory && !altitude && !searching && frame == 1221) {
      CHECK(save_field(&game,&battery,0));
      CHECK(load_field(&game,&battery,0));
    }
    CHECK(render_field_game(&game,screen));
    compare_screen(snes,screen,frame);
  }
  snes_free(snes);
}

/* Turn the opening battle in victory.inputs into a loss without
 * skipping the original battle result, fade or scene dispatcher. */
static void compare_game_over(const uint8_t *rom, size_t size, const char *path) {
  static FieldGame game;
  static FieldScreen screen;
  static unsigned buttons[7000];
  FILE *input = fopen(path,"r");
  CHECK(input);
  char line[128];
  unsigned start, duration, mask;
  while(fgets(line,sizeof line,input)) {
    if(line[0] == '#') continue;
    CHECK(sscanf(line,"%u %u %x",&start,&duration,&mask) == 3);
    CHECK(start < 7000 && duration <= 7000-start);
    for(unsigned i = 0; i < duration; i++) buttons[start+i] = mask;
  }
  fclose(input);
  Snes *snes = snes_init();
  CHECK(snes && snes_loadRom(snes,rom,size));
  unsigned first = 0;
  for(unsigned frame = 0; frame < 7000; frame++) {
    for(unsigned i = 0; i < 12; i++) snes_setButtonState(snes,1,i,(buttons[frame]>>i)&1);
    uint8_t *ram = snes->ram;
    if(frame == 3860) {
      /* Both heroes have one HP. Raise the enemy's HP and battle power. */
      ram[0xb03] = ram[0xb23] = 1;
      ram[0xb04] = ram[0xb24] = 0;
      ram[0xe03] = ram[0xe04] = 0x3f;
      ram[0xe07] = ram[0xe08] = 0xff;
    }
    snes_runFrame(snes);
    int16_t samples[534*2];
    snes_setSamples(snes,samples,533);
    if(!first && frame > 3860 && (ram[0x24]&127) == 13) first = frame+120;
    if(first && frame == first-60) break;
  }
  CHECK(first);
  /* Reuse the same loss and random stream for all six animation
   * variants. Only the selector at $82 changes on the cartridge. */
  int length = snes_saveState(snes,NULL);
  uint8_t *state = malloc(length);
  CHECK(state && snes_saveState(snes,state) == length);
  static const unsigned villains[] = {
    F_VEGETA, F_VEGETA75, F_FRIEZA1, F_FRIEZA2, F_FRIEZA3, F_FRIEZA4
  };
  for(unsigned variant = 0; variant < 6; variant++) {
    CHECK(snes_loadState(snes,state,length));
    CHECK(!snes->ram[0x82]);
    snes->ram[0x82] = variant;
    CHECK(start_field_game(&game));
    game.battle.rng.first = 0x2a27;
    game.objects.map = variant ? 9 : 0;
    game.battle.encounter.enemies.slots[0].type = villains[variant];
    CHECK(begin_game_over(&game));
    for(int frame = -59; frame < 831; frame++) {
      snes_runFrame(snes);
      int16_t samples[534*2];
      snes_setSamples(snes,samples,533);
      if(frame < 0) continue;
      if(frame) CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE}));
      CHECK(render_field_game(&game,screen));
      compare_screen(snes,screen,frame);
    }
    printf("Matched 831 game-over frames for fighter %u.\n",villains[variant]);
  }
  free(state);
  snes_free(snes);
}

/* Resume outside the Earth trainer, enter, speak across the counter,
 * choose Ki training and pick one of the two starting heroes. */
typedef enum { GOKU_TRAINING, PICCOLO_TRAINING, MISSED_TRAINING, LOW_KI_TRAINING, FIRST_MATCH } TrainingRoute;

static unsigned training_buttons(unsigned frame, TrainingRoute route) {
  if(frame == 320 || frame == 540 || frame == 601) return 8;
  if(frame == 580 || (route == PICCOLO_TRAINING && frame == 2000)) return 128;
  if(frame == 690 || (frame >= 1200 && frame < 1310) || (frame >= 1450 && frame < 1565)) return 16;
  if(route == FIRST_MATCH && frame >= 1860) {
    if(frame == 2940) return 32;
    if(frame >= 3200) return 16;
    /* Select Run, speed up its message and acknowledge the prompt. */
    return frame == 1890 || frame == 2050 || frame == 2200 || frame == 2350 ||
           frame == 2500 || frame == 2840 || frame == 2980 || frame == 2996 || frame == 3050 ? 256 : 0;
  }
  if(frame == 900 || frame == 930 || frame == 1860) return 32;
  static const unsigned confirm[] = {
    720,960,1580,1650,1700,1750,1890,1970,2040,2100,2160,2220,2360,2410,2460
  };
  for(unsigned i = 0; i < sizeof confirm/sizeof *confirm; i++) if(frame == confirm[i]) return 256;
  /* Vary the last confirmation to exercise the palette clock. */
  if(route == PICCOLO_TRAINING && frame >= 2608 && frame < 2632) return frame == 2614 ? 256 : 0;
  if(frame >= 2500 && frame < 2632 && (frame-2500)%12 == 0) return 256;
  if(frame == 3200 || frame == 3280) return 256;
  if(route == MISSED_TRAINING || (route == PICCOLO_TRAINING && frame >= 2927)) return 0;
  return frame >= 2632 && frame%4 == 0 ? 256 : 0;
}

/* Align the last walking pose and room animation before opening
 * the four-command indoor menu. */
static void approach_trainer(FieldGame *game) {
  CHECK(step_field_game(game,(FieldControls){.direction=FACE_NONE,.interact=true}) && game->building == 8);
  for(unsigned i = 0; i < 96; i++)
    CHECK(step_field_game(game,(FieldControls){.direction=i < 78 ? FACE_UP : FACE_NONE}));
}

/* Issue commands at their visible page or cursor change. This compares
 * the full display sequence independently of controller polling latency. */
static void trainer_menu(FieldGame *game, TrainingRoute route, unsigned frame) {
  FieldControls input = {.direction=FACE_NONE};
  if(route == FIRST_MATCH && frame >= 1860) {
    input.interact = frame == 1894 || frame == 2052 || frame == 2202 || frame == 2352 || frame == 2503;
  } else switch(frame) {
    case 1651: case 1701: case 1754: case 1894: case 1972: case 2043:
      input.interact = true;
      break;
    case 1863: input.direction = FACE_DOWN; break;
    case 2007: if(route == PICCOLO_TRAINING) input.direction = FACE_RIGHT; break;
  }
  CHECK(step_field_game(game,input));
}

static void compare_training(const uint8_t *rom, size_t size, TrainingRoute route) {
  static FieldGame game;
  static FieldScreen screen;
  Battery battery = {0};
  Arrival door;
  CHECK(start_field_game(&game) && building_return(&door,8));
  game.field.player.position = door.position;
  game.field.player.facing = FACE_UP;
  game.field.camera.position = (WorldPoint){door.position.x-128,door.position.y-120};
  game.balance = 40;
  if(route == LOW_KI_TRAINING) game.battle.party.heroes[0].ki = 0;
  CHECK(save_field(&game,&battery,2));
  Snes *snes = snes_init();
  CHECK(snes && snes_loadRom(snes,rom,size));
  CHECK(snes_loadBattery(snes,battery.bytes,sizeof battery));
  approach_trainer(&game);
  /* Keep tapping with Goku, wait for each result arrow on the other
   * routes. Compare from the indoor command menu through room reload. */
  static const unsigned black[] = {
    [GOKU_TRAINING]=3193, [PICCOLO_TRAINING]=3305, [MISSED_TRAINING]=3306, [LOW_KI_TRAINING]=2386
  };
  unsigned matched = 0;
  unsigned last = route == FIRST_MATCH ? 3320 : black[route];
  for(unsigned frame = 0; frame <= last; frame++) {
    unsigned buttons = training_buttons(frame,route);
    for(unsigned k = 0; k < 12; k++) snes_setButtonState(snes,1,k,(buttons>>k)&1);
    snes_runFrame(snes);
    int16_t samples[534*2];
    snes_setSamples(snes,samples,533);
    if(frame < 1582) continue;
    if(frame < 1651) {
      CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE,.menu=frame == 1582}));
    } else if(frame <= 2043 || (route == FIRST_MATCH && frame <= 2503)) {
      trainer_menu(&game,route,frame);
    } else {
      unsigned previous = training_buttons(frame-1,route);
      FieldControls input = {.direction=previous == 16 ? FACE_UP : previous == 32 ? FACE_DOWN : FACE_NONE,
                             .interact=previous == 256};
      CHECK(step_field_game(&game,input));
      if(frame == 2278 && route != FIRST_MATCH)
        CHECK(game.talk.visible && game.talk.prompt == TRAIN_EXERCISE && !game.talk.kiAge);
    }
    if(route == FIRST_MATCH) {
      /* Align the two random streams once at the start of the arena
       * load. Earlier controller polling still differs. */
      if(frame == 2612) {
        game.battle.rng.first = snes->ram[0x2f]+256u*snes->ram[0x30];
        game.battle.rng.second = snes->ram[0x31]+256u*snes->ram[0x32];
      }
      if(frame >= 2612 && frame < 2725) {
        CHECK(game.battle.rng.first == snes->ram[0x2f]+256u*snes->ram[0x30]);
        CHECK(game.battle.rng.second == snes->ram[0x31]+256u*snes->ram[0x32]);
      }
      if(frame >= 2640 && frame <= 3060) CHECK(game.event.cursor.group == snes->ram[0xea3]);
      if(frame == 2930) {
        CHECK(game.battle.arrival.reveal && !game.battle.arrival.active);
        CHECK(game.battle.prompt.step == BATTLE_OPTIONS && game.battle.encounter.phase == ENTER_COMMANDS);
      }
      if(frame >= 2930) {
        CHECK(game.balance == snes->ram[0x1b4]+256u*snes->ram[0x1b5]);
        CHECK(game.training.sessionsLeft == snes->ram[0x1e4]);
      }
    }
    unsigned tick = snes->ram[0x14cd]+256u*snes->ram[0x14ce];
    if(game.talk.kiPage >= KI_CHARGE && route != LOW_KI_TRAINING) {
      CHECK(game.talk.exercise.frames == tick);
      CHECK(game.talk.exercise.presses == snes->ram[0x14cc]);
      if(tick < KI_EXERCISE_FRAMES && tick == matched) matched++;
    }
    CHECK(render_field_game(&game,screen));
    compare_screen(snes,screen,frame);
  }
  if(route == FIRST_MATCH) {
    CHECK(game.balance == 20 && game.training.sessionsLeft == 9);
    CHECK(!game.training.trainingMatch && !game.training.travelMode && !game.event.active);
    CHECK(game.battle.encounter.phase == NO_BATTLE && game.building == 8);
    CHECK(game.field.player.position.y == 115 && game.field.player.facing == FACE_UP);
    snes_free(snes);
    return;
  }
  CHECK(game.talk.kiPage == KI_FADE);
  if(route == LOW_KI_TRAINING) {
    CHECK(!matched && game.talk.exercise.stage == KI_TOO_LOW);
  } else {
    CHECK(matched == KI_EXERCISE_FRAMES);
    CHECK(game.talk.exercise.aura == (route == MISSED_TRAINING ? 0 : 4));
    CHECK(game.talk.exercise.stage == (route == MISSED_TRAINING ? KI_MISSED : KI_GAINED));
  }
  for(unsigned i = 1; i <= 200; i++) {
    for(unsigned k = 0; k < 12; k++) snes_setButtonState(snes,1,k,false);
    snes_runFrame(snes);
    int16_t samples[534*2];
    snes_setSamples(snes,samples,533);
    CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE}));
    CHECK(render_field_game(&game,screen));
    compare_screen(snes,screen,black[route]+i);
  }
  CHECK(game.building == 8 && !game.returnFrame && !game.event.active);
  CHECK(game.field.player.position.y == 168 && game.field.player.facing == FACE_DOWN);
  snes_free(snes);
}

/* Replay the same inputs at the command or text update that consumes
 * them, comparing every rendered frame from the indoor menu onward. */
typedef enum {
  BUY_ITEM, SELL_ITEM, SELL_RADAR, BAG_FULL, LOW_CREDIT,
  LEAVE_COUNTER, LEAVE_LIST, LEAVE_AFTER_BUY, EMPTY_SALE, LAST_SALE
} ShopRoute;

/* Each step records the frame the button was sent to the cartridge
 * and the frame the corresponding update reaches the screen. */
typedef struct { unsigned press, update, button; } ShopKey;
static const ShopKey shopExit[][7] = {
  [LEAVE_COUNTER]   = {{1810,1812,PAD_B},{1930,1932,PAD_A}},
  [LEAVE_LIST]      = {{1810,1812,PAD_A},{1950,1953,PAD_B},{2110,2112,PAD_B},{2230,2232,PAD_A}},
  [LEAVE_AFTER_BUY] = {{1810,1812,PAD_A},{1950,1952,PAD_A},{2050,2052,PAD_A},
                       {2140,2142,PAD_A},{2240,2243,PAD_B},{2370,2372,PAD_A}},
  [EMPTY_SALE]      = {{1780,1781,PAD_DOWN},{1810,1811,PAD_A},{1950,1952,PAD_A}},
  [LAST_SALE]       = {{1780,1781,PAD_DOWN},{1810,1812,PAD_A},{1950,1953,PAD_A},
                       {2100,2102,PAD_B},{2250,2252,PAD_A}}
};

static void compare_shop(const uint8_t *rom, size_t size, ShopRoute route) {
  bool exiting = route >= LEAVE_COUNTER;
  bool selling = route == SELL_ITEM || route == SELL_RADAR;
  bool refused = route == BAG_FULL || route == LOW_CREDIT;
  static FieldGame game;
  static FieldScreen screen;
  Battery battery = {0};
  Arrival door;
  CHECK(start_field_game(&game) && building_return(&door,7));
  game.field.player.position = door.position;
  game.field.player.facing = FACE_UP;
  game.field.camera.position = (WorldPoint){door.position.x-128,door.position.y-120};
  game.balance = route == LOW_CREDIT ? 0 : 40;
  if(route == BAG_FULL) game.inventory.count = SUPPORT_CAPACITY;
  if(route == LAST_SALE) {
    game.inventory.count = 1;
    game.inventory.cards[0] = (SupportCard){FULL_HP_CARD,support_attributes[FULL_HP_CARD]};
  }
  if(selling) {
    game.inventory.count = 2;
    for(unsigned i = 0; i < 2; i++)
      game.inventory.cards[i] = (SupportCard){i,support_attributes[i]};
    if(route == SELL_RADAR) game.inventory.cards[1] = (SupportCard){CARD_DRAGON_RADAR,CARD_PROTECTED};
  }
  unsigned credits = game.balance;
  CHECK(save_field(&game,&battery,2));
  Snes *snes = snes_init();
  CHECK(snes && snes_loadRom(snes,rom,size));
  CHECK(snes_loadBattery(snes,battery.bytes,sizeof battery));
  FieldControls confirm = {.direction=FACE_NONE,.interact=true};
  CHECK(step_field_game(&game,confirm) && game.building == 7);
  for(unsigned i = 0; i < 96; i++)
    CHECK(step_field_game(&game,(FieldControls){.direction=i < 78 ? FACE_UP : FACE_NONE}));
  SupportInventory before = game.inventory;
  unsigned last = selling ? 2116 : refused ? 2196 : 2295;
  if(exiting) {
    for(const ShopKey *step = shopExit[route]; step->press; step++) last = step->update+30;
  }
  unsigned pendingCue = 0;
  for(unsigned frame = 0; frame <= last; frame++) {
    unsigned buttons = 0;
    if(frame <= 1650) buttons = training_buttons(frame,GOKU_TRAINING);
    else if(exiting) {
      if(frame == 1700) buttons = 1u<<PAD_A;
      for(const ShopKey *step = shopExit[route]; step->press; step++)
        if(frame == step->press) buttons = 1u<<step->button;
    } else if(selling && frame == 1780) buttons = 32;
    else if(frame == 1900) buttons = 128;
    else if((route != BUY_ITEM && frame == 1700) || frame == 1810 || frame == 1950 || frame == 2050 ||
            (!refused && frame == 2140) || frame == 2240) buttons = 256;
    for(unsigned k = 0; k < 12; k++) snes_setButtonState(snes,1,k,(buttons>>k)&1);
    snes_runFrame(snes);
    int16_t samples[534*2];
    snes_setSamples(snes,samples,533);
    if(frame < 1582) continue;
    FieldControls key = {.direction=FACE_NONE,.menu=frame == 1582};
    if(selling && frame == 1781) key.direction = FACE_DOWN;
    if(frame == 1902) key.direction = FACE_RIGHT;
    key.interact = frame == 1651 || (route != BUY_ITEM && frame == 1701) ||
                   frame == 1812 || frame == 1952 || frame == 2052 ||
                   (!refused && frame == 2142) || frame == 2242;
    if(exiting && frame > 1701) {
      key = (FieldControls){.direction=FACE_NONE};
      for(const ShopKey *step = shopExit[route]; step->press; step++) {
        if(frame != step->update) continue;
        key.interact = step->button == PAD_A;
        key.leave = step->button == PAD_B;
        if(step->button == PAD_DOWN) key.direction = FACE_DOWN;
      }
    }
    CHECK(step_field_game(&game,key));
    if(exiting && frame >= 1651) {
      /* The APU sees the cue before the corresponding graphics upload. */
      unsigned sound = snes->apu->inPorts[1];
      if(sound) {
        CHECK(!pendingCue);
        pendingCue = sound;
      }
      if(game.soundCue) {
        CHECK(pendingCue == (unsigned)game.soundCue);
        pendingCue = 0;
      }
    }
    CHECK(render_field_game(&game,screen));
    compare_screen(snes,screen,frame);
  }
  if(exiting) {
    CHECK(!pendingCue && game.building == 7 && !game.talk.visible && !game.fieldMenu);
    if(route == LEAVE_AFTER_BUY) {
      CHECK(game.balance == 30 && game.inventory.count == 1);
      CHECK(game.inventory.cards[0].type == FULL_HP_CARD);
    } else if(route == LAST_SALE) CHECK(game.balance == 50 && !game.inventory.count);
    else CHECK(game.balance == credits && !memcmp(&before,&game.inventory,sizeof before));
  } else if(refused || route == SELL_RADAR) {
    CHECK(game.balance == credits && !memcmp(&before,&game.inventory,sizeof before));
    CHECK(game.talk.prompt == (selling ? SHOP_LIST : SHOP_TRADE));
  } else {
    CHECK(game.balance == (selling ? 46 : 34) && game.inventory.count == 1);
    CHECK(game.inventory.cards[0].type == (selling ? 0 : 1));
  }
  snes_free(snes);
}

/* Continue on Namek after meeting the injured pair. Compare from the
 * command window through the first unshaded frames back on Namek. */
typedef enum { GIVE_KI, DECLINE_AID, EMPTY_BAG_AID } RescueRoute;

static bool rescue_advance(unsigned frame) {
  return frame == 2020 || frame == 2190 || frame == 2350 || frame == 2520 ||
         frame == 2680 || frame == 2840 || frame == 3000 || frame == 3160 || frame == 3320;
}

static void add_cargo_party(FieldGame *game) {
  /* Leave the last three slots for Cargo and the two recruits. */
  const unsigned paths[] = {PATH_GOHAN,PATH_KRILLIN,PATH_TIEN,PATH_YAMCHA};
  for(unsigned i = 0; i < 4; i++)
    CHECK(create_hero(&game->battle.party.heroes[2+i],game->battle.rules.growth,
                      &game->battle.rules.catalog,paths[i],5));
  uint8_t regular = story_party_count(&game->battle.party);
  CHECK(apply_story_party(&game->battle.party,(BattleRules){0},
                          (StoryCommand){.op=STORY_ADD_GUEST},&regular));
}

static void prepare_rescue(FieldGame *game, bool rescued) {
  CHECK(start_field_game(game));
  game->flags[0] = rescued ? 0x78 : 0x38;
  game->flags[3] = rescued ? 0x58 : 0x10;
  CHECK(select_field_appearance(&game->look,9,-1,NULL,false));
  CHECK(load_saved_map(game,(Arrival){9,{2432,588},FACE_UP}));
  game->field.camera.position = (WorldPoint){2304,468};
  game->inventory.count = 2;
  game->inventory.cards[0] = (SupportCard){CARD_KING_KAI,support_attributes[CARD_KING_KAI]};
  game->inventory.cards[1] = (SupportCard){KI_10_CARD,support_attributes[KI_10_CARD]};
}

typedef struct {
  unsigned scene, chapter, script, nextScript;
  bool fastNarration, earlyReturn;
  unsigned fadeStart, firstPrompt, firstPress, pageTime, lastPress, lastFrame;
} FlightTrace;

/* Start at the first fade frame and synchronize the animation clock
 * once. The field player then consumes the same button presses, with
 * one frame of controller latency, through the reply and idle loop. */
static void compare_dragon(const uint8_t *rom, size_t size, unsigned scene, bool fast) {
  static FieldGame game;
  static FieldScreen screen;
  Battery battery = {0};
  prepare_rescue(&game,false);
  CHECK(save_field(&game,&battery,2));
  Snes *snes = snes_init();
  CHECK(snes && snes_loadRom(snes,rom,size));
  CHECK(snes_loadBattery(snes,battery.bytes,sizeof battery.bytes));
  unsigned start = scene == 8 ? 1422 : 1276;
  unsigned speedUp = scene == 8 ? 1440 : 1320;
  unsigned confirm = fast ? speedUp+20 : scene == 8 ? 1520 : 1380;
  bool pressed = false;
  for(unsigned frame = 0; frame <= confirm+620; frame++) {
    if(frame == 1200) {
      snes->ram[0x121f] = scene;
      snes->ram[0x24] = 7;
      snes->ram[0x716] = 0xa1;
      snes->ram[0x25] = 3;
    }
    unsigned buttons = frame < 1200 ? training_buttons(frame,GOKU_TRAINING) : 0;
    if((scene == 8 && frame == 1320) || (fast && frame == speedUp) || frame == confirm)
      buttons = 1u<<PAD_A;
    for(unsigned k = 0; k < 12; k++) snes_setButtonState(snes,1,k,(buttons>>k)&1);
    snes_runFrame(snes);
    int16_t samples[1068];
    snes_setSamples(snes,samples,533);
    if(frame < start) continue;
    if(frame == start) {
      game.event.active = game.chapter.active = true;
      game.chapter.directScene = scene;
    }
    CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE,.interact=pressed}));
    if(frame == start) game.tick = snes->ram[0x4f]-2u;
    pressed = buttons != 0;
    CHECK(game.talk.visible && game.talk.cursor.script == (scene == 8 ? 86 : 172));
    CHECK(snes->ram[0x72c] == game.talk.cursor.script);
    CHECK(render_field_game(&game,screen));
    compare_screen(snes,screen,frame);
  }
  snes_free(snes);
}

/* Walk back from the cave wall, face Piccolo and choose Talk. */
static FieldControls cave_controls(unsigned frame) {
  FieldControls key = {.direction=FACE_NONE};
  if(frame >= 6650 && frame < 6666) key.direction = FACE_LEFT;
  if(frame >= 6670 && frame < 6674) key.direction = FACE_UP;
  key.menu = frame == 6690;
  key.interact = frame == 6830 || frame == 6960 || frame == 7080 ||
                 frame == 7180 || frame == 7480 || frame == 7600 ||
                 frame == 7710 || frame == 7810 || frame == 7910 ||
                 frame == 8010 || frame == 8110 ||
                 (frame >= 9700 && frame <= 10100 && frame%100 == 0) ||
                 (frame >= 11600 && frame <= 12100 && frame%100 == 0) || frame == 13450;
  return key;
}

/* Enter the chapter directly and compare the selected dialogue sequence. */
static void compare_pose_scene(const uint8_t *rom, size_t size, unsigned scene, unsigned firstPress,
                               unsigned start, unsigned end) {
  static FieldGame game;
  static FieldScreen screen;
  Battery battery = {0};
  prepare_rescue(&game,false);
  if(scene == 7 && firstPress != 1300)
    game.inventory.cards[0] = (SupportCard){CARD_TAIL,support_attributes[CARD_TAIL]};
  CHECK(save_field(&game,&battery,2));
  Snes *snes = snes_init();
  CHECK(snes && snes_loadRom(snes,rom,size));
  CHECK(snes_loadBattery(snes,battery.bytes,sizeof battery.bytes));
  if(scene == 7 || scene == 9) {
    CHECK(swap_story_roster(&game.event.roster,&game.battle.party,&game.event.partyCount,
                            NULL,(WorldPoint){0},(WorldPoint){0}));
  }
  bool pressed = false;
  unsigned flybys = 0;
  bool chapters = scene == 1 && start == 1243;
  unsigned walk = chapters ? 6470 : scene == 9 && firstPress == 1850 ? 4440 : 0;
  unsigned stop = walk+(chapters ? 36 : 16);
  for(unsigned frame = 0; frame <= end; frame++) {
    if(frame == 1200) {
      /* The rescue save starts on Namek. These early scenes take place on Earth. */
      if(scene == 1 || scene == 3 || scene == 4) snes->ram[0x1e7] = 0;
      if(scene == 1 || scene == 3) snes->ram[0x1e8] = 0;
      snes->ram[0x121f] = scene;
      snes->ram[0x24] = 7;
      snes->ram[0x716] = 0xa1;
      snes->ram[0x25] = 3;
    }
    bool advance = scene != 26 ? frame >= firstPress && (frame-firstPress)%110 == 0 :
                   frame == firstPress || (frame >= 1660 && (frame-1660)%110 == 0);
    if(chapters && frame >= 6456) advance = false;
    if(scene == 3 && firstPress != 1300) {
      /* Keep the preceding narration fixed. Read the first line at
       * normal speed and switch poses during a portrait transfer. */
      if(frame < 1520) advance = frame == 1300 || frame == 1410;
      else advance = frame >= firstPress && (frame-firstPress)%110 == 0;
    }
    if(scene == 25 && firstPress != 1300) {
      advance = frame == 1410 || frame == firstPress || frame == firstPress+97 || frame == firstPress+194;
    }
    if(scene == 17 && firstPress != 1300) {
      /* Keep the boarding sequence fixed, then change the reading pace. */
      if(frame < 1963) advance = frame >= 1300 && (frame-1300)%110 == 0;
      else advance = frame == firstPress || frame == firstPress+83 ||
                     frame == 2320 || frame == 2415 || frame == 2520;
    }
    if(scene == 9) {
      /* Advance the preceding narration at the same rate on both runs. */
      if(frame < 1800) advance = frame >= 1300 && (frame-1300)%110 == 0;
      else advance = frame >= firstPress && (frame-firstPress)%(firstPress == 1850 ? 110 : 145) == 0;
    }
    unsigned buttons = frame < 1200 ? training_buttons(frame,GOKU_TRAINING) :
                       advance ? 1u<<PAD_A : 0;
    if(walk && frame >= walk && frame < stop) buttons = 1u<<PAD_RIGHT;
    if(chapters && frame >= 6650) {
      FieldControls key = cave_controls(frame);
      if(key.direction == FACE_LEFT) buttons = 1u<<PAD_LEFT;
      if(key.direction == FACE_UP) buttons = 1u<<PAD_UP;
      if(key.menu || key.interact) buttons = 1u<<PAD_A;
    }
    for(unsigned k = 0; k < 12; k++) snes_setButtonState(snes,1,k,(buttons>>k)&1);
    snes_runFrame(snes);
    int16_t samples[1068];
    snes_setSamples(snes,samples,533);
    if(frame < start) continue;
    if(frame == start && (scene == 1 || scene == 3)) {
      game.event.active = game.chapter.active = true;
      game.chapter.narrating = !chapters;
      game.chapter.index = scene-1;
      CHECK(load_field_map(&game.terrain,0) && load_earth_art(&game.background));
      CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE}));
      CHECK(game.talk.cursor.script == (chapters ? 112 : scene == 1 ? 71 : 74) && game.talk.visible);
    } else if(frame == start && scene == 4) {
      game.event.active = game.chapter.active = game.chapter.narrating = true;
      game.chapter.index = 3;
      CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE}));
      CHECK(game.chapter.line == 1 && game.talk.visible);
    } else if(frame == start && scene == 25) {
      game.event.active = game.chapter.active = true;
      game.chapter.index = 23;
      CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE}));
      CHECK(game.talk.cursor.script == 135);
    } else if(frame == start && (scene == 10 || scene == 16 || scene == 17)) {
      game.event.active = game.chapter.active = true;
      game.chapter.directScene = scene;
      CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE}));
      CHECK(game.talk.cursor.script == (scene == 10 ? 99 : scene == 16 ? 159 : 163));
    } else if(frame == start && scene == 7) {
      game.event.active = game.chapter.active = true;
      game.tick = snes->ram[0x51];
      game.chapter.index = 11;
      game.chapter.directScene = 7;
      CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE}));
      CHECK(game.talk.cursor.script == 77);
    } else if(frame == start && scene == 9) {
      /* The preceding narration leaves the display clock at $DA. */
      game.chapter.playback.motion = 218;
      game.chapter.encounterOffset = snes->ram[0x51]-219;
      game.event.active = game.chapter.active = game.chapter.narrating = true;
      game.chapter.index = 12;
      CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE}));
      CHECK(game.talk.cursor.script == 89);
    } else if(frame == start && scene == 15) {
      /* Start with Guldo and follow all five cameras into the team pose. */
      game.event.active = game.chapter.active = true;
      game.chapter.directScene = 15;
      game.chapter.line = 1;
      CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE}));
      CHECK(game.talk.cursor.script == 197);
    } else if(frame == start && scene == 21) {
      game.event.active = true;
      game.event.cursor.event = 26;
      CHECK(start_capsule_launch(&game));
      CHECK(game.talk.cursor.script == 126);
    } else if(frame == start) {
      game.event.active = true;
      game.event.cursor.event = 62;
      CHECK(start_frieza_transformation(&game));
    } else {
      Facing direction = walk && frame >= walk+2 && frame < stop+2 ? FACE_RIGHT : FACE_NONE;
      /* The pod loop samples the current controller state. Field scenes
       * consume the button latched on the preceding frame. */
      bool confirm = chapters && game.talk.cursor.script == 87 ? advance : pressed;
      FieldControls key = {.direction=direction,.interact=confirm};
      if(chapters && frame >= 6650) {
        /* Walking and the command menu trail input by two frames.
         * The battle window reads the current button state. */
        key = cave_controls(frame-(game.battle.encounter.phase != NO_BATTLE ? 0 : 2));
        if(frame == 6650) {
          CHECK(!game.chapter.active && !game.event.active && !game.returnFrame);
          CHECK(game.field.player.position.x == 144 && game.field.player.position.y == 56);
        }
      }
      CHECK(step_field_game(&game,key));
      if(chapters && frame == 7256) {
        /* Align once before loading the cave arena. Polling in the
         * preceding scenes still consumes different random draws. */
        game.battle.rng.first = snes->ram[0x2f]+256u*snes->ram[0x30];
        game.battle.rng.second = snes->ram[0x31]+256u*snes->ram[0x32];
      }
      /* The field player batches menu polling at each confirmation. */
      if(chapters && ((frame >= 7256 && frame < 7375) ||
          frame == 7480 || frame == 7600 || frame == 7623 || frame == 7710 ||
          frame == 7714 || frame == 7810 || frame == 7816 || frame == 7910 ||
          frame == 7921 || frame == 8010 || frame == 8014 || frame == 8110 || frame == 8121 ||
          frame == 9545 || frame == 9573 || frame == 9638 || frame == 9700 ||
          frame == 9704 || frame == 9800 || frame == 9806 || frame == 9900 ||
          frame == 9911 || frame == 10000 || frame == 10004 || frame == 10100 ||
          frame == 10111 || frame == 11366 || frame == 11394 || frame == 11459 ||
          frame == 11600 || frame == 11604 || frame == 11700 || frame == 11706 ||
          frame == 11800 || frame == 11811 || frame == 11900 || frame == 11905 ||
          frame == 12000 || frame == 12016 || frame == 12100 || frame == 12111)) {
        CHECK(game.battle.rng.first == snes->ram[0x2f]+256u*snes->ram[0x30]);
        CHECK(game.battle.rng.second == snes->ram[0x31]+256u*snes->ram[0x32]);
      }
      if(chapters && (frame == 7368 || frame == 9573 || frame == 11394)) {
        BattleCard card = game.battle.encounter.enemies.slots[0].card;
        CHECK(card.attack == snes->ram[0xe14] && card.defense == snes->ram[0xe15]);
        CHECK(card.suit == snes->ram[0xe16]);
      }
      if(chapters && frame >= 8225) {
        CHECK(game.battle.encounter.heroes[0].hp == snes->ram[0xb03]);
        CHECK(game.battle.encounter.enemies.slots[0].hp == snes->ram[0xe03]);
      }
      if(chapters && frame >= 11580)
        CHECK(game.battle.encounter.heroes[0].ki == snes->ram[0xb05]);
      if(chapters && frame == 11580) {
        CHECK(game.battle.encounter.phase == ENTER_COMMANDS && game.battle.prompt.step == BATTLE_OPTIONS);
        CHECK(game.battle.encounter.roundCounter == 2 && game.battle.encounter.hand.count == HAND_SIZE);
        CHECK(game.battle.encounter.enemies.slots[0].hp == 8);
      }
      if(chapters && frame == 11905) CHECK(game.battle.prompt.step == PICK_TECHNIQUE);
      if(chapters && frame == 12215) {
        CHECK(game.battle.last.move.id == MOVE_ENERGY_WAVE && game.battle.melee.energyWave);
        CHECK(game.battle.last.actionRoll == 0x15cc && game.battle.pendingCaveHit);
      }
      if(chapters && frame == 12353) {
        CHECK(game.battle.last.score == snes->ram[0x14cc]);
        CHECK(game.battle.last.damage.grade == snes->ram[0x14cd]);
        CHECK(game.battle.last.damage.damage == 131 && game.battle.last.damage.damage == snes->ram[0x14cf]);
      }
      if(chapters && frame == 12456) CHECK(game.soundCue == CUE_APE_ROAR);
      if(chapters && frame == 12523) CHECK(game.soundCue == CUE_BARRAGE_CAST);
      if(chapters && frame == 12632) CHECK(game.soundCue == CUE_BARRAGE_FLIGHT);
      if(chapters && frame == 12721) CHECK(game.soundCue == CUE_BEAM_HIT);
      if(chapters && frame == 12985) {
        CHECK(game.battle.last.hit.defeated && game.battle.last.hit.hp == snes->ram[0x1443]);
        CHECK(game.battle.encounter.enemies.slots[0].hp == 8);
      }
      if(chapters && frame == 8279) {
        CHECK((game.battle.last.actor.side == ENEMY_TURN) == (snes->ram[0x14c2]&1));
        CHECK(game.battle.attackPanel.actor == snes->ram[0x1640]);
      }
      if(chapters && frame == 8678) {
        CHECK(game.battle.encounter.phase == TAKING_TURNS && game.battle.meleeFrames == 1);
        CHECK(game.battle.melee.cave && game.battle.melee.move == RISING_KICK);
        CHECK(game.battle.melee.enemyAttacks && game.battle.melee.damage == 8);
        CHECK(game.battle.encounter.heroes[0].hp == 42);
        CHECK(game.battle.encounter.heroes[0].hp == snes->ram[0xb03]);
      }
      if(chapters && frame == 8679) CHECK(game.battle.sparringReturn == SPAR_RETURN);
      if(chapters && frame == 8744) {
        CHECK(!game.battle.sparringReturn && game.battle.attackPanel.ally);
        CHECK(game.battle.attackPanel.actor == snes->ram[0x1640]);
      }
      if(chapters && frame == 9139) {
        CHECK(game.battle.last.followedUp && game.battle.last.reactionDamage.damage == 28);
        CHECK(game.battle.pendingCaveHit && game.battle.encounter.enemies.slots[0].hp == 77);
      }
      if(chapters && frame == 9544) {
        CHECK(game.battle.encounter.hand.count == HAND_SIZE-1);
        CHECK(game.battle.encounter.phase == TAKING_TURNS && game.battle.rushFrames == 1);
        CHECK(game.battle.melee.cave && game.battle.melee.move == RISING_KICK);
        CHECK(!game.battle.melee.enemyAttacks && game.battle.melee.damage == 12);
        CHECK(!game.battle.pendingCaveHit && game.battle.encounter.enemies.slots[0].hp == 37);
      }
      if(chapters && (frame == 9638 || frame == 11459)) {
        CHECK(game.battle.encounter.hand.count == HAND_SIZE);
        for(unsigned i = 0; i < HAND_SIZE; i++) {
          BattleCard card = game.battle.encounter.hand.cards[i];
          const uint8_t *rank = snes->ram+0x143+6*i;
          CHECK(card.attack == rank[0] && card.defense == rank[1] && card.suit == rank[2]);
        }
      }
      if(chapters && frame == 10678) {
        CHECK(game.battle.melee.damage == 14 && !game.battle.melee.enemyAttacks);
        CHECK(game.battle.encounter.enemies.slots[0].hp == 23);
      }
      if(chapters && frame == 10966) {
        CHECK(game.battle.last.countered && !game.battle.last.score);
        CHECK(game.battle.last.reactionDamage.damage == 15 && game.battle.pendingCaveHit);
      }
      if(chapters && (frame == 9157 || frame == 10982 || frame == 12550)) {
        static FieldGame skipped;
        skipped = game;
        CHECK(step_field_game(&skipped,(FieldControls){.direction=FACE_NONE,.leave=true}));
        CHECK(!skipped.battle.pendingCaveHit);
        if(frame == 12550) {
          CHECK(skipped.battle.encounter.enemies.slots[0].hp == 0);
          CHECK(skipped.battle.encounter.heroes[0].ki == 11);
        } else CHECK(skipped.battle.encounter.enemies.slots[0].hp == (frame == 9157 ? 37 : 8));
        CHECK(skipped.battle.rng.first == game.battle.rng.first);
        CHECK(skipped.battle.rng.second == game.battle.rng.second);
      }
    }
    if(scene == 7 || scene == 9) {
      if(game.soundCue == CUE_POD_PASS) flybys++;
      CHECK(game.inventory.count == snes->ram[0x1b2]);
      for(unsigned i = 0; i < game.inventory.count; i++)
        CHECK(game.inventory.cards[i].type == snes->ram[0x100+2*i]);
    }
    pressed = advance;
    CHECK(render_field_game(&game,screen));
    if(scene == 15 && frame < 2657) {
      CHECK(game.talk.cursor.script >= 197 && game.talk.cursor.script <= 201);
      const ForceCamera *c = &game.chapter.playback.force;
      if(c->tick && !c->transition) {
        const int16_t *m = snes->ppu->m7matrix;
        CHECK(c->display.xx == m[0] && c->display.xy == m[1] &&
              c->display.yx == m[2] && c->display.yy == m[3]);
        CHECK((c->pivotX&8191) == m[4] && (c->pivotY&8191) == m[5]);
        CHECK(m[6] == (game.talk.cursor.script == 197 && c->tick > 1 ? 8160 : 0));
        CHECK(c->scrollY == m[7]);
      }
    }
    compare_screen(snes,screen,frame);
  }
  CHECK(game.talk.visible == (scene == 10));
  if(chapters) {
    CHECK(game.objects.map == 3 && game.battle.party.heroes[0].type == F_GOHAN);
    CHECK(game.field.player.position.x == 128 && game.field.player.position.y == 52);
    CHECK(game.event.active && game.event.cursor.event == 4);
    CHECK(game.battle.arrival.sparring && !game.battle.arrival.active);
    CHECK(game.battle.encounter.phase == VICTORY && !game.battle.pendingCaveHit);
    CHECK(game.battle.encounter.enemies.slots[0].hp == 0);
    CHECK(game.battle.encounter.heroes[0].ki == 11);
    CHECK(game.battle.encounter.heroes[0].hp == 42);
    CHECK(game.battle.encounter.heroes[0].hp == snes->ram[0xb03]);
    CHECK(game.battle.encounter.group == 29 && game.battle.encounter.enemies.slots[0].type == F_PICCOLO);
  }
  if(scene == 9 || (scene == 7 && firstPress == 1300)) {
    CHECK(!game.chapter.active && !game.event.active && !game.returnFrame);
    CHECK(game.objects.map == 9 && game.event.pass.passes == 2 && flybys == 2);
    CHECK(game.field.player.facing == FACE_RIGHT);
    CHECK(game.field.player.position.x == (walk ? 400 : 384));
    CHECK(game.event.partyCount == snes->ram[0x1bb]);
    CHECK((uint8_t)(game.tick+2) == snes->ram[0x51]);
    CHECK(game.field.clock.countdown == snes->ram[0xaa]);
    CHECK(game.field.clock.pressure == snes->ram[0xd8a]);
    CHECK(find_support_card(&game.inventory,CARD_DRAGON_RADAR) < game.inventory.count);
  }
  if(scene == 26) CHECK(game.chapter.playback.growthStep == FORM_FINAL);
  snes_free(snes);
}

/* Request a flying scene on the loaded field, then compare every frame
 * through the next narration or return to the field. */
static void compare_flight(const uint8_t *rom, size_t size, FlightTrace trace) {
  static FieldGame game;
  static FieldScreen screen;
  Battery battery = {0};
  prepare_rescue(&game,false);
  CHECK(save_field(&game,&battery,2));
  Snes *snes = snes_init();
  CHECK(snes && snes_loadRom(snes,rom,size));
  CHECK(snes_loadBattery(snes,battery.bytes,sizeof battery.bytes));
  bool planet = trace.scene == 20;
  bool arrival = trace.scene == 6;
  bool early = arrival && trace.earlyReturn;
  if(arrival) {
    game.battle.trainingTime = early ? 15 : 16;
    BattleRules rules = battle_rules(&game.battle.rules);
    CHECK(enter_story_map(&game.battle.party,rules,3,false) == 1);
    CHECK(enter_story_map(&game.battle.party,rules,7,false) == 1);
  }
  unsigned dismiss = trace.lastFrame+(arrival ? (trace.fastNarration ? 97 : 245) : 250);
  unsigned warning = dismiss+390;
  unsigned end = planet ? dismiss+350 : arrival ? warning+(early ? 1709 : 299) : trace.lastFrame;
  bool pressed = false;
  for(unsigned frame = 0; frame <= end; frame++) {
    if(frame == 1200) {
      if(arrival) snes->ram[0x1b6] = game.battle.trainingTime;
      snes->ram[0x121f] = trace.scene;
      snes->ram[0x24] = 7;
      snes->ram[0x716] = 0xa1;
      snes->ram[0x25] = 3;
    }
    unsigned buttons = frame < 1200 ? training_buttons(frame,GOKU_TRAINING) : 0;
    bool advance = frame >= trace.firstPress && frame <= trace.lastPress &&
                   (frame-trace.firstPress)%trace.pageTime == 0;
    if(planet && (frame == dismiss || (trace.fastNarration && frame == trace.lastFrame+50)))
      advance = true;
    if(arrival) {
      /* The controller is polled one frame ahead of the field update. */
      if((frame >= 1320 && frame <= trace.lastPress && frame%80 == 40) || frame+1 == dismiss ||
         (frame+1 >= warning && frame+1 <= warning+1430 && (frame+1-warning)%130 == 0))
        buttons = 1u<<PAD_A;
      advance = pressed;
      pressed = buttons != 0;
    } else if(advance || (frame > 1300 && frame < trace.fadeStart && frame%20 == 0)) buttons = 1u<<PAD_A;
    for(unsigned k = 0; k < 12; k++) snes_setButtonState(snes,1,k,(buttons>>k)&1);
    snes_runFrame(snes);
    int16_t samples[1068];
    snes_setSamples(snes,samples,533);
    if(frame < trace.fadeStart) continue;
    if(frame == trace.fadeStart) {
      game.event.active = game.chapter.active = game.chapter.narrating = true;
      game.chapter.index = trace.chapter;
    }
    CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE,.interact=advance}));
    if(frame <= trace.lastFrame) {
      CHECK(game.talk.visible == (frame < trace.lastPress) && game.talk.cursor.script == trace.script);
      /* The cartridge selects the next script on the last black frame,
       * one frame before narration playback begins. */
      if(frame >= trace.firstPrompt) {
        bool prefetch = trace.scene == 2 && frame == trace.lastFrame;
        CHECK(snes->ram[0x72c] == (prefetch ? trace.nextScript : trace.script));
      }
    } else if(!arrival || frame <= dismiss+247) {
      CHECK(game.talk.visible == (frame < dismiss) && game.talk.cursor.script == trace.nextScript);
      if(frame >= trace.lastFrame+(arrival ? 33 : 9)) CHECK(snes->ram[0x72c] == trace.nextScript);
    }
    CHECK(render_field_game(&game,screen));
    compare_screen(snes,screen,frame);
  }
  if(arrival) {
    CHECK(!game.chapter.active && !game.event.active && !game.returnFrame);
    CHECK(game.battle.party.heroes[2].active == early);
    CHECK(game.look.playerKind == (early ? 0 : 2));
    CHECK(game.objects.map == 5 && game.battle.party.heroes[0].type == F_GOHAN);
  } else if(planet) {
    CHECK(!game.chapter.active && !game.event.active && !game.returnFrame);
    CHECK(game.objects.map == 7 && game.battle.party.heroes[0].type == F_GOKU);
    CHECK(game.field.player.position.x == 112 && game.field.player.position.y == 128);
  } else {
    CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE}));
    CHECK(game.talk.visible && game.talk.cursor.script == trace.nextScript);
  }
  snes_free(snes);
}

static RandomStreams lesson_streams(const uint8_t *ram) {
  return (RandomStreams){ram[0x2f]+256u*ram[0x30],ram[0x31]+256u*ram[0x32]};
}

static void check_lesson_streams(const FieldBattle *battle, const uint8_t *ram) {
  RandomStreams streams = lesson_streams(ram);
  CHECK(battle->rng.first == streams.first && battle->rng.second == streams.second);
}

/* Cursor updates must agree exactly. Between updates an estimated
 * polling interval can straddle a write to one of the two seeds. */
static unsigned check_card_poll(const FieldBattle *battle, const uint8_t *ram, unsigned age) {
  RandomStreams rom = lesson_streams(ram), game = battle->rng;
  if(game.first == rom.first && game.second == rom.second) return 0;
  CHECK(age%8 != 0);
  if(game.first != rom.first) {
    CHECK(game.second == rom.second);
    CHECK(next_random(&game.first) == rom.first || next_random(&rom.first) == battle->rng.first);
  } else {
    CHECK(next_random(&game.second) == rom.second || next_random(&rom.second) == battle->rng.second);
  }
  return 1;
}

static void check_lesson_deal(const FieldBattle *battle, const EnemyParty *party, const uint8_t *ram) {
  check_lesson_streams(battle,ram);
  BattleCard card = party->slots[0].card;
  CHECK(card.attack == ram[0xe14] && card.defense == ram[0xe15] && card.suit == ram[0xe16]);
}

/* Branch just before initiative. Changing only gravity's current HP
 * exercises both lower bands with the same cards and input delays. */
static void compare_travelling_jumps(Snes *snes, const FieldGame *start, bool high) {
  static FieldGame game;
  static FieldScreen screen;
  int size = snes_saveState(snes,NULL);
  uint8_t *state = malloc(size);
  CHECK(state && snes_saveState(snes,state) == size);
  static const struct {
    unsigned hp, opening, jumpFrames, replyFrames;
    RandomStreams initiative;
  } routes[] = {
    {34,0x74,398,448,{0x3bab,0x5caf}}, {34,0x76,296,462,{0x1013,0xd18c}},
    {25,0x74,398,421,{0x3bab,0x5caf}}, {25,0x76,296,443,{0x1013,0xd18c}},
    {18,0x78,371,442,{0x5d33,0x69bf}}, {18,0x7a,423,507,{0x9fde,0xc2a9}}
  };
  for(unsigned i = high ? 0 : 1; i < sizeof routes/sizeof *routes; i += 2) {
    game = *start;
    FieldBattle *battle = &game.battle;
    unsigned hp = routes[i].hp, action = routes[i].opening;
    unsigned frames = routes[i].jumpFrames;
    battle->encounter.enemies.slots[0].hp = hp;
    snes->ram[0xe03] = hp;
    for(unsigned tick = 0; tick < frames; tick++) {
      snes_runFrame(snes);
      int16_t samples[1068];
      snes_setSamples(snes,samples,533);
      CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE}));
      CHECK(battle->last.basicAction == action && battle->gravityFrames == frames-tick);
      CHECK(render_field_game(&game,screen));
      compare_screen(snes,screen,tick);
      if(tick == 109) {
        CHECK(battle->last.basicAction == snes->ram[0xb7]);
        CHECK(battle->last.actionRoll == lesson_streams(snes->ram).first);
        CHECK(battle->last.score == snes->ram[0x14cc]);
        CHECK(battle->last.damage.damage == snes->ram[0x14cf]);
      }
    }
    /* Both random streams at the next initiative call ($05:B20E),
     * captured before the cartridge starts drawing the reply. */
    RandomStreams expected = routes[i].initiative;
    CHECK(battle->rng.first == expected.first && battle->rng.second == expected.second);
    CHECK(battle->encounter.enemies.slots[0].hp == snes->ram[0xe03]);
    unsigned length = routes[i].replyFrames;
    static FieldGame skipped;
    skipped = game;
    FieldControls confirm = {.direction=FACE_NONE,.interact=true};
    CHECK(step_field_game(&skipped,confirm) && skipped.battle.gravityFrames == length);
    CHECK(step_field_game(&skipped,confirm) && skipped.battle.prompt.step == BATTLE_OPTIONS);
    for(unsigned tick = 0; tick <= length; tick++) {
      snes_runFrame(snes);
      int16_t samples[1068];
      snes_setSamples(snes,samples,533);
      CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE}));
      if(tick == length-9) check_lesson_deal(&skipped.battle,&skipped.battle.encounter.enemies,snes->ram);
      CHECK(battle->gravityFrames == length-tick);
      CHECK(render_field_game(&game,screen));
      compare_screen(snes,screen,tick);
      if(tick == 119) {
        CHECK(battle->last.basicAction == snes->ram[0xb7]);
        CHECK(battle->last.actionRoll == lesson_streams(snes->ram).first);
        CHECK(battle->last.score == snes->ram[0x14cc]);
        CHECK(battle->last.damage.damage == snes->ram[0x14cf]);
      }
    }
    CHECK(battle->encounter.heroes[0].hp == snes->ram[0xb03]);
    CHECK(skipped.battle.encounter.heroes[0].hp == snes->ram[0xb03]);
    CHECK(skipped.battle.encounter.enemies.slots[0].hp == snes->ram[0xe03]);
    CHECK(battle->rng.first == skipped.battle.rng.first && battle->rng.second == skipped.battle.rng.second);
    CHECK(snes_loadState(snes,state,size));
  }
  free(state);
}

/* Frame numbers come from the two Rev 1 recordings. Check the same
 * attack rolls, deal and skip behavior on both jump paths. */
static void compare_lesson_exchange(Snes *snes, FieldGame *game, bool high) {
  static FieldScreen screen;
  unsigned start = high ? 3694 : 3654;
  unsigned reply = high ? 3980 : 3950;
  unsigned back = high ? 4343 : 4313;
  compare_travelling_jumps(snes,game,high);
  CHECK(game->battle.prompt.step == SLIDE_HAND && game->battle.encounter.group == 26);
  CHECK(game->battle.encounter.hand.count == HAND_SIZE-1);
  CHECK(step_field_game(game,(FieldControls){.direction=FACE_NONE}));
  CHECK(!game->battle.prompt.step && render_field_game(game,screen));
  CHECK(game->battle.melee.highJump == high);
  CHECK(game->battle.gravityFrames == (high ? 286 : 296));
  static FieldGame skipped;
  skipped = *game;
  FieldControls confirm = {.direction=FACE_NONE,.interact=true};
  CHECK(step_field_game(&skipped,confirm) && skipped.battle.gravityFrames == GRAVITY_PRESS_FRAMES);
  CHECK(step_field_game(&skipped,confirm) && skipped.battle.prompt.step == BATTLE_OPTIONS);

  FieldBattle *battle = &game->battle;
  Encounter *fight = &battle->encounter;
  for(unsigned frame = start; frame <= back+86; frame++) {
    snes_runFrame(snes);
    int16_t samples[1068];
    snes_setSamples(snes,samples,533);
    if(frame > start) CHECK(step_field_game(game,(FieldControls){.direction=FACE_NONE}));
    CHECK(render_field_game(game,screen));
    compare_screen(snes,screen,frame);
    if(frame == start+109 || frame == reply+119) {
      CHECK(battle->last.basicAction == snes->ram[0xb7]);
      CHECK(battle->last.motionRoll == (frame == start+109 ? (high ? 0x26c4 : 0x528e)
                                                         : (high ? 0xe728 : 0xe64d)));
      CHECK(battle->last.actionRoll == lesson_streams(snes->ram).first);
      CHECK(battle->last.score == snes->ram[0x14cc]);
      CHECK(battle->last.damage.damage == snes->ram[0x14cf]);
      CHECK(battle->last.actor.side == (frame == start+109 ? ALLY_TURN : ENEMY_TURN));
    }
    /* The ROM deals under forced blank, before the hill reappears. */
    if(frame == back-9) check_lesson_deal(&skipped.battle,&skipped.battle.encounter.enemies,snes->ram);
    if(frame == back) {
      const Encounter *fast = &skipped.battle.encounter;
      CHECK(battle->rng.first == skipped.battle.rng.first && battle->rng.second == skipped.battle.rng.second);
      CHECK(fight->heroes[0].hp == fast->heroes[0].hp && fight->enemies.slots[0].hp == fast->enemies.slots[0].hp);
      CHECK(fight->hand.count == fast->hand.count);
      CHECK(!memcmp(fight->hand.cards,fast->hand.cards,fight->hand.count*sizeof(BattleCard)));
      CHECK(!memcmp(&fight->enemies.slots[0].card,&fast->enemies.slots[0].card,sizeof(BattleCard)));
    }
  }
  CHECK(fight->heroes[0].hp == snes->ram[0xb03] && fight->enemies.slots[0].hp == snes->ram[0xe03]);
  CHECK(fight->phase == ENTER_COMMANDS && fight->hand.count == HAND_SIZE-1);
  for(unsigned i = 0; i < fight->hand.count; i++) {
    BattleCard card = fight->hand.cards[i];
    uint8_t *face = snes->ram+0x143+6*i;
    CHECK(card.attack == face[0] && card.defense == face[1] && card.suit == face[2]);
  }
  CHECK(snes->ram[0x140+6*fight->hand.count] & 128);
}

/* Wait five extra cursor updates before confirming the instructions.
 * The initial opposing card is fixed, but initiative depends on the delay. */
static void compare_lesson_delay(Snes *snes, const FieldGame *start) {
  static FieldGame game;
  static FieldScreen screen;
  int size = snes_saveState(snes,NULL);
  uint8_t *state = malloc(size);
  CHECK(state && snes_saveState(snes,state) == size);
  game = *start;
  unsigned partial = 0;
  for(unsigned frame = 3100; frame <= 3693; frame++) {
    bool press = frame == 3140 || frame == 3320 || frame == 3540 || frame == 3590;
    snes_setButtonState(snes,1,PAD_A,press);
    snes_runFrame(snes);
    int16_t samples[1068];
    snes_setSamples(snes,samples,533);
    CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE,.interact=press}));
    CHECK(render_field_game(&game,screen));
    compare_screen(snes,screen,frame);
    if((press && frame < 3590) || frame == 3334) check_lesson_streams(&game.battle,snes->ram);
    if(frame >= 3549 && frame < 3590) partial += check_card_poll(&game.battle,snes->ram,frame-3549);
  }
  CHECK(partial <= 1);
  compare_lesson_exchange(snes,&game,true);
  CHECK(snes_loadState(snes,state,size));
  free(state);
}

/* Branch from the card cursor without replaying the title for each slot. */
static void compare_lesson_cards(Snes *snes, const FieldGame *start) {
  static FieldGame game;
  static FieldScreen screen;
  int size = snes_saveState(snes,NULL);
  uint8_t *state = malloc(size);
  CHECK(state && snes_saveState(snes,state) == size);
  for(unsigned slot = 1; slot < HAND_SIZE; slot++) {
    CHECK(snes_loadState(snes,state,size));
    game = *start;
    for(unsigned frame = 3516; frame <= 3653-11*slot; frame++) {
      bool move = frame >= 3520 && frame < 3520+6*slot && (frame-3520)%6 == 0;
      snes_setButtonState(snes,1,PAD_RIGHT,move);
      snes_setButtonState(snes,1,PAD_A,frame == 3550);
      snes_runFrame(snes);
      int16_t samples[1068];
      snes_setSamples(snes,samples,533);
      CHECK(step_field_game(&game,(FieldControls){.direction=move ? FACE_RIGHT : FACE_NONE,
                                                  .interact=frame == 3550}));
      CHECK(render_field_game(&game,screen));
      compare_screen(snes,screen,frame);
    }
    CHECK(game.battle.prompt.card == slot && game.battle.encounter.hand.count == HAND_SIZE-1);
  }
  CHECK(snes_loadState(snes,state,size));
  free(state);
}

/* Continue one step south of King Kai. The two players reach the
 * start of script 301 independently, then receive identical inputs. */
static void compare_gravity(const uint8_t *rom, size_t size, bool quit) {
  static FieldGame game;
  static FieldScreen screen;
  Battery battery = {0};
  CHECK(start_field_game(&game));
  CHECK(enter_story_map(&game.battle.party,battle_rules(&game.battle.rules),7,false) == 1);
  CHECK(select_field_appearance(&game.look,7,-1,NULL,false));
  CHECK(load_saved_map(&game,(Arrival){7,{128,112},FACE_UP}));
  CHECK(save_field(&game,&battery,2));
  Snes *snes = snes_init();
  CHECK(snes && snes_loadRom(snes,rom,size));
  CHECK(snes_loadBattery(snes,battery.bytes,sizeof battery.bytes));
  CHECK(load_saved_map(&game,(Arrival){7,{128,96},FACE_UP}));
  unsigned hp = game.battle.party.heroes[0].hp;
  for(unsigned i = 0; i < 50 && !game.event.lesson.tick; i++)
    CHECK(step_field_game(&game,(FieldControls){.direction=FACE_NONE,.interact=!i || game.talk.visible}));
  CHECK(game.event.lesson.tick == 1 && game.talk.cursor.script == 301);
  CHECK(game.event.gravity.roundLimit == 10);
  unsigned partial = 0;
  unsigned end = quit ? 4030 : 3653;
  for(unsigned frame = 0; frame <= end; frame++) {
    unsigned buttons = frame < 1200 ? training_buttons(frame,GOKU_TRAINING) : 0;
    if(frame >= 1200 && frame < 1216) buttons = 1u<<PAD_UP;
    if(frame >= 1216 && frame < 2400 && frame%160 == 80) buttons = 1u<<PAD_A;
    FieldControls controls = {.direction=FACE_NONE};
    if(quit && frame == 3400) {
      buttons = 1u<<PAD_DOWN;
      controls.direction = FACE_DOWN;
    }
    if(frame == 3100 || frame == 3280 || frame == 3500 ||
       (!quit && frame == 3550) || (quit && (frame == 2640 || frame == 3700))) {
      buttons = 1u<<PAD_A;
      controls.interact = true;
    }
    for(unsigned k = 0; k < 12; k++) snes_setButtonState(snes,1,k,(buttons>>k)&1);
    snes_runFrame(snes);
    int16_t samples[1068];
    snes_setSamples(snes,samples,533);
    if(frame < 2345) continue;
    if(frame == 2345) game.battle.rng = lesson_streams(snes->ram);
    else CHECK(step_field_game(&game,controls));
    if(!quit && (frame == 2575 || frame == 2624 || frame == 3100 || frame == 3110 ||
                 frame == 3280 || frame == 3294 || frame == 3500))
      check_lesson_streams(&game.battle,snes->ram);
    if(!quit && frame >= 3509 && frame < 3550)
      partial += check_card_poll(&game.battle,snes->ram,frame-3509);
    if(frame == 2576) check_lesson_deal(&game.battle,&game.event.lesson.gravity,snes->ram);
    CHECK(render_field_game(&game,screen));
    compare_screen(snes,screen,frame);
    if(!quit && frame == 3099) compare_lesson_delay(snes,&game);
    if(!quit && frame == 3515) compare_lesson_cards(snes,&game);
  }
  if(quit) {
    CHECK(!game.event.active && !game.returnFrame && game.battle.encounter.phase == NO_BATTLE);
    CHECK(!game.training.trainingWins && game.battle.party.heroes[0].hp == hp);
    CHECK(game.objects.map == 7 && game.field.player.position.y == 96);
  } else {
    CHECK(partial <= 3);
    compare_lesson_exchange(snes,&game,false);
  }
  snes_free(snes);
}

static void compare_namek_rescue(const uint8_t *rom, size_t size, RescueRoute route) {
  bool decline = route == DECLINE_AID, empty = route == EMPTY_BAG_AID;
  static FieldGame game;
  static FieldScreen screen;
  Battery battery = {0};
  prepare_rescue(&game,false);
  if(empty) game.inventory = (SupportInventory){0};
  if(route == GIVE_KI) add_cargo_party(&game);
  CHECK(save_field(&game,&battery,2));
  Snes *snes = snes_init();
  CHECK(snes && snes_loadRom(snes,rom,size));
  CHECK(snes_loadBattery(snes,battery.bytes,sizeof battery));
  fill_terrain_window(&game.mapWindow,&game.terrain.map,game.field.camera.position);
  game.mapCycle = 15;
  game.pose = field_pose(POSE_WALK,FACE_UP,1);
  /* The empty bag skips the two unsuccessful attempts. Keep the
   * remaining inputs at the same intervals from card acceptance. */
  unsigned last = decline ? 1980 : empty ? 3270 : 3520;
  for(unsigned frame = 0; frame <= last; frame++) {
    unsigned buttons = frame < 1200 ? training_buttons(frame,GOKU_TRAINING) : 0;
    unsigned reply = empty ? frame+210 : frame;
    bool advance = !decline && rescue_advance(reply);
    if(frame == 1200) buttons = 1u<<PAD_UP;
    if(frame == 1250 || frame == 1320 || frame == 1430 || frame == 1550 ||
       frame == 1650 || (!empty && (frame == 1750 || frame == 1860)) || advance)
      buttons = 1u<<PAD_A;
    if(decline && frame == 1525) buttons = 1u<<PAD_DOWN;
    if(route == GIVE_KI && frame == 3420) buttons = 1u<<PAD_A;
    if(route == GIVE_KI && frame == 1800) buttons = 1u<<PAD_RIGHT;
    for(unsigned k = 0; k < 12; k++) snes_setButtonState(snes,1,k,(buttons>>k)&1);
    snes_runFrame(snes);
    int16_t samples[1068];
    snes_setSamples(snes,samples,533);
    if(frame < 1252) continue;
    FieldControls key = {.direction=decline && frame == 1527 ? FACE_DOWN :
                                     route == GIVE_KI && frame == 1802 ? FACE_RIGHT : FACE_NONE,
                         .menu=frame == 1252 || frame == 3422,
                         .interact=frame == 1321 || frame == 1432 || frame == 1551};
    if(decline) key.interact |= frame == 1652 || frame == 1752 || frame == 1862;
    else {
      key.interact |= frame == 1651 || (route == GIVE_KI && (frame == 1751 || frame == 1861));
      key.interact |= rescue_advance(reply-2);
    }
    CHECK(step_field_game(&game,key));
    CHECK(render_field_game(&game,screen));
    compare_screen(snes,screen,frame);
    if(route == GIVE_KI && (frame == 1651 || frame == 1751))
      CHECK(game.inventory.count == 2 && game.talk.prompt == RESCUE_CARD);
    if(!decline && reply == 1861) CHECK(game.soundCue == CUE_RESCUE);
    if(!decline && reply >= 3320) {
      CHECK(game.inventory.count == snes->ram[0x1b2]);
      /* Continue counts the guest in $01BB. The engine tracks
       * regular fighters separately from Cargo. */
      unsigned occupied = game.event.partyCount + (route == GIVE_KI);
      CHECK(occupied <= ALLY_SLOTS && occupied == snes->ram[0x1bb]);
      for(unsigned i = 0; i < occupied; i++) {
        const Hero *hero = &game.battle.party.heroes[i];
        CHECK(hero->active && hero->type == snes->ram[0xb01+32*i]);
        CHECK(hero->path == snes->ram[0xb1c+32*i]);
      }
      if(route == GIVE_KI) CHECK(game.battle.party.heroes[occupied-1].type == F_CARGO);
    }
  }
  CHECK(game.inventory.count == (empty ? 1 : 2));
  if(!empty) CHECK(game.inventory.cards[0].type == CARD_KING_KAI);
  CHECK(game.flags[0] == snes->ram[0x170]);
  CHECK(!game.event.active && !game.talk.visible && !game.aid.active);
  CHECK(game.fieldMenu == (route == GIVE_KI));
  if(route == GIVE_KI) {
    CHECK(game.battle.party.heroes[6].type == F_TSUMURI);
    CHECK(game.battle.party.heroes[7].type == F_MAIMA);
    CHECK(game.battle.party.heroes[8].type == F_CARGO);
  }
  if(decline) CHECK(game.flags[2] & 128);
  else CHECK(game.inventory.count && game.inventory.cards[game.inventory.count-1].type == CARD_TWO_STAR);
  snes_free(snes);
}

typedef enum { APPLY_ORDER, REJECT_ORDER, UNDO_ORDER, SWAP_TWO } OrderRoute;

/* One controller script drives both implementations. Pick Piccolo
 * first and leave Goku for the automatic final slot. */
static FieldControls order_buttons(OrderRoute route, unsigned frame) {
  FieldControls key = {.direction=FACE_NONE};
  if(frame == 1250) key.menu = true;
  if(frame == 1320) key.direction = FACE_UP;
  if(frame == 1420 || frame == 1460 || frame == 1570) key.direction = FACE_DOWN;
  if(frame == 1360 || frame == 1500 || frame == 1610) key.interact = true;
  if(route == SWAP_TWO) {
    if(frame == 1680) key.interact = true;
    if(frame == 1760) key.menu = true;
    return key;
  }
  if(frame >= 1650 && frame <= 1890 && (frame-1650)%40 == 0) key.interact = true;
  if(route == UNDO_ORDER) {
    key.leave = frame == 1930 || frame == 1970;
    if(frame == 2010 || frame == 2050 || frame == 2090) key.interact = true;
    if(frame == 2130) key.menu = true;
  } else {
    if(frame == 1930) key.interact = true;
    if(route == REJECT_ORDER) {
      if(frame == 1910) key.direction = FACE_DOWN;
      key.leave = frame == 1950 || frame == 1990 || frame == 2030;
    } else if(frame == 2010) key.menu = true;
  }
  return key;
}

/* A fresh Continue followed by one step north puts the player
 * just above the rescue site. */
static void compare_field_order(const uint8_t *rom, size_t size, OrderRoute route) {
  static FieldGame game;
  static FieldScreen screen;
  Battery battery = {0};
  CHECK(start_field_game(&game));
  game.flags[0] = 0x78;
  game.flags[3] = 0x58;
  CHECK(select_field_appearance(&game.look,9,-1,NULL,false));
  CHECK(load_saved_map(&game,(Arrival){9,{2432,588},FACE_UP}));
  game.field.camera.position = (WorldPoint){2304,480};
  game.inventory.count = 2;
  game.inventory.cards[0] = (SupportCard){CARD_KING_KAI,support_attributes[CARD_KING_KAI]};
  game.inventory.cards[1] = (SupportCard){KI_10_CARD,support_attributes[KI_10_CARD]};
  FieldParty *party = &game.battle.party;
  if(route != SWAP_TWO) {
    add_cargo_party(&game);
    uint8_t count = story_party_count(party);
    CHECK(apply_story_party(party,battle_rules(&game.battle.rules),
                            (StoryCommand){.op=STORY_RECRUIT_PAIR},&count));
  }
  CHECK(save_field(&game,&battery,2));
  Hero original[ALLY_SLOTS];
  memcpy(original,party->heroes,sizeof original);
  Snes *snes = snes_init();
  CHECK(snes && snes_loadRom(snes,rom,size));
  CHECK(snes_loadBattery(snes,battery.bytes,sizeof battery));
  game.field.player.position.y--;
  game.field.camera.position.y = 467;
  fill_terrain_window(&game.mapWindow,&game.terrain.map,game.field.camera.position);
  game.mapCycle = 15;
  game.pose = field_pose(POSE_WALK,FACE_UP,1);

  static const unsigned last[] = {2099,2200,2200,1830};
  static const unsigned commit[] = {1932,0,2092,1682};
  for(unsigned frame = 0; frame <= last[route]; frame++) {
    unsigned buttons = frame < 1200 ? training_buttons(frame,GOKU_TRAINING) : 0;
    FieldControls pad = order_buttons(route,frame);
    if(frame == 1200 || pad.direction == FACE_UP) buttons = 1u<<PAD_UP;
    if(pad.direction == FACE_DOWN) buttons = 1u<<PAD_DOWN;
    if(pad.interact || pad.menu) buttons = 1u<<PAD_A;
    if(pad.leave) buttons = 1u<<PAD_B;
    for(unsigned k = 0; k < 12; k++) snes_setButtonState(snes,1,k,(buttons>>k)&1);
    snes_runFrame(snes);
    int16_t samples[1068];
    snes_setSamples(snes,samples,533);
    if(frame < 1252) continue;
    /* Ordinary input arrives after two frames. Removing a staged
     * fighter requires one additional frame to restore the name. */
    FieldControls key = order_buttons(route,frame-2);
    if(route == UNDO_ORDER) key.leave = order_buttons(route,frame-3).leave;
    CHECK(step_field_game(&game,key));
    CHECK(render_field_game(&game,screen));
    compare_screen(snes,screen,frame);
    if(!commit[route] || frame < commit[route]) CHECK(!memcmp(original,party->heroes,sizeof original));
  }
  CHECK(game.fieldMenu == (route != REJECT_ORDER));
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    if(!party->heroes[i].active) continue;
    CHECK(party->heroes[i].type == snes->ram[0xb01+32*i]);
    CHECK(party->heroes[i].path == snes->ram[0xb1c+32*i]);
  }
  snes_free(snes);
}

/* The selector stores zero-based speeds. Sweep both boundaries on the
 * slowest route and back out without applying a change on the last. */
enum { CANCEL_SPEED = 5 };

static FieldControls speed_buttons(unsigned speed, unsigned frame) {
  FieldControls key = {.direction=FACE_NONE};
  key.menu = frame == 1250;
  key.interact = frame == 1360 || frame == 1540;
  if(frame == 1320) key.direction = FACE_UP;
  if(frame == 1420 || frame == 1460 || frame == 1500) key.direction = FACE_DOWN;
  if(speed == 4 && (frame == 1600 || frame == 1640 || frame == 1680)) key.direction = FACE_RIGHT;
  if(speed == 3 && frame == 1600) key.direction = FACE_RIGHT;
  if(((speed < 2 || speed == CANCEL_SPEED) && frame == 1600) ||
     (speed == 0 && frame == 1640) || (speed == 4 && frame == 1720)) key.direction = FACE_LEFT;
  if(speed == CANCEL_SPEED) key.leave = frame == 1690 || frame == 1760 || frame == 1830;
  else {
    key.interact |= frame == 1760;
    key.menu |= frame == 1840;
  }
  return key;
}

static Snes *start_settings_test(FieldGame *game, Battery *battery, const uint8_t *rom,
                                 size_t size, bool fullParty) {
  prepare_rescue(game,fullParty);
  if(fullParty) {
    add_cargo_party(game);
    FieldParty *party = &game->battle.party;
    uint8_t count = story_party_count(party);
    CHECK(apply_story_party(party,battle_rules(&game->battle.rules),
                            (StoryCommand){.op=STORY_RECRUIT_PAIR},&count));
  }
  CHECK(save_field(game,battery,2));
  Snes *snes = snes_init();
  CHECK(snes && snes_loadRom(snes,rom,size));
  CHECK(snes_loadBattery(snes,battery->bytes,sizeof *battery));
  /* Without the injured Namekians in front, the first step moves north. */
  if(fullParty) {
    game->field.player.position.y--;
    game->field.camera.position.y--;
  }
  fill_terrain_window(&game->mapWindow,&game->terrain.map,game->field.camera.position);
  game->mapCycle = 15;
  game->pose = field_pose(POSE_WALK,FACE_UP,1);
  return snes;
}

static void run_settings_frame(Snes *snes, unsigned frame, FieldControls pad) {
  unsigned buttons = frame < 1200 ? training_buttons(frame,GOKU_TRAINING) : 0;
  if(frame == 1200 || pad.direction == FACE_UP) buttons = 1u<<PAD_UP;
  if(pad.direction == FACE_DOWN) buttons = 1u<<PAD_DOWN;
  if(pad.direction == FACE_LEFT) buttons = 1u<<PAD_LEFT;
  if(pad.direction == FACE_RIGHT) buttons = 1u<<PAD_RIGHT;
  if(pad.menu || pad.interact) buttons = 1u<<PAD_A;
  if(pad.leave) buttons = 1u<<PAD_B;
  for(unsigned k = 0; k < 12; k++) snes_setButtonState(snes,1,k,(buttons>>k)&1);
  snes_runFrame(snes);
  int16_t samples[1068];
  snes_setSamples(snes,samples,533);
}

static void compare_field_speed(const uint8_t *rom, size_t size, unsigned speed) {
  static FieldGame game, restored;
  static FieldScreen screen;
  Battery battery = {0};
  Snes *snes = start_settings_test(&game,&battery,rom,size,false);
  bool cancel = speed == CANCEL_SPEED;
  for(unsigned frame = 0; frame <= (cancel ? 1870u : 2170u); frame++) {
    FieldControls pad = speed_buttons(speed,frame);
    if(frame == 1920) pad.interact = true;
    run_settings_frame(snes,frame,pad);
    if(frame < 1252) continue;
    FieldControls key = speed_buttons(speed,frame-2);
    /* Talk starts one frame before the command cursor locks. */
    if(frame == 1921) key.interact = true;
    CHECK(step_field_game(&game,key));
    CHECK(render_field_game(&game,screen));
    compare_screen(snes,screen,frame);
    CHECK(game.messageSpeed == (cancel || frame < 1762 ? 2 : speed));
    if(frame == (cancel ? 1860u : 1820u)) {
      CHECK(!game.fieldMenu && game.messageSpeed == snes->ram[0x1d0]);
      CHECK(save_field(&game,&battery,1) && load_field(&restored,&battery,1));
      CHECK(restored.messageSpeed == game.messageSpeed);
    }
  }
  if(!cancel) CHECK(game.aid.ready && game.talk.cursor.script == CARGO_PLEA);
  snes_free(snes);
}

enum { BACK_FROM_SLOTS = SAVE_SLOTS, DECLINE_SAVE };

static FieldControls save_buttons(unsigned route, unsigned frame) {
  FieldControls key = {.direction=FACE_NONE,.menu=frame == 1250,
                       .interact=frame == 1360 || frame == 1580};
  if(frame == 1320) key.direction = FACE_UP;
  if(frame == 1420 || frame == 1460 || frame == 1500 || frame == 1540) key.direction = FACE_DOWN;
  if(route == DECLINE_SAVE) {
    if(frame == 1640) key.direction = FACE_DOWN;
    key.interact |= frame == 1690;
    key.leave = frame == 1760 || frame == 1830;
    return key;
  }
  key.interact |= frame == 1650;
  if(frame == 1710 && route != 0) key.direction = route == 2 ? FACE_UP : FACE_DOWN;
  if(route == BACK_FROM_SLOTS)
    key.leave = frame == 1760 || frame == 1830 || frame == 1900 || frame == 1970;
  else {
    key.interact |= frame == (route == 1 ? 1760u : 1770u) || frame == 1870;
    key.menu |= frame == 1950;
  }
  return key;
}

static void check_backup(Battery battery, unsigned slot, const SaveRecord *primary) {
  /* Damage a byte in the primary without touching the slot signature. */
  battery.bytes[0x100+slot*0x500] ^= 1;
  SaveRecord backup;
  CHECK(read_save(&battery,slot,&backup) == SAVE_BACKUP);
  CHECK(!memcmp(primary,&backup,sizeof backup));
}

static void compare_save_menu(const uint8_t *rom, size_t size, unsigned route) {
  static FieldGame game, restored;
  static FieldScreen screen;
  Battery battery = {0}, cartridge;
  Snes *snes = start_settings_test(&game,&battery,rom,size,false);
  bool wrote = false;
  for(unsigned frame = 0; frame <= 2040; frame++) {
    run_settings_frame(snes,frame,save_buttons(route,frame));
    if(frame < 1252) continue;
    CHECK(step_field_game(&game,save_buttons(route,frame-2)));
    if(game.saveRequest) {
      CHECK(!wrote && route < SAVE_SLOTS && game.saveRequest == route+1);
      CHECK(save_field(&game,&battery,route));
      finish_field_save(&game,true);
      wrote = true;
    }
    CHECK(render_field_game(&game,screen));
    compare_screen(snes,screen,frame);
  }
  CHECK(wrote == (route < SAVE_SLOTS));
  CHECK(snes_saveBattery(snes,cartridge.bytes) == BATTERY_SIZE);
  for(unsigned slot = 0; slot < SAVE_SLOTS; slot++) {
    SaveRecord original, portable;
    SaveStatus status = read_save(&battery,slot,&portable);
    CHECK(read_save(&cartridge,slot,&original) == status);
    if(slot != route) {
      if(status == SAVE_PRIMARY) CHECK(!memcmp(&original,&portable,sizeof original));
      continue;
    }
    CHECK(status == SAVE_PRIMARY);
    CHECK(!memcmp(original.progress,portable.progress,sizeof original.progress));
    /* After these 13 hero records the portable file stores extra field state. */
    CHECK(!memcmp(original.roster,portable.roster,32*GROWTH_PATHS));
    check_backup(cartridge,slot,&original);
    check_backup(battery,slot,&portable);
    CHECK(load_field(&restored,&battery,slot));
    CHECK(restored.objects.map == 9 && restored.field.player.position.y == 588);
  }
  snes_free(snes);
}

static FieldControls hand_buttons(bool cancel, unsigned frame) {
  FieldControls key = {.direction=frame == 1320 ? FACE_UP : FACE_NONE,
                       .menu=frame == 1250, .interact=frame == 1360 || frame == 1420};
  /* An early press between the second and third flips must not skip the others. */
  if(frame == 1465 || frame == 1580) {
    key.leave = cancel;
    key.interact = !cancel;
  }
  if(cancel) key.leave |= frame == 1650 || frame == 1720;
  else key.menu |= frame == 1660;
  return key;
}

static void compare_field_hand(const uint8_t *rom, size_t size, bool cancel) {
  static FieldGame game;
  static FieldScreen screen;
  Battery battery = {0};
  Snes *snes = start_settings_test(&game,&battery,rom,size,false);
  const PlayerHand original = game.battle.party.hand;
  for(unsigned frame = 0; frame <= 1810; frame++) {
    run_settings_frame(snes,frame,hand_buttons(cancel,frame));
    if(frame < 1252) continue;
    CHECK(step_field_game(&game,hand_buttons(cancel,frame-2)));
    CHECK(render_field_game(&game,screen));
    compare_screen(snes,screen,frame);
    CHECK(!memcmp(&game.battle.party.hand,&original,sizeof original));
  }
  CHECK(game.fieldMenu == !cancel);
  snes_free(snes);
}

typedef enum { PICCOLO_COSTS, GOKU_BACK, EMPTY_CELL, FULL_GRID } StatsRoute;

static FieldControls stats_buttons(StatsRoute route, unsigned frame) {
  FieldControls key = {.direction=FACE_NONE,.menu=frame == 1250,
                       .interact=frame == 1360 || frame == 1460};
  if(frame == 1320) key.direction = FACE_UP;
  if(frame == 1420) key.direction = FACE_DOWN;
  switch(route) {
    case PICCOLO_COSTS:
      if(frame == 1540) key.direction = FACE_RIGHT;
      if(frame == 1700 || frame == 1750) key.direction = FACE_DOWN;
      if(frame == 1810) key.direction = FACE_UP;
      key.interact |= frame == 1610 || frame == 1900;
      key.menu |= frame == 1980;
      break;
    case GOKU_BACK:
      key.interact |= frame == 1540;
      if(frame == 1620) key.direction = FACE_DOWN;
      key.leave = frame == 1700 || frame == 1790 || frame == 1860 || frame == 1930;
      break;
    case EMPTY_CELL:
      if(frame == 1560) key.direction = FACE_LEFT;
      if(frame == 1690) key.direction = FACE_RIGHT;
      if(frame == 1810) key.direction = FACE_UP;
      key.interact |= frame == 1620 || frame == 1750 || frame == 1900;
      break;
    case FULL_GRID:
      if(frame == 1580) key.direction = FACE_UP;
      if(frame == 1630) key.direction = FACE_LEFT;
      key.interact |= frame == 1690;
      key.leave = frame == 1780 || frame == 1870 || frame == 1980;
      break;
  }
  return key;
}

static void compare_field_stats(const uint8_t *rom, size_t size, StatsRoute route) {
  static FieldGame game;
  static FieldScreen screen;
  Battery battery = {0};
  Snes *snes = start_settings_test(&game,&battery,rom,size,route == FULL_GRID);
  Hero original[ALLY_SLOTS];
  memcpy(original,game.battle.party.heroes,sizeof original);
  for(unsigned frame = 0; frame <= 2040; frame++) {
    run_settings_frame(snes,frame,stats_buttons(route,frame));
    if(frame < 1252) continue;
    CHECK(step_field_game(&game,stats_buttons(route,frame-2)));
    CHECK(render_field_game(&game,screen));
    compare_screen(snes,screen,frame);
    const BattlePrompt *p = &game.battle.prompt;
    if(route == EMPTY_CELL && frame == 1622)
      CHECK(p->step == VIEW_STATS && p->cursor == 2 && game.soundCue == CUE_CONFIRM);
    if(route == PICCOLO_COSTS && frame == 1702)
      CHECK(p->step == FIGHTER_STATS && p->actor == 1 && p->cursor == 1);
    if(route == FULL_GRID && frame == 1830) CHECK(p->step == VIEW_STATS && p->cursor == 8);
  }
  CHECK(!memcmp(original,game.battle.party.heroes,sizeof original));
  CHECK(game.fieldMenu == (route == PICCOLO_COSTS || route == FULL_GRID));
  snes_free(snes);
}

/* Compare the actual displayed Mode 7 transform. Message windows can
 * freeze the camera without stopping the frame counter. */
static void compare_raditz_camera(const uint8_t *rom, size_t size, unsigned delay, unsigned close, unsigned duration) {
  static FieldGame game;
  Snes *snes = snes_init();
  CHECK(snes && snes_loadRom(snes,rom,size));
  CHECK(start_title(&game));
  FieldControls confirm = {.direction=FACE_NONE,.interact=true};
  FieldControls idle = {.direction=FACE_NONE};
  CHECK(step_field_game(&game,confirm));
  unsigned last = 1500+delay;
  unsigned departure = last+close;
  unsigned matched = 0;
  for(unsigned frame = 1; frame < departure+duration; frame++) {
    snes_setButtonState(snes,1,3,frame == 300 || frame == 301 || frame == 600 || frame == 601);
    bool press = frame == 900 || frame == 1200 || frame == last;
    snes_setButtonState(snes,1,8,press || frame == 901 || frame == 1201 || frame == last+1);
    snes_runFrame(snes);
    int16_t samples[1068];
    snes_setSamples(snes,samples,533);
    if(frame < 630 || (frame >= last && frame < departure)) continue;
    CHECK(step_field_game(&game,frame == 630 || press || frame == departure ? confirm : idle));
    const struct RaditzCamera *c = &game.raditzCamera;
    FlightMatrix matrix = flight_matrix(c->angle,c->scale,c->scale);
    const int16_t *m = snes->ppu->m7matrix;
    if(matrix.xx != m[0] || matrix.xy != m[1] || matrix.yx != m[2] || matrix.yy != m[3] ||
       c->centerX != m[4] || 256-c->centerX != m[5] ||
       (c->panX&8191) != m[6] || (c->panY&8191) != m[7]) {
      fprintf(stderr,"Frame %u C (%d,%d) pivot %d pan (%d,%d) ROM (%d,%d) pivot %d pan (%d,%d)\n",
              frame,matrix.xx,matrix.xy,c->centerX,c->panX,c->panY,m[0],m[1],m[4],m[6],m[7]);
      CHECK(false);
    }
    matched++;
  }
  CHECK(game.opening == RADITZ_DEPARTS);
  CHECK(step_field_game(&game,idle) && game.opening == PLAYING);
  printf("Raditz camera matched %u frames with %u additional reading frames.\n",matched,delay);
  snes_free(snes);
}

int main(int argc, char **argv) {
  size_t size;
  CHECK(argc == 2 || argc == 3);
  uint8_t *rom = dbz_read_rom(argv[1],&size);
  CHECK(rom);
  if(argc == 3 && !strcmp(argv[2],"--raditz")) {
    compare_raditz_camera(rom,size,0,6,89);
    compare_raditz_camera(rom,size,110,3,90);
    compare_raditz_camera(rom,size,160,6,89);
    compare_raditz_camera(rom,size,320,6,89);
    free(rom);
    return 0;
  }
  if(argc == 3 && !strcmp(argv[2],"--gravity")) {
    compare_gravity(rom,size,false);
    compare_gravity(rom,size,true);
    free(rom);
    puts("Matched King Kai’s gravity menu, five card choices, first exchange, next deal and quit route.");
    return 0;
  }
  if(argc == 3 && !strcmp(argv[2],"--snake-way")) {
    /* A long pause lets Goku drift farther left and shortens his exit. */
    FlightTrace flight = {
      .scene=20, .chapter=5, .script=88, .nextScript=118, .fadeStart=1398, .firstPrompt=1537,
      .firstPress=1700, .pageTime=200, .lastPress=1900, .lastFrame=2050
    };
    compare_flight(rom,size,flight);
    flight.firstPress += 3000;
    flight.lastPress += 3000;
    flight.lastFrame = 5038;
    flight.fastNarration = true;
    compare_flight(rom,size,flight);
    free(rom);
    puts("Matched Snake Way through the zoom and arrival on King Kai's planet with both reading pauses.");
    return 0;
  }
  if(argc == 3 && !strcmp(argv[2],"--retreat")) {
    /* No Tail, then two Tail runs starting the walk on opposite frames. */
    compare_pose_scene(rom,size,7,1300,1304,5920);
    compare_pose_scene(rom,size,7,1350,1304,3210);
    compare_pose_scene(rom,size,7,1351,1304,3211);
    free(rom);
    return 0;
  }
  if(argc == 3 && !strcmp(argv[2],"--voyage")) {
    /* From the island countdown through narration 125 and the landing.
     * The two schedules accelerate different pages of the journey. */
    compare_pose_scene(rom,size,9,1850,1841,4490);
    compare_pose_scene(rom,size,9,1930,1841,4900);
    free(rom);
    return 0;
  }
  if(argc == 3 && !strcmp(argv[2],"--landing")) {
    /* Follow both landings through Goku’s departure. The later confirmation
     * also puts an A press in the middle of his first page. */
    compare_pose_scene(rom,size,16,1300,1275,2396);
    compare_pose_scene(rom,size,16,2020,1275,2566);
    free(rom);
    return 0;
  }
  if(argc == 3 && !strcmp(argv[2],"--launch")) {
    /* Dismiss the narration before the stars appear, then leave
     * it on screen until the ship reaches cruising speed. */
    compare_pose_scene(rom,size,21,1300,1276,2016);
    compare_pose_scene(rom,size,21,2070,1276,2193);
    free(rom);
    return 0;
  }
  if(argc == 3 && !strcmp(argv[2],"--village")) {
    compare_pose_scene(rom,size,10,1300,1276,1409);
    free(rom);
    return 0;
  }
  if(argc == 3 && !strcmp(argv[2],"--wake")) {
    compare_pose_scene(rom,size,25,1621,1243,2010);
    compare_pose_scene(rom,size,25,1300,1243,2046);
    free(rom);
    return 0;
  }
  if(argc == 3 && !strcmp(argv[2],"--carry")) {
    compare_pose_scene(rom,size,17,2023,1287,2676);
    compare_pose_scene(rom,size,17,1300,1287,2776);
    free(rom);
    return 0;
  }
  if(argc == 3 && !strcmp(argv[2],"--raditz-chapters")) {
    /* Start with narration 112 and keep the same FieldGame through
     * the cave, manual card selection both kicks and Gohan’s follow-up. */
    compare_pose_scene(rom,size,1,1300,1243,13460);
    free(rom);
    return 0;
  }
  if(argc == 3 && !strcmp(argv[2],"--aftermath")) {
    compare_pose_scene(rom,size,1,1300,1518,2752);
    free(rom);
    return 0;
  }
  if(argc == 3 && !strcmp(argv[2],"--wilderness")) {
    compare_pose_scene(rom,size,3,1300,1408,2312);
    compare_pose_scene(rom,size,3,1633,1408,2315);
    free(rom);
    return 0;
  }
  if(argc == 3 && !strcmp(argv[2],"--lookout")) {
    compare_pose_scene(rom,size,4,1300,1598,2185);
    free(rom);
    return 0;
  }
  if(argc == 3 && !strcmp(argv[2],"--force")) {
    compare_pose_scene(rom,size,15,1300,1751,2850);
    free(rom);
    return 0;
  }
  if(argc == 3 && !strcmp(argv[2],"--transformation")) {
    /* Start growth on either side of a four-frame pose boundary. */
    compare_pose_scene(rom,size,26,1549,1257,2113);
    compare_pose_scene(rom,size,26,1550,1257,2113);
    free(rom);
    return 0;
  }
  if(argc == 3 && !strcmp(argv[2],"--arrival")) {
    FlightTrace arrival = {
      .scene=6, .chapter=9, .script=68, .nextScript=122, .fadeStart=1521, .firstPrompt=1881,
      .firstPress=1881, .pageTime=80, .lastPress=2201, .lastFrame=2504
    };
    compare_flight(rom,size,arrival);
    arrival.fastNarration = arrival.earlyReturn = true;
    compare_flight(rom,size,arrival);
    free(rom);
    return 0;
  }
  if(argc == 3 && !strcmp(argv[2],"--dragons")) {
    compare_dragon(rom,size,8,false);
    compare_dragon(rom,size,18,false);
    compare_dragon(rom,size,8,true);
    compare_dragon(rom,size,18,true);
    free(rom);
    return 0;
  }
  if(argc == 3 && !strcmp(argv[2],"--pods")) {
    /* Hold the first prompt through a full wrap of the slower stars. */
    compare_flight(rom,size,(FlightTrace){
      .scene=2, .chapter=1, .script=87, .nextScript=114, .fadeStart=1414, .firstPrompt=1618,
      .firstPress=2801, .pageTime=160, .lastPress=3921, .lastFrame=4078
    });
    free(rom);
    puts("Matched both Saiyan pods from fade-in through all eight pages and departure.");
    return 0;
  }
  if(argc == 3 && !strcmp(argv[2],"--stats")) {
    for(StatsRoute route = PICCOLO_COSTS; route <= FULL_GRID; route++)
      compare_field_stats(rom,size,route);
    free(rom);
    puts("Matched party stats, grid navigation, technique costs and both exits.");
    return 0;
  }
  if(argc == 3 && !strcmp(argv[2],"--hand")) {
    compare_field_hand(rom,size,false);
    compare_field_hand(rom,size,true);
    free(rom);
    puts("Matched all five field card reveals, confirmation and cancellation.");
    return 0;
  }
  if(argc == 3 && !strcmp(argv[2],"--save-menu")) {
    for(unsigned route = 0; route <= DECLINE_SAVE; route++) compare_save_menu(rom,size,route);
    free(rom);
    puts("Matched all three save slots, backtracking and declining the save.");
    return 0;
  }
  if(argc == 3 && !strcmp(argv[2],"--speed")) {
    for(unsigned speed = 0; speed <= CANCEL_SPEED; speed++) compare_field_speed(rom,size,speed);
    free(rom);
    puts("Matched all five message speeds and cancellation, including save and reload.");
    return 0;
  }
  if(argc == 3 && !strcmp(argv[2],"--order")) {
    for(OrderRoute route = APPLY_ORDER; route <= SWAP_TWO; route++) compare_field_order(rom,size,route);
    free(rom);
    puts("Matched party order selection, rejection, undo and return to the map.");
    return 0;
  }
  if(argc == 3 && !strcmp(argv[2],"--namek")) {
    compare_namek_rescue(rom,size,GIVE_KI);
    compare_namek_rescue(rom,size,DECLINE_AID);
    compare_namek_rescue(rom,size,EMPTY_BAG_AID);
    free(rom);
    puts("Matched the Namek rescue question, card selection and both responses.");
    return 0;
  }
  if(argc == 3 && !strcmp(argv[2],"--shop")) {
    for(ShopRoute route = BUY_ITEM; route <= LAST_SALE; route++) compare_shop(rom,size,route);
    free(rom);
    puts("Matched ten shop routes through trades, refusals, cancellation and room return.");
    return 0;
  }
  if(argc == 3 && !strcmp(argv[2],"--ki")) {
    compare_training(rom,size,FIRST_MATCH);
    compare_training(rom,size,GOKU_TRAINING);
    compare_training(rom,size,PICCOLO_TRAINING);
    compare_training(rom,size,MISSED_TRAINING);
    compare_training(rom,size,LOW_KI_TRAINING);
    free(rom);
    puts("Matched the training escape and four Ki routes through room reload.");
    return 0;
  }
  if(argc == 3) {
    compare_game_over(rom,size,argv[2]);
    free(rom);
    return 0;
  }
  for(Route r = ATTACK_UP; r <= REDEAL_LATE; r++) compare_continue(rom,size,r);
  puts("Matched hand boosts, swap, cancellation, warning and two redeals from shared starting seeds.");
  compare_continue(rom,size,RESTORE_KI);
  compare_continue(rom,size,RESTORE_BOTH);
  compare_continue(rom,size,HEAL);
  compare_continue(rom,size,CANCEL_HEAL);
  compare_continue(rom,size,FULL_HEALTH);
  compare_continue(rom,size,PAGE_CARDS);
  compare_continue(rom,size,LOCKED_USE);
  compare_continue(rom,size,DROP_LAST);
  compare_continue(rom,size,CANCEL_DROP);
  compare_continue(rom,size,DISCARD_CARD);
  compare_continue(rom,size,KEEP_RADAR);
  compare_continue(rom,size,CHANGE_ALTITUDE);
  compare_continue(rom,size,WALK);
  compare_continue(rom,size,CAVE_WALK);
  compare_continue(rom,size,CAVE_CAPSULE);
  compare_continue(rom,size,SEARCH_CAPSULE);
  compare_continue(rom,size,FAST_CAPSULE);
  compare_continue(rom,size,FULL_CAPSULE);
  compare_continue(rom,size,REPLACE_CAPSULE);
  compare_continue(rom,size,HEAL_CAPSULE);
  compare_continue(rom,size,CRUISE);
  compare_continue(rom,size,BOOST);
  free(rom);
  puts("Matched field recovery, cancellation and full-health warning frame by frame.");
  puts("Matched 1,159 continuous frames through inventory paging and returning to the field.");
  puts("Matched discard, empty inventory, cancellation, locked use and Dragon Radar protection frame by frame.");
  puts("Matched 2,516 frames through capsule pickup and the second search with normal and accelerated text.");
  puts("Matched 3,875 full-bag frames through declining, discarding and healing.");
  puts("Matched four 798-frame movement routes, 869 cave frames and 1,079 frames of takeoff, landing and menu cancellation.");
  return 0;
}
