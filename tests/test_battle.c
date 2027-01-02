#include "engine/sprites.h"
#include "engine/landing.h"
#include "engine/battle_screen.h"
#include "engine/profiles.h"
#include "engine/tactics.h"
#include "engine/growth.h"
#include "engine/combat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(expr) do { if(!(expr)) { fprintf(stderr, "line %d: %s\n", __LINE__, #expr); exit(1); } } while(0)

static void test_attack_panels(void) {
  static uint8_t screen[240][256][3];
  TextFont font;
  CHECK(load_text_font(&font));
  /* Printing and acceleration use the original fighters' names.
   * The result must keep the borrowed bodies' portraits. */
  static uint8_t ordinary[240][256][3], swapped[240][256][3];
  AttackPanel base = {.line=58,.actor=F_GINYU,.target=F_PICCOLO};
  AttackPanel change = {.line=58,.actor=F_PICCOLO,.target=F_GINYU,
                        .names={true,F_GINYU,F_PICCOLO}};
  CHECK(attack_intro_duration(base) == attack_intro_duration(change));
  CHECK(accelerate_attack_panel(&base,55) && accelerate_attack_panel(&change,55));
  CHECK(attack_intro_duration(base) == attack_intro_duration(change));
  CHECK(draw_attack_panel(ordinary,&font,base,180,false));
  CHECK(draw_attack_panel(swapped,&font,change,180,false));
  for(unsigned y = 168; y < 240; y++)
    CHECK(!memcmp(&ordinary[y][48],&swapped[y][48],160*3));
  CHECK(memcmp(ordinary,swapped,sizeof ordinary));
  for(unsigned actor = 0; actor < REV1_ENEMIES; actor++)
    for(unsigned move = 1; move < TECHNIQUE_LINES; move++)
      CHECK(draw_attack_panel(screen,&font,(AttackPanel){technique_lines[move],actor,F_PICCOLO,20,actor == F_GOKU,0,{0}},100,false));
  CHECK(draw_attack_panel(screen,&font,(AttackPanel){GATHER,F_GOKU58,F_RADITZ,0,true,0,{0}},100,false));
}

static void test_enemy_drawing(void) {
  EnemyShape shape = {.width=3, .height=2, .tiles={1,EMPTY_TILE,2,EMPTY_TILE,3,4}};
  EnemySprite sprite;
  CHECK(compose_enemy(&shape, &sprite));
  CHECK(sprite.count == 4);
  CHECK(sprite.pieces[0].x == -8 && sprite.pieces[0].y == -8);
  CHECK(sprite.pieces[1].x == 8 && sprite.pieces[1].tile == 2);
  CHECK(sprite.pieces[2].x == 0 && sprite.pieces[2].y == 0);
  EnemyBackdrop map = {0};
  map.tiles[30][30] = 123;
  EnemyPosition corner = {29,30};
  CHECK(paint_enemy(&map, &shape, corner, 3));
  CHECK(map.tiles[30][29] == 0x2841 && map.tiles[30][30] == 123);
  CHECK(map.tiles[31][31] == 0x2844);
  CHECK(paint_enemy(&map, &shape, corner, 4));
  CHECK(map.tiles[31][31] == 0x2c84);
  CHECK(!paint_enemy(&map, &shape, (EnemyPosition){30,30}, 3));
  CHECK(!paint_enemy(&map, &shape, corner, 2));
  CHECK(!compose_enemy(&(EnemyShape){0}, &sprite));
  CHECK(!compose_enemy(&(EnemyShape){.width=9, .height=9}, &sprite));
}

static void test_battle_screen(void) {
  BattleImage image;
  TextFont font;
  CHECK(load_text_font(&font) && load_battle_sky(&image));
  for(unsigned attack = 1; attack <= 8; attack++)
    for(unsigned defense = 1; defense <= 8; defense++)
      for(unsigned suit = 0; suit < 8; suit++) {
        BattleCard card = {attack, defense, suit};
        CHECK(draw_battle_card(&image, &font, card, 224, 176, 0));
        CHECK(!draw_battle_card(&image, &font, card, 225, 176, 0));
      }
  CHECK(!draw_battle_card(&image, &font, (BattleCard){1,1,8}, 0, 0, 0));
}

static void test_sprites(void) {
  unsigned count = 0;
  for(unsigned i = 0; i < REV1_ENEMIES; i++) {
    EnemyType fighter;
    EnemyArt art;
    CHECK(standard_fighter(&fighter, i));
    bool loaded = load_enemy_art(&art, i);
    CHECK(loaded == (fighter.shape.width && i != F_YAJIROBE));
    if(!loaded) continue;
    count++;
    EnemySprite sprite;
    CHECK(compose_enemy(&fighter.shape, &sprite));
    /* Five special forms use tiles from outside the standing sequence.
     * Preserve their actual tile numbers so we can detect a missing bank. */
    if(i == F_GOHAN16 || i == F_VEGETA17 || i == F_GOHAN76 || i == F_GOHAN77 || i == F_VEGETA79) {
      CHECK(sprite.count == 16 && art.count < 32);
      for(unsigned j = 0; j < 16; j++)
        CHECK(sprite.pieces[j].tile == 32 + (j/4%2)*16 + (j/8)*4 + j%4);
    } else {
      for(unsigned j = 0; j < sprite.count; j++) CHECK(sprite.pieces[j].tile < art.count);
    }
  }
  CHECK(count == 91);
  SpriteTile tiles[MAX_BLOCK_TILES];
  CHECK(!read_sprite_block(TILE_BLOCK_COUNT, tiles, MAX_BLOCK_TILES));
  CHECK(!read_sprite_block(TILES_GOKU_1, tiles, 2));
  CHECK(read_sprite_block(TILES_GOKU_1, tiles, 3) == 3);
}

static void test_fighter_poses(void) {
  SpriteTile tiles[MAX_POSE_TILES];
  unsigned slots = 0, largest = 0, layouts = 0, partial = 0;
  bool seen[DRAWING_COUNT] = {false};
  for(unsigned sheet = 0; sheet < SHEET_COUNT; sheet++) {
    if(sheet != base_fighter_sheet(sheet)) continue;
    PoseBank bank = {0};
    unsigned previous = 0;
    for(unsigned slot = 0; slot < SHEET_SLOTS; slot++) {
      unsigned count = read_fighter_pose(sheet,slot,tiles,MAX_POSE_TILES);
      if(count > bank.loaded) {
        CHECK(upload_pose(&bank,sheet,slot));
        previous = slot;
      }
    }
    const PoseBank initial = bank;
    for(unsigned slot = 0; slot < SHEET_SLOTS; slot++) {
      unsigned drawing = fighter_sheets[sheet][slot];
      unsigned size = read_fighter_pose(sheet,slot,tiles,MAX_POSE_TILES);
      const PoseLayout *layout = fighter_pose_layout(sheet,slot);
      if(layout) {
        CHECK(drawing && layout->count && layout->count <= MAX_POSE_PLACEMENTS);
        layouts++;
        if(!pose_fits(layout,size)) {
          partial++;
          bank = (PoseBank){0};
          CHECK(upload_pose(&bank,sheet,previous));
          CHECK(upload_pose(&bank,sheet,slot));
          CHECK(pose_fits(layout,bank.loaded));
          CHECK(!memcmp(bank.tiles,tiles,size*sizeof(SpriteTile)));
          CHECK(!memcmp(bank.tiles+size,initial.tiles+size,(initial.loaded-size)*sizeof(SpriteTile)));
        }
      }
      if(!drawing) {
        CHECK(!size);
        continue;
      }
      CHECK(drawing < DRAWING_COUNT && size && size <= MAX_POSE_TILES);
      CHECK(!read_fighter_pose(sheet,slot,tiles,size-1));
      seen[drawing] = true;
      slots++;
      if(size > largest) largest = size;
    }
  }
  CHECK(slots == 847 && largest == 69 && layouts == 842 && partial == 54);
  const PoseLayout *armor = fighter_pose_layout(SHEET_FRIEZA1,28);
  unsigned supplied = read_fighter_pose(SHEET_FRIEZA1,28,tiles,MAX_POSE_TILES);
  CHECK(supplied == 69 && armor && armor->count == 20);
  CHECK(pose_fits(armor,supplied) && !pose_fits(armor,19));
  /* The seven fragments follow the body, repeated in the upload. */
  for(unsigned i = 27; i < supplied; i++)
    CHECK(!memcmp(tiles[i],tiles[i-7],sizeof tiles[i]));
  const PoseLayout *face = fighter_pose_layout(SHEET_GOKU,37);
  CHECK(pose_fits(face,44) && !pose_fits(face,43));
  CHECK(face->count == 43 && pose_tile(face,10) == 10 && pose_tile(face,11) == 12);
  face = fighter_pose_layout(SHEET_FRIEZA3,27);
  CHECK(pose_fits(face,37) && !pose_fits(face,36));
  CHECK(face->count == 78 && pose_piece(face,38).flips == 0);
  CHECK(pose_piece(face,39).flips == POSE_FLIP_X);
  CHECK(pose_tile(face,0) == 4 && pose_tile(face,38) == 36);
  CHECK(pose_tile(face,39) == 34 && pose_tile(face,44) == 0);
  const PoseLayout *orb = fighter_pose_layout(SHEET_FRIEZA4,30);
  CHECK(pose_fits(orb,1) && orb->count == 4);
  for(unsigned i = 0; i < 4; i++) {
    PosePiece piece = pose_piece(orb,i);
    CHECK(piece.tile == 0 && piece.flips == i);
  }
  for(unsigned slot = 0; slot < 4; slot++) {
    const PoseLayout *parts = fighter_pose_layout(SHEET_BUBBLES,slot);
    CHECK(pose_fits(parts,16));
    CHECK(pose_piece(parts,parts->count-3).flips == (slot ? POSE_FLIP_X : 0));
    CHECK(!pose_piece(parts,parts->count-2).flips);
  }
  CHECK(!fighter_pose_layout(SHEET_COUNT,0));
  CHECK(!fighter_pose_layout(SHEET_NAIL,28));
  CHECK(fighter_pose_layout(SHEET_NAIL,3) == fighter_pose_layout(SHEET_PICCOLO,3));
  for(unsigned i = 1; i < DRAWING_COUNT; i++) CHECK(seen[i]);
  CHECK(!read_fighter_pose(SHEET_COUNT,0,tiles,MAX_POSE_TILES));
  CHECK(!read_fighter_pose(SHEET_GOKU,SHEET_SLOTS,tiles,MAX_POSE_TILES));
  CHECK(!read_fighter_pose(SHEET_GOKU,0,NULL,MAX_POSE_TILES));
}

static void test_profiles(void) {
  EnemyType fighter;
  CHECK(!standard_fighter(&fighter, REV1_ENEMIES));
  for(unsigned i = 0; i < REV1_ENEMIES; i++) {
    CHECK(standard_fighter(&fighter, i));
    CHECK(fighter.identity < REV1_ENEMIES);
    CHECK(fighter.cards.rule <= OWN_OR_FIVE);
    CHECK(fighter.targeting[0] <= TARGET_STRONGER && fighter.targeting[1] <= TARGET_STRONGER);
  }
  CHECK(standard_fighter(&fighter, F_GOKU));
  CHECK(fighter.targeting[0] == TARGET_STRONGEST && fighter.targeting[1] == TARGET_RANDOM);
  CHECK(fighter.cards.attack[2] == 1 && fighter.cards.attack[3] == 2);
  CHECK(standard_fighter(&fighter, F_GOHAN16));
  CHECK(fighter.identity == F_GOHAN && fighter.noSchoolBonus);
  CHECK(standard_fighter(&fighter, F_UNKNOWN82) && fighter.identity == F_RADITZ);
  uint32_t power;
  CHECK(boosted_power(&standard_boosts, 11, 1, 100, &power) && power == 150);
  CHECK(boosted_power(&standard_boosts, 48, 8, 100, &power) && power == 1100);
  CHECK(training_group(&training_opponents, 8, (RandomStreams){7,0}) == 25);
  CHECK(training_group(&training_opponents, 255, (RandomStreams){7,0}) == 69);
}

static void test_roster(void) {
  CHECK(fighter_stats[F_RADITZ].power == 1500 && fighter_stats[F_RADITZ].experience == 250);
  CHECK(fighter_stats[F_FRIEZA4].hp == 2000 && fighter_stats[F_FRIEZA4].power == 3000000);
  CHECK(standard_groups[1].type[0] == EMPTY_ENEMY && standard_groups[1].type[1] == F_KAIWAREMAN);
  for(unsigned i = 0; i < REV1_GROUPS; i++)
    for(unsigned j = 0; j < ENEMY_SLOTS; j++) {
      unsigned id = standard_groups[i].type[j];
      CHECK(id == EMPTY_ENEMY || id < REV1_ENEMIES);
    }
  MoveList moves;
  CHECK(!standard_moves(&moves, REV1_ENEMIES));
  for(unsigned i = 0; i < REV1_ENEMIES; i++) CHECK(standard_moves(&moves, i));
  CHECK(fighter_techniques(F_PICCOLO61) == fighter_techniques(F_GOKU60));
  CHECK(standard_moves(&moves, F_GOKU) && moves.count == 6);
  CHECK(moves.entries[3].id == 255 && moves.entries[3].kiCost == 22);
  CHECK(moves.entries[5].strength == 24 && moves.entries[5].kiCost == 8);
}

static void test_standard_growth(void) {
  EnemyType types[0x62] = {0};
  EnemyCatalog catalog = {.types=types, .typeCount=0x62};
  Hero hero;
  CHECK(create_hero(&hero, standard_growth, &catalog, PATH_GOKU, 1));
  CHECK(award_experience(&hero, standard_growth, 69) == NO_LEVEL_CHANGE);
  CHECK(award_experience(&hero, standard_growth, 1) == LEVEL_UP);
  CHECK(hero.level == 2 && hero.power == 500 && hero.hp == 88 && hero.ki == 16);
  CHECK(create_hero(&hero, standard_growth, &catalog, PATH_VEGETA, 1));
  CHECK(hero.level == 17 && hero.power == 24000 && hero.experience == 21592);
  CHECK(!hero_level(standard_growth, PATH_VEGETA, 48));
  CHECK(!hero_level(standard_growth, PATH_GOKU, 48));
  CHECK(create_hero(&hero, standard_growth, &catalog, PATH_PICCOLO, 47));
  CHECK(award_experience(&hero, standard_growth, 5100000) == NO_LEVEL_CHANGE);
  CHECK(hero.level == 47);
  hero.level = 48;
  CHECK(refresh_hero_rating(&hero, standard_growth) && hero.rating == 10);
  CHECK(hero_level(standard_growth, PATH_NAIL, 1) == hero_level(standard_growth, PATH_GOKU, 1));
  CHECK(!hero_level(standard_growth, PATH_DENDE, 4));
  CHECK(!create_hero(&hero, standard_growth, &catalog, PATH_GUEST, 1));
}

static void test_progression(void) {
  EnemyType types[] = {{.experience=50}, {.experience=75}};
  EnemyCatalog catalog = {.types=types, .typeCount=2};
  EnemyParty party = {0};
  party.slots[1] = (Enemy){.present=true, .type=0};
  party.slots[4] = (Enemy){.present=true, .type=1};
  BattleRewards rewards;
  begin_rewards(&rewards, &party);
  /* Later changes to the live enemies do not replace the battle roster. */
  party.slots[1].type = 1;
  CHECK(!count_defeat(&rewards, &catalog, 0));
  CHECK(!count_defeat(&rewards, &catalog, ENEMY_SLOTS));
  CHECK(count_defeat(&rewards, &catalog, 1) && rewards.experience == 50);
  CHECK(count_defeat(&rewards, &catalog, 4) && rewards.experience == 125);

  GrowthPath paths[GROWTH_PATHS] = {{.maximum=3, .levels={
    {0}, {.experience=70, .powerGain=84, .maxHp=88, .kiGain=4, .rating=1},
    {.experience=310, .powerGain=98, .maxHp=97, .kiGain=4, .rating=2}
  }}};
  Hero hero = {.active=true, .level=1, .power=416, .hp=1, .maxHp=80, .maxKi=12};
  CHECK(award_experience(&hero, paths, 69) == NO_LEVEL_CHANGE && hero.hp == 1);
  CHECK(award_experience(&hero, paths, 241) == LEVEL_UP);
  CHECK(hero.experience == 310 && hero.level == 3 && hero.power == 598);
  CHECK(hero.hp == 97 && hero.maxHp == 97 && hero.ki == 20 && hero.maxKi == 20);
  CHECK(hero.rating == 2);
  CHECK(award_experience(&hero, paths, rewards.experience) == NO_LEVEL_CHANGE);
  CHECK(hero.experience == 435 && hero.level == 3);
  hero.active = false;
  CHECK(award_experience(&hero, paths, 1) == NO_LEVEL_CHANGE && hero.experience == 435);
  hero.active = true;
  hero.path = GROWTH_PATHS;
  CHECK(award_experience(&hero, paths, 1) == INVALID_GROWTH && hero.experience == 435);
}

static void test_player_hand(void) {
  PlayerDeck deck;
  for(unsigned i = 0; i < CARD_WEIGHTS; i++) deck.ranks[i] = i;
  RandomStreams rng = {0};
  PlayerHand hand = {0};
  BattleCard card;
  CHECK(!play_card(&hand, 0, &card));
  refill_hand(&hand, &deck, &rng, 0);
  CHECK(hand.count == 5 && rng.first == 0x7f27 && rng.second == 0x33dd);
  CHECK(!play_card(&hand, 5, &card));
  CHECK(play_card(&hand, 0, &card));
  CHECK(card.attack == 17 && card.defense == 17 && card.suit == 1);
  CHECK(hand.count == 4 && hand.cards[0].suit == 3);
  refill_hand(&hand, &deck, &rng, 0);
  CHECK(hand.count == 5 && hand.cards[0].suit == 3);
}

static void test_accuracy(void) {
  Accuracy a = {
    .attacker={.power=500, .card.attack=5, .schoolBonusAllowed=true},
    .target={.power=501, .card.attack=5, .schoolBonusAllowed=true},
    .attackNumber=1, .parameter=10, .targetRating=6
  };
  CHECK(hit_score(&a, 4) == 2 && hit_score(&a, 5) == 0);
  a.target.card.attack = 6;
  CHECK(hit_score(&a, 0) == 0);
  a.attackNumber++;
  CHECK(hit_score(&a, 0) == 2);
  a.parameter = 255;
  CHECK(hit_score(&a, 15) == 3);
  a.forced = true;
  CHECK(hit_score(&a, 15) == 1);
  a.forced = false;
  Exchange e = {.attack=a, .score=2, .grade=1};
  CHECK(can_counter(&e, 0) && !can_counter(&e, 1));
  e.attack.attacker.power++;
  CHECK(can_counter(&e, 1) && !can_counter(&e, 2));
  e.grade = 2;
  CHECK(!can_counter(&e, 0));
  e.retryOnMiss = true;
  CHECK(!check_follow_up(&e, 0).score);
  e.score = 0;
  FollowUp retry = check_follow_up(&e, 0);
  CHECK(retry.score == 2 && !retry.extraAttack);
  e.retryOnMiss = false;
  e.attack.targetDisabled = true;
  CHECK(!can_counter(&e, 0) && hit_score(&e.attack, 0) == 1);
  CHECK(check_follow_up(&e, 4).extraAttack && !check_follow_up(&e, 5).extraAttack);
}

static void test_combat(void) {
  /* The two strikes from victory.inputs, starting at 45 HP. */
  AttackSequence sequence = {0};
  Strike strike = {
    .attacker={.power=416, .card={5,5,1}, .school=1, .strength=4, .schoolBonusAllowed=true},
    .target={.power=338, .card={1,2,4}, .school=3, .defense=20,
             .schoolBonusAllowed=true, .maxHp=45},
    .attackNumber=record_target(&sequence, false, 0)
  };
  DamageRoll roll = calculate_damage(&strike);
  CHECK(roll.damage == 37 && roll.grade == 4);
  CHECK(classify_impact(0, roll) == ATTACK_MISSED);
  CHECK(classify_impact(3, roll) == DEAL_DAMAGE);
  AttackSequence extra = sequence;
  CHECK(follow_up_damage(&extra, strike, 4).damage == 89 && extra.count == 2);
  HitResult hit = apply_hit(45, roll.damage, (HitRules){0});
  CHECK(hit.hp == 8 && !hit.defeated);

  strike.attacker = (Fighter){.power=408, .card={4,2,3}, .school=2,
                              .strength=4, .schoolBonusAllowed=true};
  strike.attackNumber = record_target(&sequence, false, 0);
  roll = calculate_damage(&strike);
  CHECK(roll.damage == 31 && roll.grade == 3);
  hit = apply_hit(hit.hp, roll.damage, (HitRules){0});
  CHECK(hit.hp == 0 && hit.defeated);
  CHECK(record_target(&sequence, true, 0) == 1);
  CHECK(record_target(&sequence, true, 0) == 2);
  CHECK(record_target(&sequence, true, 1) == 1);

  CHECK(apply_hit(45, 100, (HitRules){.protectedTarget=true}).hp == 45);
  CHECK(apply_hit(45, 45, enemy_hit_rules(3, 0x51, false)).hp == 1);
  hit = apply_hit(45, 20, enemy_hit_rules(0x1e, 0, false));
  CHECK(hit.hp == 30 && hit.defeated);
  CHECK(apply_hit(30, 0, (HitRules){.protectedTarget=true, .defeatThreshold=30}).defeated);
  strike.target.defense = 0;
  CHECK(calculate_damage(&strike).damage == 0xffffff);
}

static void test_charge(void) {
  PowerBoostTable boosts = {.factors={{1,3}, {5}}};
  uint32_t power;
  CHECK(boosted_power(&boosts, 1, 1, 101, &power) && power == 151);
  CHECK(boosted_power(&boosts, 11, 2, 101, &power) && power == 252);
  CHECK(boosted_power(&boosts, 12, 1, 101, &power) && power == 353);
  CHECK(!boosted_power(&boosts, 49, 1, 101, &power));
  CHECK(!boosted_power(&boosts, 10, 0, 101, &power));
  CHECK(!boosted_power(&boosts, 10, 9, 101, &power));
  CHECK(!boosted_power(NULL, 10, 1, 101, &power));
  CHECK(power == 353);

  TacticalMemory memory = {.charging=true, .surcharge=true};
  CHECK(apply_charge(&memory, 0x35) == BUILD_CHARGE && memory.chargeCount == 1);
  CHECK(apply_charge(&memory, 0) == NO_CHARGE && memory.chargeCount == 1);
  memory.releaseCharge = true;
  CHECK(apply_charge(&memory, 0x35) == RELEASE_CHARGE);
  CHECK(!memory.charging && !memory.releaseCharge && !memory.chargeCount && memory.surcharge);
}

static void test_tactics(void) {
  uint8_t costs[KI_COST_COUNT] = {[10]=6, [0x35]=30, [0x36]=30};
  TacticalView v = {.type=2, .attackRank=7, .ki=6};
  TacticalMemory memory = {0};
  RandomStreams rng = {1, 0};
  MoveOverride move = choose_override(&v, &memory, costs, &rng);
  CHECK(move.family == 0x39 && move.id == 10);
  v.ki--;
  move = choose_override(&v, &memory, costs, &rng);
  CHECK(move.id == KEEP_MOVE && move.nextMask == 10 && move.rejectedOffset == 2);
  MoveList tiers = {.count=4, .entries={{0,16,4,0},{0x39,14,12,4},{255,14,14,0},{255,14,26,0}}};
  ResolvedMove basic;
  CHECK(finish_move(&tiers, 0, move, &v, &memory, &basic));
  CHECK(!basic.id && basic.parameter == 14 && basic.strength == 14);
  CHECK(!finish_move(&tiers, 1, move, &v, &memory, &basic));

  /* A direct replacement can retain the family of the original card. */
  MoveList moves = {.count=3, .entries={{0,0,4,0},{0x38,2,10,4},{255,3,12,0}}};
  v.type = 7;
  v.priorFamily = 0x38;
  v.enemyHp = 12;
  move = choose_override(&v, &memory, costs, &rng);
  ResolvedMove result;
  CHECK(finish_move(&moves, 1, move, &v, &memory, &result));
  CHECK(result.id == 13 && result.parameter == 2 && result.strength == 10);
  v.priorFamily = 0;
  move = choose_override(&v, &memory, costs, &rng);
  CHECK(!finish_move(&moves, 1, move, &v, &memory, &result));

  /* The half-HP opportunity is spent even when the first check fails. */
  v.type = 47;
  v.enemyMaxHp = 100;
  v.enemyHp = 51;
  CHECK(choose_override(&v, &memory, costs, &rng).id == KEEP_MOVE);
  v.enemyHp = 50;
  CHECK(choose_override(&v, &memory, costs, &rng).id == KEEP_MOVE);
  v.slot = 1;
  CHECK(choose_override(&v, &memory, costs, &rng).id == 0x2c);

  v.type = 58;
  v.ki = 40;
  memory.charging = true;
  memory.chargeCount = 4;
  CHECK(choose_override(&v, &memory, costs, &rng).id == 0x35);
  CHECK(!memory.releaseCharge && memory.chargeCount == 4);
  memory.chargeCount++;
  CHECK(choose_override(&v, &memory, costs, &rng).id == 0x36);
  CHECK(memory.releaseCharge);
  v.ki--;
  CHECK(choose_override(&v, &memory, costs, &rng).id == KEEP_MOVE);
  CHECK(!memory.charging && !memory.chargeCount);
  CHECK(rng.first == 1 && !rng.second);
}

static void test_ki(void) {
  KiState state = {.ki=14, .nextSurcharge=true, .type=0x3a, .power=5000};
  KiCharge charge = {.firstHero=true, .moveId=1, .cost=2, .basePower=2500};
  CHECK(!spend_ki(&state, charge));
  CHECK(state.ki == 12 && state.surcharge);
  charge.moveId = 0x3c;
  CHECK(!spend_ki(&state, charge) && state.ki == 12);
  charge.moveId = 1;
  CHECK(spend_ki(&state, charge));
  CHECK(!state.ki && !state.surcharge && !state.nextSurcharge);
  CHECK(state.type == 0x39 && state.power == 2500);
  state.ki = 1;
  CHECK(!spend_ki(&state, (KiCharge){.cost=12}) && !state.ki);
}

static void test_techniques(void) {
  const MoveList moves = {
    .count=5, .entries={{0,1,4,0},{0x39,2,10,6},{255,3,12,0},{255,4,24,0},{9,5,30,12}},
    .cycle={4,1}
  };
  CHECK(technique_index(&moves, 0) == 1 && technique_index(&moves, 1) == 4);
  CHECK(technique_index(&moves, 2) == 0);
  Enemy enemy = {.ki=6, .card={7,2,5}};
  EnemyCommand command = plan_enemy_command(&moves, &enemy, 0);
  CHECK(command.moveIndex == 1 && command.nextPosition == 2);
  ResolvedMove action;
  CHECK(resolve_move(&moves, command.moveIndex, enemy.card.attack, false, 0, &action));
  CHECK(action.id == 10 && action.strength == 24 && action.parameter == 4);
  CHECK(!resolve_move(&moves, 2, 1, false, 0, &action));

  CommandMenu menu = {0};
  menu.heroes[0] = (CommandHero){.available=true, .moves=&moves, .ki=6};
  BattleRound round = {0};
  EnemyParty party = {0};
  party.slots[1].present = true;
  PlayerHand hand = {.count=1, .cards={{5,2,5}}};
  start_commands(&menu, &round, &hand);
  CHECK(confirm_command(&menu, &round, &hand, &party));
  CHECK(confirm_command(&menu, &round, &hand, &party));
  CHECK(menu.step == CHOOSE_TECHNIQUE);
  menu.cursor = 1;
  CHECK(!confirm_command(&menu, &round, &hand, &party));
  CHECK(hand.count == 1 && menu.step == CHOOSE_TECHNIQUE);
  menu.cursor = 0;
  CHECK(confirm_command(&menu, &round, &hand, &party));
  CHECK(menu.step == CHOOSE_TARGET && menu.cursor == 1);
  CHECK(confirm_command(&menu, &round, &hand, &party));
  CHECK(menu.moveIndices[0] == 1 && menu.targets[0] == 1 && !hand.count);
}

static void test_round(void) {
  EnemyParty party = {0};
  party.slots[3].present = party.slots[4].present = true;
  BattleRound round = {0};
  round.enemies[3] = (Initiative){{5,1,4}, 3, READY_TO_ACT};
  RandomStreams rng = {0};
  CHECK(next_turn(&round, &rng).side == ROUND_OVER);
  PlayerHand hand = {.cards={{7,2,7},{4,3,0}}, .count=2};
  CommandMenu menu = {0};
  menu.heroes[2] = menu.heroes[6] = (CommandHero){.available=true, .school=1};
  start_commands(&menu, &round, &hand);
  CHECK(menu.cursor == 2);
  menu.cursor = 6;
  CHECK(confirm_command(&menu, &round, &hand, &party));
  menu.cursor = 1;
  CHECK(confirm_command(&menu, &round, &hand, &party));
  CHECK(menu.step == CHOOSE_TARGET && menu.cursor == 0);
  menu.cursor = 2;
  CHECK(!confirm_command(&menu, &round, &hand, &party) && hand.count == 2);
  menu.cursor = 4;
  CHECK(confirm_command(&menu, &round, &hand, &party));
  CHECK(menu.targets[6] == 4 && menu.cursor == 2);
  CHECK(confirm_command(&menu, &round, &hand, &party));
  CHECK(confirm_command(&menu, &round, &hand, &party));
  CHECK(menu.step == CONFIRM_AUTO);
  CHECK(confirm_command(&menu, &round, &hand, &party));
  CHECK(menu.step == COMMANDS_DONE && menu.targets[2] == AUTO_TARGET);
  Turn turn = next_turn(&round, &rng);
  CHECK(turn.side == ALLY_TURN && turn.slot == 2);
  round.allies[2].state = ALREADY_ACTED;
  turn = next_turn(&round, &rng);
  CHECK(turn.side == ENEMY_TURN && turn.slot == 3);
  round.enemies[3].state = ALREADY_ACTED;
  turn = next_turn(&round, &rng);
  CHECK(turn.side == ALLY_TURN && turn.slot == 6);
  round.allies[6].state = ALREADY_ACTED;
  CHECK(next_turn(&round, &rng).side == ROUND_OVER && rng.first == 0);
}

static void test_escape(void) {
  const unsigned power[] = {99,100,199,200,399,400};
  const unsigned threshold[] = {25,40,40,50,50,77};
  for(unsigned i = 0; i < sizeof power / sizeof *power; i++) {
    for(unsigned seed = 0; seed < 128; seed++) {
      RandomStreams rng = {seed, 77};
      bool success = roll_escape(power[i], 100, STANDARD_OPENING, ESCAPE_NORMAL, &rng);
      CHECK(rng.first % 128 <= 100 && rng.second == 77);
      CHECK(success == (rng.first % 128 < threshold[i]));
    }
  }
  RandomStreams rng = {100,1234};
  CHECK(roll_escape(1, 999, RARE_OPENING, ESCAPE_NORMAL, &rng));
  CHECK(!roll_escape(1, 999, RARE_OPENING, ESCAPE_BLOCKED, &rng));
  CHECK(roll_escape(1, 999, STANDARD_OPENING, ESCAPE_GUARANTEED, &rng));
  CHECK(rng.first == 100 && rng.second == 1234);
}

static void test_partial_wait(void) {
  RandomStreams expected = {0x1234,0x5678}, actual = expected;
  unsigned phase = 0;
  /* The two-byte store can finish after the frame boundary. Check
   * either side of all three writes, including the next iteration. */
  for(unsigned t = 0; t < 2048; t++) {
    unsigned at = t%1024;
    if(at == 228) next_random(&expected.first);
    if(at == 554 || at == 880) next_random(&expected.second);
    advance_wait_clocks(&actual,&phase,1);
    CHECK(phase == (t+1)%1024);
    CHECK(actual.first == expected.first && actual.second == expected.second);
  }
  advance_wait_clocks(&actual,&phase,600);
  advance_wait_clocks(&actual,&phase,65536ULL*1024+424);
  advance_waits(&expected,65537);
  CHECK(!phase && actual.first == expected.first && actual.second == expected.second);
}

static void test_wait_clock(void) {
  test_partial_wait();
  static const unsigned lengths[] = {0,1,2,3,8,255,8485,65535,65536,65537};
  RandomStreams slow = {0x5a7d,0xffff}, fast = slow;
  for(unsigned i = 0; i < sizeof lengths/sizeof *lengths; i++) {
    for(unsigned j = 0; j < lengths[i]; j++) advance_wait(&slow);
    advance_waits(&fast,lengths[i]);
    CHECK(fast.first == slow.first && fast.second == slow.second);
  }
}

int main(void) {
  test_wait_clock();
  test_escape();
  test_round();
  test_charge();
  test_tactics();
  test_ki();
  test_techniques();
  test_player_hand();
  test_accuracy();
  test_combat();
  test_battle_screen();
  test_sprites();
  test_fighter_poses();
  test_profiles();
  test_roster();
  test_standard_growth();
  test_progression();
  test_attack_panels();
  test_enemy_drawing();
  EnemyType types[2] = {{.hp=120, .ki=9, .power=441, .level=3, .school=1},
                        {.hp=999, .power=6000000, .school=2}};
  EnemyCatalog catalog = {.types=types, .typeCount=2, .variation={0,50}};
  EnemyFormation pair = {{EMPTY_ENEMY, 0, 1, EMPTY_ENEMY, EMPTY_ENEMY}};
  EnemyParty party = {0};
  RandomStreams rng = {0,1};
  CHECK(prepare_enemy_party(&party, &pair, &catalog, &rng));
  CHECK(party.count == 2 && party.layout == 4 && !party.slots[0].present);
  CHECK(party.slots[1].power == 326 && party.slots[1].level == 3);
  CHECK(party.slots[1].maxHp == 120 && party.slots[1].hp == 120 && party.slots[1].ki == 9);
  CHECK(party.slots[2].power == 6000000);
  RandomStreams expected = {0,1};
  for(unsigned i = 0; i < 7; i++) next_random(&expected.first);
  for(unsigned i = 0; i < 10; i++) next_random(&expected.second);
  CHECK(rng.first == expected.first && rng.second == expected.second);

  /* A rejected group leaves the existing party and seeds intact. */
  EnemyFormation invalid = {{0,1,2,3,4}};
  CHECK(!prepare_enemy_party(&party, &invalid, &catalog, &rng));
  CHECK(party.count == 2 && !party.slots[0].present);
  CHECK(rng.first == expected.first && rng.second == expected.second);

  /* A rejected suit consumes another draw only from stream two. */
  EnemyType *type = &types[0];
  memset(type->cards.attack, 6, CARD_WEIGHTS);
  memset(type->cards.defense, 3, CARD_WEIGHTS);
  type->cards.rule = AVOID_OWN;
  type->cards.suits[6] = 1;
  type->cards.suits[15] = 4;
  rng = (RandomStreams){0,0};
  BattleCard card = draw_enemy_card(type, &rng);
  CHECK(card.attack == 6 && card.defense == 3 && card.suit == 4);
  CHECK(rng.first == 17 && rng.second == 527);
  CHECK(average_power(&(Combatants){0}) == 0xffffff);
  CHECK(average_power(&(Combatants){.count=ALLY_SLOTS+1}) == 0xffffff);
  CHECK(average_power(&(Combatants){.power={300,500,801},.count=3}) == 533);
  CHECK(average_power(&(Combatants){.power={0xffffff,3},.count=2}) == 1);
  rng.first = 31;
  CHECK(roll_opening(0, 0, true, true, &rng) == RARE_OPENING && rng.first == 31);
  CHECK(roll_opening(0, 0, false, true, &rng) == STANDARD_OPENING && rng.first == 31);
  rng.first = 0;
  CHECK(roll_opening(300, 200, true, true, &rng) == POWER_OPENING && rng.first == 17);
}
