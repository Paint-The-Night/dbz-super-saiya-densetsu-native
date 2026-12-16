#include "battle_check.h"

static unsigned word(const uint8_t *p) { return p[0] + 256u * p[1]; }
static unsigned triple(const uint8_t *p) { return word(p) + 65536u*p[2]; }

static Hero read_hero(const uint8_t *p) {
  return (Hero){
    .active=(p[0] & 0x40) != 0, .type=p[1], .level=p[2], .path=p[28],
    .hp=word(p+3), .ki=word(p+5), .power=triple(p+7), .maxHp=word(p+10),
    .maxKi=word(p+12), .rating=p[14], .experience=triple(p+15)
  };
}

static bool same_hero(const Hero *a, Hero b) {
  return a->type == b.type && a->active == b.active && a->path == b.path &&
         a->level == b.level && a->rating == b.rating && a->experience == b.experience &&
         a->hp == b.hp && a->maxHp == b.maxHp && a->ki == b.ki && a->maxKi == b.maxKi &&
         a->power == b.power;
}

static RandomStreams streams(const uint8_t *ram) {
  return (RandomStreams){word(ram + 0x2f), word(ram + 0x31)};
}
static bool same_streams(RandomStreams rng, const uint8_t *ram) {
  return rng.first == word(ram + 0x2f) && rng.second == word(ram + 0x31);
}
static bool same_card(BattleCard card, const uint8_t *p) {
  return card.attack == p[0] && card.defense == p[1] && card.suit == p[2];
}

static void read_slots(EnemyParty *party, const uint8_t *ram, unsigned mask) {
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
    const uint8_t *p = ram + 0xe00 + i * 32;
    party->slots[i].present = (p[0] & mask) != 0;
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

static bool predict_backdrop(BattleCheck *c, const uint8_t *ram) {
  for(unsigned y = 0; y < BACKDROP_SIDE; y++)
    for(unsigned x = 0; x < BACKDROP_SIDE; x++)
      c->backdrop.tiles[y][x] = word(ram + 0x4000 + 2 * (y * BACKDROP_SIDE + x));
  for(unsigned i = SPRITE_SLOTS; i < ENEMY_SLOTS; i++) {
    const uint8_t *slot = ram + 0xe00 + i * 32;
    if(!(slot[0] & 0x40)) continue;
    unsigned tile = word(slot + 15) / 2;
    EnemyPosition origin = {tile % BACKDROP_SIDE, tile / BACKDROP_SIDE};
    if(slot[1] >= REV1_ENEMIES || tile >= BACKDROP_SIDE * BACKDROP_SIDE ||
       !paint_enemy(&c->backdrop, &c->assets.types[slot[1]].shape, origin, i)) return false;
  }
  return true;
}

static bool predict_sprites(BattleCheck *c, const uint8_t *ram) {
  for(unsigned i = 0; i < SPRITE_SLOTS; i++) {
    const uint8_t *slot = ram + 0xe00 + 32 * i;
    EnemySprite *sprite = &c->sprites[i];
    sprite->count = 0;
    if(!(slot[0] & 0x40)) continue;
    if(slot[1] >= REV1_ENEMIES ||
       !compose_enemy(&c->assets.types[slot[1]].shape, sprite)) return false;
  }
  return true;
}

static bool same_sprite(const EnemySprite *sprite, const uint8_t *data) {
  if(*data++ != 0) return false;
  for(unsigned i = 0; i < sprite->count; i++, data += 4) {
    EnemyPiece piece = sprite->pieces[i];
    if(data[0] != (uint8_t)piece.y || data[1] != piece.tile ||
       data[2] != 0x30 || data[3] != (uint8_t)piece.x) return false;
  }
  return *data == 0x80;
}

void observe_battle(BattleCheck *c, unsigned site, const uint8_t *ram,
                    bool mapped, uint8_t type) {
  switch(site) {
    case 0x059701:
      if(!mapped) { c->skipped++; return; }
      read_slots(&c->party, ram, 0x40);
      begin_rewards(&c->rewards, &c->party);
      c->starting = true;
      break;
    case 0x059767:
      if(!c->starting) return;
      for(unsigned i = 0; i < ENEMY_SLOTS; i++)
        c->failed |= c->rewards.opponents.type[i] != ram[0x17c1+i];
      c->failed |= c->rewards.experience != triple(ram + 0x14f3);
      c->rewardStarts++;
      c->starting = false;
      break;
    case 0x1d8c33:
      if(!mapped) { c->skipped++; return; }
      for(unsigned i = 0; i < ENEMY_SLOTS; i++)
        c->rewards.opponents.type[i] = ram[0x17c1+i];
      c->rewards.experience = triple(ram + 0x14f3);
      c->scoring = count_defeat(&c->rewards, &c->assets.catalog, word(ram+0x14c5) / 32);
      if(!c->scoring) c->skipped++;
      break;
    case 0x1d8c66:
      if(!c->scoring) return;
      c->failed |= c->rewards.experience != triple(ram + 0x14f3);
      c->defeats++;
      c->scoring = false;
      break;
    case 0x058fae:
      if(!mapped) { c->skipped++; return; }
      c->heroOffset = word(ram + 0x14f9);
      if(c->heroOffset >= ALLY_SLOTS * 32) return;
      c->hero = read_hero(ram + 0xb00 + c->heroOffset);
      c->growth = award_experience(&c->hero, c->assets.growth, triple(ram + 0x14f3));
      c->awarding = c->growth != INVALID_GROWTH;
      if(!c->awarding) c->skipped++;
      break;
    case 0x058fe1:
      if(!c->awarding) return;
      c->failed |= !same_hero(&c->hero, read_hero(ram + 0xb00 + c->heroOffset)) ||
                   ram[0x1f] != (c->growth == LEVEL_UP ? 128 : 0);
      c->awards++;
      c->awarding = false;
      break;
    case 0x01f611:
      if(!mapped) { c->skipped++; return; }
      read_slots(&c->party, ram, 0x40);
      c->positioning = position_enemies(&c->party, &c->assets.catalog);
      if(!c->positioning) c->skipped++;
      break;
    case 0x01f65f:
      if(!c->positioning) return;
      for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
        const Enemy *enemy = &c->party.slots[i];
        if(!enemy->present) continue;
        EnemyPosition pos = enemy->position;
        unsigned packed = i < SPRITE_SLOTS ? pos.x + 256u * pos.y
                                           : 2u * (pos.x + BACKDROP_SIDE * pos.y);
        c->failed |= packed != word(ram + 0xe0f + 32*i);
      }
      c->positions++;
      c->positioning = false;
      break;
    case 0x01f4b6:
      c->composing = mapped && predict_sprites(c, ram);
      if(!c->composing) c->skipped++;
      break;
    case 0x01f4e8:
      c->painting = mapped && predict_backdrop(c, ram);
      if(!c->painting) c->skipped++;
      if(!c->composing) return;
      for(unsigned i = 0; i < SPRITE_SLOTS; i++) {
        if(!c->sprites[i].count) continue;
        c->failed |= !same_sprite(&c->sprites[i], ram + 0x5000 + i * 256);
        c->compositions++;
      }
      c->composing = false;
      break;
    case 0x01f525:
      if(!c->painting) return;
      for(unsigned y = 0; y < BACKDROP_SIDE; y++)
        for(unsigned x = 0; x < BACKDROP_SIDE; x++)
          c->failed |= c->backdrop.tiles[y][x] != word(ram + 0x4000 + 2*(y*BACKDROP_SIDE+x));
      c->painting = false;
      c->backdrops++;
      break;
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
      read_slots(&c->party, ram, 0xff);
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
      read_slots(&c->party, ram, 0xff);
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
      read_slots(&c->party, ram, 0xff);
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
