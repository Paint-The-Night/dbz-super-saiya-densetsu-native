#include "field_game.h"
#include "story_assets.h"
#include "dialogue_assets.h"
#include "engine/residents.h"
#include "actor_assets.h"
#include "battle_assets.h"
#include "engine/encounter.h"
#include "terrain_assets.h"
#include "rom.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t *rom;
#define CHECK(expr) do { if(!(expr)) { fprintf(stderr, "line %d: %s\n", __LINE__, #expr); exit(1); } } while(0)

static void check_card(BattleCard actual, BattleCard expected) {
  CHECK(actual.attack == expected.attack && actual.defense == expected.defense &&
        actual.suit == expected.suit);
}

static void starting_party(FieldParty *field, const BattleAssets *assets) {
  CHECK(new_game_party(field, battle_rules(assets), &assets->deck));
  CHECK(field->heroes[0].power == 416 && field->heroes[1].power == 408);
  CHECK(field->hand.count == HAND_SIZE);
}

/* The scene change between field and combat advances both random
 * streams. Seed from the first instruction at $01:F692, then let the
 * portable engine consume all the draws through the enemy retreat at $01:F90E. */
static void test_first_party(const BattleAssets *assets, FieldParty *field, unsigned group) {
  Encounter b = {0};
  RandomStreams rng = {0x0fa8, 0x8c5f};
  CHECK(begin_field_encounter(&b, battle_rules(assets), field, assets->groups,
                              REV1_GROUPS, group, &rng));
  CHECK(b.phase == ENEMY_FLED && b.opening == POWER_OPENING);
  CHECK(!battle_confirm(&b, 0) && !b.rewards.experience);
  PlayerHand original = field->hand;
  EnemyParty party = b.enemies;
  CHECK(party.count == 1 && party.layout == 0);
  const Enemy *enemy = &party.slots[0];
  CHECK(enemy->present && enemy->type == 4 && enemy->level == 2 && enemy->school == 3);
  CHECK(enemy->hp == 55 && enemy->ki == 24 && enemy->power == 326);
  CHECK(enemy->position.x == 128 && enemy->position.y == 152);
  EnemySprite sprite;
  CHECK(compose_enemy(&assets->types[enemy->type].shape, &sprite));
  CHECK(sprite.count == 14 && sprite.pieces[0].x == 0 && sprite.pieces[0].y == -16);
  /* Enemy silhouette isolated from frames 4,750 and 4,850. */
  static BattleImage image;
  static uint8_t pixels[BATTLE_HEIGHT * BATTLE_WIDTH * 2];
  EnemyArt art[ENEMY_SLOTS] = {0};
  CHECK(load_enemy_art(&art[0], enemy->type));
  memset(&image, 0xff, sizeof image);
  CHECK(draw_enemy_party(&image, &party, &assets->catalog, art));
  for(unsigned y = 0; y < BATTLE_HEIGHT; y++) {
    for(unsigned x = 0; x < BATTLE_WIDTH; x++) {
      unsigned index = 2 * (BATTLE_WIDTH * y + x);
      unsigned color = image.color[y][x];
      pixels[index] = color;
      pixels[index+1] = color >> 8;
    }
  }
  char digest[65];
  dbz_sha256(pixels, sizeof pixels, digest);
  CHECK(!strcmp(digest, "be1c62ceb3e863b76c7745a4ca4d7f2f100cd574232171fd662a3bb4f9b547a7"));
  const BattleCard cards[] = {{4,2,6}, {6,5,4}, {2,3,2}, {2,4,0}, {3,2,5}};
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
    BattleCard card = party.slots[i].card;
    CHECK(card.attack == cards[i].attack && card.defense == cards[i].defense &&
          card.suit == cards[i].suit);
  }
  /* Run the introduction through the power opening's retreat message.
   * The field still holds each hero's power before the battle. */
  uint32_t powers[GROWTH_PATHS] = {0};
  CHECK(save_party_power(powers, field->heroes));
  DialogueState state = {.heroes=b.heroes,.opening=b.opening,.basePowers=powers};
  DialogueCursor cursor = {0};
  DialogueCue cue;
  ActionResult result;
  CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom) && cue.value == 88);
  CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom) && result.effect == ACTION_BATTLE_INTRO);
  CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom) && cue.value == 89);
  CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom) && result.effect == ACTION_REDIRECT);
  CHECK(cursor.script == 11);
  CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom) && cue.value == 236);
  CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom) && result.effect == ACTION_ENEMY_FLED);
  CHECK(cursor.ended && b.phase == ENEMY_FLED);
  CHECK(rng.first == 0xf983 && rng.second == 0x9305);
  CHECK(return_to_field(&b, field, &assets->deck, &rng, 0));
  CHECK(b.phase == NO_BATTLE && field->heroes[0].hp == 80 && field->heroes[1].hp == 77);
  CHECK(field->heroes[0].ki == 12 && !field->heroes[0].experience);
  CHECK(field->heroes[1].ki == 12 && !field->heroes[1].experience);
  CHECK(field->hand.count == HAND_SIZE && rng.first == 0xf983 && rng.second == 0x9305);
  for(unsigned i = 0; i < HAND_SIZE; i++) check_card(field->hand.cards[i], original.cards[i]);
}

typedef enum { RETREAT_ROUTE, BASIC_ROUTE, TECHNIQUE_ROUTE, FOLLOW_UP_ROUTE, DISABLE_ROUTE, ESCAPE_ROUTE } BattleRoute;

static void replay_commands(Encounter *b, const unsigned *pressed, unsigned start, unsigned end) {
  CommandMenu *menu = &b->menu;
  for(unsigned frame = start; frame <= end && b->phase == ENTER_COMMANDS; frame++) {
    if(pressed[frame] & 0x80) {
      CHECK(menu->step == CHOOSE_CARD && menu->cursor + 1 < b->hand.count);
      menu->cursor++;
    }
    if(pressed[frame] & 0x20) {
      CHECK(menu->step == CHOOSE_TECHNIQUE);
      menu->cursor++;
    }
    if(!(pressed[frame] & 0x100)) continue;
    CHECK(battle_confirm(b, menu->cursor));
    if(menu->step == CHOOSE_HERO) frame += menu->moveIndices[menu->hero] ? 49 : 71;
  }
  CHECK(b->phase == TAKING_TURNS && b->hand.count == 3);
}

/* The replay supplies random samples at animation boundaries. Both hands
 * for round two come from a single pair of seeds at the end of round one. */
static void replay_disable(Encounter *b, FieldParty *field, const PlayerDeck *deck,
                           const unsigned *pressed) {
  RandomStreams rng = {0x09fa,0x9b99};
  TurnResult turn;
  TurnInput disable = {.accuracy=0xb5, .effect=0xb5, .followUp=0xa5, .counter=0xab};
  CHECK(play_turn(b, &rng, disable, &turn));
  CHECK(turn.actor.side == ALLY_TURN && turn.actor.slot == 0 && turn.move.id == 4);
  CHECK(turn.disableTurns == 2 && !turn.followedUp && turn.hit.hp == 45);
  CHECK(b->heroes[0].ki == 6);
  TurnInput strike = {.accuracy=0xa1, .followUp=0xf7, .counter=0x9f};
  CHECK(play_turn(b, &rng, strike, &turn));
  CHECK(turn.actor.slot == 1 && turn.score == 1 && turn.accuracy.targetDisabled);
  CHECK(turn.damage.damage == 34 && turn.hit.hp == 11);
  rng = (RandomStreams){0xfd47,0x88bf};
  CHECK(play_turn(b, &rng, (TurnInput){0}, &turn));
  CHECK(turn.actor.side == ENEMY_TURN && turn.skipped && rng.first == 0xbc55);
  rng = (RandomStreams){0xfb9c,0x61d1};
  CHECK(play_turn(b, &rng, (TurnInput){0}, &turn) && b->phase == NEED_CARDS);
  CHECK(b->enemyStatus[0].turnsLeft == 1 && b->enemies.slots[0].hp == 11);

  CHECK(deal_next_round(b, deck, &rng, 11574, 0x29));
  CHECK(rng.first == 0x565c && rng.second == 0x3979);
  const BattleCard foes[] = {{4,1,3},{1,7,6},{7,1,4},{6,6,2},{3,8,0}};
  const BattleCard hand[] = {{4,2,3},{7,7,6},{8,8,0},{1,3,2},{4,7,4}};
  CHECK(b->hand.count == HAND_SIZE);
  for(unsigned i = 0; i < HAND_SIZE; i++) check_card(b->hand.cards[i], hand[i]);
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) check_card(b->enemies.slots[i].card, foes[i]);
  replay_commands(b, pressed, 5865, 6185);
  CHECK(b->round.allies[0].card.attack == 4 && b->round.allies[1].card.attack == 7);
  CHECK(play_turn(b, &rng, (TurnInput){.accuracy=0x2f}, &turn));
  CHECK(turn.actor.side == ALLY_TURN && turn.actor.slot == 1);
  CHECK(turn.accuracy.attackNumber == 1 && turn.accuracy.targetDisabled);
  CHECK(turn.hit.defeated && turn.damage.damage == 34 && b->phase == VICTORY);
  CHECK(b->rewards.experience == 7 && b->heroes[0].ki == 6);
  CHECK(b->heroes[0].experience == 7 && b->heroes[1].experience == 7);

  rng = (RandomStreams){0x91f6,0x7343};
  CHECK(return_to_field(b, field, deck, &rng, 0xe6));
  CHECK(b->phase == NO_BATTLE && field->heroes[0].ki == 6);
  CHECK(field->heroes[0].experience == 7 && field->heroes[1].experience == 7);
  const BattleCard restored[] = {{8,8,0},{1,3,2},{4,7,4},{8,1,1},{4,5,3}};
  CHECK(field->hand.count == HAND_SIZE && rng.first == 0x63f2 && rng.second == 0x41f1);
  for(unsigned i = 0; i < HAND_SIZE; i++) check_card(field->hand.cards[i], restored[i]);
  CHECK(!return_to_field(b, field, deck, &rng, 0xe6));
}

/* Dialogue and transitions supply the ready frames and the seeds observed
 * at $01:AD04. Preserve the selection when the options reappear. */
static void replay_escape(Encounter *b, FieldParty *field, const PlayerDeck *deck,
                          const unsigned *pressed) {
  const unsigned ready[] = {4036,4180,4276,4372};
  const unsigned attempts[] = {4122,4197,4293,4389};
  const RandomStreams samples[] = {{0x0859,0x31b3},{0xedeb,0x4003},
                                   {0x126d,0xdfd7},{0x394c,0x734d}};
  const uint16_t after[] = {0x29ce,0xa5a8,0x5c32,0x1e8d};
  BattleOption option = OPTION_FIGHT;
  for(unsigned i = 0; i < 4; i++) {
    unsigned frame = ready[i];
    while(frame < 4421 && !(pressed[frame] & 256)) {
      if(pressed[frame] & 48)
        option = cycle_battle_option(option, pressed[frame] & 16, b->escapeLocked);
      frame++;
    }
    CHECK(frame == attempts[i] && option == OPTION_RUN);
    RandomStreams rng = samples[i];
    EscapeResult result = battle_escape(b, ESCAPE_NORMAL, &rng);
    CHECK(result == (i == 3 ? ESCAPE_SUCCEEDED : ESCAPE_FAILED));
    CHECK(rng.first == after[i] && rng.second == samples[i].second);
    CHECK(!b->escapeLocked && b->hand.count == HAND_SIZE);
    CHECK(b->phase == (i == 3 ? PARTY_ESCAPED : ENTER_COMMANDS));
  }
  RandomStreams rng = {0xc379,0xd043};
  CHECK(return_to_field(b, field, deck, &rng, 0));
  CHECK(rng.first == 0xc379 && rng.second == 0xd043);
  CHECK(!field->heroes[0].experience && !field->heroes[1].experience);
  CHECK(field->heroes[0].hp == 80 && field->heroes[1].hp == 77);
  const BattleCard weakened[] = {{2,2,1},{1,1,3},{5,1,5},{4,4,6},{5,5,0}};
  for(unsigned i = 0; i < HAND_SIZE; i++) check_card(field->hand.cards[i], weakened[i]);
}

static void test_battle_route(const BattleAssets *assets, FieldParty *field, unsigned group,
                              const unsigned *pressed, BattleRoute route) {
  bool technique = route == TECHNIQUE_ROUTE;
  Encounter battle = {0};
  RandomStreams rng = {0x5869, 0x7fcd};
  CHECK(group == 0);
  CHECK(begin_field_encounter(&battle, battle_rules(assets), field, assets->groups,
                              REV1_GROUPS, group, &rng));
  CHECK(battle.opening == STANDARD_OPENING);
  CHECK(rng.first == 0x8641 && rng.second == 0x3503);
  Enemy *enemy = &battle.enemies.slots[0];
  CHECK(battle.enemies.count == 1 && enemy->present && enemy->type == 3);
  CHECK(enemy->hp == 45 && enemy->power == 338 && enemy->defense == 20);
  check_card(enemy->card, (BattleCard){1,2,4});
  CHECK(!battle.plans[0].moveIndex && !battle.plans[0].autoTarget);
  if(route == ESCAPE_ROUTE) {
    replay_escape(&battle, field, &assets->deck, pressed);
    return;
  }
  replay_commands(&battle, pressed, 3978, 4289);
  if(route == DISABLE_ROUTE) {
    replay_disable(&battle, field, &assets->deck, pressed);
    return;
  }
  CommandMenu *menu = &battle.menu;
  CHECK(menu->targets[0] == (technique ? 0 : AUTO_TARGET) && menu->targets[1] == 0);
  unsigned attacks = 0;
  while(battle.phase == TAKING_TURNS) {
    unsigned i = attacks++;
    CHECK(i < 2);
    TurnInput input = {.accuracy=rng.first, .followUp=route == FOLLOW_UP_ROUTE ? 0xe5 : 0x11,
                       .counter=0xf9};
    TurnResult turn;
    CHECK(play_turn(&battle, &rng, input, &turn));
    CHECK(turn.actor.side == ALLY_TURN && turn.actor.slot == i && turn.target == 0);
    CHECK(turn.move.id == (technique ? 1 : 0));
    for(unsigned sample = 0; sample < 16; sample++) CHECK(hit_score(&turn.accuracy, sample) == 3);
    CHECK(turn.score == 3 && turn.damage.damage == (technique ? 69 : i ? 31 : 37));
    CHECK(turn.hit.hp == (technique || i ? 0 : 8) && turn.hit.defeated == (technique || i == 1));
    CHECK(!turn.countered && turn.followedUp == (route == FOLLOW_UP_ROUTE));
    if(turn.followedUp) CHECK(turn.reactionDamage.damage == 89 && turn.reactionHit.defeated);
  }
  CHECK(battle.phase == VICTORY && battle.enemies.count == 0);
  CHECK(attacks == (route == BASIC_ROUTE ? 2 : 1));
  CHECK(battle.heroes[0].ki == (technique ? 10 : 12));
  CHECK(battle.rewards.experience == 7);
  for(unsigned i = 0; i < 2; i++) CHECK(battle.heroes[i].experience == 7);
}

static void test_second_encounter(const BattleAssets *assets, const FieldParty *field, unsigned group) {
  Encounter b = {0};
  RandomStreams rng = {0x54cc,0x4b25};
  CHECK(group == 0 && field->enemyTypes[0] == 3);
  CHECK(begin_field_encounter(&b, battle_rules(assets), field, assets->groups,
                              REV1_GROUPS, group, &rng));
  CHECK(b.opening == STANDARD_OPENING);
  CHECK(rng.first == 0x04d7 && rng.second == 0xad9b);
  CHECK(b.phase == ENTER_COMMANDS && !b.rewards.experience);
  CHECK(b.heroes[0].hp == 80 && b.heroes[0].ki == 6 && b.heroes[0].experience == 7);
  CHECK(b.heroes[1].hp == 77 && b.heroes[1].ki == 12 && b.heroes[1].experience == 7);
  CHECK(b.hand.count == HAND_SIZE && b.enemies.count == 1);
  CHECK(b.enemies.slots[0].type == 3 && b.enemies.slots[0].power == 238);
  CHECK(b.enemies.slots[0].hp == 45 && !b.enemyStatus[0].active);
  const BattleCard foes[] = {{2,2,3},{3,1,1},{3,2,3},{6,7,6},{4,1,4}};
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) check_card(b.enemies.slots[i].card, foes[i]);
  for(unsigned i = 0; i < HAND_SIZE; i++) check_card(b.hand.cards[i], field->hand.cards[i]);
}

/* Replay field controls between the menu and battle sequences. The
 * interpreter supplies neither player state nor encounter timing. */
static void test_flight_path(const Terrain *map, const char *inputs, BattleRoute route) {
  unsigned pressed[7501] = {0}, frame, duration, mask;
  FILE *script = fopen(inputs, "r");
  CHECK(script);
  char line[256];
  while(fgets(line, sizeof line, script)) {
    if(line[0] == '#') continue;
    CHECK(sscanf(line, "%u %u %x", &frame, &duration, &mask) == 3);
    CHECK(frame < 7501 && duration);
    pressed[frame] |= mask;
  }
  fclose(script);
  BattleAssets assets;
  CHECK(load_battle_assets(&assets, rom));
  FieldParty field;
  starting_party(&field, &assets);
  FieldState state;
  CHECK(start_overworld(&state, map));
  FieldObjects objects;
  const uint8_t flags[STORY_BYTES] = {0};
  CHECK(load_field_objects(&objects, 0, flags));
  EncounterZone zone;
  EncounterRegions regions;
  CHECK(load_regions(&regions, objects.map));
  const EncounterRegion *region = find_region(regions.entries, regions.count, state.camera.position);
  CHECK(region && load_encounter_zone(&zone, objects.map, region->zone));
  uint8_t extra = 0;
  enter_region(&state.clock, region, &state.player, &extra);
  unsigned rows = 0, steps = 0, ticks = 0, encounters = 0, animation = 0;
  uint8_t trace[833 * 8], timing[833 * 5];
  /* The opening, first menu and battle are external to the field loop.
   * Each resumes with a different frame counter. */
  frame = 1735;
  uint8_t counter = 23;
  unsigned limit = route == ESCAPE_ROUTE ? 4800 : 7501;
  while(frame < limit) {
    CHECK(ticks < 833);
    uint16_t points[] = {state.player.position.x, state.player.position.y,
                         state.camera.position.x, state.camera.position.y};
    for(unsigned i = 0; i < 4; i++) {
      trace[ticks * 8 + 2 * i] = points[i];
      trace[ticks * 8 + 2 * i + 1] = points[i] >> 8;
    }
    timing[5*ticks] = counter;
    timing[5*ticks+1] = state.clock.pressure;
    timing[5*ticks+2] = state.clock.countdown;
    timing[5*ticks+3] = region->zone;
    timing[5*ticks+4] = state.player.speed.x;
    ticks++;
    unsigned pad = pressed[frame];
    FieldInput input = {.direction = direction_pressed(pad & 128, pad & 64, pad & 32, pad & 16)};
    input.flight.boost = (pad & 512) != 0;
    FieldResult result = tick_field(&state, map, &objects, input, &zone, counter);
    steps += result.step.moved;
    rows += result.step.update == UPDATE_ROW;
    if(result.encounter == ENCOUNTER_DUE) {
      CHECK(animation == 59);
      if(encounters) {
        CHECK(route == DISABLE_ROUTE && frame == 7239 && ticks == 822);
        CHECK(state.clock.pressure == 4 && state.clock.countdown == 59);
        char hash[65];
        dbz_sha256(trace, ticks * 8, hash);
        CHECK(!strcmp(hash, "f1e44df3063826a7f60fc34c35fc60e1c9ce61008255ddebde49c5897ca53c94"));
        dbz_sha256(timing, ticks * 5, hash);
        CHECK(!strcmp(hash, "75db6d416053ef9bd28f8d60ca7ec6c3441799955770cf749b44bb334d4a21f9"));
        test_second_encounter(&assets, &field, result.group);
        return;
      }
      if(route == RETREAT_ROUTE) {
        CHECK(frame == 3540 && result.group == 3);
        test_first_party(&assets, &field, result.group);
        frame = 5124;
        counter = 237;
      } else {
        CHECK(frame == 3314);
        test_battle_route(&assets, &field, result.group, pressed, route);
        if(route == ESCAPE_ROUTE) {
          frame = 4640;
          counter = 68;
        } else if(route == DISABLE_ROUTE) {
          frame = 6987;
          counter = 6;
        } else return;
      }
      encounters++;
      pause_flight(&state.player);
      region = find_region(regions.entries, regions.count, state.camera.position);
      CHECK(region && load_encounter_zone(&zone, objects.map, region->zone));
      enter_region(&state.clock, region, &state.player, &extra);
      continue;
    }
    if(pad & 256) {
      if(encounters) break;
      if(frame == 1800) {
        frame = 2412;
        counter = 4;
        continue;
      }
      unsigned selection = 0;
      while(++frame < 7501 && !(pressed[frame] & 256))
        if(pressed[frame] & 32) selection++;
      CHECK(selection == 2 && frame < 7501);
      CHECK(select_flight(&state, &objects));
      /* Menu confirmation begins an animation on the following frame. */
      counter = 64;
      do {
        frame++;
        counter++;
        CHECK(++animation < 80);
      } while(tick_flight(&state, animation % 2 == 0));
      frame++;
      counter++;
    }
    frame++;
    counter++;
  }
  CHECK(animation == 59 && encounters == 1 && state.player.stopped);
  char hash[65];
  if(route == ESCAPE_ROUTE) {
    CHECK(ticks == 729);
    dbz_sha256(trace, ticks * 8, hash);
    CHECK(!strcmp(hash, "12f26a4b9ecc3575ecc0fed58454a0dd47d31a7ae0a95bef3715f6a8cef96d8f"));
    dbz_sha256(timing, ticks * 5, hash);
    CHECK(!strcmp(hash, "a9c0c64f61af3bad815ac3d88f3051bb9beebb6d1bc08ce298b14ba94c3f3367"));
    return;
  }
  CHECK(route == RETREAT_ROUTE && ticks == 833);
  CHECK(rows == 178 && steps == 361);
  dbz_sha256(trace, sizeof trace, hash);
  CHECK(!strcmp(hash, "5143af083434f1ee219c7d2c05548fdea7501424cda658313b7eea0af324bf56"));
}

/* Synthetic battles with Rev 1 techniques. Transform, start charging
 * and hold the second card across rounds until release or cancellation. */
static void test_charged_rounds(unsigned releaseAt, unsigned initialKi) {
  BattleAssets assets;
  CHECK(load_battle_assets(&assets, rom));
  BattleRules rules = battle_rules(&assets);
  Hero heroes[ALLY_SLOTS] = {{.active=true, .type=0x39, .level=11, .hp=5000, .maxHp=5000,
                              .power=450, .ki=initialKi, .maxKi=initialKi}};
  EnemyParty party = {.count=1, .slots={{.present=true, .type=3, .hp=5000, .maxHp=5000,
    .power=338, .defense=20, .card={1,2,3}}}};
  PlayerHand hand = {.count=3, .cards={{8,3,5},{8,4,5},{2,1,3}}};
  Encounter b;
  CHECK(begin_encounter(&b, rules, 0, heroes, &party, &hand));
  RandomStreams rng = {0};
  TurnInput input = {.blockReactions=true};
  CHECK(battle_confirm(&b, 0) && battle_confirm(&b, 0) && battle_confirm(&b, 4));
  CHECK(b.menu.step == CHOOSE_TARGET && battle_confirm(&b, b.menu.cursor));
  TurnResult result;
  CHECK(play_turn(&b, &rng, input, &result) && result.transformed);
  CHECK(b.heroes[0].power == 1125 && b.heroes[0].type == 0x3a);
  CHECK(b.heroes[0].ki == initialKi - 10 && b.enemies.slots[0].hp == 5000);
  CHECK(play_turn(&b, &rng, input, &result) && result.actor.side == ENEMY_TURN);
  CHECK(play_turn(&b, &rng, input, &result) && b.phase == NEED_CARDS);
  BattleCard cards[ENEMY_SLOTS] = {{1,2,3}};
  CHECK(begin_round(&b, &b.hand, cards));
  for(unsigned round = 0; round <= releaseAt; round++) {
    CHECK(battle_confirm(&b, 0));
    if(!round) {
      CHECK(battle_confirm(&b, 0) && b.menu.step == CHOOSE_TECHNIQUE);
      CHECK(battle_confirm(&b, 4));
    } else {
      CHECK(b.menu.step == CHOOSE_CHARGE);
      if(b.heroes[0].ki < 30) {
        CHECK(!battle_confirm(&b, 0) && cancel_charge(&b));
        CHECK(!b.tactics.charging && b.menu.step == CHOOSE_HERO && b.hand.count == 1);
        return;
      }
      CHECK(!cancel_charge(&b));
      CHECK(battle_confirm(&b, round != releaseAt));
      if(round == releaseAt) {
        CHECK(b.menu.step == CHOOSE_TARGET);
        CHECK(battle_confirm(&b, b.menu.cursor));
      }
    }
    CHECK(b.phase == TAKING_TURNS && b.round.allies[0].card.attack == 8);
    CHECK(b.hand.count == 1 && b.hand.cards[0].attack == 2);
    CHECK(play_turn(&b, &rng, input, &result) && result.actor.side == ALLY_TURN);
    CHECK(b.heroes[0].ki == initialKi - 10 - 30*(round+1));
    if(round == releaseAt) {
      CHECK(result.charge == RELEASE_CHARGE && !b.tactics.charging && !b.menu.charge.active);
      CHECK(result.move.id == (round == 5 ? 0x36 : 0x35));
      CHECK(result.move.strength == (round == 5 ? 50 : 30));
      CHECK(b.enemies.slots[0].hp < 5000);
      CHECK(result.restoredBaseForm == !b.heroes[0].ki);
      if(result.restoredBaseForm) CHECK(b.heroes[0].type == 0x39 && b.heroes[0].power == 450);
      return;
    }
    CHECK(result.charge == BUILD_CHARGE && b.tactics.chargeCount == round+1);
    CHECK(b.enemies.slots[0].hp == 5000 && !result.followedUp && !result.countered);
    CHECK(play_turn(&b, &rng, input, &result) && result.actor.side == ENEMY_TURN);
    CHECK(play_turn(&b, &rng, input, &result) && b.phase == NEED_CARDS);
    CHECK(begin_round(&b, &b.hand, cards));
  }
}

/* Synthetic command using the cartridge's five-enemy formation and
 * type 37 move list. Move $22 still prompts for a single target. */
static void test_late_group_selection(void) {
  BattleAssets assets;
  CHECK(load_battle_assets(&assets, rom));
  EnemyParty party = {0};
  RandomStreams rng = {0x5869, 0x7fcd};
  CHECK(prepare_enemy_party(&party, &assets.groups[17], &assets.catalog, &rng));
  CHECK(party.count == ENEMY_SLOTS);
  for(unsigned i = 0; i < ENEMY_SLOTS; i++)
    party.slots[i].card = (BattleCard){1,2,3};
  Hero heroes[ALLY_SLOTS] = {{.active=true, .type=37, .level=1, .power=500,
                             .hp=100, .maxHp=100, .ki=30, .maxKi=30}};
  PlayerHand hand = {.count=1, .cards={{8,2,5}}};
  Encounter b;
  CHECK(begin_encounter(&b, battle_rules(&assets), 17, heroes, &party, &hand));
  CHECK(battle_confirm(&b, 0) && battle_confirm(&b, 0));
  CHECK(b.menu.step == CHOOSE_TECHNIQUE && battle_confirm(&b, 2));
  CHECK(b.menu.step == CHOOSE_TARGET && battle_confirm(&b, 4));
  CHECK(b.menu.targets[0] == 4 && prepare_round_moves(&b, &rng));
  CHECK(!b.orders.heroes[0].groupAttack && b.orders.heroes[0].move.id == 0x22);
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
    TurnResult result;
    CHECK(play_turn(&b, &rng, (TurnInput){.blockReactions=true}, &result));
    CHECK(result.actor.side == ALLY_TURN && result.target == i);
    CHECK(result.moreTargets == (i+1 < ENEMY_SLOTS));
    CHECK(result.disableTurns == 2 && b.enemyStatus[i].kind == GROUP_DISABLE);
    CHECK(b.enemies.slots[i].hp == party.slots[i].hp);
    CHECK(b.heroes[0].ki == (result.moreTargets ? 30 : 20));
  }
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
    TurnResult result;
    CHECK(play_turn(&b, &rng, (TurnInput){0}, &result));
    CHECK(result.skipped && result.actor.side == ENEMY_TURN);
    CHECK(b.enemyStatus[result.actor.slot].turnsLeft == 1);
  }
  TurnResult end;
  CHECK(play_turn(&b, &rng, (TurnInput){0}, &end) && b.phase == NEED_CARDS);
  CHECK(b.heroes[0].hp == 100);
}

/* Use the original AI for the three half-HP cases and the defense boost.
 * For the drain, start the move cycle on the Ki technique. */
static void test_enemy_effects(void) {
  BattleAssets assets;
  CHECK(load_battle_assets(&assets, rom));
  BattleRules rules = battle_rules(&assets);
  Hero heroes[ALLY_SLOTS] = {{.active=true, .hp=407, .maxHp=407, .power=350,
                             .ki=100, .maxKi=100, .level=1}};
  PlayerHand hand = {.count=1, .cards={{1,2,3}}};
  const unsigned types[] = {39, 47, 48, 50, 51};
  for(unsigned i = 0; i < sizeof types/sizeof *types; i++) {
    unsigned type = types[i];
    EnemyParty party = {.count=1, .slots={{.present=true, .type=type, .hp=50, .maxHp=100,
      .power=800, .defense=30, .ki=40, .maxKi=40, .card={8,2,5}}}};
    Encounter b;
    CHECK(begin_encounter(&b, rules, 0, heroes, &party, &hand));
    if(type == 48) b.plans[0].moveIndex = 2;
    b.previousMask = 128;
    while(b.phase == ENTER_COMMANDS) CHECK(battle_confirm(&b, b.menu.cursor));
    TurnResult result;
    RandomStreams rng = {0};
    CHECK(play_turn(&b, &rng, (TurnInput){.blockReactions=true}, &result));
    CHECK(result.actor.side == ENEMY_TURN && !result.hit.defeated);
    const Enemy *enemy = &b.enemies.slots[0];
    CHECK(enemy->ki == 40 - assets.kiCosts[result.move.id]);
    CHECK(b.heroes[0].hp == (type == 50 ? 306 : 407));
    switch(type) {
      case 39:
        CHECK(result.move.id == 0x25 && result.bolsteredEnemy && result.bolsteredSlot == 0);
        CHECK(enemy->defense == 50);
        break;
      case 47: case 51:
        CHECK(result.move.id == 0x2c && result.powerGain == (type == 47 ? 200 : 400));
        CHECK(enemy->power == 800 + result.powerGain && b.powerRaised[0]);
        break;
      case 48:
        CHECK(result.move.id == 0x2d && result.kiDrained > 0);
        CHECK(b.heroes[0].ki == 100 - result.kiDrained);
        break;
      case 50:
        CHECK(result.move.id == 0x2f && result.hpStolen == 101);
        CHECK(enemy->hp == 151 && result.hit.hp == 306);
        break;
    }
  }
}

/* Use the first victory route's opponent with a different card choice. */
static void test_disable_first_enemy(void) {
  BattleAssets assets;
  CHECK(load_battle_assets(&assets, rom));
  EnemyParty party = {0};
  RandomStreams rng = {0x5869, 0x7fcd};
  CHECK(prepare_enemy_party(&party, &assets.groups[0], &assets.catalog, &rng));
  Hero heroes[ALLY_SLOTS] = {{.active=true, .level=1, .power=450, .hp=100, .maxHp=100,
                             .ki=12, .maxKi=12}};
  PlayerHand hand = {.count=1, .cards={{6,2,5}}};
  for(unsigned sample = 0; sample < 4; sample++) {
    Encounter b;
    CHECK(begin_encounter(&b, battle_rules(&assets), 0, heroes, &party, &hand));
    CHECK(battle_confirm(&b, 0) && battle_confirm(&b, 0));
    CHECK(battle_confirm(&b, 2) && battle_confirm(&b, b.menu.cursor));
    TurnResult result;
    TurnInput input = {.effect=sample, .blockReactions=true};
    CHECK(play_turn(&b, &rng, input, &result));
    CHECK(result.move.id == 4 && b.heroes[0].ki == 6);
    CHECK(result.disableTurns == (sample < 2 ? sample+1 : 0));
    CHECK(b.enemies.slots[0].hp == 45 && b.phase == TAKING_TURNS);
    CHECK(play_turn(&b, &rng, input, &result));
    CHECK(result.actor.side == ENEMY_TURN && result.skipped == (sample < 2));
    CHECK(play_turn(&b, &rng, input, &result) && b.phase == NEED_CARDS);
    CHECK(b.enemyStatus[0].active == (sample == 1));
  }
}

/* Exercise successive roster changes directly, without dialogue or travel. */
static void test_story_rosters(void) {
  BattleAssets assets;
  CHECK(load_battle_assets(&assets, rom));
  BattleRules rules = battle_rules(&assets);
  FieldParty field;
  starting_party(&field, &assets);
  field.heroes[1].hp = 1;
  CHECK(enter_story_map(&field, rules, 3, false) == 1);
  CHECK(field.heroes[0].path == 1 && field.heroes[0].level == 5);
  CHECK(field.saved[2].hp == field.saved[2].maxHp);
  CHECK(enter_story_map(&field, rules, 5, false) == 2);
  CHECK(field.heroes[1].path == 2 && field.heroes[1].level == 8);
  CHECK(enter_story_map(&field, rules, 11, false) == 5);
  for(unsigned i = 1; i < 5; i++) {
    CHECK(field.heroes[i].path == i+2 && field.heroes[i].level == 9);
  }
  CHECK(recruit_hero(&field, rules, 7, 17) == 5);
  CHECK(enter_story_map(&field, rules, 16, false) == 6);
  CHECK(field.hand.count == HAND_SIZE && field.heroes[5].level == 17);

  Encounter battle = {0};
  RandomStreams rng = {0x0fa8, 0x8c5f};
  CHECK(begin_field_encounter(&battle, rules, &field, assets.groups, REV1_GROUPS, 0, &rng));
  CHECK(battle.heroes[5].path == 7 && battle.heroes[5].hp == field.heroes[5].maxHp);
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

static void visit_trainer(FieldGame *game, unsigned credits) {
  CHECK(start_field_game(game, rom, 0x100000));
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

static void test_field_training(void) {
  static FieldGame game;
  static FieldScreen screen;
  FieldControls confirm = {.direction=FACE_NONE,.interact=true};
  FieldControls down = {.direction=FACE_DOWN};
  FieldControls cancel = {.direction=FACE_NONE,.leave=true};
  visit_trainer(&game, 0);
  CHECK(step_field_game(&game, cancel) && game.talk.cursor.script == 330);
  CHECK(step_field_game(&game, confirm) && !game.talk.visible);
  visit_trainer(&game, 19);
  for(unsigned i = 0; i < 5; i++) CHECK(step_field_game(&game, confirm));
  CHECK(!game.talk.visible && game.balance == 19 && game.training.sessionsLeft == 10);
  visit_trainer(&game, 40);
  for(unsigned i = 0; i < 4; i++) CHECK(step_field_game(&game, confirm));
  CHECK(game.talk.prompt == TRAIN_CONFIRM && render_field_game(&game, screen));
  CHECK(step_field_game(&game, confirm) && game.balance == 30);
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
  CHECK(game.balance == 50 && game.training.trainingMatch == 0 && game.building == 8);
  CHECK(step_field_game(&game, cancel) && game.building == -1 && game.training.sessionsLeft == 9);

  visit_trainer(&game, 20);
  for(unsigned i = 0; i < 5; i++) CHECK(step_field_game(&game, confirm));
  CHECK(game.balance == 10 && game.training.trainingMatch == 1);
  /* Wait for a successful escape roll. */
  for(unsigned i = 0; i < 4; i++) CHECK(step_field_game(&game, (FieldControls){.direction=FACE_NONE}));
  CHECK(step_field_game(&game, (FieldControls){.direction=FACE_NONE,.escape=true}));
  CHECK(game.battle.encounter.phase == PARTY_ESCAPED);
  CHECK(step_field_game(&game, confirm) && game.balance == 0 && !game.training.trainingMatch);
  CHECK(game.building == 8 && game.training.sessionsLeft == 9);
  game.training.sessionsLeft = 0;
  CHECK(step_field_game(&game, confirm) && game.talk.cursor.script == 334);
  CHECK(step_field_game(&game, confirm) && !game.talk.visible);

  for(unsigned low = 0; low < 2; low++) {
    visit_trainer(&game, 0);
    Hero *heroes = game.battle.party.heroes;
    if(low) heroes[1].ki = 0;
    unsigned maximum = heroes[1].maxKi, current = heroes[1].ki;
    CHECK(step_field_game(&game, down) && step_field_game(&game, confirm));
    CHECK(game.talk.prompt == TRAIN_HERO && render_field_game(&game, screen));
    CHECK(step_field_game(&game, (FieldControls){.direction=FACE_RIGHT}));
    CHECK(step_field_game(&game, confirm) && game.talk.prompt == TRAIN_EXERCISE);
    CHECK(heroes[0].type == 1 && !heroes[1].active);
    if(!low) {
      for(unsigned i = 0; i < KI_EXERCISE_FRAMES; i++)
        CHECK(step_field_game(&game, (FieldControls){.direction=FACE_NONE,.interact=i%6==0}));
      CHECK(game.talk.exercise.stage == KI_GAINED && game.talk.exercise.presses == 50);
    } else CHECK(game.talk.exercise.stage == KI_TOO_LOW);
    CHECK(render_field_game(&game, screen));
    CHECK(step_field_game(&game, confirm) && !game.talk.visible);
    CHECK(heroes[0].type == 0 && heroes[1].type == 1 && game.training.sessionsLeft == 9+low);
    CHECK(heroes[1].maxKi == maximum+(low ? 0 : 5));
    CHECK(heroes[1].ki == current-(low ? 0 : maximum/2));
  }
}

static void visit_card_shop(FieldGame *game, unsigned credits) {
  CHECK(start_field_game(game, rom, 0x100000));
  Arrival door;
  CHECK(building_return(&door, 7));
  game->balance = credits;
  game->field.player.position = door.position;
  game->field.player.facing = FACE_UP;
  FieldControls confirm = {.direction=FACE_NONE,.interact=true};
  CHECK(step_field_game(game, confirm) && game->building == 7);
  for(unsigned i = 0; i < 64; i++)
    CHECK(step_field_game(game, (FieldControls){.direction=FACE_UP}));
  CHECK(step_field_game(game, confirm) && game->talk.prompt == SHOP_TRADE);
  CHECK(game->talk.cursor.script == 27 && game->shop.stock.count == 10);
}

static void test_field_shop(void) {
  static FieldGame game;
  static FieldScreen screen;
  FieldControls confirm = {.direction=FACE_NONE,.interact=true};
  FieldControls down = {.direction=FACE_DOWN}, idle = {.direction=FACE_NONE};
  FieldControls cancel = {.direction=FACE_NONE,.leave=true};
  visit_card_shop(&game, 40);
  CHECK(render_field_game(&game, screen));
  CHECK(step_field_game(&game, confirm) && game.talk.prompt == SHOP_LIST);
  for(unsigned i = 0; i < 3; i++) {
    CHECK(step_field_game(&game, down) && step_field_game(&game, down));
    CHECK(step_field_game(&game, idle));
  }
  CHECK(game.talk.cardSlot == 6 && render_field_game(&game, screen));
  CHECK(step_field_game(&game, cancel) && game.talk.prompt == SHOP_TRADE);
  CHECK(step_field_game(&game, confirm) && game.talk.cardSlot == 0);
  CHECK(step_field_game(&game, (FieldControls){.direction=FACE_RIGHT}));
  CHECK(step_field_game(&game, confirm) && game.talk.prompt == SHOP_CONFIRM);
  CHECK(render_field_game(&game, screen));
  CHECK(step_field_game(&game, cancel) && game.talk.prompt == SHOP_LIST);
  CHECK(game.balance == 40 && !game.inventory.count);
  CHECK(step_field_game(&game, confirm) && step_field_game(&game, confirm));
  CHECK(game.talk.cursor.script == BOUGHT_CARD && game.balance == 34);
  CHECK(game.inventory.count == 1 && game.inventory.cards[0].type == 1);
  CHECK(step_field_game(&game, confirm) && step_field_game(&game, confirm));
  CHECK(game.talk.prompt == SHOP_MORE && render_field_game(&game, screen));
  CHECK(step_field_game(&game, confirm) && game.talk.prompt == SHOP_LIST);
  CHECK(step_field_game(&game, cancel) && game.talk.prompt == SHOP_TRADE);
  CHECK(step_field_game(&game, down) && step_field_game(&game, confirm));
  CHECK(game.talk.selling && game.talk.prompt == SHOP_LIST);
  CHECK(step_field_game(&game, confirm) && step_field_game(&game, confirm));
  CHECK(game.talk.prompt == SHOP_TRADE && game.balance == 40 && !game.inventory.count);
  CHECK(step_field_game(&game, down) && step_field_game(&game, confirm));
  CHECK(game.talk.cursor.script == 366 && game.talk.visible);
  CHECK(step_field_game(&game, confirm) && !game.talk.visible);
  CHECK(step_field_game(&game, cancel) && game.building == -1 && game.balance == 40);

  for(unsigned i = 0; i < 3; i++) {
    visit_card_shop(&game, 0);
    if(i == 1) game.inventory.count = SUPPORT_CAPACITY;
    if(i == 2) {
      game.inventory.count = 1;
      game.inventory.cards[0] = (SupportCard){25,4};
      CHECK(step_field_game(&game, down));
    }
    SupportInventory before = game.inventory;
    CHECK(step_field_game(&game, confirm) && step_field_game(&game, confirm));
    CHECK(step_field_game(&game, confirm) && render_field_game(&game, screen));
    CHECK(game.talk.cursor.script == (i == 0 ? NOT_ENOUGH_CREDITS : i == 1 ? NO_CARD_SPACE : PROTECTED_CARD));
    CHECK(!game.balance && !memcmp(&game.inventory, &before, sizeof before));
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
  CHECK(step_field_game(&game, confirm) && step_field_game(&game, right));
  for(unsigned i = 0; i < 4; i++) CHECK(step_field_game(&game, confirm));
  CHECK(game.talk.prompt == SHOP_MORE && game.inventory.count == 1);
  CHECK(step_field_game(&game, back) && step_field_game(&game, confirm));
  CHECK(step_field_game(&game, back) && game.building == -1);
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

  game.inventory = (SupportInventory){.count=3,.cards={{23,68},{8,200},{25,210}}};
  heroes[0].hp = 0;
  heroes[1].ki = 0;
  CHECK(step_field_game(&game, open) && step_field_game(&game, confirm));
  CHECK(game.bag.mode == BAG_BROWSE && game.inventory.count == 3);
  CHECK(step_field_game(&game, right) && step_field_game(&game, confirm));
  CHECK(game.bag.mode == BAG_TARGET && game.bag.hero == 1);
  CHECK(step_field_game(&game, confirm));
  for(unsigned n = 0; n < 10 && game.bag.mode == BAG_RECOVER; n++)
    CHECK(step_field_game(&game, confirm));
  CHECK(heroes[1].hp == heroes[1].maxHp && heroes[1].ki == heroes[1].maxKi);
  CHECK(!heroes[0].hp && game.inventory.count == 2 && game.bag.slot == 1);
  CHECK(game.inventory.cards[1].type == 25 && game.inventory.cards[1].attributes == 210);
}

static void test_cave_player(void) {
  static FieldGame game;
  static FieldScreen screen;
  CHECK(start_field_game(&game, rom, 0x100000));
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
    CHECK(game.battle.zone.groups[0] == 1 && game.battle.zone.groups[7] == 4);
    CHECK(player->position.x == cave[entrance].x && player->position.y == cave[entrance].y);
    CHECK(render_field_game(&game, screen));
    game.field.clock.countdown = 255;
    for(unsigned i = 0; i < 3; i++) {
      player->position = chests[i];
      player->facing = FACE_UP;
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

static void test_field_player(void) {
  static FieldGame game;
  CHECK(start_field_game(&game, rom, 0x100000));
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
  CHECK(start_field_game(&game, rom, 0x100000));
  for(unsigned i = 0; i <= 120; i++)
    CHECK(step_field_game(&game, (FieldControls){.direction=i > 72 ? FACE_LEFT : FACE_NONE,
                                                .toggleFlight=i == 0}));
  CHECK(game.field.player.flying && game.field.player.position.x == 2064);
  check_screen(&game, "99dc3d005db208b5448bd131d1f7cd8a211e4cf5db66b797df9dd3f62d8b4de4");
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
    for(unsigned type = MAX_ATTACK_CARD; type <= REDRAW_CARD; type++) {
      CHECK(start_field_game(&game, rom, 0x100000));
      game.inventory = (SupportInventory){.count=2,.cards={{type,208},{25,210}}};
      PlayerHand *field = &game.battle.party.hand;
      for(unsigned i = 0; i < HAND_SIZE; i++) field->cards[i] = (BattleCard){8,8,5};
      if(fighting) CHECK(start_field_battle(&game, 0));
      PlayerHand *hand = fighting ? &game.battle.encounter.hand : field;
      CHECK(step_field_game(&game, open) && game.bag.mode == BAG_BROWSE);
      if(type != REDRAW_CARD) {
        CHECK(step_field_game(&game, confirm) && game.bag.mode == BAG_BROWSE);
        CHECK(game.inventory.count == 2);
      }
      hand->cards[1] = hand->cards[4] = (BattleCard){1,2,3};
      CHECK(step_field_game(&game, confirm) && game.bag.mode == BAG_HAND);
      CHECK(step_field_game(&game, back) && game.bag.mode == BAG_BROWSE);
      CHECK(game.inventory.count == 2);
      CHECK(step_field_game(&game, confirm) && step_field_game(&game, right));
      CHECK(game.bag.change.slot == (type == REDRAW_CARD ? 0u : 4u));
      CHECK(step_field_game(&game, confirm) && game.bag.mode == BAG_CHANGING_HAND);
      for(unsigned i = 0; game.bag.mode == BAG_CHANGING_HAND; i++) {
        CHECK(i < 256 && game.inventory.count == 2);
        if(i%16 == 0) CHECK(render_field_game(&game, screen));
        CHECK(step_field_game(&game, back));
      }
      CHECK(game.inventory.count == 1 && game.inventory.cards[0].type == 25);
      if(type == REDRAW_CARD) {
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

static void test_battle_items(void) {
  static FieldGame game;
  static FieldScreen screen;
  FieldControls open = {.direction=FACE_NONE,.cards=true};
  FieldControls confirm = {.direction=FACE_NONE,.interact=true};
  FieldControls back = {.direction=FACE_NONE,.leave=true};
  CHECK(start_field_game(&game, rom, 0x100000));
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

  CHECK(start_field_game(&game, rom, 0x100000) && start_field_battle(&game, 0));
  CHECK(step_field_game(&game, confirm) && battle->menu.step == CHOOSE_CARD);
  CHECK(step_field_game(&game, open) && game.bag.mode == BAG_CLOSED);
  visit_trainer(&game, 40);
  for(unsigned i = 0; i < 5; i++) CHECK(step_field_game(&game, confirm));
  CHECK(game.training.trainingMatch && battle->phase == ENTER_COMMANDS);
  CHECK(step_field_game(&game, open) && game.bag.mode == BAG_CLOSED);
}

static void test_field_battles(void) {
  static FieldGame game;
  static FieldScreen screen;
  CHECK(start_field_game(&game, rom, 0x100000));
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
    CHECK(step_field_game(&game, (FieldControls){.direction=tick > 72 ? FACE_UP : FACE_NONE,
                                                .toggleFlight=tick == 0}));
  }
  CHECK(fight->phase == ENTER_COMMANDS && fight->group == 0);
  CHECK(game.field.player.position.y == 2446 && fight->enemies.slots[0].hp == 45);
  CHECK(render_field_game(&game, screen));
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
  CHECK(game.field.player.flying && game.field.player.stopped && game.field.player.position.y == 2446);
  CHECK(state->party.heroes[0].experience == experience+7 && state->party.hand.count == HAND_SIZE);

  CHECK(start_field_game(&game, rom, 0x100000));
  FieldParty initial = state->party;
  unsigned victories = 0, retreats = 0, escapes = 0, failures = 0;
  static const unsigned groups[] = {0,1,2,3,4,10,11,12};
  for(unsigned i = 0; i < sizeof groups/sizeof groups[0]; i++) {
    for(unsigned seed = 0; seed < 64; seed++) {
      state->party = initial;
      state->rng = (RandomStreams){seed*1001,seed*373};
      CHECK(start_field_battle(&game, groups[i]));
      CHECK(render_field_game(&game, screen));
      if(seed%4 == 0 && fight->phase == ENTER_COMMANDS) {
        CHECK(step_field_game(&game, (FieldControls){.direction=FACE_NONE,.escape=true}));
        if(state->failedEscape) failures++;
      }
      for(unsigned step = 0; step < 180 && fight->phase < VICTORY; step++) {
        FieldControls action = confirm;
        action.autoFight = fight->phase == ENTER_COMMANDS;
        CHECK(step_field_game(&game, action));
      }
      if(fight->phase == VICTORY) victories++;
      else if(fight->phase == PARTY_ESCAPED) escapes++;
      else if(fight->phase == ENEMY_FLED) retreats++;
      else CHECK(fight->phase == DEFEAT);
      CHECK(step_field_game(&game, confirm) && fight->phase == NO_BATTLE);
    }
  }
  CHECK(victories && retreats && escapes && failures);
}

static void test_first_house(void) {
  static TerrainAssets terrain;
  static ActorAssets art;
  CHECK(load_actor_assets(&art));
  FieldState field;
  FieldObjects objects;
  uint8_t flags[STORY_BYTES] = {0};
  Arrival arrival;
  MapExits exits;
  CHECK(story_arrival(&arrival, 0));
  CHECK(load_arrival(&terrain, &field, &exits, arrival, 0));
  CHECK(load_field_objects(&objects, arrival.map, flags));
  ActorFrame frame = {0};
  WorldView view = {.camera=field.camera.position, .bottom=240};
  CHECK(draw_field_objects(&frame, &art, &objects, view, 0) && frame.count);
  for(unsigned i = 0; i < 32; i++) {
    FieldInput input = {.direction=i < 4 ? FACE_DOWN : FACE_RIGHT};
    FieldResult step = tick_field(&field, &terrain.map, &objects, input, NULL, i);
    CHECK(step.step.moved);
  }
  CHECK(field.player.position.x == 2188 && field.player.position.y == 2692);
  FieldInput interact = {.direction=FACE_UP, .action=true};
  FieldResult step = tick_field(&field, &terrain.map, &objects, interact, NULL, 32);
  Contact contact = step.step.contact;
  CHECK(!step.step.moved && contact.kind == CONTACT_OBJECT && contact.target == 0);
  CHECK(building_arrival(&arrival, contact.target, field.player.facing, false));
  CHECK(load_arrival(&terrain, &field, &exits, arrival, 0));
  CHECK(load_room_objects(&objects, contact.target, flags));
  CHECK(objects.map == arrival.map && objects.walkers[2].occupied && !objects.walkers[3].occupied);
  frame.count = 0;
  view.camera = field.camera.position;
  CHECK(draw_field_objects(&frame, &art, &objects, view, 16) && frame.count);
  DialogueBook book;
  CHECK(load_dialogue_book(&book, rom));
  for(unsigned i = 0; i < 9; i++) {
    FieldInput left = {.direction=FACE_LEFT};
    CHECK(tick_field(&field, &terrain.map, &objects, left, NULL, i).step.moved);
  }
  for(unsigned i = 0; i < 32; i++) {
    FieldInput up = {.direction=FACE_UP};
    step = tick_field(&field, &terrain.map, &objects, up, NULL, i);
    if(!step.step.moved) break;
  }
  CHECK(step.step.walker && step.step.contact.slot == 0);
  InteractionQuery query = {.position=field.player.position, .facing=field.player.facing};
  TalkResult reply;
  CHECK(talk_to_character(&reply, &book, &query, objects.walkers, false, (TalkContext){0}, flags));
  CHECK(reply.script == 19 && reply.inserts[0] == 0x4019 && flags[0] == 1);
  SupportInventory inventory = {0};
  DialogueState state = {.inventory=&inventory, .offer=reply.inserts[0], .flags=flags};
  ActionResult result;
  DialogueCursor cursor = {.script=reply.script};
  DialogueCue cue;
  TextSpan inserts[6] = {0};
  CHECK(dialogue_insert(&inserts[5], rom, reply.inserts[0]));
  unsigned pages = 0;
  const unsigned lines[] = {2,4,3,3};
  for(unsigned i = 0; i < 4; i++) {
    CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom));
    CHECK(cue.kind == DIALOGUE_TEXT && cue.text && cue.value == lines[i]);
    CHECK(cursor.bank == (i == 3 ? 3u : 2u));
    TextMessage message;
    CHECK(dialogue_message(&message, &cue, cursor.bank, rom));
    size_t offset = 0;
    TextStatus status;
    do {
      TextPage page;
      status = layout_text(&page, message, &offset, inserts);
      CHECK(status != TEXT_INVALID);
      pages++;
    } while(status == TEXT_NEXT_PAGE);
  }
  CHECK(pages == 6);
  CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom) && cue.kind == DIALOGUE_ACTION &&
        cue.value == GIVE_SUPPORT_CARD);
  CHECK(result.effect == ACTION_CLOSE && cursor.ended);
  CHECK(inventory.count == 1 && inventory.cards[0].type == 25 && inventory.cards[0].attributes == 0xd2);
  CHECK(talk_to_character(&reply, &book, &query, objects.walkers, false, (TalkContext){0}, flags));
  CHECK(reply.script == 21 && flags[0] == 1);
  CHECK(building_return(&arrival, contact.target));
  CHECK(load_arrival(&terrain, &field, &exits, arrival, 0));
  CHECK(field.player.position.x == 2188 && field.player.position.y == 2692);
}

static void test_ki_route(void) {
  static const unsigned scores[] = {0,8,9,20,21,34,35,48,49,255,256,300};
  static const unsigned gains[] = {0,0,1,1,2,2,3,3,5,5,0,3};
  static const unsigned costs[] = {10,10,20,20,30,30,40,40,50,50,10,40};
  BattleAssets assets;
  CHECK(load_battle_assets(&assets, rom));
  for(unsigned i = 0; i < sizeof scores / sizeof *scores; i++) {
    FieldParty party;
    starting_party(&party, &assets);
    Hero leader = party.heroes[0];
    Hero trainee = party.heroes[1];
    DialogueState state = {.heroes=party.heroes, .sessionsLeft=training_sessions[0]};
    unsigned row = 0, slot = 0;
    CHECK(choose_training(&state, &row, (1u<<PAD_DOWN) | (1u<<PAD_A)) == 64);
    CHECK(choose_trainee(&state, &slot, (1u<<PAD_RIGHT) | (1u<<PAD_A)) == START_KI);
    CHECK(begin_ki_training(&party, slot));
    CHECK(party.heroes[0].path == trainee.path);
    KiExercise exercise = {0};
    CHECK(start_ki_exercise(&exercise, &state) && exercise.stage == KI_RUNNING);
    CHECK(!resolve_ki_exercise(&exercise, &state));
    for(unsigned frame = 0; frame < KI_EXERCISE_FRAMES; frame++) {
      unsigned pressed = frame < scores[i] ? 1u << (frame%2 ? PAD_A : PAD_B) : 1u<<PAD_UP;
      tick_ki_exercise(&exercise, pressed);
    }
    CHECK(!tick_ki_exercise(&exercise, 1u<<PAD_X));
    CHECK(exercise.presses == (uint8_t)scores[i]);
    CHECK(resolve_ki_exercise(&exercise, &state));
    CHECK(!resolve_ki_exercise(&exercise, &state));
    CHECK(exercise.gain == gains[i] && exercise.spent == trainee.maxKi*costs[i]/100);
    CHECK(state.sessionsLeft == 9 && finish_ki_training(&party));
    CHECK(party.heroes[0].path == leader.path && party.heroes[0].maxKi == leader.maxKi);
    CHECK(party.heroes[1].path == trainee.path && party.heroes[1].maxKi == trainee.maxKi+gains[i]);
    CHECK(party.heroes[1].ki == trainee.ki-exercise.spent);
    CHECK(party.saved[trainee.path].maxKi == party.heroes[1].maxKi);
  }
}

static void test_training_opponents(void) {
  BattleAssets assets;
  FieldParty party;
  CHECK(load_battle_assets(&assets, rom));
  starting_party(&party, &assets);
  BattleRules rules = battle_rules(&assets);
  for(unsigned row = 0; row <= TRAINING_HOUSES; row++) {
    unsigned building = row == TRAINING_HOUSES ? 255 : assets.training.buildings[row];
    for(unsigned choice = 0; choice < TRAINING_CHOICES; choice++) {
      unsigned group = training_group(&assets.training, building, (RandomStreams){choice,0});
      RandomStreams rng = {0x5869, 0x7fcd};
      Encounter battle = {0};
      CHECK(begin_group_encounter(&battle, rules, &party, assets.groups, REV1_GROUPS, group, &rng));
      CHECK(battle.group == assets.training.groups[row][choice]);
      CHECK(battle.phase == ENTER_COMMANDS && battle.enemies.count);
      CHECK(battle_auto(&battle, &assets.deck, &rng, 0));
      CHECK(prepare_round_moves(&battle, &rng));
    }
  }
}

static void play_auto_rounds(Encounter *battle, const PlayerDeck *deck, RandomStreams *rng) {
  for(unsigned round = 0; round < 12 && battle->phase == ENTER_COMMANDS; round++) {
    CHECK(battle_auto(battle, deck, rng, 0));
    for(unsigned turn = 0; turn < 32 && battle->phase == TAKING_TURNS; turn++) {
      TurnResult result;
      TurnInput input = {.accuracy=rng->first,.followUp=0xe5,.counter=0xf9};
      CHECK(play_turn(battle, rng, input, &result));
    }
    if(battle->phase == NEED_CARDS) CHECK(deal_next_round(battle, deck, rng, 0, 0));
  }
}

static void test_battle_training(void) {
  DialogueBook book;
  FieldObjects field;
  uint8_t flags[STORY_BYTES] = {0};
  CHECK(load_dialogue_book(&book, rom));
  CHECK(load_field_objects(&field, 0, flags));
  unsigned slot = 0;
  while(slot < WORLD_SLOTS && field.objects[slot].id != 8) slot++;
  CHECK(slot < WORLD_SLOTS && field.objects[slot].occupied);
  CHECK(load_room_objects(&field, 8, flags));
  slot = 0;
  while(slot < WALKER_SLOTS && field.walkers[slot].id != 15) slot++;
  CHECK(slot < WALKER_SLOTS);
  InteractionQuery query = {.position=field.walkers[slot].position,.facing=FACE_UP};
  query.position.y += 8;
  TalkResult reply;
  CHECK(talk_to_character(&reply, &book, &query, field.walkers, false, (TalkContext){0}, flags));
  CHECK(reply.requestService && reply.script == 29);
  BattleAssets assets;
  CHECK(load_battle_assets(&assets, rom));
  for(unsigned stop = 1; stop <= 10; stop++) {
    FieldParty party;
    starting_party(&party, &assets);
    DialogueState state = {.heroes=party.heroes, .sessionsLeft=training_sessions[0],
                           .balance=20};
    DialogueCursor cursor = {.script=reply.script};
    DialogueCue cue;
    ActionResult result;
    CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom) && cue.kind == DIALOGUE_TEXT);
    CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom) && result.effect == ACTION_CHOICE);
    CHECK(answer_dialogue(&cursor, &state, 1u<<PAD_A).effect == ACTION_TRAIN);

    unsigned row = 0;
    cursor = (DialogueCursor){.script=choose_training(&state, &row, 1u<<PAD_A)};
    CHECK(cursor.script == 65 && state.stake == 10);
    for(unsigned i = 0; i < 3; i++)
      CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom) && cue.value == 153+i);
    CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom) && cursor.script == 66);
    CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom) && cue.value == 157);
    CHECK(enter_battle_training(&state) && state.sessionsLeft == 9 && state.balance == 10);
    CHECK(!enter_battle_training(&state));

    /* Fixed host samples exercise consecutive battles against the first
     * trainer's easiest group, including card refill between matches. */
    Encounter battle = {0};
    for(unsigned match = 1; match <= stop; match++) {
      unsigned group = training_group(&assets.training, 8, (RandomStreams){0});
      RandomStreams rng = {0x5869,0x7fcd};
      CHECK(group == 0);
      CHECK(begin_group_encounter(&battle, battle_rules(&assets), &party, assets.groups,
                                  REV1_GROUPS, group, &rng));
      play_auto_rounds(&battle, &assets.deck, &rng);
      CHECK(battle.phase == VICTORY);
      CHECK(return_to_field(&battle, &party, &assets.deck, &rng, 0));
      cursor = (DialogueCursor){.script=win_training_match(&state)};
      CHECK(cursor.script == (match == 10 ? 332u : 331u));
      if(match == 10) break;
      CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom) && cue.value == 317);
      CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom) && result.effect == ACTION_CHOICE);
      unsigned pressed = (1u<<PAD_A) | (match == stop ? 1u<<PAD_DOWN : 0);
      result = answer_dialogue(&cursor, &state, pressed);
      if(match < stop) CHECK(result.effect == ACTION_NEXT_MATCH && cursor.ended);
      else CHECK(result.effect == ACTION_CONTINUE && !cursor.ended);
    }
    CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom) && cue.kind == DIALOGUE_TEXT);
    CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom) && cursor.ended);
    CHECK(result.effect == ACTION_EXIT_TRAINING && state.balance == 20+5*stop);
    CHECK(win_training_match(&state) == NO_DIALOGUE && !flee_battle_training(&state));
  }
}

static void test_card_shop(void) {
  CardShop shop;
  CHECK(!load_card_shop(&shop, 0));
  CHECK(load_card_shop(&shop, 7) && shop.stock.count == 10);
  SupportInventory bag = {0};
  DialogueState state = {.inventory=&bag, .balance=30};
  DialogueCursor cursor = {.script=27};
  DialogueCue cue;
  ActionResult result;
  for(unsigned visit = 0; visit < 2; visit++) {
    CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom) && result.effect == ACTION_BALANCE);
    CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom) && cue.value == 72);
    CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom) && result.effect == ACTION_CHOICE);
    unsigned pressed = (1u<<PAD_A) | (visit ? 1u<<PAD_DOWN : 0);
    result = answer_dialogue(&cursor, &state, pressed);
    CHECK(cursor.ended && result.effect == (visit ? ACTION_SELL : ACTION_BUY));
    if(visit) break;
    unsigned slot = move_shop_cursor(0, shop.stock.count, 1u<<PAD_RIGHT);
    CHECK(shop.stock.cards[slot].type == 1);
    TradeResult sale = buy_card(&state, &shop, slot);
    CHECK(sale == BOUGHT_CARD && bag.count == 1 && state.balance == 24);
    cursor = (DialogueCursor){.script=sale};
    CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom) && cue.value == 74);
    TextMessage receipt;
    CHECK(dialogue_message(&receipt, &cue, cursor.bank, rom));
    uint8_t digits[3];
    shop_price_digits(digits, shop.price[bag.cards[0].type]);
    TextSpan inserts[6] = {[2]={digits,3}};
    TextPage page;
    size_t offset = 0;
    CHECK(layout_text(&page, receipt, &offset, inserts) == TEXT_FINISHED);
    CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom) && result.effect == ACTION_BALANCE);
    CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom) && cue.value == 76);
    CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom) && result.effect == ACTION_BALANCE);
    CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom) && cue.value == 79);
    CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom) && cursor.ended);
    cursor = (DialogueCursor){.script=27};
  }
  CHECK(sell_card(&state, &shop, 0) == SOLD_LAST_CARD);
  CHECK(!bag.count && state.balance == 30);
}

static void test_search_rewards(void) {
  DialogueBook book;
  CHECK(load_dialogue_book(&book, rom));
  for(unsigned credit = 0; credit < 2; credit++) {
    unsigned map = credit ? 10 : 2;
    unsigned id = credit ? 194 : 186;
    uint8_t flags[STORY_BYTES] = {0};
    FieldObjects field;
    CHECK(load_field_objects(&field, map, flags));
    unsigned slot = 0;
    while(slot < WORLD_SLOTS && field.objects[slot].id != id) slot++;
    CHECK(slot < WORLD_SLOTS && field.objects[slot].kind == 15);
    InteractionQuery query = {.position=field.objects[slot].position, .facing=FACE_UP};
    query.position.y += 16;
    SupportInventory inventory = {0};
    DialogueState state = {.inventory=&inventory, .flags=flags, .balance=20};
    DialogueCursor cursor = {.script=search_scenery(&state, &book, &query, field.objects, 0)};
    CHECK(cursor.script == (credit ? 60 : 56) && state.searched == &field.objects[slot]);
    ActionResult result;
    DialogueCue cue;
    CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom));
    CHECK(field.objects[slot].kind == 16 && cue.kind == DIALOGUE_TEXT);
    CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom) && cursor.ended);
    if(credit) CHECK(state.balance == 60 && inventory.count == 0);
    else CHECK(inventory.count == 1 && inventory.cards[0].type == 22);
    CHECK(load_field_objects(&field, map, flags));
    CHECK(field.objects[slot].kind == 16);
    CHECK(search_scenery(&state, &book, &query, field.objects, 0) == 6);
  }
}

static void test_dialogue_choices(void) {
  for(unsigned accept = 0; accept < 2; accept++) {
    uint8_t flags[4] = {0};
    SupportInventory inventory = {0};
    DialogueState state = {.inventory=&inventory, .flags=flags, .offer=0x4004, .acceptanceFlag=19};
    DialogueCursor cursor = {.script=53};
    DialogueCue cue;
    ActionResult result;
    CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom) && cue.value == 9);
    CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom) && result.effect == ACTION_CHOICE);
    CHECK(!advance_dialogue(&cue, &result, &cursor, &state, rom));
    CHECK(answer_dialogue(&cursor, &state, 1u<<PAD_B).effect == ACTION_CHOICE);
    unsigned buttons = (1u<<PAD_A) | (accept ? 0 : 1u<<PAD_DOWN);
    result = answer_dialogue(&cursor, &state, buttons);
    if(accept) {
      CHECK(result.effect == ACTION_CONTINUE && flags[2] == 8);
      CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom) && cue.value == 12);
      CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom) && cue.value == 3);
      CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom) && cursor.ended);
      CHECK(inventory.count == 1 && inventory.cards[0].type == 4);
    } else {
      CHECK(result.effect == ACTION_CLOSE && cursor.ended && !flags[2] && !inventory.count);
    }

    cursor = (DialogueCursor){.script=31};
    CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom) && cue.kind == DIALOGUE_TEXT);
    CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom) && result.effect == ACTION_CHOICE);
    result = answer_dialogue(&cursor, &state, buttons);
    CHECK(result.effect == ACTION_REDIRECT && cursor.script == (accept ? 28u : 27u));
    CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom));
    CHECK(cue.value == (accept ? 84 : 8) && cursor.bank == 2);

    cursor = (DialogueCursor){.script=29};
    state.sessionsLeft = accept;
    CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom));
    if(accept) {
      CHECK(cue.kind == DIALOGUE_TEXT && cue.value == 37);
      CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom) && result.effect == ACTION_CHOICE);
      CHECK(answer_dialogue(&cursor, &state, 1u<<PAD_A).effect == ACTION_TRAIN && cursor.ended);
    } else {
      CHECK(result.effect == ACTION_REDIRECT && cursor.script == 334);
      CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom) && cue.kind == DIALOGUE_TEXT);
    }
  }
  DialogueCursor cursor = {.script=293};
  DialogueState state = {0};
  DialogueCue cue;
  ActionResult result;
  for(unsigned i = 0; i < 4; i++)
    CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom) && cue.kind == DIALOGUE_TEXT);
  CHECK(state.gravity == 10);
  CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom) && result.effect == ACTION_CHOICE);
  CHECK(answer_dialogue(&cursor, &state, 1u<<PAD_UP).effect == ACTION_CHOICE);
  CHECK(state.gravity == 100 && state.scene == 100);
  CHECK(answer_dialogue(&cursor, &state, (1u<<PAD_DOWN)|(1u<<PAD_A)).effect == ACTION_CONTINUE);
  CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom) && cursor.ended && state.gravity == 100);
}

/* Event 25 has a visible actor on the field before the fight. Its victory
 * branch fades the actor away, vacates the slot and sets flag 29. */
static void test_scene_battle(void) {
  StoryAssets story;
  BattleAssets assets;
  ActorAssets art;
  CHECK(load_story_assets(&story, rom, 0x100000));
  CHECK(load_battle_assets(&assets, rom));
  CHECK(load_actor_assets(&art));
  StoryProgram program = story_program(&story);
  StoryCursor cursor;
  CHECK(begin_story(&cursor, &program, 25));
  StoryCast cast = {0};
  WorldPoint camera = {460,2084};
  FieldParty party;
  starting_party(&party, &assets);
  uint8_t count = 2;
  for(unsigned i = 0; i < 2; i++) {
    StoryCommand train = {.op=STORY_TRAIN_HERO,.value=party.heroes[i].path,.detail=33};
    CHECK(apply_story_party(&party, battle_rules(&assets), train, &count));
  }
  uint8_t flags[STORY_BYTES] = {0};
  DialogueState state = {.heroes=party.heroes,.flags=flags};
  unsigned transitions = 0, lines = 0;
  for(unsigned step = 0; step < 20 && !cursor.ended; step++) {
    StoryCommand cue;
    CHECK(step_story(&cursor, &program, flags, &cue));
    switch(cue.op) {
      case STORY_PLACE_ACTOR: case STORY_CLEAR_SCENE_ACTOR: {
        CHECK(apply_cast_command(&cast, cue));
        ActorFrame frame = {0};
        CHECK(draw_story_cast(&frame, &art, &cast, camera, 0, false));
        CHECK((frame.count > 0) == (cue.op == STORY_PLACE_ACTOR));
        break;
      }
      case STORY_ACTOR_ART: {
        StoryArt block;
        uint8_t tiles[320], output[320];
        CHECK(load_story_art(&block, cue, tiles, sizeof tiles));
        CHECK(block.length == sizeof tiles && block.direction == (transitions ? FADE_OUT : FADE_IN));
        for(unsigned frame = 0; frame < STORY_FADE_FRAMES; frame++)
          CHECK(tick_story_art(&block, &story.fade, output, sizeof output));
        if(!transitions) CHECK(!memcmp(output, tiles, sizeof tiles));
        else for(unsigned i = 0; i < sizeof output; i++) CHECK(output[i] == 0);
        transitions++;
        break;
      }
      case STORY_DIALOGUE: {
        CHECK(cue.value == 206);
        DialogueCursor text = {.script=cue.value};
        while(!text.ended) {
          DialogueCue line;
          ActionResult result;
          CHECK(advance_dialogue(&line, &result, &text, &state, rom));
          CHECK(result.effect == ACTION_CONTINUE || result.effect == ACTION_CLOSE);
          if(line.kind == DIALOGUE_TEXT) lines++;
        }
        break;
      }
      case STORY_BATTLE: {
        Encounter battle = {0};
        RandomStreams rng = {0x5869,0x7fcd};
        CHECK(cursor.group == 36 && cursor.variant == 4 && cursor.escape == ESCAPE_BLOCKED);
        CHECK(begin_story_encounter(&battle, battle_rules(&assets), &party, assets.groups,
                                    REV1_GROUPS, &cursor, true, &rng));
        play_auto_rounds(&battle, &assets.deck, &rng);
        CHECK(battle.phase == VICTORY && resolve_story_battle(&cursor, true));
        CHECK(return_to_field(&battle, &party, &assets.deck, &rng, 0));
        break;
      }
      case STORY_FIXED_BATTLE: case STORY_DELAY: case STORY_KEEP_WINDOW:
      case STORY_SET_FLAG: case STORY_END: break;
      default: CHECK(false);
    }
  }
  CHECK(cursor.ended && lines && transitions == 2 && !cast.actors[0].present && flags[3] == 32);
}

/* Event 60 branches on prior visits and the presence of path two. */
static void test_training_scene(void) {
  StoryAssets data;
  BattleAssets assets;
  CHECK(load_story_assets(&data, rom, 0x100000));
  CHECK(load_battle_assets(&assets, rom));
  StoryProgram program = story_program(&data);
  for(unsigned trial = 0; trial < 8; trial++) {
    uint8_t flags[STORY_BYTES] = {0}, count = 1;
    if(trial < 4) flags[0] = 8;
    flags[2] = trial&1;
    flags[19] = trial&2 ? 4 : 0;
    FieldParty party = {0};
    CHECK(recruit_hero(&party, battle_rules(&assets), 2, 1) == 0);
    DialogueState view = {.heroes=party.heroes};
    FieldObjects field = {0};
    field.walkers[0] = (WorldObject){.occupied=true,.kind=39};
    field.walkers[1] = (WorldObject){.occupied=true,.kind=40};
    StoryCursor cursor;
    CHECK(begin_story(&cursor, &program, 60));
    unsigned uploads = 0, lastMessage = 0;
    for(unsigned i = 0; !cursor.ended && i < 80; i++) {
      StoryCommand cue;
      CHECK(step_story(&cursor, &program, flags, &cue));
      switch(cue.op) {
        case STORY_CENTER_RETURN_VIEW: center_return_view(&view, (WorldPoint){650,730}); break;
        case STORY_CHECK_MEMBER: CHECK(apply_story_condition(&view, cue, flags)); break;
        case STORY_TRAIN_HERO: case STORY_REMOVE_HERO: case STORY_FUSE_PICCOLO:
          CHECK(apply_story_party(&party, battle_rules(&assets), cue, &count));
          break;
        case STORY_FLASH_PALETTE: {
          PaletteFlash flash;
          uint16_t colors[FLASH_COLORS] = {1234};
          begin_palette_flash(&flash, colors);
          while(flash.active) uploads += tick_palette_flash(&flash, colors);
          CHECK(colors[0] == 1234);
          break;
        }
        case STORY_DISMISS_WALKERS: CHECK(apply_story_actor(&field, cue, NULL)); break;
        case STORY_DIALOGUE: lastMessage = cue.value; break;
        case STORY_SCENE: CHECK(false); break;
        default: break;
      }
    }
    bool fuse = trial == 6;
    bool extra = trial >= 4 && !fuse;
    CHECK(cursor.ended && lastMessage == (fuse ? 269 : extra ? 268 : 270));
    CHECK(uploads == (extra ? 56 : 28));
    CHECK(view.camera.x == 522 && view.camera.y == 610);
    CHECK(!field.walkers[0].occupied && field.walkers[1].occupied);
    CHECK(!!(flags[0]&128) == ((trial&3) == 2));
    if(!fuse) {
      CHECK(party.heroes[0].level == (trial&1 ? 4 : 6) + (extra ? 2 : 0));
      continue;
    }
    Hero fused = party.heroes[0];
    CHECK(fused.type == 62 && fused.level == 48 && fused.rating == 10);
    CHECK(fused.hp == 710 && fused.ki == 124 && fused.power == 1900000);
    CHECK(!hero_level(assets.growth, 2, 48));
    CHECK(award_experience(&fused, assets.growth, 1000) == NO_LEVEL_CHANGE);
    Encounter completed = {.phase=VICTORY,.rules=battle_rules(&assets)};
    completed.heroes[0] = fused;
    RandomStreams rng = {0};
    CHECK(return_to_field(&completed, &party, &assets.deck, &rng, 0));
    CHECK(party.heroes[0].level == 48 && party.heroes[0].rating == fused.rating);
  }
}

/* Follow the event across repeated visits. Battle results are supplied
 * at the script boundary so the test isolates the training rules. */
static void test_gravity_route(void) {
  StoryAssets story;
  BattleAssets assets;
  CHECK(load_story_assets(&story, rom, 0x100000));
  CHECK(load_battle_assets(&assets, rom));
  StoryProgram program = story_program(&story);
  Hero leader;
  CHECK(create_hero(&leader, assets.growth, &assets.catalog, 0, 1));
  uint32_t initial = leader.experience, total = 0;
  GravityLog log = {0};
  uint8_t flags[STORY_BYTES] = {0};
  DialogueState state = {.flags=flags,.heroes=&leader};
  for(unsigned visit = 0; visit <= 10; visit++) {
    unsigned wins = visit ? visit-1 : 0;
    if(wins == 5) flags[0] = 2;
    StoryCursor cursor;
    CHECK(begin_story(&cursor, &program, 69));
    unsigned battles = 0, awards = 0, transitions = 0;
    for(unsigned step = 0; step < 30 && !cursor.ended; step++) {
      StoryCommand cue;
      CHECK(step_story(&cursor, &program, flags, &cue));
      switch(cue.op) {
        case STORY_GRAVITY_REMAINING:
          CHECK(cursor.number[0] == (wins ? 138-wins : 129));
          CHECK(cursor.number[1] == (wins ? 255 : 128));
          break;
        case STORY_DIALOGUE: {
          CHECK(cue.value == 293 || (cue.value == 341 && awards == 1));
          DialogueCursor text = {.script=cue.value};
          while(!text.ended) {
            DialogueCue line;
            ActionResult result;
            CHECK(advance_dialogue(&line, &result, &text, &state, rom));
            if(result.effect == ACTION_CHOICE) {
              for(unsigned n = 0; n < wins; n++)
                CHECK(answer_dialogue(&text, &state, 1u<<PAD_DOWN).effect == ACTION_CHOICE);
              CHECK(answer_dialogue(&text, &state, 1u<<PAD_A).effect == ACTION_CONTINUE);
              CHECK(select_gravity(&cursor, state.gravity));
            } else if(result.effect == ACTION_SOUND) CHECK(cue.value == 341 && line.value == PLAY_TIMED_SOUND);
            else CHECK(result.effect == ACTION_CONTINUE || result.effect == ACTION_CLOSE);
          }
          break;
        }
        case STORY_TRAINING_BATTLE:
          CHECK(cursor.group == 91+wins);
          CHECK(resolve_story_battle(&cursor, visit != 0));
          battles++;
          break;
        case STORY_GRAVITY_WIN:
          CHECK(cursor.gravityGoal == (wins < 5 ? 5 : 10));
          CHECK(record_gravity_win(&log, &cursor, flags));
          total += story.gravityRewards[wins];
          break;
        case STORY_GRAVITY_REWARD:
          CHECK(award_gravity_training(&cursor, &log, story.gravityRewards, &leader, assets.growth));
          CHECK(cursor.number[2] == 255 && leader.experience == initial+total);
          awards++;
          break;
        case STORY_SET_MAP: case STORY_LEAVE_ROOM: case STORY_RESET_TRAINING:
          CHECK(apply_story_view(&state, cue));
          break;
        case STORY_TRANSITION:
          CHECK(cue.value == 6 && state.map == (visit == 5 ? 1 : 16));
          transitions++;
          break;
        case STORY_RESET_GRAVITY: case STORY_SET_GROUP: case STORY_GRAVITY_GOAL:
        case STORY_IF_FLAG: case STORY_CLEAR_WINDOW: case STORY_KEEP_WINDOW: case STORY_END: break;
        default: CHECK(false);
      }
    }
    CHECK(cursor.ended && battles == 1 && flags[16] == visit);
    CHECK(transitions == (visit == 5 || visit == 10) && awards == (visit == 10));
  }
  CHECK(leader.level > 1 && total == 6320);
}

static void test_field_casualties(void) {
  StoryAssets data;
  BattleAssets assets;
  CHECK(load_story_assets(&data, rom, 0x100000));
  CHECK(load_battle_assets(&assets, rom));
  StoryProgram program = story_program(&data);
  StoryCursor cursor;
  StoryCommand cue;
  uint8_t flags[STORY_BYTES] = {0}, count = 2;
  CHECK(begin_story(&cursor, &program, 70));
  CHECK(step_story(&cursor, &program, flags, &cue) && cue.op == STORY_FIELD_DAMAGE);
  FieldParty party;
  starting_party(&party, &assets);
  party.heroes[0].hp = 11;
  party.heroes[1].hp = 12;
  EnemyParty enemies = {0};
  FieldLossRule rule;
  CHECK(field_loss_rule(&rule, rom, 0, -1, 0));
  FieldDamage damage;
  CHECK(begin_field_damage(&damage, &party, 6, cue, rule, NULL, &enemies, &assets.catalog, 0));
  CHECK(tick_field_damage(&damage, &cursor, &party, &count, false));
  CHECK(damage.gameOver && damage.message == 294 && cursor.inserts[0] == 0x8000);
  CHECK(!tick_field_damage(&damage, &cursor, &party, &count, true));
  CHECK(count == 2 && damage.waiting);
  CHECK(!tick_field_damage(&damage, &cursor, &party, &count, false));
  CHECK(!tick_field_damage(&damage, &cursor, &party, &count, false));
  CHECK(!damage.active && count == 1 && party.heroes[0].path == 2 && party.heroes[0].hp == 6);
  CHECK(party.saved[0].active && !party.saved[0].hp);
  CHECK(step_story(&cursor, &program, flags, &cue) && cue.op == STORY_CLEAR_WINDOW);
  CHECK(step_story(&cursor, &program, flags, &cue) && cursor.ended);
  CHECK(!regroup_piccolo(&party, battle_rules(&assets), &count, NULL, 0, data.piccoloPowers));
  CHECK(count == 1 && party.heroes[0].hp == 6);
}

static void test_battle_handoffs(void) {
  StoryAssets data;
  BattleAssets assets;
  CHECK(load_story_assets(&data, rom, 0x100000));
  CHECK(load_battle_assets(&assets, rom));
  StoryProgram program = story_program(&data);
  BattleRules rules = battle_rules(&assets);
  for(unsigned trial = 0; trial < 2; trial++) {
    StoryCursor story;
    FieldParty party;
    starting_party(&party, &assets);
    uint8_t flags[STORY_BYTES] = {0}, count = 2;
    CHECK(begin_story(&story, &program, trial ? 64 : 52));
    RandomStreams rng = {0x8321,0x7125};
    Encounter battle = {0};
    bool started = false;
    for(unsigned i = 0; i < 100 && !story.ended; i++) {
      StoryCommand cue;
      CHECK(step_story(&story, &program, flags, &cue));
      if(!story.awaitingBattle) continue;
      CHECK(!started && story.escape == ESCAPE_BLOCKED);
      if(trial) {
        CHECK(cue.op == STORY_REINFORCEMENTS);
        StoryBattleState state = {0};
        uint8_t order[] = {2};
        CHECK(!prepare_reinforcements(&state, &party, &count, order, ALLY_SLOTS));
        CHECK(prepare_reinforcements(&state, &party, &count, order, 1));
        Enemy previous = {.hp=490,.maxHp=1300};
        CHECK(begin_reinforced_encounter(&battle, rules, &party, &story, &previous, &rng));
        CHECK(battle.group == 86 && battle.enemies.slots[0].type == 56);
        CHECK(battle.enemies.slots[0].hp == 490 && battle.enemies.slots[0].maxHp == 1300);
        CHECK(count == 2 && battle.heroes[0].path == 0 && battle.heroes[1].path == 2);
        CHECK(resolve_story_battle(&story, true));
      } else {
        CHECK(cue.op == STORY_SOLO_BATTLE);
        CHECK(prepare_solo_battle(&party, rules, &count));
        CHECK(begin_story_encounter(&battle, rules, &party, assets.groups, REV1_GROUPS,
                                    &story, false, &rng));
        CHECK(count == 1 && battle.heroes[0].path == 8 && !battle.heroes[1].active);
        CHECK(battle.group == 87 && battle.enemies.slots[0].type == 78);
        DialogueState view = {0};
        FieldState field = {0};
        CHECK(finish_solo_battle(&story, &view, &field, cue));
        CHECK(story.fieldStage == 3 && view.arrival.x == 640 && view.arrival.y == 1144);
      }
      CHECK(battle.phase == ENTER_COMMANDS && battle.storyEscape == ESCAPE_BLOCKED);
      started = true;
      if(!trial) break;
    }
    CHECK(started && !story.awaitingBattle && (!trial || story.ended));
  }
}

/* Event 4 takes two visits. The fixture supplies damage and battle
 * outcomes to check what the story preserves between fights. */
static void test_rematch(void) {
  StoryAssets data;
  BattleAssets assets;
  CHECK(load_story_assets(&data, rom, 0x100000));
  CHECK(load_battle_assets(&assets, rom));
  StoryProgram program = story_program(&data);
  BattleRules rules = battle_rules(&assets);
  FieldParty party = {0};
  CHECK(recruit_hero(&party, rules, 1, 5) == 0);
  CHECK(create_hero(&party.saved[2], rules.growth, rules.catalog, 2, 4));
  unsigned initialHp = party.saved[2].hp;
  uint8_t flags[STORY_BYTES] = {0}, count = 1;
  StoryBattleState state = {0};
  unsigned selections = 0, fights = 0;
  for(unsigned visit = 0; visit < 2; visit++) {
    StoryCursor story;
    CHECK(begin_story(&story, &program, 4));
    Enemy opponent = {0};
    for(unsigned i = 0; i < 50 && !story.ended; i++) {
      StoryCommand cue;
      CHECK(step_story(&story, &program, flags, &cue));
      switch(cue.op) {
        case STORY_SELECT_OPPONENT:
          CHECK(apply_story_battle_state(&state, &party, cue, &count, NULL));
          selections++;
          break;
        case STORY_BATTLE:
          CHECK(story.group == 29 && story.variant == 3);
          CHECK(load_story_opponent(&opponent, &state));
          CHECK(opponent.hp == (visit ? 3 : initialHp));
          CHECK(opponent.power == party.saved[2].power);
          if(!visit) party.heroes[0].hp = 0;
          opponent.hp = visit ? 0 : 3;
          CHECK(resolve_story_battle(&story, visit != 0));
          fights++;
          break;
        case STORY_REVIVE_LEADER: case STORY_TRAIN_HERO:
          CHECK(apply_story_party(&party, rules, cue, &count));
          break;
        case STORY_SAVE_OPPONENT:
          CHECK(apply_story_battle_state(&state, &party, cue, &count, &opponent));
          break;
        case STORY_SCENE: CHECK(false); break;
        default: break;
      }
    }
    CHECK(story.ended && party.saved[2].hp == initialHp);
    if(!visit) CHECK(party.heroes[0].hp == 6 && story.attempts == 1);
  }
  CHECK(selections == 1 && fights == 2 && party.heroes[0].level == 9);
}

/* Event 73 gives the missing recruits one battle before event 17.
 * Exercise both flag layouts and every subset of the four fighters. */
static void test_temporary_party(void) {
  StoryAssets data;
  BattleAssets assets;
  CHECK(load_story_assets(&data, rom, 0x100000));
  CHECK(load_battle_assets(&assets, rom));
  StoryProgram program = story_program(&data);
  BattleRules rules = battle_rules(&assets);
  const unsigned paths[] = {3,5,4,6};
  for(unsigned trial = 0; trial < 32; trial++) {
    FieldParty party;
    starting_party(&party, &assets);
    for(unsigned i = 0; i < 4; i++) {
      unsigned path = paths[i];
      CHECK(create_hero(&party.saved[path], assets.growth, &assets.catalog, path, 9));
    }
    uint8_t flags[STORY_BYTES] = {0}, count = 2;
    unsigned mask = trial&15;
    if(trial < 16) flags[2] = mask;
    else {
      flags[4] = 8;
      flags[3] = 32+2*mask;
    }
    StoryCursor story;
    CHECK(begin_story(&story, &program, 73));
    unsigned battles = 0;
    for(unsigned i = 0; i < 32 && story.event == 73; i++) {
      StoryCommand cue;
      CHECK(step_story(&story, &program, flags, &cue));
      switch(cue.op) {
        case STORY_SELECT_FIGHTERS: {
          CHECK(cue.value == mask && apply_story_party(&party, rules, cue, &count));
          unsigned slot = 0;
          for(unsigned j = 0; j < 4; j++)
            if(!(mask & (1u<<j))) CHECK(party.heroes[slot++].path == paths[j]);
          CHECK(count == slot);
          break;
        }
        case STORY_BATTLE: {
          Encounter battle = {0};
          RandomStreams rng = {0x5869,0x7fcd};
          CHECK(story.group == 20 && story.escape == ESCAPE_BLOCKED);
          CHECK(begin_story_encounter(&battle, rules, &party, assets.groups,
                                      REV1_GROUPS, &story, true, &rng));
          play_auto_rounds(&battle, &assets.deck, &rng);
          CHECK(battle.phase == DEFEAT || battle.phase == VICTORY);
          CHECK(resolve_story_battle(&story, battle.phase == VICTORY));
          for(unsigned j = 0; j < count; j++) party.heroes[j] = battle.heroes[j];
          battles++;
          break;
        }
        case STORY_RECALL_PARTY:
          CHECK(apply_story_party(&party, rules, cue, &count));
          for(unsigned j = 0; j < 4; j++)
            CHECK(hero_available(&party.saved[paths[j]]) == !!(mask & (1u<<j)));
          break;
        case STORY_CHECK_PROGRESS: case STORY_SET_FLAG: case STORY_IF_FLAG:
        case STORY_FIXED_BATTLE: case STORY_DELAY: case STORY_CHANGE_EVENT: break;
        default: CHECK(false);
      }
    }
    CHECK(story.event == 17 && battles == (mask != 15));
    CHECK(count == 2 && party.heroes[0].path == 0 && party.heroes[1].path == 2);
  }
}

static void test_offer_route(void) {
  StoryAssets data;
  BattleAssets assets;
  CardNames storage;
  const TextSpan *names = storage.names;
  CHECK(load_story_assets(&data, rom, 0x100000));
  CHECK(load_battle_assets(&assets, rom) && encode_card_names(&storage));
  StoryProgram program = story_program(&data);
  StoryCursor cursor;
  FieldParty party;
  starting_party(&party, &assets);
  uint8_t flags[STORY_BYTES] = {0}, count = 2;
  flags[3] = 16;
  SupportInventory cards = {.count=2,.cards={{6,128},{14,132}}};
  FieldObjects field = {0};
  field.walkers[0] = (WorldObject){.occupied=true,.kind=40};
  CHECK(begin_story(&cursor, &program, 21));
  unsigned message = 0;
  for(unsigned step = 0; !cursor.ended && step < 40; step++) {
    StoryCommand cue;
    CHECK(step_story(&cursor, &program, flags, &cue));
    switch(cue.op) {
      case STORY_DIALOGUE: message = cue.value; break;
      case STORY_OFFER_CARD: {
        CHECK(message == 194);
        CardOffer offer = {0};
        TextPage page = {0};
        CHECK(draw_card_offer(&page, names, &cards, 0));
        CHECK(tick_card_offer(&offer, &cards, 1u<<PAD_A, 1, &page, names));
        CHECK(!offer.accepted && offer.sound == 2 && cards.count == 2);
        CHECK(tick_card_offer(&offer, &cards, 1u<<PAD_RIGHT, 2, &page, names));
        CHECK(offer.slot == 1 && offer.sound == 1);
        CHECK(tick_card_offer(&offer, &cards, 1u<<PAD_A, 3, &page, names));
        CHECK(offer.accepted && offer.sound == 3);
        break;
      }
      case STORY_REPLACE_KIND:
        CHECK(apply_story_actor(&field, cue, NULL));
        CHECK(field.walkers[0].occupied && field.walkers[0].kind == 39);
        break;
      case STORY_REMOVE_KIND: CHECK(apply_story_actor(&field, cue, NULL)); break;
      case STORY_RECRUIT_PAIR:
        CHECK(apply_story_party(&party, battle_rules(&assets), cue, &count));
        break;
      case STORY_SET_FLAG: case STORY_CLEAR_FLAG: case STORY_IF_FLAG: case STORY_JUMP:
      case STORY_DELAY: case STORY_SET_INSERT_BYTE: case STORY_SET_NUMBER_DIGIT: case STORY_END:
        break;
      default: CHECK(false);
    }
  }
  CHECK(cursor.ended && message == 196 && !field.walkers[0].occupied);
  CHECK(count == 4 && party.heroes[2].path == 9 && party.heroes[3].path == 10);
  CHECK(cards.count == 1 && cards.cards[0].type == 6);
}

static void test_guest_event(void) {
  StoryAssets data;
  BattleAssets assets;
  CHECK(load_story_assets(&data, rom, 0x100000));
  CHECK(load_battle_assets(&assets, rom));
  StoryProgram program = story_program(&data);
  FieldParty party;
  starting_party(&party, &assets);
  StoryCursor cursor;
  StoryCast cast = {0};
  uint8_t flags[STORY_BYTES] = {0}, count = 2;
  CHECK(begin_story(&cursor, &program, 19));
  unsigned lastMessage = 0;
  for(unsigned step = 0; !cursor.ended && step < 40; step++) {
    StoryCommand cue;
    CHECK(step_story(&cursor, &program, flags, &cue));
    switch(cue.op) {
      case STORY_ADD_GUEST:
        CHECK(apply_story_party(&party, battle_rules(&assets), cue, &count));
        CHECK(place_story_guest(&cast, FACE_UP));
        CHECK(cast.actors[0].present && cast.actors[0].motion.position.y == 88);
        break;
      case STORY_CLEAR_SCENE_ACTOR: CHECK(apply_cast_command(&cast, cue)); break;
      case STORY_DIALOGUE: lastMessage = cue.value; break;
      case STORY_SET_FLAG: case STORY_IF_FLAG: case STORY_DELAY: case STORY_JUMP:
      case STORY_CLEAR_WINDOW: case STORY_ACTOR_ART: case STORY_END: break;
      default: CHECK(false);
    }
  }
  CHECK(cursor.ended && lastMessage == 189 && !cast.actors[0].present);
  CHECK(party.heroes[2].path == 12 && party.heroes[2].hp == 51 && count == 2);
  party.heroes[2].hp = 23;
  party.heroes[2].ki = 4;
  FieldObjects objects = {0};
  objects.walkers[0] = (WorldObject){.occupied=true,.kind=39};
  CHECK(begin_story(&cursor, &program, 21));
  for(unsigned step = 0; !cursor.ended && step < 40; step++) {
    StoryCommand cue;
    CHECK(step_story(&cursor, &program, flags, &cue));
    switch(cue.op) {
      case STORY_RECRUIT_PAIR:
        CHECK(apply_story_party(&party, battle_rules(&assets), cue, &count));
        break;
      case STORY_REMOVE_KIND: CHECK(apply_story_actor(&objects, cue, NULL)); break;
      case STORY_DIALOGUE: lastMessage = cue.value; break;
      case STORY_SET_FLAG: case STORY_IF_FLAG: case STORY_SET_INSERT_BYTE:
      case STORY_SET_NUMBER_DIGIT: case STORY_END: break;
      default: CHECK(false);
    }
  }
  CHECK(cursor.ended && lastMessage == 208 && !objects.walkers[0].occupied);
  CHECK(count == 4 && party.heroes[2].path == 9 && party.heroes[3].path == 10);
  CHECK(party.heroes[4].path == 12 && party.heroes[4].hp == 23 && party.heroes[4].ki == 4);
}

static void test_party_training(void) {
  StoryAssets data;
  BattleAssets assets;
  CHECK(load_story_assets(&data, rom, 0x100000));
  CHECK(load_battle_assets(&assets, rom));
  StoryProgram program = story_program(&data);
  BattleRules rules = battle_rules(&assets);
  for(unsigned present = 0; present < 2; present++) {
    FieldParty party = {0};
    uint8_t count = 1, flags[STORY_BYTES] = {0};
    CHECK(recruit_hero(&party, rules, 1, 12) == 0);
    if(present) CHECK(recruit_hero(&party, rules, 3, 11) == count++);
    StoryCursor story;
    CHECK(begin_story(&story, &program, 45));
    unsigned lastMessage = 0;
    DialogueState view = {.heroes=party.heroes};
    for(unsigned i = 0; !story.ended && i < 60; i++) {
      StoryCommand cue;
      CHECK(step_story(&story, &program, flags, &cue));
      switch(cue.op) {
        case STORY_RECRUIT: case STORY_REMOVE_HERO: case STORY_TRAIN_PARTY:
          CHECK(apply_story_party(&party, rules, cue, &count));
          break;
        case STORY_CHECK_MEMBER: CHECK(apply_story_condition(&view, cue, flags)); break;
        case STORY_DIALOGUE: lastMessage = cue.value; break;
        case STORY_SCENE: CHECK(false); break;
        default: break;
      }
    }
    CHECK(story.ended && (flags[19]&32) && lastMessage == (present ? 234 : 309));
    CHECK(party.heroes[0].type == 66 && party.heroes[0].level == 15);
    if(present) CHECK(party.heroes[1].type == 67 && party.heroes[1].level == 14);
    CHECK(count == 2+present && party.heroes[count-1].path == 8);
  }
}

static void test_reserve_training(void) {
  StoryAssets data;
  BattleAssets assets;
  CHECK(load_story_assets(&data, rom, 0x100000));
  CHECK(load_battle_assets(&assets, rom));
  StoryProgram program = story_program(&data);
  BattleRules rules = battle_rules(&assets);
  FieldParty party = {0};
  StoryBattleState state = {0};
  CHECK(recruit_hero(&party, rules, 2, 14) == 0);
  for(unsigned i = 3; i <= 6; i++) {
    CHECK(create_hero(&party.saved[i], rules.growth, rules.catalog, i, 9));
    party.saved[i].withdrawn = i%2;
  }
  /* Start after the victory flag was set on the previous visit. */
  uint8_t flags[STORY_BYTES] = {3}, count = 1;
  StoryCursor story;
  CHECK(begin_story(&story, &program, 76));
  for(unsigned i = 0; !story.ended && i < 20; i++) {
    StoryCommand cue;
    CHECK(step_story(&story, &program, flags, &cue));
    switch(cue.op) {
      case STORY_TRAIN_HERO: CHECK(apply_story_party(&party, rules, cue, &count)); break;
      case STORY_TRAIN_RESERVES: CHECK(train_story_reserves(&state, &party, rules)); break;
      case STORY_DIALOGUE: CHECK(cue.value == 338); break;
      case STORY_CLEAR_WINDOW: case STORY_SET_INSERT_BYTE: case STORY_IF_FLAG:
      case STORY_OPENING_RULE: case STORY_LEVEL_GAIN: case STORY_HERO_PATH:
      case STORY_EFFECT: case STORY_END: break;
      default: CHECK(false);
    }
  }
  CHECK(story.ended && party.saved[2].type == 61 && party.saved[2].level == 35);
  CHECK(state.basePowers[2] == party.saved[2].power && party.previousCount == 2);
  CHECK(party.heroes[0].path == 3 && party.heroes[1].path == 5);
  CHECK(party.saved[3].type == 65 && party.saved[5].type == 69);
  for(unsigned i = 3; i <= 6; i++) {
    CHECK(party.saved[i].level == (i%2 ? 35 : 9));
    CHECK(hero_available(&party.saved[i]) == !(i%2));
  }
}

static void test_burst_event(void) {
  StoryAssets data;
  CHECK(load_story_assets(&data, rom, 0x100000));
  StoryProgram program = story_program(&data);
  StoryCursor cursor;
  StoryCommand cue;
  uint8_t flags[STORY_BYTES] = {0};
  CHECK(begin_story(&cursor, &program, 74));
  CHECK(step_story(&cursor, &program, flags, &cue) && cue.op == STORY_TRAINING_BURST);
  StoryCast cast = {0};
  FieldObjects field = {0};
  field.objects[22].occupied = true;
  field.objects[3] = (WorldObject){.occupied=true,.position={640,512}};
  StoryBurst burst;
  CHECK(!begin_burst(&burst, cue.op, &cast, &field, WORLD_SLOTS));
  CHECK(begin_burst(&burst, cue.op, &cast, &field, 3));
  CHECK(cast.actors[3].motion.position.x == 629 && cast.actors[3].motion.position.y == 508);
  unsigned sounds = 0;
  for(unsigned i = 0; i < 128; i++) {
    CHECK(burst.active);
    tick_burst(&burst, &cast, &field, i+5, 1, cursor.variant);
    CHECK(burst.attributes == 0x8014);
    if(burst.sound) sounds++;
  }
  CHECK(!burst.active && sounds == 16 && !cast.actors[1].present);
  CHECK(field.objects[3].occupied && !field.objects[22].occupied);
  CHECK(step_story(&cursor, &program, flags, &cue) && cue.op == STORY_DIALOGUE && cue.value == 300);
  CHECK(step_story(&cursor, &program, flags, &cue) && cue.op == STORY_CHANGE_EVENT);
  CHECK(cursor.event == 70 && cursor.next == program.entries[70]);
}

static void test_side_battle(void) {
  StoryAssets data;
  CHECK(load_story_assets(&data, rom, 0x100000));
  StoryProgram program = story_program(&data);
  uint8_t flags[STORY_BYTES] = {0};
  for(unsigned trial = 0; trial < 4; trial++) {
    StoryCursor cursor;
    StoryCommand cue;
    DialogueState view = {0};
    CHECK(begin_story(&cursor, &program, 48));
    CHECK(begin_side_event(&cursor, &program, 75));
    CHECK(step_story(&cursor, &program, flags, &cue) && cue.op == STORY_WALK);
    CHECK(step_story(&cursor, &program, flags, &cue) && cue.op == STORY_TRAVEL_MODE);
    CHECK(apply_story_view(&view, cue) && view.travelMode == 16);
    CHECK(step_story(&cursor, &program, flags, &cue) && cue.op == STORY_FIXED_BATTLE);
    CHECK(cursor.escape == ESCAPE_BLOCKED);
    CHECK(step_story(&cursor, &program, flags, &cue) && cue.op == STORY_SIDE_BATTLE);
    CHECK(cursor.escape == ESCAPE_GUARANTEED && cursor.suppressOpening);
    CHECK(prepare_side_battle(&cursor, trial&1) && cursor.variant == 4*(trial&1));
    CHECK(resolve_story_battle(&cursor, trial&2));
    CHECK(apply_story_view(&view, cue) && !view.travelMode);
    CHECK(step_story(&cursor, &program, flags, &cue) && cue.op == STORY_END_SIDE_EVENT);
    CHECK(cursor.ended && cursor.event == 48 && cursor.next == program.entries[48]);
    CHECK(cursor.escape == ESCAPE_NORMAL && !cursor.suppressOpening);
  }
}

static void test_opening_rejoin(void) {
  StoryAssets data;
  ActorAssets assets;
  CHECK(load_story_assets(&data, rom, 0x100000));
  CHECK(load_actor_assets(&assets));
  StoryProgram program = story_program(&data);
  uint8_t flags[STORY_BYTES] = {0};
  StoryCursor cursor;
  StoryCommand cue;
  CHECK(begin_story(&cursor, &program, 1));
  for(unsigned i = 0; i < 3; i++) CHECK(step_story(&cursor, &program, flags, &cue));
  CHECK(cue.op == STORY_BATTLE && resolve_story_battle(&cursor, true));
  unsigned afterBattle = cursor.next;

  CHECK(begin_story(&cursor, &program, 2));
  DialogueState view = {0};
  StoryCast cast = {0};
  uint8_t tiles[FIELD_SPRITE_BYTES] = {0};
  ScreenSeparation sequence = {0};
  for(unsigned i = 0; i < 16 && cursor.event == 2; i++) {
    CHECK(step_story(&cursor, &program, flags, &cue));
    CHECK(cue.op != STORY_SCENE && cue.op != STORY_BATTLE);
    if(cue.op == STORY_SEPARATE_PAIR) {
      Actor pair[2];
      CHECK(load_opening_pair(pair, &assets));
      for(unsigned frame = 0; frame < 94; frame++) {
        if(frame < 2) CHECK(load_screen_tiles(tiles, cue, frame));
        tick_screen_separation(&sequence, &cast, pair);
      }
      CHECK(cast.screen[1].x == 64 && cast.screen[2].x == 192);
      CHECK(!load_screen_tiles(tiles, cue, 2));
    }
    if(cue.op == STORY_REJOIN_OPENING || cue.op == STORY_SHOW_ENEMIES)
      CHECK(apply_story_view(&view, cue));
  }
  CHECK(sequence.done && view.enemiesVisible && view.arrival.x == 632 && view.arrival.y == 648);
  CHECK(cursor.event == 1 && cursor.next == afterBattle && !cursor.variant);
  CHECK(step_story(&cursor, &program, flags, &cue) && cue.op == STORY_DELAY && cue.value == 16);
}

static void test_chase(void) {
  StoryAssets data;
  ChaseArt art;
  CHECK(load_story_assets(&data, rom, 0x100000));
  CHECK(load_chase_art(&art, rom, 0x100000));
  StoryProgram program = story_program(&data);
  for(unsigned dodge = 0; dodge < 2; dodge++) {
    StoryCursor story;
    StoryCommand cue;
    uint8_t flags[32] = {0};
    CHECK(begin_story(&story, &program, 22));
    while(story.next < program.count && program.commands[story.next].op != STORY_CHASE)
      story.next++;
    CHECK(step_story(&story, &program, flags, &cue));
    CHECK(cue.op == STORY_CHASE && cue.value == 128 && cue.detail == 132);
    Hero heroes[ALLY_SLOTS] = {{.active=true,.hp=100},{.active=true,.hp=0}};
    DialogueState view = {.heroes=heroes,.travelMode=16};
    Chase race;
    RandomStreams rng = {0};
    begin_chase(&race);
    CHECK(!finish_chase(&race, &view, flags, NULL, NULL));
    for(unsigned i = 0; i < CHASE_FRAMES; i++) {
      unsigned vertical = ((i+111)/180)%2 ? PAD_DOWN : PAD_UP;
      unsigned held = dodge ? (1u<<PAD_RIGHT) | (1u<<vertical) : 0;
      CHECK(tick_chase(&race, &art, &rng, held, NULL));
    }
    CHECK(race.hits == (dodge ? 0 : 23));
    CHECK(finish_chase(&race, &view, flags, NULL, NULL));
    CHECK(heroes[0].hp == (dodge ? 100 : 6) && !heroes[1].hp);
    CHECK(!view.travelMode && (flags[19]&2));
    CHECK(step_story(&story, &program, flags, &cue) && cue.op == STORY_IF_FLAG);
    for(unsigned i = 0; i < 3 && cue.op != STORY_DIALOGUE; i++)
      CHECK(step_story(&story, &program, flags, &cue));
    CHECK(cue.op == STORY_DIALOGUE && cue.value == (dodge ? 348 : 349));
  }
}

static void test_story_approach(void) {
  static TerrainAssets terrain;
  CHECK(load_field_map(&terrain, 9));
  WorldPoint goal = {2176,2688};
  for(unsigned i = 0; i < 8; i++) {
    WorldPoint start = {goal.x+i,goal.y-i};
    StoryPath path = approach_path(start, goal);
    StoryWalk player = {.motion={.position=start}};
    FollowCamera camera = {.position={2048,2568}};
    uint8_t mode = 128;
    unsigned ticks = 0;
    while(!player.motion.done) {
      CHECK(ticks < 8);
      CHECK(tick_approach(&player, &path, &camera, &terrain.map, ticks, &mode));
      ticks++;
    }
    CHECK(ticks == 5+2*(i/4) && mode == 0);
    CHECK(player.motion.position.x == goal.x+i%4 && player.motion.position.y == goal.y-i%4);
    CHECK(player.motion.facing == FACE_UP && player.pose == 6);
  }
}

static void test_group_movement(void) {
  StoryAssets data;
  CHECK(load_story_assets(&data, rom, 0x100000));
  StoryProgram program = story_program(&data);
  StoryCursor cursor;
  StoryCommand cue;
  uint8_t flags[STORY_BYTES] = {0};
  StoryCast cast = {0};
  DialogueState view = {0};
  FieldAppearance look = {0};
  SupportInventory cards = {.count=2,.cards={{19,128},{6,129}}};
  GroupScene scene;
  CHECK(begin_story(&cursor, &program, 46));
  for(unsigned i = 0; i < 40 && !cursor.ended; i++) {
    CHECK(step_story(&cursor, &program, flags, &cue));
    CHECK(cue.op != STORY_SCENE);
    if(cue.op == STORY_FLY_IN) {
      CHECK(begin_fly_in(&scene, &cast, &cards, cue));
      for(unsigned t = 0; t < 117; t++) tick_fly_in(&scene, &cast, t);
      CHECK(!scene.active && cast.actors[0].kind == 19 && cast.actors[0].pose == 4);
      CHECK(!cast.actors[1].present && !cast.actors[2].present);
    } else if(cue.op == STORY_LOCKED_ARRIVAL) {
      CHECK(lock_story_arrival(&view, &cursor, &look, cue));
    } else if(cue.op == STORY_DESCEND_GROUP) {
      CHECK(view.map == 16 && cursor.cameraLocked);
      begin_group_descent(&scene, &cast);
      for(unsigned t = 0; t < 96; t++) tick_group_descent(&scene, &cast, &cursor, false);
      CHECK(scene.waiting && cast.actors[2].motion.position.y == view.arrival.y);
      CHECK(cast.actors[2].motion.position.x == view.arrival.x);
      tick_group_descent(&scene, &cast, &cursor, true);
      CHECK(cursor.ended && !scene.active);
      for(unsigned j = 0; j < 5; j++) CHECK(!cast.actors[j].present);
    }
  }
  CHECK(cursor.ended && cards.count == 1 && cards.cards[0].type == 6);

  WorldPoint camera = {513,1024};
  begin_scatter(&scene, camera);
  unsigned sounds = 0;
  for(unsigned t = 0; t < 82; t++) {
    tick_scatter(&scene, &cast, &camera, t);
    if(scene.sound == 18) sounds++;
  }
  CHECK(sounds == 16 && camera.x == 513 && cast.actors[2].motion.position.x == 584);
  CHECK(cast.actors[5].motion.position.y == 1216);
  tick_scatter(&scene, &cast, &camera, 82);
  CHECK(!scene.active && !cast.actors[2].present && !cast.actors[5].present);
}

static void test_room_routes(void) {
  StoryAssets data;
  CHECK(load_story_assets(&data, rom, 0x100000));
  StoryProgram program = story_program(&data);
  uint8_t flags[STORY_BYTES] = {0};
  StoryCursor cursor;
  StoryCommand cue;
  for(unsigned right = 0; right < 2; right++) {
    DialogueState view = {.building=48};
    WorldPoint player = {127+right,78};
    flags[2] = 128;
    CHECK(begin_story(&cursor, &program, 77));
    CHECK(step_story(&cursor, &program, flags, &cue));
    CHECK(choose_story_room(&view, &cursor, &player, flags, cue));
    if(!right) {
      CHECK(cursor.ended && flags[18] == 48 && (flags[17]&1));
      CHECK(view.building == 127 && view.contactKind == 12);
    } else {
      CHECK(!cursor.ended && player.y == 80 && !flags[2]);
      CHECK(step_story(&cursor, &program, flags, &cue) && cue.op == STORY_IF_FLAG);
      CHECK(step_story(&cursor, &program, flags, &cue) && cue.op == STORY_DIALOGUE);
      CHECK(cue.value == 342);
    }
  }

  unsigned saved = cursor.next;
  CHECK(begin_side_event(&cursor, &program, 79));
  CHECK(step_story(&cursor, &program, flags, &cue) && cue.op == STORY_WALK);
  CHECK(step_story(&cursor, &program, flags, &cue) && cue.op == STORY_TRAVEL_MODE);
  CHECK(step_story(&cursor, &program, flags, &cue) && cue.op == STORY_KI_EXERCISE);
  CHECK(step_story(&cursor, &program, flags, &cue) && cue.op == STORY_END_SIDE_EVENT);
  CHECK(cursor.ended && cursor.event == 77 && cursor.next == saved);
  CHECK(!step_story(&cursor, &program, flags, &cue));
}

static void test_room_and_cast(void) {
  StoryAssets data;
  ActorAssets art;
  CHECK(load_story_assets(&data, rom, 0x100000));
  CHECK(load_actor_assets(&art));
  StoryProgram program = story_program(&data);
  uint8_t flags[STORY_BYTES] = {8};
  StoryCursor cursor;
  StoryCommand cue;
  DialogueState view = {0};
  for(unsigned event = 43; event <= 44; event++) {
    CHECK(begin_story(&cursor, &program, event));
    unsigned lines = 0;
    while(!cursor.ended) {
      CHECK(step_story(&cursor, &program, flags, &cue));
      if(cue.op == STORY_ENTER_BUILDING || cue.op == STORY_EXIT_BUILDING)
        CHECK(apply_story_view(&view, cue));
      if(cue.op == STORY_DIALOGUE) {
        CHECK(cue.value == 231);
        lines++;
      }
    }
    CHECK(view.indoors && view.building == 63);
    CHECK(lines == event-43 && view.contactKind == (event == 44 ? 3 : 0));
  }

  /* Two identical walkers straddle the six-slot animation boundary. */
  FieldObjects field = {0};
  StoryCast cast = {0};
  for(unsigned i = 5; i <= 6; i++)
    field.walkers[i] = (WorldObject){.occupied=true,.kind=32,.position={80+i*16,90}};
  CHECK(begin_story(&cursor, &program, 47));
  unsigned stages = 0;
  for(unsigned i = 0; !cursor.ended && i < 60; i++) {
    CHECK(step_story(&cursor, &program, flags, &cue));
    if(cue.op == STORY_BATTLE) {
      CHECK(cursor.group == 77 && cursor.variant == 4);
      CHECK(resolve_story_battle(&cursor, true));
    }
    if(cue.op != STORY_FREEZE_CAST && cue.op != STORY_CLEAR_FROZEN_CAST &&
       cue.op != STORY_RESUME_WALKERS) continue;
    CHECK(apply_cast_command(&cast, cue) && apply_story_actor(&field, cue, NULL));
    stages++;
    ActorFrame first = {0}, second = {0};
    CHECK(draw_field_objects(&first, &art, &field, (WorldView){0}, 0));
    CHECK(draw_field_objects(&second, &art, &field, (WorldView){0}, WALKER_PERIOD));
    CHECK(first.count == second.count);
    if(stages < 3) {
      CHECK(first.count >= 2 && cast.actors[0].present);
      CHECK((first.sprites[0].tile == second.sprites[0].tile) == (stages == 1));
      unsigned last = first.count-1;
      CHECK(first.sprites[last].tile != second.sprites[last].tile);
    } else CHECK(!first.count && !cast.actors[0].present);
  }
  CHECK(cursor.ended && stages == 3 && !cast.backgroundShade);
}

/* Run complete scripts with persistent state across visits. The timed
 * exercises below supply the battle outcome at the story boundary. */
static void test_story_conditions(void) {
  StoryAssets data;
  CHECK(load_story_assets(&data, rom, 0x100000));
  StoryProgram program = story_program(&data);
  StoryCursor cursor;
  StoryCommand cue;
  DialogueState state = {0};
  uint8_t flags[STORY_BYTES] = {0};
  const unsigned maps[] = {36,38,36,36,41,38};
  for(unsigned i = 0; i < sizeof maps/sizeof *maps; i++) {
    state.map = maps[i];
    CHECK(begin_story(&cursor, &program, state.map-2));
    while(!cursor.ended) {
      CHECK(step_story(&cursor, &program, flags, &cue));
      if(cue.op == STORY_RECORD_MAP) CHECK(apply_story_condition(&state, cue, flags));
    }
    CHECK(!!(flags[19]&64) == (i == 5));
    CHECK(!!(flags[0]&1) == (i == 5));
  }

  SupportInventory cards = {.cards={{17,128},{4,129},{16,130},{16,131}},.count=4};
  state.inventory = &cards;
  memset(flags, 0, sizeof flags);
  const unsigned messages[] = {284,358,359,360};
  unsigned message = 0;
  for(unsigned visit = 0; visit < 3; visit++) {
    CHECK(begin_story(&cursor, &program, 65));
    while(!cursor.ended) {
      CHECK(step_story(&cursor, &program, flags, &cue));
      if(cue.op == STORY_TRADE_PAIR) CHECK(apply_story_condition(&state, cue, flags));
      if(cue.op == STORY_DIALOGUE) CHECK(message < 4 && cue.value == messages[message++]);
    }
  }
  CHECK(message == 4 && cards.count == 2 && cards.cards[0].type == 4);
  CHECK(cards.cards[1].type == 16 && cards.cards[1].attributes == 131);

  for(unsigned path = 0; path < 2; path++) {
    memset(flags, 0, sizeof flags);
    state.trainingWins = 0;
    for(unsigned visit = 0; visit < 4; visit++) {
      CHECK(begin_story(&cursor, &program, path ? 76 : 67));
      unsigned battles = 0;
      while(!cursor.ended) {
        CHECK(step_story(&cursor, &program, flags, &cue));
        switch(cue.op) {
          case STORY_CHECK_TRAINING_HP:
            check_training_hp(&(Hero){.hp=90,.maxHp=100}, flags);
            break;
          case STORY_TIMED_TRAINING: {
            TimedTraining training;
            CHECK(prepare_timed_training(&training, &cursor, &state, path, cue));
            CHECK(training.roundLimit == (visit < 2 ? 10 : visit == 2 ? 6 : 3));
            break;
          }
          case STORY_TRAINING_BATTLE:
            CHECK(cursor.group == 26 && cursor.variant == 1);
            CHECK(resolve_story_battle(&cursor, visit != 0));
            battles++;
            break;
          case STORY_COUNT_WIN: CHECK(apply_story_condition(&state, cue, flags)); break;
          case STORY_SCENE: CHECK(false); break;
          default: break;
        }
      }
      CHECK(battles == 1 && state.trainingWins == visit && !!(flags[0]&1) == (visit == 3));
    }
  }
}

/* Check stage and dialogue selection independently of timing, presentation
 * and the mid-battle events which normally change flags during play. */
static void test_saiyan_branches(void) {
  StoryAssets data;
  CHECK(load_story_assets(&data, rom, 0x100000));
  StoryProgram program = story_program(&data);
  unsigned stages = 0;
  for(unsigned trial = 0; trial < 128; trial++) {
    uint8_t flags[STORY_BYTES] = {0};
    flags[0] = trial;
    StoryCursor story;
    CHECK(begin_story(&story, &program, 17));
    unsigned battles = 0;
    for(unsigned step = 0; step < 200 && !story.ended; step++) {
      StoryCommand cue;
      CHECK(step_story(&story, &program, flags, &cue));
      if(cue.op != STORY_BATTLE) continue;
      BattleIntro intro;
      CHECK(select_battle_intro(&intro, &story, NULL));
      CHECK(story.escape == ESCAPE_BLOCKED && story.suppressOpening);
      CHECK(story.battleStage < 12);
      stages |= 1u<<story.battleStage;
      if(!battles) CHECK(story.battleStage == 1 && story.group == 18 && intro.script == 0);
      if(story.battleStage == 10) CHECK(story.group == 21 && intro.script == NO_DIALOGUE);
      CHECK(resolve_story_battle(&story, true));
      battles++;
    }
    CHECK(story.ended && battles >= 4 && story.battleStage == 10 && (flags[1]&1));
  }
  CHECK(stages == ((1u<<1)|(1u<<2)|(1u<<3)|(1u<<4)|(1u<<5)|(1u<<8)|(1u<<10)));
}

static void test_scripted_flight(void) {
  StoryAssets story;
  CHECK(load_story_assets(&story, rom, 0x100000));
  StoryProgram program = story_program(&story);
  StoryCursor cursor;
  CHECK(begin_story(&cursor, &program, 53));
  FieldState field = {0};
  field.player.position = (WorldPoint){400,400};
  field.player.facing = FACE_DOWN;
  field.clock.pressure = 5;
  uint8_t flags[STORY_BYTES] = {0};
  unsigned frame = 0, flights = 0;
  for(unsigned step = 0; step < 10 && !cursor.ended; step++) {
    StoryCommand cue;
    CHECK(step_story(&cursor, &program, flags, &cue));
    switch(cue.op) {
      case STORY_TAKE_OFF: case STORY_LAND:
        CHECK(begin_story_flight(&field, cue));
        while(field.animating && frame < 256) tick_story_flight(&field, frame++&1);
        CHECK(!field.animating && field.player.flying == (flights == 0));
        flights++;
        break;
      case STORY_WALK: {
        CHECK(field.player.flying && cue.value == 12);
        StoryWalk walk = {.motion={.position=field.player.position,.facing=field.player.facing}};
        while(!walk.motion.done) CHECK(tick_story_walk(&walk, &story.paths[cue.value], NULL, NULL, frame++));
        field.player.position = walk.motion.position;
        field.player.facing = walk.motion.facing;
        field.animation.pose = walk.pose;
        break;
      }
      case STORY_SET_FLAG: case STORY_END: break;
      default: CHECK(false);
    }
  }
  CHECK(cursor.ended && flags[3] == 12 && flights == 2 && !field.player.flying);
  CHECK(field.player.position.x == 400 && field.player.position.y == 208);
  CHECK(field.player.facing == FACE_UP && field.clock.pressure == 1);
}

static void test_recruitment_events(void) {
  StoryAssets story;
  BattleAssets assets;
  CHECK(load_story_assets(&story, rom, 0x100000));
  CHECK(load_battle_assets(&assets, rom));
  StoryProgram program = story_program(&story);
  BattleRules rules = battle_rules(&assets);
  FieldParty party = {0};
  uint8_t count = 0, flags[STORY_BYTES] = {0};
  FieldObjects field;
  CHECK(load_field_objects(&field, 5, flags));
  SupportInventory cards = {0};
  DialogueState state = {.heroes=party.heroes,.inventory=&cards,.flags=flags,.map=5};
  static const unsigned events[] = {5,7,8};
  for(unsigned i = 0; i < 3; i++) {
    StoryCursor cursor;
    CHECK(begin_story(&cursor, &program, events[i]));
    CHECK(field.walkers[i].occupied && field.walkers[i].kind == 20+i);
    InteractionQuery player = {.position=field.walkers[i].position,.facing=FACE_DOWN};
    player.position.y -= 4;
    for(unsigned step = 0; step < 20 && !cursor.ended; step++) {
      StoryCommand cue;
      CHECK(step_story(&cursor, &program, flags, &cue));
      switch(cue.op) {
        case STORY_FACE_PLAYER: case STORY_REMOVE_ACTOR:
          CHECK(apply_story_actor(&field, cue, &player));
          break;
        case STORY_RECRUIT:
          CHECK(apply_story_party(&party, rules, cue, &count));
          break;
        case STORY_DIALOGUE: {
          DialogueCursor text = {.script=cue.value};
          state.offer = cursor.inserts[0];
          while(!text.ended) {
            DialogueCue line;
            ActionResult result;
            CHECK(advance_dialogue(&line, &result, &text, &state, rom));
            CHECK(result.effect == ACTION_CONTINUE || result.effect == ACTION_CLOSE);
          }
          break;
        }
        case STORY_KEEP_WINDOW: case STORY_SET_FLAG: case STORY_INSERT: case STORY_END: break;
        default: CHECK(false);
      }
    }
    CHECK(cursor.ended && !field.walkers[i].occupied && field.walkerFrames[i] == 2);
  }
  CHECK(count == 4 && flags[2] == 15 && !field.walkers[3].occupied && field.walkerFrames[3] == 2);
  static const unsigned paths[] = {3,5,4,6};
  for(unsigned i = 0; i < 4; i++)
    CHECK(party.heroes[i].path == paths[i] && party.heroes[i].level == 8);
  CHECK(load_field_objects(&field, 5, flags));
  for(unsigned i = 0; i < WALKER_SLOTS; i++)
    CHECK(!field.walkers[i].occupied || field.walkers[i].id < 50 || field.walkers[i].id > 53);
}

/* Mr. Popo's rescue. Check the locked Run command and the victory reward. */
static void test_rescue_event(void) {
  StoryAssets story;
  BattleAssets assets;
  CHECK(load_story_assets(&story, rom, 0x100000));
  CHECK(load_battle_assets(&assets, rom));
  StoryProgram program = story_program(&story);
  for(unsigned victory = 0; victory < 2; victory++) {
    FieldParty party;
    starting_party(&party, &assets);
    if(victory) {
      for(unsigned i = 0; i < 2; i++)
        CHECK(create_hero(&party.heroes[i], assets.growth, &assets.catalog, i ? 2 : 0, 5));
    }
    StoryCursor cursor;
    CHECK(begin_story(&cursor, &program, 0));
    SupportInventory cards = {0};
    uint8_t flags[STORY_BYTES] = {0};
    DialogueState state = {.heroes=party.heroes,.inventory=&cards,.flags=flags};
    unsigned dialogs = 0, battles = 0, waits = 0;
    for(unsigned step = 0; step < 20 && !cursor.ended; step++) {
      StoryCommand command;
      CHECK(step_story(&cursor, &program, flags, &command));
      switch(command.op) {
        case STORY_DIALOGUE: {
          CHECK(command.value == 24+dialogs);
          DialogueCursor text = {.script=command.value};
          state.offer = cursor.inserts[0];
          unsigned messages = 0;
          while(!text.ended) {
            DialogueCue cue;
            ActionResult result;
            CHECK(advance_dialogue(&cue, &result, &text, &state, rom));
            CHECK(result.effect == ACTION_CONTINUE || result.effect == ACTION_CLOSE);
            if(cue.kind == DIALOGUE_TEXT) messages++;
          }
          CHECK(messages == (dialogs ? 3u : 1u));
          dialogs++;
          break;
        }
        case STORY_WALK: {
          StoryWalk walk = {.motion={.position={100,100}}};
          CHECK(command.value == 14);
          for(unsigned frame = 0; !walk.motion.done; frame++)
            CHECK(tick_story_walk(&walk, &story.paths[command.value], NULL, NULL, frame));
          CHECK(walk.motion.position.x == 100 && walk.motion.position.y == 115);
          break;
        }
        case STORY_BATTLE: {
          CHECK(flags[0] == 8 && command.value == 8 && !command.detail);
          Encounter battle = {0};
          RandomStreams rng = {0x5869,0x7fcd};
          CHECK(begin_story_encounter(&battle, battle_rules(&assets), &party, assets.groups,
                                      REV1_GROUPS, &cursor, true, &rng));
          CHECK(battle.enemies.count == 4 && battle.phase == ENTER_COMMANDS);
          CHECK(battle.storyEscape == ESCAPE_BLOCKED && battle.opening != POWER_OPENING);
          if(!victory) {
            RandomStreams before = rng;
            CHECK(battle_escape(&battle, ESCAPE_NORMAL, &rng) == ESCAPE_FAILED);
            CHECK(battle.phase == ENTER_COMMANDS && cursor.awaitingBattle);
            for(unsigned i = 0; i < HAND_SIZE; i++) {
              BattleCard old = party.hand.cards[i], now = battle.hand.cards[i];
              CHECK(now.attack == old.attack - (old.attack > 1));
              CHECK(now.defense == old.defense - (old.defense > 1));
            }
            CHECK(before.first == rng.first && before.second == rng.second);
            /* Inject the non-win result separately to test the script's fallback. */
            CHECK(resolve_story_battle(&cursor, false));
          } else {
            play_auto_rounds(&battle, &assets.deck, &rng);
            CHECK(battle.phase == VICTORY && resolve_story_battle(&cursor, true));
            CHECK(return_to_field(&battle, &party, &assets.deck, &rng, 0));
          }
          battles++;
          break;
        }
        case STORY_DELAY: waits += command.value; break;
        case STORY_FIXED_BATTLE: CHECK(cursor.escape == ESCAPE_BLOCKED && cursor.suppressOpening); break;
        case STORY_ACTOR_ART: {
          CHECK(command.value == 7 && command.detail == FADE_OUT);
          StoryArt art;
          uint8_t tiles[512], output[512];
          CHECK(load_story_art(&art, command, tiles, sizeof tiles));
          CHECK(art.destination == 0x3400 && art.length == sizeof tiles);
          while(art.frame < STORY_FADE_FRAMES)
            CHECK(tick_story_art(&art, &story.fade, output, sizeof output));
          break;
        }
        case STORY_TRAVEL_MODE: CHECK(command.value == 16); break;
        case STORY_INSERT: CHECK(cursor.inserts[0] == 0x501a); break;
        case STORY_SET_FLAG: case STORY_CLEAR_FLAG: case STORY_CLEAR_WINDOW: case STORY_END: break;
        default: CHECK(false);
      }
    }
    CHECK(cursor.ended && dialogs == 1+victory && battles == 1 && waits == 32);
    CHECK(cards.count == victory && flags[0] == (victory ? 8 : 0));
    if(victory) CHECK(cards.cards[0].type == 26);
  }
}

/* Drive the cursor across each script with both prompt preferences.
 * This checks control flow in isolation, independently of story reachability. */
static void test_script_paths(void) {
  for(unsigned script = 0; script < FIELD_SCRIPTS; script++) {
    for(unsigned second = 0; second < 2; second++) {
      FieldParty field = {0};
      field.heroes[0] = (Hero){.active=true,.hp=50,.maxHp=80,.path=0};
      uint32_t power[GROWTH_PATHS] = {416};
      uint8_t flags[STORY_BYTES] = {0};
      SupportInventory cards = {.cards={{4,128},{20,128}},.count=2}, backup = {0};
      WorldObject object = {.occupied=true};
      DialogueState state = {.fieldParty=&field,.heroes=field.heroes,.flags=flags,
        .basePowers=power,.rescueFlags=flags+4,.rescueCards=&backup,.inventory=&cards,
        .searched=&object,.offer=0x4019,.stake=10,.balance=second ? 10 : 30,
        .trainingMatch=1,.sessionsLeft=2,.map=8,.opening=second ? RARE_OPENING : POWER_OPENING};
      DialogueCursor cursor = {.script=script};
      ActionResult result = {0};
      for(unsigned step = 0; !cursor.ended && step < 64; step++) {
        DialogueCue cue;
        CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom));
        if(result.effect == ACTION_CHOICE) {
          unsigned buttons = (1u<<PAD_A) | (second ? 1u<<PAD_DOWN : 0);
          result = answer_dialogue(&cursor, &state, buttons);
        }
        CHECK(result.effect != ACTION_UNHANDLED && result.effect != ACTION_INVALID);
      }
      CHECK(cursor.ended);
      if(script == 0) CHECK(cursor.script == (second ? 12u : 11u));
      if(script == 11 || (!script && !second)) {
        CHECK(result.effect == ACTION_ENEMY_FLED && field.heroes[0].power == 416);
      }
      if(script == 78) CHECK(cards.count == 1 && field.saved[0].hp == 50);
      if(script == 194) CHECK(second ? flags[4] == 1 : backup.count == 2);
      if(script == 212) CHECK(result.effect == (second ? ACTION_CANCEL_EVENT : ACTION_RESUME_EVENT));
      if(script == 276) CHECK(state.scene == 89 && result.effect == ACTION_TRANSFORM);
      if(script == 290) CHECK(field.heroes[0].type == 0x39);
    }
  }
}

static void test_dialogue_playback(void) {
  /* Scan the action vocabulary independently of branches and stops.
   * Supply valid inputs for each request in isolation. */
  unsigned handled = 0, requests = 0;
  for(unsigned script = 0; script < FIELD_SCRIPTS; script++) {
    DialogueCursor scan = {.script=script};
    while(!scan.ended) {
      DialogueCue cue;
      CHECK(next_dialogue_cue(&cue, &scan, rom));
      if(cue.kind != DIALOGUE_ACTION) continue;
      SupportInventory inventory = {.cards={{9,0x88}}, .count=1};
      Hero party[ALLY_SLOTS] = {0};
      uint8_t flags[4] = {0};
      DialogueState state = {.inventory=&inventory, .heroes=party, .flags=flags, .offer=0x4019,
                             .fieldParty=&(FieldParty){0}, .basePowers=(uint32_t[GROWTH_PATHS]){0},
                             .searched=&(WorldObject){.occupied=true}};
      ActionResult result = apply_dialogue_action(&state, script, cue.value, support_attributes);
      CHECK(result.effect != ACTION_INVALID);
      requests++;
      if(result.effect != ACTION_UNHANDLED) handled++;
    }
  }
  CHECK(requests == 103 && handled == 103);

  const uint8_t *attributes = support_attributes;
  for(unsigned trade = 0; trade < 2; trade++) {
    SupportInventory inventory = {0};
    unsigned old = trade ? 32 : 9, offered = trade ? 9 : 32;
    for(unsigned i = 0; i < SUPPORT_CAPACITY; i++)
      CHECK(give_support_card(&inventory, attributes, i == 4 ? old : i%4, 0) == SUPPORT_ADDED);
    DialogueState state = {.inventory=&inventory, .offer=0x4000+offered};
    DialogueCursor cursor = {.script=trade ? 180 : 39};
    DialogueCue cue;
    ActionResult result;
    CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom));
    CHECK(cue.kind == DIALOGUE_TEXT && cursor.bank == 2 && inventory.count == SUPPORT_CAPACITY);
    CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom));
    CHECK(cue.kind == DIALOGUE_TEXT && cursor.bank == 3 && inventory.count == SUPPORT_CAPACITY-1);
    CHECK(inventory.cards[4].type == 1);
    CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom));
    CHECK(result.effect == ACTION_CLOSE && cursor.ended && inventory.count == SUPPORT_CAPACITY);
    CHECK(inventory.cards[SUPPORT_CAPACITY-1].type == offered);

    cursor = (DialogueCursor){.script=19};
    state.offer = 0x4019;
    for(unsigned i = 0; i < 4; i++) {
      CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom));
      CHECK(cue.kind == DIALOGUE_TEXT);
    }
    unsigned position = cursor.position;
    CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom));
    CHECK(result.effect == ACTION_REPLACE_CARD && cursor.position == position && !cursor.ended);
    CHECK(!discard_support_card(&inventory, SUPPORT_CAPACITY));
    CHECK(discard_support_card(&inventory, 0));
    CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom));
    CHECK(result.effect == ACTION_CLOSE && cursor.ended && inventory.count == SUPPORT_CAPACITY);
    CHECK(inventory.cards[0].type == 1 && inventory.cards[SUPPORT_CAPACITY-1].type == 25);
    CHECK(!advance_dialogue(&cue, &result, &cursor, &state, rom));
  }
  Hero heroes[ALLY_SLOTS] = {{.active=true, .hp=1, .maxHp=500, .maxKi=30}};
  DialogueState state = {.heroes=heroes};
  DialogueCursor cursor = {.script=28};
  DialogueCue cue;
  ActionResult result;
  CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom) && cue.value == 84);
  CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom));
  CHECK(result.effect == ACTION_HEAL_FADE && heroes[0].hp == 500 && heroes[0].ki == 30);
  CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom) && cue.value == 85);
  CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom) && cursor.ended);
  cursor = (DialogueCursor){.script=108};
  CHECK(advance_dialogue(&cue, &result, &cursor, &state, rom) && cursor.ended);
  CHECK(result.effect == ACTION_EVENT && result.event == 6);
}

static void test_map_changes(void) {
  static TerrainAssets assets;
  FieldState field;
  Arrival arrival;
  MapExits gates;
  CHECK(story_arrival(&arrival, 0));
  CHECK(load_arrival(&assets, &field, &gates, arrival, 0));
  CHECK(gates.count == 2 && field.player.position.x == 2160);
  const MapExit *exitPoint = find_exit((WorldPoint){856,864}, gates.entries, gates.count);
  CHECK(exitPoint);
  Travel travel = {0};
  take_exit(&travel, exitPoint, 0);
  arrival = (Arrival){travel.map, travel.arrival, FACE_DOWN};
  CHECK(load_arrival(&assets, &field, &gates, arrival, 0));
  CHECK(travel.map == 2 && field.player.position.x == 1152 && field.player.position.y == 1240);
  CHECK(field.camera.position.x == 1024 && field.camera.position.y == 1024);
  exitPoint = find_exit((WorldPoint){1152,1257}, gates.entries, gates.count);
  CHECK(exitPoint);
  take_exit(&travel, exitPoint, 0);
  arrival = (Arrival){travel.map, travel.arrival, FACE_DOWN};
  CHECK(load_arrival(&assets, &field, &gates, arrival, 0));
  CHECK(!travel.map && field.player.position.x == 856 && field.player.position.y == 880);

  CHECK(building_arrival(&arrival, 0, FACE_UP, false));
  CHECK(load_arrival(&assets, &field, &gates, arrival, 0));
  CHECK(!gates.count && assets.map.indoors && field.player.facing == FACE_UP);
  CHECK(field.player.position.x == 128 && field.player.position.y == 168);
  CHECK(building_return(&arrival, 0));
  CHECK(load_arrival(&assets, &field, &gates, arrival, 0));
  CHECK(!assets.map.indoors && gates.count == 2 && field.player.position.x == 2188);
  CHECK(field.player.position.y == 2692 && field.camera.position.y == 2560);

  unsigned transitions = 0;
  for(unsigned map = 0; map < MAP_COUNT; map++) {
    MapExits source;
    CHECK(load_exits(&source, map));
    for(unsigned i = 0; i < source.count; i++) {
      for(unsigned flags = 0; flags < 256; flags += 32) {
        travel = (Travel){.map=map};
        take_exit(&travel, &source.entries[i], flags);
        arrival = (Arrival){travel.map, travel.arrival, FACE_DOWN};
        CHECK(load_arrival(&assets, &field, &gates, arrival, flags));
        CHECK(field.player.position.x == travel.arrival.x && field.player.position.y == travel.arrival.y);
        transitions++;
      }
    }
  }
  CHECK(transitions == 576);
}

int main(int argc, char **argv) {
  size_t size;
  CHECK(argc == 8);
  rom = dbz_read_rom(argv[1], &size);
  CHECK(rom && size == 0x100000);
  static TerrainAssets assets;
  static TerrainArt art;
  CHECK(load_overworld(&assets, &art));
  test_flight_path(&assets.map, argv[2], RETREAT_ROUTE);
  test_flight_path(&assets.map, argv[3], BASIC_ROUTE);
  test_flight_path(&assets.map, argv[4], TECHNIQUE_ROUTE);
  test_flight_path(&assets.map, argv[5], FOLLOW_UP_ROUTE);
  test_flight_path(&assets.map, argv[6], DISABLE_ROUTE);
  test_flight_path(&assets.map, argv[7], ESCAPE_ROUTE);
  test_story_rosters();
  test_map_changes();
  test_cave_player();
  test_field_player();
  test_field_training();
  test_field_shop();
  test_field_recovery();
  test_field_battles();
  test_hand_items();
  test_battle_items();
  test_first_house();
  test_dialogue_playback();
  test_script_paths();
  test_rescue_event();
  test_recruitment_events();
  test_scripted_flight();
  test_gravity_route();
  test_training_scene();
  test_party_training();
  test_reserve_training();
  test_story_conditions();
  test_burst_event();
  test_side_battle();
  test_opening_rejoin();
  test_chase();
  test_story_approach();
  test_group_movement();
  test_room_routes();
  test_room_and_cast();
  test_temporary_party();
  test_offer_route();
  test_guest_event();
  test_field_casualties();
  test_battle_handoffs();
  test_rematch();
  test_saiyan_branches();
  test_scene_battle();
  test_dialogue_choices();
  test_search_rewards();
  test_card_shop();
  test_ki_route();
  test_training_opponents();
  test_battle_training();
  test_late_group_selection();
  test_enemy_effects();
  test_disable_first_enemy();
  test_charged_rounds(1, 69);
  test_charged_rounds(1, 70);
  test_charged_rounds(5, 210);
  free(rom);
}
