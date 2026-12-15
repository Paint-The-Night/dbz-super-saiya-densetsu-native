#include "flight_check.h"
#include "terrain_assets.h"
#include <string.h>

static uint16_t word(const uint8_t *p) { return p[0] + 256u * p[1]; }
static WorldPoint point(const uint8_t *p) { return (WorldPoint){word(p), word(p + 2)}; }

static PlayerMotion motion(const uint8_t *r) {
  return (PlayerMotion){
    .position = point(r + 0x1a2), .speed = point(r + 0xd55),
    .facing = r[0xd59], .flying = r[0x1bc] & 1, .stopped = r[0x1bc] & 32
  };
}

static const uint8_t stage[] = {0,1,2,4,5,6,6};

static void predict_animation(FlightCheck *c, const uint8_t *r, FlightAction action) {
  unsigned phase = 0;
  while(phase < COMPLETE && stage[phase] != r[0xd68]) phase++;
  if(phase == COMPLETE || r[0xd59] > FACE_RIGHT) { c->skipped++; return; }
  c->animation = (FlightAnimation){
    .phase = phase, .action = action, .delay = r[0x59], .sprite = point(r + 0xd5a),
    .targetY = phase >= SETTLE ? 0 : word(r + 0x5b), .pose = r[0x1e3]
  };
  c->player = motion(r);
  c->clock.pressure = r[0xd8a];
  animate_flight(&c->animation, &c->player, &c->clock, r[0x4f] & 1);
  c->animating = true;
}

static void check_animation(FlightCheck *c, const uint8_t *r) {
  FlightAnimation a = c->animation;
  bool finished = a.phase == COMPLETE;
  unsigned mode = finished ? (a.action == LAND ? 0x80 : 0xa1) : 0x82;
  /* Landing clears only the low byte of the temporary target. */
  unsigned target = a.action == LAND && a.phase >= SETTLE ? r[0x5b] : word(r + 0x5b);
  c->failed |= r[0x1bc] != mode || r[0xd68] != stage[a.phase] ||
    r[0x59] != a.delay || r[0x1e3] != a.pose || r[0xd8a] != c->clock.pressure ||
    target != a.targetY || word(r + 0xd5a) != a.sprite.x ||
    word(r + 0xd5c) != a.sprite.y;
  if(finished)
    c->failed |= r[0xd5e] || word(r + 0xd55) != c->player.speed.x ||
                 word(r + 0xd57) != c->player.speed.y;
  c->animating = false;
  c->animations++;
}

static void predict_controls(FlightCheck *c, const uint8_t *r) {
  const uint8_t direction[] = {4,8,2,1};
  if(r[0xd59] > FACE_RIGHT) { c->skipped++; return; }
  c->player = motion(r);
  c->clock.pressure = r[0xd8a];
  FlightInput input = {r[0x48] & 128, r[0x48] & 64, r[0x47] & 64};
  c->mode = r[0x1bc];
  c->course = r[0xd5e];
  if(input.stop) c->mode |= 32;
  else if(input.slow) {
    c->mode &= ~64;
    c->course = direction[c->player.facing];
  }
  if(input.boost && !(c->mode & 64)) {
    c->mode = (c->mode & ~16) | 64;
    c->course = direction[c->player.facing];
  }
  control_flight(&c->player, &c->clock, input);
  c->controlling = true;
}

void observe_flight(FlightCheck *c, unsigned site, const uint8_t *rom, const uint8_t *r,
                    bool mapped) {
  switch(site) {
    case 0x0189c7: case 0x018f81:
      if(mapped) predict_animation(c, r, site == 0x0189c7 ? TAKE_OFF : LAND);
      else c->skipped++;
      break;
    case 0x018a0d: case 0x018a33: case 0x018a54: case 0x018a72:
    case 0x018fd5: case 0x019006: case 0x01901f: case 0x01894a:
      if(c->animating) check_animation(c, r);
      break;
    case 0x0180a2:
      if(mapped) predict_controls(c, r);
      else c->skipped++;
      break;
    case 0x01811e:
      if(!c->controlling) return;
      c->failed |= c->mode != r[0x1bc] || c->course != r[0xd5e] ||
        c->player.stopped != ((r[0x1bc] & 32) != 0) || c->clock.pressure != r[0xd8a] ||
        c->player.speed.x != word(r + 0xd55) || c->player.speed.y != word(r + 0xd57);
      c->controlling = false;
      c->controls++;
      break;
    case 0x02d1f6:
      if(!mapped) { c->skipped++; return; }
      c->clock = (EncounterClock){r[0xd8a], r[0xaa]};
      c->player = motion(r);
      c->result = advance_encounter(&c->clock, &c->player, r[0x44] & 15, r[0x51],
                                    r[0xd8b] && !r[0x716] && !(r[0x24] & 128), r[0x1a1] & 128);
      c->counting = true;
      break;
    case 0x02d215: case 0x02d240: case 0x02d241:
      if(!c->counting) return;
      c->failed |= (c->result == ENCOUNTER_DUE) != (site == 0x02d241) ||
        c->clock.pressure != r[0xd8a] || c->clock.countdown != r[0xaa];
      c->counting = false;
      c->ticks++;
      c->due += c->result == ENCOUNTER_DUE;
      break;
    case 0x02d38b: {
      EncounterRegions regions;
      if(!mapped || !load_regions(&regions, rom, r[0x1a0])) { c->skipped++; return; }
      const EncounterRegion *region = find_region(regions.entries, regions.count, point(r + 0x33));
      c->zone = region ? region->zone : r[0xd8b];
      c->clock = (EncounterClock){r[0xd8a], r[0xaa]};
      c->reinforcements = r[0x1bf];
      if(region && !(r[0x28] & 128)) {
        PlayerMotion player = motion(r);
        uint8_t extra = r[0x1bf] & 128 ? (r[0x1bf] & 127) + 1 : 0;
        enter_region(&c->clock, region, &player, &extra);
        if(r[0x1bf] & 128) c->reinforcements = extra ? 127 + extra : 0;
      }
      c->locating = true;
      break;
    }
    case 0x02d407: case 0x02d424:
      if(!c->locating) return;
      c->failed |= c->zone != r[0xd8b] || c->clock.pressure != r[0xd8a] ||
        c->clock.countdown != r[0xaa] || c->reinforcements != r[0x1bf];
      c->locating = false;
      c->regions++;
      break;
    case 0x02d34a: {
      EncounterZone zone;
      if(!mapped || !load_encounter_zone(&zone, rom, r[0x1a0], r[0xd8b])) {
        c->skipped++;
        return;
      }
      c->group = encounter_group(&zone, r[0x51]);
      c->selecting = true;
      break;
    }
    case 0x02d37c:
      if(!c->selecting) return;
      c->failed |= c->group != r[0xea3];
      c->selecting = false;
      c->groups++;
      break;
    case 0x008ff1:
      if(!mapped) { c->skipped++; return; }
      c->player = motion(r);
      pause_flight(&c->player);
      c->pausing = true;
      break;
    case 0x008fff:
      if(!c->pausing) return;
      c->failed |= c->player.stopped != ((r[0x1bc] & 32) != 0);
      c->pausing = false;
      c->pauses++;
      break;
  }
}
