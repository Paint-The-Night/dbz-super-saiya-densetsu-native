#include "field_game.h"
#include "story_assets.h"
#include "engine/growth.h"
#include "engine/training_motion.h"
#include "engine/ending.h"
#include <string.h>

bool enter_battle_region(FieldGame *game) {
  /* $02:D428 tests suppression before changing the roster. The first
   * visit retains its encounter rate. Loading a save skips entry events. */
  if(!load_battle_region(game)) return false;
  if(game->objects.map == 5 && !game->event.active && !(game->flags[3]&0x60))
    prepare_invasion(&game->battle.party,&game->objects,game->flags);
  return true;
}

bool load_battle_region(FieldGame *game) {
  FieldBattle *b = &game->battle;
  if(suppress_field_encounters(game->objects.map, &b->party, game->flags, &b->frieza)) {
    game->field.clock.pressure = 0;
    b->zoneId = 0;
    return true;
  }
  const EncounterRegion *region = find_region(b->regions.entries, b->regions.count,
                                             game->field.camera.position);
  b->zoneId = region ? region->zone : 0;
  if(!region) return true;
  enter_region(&game->field.clock, region, &game->field.player, &b->pursuitReturns);
  return !b->zoneId || load_encounter_zone(&b->zone, game->objects.map, b->zoneId);
}

/* The cave applies both blows together as the final result closes.
 * Skipping the shot must commit the same HP before another turn. */
static void finish_cave_hit(FieldBattle *b) {
  if(!b->pendingCaveHit) return;
  if(b->melee.energyWave) b->encounter.heroes[b->last.actor.slot].ki = b->pendingKi;
  unsigned hp = b->last.followedUp ? b->last.reactionHit.hp : b->last.hit.hp;
  if(b->last.countered && b->melee.enemyAttacks) b->encounter.enemies.slots[b->last.actor.slot].hp = b->last.reactionHit.hp;
  else if(b->last.countered) b->encounter.heroes[b->last.actor.slot].hp = b->last.reactionHit.hp;
  else if(b->melee.enemyAttacks) b->encounter.heroes[b->last.target].hp = hp;
  else b->encounter.enemies.slots[b->last.target].hp = hp;
  b->pendingCaveHit = false;
}

static void clear_animations(FieldBattle *battle) {
  battle->pendingCaveHit = false;
  battle->introFrames = battle->flareFrames = battle->beamFrames = battle->beamFlightFrames = 0;
  battle->gravityFrames = battle->copyFrames = 0;
  battle->sparringReturn = battle->sparringDeal = 0;
  battle->meleeFrames = battle->impactFrames = battle->landingFrames = 0;
  battle->sceneLoadFrames = 0;
  battle->closeUpFrames = battle->rushFrames = battle->counterFrames = 0;
}

bool start_field_battle(FieldGame *game, unsigned group) {
  FieldBattle *b = &game->battle;
  bool scanning = game->scouter.remaining && !game->training.trainingMatch &&
                  group != 111 && !game->event.intro.active &&
                  !(game->event.active && (king_kai_training(group) || gravity_group(group) ||
                                            game->event.cursor.event == 4));
  if(group == 111 || game->event.intro.active) {
    /* The alternate approach enters battle through a screen transition,
     * bypassing the ordinary encounter roll. */
    if(!begin_group_encounter(&b->encounter, battle_rules(&b->rules), &b->party,
                              b->rules.groups, REV1_GROUPS, group, &b->rng)) return false;
    b->encounter.storyEscape = ESCAPE_BLOCKED;
  } else if(game->event.active && (king_kai_training(group) || gravity_group(group))) {
    if(group == 26 && game->event.lesson.gravity.count) {
      if(!begin_encounter(&b->encounter,battle_rules(&b->rules),group,b->party.heroes,
                          &game->event.lesson.gravity,&b->party.hand)) return false;
      b->encounter.storyEscape = game->event.cursor.escape;
    } else if(!begin_story_encounter(&b->encounter, battle_rules(&b->rules), &b->party,
                                    b->rules.groups, REV1_GROUPS, &game->event.cursor, false, &b->rng))
      return false;
    /* Gravity counts each round. A duel counts once on entry. */
    if(group == 26 || king_kai_duel(game->event.cursor.event, group)) b->trainingTime++;
    if(gravity_group(group)) {
      b->encounter.menu.step = CHOOSE_CARD;
      unsigned actor = game->event.cursor.event == 76 ? F_PICCOLO : F_GOKU;
      if(!load_enemy_art(&b->art[0], actor) || !load_portrait(&b->portraits[1], F_GRAVITY1)) return false;
    }
  } else if(game->event.active && game->event.cursor.event == 4) {
    if(group != 29 || !begin_sparring(&b->encounter, battle_rules(&b->rules), &b->party,
                                     &b->rules.groups[group], &b->story, &game->event.cursor,
                                     &b->rng)) return false;
  } else if(game->event.active && game->event.cursor.awaitingBattle) {
    if(!begin_story_encounter(&b->encounter, battle_rules(&b->rules), &b->party,
                              b->rules.groups, REV1_GROUPS, &game->event.cursor, !scanning && !game->training.trainingMatch, &b->rng))
      return false;
  } else if(scanning) {
    if(!begin_group_encounter(&b->encounter, battle_rules(&b->rules), &b->party,
                              b->rules.groups, REV1_GROUPS, group, &b->rng)) return false;
  } else if(!begin_field_encounter(&b->encounter, battle_rules(&b->rules), &b->party,
                             b->rules.groups, REV1_GROUPS, group, &b->rng)) return false;
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
    const Enemy *foe = &b->encounter.enemies.slots[i];
    if(!gravity_group(group) && foe->present && !load_enemy_art(&b->art[i], foe->type)) return false;
  }
  if(!field_loss_rule(&b->encounter.lossRule,game->objects.map,game->building,group)) return false;
  int variant = game->event.active ? game->event.cursor.variant : -1;
  unsigned map = game->objects.map;
  b->encounter.cargoCanReturn = cargo_can_return(&b->party,map,game->flags[0]);
  BattleScene scene = select_battle_scene(map,game->field.player.flying,gravity_group(group) && group != 26,variant);
  if(!load_battle_scene(&b->backdrop,scene,map)) return false;
  b->held = game->field.player.facing;
  clear_animations(b);
  b->prompt = (BattlePrompt){.step=group == 26 ? BATTLE_OPTIONS : PROMPT_CLOSED};
  b->arrival = (EncounterArrival){0};
  b->scan = (ScouterScan){0};
  b->overloadFrames = 0;
  b->enemyInfo = false;
  if(scanning) begin_scan(&b->scan,&game->scouter,&b->encounter.enemies);
  b->victory = (VictorySequence){0};
  b->form = (FormScene){0};
  b->awakening = (AwakeningSpeech){0};
  b->runAge = b->runExit = 0;
  b->resolved = b->rejected = b->canUndo = b->failedEscape = false;
  return refresh_card_permissions(&game->inventory,true,b->encounter.group);
}

static bool selectable(const Encounter *battle, unsigned cursor) {
  const CommandMenu *menu = &battle->menu;
  switch(menu->step) {
    case CHOOSE_HERO:
      if(battle->raditz.gohanPending && battle->raditz.phase == RADITZ_FREE)
        return cursor == battle->raditz.goku;
      return cursor < ALLY_SLOTS && menu->heroes[cursor].available &&
             battle->round.allies[cursor].state == UNCOMMITTED;
    case CHOOSE_CARD: return cursor < battle->hand.count;
    case CHOOSE_TECHNIQUE:
      return technique_index(menu->heroes[menu->hero].moves, cursor) != 0;
    case CHOOSE_TARGET:
      return cursor < ENEMY_SLOTS && battle->enemies.slots[enemy_at_column(cursor)].present;
    case CHOOSE_CHARGE: return cursor < 2;
    case CHOOSE_PATIENT: return cursor < ALLY_SLOTS && battle->heroes[cursor].active;
    default: return false;
  }
}

static void move_cursor(Encounter *battle, Facing key) {
  unsigned step = key == FACE_LEFT || key == FACE_UP ? MAX_MOVES-1 : 1;
  unsigned index = battle->menu.cursor;
  for(unsigned i = 0; i < MAX_MOVES; i++) {
    index = (index+step)%MAX_MOVES;
    if(selectable(battle, index)) {
      battle->menu.cursor = index;
      return;
    }
  }
}

/* The panel shows health before both the strike and any follow-up. */
typedef struct {
  uint16_t allies[ALLY_SLOTS], opponents[ENEMY_SLOTS], ki[ALLY_SLOTS];
  uint32_t power[ALLY_SLOTS];
} StartingHealth;

static const TrainingReply *travelling_reply(unsigned opening, const TurnResult *turn) {
  const TrainingReply *reply = training_reply(opening,turn->basicAction);
  unsigned grade = turn->score ? turn->damage.grade : 0;
  return reply && reply->grade == grade ? reply : NULL;
}

static void queue_gravity_strike(FieldGame *game, const StartingHealth *health) {
  FieldBattle *b = &game->battle;
  const Encounter *battle = &b->encounter;
  const Hero *hero = &battle->heroes[0];
  const Enemy *gravity = &battle->enemies.slots[0];
  bool pressed = b->last.actor.side == ENEMY_TURN;
  /* Goku jumps first, then gravity pushes him back down. Other grades
   * and finishing blows still use the short result display. */
  unsigned first = b->melee.openingAction;
  bool reply = pressed && travelling_reply(first,&b->last);
  if(pressed && !reply && b->last.basicAction != 0x71) return;
  if(game->event.cursor.event != 67 || battle->phase != TAKING_TURNS ||
     hero->type != F_GOKU || (!reply && (!b->last.score || b->last.damage.grade != (pressed ? 2 : 3))) ||
     (pressed ? battle->round.allies[0].state != ALREADY_ACTED
              : battle->round.enemies[0].state != READY_TO_ACT)) return;
  if(!load_chase_tiles(&game->pursuit.tiles) || !load_landing_tiles(&b->landing)) return;
  b->melee = (MeleeScene){
    .hero=hero->type, .enemy=gravity->type, .enemyAttacks=pressed, .highJump=b->melee.highJump,
    .trainingAction=b->last.basicAction, .openingAction=first, .grade=b->last.score ? b->last.damage.grade : 0,
    .heroCard=battle->round.allies[0].card, .enemyCard=gravity->card,
    .hp=health->allies[0], .ki=hero->ki, .power=hero->power,
    .enemyHp=health->opponents[0], .enemyMaxHp=gravity->maxHp
  };
  b->gravityFrames = gravity_strike_frames(&b->melee);
}

static bool prepare_melee_stage(FieldGame *game, MeleeMove move, BattleField field,
                                BattleSurface surface, ImpactView view) {
  FieldBattle *b = &game->battle;
  const Terrain *map = &game->terrain.map;
  WorldPoint position = game->field.player.position;
  unsigned x = position.x/256, y = position.y/256;
  if(map->indoors || x >= map->width || y >= map->height) return false;

  if(!melee_has_landing(move)) {
    if(field == EARTH_FIELD) view = surface == SEA_CELL ? EARTH_WATER : EARTH_LAND;
    else if(field == NAMEK_FIELD) view = surface == SEA_CELL ? NAMEK_WATER : NAMEK_LAND;
    else if(field == KAI_FIELD && (move == CLIMBING_STRIKE || move == RISING_KICK ||
                                   move == GUARDED_CLIMB || move == GUARDED_RISE ||
                                   move == LAUNCH_COMBO || move == GUARDED_LAUNCH || melee_is_dodge(move))) view = KAI_PLANET;
  }
  if(view == IMPACT_VIEWS) return false;
  b->landingStage = landing_stage(view,map->layout[y*map->width+x]);
  if(b->landingStage == LANDING_STAGES || !load_chase_tiles(&game->pursuit.tiles) ||
     !load_landing_tiles(&b->landing)) return false;
  return true;
}

static void queue_impact(FieldGame *game, const StartingHealth *health) {
  FieldBattle *b = &game->battle;
  Encounter *battle = &b->encounter;
  Turn actor = b->last.actor;
  if(battle->group == 26 && b->resolved && !b->last.skipped) {
    queue_gravity_strike(game,health);
    return;
  }
  if(!b->resolved || actor.side == ASSIST_TURN || b->last.move.id || b->last.skipped || b->last.grabbed || b->last.struggle ||
     battle->phase == ENEMY_FLED ||
     game->objects.map >= MAP_COUNT || gravity_group(battle->group)) return;
  BattleField field = battleFields[game->objects.map];
  BattleSurface surface = battle_surface(&game->terrain.map,game->field.player.position);
  bool ally = actor.side == ALLY_TURN;
  bool groupKick = battle->targets.count > 1;
  b->basicAction = b->last.basicAction;
  unsigned action = b->basicAction;
  unsigned grade = b->last.damage.grade;
  bool heavy = b->last.score && grade == 4;
  MeleeMove move = melee_move(action,b->last.score != 0,grade);
  if(move == MELEE_MOVES || (game->building >= 0 && !melee_involves_ape(move))) return;
  /* The dive samples the low bit of the first stream at contact.
   * The host still resolves the entire attack before animating it. */
  b->impact = heavy && melee_has_landing(move) ? impact_scene(field,surface,action,b->rng.first%2 != 0)
                    : (ImpactScene){IMPACT_VIEWS,STRAIGHT_DOWN};
  if(b->impact.view != IMPACT_VIEWS) b->impactFrames = IMPACT_FRAMES;
  if(b->last.target >= (ally ? ENEMY_SLOTS : ALLY_SLOTS)) return;
  ImpactView view = b->impact.view;
  bool cave = b->arrival.sparring && grade == 3 &&
              (move == RISING_KICK || (!ally && action == 4 && move == UPWARD_DODGE));
  if(cave) b->landingStage = LANDING_STAGES;
  else if(!melee_involves_ape(move) && !prepare_melee_stage(game,move,field,surface,view)) return;
  unsigned player = ally ? actor.slot : b->last.target;
  unsigned opponent = ally ? b->last.target : actor.slot;
  const Hero *hero = &battle->heroes[player];
  const Enemy *enemy = &battle->enemies.slots[opponent];
  b->allyTarget = !ally;
  if(melee_has_landing(move)) {
    bool cliff = cliff_impact(view);
    if(cliff && !load_cliff_tiles(&b->landing.cliff)) return;
    unsigned fighter = ally ? enemy->type : hero->type;
    b->fallingFighter = fighter;
    b->landingFrames = cliff ? cliff_duration(fighter,!ally) : landing_duration(b->landingStage,fighter,!ally);
    if(!b->landingFrames) return;
  }
  unsigned offset = groupKick && battle->nextTarget > 1 ? next_kick_offset(&b->melee) : 0;
  b->melee = (MeleeScene){
    .cameraOffset=offset, .groupKick=groupKick,
    .cave=!cave ? OUTSIDE_CAVE :
      (ally ? battle->round.enemies[0].state : battle->round.allies[0].state) == READY_TO_ACT ?
      CAVE_OPENING : CAVE_REPLY,
    .move=move, .powerStrike=action == 19 || action == 20, .grade=grade, .damage=b->last.damage.damage, .grounded=!game->field.player.flying,
    .hero=hero->type, .enemy=enemy->type, .enemyAttacks=!ally, .stage=b->landingStage,
    .heroCard=ally ? b->last.accuracy.attacker.card : b->last.accuracy.target.card,
    .enemyCard=ally ? b->last.accuracy.target.card : b->last.accuracy.attacker.card,
    .hp=health->allies[player], .ki=hero->ki, .power=hero->power,
    .enemyHp=health->opponents[opponent], .enemyMaxHp=enemy->maxHp
  };
  if(melee_involves_ape(move)) {
    /* Victory can restore Gohan before his finishing blow plays. */
    b->melee.hero = ally ? b->last.attackerType : b->last.defenderType;
    b->melee.enemy = ally ? b->last.defenderType : b->last.attackerType;
    b->melee.power = health->power[player];
    b->melee.stage = LANDING_STAGES;
  }
  if(!can_draw_melee(&b->melee)) return;
  b->meleeFrames = melee_duration(&b->melee);
  /* A miss or guard leaves both health bars unchanged. Keep the cards
   * on their original sides while the defender takes the initiative. */
  if(b->last.countered) {
    b->counter = b->melee;
    if(cave) b->counter.cave = CAVE_COUNTER;
    b->counter.enemyAttacks = ally;
    b->counter.powerStrike = false;
    b->counter.grade = b->last.reactionDamage.grade;
    b->counter.move = cave ? RISING_KICK : melee_move(0,true,b->counter.grade);
    b->counter.damage = b->last.reactionDamage.damage;
    b->counter.defeated = b->last.reactionHit.defeated;
    if(can_draw_melee(&b->counter)) b->counterFrames = counter_duration(&b->counter);
  }
}

static unsigned intro_duration(const FieldBattle *b) {
  unsigned duration = attack_intro_duration(b->attackPanel);
  if(duration && b->arrival.sparring) return duration+!b->last.move.id+cave_intro_hold(b);
  /* After the hold, Kamehameha and the barrage take eight frames,
   * Shōgekiha and Taiyōken twelve, and melee fourteen. */
  if(duration && (b->beamFrames || b->flareFrames))
    duration = duration-ATTACK_WINDOW_CLEAR+(b->melee.shockwave || b->flareFrames ? 12 : 8);
  return duration;
}

/* Group attacks keep the camera running across targets. Techniques
 * with a solo transformation have their own scene. */
static void prepare_beam_scene(FieldBattle *b, const StartingHealth *health, bool shockwave, bool barrage) {
  const AttackPanel *panel = &b->attackPanel;
  Impact outcome = classify_impact(b->last.score,b->last.damage);
  unsigned player = b->last.actor.slot, opponent = b->last.target;
  b->melee = (MeleeScene){
    .hero=panel->actor, .enemy=panel->target, .stage=b->landingStage,
    .heroCard=b->last.accuracy.attacker.card, .enemyCard=b->last.accuracy.target.card,
    .hp=health->allies[player], .ki=health->ki[player], .power=health->power[player],
    .enemyHp=health->opponents[opponent], .enemyMaxHp=b->encounter.enemies.slots[opponent].maxHp,
    .beamImpact=outcome, .shockwave=shockwave, .barrage=barrage, .barrageHits=b->last.techniqueBonus,
    .grade=b->last.damage.grade, .damage=outcome == DEAL_DAMAGE ? b->last.damage.damage : 0,
    .defeated=b->last.hit.defeated
  };
}

static void queue_intro(FieldGame *game, const StartingHealth *health) {
  FieldBattle *b = &game->battle;
  if(!b->resolved || b->encounter.nextTarget != 1) return;
  bool wave = b->attackPanel.ally && b->last.move.id == MOVE_ENERGY_WAVE;
  if(b->arrival.sparring && !b->last.skipped && (!b->last.move.id || wave)) {
    if(load_chase_tiles(&game->pursuit.tiles) && load_landing_tiles(&b->landing)) {
      b->introFrames = intro_duration(b);
      if(wave) {
        prepare_beam_scene(b,health,false,false);
        b->melee.energyWave = true;
        b->beamFrames = ENERGY_WAVE_FRAMES;
        if(can_draw_beam_flight(&b->melee)) b->beamFlightFrames = beam_flight_duration(&b->melee);
      }
    }
    return;
  }
  if(b->meleeFrames) {
    if(melee_involves_ape(b->melee.move) || b->melee.groupKick || b->melee.stage >= KAI_HOUSE_STAGE) return;
  } else {
    const AttackPanel *panel = &b->attackPanel;
    if(!b->last.move.id || !panel->line || panel->line == 14 ||
       game->building >= 0 || game->objects.map >= MAP_COUNT ||
       gravity_group(b->encounter.group) || b->encounter.targets.count > 1) return;
    unsigned pair[] = {panel->actor,panel->target};
    for(unsigned i = 0; i < 2; i++) {
      if(pair[i] >= REV1_ENEMIES) return;
      FighterSprite sprite = fighter_sprites[pair[i]];
      if(!sprite.colors || !fighter_pose_layout(sprite.sheet,5)) return;
    }
    const Terrain *map = &game->terrain.map;
    WorldPoint position = game->field.player.position;
    unsigned x = position.x/256, y = position.y/256;
    if(map->indoors || x >= map->width || y >= map->height) return;
    BattleField field = battleFields[game->objects.map];
    bool sea = battle_surface(map,position) == SEA_CELL;
    if(field != EARTH_FIELD && field != NAMEK_FIELD) return;
    ImpactView view = field == EARTH_FIELD ? (sea ? EARTH_WATER : EARTH_LAND)
                                           : (sea ? NAMEK_WATER : NAMEK_LAND);
    b->landingStage = landing_stage(view,map->layout[y*map->width+x]);
    if(b->landingStage >= KAI_HOUSE_STAGE || !load_chase_tiles(&game->pursuit.tiles) ||
       !load_landing_tiles(&b->landing)) return;
    if(!panel->ally && ((panel->actor == F_GULDO && b->last.move.id == 33) ||
                        (panel->actor == F_BURTER && b->last.move.id == 40))) {
      unsigned player = b->last.target, opponent = b->last.actor.slot;
      unsigned grade = b->last.damage.grade;
      b->melee = (MeleeScene){
        .move=GINYU_RUSH, .enemyAttacks=true, .stage=b->landingStage,
        .hero=panel->target, .enemy=panel->actor,
        .heroCard=b->last.accuracy.target.card, .enemyCard=b->last.accuracy.attacker.card,
        .hp=health->allies[player], .ki=health->ki[player], .power=health->power[player],
        .enemyHp=health->opponents[opponent], .enemyMaxHp=b->encounter.enemies.slots[opponent].maxHp,
        .grade=!b->last.score ? 0 : grade ? grade : 1
      };
      if(can_draw_melee(&b->melee)) b->meleeFrames = melee_duration(&b->melee);
    }
    bool shockwave = b->last.move.id == 1;
    bool flare = b->last.move.id == 4;
    bool barrage = b->last.move.id == 3;
    if(panel->ally && (shockwave || flare || barrage || b->last.move.id == 5) &&
       fighter_sprites[panel->actor].sheet == SHEET_GOKU) {
      prepare_beam_scene(b,health,shockwave,barrage);
      if(barrage) {
        if(can_draw_beam_flight(&b->melee)) {
          b->beamFrames = barrage_duration(&b->melee);
          b->beamFlightFrames = beam_flight_duration(&b->melee);
        }
      } else if(flare) {
        unsigned sheet = fighter_sprites[panel->target].sheet;
        if(fighter_pose_layout(sheet,0) && fighter_pose_layout(sheet,3) && fighter_pose_layout(sheet,4))
          b->flareFrames = solar_flare_duration(&b->melee,b->last.disableTurns != 0);
      } else {
        b->melee.extendedBeam = !shockwave &&
          uses_extended_impact(b->last.move.id,SHEET_GOKU,b->last.accuracy.attacker.school,
                               panel->target,fighter_sprites[panel->target].sheet);
        b->beamFrames = shockwave ? SHOCKWAVE_FRAMES : KAMEHAMEHA_FRAMES;
        if(can_draw_beam_flight(&b->melee)) {
          b->melee.beamFollowUp = b->last.followedUp;
          b->beamFlightFrames = beam_flight_duration(&b->melee);
        }
      }
    }
  }
  b->introFrames = intro_duration(b);
}

typedef enum { NORMAL_TURN, SHOCKWAVE_CONTINUATION, AUTO_GRAVITY_CARD } TurnStart;

static bool execute_turn(FieldGame *game, TurnStart start) {
  FieldBattle *b = &game->battle;
  /* A manual round may have dialogue between the last card and the
   * first attack. Don't roll initiative until the dialogue is over. */
  if(game->event.intro.pendingScript) {
    unsigned script = game->event.intro.pendingScript;
    game->event.intro.pendingScript = 0;
    return show_battle_dialogue(game, script);
  }
  /* Sample the two streams in a fixed order until the animation clock
   * can supply the individual impact and reaction timings. */
  TurnInput input = {.frame=game->tick, .accuracy=b->rng.first, .blockReactions=gravity_group(b->encounter.group)};
  if(game->building < 0 && game->objects.map < MAP_COUNT) {
    input.field = battleFields[game->objects.map];
    input.surface = battle_surface(&game->terrain.map,game->field.player.position);
    input.flying = game->field.player.flying;
    /* From action selection to the reaction the coastal kick takes
     * about 44,483 first-stream draws and Taiyōken takes 4,912.
     * The first draw is taken below.
     * Resolve the interval up front so skipping the scene keeps the result. */
    if(input.field == EARTH_FIELD && input.surface == SEA_CELL && input.flying) {
      input.diveWaits = 44483-1;
      if(start == SHOCKWAVE_CONTINUATION) input.diveAccuracyWaits = 5731;
      /* $05:B7AC to $05:AF84, then to the hit check at $05:B5E3. */
      input.shockwaveWaits = 220+4912;
      input.shockwaveFollowWaits = 22542;
      input.barrageWaits = 220+5038;
      input.flareWaits = 4912-1;
    }
  }
  bool lesson = b->encounter.group == 26;
  if(lesson) {
    /* The lesson has no reaction rolls. Sample accuracy after initiative
     * and targeting, which can consume the first stream independently. */
    input.surface = 0;
    /* Auto-play enters immediately and keeps its shorter timing path. */
    input.lessonCardSlide = start != AUTO_GRAVITY_CARD;
    if(b->encounter.round.allies[0].state == ALREADY_ACTED &&
       b->encounter.round.enemies[0].state == READY_TO_ACT)
      input.lessonOpening = b->melee.openingAction;
    else if(b->encounter.round.allies[0].state != ALREADY_ACTED) b->melee.openingAction = 0;
    input.lessonActionWaits = game->event.lesson.shortWait ? 220 : 221;
  } else if(b->arrival.sparring) {
    input.sparring = true;
    input.effect = input.counter = b->rng.second;
    input.followUp = b->rng.first;
  } else {
    input.effect = next_random(&b->rng.second);
    input.followUp = next_random(&b->rng.first);
    input.counter = next_random(&b->rng.second);
  }
  StartingHealth health;
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    const Hero *hero = &b->encounter.heroes[i];
    health.allies[i] = hero->hp;
    health.ki[i] = hero->ki;
    health.power[i] = hero->power;
  }
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) health.opponents[i] = b->encounter.enemies.slots[i].hp;
  unsigned previousTypes[ENEMY_SLOTS];
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) previousTypes[i] = b->encounter.enemies.slots[i].type;
  unsigned frog = find_support_card(&game->inventory,CARD_FROG);
  input.frogAvailable = frog < game->inventory.count;
  if(!play_turn(&b->encounter, &b->rng, input, &b->last)) return false;
  if(lesson && b->last.actor.side != ROUND_OVER) {
    /* Estimated from $05:899C to the next $05:B20E. A miss skips
     * the damage display. Resolve it here even when skipping playback. */
    bool hit = classify_impact(b->last.score,b->last.damage) == DEAL_DAMAGE;
    bool goku = b->last.actor.side == ALLY_TURN;
    if(goku) b->melee.highJump = !(b->last.basicAction & 2);
    unsigned waits = goku ? 9835 : 10862;
    if(hit && game->event.lesson.shortWait) waits = goku ? 9837 : 11550;
    else if(hit) waits = goku ? 10603 : 11548;
    if(input.lessonCardSlide && hit && goku && b->last.basicAction >= 0x74 && b->last.damage.grade == 3) {
      b->melee.openingAction = b->last.basicAction;
      /* Waits through the four travelling finishes, in action order. */
      static const unsigned finishWaits[] = {15564,10565,13348,17792};
      waits = finishWaits[(b->last.basicAction-0x74)/2];
      if(b->last.basicAction == 0x7a) {
        /* The final wait before initiative loses its second repeat. */
        waits--;
        next_random(&b->rng.first);
        next_random(&b->rng.second);
      }
    }
    const TrainingReply *reply = travelling_reply(input.lessonOpening,&b->last);
    if(reply) advance_training_wait(&b->rng,reply->finish);
    else advance_waits(&b->rng,waits);
  }
  if(b->last.frogUsed && !discard_support_card(&game->inventory,frog)) return false;
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
    const Enemy *foe = &b->encounter.enemies.slots[i];
    if(foe->present && foe->type != previousTypes[i] && !load_enemy_art(&b->art[i],foe->type))
      return false;
  }
  b->resolved = b->last.actor.side != ROUND_OVER;
  b->gohanChangeFrames = b->last.greatApe ? GOHAN_CHANGE_FRAMES : 0;
  b->attackStart = game->tick;
  if(b->last.rememberedAllies) {
    const Terrain *map = &game->terrain.map;
    WorldPoint at = game->field.player.position;
    unsigned x = at.x/256, y = at.y/256;
    unsigned page = x < map->width && y < map->height ? map->layout[y*map->width+x] : 0;
    b->landingStage = landing_stage(input.surface == SEA_CELL ? NAMEK_WATER : NAMEK_LAND,page);
    if(!load_chase_tiles(&game->pursuit.tiles) || !load_landing_tiles(&b->landing)) return false;
    b->awakening = (AwakeningSpeech){.line=ACCUSE_FRIEZA,.remaining=b->last.rememberedAllies};
    return true;
  }
  if(b->last.retreated || b->last.intercepted) return true;
  b->attackPanel = (AttackPanel){b->last.announcement,b->last.attackerType,
    b->last.defenderType,b->last.factor,b->last.actor.side == ALLY_TURN,0,b->last.names};
  b->melee.cave = false;
  b->melee.beamFollowUp = false;
  queue_impact(game,&health);
  if(b->last.move.id == 0x40 && b->last.transformed && b->last.actor.side == ENEMY_TURN)
    b->copyFrames = copy_man_duration(b->encounter.enemies.slots[b->last.actor.slot].type);
  if(!b->copyFrames) queue_intro(game,&health);
  /* Estimated draws from accuracy to the reward roll on the
   * airborne coastal route. One full wait was sampled above. */
  if(input.field == EARTH_FIELD && input.surface == SEA_CELL && input.flying &&
     b->beamFlightFrames && b->melee.defeated && b->encounter.phase == VICTORY) {
    if(b->melee.shockwave) {
      advance_waits(&b->rng,23579-1);
      next_random(&b->rng.second);
    }
    if(b->melee.barrage) {
      advance_waits(&b->rng,45918-1);
      next_random(&b->rng.first);
    }
  }
  /* $05:8BA4 sends the attacking fighter to the close-up on a follow-up.
   * Actions $51, $36 and $37 take separate animation paths. */
  unsigned action = b->last.move.id ? b->last.move.id+0x1f : 0;
  if(b->last.followedUp && action != 0x51 && action != 0x36 && action != 0x37) {
    Turn actor = b->last.actor;
    unsigned fighter = actor.side == ALLY_TURN ? b->encounter.heroes[actor.slot].type :
                                                b->encounter.enemies.slots[actor.slot].type;
    b->closeUp = battle_flyer(fighter);
    if(b->closeUp != FLYER_COUNT) {
      b->closeUpFrames = FOLLOW_UP_FRAMES;
      if(b->beamFlightFrames) b->closeUpFrames += BEAM_TO_CLOSE_UP;
    }
    /* Fighters without a close-up start directly on the rushing shot. */
    unsigned slot = b->last.target;
    bool enemy = actor.side == ENEMY_TURN;
    if((!action || b->beamFlightFrames) && b->last.reactionDamage.grade >= 2 && slot < (enemy ? ALLY_SLOTS : ENEMY_SLOTS)) {
      unsigned target = enemy ? b->encounter.heroes[slot].type : b->encounter.enemies.slots[slot].type;
      if(can_draw_follow_rush(fighter,target)) {
        b->rush = (FollowRush){.actor=fighter,.target=target,.damage=b->last.reactionDamage.damage,
          .enemyAttacks=enemy,.defeated=b->last.reactionHit.defeated,
          .source=!b->beamFlightFrames ? AFTER_MELEE : b->melee.shockwave ? AFTER_SHOCKWAVE : AFTER_KAMEHAMEHA};
        if(b->melee.cave) b->rush.source = AFTER_CAVE_KICK;
        b->rushFrames = follow_rush_duration(&b->rush);
        /* After the coastal knockout the first stream advances once
         * on its own. The close-up, rush and victory text then run
         * for about 31,100 waits before the card drop at $05:B131. */
        if(input.diveWaits && b->last.basicAction == 3 && b->landingFrames &&
           b->closeUpFrames && b->rush.defeated && b->encounter.phase == VICTORY) {
          next_random(&b->rng.first);
          advance_waits(&b->rng,31100);
        }
        /* $05:BB37 to $05:B131 after Shōgekiha chains into a rush. */
        if(input.shockwaveFollowWaits && b->rush.source == AFTER_SHOCKWAVE &&
           b->rush.defeated && b->encounter.phase == VICTORY) {
          advance_waits(&b->rng,31332);
          next_random(&b->rng.first);
          next_random(&b->rng.second);
        }
      }
    }
  }
  /* The ROM keeps the combatants' old HP and Ki in the party records
   * until the player dismisses the knockout. */
  if(b->beamFlightFrames && b->melee.energyWave && b->melee.defeated) {
    Hero *hero = &b->encounter.heroes[b->last.actor.slot];
    b->pendingCaveHit = true;
    b->pendingKi = hero->ki;
    hero->ki = b->melee.ki;
    b->encounter.enemies.slots[b->last.target].hp = b->melee.enemyHp;
  }
  if(b->meleeFrames && b->melee.cave && (!b->last.countered || b->counterFrames) &&
     (!b->last.followedUp || b->rushFrames) && b->encounter.phase == TAKING_TURNS) {
    b->pendingCaveHit = true;
    if(b->last.countered && b->melee.enemyAttacks) b->encounter.enemies.slots[b->last.actor.slot].hp = b->melee.enemyHp;
    else if(b->last.countered) b->encounter.heroes[b->last.actor.slot].hp = b->melee.hp;
    else if(b->melee.enemyAttacks) b->encounter.heroes[b->last.target].hp = b->melee.hp;
    else b->encounter.enemies.slots[b->last.target].hp = b->melee.enemyHp;
  }
  return true;
}

static bool ordinary_win(const FieldGame *game) {
  const Encounter *battle = &game->battle.encounter;
  return battle->phase == VICTORY && !game->event.active && !game->training.trainingMatch &&
         battle->group != 111 && !gravity_group(battle->group);
}

/* $05:8F47 stops at 24 cards. A full bag bypasses the remaining
 * rewards without opening the replacement menu used by shops. */
static void collect_cards(FieldGame *game, CardDrops *drops, unsigned limit) {
  for(unsigned i = 0; i < CARD_DROP_SLOTS && limit; i++) {
    unsigned type = drops->cards[i];
    if(type == NO_CARD_DROP) continue;
    if(give_support_card(&game->inventory,support_attributes,type,game->battle.encounter.group)
       != SUPPORT_ADDED) break;
    drops->cards[i] = NO_CARD_DROP;
    limit--;
  }
}

static void start_victory(FieldGame *game, bool afterRush) {
  if(!ordinary_win(game)) return;
  FieldBattle *b = &game->battle;
  const Encounter *battle = &b->encounter;
  unsigned living = 0, leader = 0;
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    if(!hero_available(&battle->heroes[i])) continue;
    if(!living) leader = battle->heroes[i].type;
    living++;
  }
  if(!living) return;
  VictorySequence *v = &b->victory;
  *v = (VictorySequence){.start=9,.fast=UINT32_MAX};
  if(b->melee.move == SHORT_FALL && b->melee.defeated && !afterRush) {
    leader = b->melee.hero;
    v->backdrop = SPLASH_VICTORY;
    v->blink = 2;
  } else if(afterRush) {
    v->backdrop = RUSH_VICTORY;
    v->blink = b->rush.source == AFTER_SHOCKWAVE ? 7 : b->rush.source == AFTER_MELEE ? 11 : 12;
  } else {
    v->backdrop = b->melee.barrage ? BARRAGE_VICTORY : b->melee.shockwave ? SHOCKWAVE_VICTORY : BEAM_VICTORY;
    v->blink = b->melee.barrage ? 4 : b->melee.shockwave ? 10 : 1;
  }
  v->pages[v->count++] = (VictoryPage){living == 1 ? SOLO_WIN : TEAM_WIN,leader,0,0,game->messageSpeed};
  v->pages[v->count++] = (VictoryPage){EXPERIENCE_WON,leader,battle->rewards.experience,0,game->messageSpeed};
  v->pending = victory_cards(battle->group,b->rng.first);
  unsigned held = game->inventory.count;
  for(unsigned i = 0; i < CARD_DROP_SLOTS && held < SUPPORT_CAPACITY; i++)
    if(v->pending.cards[i] < SUPPORT_TYPES) {
      v->pages[v->count++] = (VictoryPage){CARD_WON,leader,v->pending.cards[i],0,game->messageSpeed};
      held++;
    }
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    const Hero *hero = &battle->heroes[i];
    if(hero_available(hero) && hero->type != F_VEGETA74 && hero->level > b->party.heroes[i].level)
      v->pages[v->count++] = (VictoryPage){LEVEL_REACHED,hero->type,hero->level,i,game->messageSpeed};
  }
}

static bool advance_victory(FieldGame *game, bool confirm) {
  VictorySequence *v = &game->battle.victory;
  unsigned tick = ++v->elapsed;
  /* The coastal Shōgekiha capture holds at zero brightness for an
   * extra frame before the normal map reload interval. */
  if(v->fade) return tick >= v->fade+15+(v->backdrop == SHOCKWAVE_VICTORY);
  VictoryPage page = v->pages[v->index];
  /* $1D:8AA2 adds the card ten frames before its first glyph. */
  if(page.line == CARD_WON && tick+10 == v->start) collect_cards(game,&v->pending,1);
  if(v->clear) {
    if(tick == v->clear) {
      v->clear = 0;
      v->fast = UINT32_MAX;
      if(v->index+1 == v->count) {
        v->start = UINT32_MAX;
        v->fade = tick + (page.line == LEVEL_REACHED ? 17-page.slot : 19);
      } else {
        VictoryPage next = v->pages[++v->index];
        if(next.line == LEVEL_REACHED) {
          /* $05:8FAE scans one slot per frame, resuming after the
           * last announcement even when the next slot is empty. */
          unsigned scan = page.line == LEVEL_REACHED ? 19-page.slot : 21;
          v->start = tick + scan + next.slot;
          v->blink = (v->blink+1)%16;
        } else v->start = tick + (next.line == EXPERIENCE_WON ? 18 : 17);
      }
    }
  } else if(confirm && tick >= v->start) {
    unsigned age = tick-v->start;
    if(age+1 >= victory_frames(page,v->fast)) v->clear = tick+2;
    else if(v->fast == UINT32_MAX) v->fast = age+2;
  }
  return false;
}

static bool continues_after_shockwave(const FieldBattle *b) {
  return b->melee.shockwave && !b->melee.beamFollowUp && !b->counterFrames &&
         b->melee.beamImpact == DEAL_DAMAGE && b->encounter.phase == TAKING_TURNS;
}

/* The result window closes straight into the next turn. The clouds
 * retain the last horizontal position of the speed lines. */
static bool after_shockwave(FieldGame *game) {
  FieldBattle *b = &game->battle;
  bool coast = b->melee.stage == EARTH_SEA_STAGE && game->field.player.flying;
  if(coast) advance_waits(&b->rng,1540-1);
  if(!execute_turn(game,SHOCKWAVE_CONTINUATION)) return false;
  if(b->introFrames && b->meleeFrames && b->last.actor.side == ALLY_TURN) {
    b->melee.cameraOffset = (58*16)%512;
    b->melee.view = REUSED_VIEW;
    if(!b->attackPanel.line) b->attackPanel.line = b->last.announcement = NEXT_ATTACK;
    b->attackStart--;
    b->introFrames = intro_duration(b)-1;
    if(coast && b->melee.move == SHORT_FALL && b->last.hit.defeated && ordinary_win(game)) {
      b->melee.defeated = true;
      b->meleeFrames = melee_duration(&b->melee);
      /* Accuracy at $05:B5E3 to the drop at $05:B131. */
      advance_waits(&b->rng,23918);
    }
  }
  return true;
}

/* The rush ends at the command screen reload. Piccolo draws while
 * the screen is blank. The player draw reads the reset display clock
 * after the cave has faded back in. */
static bool start_sparring_deal(FieldGame *game) {
  FieldBattle *b = &game->battle;
  /* These two transfers have measured polling counts. */
  if(b->last.countered || b->last.followedUp) {
    advance_waits(&b->rng,b->last.countered ? 23928 : 32103);
    next_random(&b->rng.second);
  }
  if(!execute_turn(game,NORMAL_TURN)) return false;
  if(b->encounter.phase != NEED_CARDS) return true;
  b->resolved = b->canUndo = false;
  b->prompt = (BattlePrompt){.step=BATTLE_OPTIONS};
  b->sparringDeal = 1;
  return true;
}

static bool advance_sparring_deal(FieldBattle *b) {
  unsigned tick = ++b->sparringDeal;
  Encounter *battle = &b->encounter;
  if(tick == SPAR_ENEMY_DEAL)
    return deal_enemy_cards(&battle->enemies,battle->rules.catalog,&b->rng);
  if(tick == SPAR_REFILL) {
    advance_waits(&b->rng,10735);
    return finish_round_deal(battle,&b->rules.deck,&b->rng,tick-SPAR_CLOCK_RESET);
  }
  if(tick == SPAR_COMMANDS) {
    advance_waits(&b->rng,4681);
    next_random(&b->rng.second);
    next_random(&b->rng.second);
    b->sparringDeal = 0;
  }
  return true;
}

static bool advance_finisher(FieldGame *game, bool rush, bool confirm) {
  FieldBattle *b = &game->battle;
  if(rush) {
    if(!advance_follow_rush(&b->rush,&b->rushFrames,confirm)) return false;
    if(b->rushFrames <= 2) finish_cave_hit(b);
    if(!b->rushFrames && b->rush.defeated) start_victory(game,true);
    else if(!b->rushFrames && b->rush.source == AFTER_CAVE_KICK &&
            b->encounter.phase == TAKING_TURNS &&
            b->encounter.round.allies[0].state == ALREADY_ACTED &&
            b->encounter.round.enemies[0].state == ALREADY_ACTED)
      return start_sparring_deal(game);
  } else {
    if(!advance_beam_flight(&b->melee,&b->beamFlightFrames,confirm)) return false;
    if(b->melee.energyWave && b->melee.dismissTick && b->beamFlightFrames <= 3) finish_cave_hit(b);
    if(!b->beamFlightFrames && b->melee.defeated) start_victory(game,false);
    else if(!b->beamFlightFrames && continues_after_shockwave(b))
      return after_shockwave(game);
  }
  return true;
}

/* Only the visible shot accepts input. Preserve its current frame
 * when the faster printer shortens the remaining time. */
static bool accelerate_message(FieldGame *game, unsigned now) {
  FieldBattle *b = &game->battle;
  if(b->introFrames) {
    unsigned tick = now-b->attackStart;
    unsigned hold = cave_intro_hold(b);
    if(tick < hold || !accelerate_attack_panel(&b->attackPanel,tick-hold)) return false;
    if(b->melee.view == REUSED_VIEW) b->melee.view = FAST_REUSED_VIEW;
    b->introFrames = intro_duration(b)-tick;
    return true;
  }
  if(b->meleeFrames) {
    unsigned tick = melee_duration(&b->melee)-b->meleeFrames+1;
    if(!accelerate_kick_message(&b->melee,tick)) return false;
    b->meleeFrames = melee_duration(&b->melee)-tick;
    return true;
  }
  if(b->flareFrames) return accelerate_solar_flare(&b->melee,b->last.disableTurns != 0,&b->flareFrames);
  if(b->beamFrames) return false;
  if(b->beamFlightFrames) return advance_finisher(game,false,true);
  if(b->sceneLoadFrames || b->impactFrames || b->landingFrames || b->closeUpFrames) return false;
  if(b->rushFrames) return advance_finisher(game,true,true);
  if(b->counterFrames) {
    unsigned tick = counter_duration(&b->counter)-b->counterFrames+1;
    if(!accelerate_counter_message(&b->counter,tick)) return false;
    b->counterFrames = counter_duration(&b->counter)-tick;
    return true;
  }
  return false;
}

unsigned training_escape_text(const FieldGame *game, TextPage *page, unsigned tick) {
  const FieldBattle *b = &game->battle;
  MessageBuffer encoded;
  if(!encode_message(&encoded,message_text(7,4))) return 0;
  TextMessage text = {{encoded.bytes,encoded.size},12,23,false};
  return print_text_speed(page,text,NULL,tick,b->runFast,game->messageSpeed);
}

static bool advance_field_battle(FieldGame *game, FieldControls controls) {
  FieldBattle *b = &game->battle;
  Encounter *battle = &b->encounter;
  bool lessonReturn = b->gravityFrames == 1 && b->melee.enemyAttacks &&
                      !controls.interact && !controls.leave;
  if(b->gravityFrames) {
    /* execute_turn already accounted for waits during the animation. */
    if(!controls.interact && !controls.leave && --b->gravityFrames) return true;
    b->gravityFrames = 0;
    controls.interact = true;
  }
  game->tick++;
  if(b->sparringDeal) return advance_sparring_deal(b);
  if(b->sparringReturn) {
    if(!controls.interact && !controls.leave && --b->sparringReturn) return true;
    b->sparringReturn = 0;
    /* Last result sample to the next action at $05:B7AC. */
    advance_waits(&b->rng,123);
    if(!b->melee.enemyAttacks) next_random(&b->rng.first);
    return execute_turn(game,NORMAL_TURN);
  }
  if(b->runAge) {
    b->runAge++;
    if(!b->runExit) {
      if(!controls.interact || b->runAge < RUN_MESSAGE_START) return true;
      TextPage page = {0};
      unsigned duration = training_escape_text(game,&page,b->runAge-RUN_MESSAGE_START);
      if(!duration) return false;
      if(b->runAge < RUN_MESSAGE_START+duration) {
        if(b->runFast == UINT32_MAX) b->runFast = b->runAge-RUN_MESSAGE_START+2;
        return true;
      }
    }
    if(++b->runExit == RUN_FINE) {
      if(!flee_battle_training(&game->training)) return false;
      game->balance = game->training.balance;
    }
    if(b->runExit <= RUN_FADE_HOLD+MAP_FADE_FRAMES) return true;
    b->runAge = b->runExit = 0;
    b->prompt = (BattlePrompt){0};
    if(!return_to_field(battle,&b->party,&b->rules.deck,&b->rng,game->tick)) return false;
    return finish_field_training(game,PARTY_ESCAPED);
  }
  if(b->awakening.line) {
    if(!controls.leave && b->awakening.line == SHOUT_FRIEZA &&
       game->tick-b->attackStart == AWAKENING_HOLD) {
      game->soundCue = CUE_AWAKENING;
      b->awakeningSound = true;
    }
    if(controls.leave) b->awakening.line = 0;
    else if(controls.interact) {
      advance_awakening(&b->awakening);
      b->attackStart = game->tick;
    }
    if(b->awakening.line) return true;
    if(b->awakeningSound) {
      game->soundCue = CUE_END_AWAKENING;
      b->awakeningSound = false;
    }
    b->resolved = false;
    controls.interact = true;
  }
  if(b->victory.count) {
    if(!controls.leave && !advance_victory(game,controls.interact)) return true;
    b->resolved = false;
    controls.interact = true;
  }
  /* Damage has already been resolved. Watching or skipping this sequence
   * consumes no combat rolls. Confirm keeps its usual advance behavior. */
  if(b->introFrames || b->copyFrames || b->flareFrames || b->beamFrames || b->beamFlightFrames || b->meleeFrames || b->impactFrames || b->landingFrames ||
     b->closeUpFrames || b->rushFrames || b->counterFrames) {
    if(!b->introFrames && b->meleeFrames && b->melee.defeated && !controls.leave &&
       advance_splash_defeat(&b->melee,&b->meleeFrames,controls.interact)) {
      if(!b->meleeFrames) start_victory(game,false);
      return true;
    }
    if(controls.interact && !controls.leave && accelerate_message(game,game->tick)) return true;
    if(controls.interact || controls.leave) {
      if(b->beamFrames || b->beamFlightFrames || b->flareFrames || b->copyFrames || b->meleeFrames ||
         b->impactFrames || b->landingFrames)
        game->soundCue = CUE_STOP;
      bool next = b->beamFlightFrames && continues_after_shockwave(b);
      finish_cave_hit(b);
      clear_animations(b);
      if(next) return after_shockwave(game);
    } else if(b->introFrames) b->introFrames--;
    else if(b->copyFrames) {
      unsigned model = battle->enemies.slots[b->last.actor.slot].type;
      b->copyFrames--;
      unsigned tick = copy_man_duration(model)-b->copyFrames;
      if(tick == 100) game->soundCue = CUE_AWAKENING;
      if(b->copyFrames == 100) game->soundCue = CUE_END_AWAKENING;
    } else if(b->flareFrames) {
      b->flareFrames--;
      if(solar_flare_duration(&b->melee,b->last.disableTurns != 0)-b->flareFrames == 87)
        game->soundCue = CUE_SOLAR_FLARE;
    } else if(b->beamFrames) {
      b->beamFrames--;
      if(b->melee.energyWave) {
        unsigned age = ENERGY_WAVE_FRAMES-b->beamFrames;
        if(age == 88) game->soundCue = CUE_APE_ROAR; /* Shared charge sound $1B. */
        if(age == 155) game->soundCue = CUE_BARRAGE_CAST;
      }
      if(b->melee.barrage)
        game->soundCue = barrage_sound(&b->melee,
                          barrage_duration(&b->melee)-b->beamFrames);
      if(b->melee.shockwave && SHOCKWAVE_FRAMES-b->beamFrames == 108)
        game->soundCue = CUE_SHOCK_CHARGE;
      if(!b->melee.energyWave && !b->melee.shockwave && !b->melee.barrage) {
        SoundCue cue = kamehameha_sound(KAMEHAMEHA_FRAMES-b->beamFrames);
        if(cue != CUE_SILENT) game->soundCue = cue;
      }
    } else if(b->beamFlightFrames) {
      unsigned age = beam_flight_duration(&b->melee)-b->beamFlightFrames+1;
      if(b->melee.energyWave) {
        if(age == 3) game->soundCue = CUE_BARRAGE_FLIGHT;
        if(age == 92 && b->melee.beamImpact == DEAL_DAMAGE) game->soundCue = CUE_BEAM_HIT;
      } else if(b->melee.barrage) {
        game->soundCue = barrage_sound(&b->melee,
                          barrage_duration(&b->melee)+age);
      } else if(b->melee.extendedBeam) {
        game->soundCue = extended_beam_sound(&b->melee,age);
      } else if(!b->melee.shockwave) {
        if(age == 91) game->soundCue = CUE_STOP;
        if(age == 118 && b->melee.beamImpact == DEAL_DAMAGE) game->soundCue = CUE_BEAM_HIT;
      } else if(b->melee.shockwave) {
        if(age == 58) game->soundCue = CUE_STOP;
        if(age == 60 && b->melee.beamImpact == DEAL_DAMAGE) game->soundCue = CUE_SHOCK_HIT;
      }
      return advance_finisher(game,false,false);
    } else if(b->sceneLoadFrames) {
      if(!--b->sceneLoadFrames && b->impactFrames && cliff_impact(b->impact.view))
        game->soundCue = CUE_STOP;
    } else if(b->meleeFrames) {
      game->soundCue = melee_sound(&b->melee,melee_duration(&b->melee)-b->meleeFrames+1);
      b->meleeFrames--;
      if(b->meleeFrames == 2 && !b->rushFrames && !b->counterFrames) finish_cave_hit(b);
      if(!b->meleeFrames && b->melee.cave && b->closeUpFrames)
        b->sceneLoadFrames = 16;
      if(!b->meleeFrames && b->melee.cave && battle->phase == TAKING_TURNS &&
         !b->closeUpFrames && !b->rushFrames && !b->counterFrames) {
        /* The arena reloads between actions without another command. */
        BattleRound *round = &battle->round;
        if((b->melee.enemyAttacks ? round->allies[0].state : round->enemies[0].state) == READY_TO_ACT)
          b->sparringReturn = SPAR_RETURN;
        else if(round->allies[0].state == ALREADY_ACTED && round->enemies[0].state == ALREADY_ACTED)
          return start_sparring_deal(game);
      } else if(!b->meleeFrames && b->impactFrames && b->landingFrames) {
        /* Entering Mode 7 blanks the screen for the graphics transfer.
         * Loading the cliff takes six fewer frames than the beach. */
        if(b->impact.view == EARTH_WATER) b->sceneLoadFrames = 33;
        if(cliff_impact(b->impact.view)) b->sceneLoadFrames = 27;
      }
    } else if(b->impactFrames) {
      bool cliff = cliff_impact(b->impact.view);
      b->impactFrames--;
      unsigned age = IMPACT_FRAMES-b->impactFrames;
      if(cliff && age == 1) game->soundCue = CUE_DIVE;
      if(cliff && age == 53) game->soundCue = CUE_CRASH;
      if(!b->impactFrames && b->landingFrames && (cliff || b->impact.view == EARTH_WATER))
        b->sceneLoadFrames = 31;
    } else if(b->landingFrames) {
      if(cliff_impact(b->impact.view)) {
        unsigned age = cliff_duration(b->fallingFighter,b->allyTarget)-b->landingFrames+1;
        bool early = b->allyTarget && (b->melee.move == BODY_CHARGE || b->melee.move == DOUBLE_STRIKE);
        if(age == 5u-early) game->soundCue = CUE_STOP;
        if(age == 20u-early) game->soundCue = CUE_CRASH;
      }
      if(!--b->landingFrames && b->closeUpFrames && b->impact.view == EARTH_WATER)
        b->sceneLoadFrames = 16;
    } else if(b->closeUpFrames) {
      if(!--b->closeUpFrames && b->rushFrames && (b->rush.source == AFTER_MELEE || b->rush.source == AFTER_CAVE_KICK))
        b->sceneLoadFrames = 22;
    } else if(b->rushFrames) return advance_finisher(game,true,false);
    else {
      b->counterFrames--;
      if(b->counterFrames == 2) finish_cave_hit(b);
      if(!b->counterFrames && b->counter.cave && battle->phase == TAKING_TURNS)
        return start_sparring_deal(game);
    }
    if(!controls.interact) return true;
  } else if(controls.interact && !controls.leave && b->resolved && b->last.move.id &&
            b->attackPanel.line && accelerate_attack_panel(&b->attackPanel,game->tick-b->attackStart)) {
    return true;
  }
  if(dende_command(battle)) {
    bool moved = controls.direction != FACE_NONE && controls.direction != b->held;
    b->held = controls.direction;
    if(battle->menu.step == DENDE_HEALING) {
      tick_dende(battle);
    } else if(controls.leave) {
      cancel_dende(battle);
    } else if(controls.interact) {
      game->soundCue = CUE_CONFIRM;
      if(!battle_confirm(battle,battle->menu.cursor)) return false;
    } else if(moved && battle->menu.step == CHOOSE_PATIENT &&
              (controls.direction == FACE_UP || controls.direction == FACE_DOWN)) {
      move_cursor(battle,controls.direction);
      game->soundCue = CUE_MOVE;
    }
    return true;
  }
  if(!controls.interact && !controls.autoFight && !controls.escape) advance_wait(&b->rng);
  bool moved = controls.direction != FACE_NONE && controls.direction != b->held;
  b->held = controls.direction;
  if(battle->phase != ENTER_COMMANDS) {
    if(!controls.interact) return true;
    if(battle->phase == TAKING_TURNS) {
      if(!execute_turn(game,NORMAL_TURN)) return false;
      if(battle->phase != NEED_CARDS) return true;
    }
    if(battle->phase == NEED_CARDS) {
      b->resolved = b->canUndo = false;
      if(game->event.active && game->event.cursor.event == 17) {
        FieldEvent *event = &game->event;
        InvasionCue cue = invasion_interlude(&event->cursor, battle->roundCounter+1u, game->flags);
        if(cue.join) {
          /* Preserve live HP and Ki. Goku must be in the roster before
           * the next deal creates the list of selectable fighters. */
          memcpy(b->party.heroes, battle->heroes, sizeof battle->heroes);
          if(!apply_story_battle_state(&b->story, &b->party,
               (StoryCommand){.op=STORY_RETURN_LEADER}, &event->partyCount, NULL)) return false;
          memcpy(battle->heroes, b->party.heroes, sizeof battle->heroes);
          battle->basePower = b->story.basePowers[PATH_GOKU];
          battle->startingAllies++;
          game->look.playerArt = game->look.playerKind = PATH_GOKU;
        }
        event->cast.visible[0] = false;
        if(cue.script != NO_DIALOGUE) {
          StoryCommand portrait = invasion_portrait(cue.script);
          return show_screen_actor(&event->cast, &game->actors, portrait) &&
                 load_screen_tiles(event->intro.sprites.tiles, portrait, 0) &&
                 show_battle_dialogue(game, cue.script);
        }
        if(cue.endBattle) {
          /* Vegeta is still alive. The story resumes without victory rewards. */
          b->party.hand = battle->hand;
          refill_hand(&b->party.hand, &b->rules.deck, &b->rng, game->tick);
          battle->phase = NO_BATTLE;
          return resolve_story_battle(&event->cursor, true);
        }
      }
      if(game->event.active && goku_recovery_due(&game->event.cursor, battle))
        return start_goku_recovery(game);
      if(battle->group == 87 && game->event.rounds < 255) game->event.rounds++;
      if(battle->group == 26 && ++game->event.rounds >= game->event.gravity.roundLimit) {
        battle->phase = DEFEAT;
        return true;
      }
      if(battle->group == 26) {
        /* The return to the hill finishes the interrupted wait. */
        unsigned opening = b->melee.enemyAttacks ? b->melee.openingAction : 0;
        const TrainingReply *reply = training_reply(opening,b->melee.trainingAction);
        unsigned repeats = reply ? reply->dealRepeats : 2;
        while(repeats--) next_random(&b->rng.second);
      }
      bool emptyLesson = battle->group == 26 && !battle->hand.count;
      unsigned waits = emptyLesson ? 10832 : 0;
      if(!deal_next_round(battle, &b->rules.deck, &b->rng, waits, game->tick)) return false;
      if(gravity_group(battle->group)) {
        if(battle->group == 26) b->trainingTime++;
        battle->menu.step = CHOOSE_CARD;
        if(battle->group == 26) b->prompt = (BattlePrompt){.step=BATTLE_OPTIONS,.lessonReturn=lessonReturn};
      }
      return true;
    }
    if(game->event.active && game->event.cursor.event == 52 && battle->group == 87) {
      /* Nail stalls Frieza. Either battle result resumes the scene. */
      b->party.heroes[0] = battle->heroes[0];
      b->party.hand = battle->hand;
      refill_hand(&b->party.hand, &b->rules.deck, &b->rng, game->tick);
      battle->phase = NO_BATTLE;
      return finish_solo_battle(&game->event.cursor, &game->training, &game->field,
                                game->event.soloBattle) &&
             stage_nail_cast(&game->event.cursor, &game->event.cast, b->party.heroes, game->flags);
    }
    if(game->event.active && game->event.cursor.event == 50 && battle->group == 81 &&
       (battle->phase == BODY_CHANGED || battle->phase == DEFEAT)) {
      unsigned group = ginyu_rematch(&b->party, game->flags, battle->phase == BODY_CHANGED);
      if(!group) return false;
      game->event.cursor.group = group;
      game->field.player.position = (WorldPoint){1976,856};
      game->field.camera.position = (WorldPoint){1848,736};
      battle->phase = NO_BATTLE;
      /* The waiting party sees a different introduction depending on
       * whether Ginyu took Goku's body before the duel ended. */
      return refresh_walkers(&game->objects, -1, game->flags) &&
             start_field_battle(game, group) && show_fight_intro(game);
    }
    if(battle->phase == DEFEAT && game->event.active && game->event.cursor.event == 69)
      return begin_game_over(game);
    if(game->event.active && (game->event.cursor.event == 4 || game->event.cursor.event == 67 ||
                              game->event.cursor.event == 76 || game->event.cursor.event == 73 ||
                              game->event.cursor.event == 69)) {
      bool won = battle->phase == VICTORY;
      if(game->event.cursor.event == 69) {
        Arrival room;
        if(!building_arrival(&room, 158, FACE_DOWN, true)) return false;
        game->field.player.position = room.position;
        game->field.player.facing = room.facing;
        game->pose = 4;
      }
      return finish_temporary_battle(battle, &b->party, &b->rules.deck, &b->rng, game->tick) &&
             resolve_story_battle(&game->event.cursor, won);
    }
    if(battle->phase == DEFEAT) return begin_game_over(game);
    BattlePhase outcome = battle->phase;
    /* Scripts with temporary parties return above. Standard story
     * victories use the same reward routine as random encounters. */
    bool reward = outcome == VICTORY && !game->training.trainingMatch &&
                  battle->group != 111 && !gravity_group(battle->group);
    CardDrops drops = b->victory.count ? b->victory.pending : victory_cards(battle->group,b->rng.first);
    if(!return_to_field(battle, &b->party, &b->rules.deck, &b->rng, game->tick)) return false;
    if(reward) collect_cards(game,&drops,CARD_DROP_SLOTS);
    if(b->victory.count && !controls.leave) game->returnFrame = 1;
    b->victory = (VictorySequence){0};
    if(battle->group == 111 && game->endingTick == VEGETA_DUEL_TICK) {
      game->ending = true;
      game->endingTick = HOMECOMING_TICK;
      return true;
    }
    if(game->training.trainingMatch) return finish_field_training(game, outcome);
    if(game->event.active && game->event.cursor.awaitingBattle) {
      game->event.partyCount = story_party_count(&b->party);
      /* Flag 25 keeps the battle backdrop for Copy Man's reveal.
       * Rewards are settled before the scene replaces the enemy art. */
      if(game->event.cursor.event == 51 && outcome == VICTORY && (game->flags[3]&2)) {
        game->returnFrame = 0;
        game->event.intro.active = game->event.intro.enemies = true;
        game->event.intro.revealType = F_FRIEZA99;
      }
      if(game->event.cursor.event == 63 && battle->group == 85 && outcome == VICTORY) {
        game->event.cursor.battleStage = 2;
        game->event.cursor.group = 110;
        if(!show_fight_intro(game)) return false;
        if(game->event.intro.active) {
          StoryCommand remove = {.op=STORY_REMOVE_HERO,.value=PATH_DENDE};
          if(!apply_story_party(&b->party, battle_rules(&b->rules), remove,
                                &game->event.partyCount)) return false;
        }
        /* Keep the prepared introduction behind the transformation.
         * Script 281 depends on Dende being present before the deal. */
        if(!start_field_battle(game,110)) return false;
        /* The first deal after the transformation already counts.
         * The prepared dialogue blocks input until the fight resumes. */
        battle->roundCounter = 1;
        game->event.cursor.battleStage = 3;
        b->form = (FormScene){.kind=FRIEZA_FINAL_FORM,.page=1};
        return true;
      }
      if(game->event.cursor.event == 58 && battle->group == 83 && outcome == VICTORY) {
        game->event.cursor.group = 84;
        if(!start_field_battle(game,84)) return false;
        b->form = (FormScene){.kind=FRIEZA_SECOND_FORM,.page=1};
        return true;
      }
      /* Zarbon transforms after the first victory and its experience
       * award. Start a new encounter with the surviving party. */
      if(game->event.cursor.event == 46 && game->event.cursor.group == 56 && outcome == VICTORY) {
        game->event.cursor.group = 57;
        if(!start_field_battle(game,57)) return false;
        b->form = (FormScene){.kind=ZARBON_CHANGE,.page=1};
        return true;
      }
      return resolve_story_battle(&game->event.cursor, outcome == VICTORY);
    }
    pause_flight(&game->field.player);
    return enter_battle_region(game);
  }

  if(!moved && !controls.interact && !controls.leave && !controls.autoFight && !controls.escape)
    return true;
  if(controls.interact) game->soundCue = CUE_CONFIRM;
  else if(moved) game->soundCue = CUE_MOVE;
  b->rejected = b->failedEscape = false;
  if(controls.leave && b->canUndo) {
    *battle = b->beforeSelection;
    b->canUndo = false;
    return true;
  }
  if(gravity_group(battle->group)) {
    if(controls.escape && battle->group != 26) {
      battle->phase = PARTY_ESCAPED;
      return true;
    }
    if(moved) {
      move_cursor(battle, controls.direction);
      b->prompt.cursorTick = b->prompt.age;
    }
    if(!controls.interact && !controls.autoFight) return true;
    if(controls.autoFight) {
      for(unsigned i = 0; i < battle->hand.count; i++)
        if(battle->hand.cards[i].attack > battle->hand.cards[battle->menu.cursor].attack)
          battle->menu.cursor = i;
    }
    unsigned card = battle->menu.cursor;
    if(!choose_gravity_card(battle,card)) return false;
    if(battle->group == 26) {
      /* The menu scan and each card slide have different costs.
       * Estimate the waits through the first initiative check. */
      unsigned waits = 4843+(11005*(battle->hand.count-card)+2)/4;
      unsigned *phase = &game->event.lesson.waitPhase;
      advance_wait_clocks(&b->rng,phase,waits*WAIT_CLOCKS-*phase);
      /* Estimate whether the first action starts a wait early. The
       * encounter samples the actual animation after targeting. */
      RandomStreams jump = b->rng;
      bool gokuFirst = next_turn(&battle->round,&jump).side == ALLY_TURN;
      advance_waits(&jump,221);
      game->event.lesson.shortWait = gokuFirst && !(jump.first & 2);
      b->melee.highJump = false;
    }
    if(battle->group == 26 && !controls.autoFight) {
      /* Scanning a kept card takes two frames. Each card after
       * the chosen one slides four tiles over thirteen frames. */
      unsigned start = 13+2*card;
      b->prompt = (BattlePrompt){.step=SLIDE_HAND,.card=card,.slideStart=start,
                                  .slideEnd=start-2+13*(battle->hand.count-card)};
      return true;
    }
    b->prompt = (BattlePrompt){0};
    return execute_turn(game,AUTO_GRAVITY_CARD);
  }
  if(controls.escape) {
    EscapeResult result = battle_escape(battle, ESCAPE_NORMAL, &b->rng);
    if(result == ESCAPE_SUCCEEDED && game->training.trainingMatch) {
      b->runAge = 1;
      b->runFast = UINT32_MAX;
      b->prompt.step = BATTLE_OPTIONS;
      b->prompt.cursor = OPTION_RUN;
    }
    b->failedEscape = result == ESCAPE_FAILED;
    b->rejected = result == ESCAPE_UNAVAILABLE;
    return true;
  }
  if(moved) move_cursor(battle, controls.direction);
  if(controls.autoFight) {
    b->rejected = !battle_auto(battle, &b->rules.deck, &b->rng, game->tick);
  } else if(controls.interact) {
    if(battle->menu.step == CHOOSE_HERO) {
      b->beforeSelection = *battle;
      b->canUndo = true;
    }
    b->rejected = !cancel_charge(battle) && !battle_confirm(battle, battle->menu.cursor);
    if(dende_command(battle)) {
      /* A healing command doesn't enter the card picker. */
      b->canUndo = false;
      if(b->prompt.step) b->prompt = (BattlePrompt){.step=PICK_FIGHTER};
      return true;
    }
    if(battle->phase == TAKING_TURNS && game->event.active && game->event.cursor.event == 1) {
      unsigned script = raditz_round_dialogue(battle);
      if(script != NO_DIALOGUE) game->event.intro.pendingScript = script;
    }
  }
  BattlePrompt *prompt = &b->prompt;
  if(prompt->step == PICK_CARD && controls.interact && !b->rejected) {
    prompt->cardCursorDark = (prompt->age/8)%2;
    prompt->card = battle->menu.card;
    prompt->actor = battle->menu.hero;
    if(battle->menu.step == CHOOSE_TECHNIQUE) {
      prompt->next = PICK_TECHNIQUE;
      prompt->delay = 5;
    } else if(battle->menu.step == CONFIRM_AUTO || battle->menu.step == CHOOSE_TARGET) {
      prompt->next = battle->menu.step == CONFIRM_AUTO ? CARD_EFFECT : PICK_TARGET;
      prompt->delay = battle->menu.step == CONFIRM_AUTO ? 14 : 4;
    } else prompt->step = PROMPT_CLOSED;
  }
  if(prompt->step == PICK_TECHNIQUE && controls.interact && !b->rejected) {
    if(battle->menu.step == CHOOSE_TARGET) {
      prompt->next = PICK_TARGET;
      prompt->delay = 16;
    } else {
      prompt->step = SLIDE_HAND;
      prompt->age = 0;
    }
  }
  /* Finish sliding the remaining cards before starting the first attack. */
  if(prompt->step == SLIDE_HAND) {
    if(b->rejected) prompt->step = PROMPT_CLOSED;
    else {
      /* Technique selection also restores the card under the list. */
      prompt->slideStart = b->arrival.sparring ? 10+!battle->roundCounter :
                           battle->menu.moveIndices[prompt->actor] ? 14 : 10;
      prompt->slideEnd = prompt->slideStart-1+13*(battle->hand.count-prompt->card);
      return true;
    }
  }
  if(battle->phase == TAKING_TURNS) return execute_turn(game,NORMAL_TURN);
  return true;
}

bool step_field_battle(FieldGame *game, FieldControls controls) {
  BattlePhase before = game->battle.encounter.phase;
  if(!advance_field_battle(game,controls)) return false;
  const Encounter *battle = &game->battle.encounter;
  if(battle->phase == NO_BATTLE)
    return refresh_card_permissions(&game->inventory,false,0);
  if(before != ENTER_COMMANDS && battle->phase == ENTER_COMMANDS)
    return refresh_battle_cards(&game->inventory,battle);
  return true;
}
