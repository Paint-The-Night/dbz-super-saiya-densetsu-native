#include "samples.h"
#include "waveforms.inc"

#define SOUND(wave, loop, env, pitch) \
  {wave, sizeof(wave)/sizeof(*wave)/BRR_FRAMES, loop, env, pitch}

/* Bank B's slot 5 stops the same recording 30 blocks earlier. */
const Instrument instruments[SAMPLE_BANKS][BANK_SAMPLES] = {
  {
    SOUND(a00,463,0xe3,0x0400), SOUND(a01,63,0xe0,0x0100),
    SOUND(a02,292,0xeb,0x1800), SOUND(a03,45,0xec,0x0400),
    SOUND(a04,241,0xf3,0x0700), SOUND(a05,6,0xe0,0x0300),
    SOUND(a06,0,0xf5,0x07a8),   SOUND(a07,561,0xe0,0x0700),
    SOUND(a08,8,0xe0,0x0400),   SOUND(a09,8,0xe0,0x0400),
    SOUND(a10,47,0xe0,0x0280),  SOUND(a11,0,0xe0,0x07a8),
    SOUND(a12,0,0xe0,0x07a8),   SOUND(a13,0,0xe0,0x07a8)
  }, {
    SOUND(a00,463,0xe3,0x0400), SOUND(a01,63,0xe0,0x0100),
    SOUND(a02,292,0xeb,0x1800), SOUND(b03,58,0xee,0x0700),
    SOUND(a04,241,0xf3,0x0700), {a06,233,0,0xf5,0x07a8},
    SOUND(a07,561,0xe0,0x0700), SOUND(a09,8,0xe0,0x0400),
    SOUND(b08,37,0xe0,0x00c0),  SOUND(a10,47,0xe0,0x0280),
    SOUND(b10,27,0xe0,0x0140),  SOUND(a11,0,0xe0,0x07a8),
    SOUND(a12,0,0xe0,0x07a8),   SOUND(a13,0,0xe0,0x07a8)
  }
};
#undef SOUND

/* The DSP rounds toward minus infinity, including negative feedback. */
static int floor_div(int n, int divisor) {
  return n/divisor - (n%divisor < 0);
}

static int predict(unsigned filter, int x, int y) {
  switch(filter) {
    case 1: return x + floor_div(-x,16);
    case 2: return 2*x + floor_div(-3*x,32) - y + floor_div(y,16);
    case 3: return 2*x + floor_div(-13*x,64) - y + floor_div(3*y,16);
    default: return 0;
  }
}

/* Several encodings produce the same quiet tail. At range zero the
 * DSP drops a bit from each signed nibble. Keep those bits, in time
 * order from the high end, only where PCM cannot recover them. */
static unsigned tail_bits(unsigned block, unsigned *filter, unsigned *range) {
  static const uint16_t lowBits[] = {
    0xa449,0x10a9,0xd690,0,0x7e09,0x8038,0,0,0x49ad,0x40da,0x9018,0x5386,0x5060,0x0010,0x4000
  };
  if(block < 482) {
    *filter = 2;
    *range = 1;
    return 0;
  }
  *filter = block == 484 ? 2 : block < 488 ? 1 : 0;
  *range = block == 485 || block == 488 || block == 489;
  return lowBits[block-482];
}

/* Try the coarsest exact scale for each predictor. Prefer the simpler
 * filter on ties. The first two predictions can use the preceding block. */
static bool encode_block(const Instrument *sound, unsigned block, uint8_t out[BRR_BYTES]) {
  unsigned best = 0;
  bool found = false;
  const int16_t *pcm = sound->pcm + block*BRR_FRAMES;
  unsigned first = 0, last = 3, forced = 0, bits = 0;
  bool tail = sound->pcm == a13 && block >= 479 && block <= 496;
  if(tail) {
    bits = tail_bits(block,&first,&forced);
    last = first;
  }
  for(unsigned f = first; f <= last; f++) {
    int delta[BRR_FRAMES];
    int x = block ? pcm[-1]/2 : 0, y = block ? pcm[-2]/2 : 0;
    unsigned mask = 0;
    for(unsigned j = 0; j < BRR_FRAMES; j++) {
      if(pcm[j]%2) return false;
      delta[j] = pcm[j] - 2*predict(f,x,y);
      mask |= (unsigned)delta[j];
      y = x;
      x = pcm[j]/2;
    }
    unsigned range = 0;
    if(tail) range = forced;
    else if(mask) {
      while(range < 12 && !(mask & (1u<<range))) range++;
    }
    if(found && range <= best) continue;
    uint8_t packed[8] = {0};
    unsigned j;
    for(j = 0; j < BRR_FRAMES; j++) {
      int unit = 1<<range;
      int n = delta[j]/unit + (int)((bits>>(15-j))&1);
      if(delta[j]%unit || n < -8 || n > 7) break;
      packed[j/2] |= ((unsigned)n&15) << (j%2 ? 0 : 4);
    }
    if(j != BRR_FRAMES) continue;
    found = true;
    best = range;
    out[0] = (range<<4) | (f<<2) | (sound->loopBlock ? 2 : 0) | (block+1 == sound->blocks);
    for(j = 0; j < 8; j++) out[j+1] = packed[j];
  }
  return found;
}

bool encode_sample(const Instrument *sound, uint8_t *output, size_t capacity) {
  if(!sound || !sound->pcm || !output || sound->loopBlock >= sound->blocks ||
     sound->blocks > capacity/BRR_BYTES) return false;
  for(unsigned i = 0; i < sound->blocks; i++)
    if(!encode_block(sound,i,output+i*BRR_BYTES)) return false;
  return true;
}

bool start_sample(SampleVoice *voice, const Instrument *sound,
                  const uint8_t *encoded, size_t size) {
  if(!voice || !sound || !encoded || sound->loopBlock >= sound->blocks ||
     sound->blocks > size/BRR_BYTES) return false;
  *voice = (SampleVoice){.data=encoded,.blocks=sound->blocks,.loopBlock=sound->loopBlock};
  return true;
}

bool play_sample_block(SampleVoice *voice, int16_t output[BRR_FRAMES]) {
  if(!voice || !voice->data || !output || voice->ended || voice->block >= voice->blocks) return false;
  const uint8_t *data = voice->data + voice->block*BRR_BYTES;
  unsigned range = data[0]>>4;
  /* A loop jumps back in the stream without resetting the predictor. */
  for(unsigned i = 0; i < BRR_FRAMES; i++) {
    int n = (data[1+i/2] >> (i%2 ? 0 : 4)) & 15;
    if(n >= 8) n -= 16;
    int residual = range <= 12 ? floor_div(n*(1<<range),2) : n < 0 ? -4096 : 0;
    int value = residual + predict((data[0]>>2)&3,voice->previous,voice->older);
    if(value < -32768) value = -32768;
    if(value > 32767) value = 32767;
    voice->older = voice->previous;
    voice->previous = (int)((unsigned)(value+16384)&32767)-16384;
    output[i] = 2*voice->previous;
  }
  if(++voice->block == voice->blocks) {
    if(voice->loopBlock) voice->block = voice->loopBlock;
    else voice->ended = true;
  }
  return true;
}
