#include "story_assets.h"
#include "engine/dragon.h"
#include "engine/transformation.h"
#include "field_game.h"
#include "engine/graphics.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The standalone player uses short English prompts while the original
 * menu scripts are being integrated. Five columns per uppercase glyph. */
static const uint8_t letters[][5] = {
  {126,9,9,9,126},{127,73,73,73,54},{62,65,65,65,34},{127,65,65,34,28},
  {127,73,73,73,65},{127,9,9,9,1},{62,65,73,73,122},{127,8,8,8,127},
  {0,65,127,65,0},{32,64,65,63,1},{127,8,20,34,65},{127,64,64,64,64},
  {127,2,12,2,127},{127,4,8,16,127},{62,65,65,65,62},{127,9,9,9,6},
  {62,65,81,33,94},{127,9,25,41,70},{70,73,73,73,49},{1,1,127,1,1},
  {63,64,64,64,63},{31,32,64,32,31},{127,32,24,32,127},{99,20,8,20,99},
  {3,4,120,4,3},{97,81,73,69,67},
  {62,81,73,69,62},{0,66,127,64,0},{98,81,73,73,70},{34,65,73,73,54},
  {24,20,18,127,16},{39,69,69,69,57},{60,74,73,73,48},{1,113,9,5,3},
  {54,73,73,73,54},{6,73,73,41,30},{64,32,16,8,4},{8,8,62,8,8},
  {67,35,8,98,97}
};

enum { NAVY = 0x2083, CREAM = 0x67bf, GOLD = 0x017f, WHITE = 0x7fff, RED = 0x0010 };

static void print_line(BattleImage *image, unsigned x, unsigned y, unsigned color, const char *text) {
  for(; *text && x+5 <= BATTLE_WIDTH; text++, x+=6) {
    unsigned c = *text;
    unsigned glyph = c >= 'A' && c <= 'Z' ? c-'A' : c >= '0' && c <= '9' ? c-'0'+26 :
                     c == '/' ? 36 : c == '+' ? 37 : c == '%' ? 38 : 39;
    if(glyph >= sizeof letters/sizeof *letters) continue;
    for(unsigned col = 0; col < 5; col++)
      for(unsigned row = 0; row < 7; row++)
        if(letters[glyph][col] & (1u << row)) image->color[y+row][x+col] = color;
  }
}

static void box(BattleImage *image, unsigned x, unsigned y, unsigned w, unsigned h,
                unsigned color) {
  for(unsigned row = y; row < y+h; row++)
    for(unsigned col = x; col < x+w; col++) image->color[row][col] = color;
}

static const char *hero_name(const Hero *hero) {
  switch(hero->type) {
    case F_GINYU: return "GINYU";
    case F_GOKU: case F_GOKU57: case F_GOKU58: return "GOKU";
    case F_GOKU59: return "SS GOKU";
    case F_GOHAN: case F_GOHAN66: case F_GOHAN16: case F_GOHAN77: return "GOHAN";
    case F_PICCOLO: case F_PICCOLO61: case F_PICCOLO62: return "PICCOLO";
    case F_KRILLIN: case F_KRILLIN67: return "KRILLIN";
    case F_YAMCHA: case F_YAMCHA72: return "YAMCHA";
    case F_TIEN: case F_TIEN71: return "TIEN";
    case F_TSUMURI: return "TSUMURI";
    case F_DENDE: return "DENDE";
    case F_MAIMA: return "MAIMA";
    case F_CARGO: return "CARGO";
    case F_NAIL: return "NAIL";
    case F_VEGETA74: case F_VEGETA80: return "VEGETA";
    case F_CHIAOTZU: case F_CHIAOTZU73: return "CHIAOTZU";
    default: return "ALLY";
  }
}

static void draw_portrait(BattleImage *image, const Portrait *face, unsigned x, unsigned top);

static void draw_hero(BattleImage *image, const FieldBattle *battle, const Hero *hero, bool selected) {
  if(!hero->active || (hero->type > F_PICCOLO && hero->type != F_GOHAN)) return;
  unsigned x = hero->type == F_PICCOLO ? 130 : 4;
  char line[32];
  box(image, x, 5, 122, 46, NAVY);
  box(image, x+1, 6, 120, 44, selected ? GOLD : RED);
  box(image, x+3, 8, 116, 40, CREAM);
  snprintf(line, sizeof line, "%s LV %u", hero_name(hero), hero->level);
  print_line(image, x+42, 12, RED, line);
  snprintf(line, sizeof line, "HP %u/%u", hero->hp, hero->maxHp);
  print_line(image, x+42, 25, NAVY, line);
  snprintf(line, sizeof line, "KI %u/%u", hero->ki, hero->maxKi);
  print_line(image, x+42, 36, NAVY, line);
  draw_portrait(image, &battle->portraits[hero->type == F_PICCOLO], x+6, 12);
}

static void draw_portrait(BattleImage *image, const Portrait *face, unsigned x, unsigned top) {
  for(unsigned y = 0; y < PORTRAIT_SIZE; y++)
    for(unsigned i = 0; i < PORTRAIT_SIZE; i++) {
      unsigned ink = face->pixels[y][i];
      if(ink) image->color[y+top][x+i] = face->palette.colors[ink];
    }
}

/* Earth teams can outnumber the five cards. Keep the entire roster
 * visible while the player chooses who acts this round. */
static void draw_party(BattleImage *image, const FieldBattle *battle,
                       const Hero heroes[ALLY_SLOTS], unsigned selected) {
  unsigned count = 0;
  for(unsigned i = 0; i < ALLY_SLOTS; i++)
    if(heroes[i].active) count++;
  if(count == (unsigned)heroes[0].active + heroes[1].active &&
     (!heroes[0].active || heroes[0].type == F_GOKU || heroes[0].type == F_GOHAN) &&
     (!heroes[1].active || heroes[1].type == F_PICCOLO)) {
    for(unsigned i = 0; i < 2; i++) draw_hero(image, battle, heroes+i, i == selected);
    return;
  }
  unsigned height = count > 6 ? 18 : 27;
  unsigned cell = 0;
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    const Hero *hero = heroes+i;
    if(!hero->active) continue;
    unsigned x = 2 + 84*(cell%3), y = 1 + height*(cell/3);
    cell++;
    box(image, x, y, 83, height-1, i == selected ? GOLD : NAVY);
    box(image, x+1, y+1, 81, height-3, i == selected ? CREAM : NAVY);
    unsigned ink = i == selected ? NAVY : WHITE;
    Portrait face;
    if(load_portrait(&face, hero->type)) {
      unsigned top = y+(height == 27 ? 5 : 1);
      for(unsigned row = 0; row < 16; row++)
        for(unsigned col = 0; col < 16; col++) {
          unsigned pixel = face.pixels[2*row][2*col];
          if(pixel) image->color[top+row][x+3+col] = face.palette.colors[pixel];
        }
    }
    unsigned left = x+21;
    print_line(image, left, y+(height == 27 ? 4 : 1), ink, hero_name(hero));
    char stats[24];
    if(hero->hp <= 999 && hero->ki <= 99)
      snprintf(stats, sizeof stats, "%uHP %uKI", hero->hp, hero->ki);
    else snprintf(stats, sizeof stats, "H%u K%u", hero->hp, hero->ki);
    print_line(image, left, y+(height == 27 ? 15 : 9), ink, stats);
  }
}

static void draw_card(BattleImage *image, const FieldGame *game, BattleCard card,
                      unsigned left, unsigned baseline, bool selected) {
  unsigned top = selected ? baseline-4 : baseline;
  if(selected) box(image, left-2, top-2, 36, 52, GOLD);
  draw_battle_card(image, &game->font, card, left, top, NAVY);
}

static void describe_battle(const FieldBattle *b, char line[48]) {
  const Encounter *battle = &b->encounter;
  const CommandMenu *menu = &battle->menu;
  if(b->resolved && b->last.intercepted) {
    strcpy(line,battle->phase == VICTORY ? "VEGETA STOPPED ESCAPE   Z RETURN" :
                                          "VEGETA STOPPED ESCAPE   Z NEXT TURN");
    return;
  }
  if(b->resolved && b->last.retreated) {
    if(battle->phase == VICTORY)
      snprintf(line,48,"ENEMY FLED   +%u EXP   Z RETURN",battle->rewards.experience);
    else strcpy(line,"ENEMY FLED   Z NEXT TURN");
    return;
  }
  if(b->failedEscape) { strcpy(line, "RUN FAILED   CARDS WEAKENED"); return; }
  if(b->rejected) { strcpy(line, "UNAVAILABLE   X BACK"); return; }
  switch(battle->phase) {
    case BODY_CHANGED: strcpy(line, "BODY CHANGE   Z REJOIN PARTY"); return;
    case VICTORY: snprintf(line, 48, "VICTORY   +%u EXP   Z RETURN", battle->rewards.experience); return;
    case ENEMY_FLED:
      if(battle->group == 78)
        strcpy(line, battle->enemies.slots[1].hp ? "JEICE FLED   Z RETURN" : "BURTER FLED   Z RETURN");
      else strcpy(line, "ENEMIES FLED   Z RETURN");
      return;
    case PARTY_ESCAPED: strcpy(line, "ESCAPED   Z RETURN"); return;
    case DEFEAT:
      if(battle->group == 87) { strcpy(line, "NAIL FALLS   Z CONTINUE"); return; }
      if(battle->group == 81) { strcpy(line, "GOKU FALLS   Z REJOIN PARTY"); return; }
      strcpy(line, battle->group == 29 ? "TRAINING ENDED   Z RETURN" : "DEFEAT   Z TITLE");
      return;
    case TAKING_TURNS: strcpy(line, "Z NEXT TURN"); return;
    case NEED_CARDS: strcpy(line, "Z DRAW CARDS"); return;
    default: break;
  }
  switch(menu->step) {
    case CHOOSE_HERO:
      if(battle->raditz.gohanPending && battle->raditz.phase == RADITZ_FREE)
        strcpy(line, "Z GOKU GRABS RADITZ   A AUTO");
      else if(battle->raditz.phase == RADITZ_HELD)
        strcpy(line, "RADITZ HELD   SELECT PICCOLO   A AUTO");
      else if(battle->raditz.phase == GOKU_COMMITTED)
        strcpy(line, "SELECT PICCOLO");
      else if(battle->hand.count != HAND_SIZE) strcpy(line, "SELECT NEXT HERO");
      else strcpy(line, battle->storyEscape == ESCAPE_BLOCKED ?
                  "SELECT HERO   A AUTO" : "SELECT HERO   A AUTO   R RUN");
      break;
    case CHOOSE_CARD: {
      BattleCard card = battle->hand.cards[menu->cursor];
      snprintf(line, 48, "CARD %u   ATTACK %u   DEFENSE %u", menu->cursor+1, card.attack, card.defense);
      break;
    }
    case CHOOSE_TARGET: {
      unsigned slot = enemy_at_column(menu->cursor);
      const Enemy *enemy = &battle->enemies.slots[slot];
      snprintf(line, 48, "TARGET %u   HP %u/%u", slot+1, enemy->hp, enemy->maxHp);
      break;
    }
    case CHOOSE_TECHNIQUE: {
      const MoveList *moves = menu->heroes[menu->hero].moves;
      unsigned index = technique_index(moves, menu->cursor);
      snprintf(line, 48, "TECHNIQUE %u   KI COST %u", menu->cursor+1, technique_cost(menu,moves->entries[index]));
      break;
    }
    case CONFIRM_AUTO: strcpy(line, "Z AUTO TARGET   X BACK"); break;
    case CHOOSE_CHARGE: strcpy(line, menu->cursor ? "HOLD CHARGE" : "RELEASE CHARGE"); break;
    default: line[0] = 0; break;
  }
}

static void paint_panel(FieldScreen screen, const BattleImage *image, unsigned left, unsigned top,
                        unsigned width, unsigned height) {
  for(unsigned y = 0; y < height; y++)
    for(unsigned x = 0; x < width; x++) {
      unsigned color = image->color[y][x];
      for(unsigned channel = 0; channel < 3; channel++, color >>= 5) {
        unsigned value = color & 31;
        screen[y+top][left+x][channel] = (value << 3) | (value >> 2);
      }
    }
}

static bool render_enemy_info(const FieldGame *game, FieldScreen screen) {
  const Encounter *battle = &game->battle.encounter;
  TextPage page = {0};
  draw_window(&page,2,2,28,12,false);
  if(!enemy_status_tiles(&page,&battle->enemies,battle->scouter,battle->roundCounter))
    return false;
  BattleImage image = game->battle.backdrop;
  for(unsigned y = 0; y < 20*8; y++) {
    uint8_t pixels[BATTLE_WIDTH];
    draw_text_row(pixels,&game->font,&page,y);
    for(unsigned x = 0; x < BATTLE_WIDTH; x++) {
      unsigned cell = page.tiles[y/8][x/8];
      if(cell) image.color[y][x] = pixels[x] ? text_colors[(cell>>10)&7][pixels[x]] : NAVY;
    }
  }
  box(&image,0,176,256,48,NAVY);
  const char *source = battle->scouter == CARD_SCOUTER_A ? "SCOUTER A" :
                       battle->scouter == CARD_SCOUTER_B ? "SCOUTER B" : "ENEMIES";
  print_line(&image,16,186,GOLD,source);
  print_line(&image,168,186,WHITE,"RELEASE F");
  const char *detail = !battle->scouter ? "HP GAUGE AND BATTLE POWER" :
                       battle->scouter == CARD_SCOUTER_A && battle->roundCounter ?
                       "HP   KI   BP" : "HP   KI   BP   BATTLE CARDS";
  print_line(&image,16,204,WHITE,detail);
  memset(screen,0,sizeof(FieldScreen));
  paint_panel(screen,&image,0,8,BATTLE_WIDTH,BATTLE_HEIGHT);
  return true;
}

/* Keep shadows out of the cached scenery. The formation can change
 * between turns, and nothing should appear before the enemy reveal. */
static bool standing_enemies(BattleImage *image, const FieldGame *game, const EnemyParty *party) {
  const FieldBattle *battle = &game->battle;
  if(!game->field.player.flying) draw_formation_shadows(image,party);
  return draw_enemy_party(image,party,&battle->rules.catalog,battle->art);
}

static bool render_field_battle(const FieldGame *game, FieldScreen screen) {
  const FieldBattle *b = &game->battle;
  const Encounter *battle = &b->encounter;
  if(b->gravityFrames) {
    unsigned duration = gravity_strike_frames(&b->melee);
    return draw_gravity_strike(screen,&game->pursuit.tiles,&b->landing,&game->font,
                               &b->melee,duration-b->gravityFrames);
  }
  if(b->awakening.line)
    return draw_awakening(screen,&game->pursuit.tiles,&b->landing,b->landingStage,&game->font,
                          b->awakening,game->tick-b->attackStart);
  if(b->victory.count) {
    const VictorySequence *v = &b->victory;
    if(v->backdrop == SPLASH_VICTORY) {
      if(!draw_short_fall(screen,&game->pursuit.tiles,&b->landing,b->melee.stage,
                          HIT_WATER,false,81,b->melee.cameraOffset,b->melee.view)) return false;
    } else victory_backdrop(screen,v->backdrop);
    if(!victory_panel(screen,&game->font,v->pages[v->index],v->elapsed,v->start,v->fast,v->blink,
                      v->index ? v->pages[v->index-1].hero : v->pages[0].hero,
                      !v->fade || v->elapsed < v->fade)) return false;
    if(v->fade && v->elapsed >= v->fade) {
      unsigned age = v->elapsed-v->fade;
      unsigned brightness = age < 14 ? 14-age : 0;
      for(unsigned y = 0; y < 240; y++)
        for(unsigned x = 0; x < 256; x++)
          for(unsigned c = 0; c < 3; c++) screen[y][x][c] = screen[y][x][c]*brightness/15;
    }
    return true;
  }
  if(b->sparringReturn) {
    memset(screen,0,168*sizeof *screen);
    unsigned target = b->melee.enemyAttacks ? b->melee.hero : b->melee.enemy;
    return draw_empty_result(screen,&game->font,target,b->sparringReturn == SPAR_RETURN,b->melee.enemyAttacks);
  }
  if(b->introFrames && b->arrival.sparring) {
    unsigned tick = game->tick-b->attackStart, hold = cave_intro_hold(b);
    return draw_cave_intro(screen,&game->pursuit.tiles,&b->landing,&game->font,
                           b->attackPanel,tick > hold ? tick-hold : 0,!b->beamFrames && b->introFrames <= ATTACK_WINDOW_CLEAR);
  }
  if(b->introFrames)
    return draw_attack_intro(screen,&game->pursuit.tiles,&b->landing,&game->font,b->landingStage,
                             !game->field.player.flying,b->attackPanel,game->tick-b->attackStart,
                             b->meleeFrames && b->introFrames <= ATTACK_WINDOW_CLEAR,b->melee.cameraOffset);
  if(b->resolved && b->last.move.id == 0x40 && b->last.transformed &&
     b->last.actor.side == ENEMY_TURN) {
    unsigned model = battle->enemies.slots[b->last.actor.slot].type;
    return draw_copy_man(screen,&game->font,model,copy_man_duration(model)-b->copyFrames);
  }
  if(b->flareFrames)
    return draw_solar_flare(screen,&game->font,&b->melee,b->attackPanel,b->last.disableTurns != 0,b->flareFrames);
  if(b->beamFrames && b->melee.energyWave)
    return draw_energy_wave(screen,&game->pursuit.tiles,&game->font,b->attackPanel,
                            ENERGY_WAVE_FRAMES-b->beamFrames);
  if(b->beamFrames && b->melee.barrage)
    return draw_energy_barrage(screen,&game->pursuit.tiles,&game->font,&b->melee,b->attackPanel,
                               barrage_duration(&b->melee)-b->beamFrames);
  if(b->beamFrames && b->melee.shockwave)
    return draw_shockwave(screen,&game->font,b->landingStage,b->attackPanel,SHOCKWAVE_FRAMES-b->beamFrames);
  if(b->beamFrames)
    return draw_kamehameha(screen,&game->pursuit.tiles,&game->font,b->landingStage,b->attackPanel,
                           b->last.accuracy.attacker.school,KAMEHAMEHA_FRAMES-b->beamFrames);
  if(b->beamFlightFrames)
    return draw_beam_flight(screen,&game->pursuit.tiles,&game->font,&b->melee,b->attackPanel,
                            beam_flight_duration(&b->melee)-b->beamFlightFrames);
  if(b->meleeFrames) {
    unsigned tick = melee_duration(&b->melee)-b->meleeFrames;
    if(b->melee.move == GINYU_RUSH && tick >= GINYU_WINDUP && tick < 181u+3*(b->melee.enemy == F_BURTER))
      return render_rush_close_up(screen,b->melee.enemy,tick);
    return draw_melee(screen,&game->pursuit.tiles,&b->landing,&game->font,&b->melee,tick);
  }
  if(b->sceneLoadFrames) {
    memset(screen,0,sizeof(FieldScreen));
    return true;
  }
  if(b->impactFrames) return render_impact(screen,b->impact,IMPACT_FRAMES-b->impactFrames);
  if(b->landingFrames && cliff_impact(b->impact.view))
    return draw_cliff(screen,&game->pursuit.tiles,&b->landing,&game->font,b->landingStage,
                      b->fallingFighter,b->allyTarget,b->last.damage.damage,
                      cliff_duration(b->fallingFighter,b->allyTarget)-b->landingFrames);
  if(b->landingFrames)
    return draw_landing(screen,&game->pursuit.tiles,&b->landing,&game->font,b->landingStage,
                        b->fallingFighter,b->allyTarget,b->last.damage.damage,
                        landing_duration(b->landingStage,b->fallingFighter,b->allyTarget)-b->landingFrames);
  if(b->closeUpFrames && b->melee.cave)
    return render_cave_follow_up(screen,b->closeUp,FOLLOW_UP_FRAMES-b->closeUpFrames);
  if(b->closeUpFrames && b->melee.beamFollowUp)
    return render_beam_follow_up(screen,b->closeUp,b->closeUpFrames);
  if(b->closeUpFrames)
    return render_follow_up(screen,b->closeUp,FOLLOW_UP_FRAMES-b->closeUpFrames);
  if(b->rushFrames)
    return draw_follow_rush(screen,&game->font,&b->rush,follow_rush_duration(&b->rush)-b->rushFrames);
  if(b->counterFrames)
    return draw_counter(screen,&game->pursuit.tiles,&b->landing,&game->font,&b->counter,
                        counter_duration(&b->counter)-b->counterFrames);
  BattleImage image = b->backdrop;
  if(b->scan.card) tint_scouter_sky(&image);
  bool gravity = gravity_group(battle->group);
  if(gravity) {
    EnemyParty pose = {0};
    unsigned actor = battle->heroes[0].type == F_PICCOLO ? F_PICCOLO : F_GOKU;
    pose.slots[0] = (Enemy){.type=actor,.present=true,.position={128,128}};
    if(!standing_enemies(&image,game,&pose)) return false;
    char info[32];
    box(&image, 130, 5, 122, 46, NAVY);
    draw_portrait(&image, &b->portraits[1], 135, 12);
    print_line(&image, 171, 11, GOLD, "GRAVITY");
    snprintf(info, sizeof info, "HP %u/%u", battle->enemies.slots[0].hp, battle->enemies.slots[0].maxHp);
    print_line(&image, 171, 24, WHITE, info);
    unsigned limit = game->event.gravity.roundLimit;
    if(limit) snprintf(info, sizeof info, "ROUND %u/%u", game->event.rounds < limit ? game->event.rounds+1 : limit, limit);
    else snprintf(info, sizeof info, "%uX  WIN %u/%u", game->training.gravity,
                  game->flags[16], (game->flags[0]&2) ? 10u : 5u);
    print_line(&image, 171, 36, WHITE, info);
  } else if(!standing_enemies(&image,game,&battle->enemies)) return false;
  const CommandMenu *menu = &battle->menu;
  bool entering = battle->phase == ENTER_COMMANDS;
  unsigned selected = menu->step == CHOOSE_HERO ? menu->cursor : menu->hero;
  if(b->resolved && b->last.greatApe) {
    Portrait ape;
    if(!load_portrait(&ape,b->last.attackerType)) return false;
    char strength[32];
    snprintf(strength,sizeof strength,"BP %u",battle->heroes[b->last.actor.slot].power);
    box(&image,4,4,248,50,NAVY);
    draw_portrait(&image,&ape,12,13);
    print_line(&image,56,13,GOLD,"GOHAN   GREAT APE");
    print_line(&image,56,31,WHITE,strength);
  } else if(b->resolved && b->last.actor.side == ASSIST_TURN) {
    Portrait guest;
    if(!load_portrait(&guest,F_YAJIROBE)) return false;
    box(&image,4,4,248,50,NAVY);
    draw_portrait(&image,&guest,12,13);
    print_line(&image,56,13,GOLD,"YAJIROBE");
    print_line(&image,56,31,WHITE,"SUPPORT ATTACK");
    draw_card(&image,game,b->last.accuracy.attacker.card,208,5,false);
  } else if(!b->scan.card) draw_party(&image, b, battle->heroes, entering ? selected : ALLY_SLOTS);
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
    const Enemy *enemy = &battle->enemies.slots[i];
    if(gravity || !enemy->present || !enemy->maxHp) continue;
    int x = enemy->position.x, y = enemy->position.y;
    if(i >= SPRITE_SLOTS) {
      EnemyShape shape = b->rules.types[enemy->type].shape;
      x = x*8 + shape.width*4;
      y = y*8 + shape.height*4;
    }
    if(x < 16 || x > 240 || y < 35 || y > 200) continue;
    if(b->scan.card) continue;
    bool target = entering && menu->step == CHOOSE_TARGET && enemy_at_column(menu->cursor) == i;
    box(&image, x-15, y-34, 30, 5, NAVY);
    unsigned width = 28u*enemy->hp/enemy->maxHp;
    box(&image, x-14, y-33, width > 28 ? 28 : width, 3, target ? GOLD : 0x3f67);
  }
  char line[48];
  describe_battle(b, line);
  if(b->scan.card) {
    const ScouterScan *scan = &b->scan;
    bool a = scan->card == CARD_SCOUTER_A;
    Portrait device;
    if(!load_portrait(&device,a ? PORTRAIT_RED_SCOUTER : PORTRAIT_GREEN_SCOUTER)) return false;
    box(&image,0,0,256,18,NAVY);
    print_line(&image,8,5,GOLD,a ? "SCOUTER A" : "SCOUTER B");
    print_line(&image,147,5,WHITE,scan->complete ? "Z CONTINUE" : "Z FAST   X SKIP");
    box(&image,0,184,256,40,NAVY);
    draw_portrait(&image,&device,10,188);
    unsigned accent = scan->broken ? 0x295f : 0x3f67;
    unsigned number = 1;
    for(unsigned i = 0; i < scan->slot; i++) number += battle->enemies.slots[i].present;
    snprintf(line,sizeof line,"ENEMY %u",number);
    print_line(&image,54,190,WHITE,line);
    if(scan->broken) strcpy(line,"OVERLOAD   SCOUTER BROKEN");
    else if(!scan->complete) strcpy(line,"READING BATTLE POWER");
    else snprintf(line,sizeof line,"FIGHTS LEFT   %u",game->scouter.remaining);
    print_line(&image,54,206,accent,line);
    if(b->overloadFrames && b->overloadFrames <= 96) {
      box(&image,0,18,256,166,0x7fff);
    } else {
      const Enemy *enemy = battle->enemies.slots+scan->slot;
      EnemyPosition center = enemy->position;
      bool background = scan->slot >= SPRITE_SLOTS;
      if(background) {
        const EnemyShape *shape = &b->rules.types[enemy->type].shape;
        center.x = center.x*8+shape->width*4;
        center.y = center.y*8+shape->height*4;
      }
      TextPage page = {0};
      scouter_reading(&page,center,background,scan->power,scan->complete ? 0 : game->frame);
      if(!scan->pause || scan->slot != scan->nextSlot)
        paint_scouter(&image,&game->font,&page,enemy->type,background);
    }
    memset(screen,0,sizeof(FieldScreen));
    paint_panel(screen,&image,0,8,BATTLE_WIDTH,BATTLE_HEIGHT);
    return true;
  }
  if(battle->phase == DEFEAT && king_kai_training(battle->group))
    strcpy(line, gravity && battle->heroes[0].hp ? "TIME UP   Z RETURN" : "TRAINING ENDED   Z RETURN");
  if(battle->phase == DEFEAT && game->event.active && game->event.cursor.event == 73)
    strcpy(line, "DEFEAT   Z RETURN");
  line[40] = 0;
  box(&image, 0, 57, 256, 15, NAVY);
  print_line(&image, 128-3*strlen(line), 61, WHITE, line);
  if(b->resolved && battle->phase != BODY_CHANGED && battle->phase != ENEMY_FLED) {
    const TurnResult *t = &b->last;
    const char *name = t->actor.side == ASSIST_TURN ? "YAJIROBE" :
                       t->actor.side == ENEMY_TURN ? (gravity ? "GRAVITY" : "ENEMY") :
                       hero_name(&battle->heroes[t->actor.slot]);
    if(t->actor.side == ASSIST_TURN && classify_impact(t->score,t->damage) != DEAL_DAMAGE)
      strcpy(line,"YAJIROBE   MISS");
    else if(t->frogUsed) strcpy(line, "GINYU CHANGES INTO A FROG");
    else if(t->move.id == 0x2e)
      strcpy(line, t->bodiesChanged ? "GINYU SWAPS BODIES" : "BODY CHANGE MISSES");
    else if(t->greatApe) strcpy(line, "GOHAN TRANSFORMS   BP X10");
    else if(t->gohanAttack) strcpy(line, "GOHAN CHARGES AT RADITZ");
    else if(t->charge == BUILD_CHARGE) strcpy(line, "GOKU GATHERS ENERGY");
    else if(t->move.id == 0x33 && t->transformed)
      snprintf(line, sizeof line, "KAIOKEN X%u", t->factor);
    else if(t->grabbed) strcpy(line, "GOKU GRABS RADITZ");
    else if(t->gokuFell) strcpy(line, t->hit.defeated && !t->struggle ? "RADITZ AND GOKU FALL" : "GOKU FALLS");
    else if(t->struggle) snprintf(line, sizeof line, "RADITZ STRUGGLES   GOKU LOSES %u HP", t->damage.damage);
    else if(t->sharedDamage) snprintf(line, sizeof line, "RADITZ LOSES %u HP   GOKU LOSES %u HP",
                                      t->damage.damage, t->sharedDamage);
    else if(t->gohan == GOHAN_FEAR) strcpy(line, "GOHAN IS TOO SCARED TO ATTACK");
    else if(t->gohan == GOHAN_POWER)
      snprintf(line, sizeof line, "GOHAN UNLEASHES HIS POWER   %u DAMAGE", t->damage.damage);
    else if(t->vegeta.action == VEGETA_REFUSES) strcpy(line, "VEGETA DOESN'T FEEL LIKE FIGHTING");
    else if(t->vegeta.action == VEGETA_SHIELD)
      snprintf(line, sizeof line, "VEGETA USES %s AS A SHIELD", hero_name(&battle->heroes[t->vegeta.shield]));
    else if(t->vegeta.action == VEGETA_FIRST)
      snprintf(line, sizeof line, "VEGETA STRIKES FIRST   %u DAMAGE", t->damage.damage);
    else if(t->skipped) snprintf(line, sizeof line, "%s   TURN SKIPPED", name);
    else if(gravity && classify_impact(t->score, t->damage) != DEAL_DAMAGE)
      snprintf(line, sizeof line, "%s   MISS", name);
    else if(battle->group == 5 && t->actor.side == ALLY_TURN &&
            classify_impact(t->score, t->damage) != DEAL_DAMAGE) strcpy(line, "RADITZ TAKES NO DAMAGE");
    else if(t->countered || t->followedUp)
      snprintf(line, sizeof line, "%s   %u DAMAGE   %s %u", name, t->damage.damage,
               t->countered ? "COUNTER" : "FOLLOW UP", t->reactionDamage.damage);
    else snprintf(line, sizeof line, "%s   %u DAMAGE", name, t->damage.damage);
    line[40] = 0;
    box(&image, 0, 72, 256, 13, NAVY);
    print_line(&image, 128-3*strlen(line), 74, GOLD, line);
  }
  box(&image, 0, 169, 256, 55, NAVY);
  for(unsigned i = 0; i < battle->hand.count; i++) {
    bool selected = entering && menu->step != CHOOSE_HERO &&
                    (menu->step == CHOOSE_CARD ? menu->cursor : menu->card) == i;
    draw_card(&image, game, battle->hand.cards[i], 16+48*i, 174, selected);
  }
  memset(screen, 0, sizeof(FieldScreen));
  paint_panel(screen, &image, 0, 8, BATTLE_WIDTH, BATTLE_HEIGHT);
  /* Techniques currently share the result screen. Use the original
   * announcement in the card area while waiting for confirmation. */
  const TurnResult *t = &b->last;
  /* $05:A683 selects bank 1 line $014B for the Frog, otherwise
   * the high or low byte of $3A04. Show the completed result here. */
  if(b->resolved && !entering && t->move.id == 0x2e && !t->skipped && !t->struggle) {
    AttackPanel panel = b->attackPanel;
    panel.line = t->frogUsed ? 331 : t->bodiesChanged ? 58 : 4;
    return draw_attack_panel(screen,&game->font,panel,UINT32_MAX,false);
  }
  if(b->resolved && !entering && t->move.id && t->announcement)
    return draw_attack_panel(screen,&game->font,b->attackPanel,game->tick-b->attackStart,false);
  return true;
}

static void draw_dialogue_menu(const FieldGame *game, FieldScreen screen) {
  const ConversationView *talk = &game->talk;
  const DialogueState *state = &game->training;
  BattleImage panel;
  char line[64];
  box(&panel, 0, 0, 240, 62, NAVY);
  if(talk->prompt == GRAVITY_SELECT) {
    snprintf(line, sizeof line, "GRAVITY %uX    WINS %u/%u", state->gravity,
             game->flags[16], (game->flags[0]&2) ? 10u : 5u);
    print_line(&panel, 8, 12, GOLD, line);
    print_line(&panel, 8, 34, WHITE, "UP DOWN SELECT     Z BEGIN");
    paint_panel(screen, &panel, 8, 8, 240, 62);
    return;
  }
  /* Script 31 ends on advice about cards, with no labels for action 11. */
  if(talk->prompt == CHOOSE_COUNTER_SERVICE) strcpy(line, "CHOOSE A SERVICE");
  else if(talk->prompt == SWITCH_OFFER) strcpy(line, "PRESS THE SWITCH");
  else if(talk->prompt == DENDE_OFFER) strcpy(line, "FUSE WITH DENDE");
  else if(talk->prompt == SEARCH_OFFER) snprintf(line, sizeof line, "SEARCH");
  else snprintf(line, sizeof line, "CREDITS %u     SESSIONS %u", game->balance, state->sessionsLeft);
  print_line(&panel, 8, 5, CREAM, line);
  unsigned row = talk->cursor.choice.row;
  const char *first = "YES", *second = "NO";
  if(talk->prompt == CHOOSE_COUNTER_SERVICE) {
    first = "HEAL PARTY";
    second = "CARD SHOP";
  }
  print_line(&panel, 8, 24, row ? WHITE : GOLD, first);
  print_line(&panel, 8, 42, row ? GOLD : WHITE, second);
  box(&panel, 8, 33+18*row, 6*strlen(row ? second : first), 1, GOLD);
  paint_panel(screen, &panel, 8, 8, 240, 62);
}

void paint_page(const FieldGame *game, FieldScreen screen, const ConversationView *talk) {
  PortraitPlacement at = talk->placement;
  for(unsigned y = 0; y < FIELD_HEIGHT; y++) {
    uint8_t pixels[FIELD_WIDTH];
    draw_text_row(pixels, &game->font, &talk->page, y);
    for(unsigned x = 0; x < FIELD_WIDTH; x++) {
      if(talk->page.tiles[y/8][x/8]) {
        unsigned index = pixels[x] ? pixels[x] : 1;
        unsigned palette = (talk->page.tiles[y/8][x/8] >> 10) & 7;
        color_pixel(screen[y][x], text_colors[palette][index]);
      }
      if(talk->page.portrait && y-at.y < PORTRAIT_SIZE && x-at.x < PORTRAIT_SIZE) {
        unsigned ink = talk->face.pixels[y-at.y][x-at.x];
        if(ink) color_pixel(screen[y][x], talk->face.palette.colors[ink]);
      }
    }
  }
}

static bool paint_choice(const FieldGame *game, FieldScreen screen) {
  ConversationView view = game->talk;
  TextPage *page = &view.page;
  if(view.prompt == MEDICAL_OFFER)
    page->tiles[25+2*view.cursor.choice.row][17] = 0x2927+((game->frame/8)&1);
  if(view.prompt == ROBOT_OFFER) {
    /* $01:D99F uses offset $0664, with a two-row stride. */
    page->tiles[25+2*view.cursor.choice.row][18] = 0x2927+((game->frame/8)&1);
  }
  paint_page(game, screen, &view);
  return true;
}

static const char *card_description(unsigned type) {
  switch(type) {
    case CARD_GRANDPA: return "GRANDPA   STOP ONE ENEMY ACTION";
    case CARD_YAJIROBE: return "YAJIROBE   ONE EXTRA ATTACK";
    case CARD_LAUNCH: return "LAUNCH   HIT ALL ENEMIES THIS ROUND";
    case CARD_KING_KAI: return "RAISE BP BY 25% THIS BATTLE";
    case CARD_GRAND_ELDER: return "RAISE BP BY 50% THIS BATTLE";
    case MAX_ATTACK_CARD: return "SET ATTACK TO 8";
    case MAX_DEFENSE_CARD: return "SET DEFENSE TO 8";
    case TECHNIQUE_CARD: return "CHANGE SUIT TO TECHNIQUE";
    case CARD_TURTLE: return "SWAP ATTACK AND DEFENSE ON ALL CARDS";
    case CARD_GOKU: return "CHANGE ONE CARD TO 8/8 WILD";
    case REDRAW_CARD: return "REDRAW ALL FIVE CARDS";
    case FULL_HP_CARD: return "RESTORE ALL HP";
    case HP_50_CARD: return "RESTORE 50 HP";
    case HP_25_CARD: return "RESTORE 25 HP";
    case FULL_KI_CARD: return "RESTORE ALL KI";
    case KI_10_CARD: return "RESTORE 10 KI";
    case FULL_RECOVERY_CARD: return "RESTORE ALL HP AND KI";
    default: return NULL;
  }
}

static const char *draw_hand_item(BattleImage *panel, const FieldGame *game, unsigned type) {
  const Encounter *battle = &game->battle.encounter;
  const PlayerHand *hand = battle->phase == NO_BATTLE ? &game->battle.party.hand : &battle->hand;
  bool picking = game->bag.mode == BAG_HAND;
  bool changing = game->bag.mode == BAG_CHANGING_HAND;
  bool available = false;
  box(panel, 0, 0, FIELD_WIDTH, 56, NAVY);
  for(unsigned i = 0; i < hand->count; i++) {
    if(can_change_hand(hand, type, i)) available = true;
    unsigned x = 16+48*i;
    if(changing && hand_card_hidden(&game->bag.change, i)) {
      box(panel, x, 6, 32, 48, CREAM);
      box(panel, x+2, 8, 28, 44, RED);
    } else {
      bool selected = (picking || changing) && (type == REDRAW_CARD || (picking && type == CARD_TURTLE) ||
                                                i == game->bag.change.slot);
      draw_card(panel, game, hand->cards[i], x, 6, selected);
    }
  }
  if(changing) return "APPLYING CARD";
  if(!available) return "NO VALID TARGET   X RETURN";
  if(type == CARD_TURTLE) return picking ? "Z SWAP ALL   X BACK" : "Z REVIEW HAND   X RETURN";
  if(!picking) return type == REDRAW_CARD ? "Z REVIEW HAND   X RETURN" : "Z CHOOSE CARD   X RETURN";
  return type == REDRAW_CARD ? "Z REDRAW   X BACK" : "ARROWS SELECT CARD   Z USE   X BACK";
}

static void draw_wishes(BattleImage *panel, const FieldGame *game) {
  static const char *const choices[] = {"ALL CARDS 8/8 KI","LEVEL UP ONE HERO","HALVE ENEMY HP"};
  const Encounter *battle = &game->battle.encounter;
  const WishEffect *wish = &game->bag.wish;
  bool eligible = false;
  for(unsigned i = 0; i < ALLY_SLOTS; i++)
    if(can_wish_level(battle,i)) eligible = true;
  box(panel,0,0,FIELD_WIDTH,94,NAVY);
  print_line(panel,10,6,GOLD,"PORUNGA");
  for(unsigned i = 0; i < WISH_COUNT; i++) {
    unsigned y = 21+15*i;
    bool selected = wish->kind == i;
    if(selected) box(panel,8,y-3,240,13,CREAM);
    unsigned color = selected ? NAVY : WHITE;
    print_line(panel,14,y,color,choices[i]);
    if(!wish_available(&game->inventory,game->bag.slot,i)) print_line(panel,200,y,GOLD,"USED");
    else if(i == WISH_LEVEL && !eligible) print_line(panel,176,y,color,"NO TARGET");
  }
  print_line(panel,10,76,WHITE,"ARROWS SELECT   Z WISH   X BACK");
}

static bool paint_bag(const FieldGame *game, FieldScreen screen) {
  const SupportInventory *cards = &game->inventory;
  const Encounter *battle = &game->battle.encounter;
  const Hero *heroes = battle->phase == NO_BATTLE ? game->battle.party.heroes : battle->heroes;
  unsigned slot = game->bag.slot;
  bool choosing = game->bag.mode != BAG_BROWSE;
  BattleImage panel;
  box(&panel, 0, 0, FIELD_WIDTH, 94, NAVY);
  bool highlight = choosing && game->bag.mode != BAG_TAIL && game->bag.mode != BAG_PARTY &&
                   game->bag.mode != BAG_BUBBLES && game->bag.mode != BAG_SCOUTER;
  draw_party(&panel, &game->battle, heroes, highlight ? game->bag.hero : ALLY_SLOTS);
  char power[40];
  const char *description = "NO SUPPORT CARDS";
  const char *action = "X RETURN";
  if(game->bag.mode == BAG_SCOUTER) {
    description = game->scouter.card == CARD_SCOUTER_A ? "SCOUTER A READY   2 FIGHTS" :
                                                         "SCOUTER B READY   5 FIGHTS";
    action = "Z RETURN";
  } else if(game->bag.mode == BAG_BUBBLES) {
    description = "BUBBLES WILL SKIP 5 RANDOM FIGHTS";
    action = "Z RETURN";
  } else if(cards->count) {
    ConversationView view = {0};
    if(!draw_card_offer(&view.page, game->cardNames.names, cards, slot)) return false;
    view.page.tiles[4+2*(slot%6/2)][7+9*(slot%2)] = 0x2927;
    paint_page(game, screen, &view);
    unsigned type = cards->cards[slot].type;
    description = card_description(type);
    bool fighting = battle->phase != NO_BATTLE;
    unsigned traits = fighting ? cards->cards[slot].attributes : support_menu_traits(type,false,0);
    if(traits & CARD_LOCKED) {
      if(fighting && type == CARD_GRANDPA) action = "USED THIS ROUND   X RETURN";
      else if(fighting && type == CARD_YAJIROBE) action = "ALREADY CALLED   X RETURN";
      else description = "NOT AVAILABLE HERE";
    }
    else if(changes_hand(type)) action = draw_hand_item(&panel, game, type);
    else if(type == CARD_DRAGON_RADAR) {
      description = "DRAGON RADAR   LOCATE DRAGON BALLS";
      action = "Z SCAN   X RETURN";
    }
    else if(type == CARD_FLIGHT) {
      Arrival landing;
      WorldPoint camera;
      description = "FLIGHT   RETURN TO ENTRY POINT";
      action = flight_destination(game,&landing,&camera) ? "Z FLY BACK   X RETURN" :
                                                          "UNAVAILABLE   X RETURN";
    }
    else if(type == CARD_SCOUTER_A || type == CARD_SCOUTER_B) {
      description = type == CARD_SCOUTER_A ? "SCOUTER A   LIMIT 22000 BP" :
                                              "SCOUTER B   LIMIT 300000 BP";
      action = game->scouter.remaining ? "Z REPLACE SCOUTER   X RETURN" : "Z EQUIP   X RETURN";
    }
    else if(type == CARD_BUBBLES) {
      description = "BUBBLES   SKIP 5 RANDOM FIGHTS";
      action = game->bubbles.rollsLeft ? "Z RESET EFFECT   X RETURN" : "Z USE   X RETURN";
    }
    else if(type == CARD_PORUNGA) {
      const WishEffect *wish = &game->bag.wish;
      if(game->bag.mode == BAG_WISH) {
        draw_wishes(&panel,game);
        paint_panel(screen,&panel,0,138,FIELD_WIDTH,94);
        return true;
      }
      description = "PORUNGA   CHOOSE A WISH";
      action = "Z SELECT   X RETURN";
      if(game->bag.mode == BAG_WISH_TARGET) {
        description = "LEVEL UP ONE HERO";
        action = "ARROWS SELECT HERO   Z USE   X BACK";
      } else if(game->bag.mode == BAG_WISHING) {
        action = "GRANTING WISH";
        if(wish->kind == WISH_HAND) {
          description = "ALL CARDS 8/8 KI";
          box(&panel,0,0,FIELD_WIDTH,56,NAVY);
          for(unsigned i = 0; i < HAND_SIZE; i++)
            draw_card(&panel,game,battle->hand.cards[i],16+48*i,6,i == wish->slot);
        } else if(wish->kind == WISH_ENEMIES) {
          description = "HALVE ENEMY HP";
          box(&panel,0,0,FIELD_WIDTH,56,NAVY);
          for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
            unsigned slot = enemy_at_column(i);
            const Enemy *enemy = &battle->enemies.slots[slot];
            if(!enemy->present) continue;
            char hp[12];
            snprintf(hp,sizeof hp,"%u",enemy->hp);
            print_line(&panel,14+i*48,12,WHITE,"HP");
            print_line(&panel,14+i*48,30,slot == wish->slot ? GOLD : WHITE,hp);
          }
        } else description = "LEVEL UP ONE HERO";
      }
    }
    else if(type == CARD_SHENRON) {
      description = "SHENRON   RESTORE PARTY HP AND KI";
      action = game->bag.mode == BAG_SHENRON ?
               (game->bag.partyRecovery.awarding ? "LEVEL CHECK" : "RECOVERING") :
               choosing ? "Z HEAL PARTY   X BACK" : "Z SELECT   X RETURN";
    }
    else if(type == CARD_TAIL) {
      description = "TAIL AND MOON   GOHAN BP X10";
      action = game->bag.mode == BAG_TAIL ? "Z TRANSFORM   X BACK" :
               can_use_tail(battle) ? "Z SELECT   X RETURN" : "UNAVAILABLE   X RETURN";
    }
    else if(type == CARD_VEGETA) {
      description = "VEGETA   JOINS FOR THIS BATTLE";
      action = can_call_vegeta(battle) ? "Z CALL VEGETA   X RETURN" : "UNAVAILABLE   X RETURN";
    }
    else if(type == CARD_PICCOLO) {
      description = "PICCOLO   SET ONE ENEMY CARD TO 1/1";
      action = "Z CHOOSE ENEMY   X RETURN";
    }
    else if(type == CARD_GRANDPA || type == CARD_YAJIROBE) {
      action = "Z CHOOSE ENEMY   X RETURN";
    }
    else if(type == CARD_STORY_GOHAN) {
      description = "GOHAN DISTRACTS RADITZ";
      action = "Z USE   X RETURN";
    }
    else if(choosing && (type == CARD_KING_KAI || type == CARD_GRAND_ELDER)) {
      unsigned hero = game->bag.hero;
      unsigned current = heroes[hero].power;
      if(game->bag.mode == BAG_POWER)
        snprintf(power,sizeof power,"POWER UP   BP %u / %u",current,battle->powerCards[hero].goal);
      else
        snprintf(power,sizeof power,"BP %u TO %u  Z USE  X BACK",current,power_card_goal(type,current));
      action = power;
    }
    else if(!description) description = "EFFECT NOT IMPLEMENTED";
    else if(game->bag.mode == BAG_RECOVER) action = "RECOVERING";
    else if(choosing) action = "ARROWS SELECT HERO   Z USE   X BACK";
    else {
      action = "NO VALID TARGET   X RETURN";
      for(unsigned i = 0; i < ALLY_SLOTS; i++)
        if(can_target_hero(game,type,i)) action = "Z CHOOSE HERO   X RETURN";
    }
  }
  print_line(&panel, 10, 58, GOLD, description);
  print_line(&panel, 10, 76, WHITE, action);
  paint_panel(screen, &panel, 0, 138, FIELD_WIDTH, 94);
  return true;
}

static void draw_halo(ActorFrame *frame, int x, int y) {
  static const SpritePart halves[] = {{0,0,63,9},{8,0,63,73}};
  const ActorPose halo = {halves,2,false};
  draw_pose(frame, &halo, x, y, 0, true, FIELD_HEIGHT, false);
}

static void draw_flying_goku(const FieldGame *game, FieldScreen screen, SpriteTile goku[17]) {
  unsigned tick = game->chapter.playback.motion;
  int left = game->chapter.playback.flightX-7;
  if(left >= 227 || left+64 <= 29) return;
  unsigned top = (tick-11)%64 < 16 ? 59 : 58;
  for(unsigned tile = 0; tile < 17; tile++) {
    int dx = tile < 2 ? 1-tile : 7-(tile-2)%8;
    unsigned dy = tile < 2 ? 0 : 1+(tile-2)/8;
    for(unsigned y = 0; y < 8; y++)
      for(unsigned x = 0; x < 8; x++) {
        unsigned ink = goku[tile][y][7-x];
        int col = left+8*dx+(int)x;
        if(ink && col >= 29 && col < 227)
          color_pixel(screen[top+8*dy+y][col], fighter_colors[COLORS_GOKU][ink]);
      }
  }
  ActorFrame frame = {0};
  draw_halo(&frame,left-1,45);
  paint_field_sprites(screen, FIELD_HEIGHT, &game->sprites, &frame);
}

static void paint_scene_border(const FieldGame *game, FieldScreen screen,
                               const TextPage *border, unsigned backdrop,
                               unsigned margin, unsigned top, unsigned bottom) {
  /* The inner corners cover two extra rows of the underlying picture. */
  static const unsigned upper[3][2] = {{8,8},{7,8},{6,6}};
  static const unsigned lower[3][2] = {{7,7},{8,8},{8,8}};
  for(unsigned y = top; y < bottom; y++) {
    uint8_t pixels[FIELD_WIDTH];
    draw_text_row(pixels,&game->font,border,y);
    unsigned left = margin+5, right = FIELD_WIDTH-margin-5;
    if(y < top+5 || y >= bottom-5) left = right = 128;
    else if(y < top+8 || y >= bottom-8) {
      const unsigned *edge = y < top+8 ? upper[y-top-5] : lower[y+8-bottom];
      left = margin+edge[0];
      right = FIELD_WIDTH-margin-edge[1];
      /* The launch window leaves two more sky pixels visible. */
      if((game->chapter.directScene == 21 || game->chapter.directScene == 16 ||
          game->talk.cursor.script == 89 || game->talk.cursor.script == 140) && y == bottom-8) right += 2;
    }
    for(unsigned x = 0; x < FIELD_WIDTH; x++) {
      if(x >= left && x < right) continue;
      color_pixel(screen[y][x],pixels[x] ? text_colors[2][pixels[x]] : backdrop);
    }
  }
}

static bool paint_snake_way(const FieldGame *game, FieldScreen screen) {
  SpriteTile road[11], goku[17];
  if(!load_snake_way(road, goku)) return false;
  TextPage border = {0};
  if(!draw_window(&border, 3, 3, 26, 17, true)) return false;
  const unsigned backdrop = 4 | (6<<5) | (10<<10);
  for(unsigned y = 1; y < FIELD_HEIGHT; y++)
    for(unsigned x = 0; x < FIELD_WIDTH; x++)
      color_pixel(screen[y][x], backdrop);
  /* The path moves twice as fast as the clouds. */
  unsigned tick = game->chapter.playback.motion;
  for(unsigned y = 29; y < 155; y++) {
    unsigned row = (y-20)/8, line = (y-20)%8;
    for(unsigned x = 24; x < 232; x++) {
      unsigned color = 0;
      for(unsigned layer = SNAKE_ROAD; layer <= SNAKE_CLOUDS; layer++) {
        unsigned u = x - (layer == SNAKE_ROAD ? 2*tick : tick);
        SnakeTile cell = snake_way_tile(layer,row,u/8);
        unsigned ink = road[cell.tile][line][cell.mirror ? 7-u%8 : u%8];
        if(ink) {
          color = road_colors[layer][4*cell.palette+ink];
          break;
        }
      }
      color_pixel(screen[y][x], color);
    }
  }
  draw_flying_goku(game,screen,goku);

  paint_scene_border(game,screen,&border,backdrop,24,24,160);
  return true;
}

static void dim_screen(FieldScreen screen, unsigned brightness);

/* The pods drift one pixel every eight display ticks. They start
 * in formation regardless of the clock inherited from narration. */
static unsigned pod_drift(unsigned clock) {
  unsigned phase = ((clock+6)/8)%8;
  return phase <= 4 ? phase : 8-phase;
}

static bool paint_pods(const FieldGame *game, FieldScreen screen) {
  static const SpritePart tiles[] = {
    {0,0,99,0x2d}, {-8,0,98,0x2d}, {0,-8,97,0x2d}, {-8,-8,96,0x2d}
  };
  const ActorPose pod = {tiles,4,false};
  ActorFrame frame = {0};
  const ChapterPlayback *play = &game->chapter.playback;
  unsigned motion = play->motion, age = play->pageAge;
  bool leaving = !game->talk.visible;
  enum { CLOSE_WINDOW = 10, DEPART = 76, FADE = 103, BLACK = FADE+28 };
  if(leaving && age >= BLACK) return true;
  unsigned clock = play->sceneClock;
  if(!draw_pod_stars(screen,motion,clock)) return false;
  /* The second pod enters eight frames behind the first. They brake
   * together, then drift in opposite directions every eight frames. */
  if(motion >= 33 && (!leaving || age < DEPART+16)) {
    /* Keep the current spacing as both pods fly left at eight pixels per frame. */
    unsigned departing = leaving && age > DEPART ? age-DEPART : 0;
    int travel = 8*(int)departing;
    unsigned formation = motion-departing;
    int front;
    if(motion >= 105) {
      if(formation < 117) formation = 117;
      front = 110+pod_drift(clock+117)-pod_drift(clock+formation);
    } else front = 254 - 2*(int)(motion-33);
    int rear = motion < 105 ? front+16 : 236-front;
    if(front >= travel) draw_pose(&frame,&pod,front-travel,97,0,true,FIELD_HEIGHT,false);
    if(motion >= 41 && rear >= travel)
      draw_pose(&frame,&pod,rear-travel,113,0,true,FIELD_HEIGHT,false);
    paint_field_sprites(screen,FIELD_HEIGHT,&game->sprites,&frame);
  }
  if(leaving && age >= CLOSE_WINDOW) {
    if(age >= FADE) dim_screen(screen,14-(age-FADE)/2);
    return true;
  }
  dim_screen(screen,motion);
  return true;
}

static bool paint_chapter_dialogue(const FieldGame *game, FieldScreen screen) {
  const ChapterPlayback *play = &game->chapter.playback;
  unsigned age = play->pageAge, motion = play->motion;
  bool warning = invasion_warning(game) || landing_dialogue(game);
  unsigned script = game->talk.cursor.script;
  bool retreat = script >= 77 && script <= 79;
  bool namek = game->talk.cursor.script == 160;
  bool arrival = retreat || namek || game->talk.cursor.script == 68;
  bool pods = warning || arrival || game->talk.cursor.script == 87;
  bool leaving = !game->talk.visible;
  unsigned layout = pods ? 0 : 1;
  if(landing_dialogue(game) && ((leaving && age >= (game->event.pass.done ? NAMEK_CLOSE : WARNING_CLOSE)) ||
                               (play->printStart >= NAMEK_AFTER_PASS && age+10 < play->printStart))) return true;
  if(warning && ((leaving && game->talk.cursor.script == 344 && age >= WARNING_CLOSE) ||
                 (play->printStart == WARNING_OPENING && age < WARNING_WINDOW))) return true;
  if(namek && (game->tick < NAMEK_WINDOW || (leaving && age >= 10))) return true;
  if(retreat && (game->tick < (script == 77 ? 97 : 1) || (leaving && age >= 10))) return true;
  if(pods && !warning && !namek && !retreat &&
     (motion < (arrival ? ARRIVAL_WINDOW : POD_WINDOW) || (leaving && age >= (arrival ? 9 : 10))))
    return true;
  if(game->talk.cursor.script == 88 && motion < SNAKE_WINDOW) return true;
  ConversationView view = game->talk;
  TextPage *page = &view.page;
  unsigned first = play->printStart;
  bool invasion = warning || arrival || game->talk.cursor.script == 122;
  unsigned blink = motion-(namek || retreat ? 10 : invasion ? 9 : CHAPTER_BLINK_PHASE);
  if(script == 87) blink += play->sceneClock-POD_CLOCK;
  if(script == 87 && first == POD_NEXT_PAGE && age+1 == first) blink--;
  if(script == 135) blink = motion+CHAPTER_BLINK_PERIOD;
  if(arrival && first == POD_NEXT_PAGE-1 && age < first && (!namek || age)) blink--;
  bool upload = false, arrow = false;
  bool between = (warning && first < WARNING_OPENING) || (arrival && first < (namek ? NAMEK_OPENING : ARRIVAL_OPENING)) ||
                 first == POD_NEXT_PAGE || first == POD_NEW_MESSAGE || first == SNAKE_NEW_MESSAGE;
  if(landing_dialogue(game)) between = first < NAMEK_AFTER_PASS;
  if(retreat) between = play->clearEarly || first == 4;
  if(leaving || (between && age < first) ||
     (script == 78 && play->flightStart && view.cursor.position == 2)) {
    if(leaving || age+1 < first) view.face = play->speaker;
    else if(warning) view.face.palette = play->speaker.palette;
    if(play->clearEarly && (age >= (invasion ? 1 : 2) || (script == 78 && view.cursor.position == 4))) {
      *page = (TextPage){.portrait=pods};
      if(!(arrival && !namek && !retreat && leaving && age == 8) && !draw_menu_layout(page,layout,0)) return false;
      if(leaving && (((namek || retreat) && age == 9) ||
                     (warning && (view.cursor.script == 344 || landing_dialogue(game)) && age+1 >= WARNING_CLOSE))) {
        page->portrait = false;
        for(unsigned row = 20; row < 24; row++)
          memset(&page->tiles[row][4],0,4*sizeof page->tiles[row][0]);
      }
      upload = age == 2;
    } else {
      *page = play->previous;
      arrow = true;
    }
  } else {
    *page = (TextPage){0};
    if(!draw_menu_layout(page,layout,0)) return false;
    if(age >= first) {
      size_t offset = play->offset;
      view.message.source.data += offset;
      view.message.source.size -= offset;
      unsigned tick = age-first;
      upload = tick < play->duration;
      arrow = age >= play->ready;
      if(!arrow && (view.cursor.script == 118 || ((namek || script == 78 || landing_dialogue(game)) && play->fast != UINT32_MAX)) &&
         play->duration >= 2 && tick+1 >= play->duration)
        tick = play->duration-2;
      if(!print_text_speed(page,view.message,view.inserts,tick,play->fast,game->messageSpeed)) return false;
    }
  }
  if(arrow) {
    if(page->promptRow >= TEXT_ROWS || page->promptColumn >= TEXT_COLUMNS) return false;
    page->tiles[page->promptRow][page->promptColumn] = 0x292a-((blink/CHAPTER_BLINK_PERIOD)&1);
  }
  paint_page(game,screen,&view);
  /* Updating the text layer blanks the first visible scanline. */
  if(view.cursor.script == 87 && (upload || (arrow && blink%CHAPTER_BLINK_PERIOD == 0)))
    memset(screen[1],0,sizeof screen[1]);
  return true;
}

static bool paint_arrival(const FieldGame *game, FieldScreen screen) {
  const ChapterPlayback *play = &game->chapter.playback;
  unsigned t = play->motion;
  enum { IMPACT = 68, LAND = 170, EMERGE = 235, LIFT = 268 };
  if(!game->talk.visible && play->pageAge >= ARRIVAL_BLACK) {
    if(play->pageAge >= ARRIVAL_APPROACH) {
      unsigned zoom = play->pageAge-ARRIVAL_APPROACH;
      if(zoom < 147) {
        paint_saiyan_approach(screen,zoom);
        dim_screen(screen,zoom > 132 ? 147-zoom : zoom);
      }
    }
    return true;
  }
  if(t >= IMPACT && t < LAND) {
    if(t >= IMPACT+64) return true;
    draw_pod_descent(screen,&game->pursuit.tiles,IMPACT-1);
    unsigned phase = (t-IMPACT+1)%16;
    unsigned light = phase < 8 ? phase*4 : 31-(phase-8)*4;
    for(unsigned y = 1; y < FIELD_HEIGHT; y++)
      for(unsigned x = 0; x < FIELD_WIDTH; x++)
        for(unsigned c = 0; c < 3; c++) {
          unsigned v = light + (t < IMPACT+7 ? screen[y][x][c]>>3 : 0);
          if(v > 31 || (c == 2 && phase && phase < 8)) v = 31;
          screen[y][x][c] = (v<<3)|(v>>2);
        }
    return true;
  }
  ActorFrame frame = {0};
  StoryCast cast = {0};
  const ChapterGroup *pods = &chapterScenery[t < IMPACT ? FALLING_PODS : LANDED_PODS];
  for(unsigned i = 0; i < pods->count; i++) {
    ChapterPlacement p = pods->members[i];
    unsigned fall = t < IMPACT ? t : 0;
    cast.scenery[i] = (SceneScenery){.occupied=true,.kind=p.kind,.position={p.x-fall,p.y+2*fall}};
  }
  if(t < IMPACT) {
    draw_pod_descent(screen,&game->pursuit.tiles,t);
    if(!draw_story_cast(&frame,&game->actors,&cast,(WorldPoint){0},0,false)) return false;
    unsigned limit = t < 50 ? FIELD_HEIGHT-1 : t < 64 ? 216-6*(t-49) : 128;
    paint_field_sprites(screen+1,limit,&game->sprites,&frame);
    dim_screen(screen,t);
    return true;
  }
  for(unsigned y = 1; y < FIELD_HEIGHT; y++)
    terrain_scanline(&game->terrain.map,&game->background,(WorldPoint){0,y},256,&screen[y][0][0]);
  if(t >= EMERGE) {
    unsigned rise = t < LIFT ? 0 : t < LIFT+40 ? 1+(t-LIFT)/2 : 20;
    unsigned phase = t < 353 ? 3 : ((t-161)/16)%4;
    static const int hover[2][4] = {{1,2,1,0},{-1,-1,0,0}};
    for(unsigned i = 0; i < 2; i++) {
      ChapterPlacement p = chapterCast[SAIYAN_PAIR].members[i];
      cast.actors[i] = (SceneActor){.present=true,.kind=p.kind,.fixed=(p.pose&0x80)!=0,
                                  .motion.position={p.x,p.y-rise+hover[i][phase]}};
    }
  }
  if(!draw_story_cast(&frame,&game->actors,&cast,(WorldPoint){0},0,false)) return false;
  paint_field_sprites(screen+1,239,&game->sprites,&frame);
  if(!paint_chapter_dialogue(game,screen)) return false;
  dim_screen(screen,t-LAND);
  if(!game->talk.visible && play->pageAge >= ARRIVAL_FADE)
    dim_screen(screen,ARRIVAL_BLACK-1-play->pageAge);
  return true;
}

static bool paint_wish(const FieldGame *game, FieldScreen screen, Dragon dragon) {
  for(unsigned y = 1; y < FIELD_HEIGHT; y++)
    for(unsigned x = y < 224 ? 128 : 0; x < FIELD_WIDTH; x++)
      color_pixel(screen[y][x],text_colors[7][3]);
  ConversationView view = game->talk;
  TextPage *page = &view.page;
  const ChapterPlayback *play = &game->chapter.playback;
  unsigned age = play->pageAge;
  if(play->wish == WISH_CLEAR && age < play->ready) age--;
  bool opening = play->wish == WISH_CALL || play->wish == WISH_CLEAR;
  unsigned motion = opening ? 0 : play->wish == WISH_IDLE ? SUMMON_FRAMES : age;
  bool waiting = age < play->ready || age-play->ready < game->tick%CHAPTER_BLINK_PERIOD;
  if(play->wish == WISH_SUMMON || (opening && waiting)) {
    *page = (TextPage){0};
    if(!draw_window(page,16,2,13,26,false)) return false;
    if(age >= play->printStart) {
      view.message.source.data += play->offset;
      view.message.source.size -= play->offset;
      if(!print_batched_text(page,view.message,view.inserts,age-play->printStart,play->fast,
                           game->messageSpeed)) return false;
    }
  } else if(view.visible && view.prompt != THIRD_WISH &&
     page->promptRow < TEXT_ROWS && page->promptColumn < TEXT_COLUMNS)
    page->tiles[page->promptRow][page->promptColumn] = 0x2929+((game->tick/CHAPTER_BLINK_PERIOD)&1);
  paint_page(game,screen,&view);
  if(!draw_dragon(screen,&game->font,dragon,game->tick,motion)) return false;
  if(opening) dim_screen(screen,age);
  if(game->talk.prompt == THIRD_WISH) {
    unsigned middle = 116 + 32*game->talk.selection;
    for(unsigned row = 0; row < 4; row++)
      for(unsigned x = 0; x < 7-2*row; x++) {
        color_pixel(screen[middle-row][152+x], 0x015f);
        color_pixel(screen[middle+row][152+x], 0x015f);
      }
  }
  return true;
}

static bool paint_force_pose(const FieldGame *game, FieldScreen screen) {
  const ChapterPlayback *play = &game->chapter.playback;
  unsigned age = play->pageAge, elapsed = play->motion-FORCE_CLOCK;
  unsigned backdrop = 4 | (6<<5) | (10<<10);
  for(unsigned y = 1; y < FIELD_HEIGHT; y++)
    for(unsigned x = 0; x < FIELD_WIDTH; x++)
      color_pixel(screen[y][x], y >= 29 && y < 155 && x >= 29 && x < 227 ? 0 : backdrop);
  if(elapsed >= play->ready && !draw_force_scene(screen,elapsed-play->ready)) return false;
  TextPage border = {0};
  if(!draw_window(&border,3,3,26,17,true)) return false;
  paint_scene_border(game,screen,&border,backdrop,24,24,160);
  ConversationView view = game->talk;
  view.page = (TextPage){0};
  if(!draw_menu_layout(&view.page,1,0)) return false;
  if(view.visible && age >= play->printStart) {
    if(!print_text_speed(&view.page,view.message,view.inserts,age-play->printStart,UINT32_MAX,1))
      return false;
  } else if(!view.visible && !age) {
    view.page = play->previous;
  }
  if((view.visible && age >= play->ready) || (!view.visible && !age)) {
    if(view.page.promptRow >= TEXT_ROWS || view.page.promptColumn >= TEXT_COLUMNS) return false;
    view.page.tiles[view.page.promptRow][view.page.promptColumn] =
      0x2929+(((play->motion-2)/CHAPTER_BLINK_PERIOD)&1);
  }
  paint_page(game,screen,&view);
  unsigned light = elapsed ? elapsed-1 : 0;
  if(!view.visible && age >= 74) light = age >= 102 ? 0 : 14-(age-74)/2;
  dim_screen(screen,light);
  return true;
}

static bool paint_village(const FieldGame *game, FieldScreen screen) {
  for(unsigned y = 1; y < FIELD_HEIGHT; y++)
    for(unsigned x = 0; x < FIELD_WIDTH; x++) color_pixel(screen[y][x],text_colors[7][3]);
  TextPage border = {0};
  if(!draw_village_scene(screen,game->chapter.playback.motion) ||
     !draw_window(&border,6,2,20,16,false)) return false;
  paint_scene_border(game,screen,&border,text_colors[7][3],48,16,144);
  ConversationView view = game->talk;
  const ChapterPlayback *play = &game->chapter.playback;
  if(play->printStart) {
    view.page = (TextPage){0};
    if(!draw_menu_layout(&view.page,0,0)) return false;
    if(play->pageAge >= play->printStart) {
      unsigned tick = play->pageAge-play->printStart;
      /* The last partial batch is sent with the prompt. */
      if(play->pageAge < play->ready && tick+1 >= play->duration && play->duration >= 2)
        tick = play->duration-2;
      if(!print_batched_text(&view.page,view.message,view.inserts,tick,
                             play->fast,game->messageSpeed)) return false;
    }
  }
  if(view.more && (!play->printStart || play->pageAge >= play->ready) &&
     view.page.promptRow < TEXT_ROWS && view.page.promptColumn < TEXT_COLUMNS)
    view.page.tiles[view.page.promptRow][view.page.promptColumn] =
      0x2929+(((game->chapter.playback.motion-2)/CHAPTER_BLINK_PERIOD)&1);
  paint_page(game,screen,&view);
  unsigned age = play->pageAge;
  dim_screen(screen,age <= 8 ? age : age <= 10 ? 8 : age-2);
  return true;
}

static bool paint_namek_departure(const FieldGame *game, FieldScreen screen) {
  const ChapterPlayback *play = &game->chapter.playback;
  unsigned age = game->talk.visible ? 0 : play->pageAge;
  WorldPoint camera = {256,512};
  for(unsigned y = 1; y < FIELD_HEIGHT; y++)
    terrain_scanline(&game->terrain.map,&game->background,(WorldPoint){camera.x,camera.y+y},
                     FIELD_WIDTH,screen[y][0]);
  ActorFrame frame = {0};
  StoryCast cast = {0};
  ChapterPlacement ship = chapterScenery[4].members[0];
  cast.scenery[0] = (SceneScenery){.occupied=true,.kind=ship.kind,.position={ship.x,ship.y}};
  /* Goku rises for 25 frames, hovers, turns left and flies offscreen. */
  int x = 136, y = 124;
  unsigned pose = 4;
  if(age >= 11) {
    unsigned bob = ((play->motion-2)/8)&1;
    if(age < 36) {
      pose = 10;
      y -= age-10;
    } else if(age < 69) {
      pose = age == 68 ? 16 : 10;
      y = 100+bob;
    } else {
      pose = 23;
      x -= 4*(int)(age-68);
      y = 100+bob;
    }
  }
  draw_pose(&frame,&game->poses[pose],x,y,0,false,240,false);
  if(age >= 36 && (play->motion&1))
    draw_pose(&frame,&game->poses[age <= 68 ? 2 : 1],x,y,0,false,240,false);
  if(age >= 11 && (age < 69 || (play->motion&1))) {
    WorldPoint ground = {camera.x+x,camera.y+136};
    int shadow = 136+flight_shadow_offset(battle_surface(&game->terrain.map,ground));
    draw_pose(&frame,&game->poses[0],x,shadow,0,false,240,false);
  }
  if(!draw_story_cast(&frame,&game->actors,&cast,camera,0,false)) return false;
  if(game->tick >= 2) paint_field_sprites(screen+1,239,&game->sprites,&frame);
  if(!paint_chapter_dialogue(game,screen)) return false;
  unsigned t = game->tick;
  dim_screen(screen,t < 2 ? 0 : t <= 9 ? t-1 : t-2);
  if(age >= 184) dim_screen(screen,age >= 198 ? 0 : 198-age);
  return true;
}

static bool paint_retreat(const FieldGame *game, FieldScreen screen) {
  const ChapterPlayback *play = &game->chapter.playback;
  unsigned script = game->talk.cursor.script;
  unsigned exit = game->talk.visible ? 0 : play->pageAge;
  bool kai = script == 79;
  WorldPoint camera = kai ? (WorldPoint){0,0} : (WorldPoint){768,768};
  for(unsigned y = 1; y < FIELD_HEIGHT; y++)
    terrain_scanline(&game->terrain.map,&game->background,(WorldPoint){camera.x,camera.y+y},
                     FIELD_WIDTH,screen[y][0]);
  ActorFrame frame = {0};
  if(kai) {
    FieldObjects scenery = game->objects;
    memset(scenery.walkers,0,sizeof scenery.walkers);
    unsigned step = ((play->motion-2)/16)&1;
    draw_pose(&frame,actor_shape(step ? WALKER_18_1 : WALKER_18_0),128,96,0,true,240,false);
    if(!draw_field_objects(&frame,&game->actors,&scenery,(WorldView){.camera=camera},game->tick))
      return false;
  } else {
    draw_pose(&frame,actor_shape(PLAYER_0_07),112,124,0,false,240,false);
    if(!play->flightStart || (!play->pageAge && game->tick <= play->flightStart)) {
      draw_pose(&frame,actor_shape(WALKER_19_0),112,96,0,true,240,false);
    } else if(exit <= 9) {
      unsigned walk = game->tick-play->flightStart;
      unsigned step = walk > 49 ? 0 : ((play->motion-2)/16)&1;
      int x = 112+(walk < 48 ? walk/2 : 24);
      draw_pose(&frame,actor_shape(step ? WALKER_19_5 : WALKER_19_4),x,96,0,true,240,true);
    }
    int y = game->tick ? 96 : 95;
    if(script == 77) y = (int)exit-42;
    else if(exit > 10) {
      /* Rise slowly, hover for 32 frames, then accelerate. */
      unsigned ascent = exit+135-play->fadeStart;
      y -= ascent < 76 ? (ascent-10)/2 : 33;
      if(ascent > 108) y -= 8*(int)(ascent-108);
    }
    draw_pose(&frame,actor_shape(SCENERY_22),136,y,0,true,240,false);
  }
  paint_field_sprites(screen+1,239,&game->sprites,&frame);
  if(!paint_chapter_dialogue(game,screen)) return false;
  if(script == 77) dim_screen(screen,game->tick);
  if(kai) dim_screen(screen,game->tick <= 8 ? game->tick : game->tick-1);
  unsigned fade = kai ? 77 : play->fadeStart;
  if(!game->talk.visible && script != 77 && exit >= fade) dim_screen(screen,exit >= fade+28 ? 0 : 14-(exit-fade)/2);
  return true;
}

static bool paint_narrated_scene(const FieldGame *game, FieldScreen screen) {
  const ChapterPlayback *play = &game->chapter.playback;
  ConversationView view = game->talk;
  unsigned script = view.cursor.script, age = game->tick;
  if(!voyage_narration(script) && !raditz_narration(script)) {
    for(unsigned y = 1; y < FIELD_HEIGHT; y++)
      for(unsigned x = 0; x < FIELD_WIDTH; x++) color_pixel(screen[y][x],text_colors[7][3]);
    unsigned top = 24;
    TextPage border = {0};
    if(!draw_window(&border,6,top/8,20,16,false)) return false;
    if(script == 89) {
      unsigned launch = play->flightStart;
      /* The pad starts shaking two frames after the countdown is dismissed. */
      unsigned t = launch && (age >= launch || play->pageAge >= 2) ? age+SHIP_LIFTOFF-launch : 0;
      if(!draw_island_launch(screen,t,play->flightX)) return false;
    } else if(!draw_first_landing(screen,age,play->flightStart)) return false;
    paint_scene_border(game,screen,&border,text_colors[7][3],48,top,top+128);
  }
  unsigned window = script == 140 ? 33 : voyage_narration(script) ? 1 : 0;
  if(age >= window) {
    view.page = (TextPage){0};
    if(!draw_menu_layout(&view.page,1,0)) return false;
    bool arrow = false;
    bool descending = script == 140 && play->flightStart && view.visible && play->pageAge < play->printStart;
    if((!play->pageAge && age) || descending) {
      view.page = play->previous;
      arrow = true;
    } else if(view.visible && play->pageAge >= play->printStart) {
      view.message.source.data += play->offset;
      view.message.source.size -= play->offset;
      unsigned tick = play->pageAge-play->printStart;
      if(!play->flightStart && play->fast != UINT32_MAX && play->pageAge < play->ready &&
         play->duration >= 2 && tick+1 >= play->duration) tick = play->duration-2;
      if(!print_batched_text(&view.page,view.message,view.inserts,tick,
                           play->fast,game->messageSpeed)) return false;
      arrow = play->pageAge >= play->ready;
    }
    if(arrow) {
      if(view.page.promptRow >= TEXT_ROWS || view.page.promptColumn >= TEXT_COLUMNS) return false;
      unsigned blink = descending ? play->motion-play->pageAge : play->motion;
      view.page.tiles[view.page.promptRow][view.page.promptColumn] =
        0x2929+(((blink-2)/CHAPTER_BLINK_PERIOD)&1);
    }
    paint_page(game,screen,&view);
  }
  unsigned light = voyage_narration(script) && age ? age-1 : age;
  if(!view.visible && age >= play->fadeStart) {
    unsigned fade = (age-play->fadeStart)/2;
    light = fade < 14 ? 14-fade : 0;
  }
  dim_screen(screen,light);
  return true;
}

static bool paint_capsule_flight(const FieldGame *game, FieldScreen screen) {
  const ChapterPlayback *play = &game->chapter.playback;
  bool landing = game->talk.cursor.script == 159;
  unsigned age = landing ? play->motion : play->motion-SHIP_CLOCK;
  for(unsigned y = 1; y < FIELD_HEIGHT; y++)
    for(unsigned x = 0; x < FIELD_WIDTH; x++) color_pixel(screen[y][x],text_colors[7][3]);
  TextPage border = {0};
  if(!(landing ? draw_capsule_landing(screen,age) : draw_capsule_launch(screen,age)) || !draw_window(&border,6,3,20,16,false)) return false;
  paint_scene_border(game,screen,&border,text_colors[7][3],48,24,152);
  if(age >= (landing ? LANDING_WINDOW : SHIP_WINDOW)) {
    ConversationView view = game->talk;
    view.page = (TextPage){0};
    if(!draw_menu_layout(&view.page,1,0)) return false;
    if(view.visible && age >= play->printStart) {
      if(!print_text_speed(&view.page,view.message,view.inserts,age-play->printStart,
                           play->fast,game->messageSpeed)) return false;
    } else if(!view.visible && age == play->pageAge) view.page = play->previous;
    if(age >= play->ready && (view.visible || age == play->pageAge)) {
      if(view.page.promptRow >= TEXT_ROWS || view.page.promptColumn >= TEXT_COLUMNS) return false;
      view.page.tiles[view.page.promptRow][view.page.promptColumn] =
        0x2929+(((play->motion-(landing ? 1 : 2))/CHAPTER_BLINK_PERIOD)&1);
    }
    paint_page(game,screen,&view);
  }
  unsigned light = age;
  if(play->fadeStart && age >= play->fadeStart) {
    unsigned fade = (age-play->fadeStart)/(landing ? 1 : 2);
    light = fade < 14 ? 14-fade : 0;
  }
  dim_screen(screen,light);
  return true;
}

static void draw_chamber(ActorFrame *frame, unsigned lid) {
  const ChapterGroup *objects = &chapterScenery[chapterSceneryIndex[RECOVERY_SCENERY]];
  for(unsigned i = 0; i < objects->count; i++) {
    ChapterPlacement part = objects->members[i];
    draw_pose(frame,&scenery_poses[part.kind],part.x,i ? part.y : lid,0,true,FIELD_HEIGHT,false);
  }
}

static void recovery_chamber(const FieldGame *game, FieldScreen screen, unsigned lid) {
  ActorFrame frame = {0};
  if(game->talk.cursor.script == 102) {
    const ChapterPlayback *play = &game->chapter.playback;
    const ChapterPlayer *goku = &chapterPlayers[RECOVERY_WAKE];
    unsigned flight = !game->talk.visible && play->pageAge >= play->flightStart ?
                      play->pageAge-play->flightStart+1 : 0;
    /* The player moves in front of the chamber after the takeoff pose. */
    if(flight <= 1) draw_chamber(&frame,lid);
    if(flight <= WAKE_FLIGHT+1)
      draw_pose(&frame,actor_shape(flight ? PLAYER_0_10 : PLAYER_0_04),goku->x,
                (int)goku->y-12-(flight ? 1+3*(int)(flight-1) : 0),0,false,FIELD_HEIGHT,false);
    if(flight) draw_pose(&frame,actor_shape(PLAYER_0_00),goku->x,goku->y,0,false,FIELD_HEIGHT,false);
    if(flight > 1) draw_chamber(&frame,lid);
  } else {
    draw_chamber(&frame,lid);
    const ChapterPlayer *player = &chapterPlayers[RECOVERY_ROOM];
    draw_pose(&frame,actor_shape(PLAYER_1_06),player->x,player->y-8,0,false,FIELD_HEIGHT,false);
    ChapterPlacement goku = chapterCast[chapterCastIndex[8]].members[0];
    draw_pose(&frame,actor_shape(WALKER_51_0),goku.x,goku.y,0,true,FIELD_HEIGHT,false);
  }
  paint_field_sprites(screen+1,FIELD_HEIGHT-1,&game->sprites,&frame);
}

static bool paint_ship_dialogue(const FieldGame *game, FieldScreen screen, WorldPoint camera) {
  const ChapterPlayback *play = &game->chapter.playback;
  unsigned age = play->pageAge;
  ConversationView view = game->talk;
  memset(screen[0],0,sizeof screen[0]);
  bool boarding = view.cursor.script == 163;
  bool outside = boarding || view.cursor.script == 165;
  if(outside) {
    const ChapterPlayer *player = &chapterPlayers[boarding ? RECOVERY_BOARD : RECOVERY_EXIT];
    ChapterPlacement ship = chapterScenery[chapterSceneryIndex[RECOVERY_SHIP]].members[0];
    unsigned steps = 0;
    if(boarding && !view.visible && age > BOARD_WALK)
      steps = (age > BOARD_FADE ? BOARD_FADE : age)-BOARD_WALK;
    ActorFrame frame = {0};
    unsigned pose = boarding ? PLAYER_1_06+(steps/8)%2 : PLAYER_1_04;
    draw_pose(&frame,actor_shape(pose),player->x-camera.x,player->y-camera.y-8-steps,0,false,FIELD_HEIGHT,false);
    if(boarding) {
      ChapterPlacement goku = chapterCast[chapterCastIndex[6]].members[0];
      draw_pose(&frame,actor_shape(WALKER_51_2),goku.x,goku.y-steps,0,true,FIELD_HEIGHT,false);
    }
    draw_pose(&frame,&scenery_poses[ship.kind],ship.x-camera.x,ship.y-camera.y,0,true,FIELD_HEIGHT,false);
    paint_field_sprites(screen+1,FIELD_HEIGHT-1,&game->sprites,&frame);
    if(play->printStart == BOARD_TEXT && age < BOARD_WINDOW) {
      dim_screen(screen,age);
      return true;
    }
    if(play->printStart == SHIP_EXTERIOR_TEXT && age < SHIP_EXTERIOR_WINDOW) {
      dim_screen(screen,age ? age-1 : 0);
      return true;
    }
    if(!view.visible && age >= CHAMBER_CLOSE) {
      unsigned start = boarding ? BOARD_FADE : SHIP_FADE;
      if(age > start) {
        unsigned elapsed = boarding ? age-start : (age-start+1)/2;
        dim_screen(screen,elapsed >= 15 ? 0 : 15-elapsed);
      }
      return true;
    }
  } else if(view.cursor.script == 102) {
    unsigned lift = 0;
    if(!view.visible) {
      unsigned start = play->flightStart-WAKE_PAUSE-WAKE_TRAVEL;
      if(age >= start) lift = 1+(age-start)/2;
      if(lift > 25) lift = 25;
    }
    recovery_chamber(game,screen,recoveryStops[4]-lift);
    if(play->printStart == WAKE_TEXT && age < WAKE_WINDOW) {
      dim_screen(screen,age);
      return true;
    }
    if(!view.visible && age >= CHAMBER_CLOSE) {
      unsigned fade = play->flightStart+WAKE_FLIGHT;
      if(age > fade) dim_screen(screen,age >= fade+15 ? 0 : fade+15-age);
      return true;
    }
  } else {
    /* The lid reaches its stop one display update after the script starts. */
    unsigned lid = recoveryStops[4];
    bool opening = play->printStart == CHAMBER_OPENING && !age;
    recovery_chamber(game,screen,opening ? lid-1 : lid);
    if(opening) return true;
    if(!view.visible && age >= CHAMBER_CLOSE) {
      if(age > CHAMBER_FADE) {
        unsigned elapsed = age-CHAMBER_FADE;
        dim_screen(screen,elapsed >= 15 ? 0 : 15-elapsed);
      }
      return true;
    }
  }
  bool nextPage = play->printStart == CHAMBER_PAGE;
  bool newSpeaker = play->printStart == SHIP_NEW_SPEAKER;
  if((nextPage && view.visible && age < CHAMBER_PAGE) || (!age && (newSpeaker || !view.visible))) {
    /* Keep the previous page and its prompt frozen during portrait DMA. */
    view.page = play->previous;
    if(age < 3) view.face = play->speaker;
    if(view.cursor.script == 102 && play->clearEarly && age && view.visible) {
      view.page = (TextPage){.portrait=true};
      if(!draw_menu_layout(&view.page,0,0)) return false;
    }
  } else {
    view.page = (TextPage){0};
    if(!draw_menu_layout(&view.page,0,0)) return false;
    if(!view.visible || (newSpeaker && age < SHIP_NEW_SPEAKER)) {
      view.face = play->speaker;
      view.page.portrait = true;
    } else if(age >= play->printStart) {
      view.message.source.data += play->offset;
      view.message.source.size -= play->offset;
      if(!print_text_speed(&view.page,view.message,view.inserts,age-play->printStart,
                           play->fast,game->messageSpeed)) return false;
      if(age >= play->ready)
        view.page.tiles[view.page.promptRow][view.page.promptColumn] =
          0x2929+((play->motion/CHAPTER_BLINK_PERIOD)&1);
    }
  }
  /* The ship applies one step toward magenta to the portrait palette
   * on each upload, including the two frames before the face changes. */
  if(view.cursor.script == 102 || (!outside && nextPage && (age || !view.visible)))
    for(unsigned i = 0; i < 16; i++)
      view.face.palette.colors[i] = scene_color(view.face.palette.colors[i],0x7c1f,1);
  paint_page(game,screen,&view);
  return true;
}

enum { PICCOLO_HOVER = 26, PICCOLO_TURN = 58, PICCOLO_OFFSCREEN = 104 };

/* The same takeoff plays twice. Piccolo carries Gohan away from the
 * battlefield, then leaves him behind in the wilderness. */
static void piccolo_departure(const FieldGame *game, ActorFrame *frame, unsigned age, bool carrying) {
  unsigned motion = game->chapter.playback.motion;
  if(age >= PICCOLO_OFFSCREEN) return;
  if(!age) {
    draw_pose(frame,actor_shape(carrying ? PLAYER_2_09 : PLAYER_2_08),120,124,0,false,240,true);
    return;
  }
  bool rise = age < PICCOLO_HOVER, fly = age > PICCOLO_TURN, pulse = motion&1;
  bool bob = (motion/8)&1;
  int x = 120+(fly ? 4*(int)(age-PICCOLO_TURN) : 0);
  int y = rise ? 124-(int)age : 100+bob;
  unsigned pose = rise ? PLAYER_2_16 : fly ? (bob ? PLAYER_2_24 : PLAYER_2_23)
                                           : (bob ? PLAYER_2_17 : PLAYER_2_16);
  draw_pose(frame,actor_shape(pose),x,y,0,false,240,true);
  if(!rise && pulse)
    draw_pose(frame,actor_shape(fly ? PLAYER_0_01 : PLAYER_0_02),x,y,0,false,240,true);
  if(!fly || pulse) {
    WorldPoint ground = {512+x,576+136};
    int shadow = 136;
    if(carrying) shadow += flight_shadow_offset(battle_surface(&game->terrain.map,ground));
    draw_pose(frame,actor_shape(PLAYER_0_00),x,shadow,0,false,240,true);
  }
}

static void raditz_survivors(const FieldGame *game, ActorFrame *frame, unsigned age) {
  unsigned motion = game->chapter.playback.motion, script = game->talk.cursor.script;
  bool walking = script == 71;
  bool alternate = (motion/16)&1;
  if(script != 73) {
    /* Gohan changes from hanging below Piccolo to flying beside him
     * one frame before Piccolo starts moving horizontally. */
    int x = 136, y = 128;
    if(!walking) {
      if(age < PICCOLO_TURN) {
        x = 128;
        y -= age < PICCOLO_HOVER ? age : PICCOLO_HOVER-1;
      } else {
        x = 120+4*(int)(age-PICCOLO_TURN);
        y = 108;
      }
    }
    if(x < FIELD_WIDTH) draw_pose(frame,actor_shape(alternate ? WALKER_50_1 : WALKER_50_0),x,y,0,true,240,false);
    if(walking) {
      unsigned step = (age/8)&1 ? PLAYER_2_09 : PLAYER_2_08;
      draw_pose(frame,actor_shape(step),96+age,124,0,false,240,true);
    } else piccolo_departure(game,frame,age,true);
  }
  draw_pose(frame,actor_shape(walking ? WALKER_20_2 : WALKER_20_4),160,132,0,true,240,
            script == 73 || age >= 108);
  draw_pose(frame,actor_shape(WALKER_14_0),144,124,0,true,240,false);
  unsigned approach = walking ? 0 : script == 73 || age >= 24 ? 12 : age/2;
  bool moving = script == 72 && age < 53;
  draw_pose(frame,actor_shape(moving && alternate ? WALKER_13_1 : WALKER_13_0),
            128,104+approach,0,true,240,false);
}

static bool paint_clearing(const FieldGame *game, FieldScreen screen) {
  const ChapterPlayback *play = &game->chapter.playback;
  unsigned age = play->pageAge, first = play->printStart;
  bool leaving = !game->talk.visible;
  unsigned script = game->talk.cursor.script;
  bool battlefield = script <= 73;
  bool closing = leaving && (script == 73 || script == 75);
  unsigned window = battlefield ? RADITZ_WINDOW : CLEARING_WINDOW;
  bool opening = first >= window;
  if(closing && age >= CLEARING_FADE+28) return true;
  WorldPoint camera = battlefield ? (WorldPoint){512,576} : (WorldPoint){768,1280};
  for(unsigned y = 1; y < FIELD_HEIGHT; y++)
    terrain_scanline(&game->terrain.map,&game->background,(WorldPoint){camera.x,camera.y+y},
                     FIELD_WIDTH,&screen[y][0][0]);
  ActorFrame frame = {0};
  unsigned travel = leaving && age >= CLEARING_CLOSE ? age-CLEARING_CLOSE : 0;
  if(battlefield) raditz_survivors(game,&frame,travel);
  else {
    if(script == 74) piccolo_departure(game,&frame,travel,false);
    draw_pose(&frame,actor_shape((play->motion/16)&1 ? WALKER_50_1 : WALKER_50_0),
              136,128,0,true,240,false);
  }
  paint_field_sprites(screen+1,FIELD_HEIGHT-1,&game->sprites,&frame);
  if((!opening || age >= window) && (!leaving || age < CLEARING_CLOSE-(script == 71))) {
    ConversationView view = game->talk;
    TextPage *page = &view.page;
    bool previous = leaving || first == CLEARING_PAGE || first == CLEARING_MESSAGE;
    bool arrow = false;
    if(previous && (leaving || age+2 < first)) view.face = play->speaker;
    /* A blink update can clear the old line before the next portrait. */
    bool pending = first == CLEARING_PAGE && age+1 < first && play->motion%CHAPTER_BLINK_PERIOD >= age;
    if(previous && (!age || pending)) {
      *page = play->previous;
      arrow = true;
    } else {
      *page = (TextPage){0};
      if(!draw_menu_layout(page,0,0)) return false;
      page->portrait = previous || age+1 >= first;
      if(leaving && age+1 == CLEARING_CLOSE) {
        page->portrait = false;
        for(unsigned row = 20; row < 24; row++)
          memset(&page->tiles[row][4],0,4*sizeof page->tiles[row][0]);
      }
      if(!leaving && age >= first) {
        view.message.source.data += play->offset;
        view.message.source.size -= play->offset;
        if(!print_text_speed(page,view.message,view.inserts,age-first+1,play->fast,game->messageSpeed)) return false;
        arrow = age >= play->ready;
      }
    }
    if(arrow && page->promptColumn < TEXT_COLUMNS)
      page->tiles[page->promptRow][page->promptColumn] = 0x2929+((play->motion/8)&1);
    paint_page(game,screen,&view);
  }
  if(opening) dim_screen(screen,age);
  if(closing && age >= CLEARING_FADE) dim_screen(screen,14-(age-CLEARING_FADE)/2);
  return true;
}

static bool paint_chapter(const FieldGame *game, FieldScreen screen) {
  unsigned script = game->talk.cursor.script;
  memset(screen, 0, sizeof(FieldScreen));
  if(!game->chapter.narrating && !script) {
    unsigned age = game->chapter.playback.pageAge, pass = game->chapter.line-1;
    if(pass == 3 && age >= LOOKOUT_BLACK) return true;
    if(!draw_lookout(screen,&game->pursuit.tiles,&game->font,pass,age,
                     game->chapter.playback.sceneClock,game->chapter.playback.motion,!game->talk.visible)) return false;
    if(pass == 3 && age >= LOOKOUT_FADE) dim_screen(screen,LOOKOUT_BLACK-age);
    return true;
  }
  ActorFrame frame = {0};
  if(script == 135) {
    const ChapterPlayback *play = &game->chapter.playback;
    unsigned age = play->pageAge;
    if(!game->talk.visible && age >= 40) return true;
    if(game->talk.visible) {
      if(!paint_chapter_dialogue(game,screen)) return false;
      dim_screen(screen,age);
    } else {
      ConversationView view = game->talk;
      view.page = play->previous;
      view.page.tiles[view.page.promptRow][view.page.promptColumn] =
        0x2929+((play->motion/CHAPTER_BLINK_PERIOD)&1);
      if(age) {
        view.page = (TextPage){0};
        if(!draw_menu_layout(&view.page,1,0)) return false;
      }
      paint_page(game,screen,&view);
      if(age >= 12) dim_screen(screen,14-(age-12)/2);
    }
    return true;
  }
  if(script == 86) return paint_wish(game,screen,SHENRON);
  if(script >= 172 && script <= 174) return paint_wish(game,screen,PORUNGA);
  if(script == 175) {
    for(unsigned y = 0; y < FIELD_HEIGHT; y++)
      terrain_scanline(&game->terrain.map, &game->background, (WorldPoint){1152,128+y},
                       FIELD_WIDTH, &screen[y][0][0]);
    StoryCast cast = {0};
    cast.actors[0] = (SceneActor){.present=true,.kind=41,.motion.position={112,120}};
    for(unsigned i = 0; i < 2; i++)
      cast.actors[i+1] = (SceneActor){.present=true,.kind=54,.fixed=true,.pose=2+i,
                                      .motion.position={128,146}};
    if(!draw_story_cast(&frame, &game->actors, &cast, (WorldPoint){0}, 0, false)) return false;
    draw_pose(&frame, &game->poses[4], 132, 108, 0, false, FIELD_HEIGHT, false);
  } else if(script == 102 || (script >= 163 && script <= 165)) {
    bool corridor = script == 163 && !game->talk.visible && game->tick;
    WorldPoint camera = corridor || script == 164 || script == 102 ? (WorldPoint){0,0} : (WorldPoint){1856,768};
    for(unsigned y = 0; y < FIELD_HEIGHT; y++)
      terrain_scanline(&game->terrain.map, &game->background, (WorldPoint){camera.x,camera.y+y},
                       FIELD_WIDTH, &screen[y][0][0]);
    if(corridor) {
      memset(screen[0],0,sizeof screen[0]);
      unsigned age = game->tick-1;
      RecoveryTiming timing = recovery_timing();
      if(age >= timing.chamber) {
        unsigned t = age-timing.chamber;
        unsigned lid = chapterScenery[chapterSceneryIndex[RECOVERY_SCENERY]].members[0].y;
        unsigned drop = recoveryStops[4]-lid;
        /* The lid moves every other tick and appears one frame later. */
        unsigned remaining = (timing.dialogue-age+2)/2;
        if(remaining < drop) lid = recoveryStops[4]-remaining;
        recovery_chamber(game,screen,lid);
        dim_screen(screen,t ? t-1 : 0);
        return true;
      }
      CarryPose carry = recovery_pose(age);
      const ChapterPlacement *body = chapterCast[chapterCastIndex[7]].members;
      const ChapterPlayer *start = &chapterPlayers[RECOVERY_HALL];
      draw_pose(&frame,actor_shape(PLAYER_1_06+carry.pose-6),carry.x,carry.y-8,0,false,FIELD_HEIGHT,false);
      draw_pose(&frame,actor_shape(carry.leg%2 ? WALKER_51_4 : WALKER_51_2),
                carry.x+body->x-start->x,carry.y+body->y-start->y,0,true,FIELD_HEIGHT,false);
      paint_field_sprites(screen+1,FIELD_HEIGHT-1,&game->sprites,&frame);
      if(age >= timing.fade) dim_screen(screen,age >= timing.fade+16 ? 0 : timing.fade+16-age);
      else dim_screen(screen,age ? age-1 : 0);
      return true;
    }
    return paint_ship_dialogue(game,screen,camera);
  } else if(script >= 197 && script <= 201) {
    const ForceCamera *camera = &game->chapter.playback.force;
    paint_force_entry(screen,script-197,camera);
    if(camera->pause >= 3 && camera->pause <= 64) {
      ConversationView view = game->talk;
      view.page = (TextPage){0};
      if(!draw_menu_layout(&view.page,1,0)) return false;
      if(camera->pause >= 11 &&
         !print_text_speed(&view.page,view.message,view.inserts,camera->pause-11,UINT32_MAX,1))
        return false;
      paint_page(game,screen,&view);
    }
    if(script == 197) dim_screen(screen,camera->tick ? camera->tick-1 : 0);
    return true;
  } else if(script == 105) {
    return paint_force_pose(game,screen);
  } else if(script == 160) {
    return paint_namek_departure(game,screen);
  } else if(script == 205 || script == 176) {
    BattleImage image;
    if(!load_battle_sky(&image)) return false;
    EnemyParty cast = {0};
    if(script == 176) {
      cast.slots[0] = (Enemy){.present=true,.type=F_VEGETA80,.position={128,96}};
    } else {
      cast.slots[0] = (Enemy){.present=true,.type=F_VEGETA,.position={64,96}};
      cast.slots[1] = (Enemy){.present=true,.type=F_ZARBON,.position={192,96}};
    }
    if(!draw_enemy_party(&image, &cast, &game->battle.rules.catalog, game->battle.art)) return false;
    paint_panel(screen, &image, 0, 8, BATTLE_WIDTH, BATTLE_HEIGHT);
  } else if(script == 99 || script == 100) {
    return paint_village(game,screen);
  } else if(script == 126 || script == 159) {
    return paint_capsule_flight(game,screen);
  } else if(script == 120) {
    for(unsigned y = 0; y < FIELD_HEIGHT; y++)
      for(unsigned x = 0; x < FIELD_WIDTH; x++) color_pixel(screen[y][x], text_colors[7][3]);
    if(!draw_capsule_scene(screen,game->tick)) return false;
    TextPage border = {0};
    if(!draw_window(&border,6,3,20,16,false)) return false;
    for(unsigned y = 24; y < 152; y++) {
      uint8_t pixels[FIELD_WIDTH];
      draw_text_row(pixels,&game->font,&border,y);
      for(unsigned x = 48; x < 208; x++)
        if(pixels[x] > 1) color_pixel(screen[y][x],text_colors[2][pixels[x]]);
    }
  } else if(script >= 77 && script <= 79) {
    return paint_retreat(game,screen);
  } else if(script == 150) {
    WorldPoint camera = {776,1880};
    for(unsigned y = 0; y < FIELD_HEIGHT; y++)
      terrain_scanline(&game->terrain.map, &game->background, (WorldPoint){camera.x,camera.y+y},
                       FIELD_WIDTH, &screen[y][0][0]);
    if(!draw_field_objects(&frame, &game->actors, &game->objects, (WorldView){.camera=camera},
                           game->tick)) return false;
  } else if(raditz_narration(script) || script == 89 || voyage_narration(script) || script == 140) {
    return paint_narrated_scene(game,screen);
  } else if(script == 68) {
    return paint_arrival(game,screen);
  } else if(script == 122) {
    const ChapterPlayback *play = &game->chapter.playback;
    unsigned age = play->pageAge;
    bool leaving = !game->talk.visible;
    if(leaving && age >= FLIGHT_FADE+28) return true;
    unsigned departure = leaving && age > FLIGHT_DEPART ? age-FLIGHT_DEPART : 0;
    bool lateScroll = leaving && age == 1 && play->motion%CHAPTER_BLINK_PERIOD == 1;
    if(!draw_saiyan_flight(screen,&game->pursuit.tiles,play->motion,departure,lateScroll)) return false;
    if(play->motion >= FLIGHT_WINDOW && (!leaving || age < 9) &&
       !paint_chapter_dialogue(game,screen)) return false;
    dim_screen(screen,leaving && age >= FLIGHT_FADE ? 14-(age-FLIGHT_FADE)/2 : play->motion);
    return true;
  } else if(script == 118) {
    unsigned age = game->chapter.playback.pageAge;
    bool reading = game->talk.visible;
    if(reading && age <= 9) return true;
    if(!reading && age >= PLANET_FADE+28) {
      if(age >= PLANET_ZOOM && age < PLANET_ZOOM+PLANET_ZOOM_LENGTH)
        return paint_planet_approach(screen,age-PLANET_ZOOM);
      return true;
    }
    if(!paint_chapter_dialogue(game,screen)) return false;
    if(reading) dim_screen(screen,age-9);
    else if(age >= PLANET_FADE) dim_screen(screen,14-(age-PLANET_FADE)/2);
    return true;
  } else if(script == 88) {
    const ChapterPlayback *play = &game->chapter.playback;
    bool fading = play->fadeStart && play->pageAge >= play->fadeStart;
    if(fading && play->pageAge >= play->fadeStart+28) return true;
    if(!paint_snake_way(game, screen)) return false;
    if(!paint_chapter_dialogue(game,screen)) return false;
    dim_screen(screen,fading ? 14-(play->pageAge-play->fadeStart)/2 : play->motion);
    return true;
  } else if(script == 87) {
    return paint_pods(game,screen) && paint_chapter_dialogue(game,screen);
  } else if(script >= 71 && script <= 75) {
    return paint_clearing(game,screen);
  }
  paint_field_sprites(screen, FIELD_HEIGHT, &game->sprites, &frame);
  paint_page(game,screen,&game->talk);
  return true;
}

/* Mosaic is applied to background layers before compositing sprites. */
static void mosaic_background(FieldScreen screen, unsigned block) {
  memset(screen[0],0,sizeof screen[0]);
  if(block <= 1) return;
  for(unsigned y = 1; y < FIELD_HEIGHT; y++)
    for(unsigned x = 0; x < FIELD_WIDTH; x++)
      for(unsigned c = 0; c < 3; c++)
        screen[y][x][c] = screen[y-(y-1)%block][x-x%block][c];
}

static void dim_screen(FieldScreen screen, unsigned brightness) {
  if(brightness >= 15) return;
  for(unsigned y = 1; y < FIELD_HEIGHT; y++)
    for(unsigned x = 0; x < FIELD_WIDTH; x++)
      for(unsigned c = 0; c < 3; c++) screen[y][x][c] = screen[y][x][c]*brightness/15;
}

static unsigned stat_value(TextPage *page, unsigned x, unsigned y, unsigned value) {
  uint8_t digits[8];
  TextSpan number = amount_text(digits,value);
  write_card_name(page,x,y,number);
  return x+number.size;
}

static void stat_pair(TextPage *page, unsigned y, unsigned value, unsigned maximum) {
  unsigned slash = stat_value(page,20,y,value);
  page->tiles[y][slash] = 0x248f;
  stat_value(page,slash+1,y,maximum);
}

static bool fighter_panel(TextPage *page, BattleImage *sky, const Hero *hero, unsigned school) {
  Portrait portrait;
  if(!load_portrait(&portrait,hero->type) || school >= 7) return false;
  draw_window(page,10,2,20,8,false);
  draw_portrait(sky,&portrait,104,16);
  for(unsigned y = 2; y < 6; y++)
    for(unsigned x = 13; x < 17; x++) page->tiles[y][x] = 0;
  page->tiles[4][11] = 0x24ee;
  page->tiles[4][12] = 0x24ef;
  page->tiles[6][11] = 0x2480+hero->level/10;
  page->tiles[6][12] = 0x2480+hero->level%10;
  page->tiles[6][13] = 0x2d17;
  page->tiles[6][16] = 0x2c95;
  page->tiles[7][13] = 0x2ca2;
  page->tiles[7][16] = 0x2d18;
  const SuitSymbol *symbol = &suit_symbols[school];
  for(unsigned i = 0; i < 4; i++)
    page->tiles[6+i/2][14+i%2] = 0x2000 | (symbol->palette<<10) | symbol->tiles[i];
  stat_pair(page,4,hero->hp,hero->maxHp);
  stat_pair(page,6,hero->ki,hero->maxKi);
  stat_value(page,20,8,hero->power);
  return true;
}

static bool draw_card_effect(TextPage *page) {
  MessageBuffer encoded;
  if(!encode_message(&encoded,message_text(7,6))) return false;
  TextMessage text = {{encoded.bytes,encoded.size},16,23,false};
  TextSpan inserts[6] = {0};
  if(!draw_menu_layout(page,LAYOUT_CARD_EFFECT,0)) return false;
  return print_text(page,text,inserts,UINT32_MAX,0) != 0;
}

static bool draw_techniques(TextPage *page, const CommandMenu *menu, const BattlePrompt *prompt) {
  unsigned age = prompt->age;
  unsigned cursor = prompt->delay || age < prompt->cursorTick ? prompt->cursor : menu->cursor;
  const CommandHero *hero = &menu->heroes[menu->hero];
  const MoveList *moves = hero->moves;
  unsigned selected = technique_index(moves,cursor);
  if(!selected) return false;
  if(!draw_menu_layout(page,LAYOUT_TECHNIQUES,0)) return false;
  unsigned first = cursor < 7 ? 0 : cursor-6;
  for(unsigned row = 0; row < 7; row++) {
    unsigned index = technique_index(moves,first+row);
    if(!index) break;
    NameBuffer name;
    TextSpan span;
    if(!dialogue_insert(&span,&name,0x2000 | moves->entries[index].id) ||
       !write_card_name(page,16,12+2*row,span)) return false;
  }
  if(age >= 7) {
    bool changed = prompt->cursorTick && age >= prompt->cursorTick &&
                   (age+1)/8 == (prompt->cursorTick+1)/8;
    page->tiles[12+2*(cursor-first)][15] = prompt->delay || changed ? 0x2928 : 0x2927+((age+1)/8)%2;
  }
  uint8_t glyphs[4];
  TextSpan label;
  if(!encode_name(&label,glyphs,sizeof glyphs,"しょうひ") ||
     !write_card_name(page,16,27,label)) return false;
  page->tiles[27][20] = 0x248d;
  page->tiles[27][21] = 0x248e;
  unsigned cost = technique_cost(menu,moves->entries[selected]);
  for(unsigned i = 0; i < 3; i++,cost /= 10) page->tiles[27][27-i] = 0x2480+cost%10;
  return true;
}

static bool draw_target_list(TextPage *page, const Encounter *fight, unsigned cursor,
                             unsigned age, bool inBag) {
  draw_window(page,14,17,16,12,false);
  if(!enemy_target_tiles(page,&fight->enemies,fight->scouter)) return false;
  if(age < 7 || cursor >= ENEMY_SLOTS) return true;
  unsigned i = enemy_at_column(cursor);
  const Enemy *enemy = &fight->enemies.slots[i];
  if(!enemy->present) return true;
  unsigned row = 19+2*cursor;
  unsigned blink = (age-7)/8%2;
  page->tiles[row][15] = 0x2928-blink;
  if(inBag) {
    /* The bag shifts the sky up 32 pixels. Outer fighters use tile
     * origins, inner fighters use pixel anchors. Aim above the head. */
    const EnemyType *type = &fight->rules.catalog->types[enemy->type];
    int x = enemy->position.x, top = enemy->position.y;
    if(i >= SPRITE_SLOTS) {
      x = x*8 + type->shape.width*4;
      top *= 8;
    } else top += 3 - type->anchor.y;
    int y = top > 48 ? (top-48)/8 : 1;
    if(x/8 < TEXT_COLUMNS && y < 17) page->tiles[y][x/8] = 0x2970;
  } else {
    unsigned x = enemy->position.x/8, y = enemy->position.y/8;
    if(x && y >= 7) page->tiles[y-7][x-1] = 0x2970+blink;
  }
  return true;
}

/* Each card moves one tile at a time. The next card starts after
 * four three-frame steps and a one-frame pause. */
static unsigned hand_column(const BattlePrompt *p, unsigned index) {
  unsigned column = 10+4*index;
  if(p->step != SLIDE_HAND || index < p->card) return column;
  unsigned start = p->slideStart+13*(index-p->card);
  if(p->age < start) return column+4;
  unsigned steps = (p->age-start)/3;
  return column+(steps < 3 ? 3-steps : 0);
}

static bool draw_confirmation(TextPage *page, unsigned cursor, unsigned blink, bool save, bool showCursor) {
  uint8_t glyphs[10];
  TextSpan question;
  if(!encode_name(&question,glyphs,sizeof glyphs,menu_questions[save]) ||
     !write_card_name(page,18,23,question) || !draw_battle_labels(page,ORDER_LABELS)) return false;
  return !showCursor || draw_menu_cursor(page,save ? SAVE_WINDOW : ORDER_CONFIRM_WINDOW,cursor,blink);
}

static bool draw_settings(TextPage *page, const Hero *heroes, const BattlePrompt *p,
                          unsigned blink, bool showCursor) {
  if(p->step == BATTLE_MENU || p->step == FIELD_SETTINGS) {
    bool field = p->step == FIELD_SETTINGS;
    if(!draw_menu_layout(page,field ? LAYOUT_FIELD : LAYOUT_SETTINGS,0) ||
       !draw_battle_labels(page,field ? FIELD_LABELS : MENU_LABELS)) return false;
    return !showCursor || draw_menu_cursor(page,field ? FIELD_WINDOW : SETTINGS_WINDOW,p->cursor,blink);
  }
  if(p->step == SET_SPEED) {
    if(!draw_menu_layout(page,LAYOUT_SPEED,0)) return false;
    if(!draw_battle_labels(page,SPEED_LABELS)) return false;
    return !showCursor || draw_menu_cursor(page,SPEED_WINDOW,p->cursor,blink);
  } else if(p->step == SET_ORDER || p->step == CONFIRM_ORDER) {
    unsigned count = 0;
    for(unsigned i = 0; i < ALLY_SLOTS; i++) count += heroes[i].active;
    if(!draw_menu_layout(page,LAYOUT_REORDER,count)) return false;
    unsigned row = 4;
    for(unsigned i = 0; i < ALLY_SLOTS; i++) {
      if(!heroes[i].active) continue;
      unsigned rank = 0;
      while(rank < p->chosen && p->order[rank] != i) rank++;
      NameBuffer name;
      TextSpan span;
      if(heroes[i].path >= GROWTH_PATHS ||
         !encode_name(&span,name.glyphs,sizeof name.glyphs,fighter_names[heroes[i].path])) return false;
      if(rank == p->chosen) {
        if(!write_card_name(page,4,row,span)) return false;
        if(showCursor && i == p->cursor && !draw_menu_cursor(page,ORDER_WINDOW,(row-4)/2,blink)) return false;
      } else if(!write_card_name(page,22,4+2*rank,span)) return false;
      page->tiles[row][21] = 0x2481+(row-4)/2;
      row += 2;
    }
    if(p->step == CONFIRM_ORDER) {
      if(!draw_menu_layout(page,LAYOUT_ORDER_CONFIRM,0)) return false;
      return draw_confirmation(page,p->cursor,blink,false,showCursor);
    }
  }
  return true;
}

static void paint_command_page(const FieldGame *game, FieldScreen screen, const BattleImage *image,
                               const TextPage *page, unsigned height) {
  if(image) paint_panel(screen,image,0,0,BATTLE_WIDTH,height);
  memset(screen[0],0,sizeof screen[0]);
  for(unsigned y = 16; y < FIELD_HEIGHT; y++) {
    uint8_t pixels[FIELD_WIDTH];
    draw_text_row(pixels,&game->font,page,y);
    for(unsigned x = 0; x < FIELD_WIDTH; x++) {
      unsigned palette = (page->tiles[y/8][x/8]>>10)&7;
      if(pixels[x]) color_pixel(screen[y][x],text_colors[palette][pixels[x]]);
      else if(y >= height) color_pixel(screen[y][x],text_colors[7][3]);
    }
  }
}

static bool stats_portrait(FieldScreen screen, const StatusParty *party, unsigned slot, unsigned x, unsigned y) {
  const Hero *hero = &party->heroes[slot];
  Portrait portrait;
  if(hero->path >= GROWTH_PATHS || !load_portrait(&portrait,hero->type)) return false;
  unsigned palette = status_palette(party,slot);
  if(palette != 5 && !actor_palette(&portrait.palette,palette == 7 ? F_PICCOLO : F_GOKU)) return false;
  for(unsigned row = 0; row < PORTRAIT_SIZE; row++)
    for(unsigned col = 0; col < PORTRAIT_SIZE; col++) {
      unsigned ink = portrait.pixels[row][col];
      if(ink) color_pixel(screen[y*8+row][x*8+col],portrait.palette.colors[ink]);
    }
  return true;
}

static bool draw_stats(const FieldGame *game, FieldScreen screen, const BattlePrompt *p,
                       bool field, bool portraits) {
  const FieldBattle *b = &game->battle;
  StatusParty party = status_party(b);
  bool loading = game->loadMenu.confirming;
  if(loading) party.heroes = game->loadMenu.heroes[game->loadMenu.slot];
  TextPage page = {0};
  if(party.battle) {
    paint_panel(screen,&b->backdrop,0,0,BATTLE_WIDTH,SKY_ROWS*8);
    for(unsigned y = SKY_ROWS*8; y < BATTLE_HEIGHT; y++)
      for(unsigned x = 0; x < BATTLE_WIDTH; x++) color_pixel(screen[y][x],text_colors[7][3]);
  }
  bool showCursor = true, blink = (p->age/8)%2;
  if(field) {
    memset(screen,0,sizeof(FieldScreen));
    unsigned start = p->step == FIGHTER_STATS ? 12 : (p->returning ? 14 : 74)+party.heroes[8].active;
    showCursor = p->age >= start;
    if(showCursor) {
      unsigned phase = (p->age-start)/8;
      blink = !(phase&1) || (p->cursorTick >= start && (p->cursorTick-start)/8 == phase);
    }
  }
  unsigned arrow = 0x2927+blink;
  if(loading || p->step == VIEW_STATS) {
    if(!draw_menu_layout(&page,LAYOUT_STATS,0)) return false;
    TextPage frame = page;
    status_grid_frame(&frame,party.battle != NULL);
    if(!party_status_tiles(&page,&party)) return false;
    for(unsigned i = 0; i < ALLY_SLOTS; i++) {
      unsigned x = 10+8*(i%3), y = 2+8*(i/3);
      if(party.heroes[i].active) {
        if(portraits && !stats_portrait(screen,&party,i,x,y)) return false;
      } else if(!loading && !field) {
        /* The portable background has no portrait layer behind vacant cells. */
        for(unsigned row = y; row < y+4; row++)
          memcpy(&page.tiles[row][x],&frame.tiles[row][x],4*sizeof(uint16_t));
      }
    }
    if(loading && !game->loadMenu.delay) {
      if(!draw_menu_window(&page,69,0) || !draw_battle_labels(&page,LOAD_LABELS)) return false;
      if(game->loadMenu.arrow)
        page.tiles[25+2*game->loadMenu.cursor][25] = game->loadMenu.arrow;
    } else if(!loading && showCursor) page.tiles[3+8*(p->cursor/3)][9+8*(p->cursor%3)] = arrow;
  } else {
    /* The previous sprites survive the first frame under the new text. */
    if(!portraits) {
      for(unsigned i = 0; i < ALLY_SLOTS; i++)
        if(party.heroes[i].active && !stats_portrait(screen,&party,i,10+8*(i%3),2+8*(i/3))) return false;
    }
    if(!draw_menu_layout(&page,LAYOUT_FIGHTER,0)) return false;
    if(!fighter_status_tiles(&page,&party,p->actor,p->cursor) ||
       (portraits && !stats_portrait(screen,&party,p->actor,6,22))) return false;
    if(showCursor && !draw_menu_cursor(&page,TECHNIQUE_WINDOW,p->cursor,blink)) return false;
  }
  paint_command_page(game,screen,NULL,&page,party.battle ? BATTLE_HEIGHT : FIELD_HEIGHT);
  return true;
}

static bool render_stats(const FieldGame *game, FieldScreen screen) {
  return draw_stats(game,screen,&game->battle.prompt,false,true);
}

static bool render_slots(const FieldGame *game, FieldScreen screen) {
  for(unsigned y = 1; y < FIELD_HEIGHT; y++)
    for(unsigned x = 0; x < FIELD_WIDTH; x++)
      color_pixel(screen[y][x],text_colors[7][3]);
  TextPage page = {0};
  TextSpan question;
  uint8_t glyphs[11];
  if(!draw_menu_window(&page,65,0) ||
     !encode_name(&question,glyphs,sizeof glyphs,load_question) ||
     !write_card_name(&page,18,4,question)) return false;
  for(unsigned i = 0; i < SAVE_SLOTS; i++)
    if(!draw_menu_window(&page,66+i,0) ||
       !draw_save_preview(&page,i,game->loadMenu.status[i],game->loadMenu.heroes[i])) return false;
  if(game->loadMenu.arrow)
    page.tiles[7+7*game->loadMenu.cursor][25] = game->loadMenu.arrow;
  paint_command_page(game,screen,NULL,&page,FIELD_HEIGHT);
  return true;
}

static bool render_load_menu(const FieldGame *game, FieldScreen screen) {
  const LoadMenu *menu = &game->loadMenu;
  unsigned elapsed = LOAD_QUESTION-menu->delay;
  bool party = menu->confirming && elapsed >= PARTY_FADE_START;
  int light;
  if(menu->fadeOut) light = SAVE_EXIT_FRAMES-(int)menu->fadeOut;
  else if(party) light = (int)elapsed-PARTY_FADE_START+1;
  else if(menu->confirming) light = 16-(int)elapsed;
  else light = menu->age < SLOT_FADE_START ? 0 : (int)(menu->age-SLOT_FADE_START)+1;
  memset(screen,0,sizeof(FieldScreen));
  if(light <= 0) return true;
  if(!(party ? render_stats(game,screen) : render_slots(game,screen))) return false;
  if(light < 15) {
    if(!menu->fadeOut && (party || !menu->confirming)) mosaic_background(screen,16-light);
    dim_screen(screen,light);
  }
  return true;
}

static bool inventory_window(const FieldGame *game) {
  return game->bag.fromMenu && (game->bag.mode == BAG_BROWSE || game->bag.mode == BAG_ACTION ||
         game->bag.mode == BAG_DISCARD || game->bag.mode == BAG_WARNING ||
         game->bag.mode == BAG_TARGET || game->bag.mode == BAG_RECOVER || game->bag.mode == BAG_NO_EFFECT ||
         game->bag.mode == BAG_HAND || game->bag.mode == BAG_CHANGING_HAND ||
         game->bag.mode == BAG_HAND_WARNING);
}

static bool menu_label(TextPage *page, unsigned x, unsigned y, const char *label) {
  uint8_t glyphs[32];
  TextSpan span;
  return encode_name(&span,glyphs,sizeof glyphs,label) && write_card_name(page,x,y,span);
}

static bool inventory_portrait(FieldScreen screen, unsigned face, unsigned palette, unsigned left, unsigned top) {
  Portrait portrait;
  if(!load_portrait(&portrait,PORTRAIT_ELDER+face)) return false;
  if(face != palette) {
    Portrait previous;
    if(!load_portrait(&previous,PORTRAIT_ELDER+palette)) return false;
    portrait.palette = previous.palette;
  }
  for(unsigned y = 0; y < PORTRAIT_SIZE; y++)
    for(unsigned x = 0; x < PORTRAIT_SIZE; x++) {
      unsigned ink = portrait.pixels[y][x];
      if(ink) color_pixel(screen[top+y][left+x],portrait.palette.colors[ink]);
    }
  return true;
}

static bool no_effect_window(TextPage *page, unsigned age, bool restoring) {
  if(age >= 2 || restoring) {
    if(!draw_menu_layout(page,LAYOUT_NO_EFFECT,0) || !draw_battle_labels(page,NO_EFFECT_LABELS))
      return false;
  }
  return true;
}

static bool draw_recovery_menu(const FieldGame *game, TextPage *page, const StatusParty *party) {
  unsigned slot = game->bag.hero, age = game->bag.cursorAge;
  if(!recovery_target_tiles(page,party,slot)) return false;
  if(!draw_card_price(page,&game->inventory,game->bag.slot,4,27)) return false;
  unsigned row = 0;
  for(unsigned i = 0; i < slot; i++) row += hero_available(&party->heroes[i]);
  bool noEffect = game->bag.mode == BAG_NO_EFFECT || game->bag.redraw == DISMISS_NO_EFFECT;
  bool applying = game->bag.mode == BAG_RECOVER || noEffect;
  bool blink = applying || game->bag.movedCursor || (age >= 11 && ((age-3)/8)%2);
  if(game->bag.redraw == CLOSE_TARGET) blink = game->bag.heldBlink;
  if((applying || age >= 11 || game->bag.redraw == CLOSE_TARGET) &&
     !draw_menu_cursor(page,RECOVERY_WINDOW,row,blink)) return false;
  return !noEffect || no_effect_window(page,age,game->bag.redraw == DISMISS_NO_EFFECT);
}

static bool draw_field_hand(const FieldGame *game, TextPage *page) {
  const HandChange *change = &game->bag.change;
  unsigned age = game->bag.cursorAge;
  if(!hand_item_tiles(page,&game->battle.party.hand,change)) return false;
  if(!draw_card_price(page,&game->inventory,game->bag.slot,4,27)) return false;
  if(affects_whole_hand(change->type)) return true;
  bool warning = game->bag.mode == BAG_HAND_WARNING || game->bag.redraw == DISMISS_HAND_WARNING;
  bool picking = game->bag.mode == BAG_HAND && !warning;
  bool closing = game->bag.redraw == CLOSE_HAND;
  if(!picking || closing || age >= 10) {
    bool blink = closing ? game->bag.heldBlink : picking && ((age-2)/8)%2;
    page->tiles[3][9+4*change->slot] = 0x2929+blink;
  }
  return !warning || no_effect_window(page,age,game->bag.redraw == DISMISS_HAND_WARNING);
}

static bool render_inventory(const FieldGame *game, FieldScreen screen) {
  bool dropping = game->bag.redraw == DROP_CARD;
  const SupportInventory *cards = dropping ? &game->bag.beforeDrop : &game->inventory;
  /* The portrait tiles arrive first, then the palette, then the
   * list and description. Keep the previous selection visible until
   * its replacement reaches the screen. */
  unsigned delay = game->bag.listDelay;
  bool opening = delay && !game->bag.movedCursor;
  bool moving = delay && game->bag.movedCursor;
  bool closing = game->bag.closingTicks != 0;
  unsigned slot = moving || dropping ? game->bag.previousSlot : game->bag.slot;
  if(slot >= cards->count || game->bag.slot >= cards->count || cards->count > SUPPORT_CAPACITY) return false;
  unsigned start = slot/INVENTORY_ROWS*INVENTORY_ROWS, rows = cards->count-start;
  if(rows > INVENTORY_ROWS) rows = INVENTORY_ROWS;
  TextPage page = {0};
  FieldCommandMenu root = field_command_menu(game);
  StatusParty party = status_party(&game->battle);
  bool target = (game->bag.mode == BAG_TARGET && game->bag.cursorAge >= 4) ||
                game->bag.mode == BAG_RECOVER || game->bag.mode == BAG_NO_EFFECT ||
                game->bag.redraw == CLOSE_TARGET || game->bag.redraw == DISMISS_NO_EFFECT;
  unsigned portrait = !target ? 1 : game->bag.target.portraitDelay ?
                      game->bag.target.previousHero : game->bag.hero;
  if(portrait >= ALLY_SLOTS) return false;
  if(party.heroes[portrait].active && !stats_portrait(screen,&party,portrait,26,2)) return false;
  if(!game->talk.search.replacing && (!draw_menu_window(&page,root.window,0) ||
     !draw_battle_labels(&page,root.labels) ||
     !draw_menu_cursor(&page,root.window,root.rows-2,false))) return false;
  if(opening && delay > 3) {
    if(!stats_portrait(screen,&party,0,2,2)) return false;
    paint_command_page(game,screen,NULL,&page,FIELD_HEIGHT);
    return true;
  }
  if(!draw_menu_layout(&page,LAYOUT_INVENTORY,rows)) return false;
  if(!draw_inventory_list(&page,&game->cardNames,cards,slot)) return false;
  unsigned age = game->bag.cursorAge;
  bool restoring = game->bag.redraw != LIST_READY;
  bool browsing = !restoring && (game->bag.mode == BAG_BROWSE || closing);
  bool blink = restoring ? game->bag.heldBlink :
               browsing ? inventory_blink(game) : (age && ((age-1)/8)%2);
  if(moving) blink = game->bag.previousBlink;
  if(!restoring && !browsing && game->bag.movedCursor) blink = true;
  if(!draw_menu_cursor(&page,INVENTORY_WINDOW,slot-start,browsing && blink)) return false;

  unsigned type = cards->cards[slot].type;
  if(!draw_battle_labels(&page,CARD_USE_LABELS)) return false;
  for(unsigned i = 0; i < 3; i++) {
    page.tiles[6+2*i][15] = support_attributes[type] & (CARD_BATTLE>>i) ? 0x2927 : 0x2401;
  }
  if(!menu_label(&page,15,19,"クレジット ")) return false;
  for(unsigned i = 0, value = game->balance; i < 3; i++, value /= 10)
    page.tiles[19][23-i] = 0x2480+value%10;
  page.tiles[19][24] = 0x248b;
  /* Transparent portrait pixels reveal the dimmed map. */
  for(unsigned y = 4; y < 8; y++)
    for(unsigned x = 20; x < 24; x++) page.tiles[y][x] = 0x2400;
  if(!draw_card_price(&page,cards,slot,20,8)) return false;
  MessageBuffer encoded;
  if(!encode_message(&encoded,message_text(0,type))) return false;
  TextMessage text = {{encoded.bytes,encoded.size},12,23,false};
  TextSpan inserts[6] = {0};
  if(!print_text(&page,text,inserts,UINT32_MAX,0)) return false;

  bool warning = game->bag.redraw == DISMISS_WARNING ||
                 (game->bag.mode == BAG_WARNING && age >= 2);
  bool confirm = dropping || game->bag.redraw == KEEP_CARD ||
                 (game->bag.mode == BAG_DISCARD && age >= 2);
  if(!browsing && (restoring || game->bag.mode != BAG_ACTION || age >= 2)) {
    bool action = game->bag.redraw == CLOSE_ACTION ||
                  (!restoring && game->bag.mode == BAG_ACTION);
    /* A new window waits for the first blink update to show its arrow. */
    bool visible = restoring || age >= 9 || game->bag.movedCursor;
    if(!draw_menu_layout(&page,LAYOUT_CARD_ACTION,0) ||
       !draw_battle_labels(&page,CARD_ACTION_LABELS)) return false;
    bool discard = game->bag.mode == BAG_DISCARD || dropping || game->bag.secondChoice;
    if((!action || visible) &&
       !draw_menu_cursor(&page,CARD_ACTION_WINDOW,discard,action && blink)) return false;
    bool no = restoring ? game->bag.heldChoice : game->bag.secondChoice;
    if(confirm &&
       (!draw_menu_layout(&page,LAYOUT_DISCARD,0) || !menu_label(&page,18,23,"すてて いいですか？") ||
        !draw_battle_labels(&page,ORDER_LABELS) ||
        (visible && !draw_menu_cursor(&page,DISCARD_WINDOW,no,blink)))) return false;
    if(warning) {
      if(!draw_menu_layout(&page,LAYOUT_PROTECTED,0) ||
         !draw_battle_labels(&page,discard ? CANNOT_DROP_LABELS : CANNOT_USE_LABELS)) return false;
    }
  }
  bool hand = ((game->bag.mode == BAG_HAND || game->bag.mode == BAG_CHANGING_HAND) && age >= 3) ||
              game->bag.mode == BAG_HAND_WARNING || game->bag.redraw == CLOSE_HAND ||
              game->bag.redraw == DISMISS_HAND_WARNING;
  if(hand && !draw_field_hand(game,&page)) return false;
  if(target && !draw_recovery_menu(game,&page,&party)) return false;
  paint_command_page(game,screen,NULL,&page,FIELD_HEIGHT);
  if(target || hand) return inventory_portrait(screen,type,type,32,184);
  if(warning || opening || game->bag.closingTicks == 1) return true;
  unsigned face = type;
  if((moving && delay <= 7) || (dropping && game->bag.redrawTicks <= 5))
    face = game->inventory.cards[game->bag.slot].type;
  bool oldPalette = (moving && delay == 7) || (dropping && game->bag.redrawTicks == 5);
  return inventory_portrait(screen,face,oldPalette ? type : face,160,32);
}

static bool command_portraits(FieldScreen screen, const Hero *heroes) {
  StatusParty party = {.heroes=heroes};
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    /* The ninth portrait goes on the right, clear of the commands. */
    unsigned column = (i%2 || i == 8) ? 26 : 2;
    if(heroes[i].active && !stats_portrait(screen,&party,i,column,2+4*(i/2)))
      return false;
  }
  return true;
}

static bool render_namek_aid(const FieldGame *game, FieldScreen screen) {
  ConversationView view = game->talk;
  TextPage *page = &view.page;
  unsigned script = view.cursor.script;
  unsigned age = game->aid.age;
  unsigned arrow = 0x2927+((game->aid.clock/8)&1);
  if(game->aid.phase == AID_RETURN) {
    *page = (TextPage){0};
  } else if(game->aid.phase == AID_CLOSING) {
    *page = (TextPage){0};
    if(!draw_menu_layout(page,view.cursor.bank-2,0)) return false;
    page->portrait = view.cursor.bank == 2;
    if(page->portrait && age >= 9) {
      page->portrait = false;
      for(unsigned y = 20; y < 24; y++) memset(&page->tiles[y][4],0,4*sizeof(uint16_t));
    }
  } else if(game->aid.phase == AID_WINDOW && !age) {
    unsigned oldBank = view.cursor.bank == 2 ? 3 : 2;
    *page = (TextPage){0};
    if(!draw_menu_layout(page,oldBank-2,0)) return false;
    if(oldBank == 2) {
      page->portrait = true;
      view.face = game->aid.previous;
      view.placement = (PortraitPlacement){.x=32,.y=160};
      if(view.cursor.position == 4)
        memcpy(page->tiles,game->aid.offer.tiles,10*sizeof page->tiles[0]);
    }
  } else if(game->aid.phase == AID_PAGE && age < 3) {
    *page = game->aid.offer;
    page->portrait = true;
    if(age < 2) view.face = game->aid.previous;
    else view.face.palette = game->aid.previous.palette;
  } else if(script == AID_ACCEPTED && !age) {
    *page = game->aid.offer;
  } else if(view.prompt == RESCUE_OFFER) {
    page->tiles[25+2*game->aid.row][20] = game->aid.answered ? 0x2927 : arrow;
  } else if(view.prompt != RESCUE_CARD) {
    if(!game->aid.ready || !view.visible) {
      *page = (TextPage){0};
      if(!draw_menu_layout(page,view.cursor.bank-2,0)) return false;
      unsigned first = game->aid.firstGlyph;
      if(!view.visible) page->portrait = true;
      else if(age >= first && !print_text_speed(page,view.message,view.inserts,age-first,
                                                game->aid.fast,game->messageSpeed)) return false;
    } else if(page->promptRow < TEXT_ROWS && page->promptColumn < TEXT_COLUMNS)
      page->tiles[page->promptRow][page->promptColumn] = arrow+2;
    if(game->aid.grid) memcpy(page->tiles,game->aid.offer.tiles,10*sizeof page->tiles[0]);
  }
  /* The top row of the previous portrait survives one window update. */
  if((script == AID_QUESTION && !age) || (game->aid.phase == AID_WINDOW && view.cursor.bank == 3 && age == 1)) {
    view.face = game->aid.previous;
    memset(view.face.pixels+8,0,(PORTRAIT_SIZE-8)*sizeof view.face.pixels[0]);
    view.placement = (PortraitPlacement){.x=32,.y=160};
    page->portrait = true;
  }
  paint_page(game,screen,&view);
  return command_portraits(screen,game->menuPortraits);
}

static bool render_shop(const FieldGame *game, FieldScreen screen) {
  ConversationView view = game->talk;
  TextPage *page = &view.page;
  unsigned age = view.merchant.age, first = view.merchant.first;
  unsigned arrow = 0x2927+((view.merchant.clock/8)&1);
  unsigned script = view.cursor.script;
  if(view.merchant.closing) {
    *page = (TextPage){.portrait=view.merchant.closeAge < 9};
    if(!draw_menu_layout(page,0,0)) return false;
    if(!page->portrait) {
      for(unsigned y = 20; y < 24; y++)
        for(unsigned x = 4; x < 8; x++) page->tiles[y][x] = 0;
    }
  } else if(!view.merchant.ready) {
    *page = (TextPage){0};
    if(!draw_menu_layout(page,0,0)) return false;
    if(age >= first && !print_batched_text(page,view.message,view.inserts,age-first,
                                         view.merchant.fast,game->messageSpeed)) return false;
    if(!view.merchant.opening && script != 76 && script != 366) page->portrait = true;
  }
  unsigned creditStart = 0;
  if(view.merchant.refused) creditStart = view.selling ? 17 : 8;
  else if(view.prompt == SHOP_TRADE) creditStart = view.merchant.fromList ? 0 : 17;
  else if(script == 76) creditStart = 17;
  else if(script == BOUGHT_CARD && view.cursor.position > 2)
    creditStart = view.prompt == SHOP_MORE ? 18 : 9;
  if(!view.merchant.closing && age >= creditStart) {
    if(!menu_label(page,3,25,"クレジット")) return false;
    for(unsigned i = 0, value = game->balance; i < 3; i++, value /= 10)
      page->tiles[27][6-i] = 0x2480+value%10;
    page->tiles[27][7] = 0x288b;
  }
  /* Hold the repeat cursor during the ten-frame handoff. The grid
   * cursor disappears one update later than the selection. */
  if(view.merchant.emptyDelay)
    arrow = 0x2927+(((view.merchant.clock+view.merchant.emptyDelay-9)/8)&1);
  if(view.merchant.repeatDelay)
    arrow = 0x2927+(((view.merchant.clock+view.merchant.repeatDelay-10)/8)&1);
  if(view.merchant.ready) {
    if(view.prompt == SHOP_TRADE) page->tiles[24+2*view.merchant.displayedRow][24] = arrow;
    if(view.prompt == SHOP_MORE) page->tiles[24+2*view.merchant.displayedRow][20] = arrow;
  }
  bool list = view.prompt == SHOP_LIST;
  bool oldGrid = view.merchant.refused && age < 8;
  bool price = (list && age >= view.merchant.priceAt) || (oldGrid && !view.selling) ||
               script == NO_CARD_SPACE || script == NOT_ENOUGH_CREDITS ||
               (script == BOUGHT_CARD && (view.cursor.position == 2 ||
                                         (view.cursor.position == 4 && age < 9)));
  bool grid = oldGrid || (list && (age || view.merchant.returning)) || view.prompt == SHOP_MORE ||
              script == BOUGHT_CARD || script == PROTECTED_CARD || script == 76 || price;
  if(grid) {
    const SupportInventory *cards = view.selling ? &game->inventory : &game->shop.stock;
    unsigned slot = view.cardSlot;
    if(!cards->count || !draw_card_offer(page,game->cardNames.names,cards,
                                        slot < cards->count ? slot : cards->count-1)) return false;
    if((oldGrid || !list || view.merchant.ready) && (!view.merchant.repeatDelay || view.merchant.repeatDelay == 10))
      page->tiles[4+2*(slot%6/2)][7+9*(slot%2)] =
        list && !oldGrid ? (view.merchant.moveAge ? arrow : 0x2927u) : 0x2927u+view.shopCursorPhase;
    if(price) {
      if(!draw_card_price(page,cards,slot,8,15)) return false;
      unsigned type = cards->cards[slot].type;
      unsigned face = view.merchant.moveAge < 2 ? view.merchant.previousType : type;
      unsigned palette = view.merchant.moveAge < 3 ? view.merchant.previousType : type;
      if(!inventory_portrait(screen,face,palette,64,88)) return false;
    } else if(((script == SOLD_CARD || script == PROTECTED_CARD) && !age) ||
              (script == BOUGHT_CARD && view.cursor.position == 4 && age == 9)) {
      unsigned type = view.merchant.previousType;
      if(!inventory_portrait(screen,type,type,64,88)) return false;
    }
  }
  if((view.merchant.refused && !view.selling && age == 8) ||
     (view.merchant.fromList && view.prompt == SHOP_TRADE && !age)) {
    unsigned type = view.merchant.previousType;
    if(!inventory_portrait(screen,type,type,64,88)) return false;
  }
  if(view.prompt == READING && view.merchant.ready && !view.merchant.closing &&
     page->promptRow < TEXT_ROWS && page->promptColumn < TEXT_COLUMNS) {
    page->tiles[page->promptRow][page->promptColumn] = arrow+2;
  }
  paint_page(game,screen,&view);
  StatusParty party = status_party(&game->battle);
  return stats_portrait(screen,&party,0,2,2) &&
         (!party.heroes[1].active || stats_portrait(screen,&party,1,26,2));
}

static bool trainer_counter(const FieldGame *game) {
  return game->talk.service == TRAINING_HOUSE &&
         (game->talk.visible || (game->event.active && (game->event.cursor.event == 79 ||
          (game->event.cursor.event == 75 && !game->event.cursor.awaitingBattle))));
}

static bool render_trainer(const FieldGame *game, FieldScreen screen) {
  ConversationView view = game->talk;
  TextPage *page = &view.page;
  unsigned slot = view.selection;
  unsigned age = view.trainerAge;
  /* The cursor is uploaded on eight-frame boundaries. */
  unsigned phase = game->tick%8;
  unsigned arrow = 0x2927+((game->tick/8)&1);
  if(!view.visible) *page = (TextPage){0};
  else switch(view.prompt) {
    case READING:
      if(view.cursor.script != 29 && view.cursor.script != 65) break;
      /* fall through */
    case TRAIN_MENU: case TRAIN_QUESTION: case TRAIN_CONFIRM: {
      /* The welcome and the entry offer open fresh windows. Pages
       * within the battle explanation reuse the same window. */
      unsigned first = 8;
      if(view.cursor.script == 29) first = 19;
      if(view.cursor.script == 65 && view.cursor.position > 2) first++;
      if(view.prompt == TRAIN_CONFIRM) first = 18;
      if(!draw_window(page,2,21,28,8,false)) return false;
      if(age < first) break;
      unsigned duration = print_text_speed(page,view.message,view.inserts,age-first,
                                           UINT32_MAX,game->messageSpeed);
      if(!duration) return false;
      if(age < first+duration+phase) break;
      if(view.prompt == TRAIN_QUESTION || view.cursor.script == 65) {
        if(page->promptRow >= TEXT_ROWS || page->promptColumn >= TEXT_COLUMNS) return false;
        page->tiles[page->promptRow][page->promptColumn] = arrow+2;
      } else if(age >= first+duration+phase+8) {
        if(view.prompt == TRAIN_MENU) page->tiles[23+2*slot][14] = arrow;
        if(view.prompt == TRAIN_CONFIRM) page->tiles[25+2*slot][19] = arrow;
      }
      break;
    }
    case TRAIN_OFFER:
      if(age >= 8+phase) page->tiles[25+2*view.cursor.choice.row][20] = arrow;
      break;
    case TRAIN_AGAIN:
      page->tiles[24+2*view.cursor.choice.row][16] = arrow;
      break;
    case TRAIN_HERO:
      if(!draw_window(page,2,21,28,8,false)) return false;
      if(age < 8+phase) break;
      for(unsigned i = 0; i < ALLY_SLOTS; i++) {
        unsigned x = 5+8*(i%3), y = 23+2*(i/3);
        const Hero *hero = &game->training.heroes[i];
        page->tiles[y][x] = 0x2532;
        if(hero->active && (hero->path >= GROWTH_PATHS ||
           !menu_label(page,x+1,y,fighter_names[hero->path]))) return false;
      }
      page->tiles[23+2*(slot/3)][4+8*(slot%3)] = arrow;
      break;
    default: break;
  }
  uint8_t digits[8];
  TextSpan count = amount_text(digits,game->training.sessionsLeft);
  if(count.size == 1) count = (TextSpan){digits+6,2};
  if(!draw_window(page,6,2,20,4,false) ||
     !menu_label(page,8,4,"しゅぎょうのこりかいすう") ||
     !write_card_name(page,24-count.size,4,count)) return false;
  paint_page(game,screen,&view);
  StatusParty party = status_party(&game->battle);
  return stats_portrait(screen,&party,0,2,2) &&
         (!party.heroes[1].active || stats_portrait(screen,&party,1,26,2));
}

static bool settings_window(unsigned step) {
  return step == VIEW_STATS || step == FIGHTER_STATS || step == FIELD_SETTINGS ||
         step == VIEW_HAND || step == SET_SPEED || step == SET_ORDER || step == CONFIRM_ORDER ||
         step == CONFIRM_SAVE || step == CHOOSE_SAVE_SLOT || step == SAVE_COMPLETE;
}

/* Settings and confirmation take two frames to appear. The longer
 * list takes three. The cursor follows seven frames after each box. */
static bool draw_field_settings(TextPage *page, const Hero *heroes, const BattlePrompt *p,
                                bool closing) {
  unsigned wait = p->step == SET_ORDER ? 3 : 2;
  /* The slot list only covers part of the confirmation underneath. */
  if(p->step == CHOOSE_SAVE_SLOT || p->step == SAVE_COMPLETE) {
    if(!draw_menu_layout(page,LAYOUT_SAVE,0) || !draw_confirmation(page,0,false,true,true)) return false;
  }
  if(p->age < wait && p->step != CONFIRM_ORDER && p->step != SAVE_COMPLETE) return true;
  BattlePrompt view = *p;
  if(p->age < wait) view.step = SET_ORDER;
  bool showCursor = p->age >= wait+7 || (p->returning && p->step != CONFIRM_ORDER);
  unsigned phase = p->age >= wait ? (p->age+1-wait)/8 : 0;
  bool moved = p->cursorTick >= wait && (p->cursorTick+1-wait)/8 == phase;
  bool blink = closing || moved || (phase&1);
  /* After the full-screen fade the settings cursor stays fixed for
   * the remainder of the transfer before blinking resumes. */
  if(p->step == FIELD_SETTINGS && p->delay && !p->cursorTick) {
    unsigned start = wait+p->delay;
    blink = p->age >= start && !(((p->age-start)/8)&1);
  }
  if(p->step == CONFIRM_SAVE)
    return draw_menu_layout(page,LAYOUT_SAVE,0) &&
           draw_confirmation(page,p->cursor,blink,true,showCursor);
  if(p->step == CHOOSE_SAVE_SLOT || p->step == SAVE_COMPLETE) {
    if(!draw_menu_layout(page,LAYOUT_SAVE_SLOTS,0) || !draw_battle_labels(page,SLOT_LABELS)) return false;
    if((showCursor || p->step == SAVE_COMPLETE) &&
       !draw_menu_cursor(page,SLOT_WINDOW,p->cursor,blink || p->step == SAVE_COMPLETE)) return false;
    return p->step != SAVE_COMPLETE || p->age < wait ||
           (draw_menu_layout(page,LAYOUT_SAVED,0) && draw_battle_labels(page,SAVED_LABELS));
  }
  if(!draw_settings(page,heroes,&view,blink,showCursor)) return false;

  /* With nine names the question overlaps the bottom edge. Back
   * clears those tiles without redrawing the border. */
  if(view.step == SET_ORDER && p->returning && heroes[8].active && p->chosen)
    for(unsigned x = 20; x < 29; x++) page->tiles[21][x] = 0x2400;
  return true;
}

/* The window is a mosaic layer with an opening over Piccolo's sprite.
 * The sprite remains sharp. Where the opening grows past its edge,
 * the dimmed cave underneath becomes visible. */
static bool fade_sparring_window(const FieldGame *game, FieldScreen screen, unsigned block) {
  PortraitPlacement at = game->talk.placement;
  enum { PATCH = PORTRAIT_SIZE+MAP_FADE_FRAMES };
  uint8_t under[PORTRAIT_SIZE][PORTRAIT_SIZE][3];
  if(at.x+PATCH > FIELD_WIDTH || at.y+PATCH > FIELD_HEIGHT) return false;
  for(unsigned y = 0; y < PORTRAIT_SIZE; y++)
    memcpy(under[y],screen[at.y+y]+at.x,sizeof under[y]);
  ConversationView view = game->talk;
  view.page = (TextPage){0};
  if(!command_portraits(screen,game->battle.party.heroes) ||
     !draw_menu_layout(&view.page,0,0)) return false;
  paint_page(game,screen,&view);
  mosaic_background(screen,block);
  for(unsigned y = 0; y < PATCH; y++)
    for(unsigned x = 0; x < PATCH; x++) {
      unsigned sx = x-(x+at.x)%block, sy = y-(y+at.y-1)%block;
      if(sx >= PORTRAIT_SIZE || sy >= PORTRAIT_SIZE) continue;
      unsigned ink = x < PORTRAIT_SIZE && y < PORTRAIT_SIZE ? view.face.pixels[y][x] : 0;
      uint8_t *pixel = screen[at.y+y][at.x+x];
      if(ink) color_pixel(pixel,view.face.palette.colors[ink]);
      else memcpy(pixel,under[sy][sx],3);
    }
  return true;
}

static bool render_field_commands(const FieldGame *game, FieldScreen screen, const BattlePrompt *p) {
  const FieldBattle *b = &game->battle;
  const Hero *heroes = game->settingsExit ? game->menuPortraits : b->party.heroes;
  TextPage page = {0};
  bool changing = game->flightMenuAge != 0;
  FieldCommandMenu root = field_command_menu(game);
  bool rootMenu = p->step == FIELD_COMMANDS;
  if(rootMenu && p->age < COMMAND_WINDOW) return true;
  if(game->bag.target.closing) {
    StatusParty party = status_party(b);
    unsigned type = game->bag.beforeDrop.cards[game->bag.previousSlot].type;
    if(changes_hand(type)) {
      if(!stats_portrait(screen,&party,0,2,2)) return false;
      if(party.heroes[1].active && !stats_portrait(screen,&party,1,26,2)) return false;
    } else if(!stats_portrait(screen,&party,game->bag.hero,26,2)) return false;
    return inventory_portrait(screen,type,type,32,184);
  }
  if(game->talk.search.closing) {
    unsigned type = game->bag.beforeDrop.cards[game->bag.previousSlot].type;
    if(!inventory_portrait(screen,type,type,160,32)) return false;
  }
  if(game->commandClosing && game->talk.search.acknowledged && game->talk.search.page != SEARCH_RESULT)
    return true;
  if(changing || game->commandClosing || settings_window(p->step) || (rootMenu && (p->returning || p->age >= COMMAND_PORTRAITS))) {
    if(!command_portraits(screen,heroes)) return false;
    if(game->settingsExit == 1) return true;
  }
  if(game->talk.search.closing) return true;
  if(game->talk.sparring.active && (!game->talk.sparring.opening || game->talk.sparring.age >= 2)) {
    ConversationView view = game->talk;
    view.page = (TextPage){.portrait=!view.sparring.opening};
    if(!draw_menu_layout(&view.page,0,0)) return false;
    if(!view.sparring.closing && view.sparring.age >= view.sparring.first) {
      unsigned tick = view.sparring.age-view.sparring.first;
      unsigned duration = print_text_speed(&view.page,view.sparring.line,view.inserts,tick,
                                           view.sparring.fast,game->messageSpeed);
      if(!duration) return false;
      if(tick >= duration+game->tick%8 && view.page.promptRow < TEXT_ROWS &&
         view.page.promptColumn < TEXT_COLUMNS)
        view.page.tiles[view.page.promptRow][view.page.promptColumn] = 0x2929+((game->tick/8)&1);
    }
    paint_page(game,screen,&view);
    return true;
  }
  if(game->talk.search.active && (game->talk.search.page != SEARCH_RESULT || game->talk.search.age >= SEARCH_WINDOW)) {
    ConversationView view = game->talk;
    view.page = (TextPage){0};
    if(!draw_window(&view.page,2,21,28,8,false)) return false;
    if(view.search.page == CARD_DECLINED && view.search.closeAge >= SEARCH_ACCEPT) return true;
    unsigned first = view.search.first;
    if((!view.search.acknowledged || view.search.page == BAG_QUESTION) && view.search.age >= first) {
      unsigned tick = view.search.age-first;
      unsigned duration = print_text_speed(&view.page,view.message,view.inserts,tick,
                                           view.search.fast,game->messageSpeed);
      if(!duration) return false;
      unsigned clock = field_art_frame(game);
      if(view.search.page == BAG_QUESTION) {
        if(view.search.acknowledged) clock = (clock+32-view.search.closeAge)%32;
        if(tick >= duration+clock%8+8)
          view.page.tiles[25+2*view.search.displayedRow][21] = 0x2927+((clock/8)&1);
      } else if(tick >= duration+clock%8 && view.page.promptRow < TEXT_ROWS &&
         view.page.promptColumn < TEXT_COLUMNS)
        view.page.tiles[view.page.promptRow][view.page.promptColumn] = 0x2929+((clock/8)&1);
    }
    paint_page(game,screen,&view);
    return true;
  }
  if(game->bag.redraw == DROP_CARD && !game->inventory.count) {
    /* The last discard clears all windows before restoring Talk or Land. */
    unsigned type = game->bag.beforeDrop.cards[0].type;
    return game->bag.redrawTicks != 2 || inventory_portrait(screen,type,type,160,32);
  }
  if(game->commandClosing || (changing && game->field.animation.phase == FINISH)) return true;
  unsigned blink = rootMenu ? ((p->age-COMMAND_WINDOW+1)/8)%2 : (p->age/8)%2;
  /* A move draws the alternate arrow until the next eight-frame update. */
  if(rootMenu && p->cursorTick >= COMMAND_WINDOW &&
     (p->age-COMMAND_WINDOW+1)/8 == (p->cursorTick-COMMAND_WINDOW+1)/8) blink = 1;
  if(!draw_menu_window(&page,root.window,0) ||
     !draw_battle_labels(&page,root.labels)) return false;
  if(changing) {
    if(!draw_menu_cursor(&page,root.window,game->field.player.flying ? 0 : 2,false)) return false;
  } else if(rootMenu) {
    if(!p->delay && (p->returning || p->age >= COMMAND_CURSOR) &&
       !draw_menu_cursor(&page,root.window,p->cursor,blink && !game->talk.search.active && !(game->aid.active && game->aid.age))) return false;
  } else {
    if(!draw_menu_cursor(&page,root.window,root.rows-1,false)) return false;
    if(p->step == FIELD_SETTINGS && p->age < 2) {
      paint_command_page(game,screen,NULL,&page,FIELD_HEIGHT);
      return true;
    }
    bool slots = p->step == CHOOSE_SAVE_SLOT || p->step == SAVE_COMPLETE;
    if(p->step != FIELD_SETTINGS) {
      if(!draw_menu_layout(&page,LAYOUT_FIELD,0) || !draw_battle_labels(&page,FIELD_LABELS)) return false;
      unsigned choice = p->step == VIEW_HAND ? 0 : p->step == SET_SPEED ? 3 :
                        p->step == CONFIRM_SAVE || slots ? 4 : 2;
      if(!draw_menu_cursor(&page,FIELD_WINDOW,choice,false)) return false;
    }
    if(p->step == VIEW_HAND) {
      /* The first transfer displays the backs one frame after selection. */
      if(p->age && !field_hand_tiles(&page,&b->party.hand,p->age-1)) return false;
    } else if(settings_window(p->step)) {
      if(!draw_field_settings(&page,heroes,p,game->settingsExit != 0)) return false;
    } else if(!draw_settings(&page,heroes,p,blink,true)) return false;
  }
  paint_command_page(game,screen,NULL,&page,FIELD_HEIGHT);
  return true;
}

/* The field stats command blanks the map during a full-screen transfer.
 * Changing between the grid and one fighter only replaces the text and
 * portraits, on successive frames. */
static bool render_field_stats(const FieldGame *game, FieldScreen screen) {
  const BattlePrompt *p = &game->battle.prompt, *previous = &game->previousMenu;
  if(game->settingsExit || game->menuHold) {
    bool map = game->settingsExit != 0;
    unsigned age = map ? STATS_RETURN_MAP-game->settingsExit : STATS_RETURN_MENU-game->menuHold;
    unsigned hold = map ? 0 : 1;
    if(age <= hold+15) {
      if(!draw_stats(game,screen,previous,true,true)) return false;
      dim_screen(screen,age <= hold ? 15 : 15+hold-age);
    } else {
      if(!map && !render_field_commands(game,screen,p)) return false;
      dim_screen(screen,age < 35+hold ? 0 : age-34-hold);
    }
    return true;
  }
  /* Loading the last portrait can take another transfer. */
  unsigned extra = game->battle.party.heroes[8].active;
  if(p->step == VIEW_STATS && !p->returning) {
    unsigned age = p->age > extra ? p->age-extra : 0;
    if(age < 19) {
      if(!render_field_commands(game,screen,previous)) return false;
      dim_screen(screen,age < 5 ? 15 : 19-age);
    } else if(age < 39) memset(screen,0,sizeof(FieldScreen));
    else {
      if(!draw_stats(game,screen,p,true,true)) return false;
      dim_screen(screen,age-38);
    }
    return true;
  }
  unsigned delay = p->step == VIEW_STATS ? 9+extra : 5;
  if(p->age < delay) return draw_stats(game,screen,previous,true,true);
  return draw_stats(game,screen,p,true,p->age > delay);
}

/* The shadow is part of the hill on entry, but stays sharp with Goku on exit. */
static bool paint_battle_fighter(const FieldGame *game, FieldScreen screen, BattleImage *image,
                                 const EnemyParty *pose) {
  memset(image,0xff,sizeof *image);
  if(game->event.lesson.exit) draw_formation_shadows(image,pose);
  if(!draw_enemy_party(image,pose,&game->battle.rules.catalog,game->battle.art)) return false;
  for(unsigned y = 1; y < SKY_ROWS*8; y++)
    for(unsigned x = 0; x < BATTLE_WIDTH; x++)
      if(image->color[y][x] != 0xffff) color_pixel(screen[y][x],image->color[y][x]);
  return true;
}

static bool reveal_lesson(const FieldGame *game, FieldScreen screen, const TextPage *page, unsigned light) {
  BattleImage hill = game->battle.backdrop;
  EnemyParty pose = {0};
  pose.slots[0] = (Enemy){.type=F_GOKU,.present=true,.position={128,152}};
  draw_formation_shadows(&hill,&pose);
  paint_command_page(game,screen,&hill,page,SKY_ROWS*8);
  if(light < 15) mosaic_background(screen,16-light);
  if(!paint_battle_fighter(game,screen,&hill,&pose)) return false;
  dim_screen(screen,light);
  return true;
}

static bool render_lesson(const FieldGame *game, FieldScreen screen) {
  const FieldEvent *event = &game->event;
  const ConversationView *talk = &game->talk;
  unsigned tick = event->lesson.tick-1;
  if(tick < LESSON_REVEAL) {
    memset(screen,0,sizeof(FieldScreen));
    return true;
  }
  TextPage page = {0};
  draw_text_box(&page,22,false);
  if(event->lesson.skipped) page = talk->page;
  else if(talk->visible && tick >= event->lesson.first) {
    unsigned age = tick-event->lesson.first;
    unsigned length = print_text_speed(&page,talk->message,talk->inserts,age,
                                       event->lesson.fast,game->messageSpeed);
    if(!length) return false;
    /* The cursor updates once every eight frames. */
    unsigned blink = tick+3;
    if(age >= length+blink%8)
      page.tiles[page.promptRow][page.promptColumn] = 0x292a-(blink/8)%2;
  }
  return reveal_lesson(game,screen,&page,tick-LESSON_REVEAL+1);
}

static bool render_training_escape(const FieldGame *game, FieldScreen screen,
                                   BattleImage *sky, TextPage *page) {
  const FieldBattle *battle = &game->battle;
  if(!draw_window(page,10,21,20,8,false)) return false;
  if(battle->runExit < 2) {
    unsigned tick = battle->runAge-RUN_MESSAGE_START;
    unsigned duration = training_escape_text(game,page,tick);
    if(!duration) return false;
    unsigned blink = (tick+11)%16;
    if(tick >= duration+blink%8) page->tiles[page->promptRow][page->promptColumn] = 0x2929+blink/8;
    else if(battle->runFast < duration && tick+1 >= duration) {
      /* An incomplete accelerated batch uploads with the prompt. */
      if(!draw_window(page,10,21,20,8,false) || !training_escape_text(game,page,duration-2)) return false;
    }
  }
  unsigned fade = battle->runExit > RUN_FADE_HOLD ? battle->runExit-RUN_FADE_HOLD : 0;
  if(!fade) {
    paint_command_page(game,screen,sky,page,SKY_ROWS*8);
    return true;
  }
  /* Only the background layers use the mosaic. */
  paint_command_page(game,screen,&battle->backdrop,page,SKY_ROWS*8);
  mosaic_background(screen,fade+1);
  memset(sky,0xff,sizeof *sky);
  if(!standing_enemies(sky,game,&battle->encounter.enemies)) return false;
  for(unsigned y = 1; y < SKY_ROWS*8; y++)
    for(unsigned x = 0; x < BATTLE_WIDTH; x++)
      if(sky->color[y][x] != 0xffff) color_pixel(screen[y][x],sky->color[y][x]);
  dim_screen(screen,MAP_FADE_FRAMES-fade);
  return true;
}

static bool render_dende(const FieldGame *game, FieldScreen screen) {
  const FieldBattle *battle = &game->battle;
  const Encounter *fight = &battle->encounter;
  const CommandMenu *menu = &fight->menu;
  StatusParty party = status_party(battle);
  TextPage page = {0};
  BattleImage sky = battle->backdrop;
  if(!standing_enemies(&sky,game,&fight->enemies)) return false;
  if(menu->step == DENDE_MESSAGE) {
    MessageBuffer encoded;
    /* Scripts 9 and 10 share the same lower window. */
    if(!draw_menu_layout(&page,39,0) ||
       !encode_message(&encoded,message_text(0,can_heal_with_dende(fight) ? 40 : 41))) return false;
    TextMessage text = {{encoded.bytes,encoded.size},12,23,false};
    TextSpan inserts[6] = {0};
    if(!print_text(&page,text,inserts,UINT32_MAX,0)) return false;
  } else {
    unsigned slot = menu->cursor, row = 0;
    if(!recovery_target_tiles(&page,&party,slot)) return false;
    for(unsigned i = 0; i < slot; i++) row += fight->heroes[i].active;
    bool blink = menu->step == DENDE_HEALING || (game->tick/8)%2;
    if(!draw_menu_cursor(&page,RECOVERY_WINDOW,row,blink)) return false;
  }
  paint_command_page(game,screen,&sky,&page,SKY_ROWS*8);
  if(menu->step == DENDE_MESSAGE) return true;
  return stats_portrait(screen,&party,menu->hero,4,23) &&
         stats_portrait(screen,&party,menu->cursor,26,2);
}

static bool render_battle_prompt(const FieldGame *game, FieldScreen screen) {
  const FieldBattle *b = &game->battle;
  const BattlePrompt *p = &b->prompt;
  const Encounter *fight = &b->encounter;
  unsigned deal = b->sparringDeal;
  if(deal && deal < SPAR_REVEAL) {
    memset(screen,0,sizeof(FieldScreen));
    return true;
  }
  BattleImage sky = b->backdrop;
  bool lesson = fight->group == 26;
  EnemyParty pose = {0};
  if(lesson) pose.slots[0] = (Enemy){.type=F_GOKU,.present=true,.position={128,152}};
  if(!standing_enemies(&sky,game,lesson ? &pose : &fight->enemies)) return false;
  TextPage page = {0};
  bool settings = p->step >= BATTLE_MENU;
  bool order = p->step == SET_ORDER || p->step == CONFIRM_ORDER;
  bool detail = !lesson && !settings && p->step != BATTLE_OPTIONS && p->step != FIGHT_MODE;
  bool sliding = p->step == SLIDE_HAND;
  bool changing = sliding && p->age >= p->slideEnd;
  if(changing && fight->phase == TAKING_TURNS) {
    memset(screen,0,sizeof(FieldScreen));
    unsigned load = attack_load_frames(b);
    uint16_t color = lesson ? 0x739f : sky_colors[0][1];
    if(!b->arrival.sparring && p->age+1 == p->slideEnd+load)
      for(unsigned y = 1; y < FIELD_HEIGHT; y++)
        for(unsigned x = 0; x < FIELD_WIDTH; x++) color_pixel(screen[y][x],color);
    return true;
  }
  bool techniqueTarget = p->step == PICK_TARGET && fight->menu.pendingMove;
  bool technique = p->step == PICK_TECHNIQUE || techniqueTarget;
  bool effect = p->step == CARD_EFFECT || p->step == PICK_TARGET || technique;
  unsigned selected = fight->menu.step == CHOOSE_HERO ? fight->menu.cursor : fight->menu.hero;
  unsigned panel = sliding ? p->actor : selected;
  if(sliding && !changing) selected = panel;
  unsigned blink = ((p->age+1)/8)%2;
  if(!battle_roster_tiles(&page,fight,detail ? selected : 0,detail)) return false;
  if(detail) {
    const Hero *hero = &fight->heroes[panel];
    if(!hero->active || hero->type >= b->rules.catalog.typeCount ||
       !fighter_panel(&page,&sky,hero,b->rules.types[hero->type].school)) return false;
    /* The cursor moves to the new fighter while the old portrait is still visible. */
    if(changing && panel/BATTLE_ROWS == selected/BATTLE_ROWS)
      page.tiles[4+2*(panel%BATTLE_ROWS)][3] = 0x2801;
    unsigned row = 4+2*(selected%BATTLE_ROWS);
    if(techniqueTarget) page.tiles[row][3] = 0x2927;
    else if(sliding) page.tiles[row][3] = changing ? 0x2928 : 0x2927;
    else page.tiles[row][3] = p->step != PICK_FIGHTER || (p->delay && p->delay <= 9) ? 0x2928 : 0x2927+blink;
    if(sliding && fight->menu.targets[panel] == AUTO_TARGET) page.tiles[8][15] = 0x2916;
    if(changing && p->age == p->slideEnd+3) {
      Portrait next;
      if(!load_portrait(&next,fight->heroes[selected].type)) return false;
      draw_portrait(&sky,&next,104,16);
    }
    for(unsigned i = 0; i < 3; i++)
      for(unsigned j = 0; j < 2; j++)
        page.tiles[4+2*i][17+j] = 0x2400+status_headings[i == 0 ? 2 : i+4][j];
  }

  if(order) page = (TextPage){0};
  bool training = game->training.trainingMatch != 0 || b->runAge;
  unsigned firstRow = lesson ? 23 : 21+2*training+2*fight->escapeLocked;
  draw_window(&page,2,firstRow-2,8,31-firstRow,false);
  if(lesson) {
    if(!draw_battle_labels(&page,PRACTICE_LABELS)) return false;
  } else if(training && fight->escapeLocked) {
    if(!menu_label(&page,4,firstRow,"たたかう") || !menu_label(&page,4,27,"メニュー")) return false;
  } else if(!draw_battle_labels(&page,training ? MATCH_LABELS :
                                     fight->escapeLocked ? LOCKED_LABELS : MAIN_LABELS)) return false;
  if(!lesson && !settings && p->step != BATTLE_OPTIONS) {
    draw_window(&page,2,23,8,6,false);
    if(!draw_battle_labels(&page,FIGHT_LABELS)) return false;
  }
  unsigned arrow = !lesson && (sliding || fight->hand.count < HAND_SIZE) ? 0x2927 : 0x2928;
  if(b->runAge > 1) {
    page.tiles[25][3] = 0x2928;
    if(b->runAge >= RUN_MESSAGE_START) return render_training_escape(game,screen,&sky,&page);
  } else if(p->step == QUIT_LESSON) page.tiles[25][3] = arrow;
  else if(settings) page.tiles[27][3] = arrow;
  else if(p->step != BATTLE_OPTIONS) page.tiles[firstRow][3] = arrow;
  if(detail && !settings) page.tiles[25][3] = arrow;
  else if(!settings && p->age >= (p->lessonReturn ? LESSON_RESUME : 7) && b->runAge <= 1 && (!lesson || p->step == BATTLE_OPTIONS)) {
    unsigned y = p->step == BATTLE_OPTIONS ? firstRow : 25;
    unsigned choice = p->cursor;
    if((training || lesson) && p->step == BATTLE_OPTIONS && p->cursorTick) {
      if(p->age < p->cursorTick) choice = p->previousOption;
      else if((p->age+1)/8 == (p->cursorTick+1)/8) blink = 1;
    }
    y += 2*choice;
    if(p->step == BATTLE_OPTIONS && choice == OPTION_RUN) y = 25;
    if(p->step == BATTLE_OPTIONS && choice == OPTION_MENU) y = 27;
    bool latch = p->delay && (p->step != FIGHT_MODE || p->delay <= 4) && (!lesson || p->delay+2 <= (p->next == QUIT_LESSON ? LESSON_CONFIRM : LESSON_PICK));
    if(b->arrival.sparring && fight->roundCounter && p->step == BATTLE_OPTIONS) {
      blink ^= 1;
      if(p->delay == 4 || (p->delay == 3 && !p->redrawOnConfirm)) {
        blink = ((p->age+p->delay-3)/8)%2 ^ 1;
        latch = false;
      }
    }
    page.tiles[y][3] = latch ? 0x2928 : 0x2927+blink;
  }
  for(unsigned i = 0; i < fight->hand.count; i++) {
    uint16_t tiles[6][4];
    if(deal && i == HAND_SIZE-1 && deal < SPAR_CARD_ENTRY) break;
    /* $01:AEC0 moves the chosen card beside the target list. */
    unsigned slot = (technique || p->step == PICK_TARGET) && !i ? p->card : i;
    if(!battle_card_tiles(tiles,fight->hand.cards[slot])) return false;
    unsigned column = hand_column(p,i);
    if(deal && i == HAND_SIZE-1 && deal < SPAR_CARD_ENTRY+3) column++;
    for(unsigned y = 0; y < 6; y++)
      memcpy(&page.tiles[23+y][column],tiles[y],sizeof tiles[y]);
  }
  if(settings) {
    if(p->step != BATTLE_MENU) {
      if(!draw_menu_layout(&page,LAYOUT_SETTINGS,0) || !draw_battle_labels(&page,MENU_LABELS)) return false;
      page.tiles[p->step == SET_SPEED ? 27 : 25][11] = 0x2927;
    }
    if(!draw_settings(&page,fight->heroes,p,blink,true)) return false;
  }
  if(p->step == QUIT_LESSON) {
    if(!draw_window(&page,10,21,20,8,false) ||
       !menu_label(&page,12,23,"しゅぎょうを やめますか？") ||
       !draw_battle_labels(&page,CONFIRM_LABELS)) return false;
    if(p->age >= 7) page.tiles[25+2*p->cursor][24] = 0x2927+(game->event.lesson.exit == LESSON_QUIT_FADE-1 || blink);
  }
  if(lesson && sliding) {
    page.tiles[22][11+4*p->card] = 0x2d10;
    if(p->age < p->slideStart) {
      uint16_t tiles[6][4];
      if(!battle_card_tiles(tiles,fight->round.allies[0].card)) return false;
      for(unsigned y = 0; y < 6; y++)
        memcpy(&page.tiles[23+y][10+4*p->card],tiles[y],sizeof tiles[y]);
    }
  } else if(effect || (p->step == PICK_CARD && p->delay)) {
    if(!b->arrival.sparring || !techniqueTarget) page.tiles[22][11+4*p->card] = 0x2d11-p->cardCursorDark;
  } else if(p->step == PICK_CARD) {
    unsigned column = fight->menu.cursor;
    bool justMoved = lesson ? p->cursorTick && p->cursorTick/8 == p->age/8 : column && p->age < 8;
    page.tiles[22][11+4*column] = 0x2d11-(justMoved || (p->age/8)%2);
  }
  if(p->step == CARD_EFFECT && !draw_card_effect(&page)) return false;
  if(p->step == PICK_TECHNIQUE && !draw_techniques(&page,&fight->menu,p)) return false;
  if(b->arrival.sparring && p->step == PICK_TECHNIQUE && p->delay)
    page.tiles[12+2*(p->cursor < 7 ? p->cursor : 6)][15] = 0x2927;
  if(techniqueTarget) {
    page.tiles[21][3] = page.tiles[25][3] = 0x2927;
    NameBuffer name;
    TextSpan span;
    unsigned id = fight->menu.heroes[fight->menu.hero].moves->entries[fight->menu.pendingMove].id;
    draw_window(&page,14,6,16,4,false);
    if(!dialogue_insert(&span,&name,0x2000 | id) || !write_card_name(&page,16,8,span)) return false;
  }
  if(p->step == PICK_TARGET && !draw_target_list(&page,fight,fight->menu.cursor,p->delay ? p->age+p->delay-11 : p->age,false)) return false;
  if(deal && deal < SPAR_REVEAL+14) {
    unsigned light = deal-SPAR_REVEAL+1;
    BattleImage cave = b->backdrop;
    draw_formation_shadows(&cave,&fight->enemies);
    paint_command_page(game,screen,&cave,&page,SKY_ROWS*8);
    mosaic_background(screen,16-light);
    if(!paint_battle_fighter(game,screen,&cave,&fight->enemies)) return false;
    dim_screen(screen,light);
    return true;
  }
  if(lesson && p->lessonReturn && p->age < MAP_FADE_FRAMES-1)
    return reveal_lesson(game,screen,&page,p->age+1);
  if(lesson && game->event.lesson.exit >= LESSON_QUIT_FADE) {
    unsigned fade = game->event.lesson.exit-LESSON_QUIT_FADE+1;
    if(fade >= MAP_FADE_FRAMES) {
      memset(screen,0,sizeof(FieldScreen));
      return true;
    }
    paint_command_page(game,screen,&b->backdrop,&page,SKY_ROWS*8);
    mosaic_background(screen,fade+1);
    if(!paint_battle_fighter(game,screen,&sky,&pose)) return false;
    dim_screen(screen,MAP_FADE_FRAMES-fade);
    return true;
  }
  paint_command_page(game,screen,&sky,&page,SKY_ROWS*8);
  return true;
}

static bool render_arrival(const FieldGame *game, FieldScreen screen) {
  const FieldBattle *battle = &game->battle;
  const EncounterArrival *arrival = &battle->arrival;
  if(arrival->tick < ENCOUNTER_SKY) {
    memset(screen,0,sizeof(FieldScreen));
    return true;
  }
  BattleImage sky = battle->backdrop;
  if(arrival->reveal && arrival->tick >= arrival->reveal+(arrival->training ? 11 : 12) &&
     !standing_enemies(&sky,game,&battle->encounter.enemies)) return false;
  paint_panel(screen,&sky,0,0,BATTLE_WIDTH,SKY_ROWS*8);
  if(!draw_arrival_window(screen,&game->font,arrival)) return false;
  unsigned light = arrival->tick-ENCOUNTER_SKY+1;
  mosaic_background(screen,light < 15 ? 16-light : 1);
  dim_screen(screen,light);
  return true;
}

/* Opening the cave menu after drawing the lid of an opened capsule
 * pushes the color change down a few lines. These are measured scanlines,
 * as for the outdoor menu and the training house. */
static unsigned menu_dim_line(const FieldGame *game) {
  if(game->field.player.flying) return 80;
  if(game->objects.map == 9) {
    /* The measured transfers differ immediately after recruitment
     * and on Continue with a full party. */
    if(game->battle.party.heroes[8].active) {
      if(game->aid.phase == AID_RETURN) return 92;
      return game->battle.party.heroes[0].type == F_GOKU ? 97 : 96;
    }
    if(game->flags[0]&64) return 93;
    /* The first dimming pass after the stats screen starts two lines later. */
    if(game->previousMenu.step == FIGHTER_STATS) return 114;
    return game->battle.party.heroes[6].active ? 115 : 112;
  }
  if(game->objects.map == 3) return 55;
  if(game->building == 7) return 59;
  if(game->building == 8) return 56;
  if(game->objects.map != 2) return 69;
  InteractionQuery query = {.map=2,.position=game->field.player.position,
                            .facing=game->field.player.facing};
  unsigned slot = find_search_object(&query,game->objects.objects);
  if(slot < WORLD_SLOTS) {
    if(game->objects.objects[slot].kind == 15) return 70;
    if(game->objects.objects[slot].kind == 16) return 73;
  }
  return 71;
}

static void shade_command_map(const FieldGame *game, FieldScreen screen) {
  /* The field menu subtracts 12 from each five-bit background channel.
   * The first and last updates occur partway through a scanline pass. */
  bool nested = game->settingsExit || game->menuHold || (game->fieldMenu && settings_window(game->battle.prompt.step));
  bool commands = game->fieldMenu && game->battle.prompt.step == FIELD_COMMANDS;
  unsigned commandAge = game->battle.prompt.age;
  bool inventory = inventory_window(game);
  if(game->commandClosing && game->talk.merchant.closing) return;
  bool counter = trainer_counter(game) || (game->talk.visible && game->talk.service == CARD_SHOP);
  /* Color math affects the room tiles, leaving the backdrop untouched. */
  uint8_t backdrop[3];
  color_pixel(backdrop,game->background.colors[0][0]);
  if(nested || game->aid.active || counter || inventory || (commands && commandAge >= COMMAND_DIM) || game->commandClosing || game->flightMenuAge == FLIGHT_MENU_START) {
    bool air = game->field.player.flying;
    unsigned first = commands && !nested && commandAge == COMMAND_DIM ? menu_dim_line(game) : 0;
    unsigned end = FIELD_HEIGHT;
    if(game->aid.active && game->aid.phase == AID_RETURN)
      end = game->talk.cursor.script == AID_REFUSED ? 83 : game->inventory.count == 1 ? 63 : 66;
    if(game->settingsExit == 1) {
      if(game->previousMenu.step == FIGHTER_STATS) end = 74;
      else if(game->previousMenu.step == CONFIRM_ORDER) end = game->menuPortraits[8].active ? 77 : 65;
      else end = 96;
    }
    if(!nested && !commands && !inventory && !counter && !game->aid.active) {
      if(game->commandClosing)
        end = game->bag.target.closing || game->talk.search.acknowledged ? 44 :
              game->battle.party.heroes[8].active ? 65 : game->closingAfterSettings ? 83 : 40;
      else end = air ? 53 : 43;
    }
    for(unsigned y = first; y < end; y++)
      for(unsigned x = 0; x < FIELD_WIDTH; x++) {
        if((counter || game->building == 8 || game->building == 7) && !memcmp(screen[y][x],backdrop,sizeof backdrop)) continue;
        for(unsigned c = 0; c < 3; c++) {
          unsigned value = screen[y][x][c]>>3;
          value = value > 12 ? value-12 : 0;
          screen[y][x][c] = (value<<3)|(value>>2);
        }
      }
  }
}

/* The solo exercise uses battle messages from $1E:BECE–BF2F. */
static bool render_ki_training(const FieldGame *game, FieldScreen screen) {
  const ConversationView *talk = &game->talk;
  const KiExercise *ki = &talk->exercise;
  unsigned fighter = game->training.heroes[0].type;
  Arrival outside;
  bool namek = building_return(&outside,game->building) && outside.map < MAP_COUNT &&
               (battleFields[outside.map] == NAMEK_FIELD || battleFields[outside.map] == NAMEK_INTERIOR);
  LandingStage stage = namek ? NAMEK_SHORE_STAGE : EARTH_PLAIN_STAGE;
  const LandingTiles *landing = &game->battle.landing;
  const ChaseTiles *coast = &game->pursuit.tiles;
  if(talk->kiPage <= KI_INSTRUCTIONS || ki->stage == KI_TOO_LOW) {
    unsigned step = 0;
    /* The pan finishes nine frames before the first instruction. */
    unsigned lead = KI_PAN_FRAMES+9;
    if(talk->kiPage == KI_INSTRUCTIONS && talk->kiAge+lead > talk->kiStart)
      step = talk->kiAge+lead-talk->kiStart;
    if(!draw_ki_intro(screen,coast,landing,stage,fighter,talk->kiAge,step)) return false;
    if(talk->kiAge < 11-(fighter == F_PICCOLO)) {
      for(unsigned y = 168; y < 240; y++)
        for(unsigned x = 0; x < 256; x++) color_pixel(screen[y][x],0x7e45);
      return true;
    }
  } else if(talk->kiPage >= KI_IMPACT) {
    unsigned tick = talk->kiAge > KI_PAN_DELAY ? talk->kiAge-KI_PAN_DELAY : 0;
    if(tick > 200) tick = 200; /* All chips have left the screen. */
    if(!draw_ki_impact(screen,coast,landing,stage,fighter,ki_tier(ki->presses),tick)) return false;
  } else {
    unsigned tick = ki->frames;
    if(talk->kiPage == KI_BURST) {
      /* The last palette holds for four frames while the cliff loads. */
      unsigned freeze = talk->kiClear+KI_RELEASE_DELAY-4;
      tick += talk->kiAge < freeze ? talk->kiAge : freeze;
    }
    unsigned phase = (talk->kiStart+1-talk->kiBlink)%8;
    if(!draw_ki_charge(screen,coast,landing,stage,fighter,ki->aura,tick,phase)) return false;
  }
  if(talk->kiPage <= KI_START || talk->kiPage == KI_RESULT || talk->kiPage == KI_COST)
    return victory_panel(screen,&game->font,talk->kiMessage,talk->kiAge,talk->kiStart,
                         talk->kiFast,talk->kiBlink,0,false);
  bool release = talk->kiPage == KI_BURST && talk->kiAge >= KI_TEXT_START && talk->kiAge < talk->kiClear;
  if(!draw_training_panel(screen,&game->font,release ? KI_RELEASE_LINE : 0,0,
                          release ? talk->kiAge-KI_TEXT_START : 0,talk->kiFast)) return false;
  if(talk->kiPage == KI_FADE && talk->kiAge >= talk->kiStart)
    dim_screen(screen,MAP_FADE_FRAMES-1-(talk->kiAge-talk->kiStart));
  return true;
}

/* The window is already open when the background fades in. Goku's
 * shadow arrives one display update before the standing pose. */
static bool paint_goku_landing(const FieldGame *game, FieldScreen screen, unsigned age) {
  BattleImage image;
  if(!load_battle_scene(&image,EARTH_GROUND,5)) return false;
  if(age >= RETURN_SHADOW) {
    EnemyParty arrival = {0};
    arrival.slots[0] = (Enemy){.present=true,.type=F_GOKU,.position={128,152}};
    draw_formation_shadows(&image,&arrival);
    if(age >= RETURN_STANCE && !draw_enemy_party(&image,&arrival,&game->battle.rules.catalog,game->battle.art)) return false;
  }
  paint_panel(screen,&image,0,0,256,176);
  memset(screen[0],0,sizeof screen[0]);
  if(!draw_arrival_window(screen,&game->font,&(EncounterArrival){0})) return false;
  mosaic_background(screen,age < 15 ? 16-age : 1);
  dim_screen(screen,age);
  return true;
}

static bool paint_reunion(const FieldGame *game, FieldScreen screen) {
  const ChapterPlayback *play = &game->chapter.playback;
  ConversationView view = game->talk;
  unsigned age = play->pageAge, first = play->printStart;
  unsigned script = view.cursor.script;
  if(!paint_goku_landing(game,screen,RETURN_STANCE)) return false;
  bool next = script == 145 && first == WARNING_MESSAGE;
  bool previous = !view.visible || next;
  bool arrow = false;
  view.page = (TextPage){0};
  if(previous && !age) {
    view.page = play->previous;
    arrow = true;
  } else if(view.visible && age >= first) {
    if(!print_text_speed(&view.page,view.message,view.inserts,age-first,play->fast,game->messageSpeed))
      return false;
    arrow = age >= play->ready;
  }
  if(arrow) {
    if(view.page.promptRow >= TEXT_ROWS || view.page.promptColumn >= TEXT_COLUMNS) return false;
    view.page.tiles[view.page.promptRow][view.page.promptColumn] =
      0x2929+(((play->motion-2)/CHAPTER_BLINK_PERIOD)&1);
  }
  if(script == 145 && (next || age >= first)) {
    if(previous && (!view.visible || age+1 < first)) view.face = play->speaker;
    else if(previous && age < first) view.face.palette = play->speaker.palette;
  } else {
    if(script == 143 && view.visible && age < first) return true;
    unsigned speaker = script == 143 || (script == 144 && view.visible && age < 13) ? F_GOHAN : F_GOKU;
    if(!load_portrait(&view.face,speaker)) return false;
  }
  view.page.portrait = true;
  paint_page(game,screen,&view);
  return true;
}

bool render_field_game(const FieldGame *game, FieldScreen screen) {
  if(game->battle.gohanChangeFrames)
    return draw_gohan_change(screen,&game->font,game->battle.encounter.tail.originalType,
                             GOHAN_CHANGE_FRAMES-game->battle.gohanChangeFrames);
  if(game->event.battleSceneFrame) {
    const ScriptedBattle *scene = &game->event.battleScene;
    unsigned frame = game->event.battleSceneFrame;
    bool pursuit = scene->cue == NAIL_PURSUIT;
    unsigned fade = pursuit ? PURSUIT_FADE : WARNING_FADE;
    unsigned age = !pursuit && frame >= WARNING_TEXT && frame < WARNING_CLEAR
      ? frame-WARNING_TEXT+1 : 0;
    if(!draw_namek_pair(screen,&game->pursuit.tiles,&game->battle.landing,
                        scene->hero,scene->enemy,pursuit,frame) ||
       !draw_warning_panel(screen,&game->font,scene->hero,scene->enemy,
                           frame >= (pursuit ? 5u : 9u),age,age > WARNING_PROMPT-WARNING_TEXT))
      return false;
    if(frame >= fade) dim_screen(screen,SCENE_FADE_FRAMES-1-(frame-fade));
    return true;
  }
  if(game->battle.form.kind)
    return draw_form_change(screen,&game->font,&game->battle.backdrop,game->battle.form);
  if(game->loadMenu.active) return render_load_menu(game,screen);
  if(game->opening) return render_opening(game, screen);
  if(game->ending) {
    if(!render_ending(game,screen)) return false;
    unsigned block = ending_mosaic(game->endingTick,game->endingCast);
    if(block) mosaic_background(screen,block);
    dim_screen(screen,ending_light(game->endingTick,game->endingCast));
    return true;
  }
  if(game->talk.visible && game->talk.prompt == TRAIN_EXERCISE)
    return render_ki_training(game,screen);
  if(game->pursuit.active) {
    const Chase *race = &game->pursuit.race;
    for(unsigned y = 0; y < FIELD_HEIGHT; y++)
      for(unsigned x = 0; x < FIELD_WIDTH; x++)
        color_pixel(screen[y][x], chase_color(&game->pursuit.tiles, race, x, y));
    /* On the console an object starts on the line after its OAM Y. */
    paint_field_sprites(screen+1, FIELD_HEIGHT-1, &game->sprites, &game->pursuit.frame);
    memset(screen[0], 0, sizeof screen[0]);
    /* Mode 0 remaps the progress arrows and the S glyph into the font. */
    for(unsigned y = 176; y < 224; y++)
      for(unsigned x = 72; x < 184; x++) {
        unsigned cell = race->panel.tiles[y/8][x/8];
        if(!cell) continue;
        unsigned tile = cell&1023;
        if(tile == 151 || tile == 152 || tile == 205) tile += 144;
        unsigned col = (x%8) ^ (cell&0x4000 ? 7 : 0);
        unsigned ink = game->font.pixels[tile][y%8][col];
        if(ink) color_pixel(screen[y][x], text_colors[(cell>>10)&7][ink]);
      }
    if(race->brightness < 15)
      for(unsigned y = 0; y < FIELD_HEIGHT; y++)
        for(unsigned x = 0; x < FIELD_WIDTH; x++)
          for(unsigned c = 0; c < 3; c++) screen[y][x][c] = screen[y][x][c]*race->brightness/15;
    return true;
  }
  if(game->chapter.active) return paint_chapter(game, screen);
  if(goku_reunion(game)) return paint_reunion(game,screen);
  if(invasion_warning(game) && game->talk.cursor.script == 142 && !game->talk.visible) {
    unsigned age = game->chapter.playback.pageAge;
    if(age >= RETURN_SKY) return paint_goku_landing(game,screen,age-RETURN_SKY);
    if(age >= RETURN_BLACK) {
      memset(screen,0,sizeof(FieldScreen));
      if(age >= RETURN_ZOOM && age < RETURN_ZOOM+FOLLOW_UP_FRAMES)
        paint_goku_return(screen,age-RETURN_ZOOM);
      return true;
    }
  }
  unsigned lesson = game->event.active ? game->event.lesson.tick : 0;
  if(lesson > LESSON_BLACK) return render_lesson(game,screen);
  if(game->event.active && game->talk.visible &&
     ((game->event.cursor.event == 52 && (game->talk.cursor.script == 245 || game->talk.cursor.script == 136)) ||
      (game->event.cursor.event == 55 && game->talk.cursor.script == 256) ||
      (game->event.cursor.event == 56 && game->talk.cursor.script == 134))) {
    memset(screen, 0, sizeof(FieldScreen));
    paint_page(game, screen, &game->talk);
    return true;
  }
  if(game->event.intro.active && game->talk.cursor.script == 154) {
    const ChapterPlayback *play = &game->chapter.playback;
    unsigned age = play->pageAge;
    ConversationView view = game->talk;
    memset(screen,0,sizeof(FieldScreen));
    if(!draw_transformation(screen,play->motion,play->growthStep) ||
       !draw_arrival_window(screen,&game->font,&(EncounterArrival){0})) return false;
    view.page = (TextPage){0};
    bool arrow = false;
    if(play->growthStart && (!age || (view.visible && (age == 1 || age+FORM_MESSAGE_DELAY < play->printStart)))) {
      view.page = play->previous;
      arrow = !age || play->printStart == FORM_PAGE_DELAY;
    } else if(view.visible && age >= play->printStart) {
      view.message.source.data += play->offset;
      view.message.source.size -= play->offset;
      if(!print_text_speed(&view.page,view.message,view.inserts,age-play->printStart,play->fast,game->messageSpeed))
        return false;
      arrow = age >= play->ready;
    }
    if(arrow) {
      if(view.page.promptRow >= TEXT_ROWS || view.page.promptColumn >= TEXT_COLUMNS) return false;
      view.page.tiles[view.page.promptRow][view.page.promptColumn] =
        0x2929+(((play->motion-2)/CHAPTER_BLINK_PERIOD)&1);
    }
    paint_page(game,screen,&view);
    unsigned light = play->motion-FORM_CLOCK;
    if(!view.visible && age >= 77) light = age >= 105 ? 0 : 14-(age-77)/2;
    dim_screen(screen,light);
    return true;
  }
  if(game->event.intro.active) {
    const FieldEvent *event = &game->event;
    const FieldBattle *battle = &game->battle;
    BattleImage image = battle->backdrop;
    if(event->cursor.group == 107) {
      memmove(image.color, image.color+48, 168*sizeof image.color[0]);
      box(&image, 0, 168, BATTLE_WIDTH, 56, 4 | (6<<5) | (10<<10));
    }
    if(event->intro.enemies) {
      const EnemyParty *actors = &battle->encounter.enemies;
      EnemyParty arrival = {0};
      if(event->cursor.event == 51) {
        arrival.count = 1;
        arrival.slots[0] = (Enemy){.present=true,.type=event->intro.revealType,
                                  .position=actors->slots[0].position};
        actors = &arrival;
      } else if(event->cursor.group == 107) {
        arrival.slots[0] = (Enemy){.present=true,.type=F_GOKU,.position={128,132}};
        actors = &arrival;
      }
      if(!standing_enemies(&image,game,actors)) return false;
    }
    memset(screen, 0, sizeof(FieldScreen));
    paint_panel(screen, &image, 0, 8, BATTLE_WIDTH, BATTLE_HEIGHT);
    if(event->cast.visible[0] || event->cast.visible[1]) {
      ActorFrame frame = {0};
      if(!draw_story_cast(&frame, &game->actors, &event->cast, (WorldPoint){0}, game->tick, false))
        return false;
      FieldSpriteArt sprites = event->intro.sprites;
      memcpy(sprites.palettes, frame.palettes, sizeof sprites.palettes);
      paint_field_sprites(screen, FIELD_HEIGHT, &sprites, &frame);
    }
    if(game->talk.visible) paint_page(game, screen, &game->talk);
    return true;
  }
  const EncounterArrival *arrival = &game->battle.arrival;
  bool entering = arrival->active;
  unsigned sparFade = game->talk.sparring.active && game->talk.sparring.closing &&
                      game->talk.sparring.age > SPAR_FADE ? game->talk.sparring.age-SPAR_FADE : 0;
  if(sparFade >= MAP_FADE_FRAMES) { memset(screen,0,sizeof(FieldScreen)); return true; }
  if(entering && arrival->tick >= MAP_FADE_FRAMES) return render_arrival(game,screen);
  if(!entering && game->battle.encounter.phase != NO_BATTLE) {
    if(dende_command(&game->battle.encounter)) return render_dende(game,screen);
    if(game->battle.enemyInfo) return render_enemy_info(game,screen);
    if(game->battle.scan.card) return render_field_battle(game,screen);
    if(game->battle.prompt.step == VIEW_STATS || game->battle.prompt.step == FIGHTER_STATS)
      return render_stats(game,screen);
    if(game->battle.prompt.step) return render_battle_prompt(game,screen);
    if(game->bag.mode == BAG_CLOSED) return render_field_battle(game, screen);
    BattleImage sky = game->battle.backdrop;
    if(!standing_enemies(&sky,game,&game->battle.encounter.enemies)) return false;
    memset(screen, 0, sizeof(FieldScreen));
    /* Frame the enemies between the inventory grid and the party panel. */
    memmove(sky.color, sky.color+40, 130*sizeof sky.color[0]);
    paint_panel(screen, &sky, 0, 8, BATTLE_WIDTH, 130);
    if(game->bag.mode == BAG_ENEMY || game->bag.mode == BAG_PICCOLO) {
      const Encounter *fight = &game->battle.encounter;
      unsigned column = game->bag.enemyColumn;
      ConversationView list = {0};
      if(!draw_target_list(&list.page,fight,column,7,true)) return false;
      paint_page(game,screen,&list);
      box(&sky,0,0,108,88,NAVY);
      unsigned target = enemy_at_column(column);
      bool applying = game->bag.mode == BAG_PICCOLO;
      if(game->inventory.cards[game->bag.slot].type == CARD_PICCOLO) {
        print_line(&sky,8,7,GOLD,"PICCOLO");
        BattleCard card = fight->enemies.slots[target].card;
        draw_card(&sky,game,card,8,20,false);
        print_line(&sky,46,28,WHITE,"ENEMY");
        print_line(&sky,46,42,WHITE,"TO 1/1");
      } else if(game->inventory.cards[game->bag.slot].type == CARD_YAJIROBE) {
        print_line(&sky,8,8,GOLD,"YAJIROBE");
        print_line(&sky,8,24,WHITE,"EXTRA ATTACK");
        print_line(&sky,8,40,WHITE,"THIS ROUND");
        print_line(&sky,8,60,GOLD,"ARROWS SELECT");
      } else {
        print_line(&sky,8,8,GOLD,"GRANDPA");
        print_line(&sky,8,24,WHITE,"STOP ONE ACTION");
        char line[24];
        snprintf(line,sizeof line,"SKIPS QUEUED %u",fight->enemyStatus[target].turnsLeft);
        print_line(&sky,8,40,WHITE,line);
        print_line(&sky,8,60,GOLD,"ARROWS SELECT");
      }
      print_line(&sky,8,74,WHITE,applying ? "APPLYING CARD" : "Z USE   X BACK");
      paint_panel(screen,&sky,4,140,108,88);
      return true;
    }
    return paint_bag(game, screen);
  }
  unsigned entry = game->event.trainingEntryFrame;
  unsigned hold = game->event.cursor.event == 79 ? KI_DOOR_HOLD : MATCH_DOOR_HOLD;
  if(entry >= hold+MAP_FADE_FRAMES ||
     (game->returnFrame && game->returnFrame <= MAP_RELOAD_FRAMES)) {
    memset(screen,0,sizeof(FieldScreen));
    return true;
  }
  unsigned age = game->returnFrame ? game->returnFrame-1-MAP_RELOAD_FRAMES : 0;
  unsigned brightness = game->returnFrame && age < MAP_FADE_FRAMES ? age+1 : 15;
  if(lesson > 1) brightness = LESSON_BLACK+1-lesson;
  if(entry > hold) brightness = MAP_FADE_FRAMES-(entry-hold);
  if(entering) brightness = MAP_FADE_FRAMES-arrival->tick;
  if(game->event.recoveryFrames)
    brightness = recovery_brightness(ROBOT_RECOVERY_FRAMES-game->event.recoveryFrames);
  if(game->event.usingMachine) brightness = machine_brightness(&game->event.machine);
  if(game->talk.fadeFrame) brightness = recovery_brightness(game->talk.fadeFrame);
  WorldPoint camera = game->field.camera.position;
  bool rescue = game->event.active && game->event.cursor.event == 22 &&
                (game->talk.cursor.script == 346 || game->talk.cursor.script == 347);
  if(rescue) camera = (WorldPoint){264,752};
  for(unsigned y = 0; y < FIELD_HEIGHT; y++) {
    WorldPoint start = {camera.x,camera.y+y};
    if(game->mapCycle && !game->event.active && !game->returnFrame)
      window_scanline(&game->mapWindow,&game->background,start,FIELD_WIDTH,&screen[y][0][0]);
    else
      terrain_scanline(&game->terrain.map,&game->background,start,FIELD_WIDTH,&screen[y][0][0]);
  }
  shade_command_map(game,screen);
  /* The trainer header belongs to the background. The trainer sprite
   * remains sharp while the room and portraits break into blocks. */
  if(entry && !render_trainer(game,screen)) return false;
  if(lesson && !command_portraits(screen,game->battle.party.heroes)) return false;
  if(sparFade && !fade_sparring_window(game,screen,sparFade+1)) return false;
  if(lesson || entry || game->returnFrame || entering || game->event.recoveryFrames || game->talk.fadeFrame)
    mosaic_background(screen,16-brightness);
  if(game->talk.flashFrame) {
    unsigned channels = healing_flash(game->frame,game->talk.flashFrame-1);
    for(unsigned c = 0; c < 3; c++) {
      if(!(channels & (1u<<c))) continue;
      for(unsigned y = 1; y < FIELD_HEIGHT; y++)
        for(unsigned x = 0; x < FIELD_WIDTH; x++) screen[y][x][c] = 255;
    }
  }
  ActorFrame frame = {0};
  const PlayerMotion *p = &game->field.player;
  bool changing = game->field.animating && (!game->flightMenuAge || game->flightMenuAge >= FLIGHT_MENU_SPRITE);
  WorldPoint position = changing ? game->field.animation.sprite : p->position;
  if(game->event.lift.ascending) position = game->event.lift.sprite;
  int lift = game->look.playerKind == 1 ? 8 : 12;
  bool cruising = p->flying && !game->field.animating && !game->event.active && !game->returnFrame;
  bool battleReturn = game->returnFrame && !game->returnFromSave;
  unsigned animationTick = game->tick + (entering ? arrival->tick : 0);
  /* Kai changes stance halfway through the field fade. */
  if(lesson) animationTick = lesson-1+WALKER_PERIOD+WALKER_PERIOD/2;
  if(namek_arrival(game)) animationTick = game->returnFrame ? age : game->chapter.playback.motion-1;
  if(game->aid.active) animationTick = game->aid.clock;
  unsigned artTick = field_art_frame(game)+(entering ? arrival->tick : 0);
  if(!changing && p->flying) {
    unsigned clock = game->event.active ? game->tick : artTick;
    lift = 36 - clock/8%2 - battleReturn;
  }
  if(game->boulder.phase != BOULDER_IDLE) {
    StoryCast cast = {0};
    cast.actors[0] = (SceneActor){.present=true,.kind=56,.fixed=true,.pose=game->boulder.pose,
                                  .motion.position={1408,game->boulder.y}};
    if(game->boulder.phase == BOULDER_HIT)
      cast.actors[1] = (SceneActor){.present=true,.kind=57,.primaryTiles=true,.motion.position=position};
    if(!draw_story_cast(&frame, &game->actors, &cast, camera, game->tick, false)) return false;
  }
  bool descending = game->event.active && game->event.cursor.event == 46 && game->objects.map == 16;
  bool interlude = game->event.active && game->event.cursor.event == 52 &&
                   (game->objects.map == 11 || game->building == 50);
  bool onPlanet = game->objects.map == 7 && game->building < 0;
  if(!entry && game->matchResume <= MATCH_RESUME_FRAMES-MATCH_SHOW_PLAYER && !rescue && !descending && !interlude && game->boulder.phase != BOULDER_HIT) {
    if(onPlanet)
      draw_halo(&frame,position.x-camera.x-8,position.y-camera.y-32);
    draw_pose(&frame, &game->poses[game->event.lift.ascending ? game->event.lift.pose : game->pose],
              position.x-camera.x, position.y-camera.y-lift,
              0, false, FIELD_HEIGHT, p->facing == FACE_RIGHT);
  }
  if(game->event.active && game->event.cast.backgroundShade) {
    unsigned shade = game->event.cast.backgroundShade*8;
    for(unsigned y = 0; y < FIELD_HEIGHT; y++)
      for(unsigned x = 0; x < FIELD_WIDTH; x++)
        for(unsigned c = 0; c < 3; c++) {
          uint8_t *channel = &screen[y][x][c];
          *channel = *channel > shade ? *channel-shade : 0;
        }
  }
  /* Boost flashes on the same frames as the moving shadow. */
  if((cruising || game->returnFrame) && p->flying && p->speed.x == 4 &&
     (artTick&1)) {
    FlightAura aura = flight_aura(p->facing,p->stopped);
    draw_pose_flipped(&frame,&game->poses[aura.pose],position.x-camera.x,position.y-camera.y-lift,
                      0,false,FIELD_HEIGHT,aura.mirrorX,aura.mirrorY);
  }
  bool flightCard = game->event.active && game->event.cursor.event == 72;
  bool shadow = flight_shadow_visible(p->stopped,game->event.active ? animationTick : artTick,flightCard);
  if(changing || (p->flying && shadow)) {
    int y = p->position.y-camera.y;
    if(!changing) {
      BattleSurface surface = battle_surface(&game->terrain.map,p->position);
      y += flight_shadow_offset(surface);
      if(battleReturn) y++;
    }
    draw_pose(&frame, &game->poses[0], p->position.x-camera.x, y,
              0, false, FIELD_HEIGHT, p->facing == FACE_RIGHT);
  }
  if((game->event.burst.active || game->event.passing ||
      ((game->event.cursor.event == 31 || game->event.cursor.event == 32 ||
        game->event.cursor.event == 17 || game->event.cursor.event == 19 ||
        game->event.cursor.event == 25 || game->event.cursor.event == 26 ||
        game->event.cursor.event == 28 || game->event.cursor.event == 46 ||
        game->event.cursor.event == 47 || game->event.cursor.event == 52) &&
       game->event.cast.actors[0].present)) &&
     !draw_story_cast(&frame, &game->actors, &game->event.cast, camera, game->tick, true))
    return false;
  /* In caves a capsule can still be visible with its anchor offscreen.
   * Outdoor maps reject the entire pose before drawing its parts. */
  WorldView view = {.camera=camera,.clipParts=interior_map(game->objects.map),.bottom=FIELD_HEIGHT};
  const FieldObjects *objects = &game->objects;
  FieldObjects previous;
  if(game->talk.search.active && game->talk.search.opening &&
     game->talk.search.age >= SEARCH_OPEN && game->talk.search.age < SEARCH_SPRITE) {
    /* The sprite list displayed by the PPU trails the map update. */
    previous = *objects;
    previous.objects[game->talk.searched-objects->objects].kind = 15;
    objects = &previous;
  }
  if(!draw_field_objects(&frame,&game->actors,objects,view,animationTick)) return false;
  if(cruising || onPlanet || game->objects.map == 3 || invasion_event(game) || namek_arrival(game) ||
     game->building == 7 || game->building == 8 ||
     game->returnFromSave || game->returnFromTraining || game->mapCycle) {
    /* Object Y denotes the line before the first row of sprite pixels. */
    for(unsigned i = 0; i < frame.count; i++) frame.sprites[i].y++;
    memset(screen[0],0,sizeof screen[0]);
  }
  paint_field_sprites(screen, FIELD_HEIGHT, &game->sprites, &frame);
  dim_screen(screen,brightness);
  if(invasion_warning(game) || landing_dialogue(game)) return paint_chapter_dialogue(game,screen);
  if(namek_arrival(game) && game->talk.cursor.script == 94) {
    const ChapterPlayback *play = &game->chapter.playback;
    ConversationView view = game->talk;
    if(view.visible ? play->pageAge < RADAR_WINDOW : play->pageAge >= RADAR_CLOSE) return true;
    view.page = (TextPage){0};
    if(!draw_menu_layout(&view.page,1,0)) return false;
    if(!view.visible && !play->pageAge) view.page = play->previous;
    if(view.visible && play->pageAge >= play->printStart &&
       !print_text_speed(&view.page,view.message,view.inserts,play->pageAge-play->printStart,
                         play->fast,game->messageSpeed)) return false;
    if((view.visible && play->pageAge >= play->ready) || (!view.visible && !play->pageAge && !play->clearEarly)) {
      if(view.page.promptRow >= TEXT_ROWS || view.page.promptColumn >= TEXT_COLUMNS) return false;
      view.page.tiles[view.page.promptRow][view.page.promptColumn] =
        0x292a-(((play->motion-9)/CHAPTER_BLINK_PERIOD)&1);
    }
    paint_page(game,screen,&view);
    return true;
  }
  if(lesson) return true;
  if(game->bag.mode == BAG_RADAR) {
    unsigned zoom = game->bag.zoom;
    RadarSignals signals = scan_radar(game->bag.radar,&game->inventory,zoom);
    draw_radar(screen,signals,zoom,game->bag.radarPress != 0,!(game->frame&8));
    BattleImage strip;
    box(&strip,0,0,FIELD_WIDTH,20,NAVY);
    char range[20];
    snprintf(range,sizeof range,"RANGE X%u",1u<<zoom);
    print_line(&strip,10,6,GOLD,range);
    print_line(&strip,113,6,WHITE,"Z ZOOM     X CLOSE");
    paint_panel(screen,&strip,0,212,FIELD_WIDTH,20);
    return true;
  }
  const BattlePrompt *visible = game->settingsExit || game->menuHold ? &game->previousMenu : &game->battle.prompt;
  if(visible->step == VIEW_STATS || visible->step == FIGHTER_STATS) {
    if(game->fieldMenu || game->settingsExit) return render_field_stats(game,screen);
    return render_stats(game,screen);
  }
  if(inventory_window(game) || (game->fieldMenu && game->bag.closingTicks)) return render_inventory(game,screen);
  if(sparFade) {
    dim_screen(screen,15-sparFade);
    return true;
  }
  if(game->fieldMenu || game->settingsExit || game->flightMenuAge || game->commandClosing) return render_field_commands(game,screen,visible);
  if(game->bag.mode != BAG_CLOSED) return paint_bag(game, screen);
  if(!entry && trainer_counter(game)) return render_trainer(game,screen);
  if(game->aid.active) return render_namek_aid(game,screen);
  if(game->talk.visible && !game->talk.fadeFrame && !game->talk.flashFrame) {
    if(game->talk.prompt == RESCUE_CARD || game->talk.prompt == RESCUE_OFFER) {
      ConversationView view = game->talk;
      if(view.prompt == RESCUE_OFFER)
        view.page.tiles[25+2*view.cursor.choice.row][20] = 0x2927+((game->frame/8)&1);
      paint_page(game,screen,&view);
    } else if(game->talk.prompt == REPLACE_CARD) {
      ConversationView view = {0};
      unsigned slot = game->talk.cardSlot;
      if(!draw_card_offer(&view.page, game->cardNames.names, &game->inventory, slot)) return false;
      view.page.tiles[4+2*(slot%6/2)][7+9*(slot%2)] = 0x2927;
      paint_page(game, screen, &view);
      BattleImage panel;
      box(&panel, 0, 0, 240, 36, NAVY);
      print_line(&panel, 8, 5, CREAM, "BAG FULL   X DECLINE NEW CARD");
      bool locked = game->inventory.cards[slot].attributes & CARD_PROTECTED;
      print_line(&panel, 8, 20, GOLD, locked ? "PROTECTED CARD" : "Z DISCARD SELECTED CARD");
      paint_panel(screen, &panel, 8, 178, 240, 36);
    } else if(game->talk.service == CARD_SHOP) {
      return render_shop(game,screen);
    } else if(game->talk.prompt == ROBOT_OFFER || game->talk.prompt == MEDICAL_OFFER) {
      if(!paint_choice(game, screen)) return false;
    } else {
      paint_page(game, screen, &game->talk);
      if(game->talk.prompt != READING) draw_dialogue_menu(game, screen);
    }
  }
  return true;
}
