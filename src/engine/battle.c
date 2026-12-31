#include "battle.h"
#include "roster.h"

/* $01:97AE checks the central fighter only. */
bool can_inspect_enemies(const EnemyParty *party) {
  const Enemy *center = &party->slots[0];
  if(!center->present) return true;
  switch(center->type) {
    case F_FRIEZA1: case F_FRIEZA2: case F_FRIEZA3: case F_FRIEZA4:
    case F_FRIEZA78: case F_FRIEZA99: case F_FRIEZA100: case F_FRIEZA104:
      return false;
    default: return true;
  }
}

PlayerDeck standard_player_deck(void) {
  /* Symmetric probabilities for ranks 1 through 8, out of 32 rolls. */
  static const unsigned weights[] = {3,4,4,5,5,4,4,3};
  PlayerDeck deck;
  unsigned roll = 0;
  for(unsigned rank = 1; rank <= 8; rank++)
    for(unsigned n = 0; n < weights[rank-1]; n++) deck.ranks[roll++] = rank;
  return deck;
}

BattleCard draw_player_card(const PlayerDeck *deck, RandomStreams *rng, uint8_t phase) {
  BattleCard card;
  card.attack = deck->ranks[next_random(&rng->first) % CARD_WEIGHTS];
  card.defense = deck->ranks[next_random(&rng->second) % CARD_WEIGHTS];
  do {
    /* The suit subtraction includes a borrow unless adding 17 wrapped
     * the first stream. A rejected suit consumes only this stream. */
    uint16_t roll = next_random(&rng->first);
    unsigned borrow = roll >= RANDOM_INCREMENT;
    card.suit = (phase - roll - borrow) & 7;
  } while(card.suit == 7);
  return card;
}

void refill_hand(PlayerHand *hand, const PlayerDeck *deck, RandomStreams *rng, uint8_t phase) {
  while(hand->count < HAND_SIZE)
    hand->cards[hand->count++] = draw_player_card(deck, rng, phase);
}

bool can_change_hand(const PlayerHand *hand, unsigned type, unsigned slot) {
  if(hand->count != HAND_SIZE || slot >= HAND_SIZE) return false;
  BattleCard card = hand->cards[slot];
  switch(type) {
    case MAX_ATTACK_CARD: return card.attack != 8;
    case MAX_DEFENSE_CARD: return card.defense != 8;
    case TECHNIQUE_CARD: return card.suit != 5;
    case CARD_GOKU: return card.attack != 8 || card.defense != 8 || card.suit != 7;
    case CARD_TURTLE:
    case REDRAW_CARD: return true;
    default: return false;
  }
}

bool hand_card_hidden(const HandChange *change, unsigned slot) {
  if(change->type != REDRAW_CARD || slot >= HAND_SIZE) return false;
  unsigned hide = REDRAW_INTERVAL*(slot+1);
  return change->elapsed >= hide && change->elapsed < hide+REDRAW_DEAL_TICK+32;
}

bool tick_hand_change(HandChange *change, PlayerHand *hand, const PlayerDeck *deck,
                      RandomStreams *rng, uint8_t phase) {
  if(change->type == CARD_TURTLE) {
    /* $01:EC51 swaps one pair, then holds it for 32 updates. */
    if(change->slot >= HAND_SIZE) return true;
    if(++change->elapsed == 96) {
      BattleCard *card = &hand->cards[change->slot];
      uint8_t attack = card->attack;
      card->attack = card->defense;
      card->defense = attack;
    }
    if(change->elapsed < 128) return false;
    change->elapsed = 0;
    return ++change->slot == HAND_SIZE;
  }
  /* The redraw hides each card in turn, pauses, then reveals the new
   * hand in the same order. Targeted changes hold the result for 96 ticks. */
  unsigned delay = change->type == REDRAW_CARD ? REDRAW_DEAL_TICK :
                   change->type == MAX_ATTACK_CARD ? 128 : 96;
  unsigned duration = delay + (change->type == REDRAW_CARD ? REDRAW_DEAL_TICK+64 : 96);
  if(change->elapsed >= duration) return true;
  if(++change->elapsed == delay) {
    BattleCard *card = &hand->cards[change->slot];
    switch(change->type) {
      case MAX_ATTACK_CARD: card->attack = 8; break;
      case MAX_DEFENSE_CARD: card->defense = 8; break;
      case TECHNIQUE_CARD: card->suit = 5; break;
      case CARD_GOKU: *card = (BattleCard){8,8,7}; break;
      case REDRAW_CARD:
        hand->count = 0;
        refill_hand(hand, deck, rng, phase);
        break;
    }
  }
  return change->elapsed == duration;
}

bool play_card(PlayerHand *hand, unsigned index, BattleCard *played) {
  if(hand->count > HAND_SIZE || index >= hand->count) return false;
  *played = hand->cards[index];
  hand->count--;
  for(unsigned i = index; i < hand->count; i++)
    hand->cards[i] = hand->cards[i+1];
  return true;
}

void arrange_enemies(EnemyParty *party, const EnemyFormation *formation) {
  party->count = 0;
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
    Enemy *enemy = &party->slots[i];
    enemy->present = formation->type[i] != EMPTY_ENEMY;
    if(enemy->present) {
      enemy->type = formation->type[i];
      party->count++;
    }
  }
  /* Two- and three-enemy parties each have two different arrangements. */
  switch(party->count) {
    case 2: party->layout = party->slots[1].present ? 4 : 3; break;
    case 3: party->layout = party->slots[1].present ? 2 : 1; break;
    case 4: party->layout = 5; break;
    default: party->layout = 0; break;
  }
}

static uint32_t roll_power(uint32_t base, const uint16_t variation[8], RandomStreams *rng) {
  /* The original converts to packed decimal. Both low digits participate
   * in the subtraction, even though only three bits select the spread. */
  unsigned packed = (base / 10 % 10) * 16 + base % 10;
  unsigned spread = variation[packed % 8];
  uint32_t center = base - packed;
  return ((next_random(&rng->first) & 1) ? center - spread : center + spread) & 0xffffff;
}

bool initialize_enemies(EnemyParty *party, const EnemyCatalog *catalog, RandomStreams *rng) {
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
    Enemy *enemy = &party->slots[i];
    if(!enemy->present) continue;
    if(enemy->type >= catalog->typeCount) return false;
    const EnemyType *type = &catalog->types[enemy->type];
    enemy->school = type->school;
    enemy->level = type->level;
    enemy->hp = enemy->maxHp = type->hp;
    enemy->ki = enemy->maxKi = type->ki;
    enemy->defense = type->defense;
    enemy->rating = type->rating;
    enemy->power = roll_power(type->power, catalog->variation, rng);
  }
  return true;
}

BattleCard draw_enemy_card(const EnemyType *type, RandomStreams *rng) {
  const CardProfile *profile = &type->cards;
  uint8_t roll = next_random(&rng->first);
  BattleCard card = {
    .attack = profile->attack[roll % CARD_WEIGHTS],
    .defense = profile->defense[next_random(&rng->second) % CARD_WEIGHTS]
  };
  /* Always draw a suit, even when the profile overrides it. The second
   * stream cycles through all 16 suit positions before repeating. */
  for(unsigned i = 0; i < SUIT_WEIGHTS; i++) {
    card.suit = profile->suits[next_random(&rng->second) % SUIT_WEIGHTS];
    if(profile->rule != AVOID_OWN || card.suit != type->school) break;
  }
  switch(profile->rule) {
    case RARE_FIVE:
      if(roll < 128 && roll % 4 == 0) card.suit = 5;
      break;
    case FAVOR_FIVE:
      if(roll % 4 < 2) card.suit = 5;
      break;
    case FAVOR_OWN:
      if(roll >= 128) card.suit = type->school;
      break;
    case OWN_OR_FIVE:
      if(roll >= 128) card.suit = type->school;
      else if(roll % 4 < 2) card.suit = 5;
      break;
    default: break;
  }
  return card;
}

bool deal_enemy_cards(EnemyParty *party, const EnemyCatalog *catalog, RandomStreams *rng) {
  /* Empty slots also consume random numbers, affecting later turns. */
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
    Enemy *enemy = &party->slots[i];
    if(enemy->type >= catalog->typeCount) return false;
    enemy->card = draw_enemy_card(&catalog->types[enemy->type], rng);
  }
  return true;
}

bool prepare_enemy_party(EnemyParty *party, const EnemyFormation *formation,
                         const EnemyCatalog *catalog, RandomStreams *rng) {
  EnemyParty next = *party;
  RandomStreams seeds = *rng;
  arrange_enemies(&next, formation);
  if(!initialize_enemies(&next, catalog, &seeds) ||
     !deal_enemy_cards(&next, catalog, &seeds) ||
     !position_enemies(&next, catalog)) return false;
  *party = next;
  *rng = seeds;
  return true;
}

uint32_t average_power(const Combatants *team) {
  /* The game's divider consumes a 24-bit sum and produces all ones
   * for an empty party. */
  if(!team->count || team->count > ALLY_SLOTS) return 0xffffff;
  uint32_t sum = 0;
  for(unsigned i = 0; i < team->count; i++) sum += team->power[i];
  return (sum & 0xffffff) / team->count;
}

static bool at_least(uint32_t a, uint32_t b) {
  /* Rev 1 compares the low words first and breaks ties with the high bytes. */
  if((uint16_t)a != (uint16_t)b) return (uint16_t)a > (uint16_t)b;
  return a >= b;
}

static unsigned opening_threshold(uint32_t allies, uint32_t enemies) {
  if(!at_least(allies, enemies)) return 10;
  /* The middle comparison doubles the low word but halves the high
   * part. Its low bit becomes the new least significant bit. */
  uint32_t split = (allies / 131072) * 65536 + (uint16_t)(2 * allies + (allies / 65536 % 2));
  if(at_least(split, enemies)) return 20;
  return at_least(allies / 5, enemies) ? 30 : 40;
}

/* The cartridge discards values 101 through 127 before comparing. */
static unsigned draw_percent(RandomStreams *rng) {
  unsigned draw;
  do {
    draw = next_random(&rng->first) % 128;
  } while(draw > 100);
  return draw;
}

BattleOpening roll_opening(uint32_t allies, uint32_t enemies, bool enabled,
                           bool allowPower, RandomStreams *rng) {
  if(!enabled) return STANDARD_OPENING;
  if(rng->first % 32 == 31) return RARE_OPENING;
  if(!allowPower) return STANDARD_OPENING;
  return draw_percent(rng) < opening_threshold(allies, enemies) ? POWER_OPENING : STANDARD_OPENING;
}

BattleOption cycle_battle_option(BattleOption current, bool up, bool escapeLocked) {
  do {
    current = (BattleOption)((current + (up ? 3 : 1)) % 4);
  } while(escapeLocked && current == OPTION_RUN);
  return current;
}

bool weaken_hand(PlayerHand *hand) {
  bool minimum = true;
  for(unsigned i = 0; i < HAND_SIZE; i++) {
    BattleCard *card = &hand->cards[i];
    if(card->attack > 1) card->attack--;
    if(card->defense > 1) card->defense--;
    if(card->attack != 1 || card->defense != 1) minimum = false;
  }
  return minimum;
}

bool roll_escape(uint32_t allies, uint32_t enemies, BattleOpening opening,
                 EscapeRule rule, RandomStreams *rng) {
  if(rule == ESCAPE_BLOCKED) return false;
  if(rule == ESCAPE_GUARANTEED || opening == RARE_OPENING) return true;
  unsigned threshold = 25;
  if(at_least(allies, enemies)) {
    if(!at_least(allies, 2 * enemies)) threshold = 40;
    else if(!at_least(allies, 4 * enemies)) threshold = 50;
    else threshold = 77;
  }
  return draw_percent(rng) < threshold;
}

bool position_enemies(EnemyParty *party, const EnemyCatalog *catalog) {
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
    Enemy *enemy = &party->slots[i];
    if(!enemy->present) continue;
    if(enemy->type >= catalog->typeCount) return false;
    enemy->position = catalog->types[enemy->type].positions[i];
  }
  return true;
}

bool make_enemy_lineup(EnemyParty *display, const EnemyParty *party,
                       const EnemyCatalog *catalog, EnemyAppearance appearance) {
  EnemyParty lineup = *party;
  switch(appearance) {
    case ORIGINAL_POSE: break;
    case SUBSTITUTE_ZERO: lineup.slots[0].type = 0; break;
    case SUBSTITUTE_ONE: lineup.slots[0].type = 1; break;
    default: return false;
  }
  if(!position_enemies(&lineup, catalog)) return false;
  *display = lineup;
  return true;
}

bool compose_enemy(const EnemyShape *shape, EnemySprite *sprite) {
  if(!shape->width || !shape->height ||
     shape->width > SHAPE_SIDE || shape->height > SHAPE_SIDE) return false;
  sprite->count = 0;
  for(int y = 0; y < shape->height; y++) {
    for(int x = 0; x < shape->width; x++) {
      unsigned tile = shape->tiles[y * shape->width + x];
      if(tile == EMPTY_TILE) continue;
      if(sprite->count == MAX_ENEMY_TILES) return false;
      sprite->pieces[sprite->count++] = (EnemyPiece){
        .x = (x - shape->width / 2) * 8,
        .y = (y - shape->height / 2) * 8,
        .tile = tile
      };
    }
  }
  return true;
}

bool paint_enemy(EnemyBackdrop *backdrop, const EnemyShape *shape,
                 EnemyPosition origin, unsigned slot) {
  if(slot < SPRITE_SLOTS || slot >= ENEMY_SLOTS ||
     !shape->width || !shape->height ||
     shape->width > SHAPE_SIDE || shape->height > SHAPE_SIDE ||
     origin.x + shape->width > BACKDROP_SIDE ||
     origin.y + shape->height > BACKDROP_SIDE) return false;
  unsigned tileBank = slot == SPRITE_SLOTS ? 64 : 128;
  unsigned palette = slot == SPRITE_SLOTS ? 2 : 3;
  for(unsigned y = 0; y < shape->height; y++) {
    for(unsigned x = 0; x < shape->width; x++) {
      unsigned tile = shape->tiles[y * shape->width + x];
      if(tile == EMPTY_TILE) continue;
      backdrop->tiles[origin.y + y][origin.x + x] =
          0x2000 | (palette << 10) | tileBank | tile;
    }
  }
  return true;
}

static bool blit_piece(BattleImage *image, int left, int top, const EnemyArt *art, unsigned tile) {
  if(tile >= art->count || tile >= 64) return false;
  for(int y = 0; y < 8; y++) {
    if(top+y < 0 || top+y >= BATTLE_HEIGHT) continue;
    for(int x = 0; x < 8; x++) {
      if(left+x < 0 || left+x >= BATTLE_WIDTH) continue;
      unsigned ink = art->pixels[tile][y][x];
      if(ink >= 16) return false;
      if(ink) image->color[top+y][left+x] = art->colors[ink];
    }
  }
  return true;
}

bool draw_enemy_party(BattleImage *image, const EnemyParty *party,
                      const EnemyCatalog *catalog, const EnemyArt art[ENEMY_SLOTS]) {
  EnemyBackdrop backdrop = {0};
  for(unsigned i = SPRITE_SLOTS; i < ENEMY_SLOTS; i++) {
    const Enemy *enemy = &party->slots[i];
    if(!enemy->present) continue;
    if(enemy->type >= catalog->typeCount ||
       !paint_enemy(&backdrop, &catalog->types[enemy->type].shape, enemy->position, i)) return false;
  }
  for(unsigned y = 0; y < BATTLE_HEIGHT / 8; y++) {
    for(unsigned x = 0; x < BACKDROP_SIDE; x++) {
      unsigned cell = backdrop.tiles[y][x];
      if(!cell) continue;
      unsigned slot = SPRITE_SLOTS + ((cell >> 10) & 1);
      if(!blit_piece(image, x * 8, y * 8, &art[slot], cell % 64)) return false;
    }
  }
  for(int i = SPRITE_SLOTS - 1; i >= 0; i--) {
    const Enemy *enemy = &party->slots[i];
    if(!enemy->present) continue;
    EnemySprite sprite;
    if(enemy->type >= catalog->typeCount ||
       !compose_enemy(&catalog->types[enemy->type].shape, &sprite)) return false;
    /* The standing pose raises its anchor two pixels toward the top
     * of the shape. Sprite Y denotes the scanline before the first row. */
    EnemyPosition anchor = catalog->types[enemy->type].anchor;
    /* Jeice's horizontal offset is $fc (-4), not 252 pixels. */
    int left = enemy->position.x - (int8_t)anchor.x;
    int top = enemy->position.y - anchor.y + 2 + 1;
    for(unsigned j = 0; j < sprite.count; j++) {
      EnemyPiece piece = sprite.pieces[j];
      if(!blit_piece(image, left + piece.x, top + piece.y,
                     &art[i], piece.tile)) return false;
    }
  }
  return true;
}
