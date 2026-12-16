#include "art.h"
#include "engine/names.h"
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

bool pack_actor_names(Section out[NAME_SECTIONS]) {
  static uint8_t party[0xabfc-0xabc6+6], fighters[0xaea6-0xace8];
  static uint8_t moves[0xb0d9-0xaea6], labels[0xb214-0xb204];
  unsigned addresses[FIGHTER_NAMES];
  /* Goku and Gohan share their party records with support cards. */
  if(strcmp(fighter_names[0], card_names[CARD_GOKU]) ||
     strcmp(fighter_names[1], card_names[CARD_GOHAN])) return false;
  addresses[0] = 0xabbe;
  addresses[1] = 0xabc2;
  size_t pos = 0;
  for(unsigned i = 2; i < 13; i++) {
    addresses[i] = 0xabc6+pos;
    if(!write_name(party, &pos, sizeof party, fighter_names[i])) return false;
  }
  if(pos != 0xabfc-0xabc6 || !write_name(party, &pos, sizeof party, label_names[0]) ||
     pos != sizeof party) return false;
  pos = 2*REV1_ENEMIES;
  for(unsigned i = 13; i < FIGHTER_NAMES; i++) {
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
  out[0] = (Section){0x12bc6, sizeof party, party};
  out[1] = (Section){0x12ce8, sizeof fighters, fighters};
  out[2] = (Section){0x12ea6, sizeof moves, moves};
  out[3] = (Section){0x13204, sizeof labels, labels};
  return true;
}
