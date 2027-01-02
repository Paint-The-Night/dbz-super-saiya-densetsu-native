#include "engine/landing.h"
#include "engine/battle_screen.h"
#include "engine/profiles.h"
#include "engine/sprites.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool render(BattleImage *image, unsigned group, EnemyAppearance appearance, int scene) {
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
  if(scene >= 0) {
    if(!load_battle_scene(image,(BattleScene)scene,0)) return false;
    if(scene != EARTH_SKY && scene != NAMEK_SKY) draw_formation_shadows(image,&lineup);
  }
  return draw_enemy_party(image, &lineup, &catalog, art);
}

static bool show_opening_hand(BattleImage *image) {
  TextFont font;
  if(!load_text_font(&font)) return false;
  PlayerHand hand = {0};
  PlayerDeck deck = standard_player_deck();
  RandomStreams opening = {0};
  refill_hand(&hand, &deck, &opening, 0);
  for(unsigned y = SKY_ROWS*8; y < BATTLE_HEIGHT; y++)
    for(unsigned x = 0; x < BATTLE_WIDTH; x++) image->color[y][x] = 0x2083;
  for(unsigned i = 0; i < hand.count; i++)
    if(!draw_battle_card(image, &font, hand.cards[i], 16+48*i, SKY_ROWS*8, 0x2083)) return false;
  return true;
}

/* Apply the specified uploads in order and draw only the last pose.
 * Never guess which tiles might be left behind by an earlier scene. */
static bool show_action(BattleImage *image, unsigned fighter, const char *sequence) {
  FighterSprite sprite = fighter_sprites[fighter];
  if(!sprite.colors) return false;
  PoseBank bank = {0};
  unsigned slot;
  for(;;) {
    char *end;
    if(*sequence < '0' || *sequence > '9') return false;
    unsigned long value = strtoul(sequence,&end,10);
    if(value >= SHEET_SLOTS || !upload_pose(&bank,sprite.sheet,value)) return false;
    slot = value;
    if(!*end) break;
    if(*end != ',') return false;
    sequence = end+1;
  }
  const PoseLayout *layout = fighter_pose_layout(sprite.sheet,slot);
  if(!pose_fits(layout,bank.loaded)) return false;
  for(unsigned i = 0; i < layout->count; i++) {
    PosePiece piece = pose_piece(layout,i);
    int left = BATTLE_WIDTH/2+layout->tiles[i].x;
    int top = BATTLE_HEIGHT/2+layout->tiles[i].y;
    if(left < 0 || left+8 > BATTLE_WIDTH || top < 0 || top+8 > BATTLE_HEIGHT) return false;
    for(unsigned y = 0; y < 8; y++)
      for(unsigned x = 0; x < 8; x++) {
        unsigned ink = bank.tiles[piece.tile][piece.flips & POSE_FLIP_Y ? 7-y : y][piece.flips & POSE_FLIP_X ? 7-x : x];
        if(ink) image->color[top+y][left+x] = fighter_colors[sprite.colors][ink];
      }
  }
  return true;
}

static bool export_landscape(unsigned id, const char *path, bool flying) {
  static ChaseTiles coast;
  static LandingTiles tiles;
  static uint8_t halves[2][168][256][3];
  if(!load_chase_tiles(&coast) || !load_landing_tiles(&tiles)) return false;
  BattleCamera camera = battle_camera(id,flying);
  for(unsigned side = 0; side < 2; side++) {
    camera.groundX = camera.skyX = 256*side;
    if(!draw_battle_view(halves[side],&coast,&tiles,id,camera)) return false;
  }
  FILE *out = fopen(path,"wbx");
  if(!out) return false;
  bool ok = fprintf(out,"P6\n512 168\n255\n") > 0;
  for(unsigned y = 0; ok && y < 168; y++)
    for(unsigned side = 0; ok && side < 2; side++)
      ok = fwrite(halves[side][y],sizeof halves[side][y],1,out) == 1;
  return fclose(out) == 0 && ok;
}

int main(int argc, char **argv) {
  char *end = NULL;
  if(argc > 1 && !strcmp(argv[1],"--landscape")) {
    bool flying = argc == 5 && !strcmp(argv[4],"--flying");
    unsigned long id = argc == 4 || flying ? strtoul(argv[2],&end,10) : BATTLE_LANDSCAPES;
    if(id >= BATTLE_LANDSCAPES || end == argv[2] || *end) {
      fprintf(stderr,"Usage: dbz-formation --landscape 0-%d output.ppm [--flying]\n",BATTLE_LANDSCAPES-1);
      return 1;
    }
    if(export_landscape(id,argv[3],flying)) return 0;
    fprintf(stderr,"Cannot export landscape %lu to new file %s\n",id,argv[3]);
    return 1;
  }
  EnemyAppearance appearance = ORIGINAL_POSE;
  bool battle = false;
  int scene = -1;
  static const char *const scenes[BATTLE_SCENES] = {
    "earth","kai","earth-sky","cave","namek","namek-sky","gravity"
  };
  const char *action = NULL;
  while(argc > 1 && !strncmp(argv[argc-1], "--", 2)) {
    const char *arg = argv[--argc];
    if(!battle && !strcmp(arg, "--battle")) battle = true;
    else if(scene < 0 && !strcmp(arg,"--ground")) scene = EARTH_GROUND;
    else if(scene < 0 && !strncmp(arg,"--scene=",8)) {
      for(int i = 0; i < BATTLE_SCENES; i++) if(!strcmp(arg+8,scenes[i])) scene = i;
      if(scene < 0) {
        fprintf(stderr,"Unknown battle scene %s\n",arg+8);
        return 1;
      }
    }
    else if(!action && !strncmp(arg,"--action=",9)) action = arg+9;
    else if(appearance == ORIGINAL_POSE && !strcmp(arg, "--pose=0")) appearance = SUBSTITUTE_ZERO;
    else if(appearance == ORIGINAL_POSE && !strcmp(arg, "--pose=1")) appearance = SUBSTITUTE_ONE;
    else {
      fprintf(stderr, "Invalid or duplicate option %s\n", arg);
      return 1;
    }
  }
  /* Accept the previous command line with a leading ROM path. */
  int arg = argc == 4 ? 2 : 1;
  unsigned long group = argc == arg+2 ? strtoul(argv[arg], &end, 10) : REV1_GROUPS;
  bool single = action != NULL;
  if((single && (scene >= 0 || appearance != ORIGINAL_POSE)) || group >= (single ? REV1_ENEMIES : REV1_GROUPS) ||
     end == argv[arg] || *end) {
    fprintf(stderr, "Usage: dbz-formation group-number output.ppm [--battle] [--ground|--scene=name] [--pose=0|--pose=1]\n"
                    "       dbz-formation fighter-number output.ppm --action=slot[,slot...] [--battle]\n");
    return 1;
  }
  static BattleImage image;
  for(unsigned y = 0; y < BATTLE_HEIGHT; y++)
    for(unsigned x = 0; x < BATTLE_WIDTH; x++) image.color[y][x] = 0x20c4;
  bool ok = (!battle || scene >= 0 || load_battle_sky(&image)) &&
            (single ? show_action(&image,group,action) : render(&image,group,appearance,scene)) &&
            (!battle || show_opening_hand(&image));
  if(!ok) {
    if(single) fprintf(stderr,"Cannot draw fighter %lu with uploads %s\n",group,action);
    else fprintf(stderr, "Cannot draw group %lu with this pose\n", group);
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
