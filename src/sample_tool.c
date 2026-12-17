#include "engine/samples.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void put16(FILE *f, unsigned n) {
  fputc(n&255,f);
  fputc((n>>8)&255,f);
}

static void put32(FILE *f, unsigned n) {
  put16(f,n);
  put16(f,n>>16);
}

static bool write_wave(FILE *file, SampleVoice *voice, unsigned blocks) {
  unsigned bytes = blocks*BRR_FRAMES*2;
  fwrite("RIFF",1,4,file);
  put32(file,36+bytes);
  fwrite("WAVEfmt ",1,8,file);
  put32(file,16);
  put16(file,1);
  put16(file,1);
  put32(file,32000);
  put32(file,64000);
  put16(file,2);
  put16(file,16);
  fwrite("data",1,4,file);
  put32(file,bytes);
  for(unsigned i = 0; i < blocks; i++) {
    int16_t pcm[BRR_FRAMES];
    if(!play_sample_block(voice,pcm)) return false;
    for(unsigned j = 0; j < BRR_FRAMES; j++) put16(file,(uint16_t)pcm[j]);
  }
  return !ferror(file);
}

int main(int argc, char **argv) {
  if(argc != 4 || (strcmp(argv[1],"A") && strcmp(argv[1],"B")) ||
     !argv[2][0] || strspn(argv[2],"0123456789") != strlen(argv[2]) ||
     strtoul(argv[2],NULL,10) >= BANK_SAMPLES) {
    fprintf(stderr,"Usage: dbz-samples A|B 0..13 new-file.wav\n");
    return 2;
  }
  const Instrument *s = &instruments[argv[1][0]=='B'][strtoul(argv[2],NULL,10)];
  uint8_t encoded[8192];
  SampleVoice voice;
  if(!encode_sample(s,encoded,sizeof encoded) || !start_sample(&voice,s,encoded,sizeof encoded)) {
    fprintf(stderr,"Cannot encode instrument\n");
    return 1;
  }
  FILE *out = fopen(argv[3],"wbx");
  if(!out) {
    perror(argv[3]);
    return 1;
  }
  /* Sustain loops for one second at unity pitch. */
  bool ok = write_wave(out,&voice,s->loopBlock ? 32000/BRR_FRAMES : s->blocks);
  if(fclose(out) || !ok) {
    remove(argv[3]);
    fprintf(stderr,"Could not write waveform\n");
    return 1;
  }
  return 0;
}
