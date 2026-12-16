#include "engine/profiles.h"
#include "engine/sprites.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool render(BattleImage *image, unsigned group, EnemyAppearance appearance) {
  EnemyType types[REV1_ENEMIES];
  EnemyCatalog catalog = {.types=types, .typeCount=REV1_ENEMIES};
  EnemyParty party = {0}, lineup;
  EnemyArt art[ENEMY_SLOTS] = {0};
  for(unsigned i = 0; i < REV1_ENEMIES; i++)
    if(!standard_fighter(&types[i], i)) return false;
  arrange_enemies(&party, &standard_groups[group]);
  if(!party.count || !make_enemy_lineup(&lineup, &party, &catalog, appearance)) return false;
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
    const Enemy *enemy = &lineup.slots[i];
    if(enemy->present && !load_enemy_art(&art[i], enemy->type)) return false;
  }
  return draw_enemy_party(image, &lineup, &catalog, art);
}

int main(int argc, char **argv) {
  char *end = NULL;
  EnemyAppearance appearance = ORIGINAL_POSE;
  if(argc > 1 && !strcmp(argv[argc-1], "--pose=0")) {
    appearance = SUBSTITUTE_ZERO;
    argc--;
  } else if(argc > 1 && !strcmp(argv[argc-1], "--pose=1")) {
    appearance = SUBSTITUTE_ONE;
    argc--;
  }
  /* Accept the previous command line with a leading ROM path. */
  int arg = argc == 4 ? 2 : 1;
  unsigned long group = argc == arg+2 ? strtoul(argv[arg], &end, 10) : REV1_GROUPS;
  if(group >= REV1_GROUPS || end == argv[arg] || *end) {
    fprintf(stderr, "Usage: dbz-formation group-number output.ppm [--pose=0|--pose=1]\n");
    return 1;
  }
  static BattleImage image;
  for(unsigned y = 0; y < BATTLE_HEIGHT; y++)
    for(unsigned x = 0; x < BATTLE_WIDTH; x++) image.color[y][x] = 0x20c4;
  bool ok = render(&image, group, appearance);
  if(!ok) {
    fprintf(stderr, "Cannot draw group %lu with this pose\n", group);
    return 1;
  }
  FILE *out = fopen(argv[arg+1], "wbx");
  ok = out && fprintf(out, "P6\n%u %u\n255\n", BATTLE_WIDTH, BATTLE_HEIGHT) > 0;
  for(unsigned y = 0; ok && y < BATTLE_HEIGHT; y++) {
    for(unsigned x = 0; ok && x < BATTLE_WIDTH; x++) {
      unsigned color = image.color[y][x];
      for(unsigned c = 0; c < 3; c++, color >>= 5) {
        unsigned intensity = color & 31;
        if(fputc((intensity << 3) | (intensity >> 2), out) == EOF) ok = false;
      }
    }
  }
  if(out && fclose(out)) ok = false;
  if(!ok) fprintf(stderr, "Cannot write new file %s\n", argv[arg+1]);
  return ok ? 0 : 1;
}
