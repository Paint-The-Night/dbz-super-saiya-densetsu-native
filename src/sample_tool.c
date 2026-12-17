#include "engine/samples.h"
#include "engine/music_audio.h"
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

static void wave_header(FILE *file, unsigned frames, unsigned channels) {
  unsigned bytes = frames*channels*2;
  fwrite("RIFF",1,4,file);
  put32(file,36+bytes);
  fwrite("WAVEfmt ",1,8,file);
  put32(file,16);
  put16(file,1);
  put16(file,channels);
  put32(file,32000);
  put32(file,64000*channels);
  put16(file,2*channels);
  put16(file,16);
  fwrite("data",1,4,file);
  put32(file,bytes);
}

static bool write_wave(FILE *file, SampleVoice *voice, unsigned blocks) {
  wave_header(file,blocks*BRR_FRAMES,1);
  for(unsigned i = 0; i < blocks; i++) {
    int16_t pcm[BRR_FRAMES];
    if(!play_sample_block(voice,pcm)) return false;
    for(unsigned j = 0; j < BRR_FRAMES; j++) put16(file,(uint16_t)pcm[j]);
  }
  return !ferror(file);
}

/* Stream a bounded preview. A short, non-looping score can end
 * before the requested limit, so fill in the final lengths last. */
static bool write_song(FILE *file, unsigned bank, unsigned track, unsigned seconds) {
  MusicPlayer player;
  if(!start_music(&player,bank,track)) return false;
  unsigned length = 0;
  int16_t block[1024][2];
  if(fseek(file,44,SEEK_SET)) return false;
  while(length < seconds*32000) {
    unsigned left = seconds*32000-length;
    size_t count = render_music(&player,block,left > 1024 ? 1024 : left);
    if(!count) break;
    for(size_t i = 0; i < count; i++) {
      put16(file,(uint16_t)block[i][0]);
      put16(file,(uint16_t)block[i][1]);
    }
    length += count;
  }
  if(!length || fseek(file,0,SEEK_SET)) return false;
  wave_header(file,length,2);
  return !ferror(file);
}

static bool number(const char *text, unsigned low, unsigned high) {
  if(!*text || strspn(text,"0123456789") != strlen(text)) return false;
  unsigned long value = strtoul(text,NULL,10);
  return value >= low && value <= high;
}

int main(int argc, char **argv) {
  bool music = argc == 6 && !strcmp(argv[1],"music");
  char **args = argv+(music ? 2 : 1);
  unsigned bank = (music || argc == 4) && !strcmp(args[0],"B");
  if((!music && argc != 4) || (!bank && strcmp(args[0],"A")) ||
     !number(args[1],music ? 1 : 0,music ? music_banks[bank].count : BANK_SAMPLES-1) ||
     (music && !number(args[2],1,600))) {
    fprintf(stderr,"Usage: dbz-samples A|B 0..13 new-file.wav\n"
                   "       dbz-samples music A|B track seconds new-file.wav\n");
    return 2;
  }
  unsigned index = strtoul(args[1],NULL,10);
  const char *path = argv[argc-1];
  FILE *out = fopen(path,"wbx");
  if(!out) {
    perror(path);
    return 1;
  }
  bool ok;
  if(music) {
    ok = write_song(out,bank,index,strtoul(args[2],NULL,10));
  } else {
    const Instrument *s = &instruments[bank][index];
    uint8_t encoded[8192];
    SampleVoice voice;
    /* Sustain loops for one second at unity pitch. */
    ok = encode_sample(s,encoded,sizeof encoded) &&
         start_sample(&voice,s,encoded,sizeof encoded) &&
         write_wave(out,&voice,s->loopBlock ? 32000/BRR_FRAMES : s->blocks);
  }
  if(fclose(out) || !ok) {
    remove(path);
    fprintf(stderr,"Could not write waveform\n");
    return 1;
  }
  return 0;
}
