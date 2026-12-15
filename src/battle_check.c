#include "battle_check.h"

static unsigned word(const uint8_t *p) { return p[0] + 256u * p[1]; }
static RandomStreams streams(const uint8_t *ram) {
  return (RandomStreams){word(ram + 0x2f), word(ram + 0x31)};
}
static bool same_streams(RandomStreams rng, const uint8_t *ram) {
  return rng.first == word(ram + 0x2f) && rng.second == word(ram + 0x31);
}
static bool same_card(BattleCard card, const uint8_t *p) {
  return card.attack == p[0] && card.defense == p[1] && card.suit == p[2];
}

static void read_slots(EnemyParty *party, const uint8_t *ram) {
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
    const uint8_t *p = ram + 0xe00 + i * 32;
    party->slots[i].present = p[0] != 0;
    party->slots[i].type = p[1];
  }
}

static bool same_formation(const EnemyParty *party, const uint8_t *ram) {
  if(party->count != ram[0xea0] || party->layout != ram[0xea5]) return false;
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
    const Enemy *enemy = &party->slots[i];
    const uint8_t *p = ram + 0xe00 + i * 32;
    if(p[0] != (enemy->present ? 0x40 : 0) || p[1] != enemy->type) return false;
    if(enemy->present && p[28] != enemy->type) return false;
  }
  return true;
}

static bool same_stats(const EnemyParty *party, const uint8_t *ram) {
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
    const Enemy *enemy = &party->slots[i];
    if(!enemy->present) continue;
    const uint8_t *p = ram + 0xe00 + i * 32;
    if(p[2] != enemy->level || word(p + 3) != enemy->hp || word(p + 5) != enemy->ki ||
       word(p + 7) + 65536u * p[9] != enemy->power || word(p + 10) != enemy->maxHp ||
       word(p + 12) != enemy->maxKi || p[14] != enemy->rating || p[23] != enemy->attribute ||
       p[27] != enemy->school) return false;
  }
  return true;
}

static void predict_opening(BattleCheck *c, const uint8_t *ram) {
  Combatants allies = {0}, enemies = {0};
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    const uint8_t *p = ram + 0xb00 + 32 * i;
    if((p[0] & 0xc0) == 0xc0) allies.power[allies.count++] = word(p + 7) + 65536u * p[9];
  }
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
    const uint8_t *p = ram + 0xe00 + 32 * i;
    if(p[0] & 0x40) enemies.power[enemies.count++] = word(p + 7) + 65536u * p[9];
  }
  c->allies = average_power(&allies);
  c->enemies = average_power(&enemies);
  c->rng = streams(ram);
  c->openingFlags = ram[0xea2] & 63;
  BattleOpening result = roll_opening(c->allies, c->enemies, !(ram[0x1ae] & 128),
                                      !(c->openingFlags & 32), &c->rng);
  c->comparePower = !(ram[0x1ae] & 128) && result != RARE_OPENING;
  if(result == POWER_OPENING) c->openingFlags |= 128;
  if(result == RARE_OPENING) c->openingFlags |= 64;
  c->opening = true;
}

void observe_battle(BattleCheck *c, unsigned site, const uint8_t *ram,
                    bool mapped, uint8_t type) {
  switch(site) {
    case 0x01f871:
      if(mapped) predict_opening(c, ram);
      else c->skipped++;
      break;
    case 0x01f88f: case 0x01f90e:
      if(!c->opening) return;
      c->failed |= c->openingFlags != ram[0xea2] || !same_streams(c->rng, ram);
      if(c->comparePower)
        c->failed |= c->allies != word(ram + 0x63) + 65536u * ram[0x65] ||
                     c->enemies != word(ram + 0x67) + 65536u * ram[0x69];
      c->openings++;
      c->opening = false;
      break;
    case 0x01f692:
      if(!mapped || ram[0xea3] >= REV1_GROUPS) { c->skipped++; return; }
      read_slots(&c->party, ram);
      arrange_enemies(&c->party, &c->assets.groups[ram[0xea3]]);
      c->forming = true;
      break;
    case 0x01f6db:
      if(!c->forming) return;
      c->failed |= !same_formation(&c->party, ram);
      c->forming = false;
      c->formations++;
      break;
    case 0x01f719:
      if(!mapped) { c->skipped++; return; }
      read_slots(&c->party, ram);
      c->rng = streams(ram);
      c->initializing = initialize_enemies(&c->party, &c->assets.catalog, &c->rng);
      if(!c->initializing) c->skipped++;
      break;
    case 0x01f7f1:
      if(!c->initializing) return;
      c->failed |= !same_stats(&c->party, ram) || !same_streams(c->rng, ram);
      c->initializing = false;
      c->stats++;
      break;
    case 0x01f802:
      if(!mapped) { c->skipped++; return; }
      if(ram[0xd9b] & 128) return; /* deferred draw */
      read_slots(&c->party, ram);
      c->rng = streams(ram);
      c->dealing = deal_enemy_cards(&c->party, &c->assets.catalog, &c->rng);
      if(!c->dealing) c->skipped++;
      break;
    case 0x01f83c:
      if(!c->dealing) return;
      for(unsigned i = 0; i < ENEMY_SLOTS; i++)
        c->failed |= !same_card(c->party.slots[i].card, ram + 0xe14 + 32 * i);
      c->failed |= !same_streams(c->rng, ram);
      c->dealing = false;
      c->hands++;
      break;
    case 0x0594a1:
      if(!mapped || type >= REV1_ENEMIES) { c->skipped++; return; }
      c->cardRng = streams(ram);
      c->card = draw_enemy_card(&c->assets.types[type], &c->cardRng);
      c->drawing = true;
      break;
    case 0x059569:
      if(!c->drawing) return;
      c->failed |= !same_card(c->card, ram) || !same_streams(c->cardRng, ram);
      c->drawing = false;
      c->draws++;
      break;
  }
}
