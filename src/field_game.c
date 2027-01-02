#include "field_game.h"
#include "engine/dragon.h"
#include "engine/transformation.h"
#include "engine/ending.h"
#include "story_assets.h"
#include "engine/growth.h"
#include "engine/input.h"
#include <string.h>

static bool start_event(FieldGame *game, unsigned id) {
  StoryProgram program = story_program(&rev1_story);
  game->event = (FieldEvent){.active=true,.partyCount=story_party_count(&game->battle.party)};
  game->event.cast.sharedPalette = field_palette_slot(game->objects.map,game->building);
  return begin_story(&game->event.cursor, &program, id);
}

static bool ship_deck(int building) {
  return building == 158 || building == 159;
}

/* A reload rebuilds the outdoor assets without replaying entry events. */
bool load_saved_map(FieldGame *game, Arrival start) {
  return load_arrival(&game->terrain, &game->field, &game->exits, start, game->flags[19]) &&
         load_outdoor_art(&game->background, start.map) &&
         load_regions(&game->battle.regions, start.map) &&
         load_field_objects(&game->objects, start.map, game->flags) &&
         load_field_sprites(&game->sprites, game->look) &&
         load_player_poses(game->poses, game->look.playerKind) && load_battle_region(game) &&
         refresh_card_permissions(&game->inventory,false,0);
}

/* Event 72 uses the stored map entry, even when selected inside a room.
 * The linked Namek caves share one entrance. Small side rooms return to
 * their parent map. Validate the destination before charging the card. */
bool flight_destination(const FieldGame *game, Arrival *landing, WorldPoint *camera) {
  Arrival start = {.map=game->objects.map};
  if(game->building >= 0 && !building_return(&start,game->building)) return false;
  if(start.map >= MAP_COUNT) return false;
  DialogueState view = {.map=start.map};
  FieldReturn origin = game->flightOrigin;
  origin.resetCamera = battleFields[start.map] == KAI_FIELD;
  if(!restore_field_map(&view,&origin) || view.map >= MAP_COUNT) return false;
  unsigned map = map_variant(view.map,game->flags[19]);
  const MapLayout *layout = &layouts[layout_sources[map]];
  if(view.arrival.x/256 >= layout->width || view.arrival.y/256 >= layout->height ||
     view.camera.x/256 >= layout->width || view.camera.y/256 >= layout->height) return false;
  *landing = (Arrival){view.map,view.arrival,FACE_UP};
  *camera = view.camera;
  return true;
}

static bool load_destination(FieldGame *game, Arrival start, int building) {
  bool indoors = building >= 0;
  if(!load_arrival(&game->terrain, &game->field, &game->exits, start, game->flags[19])) return false;
  if(indoors) {
    if(!load_room_art(&game->background, start.map) ||
       !load_room_objects(&game->objects, building, game->flags)) return false;
  } else {
    if(!load_outdoor_art(&game->background, start.map) ||
       !load_regions(&game->battle.regions, start.map) ||
       !load_field_objects(&game->objects, start.map, game->flags)) return false;
  }
  int event = game->event.active ? (int)game->event.cursor.event : -1;
  apply_entry_poses(&game->objects, building, event, game->flags);
  if(ship_deck(building) || building == 7 || building == 8) {
    /* The ship, Earth shop and trainer retain the green field backdrop. */
    for(unsigned i = 0; i < 8; i++) game->background.colors[i][0] = 0x4786;
  }
  game->building = building;
  game->boulder = (CaveBoulder){0};
  if(indoors && room_entry_event(building, game->flags) == 0 && !start_event(game, 0))
    return false;
  if(!indoors && !enter_battle_region(game)) return false;
  /* $03:FB07 runs on entry, not while walking across the same latitude. */
  if(!game->event.active && start.map == 11 && (game->flags[0]&4) && start.position.y >= 980) {
    if(!start_event(game, 46)) return false;
    game->look.playerArt = 9;
    game->look.playerKind = 1;
    game->look.fieldArt = 15;
  }
  game->tick = 0;
  game->mapCycle = 0;
  game->pose = field_pose(POSE_WALK,start.facing,0);
  const StoryCursor *script = game->event.active && game->event.cursor.event == 46 ?
                              &game->event.cursor : NULL;
  game->event.cast.sharedPalette = field_palette_slot(start.map,building);
  return select_field_appearance(&game->look, start.map, building, script, false) &&
         load_field_sprites(&game->sprites, game->look) &&
         load_player_poses(game->poses, game->look.playerKind) &&
         refresh_card_permissions(&game->inventory,false,0);
}

/* New chapters set both checkpoints. Walking back out of a room
 * leaves the outdoor return point alone. */
static bool arrive(FieldGame *game, Arrival start, int building) {
  bool entering = game->building < 0 || game->event.active;
  if(building >= 0 && game->building < 0) game->radarEntrance = game->field.player.position;
  if(!load_destination(game,start,building)) return false;
  if(entering && building < 0 && start.map < STORY_MAPS) {
    game->radarEntrance = start.position;
    game->outdoorEntry = start.position;
    game->outdoorCamera = game->field.camera.position;
    game->flightOrigin = (FieldReturn){.position=start.position,.camera=game->field.camera.position,
                                      .previousMap=start.map,.savedMap=start.map};
  }
  return true;
}

bool start_field_game(FieldGame *game) {
  if(!game) return false;
  memset(game, 0, sizeof *game);
  game->building = -1;
  game->messageSpeed = 2;
  game->training.sessionsLeft = training_sessions[0];
  game->training.heroes = game->battle.party.heroes;
  Arrival start;
  FieldBattle *battle = &game->battle;
  if(!load_battle_assets(&battle->rules) ||
     !new_game_party(&battle->party, battle_rules(&battle->rules), &battle->rules.deck) ||
     !load_battle_sky(&battle->backdrop)) return false;
  for(unsigned i = 0; i < 2; i++)
    if(!load_portrait(&battle->portraits[i], i)) return false;
  return encode_card_names(&game->cardNames) &&
         load_actor_assets(&game->actors) && load_text_font(&game->font) &&
         load_dialogue_book(&game->book) && story_arrival(&start, 0) &&
         arrive(game, start, -1);
}

static bool layout_page(FieldGame *game);

static bool show_page(FieldGame *game) {
  ConversationView *talk = &game->talk;
  while(!talk->more) {
    DialogueState state = {.inventory=&game->inventory,.flags=game->flags,.offer=talk->offer,
      .heroes=game->battle.party.heroes,
      .balance=game->balance,.reward=talk->reward,.searched=talk->searched,.selectedCard=talk->selectedCard,
      .indoors=game->building >= 0,.building=game->building,.map=game->objects.map};
    if(talk->cursor.script == 78) {
      state.fieldParty = &game->battle.party;
      state.partyCount = game->event.partyCount;
    }
    ActionResult result;
    DialogueCue cue;
    /* A single speaker can offer both healing and trade. Open the
     * inventory only once the conversation actually enters script 27. */
    if(!talk->cursor.position && talk->cursor.script == 27) {
      if(game->building < 0 || !load_card_shop(&game->shop,game->building)) return false;
      talk->merchant.opening = talk->service != CARD_SHOP;
      talk->service = CARD_SHOP;
    }
    if(!talk->cursor.position && talk->cursor.script == 29) talk->service = TRAINING_HOUSE;
    bool trainer = talk->service == TRAINING_HOUSE;
    DialogueState *active = (trainer || game->building == 158) ? &game->training : &state;
    active->balance = game->balance;
    if(talk->cursor.ended || !advance_dialogue(&cue, &result, &talk->cursor, active)) {
      talk->visible = false;
      return true;
    }
    game->balance = active->balance;
    if(result.effect == ACTION_SOUND) {
      game->soundCue = result.sound;
      if(!result.delay) continue;
      talk->soundDelay = result.delay;
      talk->nextSound = result.nextSound;
      return true;
    }
    if(result.effect == ACTION_HEAL_FADE || result.effect == ACTION_HEAL_FLASH) {
      if(result.effect == ACTION_HEAL_FADE) talk->fadeFrame = 1;
      else talk->flashFrame = 1;
      return true;
    }
    if(result.effect == ACTION_EVENT &&
       ((game->objects.map == 24 && result.event == 60) ||
        (game->objects.map == 5 && result.event >= 6 && result.event <= 9) ||
        (game->objects.map == 9 && (result.event == 20 || result.event == 21)))) {
      if(!start_event(game, result.event)) return false;
      talk->visible = false;
      return true;
    }
    if(result.effect == ACTION_EVENT && result.event == 4) {
      if(!start_event(game, 4)) return false;
      game->event.cursor.attempts = game->battle.attempts;
      talk->visible = false;
      return true;
    }
    if(result.effect == ACTION_EVENT && talk->searched && (result.event == 71 || result.event == 74)) {
      if(!start_event(game, result.event)) return false;
      game->event.amount = talk->quantity;
      game->event.object = talk->searched-game->objects.objects;
      talk->visible = false;
      return true;
    }
    if(result.effect == ACTION_TRANSFORM && game->event.cursor.event == 62) {
      /* The second form only speaks. Scene 89 supplies the actual opponent. */
      game->event.intro.active = false;
      game->battle.encounter.phase = NO_BATTLE;
      game->event.cursor.group = state.scene;
      if(!start_field_battle(game, state.scene)) return false;
      return start_frieza_transformation(game);
    }
    if((result.effect == ACTION_HIDE_COMPANIONS || result.effect == ACTION_START_BATTLE) &&
       game->event.intro.active) {
      game->event.intro.active = false;
      talk->visible = false;
      return true;
    }
    if(result.effect == ACTION_CHOICE && talk->cursor.choice.action == CHOOSE_GRAVITY) {
      talk->prompt = GRAVITY_SELECT;
      return true;
    }
    if(result.effect == ACTION_REPLACE_CARD) {
      talk->prompt = REPLACE_CARD;
      talk->cardSlot = 0;
      return true;
    }
    if(result.effect == ACTION_CHOICE && talk->cursor.choice.action == CONFIRM_FLAG_3) {
      talk->prompt = DENDE_OFFER;
      return true;
    }
    if(result.effect == ACTION_CHOICE && talk->cursor.choice.action == CONFIRM_RESCUE) {
      talk->prompt = RESCUE_OFFER;
      return true;
    }
    if(talk->searched && result.effect == ACTION_CHOICE &&
       (talk->cursor.choice.action == CONFIRM_MAP_EVENT || talk->cursor.choice.action == ACKNOWLEDGE)) {
      talk->prompt = SWITCH_OFFER;
      return true;
    }
    if(talk->searched && result.effect == ACTION_CHOICE && talk->cursor.choice.action == CONFIRM_OFFER) {
      talk->prompt = SEARCH_OFFER;
      return true;
    }
    if(talk->service == CARD_SHOP && result.effect == ACTION_BALANCE) continue;
    if(trainer) {
      if(result.effect == ACTION_REDIRECT) continue;
      if(result.effect == ACTION_CHOICE) {
        talk->trainerAge = 0;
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
    if(talk->cursor.script == 293 && game->building == 158) {
      if(active->gravity)
        talk->inserts[2] = (TextSpan){talk->digits, training_digits(talk->digits, active->gravity)};
      else
        talk->inserts[2] = (TextSpan){game->event.cursor.number, game->flags[16] ? 1 : 2};
    }
    if(!dialogue_message(&talk->message, &cue, talk->cursor.bank, &talk->encoded)) return false;
    talk->offset = 0;
    break;
  }
  return layout_page(game);
}

bool start_frieza_transformation(FieldGame *game) {
  game->event.intro.active = true;
  game->chapter.playback = (ChapterPlayback){.motion=FORM_CLOCK,.printStart=FORM_MESSAGE_DELAY};
  game->talk = (ConversationView){.cursor.script=154};
  return show_page(game);
}

/* The first prompt locks while the horns, shoulders and head grow.
 * The next line starts after the last pose has settled. */
static bool step_transformation(FieldGame *game, bool confirm) {
  ChapterPlayback *play = &game->chapter.playback;
  ConversationView *talk = &game->talk;
  play->motion++;
  play->pageAge++;
  if(!talk->visible) return play->pageAge <= 122;
  if(play->growthStart && play->motion >= play->growthStart &&
     play->growthStep < FORM_FINAL && (play->motion-play->growthStart)%4 == 0) {
    unsigned sound = formSounds[++play->growthStep];
    if(sound) game->soundCue = sound;
  }
  if(!confirm || play->pageAge <= play->ready) return true;
  play->previous = talk->page;
  play->pageAge = 0;
  if(!play->growthStart) {
    /* Pose changes appear two frames after the next four-tick boundary. */
    play->growthStart = ((play->motion+3)/4)*4+2;
    play->printStart = play->growthStart-play->motion+4*(FORM_FINAL-1)+36+FORM_MESSAGE_DELAY;
  } else play->printStart = FORM_PAGE_DELAY;
  return false;
}

static bool timed_chapter(unsigned script) {
  return raditz_narration(script) || (script >= 77 && script <= 79) || script == 89 || voyage_narration(script) || script == 140 ||
         script == 68 || script == 87 || script == 88 || script == 105 || script == 118 ||
         script == 102 || script == 135 || script == 122 || script == 126 || script == 159 || script == 160 || (script >= 163 && script <= 165);
}

/* A portrait transfer pauses the blink clock. The final partial
 * batch of glyphs is uploaded with the next prompt update. */
static void chapter_prompt(ChapterPlayback *play, unsigned duration, bool portrait, unsigned phase) {
  play->duration = duration;
  play->ready = play->printStart+duration;
  unsigned finished = play->motion-play->pageAge+play->ready-portrait;
  play->ready += (phase-finished)%CHAPTER_BLINK_PERIOD;
}

static bool layout_page(FieldGame *game) {
  ConversationView *talk = &game->talk;
  bool clearing = game->chapter.active && talk->cursor.script >= 71 && talk->cursor.script <= 75;
  bool warning = invasion_warning(game) || landing_dialogue(game);
  bool radar = namek_arrival(game) && talk->cursor.script == 94;
  bool reunion = goku_reunion(game);
  bool transform = game->event.intro.active && talk->cursor.script == 154;
  if(clearing || radar || transform || reunion || warning || (game->chapter.active && timed_chapter(talk->cursor.script))) {
    ChapterPlayback *play = &game->chapter.playback;
    play->fast = UINT32_MAX;
    play->offset = talk->offset;
    TextMessage message = talk->message;
    if(play->offset >= message.source.size) return false;
    message.source.data += play->offset;
    message.source.size -= play->offset;
    TextPage page = {0};
    bool force = talk->cursor.script == 105;
    unsigned duration = force ? print_text_speed(&page,message,talk->inserts,UINT32_MAX,UINT32_MAX,1)
                              : print_text_speed(&page,message,talk->inserts,UINT32_MAX,UINT32_MAX,game->messageSpeed);
    if(!duration) return false;
    bool arrival = warning || (talk->cursor.script >= 77 && talk->cursor.script <= 79) ||
                   talk->cursor.script == 68 || talk->cursor.script == 160;
    unsigned phase = arrival || talk->cursor.script == 122 ? 1 : CHAPTER_BLINK_PHASE;
    if(reunion || transform || force || talk->cursor.script == 160 || talk->cursor.script == 126) phase = 2;
    if((talk->cursor.script >= 77 && talk->cursor.script <= 79) || talk->cursor.script == 89 ||
       talk->cursor.script == 140 || voyage_narration(talk->cursor.script) || raditz_narration(talk->cursor.script)) phase = 2;
    if(radar || talk->cursor.script == 159) phase = 1;
    bool ship = talk->cursor.script == 102 ||
                (talk->cursor.script >= 163 && talk->cursor.script <= 165);
    if(ship || talk->cursor.script == 102 || talk->cursor.script == 135) phase = 0;
    if(clearing) phase = 0;
    if(talk->cursor.script == 87) phase += POD_CLOCK-play->sceneClock;
    bool transfer = clearing || ship || (reunion && talk->cursor.script != 143);
    /* In the two clearing scenes the portrait takes printer tick zero. */
    if(clearing) duration--;
    chapter_prompt(play,duration,transfer || arrival || talk->cursor.script == 87,phase);
  }
  TextStatus status = layout_text(&talk->page, talk->message, &talk->offset, talk->inserts);
  if(status == TEXT_INVALID) return false;
  if(talk->cursor.bank >= 1 && talk->cursor.bank <= 4) {
    TextPage framed = {0};
    if(talk->cursor.bank == 1) draw_text_box(&framed, 22, false);
    else if(talk->cursor.bank == 4) {
      if(!draw_window(&framed, 16, 2, 13, 26, false)) return false;
    } else {
      if(!draw_menu_layout(&framed,talk->cursor.bank-2,0)) return false;
    }
    for(unsigned y = 0; y < TEXT_ROWS; y++)
      for(unsigned x = 0; x < TEXT_COLUMNS; x++)
        if(!talk->page.tiles[y][x]) talk->page.tiles[y][x] = framed.tiles[y][x];
  }
  talk->more = status == TEXT_NEXT_PAGE;
  talk->visible = true;
  if(talk->cursor.script == 174 && talk->cursor.bank == 4 && talk->cursor.position == 2) {
    talk->prompt = THIRD_WISH;
    talk->held = FACE_NONE;
  }
  if(talk->service == TRAINING_HOUSE && !talk->more) {
    talk->trainerAge = 0;
    switch(talk->cursor.script) {
      case 63: talk->prompt = TRAIN_MENU; break;
      case 64: talk->prompt = TRAIN_QUESTION; break;
      case 66: talk->prompt = TRAIN_CONFIRM; break;
    }
  }
  if(status == TEXT_PROMPT || (talk->cursor.script == 31 && !talk->more)) {
    unsigned script = talk->cursor.script;
    if(script == 212 || script == 291 || script == 31 || script == 27) {
      DialogueCue cue;
      ActionResult result;
      DialogueState state = {.inventory=&game->inventory,.heroes=game->battle.party.heroes,
                             .balance=game->balance};
      if(!advance_dialogue(&cue,&result,&talk->cursor,&state) || result.effect != ACTION_CHOICE)
        return false;
      switch(talk->cursor.choice.action) {
        case CONFIRM_MEDICAL_MACHINE: talk->prompt = MEDICAL_OFFER; break;
        case CONFIRM_HEALING: talk->prompt = ROBOT_OFFER; break;
        case CHOOSE_SERVICE: talk->prompt = CHOOSE_COUNTER_SERVICE; break;
        case CHOOSE_TRADE: talk->prompt = SHOP_TRADE; break;
        default: return false;
      }
    } else if(talk->service == CARD_SHOP) {
      talk->prompt = script == 69 || script == 80 ? SHOP_LIST : SHOP_MORE;
    }
  }
  if(talk->service == CARD_SHOP) {
    /* The first portrait and text upload depends on which parts of
     * the window survive from the preceding message. Grid and credit
     * uploads also shift the phase of the eight-frame cursor timer. */
    talk->merchant.age = talk->merchant.displayedRow = 0;
    talk->merchant.ready = false;
    talk->merchant.fast = talk->merchant.priceAt = UINT32_MAX;
    talk->merchant.moveAge = 3;
    talk->merchant.first = 8;
    if(talk->prompt == SHOP_TRADE) {
      talk->merchant.first = 20;
      talk->merchant.clock = game->tick-1;
      if(talk->merchant.fromList) {
        talk->merchant.first--;
        talk->merchant.clock -= 4;
      }
    } else if(talk->prompt == SHOP_LIST) {
      talk->merchant.first = talk->merchant.returning ? 1 : 11;
      talk->merchant.clock -= 2;
    } else if(talk->cursor.script == BOUGHT_CARD) {
      /* Each balance update costs one cursor tick. Keep the phase
       * established by the last card movement across the receipt. */
      if(talk->cursor.position > 2) talk->merchant.first = 19;
      talk->merchant.clock--;
    } else talk->merchant.clock = game->tick-1;
  }
  talk->placement = place_portrait(&talk->page, talk->message.pairedPortrait, game->objects.map, false);
  return !talk->page.portrait || load_portrait(&talk->face, talk->placement.speaker);
}

/* Chapter transitions reset training and story flags. Walking through
 * a doorway on the same map must leave both alone. */
static int enter_chapter(FieldGame *game, unsigned map) {
  FieldBattle *battle = &game->battle;
  int count = enter_story_map(&battle->party, battle_rules(&battle->rules), map, game->flags[16] != 0);
  if(count >= 0)
    initialize_chapter(&game->training, &battle->party, map, game->flags, &battle->trainingTime);
  return count;
}

static bool land_on_namek(FieldGame *game) {
  FieldBattle *battle = &game->battle;
  FieldParty *party = &battle->party;
  StoryRoster *roster = &game->event.roster;
  if(!snapshot_party(party, true)) return false;
  memcpy(party->heroes, roster->departing, sizeof party->heroes);
  Arrival start;
  int count = enter_chapter(game, 9);
  if(count < 0 || !story_arrival(&start, 9)) return false;
  set_landing_flags(game->flags, party->heroes, &game->inventory);
  game->chapter.active = false;
  /* The map load resets the animation clock but leaves the encounter
   * counter running. Only the visible frames increment either clock. */
  game->chapter.encounterOffset += game->chapter.playback.motion;
  game->chapter.playback = (ChapterPlayback){.motion=MAP_RETURN_FRAMES-MAP_RELOAD_FRAMES};
  game->returnFrame = MAP_RELOAD_FRAMES;
  start.facing = FACE_UP;
  return (!count || load_portrait(&battle->portraits[0], party->heroes[0].type)) &&
         arrive(game, start, -1) && start_event(game, 18);
}

bool start_capsule_launch(FieldGame *game) {
  game->chapter.index = 14;
  game->chapter.directScene = 21;
  game->chapter.active = game->chapter.narrating = true;
  game->chapter.playback = (ChapterPlayback){.motion=SHIP_CLOCK,.printStart=SHIP_TEXT};
  game->tick = 0;
  game->talk = (ConversationView){.cursor.script=narrations[14].script};
  return show_page(game);
}

static bool enter_capsule(FieldGame *game) {
  FieldBattle *battle = &game->battle;
  Arrival room;
  initialize_chapter(&game->training, &battle->party, 20, game->flags, &battle->trainingTime);
  game->chapter.active = false;
  game->chapter.directScene = 0;
  game->look = (FieldAppearance){.playerKind=outdoor_art[20].player,
                                 .playerArt=outdoor_art[20].player};
  return board_capsule(&battle->party, battle_rules(&battle->rules), game->flags) &&
         load_portrait(&battle->portraits[0], battle->party.heroes[0].type) &&
         building_arrival(&room, 159, FACE_DOWN, true) && arrive(game, room, 159) &&
         start_event(game, 80);
}

static bool return_to_namek(FieldGame *game) {
  FieldBattle *battle = &game->battle;
  Arrival start;
  if(!story_arrival(&start, 11) ||
     enter_chapter(game, 11) < 1)
    return false;
  game->chapter.active = false;
  start.facing = FACE_UP;
  if(!arrive(game, start, -1)) return false;
  game->objects.objects[0].occupied = false; /* Bulma’s capsule house has yet to appear. */
  game->objects.walkers[0].occupied = false;
  /* Path 6 flies in from below the fixed camera before landing. */
  game->field.player.position.y += 192;
  game->field.player.flying = true;
  if(!load_portrait(&battle->portraits[0], battle->party.heroes[0].type) ||
     !start_event(game, 28)) return false;
  namek_farewell(&battle->party, &game->event.cursor, game->flags);
  return true;
}

static bool time_wish_page(FieldGame *game) {
  ChapterPlayback *play = &game->chapter.playback;
  ConversationView *talk = &game->talk;
  TextMessage message = talk->message;
  if(play->offset >= message.source.size) return false;
  message.source.data += play->offset;
  message.source.size -= play->offset;
  TextPage page = {0};
  play->duration = print_batched_text(&page,message,talk->inserts,UINT32_MAX,play->fast,
                                      game->messageSpeed);
  play->ready = play->printStart+play->duration+(play->wish == WISH_CALL);
  return play->duration != 0;
}

/* Narration leads into a scene, then the next narration. The fourth
 * scene uses battle text directly instead of field dialogue scripts. */
static bool advance_chapter(FieldGame *game) {
  static const uint8_t scripts[][8] = {
    [1]={71,72,73}, [2]={87}, [3]={74,75}, [5]={140}, [6]={68},
    [7]={77,78,79}, [8]={86}, [9]={89}, [10]={99,100}, [11]={205}, [20]={88},
    [15]={150,197,198,199,200,201,105}, [16]={159,160}, [17]={163,164,165}, [18]={172,173,175,176},
    [25]={102}
  };
  unsigned index = game->chapter.index;
  if(index >= NARRATION_COUNT) return false;
  const Narration *part = &narrations[index];
  unsigned direct = game->chapter.directScene;
  ConversationView *talk = &game->talk;
  if(!direct && !game->chapter.narrating && !game->chapter.line) {
    game->chapter.narrating = true;
    /* The prompt clock continues through the scene change. The
     * narration window opens one blink interval out of phase. */
    if(raditz_narration(part->script)) {
      ChapterPlayback *play = &game->chapter.playback;
      unsigned motion = 175;
      if(index == 1 || index == 3) motion = play->motion+2-9;
      if(index == 2) motion = play->motion+play->sceneClock-9;
      if(index == 4) motion = play->sceneClock+sparring_ticks(3,play->pageAge)+play->motion-10;
      game->tick = 0;
      *play = (ChapterPlayback){.motion=motion,.printStart=9};
    }
    if(voyage_narration(part->script)) {
      game->tick = 0;
      game->chapter.playback = (ChapterPlayback){.motion=game->chapter.playback.motion,.printStart=10};
    }
    if(part->script == 135)
      game->chapter.playback = (ChapterPlayback){.motion=173,.printStart=RECOVERY_NOTICE};
    if(part->script == 122) {
      game->chapter.playback = (ChapterPlayback){.printStart=FLIGHT_OPENING};
      if(!load_chase_tiles(&game->pursuit.tiles)) return false;
    }
    if(part->script == 118)
      game->chapter.playback = (ChapterPlayback){.printStart=PLANET_OPENING,
        .motion=(game->chapter.playback.motion+CHAPTER_BLINK_PERIOD)%(2*CHAPTER_BLINK_PERIOD)};
    *talk = (ConversationView){.cursor.script=part->script};
    if((part->script == 130 || part->script == 132) && !dialogue_insert(&talk->inserts[5], &talk->names[0], 0x8000 | F_GOHAN))
      return false;
    return show_page(game);
  }
  if(game->chapter.narrating && (direct == 21 || part->map == 20)) return enter_capsule(game);
  game->chapter.narrating = false;
  if(!direct && part->mode == RETURN_TO_FIELD) {
    Arrival start;
    FieldBattle *b = &game->battle;
    if(!story_arrival(&start, part->map) ||
       enter_chapter(game, part->map) != (part->map == 5 ? 2 : 1) ||
       !load_portrait(&b->portraits[0], b->party.heroes[0].type)) return false;
    if(part->map == 3) start.facing = FACE_UP;
    b->story = (StoryBattleState){0};
    b->attempts = 0;
    game->chapter.active = game->event.active = false;
    /* $03:EBC9 queues event 78 before handing control to the field.
     * It must read Goku's return flag before the invasion replaces it. */
    if(part->map == 5 && (!load_portrait(&b->portraits[1], F_PICCOLO) ||
                          !start_event(game,78))) return false;
    if(!arrive(game, start, -1)) return false;
    /* Narration and flight include the map load. The cave and Earth
     * start at brightness zero, King Kai's planet at one. */
    game->enteringTrainingCave = part->map == 3;
    if(game->enteringTrainingCave || (part->map == 7 && game->chapter.playback.pageAge+1 == PLANET_FIELD) ||
       (part->map == 5 && game->chapter.playback.pageAge+1 == FLIGHT_FIELD))
      game->returnFrame = MAP_RELOAD_FRAMES+(part->map == 7);
    return true;
  }
  unsigned scene = direct ? direct : part->scene;
  if((!direct && part->mode != PLAY_SCENE) || scene >= sizeof scripts / sizeof scripts[0] ||
     (scene != 4 && scene != 12 && !scripts[scene][0])) return false;
  unsigned line = game->chapter.line++;
  if(scene == 12) return return_to_namek(game);
  /* Direct scene entry uses the field clock at the reference save.
   * A preceding narration fade supplies the live clock instead. */
  if(scene == 4 && line < 4) {
    if(!line && !load_chase_tiles(&game->pursuit.tiles)) return false;
    ChapterPlayback *play = &game->chapter.playback;
    unsigned start = play->fadeStart ? play->motion : 144;
    if(line) start = play->sceneClock+sparring_ticks(line-1,play->pageAge)+play->motion;
    *play = (ChapterPlayback){.sceneClock=start};
    unsigned id = 158+line;
    *talk = (ConversationView){.cursor={.bank=1,.ended=true}};
    DialogueCue cue = {.kind=DIALOGUE_TEXT,.value=id,.text=message_text(1,id)};
    return dialogue_message(&talk->message, &cue, 1, &talk->encoded) && layout_page(game);
  }
  unsigned script = scene == 4 ? 0 : scripts[scene][line];
  if(scene == 18 && script == 173 && (game->flags[0]&1)) script = 174;
  if(scene == 18 && script == 176 && !(game->flags[0]&128)) script = 0;
  if(script) {
    if(scene == 6) {
      game->chapter.playback = (ChapterPlayback){.printStart=ARRIVAL_OPENING};
      if(!load_chase_tiles(&game->pursuit.tiles) ||
         !load_field_map(&game->terrain,0) || !load_earth_art(&game->background) ||
         !load_field_sprites(&game->sprites,(FieldAppearance){.fieldArt=9})) return false;
      memcpy(game->background.colors[4],outdoor_colors[0][2],sizeof game->background.colors[4]);
      memcpy(game->background.colors[4]+12,arrivalSoil,sizeof arrivalSoil);
    }
    if(scene == 1 || scene == 3) {
      unsigned window = scene == 1 ? RADITZ_WINDOW : CLEARING_WINDOW;
      unsigned motion = scene == 1 ? 15 : 1;
      if(game->chapter.playback.fadeStart) motion = game->chapter.playback.motion-1;
      game->chapter.playback = (ChapterPlayback){
        .motion=line ? game->chapter.playback.motion : motion,
        .printStart=(line ? 0 : window)+CLEARING_TEXT_DELAY
      };
    }
    if(scene == 2) game->chapter.playback = (ChapterPlayback){
      .printStart=POD_OPENING,.sceneClock=game->chapter.playback.fadeStart ? game->chapter.playback.motion+1 : POD_CLOCK};
    if(scene == 20) game->chapter.playback = (ChapterPlayback){.printStart=SNAKE_OPENING,.flightX=320};
    if(scene == 18) {
      game->tick = 0;
      if(script == 176 && !load_enemy_art(&game->battle.art[0], F_VEGETA80)) return false;
    } else if(scene == 17 || scene == 25) {
      game->tick = 0;
      if(script == 164) game->chapter.playback = (ChapterPlayback){.motion=1,.printStart=CHAMBER_OPENING};
      if(script == 102) {
        unsigned clock = game->chapter.playback.motion-WAKE_MAP_LOAD;
        game->chapter.playback = (ChapterPlayback){.motion=clock,.printStart=WAKE_TEXT};
        FieldAppearance look = {.playerArt=chapterPlayers[RECOVERY_WAKE].art,.fieldArt=21};
        if(!load_field_sprites(&game->sprites,look)) return false;
        if(!load_field_map(&game->terrain, 55) || !load_room_art(&game->background, 55)) return false;
        for(unsigned i = 0; i < 8; i++) game->background.colors[i][0] = 0x4786;
      } else if(script == 163 || script == 165) {
        /* The opening display clock reads 175, two ticks ahead of the
         * prompt. On the return trip the map transfer stops that clock. */
        bool boarding = script == 163;
        unsigned clock = boarding ? 175-2 : game->chapter.playback.motion-SHIP_MAP_LOAD;
        game->chapter.playback = (ChapterPlayback){
          .motion=clock, .printStart=boarding ? BOARD_TEXT : SHIP_EXTERIOR_TEXT
        };
        unsigned player = boarding ? RECOVERY_BOARD : RECOVERY_EXIT;
        FieldAppearance look = {.playerArt=chapterPlayers[player].art,.fieldArt=outdoor_art[16].field};
        if(!load_field_sprites(&game->sprites,look) ||
           !load_field_map(&game->terrain,map_variant(16,game->flags[19])) ||
           !load_outdoor_art(&game->background, 16)) return false;
      }
    } else if(scene == 15 || scene == 16) {
      if(script == 160) {
        /* The field clock stops during the blank map transfer. Keep the
         * clock phase after two full 8-bit counter cycles. */
        unsigned clock = game->chapter.playback.fadeStart-512;
        game->chapter.playback = (ChapterPlayback){.motion=clock,.printStart=NAMEK_OPENING};
        if(!load_field_map(&game->terrain,16) || !load_outdoor_art(&game->background,16) ||
           !load_field_sprites(&game->sprites,(FieldAppearance){.fieldArt=13}) ||
           !load_player_poses(game->poses,0)) return false;
        animate_map_water(&game->background,16,0);
      }
      if(script == 159) game->chapter.playback = (ChapterPlayback){.printStart=LANDING_TEXT};
      if(script >= 197 && script <= 201)
        game->chapter.playback = (ChapterPlayback){.force=begin_force_camera(script-197)};
      if(script == 105) game->chapter.playback = (ChapterPlayback){.motion=FORCE_CLOCK,.printStart=FORCE_OPENING};
      game->tick = 0;
    } else if(script == 205) {
      if(!load_enemy_art(&game->battle.art[0], F_VEGETA) ||
         !load_enemy_art(&game->battle.art[1], F_ZARBON)) return false;
    } else if(script == 79) {
      game->chapter.playback = (ChapterPlayback){.motion=game->chapter.playback.motion+2,.printStart=11};
      Arrival start;
      if(!story_arrival(&start, 7) || !arrive(game, start, -1)) return false;
    } else if(scene == 9 || scene == 5) {
      game->tick = 0;
      unsigned clock = game->chapter.playback.motion+1;
      game->chapter.playback = (ChapterPlayback){.motion=clock,.printStart=scene == 9 ? 9 : 41};
      if(!select_field_appearance(&game->look, 9, -1, NULL, false) ||
         !load_field_sprites(&game->sprites, game->look)) return false;
    } else if(script == 78) {
      game->tick = 0;
      game->chapter.playback = (ChapterPlayback){.motion=game->chapter.playback.motion,.printStart=11};
    } else if(script == 77) {
      game->chapter.encounterOffset = game->tick-175;
      game->tick = 0;
      game->chapter.playback = (ChapterPlayback){.motion=175,.printStart=107};
      if(!load_field_map(&game->terrain,5) || !load_outdoor_art(&game->background,5)) return false;
      animate_map_water(&game->background,5,0);
      game->look = (FieldAppearance){.fieldArt=9};
      if(!load_field_sprites(&game->sprites, game->look)) return false;
    } else if(!line && scene != 8 && scene != 6 && scene != 10) {
      game->look = (FieldAppearance){.playerArt=scene == 20 ? 0 : 2,
                                     .fieldArt=scene == 20 ? 8 : scene == 2 ? 9 : 5};
      if(!load_field_sprites(&game->sprites, game->look)) return false;
    }
    *talk = (ConversationView){.cursor.script=script};
    if(!show_page(game)) return false;
    if(script == 99) {
      ChapterPlayback *play = &game->chapter.playback;
      *play = (ChapterPlayback){.motion=175,.printStart=12,.fast=UINT32_MAX};
      TextPage page = {0};
      unsigned duration = print_batched_text(&page,talk->message,talk->inserts,UINT32_MAX,play->fast,game->messageSpeed);
      chapter_prompt(play,duration,false,4);
    }
    if(script == 86 || script == 172) {
      ChapterPlayback *play = &game->chapter.playback;
      *play = (ChapterPlayback){.wish=WISH_CALL,.printStart=9,.fast=UINT32_MAX};
      return time_wish_page(game);
    }
    return true;
  }
  if(scene == 18) {
    Arrival start;
    FieldBattle *battle = &game->battle;
    if(!story_arrival(&start, 22) ||
       enter_chapter(game, 22) <= 0) return false;
    battle->piccoloAllyCount = prepare_frieza_arrival(&battle->party, game->flags, battle->piccoloAllies);
    game->chapter.active = game->event.active = false;
    game->chapter.directScene = 0;
    start.position.y += 192;
    start.facing = FACE_UP;
    return arrive(game, start, -1) && start_event(game, 53);
  }
  if(scene == 25) {
    game->chapter.active = game->event.active = false;
    game->look.overridePlayer = true;
    game->look.replacement = PATH_GOKU;
    return arrive(game, (Arrival){24,{1968,864},FACE_DOWN}, -1);
  }
  if(scene == 5) return land_on_namek(game);
  game->chapter.directScene = 0;
  if(scene == 15) {
    game->chapter.active = false;
    game->chapter.line = 0;
    game->field.player.facing = FACE_UP;
    game->pose = 6;
    return start_event(game, 47);
  }
  if(scene == 17) {
    game->field.player.facing = FACE_DOWN;
    game->pose = 4;
    if(!select_field_appearance(&game->look, 16, -1, NULL, false) ||
       !load_field_sprites(&game->sprites, game->look) ||
       !load_player_poses(game->poses, game->look.playerKind) ||
       !refresh_walkers(&game->objects, -1, game->flags) || !enter_battle_region(game)) return false;
  }
  if(scene == 16) {
    unsigned map = game->objects.map;
    if(!load_field_map(&game->terrain,map_variant(map,game->flags[19])) ||
       !load_outdoor_art(&game->background,map) || !load_field_sprites(&game->sprites,game->look) ||
       !load_player_poses(game->poses,game->look.playerKind)) return false;
  }
  if(scene == 10 || scene == 16 || scene == 17) {
    game->chapter.active = false;
    game->chapter.line = 0;
    return true;
  }
  /* The traced return skips narration 8 (map 20) after Shenron. */
  game->chapter.index += scene == 8 ? 2 : 1;
  game->chapter.line = 0;
  return advance_chapter(game);
}

bool start_goku_recovery(FieldGame *game) {
  FieldBattle *battle = &game->battle;
  Encounter *fight = &battle->encounter;
  if(!recover_goku(&battle->party, fight)) return false;
  battle->waitingFrieza = fight->enemies.slots[0];
  battle->party.hand = fight->hand;
  refill_hand(&battle->party.hand, &battle->rules.deck, &battle->rng, game->tick);
  fight->phase = NO_BATTLE;
  battle->frieza.battles = 0;
  game->flags[1] |= 1;
  game->event = (FieldEvent){.active=true};
  game->chapter.active = true;
  game->chapter.index = 23;
  game->chapter.directScene = game->chapter.line = 0;
  game->chapter.narrating = false;
  return advance_chapter(game);
}

bool show_battle_dialogue(FieldGame *game, unsigned script) {
  game->event.intro.active = game->event.intro.enemies = true;
  game->talk = (ConversationView){.cursor.script=script};
  return show_page(game);
}

bool show_fight_intro(FieldGame *game) {
  BattleIntro intro;
  if(!select_battle_intro(&intro, &game->event.cursor, game->battle.party.heroes)) return false;
  if(intro.script == NO_DIALOGUE || !intro.script) return true;
  return show_battle_dialogue(game, intro.script);
}

static bool advance_arrival(FieldGame *game) {
  FieldEvent *event = &game->event;
  if(event->intro.separating) {
    unsigned frame = event->intro.separation.frame;
    StoryCommand pair = {.op=STORY_SEPARATE_PAIR};
    if(frame < 2 && !load_screen_tiles(event->intro.sprites.tiles, pair, frame)) return false;
    tick_screen_separation(&event->intro.separation, &event->cast, event->intro.pair);
    event->intro.separating = !event->intro.separation.done;
  } else {
    /* Applying the same bit mask to each tile plane selects whole
     * columns in the decoded sprite. Work from the intact image. */
    EnemyArt *art = &game->battle.art[0];
    unsigned mask = sprite_fade.masks[event->intro.fadeDirection][event->intro.fadeFrame++];
    for(unsigned tile = 0; tile < art->count; tile++)
      for(unsigned y = 0; y < 8; y++)
        for(unsigned x = 0; x < 8; x++)
          art->pixels[tile][y][x] = mask & (128u >> x) ?
            event->intro.original.pixels[tile][y][x] : 0;
    event->intro.fading = event->intro.fadeFrame < STORY_FADE_FRAMES;
  }
  game->tick++;
  return true;
}

static bool show_dragon_ball(FieldGame *game) {
  FieldEvent *event = &game->event;
  ConversationView *talk = &game->talk;
  *talk = (ConversationView){.cursor.script=event->lines.script,
                             .offer=event->cursor.inserts[0],.held=FACE_NONE};
  talk->inserts[2] = (TextSpan){event->cursor.number,1};
  return show_page(game);
}

/* Dialogue and battle take control until dismissed. Movement, fades and
 * delays advance here while ordinary field input is suspended. */
static bool next_match(FieldGame *game) {
  FieldBattle *battle = &game->battle;
  StoryCursor *story = &game->event.cursor;
  Arrival outside;
  if(!building_return(&outside,game->building) || outside.map >= MAP_COUNT) return false;
  BattleField region = battleFields[outside.map];
  /* Subsequent opponents use the same arena without repeating the walk. */
  story->awaitingBattle = true;
  if(game->training.trainingMatch > 1)
    story->group = training_group(&battle->rules.training,game->building,battle->rng);
  game->talk.visible = false;
  if(!prepare_side_battle(story,region == NAMEK_FIELD || region == NAMEK_INTERIOR) ||
     !start_field_battle(game,story->group)) return false;
  if(game->training.trainingMatch == 1) {
    /* The room has already faded. Start on the first frame of the arena. */
    battle->arrival = (EncounterArrival){.active=true,.tick=ENCOUNTER_SKY,
      .training=true,.leader=battle->party.heroes[0].path};
  }
  return true;
}

static void set_training_message(ConversationView *talk, unsigned line, unsigned value, unsigned start) {
  talk->kiMessage = (VictoryPage){.line=line,.value=value,.speed=2};
  talk->kiStart = start;
  talk->kiFast = UINT32_MAX;
  talk->kiClear = 0;
}

static bool start_field_ki_training(FieldGame *game, unsigned slot) {
  ConversationView *talk = &game->talk;
  if(!begin_ki_training(&game->battle.party,slot) ||
     !start_ki_exercise(&talk->exercise,&game->training)) return false;
  talk->visible = true;
  talk->prompt = TRAIN_EXERCISE;
  talk->kiPage = KI_OVERVIEW;
  talk->kiLoading = false;
  talk->kiAge = 0;
  talk->kiBlink = 1;
  set_training_message(talk,talk->exercise.stage == KI_TOO_LOW ? KI_LOW_LINE : KI_OVERVIEW_LINE,0,32);
  return load_chase_tiles(&game->pursuit.tiles) && load_landing_tiles(&game->battle.landing) &&
         load_cliff_tiles(&game->battle.landing.cliff);
}

/* Ki training and escape reload the building at its normal entrance.
 * The field palette is restored before the mosaic. */
static bool return_from_training(FieldGame *game) {
  Arrival room;
  if(!building_arrival(&room,game->building,FACE_DOWN,false) ||
     !arrive(game,room,game->building)) return false;
  for(unsigned i = 0; i < 8; i++) game->background.colors[i][0] = 0x4786;
  game->returnFromTraining = true;
  game->returnFrame = MAP_RELOAD_FRAMES+1-TRAINING_ROOM_BLACK;
  game->tick = 31; /* The first visible frame begins a new walker cycle. */
  return true;
}

static bool step_field_event(FieldGame *game) {
  /* Scripted camera jumps leave the scrolling window behind. */
  if(!game->aid.active) game->mapCycle = 0;
  FieldEvent *event = &game->event;
  ConversationView *talk = &game->talk;
  FieldBattle *battle = &game->battle;
  if(event->trainingEntryFrame) {
    bool ki = event->cursor.event == 79;
    unsigned hold = ki ? KI_DOOR_HOLD : MATCH_DOOR_HOLD;
    unsigned black = ki ? KI_ENTRY_BLACK : MATCH_ENTRY_BLACK;
    unsigned frame = ++event->trainingEntryFrame;
    if(!ki && frame == MATCH_GROUP_DRAW)
      event->cursor.group = training_group(&battle->rules.training,game->building,battle->rng);
    if(frame < hold+MAP_FADE_FRAMES+black) {
      game->tick++;
      return true;
    }
    event->trainingEntryFrame = 0;
    if(ki) return start_field_ki_training(game,talk->selection);
    /* Event 75 resumes at STORY_SIDE_BATTLE after the fade. */
  }
  if(event->usingMachine) {
    advance_machine(&event->machine,&game->field.player.position,
                    &game->objects.objects[0],battle->party.heroes);
    if(event->machine.sound) game->soundCue = CUE_END_MACHINE;
    if(event->machine.phase == HEALING_DONE) event->usingMachine = false;
    return true;
  }
  if(event->recoveryFrames) {
    event->recoveryFrames--;
    return true;
  }
  if(game->chapter.active) {
    /* After the conversation outside, carry Goku through the ship. */
    if(game->chapter.directScene == 17 && talk->cursor.script == 163) {
      if(!game->tick) {
        FieldAppearance look = {.playerArt=chapterPlayers[RECOVERY_HALL].art,.fieldArt=21};
        if(!load_field_map(&game->terrain,63) || !load_room_art(&game->background,63) ||
           !load_field_sprites(&game->sprites,look)) return false;
        for(unsigned i = 0; i < 8; i++) game->background.colors[i][0] = 0x4786;
      }
      RecoveryTiming timing = recovery_timing();
      if(game->tick == timing.chamber) {
        if(!load_field_map(&game->terrain,55) || !load_room_art(&game->background,55)) return false;
        for(unsigned i = 0; i < 8; i++) game->background.colors[i][0] = 0x4786;
      }
      if(game->tick < timing.dialogue) {
        game->tick++;
        return true;
      }
    }
    return advance_chapter(game);
  }
  if(event->group.active) {
    if(event->cursor.event == 52)
      tick_scatter(&event->group, &event->cast, &game->field.camera.position, game->tick++);
    else if(game->objects.map == 11) tick_fly_in(&event->group, &event->cast, game->tick++);
    else {
      tick_group_descent(&event->group, &event->cast, &event->cursor, true);
      if(event->cursor.ended) {
        /* The five arrivals lead straight into Goku's second voyage. */
        game->chapter.index = 8;
        game->chapter.active = true;
        game->chapter.line = game->chapter.directScene = 0;
        game->chapter.narrating = false;
        return advance_chapter(game);
      }
    }
    return true;
  }
  if(event->lift.ascending) {
    DialogueState view = {0};
    if(!tick_room_ascent(&event->lift, &view)) return true;
    Arrival landing;
    return building_arrival(&landing, view.building, FACE_UP, true) &&
           arrive(game, landing, view.building);
  }
  if(event->flash.active) {
    uint16_t colors[FLASH_COLORS];
    memcpy(colors, game->background.colors, sizeof colors);
    tick_palette_flash(&event->flash, colors);
    memcpy(game->background.colors, colors, sizeof colors);
    return true;
  }
  if(event->walkerEffect.active) {
    tick_walker_effect(&event->walkerEffect, &game->objects, &game->field.player.position, game->tick++);
    return true;
  }
  if(event->lines.count) {
    if(next_story_line(&event->lines, &event->cursor)) return show_dragon_ball(game);
    event->lines = (StoryLines){0};
  }
  if(event->intro.separating || event->intro.fading) return advance_arrival(game);
  if(event->delay) {
    event->delay--;
    game->tick++;
    return true;
  }
  if(event->art.source) {
    StoryArt *art = &event->art;
    if(art->destination >= FIELD_SPRITE_BYTES ||
       !tick_story_art(art, &sprite_fade, game->sprites.tiles+art->destination,
                       FIELD_SPRITE_BYTES-art->destination)) return false;
    if(art->frame == STORY_FADE_FRAMES) {
      art->source = NULL;
      if(event->cursor.event == 58) {
        for(unsigned i = 0; i < WALKER_SLOTS; i++) {
          WorldObject *walker = &game->objects.walkers[i];
          if(walker->id == 48+45 || walker->id == 48+46) walker->occupied = false;
        }
      }
    }
    game->tick++;
    return true;
  }
  if(game->field.animating) {
    tick_story_flight(&game->field, game->tick++ & 1);
    game->pose = game->field.animation.pose;
    return true;
  }
  if(event->passing) {
    tick_diagonal_pass(&event->pass, &event->cast, &event->walk);
    if(event->pass.sound) game->soundCue = event->pass.sound;
    if(event->pass.done) {
      game->field.player.facing = event->walk.motion.facing;
      game->pose = event->walk.pose;
      event->passing = false;
    }
    game->tick++;
    return true;
  }
  if(event->cast.walking) {
    game->tick++;
    return tick_cast(&event->cast, &rev1_story.paths[event->path]);
  }
  if(event->walking) {
    StoryWalk *walk = &event->walk;
    if(event->cursor.event == 63) {
      if(!tick_approach(walk, &event->approach, &game->field.camera, &game->terrain.map,
                        game->tick++, &game->training.travelMode)) return false;
    } else if(!tick_story_walk(walk, &rev1_story.paths[event->path], &game->field.camera,
                        &game->terrain.map, game->tick++))
      return false;
    game->field.player.position = walk->motion.position;
    game->field.player.facing = walk->motion.facing;
    game->pose = walk->pose;
    if(game->field.player.flying && (event->cursor.event == 46 || event->cursor.event == 52 ||
                                     event->cursor.event == 53 || event->cursor.event == 72)) {
      Facing facing = walk->motion.facing;
      game->pose = field_pose(POSE_FLY,facing,(game->tick/8)%2);
    }
    event->walking = !walk->motion.done;
    return true;
  }
  if(event->burst.active) {
    tick_burst(&event->burst, &event->cast, &game->objects, game->tick++,
               game->look.playerKind, event->cursor.variant);
    if(event->burst.sound) game->soundCue = event->burst.sound;
    return true;
  }
  if(event->damage.active) {
    if(tick_field_damage(&event->damage, &event->cursor, &battle->party,
                         &event->partyCount, false)) {
      *talk = (ConversationView){.cursor.script=event->damage.message};
      return dialogue_insert(&talk->inserts[5], &talk->names[0], event->cursor.inserts[0]) &&
             show_page(game);
    }
    if(!event->damage.active && event->damage.gameOver) return begin_game_over(game);
    return true;
  }
  StoryProgram program = story_program(&rev1_story);
  StoryCommand cue;
  FieldLossRule rule;
  unsigned currentEvent = event->cursor.event;
  /* The trainer keeps animating between path commands and during the fade. */
  if(currentEvent == 75 || currentEvent == 79) game->tick++;
  if(!step_story(&event->cursor, &program, game->flags, &cue)) return false;
  switch(cue.op) {
    case STORY_CLEAR_CONTACT:
      game->objects.eventBusy = true;
      return true;
    case STORY_MAP_CHANGE: {
      DialogueState view = {0};
      if(!apply_story_view(&view, cue) ||
         !arrive(game, (Arrival){view.map,view.arrival,FACE_UP}, -1)) return false;
      game->field.camera.position = view.camera;
      return stage_nail_cast(&event->cursor, &event->cast, battle->party.heroes, game->flags);
    }
    case STORY_SET_BUILDING:
      event->object = cue.value;
      return true;
    case STORY_SCENE_ART:
      event->nextScene = cue.value;
      return true;
    case STORY_STAGE_PAIR:
      event->cast = (StoryCast){.sharedPalette=event->cast.sharedPalette};
      return apply_story_view(&game->training, cue) && apply_cast_command(&event->cast, cue);
    case STORY_FIELD_STAGE:
      return true;
    case STORY_SOLO_BATTLE:
      event->soloBattle = cue;
      event->rounds = 1;
      return prepare_solo_battle(&battle->party, battle_rules(&battle->rules), &event->partyCount) &&
             start_field_battle(game, cue.value);
    case STORY_REMOVE_DRAGON_BALLS: {
      DialogueState state = {.inventory=&game->inventory,.battleRound=event->rounds};
      return apply_story_condition(&state, cue, game->flags);
    }
    case STORY_SHAKE_AND_SCATTER:
      begin_scatter(&event->group, game->field.camera.position);
      return true;
    case STORY_FLY_IN:
      return begin_fly_in(&event->group, &event->cast, &game->inventory, cue);
    case STORY_LOCKED_ARRIVAL: {
      DialogueState view = {0};
      if(!lock_story_arrival(&view, &event->cursor, &game->look, cue) ||
         !arrive(game, (Arrival){view.map,view.arrival,FACE_DOWN}, -1)) return false;
      game->field.camera.position = view.camera;
      return true;
    }
    case STORY_DESCEND_GROUP:
      begin_group_descent(&event->group, &event->cast);
      return true;
    case STORY_CLEAR_OBJECT:
      if(!apply_story_actor(&game->objects, cue, NULL)) return false;
      /* Restore the ordinary village sprites for the flight to Bulma. */
      return select_field_appearance(&game->look, game->objects.map, -1, NULL, false) &&
             load_field_sprites(&game->sprites, game->look);
    case STORY_EXIT_BUILDING: case STORY_ENTER_BUILDING: {
      /* Event 44 finishes the outdoor interaction and enters the house.
       * Event 43 brings the party back down from the upper floor. */
      Arrival room;
      if(!building_arrival(&room, cue.value, cue.op == STORY_EXIT_BUILDING ? FACE_UP : FACE_DOWN, true))
        return false;
      event->active = !event->cursor.ended;
      return arrive(game, room, cue.value);
    }
    case STORY_ROOM_FORK: {
      DialogueState view = {.building=game->building};
      if(!choose_story_room(&view,&event->cursor,&game->field.player.position,game->flags,cue))
        return false;
      if(!event->cursor.ended) return true;
      event->active = false;
      Arrival room;
      return building_arrival(&room,view.building,FACE_UP,true) && arrive(game,room,view.building);
    }
    case STORY_ASCEND_TO_ROOM: {
      DialogueState view = {0};
      return begin_room_ascent(&event->lift, &view, &game->field.player, cue);
    }
    case STORY_FLASH_PALETTE: {
      uint16_t colors[FLASH_COLORS];
      memcpy(colors, game->background.colors, sizeof colors);
      begin_palette_flash(&event->flash, colors);
      return true;
    }
    case STORY_ACTOR_FRAME: return apply_story_actor(&game->objects, cue, NULL);
    case STORY_SELECT_KIND: case STORY_HIDE_OBJECT_ON_RETURN:
      return true;
    case STORY_BATTLE_ANIMATION:
      if(!prepare_scripted_battle(&event->battleScene,cue.value,false,
                                  battle->party.heroes,NULL,0)) return false;
      if(cue.value == VEGETA_WARNING || cue.value == NAIL_PURSUIT) {
        if(!load_chase_tiles(&game->pursuit.tiles) || !load_landing_tiles(&battle->landing))
          return false;
        event->battleSceneFrame = 1;
      }
      return true;
    case STORY_GUEST_LINE:
      if(!begin_story_lines(&event->lines, cue, &event->cursor, &event->cast)) return false;
      *talk = (ConversationView){.cursor.script=cue.value};
      return show_page(game);
    case STORY_COUNT_LINES:
      return begin_story_lines(&event->lines, cue, &event->cursor, &event->cast) && show_dragon_ball(game);
    case STORY_CLEAR_WALKERS:
      return apply_story_actor(&game->objects, cue, NULL);
    case STORY_FLICKER_WALKER: case STORY_RAISE_WALKER:
      return begin_walker_effect(&event->walkerEffect, cue.op, &event->cast, game->field.player.position);
    case STORY_CHECK_MEMBER:
      return apply_story_condition(&(DialogueState){.heroes=battle->party.heroes}, cue, game->flags);
    case STORY_MOVE_ACTOR:
      if(cue.detail >= REV1_PATHS) return false;
      event->path = cue.detail;
      return apply_cast_command(&event->cast, cue);
    case STORY_PREPARE_TRANSITION: event->nextScene = cue.value; return true;
    case STORY_SET_MAP: event->nextMap = cue.value; return true;
    case STORY_PLACE_ACTOR:
    case STORY_CLEAR_SCENE_ACTOR: case STORY_SHARED_PALETTE: return apply_cast_command(&event->cast, cue);
    case STORY_DIAGONAL_PASS: event->passing = true; return true;
    case STORY_REFRESH_FIELD_CAST: case STORY_REFRESH_ROOM_CAST:
      return refresh_walkers(&game->objects, game->building, game->flags) &&
             load_field_palettes(game->sprites.palettes, game->look);
    case STORY_CHECK_CARD: case STORY_TRADE_PAIR:
      return apply_story_condition(&(DialogueState){.inventory=&game->inventory}, cue, game->flags);
    case STORY_FREEZE_CAST: case STORY_RESUME_WALKERS: case STORY_CLEAR_FROZEN_CAST:
      return apply_story_actor(&game->objects, cue, NULL) && apply_cast_command(&event->cast, cue);
    case STORY_FACE:
      game->field.player.facing = cue.value;
      return true;
    case STORY_CHECK_SURVIVORS:
      check_story_survivors(&battle->encounter.enemies, game->flags);
      return refresh_walkers(&game->objects, -1, game->flags);
    case STORY_SAVE_WALKERS:
      return save_story_walkers(&event->cursor, &game->objects);
    case STORY_RETURN_TO_MAP: {
      Arrival landing;
      WorldPoint camera;
      if(!flight_destination(game,&landing,&camera) || !load_destination(game,landing,-1))
        return false;
      game->field.camera.position = camera;
      game->field.player.flying = true;
      game->pose = 13;
      return true;
    }
    case STORY_HIDE_SCREEN_ACTOR: return apply_cast_command(&event->cast,cue);
    case STORY_SOUND:
      if(cue.value == CUE_MACHINE && event->cursor.event == 27) game->soundCue = CUE_MACHINE;
      if(cue.value == CUE_SWITCH && event->cursor.event >= 33 && event->cursor.event <= 39)
        game->soundCue = CUE_SWITCH;
      return true;
    case STORY_HEALING_SCENE:
      event->machine = (HealingScene){0};
      event->usingMachine = true;
      return true;
    case STORY_SIDE_BATTLE:
      return next_match(game);
    case STORY_FIXED_BATTLE:
      if(currentEvent != 75) return true;
      /* fall through */
    case STORY_KI_EXERCISE:
      /* Hide the player at the door, then fade the room. */
      event->trainingEntryFrame = 1;
      return true;
    case STORY_END_SIDE_EVENT:
      if(currentEvent == 75 || currentEvent == 79) {
        game->training.travelMode = 0;
        game->training.trainingAccess = 0;
      }
      event->active = false;
      return currentEvent != 79 || return_from_training(game);
    case STORY_SET_RETURN_VIEW:
      return apply_story_view(&game->training, cue);
    case STORY_CENTER_RETURN_VIEW:
      center_return_view(&game->training, game->field.player.position);
      game->field.camera.position = game->training.camera;
      return true;
    case STORY_FLANK_PLAYER: case STORY_FACE_PLAYER: {
      const PlayerMotion *player = &game->field.player;
      InteractionQuery query = {.position=player->position,.facing=player->facing,.map=game->objects.map};
      return apply_story_actor(&game->objects, cue, &query);
    }
    case STORY_DISMISS_WALKERS: case STORY_REMOVE_KIND: case STORY_REPLACE_KIND: case STORY_REMOVE_ACTOR:
    case STORY_SHOW_WALKER: case STORY_HIDE_WALKER:
      return apply_story_actor(&game->objects, cue, NULL);
    case STORY_KEEP_WINDOW:
      /* The next instruction supplies the text in the same window. */
      return true;
    case STORY_DELAY: event->delay = cue.value + game->aid.active; return true;
    case STORY_ACTOR_ART:
      return load_story_art(&event->art, cue, event->tiles, sizeof event->tiles);
    case STORY_TAKE_OFF: case STORY_LAND:
      game->field.animation.pose = game->pose;
      return begin_story_flight(&game->field, cue);
    case STORY_PLAYER_POSE: game->pose = cue.value; return true;
    case STORY_ABOVE_PLAYER:
      return place_above_player(&event->cast, cue, game->field.player.position);
    case STORY_WALK_TO_POINT:
      event->approach = approach_path(game->field.player.position, cue.position);
      event->walk = (StoryWalk){.motion={.position=game->field.player.position,
        .facing=game->field.player.facing},.pose=game->pose};
      game->field.player.flying = false;
      event->walking = true;
      return true;
    case STORY_WALK_WITH_SCROLL: case STORY_WALK:
      if(cue.value >= REV1_PATHS) return false;
      event->walk = (StoryWalk){.motion={.position=game->field.player.position,
        .facing=game->field.player.facing},.pose=game->pose,
        .follow=cue.op == STORY_WALK_WITH_SCROLL};
      event->path = cue.value;
      event->walking = true;
      return true;
    case STORY_CLEAR_PORTRAIT:
      talk->page.portrait = false;
      return true;
    case STORY_RESET_RESULT:
      /* A fresh battle creates its own result in begin_encounter. */
      return true;
    case STORY_SOLO_LEADER: case STORY_RETURN_LEADER:
    case STORY_SELECT_OPPONENT: case STORY_SAVE_OPPONENT:
      return apply_story_battle_state(&battle->story, &battle->party, cue, &event->partyCount,
                                      &battle->encounter.enemies.slots[0]);
    case STORY_SWAP_ROSTER: {
      WorldPoint position = game->field.player.position;
      event->roster.incoming[0] = battle->party.saved[PATH_GOKU];
      event->roster.incomingCount = 1;
      return swap_story_roster(&event->roster, &battle->party, &event->partyCount,
                               game->flags[0]&32 ? battle->story.basePowers : NULL,
                               position, game->field.camera.position) &&
             load_portrait(&battle->portraits[0], battle->party.heroes[0].type);
    }
    case STORY_ADD_GUEST:
      return place_story_guest(&event->cast, game->field.player.facing) &&
             apply_story_party(&battle->party, battle_rules(&battle->rules), cue, &event->partyCount);
    case STORY_TRAIN_RESERVES:
      return train_story_reserves(&battle->story, &battle->party, battle_rules(&battle->rules));
    case STORY_LEAD_WITH_PICCOLO: case STORY_GATHER_ALLIES:
    case STORY_RESTORE_POWER:
      return apply_story_battle_state(&battle->story, &battle->party, cue, &event->partyCount, NULL);
    case STORY_REGROUP_PICCOLO:
      return regroup_piccolo(&battle->party, battle_rules(&battle->rules), &event->partyCount,
                             battle->piccoloAllies, battle->piccoloAllyCount, rev1_story.piccoloPowers) &&
             apply_appearance(&game->look, cue);
    case STORY_RESET_FORM:
    case STORY_FUSE_PICCOLO: case STORY_REMOVE_HERO: case STORY_TRAIN_PARTY:
    case STORY_SAVE_ORDER: case STORY_SNAPSHOT_PARTY: case STORY_RESTORE_HERO: case STORY_RECRUIT_PAIR:
    case STORY_SELECT_FIGHTERS: case STORY_RECALL_PARTY:
    case STORY_RECRUIT: case STORY_MOVE_GUEST_BACK:
    case STORY_REVIVE_LEADER: case STORY_TRAIN_HERO:
      return apply_story_party(&battle->party, battle_rules(&battle->rules), cue, &event->partyCount);
    case STORY_INCREMENT_ATTEMPTS:
      battle->attempts = event->cursor.attempts;
      return true;
    case STORY_SET_NUMBER_DIGIT:
    case STORY_ESCAPE_RULE: case STORY_OPENING_RULE: case STORY_SET_INSERT_BYTE:
    case STORY_HERO_PATH: case STORY_LEVEL_GAIN: case STORY_IF_FLAG: case STORY_JUMP:
      return true;
    case STORY_CHECK_TRAINING_HP:
      check_training_hp(battle->party.heroes, game->flags);
      return true;
    case STORY_TIMED_TRAINING:
      if(!prepare_timed_training(&event->gravity, &event->cursor, &game->training,
                                 game->look.playerKind, cue)) return false;
      if(event->cursor.event == 67) {
        if(!load_battle_scene(&battle->backdrop,KAI_GROUND,7) ||
           !load_enemy_art(&battle->art[0],F_GOKU)) return false;
        game->pose = field_pose(POSE_WALK,game->field.player.facing,1);
        event->lesson.waitPhase = 0;
        event->lesson.tick = 1;
        event->lesson.first = LESSON_TEXT;
        event->lesson.fast = UINT32_MAX;
      }
      *talk = (ConversationView){.cursor.script=301};
      talk->inserts[2] = (TextSpan){event->cursor.number,event->gravity.roundLimit >= 10 ? 2 : 1};
      return dialogue_insert(&talk->inserts[5], &talk->names[0], event->cursor.inserts[0]) &&
             show_page(game);
    case STORY_RESET_GRAVITY:
      game->training.gravity = 0;
      return true;
    case STORY_GRAVITY_REMAINING: case STORY_GRAVITY_GOAL: case STORY_LEAVE_ROOM:
      return true;
    case STORY_GRAVITY_REWARD:
      return award_gravity_training(&event->cursor, &game->gravityLog, rev1_story.gravityRewards,
                                    &battle->party.heroes[0], battle->rules.growth);
    case STORY_GRAVITY_WIN:
      return record_gravity_win(&game->gravityLog, &event->cursor, game->flags);
    case STORY_RECORD_MAP:
      game->training.map = game->objects.map;
      return apply_story_condition(&game->training, cue, game->flags);
    case STORY_SET_REWARD:
      event->amount = cue.value;
      return true;
    case STORY_COUNT_WIN:
      return apply_story_condition(&game->training, cue, game->flags);
    case STORY_RESET_BATTLE_COUNT:
      battle->frieza.battles = 0;
      return true;
    case STORY_RESET_ZONE:
      game->field.clock.pressure = 0;
      return true;
    case STORY_RESET_BATTLE_MODE:
    case STORY_RESET_SESSIONS: case STORY_RESET_TRAINING:
      return apply_story_view(&game->training, cue);
    case STORY_TRAINING_BATTLE:
    case STORY_BATTLE:
      if(event->cursor.event == 17) {
        /* Repack the walkers after the four recruit flags have been set.
         * Vegeta and Nappa occupy slots zero and one in the next scene. */
        if(event->cursor.battleStage == 1 &&
           !refresh_walkers(&game->objects, -1, game->flags)) return false;
        event->intro.active = event->intro.enemies = false;
        event->cast = (StoryCast){.sharedPalette=event->cast.sharedPalette};
      }
      if((event->cursor.event == 54 || event->cursor.event == 61) &&
         !save_party_power(battle->story.basePowers, battle->party.heroes)) return false;
      if(event->cursor.event == 63 && event->cursor.group == 85)
        event->cursor.battleStage = 1;
      if((event->cursor.event == 62 || event->cursor.event == 63) &&
         !refresh_walkers(&game->objects, -1, game->flags)) return false;
      if(!start_field_battle(game, event->cursor.group)) return false;
      switch(event->cursor.event) {
        case 1: case 17: case 23: case 54: case 62: case 63: case 73: return show_fight_intro(game);
        default: return true;
      }
    case STORY_HIDE_ENEMIES:
      event->intro.active = event->intro.enemies = false;
      event->cast = (StoryCast){.sharedPalette=event->cast.sharedPalette};
      return true;
    case STORY_INTERLUDE:
      event->delay = 8;
      return true;
    /* The field camera stays parked during the separate battle view. */
    case STORY_SAVE_VIEW: case STORY_RESTORE_VIEW: case STORY_LOCK_CAMERA:
    case STORY_CHECK_PROGRESS: case STORY_SET_FLAGS: case STORY_BATTLE_STAGE:
    case STORY_DIALOGUE_FRAME: case STORY_RESET_INTERLUDE_PART: case STORY_RESET_TEXT_TIMER:
    case STORY_RESET_FLIGHT_PHASE: case STORY_MUSIC: case STORY_NOOP:
    case STORY_SET_GROUP: case STORY_BATTLE_VARIANT: case STORY_INTRO_VARIANT:
      return true;
    case STORY_CALL: case STORY_RETURN: case STORY_RESTORE_BEFORE_BATTLE:
    case STORY_SKIP_INTRO:
      return true;
    case STORY_REINFORCEMENTS: {
      FieldParty *party = &battle->party;
      event->intro.active = false;
      battle->resolved = battle->canUndo = battle->rejected = battle->failedEscape = false;
      return prepare_reinforcements(&battle->story, party, &event->partyCount,
                                    party->previousOrder, party->previousCount) &&
             apply_appearance(&game->look, cue) &&
             begin_reinforced_encounter(&battle->encounter, battle_rules(&battle->rules), party,
                                        &event->cursor, &battle->waitingFrieza, &battle->rng) &&
             load_enemy_art(&battle->art[0], F_FRIEZA4);
    }
    case STORY_LOAD_BACKDROP:
      if(event->cursor.event == 46) {
        /* The backdrop command starts the fight after Vegeta joins.
         * Victory resumes at the dialogue directly following it. */
        event->cursor.awaitingBattle = true;
        event->cursor.victory = event->cursor.next;
        return start_field_battle(game, event->cursor.group) && show_fight_intro(game);
      }
      if(event->cursor.group != 107) return false;
      event->intro.active = true;
      return load_enemy_art(&battle->art[0], F_GOKU);
    case STORY_SHOW_SCREEN_ACTOR:
      return show_screen_actor(&event->cast, &game->actors, cue) &&
             load_screen_tiles(event->intro.sprites.tiles, cue, 0);
    case STORY_REPLACE_SCREEN_LEADER:
      return replace_screen_leader(&event->cast, &game->actors, cue) &&
             load_screen_tiles(event->intro.sprites.tiles, cue, 0);
    case STORY_TRANSITION:
      if(event->cursor.event == 60) return cue.value == 16;
      if(event->cursor.event == 55) {
        if(cue.value == 16) {
          event->cast.backgroundShade = 0;
          return refresh_walkers(&game->objects, -1, game->flags);
        }
        if(cue.value != 8 || event->nextScene != 26) return false;
        /* The field still shows Piccolo while Gohan commands the battle. */
        if(!arrive(game, (Arrival){22,game->training.arrival,FACE_UP}, -1)) return false;
        *talk = (ConversationView){.cursor.script=256};
        return show_page(game);
      }
      if(event->cursor.event == 58) {
        Arrival start;
        if(cue.value != 6 || event->nextMap != 24 || !story_arrival(&start, 24) ||
           enter_chapter(game, 24) <= 0) return false;
        game->look.overridePlayer = false;
        battle->frieza = (FriezaPursuit){0};
        return arrive(game, start, -1) && start_event(game, 59);
      }
      if(event->cursor.event == 52) {
        if(cue.value == 4) {
          game->field.camera.position = (WorldPoint){512,1024};
          game->field.player.position = (WorldPoint){640,1144};
          return true;
        }
        event->cast = (StoryCast){.sharedPalette=event->cast.sharedPalette};
        if(event->nextScene == 25) {
          Arrival room;
          if(!building_arrival(&room, event->object, FACE_UP, true) ||
             !arrive(game, room, event->object)) return false;
          *talk = (ConversationView){.cursor.script=245};
        } else {
          if(event->nextScene != 24 ||
             !arrive(game, (Arrival){event->nextMap,{1920,888},FACE_UP}, -1) ||
             !stage_story_field(&event->cursor, &game->field, &game->objects, &event->cast)) return false;
          *talk = (ConversationView){.cursor.script=136};
        }
        return show_page(game);
      }
      if(event->cursor.event == 51) {
        event->intro.active = event->intro.enemies = false;
        game->objects.walkers[0].kind = 7;
        return load_story_art(&event->art, (StoryCommand){.op=STORY_ACTOR_ART,.value=7,.detail=FADE_IN},
                              event->tiles, sizeof event->tiles);
      }
      if(event->cursor.event == 46) {
        /* Flag 31 was cleared on approach. Bulma now waits by the ship. */
        return cue.value == 4 && refresh_walkers(&game->objects, -1, game->flags);
      }
      if(event->cursor.event == 32) {
        /* Opening the passage changes the terrain beneath the scene.
         * Retain the player, camera, actors and the original exit list. */
        return load_field_map(&game->terrain, map_variant(game->objects.map, game->flags[19]));
      }
      if(event->cursor.event == 69) {
        Arrival start;
        unsigned map = event->nextMap;
        if(cue.value != 6 || (map != 1 && map != 16)) return false;
        event->active = false;
        int count = enter_chapter(game, map);
        if(count <= 0 || !load_portrait(&battle->portraits[0], battle->party.heroes[0].type) ||
           !story_arrival(&start, map)) return false;
        if(map == 16)
          prepare_ginyu_force(game->flags, battle->party.saved[PATH_GOKU].level, &game->inventory);
        if(!arrive(game, start, -1)) return false;
        if(map == 1) return true;
        event->active = game->chapter.active = true;
        game->chapter.index = 20;
        game->chapter.narrating = false;
        game->chapter.line = game->chapter.directScene = 0;
        return advance_chapter(game);
      }
      if(event->cursor.event == 26) {
        if(cue.value == 16) return true;
        if(cue.value != 7 || event->nextScene != 21 || event->nextMap != 20) return false;
        return start_capsule_launch(game);
      }
      if(event->cursor.event == 10 || event->cursor.event == 17) {
        if(event->cursor.event == 10) game->returnFrame = MAP_RELOAD_FRAMES-RETURN_MAP_BLACK;
        event->cast = (StoryCast){.sharedPalette=event->cast.sharedPalette};
        event->intro.active = false;
        return load_field_sprites(&game->sprites, game->look) &&
               load_player_poses(game->poses, game->look.playerKind);
      }
      if(cue.value != 2 || event->cursor.event != 2) return false;
      event->intro.active = true;
      return start_field_battle(game, event->cursor.group);
    case STORY_SEPARATE_PAIR:
      event->intro.separating = true;
      return load_opening_pair(event->intro.pair, &game->actors);
    case STORY_ENEMY_ART:
      /* Keep the new drawing hidden until its first masked transfer. */
      if(!load_enemy_art(&battle->art[0], cue.value)) return false;
      event->intro.enemies = false;
      event->intro.revealType = cue.value;
      return true;
    case STORY_SCREEN_EFFECT:
      if(cue.detail > FADE_IN) return false;
      event->intro.fadeFrame = 0;
      event->intro.fadeDirection = cue.detail;
      event->intro.fading = event->intro.enemies = true;
      event->intro.original = battle->art[0];
      return advance_arrival(game);
    case STORY_SHOW_ENEMIES:
      event->intro.enemies = true;
      return true;
    case STORY_REJOIN_OPENING: {
      DialogueState view = {0};
      if(!apply_story_view(&view, cue)) return false;
      game->field.camera.position = view.camera;
      game->field.player.position = view.arrival;
      game->field.player.facing = cue.detail;
      game->pose = 6;
      event->cursor.awaitingBattle = true;
      event->cursor.victory = event->cursor.next;
      return show_fight_intro(game);
    }
    case STORY_SAVE_FIELD_ART: case STORY_PLAYER_ART: case STORY_OVERRIDE_PLAYER: case STORY_PLAYER_KIND:
      return apply_appearance(&game->look, cue);
    case STORY_FIELD_ART:
      return apply_appearance(&game->look, cue) && load_field_sprites(&game->sprites, game->look);
    case STORY_CAPTURE_VIEW:
      capture_story_view(&game->training, &game->field);
      return true;
    case STORY_CHASE: {
      ChaseTiles *tiles = &game->pursuit.tiles;
      if(!load_chase_tiles(tiles)) return false;
      encode_sprite_tiles(game->sprites.tiles, tiles->flyers, 31);
      encode_sprite_tiles(game->sprites.tiles+256*32, tiles->blasts, 92);
      for(unsigned i = 0; i < 2; i++)
        memcpy(game->sprites.palettes[i].colors, flyerColors+16*i, 16*sizeof(uint16_t));
      game->sprites.palettes[5].colors[1] = 0x7fff;
      game->sprites.palettes[5].colors[2] = 0x1fff;
      game->sprites.palettes[5].colors[3] = 0x1f3f;
      for(unsigned i = 4; i < 16; i++) game->sprites.palettes[5].colors[i] = 0x7fff;
      game->pursuit.active = true;
      game->pursuit.frame.count = 0;
      begin_chase(&game->pursuit.race);
      return true;
    }
    case STORY_EFFECT:
      switch(cue.value) {
        case 1: game->chapter.index = 0; break;
        case 20: game->chapter.index = 5; break;
        case 10: case 16: case 17: case 18: game->chapter.directScene = cue.value; break;
        case 8: game->chapter.index = 7; break;
        case 11: game->chapter.index = 17; break;
        case 7:
          /* Vegeta's retreat precedes narration 124 without a title page. */
          game->chapter.directScene = 7;
          game->chapter.index = 11;
          break;
        default: return false;
      }
      game->chapter.active = true;
      game->chapter.line = 0;
      game->chapter.narrating = false;
      return advance_chapter(game);
    case STORY_TRAVEL_MODE:
      if(event->cursor.event == 75 || event->cursor.event == 79)
        return apply_story_view(&game->training,cue);
      if(cue.value == 193) {
        game->field.player.flying = true;
        game->field.player.stopped = false;
        return true;
      }
      return cue.value == 16 || cue.value == 0; /* Ground battle transition. */
    case STORY_SELECT_FLAGS: case STORY_MERGE_FLAGS:
    case STORY_SET_FLAG: case STORY_CLEAR_FLAG: case STORY_INSERT:
      return true; /* Applied by step_story. */
    case STORY_FIELD_BURST: case STORY_OBJECT_BURST: case STORY_TRAINING_BURST:
      return begin_burst(&event->burst, cue.op, &event->cast, &game->objects, event->object);
    case STORY_OFFER_CARD:
      /* The offer is drawn above the question in the same tile map. */
      talk->visible = true;
      talk->prompt = RESCUE_CARD;
      talk->held = FACE_NONE;
      talk->rescue = (CardOffer){0};
      talk->page.tiles[25][20] = 0x2927;
      if(game->aid.active) {
        game->aid.grid = true;
        game->aid.clock = 7 - game->menuPortraits[6].active;
      }
      return draw_card_offer(&talk->page, game->cardNames.names, &game->inventory, 0) &&
             (game->aid.active || tick_card_offer(&talk->rescue, &game->inventory, 0, 0, &talk->page, game->cardNames.names));
    case STORY_DIALOGUE:
      if(event->cursor.event == 10 && cue.value >= 143 && cue.value <= 145) {
        ChapterPlayback *play = &game->chapter.playback;
        /* The new clock starts with the zoom and pauses while the
         * battlefield loads. The first line follows the standing pose. */
        if(cue.value == 143)
          *play = (ChapterPlayback){.motion=FOLLOW_UP_FRAMES+RETURN_STANCE+2};
        play->pageAge = 0;
        play->printStart = cue.value == 143 ? 12 : cue.value == 144 ? 23 : 28;
      }
      if(namek_arrival(game)) {
        ChapterPlayback *play = &game->chapter.playback;
        unsigned first = cue.value == 94 ? RADAR_TEXT :
                         event->pass.done ? NAMEK_AFTER_PASS : NAMEK_FIRST_LINE;
        *play = (ChapterPlayback){.motion=play->motion,.printStart=first,.fast=UINT32_MAX};
      }
      if(event->cursor.event == 78 && cue.value == 344) {
        /* The water and prompt clocks started with the field fade. */
        game->chapter.playback = (ChapterPlayback){.motion=MAP_RETURN_FRAMES-MAP_RELOAD_FRAMES+1,
                                                  .printStart=WARNING_OPENING};
      }
      if(event->cursor.event == 10 && cue.value == 142) {
        game->chapter.playback.pageAge = 0;
        game->chapter.playback.printStart = WARNING_OPENING;
      }
      if(game->aid.active) {
        game->aid.age = 0;
        game->aid.firstGlyph = cue.value == AID_ACCEPTED ? 11 : 8;
        game->aid.fast = UINT32_MAX;
        game->aid.ready = false;
      }
      *talk = (ConversationView){.cursor.script=cue.value,.offer=event->cursor.inserts[0],.held=FACE_NONE};
      if(event->cursor.event == 52 && (cue.value == 250 || cue.value == 311 || cue.value == 313)) {
        unsigned name = talk->offer ? talk->offer : (0x8000 | F_FRIEZA1);
        if(!dialogue_insert(&talk->inserts[5], &talk->names[0], name)) return false;
      } else if(event->cursor.event == 50 && cue.value == 240) {
        unsigned partner = game->flags[3]&16 ? F_JEICE : F_BURTER;
        if(!dialogue_insert(&talk->inserts[5], &talk->names[0], 0x8000 | partner)) return false;
      } else if(event->cursor.event == 50 && cue.value == 94) {
        game->flags[1] |= 16;
        talk->offer = 0x4000 | CARD_ONE_STAR;
        talk->inserts[5] = game->cardNames.names[CARD_ONE_STAR];
      } else if(event->cursor.event == 60 && talk->offer) {
        if(!dialogue_insert(&talk->inserts[5], &talk->names[0], talk->offer)) return false;
      } else if(event->cursor.event == 30) {
        talk->reward = event->amount;
        if(!dialogue_insert(&talk->inserts[5], &talk->names[0], talk->offer)) return false;
      } else if(event->cursor.event == 28 || event->cursor.event == 45 || event->cursor.event == 81) {
        for(unsigned i = 0; i < 2; i++) {
          /* The shared farewell line has two names even when only Nail leaves. */
          unsigned token = event->cursor.inserts[i];
          if(!token) talk->inserts[5-i] = (TextSpan){talk->names[i].glyphs,0};
          else if(!dialogue_insert(&talk->inserts[5-i], &talk->names[i], token)) return false;
        }
      } else if(event->cursor.event == 67 || event->cursor.event == 76) {
        unsigned name = event->cursor.event == 76 ? F_PICCOLO : F_GOKU;
        if(!dialogue_insert(&talk->inserts[5], &talk->names[0], 0x8000 | name)) return false;
      } else if(talk->offer && (talk->offer & 255) < SUPPORT_TYPES)
        talk->inserts[5] = game->cardNames.names[talk->offer & 255];
      if(cue.value == 341) talk->inserts[2] = (TextSpan){event->cursor.number,2};
      if(event->cursor.event == 21)
        talk->inserts[2] = (TextSpan){event->cursor.number,1};
      if(event->amount)
        talk->inserts[2] = (TextSpan){talk->digits,training_digits(talk->digits, event->amount)};
      return show_page(game);
    case STORY_FIELD_DAMAGE:
      return field_loss_rule(&rule, game->objects.map, game->building, 0) &&
        begin_field_damage(&event->damage, &battle->party, event->amount, cue, rule,
                           NULL, &battle->encounter.enemies, &battle->rules.catalog, 0);
    case STORY_CHANGE_EVENT: case STORY_CLEAR_WINDOW: return true;
    case STORY_END:
      if(invasion_event(game) || namek_arrival(game)) {
        /* Resume the water phase from the fade or the last dialogue upload. */
        unsigned phase = event->cursor.event == 10 ? MAP_RETURN_FRAMES-MAP_RELOAD_FRAMES
                                                   : game->chapter.playback.motion-1;
        if(namek_arrival(game)) {
          /* Movement is presented two frames after its input sample. */
          game->tick = (uint8_t)(game->chapter.encounterOffset+phase);
        }
        game->mapCycle = 1+phase%32;
        animate_map_water(&game->background,game->objects.map,game->mapCycle-1);
        fill_terrain_window(&game->mapWindow,&game->terrain.map,game->field.camera.position);
      }
      event->active = false;
      if(event->cursor.event == 64 || event->cursor.event == 63) {
        game->flags[1] &= 0xfe;
        game->endingCast = select_ending_cast(battle->party.heroes);
        game->ending = true;
        game->endingTick = 0;
        return true;
      }
      if(event->cursor.event == 55 && event->nextScene == 26) return start_event(game, 58);
      if(event->cursor.event == 54) {
        /* Before the second form, control switches to Piccolo on eastern Namek. */
        if(!start_event(game, 56) ||
           !arrive(game, (Arrival){22,{2240,1256},FACE_DOWN}, -1)) return false;
        game->look.playerArt = game->look.playerKind = PATH_PICCOLO;
        *talk = (ConversationView){.cursor.script=134};
        return load_field_sprites(&game->sprites, game->look) &&
               load_player_poses(game->poses, game->look.playerKind) && show_page(game);
      }
      if(event->cursor.event == 41 || event->cursor.event == 47)
        return refresh_walkers(&game->objects, -1, game->flags);
      return game->building < 0 || refresh_walkers(&game->objects, game->building, game->flags);
    default: return false;
  }
}

typedef enum { INTERACT_NEARBY, TALK_ONLY, SEARCH_ONLY } FieldAction;

static bool talk_nearby(FieldGame *game, FieldAction action) {
  PlayerMotion *p = &game->field.player;
  InteractionQuery query = {.position=p->position,.facing=p->facing,.map=game->objects.map};
  if(action != TALK_ONLY && game->building < 0 && find_search_object(&query, game->objects.objects) != WORLD_SLOTS) {
    DialogueState state = {.inventory=&game->inventory, .flags=game->flags,
                           .balance=game->balance, .map=game->objects.map};
    unsigned script = search_scenery(&state, &game->book, &query, game->objects.objects,
                                     game->battle.rng.first & 255);
    if(script == NO_DIALOGUE) return true;
    ConversationView *talk = &game->talk;
    *talk = (ConversationView){.cursor.script=script, .offer=state.offer, .reward=state.reward,
                               .searched=state.searched, .held=FACE_NONE,
                               .quantity=state.quantity, .acceptanceFlag=state.acceptanceFlag,
                               .selectedCard=state.selectedCard};
    if(state.offer && (state.offer & 255) < SUPPORT_TYPES)
      talk->inserts[5] = game->cardNames.names[state.offer & 255];
    if(state.quantity)
      talk->inserts[2] = (TextSpan){talk->digits,training_digits(talk->digits, state.quantity)};
    /* The field menu keeps the portraits and shaded map until the
     * search message closes. Direct interaction skips the transition. */
    if(action == SEARCH_ONLY && game->fieldMenu && state.searched &&
       ((script == 56 && state.searched->kind == 15) || (script == 6 && state.searched->kind == 16))) {
      talk->search.active = talk->visible = true;
      talk->search.opening = script == 56;
      talk->search.first = SEARCH_TEXT+(talk->search.opening ? SEARCH_OPEN : 0);
      talk->search.fast = UINT32_MAX;
      return talk->search.opening || show_page(game);
    }
    return show_page(game);
  }
  if(action != TALK_ONLY && !p->flying && (game->building < 0 || game->building == 40 || game->building == 59)) {
    SearchResult terrain = search_terrain(&query, game->field.surface, game->building, game->flags);
    if(terrain.event == 19 || (terrain.event >= 30 && terrain.event <= 32))
      return start_event(game, terrain.event);
    if(terrain.script == 95) {
      game->talk = (ConversationView){.cursor.script=terrain.script};
      return show_page(game);
    }
  }
  if(action == SEARCH_ONLY) return true;
  TalkResult reply;
  TalkContext context = {.inventory=&game->inventory,.leaderHp=game->battle.party.heroes[0].hp};
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    const Hero *hero = &game->battle.party.heroes[i];
    if(hero_available(hero)) context.presentPaths |= 1u << hero->path;
  }
  if(!talk_to_character(&reply, &game->book, &query, game->objects.walkers,
                        game->field.surface == 0x44,
                        context, game->flags)) return true;
  if(reply.event) return start_event(game, reply.event);
  if(reply.script == NO_DIALOGUE) return true;
  ConversationView *talk = &game->talk;
  *talk = (ConversationView){.cursor.script=reply.script,.offer=reply.inserts[0],.held=FACE_NONE};
  if(reply.showQuantity) {
    /* Speaker 1 prepares a forty-credit gift at $03:9CFD. */
    talk->reward = 40;
    unsigned length = training_digits(talk->digits, talk->reward);
    talk->inserts[2] = (TextSpan){talk->digits,length};
  }
  for(unsigned i = 0; i < 2; i++) {
    unsigned token = reply.inserts[i];
    if(!token) continue;
    if((token & 0xc000) == 0x4000 && (token & 127) < SUPPORT_TYPES)
      talk->inserts[5-i] = game->cardNames.names[token & 127];
    else if(!dialogue_insert(&talk->inserts[5-i], &talk->names[i], token)) return false;
  }
  return show_page(game);
}

static bool trainer_script(FieldGame *game, unsigned script) {
  game->talk = (ConversationView){.cursor.script=script,.held=game->talk.held,.service=TRAINING_HOUSE};
  return show_page(game);
}

static bool enter_training_floor(FieldGame *game, unsigned id) {
  StoryProgram program = story_program(&rev1_story);
  FieldEvent side = {.active=true,.cursor=game->event.cursor};
  if(!begin_side_event(&side.cursor,&program,id)) return false;
  side.delay = 3; /* Clear the menu before starting path 15. */
  game->event = side;
  game->talk.visible = false;
  return true;
}

bool finish_field_training(FieldGame *game, BattlePhase outcome) {
  DialogueState *state = &game->training;
  if(!resolve_story_battle(&game->event.cursor,outcome == VICTORY)) return false;
  if(outcome == PARTY_ESCAPED) {
    if(!step_field_event(game) || !return_from_training(game)) return false;
    game->matchResume = MATCH_RESUME_FRAMES;
    return true;
  }
  unsigned script = win_training_match(state);
  game->balance = state->balance;
  return script != NO_DIALOGUE && trainer_script(game, script);
}

static const SupportInventory *shop_cards(const FieldGame *game) {
  return game->talk.selling ? &game->inventory : &game->shop.stock;
}

static bool shop_script(FieldGame *game, unsigned script) {
  ConversationView *talk = &game->talk;
  unsigned clock = talk->merchant.clock;
  talk->merchant.fromList = talk->prompt == SHOP_LIST && script == 27;
  if(talk->merchant.fromList && talk->cardSlot < shop_cards(game)->count)
    talk->merchant.previousType = shop_cards(game)->cards[talk->cardSlot].type;
  talk->merchant.refused = talk->cursor.script == NO_CARD_SPACE ||
                           talk->cursor.script == NOT_ENOUGH_CREDITS ||
                           talk->cursor.script == PROTECTED_CARD;
  talk->cursor = (DialogueCursor){.script=script};
  talk->prompt = READING;
  talk->selection = 0;
  talk->more = false;
  if(!show_page(game)) return false;
  if(script == 76) {
    talk->merchant.first = 20;
    talk->merchant.clock = clock-1;
  }
  if(talk->merchant.refused) {
    talk->merchant.first = talk->selling ? 18 : 27;
    if(!talk->selling) talk->merchant.clock--;
  }
  return true;
}

static bool step_shop(FieldGame *game, unsigned pressed) {
  ConversationView *talk = &game->talk;
  DialogueState state = {.inventory=&game->inventory,.balance=game->balance};
  bool cancel = pressed & (1u<<PAD_B), confirm = pressed & (1u<<PAD_A);
  if(talk->prompt == SHOP_TRADE) {
    unsigned row = talk->cursor.choice.row;
    ActionResult reply = answer_dialogue(&talk->cursor, &state, pressed);
    if(reply.effect == ACTION_CHOICE) {
      if(row != talk->cursor.choice.row) game->soundCue = CUE_MOVE;
      return true;
    }
    if(reply.effect == ACTION_BUY || reply.effect == ACTION_SELL) {
      talk->selling = reply.effect == ACTION_SELL;
      talk->cardSlot = 0;
      return shop_script(game, talk->selling ? 69 : 80);
    }
    if(reply.effect == ACTION_REDIRECT) {
      /* With an empty inventory the question stays up until the
       * merchant replaces it with the no-cards message. */
      talk->merchant.emptyDelay = 9;
      return true;
    }
    unsigned clock = talk->merchant.clock;
    talk->prompt = READING;
    if(!show_page(game)) return false;
    talk->merchant.first = 12;
    talk->merchant.clock = clock-1;
    return true;
  }
  if(talk->prompt == SHOP_MORE) {
    if(pressed & ((1u<<PAD_UP)|(1u<<PAD_DOWN))) talk->selection ^= 1;
    if(!confirm && !cancel) return true;
    if(cancel || talk->selection) return shop_script(game, 76);
    if(talk->selling && state.balance == 999) return shop_script(game, 27);
    talk->merchant.repeatDelay = 10;
    return true;
  }
  if(cancel) return shop_script(game, 27);
  if(!confirm) {
    const SupportInventory *cards = shop_cards(game);
    unsigned slot = move_shop_cursor(talk->cardSlot,cards->count,pressed);
    /* The grid acknowledges even a direction blocked at its edge. */
    if(pressed & ((1u<<PAD_LEFT)|(1u<<PAD_RIGHT)|(1u<<PAD_UP)|(1u<<PAD_DOWN)))
      game->soundCue = CUE_MOVE;
    if(slot != talk->cardSlot) {
      talk->merchant.previousType = cards->cards[talk->cardSlot].type;
      talk->merchant.moveAge = 0;
      /* The price changes immediately. Portrait tiles and palette
       * follow on distinct frames before normal blinking resumes. */
      talk->merchant.clock += 3;
      talk->cardSlot = slot;
    }
    return true;
  }
  /* A commits the highlighted trade. The next question asks whether
   * to keep shopping, after the balance has already changed. */
  talk->shopCursorPhase = ((talk->merchant.clock-1)/8)&1;
  talk->merchant.previousType = shop_cards(game)->cards[talk->cardSlot].type;
  TradeResult result = talk->selling ? sell_card(&state, &game->shop, talk->cardSlot)
                                     : buy_card(&state, &game->shop, talk->cardSlot);
  if(result == TRADE_INVALID) return false;
  if(result == BOUGHT_CARD) {
    unsigned type = game->shop.stock.cards[talk->cardSlot].type;
    shop_price_digits(talk->digits, game->shop.price[type]);
    talk->inserts[2] = (TextSpan){talk->digits,3};
  }
  game->balance = state.balance;
  return shop_script(game, result);
}

/* The trainer uses the battle printer. A tap while printing speeds
 * up the remaining glyphs. A later tap dismisses the completed page. */
static void training_receipt(ConversationView *talk, bool cost, unsigned start) {
  const KiExercise *ki = &talk->exercise;
  unsigned line = ki->stage == KI_MISSED ? KI_MISS_LINE : KI_GAIN_LINE;
  if(cost) line = KI_FIRST_COST_LINE+ki_tier(ki->presses);
  talk->kiPage = cost ? KI_COST : KI_RESULT;
  set_training_message(talk,line,cost ? ki->spent : ki->gain,start);
}

/* The first message describes the cliff. After dismissal, the
 * camera moves to the trainee before the four instruction pages. */
static bool step_training_message(ConversationView *talk, bool confirm, bool piccolo) {
  static const unsigned instructions[] = {
    KI_INSTRUCTION_LINE, KI_BUTTONS_LINE, KI_READY_LINE, KI_START_LINE
  };
  unsigned tick = ++talk->kiAge;
  if(talk->kiPage == KI_FADE) return tick >= talk->kiStart+MAP_FADE_FRAMES;
  if(talk->kiPage == KI_COUNTDOWN) {
    if(tick == talk->kiStart) talk->kiPage = KI_CHARGE;
    return false;
  }

  bool missed = talk->exercise.stage == KI_MISSED;
  bool overview = talk->kiPage == KI_OVERVIEW;
  if(!talk->kiClear) {
    if(!confirm || tick < talk->kiStart) return false;
    unsigned age = tick-talk->kiStart;
    /* Instructions accept confirm on the last printing frame. */
    unsigned ready = victory_frames(talk->kiMessage,talk->kiFast);
    if(age+(talk->kiPage < KI_CHARGE) >= ready)
      talk->kiClear = tick+1+(missed || (overview && !piccolo));
    else if(talk->kiFast == UINT32_MAX) talk->kiFast = age+1;
    return false;
  }
  if(tick != talk->kiClear) return false;

  if(talk->kiPage == KI_COST || talk->exercise.stage == KI_TOO_LOW) {
    talk->kiPage = KI_FADE;
    talk->kiStart = tick+9;
  } else if(talk->kiPage == KI_RESULT) {
    if(missed) talk->kiBlink = (talk->kiBlink+2)%16;
    training_receipt(talk,true,tick+(missed ? 18 : 17));
  } else if(talk->kiPage == KI_START) {
    talk->kiPage = KI_COUNTDOWN;
    talk->kiStart = tick+13;
  } else {
    if(overview && !piccolo) talk->kiBlink++;
    talk->kiPage++;
    unsigned start = tick+17+(overview ? KI_PAN_FRAMES : 0);
    set_training_message(talk,instructions[talk->kiPage-KI_INSTRUCTIONS],0,start);
  }
  return false;
}

static bool step_prompt(FieldGame *game, FieldControls controls) {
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
  if(talk->service == CARD_SHOP) return step_shop(game, pressed);
  switch(talk->prompt) {
    case THIRD_WISH:
      if(pressed & ((1u<<PAD_UP)|(1u<<PAD_DOWN))) talk->selection ^= 1;
      if(!controls.interact) return true;
      if(give_support_card(&game->inventory, support_attributes,
                           talk->selection ? CARD_TAIL : CARD_PORUNGA, 0) != SUPPORT_ADDED) return false;
      talk->prompt = READING;
      return show_page(game);
    case REPLACE_CARD: {
      SupportInventory *bag = &game->inventory;
      if(controls.leave) {
        talk->visible = false;
        return true;
      }
      if(!controls.interact && pressed) game->soundCue = CUE_MOVE;
      talk->cardSlot = move_shop_cursor(talk->cardSlot, bag->count, pressed);
      if(!controls.interact || (bag->cards[talk->cardSlot].attributes & CARD_PROTECTED)) return true;
      if(!discard_support_card(bag, talk->cardSlot)) return false;
      talk->prompt = READING;
      return show_page(game);
    }
    case RESCUE_OFFER: {
      /* The picker reads the live bag. Only an accepted card changes it. */
      SupportInventory backup;
      DialogueState rescue = {.inventory=&game->inventory,.rescueFlags=game->flags+4,
                              .rescueCards=&backup};
      ActionResult reply = answer_dialogue(&talk->cursor, &rescue, pressed);
      if(reply.effect == ACTION_CHOICE) return true;
      if(reply.effect != ACTION_CLOSE) return false;
      talk->visible = false;
      return true;
    }
    case RESCUE_CARD:
      if(!tick_card_offer(&talk->rescue, &game->inventory, pressed, game->aid.active ? game->aid.clock : game->tick++,
                          &talk->page, game->cardNames.names)) return false;
      game->soundCue = talk->rescue.sound;
      talk->visible = !talk->rescue.accepted;
      return true;
    case CHOOSE_COUNTER_SERVICE: case ROBOT_OFFER: {
      DialogueState recovery = {.heroes=party->heroes};
      ActionResult reply = answer_dialogue(&talk->cursor,&recovery,pressed);
      if(reply.effect == ACTION_CHOICE) {
        talk->selection = talk->cursor.choice.row;
        return true;
      }
      talk->prompt = READING;
      if(reply.effect == ACTION_REDIRECT) return shop_script(game,reply.script);
      if(reply.effect == ACTION_CONTINUE) return show_page(game);
      if(reply.effect != ACTION_HEAL_FADE || !start_event(game,reply.event)) return false;
      talk->visible = false;
      game->event.recoveryFrames = ROBOT_RECOVERY_FRAMES;
      return true;
    }
    case GRAVITY_SELECT: {
      ActionResult reply = answer_dialogue(&talk->cursor, state, pressed);
      if(reply.effect == ACTION_CHOICE) {
        talk->offset = 0;
        talk->inserts[2] = (TextSpan){talk->digits, training_digits(talk->digits, state->gravity)};
        return layout_page(game);
      }
      if(reply.effect != ACTION_CONTINUE || !select_gravity(&game->event.cursor, state->gravity))
        return false;
      talk->prompt = READING;
      return show_page(game);
    }
    case MEDICAL_OFFER: {
      DialogueState machine = {0};
      ActionResult reply = answer_dialogue(&talk->cursor,&machine,pressed);
      if(reply.effect == ACTION_CHOICE) {
        talk->selection = talk->cursor.choice.row;
        return true;
      }
      talk->visible = false;
      if(reply.effect == ACTION_RESUME_EVENT) return true;
      if(reply.effect != ACTION_CANCEL_EVENT) return false;
      game->event.active = false;
      game->field.player.facing = FACE_DOWN;
      game->pose = field_pose(POSE_WALK,FACE_DOWN,0);
      return true;
    }
    case SWITCH_OFFER: {
      DialogueState choice = {.map=game->objects.map};
      ActionResult reply = answer_dialogue(&talk->cursor, &choice, pressed);
      if(reply.effect == ACTION_CHOICE) return true;
      talk->prompt = READING;
      if(reply.effect == ACTION_EVENT) {
        talk->visible = false;
        return reply.event >= 33 && reply.event <= 39 && start_event(game, reply.event);
      }
      return show_page(game);
    }
    case DENDE_OFFER: case SEARCH_OFFER: {
      DialogueState search = {.flags=game->flags, .acceptanceFlag=talk->acceptanceFlag};
      ActionResult reply = answer_dialogue(&talk->cursor, &search, pressed);
      if(reply.effect == ACTION_CHOICE) return true;
      talk->prompt = READING;
      return show_page(game);
    }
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
      return enter_training_floor(game,75);
    case TRAIN_QUESTION:
      if(controls.interact) {
        talk->prompt = TRAIN_HERO;
        talk->trainerAge = 0;
      }
      return true;
    case TRAIN_HERO:
      switch(choose_trainee(state, &talk->selection, pressed)) {
        case START_KI:
          return enter_training_floor(game,79);
        case CANCEL_KI: return trainer_script(game, 63);
        default: return true;
      }
    case TRAIN_EXERCISE:
      if(talk->kiPage == KI_CHARGE) {
        if(controls.autoFight) pressed |= 1u<<PAD_X;
        if(controls.escape) pressed |= 1u<<PAD_Y;
        /* Uploading a larger aura holds the display for one frame.
         * No timer tick or button press is consumed during the upload. */
        if(talk->kiLoading) {
          talk->kiLoading = false;
          return true;
        }
        talk->kiLoading = tick_ki_exercise(&talk->exercise,pressed) != 0;
        if(talk->exercise.frames < KI_EXERCISE_FRAMES) return true;
        talk->kiAge = 0;
        talk->kiFast = UINT32_MAX;
        talk->kiClear = KI_TEXT_START+training_release_frames(talk->kiFast)+KI_TEXT_HOLD;
        talk->kiPage = KI_BURST;
        return resolve_ki_exercise(&talk->exercise,state);
      }
      if(talk->kiPage == KI_BURST) {
        talk->kiAge++;
        /* Input can speed up the printer one frame before the first glyph. */
        if(controls.interact && talk->kiAge+1 >= KI_TEXT_START && talk->kiFast == UINT32_MAX) {
          talk->kiFast = talk->kiAge+1-KI_TEXT_START;
          talk->kiClear = KI_TEXT_START+training_release_frames(talk->kiFast)+KI_TEXT_HOLD;
        }
        if(talk->kiAge >= talk->kiClear+KI_RELEASE_DELAY) {
          talk->kiPage = KI_IMPACT;
          /* Rebase the arrow clock at impact. It runs through the
           * instructions and release but pauses during sprite uploads. */
          unsigned stalls = ki_tier(talk->exercise.presses) == 1 ? 3 : 0;
          talk->kiBlink = (talk->kiBlink+13+stalls-talk->kiStart-talk->kiAge)%16;
          talk->kiAge = 0;
        }
        return true;
      }
      if(talk->kiPage == KI_IMPACT) {
        /* A miss skips the burst. The slowest burst pauses for
         * three sprite updates before the result starts printing. */
        unsigned tier = ki_tier(talk->exercise.presses);
        unsigned start = !tier ? KI_RESULT_FRAME-20 : KI_RESULT_FRAME+(tier == 1 ? 3 : 0);
        if(++talk->kiAge == start) training_receipt(talk,false,start);
        return true;
      }
      if(!step_training_message(talk,controls.interact,state->heroes[0].type == F_PICCOLO)) return true;
      talk->visible = false;
      return finish_ki_training(party) && step_field_event(game);
    default: return false;
  }
}

static bool can_open_battle_bag(const FieldGame *game) {
  const Encounter *battle = &game->battle.encounter;
  if(game->training.trainingMatch || gravity_group(battle->group) || battle->phase != ENTER_COMMANDS ||
     battle->menu.step != CHOOSE_HERO || battle->hand.count != HAND_SIZE) return false;
  for(unsigned i = 0; i < ALLY_SLOTS; i++)
    if(battle->round.allies[i].state != UNCOMMITTED) return false;
  return true;
}

static bool consume_bag_item(FieldGame *game) {
  if(!discard_support_card(&game->inventory, game->bag.slot)) return false;
  if(game->bag.slot && game->bag.slot >= game->inventory.count) game->bag.slot--;
  game->bag.mode = BAG_BROWSE;
  const Encounter *battle = &game->battle.encounter;
  return battle->phase == NO_BATTLE || refresh_battle_cards(&game->inventory,battle);
}

static bool select_hand_target(HandChange *change, const PlayerHand *hand, unsigned step) {
  for(unsigned i = 1; i <= HAND_SIZE; i++) {
    unsigned slot = (change->slot+i*step)%HAND_SIZE;
    if(can_change_hand(hand, change->type, slot)) {
      change->slot = slot;
      return true;
    }
  }
  return false;
}

static bool select_enemy_card_target(FieldGame *game, int direction) {
  const EnemyParty *party = &game->battle.encounter.enemies;
  unsigned column = game->bag.enemyColumn;
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
    column = (column+ENEMY_SLOTS+direction)%ENEMY_SLOTS;
    if(party->slots[enemy_at_column(column)].present) {
      game->bag.enemyColumn = column;
      return true;
    }
  }
  return false;
}

/* The prompt, initial selection and cursor all use the same eligibility rules. */
bool can_target_hero(const FieldGame *game, unsigned card, unsigned slot) {
  if(slot >= ALLY_SLOTS) return false;
  const Encounter *battle = &game->battle.encounter;
  bool fighting = battle->phase != NO_BATTLE;
  if(card == CARD_LAUNCH) return can_play_launch(battle,slot);
  if(card == CARD_KING_KAI || card == CARD_GRAND_ELDER)
    return fighting && can_raise_power(battle,card,slot);
  RecoveryGoal goal;
  return plan_recovery(&goal,card,fighting ? &battle->heroes[slot] : &game->battle.party.heroes[slot]);
}

static bool select_wish(FieldGame *game, unsigned step) {
  for(unsigned i = 1; i <= WISH_COUNT; i++) {
    Wish wish = (game->bag.wish.kind+i*step)%WISH_COUNT;
    if(wish_available(&game->inventory,game->bag.slot,wish)) {
      game->bag.wish.kind = wish;
      return true;
    }
  }
  return false;
}

static bool step_wish(FieldGame *game, FieldControls controls, bool moved) {
  Encounter *battle = &game->battle.encounter;
  WishEffect *wish = &game->bag.wish;
  bool back = controls.direction == FACE_LEFT || controls.direction == FACE_UP;
  if(game->bag.mode == BAG_WISH) {
    if(moved) select_wish(game,back ? WISH_COUNT-1 : 1);
    if(!controls.interact) return true;
    if(wish->kind == WISH_LEVEL) {
      for(unsigned i = 0; i < ALLY_SLOTS; i++) {
        if(!can_wish_level(battle,i)) continue;
        game->bag.hero = i;
        game->bag.mode = BAG_WISH_TARGET;
        break;
      }
      return true;
    }
  } else if(moved) {
    for(unsigned i = 1; i <= ALLY_SLOTS; i++) {
      unsigned slot = (game->bag.hero+i*(back ? ALLY_SLOTS-1 : 1))%ALLY_SLOTS;
      if(can_wish_level(battle,slot)) {
        game->bag.hero = slot;
        break;
      }
    }
  }
  if(controls.interact && begin_wish(wish,battle,wish->kind,game->bag.hero))
    game->bag.mode = BAG_WISHING;
  return true;
}

/* Keep the outgoing prompt on screen until the replacement tiles
 * are ready. Inventory changes take effect on the confirmation tick. */
static void redraw_inventory(FieldGame *game, InventoryRedraw redraw, unsigned ticks) {
  game->bag.redraw = redraw;
  unsigned age = game->bag.cursorAge;
  game->bag.heldChoice = game->bag.secondChoice;
  /* The outgoing arrow retains its last displayed phase. */
  game->bag.heldBlink = age >= 2 && ((age-2)/8)%2;
  game->bag.redrawTicks = ticks;
  game->bag.cursorAge = 0;
  game->bag.movedCursor = false;
}

/* $01:8B96 and $01:8E42. Discard is separate from using a card.
 * A battle-only card can still be removed outside combat. */
static bool choose_card_action(FieldGame *game, FieldControls controls, bool moved) {
  SupportInventory *cards = &game->inventory;
  unsigned slot = game->bag.slot;
  unsigned type = cards->cards[slot].type;
  unsigned traits = support_menu_traits(type,false,0);
  if(game->bag.mode == BAG_WARNING) {
    if(controls.interact || controls.leave) {
      game->bag.mode = BAG_ACTION;
      redraw_inventory(game,DISMISS_WARNING,13);
    }
    return false;
  }
  if(controls.leave) {
    if(game->bag.mode == BAG_DISCARD) {
      game->bag.mode = BAG_ACTION;
      redraw_inventory(game,KEEP_CARD,14);
      game->bag.secondChoice = true;
    } else {
      game->bag.mode = BAG_BROWSE;
      redraw_inventory(game,CLOSE_ACTION,11);
    }
    return false;
  }
  if(moved && (controls.direction == FACE_UP || controls.direction == FACE_DOWN)) {
    game->bag.secondChoice = !game->bag.secondChoice;
    game->bag.movedCursor = true;
    game->soundCue = CUE_MOVE;
  }
  if(!controls.interact) return false;
  if(game->bag.mode == BAG_DISCARD) {
    if(game->bag.secondChoice) {
      game->bag.mode = BAG_ACTION;
      redraw_inventory(game,KEEP_CARD,14);
      return false;
    }
    if(traits & CARD_PROTECTED) return false;
    game->bag.beforeDrop = *cards;
    if(!discard_support_card(cards,slot)) return false;
    game->bag.previousSlot = slot;
    game->bag.slot = slot ? slot-1 : 0;
    redraw_inventory(game,DROP_CARD,cards->count ? 11 : 2);
    game->bag.mode = cards->count ? BAG_BROWSE : BAG_CLOSED;
    if(!cards->count) {
      game->fieldMenu = true;
      game->battle.prompt = (BattlePrompt){.step=FIELD_COMMANDS,.age=COMMAND_CURSOR+7,.delay=9};
      game->battle.held = controls.direction;
    }
  } else {
    bool discard = game->bag.secondChoice;
    if(!discard && !(traits & CARD_LOCKED)) return true;
    game->bag.cursorAge = 0;
    game->bag.movedCursor = false;
    if(!discard || (traits & CARD_PROTECTED)) {
      game->bag.mode = BAG_WARNING;
      game->soundCue = CUE_DENIED;
    } else {
      game->bag.mode = BAG_DISCARD;
      game->bag.secondChoice = false;
    }
  }
  return false;
}

static bool finish_field_card(FieldGame *game) {
  game->bag.beforeDrop = game->inventory;
  game->bag.previousSlot = game->bag.slot;
  if(!consume_bag_item(game)) return false;
  game->bag.mode = BAG_CLOSED;
  game->bag.target.closing = true;
  game->commandClosing = true;
  return true;
}

/* $01:8D05. Field healing cards open a party list first. Eligibility
 * for healing is checked only when the player confirms a fighter. */
static bool step_recovery_target(FieldGame *game, FieldControls key) {
  Hero *heroes = game->battle.party.heroes;
  unsigned slot = game->bag.hero;
  if(game->bag.slot >= game->inventory.count || slot >= ALLY_SLOTS || !hero_available(&heroes[slot]))
    return false;
  unsigned type = game->inventory.cards[game->bag.slot].type;
  if(game->bag.target.portraitDelay) game->bag.target.portraitDelay--;
  if(game->bag.mode == BAG_RECOVER) {
    if(++game->bag.target.age < 2) return true;
    /* $01:DD54 waits 48 updates before dispatching the cleanup step. */
    if(!game->bag.target.hold) {
      if(tick_recovery(&heroes[slot],game->bag.recovery.goal)) game->bag.target.hold = 49;
      return true;
    }
    if(--game->bag.target.hold) return true;
    return finish_field_card(game);
  }
  if(key.cards) {
    game->bag.mode = BAG_CLOSED;
    return true;
  }
  if(game->bag.mode == BAG_NO_EFFECT) {
    if(key.interact || key.leave) {
      game->bag.mode = BAG_TARGET;
      redraw_inventory(game,DISMISS_NO_EFFECT,17);
    }
    return true;
  }
  if(key.leave) {
    game->bag.mode = BAG_ACTION;
    redraw_inventory(game,CLOSE_TARGET,14);
    return true;
  }
  if(key.direction != game->bag.held && (key.direction == FACE_DOWN || key.direction == FACE_UP)) {
    unsigned step = key.direction == FACE_UP ? ALLY_SLOTS-1 : 1;
    do slot = (slot+step)%ALLY_SLOTS; while(!hero_available(&heroes[slot]));
    game->bag.target.previousHero = game->bag.hero;
    game->bag.hero = slot;
    game->bag.target.portraitDelay = 2;
    game->bag.movedCursor = true;
    game->soundCue = CUE_MOVE;
  }
  game->bag.held = key.direction;
  if(game->bag.cursorAge%8 == 3) game->bag.movedCursor = false;
  if(key.interact) {
    game->bag.target.age = game->bag.target.hold = 0;
    game->bag.movedCursor = false;
    if(plan_recovery(&game->bag.recovery.goal,type,&heroes[slot])) {
      game->bag.mode = BAG_RECOVER;
    } else {
      game->bag.mode = BAG_NO_EFFECT;
      game->bag.cursorAge = 0;
      game->soundCue = CUE_DENIED;
    }
  }
  return true;
}

/* $01:8E17. A single card is checked when confirmed. Turtle and
 * redraw begin automatically after the five faces have been uploaded. */
static bool step_hand_item(FieldGame *game, FieldControls key) {
  PlayerHand *hand = &game->battle.party.hand;
  HandChange *change = &game->bag.change;
  if(hand->count != HAND_SIZE) return false;
  game->bag.cursorAge++;
  if(game->bag.mode == BAG_CHANGING_HAND) {
    if(game->bag.handFinished) return finish_field_card(game);
    if(game->bag.dealDelay) {
      game->bag.dealDelay--;
      return true;
    }
    /* $01:E164 hides five cards, then deals on the sixth interval.
     * Rev 1 runs 22,775 wait loops between starting the animation and
     * drawing the hand. The field loop already accounts for one per
     * update. The menu clock starts at two and supplies the suit phase. */
    enum { dealWaits = 22775 };
    if(change->type == REDRAW_CARD && change->elapsed+1 == REDRAW_DEAL_TICK)
      advance_waits(&game->battle.rng,dealWaits-REDRAW_DEAL_TICK);
    uint8_t phase = 2 + (change->elapsed + 1);
    game->bag.handFinished = tick_hand_change(change,hand,&game->battle.rules.deck,
                                               &game->battle.rng,phase);
    return true;
  }
  if(key.cards) {
    game->bag.mode = BAG_CLOSED;
    return true;
  }
  if(game->bag.mode == BAG_HAND_WARNING) {
    if(key.interact || key.leave) {
      game->bag.mode = BAG_HAND;
      redraw_inventory(game,DISMISS_HAND_WARNING,16);
    }
    return true;
  }
  if(key.leave) {
    game->bag.mode = BAG_ACTION;
    redraw_inventory(game,CLOSE_HAND,14);
    return true;
  }
  if(key.direction != game->bag.held && (key.direction == FACE_LEFT || key.direction == FACE_RIGHT)) {
    unsigned step = key.direction == FACE_LEFT ? HAND_SIZE-1 : 1;
    change->slot = (change->slot+step)%HAND_SIZE;
    game->soundCue = CUE_MOVE;
  }
  game->bag.held = key.direction;
  if(key.interact) {
    if(can_change_hand(hand,change->type,change->slot)) game->bag.mode = BAG_CHANGING_HAND;
    else {
      game->bag.mode = BAG_HAND_WARNING;
      game->bag.cursorAge = 0;
      game->soundCue = CUE_DENIED;
    }
  }
  return true;
}

static bool step_bag(FieldGame *game, FieldControls controls) {
  if(game->bag.fromMenu && (game->bag.mode == BAG_HAND || game->bag.mode == BAG_HAND_WARNING ||
                            game->bag.mode == BAG_CHANGING_HAND)) return step_hand_item(game,controls);
  if(game->bag.fromMenu && (game->bag.mode == BAG_TARGET || game->bag.mode == BAG_NO_EFFECT ||
                            game->bag.mode == BAG_RECOVER)) {
    game->bag.cursorAge++;
    return step_recovery_target(game,controls);
  }
  if(game->bag.mode == BAG_POWER)
    return !tick_power_card(&game->battle.encounter,game->bag.hero) || consume_bag_item(game);
  Encounter *battle = &game->battle.encounter;
  bool fighting = battle->phase != NO_BATTLE;
  Hero *heroes = fighting ? battle->heroes : game->battle.party.heroes;
  BattleRecovery *recovery = &game->bag.recovery;
  SupportInventory *cards = &game->inventory;
  PlayerHand *hand = fighting ? &battle->hand : &game->battle.party.hand;
  HandChange *change = &game->bag.change;
  if(game->bag.mode == BAG_CHANGING_HAND) {
    if(!tick_hand_change(change, hand, &game->battle.rules.deck, &game->battle.rng, game->tick))
      return true;
    return consume_bag_item(game);
  }
  if(game->bag.mode == BAG_WISHING) {
    WishEffect *wish = &game->bag.wish;
    if(!tick_wish(wish,battle)) return true;
    cards->wishes[game->bag.slot] |= wish_flags[wish->kind];
    if(!select_wish(game,1)) return consume_bag_item(game);
    game->bag.mode = BAG_WISH;
    return true;
  }
  if(game->bag.mode == BAG_SHENRON) {
    PartyRecovery *party = &game->bag.partyRecovery;
    bool finished = tick_shenron(party,heroes);
    game->bag.hero = party->slot;
    if(!finished) return true;
    if(fighting) {
      for(unsigned i = 0; i < ALLY_SLOTS; i++) {
        if(!hero_available(&heroes[i])) continue;
        battle->menu.heroes[i].ki = heroes[i].ki;
        battle->menu.heroes[i].rating = heroes[i].rating;
      }
    }
    return consume_bag_item(game);
  }
  if(game->bag.mode == BAG_RECOVER) {
    unsigned target = game->bag.hero;
    Hero *hero = &heroes[target];
    if(!tick_recovery(hero, recovery->goal)) return true;
    if(fighting) {
      finish_battle_recovery(hero, recovery);
      battle->menu.heroes[target].ki = hero->ki;
      battle->menu.heroes[target].rating = hero->rating;
      if(!hero->path && recovery->growth) battle->basePower = hero->power;
    }
    return consume_bag_item(game);
  }
  if(game->bag.mode == BAG_PICCOLO) {
    if(++game->bag.piccoloTicks == PICCOLO_DELAY &&
       !play_piccolo_card(battle,game->bag.enemyColumn)) return false;
    return game->bag.piccoloTicks < 2*PICCOLO_DELAY || consume_bag_item(game);
  }
  if(game->bag.mode == BAG_BUBBLES || game->bag.mode == BAG_SCOUTER) {
    if(controls.interact) game->bag.mode = BAG_BROWSE;
    return true;
  }
  bool use = false;
  if(game->bag.fromMenu) {
    bool previousBlink = inventory_blink(game);
    if(game->bag.listDelay) game->bag.listDelay--;
    if(controls.direction != FACE_NONE && controls.direction != game->bag.held)
      game->bag.previousBlink = previousBlink;
    if(!game->bag.refreshTicks || !game->bag.movedCursor) game->bag.cursorAge++;
    if(!controls.cards && (game->bag.mode == BAG_ACTION || game->bag.mode == BAG_DISCARD ||
                           game->bag.mode == BAG_WARNING)) {
      if(game->bag.slot >= cards->count) return false;
      if(game->bag.cursorAge%8 == 1) game->bag.movedCursor = false;
      use = choose_card_action(game,controls,controls.direction != game->bag.held);
      game->bag.held = controls.direction;
      if(!use) return true;
      game->bag.mode = BAG_BROWSE;
    }
  }
  if(controls.cards || controls.leave) {
    if(!controls.cards && game->bag.fromMenu && game->bag.mode == BAG_BROWSE) {
      /* Cancelling the list restores the parent window and its saved cursor. */
      game->bag.mode = BAG_CLOSED;
      game->bag.closingTicks = 2;
      game->bag.listDelay = 0;
      game->fieldMenu = true;
      game->battle.prompt = (BattlePrompt){.step=FIELD_COMMANDS,
        .cursor=field_command_menu(game).rows-2,.age=COMMAND_CURSOR+7};
      game->battle.held = controls.direction;
      game->soundCue = CUE_RESCUE;
      return true;
    }
    if(!controls.cards && game->bag.mode == BAG_WISH_TARGET) {
      game->bag.mode = BAG_WISH;
      return true;
    }
    bool picking = game->bag.mode == BAG_TAIL || game->bag.mode == BAG_WISH ||
                   game->bag.mode == BAG_TARGET || game->bag.mode == BAG_HAND ||
                   game->bag.mode == BAG_ENEMY || game->bag.mode == BAG_PARTY;
    game->bag.mode = !controls.cards && picking ? BAG_BROWSE : BAG_CLOSED;
    return true;
  }
  if(!cards->count) return true;
  Facing direction = controls.direction;
  bool moved = direction != FACE_NONE && direction != game->bag.held;
  game->bag.held = direction;
  unsigned type = cards->cards[game->bag.slot].type;
  if(game->bag.mode == BAG_RADAR) {
    if(game->bag.radarPress) game->bag.radarPress--;
    else if(controls.interact) {
      game->bag.zoom = (game->bag.zoom+1)%RADAR_LEVELS;
      game->bag.radarPress = 2;
      game->soundCue = CUE_RADAR_ZOOM;
    } else if(!(game->frame&15)) game->soundCue = CUE_RADAR;
    return true;
  }
  if(game->bag.mode == BAG_TAIL) {
    if(controls.interact && use_tail(battle)) return consume_bag_item(game);
    return true;
  }
  bool power = fighting && (type == CARD_KING_KAI || type == CARD_GRAND_ELDER);
  if(game->bag.mode == BAG_WISH || game->bag.mode == BAG_WISH_TARGET)
    return step_wish(game,controls,moved);
  if(game->bag.mode == BAG_PARTY) {
    if(!controls.interact) return true;
    unsigned boosted = 0;
    if(fighting) {
      for(unsigned i = 0; i < ALLY_SLOTS; i++)
        if(battle->powerCards[i].card || (!heroes[i].path && battle->tactics.surcharge))
          boosted |= 1u<<i;
    }
    PartyRecovery *party = &game->bag.partyRecovery;
    if(begin_shenron(party,heroes,fighting ? battle->rules.growth : NULL,boosted)) {
      unsigned lead = party->first;
      /* Permanent growth also updates the power restored after a boost. */
      if(party->powerGain) {
        if(!heroes[lead].path) battle->basePower = (battle->basePower+party->powerGain)&0xffffff;
        if(battle->powerCards[lead].card)
          battle->powerCards[lead].original = (battle->powerCards[lead].original+party->powerGain)&0xffffff;
      }
      game->bag.hero = lead;
      game->bag.mode = BAG_SHENRON;
    }
    return true;
  }
  if(game->bag.mode == BAG_ENEMY) {
    if(moved) select_enemy_card_target(game,direction == FACE_UP || direction == FACE_LEFT ? -1 : 1);
    if(controls.interact && type == CARD_YAJIROBE && call_yajirobe(battle,game->bag.enemyColumn))
      return consume_bag_item(game);
    if(controls.interact && type == CARD_PICCOLO) {
      game->bag.mode = BAG_PICCOLO;
      game->bag.piccoloTicks = 0;
    }
    if(controls.interact && type == CARD_GRANDPA && play_grandpa_card(battle,game->bag.enemyColumn))
      return consume_bag_item(game);
    return true;
  }
  if(game->bag.mode == BAG_HAND) {
    if(moved && !affects_whole_hand(type)) {
      unsigned step = direction == FACE_UP || direction == FACE_LEFT ? HAND_SIZE-1 : 1;
      select_hand_target(change, hand, step);
    }
    if(controls.interact) game->bag.mode = BAG_CHANGING_HAND;
    return true;
  }
  if(game->bag.mode == BAG_BROWSE) {
    if(game->bag.fromMenu && !use) {
      if(controls.interact) {
        game->bag.mode = BAG_ACTION;
        game->bag.movedCursor = false;
        game->bag.listDelay = 0;
        game->bag.cursorAge = 0;
        game->bag.secondChoice = false;
      } else if(moved) {
        unsigned before = game->bag.slot;
        if(direction == FACE_DOWN && game->bag.slot+1 < cards->count) game->bag.slot++;
        if(direction == FACE_UP && game->bag.slot) game->bag.slot--;
        if(direction == FACE_UP || direction == FACE_DOWN) {
          game->bag.cursorAge = 0;
          game->bag.movedCursor = true;
          /* A list redraw holds the map clock for one extra video
           * frame at either end and when crossing a page boundary. */
          bool redraw = before == game->bag.slot || before/8 != game->bag.slot/8;
          game->bag.previousSlot = before;
          game->bag.refreshTicks = redraw ? 2 : 1;
          game->bag.listDelay = 7+game->bag.refreshTicks;
          game->soundCue = CUE_MOVE;
        }
      }
      return true;
    }
    if(moved && !use) {
      static const unsigned buttons[] = {PAD_DOWN,PAD_UP,PAD_LEFT,PAD_RIGHT};
      game->bag.slot = move_shop_cursor(game->bag.slot, cards->count, 1u<<buttons[direction]);
      return true;
    }
    unsigned traits = fighting ? cards->cards[game->bag.slot].attributes : support_menu_traits(type,false,0);
    if(!controls.interact || (traits & CARD_LOCKED)) return true;
    if(type == CARD_DRAGON_RADAR) {
      unsigned map = game->objects.map;
      bool indoors = game->building >= 0;
      if(indoors) {
        Arrival door;
        if(!building_return(&door,game->building)) return true;
        map = door.map;
      }
      if(map >= MAP_COUNT) return true;
      game->bag.radar = (RadarLocation){
        .map=map,.indoors=indoors,.roomLayout=game->objects.map,
        .player=game->field.player.position,.entrance=game->radarEntrance,
        .interior=interior_map(map),
        .story=game->flags[3],.progress=game->flags[19]
      };
      game->bag.zoom = game->bag.radarPress = 0;
      game->bag.mode = BAG_RADAR;
      return true;
    }
    if(type == CARD_FLIGHT) {
      Arrival landing;
      WorldPoint camera;
      if(!flight_destination(game,&landing,&camera)) return true;
      StoryProgram program = story_program(&rev1_story);
      FieldEvent side = {.active=true,.cursor=game->event.cursor};
      if(!begin_side_event(&side.cursor,&program,72) || !consume_bag_item(game)) return false;
      game->event = side;
      game->bag.mode = BAG_CLOSED;
      if(game->field.player.flying) game->flags[4] |= 1;
      return true;
    }
    if(type == CARD_TAIL) {
      if(can_use_tail(battle)) game->bag.mode = BAG_TAIL;
      return true;
    }
    if(type == CARD_SCOUTER_A || type == CARD_SCOUTER_B) {
      if(!consume_bag_item(game)) return false;
      game->scouter = equip_scouter(type);
      game->bag.mode = BAG_SCOUTER;
      return true;
    }
    if(type == CARD_BUBBLES) {
      if(!consume_bag_item(game)) return false;
      use_bubbles(&game->bubbles);
      game->bag.mode = BAG_BUBBLES;
      return true;
    }
    if(type == CARD_PORUNGA) {
      game->bag.wish.kind = WISH_COUNT-1;
      if(select_wish(game,1)) game->bag.mode = BAG_WISH;
      return true;
    }
    if(type == CARD_SHENRON) {
      game->bag.mode = BAG_PARTY;
      return true;
    }
    if(type == CARD_GRANDPA || type == CARD_PICCOLO || type == CARD_YAJIROBE) {
      game->bag.enemyColumn = ENEMY_SLOTS-1;
      if(select_enemy_card_target(game,1)) game->bag.mode = BAG_ENEMY;
      return true;
    }
    if(type == CARD_STORY_GOHAN || type == CARD_VEGETA) {
      bool called = type == CARD_VEGETA ? call_vegeta(battle) : call_gohan(battle);
      if(!called) return true;
      if(!consume_bag_item(game)) return false;
      game->bag.mode = BAG_CLOSED;
      game->battle.canUndo = game->battle.failedEscape = game->battle.rejected = false;
      return true;
    }
    if(changes_hand(type)) {
      if(game->bag.fromMenu) {
        bool whole = affects_whole_hand(type);
        *change = (HandChange){.type=type};
        game->bag.dealDelay = whole ? 4 : 0;
        game->bag.handFinished = false;
        game->bag.cursorAge = 0;
        game->bag.mode = whole ? BAG_CHANGING_HAND : BAG_HAND;
        return true;
      }
      *change = (HandChange){.type=type,.slot=HAND_SIZE-1};
      if(select_hand_target(change, hand, 1)) game->bag.mode = BAG_HAND;
      return true;
    }
    if(game->bag.fromMenu && type > KI_10_CARD && type != FULL_RECOVERY_CARD) return true;
    for(unsigned i = 0; i < ALLY_SLOTS; i++) {
      if(game->bag.fromMenu ? hero_available(&heroes[i]) : can_target_hero(game,type,i)) {
        game->bag.hero = i;
        game->bag.mode = BAG_TARGET;
        game->bag.cursorAge = 0;
        game->bag.movedCursor = false;
        game->bag.target.portraitDelay = 5;
        game->bag.target.previousHero = heroes[1].active ? 1 : i;
        break;
      }
    }
    return true;
  }
  if(moved) {
    unsigned step = direction == FACE_UP || direction == FACE_LEFT ? ALLY_SLOTS-1 : 1;
    for(unsigned i = 1; i <= ALLY_SLOTS; i++) {
      unsigned slot = (game->bag.hero+i*step)%ALLY_SLOTS;
      if(can_target_hero(game,type,slot)) {
        game->bag.hero = slot;
        break;
      }
    }
  }
  if(controls.interact) {
    Hero *hero = &heroes[game->bag.hero];
    if(type == CARD_LAUNCH) {
      if(!play_launch(battle,game->bag.hero)) return true;
      return consume_bag_item(game);
    }
    if(power) {
      if(begin_power_card(battle,type,game->bag.hero)) game->bag.mode = BAG_POWER;
      return true;
    }
    bool boosted = fighting && (battle->powerCards[game->bag.hero].card ||
                                (!hero->path && battle->tactics.surcharge));
    if(fighting) {
      if(!begin_battle_recovery(recovery,type,hero,battle->rules.growth,boosted)) return false;
    } else if(!plan_recovery(&recovery->goal,type,hero)) return false;
    game->bag.mode = BAG_RECOVER;
  }
  return true;
}

unsigned chase_directions(bool right, bool left, bool down, bool up) {
  return (right<<PAD_RIGHT) | (left<<PAD_LEFT) | (down<<PAD_DOWN) | (up<<PAD_UP);
}

static bool step_pursuit(FieldGame *game, FieldControls controls) {
  Chase *race = &game->pursuit.race;
  ActorFrame *frame = &game->pursuit.frame;
  frame->count = 0;
  unsigned held = controls.directions;
  if(!held) {
    Facing d = controls.direction;
    held = chase_directions(d == FACE_RIGHT, d == FACE_LEFT, d == FACE_DOWN, d == FACE_UP);
  }
  if(!tick_chase(race, &dodoria_chase, &game->battle.rng, held, frame)) return false;
  if(race->frame < CHASE_FRAMES) return true;
  DialogueState view = {.heroes=game->battle.party.heroes};
  if(!finish_chase(race, &view, game->flags, NULL, NULL) ||
     !arrive(game, (Arrival){9,view.arrival,FACE_UP}, -1)) return false;
  game->field.camera.position = view.camera;
  game->pursuit.active = false;
  return true;
}

/* Field counters are paused during the black screen. The palette
 * and player restart together, before the first accepted direction. */
static bool step_map_return(FieldGame *game, FieldControls controls) {
  unsigned elapsed = game->returnFrame;
  PlayerMotion *player = &game->field.player;
  unsigned ready = game->enteringTrainingCave ? TRAINING_CAVE_READY :
                   game->returnFromSave ? SAVE_MAP_READY :
                   game->returnFromTraining ? TRAINING_ROOM_READY : MAP_RETURN_FRAMES;
  if(elapsed < ready) game->returnHeld = controls.direction;
  bool steer = controls.direction != FACE_NONE && controls.direction != game->returnHeld;
  bool resume = steer || controls.interact || controls.toggleFlight || controls.cards ||
                controls.flight.slow || controls.flight.boost || controls.menu || controls.autoFight;
  if(!player->flying) resume |= !game->returnFromSave || controls.direction != FACE_NONE;
  bool skip = controls.leave && !game->enteringTrainingCave && !game->returnFromSave && !game->returnFromTraining;
  if(skip || (elapsed >= ready && (resume || controls.leave))) {
    if(game->returnFromSave || game->returnFromTraining) {
      game->mapCycle = 1+field_art_frame(game)%32;
      fill_terrain_window(&game->mapWindow,&game->terrain.map,game->field.camera.position);
    } else {
      game->mapCycle = 0;
      animate_map_water(&game->background,game->objects.map,8);
    }
    game->returnFromSave = game->returnFromTraining = game->enteringTrainingCave = false;
    game->returnFrame = 0;
    return false;
  }
  if(controls.direction == FACE_NONE) game->returnHeld = FACE_NONE;
  game->returnFrame++;
  if(elapsed < MAP_RELOAD_FRAMES) return true;
  unsigned age = elapsed-MAP_RELOAD_FRAMES;
  if(age%8 == 0) animate_map_water(&game->background,game->objects.map,age);
  /* The invasion is still displaying the chapter reveal. Keep the
   * chapter clock separate from the ordinary field wait loop. */
  if(!invasion_event(game) && !namek_arrival(game)) {
    advance_wait(&game->battle.rng);
    /* Piccolo and Gohan start on pose tick zero at the first visible frame. */
    if(age || !game->enteringTrainingCave) game->tick++;
  }
  game->pose = player->flying ? field_pose(POSE_HOVER,player->facing,age/8%2)
                              : field_pose(POSE_WALK,player->facing,0);
  return true;
}

static bool picked_slot(const BattlePrompt *p, unsigned slot) {
  for(unsigned i = 0; i < p->chosen; i++) if(p->order[i] == slot) return true;
  return false;
}

static unsigned next_member(const Hero *heroes, const BattlePrompt *p, unsigned slot,
                            bool backwards) {
  for(unsigned j = 0; j < ALLY_SLOTS; j++) {
    slot = (slot+(backwards ? ALLY_SLOTS-1 : 1))%ALLY_SLOTS;
    if(heroes[slot].active && !picked_slot(p,slot)) return slot;
  }
  return ALLY_SLOTS;
}

StatusParty status_party(const FieldBattle *b) {
  if(b->encounter.phase != NO_BATTLE)
    return (StatusParty){b->encounter.heroes,b->encounter.rules,&b->encounter};
  return (StatusParty){b->party.heroes,battle_rules(&b->rules),NULL};
}

static void close_field_menu(FieldGame *game) {
  game->fieldMenu = false;
  game->battle.prompt = (BattlePrompt){0};
}

/* The command boxes clear before the portraits and background shade. */
static void close_field_settings(FieldGame *game) {
  memcpy(game->menuPortraits,game->battle.party.heroes,sizeof game->menuPortraits);
  game->previousMenu = game->battle.prompt;
  game->settingsExit = 1;
  close_field_menu(game);
}

static bool step_stats(FieldGame *game, const FieldControls *key, bool moved) {
  BattlePrompt *p = &game->battle.prompt;
  StatusParty party = status_party(&game->battle);
  bool close = !party.battle && key->autoFight;
  if(game->fieldMenu && (key->leave || key->interact)) game->previousMenu = *p;
  p->age++;
  if(key->leave || close) {
    game->soundCue = party.battle ? CUE_CONFIRM : CUE_RESCUE;
    if(!close && p->step == FIGHTER_STATS)
      *p = (BattlePrompt){.step=VIEW_STATS,.cursor=p->actor,.returning=true};
    else if(game->fieldMenu && !close) {
      game->menuHold = STATS_RETURN_MENU;
      *p = (BattlePrompt){.step=FIELD_SETTINGS,.cursor=1,.age=2,.returning=true,.delay=25};
    } else if(party.battle) *p = (BattlePrompt){.step=BATTLE_MENU};
    else close_field_menu(game);
    return true;
  }
  if(key->interact) {
    if(p->step == VIEW_STATS) {
      if(!party.heroes[p->cursor].active) {
        if(game->fieldMenu) game->soundCue = CUE_CONFIRM;
        return true;
      }
      *p = (BattlePrompt){.step=FIGHTER_STATS,.actor=p->cursor};
    } else if(party.battle) *p = (BattlePrompt){.step=BATTLE_MENU};
    else {
      if(game->fieldMenu) game->settingsExit = STATS_RETURN_MAP;
      close_field_menu(game);
    }
    game->soundCue = CUE_CONFIRM;
    return true;
  }
  if(!moved) return true;
  bool vertical = key->direction == FACE_UP || key->direction == FACE_DOWN;
  if(p->step == VIEW_STATS) {
    p->cursor = status_neighbor(p->cursor,vertical,key->direction == FACE_UP || key->direction == FACE_LEFT);
  } else {
    if(!vertical) return true;
    const MoveList *moves = status_moves(&party,p->actor);
    unsigned rows = 0;
    while(technique_index(moves,rows)) rows++;
    if(rows < 2) return true;
    p->cursor = (p->cursor+(key->direction == FACE_UP ? rows-1 : 1))%rows;
  }
  p->cursorTick = p->age;
  game->soundCue = CUE_MOVE;
  return true;
}

static bool battle_settings(FieldGame *game, const FieldControls *key) {
  FieldBattle *b = &game->battle;
  BattlePrompt *p = &b->prompt;
  bool moved = key->direction != FACE_NONE && key->direction != b->held;
  b->held = key->direction;
  if(p->step == VIEW_STATS || p->step == FIGHTER_STATS) return step_stats(game,key,moved);
  p->age++;
  const Hero *heroes = status_party(b).heroes;
  if(key->leave) {
    if(p->step == BATTLE_MENU) *p = (BattlePrompt){.step=BATTLE_OPTIONS,.cursor=3};
    else if(p->step == SET_ORDER && p->chosen) {
      /* Restore the most recent name without moving the current cursor. */
      p->chosen--;
    } else if(p->step == CONFIRM_ORDER) {
      /* $01:9487 undoes the automatic final slot and the preceding choice. */
      p->step = SET_ORDER;
      p->cursor = p->order[p->chosen-1];
      p->chosen = p->chosen > 1 ? p->chosen-2 : 0;
      p->returning = true;
      p->age = 10;
      p->cursorTick = 0;
    } else {
      unsigned choice = p->step == SET_SPEED ? 2 : p->step == SET_ORDER ? 1 : 0;
      if(game->fieldMenu && (p->step == SET_ORDER || p->step == SET_SPEED)) {
        game->previousMenu = *p;
        game->menuHold = 4;
      }
      *p = game->fieldMenu ? (BattlePrompt){.step=FIELD_SETTINGS,.cursor=choice+1,.age=2,.returning=true}
                           : (BattlePrompt){.step=BATTLE_MENU,.cursor=choice};
    }
    game->soundCue = CUE_RESCUE;
    return true;
  }
  bool horizontal = p->step == SET_SPEED;
  bool backwards = key->direction == (horizontal ? FACE_LEFT : FACE_UP);
  if(moved && (backwards || key->direction == (horizontal ? FACE_RIGHT : FACE_DOWN))) {
    p->cursorTick = p->age;
    if(p->step == SET_ORDER)
      p->cursor = next_member(heroes,p,p->cursor,backwards);
    else {
      unsigned count = horizontal ? 5 : p->step == BATTLE_MENU ? 3 : 2;
      p->cursor = (p->cursor+(backwards ? count-1 : 1))%count;
    }
    game->soundCue = CUE_MOVE;
  }
  if(!key->interact) return true;
  game->soundCue = CUE_CONFIRM;
  if(p->step == BATTLE_MENU) {
    if(p->cursor == 2) *p = (BattlePrompt){.step=SET_SPEED,.cursor=game->messageSpeed};
    else {
      *p = (BattlePrompt){.step=p->cursor ? SET_ORDER : VIEW_STATS};
      p->cursor = next_member(heroes,p,ALLY_SLOTS-1,false);
    }
  } else if(p->step == SET_SPEED) {
    game->messageSpeed = p->cursor;
    if(game->fieldMenu) {
      close_field_settings(game);
    } else *p = (BattlePrompt){.step=BATTLE_MENU,.cursor=2};
  } else if(p->step == SET_ORDER) {
    p->cursorTick = p->age;
    p->order[p->chosen++] = p->cursor;
    p->cursor = next_member(heroes,p,p->cursor,false);
    /* The final remaining fighter is appended automatically. */
    if(p->cursor < ALLY_SLOTS && next_member(heroes,p,p->cursor,false) == p->cursor) {
      p->order[p->chosen++] = p->cursor;
      p->cursor = ALLY_SLOTS;
    }
    if(p->cursor == ALLY_SLOTS) {
      p->step = CONFIRM_ORDER;
      p->age = p->cursorTick = 0;
      p->cursor = 0;
    }
  } else if(p->cursor) {
    if(game->fieldMenu) {
      game->previousMenu = *p;
      game->menuHold = 7;
    }
    *p = (BattlePrompt){.step=SET_ORDER,.age=3,.returning=true};
    p->cursor = next_member(heroes,p,ALLY_SLOTS-1,false);
  } else {
    if(game->fieldMenu) {
      memcpy(game->menuPortraits,b->party.heroes,sizeof game->menuPortraits);
      if(!reorder_field_party(&b->party,p->order)) return false;
      game->previousMenu = *p;
      game->settingsExit = 2;
      close_field_menu(game);
      return true;
    }
    if(!reorder_party(&b->encounter,&b->party,p->order)) return false;
    b->canUndo = false;
    *p = (BattlePrompt){.step=BATTLE_MENU,.cursor=1};
  }
  return true;
}

static bool flight_allowed(const FieldGame *game) {
  return map_allows_flight(game->objects.map,game->building >= 0);
}

/* The host reports persistence in the same tick. Only acknowledge a
 * committed save. A cancelled overwrite or failed write keeps the slot. */
void finish_field_save(FieldGame *game, bool success) {
  if(!game->saveRequest) return;
  game->fieldMenu = true;
  if(success) game->menuHold = 1;
  game->battle.prompt = (BattlePrompt){
    .step=success ? SAVE_COMPLETE : CHOOSE_SAVE_SLOT, .cursor=game->saveRequest-1, .age=success ? 0 : 9
  };
  game->saveRequest = 0;
}

/* The map clock runs at half speed during the command window setup.
 * Once the window is visible, the water palette stays fixed until the
 * command completes. Movement and encounters are paused throughout. */
static void command_clock(FieldGame *game, unsigned age) {
  if(game->objects.map == 3) {
    if(age >= COMMAND_DIM || !(age&1)) game->tick++;
  }
  /* Indoor walkers keep moving except during the initial dimming pass. */
  if(game->building >= 0 && age && age != COMMAND_DIM) game->tick++;
  if(!game->mapCycle || (age < COMMAND_DIM && (age&1))) return;
  game->mapCycle = 1+game->mapCycle%32;
  unsigned phase = field_art_frame(game);
  if(age < COMMAND_DIM)
    animate_map_water(&game->background,game->objects.map,phase);
  if(game->field.player.flying)
    game->pose = field_pose(POSE_HOVER,game->field.player.facing,phase/8%2);
}

/* Block 74 omits Fly wherever takeoff is unavailable. Flying replaces the first
 * three outdoor commands with Land. */
FieldCommandMenu field_command_menu(const FieldGame *game) {
  if(game->field.player.flying) return (FieldCommandMenu){FLY_WINDOW,FLY_LABELS,3};
  if(!flight_allowed(game)) return (FieldCommandMenu){INDOOR_WINDOW,INDOOR_LABELS,4};
  return (FieldCommandMenu){WALK_WINDOW,WALK_LABELS,5};
}

static bool open_field_inventory(FieldGame *game, Facing held, unsigned age) {
  if(!refresh_card_permissions(&game->inventory,false,0)) return false;
  close_field_menu(game);
  game->bag.fromMenu = true;
  game->bag.redraw = LIST_READY;
  game->bag.refreshTicks = 1;
  game->bag.closingTicks = 0;
  game->bag.listDelay = 12-age;
  game->bag.movedCursor = false;
  game->bag.cursorAge = age;
  game->bag.mode = BAG_BROWSE;
  game->bag.slot = 0;
  game->bag.held = held;
  return true;
}

/* The pending award stays at the same script position while bank 3
 * explains the capacity limit. Only a successful replacement retries it. */
static bool capsule_page(ConversationView *talk, CapsulePage page) {
  DialogueCue cue = {.kind=DIALOGUE_TEXT,.value=page,.text=message_text(3,page)};
  talk->search.page = page;
  talk->search.age = talk->search.closeAge = 0;
  talk->search.opening = talk->search.acknowledged = false;
  talk->search.first = page == CAPSULE_WARNING ? 11 : page == BAG_QUESTION ? 9 : 8;
  talk->search.fast = UINT32_MAX;
  talk->selection = 0;
  talk->held = FACE_NONE;
  return dialogue_message(&talk->message,&cue,3,&talk->encoded);
}

/* Separate the flag written by the search from the action that opens
 * the capsule and the later inventory update after confirmation. */
static bool step_search_message(FieldGame *game, FieldControls key) {
  ConversationView *talk = &game->talk;
  command_clock(game,COMMAND_CURSOR);
  if(!game->mapCycle && game->building < 0) game->tick++;
  unsigned age = ++talk->search.age;
  if(talk->search.opening && age == SEARCH_OPEN) return show_page(game);
  if(talk->search.acknowledged) {
    unsigned elapsed = ++talk->search.closeAge;
    if(talk->search.page == BAG_QUESTION) {
      if(talk->selection) return capsule_page(talk,CARD_DECLINED);
      /* The outgoing question remains on screen while the list loads. */
      if(elapsed == 10) {
        talk->search.active = talk->search.acknowledged = talk->visible = false;
        talk->search.replacing = true;
        return open_field_inventory(game,key.direction,9);
      }
      return true;
    }
    if(elapsed == SEARCH_ACCEPT && talk->search.page == SEARCH_RESULT) {
      if(!show_page(game)) return false;
      if(talk->prompt == REPLACE_CARD) return capsule_page(talk,CAPSULE_WARNING);
    }
    unsigned close = talk->search.page == CARD_DECLINED ? 9u : SEARCH_CLOSE+(talk->search.opening ? 1u : 0u);
    if(elapsed == close) {
      talk->visible = false;
      talk->search.active = false;
      close_field_menu(game);
      game->commandClosing = true;
    }
    return true;
  }
  bool confirm = key.interact || key.menu;
  bool question = talk->search.page == BAG_QUESTION;
  if(!confirm && !question) return true;
  unsigned first = talk->search.first;
  if(age < first) return true;
  TextPage page = {0};
  unsigned ticks = print_text_speed(&page,talk->message,talk->inserts,age-first,
                                    talk->search.fast,game->messageSpeed);
  if(!ticks) return false;
  if(age-first < ticks) {
    if(confirm && talk->search.fast == UINT32_MAX) talk->search.fast = age-first;
  } else if(question) {
    if(!(field_art_frame(game)%8)) talk->search.displayedRow = talk->selection;
    if(key.direction != talk->held && (key.direction == FACE_UP || key.direction == FACE_DOWN)) {
      talk->selection ^= 1;
      game->soundCue = CUE_MOVE;
    }
    talk->held = key.direction;
    if(!confirm && !key.leave) return true;
    game->soundCue = CUE_CONFIRM;
    /* Even a custom save with only protected cards must have a way out. */
    bool canDiscard = false;
    for(unsigned i = 0; i < game->inventory.count; i++)
      if(!(game->inventory.cards[i].attributes & CARD_PROTECTED)) canDiscard = true;
    if(key.leave || !canDiscard) talk->selection = 1;
    talk->search.acknowledged = true;
  } else if(talk->search.page == CAPSULE_WARNING) {
    game->soundCue = CUE_CONFIRM;
    return capsule_page(talk,BAG_QUESTION);
  } else {
    talk->search.acknowledged = true;
    game->soundCue = CUE_CONFIRM;
  }
  return true;
}

static bool resume_capsule_search(FieldGame *game, Facing held) {
  /* Returning from a reusable tool such as the radar frees no slot. */
  if(game->inventory.count == SUPPORT_CAPACITY) {
    if(game->bag.mode == BAG_CLOSED) return open_field_inventory(game,held,9);
    return true;
  }
  game->talk.search.replacing = false;
  game->talk.prompt = READING;
  if(!show_page(game)) return false;
  if(game->bag.mode == BAG_BROWSE) game->bag.mode = BAG_CLOSED;
  if(game->bag.redraw == DROP_CARD || game->bag.target.closing) {
    /* A pending award keeps the map dim for one more sprite update. */
    game->commandClosing = false;
    game->bag.redraw = LIST_READY;
    game->talk.search.closing = game->fieldMenu = true;
    game->battle.prompt = (BattlePrompt){.step=FIELD_COMMANDS,.age=COMMAND_CURSOR};
  }
  return true;
}

/* The old box stays in video memory while the menu beneath it is redrawn. */
static void back_from_settings_page(FieldGame *game) {
  BattlePrompt *p = &game->battle.prompt;
  game->previousMenu = *p;
  if(p->step == CHOOSE_SAVE_SLOT) {
    game->menuHold = 6;
    *p = (BattlePrompt){.step=CONFIRM_SAVE,.age=2,.returning=true};
  } else {
    game->menuHold = 4;
    *p = (BattlePrompt){.step=FIELD_SETTINGS,.cursor=p->step == VIEW_HAND ? 0 : 4,.age=2,.returning=true};
  }
}

/* The Talk command keeps the dimmed map and party header on screen.
 * One upload per page pauses Piccolo's animation and the text cursor. */
static bool step_sparring_talk(FieldGame *game, bool confirm) {
  ConversationView *talk = &game->talk;
  unsigned age = ++talk->sparring.age;
  unsigned first = talk->sparring.first;
  unsigned transfer = first-(first == SPAR_MESSAGE ? 2 : 1);
  if(age < SPAR_BLACK && talk->sparring.closing) game->tick++;
  else if(!talk->sparring.closing && age != transfer) game->tick++;
  if(talk->sparring.closing) {
    if(age >= SPAR_BLACK) {
      if(age == SPAR_BLACK) close_field_menu(game);
      /* The loader pauses event 4 before the formation and card draws. */
      if(age > SPAR_LOAD && age <= SPAR_LOAD+SPAR_LOAD_FRAMES) return true;
      if(!step_field_event(game)) return false;
      if(game->battle.encounter.phase != NO_BATTLE) {
        talk->sparring.active = false;
        /* The event has already consumed part of the black loading interval. */
        game->battle.arrival = (EncounterArrival){
          .active=true,.tick=ENCOUNTER_SKY+age-SPAR_SKY,.sparring=true
        };
      }
    }
    return true;
  }
  if(talk->sparring.pending) confirm = true;
  if(!confirm || age < first) return true;
  TextPage page = {0};
  unsigned tick = age-first;
  unsigned duration = print_text_speed(&page,talk->sparring.line,talk->inserts,tick,
                                       talk->sparring.fast,game->messageSpeed);
  if(!duration) return false;
  if(tick < duration) {
    if(talk->sparring.fast == UINT32_MAX) talk->sparring.fast = tick;
    return true;
  }
  if(!talk->sparring.pending) game->soundCue = CUE_CONFIRM;
  bool more = talk->more;
  if(more && !talk->sparring.pending) {
    talk->sparring.pending = true;
    return true;
  }
  talk->sparring.pending = false;
  size_t offset = more ? talk->offset : 0;
  if(!show_page(game)) return false;
  talk->sparring.age = 0;
  talk->sparring.opening = false;
  talk->sparring.fast = UINT32_MAX;
  talk->sparring.first = more ? SPAR_PAGE : SPAR_MESSAGE;
  talk->sparring.closing = !talk->visible;
  talk->sparring.line = talk->message;
  if(offset > talk->message.source.size) return false;
  talk->sparring.line.source.data += offset;
  talk->sparring.line.source.size -= offset;
  return true;
}

static bool field_commands(FieldGame *game, const FieldControls *key) {
  FieldBattle *b = &game->battle;
  BattlePrompt *p = &b->prompt;
  FieldCommandMenu root = field_command_menu(game);
  if(key->menu) {
    close_field_menu(game);
    return true;
  }
  if(p->step == SAVE_COMPLETE) {
    p->age++;
    if(key->interact) {
      game->soundCue = CUE_CONFIRM;
      close_field_settings(game);
    }
    return true;
  }
  if(p->step == VIEW_STATS || p->step == FIGHTER_STATS || p->step == SET_ORDER ||
     p->step == CONFIRM_ORDER || p->step == SET_SPEED) return battle_settings(game,key);
  p->age++;
  if(p->step == FIELD_COMMANDS) {
    command_clock(game,p->age);
    if(p->age > COMMAND_DIM && game->previousMenu.step == FIGHTER_STATS)
      game->previousMenu = (BattlePrompt){0};
    if(p->delay) p->delay--;
  }
  if(p->step == VIEW_HAND && p->age <= HAND_REVEAL_TICKS) return true;
  bool moved = b->held != key->direction;
  b->held = key->direction;
  if(key->leave) {
    game->soundCue = CUE_RESCUE;
    switch(p->step) {
      case FIELD_COMMANDS:
        game->commandClosing = p->age >= COMMAND_PORTRAITS;
        game->closingAfterSettings = p->returning;
        close_field_menu(game);
        break;
      case FIELD_SETTINGS:
        game->previousMenu = *p;
        game->menuHold = 2;
        *p = (BattlePrompt){.step=FIELD_COMMANDS,.cursor=root.rows-1,.age=COMMAND_WINDOW,.returning=true};
        break;
      case VIEW_HAND:
      case CONFIRM_SAVE:
      case CHOOSE_SAVE_SLOT: back_from_settings_page(game); break;
      default: close_field_menu(game); break;
    }
    return true;
  }
  if(p->step == VIEW_HAND) {
    if(key->interact) {
      game->soundCue = CUE_CONFIRM;
      close_field_settings(game);
    }
    return true;
  }
  if(moved && (key->direction == FACE_UP || key->direction == FACE_DOWN)) {
    unsigned count = p->step == CONFIRM_SAVE ? 2 : p->step == CHOOSE_SAVE_SLOT ? SAVE_SLOTS :
                     p->step == FIELD_COMMANDS ? root.rows : 5;
    p->cursor = (p->cursor+(key->direction == FACE_UP ? count-1 : 1))%count;
    p->cursorTick = p->age;
    game->soundCue = CUE_MOVE;
  }
  if(!key->interact) return true;
  game->soundCue = CUE_CONFIRM;
  if(p->step == FIELD_COMMANDS) {
    if(p->cursor == root.rows-1) {
      *p = (BattlePrompt){.step=FIELD_SETTINGS};
    } else if(p->cursor == root.rows-2) {
      if(!game->inventory.count) {
        game->soundCue = CUE_DENIED;
        return true;
      }
      return open_field_inventory(game,key->direction,0);
    } else if(game->field.player.flying || p->cursor == 2) {
      game->field.animation.pose = game->pose;
      if(flight_allowed(game) && select_flight(&game->field,&game->objects)) {
        game->flightMenuAge = FLIGHT_MENU_START;
        close_field_menu(game);
      }
      else game->soundCue = CUE_DENIED;
    } else {
      bool search = p->cursor == 1;
      if(!search && game->objects.map == 3 && p->age > COMMAND_CURSOR) {
        if(!talk_nearby(game,TALK_ONLY)) return false;
        ConversationView *talk = &game->talk;
        if(talk->visible && talk->cursor.script == 169) {
          p->age--;
          talk->sparring.active = talk->sparring.opening = true;
          talk->sparring.line = talk->message;
          talk->sparring.first = SPAR_OPEN;
          talk->sparring.fast = UINT32_MAX;
        } else close_field_menu(game);
        return true;
      }
      if(!search && game->objects.map == 9 && p->age > COMMAND_CURSOR) {
        if(!talk_nearby(game,TALK_ONLY)) return false;
        if(game->talk.visible && game->talk.cursor.script == CARGO_PLEA && (game->flags[3]&16)) {
          memset(&game->aid,0,sizeof game->aid);
          game->aid.active = true;
          memcpy(game->menuPortraits,game->battle.party.heroes,sizeof game->menuPortraits);
          game->aid.clock = field_art_frame(game) - game->menuPortraits[6].active;
          game->aid.firstGlyph = game->messageSpeed < 2 ? 13 : 14;
          game->aid.fast = UINT32_MAX;
          game->talk.commandHold = 3;
        } else close_field_menu(game);
        return true;
      }
      if(!search && (game->building == 7 || game->building == 8) && p->age > COMMAND_CURSOR) {
        if(!talk_nearby(game,TALK_ONLY)) return false;
        if(game->talk.visible && game->talk.service == CARD_SHOP) {
          game->talk.commandHold = 3;
        } else if(game->talk.visible && game->talk.service == TRAINING_HOUSE) {
          /* Keep the last cursor on screen during the welcome delay. */
          p->age--;
          game->talk.commandHold = 11;
        } else close_field_menu(game);
        return true;
      }
      if(search && p->age > COMMAND_CURSOR) {
        if(!talk_nearby(game,SEARCH_ONLY)) return false;
        if(!game->talk.search.active) close_field_menu(game);
        return true;
      }
      close_field_menu(game);
      return talk_nearby(game,search ? SEARCH_ONLY : TALK_ONLY);
    }
  } else if(p->step == FIELD_SETTINGS) {
    switch(p->cursor) {
      case 0: *p = (BattlePrompt){.step=VIEW_HAND}; break;
      case 1:
        game->previousMenu = *p;
        *p = (BattlePrompt){.step=VIEW_STATS};
        break;
      case 2:
        *p = (BattlePrompt){.step=SET_ORDER};
        p->cursor = next_member(b->party.heroes,p,ALLY_SLOTS-1,false);
        break;
      case 3: *p = (BattlePrompt){.step=SET_SPEED,.cursor=game->messageSpeed}; break;
      case 4:
        if(game->building >= 0) game->soundCue = CUE_DENIED;
        else *p = (BattlePrompt){.step=CONFIRM_SAVE};
        break;
    }
  } else if(p->step == CONFIRM_SAVE) {
    if(p->cursor) back_from_settings_page(game);
    else *p = (BattlePrompt){.step=CHOOSE_SAVE_SLOT};
  } else if(p->step == CHOOSE_SAVE_SLOT) {
    game->previousMenu = *p;
    game->saveRequest = 1+p->cursor;
    close_field_menu(game);
  }
  return true;
}

/* Rev 1 polling budgets in master clocks, excluding display work.
 * The eight-frame cursor cycle has a preparation frame and a redraw.
 * Commands update a frame earlier than the card cursor. */
typedef struct {
  unsigned cycle, normal, prepare, redraw;
} MenuPollRate;

/* The measured command cycles differ by about one CPU cycle when
 * the load ends before the first store instead of after it. */
static const MenuPollRate earlyCommandRate = {2158420,272201,270141,7};
static const MenuPollRate commandRate = {2158428,272201,270141,7};
static const MenuPollRate cardRate = {2146520,270611,269375,8};

static unsigned menu_clocks(unsigned age, MenuPollRate rate) {
  unsigned frame = (age-1)%8+1;
  if(frame == (rate.redraw == 1 ? 8 : rate.redraw-1)) return rate.prepare;
  if(frame == rate.redraw) return rate.cycle-6*rate.normal-rate.prepare;
  return rate.normal;
}

/* The cave messages and menu use the same wait loop as the lesson.
 * Count complete cursor cycles and the last partial cycle when the
 * player confirms. Phase is the clock inside the first wait on entry.
 * A message blinks on the first frame, a command on the seventh. */
static void poll_window(RandomStreams *rng, unsigned age, unsigned phase, MenuPollRate rate) {
  uint64_t clocks = (uint64_t)(age/8)*rate.cycle;
  for(unsigned i = 1; i <= age%8; i++) clocks += menu_clocks(i,rate);
  advance_wait_clocks(rng,&phase,clocks);
}

/* Some transfers end between the first and second random stores. */
static void transfer_wait(RandomStreams *rng, unsigned first, unsigned second) {
  unsigned pairs = first < second/2 ? first : second/2;
  advance_waits(rng,pairs);
  for(unsigned i = pairs; i < first; i++) next_random(&rng->first);
  for(unsigned i = 2*pairs; i < second; i++) next_random(&rng->second);
}

static void sparring_message_wait(RandomStreams *rng, const EncounterArrival *arrival) {
  if(arrival->tick == arrival->reveal) {
    unsigned elapsed = arrival->tick-ENCOUNTER_ALERT;
    /* First confirm is accepted eight frames into the alert. */
    advance_waits(rng,15482);
    if(elapsed == 8) return;
    advance_waits(rng,307);
    if(elapsed == 9) return;
    transfer_wait(rng,307,612);
    poll_window(rng,elapsed-10,229,(MenuPollRate){2498909,314638,313414,1});
  } else if(arrival->tick == arrival->dismiss) {
    unsigned elapsed = arrival->tick-arrival->reveal;
    /* The second line permits confirmation before the printer stops. */
    transfer_wait(rng,8031,16061);
    if(elapsed < 39) {
      advance_waits(rng,(elapsed-30)*2380/9);
      return;
    }
    advance_waits(rng,2380);
    poll_window(rng,elapsed-39,740,(MenuPollRate){2164224,272803,271639,5});
  } else if(!arrival->active) advance_waits(rng,5632);
}

static void sparring_command_wait(FieldBattle *battle) {
  RandomStreams *rng = &battle->rng;
  BattlePrompt *p = &battle->prompt;
  bool returning = battle->encounter.roundCounter != 0;
  /* The initial announcement and a refill end at different points
   * in the wait loop. Keep the phase and transfer counts together. */
  typedef struct { unsigned phase, first, second; } Transfer;
  static const struct {
    MenuPollRate rate;
    Transfer opening, refill;
  } window[] = {
    [BATTLE_OPTIONS] = {{2144893,270511,268440,7},{189,1002,2003},{345,985,1970}},
    [FIGHT_MODE]     = {{2152045,271402,269343,7},{424,986,1971},{576,986,1973}},
    [PICK_FIGHTER]   = {{2006016,253269,250213,7},{539,2647,5295},{0,2647,5295}},
    [PICK_CARD]      = {{2004929,252910,251650,8},{850,860,1719},{144,859,1718}},
    [PICK_TECHNIQUE] = {{2012284,253980,251840,7},{385,2972,5945},{385,2972,5945}},
    [PICK_TARGET]    = {{2014592,254220,252137,7},{828,1869,3739},{405,1870,3740}}
  };
  unsigned step = p->step;
  if(step >= sizeof window/sizeof window[0] || !window[step].rate.cycle) return;
  Transfer transfer = returning ? window[step].refill : window[step].opening;
  MenuPollRate rate = window[step].rate;
  if(returning && step == PICK_FIGHTER) rate = (MenuPollRate){2005980,253229,250436,7};
  /* A cursor redraw during the transfer shortens the wait. */
  if(step == BATTLE_OPTIONS) {
    if(!p->delay) p->redrawOnConfirm = (p->age+1)%8 == rate.redraw;
    if(p->delay && !p->redrawOnConfirm) transfer = window[step].opening;
  }
  if(step == PICK_CARD && p->next == PICK_TECHNIQUE && p->delay)
    transfer = (Transfer){0,1091,2180};
  if(step == PICK_CARD && returning && !p->redrawOnConfirm)
    transfer.phase = 526;
  if(step == PICK_TARGET && battle->encounter.menu.pendingMove) transfer.phase = 473;
  if(!p->delay) poll_window(rng,p->age,transfer.phase,rate);
  else if(p->delay == 1) transfer_wait(rng,transfer.first,transfer.second);
}

static void lesson_wait(FieldGame *game, uint64_t clocks) {
  advance_wait_clocks(&game->battle.rng,&game->event.lesson.waitPhase,clocks);
}

/* A selection stays visible until its replacement window has been drawn.
 * Combat only starts processing input when the player picks a fighter. */
static bool opening_command(FieldGame *game, FieldControls *key) {
  FieldBattle *b = &game->battle;
  BattlePrompt *p = &b->prompt;
  p->age++;
  if(p->step == SLIDE_HAND) {
    /* The next portrait loads over four frames. At the end of the
     * round the screen blanks while the attack art loads instead. */
    bool last = b->encounter.phase == TAKING_TURNS;
    unsigned load = attack_load_frames(b);
    if(p->age < p->slideEnd+(last ? load : 4)) return true;
    if(last && b->arrival.sparring) {
      /* A 13-frame shift costs about 3065.5 waits for each card
       * to the right of the selected one. The arena upload is fixed. */
      unsigned shifts = b->encounter.hand.count-p->card;
      unsigned start = b->encounter.menu.moveIndices[p->actor] ? 1739 : b->encounter.roundCounter ? 1740 : 1989;
      unsigned waits = start+(6131*shifts)/2+326;
      transfer_wait(&b->rng,waits,2*waits-(b->encounter.roundCounter != 0));
    }
    *p = (BattlePrompt){.step=last ? PROMPT_CLOSED : PICK_FIGHTER};
    if(!last) return true;
    *key = (FieldControls){.direction=FACE_NONE,.interact=true};
    return false;
  }
  bool lesson = b->encounter.group == 26;
  if(b->arrival.sparring && (key->interact || p->delay))
    sparring_command_wait(b);
  if(p->lessonReturn && p->age < LESSON_RESUME) return true;
  /* Input waits keep both streams running between commands. */
  if(lesson && !game->event.lesson.exit && !p->delay && !key->autoFight &&
     (!key->interact || p->step == BATTLE_OPTIONS)) {
    unsigned age = p->age;
    if(p->step == BATTLE_OPTIONS || p->step == PICK_CARD) {
      MenuPollRate rate = cardRate;
      if(p->step == BATTLE_OPTIONS)
        rate = game->event.lesson.earlyPoll ? earlyCommandRate : commandRate;
      lesson_wait(game,menu_clocks(age,rate));
    } else advance_waits(&b->rng,264);
  }
  if(lesson && game->event.lesson.exit) {
    /* The menu fades first, then the map loads under forced blank. */
    if(++game->event.lesson.exit < LESSON_RETURN) return true;
    game->returnFrame = 1;
    b->encounter.phase = PARTY_ESCAPED;
    *p = (BattlePrompt){0};
    *key = (FieldControls){.direction=FACE_NONE,.interact=true};
    return false;
  }
  if(lesson && !key->autoFight) {
    if(p->step == QUIT_LESSON) {
      if(key->direction != b->held && (key->direction == FACE_UP || key->direction == FACE_DOWN))
        p->cursor ^= 1;
      b->held = key->direction;
      if(key->leave || (key->interact && p->cursor))
        *p = (BattlePrompt){.step=BATTLE_OPTIONS,.cursor=OPTION_RUN};
      else if(key->interact) {
        game->event.lesson.exit = 1;
        game->soundCue = CUE_CONFIRM;
      }
      return true;
    }
    if(key->escape) {
      *p = (BattlePrompt){.step=QUIT_LESSON};
      return true;
    }
    if(key->leave && p->step == PICK_CARD) {
      *p = (BattlePrompt){.step=BATTLE_OPTIONS};
      return true;
    }
  }
  if(key->cards && (game->training.trainingMatch || lesson)) return true;
  if(key->autoFight || key->escape || key->cards) {
    p->step = PROMPT_CLOSED;
    return false;
  }
  /* A direction can arrive during the last two frames of the
   * fighter window. The card cursor responds two frames later. */
  if((p->step == PICK_CARD && !p->delay) ||
     (p->step == PICK_FIGHTER && p->delay && p->delay <= 2)) {
    if(p->moveDelay && (!--p->moveDelay || key->interact)) {
      p->moveDelay = 0;
      key->direction = p->direction;
      b->held = FACE_NONE;
    } else if(key->direction != FACE_NONE && key->direction != b->held) {
      b->held = p->direction = key->direction;
      p->moveDelay = 2;
      if(!key->interact && !key->leave && !p->delay) return true;
    }
  }
  if(p->delay) {
    if(!--p->delay) {
      if(lesson && p->next == PICK_CARD) lesson_wait(game,2377868);
      p->step = p->next;
      p->age = p->cursor = 0;
      if(p->step == SLIDE_HAND) {
        *key = (FieldControls){.direction=FACE_NONE,.interact=true};
        return false;
      }
    }
    return true;
  }
  bool moved = key->direction != FACE_NONE && key->direction != b->held;
  b->held = key->direction;
  if(p->step == CARD_EFFECT || p->step == PICK_TARGET) {
    if(key->leave) {
      *p = (BattlePrompt){.step=PICK_FIGHTER};
      return false;
    }
    if(key->interact) {
      p->next = SLIDE_HAND;
      p->delay = 11;
      return true;
    }
    if(!moved || p->step == CARD_EFFECT) return true;
    b->held = FACE_NONE;
    return false;
  }
  if(p->step == PICK_TECHNIQUE) {
    if(key->leave) *p = (BattlePrompt){.step=PICK_FIGHTER};
    if(moved) b->held = FACE_NONE;
    /* The highlight and cost are redrawn two frames after input.
     * Keep the combat cursor responsive to a quick confirmation. */
    if(moved || key->interact) {
      p->cursor = b->encounter.menu.cursor;
      p->cursorTick = p->age+2;
    }
    return !moved && !key->leave && !key->interact;
  }
  if(p->step == PICK_FIGHTER || p->step == PICK_CARD) {
    if(key->leave && p->step == PICK_FIGHTER) {
      *p = (BattlePrompt){.step=FIGHT_MODE};
      return true;
    }
    if(!moved && !key->interact && !key->leave) return true;
    if(moved) b->held = FACE_NONE;
    if(p->step == PICK_CARD && key->interact) return false;
    if(p->step == PICK_CARD && key->leave) *p = (BattlePrompt){.step=PICK_FIGHTER};
    else if(key->interact) {
      p->next = PICK_CARD;
      p->delay = 11;
    }
    return false;
  }
  if(key->leave) {
    *p = (BattlePrompt){.step=BATTLE_OPTIONS};
    return true;
  }
  if(moved && (key->direction == FACE_DOWN || key->direction == FACE_UP)) {
    if(p->step == BATTLE_OPTIONS) {
      if(game->training.trainingMatch || lesson) {
        p->previousOption = p->cursor;
        p->cursorTick = p->age+1+lesson;
      }
      do {
        p->cursor = cycle_battle_option(p->cursor,key->direction == FACE_UP,!lesson && b->encounter.escapeLocked);
      } while((game->training.trainingMatch || lesson) && p->cursor == OPTION_CARDS);
    } else p->cursor ^= 1;
  }
  if(!key->interact) return true;
  if(lesson && p->step == BATTLE_OPTIONS && p->cursor != OPTION_MENU) {
    p->cursorTick = 0;
    p->next = p->cursor == OPTION_RUN ? QUIT_LESSON : PICK_CARD;
    p->delay = p->next == QUIT_LESSON ? LESSON_CONFIRM : LESSON_PICK;
    b->encounter.menu.cursor = 0;
    game->soundCue = CUE_CONFIRM;
    return true;
  }
  if(!p->cursor) {
    p->next = p->step == BATTLE_OPTIONS ? FIGHT_MODE : PICK_FIGHTER;
    p->delay = p->step == BATTLE_OPTIONS ? 4 : 6;
    return true;
  }
  key->interact = false;
  key->direction = FACE_NONE;
  if(p->step == FIGHT_MODE) key->autoFight = true;
  else if(p->cursor == 1) key->cards = true;
  else if(p->cursor == 2) key->escape = true;
  else {
    *p = (BattlePrompt){.step=BATTLE_MENU};
    game->soundCue = CUE_CONFIRM;
    return true;
  }
  p->step = PROMPT_CLOSED;
  return false;
}

/* A tap during printing accelerates the remaining text. Only the
 * next tap, after the cursor upload, can advance a page or trade. */
static bool step_merchant(FieldGame *game, FieldControls controls) {
  ConversationView *talk = &game->talk;
  game->tick++;
  if(talk->merchant.holdClock) talk->merchant.holdClock = false;
  else talk->merchant.clock++;
  if(talk->commandHold) {
    if(!--talk->commandHold) close_field_menu(game);
    return true;
  }
  if(talk->merchant.closing) {
    /* The balance and text clear together. The speaker and party
     * portraits disappear on separate sprite updates. */
    if(++talk->merchant.closeAge == 9u + (talk->cursor.script == 27 && !talk->merchant.fromList)) {
      talk->visible = false;
      game->commandClosing = true;
    }
    return true;
  }
  if(talk->merchant.emptyDelay) {
    if(!--talk->merchant.emptyDelay) {
      talk->prompt = READING;
      if(!show_page(game)) return false;
      talk->merchant.first = 3;
      talk->merchant.clock--;
    }
    return true;
  }
  if(talk->merchant.repeatDelay) {
    if(!--talk->merchant.repeatDelay) {
      /* $03:A7F5 backs up one entry when the sale emptied the
       * selected slot, including slot zero of a later page. */
      unsigned count = shop_cards(game)->count;
      if(!count) return shop_script(game,27);
      if(talk->cardSlot >= count) talk->cardSlot = count-1;
      talk->merchant.returning = true;
      return shop_script(game,talk->selling ? 69 : 80);
    }
    return true;
  }
  unsigned age = ++talk->merchant.age;
  if(talk->merchant.moveAge < 3) talk->merchant.moveAge++;
  if(!talk->merchant.ready) {
    unsigned first = talk->merchant.first;
    if(age < first) return true;
    TextPage page = {0};
    unsigned tick = age-first;
    unsigned duration = print_batched_text(&page,talk->message,talk->inserts,tick,
                                          talk->merchant.fast,game->messageSpeed);
    if(!duration) return false;
    unsigned delay = talk->prompt == READING ? 0 : talk->cursor.script == SOLD_CARD ? 16 : 8;
    if(talk->prompt == SHOP_LIST) {
      delay = 12;
      talk->merchant.priceAt = first+duration+12;
    }
    /* The receipt can finish on the cursor refresh itself. Its
     * first arrow then precedes the normal blink cycle by one tick. */
    bool receiptEdge = talk->cursor.script == BOUGHT_CARD && talk->cursor.position == 4 &&
                       tick == duration && talk->merchant.clock%8 == 7;
    if(receiptEdge) {
      talk->merchant.clock++;
      talk->merchant.holdClock = true;
    }
    if(tick < duration+delay+talk->merchant.clock%8) {
      if(controls.interact && tick < duration && talk->merchant.fast == UINT32_MAX)
        talk->merchant.fast = tick+1;
      return true;
    }
    talk->merchant.ready = true;
    talk->merchant.opening = talk->merchant.returning = false;
  }
  if(!(talk->merchant.clock%8))
    talk->merchant.displayedRow = talk->prompt == SHOP_TRADE ? talk->cursor.choice.row : talk->selection;
  if(controls.interact) game->soundCue = CUE_CONFIRM;
  else if(controls.leave && talk->prompt != READING) game->soundCue = CUE_RESCUE;
  if(talk->prompt == READING) {
    if(!controls.interact) return true;
    switch(talk->cursor.script) {
      case NO_CARD_SPACE: case NOT_ENOUGH_CREDITS: return shop_script(game,27);
      case PROTECTED_CARD: return shop_script(game,69);
      default:
        if(!show_page(game)) return false;
        if(!talk->visible) {
          talk->visible = talk->merchant.closing = true;
          talk->merchant.closeAge = 0;
        }
        return true;
    }
  }
  unsigned selection = talk->selection;
  if(!step_prompt(game,controls)) return false;
  if(!controls.interact && !controls.leave && selection != talk->selection)
    game->soundCue = CUE_MOVE;
  return true;
}

/* Cargo's plea, the recovery-card question and the injured pair's
 * response share a dimmed field. Story commands run between pages. */
static bool step_namek_aid(FieldGame *game, FieldControls key) {
  ConversationView *talk = &game->talk;
  game->aid.clock++;
  if(game->aid.phase == AID_RETURN) {
    game->aid.active = false;
    return true;
  }
  if(game->aid.phase == AID_CLOSING) {
    unsigned age = ++game->aid.age;
    bool saved = talk->cursor.script == AID_ACCEPTED;
    /* The award is written when the empty box closes. Recruitment
     * follows three ticks later, before the two walkers disappear. */
    if(age == 8) {
      if(!show_page(game)) return false;
      if(talk->visible) {
        game->aid.active = false; /* Standard bag replacement dialog. */
        return true;
      }
      game->event.delay = saved ? 2 : 4;
    }
    if(age > 8 && game->event.active && !step_field_event(game)) return false;
    if(saved && age == 11) game->event.delay = 5;
    if(age == (saved ? 23u : 19u)) game->aid.phase = AID_RETURN;
    return true;
  }
  if(!talk->visible) {
    if(!step_field_event(game)) return false;
    if(!game->event.active) game->aid.active = false;
    return true;
  }
  if(talk->prompt == RESCUE_CARD) {
    if(!step_prompt(game,key)) return false;
    if(game->soundCue == CUE_MOVE) game->aid.clock = 0;
    /* An unsuccessful offer leaves the grid blinking. */
    if(game->soundCue == CUE_CONFIRM && !(game->aid.clock%8)) {
      unsigned slot = talk->rescue.slot;
      talk->page.tiles[4+2*(slot%6/2)][7+9*(slot%2)] = 0x2927+((game->aid.clock/8)&1);
    }
    if(!talk->visible) {
      game->aid.offer = talk->page;
      game->event.delay = 4;
    }
    return true;
  }
  unsigned age = ++game->aid.age;
  /* The first reply pauses the walkers just after the new box appears. */
  if((game->aid.phase == AID_MESSAGE && talk->cursor.script == AID_ACCEPTED && age == 2) ||
     (game->aid.phase == AID_WINDOW && talk->cursor.bank == 2 && age == 10))
    game->aid.clock--;
  if(talk->commandHold) {
    if(!--talk->commandHold) close_field_menu(game);
    return true;
  }
  unsigned script = talk->cursor.script;
  if(!game->aid.ready) {
    unsigned first = game->aid.firstGlyph;
    if(age < first) return true;
    unsigned tick = age-first;
    TextPage progress = {0};
    unsigned duration = print_text_speed(&progress,talk->message,talk->inserts,tick,
                                         game->aid.fast,game->messageSpeed);
    if(!duration) return false;
    unsigned delay = script == AID_QUESTION ? 8 : 0;
    if(tick < duration+delay+game->aid.clock%8) {
      if(key.interact && tick < duration && game->aid.fast == UINT32_MAX)
        game->aid.fast = tick+1;
      return true;
    }
    game->aid.ready = true;
    if(script == AID_QUESTION && !show_page(game)) return false;
  }
  if(talk->prompt == RESCUE_OFFER) {
    if(!(game->aid.clock%8)) game->aid.row = talk->cursor.choice.row;
    unsigned row = talk->cursor.choice.row;
    if(!step_prompt(game,key)) return false;
    if(!talk->visible) {
      game->soundCue = CUE_CONFIRM;
      game->aid.answered = true;
      game->event.delay = 4;
    } else if(talk->cursor.choice.row != row) game->soundCue = CUE_MOVE;
    return true;
  }
  if(!key.interact) return true;
  game->soundCue = CUE_CONFIRM;
  if(talk->more) {
    /* A page turn pauses the walkers for one tick. The new speaker
     * appears before the previous line is erased. */
    game->aid.clock--;
    game->aid.previous = talk->face;
    if(!game->aid.grid) memset(game->aid.offer.tiles,0,10*sizeof talk->page.tiles[0]);
    memcpy(game->aid.offer.tiles+10,talk->page.tiles+10,
           (TEXT_ROWS-10)*sizeof talk->page.tiles[0]);
    if(talk->page.promptRow >= TEXT_ROWS || talk->page.promptColumn >= TEXT_COLUMNS) return false;
    game->aid.offer.tiles[talk->page.promptRow][talk->page.promptColumn] =
      0x2929+((game->aid.clock/8)&1);
    game->aid.phase = AID_PAGE;
    game->aid.firstGlyph = 3;
    game->aid.age = 0;
    game->aid.fast = UINT32_MAX;
    game->aid.ready = false;
    talk->message.source.data += talk->offset;
    talk->message.source.size -= talk->offset;
    talk->offset = 0;
    return show_page(game);
  }
  if(script == AID_REFUSED || script == AID_ACCEPTED) {
    /* Changing between a speaking character and a narration box
     * clears the text before replacing the window. */
    game->aid.previous = talk->face;
    game->aid.ready = false;
    game->aid.age = 0;
    game->aid.fast = UINT32_MAX;
    game->aid.grid = false;
    if((script == AID_ACCEPTED && talk->cursor.position == 8) ||
       (script == AID_REFUSED && talk->cursor.position == 4)) {
      game->aid.phase = AID_CLOSING;
      return true;
    }
    if(!show_page(game)) return false;
    if(!talk->visible || talk->prompt == REPLACE_CARD) {
      game->aid.active = false;
      return true;
    }
    game->aid.phase = AID_WINDOW;
    game->aid.firstGlyph = talk->cursor.bank == 2 ? 11 : 9;
    return true;
  }
  if(!show_page(game)) return false;
  if(script == CARGO_PLEA) {
    game->aid.previous = talk->face;
    game->event.delay = 20;
  }
  else game->aid.active = false;
  return true;
}

/* $04:D489 drives Goku's flight. The arrival counter is eight bits.
 * Each time it wraps the first 32 ticks suppress the rocking motion,
 * so the next cycle starts four pixels farther left. */
static void move_on_snake_way(ChapterPlayback *play, bool leaving) {
  unsigned tick = ++play->motion;
  if(tick <= 70) {
    play->flightX -= 3;
  } else if(leaving && play->pageAge > SNAKE_DEPART) {
    play->flightX -= 4;
    /* The fade follows the crossing, so a long read shortens the exit. */
    if(play->flightX < 0 && !play->fadeStart) play->fadeStart = play->pageAge+35;
  } else if((leaving && play->pageAge >= 12) || (tick-71)%256 >= 32) {
    unsigned phase = (tick-11)%64;
    if(phase%8 == 0) play->flightX += phase < 32 ? 1 : -1;
  }
}

/* The call and reply are consecutive messages in the same dialogue
 * script. Hold that script during the sky fade and the dragon's ascent. */
static bool step_summoning(FieldGame *game, bool confirm) {
  ChapterPlayback *play = &game->chapter.playback;
  ConversationView *talk = &game->talk;
  if(play->wish == WISH_CLEAR) {
    play->wish = WISH_SUMMON;
    play->pageAge = 0;
    play->offset = talk->more ? talk->offset : 0;
    play->printStart = SUMMON_FRAMES+9;
    play->fast = UINT32_MAX;
    return show_page(game) && time_wish_page(game);
  }
  play->pageAge++;
  if(confirm && play->pageAge >= play->printStart && play->pageAge < play->ready &&
     play->fast == UINT32_MAX) {
    play->fast = play->pageAge+1-play->printStart;
    return time_wish_page(game);
  }
  if(play->wish == WISH_CALL) {
    /* Input can dismiss the last accelerated batch before its display upload. */
    unsigned lead = play->fast == UINT32_MAX ? 0 : 2;
    if(confirm && play->pageAge+lead >= play->ready) play->wish = WISH_CLEAR;
    return true;
  }
  /* One display update is spent switching the sky tile map. */
  if(play->pageAge == 52) game->tick--;
  if(play->pageAge >= play->ready && !(game->tick%CHAPTER_BLINK_PERIOD))
    play->wish = WISH_IDLE;
  return true;
}

/* A speeds up the remaining glyphs without advancing the water clock.
 * The portrait update runs before the clock tick, the Radar update after. */
static void speed_up_arrival(FieldGame *game, unsigned phase) {
  ChapterPlayback *play = &game->chapter.playback;
  if(play->fast != UINT32_MAX) return;
  play->fast = play->pageAge+1-play->printStart;
  TextMessage message = game->talk.message;
  message.source.data += play->offset;
  message.source.size -= play->offset;
  TextPage page = {0};
  unsigned duration = print_text_speed(&page,message,game->talk.inserts,UINT32_MAX,
                                       play->fast,game->messageSpeed);
  chapter_prompt(play,duration,false,phase);
}

/* The last glyph can be acknowledged before the blinking arrow appears.
 * The inventory action runs nine frames into the window close. */
static bool step_radar_award(FieldGame *game, bool confirm) {
  ChapterPlayback *play = &game->chapter.playback;
  if(!game->talk.visible) return play->pageAge != RADAR_AWARD || show_page(game);
  if(!confirm || play->pageAge < RADAR_TEXT) return true;
  if(play->pageAge <= RADAR_TEXT+play->duration) {
    speed_up_arrival(game,1);
    return true;
  }
  play->previous = game->talk.page;
  play->clearEarly = play->pageAge < play->ready;
  play->pageAge = 0;
  game->talk.visible = false;
  game->soundCue = CUE_CONFIRM;
  return true;
}

/* Portrait transfers hold the scene clock for one frame. A new
 * message also clears the old text before drawing its first glyph. */
static bool step_story_dialogue(FieldGame *game, bool confirm) {
  bool reunion = goku_reunion(game);
  ChapterPlayback *play = &game->chapter.playback;
  ConversationView *talk = &game->talk;
  bool hold = true;
  if(!talk->visible) {
    play->motion++;
    unsigned script = talk->cursor.script;
    unsigned delay = 0;
    if(script == 344) delay = WARNING_CLOSE;
    if(landing_dialogue(game)) delay = NAMEK_CLOSE;
    if(script == 142) delay = RETURN_SETUP-1;
    if(script == 145) delay = 10;
    hold = ++play->pageAge <= delay;
  } else if(confirm && play->pageAge >= play->ready) {
    play->previous = talk->page;
    play->speaker = talk->face;
    play->printStart = talk->more ? WARNING_PAGE : WARNING_MESSAGE;
    play->clearEarly = !talk->more || (play->motion+1)%CHAPTER_BLINK_PERIOD == 0;
    play->pageAge = 0;
    play->motion++;
    hold = false;
  } else if(confirm && !landing_dialogue(game) && play->pageAge >= play->printStart) {
    play->motion += play->ready-play->pageAge;
    play->pageAge = play->ready;
  } else {
    play->pageAge++;
    if(landing_dialogue(game) && confirm && play->pageAge >= play->printStart)
      speed_up_arrival(game,0);
    unsigned transfer = play->printStart == WARNING_PAGE || landing_dialogue(game) ? 2 : 3;
    if(talk->cursor.script == 143 || play->pageAge+transfer != play->printStart) play->motion++;
  }
  if(!reunion) animate_map_water(&game->background,game->objects.map,play->motion-1);
  return hold;
}

/* Vegeta calls his pod, walks over to it, then leaves for space.
 * Dialogue action 50 runs only after he reaches the pod. */
static bool step_retreat(FieldGame *game, bool confirm) {
  ChapterPlayback *play = &game->chapter.playback;
  ConversationView *talk = &game->talk;
  unsigned script = talk->cursor.script;
  unsigned age = ++game->tick;
  play->pageAge++;
  if(!talk->visible) {
    /* Only the active display advances the clock during the map change. */
    if(script == 77 || (script == 78 && play->pageAge < play->fadeStart+45) ||
       (script == 79 && play->pageAge <= 122)) play->motion++;
    if(script == 77) {
      if(play->pageAge >= 10 && !(play->motion&7)) game->soundCue = CUE_AWAKENING;
      return play->pageAge < 137;
    }
    if(script == 79) return play->pageAge < 131;
    unsigned ascent = play->pageAge+135-play->fadeStart;
    if(ascent >= 10 && ascent < 76 && !(play->motion&7)) game->soundCue = CUE_AWAKENING;
    if(ascent == 107) game->soundCue = CUE_SHOCK_CHARGE;
    return play->pageAge < play->fadeStart+97;
  }
  if(script == 78 && talk->cursor.position == 2 && play->flightStart) {
    play->motion++;
    if(age < play->flightStart+56) return true;
    play->pageAge = 0;
    play->printStart = 12;
    return show_page(game);
  }
  if(play->pageAge+3 != play->printStart) play->motion++;
  if(!confirm || play->pageAge < play->printStart) return true;
  if(play->pageAge <= play->ready) {
    if(play->fast == UINT32_MAX) {
      TextMessage message = talk->message;
      message.source.data += play->offset;
      message.source.size -= play->offset;
      play->fast = play->pageAge+1-play->printStart;
      TextPage page = {0};
      unsigned duration = print_text_speed(&page,message,talk->inserts,UINT32_MAX,
                                           play->fast,game->messageSpeed);
      chapter_prompt(play,duration,false,2);
    }
    return true;
  }
  play->previous = talk->page;
  play->speaker = talk->face;
  play->clearEarly = !talk->more;
  play->pageAge = 0;
  if(script == 78 && talk->cursor.position == 2) {
    /* The walk advances on alternate frames. */
    play->flightStart = age+(play->motion&1);
    return true;
  }
  if(script == 78) play->fadeStart = 135-(play->motion&1);
  play->printStart = talk->more ? 4 : 12;
  return false;
}

/* The first trip pauses the dialogue script while the ship changes
 * course. Takeoff and descent start on a 32-frame boundary. */
static bool step_narrated_scene(FieldGame *game, bool confirm) {
  ChapterPlayback *play = &game->chapter.playback;
  ConversationView *talk = &game->talk;
  unsigned script = talk->cursor.script;
  unsigned age = ++game->tick;
  play->pageAge++;
  if(!talk->visible) {
    /* The clock runs through the fade and stops while loading the next scene. */
    if(age < play->fadeStart+46) play->motion++;
    if(raditz_narration(script)) {
      static const unsigned load[] = {49,35,49,131,147};
      return age < play->fadeStart+46+load[script-112];
    }
    unsigned hold = script == 89 ? 54 : voyage_narration(script) ? 88 : 111;
    return age < play->fadeStart+hold;
  }
  play->motion++;
  if(confirm && play->pageAge >= play->printStart && play->pageAge < play->ready &&
     play->fast == UINT32_MAX) {
    TextMessage message = talk->message;
    message.source.data += play->offset;
    message.source.size -= play->offset;
    play->fast = play->pageAge+1-play->printStart;
    TextPage page = {0};
    unsigned duration = print_text_speed(&page,message,talk->inserts,UINT32_MAX,
                                         play->fast,game->messageSpeed);
    chapter_prompt(play,duration,false,2);
  }
  if(!confirm || play->pageAge <= play->ready) return true;
  play->previous = talk->page;
  play->pageAge = 0;
  if(script == 89 && talk->cursor.position == 2) {
    unsigned wait = (-play->motion)&31;
    /* The next line starts ten frames after the camera reaches cruise. */
    play->flightStart = age+wait+2;
    /* The first shake follows the display clock. Its final offset
     * carries into the distant star layer. */
    play->flightX = (play->motion&1) ? -4 : 4;
    play->printStart = wait+426;
  } else if(script == 140 && talk->more) {
    unsigned wait = (-play->motion)&31;
    /* Cruise for two more 32-frame intervals before slowing down. */
    play->flightStart = age+wait+65;
    play->printStart = wait+450;
  } else play->printStart = 10;
  play->fadeStart = age+(script == 89 ? 77 : voyage_narration(script) || raditz_narration(script) ? 12 : 76);
  return false;
}

/* The portrait upload stalls the field animation and the prompt clock
 * together. Pages in one message change speaker sooner than a new box. */
static bool step_clearing(FieldGame *game, bool confirm) {
  ChapterPlayback *play = &game->chapter.playback;
  ConversationView *talk = &game->talk;
  play->pageAge++;
  if(!talk->visible || play->pageAge+3 != play->printStart) play->motion++;
  advance_wait(&game->battle.rng);
  if(!talk->visible) {
    unsigned script = talk->cursor.script;
    unsigned end = script == 71 ? RADITZ_WALK :
                   script == 72 || script == 74 ? CLEARING_CLOSE+PICCOLO_DEPARTURE : CLEARING_EXIT;
    return play->pageAge < end || advance_chapter(game);
  }
  if(!confirm || play->pageAge < play->printStart) return true;
  if(play->pageAge <= play->ready) {
    if(play->fast == UINT32_MAX) {
      /* Tick zero selects the portrait. Confirm changes the rate on
       * the tick after the glyph currently being printed. */
      play->fast = play->pageAge-play->printStart+2;
      TextMessage message = talk->message;
      message.source.data += play->offset;
      message.source.size -= play->offset;
      TextPage page = {0};
      unsigned duration = print_text_speed(&page,message,talk->inserts,UINT32_MAX,play->fast,game->messageSpeed);
      if(!duration) return false;
      chapter_prompt(play,duration-1,false,0);
    }
    return true;
  }
  play->previous = talk->page;
  play->speaker = talk->face;
  play->pageAge = 0;
  play->printStart = talk->more ? CLEARING_PAGE : CLEARING_MESSAGE;
  game->soundCue = CUE_CONFIRM;
  return show_page(game);
}

/* A portrait transfer pauses the pods for one frame. Snake Way uses
 * a narration window and never pauses the two backgrounds. */
static bool step_timed_chapter(FieldGame *game, bool confirm) {
  ChapterPlayback *play = &game->chapter.playback;
  ConversationView *talk = &game->talk;
  if(talk->cursor.script >= 77 && talk->cursor.script <= 79) return step_retreat(game,confirm);
  if(raditz_narration(talk->cursor.script) || talk->cursor.script == 89 || voyage_narration(talk->cursor.script) || talk->cursor.script == 140)
    return step_narrated_scene(game,confirm);
  if(talk->cursor.script == 135) {
    play->motion++;
    if(!talk->visible) return ++play->pageAge < RECOVERY_LOAD;
    if(!confirm || play->pageAge < play->ready) {
      play->pageAge++;
      return true;
    }
    play->previous = talk->page;
    play->pageAge = 0;
    return false;
  }
  if(talk->cursor.script == 102 || (talk->cursor.script >= 163 && talk->cursor.script <= 165)) {
    bool boarding = talk->cursor.script == 163;
    if(boarding && game->tick) return false;
    bool outside = talk->cursor.script == 165;
    play->pageAge++;
    /* The portrait upload holds the blink clock for one frame. */
    if(!talk->visible || play->pageAge+2 != play->printStart) play->motion++;
    if(!talk->visible) {
      if(talk->cursor.script == 102) return play->pageAge < play->flightStart+WAKE_FLIGHT+WAKE_BLACK;
      if(boarding) return play->pageAge < BOARD_TRANSFER;
      return play->pageAge < (outside ? SHIP_EXIT : CHAMBER_RETURN);
    }
    if(!confirm || play->pageAge <= play->ready) return true;
    play->previous = talk->page;
    play->previous.tiles[talk->page.promptRow][talk->page.promptColumn] =
      0x2929+((play->motion/CHAPTER_BLINK_PERIOD)&1);
    play->speaker = talk->face;
    if(talk->cursor.script == 102) {
      /* The next prompt update can clear the old text before the portrait arrives. */
      play->clearEarly = (play->motion+1)%CHAPTER_BLINK_PERIOD == 0;
      if(!talk->more) {
        play->flightStart = WAKE_LID+WAKE_TRAVEL+WAKE_PAUSE-(play->motion&1);
      }
    }
    play->printStart = outside && !talk->more ? SHIP_NEW_SPEAKER : CHAMBER_PAGE;
    play->pageAge = 0;
    return false;
  }
  if(talk->cursor.script == 159) {
    unsigned age = ++play->motion;
    if(!talk->visible) return age < play->fadeStart+75;
    if(!confirm || age <= play->ready) return true;
    play->previous = talk->page;
    play->pageAge = age;
    /* The hatch must finish opening before the fade can begin. */
    play->fadeStart = age+11;
    if(play->fadeStart < LANDING_FADE) play->fadeStart = LANDING_FADE;
    return false;
  }
  if(talk->cursor.script == 126) {
    /* Updating the prompt and the star map together costs one frame. */
    if(play->motion == SHIP_CLOCK+SHIP_STARS+1 && talk->visible && !play->clearEarly) {
      play->clearEarly = true;
      return true;
    }
    play->motion++;
    game->tick++;
    unsigned age = play->motion-SHIP_CLOCK;
    if(!talk->visible) return age < play->fadeStart+46;
    if(!confirm || age <= play->ready) return true;
    play->previous = talk->page;
    play->pageAge = age;
    play->fadeStart = age+77;
    if(play->fadeStart < SHIP_CRUISE+100) play->fadeStart = SHIP_CRUISE+100;
    return false;
  }
  if(talk->cursor.script == 105) {
    play->motion++;
    play->pageAge++;
    if(!talk->visible) return play->pageAge < FORCE_EXIT;
    if(!confirm || play->pageAge <= play->ready) return true;
    play->previous = talk->page;
    play->pageAge = 0;
    return false;
  }
  bool flight = talk->cursor.script == 122;
  bool narration = flight || talk->cursor.script == 118;
  bool namek = talk->cursor.script == 160;
  bool arrival = namek || talk->cursor.script == 68;
  if(namek) {
    game->tick++;
    if(play->motion%8 == 1 && (!talk->visible || play->pageAge+3 != play->printStart))
      animate_map_water(&game->background,16,play->motion-1);
  }
  bool pods = arrival || talk->cursor.script == 87;
  if(talk->cursor.script == 87) {
    if(!talk->visible) {
      play->motion++;
      return ++play->pageAge < POD_EXIT_FRAMES;
    }
    if(play->motion < POD_OPENING) {
      play->pageAge++;
      if(play->pageAge+2 != play->printStart) play->motion++;
      return true;
    }
  }
  if(!talk->visible) {
    if(confirm && !arrival && !flight) return false;
    if(narration && play->pageAge+1 >= (flight ? FLIGHT_FIELD : PLANET_FIELD)) return false;
    if(arrival && play->pageAge+1 >= (namek ? NAMEK_EXIT : ARRIVAL_EXIT)) return false;
    if(!pods && play->fadeStart && play->pageAge+1 >= play->fadeStart+46) return false;
    play->pageAge++;
    if(pods || narration) play->motion++;
    else move_on_snake_way(play,true);
    return true;
  }
  if((flight && play->motion < FLIGHT_OPENING) || (arrival && !namek && play->motion < ARRIVAL_WINDOW)) {
    play->motion++;
    play->pageAge++;
    return true;
  }
  if(namek && play->pageAge < play->ready &&
     (play->pageAge < play->printStart || play->fast != UINT32_MAX)) confirm = false;
  if((narration || namek) && confirm && play->pageAge >= play->printStart &&
     play->pageAge < play->ready && play->fast == UINT32_MAX) {
    /* A during narration accelerates the next text upload. */
    play->fast = play->pageAge+(namek ? 2 : 3)-play->printStart;
    TextPage page = {0};
    TextMessage message = talk->message;
    message.source.data += play->offset;
    message.source.size -= play->offset;
    unsigned duration = print_text_speed(&page,message,talk->inserts,UINT32_MAX,
                                         play->fast,game->messageSpeed);
    chapter_prompt(play,duration,false,namek ? 2 : flight ? 1 : CHAPTER_BLINK_PHASE);
    play->pageAge++;
    play->motion++;
    return true;
  }
  if(confirm && play->pageAge < play->ready) {
    /* A tap reveals the rest of this page. A second tap advances. */
    unsigned remaining = play->ready-play->pageAge;
    if(pods) play->motion += remaining-(play->pageAge+2 < play->printStart);
    else if(narration) play->motion += remaining;
    else {
      for(unsigned i = 0; i < remaining; i++) move_on_snake_way(play,false);
    }
    play->pageAge = play->ready;
    return true;
  }
  if(confirm) {
    play->previous = talk->page;
    play->speaker = talk->face;
    if(pods) play->printStart = (talk->more ? POD_NEXT_PAGE : POD_NEW_MESSAGE)-arrival;
    else if(!narration) play->printStart = SNAKE_NEW_MESSAGE;
    play->pageAge = 0;
    unsigned clock = play->motion+(talk->cursor.script == 87 ? play->sceneClock-POD_CLOCK : 0);
    play->clearEarly = !talk->more || clock%CHAPTER_BLINK_PERIOD == 0;
  } else play->pageAge++;
  if(!pods && !narration) move_on_snake_way(play,false);
  else if(narration || play->pageAge+2 != play->printStart) play->motion++;
  return false;
}

/* Keep the text visible until the second display update after A.
 * Script 301 gives the rules first, then inserts the current round limit. */
static bool step_lesson(FieldGame *game, bool confirm) {
  FieldEvent *event = &game->event;
  ConversationView *talk = &game->talk;
  unsigned tick = event->lesson.tick++;
  FieldBattle *battle = &game->battle;
  /* The fade finishes mid-wait. The load under forced blank does
   * not poll the controller. $01:F802 deals before the hill appears. */
  if(tick == LESSON_DEAL) {
    EnemyParty *gravity = &event->lesson.gravity;
    for(unsigned i = 0; i < ENEMY_SLOTS; i++) gravity->slots[i].type = battle->party.enemyTypes[i];
    if(!prepare_enemy_party(gravity,&battle->rules.groups[26],&battle->rules.catalog,&battle->rng))
      return false;
  } else if(event->lesson.skipped || (confirm && tick < event->lesson.first)) {
    advance_wait(&battle->rng);
  } else if(tick == 2*LESSON_BLACK) {
    advance_waits(&battle->rng,7286);
    next_random(&battle->rng.second);
  } else if(tick == LESSON_TEXT-1) advance_waits(&battle->rng,11300);

  if(event->lesson.clear) {
    if(tick == event->lesson.clear && !show_page(game)) return false;
    if(!talk->visible && tick+2 >= event->lesson.clear+LESSON_MENU) {
      lesson_wait(game,3407094); /* Clear the message and load commands. */
      event->lesson.earlyPoll = event->lesson.waitPhase <= WAIT_FIRST_STORE;
      event->lesson.tick = 0;
      return step_field_event(game);
    }
    if(talk->visible && tick == event->lesson.clear) {
      lesson_wait(game,2650268); /* Clear and start the second page. */
      event->lesson.first = tick+LESSON_NEXT-2;
      event->lesson.fast = UINT32_MAX;
      event->lesson.clear = 0;
    }
    return true;
  }
  if(!confirm) return true;
  if(tick < event->lesson.first || event->lesson.skipped) {
    /* The portable skip shortcut advances directly to the next page
     * without leaving the hill or consuming another round of input. */
    if(!show_page(game)) return false;
    event->lesson.skipped = true;
    event->lesson.tick = talk->visible ? LESSON_TEXT+1 : 0;
    return true;
  }
  TextPage page = {0};
  unsigned length = print_text_speed(&page,talk->message,talk->inserts,UINT32_MAX,
                                     event->lesson.fast,game->messageSpeed);
  unsigned age = tick-event->lesson.first;
  if(age < length) {
    if(event->lesson.fast == UINT32_MAX) event->lesson.fast = age+2;
  } else {
    /* No rolls occur during a page. Charge printing and reading together
     * on confirmation, retaining the unfinished wait across pages. */
    bool first = event->lesson.first == LESSON_TEXT;
    unsigned frames = age+1;
    unsigned printing = length+(first ? 3 : 2);
    unsigned reading = frames > printing ? frames-printing : 0;
    /* At normal speed the two pages print in 30 and 33 frames. */
    uint64_t writing = first ? 7673408ULL*(frames-reading)/30 : 8412480ULL*(frames-reading)/33;
    uint64_t polling = 2176422ULL*(reading/8)+274324*(reading%8);
    lesson_wait(game,writing+polling);
    event->lesson.clear = tick+2;
  }
  return true;
}

bool step_field_game(FieldGame *game, FieldControls controls) {
  Facing held = controls.direction;
  if(!game || (unsigned)held > FACE_NONE) return false;
  if(game->bag.redraw != LIST_READY) {
    if(controls.interact || controls.leave || controls.cards || controls.menu ||
       controls.direction != FACE_NONE || !--game->bag.redrawTicks) {
      game->bag.redraw = LIST_READY;
      /* A restored action cursor is visible from its first frame. */
      game->bag.cursorAge = game->bag.mode == BAG_HAND ? 2 : game->bag.mode == BAG_BROWSE ? 8 :
                            game->bag.mode == BAG_TARGET ? 19 : 17;
    }
  }
  if(game->bag.closingTicks) game->bag.closingTicks--;
  game->bag.target.closing = false;
  /* Redrawing the previous window takes longer for a whole list
   * than for a single box. An immediate key still acts on the new menu. */
  bool menuInput = controls.menu || controls.interact || controls.leave || controls.cards || held != FACE_NONE;
  if(game->menuHold) {
    if(menuInput)
      game->menuHold = 0;
    else {
      game->menuHold--;
      game->soundCue = CUE_SILENT;
      return true;
    }
  }
  if(game->settingsExit) {
    game->settingsExit--;
    if(menuInput) game->settingsExit = 0;
    if(game->settingsExit) {
      game->soundCue = CUE_SILENT;
      return true;
    }
  }
  bool afterCancel = game->commandClosing;
  if(afterCancel) {
    game->talk.search.acknowledged = false;
    game->talk.merchant.closing = false;
  }
  game->commandClosing = false;
  game->closingAfterSettings = false;
  game->soundCue = CUE_SILENT;
  game->saveRequest = 0;
  if(game->battle.gohanChangeFrames) {
    /* The two alternating noise drums begin on the rise command. */
    enum { ROAR = 123, STOP = ROAR+APE_ROAR_FRAMES };
    unsigned tick = GOHAN_CHANGE_FRAMES-game->battle.gohanChangeFrames;
    if(controls.leave) {
      if(tick >= ROAR && tick < STOP) game->soundCue = CUE_STOP;
      game->battle.gohanChangeFrames = 0;
    } else {
      if(tick+1 == ROAR) game->soundCue = CUE_APE_ROAR;
      if(tick+1 == STOP) game->soundCue = CUE_STOP;
      game->battle.gohanChangeFrames--;
    }
    return true;
  }
  if(game->event.battleSceneFrame) {
    unsigned *frame = &game->event.battleSceneFrame;
    bool warning = game->event.battleScene.cue == VEGETA_WARNING;
    unsigned fade = warning ? WARNING_FADE : PURSUIT_FADE;
    if(controls.leave || *frame == fade+SCENE_FADE_FRAMES-1) *frame = 0;
    else if(warning && *frame >= WARNING_PROMPT && *frame < WARNING_CLEAR) {
      if(controls.interact || controls.autoFight) *frame = WARNING_CLEAR;
    }
    else (*frame)++;
    return true;
  }
  /* The new encounter is already dealt. Reading or skipping the
   * speech must leave both random streams at the same position. */
  FormScene *form = &game->battle.form;
  if(form->kind) {
    if(controls.leave || (!form->page && form->tick+1 == form_duration(form->kind))) {
      bool intro = form->kind == FRIEZA_SECOND_FORM;
      if(intro && form->tick >= FRIEZA_GLOW-1 && form->tick < FRIEZA_RELOAD-1)
        game->soundCue = CUE_END_AWAKENING;
      if(form->kind == FRIEZA_FINAL_FORM && controls.leave) {
        if(form->tick >= FINAL_AURA_START && form->tick < FINAL_AURA_END)
          game->soundCue = CUE_END_AWAKENING;
        if(form->tick >= FINAL_BLAST_SOUND) game->soundCue = CUE_STOP;
      }
      *form = (FormScene){0};
      return !intro || show_fight_intro(game);
    }
    if(form->page) {
      if(controls.interact || controls.autoFight) form->page = form->page == 1 ? 2 : 0;
    } else {
      form->tick++;
      game->soundCue = form_sound(*form);
    }
    return true;
  }
  if(game->loadMenu.active) return step_load_menu(game,controls);
  if(game->opening) {
    step_opening(game, controls);
    return true;
  }
  if(game->ending) {
    if(game->endingTick < ending_duration(game->endingCast)) {
      game->endingTick++;
      if(game->endingTick >= HOMECOMING_TICK+SPACE_FLIGHT_START &&
         game->endingTick < HOMECOMING_TICK+SPACE_FLIGHT_END) {
        unsigned elapsed = game->endingTick-HOMECOMING_TICK-SPACE_FLIGHT_START;
        if(!elapsed) seed_stars(&game->stars,game->battle.rng.first);
        /* $00:B50C temporarily clears the timer's high byte. */
        move_stars(&game->stars,(uint8_t)(0x3f0+elapsed));
      }
      if(game->endingTick == VEGETA_DUEL_TICK) {
        FieldBattle *battle = &game->battle;
        uint8_t count = story_party_count(&battle->party);
        StoryCommand leave = {.op=STORY_REMOVE_HERO,.value=PATH_VEGETA};
        if(!apply_story_party(&battle->party, battle_rules(&battle->rules), leave, &count) ||
           !start_field_battle(game, 111)) return false;
        game->ending = false;
      }
    } else if(controls.interact) return start_field_game(game);
    return true;
  }
  game->frame++;
  if(game->returnFrame) {
    /* Event 67 runs its reset and end commands while the map reloads.
     * The field walker cycle restarts at the first visible scanline. */
    if(game->event.active && game->event.cursor.event == 67 &&
       game->event.lesson.exit == LESSON_RETURN) {
      game->tick = 2*WALKER_PERIOD-1;
      if(!step_field_event(game)) return false;
    }
    if(step_map_return(game,controls)) return true;
  } else if(game->matchResume && --game->matchResume) {
    /* The first step is sampled on room entry. Event 75 then holds
     * the walker while control returns to the parent event. */
    game->tick++;
    game->mapCycle = 1+game->mapCycle%32;
    if(game->matchResume == MATCH_RESUME_FRAMES-MATCH_SHOW_PLAYER && controls.direction != FACE_NONE)
      game->pose = field_pose(POSE_WALK,game->field.player.facing,field_art_frame(game)/8%2);
    return true;
  }
  if(game->pursuit.active) return step_pursuit(game, controls);
  bool fighting = game->battle.encounter.phase != NO_BATTLE;
  EncounterArrival *arrival = &game->battle.arrival;
  if(arrival->active) {
    /* Preserve direct commands for players skipping the transition. */
    if(controls.leave || controls.cards || controls.escape || controls.autoFight ||
       (controls.interact && arrival->tick < ENCOUNTER_ALERT)) {
      arrival->active = false;
      if(controls.leave) return true;
    } else {
      advance_encounter_arrival(arrival,controls.interact);
      if(arrival->sparring) sparring_message_wait(&game->battle.rng,arrival);
      if(!arrival->active) {
        FieldBattle *b = &game->battle;
        b->held = controls.direction;
        /* Larger parties use the compact party view. */
        if(story_party_count(&b->party) <= 3 && b->encounter.phase == ENTER_COMMANDS)
          b->prompt.step = BATTLE_OPTIONS;
      }
      if(arrival->tick < MAP_FADE_FRAMES)
        animate_map_water(&game->background,game->objects.map,field_art_frame(game)+arrival->tick);
      return true;
    }
  }
  if(fighting && game->battle.sparringDeal) return step_field_battle(game,controls);
  if(fighting && game->battle.scan.card) {
    ScouterScan *scan = &game->battle.scan;
    if(controls.leave || (scan->complete && controls.interact)) {
      /* Skipping cannot save a device that would have overloaded. */
      while(!scan->complete) tick_scan(scan,&game->scouter,&game->battle.encounter.enemies);
      game->battle.encounter.scouter = scan->broken ? 0 : scan->card;
      *scan = (ScouterScan){0};
      game->battle.overloadFrames = 0;
      if(controls.leave) game->soundCue = CUE_STOP;
    } else if(scan->broken) {
      /* Phase 8 holds the last reading, then $01:E83A triggers
       * the same burst as a beam impact for the 96-frame flash. */
      if(game->battle.overloadFrames && --game->battle.overloadFrames == 96)
        game->soundCue = CUE_BEAM_HIT;
    } else if(!scan->complete) {
      if(!scan->pause && !(game->frame&7)) game->soundCue = CUE_SCAN;
      do tick_scan(scan,&game->scouter,&game->battle.encounter.enemies);
      while(controls.interact && !scan->complete);
      if(scan->broken) {
        game->soundCue = CUE_OVERLOAD;
        game->battle.overloadFrames = 48+96;
      }
    }
    return true;
  }
  if(fighting && (game->battle.runAge || dende_command(&game->battle.encounter)))
    return step_field_battle(game,controls);
  if(fighting && game->battle.enemyInfo) {
    game->battle.enemyInfo = controls.inspectEnemies;
    return true;
  }
  if(fighting && controls.toggleFlight && !controls.interact &&
     game->battle.encounter.phase == ENTER_COMMANDS &&
     !gravity_group(game->battle.encounter.group) && !game->event.intro.active &&
     !game->talk.visible && game->bag.mode == BAG_CLOSED &&
     (!game->battle.prompt.step || game->battle.prompt.step == BATTLE_OPTIONS)) {
    game->battle.enemyInfo = can_inspect_enemies(&game->battle.encounter.enemies);
    game->soundCue = game->battle.enemyInfo ? CUE_CONFIRM : CUE_DENIED;
    return true;
  }
  if(fighting && game->battle.prompt.step >= BATTLE_MENU)
    return battle_settings(game,&controls);
  if(fighting && game->battle.prompt.step && opening_command(game,&controls)) return true;
  if(game->event.intro.active && game->talk.cursor.script == 154 &&
     step_transformation(game,controls.interact)) return true;
  if(fighting && !game->talk.visible && game->event.cursor.awaitingBattle &&
     game->event.cursor.event == 63 && game->event.intro.active) {
    game->event.intro.active = false;
    /* Frieza issues the challenge here. Commands open only after the march. */
    if(game->event.cursor.group == 89) {
      game->battle.encounter.phase = NO_BATTLE;
      if(!refresh_card_permissions(&game->inventory,false,0)) return false;
      return resolve_story_battle(&game->event.cursor, true);
    }
  }
  if(fighting && !game->talk.visible && game->event.cursor.awaitingBattle &&
     (game->event.cursor.event == 17 || game->event.cursor.event == 23 ||
      game->event.cursor.event == 46 || game->event.cursor.event == 50 ||
      game->event.cursor.event == 54 ||
      game->event.cursor.event == 58 || game->event.cursor.event == 62 || game->event.cursor.event == 73))
    game->event.intro.active = false;
  if(fighting && !game->event.intro.active && game->bag.mode == BAG_CLOSED && !(controls.cards && can_open_battle_bag(game)))
    return step_field_battle(game, controls);
  if(namek_arrival(game)) {
    ChapterPlayback *play = &game->chapter.playback;
    if(landing_dialogue(game) && (game->talk.visible || play->pageAge < NAMEK_CLOSE)) {
      if(step_story_dialogue(game,controls.interact)) return true;
    } else {
      animate_map_water(&game->background,9,play->motion++);
      if(game->talk.cursor.script == 94) {
        play->pageAge++;
        if(game->talk.visible || play->pageAge < RADAR_RESUME)
          return step_radar_award(game,controls.interact);
      }
    }
  }
  if((invasion_warning(game) || goku_reunion(game)) && step_story_dialogue(game,controls.interact)) return true;
  if(game->chapter.active && (game->talk.cursor.script == 99 || game->talk.cursor.script == 100)) {
    ChapterPlayback *play = &game->chapter.playback;
    /* Two updates load the first portrait without moving the pod. */
    play->pageAge++;
    if(play->pageAge != 8 && play->pageAge != 9) play->motion++;
    if(play->printStart && game->talk.visible) {
      if(play->pageAge <= play->ready) {
        if(controls.interact && play->pageAge >= play->printStart && play->fast == UINT32_MAX) {
          play->fast = play->pageAge+1-play->printStart;
          TextPage page = {0};
          unsigned duration = print_batched_text(&page,game->talk.message,game->talk.inserts,
                                                 UINT32_MAX,play->fast,game->messageSpeed);
          chapter_prompt(play,duration,false,2);
        }
        return true;
      }
      if(!controls.interact) return true;
      play->printStart = 0;
    }
  }
  if(game->chapter.active && game->talk.visible && game->talk.cursor.script >= 197 && game->talk.cursor.script <= 201) {
    unsigned member = game->talk.cursor.script-197;
    ForceCamera *camera = &game->chapter.playback.force;
    step_force_camera(camera,member);
    /* The final transfer loads the full team instead of another flyer. */
    static const unsigned transfer[FORCE_COUNT] = {15,15,14,15,35};
    if(camera->transition+1 >= transfer[member]) {
      advance_wait(&game->battle.rng);
      return show_page(game);
    }
    return true;
  }
  if(game->chapter.active && game->talk.cursor.script >= 71 && game->talk.cursor.script <= 75)
    return step_clearing(game,controls.interact);
  if(game->chapter.active && !game->chapter.narrating && !game->talk.cursor.script &&
     game->chapter.line && game->chapter.line <= 4 && game->chapter.index == 3) {
    /* Reading and flight run concurrently. Clearing a line leaves the
     * portraits up until both fighters have completed their pass. */
    static const unsigned ready[] = {77,60,43,33};
    static const unsigned duration[] = {154,149,109,LOOKOUT_FADE};
    unsigned pass = game->chapter.line-1;
    ChapterPlayback *play = &game->chapter.playback;
    advance_wait(&game->battle.rng);
    /* On an odd start the last pair needs two more tile transfers. */
    bool transfer = pass == 3 && (play->sceneClock&1) &&
                    ((play->pageAge == 19 && !play->poseTransfers) ||
                     (play->pageAge == 58 && play->poseTransfers == 1));
    if(transfer) play->poseTransfers++;
    else if(play->pageAge < duration[pass]-1 || !game->talk.visible) play->pageAge++;
    else play->motion++;
    if(play->clearEarly) {
      if(!transfer && !play->pendingClear) game->talk.visible = false;
      play->pendingClear = transfer;
    } else if(controls.interact && play->pageAge >= ready[pass]) play->clearEarly = true;
    if(play->pageAge >= (pass == 3 ? LOOKOUT_EXIT : duration[pass]))
      return advance_chapter(game);
    return true;
  }
  if(game->chapter.active && timed_chapter(game->talk.cursor.script) &&
     step_timed_chapter(game,controls.interact)) return true;
  if(game->event.active && game->event.lesson.tick) return step_lesson(game,controls.interact);
  /* The first match samples the current stream at $02:D8A5 while
   * the arena loads. No frame waits occur during those transfers. */
  unsigned entry = game->event.trainingEntryFrame;
  bool caveLoading = game->talk.sparring.active && game->talk.sparring.closing &&
                     game->talk.sparring.age >= SPAR_LOAD;
  if(!caveLoading && (game->event.cursor.event != 75 || entry < MATCH_LOAD_START || entry >= MATCH_LOAD_END))
    advance_wait(&game->battle.rng);
  if(game->chapter.active && (game->talk.cursor.script == 86 ||
                              (game->talk.cursor.script >= 172 && game->talk.cursor.script <= 174) ||
                              game->talk.cursor.script == 88 || game->talk.cursor.script == 120))
    game->tick++;
  if(game->chapter.active && game->chapter.playback.wish != WISH_IDLE)
    return step_summoning(game,controls.interact);
  if(game->aid.active) return step_namek_aid(game,controls);
  if(game->talk.sparring.active) return step_sparring_talk(game,controls.interact);
  if(game->talk.search.active) return step_search_message(game,controls);
  if(game->talk.visible) {
    ConversationView *talk = &game->talk;
    if(talk->service == CARD_SHOP) return step_merchant(game,controls);
    if(talk->service == TRAINING_HOUSE && talk->prompt != TRAIN_EXERCISE) {
      game->tick++;
      talk->trainerAge++;
      if(talk->commandHold) {
        if(!--talk->commandHold) close_field_menu(game);
        return true;
      }
    }
    if(talk->soundDelay) {
      if(--talk->soundDelay) return true;
      game->soundCue = talk->nextSound;
      return show_page(game);
    }
    /* The refill has run once. Hold the script cursor until the effect
     * completes, then resume at the following message or end marker. */
    if(talk->fadeFrame || talk->flashFrame) {
      if(!controls.leave) {
        if(talk->fadeFrame && ++talk->fadeFrame <= ROBOT_RECOVERY_FRAMES) return true;
        if(talk->flashFrame && ++talk->flashFrame <= HEAL_FLASH_FRAMES+1) return true;
      }
      talk->fadeFrame = talk->flashFrame = 0;
      return show_page(game);
    }
    if(controls.interact) game->soundCue = CUE_CONFIRM;
    if(game->talk.prompt == READING) {
      if(!controls.interact) return true;
      if(!show_page(game)) return false;
      if(!talk->visible && game->event.active && game->event.cursor.event == 75)
        return step_field_event(game);
      return true;
    }
    unsigned selection = game->talk.selection;
    bool ok = step_prompt(game, controls);
    if(!controls.interact && !controls.leave && selection != game->talk.selection)
      game->soundCue = CUE_MOVE;
    return ok;
  }
  if(game->event.active && (!fighting || game->event.intro.active)) {
    if(!step_field_event(game)) return false;
    /* Walking into the machine is not a new press on its Yes/No menu. */
    if(game->talk.visible && game->talk.prompt == MEDICAL_OFFER) game->talk.held = held;
    return true;
  }
  FieldState *field = &game->field;
  if(game->boulder.phase == BOULDER_HIT || game->boulder.phase == BOULDER_RECOVER) {
    tick_cave_boulder(&game->boulder, field->player.position, ++game->tick,
                       game->battle.party.heroes, game->flags);
    return true;
  }
  if(game->talk.search.closing) {
    game->talk.search.closing = false;
    game->talk.search.acknowledged = game->commandClosing = true;
    close_field_menu(game);
    return true;
  }
  if(game->bag.mode != BAG_CLOSED) {
    unsigned slot = game->bag.slot, hero = game->bag.hero, column = game->bag.enemyColumn;
    Wish wish = game->bag.wish.kind;
    if(game->talk.search.replacing) {
      controls.cards = false;
      if(game->bag.mode == BAG_BROWSE) controls.leave = false;
    }
    bool ok = step_bag(game, controls);
    if(ok && game->talk.search.replacing && !resume_capsule_search(game,controls.direction))
      return false;
    if(game->bag.fromMenu) {
      if(game->bag.refreshTicks) game->bag.refreshTicks--;
      else command_clock(game,COMMAND_DIM);
    }
    /* Some effects show a result after consuming the final card. */
    if(game->bag.fromMenu && game->bag.mode == BAG_BROWSE && !game->inventory.count)
      game->bag.mode = BAG_CLOSED;
    if(controls.interact && !game->soundCue) game->soundCue = CUE_CONFIRM;
    else if(slot != game->bag.slot || hero != game->bag.hero || column != game->bag.enemyColumn ||
            wish != game->bag.wish.kind) game->soundCue = CUE_MOVE;
    return ok;
  }
  if(!fighting && !field->animating) {
    BattlePrompt *prompt = &game->battle.prompt;
    if(game->fieldMenu) return field_commands(game,&controls);
    if(prompt->step == VIEW_STATS || prompt->step == FIGHTER_STATS)
      return battle_settings(game,&controls);
    if(controls.menu) {
      game->fieldMenu = true;
      *prompt = (BattlePrompt){.step=FIELD_COMMANDS};
      command_clock(game,0);
      game->battle.held = held;
      game->soundCue = CUE_CONFIRM;
      return true;
    }
    /* The same button selects Auto in battle and Stats on the map. */
    if(controls.autoFight) {
      *prompt = (BattlePrompt){.step=VIEW_STATS};
      game->battle.held = held;
      game->soundCue = CUE_CONFIRM;
      return true;
    }
  }
  if(controls.cards && (fighting || !field->animating)) {
    if(fighting && !refresh_battle_cards(&game->inventory,&game->battle.encounter)) return false;
    game->bag.fromMenu = false;
    game->bag.mode = BAG_BROWSE;
    game->bag.held = held;
    game->bag.slot = 0;
    return true;
  }
  game->tick++;
  unsigned map = game->objects.map;
  if(game->mapCycle) {
    game->mapCycle = 1+game->mapCycle%32;
    /* The palette is only uploaded at eight-tick boundaries. Closing
     * the command window occupies the first transfer after Cancel. */
    if(!game->flightMenuAge && !afterCancel && field_art_frame(game)%8 == 0)
      animate_map_water(&game->background,game->objects.map,field_art_frame(game));
  }

  if(!field->animating && controls.toggleFlight && flight_allowed(game)) {
    field->animation.pose = game->pose;
    select_flight(field, &game->objects);
  }
  if(field->animating) {
    if(game->flightMenuAge) {
      game->flightMenuAge++;
      /* Hold the previous sprite for a frame before PREPARE, then
       * hold the initial altitude pose before starting its timer. */
      if(game->flightMenuAge == FLIGHT_MENU_SPRITE-1 ||
         game->flightMenuAge == FLIGHT_MENU_SPRITE+1) return true;
    }
    bool odd = game->flightMenuAge ? !(field_art_frame(game)&1) : game->tick%2;
    tick_flight(field,odd);
    if(!field->animating && game->flightMenuAge) {
      game->flightMenuAge = 0;
      if(field->player.flying)
        field->animation.pose = field_pose(POSE_HOVER,field->player.facing,field_art_frame(game)/8%2);
    }
    game->pose = field->animation.pose;
    if(!field->animating)
      animate_map_water(&game->background,game->objects.map,(field->player.flying || game->mapCycle) ? field_art_frame(game) : 8);
    return true;
  }
  Arrival start;
  if(controls.leave && game->building == 50) return start_event(game, 43);
  if(controls.leave && game->building >= 0 && !ship_deck(game->building))
    return building_return(&start, game->building) && arrive(game, start, -1);
  FieldInput input = {.direction=held,.action=controls.interact,.flight=controls.flight};
  const EncounterZone *zone = game->building < 0 && game->battle.zoneId ? &game->battle.zone : NULL;
  FieldResult update = tick_field(&game->field, &game->terrain.map, &game->objects,
                                  input, zone, game->tick);
  if(game->mapCycle)
    scroll_terrain_window(&game->mapWindow,&game->terrain.map,&field->camera,update.step.update);
  WorldPoint at = field->player.position;
  if(game->building == 63 && at.x >= 120 && at.x < 136 && at.y >= 108 && at.y < 120)
    return start_event(game, 42);
  if(game->building == 50) {
    if(!(game->flags[0]&4) && at.x >= 120 && at.x < 136 && at.y < 122)
      return start_event(game, 45);
    if(update.step.ground.event == 43 || (update.step.ground.enter && held == FACE_DOWN))
      return start_event(game, 43);
  }
  if(map == 16) {
    if(!(game->flags[3]&128) && update.step.walker && update.step.contact.kind == CONTACT_EVENT &&
       update.step.contact.target == 48)
      return start_event(game, 48);
    NamekTrigger trigger = ginyu_field_event(at, game->flags, field->player.flying, field->animating, false);
    if(trigger.event) return start_event(game, trigger.event);
  }
  if(map == 11) {
    if((game->flags[0]&4) && !(game->flags[3]&8)) return start_event(game, 81);
    /* Outdoor play clears the three-room history. The C representation
     * uses zero for an empty entry, while the cartridge stores $ff. */
    memset(game->training.recentMaps, 0, sizeof game->training.recentMaps);
  }
  if(map == 11 && update.step.contact.kind == CONTACT_EVENT && update.step.contact.target == 44)
    return start_event(game, 44);
  if(held != FACE_NONE && (update.step.ground.event == 27 || update.step.ground.event == 77))
    return start_event(game,update.step.ground.event);
  if(game->building == 158 && update.step.ground.event == 69 && held != FACE_NONE)
    return start_event(game, 69);
  if(ship_deck(game->building) && update.step.contact.kind == CONTACT_MAP) {
    /* Maps 20 and 21 immediately load their associated rooms. */
    int deck = update.step.contact.target == 21 ? 158 : 159;
    return building_arrival(&start, deck, FACE_DOWN, false) && arrive(game, start, deck);
  }
  if(!field->player.flying && game->building < 0) {
    const MapExit *gate = find_exit(field->player.position, game->exits.entries, game->exits.count);
    if(gate) {
      Travel route = {.map=map,.saved=game->flightOrigin.savedMap,
                      .preserveSaved=interior_map(map)};
      if(!route.preserveSaved) game->radarEntrance = field->player.position;
      take_exit(&route, gate, game->flags[19]);
      Facing facing = game->objects.map == 10 || route.map == 10 ? FACE_DOWN : field->player.facing;
      start = (Arrival){route.map, route.arrival, facing};
      if(!load_destination(game,start,-1)) return false;
      /* $02:D844 retains the cave entrance through side rooms, then
       * recovers the outdoor checkpoint on exiting the cave system. */
      if(map < STORY_MAPS && route.map < STORY_MAPS) {
        bool cave = interior_map(route.map);
        game->flightOrigin.position = cave ? start.position : game->outdoorEntry;
        game->flightOrigin.camera = cave ? field->camera.position : game->outdoorCamera;
      }
      game->flightOrigin.previousMap = route.previous;
      game->flightOrigin.savedMap = route.saved;
      return true;
    }
  }
  if(map == 24 && game->building < 0 && goku_reaches_frieza(at, game->flags))
    return start_event(game, 64);
  /* $03:F583 tests the party's Y coordinate at the chamber entrance. */
  if(map == 34 && !(game->flags[0]&8) && field->player.position.y < 200)
    return start_event(game, 41);
  if(update.step.walker && update.step.contact.kind == CONTACT_EVENT) {
    unsigned target = update.step.contact.target;
    if(target == 24 || target == 29 || target == 40 || target == 51 || target == 54 ||
       target == 57 || target == 62)
      return start_event(game, target);
  }
  if(game->objects.map == 10 && game->building < 0) {
    tick_cave_boulder(&game->boulder, field->player.position, game->tick,
                       game->battle.party.heroes, game->flags);
  }
  if(game->objects.map == 9 && game->building < 0 && !field->player.flying) {
    if(update.step.walker && update.step.contact.kind == CONTACT_EVENT &&
       update.step.contact.target == 23) return start_event(game, 23);
    NamekTrigger trigger = namek_field_event(field->player.position, game->flags, game->signalTimer);
    game->signalTimer = trigger.timer;
    if(trigger.event) return start_event(game, trigger.event);
  }
  if(map == 5 && !field->player.flying && !(game->flags[3]&1))
    prepare_invasion(&game->battle.party,&game->objects,game->flags);
  if(game->objects.map == 5 && update.step.contact.kind == CONTACT_EVENT &&
     update.step.contact.target == 73) {
    pause_flight(&field->player);
    return save_party_power(game->battle.story.basePowers, game->battle.party.heroes) &&
           start_event(game, 73);
  }
  if(update.step.walker && update.step.contact.kind == CONTACT_EVENT &&
     (update.step.contact.target == 1 || update.step.contact.target == 3))
    return start_event(game, update.step.contact.target);
  if(game->building < 0 && game->objects.map == 0 && !field->player.flying &&
     update.step.contact.kind != CONTACT_OBJECT &&
     raditz_approaches(&game->battle.party, game->flags)) return start_event(game, 2);
  BubblesResult protection = NORMAL_ROLL;
  if(update.encounter == ENCOUNTER_DUE) protection = check_bubbles(&game->bubbles);
  if(update.encounter == ENCOUNTER_DUE && protection != SKIP_FIGHT) {
    /* The expiry roll goes straight to the ordinary battle increment. */
    if(map == 24 && protection == ORDINARY_FIGHT) game->battle.frieza.battles++;
    else if(map == 24) {
      /* The encounter clock uses $51, but the interruption checks $4F,
       * which also advances while field movement is paused. */
      unsigned event = frieza_encounter(&game->battle.frieza, map, game->flags, game->frame);
      if(event) {
        if(event == 63) game->battle.pursuitReturns = 0;
        return start_event(game, event);
      }
    }
    game->battle.pursuitReturns = flight_pursuit(&field->player, game->battle.rng.first,
                                                 game->battle.pursuitReturns);
    bool airborneEarth = map == 0 && field->player.flying;
    /* During the 32-frame transition the field wait keeps running.
     * Both northbound flight traces measured 8,485 iterations before
     * the loader took over. Loading itself consumes no wait draws.
     * Account for this before setup so skipping the view is harmless. */
    if(airborneEarth) advance_waits(&game->battle.rng,8485);
    if(!start_field_battle(game, update.group)) return false;
    if(airborneEarth && game->battle.encounter.opening == STANDARD_OPENING) {
      game->battle.arrival.active = true;
      animate_map_water(&game->background,game->objects.map,field_art_frame(game));
    }
    return true;
  }
  Facing facing = game->field.player.facing;
  unsigned phase = field_art_frame(game)/8%2;
  if(field->player.flying) {
    /* The pose clock and water highlights change on the same tick. */
    if(!game->mapCycle)
      animate_map_water(&game->background,game->objects.map,field_art_frame(game));
    game->pose = field_pose(field->player.stopped ? POSE_HOVER : POSE_FLY,facing,phase);
    return true;
  }
  if(held != FACE_NONE) game->pose = field_pose(POSE_WALK,facing,phase);
  if(game->building >= 0 && !ship_deck(game->building) && update.step.ground.enter && held == FACE_DOWN)
    return building_return(&start, game->building) && arrive(game, start, -1);
  if(!controls.interact) return true;
  Contact contact = update.step.contact;
  if(game->building < 0 && contact.kind == CONTACT_OBJECT) {
    if(!building_arrival(&start, contact.target, facing, false)) return false;
    return arrive(game, start, contact.target);
  }
  return talk_nearby(game,INTERACT_NEARBY);
}
