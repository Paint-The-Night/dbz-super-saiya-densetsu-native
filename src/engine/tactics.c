#include "roster.h"
#include "tactics.h"

bool boosted_power(const PowerBoostTable *table, unsigned level, unsigned rank,
                   uint32_t base, uint32_t *result) {
  unsigned row = level > 11 ? level - 11 : 0;
  if(!table || row >= BOOST_LEVELS || !rank || rank > ATTACK_RANKS) return false;
  unsigned factor = table->factors[row][rank-1];
  *result = (base + base * factor / 2) & 0xffffff;
  return true;
}

/* A matching school or a group effect can change the whole attack
 * description. Suit six uses the powered-up line even on its own. */
unsigned basic_attack_line(unsigned condition, bool solo, unsigned pending) {
  if(!condition) return pending;
  if(solo) return condition == GROUP_EFFECT ? pending : KI_RISE;
  if(condition == SCHOOL_MATCH || condition == GROUP_EFFECT) return ALL_TARGETS;
  return condition < GROUP_EFFECT ? KI_RISE : POWER_GROUP;
}

const uint8_t technique_lines[TECHNIQUE_LINES] = {
  KEEP_LINE,6,8,9,10,13,19,20,21,22,17,61,39,40,42,43,
  44,18,23,24,26,27,28,29,30,31,32,34,35,36,37,78,
  45,46,47,49,50,79,51,52,53,54,81,55,56,82,57,152,
  65,86,235,14,15,16,SUPER_BOMB,25,0,0,0,0,67,0,0,60,61
};

unsigned attack_message(AttackContext a, const TacticalMemory *memory, unsigned pending) {
  if(a.goku && memory->charging && !memory->releaseCharge) return GATHER;
  if(a.move && a.move < TECHNIQUE_LINES) {
    if(a.move == 0x35 && memory->charging && memory->chargeCount == 5) return SUPER_BOMB;
    return technique_lines[a.move];
  }
  unsigned condition = 0;
  if(a.suit == 7 || a.suit == a.school)
    condition = a.suit == 6 ? SIX_MATCH : SCHOOL_MATCH;
  if(a.status & 0x10) condition += GROUP_EFFECT;
  if(a.status & 0x20) condition += a.status & 4 ? 1 : 2;
  return basic_attack_line(condition,!a.group && a.opponents < 2,pending);
}

static bool outpowered(const TacticalView *v) {
  for(unsigned i = 0; i < ENEMY_SLOTS; i++)
    if(v->enemyPower[i] > v->heroes[v->slot].power) return true;
  return false;
}

/* $03:8BBA indexes a five-entry enemy table even for the nine hero
 * slots. Preserve the four overlapping masks read past its end in Rev 1.
 * An overlap with any previously used bit blocks the whole attempt. */
static uint8_t special_mask(unsigned slot) {
  static const uint8_t masks[ALLY_SLOTS] = {
    0x80, 0x40, 0x20, 0x10, 0x08, 0xa9, 0x38, 0x4c, 0xe8
  };
  return masks[slot];
}

static bool first_check(uint8_t *used, uint8_t mask) {
  if(*used & mask) return false;
  *used |= mask;
  return true;
}

static bool low_resources(const TacticalHero *hero, unsigned ki, uint8_t *checked) {
  /* Each comparison is attempted once. The HP comparisons use the low
   * bytes even when a fighter has more than 255 HP. */
  if(first_check(checked, 128) && ki <= hero->maxKi / 8) return true;
  if(first_check(checked, 64) && ki <= hero->maxKi / 2) return true;
  if(first_check(checked, 32) && (uint8_t)hero->hp <= (uint8_t)hero->maxHp / 8) return true;
  return first_check(checked, 16) && (uint8_t)hero->hp <= (uint8_t)hero->maxHp / 2;
}

/* Rakuto inherits the last comparison even if the preceding fighter
 * declined its override. Return that value alongside the chosen move. */
static unsigned select_move(const TacticalView *v, TacticalMemory *m,
                            RandomStreams *rng, uint8_t *nextMask) {
  const TacticalHero *hero = &v->heroes[v->slot];
  bool odd = rng->first & 1;
  bool halfHp = v->enemyHp <= v->enemyMaxHp / 2;
  static const uint8_t choices[] = {0x39, 0x30, 0x23, 0x31, 0x32};
  switch(v->type) {
    case F_RADITZ: case F_CUI: case F_ZARBONCHANGED:
    case F_NAIL: case F_TSUMURI: case F_MAIMA: case F_FRIEZA99: case F_NAIL103:
      return 0x39;
    case F_KYUKONMAN: case F_GOHAN16: case F_VEGETA17:
    case F_GOHAN76: case F_GOHAN77: case F_VEGETA79: return 2;
    case F_COPYMAN: return 0x40;
    case F_SAIBAMAN: return (uint8_t)v->enemyHp < 20 ? 13 : KEEP_MOVE;
    case F_TENNENMAN: return (uint8_t)v->enemyHp < 50 ? 13 : KEEP_MOVE;
    case F_JINKOMAN: return odd ? 0x10 : 0x3b;
    case F_KRILLIN: case F_KRILLIN65: return v->enemyCount >= 4 ? 0x12 : KEEP_MOVE;
    case F_TIEN: case F_TIEN68: case F_TIEN71:
      *nextMask = 10;
      return hero->hp <= hero->maxHp / 10 ? 0x14 : KEEP_MOVE;
    case F_CHIAOTZU: case F_CHIAOTZU70: case F_CHIAOTZU73:
      *nextMask = 10;
      return hero->hp > hero->maxHp / 10 ? 0x1b : KEEP_MOVE;
    case F_NAPPA: return odd ? 0x39 : 0x1c;
    case F_VEGETA:
      for(unsigned i = 0; i < v->heroCount; i++)
        if(v->heroes[i].active && v->heroes[i].marked) return 0x13;
      return v->ki < 50 ? 0x1e : KEEP_MOVE;
    case F_APPULE: case F_BANAN: case F_GURIN:
    case F_GOMAN: case F_AVOCADO: case F_KINGKAI: return 0x38;
    case F_LEMON: return 0x3b;
    case F_ORLEN: return 0x1c;
    case F_GUREPPU: return 0x1f;
    case F_PEACH: case F_MARIGAN: return 3;
    case F_STROCK: return 0x1a;
    case F_MANDARIN: return odd ? 0x3f : 0x1f;
    case F_ZERA: return odd ? 0x23 : 0x24;
    case F_PURIN: return odd ? 0x1a : 0x25;
    case F_AASU: return odd ? 2 : 0x1c;
    case F_SOFUTO: return 10;
    case F_JAN: return 0x2a;
    case F_PANIRA: case F_RAKUTO:
      if(v->type == F_PANIRA) *nextMask = special_mask(v->slot);
      return first_check(&m->specialUsed, *nextMask) && halfHp ? 0x2c : KEEP_MOVE;
    case F_GINYU: case F_GINYU98: return halfHp ? 0x2e : KEEP_MOVE;
    case F_MIRUGA: return halfHp ? 0x2f : KEEP_MOVE;
    case F_FRIEZA4:
      for(unsigned i = 0; i < ALLY_SLOTS; i++) {
        const TacticalHero *ally = &v->heroes[i];
        if(!ally->active) continue;
        if(ally->marked) return 0x32;
        if(!ally->path && ally->school == 6 && !(m->specialUsed & 128)) {
          m->specialUsed = 128;
          return 0x2c;
        }
      }
      do { next_random(&rng->first); } while((rng->first & 7) >= 5);
      return choices[rng->first & 7];
    case F_GOKU57: return outpowered(v) ? 0x33 : KEEP_MOVE;
    case F_GOKU58:
      if(!m->charging) return outpowered(v) ? 0x35 : KEEP_MOVE;
      return odd && m->chargeCount >= 5 ? 0x36 : 0x35;
    case F_GOKU60: case F_KRILLIN64:
      *nextMask = special_mask(v->slot);
      for(unsigned i = 0; i < ALLY_SLOTS; i++)
        if(v->heroes[i].marked) return 0x13;
      return v->ki < 60 && first_check(&m->recoveryUsed, *nextMask) ? 0x1d : KEEP_MOVE;
    case F_VEGETA74: case F_VEGETA75: case F_VEGETA80:
      return low_resources(hero, v->ki, &m->thresholdsChecked) ? 0x1d : KEEP_MOVE;
    case F_UNKNOWN82: case F_CARGO: case F_DENDE: case F_FRIEZA104:
      return choices[rng->first & 3];
    default: return KEEP_MOVE;
  }
}

MoveOverride choose_override(const TacticalView *v, TacticalMemory *m,
                             const uint8_t costs[KI_COST_COUNT], RandomStreams *rng) {
  MoveOverride result = {KEEP_MOVE, KEEP_MOVE, false, v->previousMask, 0};
  if(v->priorFamily) result.family = v->priorFamily;
  if(v->slot >= ALLY_SLOTS || v->heroCount > ALLY_SLOTS) return result;
  unsigned family = select_move(v, m, rng, &result.nextMask);
  if(family == KEEP_MOVE) return result;
  MoveVariant variant = attack_variant(family, v->attackRank);
  unsigned id = variant.id;
  if(family != id) result.family = family;
  result.nextMask = id;
  if(id == 0x33) {
    result.transform = true;
    m->surcharge = true;
  }
  if(v->type == F_GOKU58) {
    bool wasCharging = m->charging;
    bool enough = wasCharging ? (uint8_t)v->ki >= costs[id] + 10 : v->ki >= costs[id];
    m->charging = enough;
    if(!wasCharging || !enough) {
      m->releaseCharge = false;
      m->chargeCount = 0;
    } else if(!(rng->first & 1) || m->chargeCount >= 5) {
      m->releaseCharge = true;
    }
    if(!enough) return result;
  } else if(v->ki < costs[id]) {
    /* The tier selection already advanced the parameter and strength
     * lookup before the Ki check rejected the replacement. */
    result.rejectedOffset = variant.offset;
    return result;
  }
  result.id = id;
  result.family = v->priorFamily && family == id ? v->priorFamily : family;
  result.nextMask = result.family;
  return result;
}

ChargeEffect apply_charge(TacticalMemory *memory, unsigned moveId) {
  if(moveId == 0x35 && !memory->releaseCharge) {
    memory->chargeCount++;
    return BUILD_CHARGE;
  }
  if(moveId != 0x35 && moveId != 0x36) return NO_CHARGE;
  memory->charging = memory->releaseCharge = false;
  memory->chargeCount = 0;
  return RELEASE_CHARGE;
}

static bool resolve_tier(const MoveList *moves, unsigned index, unsigned attackRank,
                         bool charging, unsigned chargeCount, unsigned rejectedOffset,
                         ResolvedMove *result) {
  if(!moves || moves->count > MAX_MOVES || index >= moves->count) return false;
  unsigned family = moves->entries[index].id;
  if(family == 0xff) return false;
  MoveVariant variant = attack_variant(family, attackRank);
  if(family == 0x35 && charging && chargeCount >= 5) variant = (MoveVariant){0x36, 1};

  unsigned row = index + variant.offset;
  if(row >= moves->count) return false;
  row += rejectedOffset;
  if(row < moves->count) {
    const BattleMove *move = &moves->entries[row];
    *result = (ResolvedMove){variant.id, move->parameter, move->strength};
  } else {
    if(!moves->extras || row - moves->count >= 2) return false;
    MoveParameters extra = moves->extras->extraTiers[row - moves->count];
    if(!extra.available) return false;
    *result = (ResolvedMove){variant.id, extra.parameter, extra.strength};
  }
  return true;
}

bool resolve_move(const MoveList *moves, unsigned index, unsigned attackRank,
                  bool move35Active, unsigned move35Count, ResolvedMove *result) {
  return resolve_tier(moves, index, attackRank, move35Active, move35Count, 0, result);
}

bool finish_move(const MoveList *moves, unsigned index, MoveOverride decision,
                 const TacticalView *view, const TacticalMemory *memory,
                 ResolvedMove *move) {
  if(decision.id == KEEP_MOVE)
    return resolve_tier(moves, index, view->attackRank, memory->charging, memory->chargeCount,
                        decision.rejectedOffset, move);
  if(!moves || moves->count > MAX_MOVES) return false;
  for(unsigned i = 0; i < moves->count; i++) {
    const BattleMove *row = &moves->entries[i];
    if(row->id == decision.family) {
      *move = (ResolvedMove){decision.id, row->parameter, row->strength};
      return true;
    }
  }
  if(!moves->extras) return false;
  MoveParameters extra = moves->extras->families[decision.family];
  if(!extra.available) return false;
  *move = (ResolvedMove){decision.id, extra.parameter, extra.strength};
  return true;
}
