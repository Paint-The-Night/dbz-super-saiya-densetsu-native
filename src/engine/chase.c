#include "growth.h"
#include "graphics.h"
#include "battle_screen.h"
#include "chase.h"
#include "chase_art.inc"
#include <string.h>

enum { CONTROL_START = 384, RETREAT = 3400, FADE_START = 3528 };
enum { PLAYER, OPPONENT, CHARGING, SHOT };

void begin_chase(Chase *race) {
  *race = (Chase){.player={288,64}, .opponent={288,64}};
}

static void draw(ActorFrame *frame, const ChaseArt *art, unsigned pose, int x, int y,
                 unsigned palette) {
  if(!frame) return;
  for(unsigned i = 0; i < art->counts[pose] && frame->count < SPRITE_LIMIT; i++) {
    const SpritePart *part = &art->parts[pose][i];
    int px = x + part->dx, py = y + part->dy;
    if(px < -256 || px > 255 || py < 0 || py >= 240) continue;
    frame->sprites[frame->count++] = (Sprite){px,py,part->tile,
      part->attributes ^ (palette << 1),art->large[pose]};
  }
}

static void move_opponent(Chase *race, const ChaseArt *art, RandomStreams *rng,
                          ActorFrame *sprites, unsigned bob) {
  unsigned t = race->frame;
  WorldPoint *enemy = &race->opponent;
  if(t < 256) return;
  if(t < 448) {
    if(enemy->x > 216) enemy->x--;
  } else if(t >= RETREAT) {
    if(enemy->x < 288) enemy->x++;
  } else {
    if(!race->pattern) {
      unsigned band = ((t/256 - 1)*2) & ~3u;
      race->pattern = art->patterns[band + next_random(&rng->first)%4];
      if(race->pattern) {
        race->age = 0;
        race->shotX = 174;
        if(race->player.y >= enemy->y) race->pattern |= 128;
      }
    }
    if(t%4 == 0) {
      if(enemy->y < race->player.y) enemy->y++;
      else if(enemy->y > race->player.y) enemy->y--;
    }
  }
  unsigned pose = race->age && race->age < 32 ? CHARGING : OPPONENT;
  draw(sprites, art, pose, enemy->x, enemy->y + (int)(bob/2) - 1, 0);
}

static unsigned separation(uint8_t a, uint8_t b) {
  uint8_t delta = a-b;
  return delta < 128 ? delta : 256u-delta;
}

static void update_shot(Chase *race, const ChaseArt *art, ActorFrame *sprites) {
  if(!race->pattern) return;
  unsigned age = ++race->age;
  if(age < 32) {
    race->shotY = race->opponent.y - 8;
  } else {
    if(age == 32) race->sounds[0] = 21;
    int dy = 0;
    switch(race->pattern & 7) {
      case 1: break;
      case 2: dy = age < 40 ? 3 : age < 48 ? 1 : 0; /* fall through */
      default:
        dy -= (age >= 52) + (age >= 56);
        break;
    }
    race->shotY += race->pattern & 128 ? -dy : dy;
    race->shotX -= 3;
    if(race->shotX >= 240) {
      race->pattern = 0;
      return;
    }
  }
  if(separation(race->player.x-16, race->shotX) < 16 &&
     separation(race->player.y, race->shotY) < 10) {
    race->sounds[1] = 8;
    race->hits++;
    race->pattern = 0;
  } else if(race->shotY >= 240) {
    race->pattern = 0;
  } else {
    draw(sprites, art, SHOT + (age < 32 ? age/16 : 2), race->shotX, race->shotY, 5);
  }
}

static void move_player(Chase *race, const ChaseArt *art, unsigned held,
                        ActorFrame *sprites, unsigned bob) {
  if(race->frame < 64) return;
  WorldPoint *p = &race->player;
  if(race->frame < CONTROL_START) {
    if(p->x > 64) p->x--;
  } else {
    if((held & (1u << PAD_RIGHT)) && p->x < 96) p->x++;
    if((held & (1u << PAD_LEFT)) && p->x >= 32) p->x--;
    if((held & (1u << PAD_DOWN)) && p->y < 152) p->y++;
    if((held & (1u << PAD_UP)) && p->y >= 24) p->y--;
  }
  draw(sprites, art, PLAYER, p->x, p->y + (int)bob - 2, 1);
}

static void set_tile(uint16_t *cell, unsigned tile) {
  *cell = (*cell & 0xff00) | tile;
}

static void update_panel(Chase *race, const ChaseArt *art) {
  unsigned t = race->frame;
  if(t < CONTROL_START) return;
  if(t == CONTROL_START) {
    for(unsigned y = 0; y < 6; y++)
      memcpy(&race->panel.tiles[22+y][9], art->panel[y], sizeof art->panel[y]);
    return;
  } else if(t < RETREAT) {
    unsigned remaining = 10 - (t-CONTROL_START)/300;
    unsigned column = 10 + remaining;
    if(remaining) set_tile(&race->panel.tiles[23][column], 151 + (t/8)%2);
    if(remaining < 10) set_tile(&race->panel.tiles[23][column+1], 152);
  }
  set_tile(&race->panel.tiles[25][18], 128 + race->hits/10);
  set_tile(&race->panel.tiles[25][19], 128 + race->hits%10);
}

bool tick_chase(Chase *race, const ChaseArt *art, RandomStreams *rng, unsigned held,
                ActorFrame *sprites) {
  if(!race || !art || !rng || race->frame >= CHASE_FRAMES) return false;
  unsigned t = ++race->frame;
  race->sounds[0] = race->sounds[1] = 0;
  race->nearScroll -= 3;
  race->farScroll -= 2;
  /* The fade uses a separate animation phase beginning at zero. */
  if(t >= FADE_START) t -= FADE_START;
  unsigned bob = art->bob[t%128];
  move_opponent(race, art, rng, sprites, bob);
  update_shot(race, art, sprites);
  move_player(race, art, held, sprites, bob);
  update_panel(race, art);
  if(race->frame < 16) race->brightness++;
  if(race->frame >= FADE_START && race->brightness) race->brightness--;
  return true;
}

/* The original reuses the damage as a byte offset from the first path
 * field. Resolve reads of known fields without relying on Hero layout. */
static bool party_exemption(const Hero *heroes, unsigned damage) {
  unsigned index = 28 + damage;
  if(index/32 >= ALLY_SLOTS) return false;
  const Hero *hero = &heroes[index/32];
  unsigned field = index%32;
  switch(field) {
    case 1: return hero->type == 12;
    case 2: return hero->level == 12;
    case 3: case 4: return (uint8_t)(hero->hp >> (8*(field-3))) == 12;
    case 5: case 6: return (uint8_t)(hero->ki >> (8*(field-5))) == 12;
    case 7: case 8: case 9: return (uint8_t)(hero->power >> (8*(field-7))) == 12;
    case 10: case 11: return (uint8_t)(hero->maxHp >> (8*(field-10))) == 12;
    case 12: case 13: return (uint8_t)(hero->maxKi >> (8*(field-12))) == 12;
    case 14: return hero->rating == 12;
    case 15: case 16: case 17: return (uint8_t)(hero->experience >> (8*(field-15))) == 12;
    case 28: return hero->path == PATH_GUEST;
    default: return false;
  }
}

bool finish_chase(const Chase *race, DialogueState *view, uint8_t flags[32],
                  ChaseExemption exempt, void *context) {
  if(!race || race->frame != CHASE_FRAMES || !view || !flags ||
     (race->hits && !view->heroes)) return false;
  if(!race->hits) {
    flags[2] |= 8;
  } else {
    for(unsigned i = 0; i < ALLY_SLOTS; i++) {
      Hero *hero = &view->heroes[i];
      if(!hero_available(hero)) continue;
      uint8_t perHit = hero->hp/10;
      unsigned damage = (perHit ? perHit : 1u) * race->hits;
      if(exempt ? exempt(view->heroes, damage, context) : party_exemption(view->heroes, damage))
        continue;
      hero->hp = hero->hp >= damage+6 ? hero->hp-damage : 6;
    }
  }
  flags[19] |= 2;
  view->travelMode = 0;
  view->camera = (WorldPoint){2560,2560};
  view->arrival = (WorldPoint){2688,2680};
  return true;
}

#define RGB(r,g,b) ((r) | ((g)<<5) | ((b)<<10))
#include "chase_tiles.inc"
#include "village_tiles.inc"
#undef RGB

bool load_chase_tiles(ChaseTiles *tiles) {
  return load_strips(tiles->shore, 256, 4, shore, 32) &&
         load_strips(tiles->sky, 243, 4, clouds, 31) &&
         load_strips(tiles->flyers, 31, 16, flyers, 4) &&
         load_strips(tiles->blasts, 92, 16, blasts, 12);
}

static unsigned landscape_ink(const uint8_t tiles[][8][8], unsigned cell, unsigned x, unsigned y) {
  x = (x&7) ^ (cell&0x4000 ? 7 : 0);
  y = (y&7) ^ (cell&0x8000 ? 7 : 0);
  unsigned ink = tiles[cell&1023][y][x];
  return ink ? 4*((cell>>10)&7)+ink : 0;
}

unsigned chase_color(const ChaseTiles *tiles, const Chase *race, unsigned x, unsigned y) {
  unsigned u = (x+race->nearScroll)%512, v = (y+256-88)%256;
  if(v < 21*8) {
    unsigned cell = (u < 256 ? shoreLeft : shoreRight)[v/8][u/8%32];
    unsigned ink = landscape_ink(tiles->shore, cell, u, v);
    if(ink) return shoreColors[ink];
  }
  u = (x+race->farScroll)%512;
  v = (y+280)%512;
  const uint16_t (*page)[32] = v < 256 ? upperSky : u < 256 ? skyLeft : skyRight;
  unsigned cell = page[v/8%32][u/8%32];
  return skyColors[landscape_ink(tiles->sky, cell, u, v)];
}

bool load_village_tiles(VillageTiles *tiles) {
  return load_strips(tiles->guards, 201, 16, guards, 26) &&
         load_strips(tiles->pod, 109, 16, pod, 14);
}

bool draw_village_scene(uint8_t screen[][256][3]) {
  VillageTiles tiles;
  uint8_t sky[SKY_TILES][8][8];
  if(!load_village_tiles(&tiles) || !load_sky_tiles(sky)) return false;
  for(unsigned y = 16; y < 144; y++) {
    for(unsigned x = 48; x < 208; x++) {
      unsigned cell = villageSky[y/8][x/8];
      unsigned col = (x&7) ^ ((cell&0x4000) ? 7 : 0);
      unsigned ink = sky[cell&1023][y%8][col];
      unsigned color = villageColors[16*((cell>>10)&3)+ink];
      if(y < 140) {
        cell = attendants[(y-4)/8][x/8];
        if(cell) {
          ink = tiles.guards[cell&1023][(y-4)%8][x%8];
          if(ink) color = villageColors[16*((cell>>10)&3)+ink];
        }
      }
      color_pixel(screen[y][x], color);
    }
  }
  for(unsigned i = 0; i < sizeof frieza / sizeof frieza[0]; i++) {
    const SpritePart *part = &frieza[i];
    for(unsigned y = 0; y < 8; y++)
      for(unsigned x = 0; x < 8; x++) {
        unsigned ink = tiles.pod[part->tile][y][x];
        if(ink && 62+part->dy+y < 144)
          color_pixel(screen[62+part->dy+y][128+part->dx+x], podColors[ink]);
      }
  }
  return true;
}
