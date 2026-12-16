#include "tactics.h"

bool boosted_power(const PowerBoostTable *table, unsigned level, unsigned rank,
                   uint32_t base, uint32_t *result) {
  unsigned row = level > 11 ? level - 11 : 0;
  if(!table || row >= BOOST_LEVELS || !rank || rank > ATTACK_RANKS) return false;
  unsigned factor = table->factors[row][rank-1];
  *result = (base + base * factor / 2) & 0xffffff;
  return true;
}

static bool outpowered(const TacticalView *v) {
  for(unsigned i = 0; i < ENEMY_SLOTS; i++)
    if(v->enemyPower[i] > v->heroes[v->slot].power) return true;
  return false;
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

static unsigned select_move(const TacticalView *v, TacticalMemory *m, RandomStreams *rng) {
  const TacticalHero *hero = &v->heroes[v->slot];
  bool odd = rng->first & 1;
  bool halfHp = v->enemyHp <= v->enemyMaxHp / 2;
  static const uint8_t choices[] = {0x39, 0x30, 0x23, 0x31, 0x32};
  switch(v->type) {
    case 2: case 24: case 31: case 34: case 35: case 36: case 99: case 103:
      return 0x39;
    case 4: case 16: case 17: case 76: case 77: case 79: return 2;
    case 5: return 0x40;
    case 6: return (uint8_t)v->enemyHp < 20 ? 13 : KEEP_MOVE;
    case 7: return (uint8_t)v->enemyHp < 50 ? 13 : KEEP_MOVE;
    case 8: return odd ? 0x10 : 0x3b;
    case 10: case 65: return v->enemyCount >= 4 ? 0x12 : KEEP_MOVE;
    case 11: case 68: case 71: return hero->hp <= hero->maxHp / 10 ? 0x14 : KEEP_MOVE;
    case 13: case 70: case 73: return hero->hp > hero->maxHp / 10 ? 0x1b : KEEP_MOVE;
    case 14: return odd ? 0x39 : 0x1c;
    case 15:
      for(unsigned i = 0; i < v->heroCount; i++)
        if(v->heroes[i].active && v->heroes[i].marked) return 0x13;
      return v->ki < 50 ? 0x1e : KEEP_MOVE;
    case 18: case 21: case 25: case 28: case 32: case 52: return 0x38;
    case 19: return 0x3b;
    case 20: return 0x1c;
    case 22: return 0x1f;
    case 23: case 44: return 3;
    case 26: return 0x1a;
    case 33: return odd ? 0x3f : 0x1f;
    case 38: return odd ? 0x23 : 0x24;
    case 39: return odd ? 0x1a : 0x25;
    case 41: return odd ? 2 : 0x1c;
    case 42: return 10;
    case 45: return 0x2a;
    case 47: case 51: {
      unsigned mask = v->type == 51 ? v->previousMask : 128u >> v->slot;
      return first_check(&m->specialUsed, mask) && halfHp ? 0x2c : KEEP_MOVE;
    }
    case 49: case 98: return halfHp ? 0x2e : KEEP_MOVE;
    case 50: return halfHp ? 0x2f : KEEP_MOVE;
    case 56:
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
    case 57: return outpowered(v) ? 0x33 : KEEP_MOVE;
    case 58:
      if(!m->charging) return outpowered(v) ? 0x35 : KEEP_MOVE;
      return odd && m->chargeCount >= 5 ? 0x36 : 0x35;
    case 60: case 64:
      for(unsigned i = 0; i < ALLY_SLOTS; i++)
        if(v->heroes[i].marked) return 0x13;
      return v->ki < 60 && first_check(&m->recoveryUsed, 128u >> v->slot) ? 0x1d : KEEP_MOVE;
    case 74: case 75: case 80:
      return low_resources(hero, v->ki, &m->thresholdsChecked) ? 0x1d : KEEP_MOVE;
    case 82: case 84: case 97: case 104:
      return choices[rng->first & 3];
    default: return KEEP_MOVE;
  }
}

MoveOverride choose_override(const TacticalView *v, TacticalMemory *m,
                             const uint8_t costs[KI_COST_COUNT], RandomStreams *rng) {
  MoveOverride result = {KEEP_MOVE, KEEP_MOVE, false, v->previousMask, 0};
  if(v->priorFamily) result.family = v->priorFamily;
  if(v->slot >= ALLY_SLOTS || v->heroCount > ALLY_SLOTS) return result;
  unsigned family = select_move(v, m, rng);
  if(v->type == 47) result.nextMask = 128u >> v->slot;
  if(family == KEEP_MOVE) return result;
  MoveVariant variant = attack_variant(family, v->attackRank);
  unsigned id = variant.id;
  if(family != id) result.family = family;
  result.nextMask = id;
  if(id == 0x33) {
    result.transform = true;
    m->surcharge = true;
  }
  if(v->type == 58) {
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
