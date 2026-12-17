#include "recap.h"
#include "names.h"
#include "messages.h"
#include "text.h"
#include "recap_art.inc"
#include <string.h>

static const char *const story[32] = {
  "むかし むかしのこと‥‥‥‥",
  "７つそろうと シェンロンがあらわれ、",
  "ねがいをかなえてくれるという フシギな",
  "ドラゴンボールがあった。",
  "ひょんなことから そのボールをさがして",
  "たびにでた これまたフシギなしょうねん・",
  "ソンゴクウは、だいぼうけんのすえ",
  "すべてのボールをあつめたのだが、",
  "あくようされそうになったため、つまらない",
  "ねがいを かなえてもらった。",
  "シェンロンは いちどねがいをかなえると",
  "１ねんいじょうあらわれない。",
  "そのあいだ かめせんにんのもとで",
  "しゅぎょうをつんだゴクウは、ふたたび",
  "ボールさがしのたびにでた。",
  "さらに しゅぎょうをかさねたゴクウは、",
  "３ねんごの てんかいちぶどうかいで",
  "じゅんゆうしょうをかざった。",
  "しかし、せかいせいふくをたくらむ",
  "ピッコロだいまおうが あらわれ ゴクウと",
  "たいけつ。 だいかくとうのすえ、ゴクウが",
  "しょうりをおさめた。",
  "そして、ふたたび てんかいちぶどうかい。",
  "けっしょうせんにて たたかうは、",
  "しゅくめいのライバル・ゴクウとピッコロ。",
  "ゴクウは ついにピッコロをうちやぶり",
  "ねんがんの はつゆうしょうをてにした。",
  "ドラゴンボールをめぐる ぼうけんのなかで",
  "ゴクウは おおくのなかまや ライバルと",
  "であっていったのだ。",
  "それから ５ねんご‥‥ ナゾのせんしが、",
  "ゴクウたちのまえに あらわれた‼‼‼",
};

/* Each of the four column bands uses the next shade in this cycle. */
const uint16_t recapColors[6][4] = {
  {0x6198,0x2000,0x2800,0x3000}, {0x6198,0x4400,0x3800,0x3000},
  {0x6198,0x4400,0x5000,0x5800}, {0x6198,0x7000,0x6400,0x5800},
  {0x6198,0x4400,0x5000,0x5800}, {0x6198,0x4400,0x3800,0x3000}
};

static bool line_tiles(uint8_t out[2][32], const char *line) {
  uint8_t codes[28];
  size_t length = 0;
  while(*line) {
    if(length >= 26) return false;
    /* Two punctuation tiles occupy letter slots in the dialogue font. */
    if(!strncmp(line,"、",3)) codes[length++] = 0x8d;
    else if(!strncmp(line,"・",3)) codes[length++] = 0x8b;
    else if(*line == ' ') {
      codes[length++] = 1;
      line++;
      continue;
    } else {
      TextSpan span;
      if(strlen(line) < 3) return false;
      char glyph[4] = {line[0],line[1],line[2],0};
      if(!encode_name(&span,codes+length,1,glyph)) return false;
      length++;
    }
    line += 3;
  }
  codes[length++] = 255;
  codes[length++] = 255;
  TextPage page;
  TextMessage message = {{codes,length},6,1,false};
  size_t offset = 0;
  if(layout_text(&page,message,&offset,NULL) != TEXT_FINISHED) return false;
  for(unsigned y = 0; y < 2; y++)
    for(unsigned x = 0; x < 32; x++) out[y][x] = page.tiles[y][x]&255;
  return true;
}

bool load_light_columns(LightColumn sky[32][32]) {
  if(!sky) return false;
  for(unsigned row = 0; row < 32; row++) {
    for(unsigned x = 0; x < 32; x++) {
      char cell = columns[row][x];
      LightColumn light = {0};
      if(cell == 'x' || cell == 'y') {
        light.shade = cell == 'x' ? 1 : 2;
        light.flipX = cell == 'x';
        light.flipY = cell == 'y';
      } else {
        light.slit = cell >= 'A' && cell <= 'L';
        unsigned index = cell-(light.slit ? 'A' : 'a');
        if(index >= 12) return false;
        light.band = index/3;
        light.shade = 1+index%3;
      }
      sky[row][x] = light;
    }
  }
  return true;
}

bool load_recap(Recap *out) {
  if(!out || !load_light_columns(out->sky)) return false;
  for(unsigned row = 0; row < 32; row++)
    if(!line_tiles(out->lettering+2*row,story[row])) return false;
  return true;
}

/* The descent and the scrolling text share a clock. Most steps take two
 * refreshes. The side views take one, with a faster spin at the start. */
unsigned recap_step(unsigned frame) {
  for(unsigned step = 0; step < 1703; step++) {
    unsigned phase = step%24;
    bool fast = step < 60 ? (phase >= 2 && phase <= 5) || (phase >= 15 && phase <= 18)
                          : phase == 2 || phase == 18;
    if(step == 244 || (step >= 268 && step <= 652 && (step%72 == 4 || step%72 == 52)))
      fast = true;
    unsigned duration = fast ? 1 : 2;
    if(frame < duration) return step;
    frame -= duration;
  }
  return 1703;
}
