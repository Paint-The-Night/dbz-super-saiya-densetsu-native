#include "engine/battle.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(expr) do { if(!(expr)) { fprintf(stderr, "line %d: %s\n", __LINE__, #expr); exit(1); } } while(0)

int main(void) {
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
