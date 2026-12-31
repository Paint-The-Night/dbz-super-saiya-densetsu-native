/* Compare Continue through the return to Kame House with Rev 1. */
#include "field_game.h"
#include "rom.h"
#include "snes.h"
#include <stdio.h>
#include <stdlib.h>

#define CHECK(expr) do { if(!(expr)) { fprintf(stderr,"line %d: %s\n",__LINE__,#expr); exit(1); } } while(0)

static Facing movement(unsigned frame) {
  if(frame >= 1210 && frame < 1226) return FACE_RIGHT;
  if(frame >= 1240 && frame < 1256) return FACE_UP;
  if(frame >= 1260 && frame < 1290) return FACE_LEFT;
  if(frame >= 1290 && frame < 1322) return FACE_DOWN;
  return FACE_NONE;
}

typedef enum { WALK, CRUISE, BOOST, CHANGE_ALTITUDE, DISCARD_CARD, KEEP_RADAR, PAGE_CARDS,
               DROP_LAST, CANCEL_DROP, LOCKED_USE, HEAL, RESTORE_KI, RESTORE_BOTH,
               CANCEL_HEAL, FULL_HEALTH, ATTACK_UP, DEFENSE_UP, MAKE_TECHNIQUE,
               CANCEL_UPGRADE, MAXED_OUT, SWAP_HAND, REDEAL } Route;

static bool hand_route(Route route) {
  return route >= ATTACK_UP && route <= REDEAL;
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
    key.interact = frame == 1280 || frame == 1400 || frame == 1480 ||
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

static void compare_continue(const uint8_t *rom, size_t size, Route route) {
  bool flying = route == CRUISE || route == BOOST;
  bool boost = route == BOOST;
  bool altitude = route == CHANGE_ALTITUDE;
  Snes *snes = snes_init();
  CHECK(rom && snes && snes_loadRom(snes,rom,size));
  static FieldGame game;
  static FieldScreen screen;
  static uint8_t pixels[512*480*4];
  Battery battery = {0};
  CHECK(start_field_game(&game));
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
               route == SWAP_HAND ? CARD_TURTLE : route == REDEAL ? REDRAW_CARD : MAX_ATTACK_CARD;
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
  if(healing || paging || locked || route == CANCEL_DROP) last = 1700;
  /* The redeal RNG streams diverge when the first new face appears. */
  if(upgrade) last = route == SWAP_HAND ? 2200 :
                     route == CANCEL_UPGRADE || route == MAXED_OUT ? 1730 : 1900;
  for(unsigned frame = 0; frame <= last; frame++) {
    FieldControls command = inventory ? inventory_menu(frame,route) : altitude ? flight_menu(frame) : idle;
    Facing direction = altitude || inventory ? command.direction : movement(frame);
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
    if(frame > 542) {
      FieldControls key = frame == 581 ? (FieldControls){.direction=FACE_RIGHT} : idle;
      if(frame == 602 || frame == 721 || frame == 961) key = ok;
      if(frame == 691) key.direction = FACE_UP;
      if(frame == 901 || frame == 931) key.direction = FACE_DOWN;
      /* The field updates coordinates on the next tick and presents
       * the new scroll and sprites on the following video frame. */
      if(inventory && frame >= 1202) key = inventory_menu(frame-2,route);
      else if(altitude && frame >= 1202) key = flight_menu(frame-2);
      else if(frame >= 1212) key.direction = movement(frame-2);
      CHECK(step_field_game(&game,key));
      if(upgrade) {
        if(frame == 1560 && route < SWAP_HAND) CHECK(game.bag.change.slot == 1);
        if(frame == 1610 && route == MAXED_OUT) CHECK(game.bag.mode == BAG_HAND_WARNING);
        if(frame == last) {
          bool used = route != CANCEL_UPGRADE && route != MAXED_OUT;
          CHECK(game.inventory.count == (used ? 9 : 10));
          if(used) CHECK(game.bag.mode == BAG_CLOSED && !game.fieldMenu);
          if(route == CANCEL_UPGRADE) CHECK(game.bag.mode == BAG_ACTION);
          if(route == MAXED_OUT) CHECK(game.bag.mode == BAG_HAND && game.bag.change.slot == 1);
          CHECK(game.battle.party.hand.count == HAND_SIZE);
          if(route != REDEAL) for(unsigned i = 0; i < HAND_SIZE; i++) {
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
    if(!inventory && !altitude && frame == 1221) {
      CHECK(save_field(&game,&battery,0));
      CHECK(load_field(&game,&battery,0));
    }
    /* Supply the same random faces to both renderers during the reveal.
     * Keep the native hand intact for the next logic tick. */
    PlayerHand native = game.battle.party.hand;
    if(route == REDEAL && frame >= 1630 && game.bag.mode == BAG_CHANGING_HAND) {
      for(unsigned i = 0; i < HAND_SIZE; i++) {
        const uint8_t *face = snes->ram + 0x143 + 6*i;
        game.battle.party.hand.cards[i] = (BattleCard){face[0],face[1],face[2]};
      }
    }
    CHECK(render_field_game(&game,screen));
    game.battle.party.hand = native;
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
  snes_free(snes);
}

int main(int argc, char **argv) {
  size_t size;
  CHECK(argc == 2);
  uint8_t *rom = dbz_read_rom(argv[1],&size);
  CHECK(rom);
  for(Route r = ATTACK_UP; r <= REDEAL; r++) compare_continue(rom,size,r);
  puts("Matched hand boosts, swap, cancellation, warning and redeal with shared random faces.");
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
  compare_continue(rom,size,CRUISE);
  compare_continue(rom,size,BOOST);
  free(rom);
  puts("Matched field recovery, cancellation and full-health warning frame by frame.");
  puts("Matched 1,159 continuous frames through inventory paging and returning to the field.");
  puts("Matched discard, empty inventory, cancellation, locked use and Dragon Radar protection frame by frame.");
  puts("Matched three 798-frame movement routes and 1,079 frames of takeoff, landing and menu cancellation.");
  return 0;
}
