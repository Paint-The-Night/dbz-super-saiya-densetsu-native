#include "battle_assets.h"
#include "engine/combat.h"
#include "interaction_check.h"
#include "native.h"
#include "rom.h"
#include "terrain_check.h"
#include <stdlib.h>
#include <string.h>

static uint8_t *rom, ram[8192];
static unsigned factor, product, x, y;
static TerrainCheck check;
#define CHECK(expr) do { if(!(expr)) { fprintf(stderr, "x=%u y=%u line %d: %s\n", x, y, __LINE__, #expr); exit(1); } } while(0)

static uint8_t read_byte(void *bus, uint32_t address) {
  (void)bus;
  unsigned offset = address & 65535;
  if(offset < sizeof ram) return ram[offset];
  if(offset == 0x4216) return product;
  if(offset == 0x4217) return product >> 8;
  CHECK(offset >= 0x8000 && address < 0x200000);
  return rom[(address >> 16) * 32768 + offset - 32768];
}

static void write_byte(void *bus, uint32_t address, uint8_t value) {
  (void)bus;
  if(address < sizeof ram) ram[address] = value;
  else if(address == 0x2132) CHECK(value == 0xe0);
  else if(address == 0x4202) factor = value;
  else if(address == 0x4203) product = factor * value;
  else CHECK(false);
}

static void idle(void *bus, bool waiting) { (void)bus; (void)waiting; }

static void run(unsigned entry, unsigned stop) {
  Cpu cpu = {.read=read_byte, .write=write_byte, .idle=idle,
             .k=6, .pc=entry, .sp=0x1ff, .mf=true, .i=true};
  observe_terrain(&check, entry, rom, ram, true);
  for(unsigned step = 0; step < 10000; step++) {
    lakesnes_cpu_runOpcode(&cpu);
    if(cpu.k == 6 && (cpu.pc == stop || (entry == 0xf089 && cpu.pc == 0xf088))) {
      observe_terrain(&check, cpu.pc, rom, ram, true);
      CHECK(!check.failed && !check.skipped);
      return;
    }
  }
  CHECK(false);
}

static void point(unsigned offset) {
  ram[offset] = x;
  ram[offset+1] = x >> 8;
  ram[offset+2] = y;
  ram[offset+3] = y >> 8;
}

/* Exercise a complete long-call routine, including any nested calls. */
static void run_world(unsigned entry) {
  Cpu cpu = {.read=read_byte, .write=write_byte, .idle=idle,
             .k=6, .pc=entry, .sp=0x1ff, .mf=true, .i=true};
  if(entry < 0x8700) cpu.k = 1;
  for(unsigned step = 0; step < 10000; step++) {
    if(cpu.k == 1) observe_motion(&check, cpu.pc, rom, ram, true, cpu.c);
    if(cpu.k == 6 && cpu.pc >= 0xec12 && cpu.pc <= 0xf1eb)
      observe_terrain(&check, cpu.pc, rom, ram, true);
    if(check.failed || check.skipped) {
      fprintf(stderr, "entry %04x pc %04x facing %u rule %02x/%02x blocked %u/%u probes %u/%u\n",
              entry, cpu.pc, ram[0xd59], ram[0xd88], check.contact.surface, cpu.c,
              check.contact.blocked, check.probes, check.contact.probes);
      CHECK(false);
    }
    if(cpu.sp == 0x1ff && read_byte(NULL, (cpu.k << 16) + cpu.pc) == 0x6b) return;
    lakesnes_cpu_runOpcode(&cpu);
  }
  CHECK(false);
}

static void test_movement(void) {
  ram[0xd55] = 3;
  ram[0xd57] = 4;
  for(unsigned i = 0; i < 4096; i++) {
    ram[0x1bc] = ((i >> 4) & 1) | ((i >> 5) & 1) * 32;
    ram[0xd59] = i >> 6 & 3;
    ram[0xd5e] = 1 << (i >> 8 & 3);
    ram[0x44] = ram[0x48] = i & 15;
    x = (unsigned[]){15,16,2287,2288}[i >> 10];
    y = (unsigned[]){15,16,2799,2800}[i >> 10];
    point(0x1a2);
    run_world(0x8401);
    run_world(0x82e3);
  }
  CHECK(check.steps == 4096 && check.headings == 4096);
}

static void test_collision(void) {
  bool seen[256] = {0};
  const Terrain *map = &check.assets.map;
  for(unsigned ty = 16; ty < 2800; ty += 8) {
    for(unsigned tx = 16; tx < 2288; tx += 8) {
      unsigned page = map->layout[ty / 256 * map->width + tx / 256];
      unsigned rule = map->pages[page].collision[ty / 8 % 32][tx / 8 % 32];
      if(seen[rule]) continue;
      seen[rule] = true;
      for(unsigned i = 0; i < 512; i++) {
        unsigned facing = i >> 6 & 3;
        ram[0xd59] = facing;
        ram[0x1bc] = i >> 8;
        x = tx + (i & 7) - (int[]){4,4,-8,8}[facing];
        y = ty + (i >> 3 & 7) - (int[]){4,-4,0,0}[facing];
        point(0x1a2);
        ram[0x24] = ram[0x25] = ram[0x716] = ram[0x1306] = 0;
        run_world(0x8481);
        CHECK((ram[0x24] == 5) == check.contact.enter);
      }
    }
  }
  CHECK(check.collisions == 9 * 512);
}

static void test_follow(void) {
  const unsigned positions[] = {0,1,3,4,7,8,250,251,252,253,254,255,256,257,2045,2048};
  const int distances[] = {-400,-5,-4,-3,-1,0,1,2,4,5,400};
  for(unsigned i = 0; i < sizeof positions / sizeof *positions; i++) {
    for(unsigned j = 0; j < sizeof distances / sizeof *distances; j++) {
      for(unsigned flags = 0; flags < 64; flags++) {
        memset(ram + 0x800, 0, 0x200);
        x = positions[i];
        y = i >= 14 ? x + 512 : x;
        point(0x33);
        int dx = distances[j], dy = distances[(j + i) % 11];
        x = (int)x + 128 + dx < 0 ? 0 : x + 128 + dx;
        y = (int)y + 120 + dy < 0 ? 0 : y + 120 + dy;
        point(0x1a2);
        ram[0x700] = flags;
        run_world(0xed69);
      }
    }
  }
  CHECK(check.moves == 11264);
}

static void test_travel(void) {
  const int offsets[] = {-17,-16,-15,-9,-8,-7,0,1,8,9,16,17};
  unsigned attempts = 0;
  for(unsigned map = 0; map < MAP_COUNT; map++) {
    for(unsigned flags = 0; flags < 8; flags++) {
      ram[0x1a0] = map;
      ram[0x183] = flags << 5;
      run_world(0xec12);
    }
    for(unsigned i = 0; i < check.exits.count; i++) {
      WorldPoint p = check.exits.entries[i].position;
      for(unsigned a = 0; a < 12; a++) {
        for(unsigned b = 0; b < 12; b++) {
          x = p.x + offsets[a];
          y = p.y + offsets[b];
          point(0x1a2);
          ram[0x1a0] = map;
          ram[0x1bc] = a == 0 && b == 0;
          ram[0x1e7] = (a & 1) << 7;
          ram[0x1f0] = 0x7f;
          ram[0x1308] = 1;
          run_world(0xec76);
          attempts++;
        }
      }
    }
  }
  CHECK(check.lists == 384 && check.attempts == attempts && check.transitions > 0);
  printf("%u exit checks, %u transitions\n", check.attempts, check.transitions);
}

/* Compare a single prediction at the field loop boundary with the entire
 * original control flow, including contact short circuits and transfers. */
static void test_field(void) {
  InteractionCheck tables = {0};
  load_interactions(&tables, rom);
  unsigned blocked = 0, contacts = 0, steps = 0;
  for(unsigned trial = 0; trial < 4096; trial++) {
    memset(ram + 0x800, 0, 0x1800);
    x = 144 + trial * 397 % 2000;
    y = 144 + trial * 691 % 2500;
    point(0x1a2);
    ram[0x1bc] = (trial >> 5) & 1;
    ram[0x44] = trial & 15;
    ram[0x48] = (trial >> 4) & 15;
    ram[0xd59] = (trial >> 8) & 3;
    ram[0xd5e] = 1 << (trial % 4);
    ram[0xd55] = 2;
    ram[0xd57] = 4;
    if(trial % 3) {
      unsigned slot = trial % 3 == 1 ? 0x1000 : 0x1180;
      ram[slot] = 0x80 | (trial % 32);
      ram[slot+1] = 0x30;
      point(slot+2);
    }
    x -= 124 + trial % 9;
    y -= 116 + trial % 9;
    point(0x33);
    FieldObjects objects = read_field_objects(&tables, ram);
    predict_field(&check, rom, ram, &objects);
    CHECK(check.fieldPending);
    blocked += check.expectedStep.ground.blocked;
    contacts += check.expectedStep.contact.kind != CONTACT_NONE;
    steps += check.expectedStep.moved;
    Cpu cpu = {.read=read_byte, .write=write_byte, .idle=idle,
               .pc=0x976e, .sp=0x1ff, .mf=true, .i=true};
    bool followed = false;
    for(unsigned i = 0; i < 15000; i++) {
      if(cpu.k == 0 && cpu.pc == 0x978c) break;
      if(cpu.k == 6 && cpu.pc >= 0xed69 && cpu.pc <= 0xf1eb) {
        followed |= cpu.pc == 0xed69;
        observe_terrain(&check, cpu.pc, rom, ram, true);
      }
      lakesnes_cpu_runOpcode(&cpu);
    }
    CHECK(cpu.k == 0 && cpu.pc == 0x978c && cpu.sp == 0x1ff);
    CHECK(followed == check.expectedStep.followed);
    check_field(&check, ram);
    CHECK(!check.failed && !check.skipped);
  }
  CHECK(check.fields == 4096 && blocked && contacts && steps);
  printf("Field loop: %u blocked by terrain, %u contacts, %u steps\n", blocked, contacts, steps);
}

/* The scene change between field and combat advances both random
 * streams. Seed from the first instruction at $01:F692, then let the
 * portable engine consume all the draws through $01:F83C. */
static void test_first_party(unsigned group) {
  BattleAssets assets;
  CHECK(load_battle_assets(&assets, rom));
  EnemyParty party = {0};
  RandomStreams rng = {0x0fa8, 0x8c5f};
  CHECK(group < REV1_GROUPS);
  CHECK(prepare_enemy_party(&party, &assets.groups[group], &assets.catalog, &rng));
  CHECK(party.count == 1 && party.layout == 0);
  const Enemy *enemy = &party.slots[0];
  CHECK(enemy->present && enemy->type == 4 && enemy->level == 2 && enemy->school == 3);
  CHECK(enemy->hp == 55 && enemy->ki == 24 && enemy->power == 326);
  CHECK(enemy->position.x == 128 && enemy->position.y == 152);
  EnemySprite sprite;
  CHECK(compose_enemy(&assets.types[enemy->type].shape, &sprite));
  CHECK(sprite.count == 14 && sprite.pieces[0].x == 0 && sprite.pieces[0].y == -16);
  /* Enemy silhouette isolated from frames 4,750 and 4,850. */
  static BattleImage image;
  static uint8_t pixels[BATTLE_HEIGHT * BATTLE_WIDTH * 2];
  EnemyArt art[ENEMY_SLOTS] = {0};
  CHECK(load_enemy_art(&art[0], rom, enemy->type));
  memset(&image, 0xff, sizeof image);
  CHECK(draw_enemy_party(&image, &party, &assets.catalog, art));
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
  CHECK(rng.first == 0x984a && rng.second == 0x9305);
}

typedef enum { ESCAPE_ROUTE, BASIC_ROUTE, TECHNIQUE_ROUTE, FOLLOW_UP_ROUTE } BattleRoute;

static void test_victory(unsigned group, const unsigned *pressed, BattleRoute route) {
  bool technique = route == TECHNIQUE_ROUTE;
  BattleAssets assets;
  CHECK(load_battle_assets(&assets, rom));
  EnemyParty party = {0};
  RandomStreams rng = {0x5869, 0x7fcd};
  CHECK(group == 0);
  CHECK(prepare_enemy_party(&party, &assets.groups[group], &assets.catalog, &rng));
  CHECK(rng.first == 0x2413 && rng.second == 0x3503);
  Enemy *enemy = &party.slots[0];
  CHECK(party.count == 1 && enemy->present && enemy->type == 3);
  CHECK(enemy->hp == 45 && enemy->power == 338 && enemy->defense == 20);
  CHECK(enemy->card.attack == 1 && enemy->card.defense == 2 && enemy->card.suit == 4);
  BattleRewards rewards;
  begin_rewards(&rewards, &party);
  AttackSequence sequence = {0};
  RandomStreams opening = {0};
  PlayerHand hand = {0};
  refill_hand(&hand, &assets.deck, &opening, 0);
  CHECK(opening.first == 0x7f27 && opening.second == 0x33dd);
  Hero heroes[] = {{.active=true, .level=1}, {.active=true, .type=1, .path=2, .level=1}};
  BattleRound round = {0};
  EnemyCommand command = plan_enemy_command(&assets.moves[enemy->type], enemy, 0);
  CHECK(!command.moveIndex && !command.autoTarget);
  round.enemies[0] = (Initiative){enemy->card, enemy->rating, READY_TO_ACT};
  CommandMenu menu = {0};
  for(unsigned i = 0; i < 2; i++) {
    Hero *hero = &heroes[i];
    const Level *start = &assets.growth[hero->path].levels[0];
    hero->power = start->powerGain;
    hero->hp = hero->maxHp = start->maxHp;
    hero->ki = hero->maxKi = start->kiGain;
    hero->rating = start->rating;
    menu.heroes[i] = (CommandHero){
      .available=true, .rating=hero->rating, .school=assets.types[hero->type].school,
      .moves=&assets.moves[hero->type], .ki=hero->ki, .path=hero->path
    };
  }
  start_commands(&menu, &round, &hand);
  /* Menu opening and the animation between commands still use scene timing. */
  for(unsigned frame = 3978; frame <= 4289 && menu.step != COMMANDS_DONE; frame++) {
    if(pressed[frame] & 0x80) {
      CHECK(menu.step == CHOOSE_CARD && menu.cursor + 1 < hand.count);
      menu.cursor++;
    }
    if(!(pressed[frame] & 0x100)) continue;
    CHECK(confirm_command(&menu, &round, &hand, &party));
    if(menu.step == CHOOSE_HERO) {
      unsigned delay = menu.moveIndices[menu.hero] ? 50 : 72;
      frame += delay - 1;
    }
  }
  CHECK(menu.step == COMMANDS_DONE && hand.count == 3);
  CHECK(menu.targets[0] == (technique ? 0 : AUTO_TARGET) && menu.targets[1] == 0);
  unsigned attacks = 0;
  while(enemy->hp) {
    unsigned i = attacks++;
    CHECK(i < 2);
    Turn turn = next_turn(&round, &rng);
    CHECK(turn.side == ALLY_TURN && turn.slot == i);
    unsigned target = resolve_target(&party, menu.targets[turn.slot]);
    CHECK(target < ENEMY_SLOTS);
    enemy = &party.slots[target];
    Hero *hero = &heroes[turn.slot];
    BattleCard played = round.allies[turn.slot].card;
    round.allies[turn.slot].state = ALREADY_ACTED;
    unsigned move = menu.moveIndices[turn.slot];
    ResolvedMove action;
    CHECK(resolve_move(&assets.moves[hero->type], move, played.attack,
                       menu.move35Selected, 0, &action));
    CHECK(action.id == (technique ? 1 : 0));
    Strike strike = {
      .attacker={.power=hero->power, .school=assets.types[hero->type].school,
                 .schoolBonusAllowed=true, .card=played,
                 .strength=action.strength},
      .target={.power=enemy->power, .maxHp=enemy->maxHp, .school=enemy->school,
               .schoolBonusAllowed=true, .card=enemy->card, .defense=enemy->defense},
      .attackNumber=record_target(&sequence, false, target)
    };
    Accuracy accuracy = {
      .attacker=strike.attacker, .target=strike.target, .attackNumber=strike.attackNumber,
      .parameter=action.parameter, .targetRating=enemy->rating
    };
    /* The three victory routes hit for every possible accuracy sample. */
    for(unsigned sample = 0; sample < 16; sample++) CHECK(hit_score(&accuracy, sample) == 3);
    unsigned score = hit_score(&accuracy, rng.first);
    DamageRoll roll = calculate_damage(&strike);
    CHECK(classify_impact(score, roll) == DEAL_DAMAGE);
    CHECK(roll.damage == (technique ? 69 : i ? 31 : 37));
    HitResult hit = apply_hit(enemy->hp, roll.damage, enemy_hit_rules(enemy->type, group, false));
    CHECK(hit.hp == (technique || i ? 0 : 8) && hit.defeated == (technique || i == 1));
    KiState state = {.ki=hero->ki, .type=hero->type, .power=hero->power};
    KiCharge charge = {.cost=assets.kiCosts[action.id],
                       .firstHero=hero->path==0, .moveId=action.id};
    CHECK(!spend_ki(&state, charge));
    hero->ki = state.ki;
    if(!hit.defeated) {
      Exchange exchange = {
        .attack=accuracy, .attackerLevel=hero->level, .targetLevel=enemy->level,
        .attackerRating=hero->rating, .score=score, .grade=roll.grade
      };
      /* Animation timing supplies these later samples. */
      FollowUp follow = check_follow_up(&exchange, route == FOLLOW_UP_ROUTE ? 0xe5 : 0x11);
      CHECK(follow.extraAttack == (route == FOLLOW_UP_ROUTE));
      if(follow.extraAttack) {
        roll = follow_up_damage(&sequence, strike, assets.moves[hero->type].entries[0].strength);
        CHECK(roll.damage == 89 && classify_impact(follow.score, roll) == DEAL_DAMAGE);
        hit = apply_hit(hit.hp, roll.damage, enemy_hit_rules(enemy->type, group, false));
        CHECK(hit.defeated && !hit.hp);
      } else {
        CHECK(!can_counter(&exchange, 0xf9));
      }
    }
    enemy->hp = hit.hp;
    if(hit.defeated) CHECK(count_defeat(&rewards, &assets.catalog, target));
  }
  CHECK(attacks == (route == BASIC_ROUTE ? 2 : 1));
  CHECK(heroes[0].ki == (technique ? 10 : 12));
  CHECK(rewards.experience == 7);
  for(unsigned i = 0; i < 2; i++) {
    CHECK(award_experience(&heroes[i], assets.growth, rewards.experience) == NO_LEVEL_CHANGE);
    CHECK(heroes[i].experience == 7);
  }
}

/* Replay field controls between the menu and battle sequences. The
 * interpreter supplies neither player state nor encounter timing. */
static void test_flight_path(const Terrain *map, const char *inputs, BattleRoute route) {
  unsigned pressed[6001] = {0}, frame, duration, mask;
  FILE *script = fopen(inputs, "r");
  CHECK(script);
  char line[256];
  while(fgets(line, sizeof line, script)) {
    if(line[0] == '#') continue;
    CHECK(sscanf(line, "%u %u %x", &frame, &duration, &mask) == 3);
    CHECK(frame < 6001 && duration);
    pressed[frame] |= mask;
  }
  fclose(script);
  FieldState state = {
    .player = {.position = {2160,2688}, .speed = {1,1}, .facing = FACE_DOWN, .course = FACE_NONE},
    .camera.position = {2032,2560}
  };
  FieldObjects objects = {0};
  EncounterZone zone;
  EncounterRegions regions;
  CHECK(load_regions(&regions, rom, objects.map));
  const EncounterRegion *region = find_region(regions.entries, regions.count, state.camera.position);
  CHECK(region && load_encounter_zone(&zone, rom, objects.map, region->zone));
  uint8_t extra = 0;
  enter_region(&state.clock, region, &state.player, &extra);
  unsigned rows = 0, steps = 0, ticks = 0, encounters = 0, animation = 0;
  uint8_t trace[833 * 8];
  /* The opening, first menu and battle are external to the field loop.
   * Each resumes with a different frame counter. */
  frame = 1735;
  uint8_t counter = 23;
  while(frame < 6001) {
    CHECK(ticks < 833);
    uint16_t points[] = {state.player.position.x, state.player.position.y,
                         state.camera.position.x, state.camera.position.y};
    for(unsigned i = 0; i < 4; i++) {
      trace[ticks * 8 + 2 * i] = points[i];
      trace[ticks * 8 + 2 * i + 1] = points[i] >> 8;
    }
    ticks++;
    unsigned pad = pressed[frame];
    FieldInput input = {.direction = direction_pressed(pad & 128, pad & 64, pad & 32, pad & 16)};
    FieldResult result = tick_field(&state, map, &objects, input, &zone, counter);
    steps += result.step.moved;
    rows += result.step.update == UPDATE_ROW;
    if(result.encounter == ENCOUNTER_DUE) {
      if(route != ESCAPE_ROUTE) {
        CHECK(animation == 59 && !encounters);
        test_victory(result.group, pressed, route);
        return;
      }
      CHECK(frame == 3540 && result.group == 3 && !encounters);
      test_first_party(result.group);
      encounters++;
      pause_flight(&state.player);
      frame = 5124;
      counter = 237;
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
      while(++frame < 6001 && !(pressed[frame] & 256))
        if(pressed[frame] & 32) selection++;
      CHECK(selection == 2 && frame < 6001);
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
  CHECK(route == ESCAPE_ROUTE);
  CHECK(ticks == 833 && animation == 59 && encounters == 1);
  CHECK(rows == 178 && steps == 361 && state.player.stopped);
  char hash[65];
  dbz_sha256(trace, sizeof trace, hash);
  CHECK(!strcmp(hash, "5143af083434f1ee219c7d2c05548fdea7501424cda658313b7eea0af324bf56"));
}

static void test_landing(void) {
  InteractionCheck tables = {0};
  load_interactions(&tables, rom);
  unsigned clear = 0;
  for(unsigned i = 0; i < 4096; i++) {
    memset(ram, 0, sizeof ram);
    x = 500;
    y = 400;
    point(0x1a2);
    unsigned slot = i & 1 ? 0x1180 + 7 * (i % 16) : 0x1000 + 6 * (i % 32);
    ram[slot] = 128 | (i / 2 % 64);
    x += (i / 128) - 16;
    y += (i * 17 % 35) - 17;
    point(slot + 2);
    ram[0xd88] = i % 7 == 0;
    FieldState state = {.player = {.position = {500,400}, .flying = true}, .surface = ram[0xd88]};
    FieldObjects objects = read_field_objects(&tables, ram);
    bool allowed = select_flight(&state, &objects);
    Cpu cpu = {.read=read_byte, .write=write_byte, .idle=idle,
               .k=1, .pc=0x89bb, .sp=0x1ff, .mf=true, .i=true};
    for(unsigned j = 0; j < 2000; j++) {
      lakesnes_cpu_runOpcode(&cpu);
      if(cpu.k == 1 && (cpu.pc == 0x89c4 || cpu.pc == 0x89c6)) break;
    }
    CHECK(cpu.k == 1 && (cpu.pc == 0x89c4 || cpu.pc == 0x89c6));
    CHECK(cpu.c == allowed);
    clear += allowed;
  }
  CHECK(clear && clear < 4096);
}

/* Stop at the original routine's return, scene handoff or draw dispatch. */
static void flight_call(unsigned entry) {
  Cpu cpu = {.read=read_byte, .write=write_byte, .idle=idle, .k=entry >> 16,
             .pc=(uint16_t)entry, .sp=0x1ff, .mf=true, .i=true};
  FlightCheck *flight = &check.flight;
  for(unsigned i = 0; i < 500; i++) {
    unsigned pc = (cpu.k << 16) | cpu.pc;
    observe_flight(flight, pc, rom, ram, true);
    if(flight->failed || flight->skipped) {
      fprintf(stderr,"entry %06x pc %06x phase %d/%u pose %u/%u pressure %u/%u delay %u/%u\n",
              entry, pc, flight->animation.phase, ram[0xd68], flight->animation.pose, ram[0x1e3],
              flight->clock.pressure, ram[0xd8a], flight->animation.delay, ram[0x59]);
      CHECK(false);
    }
    if(pc == 0x01894a || pc == 0x01811e || pc == 0x02d241 || pc == 0x008fff ||
       (cpu.sp == 0x1ff && read_byte(NULL, pc) == 0x6b)) return;
    lakesnes_cpu_runOpcode(&cpu);
  }
  CHECK(false);
}

static void test_flight(void) {
  FlightCheck *flight = &check.flight;
  for(unsigned trial = 0; trial < 256; trial++) {
    bool landing = trial & 1;
    memset(ram, 0, sizeof ram);
    x = 192;
    y = 241 + trial;
    point(0x1a2);
    ram[0xd59] = trial >> 1 & 3;
    ram[0x1bc] = landing ? 0xa1 : 0x80;
    ram[0xd8a] = 1 + trial % 15;
    ram[0xd55] = ram[0xd57] = landing ? 2 : 1;
    ram[0x4f] = trial >> 3;
    for(unsigned tick = 0; tick < 80; tick++) {
      flight_call(landing ? 0x018f81 : 0x0189c7);
      CHECK(!flight->animating);
      if(flight->animation.phase == COMPLETE) break;
      ram[0x4f]++;
    }
    CHECK(flight->animation.phase == COMPLETE);
  }

  for(unsigned i = 0; i < 1024; i++) {
    bool fast = i & 1;
    ram[0xd59] = i >> 1 & 3;
    ram[0x1bc] = 0x81 | (fast ? 64 : 0) | (i & 8 ? 32 : 0);
    ram[0xd8a] = 1 + i % 15;
    ram[0xd55] = ram[0xd57] = fast ? 4 : 2;
    ram[0x48] = (i >> 4 & 3) * 64;
    ram[0x47] = i & 64;
    flight_call(0x0180a2);
    flight_call(0x008ff1);
  }
  CHECK(flight->controls == 1024 && flight->pauses == 1024);

  for(unsigned i = 0; i < 16384; i++) {
    ram[0x51] = i;
    ram[0xd8a] = (i >> 4) & 15;
    ram[0xaa] = i & 256 ? 1 : 0;
    ram[0x1bc] = (i & 512 ? 1 : 0) | (i & 1024 ? 32 : 0);
    ram[0x44] = i & 2048 ? 4 : 0;
    ram[0x1a1] = i & 4096 ? 128 : 0;
    ram[0xd8b] = i & 8192 ? 1 : 0;
    flight_call(0x02d1f6);
  }
  CHECK(flight->ticks == 16384 && flight->due);

  for(unsigned map = 0; map < MAP_COUNT; map++) {
    EncounterRegions regions;
    CHECK(load_regions(&regions, rom, map));
    ram[0x1a0] = map;
    for(unsigned i = 0; i < 256; i++) {
      ram[0x34] = i % 16;
      ram[0x36] = i / 16;
      ram[0x28] = i & 8 ? 128 : 0;
      ram[0x1bc] = (unsigned[]){0,1,65}[i % 3];
      ram[0xd55] = i % 3 == 2 ? 4 : 2;
      ram[0x1bf] = (uint8_t[]){0,128,129,130}[i % 4];
      flight_call(0x02d38b);
    }
    for(unsigned i = 0; i < regions.count; i++) {
      ram[0xd8b] = regions.entries[i].zone;
      if(!ram[0xd8b]) continue;
      for(unsigned index = 0; index < 8; index++) {
        ram[0x51] = index;
        flight_call(0x02d34a);
      }
    }
  }
  CHECK(flight->regions == MAP_COUNT * 256 && flight->groups == 416);
  printf("Flight: %u animation ticks, %u controls, %u timers, %u group selections\n",
         flight->animations, flight->controls, flight->ticks, flight->groups);
}

int main(int argc, char **argv) {
  size_t size;
  CHECK(argc == 6);
  rom = dbz_read_rom(argv[1], &size);
  CHECK(rom && size == 0x100000);
  /* Descriptor observed on the overworld in flight-event.inputs. */
  const uint8_t world[] = {11,9,0x60,0xf3,6,0xb0,0xef,9};
  memcpy(ram + 0x702, world, sizeof world);
  for(y = 0; y < 11 * 256; y += 8)
    for(x = 0; x < 9 * 256; x += 8) {
      point(0);
      run(0xf089, 0xf14c);
    }
  CHECK(check.tiles == 101376);

  for(x = 0; x < 512; x++) {
    y = (x * 37) % (11 * 256);
    memset(ram + 0x800, 0, 0x200);
    ram[0x800] = 0x81; /* leave one previous transfer queued */
    point(0);
    run(0xef11, 0xef9a);
    for(unsigned above = 0; above < 2; above++) {
      ram[0x700] = above * 4;
      point(0x33);
      run(0xef9b, 0xf081);
    }
  }
  CHECK(check.rows == 1024 && check.columns == 512);
  for(x = 0; x < 3072; x++) {
    y = 3071 - x;
    point(0x1a2);
    run(0xf14d, 0xf19d);
  }
  CHECK(check.cameras == 3072);
  /* Full-brightness background reference from the original tile routine
   * and LakeSnes BG2 with graphics and colors at flight frame 5700. */
  static TerrainArt art;
  CHECK(load_overworld(&check.assets, &art, rom));
  const Terrain *map = &check.assets.map;
  CHECK(map->width == 9 && map->height == 11);
  size_t bytes = 2304 * 2816 * 3;
  uint8_t *rgb = malloc(bytes);
  CHECK(rgb);
  for(y = 0; y < 2816; y++)
    terrain_scanline(map, &art, (WorldPoint){0,y}, 2304, rgb + y * 2304 * 3);
  char hash[65];
  dbz_sha256(rgb, bytes, hash);
  CHECK(!strcmp(hash, "0e803055f850357fec269701a76580f8576ef3a0ffb3b18a672be0cbdfd32b61"));
  free(rgb);
  /* The camera tests stopped before the initial fill. Start a fresh pass. */
  memset(&check, 0, sizeof check);
  CHECK(load_overworld(&check.assets, &art, rom));
  test_flight_path(&check.assets.map, argv[2], ESCAPE_ROUTE);
  test_flight_path(&check.assets.map, argv[3], BASIC_ROUTE);
  test_flight_path(&check.assets.map, argv[4], TECHNIQUE_ROUTE);
  test_flight_path(&check.assets.map, argv[5], FOLLOW_UP_ROUTE);
  test_movement();
  test_collision();
  test_follow();
  test_travel();
  test_field();
  test_landing();
  test_flight();
  free(rom);
}
