#include "art.h"
#include "engine/effects.h"
#include "engine/music.h"
#include "engine/samples.h"
#include <string.h>

enum { DIRECTORY_BYTES = 16*4, INSTRUMENT_BYTES = 30*6, LEVELS = 24,
       SETUP_BYTES = 4+INSTRUMENT_BYTES + 4+LEVELS + 4, DRIVER = 0x0800 };

static void word(uint8_t *dest, unsigned value) {
  dest[0] = value;
  dest[1] = value>>8;
}

static void transfer(uint8_t *out, unsigned size, unsigned address) {
  word(out,size);
  word(out+2,address);
}

/* The driver loads the 14 sampled voices first, followed by 16
 * noise presets. The second set uses the same DSP layout two pages lower. */
static void setup(uint8_t *out, unsigned bank, unsigned directory, unsigned driverSize) {
  static const uint8_t gate[] = {50,101,127,152,178,203,229,252};
  transfer(out,INSTRUMENT_BYTES,directory+0x100);
  out += 4;
  for(unsigned i = 0; i < BANK_SAMPLES; i++,out+=6) {
    const Instrument *sound = &instruments[bank][i];
    out[0] = i;
    out[1] = 0xff;
    out[2] = sound->envelope;
    out[3] = 0xb8;
    out[4] = sound->tuning>>8;
    out[5] = sound->tuning;
  }
  for(unsigned i = 0; i < sizeof noise_rates; i++,out+=6) {
    out[0] = 0x80 | noise_rates[i];
    out[1] = i < 2 ? 0xff : 0x8f;
    out[2] = 0xe0;
    out[3] = out[4] = out[5] = 0;
  }
  transfer(out,LEVELS,directory+0x200);
  memcpy(out+4,gate,sizeof gate);
  memcpy(out+4+sizeof gate,note_velocity,sizeof note_velocity);
  transfer(out+4+LEVELS,driverSize,DRIVER);
}

/* The upload restarts at the next LoROM bank, even in the middle
 * of a nine-byte BRR block. Build one contiguous sound RAM image
 * first so loop addresses never include transfer headers. */
static bool pack_bank(unsigned bank, uint8_t *out, size_t size, size_t split) {
  uint8_t samples[0x8000];
  unsigned directory = bank ? 0x4c00 : 0x4e00;
  unsigned base = directory+0x400;
  transfer(out,DIRECTORY_BYTES,directory);
  uint8_t *entries = out+4;
  memset(entries,0xff,DIRECTORY_BYTES);
  size_t used = 0;
  for(unsigned i = 0; i < BANK_SAMPLES; i++) {
    const Instrument *sound = &instruments[bank][i];
    if(!encode_sample(sound,samples+used,sizeof samples-used)) return false;
    word(entries+i*4,base+used);
    word(entries+i*4+2,base+used+BRR_BYTES*sound->loopBlock);
    used += BRR_BYTES*sound->blocks;
  }
  size_t total = size-DIRECTORY_BYTES-20;
  if(split > total || used > total || total > sizeof samples) return false;
  memset(samples+used,0xff,total-used);
  uint8_t *first = entries+DIRECTORY_BYTES;
  transfer(first,split,base);
  memcpy(first+4,samples,split);
  transfer(first+4+split,0,DRIVER);
  uint8_t *second = first+8+split;
  transfer(second,total-split,base+split);
  memcpy(second+4,samples+split,total-split);
  transfer(second+4+total-split,0,DRIVER);
  return true;
}

/* The driver reads one length and optional gate/velocity before a note.
 * Resolve loop labels against encoded event positions, including controls. */
static size_t pack_events(const SoundEvent *events, size_t count, uint8_t *out,
                          size_t capacity, unsigned address) {
  unsigned positions[256];
  size_t n = 0;
  if(count > 256) return 0;
  for(size_t i = 0; i < count; i++) {
    SoundEvent e = events[i];
    unsigned a = e.a;
    positions[i] = address+n;
    uint8_t bytes[4] = {0,e.a,e.b,e.c};
    size_t length = 1;
    switch(e.action) {
      case SOUND_NOTE: bytes[0] = 0x80+a; break;
      case SOUND_DRUM: bytes[0] = 0xca+a; break;
      case SOUND_TIE: bytes[0] = 0xc8; break;
      case SOUND_REST: bytes[0] = 0xc9; break;
      case SOUND_TICKS: bytes[0] = a; break;
      case SOUND_BEAT:
        bytes[0] = a;
        bytes[1] = (e.b<<4)|e.c;
        length = 2;
        break;
      case SOUND_INSTRUMENT: bytes[0] = 0xe0; length = 2; break;
      case SOUND_PAN: bytes[0] = 0xe1; length = 2; break;
      case SOUND_VIBRATO: bytes[0] = 0xe3; length = 4; break;
      case SOUND_VIBRATO_OFF: bytes[0] = 0xe4; break;
      case SOUND_TREMOLO: bytes[0] = 0xeb; length = 4; break;
      case SOUND_VOLUME: bytes[0] = 0xed; length = 2; break;
      case SOUND_FADE: bytes[0] = 0xee; length = 3; break;
      case SOUND_TUNE: bytes[0] = 0xf4; length = 2; break;
      case SOUND_SLIDE: bytes[0] = 0xf9; bytes[3] += 0x80; length = 4; break;
      case SOUND_MASTER_VOLUME: bytes[0] = 0xe5; length = 2; break;
      case SOUND_TEMPO: bytes[0] = 0xe7; length = 2; break;
      case SOUND_VIBRATO_FADE: bytes[0] = 0xf0; length = 2; break;
      case SOUND_BEND_IN: bytes[0] = 0xf2; length = 4; break;
      case SOUND_ECHO: bytes[0] = 0xf5; length = 4; break;
      case SOUND_ECHO_DELAY: bytes[0] = 0xf7; length = 4; break;
      case SOUND_DRUM_BASE: bytes[0] = 0xfa; length = 2; break;
      case SOUND_END_PHRASE: bytes[0] = 0; break;
      case SOUND_STOP:
        if(a > 2) return 0;
        bytes[1] = 0;
        length = 2+a;
        break;
      case SOUND_LOOP:
        if(a >= i) return 0;
        bytes[1] = 1;
        word(bytes+2,positions[a]);
        length = 4;
        break;
      default: return 0;
    }
    if(length > capacity-n) return 0;
    memcpy(out+n,bytes,length);
    n += length;
  }
  return n;
}

/* Emit the command index separately from the voice lists it addresses.
 * Silent commands retain space for the original unused voice slots. */
static bool pack_effects(unsigned bank, uint8_t *out, size_t size, unsigned base,
                         uint8_t *index, size_t indexSize) {
  const SoundBank *score = &effect_banks[bank];
  unsigned addresses[128];
  if(score->count > 128 || indexSize != 2*score->lastCue) return false;
  size_t directory = 0;
  for(unsigned cue = 1; cue <= score->lastCue; cue++) {
    unsigned id = effect_score(bank,cue);
    if(id != cue) {
      memcpy(index+2*(cue-1),index+2*(id-1),2);
      continue;
    }
    word(index+2*(cue-1),base+directory);
    unsigned voices = 0;
    for(unsigned v = 0; v < EFFECT_VOICES; v++)
      if(effect_part(bank,cue,v)) voices = v+1;
    if(!voices) voices = cue == 25 ? 3 : cue == 23 ? 1 : 2;
    if(directory+2*(voices+1) > size) return false;
    for(unsigned v = 0; v < voices; v++) {
      const SoundPart *part = effect_part(bank,cue,v);
      word(out+directory,part ? 1+(part-score->parts) : 0);
      directory += 2;
    }
    word(out+directory,0);
    directory += 2;
  }
  size_t used = directory;
  for(size_t i = 0; i < score->count; i++) {
    addresses[i] = base+used;
    size_t length = pack_events(score->parts[i].events,score->parts[i].count,
                                out+used,size-used,addresses[i]);
    if(!length) return false;
    used += length;
  }
  /* Replace one-based part numbers with final sound RAM addresses. */
  for(size_t i = 0; i < directory; i += 2) {
    unsigned part = out[i]+256*out[i+1];
    if(part) word(out+i,addresses[part-1]);
  }
  return used == size;
}

/* First reserve each order and its eight-channel phrase tables. The
 * channel streams follow in phrase order, with no bytes for rests
 * that last the entire phrase. Addresses refer to sound RAM. */
static bool pack_music(const MusicBank *bank, uint8_t *out, size_t size,
                       unsigned base, uint8_t *index, size_t indexSize) {
  size_t used = 0;
  if(bank->count*2 != indexSize) return false;
  for(size_t i = 0; i < bank->count; i++) {
    const Song *song = bank->songs+i;
    word(index+2*i,base+used);
    size_t order = used;
    for(size_t j = 0; j < song->steps; j++)
      used += song->order[j].repeats ? 4 : 2;
    used += 2;
    size_t table = used;
    used += 2*MUSIC_VOICES*song->count;
    if(used > size) return false;

    for(size_t j = 0; j < song->steps; j++) {
      SongStep step = song->order[j];
      if(step.repeats) {
        if(step.target >= j || step.repeats > 255) return false;
        size_t back = 0;
        for(size_t k = step.target; k < j; k++)
          back += song->order[k].repeats ? 4 : 2;
        word(out+order,step.repeats);
        word(out+order+2,base+order-back);
        order += 4;
      } else {
        if(step.phrase >= song->count) return false;
        word(out+order,base+table+step.phrase*2*MUSIC_VOICES);
        order += 2;
      }
    }
    word(out+order,0);
    for(size_t j = 0; j < song->count; j++) {
      for(unsigned channel = 0; channel < MUSIC_VOICES; channel++) {
        SongVoice part = song->phrases[j][channel];
        word(out+table,part.count ? base+used : 0);
        table += 2;
        if(!part.count) continue;
        size_t length = pack_events(part.events,part.count,out+used,size-used,base+used);
        if(!length) return false;
        used += length;
      }
    }
  }
  return used == size;
}

bool pack_audio(Section out[AUDIO_SECTIONS]) {
  static uint8_t scale[26];
  for(unsigned i = 0; i < 13; i++) word(scale+2*i,effect_scale[i]);
  static uint8_t headers[SAMPLE_BANKS][SETUP_BYTES];
  static uint8_t bankA[0xcb8a4-0xc4640], bankB[0xd711a-0xcfba6];
  static uint8_t effectsA[0x4d68-0x4abb], effectsB[0x4a2a-0x4278];
  static uint8_t songsA[0x4abb-0x1965], songsB[0x4278-0x1999];
  static uint8_t orderA[14*2], orderB[8*2];
  if(!pack_music(&music_banks[0],songsA,sizeof songsA,0x1965,orderA,sizeof orderA) ||
     !pack_music(&music_banks[1],songsB,sizeof songsB,0x1999,orderB,sizeof orderB)) return false;
  static uint8_t indexA[18*2], indexB[50*2];
  if(!pack_effects(0,effectsA,sizeof effectsA,0x4abb,indexA,sizeof indexA) ||
     !pack_effects(1,effectsB,sizeof effectsB,0x4278,indexB,sizeof indexB)) return false;
  setup(headers[0],0,0x4e00,0x4568);
  setup(headers[1],1,0x4c00,0x422a);
  if(!pack_bank(0,bankA,sizeof bankA,0x3974) ||
     !pack_bank(1,bankB,sizeof bankB,0x040e)) return false;
  out[0] = (Section){0xc0000,SETUP_BYTES,headers[0]};
  out[1] = (Section){0xc4640,sizeof bankA,bankA};
  out[2] = (Section){0xcb8a4,SETUP_BYTES,headers[1]};
  out[4] = (Section){0xc4393,sizeof effectsA,effectsA};
  out[5] = (Section){0xcf3f4,sizeof effectsB,effectsB};
  out[3] = (Section){0xcfba6,sizeof bankB,bankB};
  /* The interpolation endpoint doubles as tap zero of the first
   * echo filter. Follow the filters with the DSP update register pairs. */
  static const int8_t echo[4][8] = {
    {127}, {88,-65,-37,-16,-2,7,12,12},
    {12,33,43,43,19,-2,-13,-7}, {52,51,0,-39,-27,1,-4,-21}
  };
  static const uint8_t dsp[] = {0x2c,0x3c,0x0d,0x4d,0x6c,0x4c,0x5c,0x3d,0x2d,0x5c};
  static const uint8_t shadow[] = {0x71,0x73,0x5e,0x5a,0x58,0x55,0x0e,0x59,0x5b,0x56};
  static uint8_t curves[sizeof effect_pan-1+sizeof echo+sizeof dsp+sizeof shadow];
  if(effect_pan[sizeof effect_pan-1] != echo[0][0]) return false;
  uint8_t *next = curves+sizeof effect_pan-1;
  memcpy(curves,effect_pan,sizeof effect_pan-1);
  memcpy(next,echo,sizeof echo);
  memcpy(next+sizeof echo,dsp,sizeof dsp);
  memcpy(next+sizeof echo+sizeof dsp,shadow,sizeof shadow);
  out[6] = (Section){0xc0d61,sizeof curves,curves};
  out[7] = (Section){0xc0daa,sizeof scale,scale};
  out[8] = (Section){0xcc605,sizeof curves,curves};
  out[9] = (Section){0xcc64e,sizeof scale,scale};
  out[10] = (Section){0xc1214,sizeof indexA,indexA};
  out[11] = (Section){0xccaac,sizeof indexB,indexB};
  out[12] = (Section){0xc11f8,sizeof orderA,orderA};
  out[13] = (Section){0xcca9c,sizeof orderB,orderB};
  out[14] = (Section){0xc123d,sizeof songsA,songsA};
  out[15] = (Section){0xccb15,sizeof songsB,songsB};
  static const uint8_t indexTail[5] = {0,2};
  out[16] = (Section){0xc1238,sizeof indexTail,indexTail};
  out[17] = (Section){0xccb10,sizeof indexTail,indexTail};
  return true;
}
