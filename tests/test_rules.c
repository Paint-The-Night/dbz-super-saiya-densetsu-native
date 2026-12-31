#include "engine/story.h"
#include "engine/text.h"
#include "engine/actors.h"
#include "engine/messages.h"
#include "engine/shop.h"
#include "engine/interaction.h"
#include "engine/random.h"
#include "engine/graphics.h"
#include <string.h>
#include <stdio.h>

#define CHECK(expr) do { if(!(expr)) { fprintf(stderr, "line %d: %s\n", __LINE__, #expr); return 1; } } while(0)

static int test_cast(void) {
  StoryCast cast = {0};
  StoryCommand place = {.op=STORY_PLACE_ACTOR,.value=3,.position={42,18}};
  StoryCommand remove = {.op=STORY_CLEAR_SCENE_ACTOR,.value=0};
  StoryCommand walk = {.op=STORY_MOVE_ACTOR,.value=0};
  CHECK(!apply_cast_command(&cast, walk));
  for(unsigned i = 0; i < SCENE_ACTORS; i++) CHECK(apply_cast_command(&cast, place));
  CHECK(!apply_cast_command(&cast, place));
  CHECK(apply_cast_command(&cast, walk));
  CHECK(!apply_cast_command(&cast, remove));
  StoryPath path = {.segments={{FACE_LEFT,2,3}},.count=1};
  for(unsigned tick = 0; tick < 6; tick++) CHECK(tick_cast(&cast, &path));
  CHECK(!cast.walking && !tick_cast(&cast, &path));
  CHECK(cast.actors[0].motion.position.x == 36 && cast.actors[1].motion.position.x == 42);
  CHECK(apply_cast_command(&cast, remove));
  place.value = 4;
  CHECK(apply_cast_command(&cast, place));
  CHECK(cast.actors[0].kind == 4 && cast.actors[0].motion.position.x == 42);
  CHECK(!cast.actors[0].motion.done && cast.actors[0].motion.facing == FACE_DOWN);
  return 0;
}

static int test_camera_cut(void) {
  const StoryCommand commands[] = {
    {.op=STORY_SAVE_VIEW},
    {.op=STORY_MAP_CHANGE,.value=5,.position={80,72}},
    {.op=STORY_LOCK_CAMERA,.value=1},
    {.op=STORY_WALK_WITH_SCROLL},
    {.op=STORY_WALK_WITH_SCROLL},
    {.op=STORY_RESTORE_VIEW}
  };
  const uint16_t entries[] = {0};
  StoryProgram program = {commands,6,entries,1};
  StoryCursor cursor;
  StoryCommand cue;
  uint8_t flags[32] = {0};
  DialogueState state = {.arrival={300,320},.camera={172,200}};
  CHECK(begin_story(&cursor, &program, 0));
  for(unsigned i = 0; i < 2; i++) {
    CHECK(step_story(&cursor, &program, flags, &cue));
    CHECK(apply_story_view(&state, cue));
  }
  CHECK(state.map == 5 && state.arrival.x == 208 && state.arrival.y == 192);
  CHECK(step_story(&cursor, &program, flags, &cue) && cursor.cameraLocked);
  FollowCamera camera = {.position=state.camera};
  Terrain map = {.width=2,.height=2};
  StoryPath path = {.segments={{FACE_RIGHT,2,4}},.count=1};
  for(unsigned i = 0; i < 2; i++) {
    CHECK(step_story(&cursor, &program, flags, &cue) && !cursor.cameraLocked);
    StoryWalk walk = {.motion={.position=state.arrival},.follow=cue.op == STORY_WALK_WITH_SCROLL};
    CHECK(walk.follow == (i == 1));
    for(unsigned frame = 0; frame < 6; frame++)
      CHECK(tick_story_walk(&walk, &path, &camera, &map, frame));
    CHECK(walk.motion.done && walk.motion.position.x == state.arrival.x+6);
    state.arrival = walk.motion.position;
    state.camera = camera.position;
    CHECK(camera.position.x == (i ? 92 : 80));
  }
  CHECK(step_story(&cursor, &program, flags, &cue) && apply_story_view(&state, cue));
  CHECK(state.arrival.x == 300 && state.arrival.y == 320);
  CHECK(state.camera.x == 172 && state.camera.y == 200 && state.map == 5);
  return 0;
}

static int test_story(void) {
  StoryCommand commands[] = {
    {.op=STORY_CALL,.target=3},
    {.op=STORY_IF_FLAG,.value=42,.target=6},
    {.op=STORY_UNKNOWN},
    {.op=STORY_SET_FLAG,.value=42},
    {.op=STORY_RETURN},
    {.op=STORY_UNKNOWN},
    {.op=STORY_BATTLE,.value=7,.target=8},
    {.op=STORY_UNKNOWN},
    {.op=STORY_CHANGE_EVENT,.value=1},
    {.op=STORY_END}
  };
  const uint16_t entries[] = {0,9};
  StoryProgram program = {commands,10,entries,2};
  StoryCursor cursor;
  StoryCommand cue;
  uint8_t flags[32] = {0};
  CHECK(!begin_story(&cursor, &program, 2));
  CHECK(begin_story(&cursor, &program, 0));
  for(unsigned i = 0; i < 5; i++) CHECK(step_story(&cursor, &program, flags, &cue));
  CHECK(flags[5] == 4 && cue.op == STORY_BATTLE && cursor.awaitingBattle);
  CHECK(!step_story(&cursor, &program, flags, &cue));
  StoryCursor lost = cursor;
  CHECK(resolve_story_battle(&lost, false));
  CHECK(!step_story(&lost, &program, flags, &cue) && lost.next == 7);
  CHECK(resolve_story_battle(&cursor, true));
  CHECK(step_story(&cursor, &program, flags, &cue) && cursor.event == 1);
  CHECK(step_story(&cursor, &program, flags, &cue) && cursor.ended);
  CHECK(!step_story(&cursor, &program, flags, &cue));
  commands[0].target = 10;
  CHECK(begin_story(&cursor, &program, 0));
  CHECK(!step_story(&cursor, &program, flags, &cue) && !cursor.next);
  return 0;
}

static int test_conversations(void) {
  MessageBuffer text;
  for(unsigned i = 0; i < MESSAGE_COUNT; i++) CHECK(encode_message(&text, japanese_messages[i]));
  CHECK(!message_text(TEXT_BANKS, 0) && !message_text(2, 366));
  CHECK(!encode_message(&text, "{insert:6}") && !encode_message(&text, "{face:256}"));
  CHECK(!encode_message(&text, "{left:}") && !encode_message(&text, "{right:7"));
  CHECK(!encode_message(&text, "A") && !encode_message(&text, "{unknown}"));
  CHECK(encode_message(&text, "{right:9}ゴクウ{page}{insert:5}{prompt}"));
  const uint8_t expected[] = {0xf4,9,128,0xbd,0x4b,0x46,0xfe,0xff,0xfb,0xfd,0xff,0xff};
  CHECK(text.size == sizeof expected && !memcmp(expected, text.bytes, sizeof expected));
  char overlong[MESSAGE_CAPACITY];
  memset(overlong, ' ', sizeof overlong);
  overlong[sizeof overlong-1] = 0;
  CHECK(!encode_message(&text, overlong));
  DialogueBook book;
  CHECK(!load_dialogue_book(NULL) && load_dialogue_book(&book));
  CHECK(book.speakers[0].count == 2 && book.speakers[0].replies[0].script == 19);
  CHECK(book.speakers[0].replies[0].setFlags == 1 && book.speakers[0].replies[1].script == 21);
  CHECK(book.speakers[95].count == 6 && book.speakers[96].count == 6);
  CHECK(book.scenery[186-FIRST_SEARCH_OBJECT].replies[0].script == 56);
  unsigned lines = 0, actions = 0;
  ScriptStep step;
  for(unsigned i = 0; i < FIELD_SCRIPTS; i++) {
    unsigned pos = 0;
    do {
      CHECK(script_step(&step, i, pos++));
      if(step.kind == SELECT_BANK) CHECK(step.value < TEXT_BANKS);
      if(step.kind == MESSAGE_LINE) lines++;
      if(step.kind == RUN_ACTION) actions++;
    } while(step.kind != END_SCRIPT);
    CHECK(!script_step(&step, i, pos));
  }
  CHECK(lines == 685 && actions == 103);
  CHECK(!script_step(&step, FIELD_SCRIPTS, 0));
  CHECK(field_script(108) == field_script(111));
  CHECK(script_step(&step, 109, 0) && step.kind == RUN_ACTION && step.value == START_SCRIPT_EVENT);
  CHECK(script_step(&step, 109, 1) && step.kind == SELECT_BANK && step.value == 3);
  return 0;
}

int main(void) {
  CHECK(!test_conversations());
  CardNames catalog;
  CHECK(encode_card_names(&catalog));
  CHECK(catalog.names[CARD_GOKU].size == 3);
  unsigned listings = 0;
  for(unsigned i = 0; i < MERCHANT_COUNT; i++) {
    CardShop merchant;
    CHECK(load_card_shop(&merchant, merchants[i].building));
    CHECK(merchant.stock.count > 0 && merchant.stock.count <= SUPPORT_CAPACITY);
    CHECK(i == 0 || merchants[i].building > merchants[i-1].building);
    for(unsigned j = 0; j < merchant.stock.count; j++) {
      SupportCard item = merchant.stock.cards[j];
      CHECK(merchant.price[item.type] > 0 && merchant.price[item.type] < 255);
      CHECK(catalog.names[item.type].size && item.attributes == support_attributes[item.type]);
      listings++;
    }
  }
  CHECK(listings == 330 && training_sessions[0] == 10);
  CHECK(support_attributes[CARD_DRAGON_RADAR] & CARD_PROTECTED);

  CHECK(!test_story());
  CHECK(!test_cast());
  CHECK(!test_camera_cut());
  Hero trainee = {.active=true,.hp=1,.ki=49,.maxKi=101};
  DialogueState kiState = {.heroes=&trainee,.sessionsLeft=2};
  KiExercise exercise = {0};
  CHECK(start_ki_exercise(&exercise, &kiState) && exercise.stage == KI_TOO_LOW);
  CHECK(!resolve_ki_exercise(&exercise, &kiState) && kiState.sessionsLeft == 2);
  trainee.ki++;
  exercise = (KiExercise){0};
  CHECK(start_ki_exercise(&exercise, &kiState) && exercise.stage == KI_RUNNING);
  for(unsigned i = 0; i < KI_EXERCISE_FRAMES; i++)
    tick_ki_exercise(&exercise, i < 8 ? (1u<<PAD_A) | (1u<<PAD_X) : 0);
  CHECK(exercise.presses == 8 && resolve_ki_exercise(&exercise, &kiState));
  CHECK(exercise.stage == KI_MISSED && trainee.ki == 40 && trainee.maxKi == 101);
  CHECK(kiState.sessionsLeft == 1 && !resolve_ki_exercise(&exercise, &kiState));

  /* The glow trails each threshold by one tick. A wrapped score
   * still pays the miss cost even while the largest aura is visible. */
  trainee.ki = 101;
  exercise = (KiExercise){0};
  CHECK(start_ki_exercise(&exercise,&kiState));
  for(unsigned tick = 1; tick <= KI_EXERCISE_FRAMES; tick++) {
    tick_ki_exercise(&exercise,tick <= 256 ? 1u<<(tick%2 ? PAD_A : PAD_X) : 0);
    unsigned expected = (tick > 9) + (tick > 21) + (tick > 35) + (tick > 49);
    CHECK(exercise.aura == expected);
  }
  CHECK(!exercise.presses && resolve_ki_exercise(&exercise,&kiState));
  CHECK(exercise.stage == KI_MISSED && trainee.ki == 91 && !kiState.sessionsLeft);

  /* Two literals followed by a distance-two overlapping run. */
  uint8_t packed[] = {8, 0, 3, 'A', 'B', 0x23, 0};
  uint8_t out[32];
  CHECK(unpack_graphics(packed, sizeof packed, out, sizeof out) == 8);
  CHECK(!memcmp(out, "ABABABAB", 8));
  for(size_t n = 0; n < sizeof packed; n++)
    CHECK(!unpack_graphics(packed, n, out, sizeof out));
  CHECK(!unpack_graphics(packed, sizeof packed, out, 7));
  packed[5] = 3;
  CHECK(!unpack_graphics(packed, sizeof packed, out, sizeof out));
  packed[5] = 0x24;
  CHECK(!unpack_graphics(packed, sizeof packed, out, sizeof out));
  packed[5] = 0x43;
  CHECK(unpack_graphics(packed, sizeof packed, out, sizeof out) == 8);
  CHECK(!memcmp(out, "AB\0\0AB\0\0", 8));
  for(unsigned i = 0; i < sizeof out; i++) out[i] = i;
  CHECK(!interleave_tiles(out, 31));
  CHECK(interleave_tiles(out, sizeof out));
  CHECK(out[0] == 0 && out[1] == 8 && out[14] == 7 && out[17] == 24);

  RandomStreams streams = {0, 65535};
  EffectSlot effect = {0};
  seed_effect(&effect, &streams);
  CHECK(streams.first == 102 && streams.second == 77);
  CHECK(effect.counter == 5 && effect.variant == 0xa1);
  CHECK(effect.x == 142 && effect.y == 85);
  seed_effect(&effect, &streams);
  CHECK(streams.first == 102 && streams.second == 77);

  Palette red = {{31}}, blue = {{31744}};
  SpritePart parts[] = {{-16, -16, 5, 0x30}, {0, 0, 2, 0x30}, {16, 0, 1, 0x30}};
  Actor a = {&red, {parts, 3, true}, 0, 17, 2, true};
  Actor b = {&blue, {parts, 3, false}, 255, 241, 4, false};
  const Actor *slots[ACTOR_SLOTS] = {&a, NULL, &b};
  ActorFrame frame = {.paletteUpdates = 255};
  draw_actors(&frame, slots, true, 3);
  CHECK(frame.paletteUpdates == 1 && frame.palettes[3].colors[0] == 31744);
  CHECK(frame.count == 4 && frame.sprites[0].x == -16 && frame.sprites[0].y == 0);
  CHECK(frame.sprites[0].attributes == 0x37 && frame.sprites[0].large);
  CHECK(frame.sprites[3].x == 239 && frame.sprites[3].y == 224);
  CHECK(!frame.sprites[3].large);
  frame.count = SPRITE_LIMIT - 1;
  draw_actors(&frame, slots, false, 0);
  CHECK(frame.count == SPRITE_LIMIT && frame.sprites[SPRITE_LIMIT-1].tile == 5);
  CHECK(frame.palettes[2].colors[0] == 31 && frame.palettes[4].colors[0] == 31744);

  WorldObject objects[WORLD_SLOTS] = {0};
  InteractionQuery query = {{0, 0}, FACE_UP, 11, false, true};
  objects[1] = (WorldObject){{0, 65528}, 12, 12, 5, 7, true, false};
  objects[2] = (WorldObject){{0, 65528}, 12, 12, 26, 0, true, false};
  Contact contact = find_contact(&query, objects);
  CHECK(contact.kind == CONTACT_EVENT && contact.slot == 1 && contact.target == 44);
  query.map = 9;
  CHECK(find_contact(&query, objects).kind == CONTACT_OBJECT);
  query.action = false;
  CHECK(find_contact(&query, objects).kind == CONTACT_BLOCKED);
  objects[1].position.x = 12;
  CHECK(find_contact(&query, objects).kind == CONTACT_MAP);
  objects[1].position.x = 65524;
  CHECK(find_contact(&query, objects).kind == CONTACT_BLOCKED);
  query.disabled = true;
  CHECK(find_contact(&query, objects).kind == CONTACT_NONE);

  /* A voiced kana, gap, special symbol, page break and named insert. */
  uint8_t encoded[] = {0xf4,10,0xa0,1,0xcc,0xfe,0xff,0xfb,0xff,0xff};
  TextMessage message = {.source={encoded,sizeof encoded}, .column=3, .row=2};
  TextPage page;
  size_t offset = 0;
  CHECK(layout_text(&page, message, &offset, NULL) == TEXT_NEXT_PAGE);
  CHECK(page.portrait && page.speaker == 10 && offset == 7);
  CHECK(page.tiles[1][3] == 0x2440 && page.tiles[2][3] == 0x2409);
  CHECK(!page.tiles[2][4] && page.tiles[2][5] == 0x2551);
  CHECK(layout_text(&page, message, &offset, NULL) == TEXT_INVALID && offset == 7);
  const uint8_t name[] = {0x46,0x63,0xb9,0x65};
  TextSpan inserts[6] = {[5]={name,sizeof name}};
  CHECK(layout_text(&page, message, &offset, inserts) == TEXT_FINISHED);
  CHECK(page.tiles[2][3] == 0x2446 && page.tiles[1][5] == 0x2440);
  CHECK(!page.portrait && offset == sizeof encoded);
  for(size_t i = 0; i < 7; i++) {
    offset = 0;
    message.source.size = i;
    CHECK(layout_text(&page, message, &offset, inserts) == TEXT_INVALID && !offset);
  }
  message.source.size = sizeof encoded;
  message.column = TEXT_COLUMNS-1;
  CHECK(layout_text(&page, message, &offset, inserts) == TEXT_INVALID && !offset);
  SupportInventory inventory = {0};
  uint8_t attributes[SUPPORT_TYPES] = {0};
  CHECK(give_support_card(&inventory, attributes, SUPPORT_TYPES, 0) == INVALID_SUPPORT_CARD);
  CHECK(give_support_card(&inventory, attributes, 26, 5) == SUPPORT_ADDED);
  CHECK(inventory.count == 1 && inventory.cards[0].attributes == 0x84);

  FieldParty roster = {0};
  roster.heroes[0] = (Hero){.active=true,.hp=25,.power=300};
  roster.heroes[1] = (Hero){.active=true,.hp=10,.path=GROWTH_PATHS};
  SupportInventory supplies = {.cards={{20,128},{7,128},{20,129}},.count=3};
  DialogueState scene = {.fieldParty=&roster,.heroes=roster.heroes,.inventory=&supplies,
                         .basePowers=(uint32_t[GROWTH_PATHS]){500},.partyCount=2};
  CHECK(apply_dialogue_action(&scene, 78, SAVE_STORY_PARTY, NULL).effect == ACTION_INVALID);
  CHECK(supplies.count == 3 && !roster.previousCount && !roster.saved[0].active);
  CHECK(apply_dialogue_action(&scene, 11, ENEMY_RETREAT, NULL).effect == ACTION_INVALID);
  CHECK(roster.heroes[0].power == 300);
  roster.heroes[1].path = 2;
  CHECK(apply_dialogue_action(&scene, 78, SAVE_STORY_PARTY, NULL).effect == ACTION_CONTINUE);
  CHECK(supplies.count == 2 && supplies.cards[0].type == 7 && supplies.cards[1].attributes == 129);
  CHECK(roster.previousCount == 2 && roster.saved[2].hp == 10 && roster.heroes[1].hp == 10);
  CHECK(apply_dialogue_action(&scene, 11, ENEMY_RETREAT, NULL).effect == ACTION_ENEMY_FLED);
  CHECK(roster.heroes[0].power == 500 && roster.saved[0].power == 300);

  uint8_t story[4] = {0};
  DialogueState dialogue = {.inventory=&inventory, .flags=story};
  CHECK(apply_dialogue_action(&dialogue, 0, 52, attributes).effect == ACTION_UNHANDLED);
  CHECK(apply_dialogue_action(&dialogue, 28, 13, attributes).effect == ACTION_INVALID);
  CHECK(apply_dialogue_action(&dialogue, 107, 17, attributes).effect == ACTION_INVALID);
  dialogue.selectedCard = 1;
  CHECK(apply_dialogue_action(&dialogue, 62, 39, attributes).effect == ACTION_INVALID);
  CHECK(inventory.count == 1 && !story[1]);
  dialogue.selectedCard = 0;
  CHECK(apply_dialogue_action(&dialogue, 62, 39, attributes).effect == ACTION_CONTINUE);
  CHECK(!inventory.count && story[1] == 64);
  CHECK(!discard_support_card(&inventory, 0));
  dialogue.balance = 980;
  dialogue.reward = 50;
  CHECK(apply_dialogue_action(&dialogue, 17, 20, attributes).effect == ACTION_CLOSE);
  CHECK(dialogue.balance == 999);

  DialogueChoice question = {.action=CONFIRM_OFFER};
  dialogue.acceptanceFlag = 9;
  CHECK(choose_reply(&question, &dialogue, 1u<<PAD_B).effect == ACTION_CHOICE);
  CHECK(choose_reply(&question, &dialogue, 1u<<PAD_A).effect == ACTION_CONTINUE);
  CHECK(!question.action && story[1] == 66);
  CHECK(choose_reply(&question, &dialogue, 1u<<PAD_A).effect == ACTION_INVALID);
  question = (DialogueChoice){.action=CHOOSE_GRAVITY};
  CHECK(choose_reply(&question, &dialogue, 1u<<PAD_UP).effect == ACTION_CHOICE);
  CHECK(question.row == 9 && dialogue.gravity == 100);
  CHECK(choose_reply(&question, &dialogue, 1u<<PAD_DOWN).effect == ACTION_CHOICE);
  CHECK(question.row == 0 && dialogue.gravity == 10);

  WorldObject scenery[WORLD_SLOTS] = {
    {.occupied=true, .id=159}, {.occupied=true, .id=211},
    {.occupied=true, .id=160, .position={65524,11}},
    {.occupied=true, .id=210, .position={0,0}}
  };
  InteractionQuery search = {.position={0,8}, .facing=FACE_UP};
  CHECK(find_search_object(&search, scenery) == 2);
  scenery[2].position.y = 12;
  CHECK(find_search_object(&search, scenery) == 3);
  scenery[3].occupied = false;
  CHECK(find_search_object(&search, scenery) == WORLD_SLOTS);

  CardShop shop = {.stock={.count=2, .cards={{3,128},{7,132}}}, .price={[3]=10,[7]=4}};
  SupportInventory bag = {0};
  DialogueState customer = {.inventory=&bag, .balance=9};
  CHECK(buy_card(&customer, &shop, 2) == TRADE_INVALID);
  CHECK(buy_card(&customer, &shop, 0) == NOT_ENOUGH_CREDITS);
  CHECK(!bag.count && customer.balance == 9);
  CHECK(buy_card(&customer, &shop, 1) == BOUGHT_CARD);
  CHECK(sell_card(&customer, &shop, 0) == PROTECTED_CARD);
  CHECK(customer.balance == 5 && bag.count == 1 && bag.cards[0].type == 7);
  customer.balance = 998;
  bag.cards[0].attributes = 128;
  CHECK(sell_card(&customer, &shop, 0) == SOLD_LAST_CARD);
  CHECK(!bag.count && customer.balance == 999);
  CHECK(move_shop_cursor(5, 7, 1u<<PAD_DOWN) == 6);
  CHECK(move_shop_cursor(5, 6, 1u<<PAD_DOWN) == 5);
  CHECK(move_shop_cursor(6, 7, 1u<<PAD_UP) == 4);

  Hero trainees[ALLY_SLOTS] = {{.active=true,.level=21,.hp=100}, {.active=true,.level=48}};
  DialogueState training = {.stake=training_fee(trainees),.balance=59,.sessionsLeft=2};
  CHECK(training.stake == 30 && !enter_battle_training(&training));
  training.balance = 60;
  CHECK(enter_battle_training(&training) && training.balance == 30);
  CHECK(flee_battle_training(&training) && !training.balance && training.sessionsLeft == 1);
  CHECK(!flee_battle_training(&training));

  DialogueBook book = {0};
  book.speakers[0] = (Conversation){.count=2, .replies={
    {.forbidden=1, .setFlags=1, .script=19}, {.required=1, .script=21}
  }};
  WorldObject people[WALKER_SLOTS] = {
    {.occupied=true, .position={120,76}, .halfWidth=8, .halfHeight=8}
  };
  query = (InteractionQuery){.position={120,100}, .facing=FACE_UP};
  uint8_t flags[4] = {0};
  TalkResult reply;
  TalkContext context = {0};
  CHECK(talk_to_character(&reply, &book, &query, people, false, context, flags));
  CHECK(reply.script == 49 && !flags[0]);
  CHECK(talk_to_character(&reply, &book, &query, people, true, context, flags));
  CHECK(reply.script == 19 && flags[0] == 1);
  CHECK(talk_to_character(&reply, &book, &query, people, true, context, flags));
  CHECK(reply.script == 21);
  people[0].id = 104;
  CHECK(!talk_to_character(&reply, &book, &query, people, true, context, flags));
  CHECK(reply.script == 21 && flags[0] == 1);

  ActorPose poses[2] = {{parts, 1, false}, {parts+1, 1, false}};
  Walker walkers[WALKER_SLOTS] = {0};
  walkers[0] = (Walker){.position={50,40},.poses=poses,.poseCount=2};
  frame.count = 0;
  WorldPoint camera = {0, 0};
  CHECK(draw_walkers(&frame, walkers, camera, 15) && frame.sprites[0].tile == 5);
  CHECK(draw_walkers(&frame, walkers, camera, 16) && frame.sprites[1].tile == 2);
  walkers[0].fixed = true;
  CHECK(draw_walkers(&frame, walkers, camera, 16) && frame.sprites[2].tile == 5);
  walkers[0].frame = 2;
  CHECK(!draw_walkers(&frame, walkers, camera, 0));
  return 0;
}
