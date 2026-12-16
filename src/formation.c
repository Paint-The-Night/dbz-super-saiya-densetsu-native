#include "battle_assets.h"
#include "rom.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool render(BattleImage *image, const uint8_t *rom, unsigned group, EnemyAppearance appearance) {
  BattleAssets assets;
  EnemyParty party = {0}, lineup;
  EnemyArt art[ENEMY_SLOTS] = {0};
  if(!load_battle_assets(&assets, rom)) return false;
  arrange_enemies(&party, &assets.groups[group]);
  if(!party.count || !make_enemy_lineup(&lineup, &party, &assets.catalog, appearance)) return false;
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
    const Enemy *enemy = &lineup.slots[i];
    if(enemy->present && !load_enemy_art(&art[i], rom, enemy->type)) return false;
  }
  return draw_enemy_party(image, &lineup, &assets.catalog, art);
}

int main(int argc, char **argv) {
  char *end = NULL;
  EnemyAppearance appearance = ORIGINAL_POSE;
  if(argc == 5 && !strcmp(argv[4], "--pose=0")) appearance = SUBSTITUTE_ZERO;
  if(argc == 5 && !strcmp(argv[4], "--pose=1")) appearance = SUBSTITUTE_ONE;
  bool valid = argc == 4 || appearance != ORIGINAL_POSE;
  unsigned long group = valid ? strtoul(argv[2], &end, 10) : REV1_GROUPS;
  if(!valid || group >= REV1_GROUPS || end == argv[2] || *end) {
    fprintf(stderr, "Usage: dbz-formation rev1.sfc group-number output.ppm [--pose=0|--pose=1]\n");
    return 1;
  }
  size_t size;
  uint8_t *rom = dbz_read_rom(argv[1], &size);
  static BattleImage image;
  for(unsigned y = 0; y < BATTLE_HEIGHT; y++)
    for(unsigned x = 0; x < BATTLE_WIDTH; x++) image.color[y][x] = 0x20c4;
  bool ok = rom && render(&image, rom, group, appearance);
  free(rom);
  if(!ok) {
    fprintf(stderr, "Cannot draw group %lu from this image\n", group);
    return 1;
  }
  FILE *out = fopen(argv[3], "wbx");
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
  if(!ok) fprintf(stderr, "Cannot write new file %s\n", argv[3]);
  return ok ? 0 : 1;
}
