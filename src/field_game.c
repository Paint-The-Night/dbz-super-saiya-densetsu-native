#include "field_game.h"
#include "engine/graphics.h"
#include "engine/input.h"
#include <string.h>

static bool arrive(FieldGame *game, Arrival start, int building) {
  const uint8_t *rom = game->rom;
  MapExits exits;
  bool indoors = building >= 0;
  if(!load_arrival(&game->terrain, &game->field, &exits, rom, start, 0)) return false;
  if(indoors) {
    if(!load_room_art(&game->background, rom, start.map) ||
       !load_room_objects(&game->objects, rom, building, game->flags)) return false;
  } else {
    if(start.map || !load_overworld(&game->terrain, &game->background, rom) ||
       !load_field_objects(&game->objects, rom, start.map, game->flags)) return false;
  }
  game->building = building;
  if(!indoors && !enter_battle_region(game)) return false;
  game->tick = 0;
  game->pose = 4 + 2*(start.facing == FACE_RIGHT ? FACE_LEFT : start.facing);
  return select_field_appearance(&game->look, rom, start.map, building, NULL, false) &&
         load_field_sprites(&game->sprites, rom, game->look) &&
         load_player_poses(game->poses, game->parts, rom, game->look.playerKind);
}

bool start_field_game(FieldGame *game, const uint8_t *rom, size_t size) {
  if(!game || !rom || size != 0x100000) return false;
  memset(game, 0, sizeof *game);
  game->rom = rom;
  game->training.sessionsLeft = training_sessions(rom, 0);
  game->training.heroes = game->battle.party.heroes;
  Arrival start;
  FieldBattle *battle = &game->battle;
  if(!load_battle_assets(&battle->rules, rom) ||
     !new_game_party(&battle->party, battle_rules(&battle->rules), &battle->rules.deck) ||
     !load_regions(&battle->regions, rom, 0) || !load_battle_sky(&battle->backdrop, rom)) return false;
  for(unsigned i = 0; i < 2; i++)
    if(!load_portrait(&battle->portraits[i], rom, i)) return false;
  return load_actor_assets(&game->actors, rom, size) && load_text_font(&game->font, rom) &&
         load_dialogue_book(&game->book, rom) && story_arrival(&start, rom, 0) &&
         arrive(game, start, -1);
}

static bool show_page(FieldGame *game) {
  ConversationView *talk = &game->talk;
  while(!talk->more) {
    DialogueState state = {.inventory=&game->inventory,.flags=game->flags,.offer=talk->offer,
      .balance=game->balance,.reward=talk->reward,
      .indoors=game->building >= 0,.building=game->building,.map=game->objects.map};
    ActionResult result;
    DialogueCue cue;
    bool trainer = game->building == 8;
    DialogueState *active = trainer ? &game->training : &state;
    active->balance = game->balance;
    if(talk->cursor.ended || !advance_dialogue(&cue, &result, &talk->cursor, active, game->rom)) {
      talk->visible = false;
      return true;
    }
    game->balance = active->balance;
    if(trainer) {
      if(result.effect == ACTION_REDIRECT) continue;
      if(result.effect == ACTION_CHOICE) {
        talk->prompt = talk->cursor.choice.action == CHOOSE_NEXT_MATCH ? TRAIN_AGAIN : TRAIN_OFFER;
        return true;
      }
      unsigned amount = talk->cursor.script == 65 ? 2u*active->stake : active->prize;
      talk->inserts[1] = (TextSpan){talk->amount,training_digits(talk->amount, amount)};
      talk->inserts[2] = (TextSpan){talk->digits,training_digits(talk->digits, active->stake)};
    }
    if(cue.kind != DIALOGUE_TEXT) {
      talk->visible = false;
      return true;
    }
    if(!dialogue_message(&talk->message, &cue, talk->cursor.bank, game->rom)) return false;
    talk->offset = 0;
    break;
  }
  TextStatus status = layout_text(&talk->page, talk->message, &talk->offset, talk->inserts);
  if(status == TEXT_INVALID) return false;
  if(talk->cursor.bank >= 1 && talk->cursor.bank <= 3) {
    TextPage framed = {0};
    if(talk->cursor.bank == 1) draw_text_box(&framed, 22, false);
    else {
      unsigned window = talk->cursor.bank == 2 ? 8 : 9;
      const uint8_t *box = game->rom+0x160f2+4*window;
      unsigned origin = box[2]+256u*box[3];
      if(!draw_window(&framed, origin/2%32, origin/64, box[0], box[1], false)) return false;
    }
    for(unsigned y = 0; y < TEXT_ROWS; y++)
      for(unsigned x = 0; x < TEXT_COLUMNS; x++)
        if(!talk->page.tiles[y][x]) talk->page.tiles[y][x] = framed.tiles[y][x];
  }
  talk->more = status == TEXT_NEXT_PAGE;
  talk->visible = true;
  if(game->building == 8 && !talk->more) {
    switch(talk->cursor.script) {
      case 63: talk->prompt = TRAIN_MENU; break;
      case 64: talk->prompt = TRAIN_HERO; break;
      case 66: talk->prompt = TRAIN_CONFIRM; break;
    }
  }
  talk->placement = place_portrait(&talk->page, talk->message.pairedPortrait, game->objects.map, false);
  return !talk->page.portrait || load_portrait(&talk->face, game->rom, talk->placement.speaker);
}

static bool talk_nearby(FieldGame *game) {
  PlayerMotion *p = &game->field.player;
  InteractionQuery query = {.position=p->position,.facing=p->facing,.map=game->objects.map};
  TalkResult reply;
  if(!talk_to_character(&reply, &game->book, &query, game->objects.walkers, game->building == 8,
                        (TalkContext){0}, game->flags) || reply.script == NO_DIALOGUE) return true;
  ConversationView *talk = &game->talk;
  *talk = (ConversationView){.cursor.script=reply.script,.offer=reply.inserts[0]};
  if(reply.showQuantity) {
    /* Speaker 1 prepares a forty-credit gift at $03:9CFD. */
    talk->reward = 40;
    unsigned length = training_digits(talk->digits, talk->reward);
    talk->inserts[2] = (TextSpan){talk->digits,length};
  }
  for(unsigned i = 0; i < 2; i++)
    if(reply.inserts[i] && !dialogue_insert(&talk->inserts[5-i], game->rom, reply.inserts[i]))
      return false;
  return show_page(game);
}

static bool trainer_script(FieldGame *game, unsigned script) {
  game->talk = (ConversationView){.cursor.script=script,.held=game->talk.held};
  return show_page(game);
}

static bool next_match(FieldGame *game) {
  FieldBattle *battle = &game->battle;
  game->talk.visible = false;
  unsigned group = training_group(&battle->rules.training, game->building, battle->rng);
  return start_field_battle(game, group);
}

bool finish_field_training(FieldGame *game, BattlePhase outcome) {
  DialogueState *state = &game->training;
  if(outcome == PARTY_ESCAPED) {
    if(!flee_battle_training(state)) return false;
    game->balance = state->balance;
    return true;
  }
  unsigned script = win_training_match(state);
  game->balance = state->balance;
  return script != NO_DIALOGUE && trainer_script(game, script);
}

static bool step_training(FieldGame *game, FieldControls controls) {
  ConversationView *talk = &game->talk;
  DialogueState *state = &game->training;
  FieldParty *party = &game->battle.party;
  static const unsigned directions[] = {PAD_DOWN,PAD_UP,PAD_LEFT,PAD_RIGHT};
  unsigned pressed = 0;
  if(controls.direction != FACE_NONE && controls.direction != talk->held)
    pressed |= 1u<<directions[controls.direction];
  talk->held = controls.direction;
  if(controls.interact) pressed |= 1u<<PAD_A;
  if(controls.leave) pressed |= 1u<<PAD_B;
  switch(talk->prompt) {
    case TRAIN_OFFER: case TRAIN_AGAIN: {
      ActionResult reply = answer_dialogue(&talk->cursor, state, pressed);
      game->balance = state->balance;
      if(reply.effect == ACTION_CHOICE) return true;
      if(reply.effect == ACTION_NEXT_MATCH) return next_match(game);
      if(reply.effect == ACTION_TRAIN) return trainer_script(game, 63);
      talk->prompt = READING;
      return reply.effect == ACTION_CONTINUE && show_page(game);
    }
    case TRAIN_MENU: {
      unsigned script = choose_training(state, &talk->selection, pressed);
      return script == NO_DIALOGUE || trainer_script(game, script);
    }
    case TRAIN_CONFIRM:
      if(pressed & ((1u<<PAD_UP)|(1u<<PAD_DOWN))) talk->selection ^= 1;
      if(controls.leave || (controls.interact && talk->selection)) return trainer_script(game, 330);
      if(!controls.interact) return true;
      if(!enter_battle_training(state)) return false;
      game->balance = state->balance;
      return next_match(game);
    case TRAIN_HERO:
      switch(choose_trainee(state, &talk->selection, pressed)) {
        case START_KI:
          talk->prompt = TRAIN_EXERCISE;
          return begin_ki_training(party, talk->selection) && start_ki_exercise(&talk->exercise, state);
        case CANCEL_KI: return trainer_script(game, 63);
        default: return true;
      }
    case TRAIN_EXERCISE:
      if(talk->exercise.stage == KI_RUNNING) {
        if(controls.autoFight) pressed |= 1u<<PAD_X;
        if(controls.escape) pressed |= 1u<<PAD_Y;
        tick_ki_exercise(&talk->exercise, pressed);
        return talk->exercise.frames < KI_EXERCISE_FRAMES || resolve_ki_exercise(&talk->exercise, state);
      }
      if(!controls.interact) return true;
      talk->visible = false;
      return finish_ki_training(party);
    default: return false;
  }
}

bool step_field_game(FieldGame *game, FieldControls controls) {
  Facing held = controls.direction;
  if(!game || (unsigned)held > FACE_NONE) return false;
  if(game->battle.encounter.phase != NO_BATTLE) return step_field_battle(game, controls);
  advance_wait(&game->battle.rng);
  if(game->talk.visible && game->talk.prompt != READING) return step_training(game, controls);
  if(game->talk.visible) return !controls.interact || show_page(game);
  FieldState *field = &game->field;
  game->tick++;
  if(!field->animating && controls.toggleFlight && game->building < 0) {
    field->animation.pose = game->pose;
    select_flight(field, &game->objects);
  }
  if(field->animating) {
    tick_flight(field, game->tick%2);
    game->pose = field->animation.pose;
    return true;
  }
  Arrival start;
  if(controls.leave && game->building >= 0)
    return building_return(&start, game->rom, game->building) && arrive(game, start, -1);
  FieldInput input = {.direction=held,.action=controls.interact,.flight=controls.flight};
  const EncounterZone *zone = game->building < 0 && game->battle.zoneId ? &game->battle.zone : NULL;
  FieldResult update = tick_field(&game->field, &game->terrain.map, &game->objects,
                                  input, zone, game->tick);
  if(update.encounter == ENCOUNTER_DUE) return start_field_battle(game, update.group);
  Facing facing = game->field.player.facing;
  unsigned direction = facing == FACE_RIGHT ? FACE_LEFT : facing;
  unsigned phase = (game->tick/8)%2;
  if(field->player.flying) {
    game->pose = (field->player.stopped ? 10+3*direction : 19+2*direction) + phase;
    return true;
  }
  if(held != FACE_NONE) game->pose = 4 + 2*direction + phase;
  if(game->building >= 0 && update.step.ground.enter && held == FACE_DOWN)
    return building_return(&start, game->rom, game->building) && arrive(game, start, -1);
  if(!controls.interact) return true;
  Contact contact = update.step.contact;
  if(game->building < 0 && contact.kind == CONTACT_OBJECT) {
    if(!building_arrival(&start, game->rom, contact.target, facing, false)) return false;
    return arrive(game, start, contact.target);
  }
  return talk_nearby(game);
}

static void color_pixel(uint8_t pixel[3], unsigned color) {
  for(unsigned c = 0; c < 3; c++, color >>= 5) {
    unsigned value = color & 31;
    pixel[c] = (value << 3) | (value >> 2);
  }
}

static void paint_sprite(FieldScreen screen, const FieldSpriteArt *art, Sprite sprite) {
  const Palette *palette = &art->palettes[(sprite.attributes >> 1) & 7];
  unsigned size = sprite.large ? 16 : 8;
  unsigned base = (sprite.attributes & 1) * 256;
  for(unsigned ty = 0; ty < size; ty += 8) {
    for(unsigned tx = 0; tx < size; tx += 8) {
      unsigned tile = (sprite.tile + 16*(ty/8) + tx/8) % 256;
      uint8_t pixels[8][8];
      decode_tile_4bpp(art->tiles+32*(base+tile), pixels);
      for(unsigned y = 0; y < 8; y++) {
        unsigned row = sprite.y + (sprite.attributes & 128 ? size-1-ty-y : ty+y);
        if(row >= FIELD_HEIGHT) continue;
        for(unsigned x = 0; x < 8; x++) {
          unsigned col = sprite.x + (sprite.attributes & 64 ? size-1-tx-x : tx+x);
          if(col < FIELD_WIDTH && pixels[y][x])
            color_pixel(screen[row][col], palette->colors[pixels[y][x]]);
        }
      }
    }
  }
}

static void paint_page(const FieldGame *game, FieldScreen screen) {
  const ConversationView *talk = &game->talk;
  PortraitPlacement at = talk->placement;
  for(unsigned y = 0; y < FIELD_HEIGHT; y++) {
    uint8_t pixels[FIELD_WIDTH];
    draw_text_row(pixels, &game->font, &talk->page, y);
    for(unsigned x = 0; x < FIELD_WIDTH; x++) {
      if(talk->page.tiles[y/8][x/8]) {
        unsigned index = pixels[x] ? pixels[x] : 1;
        unsigned palette = (talk->page.tiles[y/8][x/8] >> 10) & 7;
        const uint8_t *color = game->rom+0x45d44+8*palette+2*index;
        color_pixel(screen[y][x], color[0]+256u*color[1]);
      }
      if(talk->page.portrait && y-at.y < PORTRAIT_SIZE && x-at.x < PORTRAIT_SIZE) {
        unsigned ink = talk->face.pixels[y-at.y][x-at.x];
        if(ink) color_pixel(screen[y][x], talk->face.palette.colors[ink]);
      }
    }
  }
}

bool render_field_game(const FieldGame *game, FieldScreen screen) {
  if(game->battle.encounter.phase != NO_BATTLE) return render_field_battle(game, screen);
  WorldPoint camera = game->field.camera.position;
  for(unsigned y = 0; y < FIELD_HEIGHT; y++)
    terrain_scanline(&game->terrain.map, &game->background, (WorldPoint){camera.x,camera.y+y},
                     FIELD_WIDTH, &screen[y][0][0]);
  ActorFrame frame = {0};
  const PlayerMotion *p = &game->field.player;
  WorldPoint position = game->field.animating ? game->field.animation.sprite : p->position;
  int lift = game->look.playerKind == 1 ? 8 : 12;
  if(!game->field.animating && p->flying) lift = 36 - (game->tick/8)%2;
  draw_pose(&frame, &game->poses[game->pose], position.x-camera.x, position.y-camera.y-lift,
            0, false, FIELD_HEIGHT, p->facing == FACE_RIGHT);
  if(game->field.animating || (p->flying && (p->stopped || game->tick%2)))
    draw_pose(&frame, &game->poses[0], p->position.x-camera.x, p->position.y-camera.y,
              0, false, FIELD_HEIGHT, p->facing == FACE_RIGHT);
  if(!draw_field_objects(&frame, &game->actors, &game->objects, (WorldView){.camera=camera},
                         game->tick)) return false;
  while(frame.count) paint_sprite(screen, &game->sprites, frame.sprites[--frame.count]);
  if(game->talk.visible) {
    if(game->talk.prompt != TRAIN_EXERCISE) paint_page(game, screen);
    if(game->talk.prompt != READING) draw_training_menu(game, screen);
  }
  return true;
}
