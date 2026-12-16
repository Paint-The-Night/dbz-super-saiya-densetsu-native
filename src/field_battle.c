#include "field_game.h"
#include <stdio.h>
#include <string.h>

bool enter_battle_region(FieldGame *game) {
  FieldBattle *b = &game->battle;
  const EncounterRegion *region = find_region(b->regions.entries, b->regions.count,
                                             game->field.camera.position);
  b->zoneId = region ? region->zone : 0;
  if(!region) return true;
  uint8_t reinforcements = 0;
  enter_region(&game->field.clock, region, &game->field.player, &reinforcements);
  return !b->zoneId || load_encounter_zone(&b->zone, game->rom, 0, b->zoneId);
}

bool start_field_battle(FieldGame *game, unsigned group) {
  FieldBattle *b = &game->battle;
  if(game->training.trainingMatch) {
    if(!begin_group_encounter(&b->encounter, battle_rules(&b->rules), &b->party,
                              b->rules.groups, REV1_GROUPS, group, &b->rng)) return false;
  } else if(!begin_field_encounter(&b->encounter, battle_rules(&b->rules), &b->party,
                             b->rules.groups, REV1_GROUPS, group, &b->rng)) return false;
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
    const Enemy *foe = &b->encounter.enemies.slots[i];
    if(foe->present && !load_enemy_art(&b->art[i], game->rom, foe->type)) return false;
  }
  b->held = game->field.player.facing;
  b->resolved = b->rejected = b->canUndo = b->failedEscape = false;
  return true;
}

static bool selectable(const Encounter *battle, unsigned cursor) {
  const CommandMenu *menu = &battle->menu;
  switch(menu->step) {
    case CHOOSE_HERO:
      return cursor < ALLY_SLOTS && menu->heroes[cursor].available &&
             battle->round.allies[cursor].state == UNCOMMITTED;
    case CHOOSE_CARD: return cursor < battle->hand.count;
    case CHOOSE_TECHNIQUE:
      return technique_index(menu->heroes[menu->hero].moves, cursor) != 0;
    case CHOOSE_TARGET:
      return cursor < ENEMY_SLOTS && battle->enemies.slots[enemy_at_column(cursor)].present;
    case CHOOSE_CHARGE: return cursor < 2;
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

static bool execute_turn(FieldBattle *b) {
  /* Sample the two streams in a fixed order until the animation clock
   * can supply the individual impact and reaction timings. */
  TurnInput input = {.accuracy=b->rng.first};
  input.effect = next_random(&b->rng.second);
  input.followUp = next_random(&b->rng.first);
  input.counter = next_random(&b->rng.second);
  if(!play_turn(&b->encounter, &b->rng, input, &b->last)) return false;
  b->resolved = b->last.actor.side != ROUND_OVER;
  return true;
}

bool step_field_battle(FieldGame *game, FieldControls controls) {
  FieldBattle *b = &game->battle;
  Encounter *battle = &b->encounter;
  game->tick++;
  if(!controls.interact && !controls.autoFight && !controls.escape) advance_wait(&b->rng);
  bool moved = controls.direction != FACE_NONE && controls.direction != b->held;
  b->held = controls.direction;
  if(battle->phase != ENTER_COMMANDS) {
    if(!controls.interact) return true;
    if(battle->phase == TAKING_TURNS) {
      if(!execute_turn(b)) return false;
      if(battle->phase != NEED_CARDS) return true;
    }
    if(battle->phase == NEED_CARDS) {
      b->resolved = b->canUndo = false;
      return deal_next_round(battle, &b->rules.deck, &b->rng, 0, game->tick);
    }
    if(battle->phase == DEFEAT) return start_field_game(game, game->rom, 0x100000);
    BattlePhase outcome = battle->phase;
    if(!return_to_field(battle, &b->party, &b->rules.deck, &b->rng, game->tick)) return false;
    if(game->training.trainingMatch) return finish_field_training(game, outcome);
    pause_flight(&game->field.player);
    return enter_battle_region(game);
  }

  if(!moved && !controls.interact && !controls.leave && !controls.autoFight && !controls.escape)
    return true;
  b->rejected = b->failedEscape = false;
  if(controls.leave && b->canUndo) {
    *battle = b->beforeSelection;
    b->canUndo = false;
    return true;
  }
  if(controls.escape) {
    EscapeResult result = battle_escape(battle, ESCAPE_NORMAL, &b->rng);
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
  }
  if(battle->phase == TAKING_TURNS) return execute_turn(b);
  return true;
}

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
  {54,73,73,73,54},{6,73,73,41,30},{64,32,16,8,4},{8,8,62,8,8}
};

enum { NAVY = 0x2083, CREAM = 0x67bf, GOLD = 0x017f, WHITE = 0x7fff, RED = 0x0010 };

static void print_line(BattleImage *image, unsigned x, unsigned y, unsigned color, const char *text) {
  for(; *text && x+5 <= BATTLE_WIDTH; text++, x+=6) {
    unsigned c = *text;
    unsigned glyph = c >= 'A' && c <= 'Z' ? c-'A' : c >= '0' && c <= '9' ? c-'0'+26 :
                     c == '/' ? 36 : c == '+' ? 37 : 38;
    if(glyph >= 38) continue;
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

static void draw_hero(BattleImage *image, const Hero *hero, bool selected) {
  unsigned x = hero->type == 0 ? 4 : 130;
  char line[32];
  box(image, x, 5, 122, 46, NAVY);
  box(image, x+1, 6, 120, 44, selected ? GOLD : RED);
  box(image, x+3, 8, 116, 40, CREAM);
  snprintf(line, sizeof line, "%s LV %u", hero->type ? "PICCOLO" : "GOKU", hero->level);
  print_line(image, x+42, 12, RED, line);
  snprintf(line, sizeof line, "HP %u/%u", hero->hp, hero->maxHp);
  print_line(image, x+42, 25, NAVY, line);
  snprintf(line, sizeof line, "KI %u/%u", hero->ki, hero->maxKi);
  print_line(image, x+42, 36, NAVY, line);
}

static void draw_portrait(BattleImage *image, const Portrait *face, unsigned x) {
  for(unsigned y = 0; y < PORTRAIT_SIZE; y++)
    for(unsigned i = 0; i < PORTRAIT_SIZE; i++) {
      unsigned ink = face->pixels[y][i];
      if(ink) image->color[y+12][x+i] = face->palette.colors[ink];
    }
}

static void draw_card(BattleImage *image, const FieldGame *game, BattleCard card,
                      unsigned left, bool selected) {
  uint16_t tiles[6][4];
  if(!battle_card_tiles(tiles, game->rom, card)) return;
  unsigned top = selected ? 170 : 174;
  if(selected) box(image, left-2, top-2, 36, 52, GOLD);
  for(unsigned y = 0; y < 48; y++) {
    for(unsigned x = 0; x < 32; x++) {
      unsigned tile = tiles[y/8][x/8];
      unsigned ink = game->font.pixels[tile & 1023][y%8][x%8];
      const uint8_t *color = game->rom+0x45d44 + 8*((tile >> 10)&7) + 2*ink;
      image->color[top+y][left+x] = ink ? color[0]+256*color[1] : NAVY;
    }
  }
}

static void describe_battle(const FieldBattle *b, char line[48]) {
  const Encounter *battle = &b->encounter;
  const CommandMenu *menu = &battle->menu;
  if(b->failedEscape) { strcpy(line, "RUN FAILED   CARDS WEAKENED"); return; }
  if(b->rejected) { strcpy(line, "UNAVAILABLE   X BACK"); return; }
  switch(battle->phase) {
    case VICTORY: snprintf(line, 48, "VICTORY   +%u EXP   Z RETURN", battle->rewards.experience); return;
    case ENEMY_FLED: strcpy(line, "ENEMIES FLED   Z RETURN"); return;
    case PARTY_ESCAPED: strcpy(line, "ESCAPED   Z RETURN"); return;
    case DEFEAT: strcpy(line, "DEFEAT   Z RESTART"); return;
    case TAKING_TURNS: strcpy(line, "Z NEXT TURN"); return;
    case NEED_CARDS: strcpy(line, "Z DRAW CARDS"); return;
    default: break;
  }
  switch(menu->step) {
    case CHOOSE_HERO:
      strcpy(line, battle->hand.count == HAND_SIZE ? "SELECT HERO   A AUTO   R RUN" : "SELECT NEXT HERO");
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
      snprintf(line, 48, "TECHNIQUE %u   KI COST %u", menu->cursor+1, moves->entries[index].kiCost);
      break;
    }
    case CONFIRM_AUTO: strcpy(line, "Z AUTO TARGET   X BACK"); break;
    case CHOOSE_CHARGE: strcpy(line, menu->cursor ? "HOLD CHARGE" : "RELEASE CHARGE"); break;
    default: line[0] = 0; break;
  }
}

static void paint_panel(FieldScreen screen, const BattleImage *image, unsigned left,
                        unsigned width, unsigned height) {
  for(unsigned y = 0; y < height; y++)
    for(unsigned x = 0; x < width; x++) {
      unsigned color = image->color[y][x];
      for(unsigned channel = 0; channel < 3; channel++, color >>= 5) {
        unsigned value = color & 31;
        screen[y+8][left+x][channel] = (value << 3) | (value >> 2);
      }
    }
}

bool render_field_battle(const FieldGame *game, FieldScreen screen) {
  const FieldBattle *b = &game->battle;
  const Encounter *battle = &b->encounter;
  BattleImage image = b->backdrop;
  if(!draw_enemy_party(&image, &battle->enemies, &b->rules.catalog, b->art)) return false;
  const CommandMenu *menu = &battle->menu;
  bool entering = battle->phase == ENTER_COMMANDS;
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    const Hero *hero = &battle->heroes[i];
    if(!hero->active || hero->type > 1) continue;
    bool selected = entering && (menu->step == CHOOSE_HERO ? menu->cursor : menu->hero) == i;
    draw_hero(&image, hero, selected);
    draw_portrait(&image, &b->portraits[hero->type], hero->type ? 136 : 10);
  }
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
    const Enemy *enemy = &battle->enemies.slots[i];
    if(!enemy->present || !enemy->maxHp) continue;
    int x = enemy->position.x, y = enemy->position.y;
    if(i >= SPRITE_SLOTS) {
      EnemyShape shape = b->rules.types[enemy->type].shape;
      x = x*8 + shape.width*4;
      y = y*8 + shape.height*4;
    }
    if(x < 16 || x > 240 || y < 35 || y > 200) continue;
    bool target = entering && menu->step == CHOOSE_TARGET && enemy_at_column(menu->cursor) == i;
    box(&image, x-15, y-34, 30, 5, NAVY);
    unsigned width = 28u*enemy->hp/enemy->maxHp;
    box(&image, x-14, y-33, width > 28 ? 28 : width, 3, target ? GOLD : 0x3f67);
  }
  char line[48];
  describe_battle(b, line);
  line[40] = 0;
  box(&image, 0, 57, 256, 15, NAVY);
  print_line(&image, 128-3*strlen(line), 61, WHITE, line);
  if(b->resolved) {
    const TurnResult *t = &b->last;
    const char *name = t->actor.side == ENEMY_TURN ? "ENEMY" :
                       battle->heroes[t->actor.slot].type ? "PICCOLO" : "GOKU";
    if(t->skipped) snprintf(line, sizeof line, "%s   TURN SKIPPED", name);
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
    draw_card(&image, game, battle->hand.cards[i], 16+48*i, selected);
  }
  memset(screen, 0, sizeof(FieldScreen));
  paint_panel(screen, &image, 0, BATTLE_WIDTH, BATTLE_HEIGHT);
  return true;
}

void draw_training_menu(const FieldGame *game, FieldScreen screen) {
  const ConversationView *talk = &game->talk;
  const DialogueState *state = &game->training;
  BattleImage panel;
  char line[64];
  box(&panel, 0, 0, 240, 62, NAVY);
  snprintf(line, sizeof line, "CREDITS %u     SESSIONS %u", game->balance, state->sessionsLeft);
  print_line(&panel, 8, 5, CREAM, line);
  if(talk->prompt == TRAIN_EXERCISE) {
    const KiExercise *ki = &talk->exercise;
    if(ki->stage == KI_RUNNING) {
      snprintf(line, sizeof line, "TAP Z X A R     PRESSES %u", ki->presses);
      box(&panel, 8, 44, 224, 6, RED);
      box(&panel, 8, 44, 224*(KI_EXERCISE_FRAMES-ki->frames)/KI_EXERCISE_FRAMES, 6, GOLD);
    } else {
      if(ki->stage == KI_TOO_LOW) strcpy(line, "KI TOO LOW");
      else snprintf(line, sizeof line, "MAX KI +%u    KI SPENT %u", ki->gain, ki->spent);
      print_line(&panel, 8, 44, WHITE, "Z TO RETURN");
    }
    print_line(&panel, 8, 24, GOLD, line);
  } else if(talk->prompt == TRAIN_HERO) {
    for(unsigned i = 0; i < ALLY_SLOTS; i++) {
      const Hero *hero = &state->heroes[i];
      print_line(&panel, 8+76*(i%3), 20+14*(i/3), talk->selection == i ? GOLD : WHITE,
                 hero_available(hero) ? (hero->type ? "PICCOLO" : "GOKU") : "EMPTY");
    }
  } else {
    unsigned row = talk->selection;
    const char *first = "YES", *second = "NO";
    if(talk->prompt == TRAIN_MENU) {
      first = "BATTLE TRAINING";
      second = "KI TRAINING";
    } else if(talk->prompt == TRAIN_CONFIRM) {
      snprintf(line, sizeof line, "ENTER FOR %u CREDITS", state->stake);
      first = line;
      second = "LEAVE";
    } else {
      row = talk->cursor.choice.row;
      if(talk->prompt == TRAIN_AGAIN) {
        first = "NEXT MATCH";
        second = "TAKE PRIZE";
      }
    }
    print_line(&panel, 8, 24, row ? WHITE : GOLD, first);
    print_line(&panel, 8, 42, row ? GOLD : WHITE, second);
    box(&panel, 8, 33+18*row, 6*strlen(row ? second : first), 1, GOLD);
  }
  paint_panel(screen, &panel, 8, 240, 62);
}
