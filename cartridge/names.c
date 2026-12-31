#include "art.h"
#include "engine/names.h"
#include "engine/battle_screen.h"
#include <string.h>

static void pointer(uint8_t *out, unsigned address) {
  out[0] = address;
  out[1] = address >> 8;
}

static bool write_name(uint8_t *out, size_t *pos, size_t limit, const char *name) {
  NameBuffer buffer;
  TextSpan span;
  if(!encode_name(&span, buffer.glyphs, sizeof buffer.glyphs, name) ||
     *pos+1+span.size > limit) return false;
  out[(*pos)++] = span.size;
  memcpy(out+*pos, span.data, span.size);
  *pos += span.size;
  return true;
}

/* $02:AB66. The first thirteen pointers double as growth path names.
 * Three entries share the credit label. The ten zero tiles clear an
 * existing label without drawing spaces over the background. */
enum { MENU_BASE = 0xab66, MENU_BYTES = 0xace8-MENU_BASE, MENU_STRINGS = 44 };

static bool pack_menu_names(uint8_t menu[MENU_BYTES], unsigned addresses[FIGHTER_NAMES]) {
  const char *const text[MENU_STRINGS] = {
    [13] = label_names[0],
    [16] = "      ", "       ", status_labels[0], status_labels[1], "しょうひＫＩ",
    [22] = "クレジット    Ｐ", "ＨＰ   ＫＩ", "ＬＶ", "ＨＰ", "つかいます",
    "ＫＩがたりません", "ＢＰ", "ＫＩ", menu_questions[0], menu_questions[1],
    "すてて いいですか？", "つかえません", "もう ", "には",
    "カイオウけんを つづけますか？", "げんきだまを うちますか？", "げんき", "すてみ",
    load_question, "しゅぎょうを やめますか？", "しゅぎょうのこりかいすう", damaged_save
  };
  size_t pos = 2*MENU_STRINGS;
  for(unsigned i = 0; i < MENU_STRINGS; i++) {
    if(i == 14 || i == 15) {
      memcpy(menu+2*i,menu+2*13,2);
      continue;
    }
    pointer(menu+2*i,MENU_BASE+pos);
    if(i < GROWTH_PATHS) addresses[i] = MENU_BASE+pos;
    if(i == 21) {
      if(pos+11 > MENU_BYTES) return false;
      menu[pos++] = 10;
      memset(menu+pos,0,10);
      pos += 10;
    } else if(!write_name(menu,&pos,MENU_BYTES,i < GROWTH_PATHS ? fighter_names[i] : text[i])) {
      return false;
    }
  }
  return pos == MENU_BYTES && addresses[0] == 0xabbe && addresses[1] == 0xabc2;
}

bool pack_actor_names(Section out[NAME_SECTIONS]) {
  static uint8_t menu[MENU_BYTES], fighters[0xaea6-0xace8];
  static uint8_t moves[0xb0d9-0xaea6], labels[0xb214-0xb204];
  unsigned addresses[FIGHTER_NAMES];
  /* Goku and Gohan share their party records with support cards. */
  if(strcmp(fighter_names[0], card_names[CARD_GOKU]) ||
     strcmp(fighter_names[1], card_names[CARD_GOHAN])) return false;
  if(!pack_menu_names(menu,addresses)) return false;
  size_t pos = 2*REV1_ENEMIES;
  for(unsigned i = GROWTH_PATHS; i < FIGHTER_NAMES; i++) {
    addresses[i] = 0xace8+pos;
    if(!write_name(fighters, &pos, sizeof fighters, fighter_names[i])) return false;
  }
  if(pos != sizeof fighters) return false;
  for(unsigned i = 0; i < REV1_ENEMIES; i++) {
    if(fighter_name_index[i] >= FIGHTER_NAMES) return false;
    pointer(fighters+2*i, addresses[fighter_name_index[i]]);
  }
  unsigned technique[TECHNIQUE_NAMES];
  pos = 2*NAMED_TECHNIQUES;
  for(unsigned i = 0; i < TECHNIQUE_NAMES; i++) {
    technique[i] = 0xaea6+pos;
    if(!write_name(moves, &pos, sizeof moves, technique_names[i])) return false;
  }
  if(pos != sizeof moves) return false;
  for(unsigned i = 0; i < NAMED_TECHNIQUES; i++) {
    if(technique_name_index[i] >= TECHNIQUE_NAMES) return false;
    pointer(moves+2*i, technique[technique_name_index[i]]);
  }
  pointer(labels, 0xabfc);
  pos = 2*LABEL_NAMES;
  for(unsigned i = 1; i < LABEL_NAMES; i++) {
    pointer(labels+2*i, 0xb204+pos);
    if(!write_name(labels, &pos, sizeof labels, label_names[i])) return false;
  }
  if(pos != sizeof labels) return false;
  out[0] = (Section){0x8000+MENU_BASE, sizeof menu, menu};
  out[1] = (Section){0x12ce8, sizeof fighters, fighters};
  out[2] = (Section){0x12ea6, sizeof moves, moves};
  out[3] = (Section){0x13204, sizeof labels, labels};
  return true;
}
