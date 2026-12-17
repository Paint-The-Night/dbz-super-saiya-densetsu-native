#include "art.h"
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
  static const uint8_t noise[] = {
    10,12,14,16,18,20,22,23,24,25,26,27,28,29,30,31
  };
  static const uint8_t levels[LEVELS] = {
    50,101,127,152,178,203,229,252,25,50,76,101,
    114,127,140,152,165,178,191,203,216,229,242,252
  };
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
  for(unsigned i = 0; i < sizeof noise; i++,out+=6) {
    out[0] = 0x80 | noise[i];
    out[1] = i < 2 ? 0xff : 0x8f;
    out[2] = 0xe0;
    out[3] = out[4] = out[5] = 0;
  }
  transfer(out,LEVELS,directory+0x200);
  memcpy(out+4,levels,LEVELS);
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

bool pack_audio(Section out[AUDIO_SECTIONS]) {
  static uint8_t headers[SAMPLE_BANKS][SETUP_BYTES];
  static uint8_t bankA[0xcb8a4-0xc4640], bankB[0xd711a-0xcfba6];
  setup(headers[0],0,0x4e00,0x4568);
  setup(headers[1],1,0x4c00,0x422a);
  if(!pack_bank(0,bankA,sizeof bankA,0x3974) ||
     !pack_bank(1,bankB,sizeof bankB,0x040e)) return false;
  out[0] = (Section){0xc0000,SETUP_BYTES,headers[0]};
  out[1] = (Section){0xc4640,sizeof bankA,bankA};
  out[2] = (Section){0xcb8a4,SETUP_BYTES,headers[1]};
  out[3] = (Section){0xcfba6,sizeof bankB,bankB};
  return true;
}
