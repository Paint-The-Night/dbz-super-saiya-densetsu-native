#include "engine/samples.h"
#include "rom.h"
#include <stdio.h>
#include <string.h>

#define CHECK(x) do { if(!(x)) { fprintf(stderr,"Line %d failed: %s\n",__LINE__,#x); return 1; } } while(0)

int main(void) {
  /* Reference from the Rev 1 upload directories and LakeSnes DSP.
   * Play through each sound once and repeat each loop three times. */
  static uint8_t reference[234976], packed[8192];
  size_t used = 0;
  for(unsigned bank = 0; bank < SAMPLE_BANKS; bank++) {
    for(unsigned slot = 0; slot < BANK_SAMPLES; slot++) {
      const Instrument *s = &instruments[bank][slot];
      size_t size = s->blocks*BRR_BYTES;
      CHECK(size <= sizeof packed && s->loopBlock < s->blocks);
      CHECK(!encode_sample(s,packed,size-1));
      CHECK(encode_sample(s,packed,size));
      SampleVoice voice;
      CHECK(!start_sample(&voice,s,packed,size-1));
      CHECK(start_sample(&voice,s,packed,size));
      unsigned count = s->blocks + (s->loopBlock ? 3*(s->blocks-s->loopBlock) : 0);
      int16_t samples[BRR_FRAMES];
      for(unsigned i = 0; i < count; i++) {
        CHECK(play_sample_block(&voice,samples));
        if(i < s->blocks) {
          CHECK(!memcmp(samples,s->pcm+i*BRR_FRAMES,sizeof samples));
          CHECK((packed[i*BRR_BYTES]&3) == (2u*(s->loopBlock != 0) + (i+1 == s->blocks)));
        }
        CHECK(used+sizeof samples <= sizeof reference);
        for(unsigned j = 0; j < BRR_FRAMES; j++) {
          reference[used++] = (uint8_t)samples[j];
          reference[used++] = (uint16_t)samples[j]>>8;
        }
      }
      if(s->loopBlock) CHECK(!voice.ended && voice.block == s->loopBlock);
      else CHECK(voice.ended && !play_sample_block(&voice,samples));
    }
  }
  char digest[65];
  CHECK(used == sizeof reference);
  dbz_sha256(reference,used,digest);
  CHECK(!strcmp(digest,"e1ba50cef5e70322963cd44afcb6830cf65b7772254a6515783348ca1e3adb17"));
  int16_t odd[BRR_FRAMES] = {1};
  Instrument invalid = {.pcm=odd,.blocks=1};
  CHECK(!encode_sample(&invalid,packed,sizeof packed));
  invalid.loopBlock = 1;
  CHECK(!start_sample(&(SampleVoice){0},&invalid,packed,sizeof packed));
  return 0;
}
