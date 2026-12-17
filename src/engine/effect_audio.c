#include "effect_audio.h"
#include <string.h>
#include "effects.h"

/* SNES Gaussian interpolation coefficients from LakeSnes dsp.c.
 * Copyright (c) 2021-2023 angelo_wf and contributors.
 * MIT license, see third_party/lakesnes/LICENSE.txt. */
static const int16_t gaussian[512] = {
  0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000,
  0x001, 0x001, 0x001, 0x001, 0x001, 0x001, 0x001, 0x001, 0x001, 0x001, 0x001, 0x002, 0x002, 0x002, 0x002, 0x002,
  0x002, 0x002, 0x003, 0x003, 0x003, 0x003, 0x003, 0x004, 0x004, 0x004, 0x004, 0x004, 0x005, 0x005, 0x005, 0x005,
  0x006, 0x006, 0x006, 0x006, 0x007, 0x007, 0x007, 0x008, 0x008, 0x008, 0x009, 0x009, 0x009, 0x00a, 0x00a, 0x00a,
  0x00b, 0x00b, 0x00b, 0x00c, 0x00c, 0x00d, 0x00d, 0x00e, 0x00e, 0x00f, 0x00f, 0x00f, 0x010, 0x010, 0x011, 0x011,
  0x012, 0x013, 0x013, 0x014, 0x014, 0x015, 0x015, 0x016, 0x017, 0x017, 0x018, 0x018, 0x019, 0x01a, 0x01b, 0x01b,
  0x01c, 0x01d, 0x01d, 0x01e, 0x01f, 0x020, 0x020, 0x021, 0x022, 0x023, 0x024, 0x024, 0x025, 0x026, 0x027, 0x028,
  0x029, 0x02a, 0x02b, 0x02c, 0x02d, 0x02e, 0x02f, 0x030, 0x031, 0x032, 0x033, 0x034, 0x035, 0x036, 0x037, 0x038,
  0x03a, 0x03b, 0x03c, 0x03d, 0x03e, 0x040, 0x041, 0x042, 0x043, 0x045, 0x046, 0x047, 0x049, 0x04a, 0x04c, 0x04d,
  0x04e, 0x050, 0x051, 0x053, 0x054, 0x056, 0x057, 0x059, 0x05a, 0x05c, 0x05e, 0x05f, 0x061, 0x063, 0x064, 0x066,
  0x068, 0x06a, 0x06b, 0x06d, 0x06f, 0x071, 0x073, 0x075, 0x076, 0x078, 0x07a, 0x07c, 0x07e, 0x080, 0x082, 0x084,
  0x086, 0x089, 0x08b, 0x08d, 0x08f, 0x091, 0x093, 0x096, 0x098, 0x09a, 0x09c, 0x09f, 0x0a1, 0x0a3, 0x0a6, 0x0a8,
  0x0ab, 0x0ad, 0x0af, 0x0b2, 0x0b4, 0x0b7, 0x0ba, 0x0bc, 0x0bf, 0x0c1, 0x0c4, 0x0c7, 0x0c9, 0x0cc, 0x0cf, 0x0d2,
  0x0d4, 0x0d7, 0x0da, 0x0dd, 0x0e0, 0x0e3, 0x0e6, 0x0e9, 0x0ec, 0x0ef, 0x0f2, 0x0f5, 0x0f8, 0x0fb, 0x0fe, 0x101,
  0x104, 0x107, 0x10b, 0x10e, 0x111, 0x114, 0x118, 0x11b, 0x11e, 0x122, 0x125, 0x129, 0x12c, 0x130, 0x133, 0x137,
  0x13a, 0x13e, 0x141, 0x145, 0x148, 0x14c, 0x150, 0x153, 0x157, 0x15b, 0x15f, 0x162, 0x166, 0x16a, 0x16e, 0x172,
  0x176, 0x17a, 0x17d, 0x181, 0x185, 0x189, 0x18d, 0x191, 0x195, 0x19a, 0x19e, 0x1a2, 0x1a6, 0x1aa, 0x1ae, 0x1b2,
  0x1b7, 0x1bb, 0x1bf, 0x1c3, 0x1c8, 0x1cc, 0x1d0, 0x1d5, 0x1d9, 0x1dd, 0x1e2, 0x1e6, 0x1eb, 0x1ef, 0x1f3, 0x1f8,
  0x1fc, 0x201, 0x205, 0x20a, 0x20f, 0x213, 0x218, 0x21c, 0x221, 0x226, 0x22a, 0x22f, 0x233, 0x238, 0x23d, 0x241,
  0x246, 0x24b, 0x250, 0x254, 0x259, 0x25e, 0x263, 0x267, 0x26c, 0x271, 0x276, 0x27b, 0x280, 0x284, 0x289, 0x28e,
  0x293, 0x298, 0x29d, 0x2a2, 0x2a6, 0x2ab, 0x2b0, 0x2b5, 0x2ba, 0x2bf, 0x2c4, 0x2c9, 0x2ce, 0x2d3, 0x2d8, 0x2dc,
  0x2e1, 0x2e6, 0x2eb, 0x2f0, 0x2f5, 0x2fa, 0x2ff, 0x304, 0x309, 0x30e, 0x313, 0x318, 0x31d, 0x322, 0x326, 0x32b,
  0x330, 0x335, 0x33a, 0x33f, 0x344, 0x349, 0x34e, 0x353, 0x357, 0x35c, 0x361, 0x366, 0x36b, 0x370, 0x374, 0x379,
  0x37e, 0x383, 0x388, 0x38c, 0x391, 0x396, 0x39b, 0x39f, 0x3a4, 0x3a9, 0x3ad, 0x3b2, 0x3b7, 0x3bb, 0x3c0, 0x3c5,
  0x3c9, 0x3ce, 0x3d2, 0x3d7, 0x3dc, 0x3e0, 0x3e5, 0x3e9, 0x3ed, 0x3f2, 0x3f6, 0x3fb, 0x3ff, 0x403, 0x408, 0x40c,
  0x410, 0x415, 0x419, 0x41d, 0x421, 0x425, 0x42a, 0x42e, 0x432, 0x436, 0x43a, 0x43e, 0x442, 0x446, 0x44a, 0x44e,
  0x452, 0x455, 0x459, 0x45d, 0x461, 0x465, 0x468, 0x46c, 0x470, 0x473, 0x477, 0x47a, 0x47e, 0x481, 0x485, 0x488,
  0x48c, 0x48f, 0x492, 0x496, 0x499, 0x49c, 0x49f, 0x4a2, 0x4a6, 0x4a9, 0x4ac, 0x4af, 0x4b2, 0x4b5, 0x4b7, 0x4ba,
  0x4bd, 0x4c0, 0x4c3, 0x4c5, 0x4c8, 0x4cb, 0x4cd, 0x4d0, 0x4d2, 0x4d5, 0x4d7, 0x4d9, 0x4dc, 0x4de, 0x4e0, 0x4e3,
  0x4e5, 0x4e7, 0x4e9, 0x4eb, 0x4ed, 0x4ef, 0x4f1, 0x4f3, 0x4f5, 0x4f6, 0x4f8, 0x4fa, 0x4fb, 0x4fd, 0x4ff, 0x500,
  0x502, 0x503, 0x504, 0x506, 0x507, 0x508, 0x50a, 0x50b, 0x50c, 0x50d, 0x50e, 0x50f, 0x510, 0x511, 0x511, 0x512,
  0x513, 0x514, 0x514, 0x515, 0x516, 0x516, 0x517, 0x517, 0x517, 0x518, 0x518, 0x518, 0x518, 0x518, 0x519, 0x519
};

/* The menu scores use the upper octaves. The driver stretches
 * pitches above note 52 by one extra fraction per semitone. */
static unsigned pitch(unsigned note, unsigned tune, unsigned tuning) {
  if(note >= 72) return 0;
  unsigned i = note%12;
  unsigned fraction = tune + (note > 52 ? note-52 : 0);
  unsigned value = effect_scale[i]+(effect_scale[i+1]-effect_scale[i])*fraction/256;
  value >>= 5-note/12;
  return (value*tuning/256)&0x3fff;
}

static int interpolate(const int16_t *p, unsigned f) {
  int value = (p[0]*gaussian[255-f]>>11) + (p[1]*gaussian[511-f]>>11)
            + (p[2]*gaussian[256+f]>>11);
  value = (int16_t)value + (p[3]*gaussian[f]>>11);
  if(value < -32768) return -32768;
  if(value > 32767) return 32766;
  return value & ~1;
}

/* Nominal effect tempo is 75 ticks per second. The original CPU
 * schedules key changes within a tick according to driver load. */
static unsigned frames(unsigned ticks) {
  return ticks*SOUND_RATE/75;
}

/* In the coastal battle the driver advances about 70 score ticks per
 * second. A loop command consumes a tick before restarting its tail. */
static unsigned beam_time(unsigned ticks) {
  return ticks*SOUND_RATE/70;
}

typedef struct {
  unsigned note, tuning, tune;
  const SoundEvent *slide;
} PitchSlide;

static unsigned beam_step(const PitchSlide *bend, unsigned frame) {
  const SoundEvent *slide = bend->slide;
  unsigned tick = frame*70/SOUND_RATE;
  int value = bend->note*256+bend->tune;
  if(slide && slide->b && tick > slide->a) {
    unsigned elapsed = tick-slide->a;
    if(elapsed > slide->b) elapsed = slide->b;
    int change = (int)slide->c-(int)bend->note;
    value += change*256*(int)elapsed/slide->b;
  }
  return pitch(value/256,value%256,bend->tuning);
}

static void play_note(int16_t *output, unsigned length, unsigned step,
                      unsigned volume, unsigned sustainPeriod, unsigned start, SampleVoice voice,
                      const PitchSlide *bend) {
  int16_t samples[BRR_FRAMES*2];
  if(!play_sample_block(&voice,samples) ||
     !play_sample_block(&voice,samples+BRR_FRAMES)) return;
  unsigned phase = 0;
  /* Use the sustain clock phase observed when cueing after 100 ms
   * of idle time. A live sound driver shares this clock with music. */
  unsigned phaseOffset = sustainPeriod == 160 ? 87 : 31;
  int gain = 1024;
  for(unsigned i = 0; i < length; i++) {
    if(phase >= (BRR_FRAMES<<12)) {
      phase -= BRR_FRAMES<<12;
      for(unsigned j = 0; j < BRR_FRAMES; j++) samples[j] = samples[BRR_FRAMES+j];
      if(!play_sample_block(&voice,samples+BRR_FRAMES)) return;
    }
    int sample = interpolate(samples+(phase>>12),(phase>>4)&255);
    output[i] = (((sample*gain>>11)&~1)*(int)volume)>>7;
    phase += bend ? beam_step(bend,i) : step;
    if(!i) gain = 2047;
    else if(i == 1) gain = 2039;
    else if(!bend && i+frames(1) >= length) gain = gain > 8 ? gain-8 : 0;
    else if(sustainPeriod && (start+i+phaseOffset)%sustainPeriod == 0) gain -= (gain+255)/256;
  }
}

/* Combat uses the battle song's percussion base. Drums 0..2
 * are recordings, and the following sixteen are noise presets.
 * All noise voices share one clock and one 15-bit shift register. */
enum { BATTLE_DRUM_BASE = 11, HIT_FRAMES = 34*SOUND_RATE/75 };

typedef struct {
  uint16_t bits;
  unsigned period;
} Noise;

static int noise_sample(Noise *noise, unsigned clock) {
  int sample = (int16_t)(noise->bits*2);
  if(clock%noise->period == 0) {
    unsigned feedback = (noise->bits ^ (noise->bits>>1))&1;
    noise->bits = (noise->bits>>1) | (feedback<<14);
  }
  return sample;
}

static unsigned noise_period(unsigned preset) {
  static const uint16_t periods[] = {
    256,192,160,128,96,80,64,48,40,32,24,20,16,12,10,8,6,5,4,3,2,1
  };
  return periods[noise_rates[preset]-10];
}

static void charge(SoundClip *clip) {
  EffectCursor cursor = {.part=effect_part(1,CUE_SHOCK_CHARGE,0)};
  uint32_t tick;
  unsigned volume = 0;
  const SoundEvent *event;
  while((event = next_effect_event(&cursor,&tick))) {
    if(event->action == SOUND_VOLUME) volume = event->a;
    if(event->action != SOUND_DRUM) continue;
    unsigned preset = BATTLE_DRUM_BASE+event->a-BANK_SAMPLES;
    if(preset >= 16) return;
    Noise noise = {0x4000,noise_period(preset)};
    int level = effect_level(volume,cursor.velocity,10);
    /* The loop retriggers every two ticks until the defender arrives.
     * Restart the envelope but keep the noise generator running. */
    clip->frames = 153*SOUND_RATE/60;
    for(unsigned i = 0; i < clip->frames; i++) {
      unsigned age = i%frames(2*cursor.duration);
      int gain = age < 5 ? 0 : age == 5 ? 1024 : 2047;
      clip->pcm[i] = (((noise_sample(&noise,i)*gain>>11)&~1)*level)>>7;
    }
    return;
  }
}

typedef struct {
  EffectCursor cursor;
  unsigned start, next, volume, fadeStart, fadeDuration, instrument;
  int level;
  unsigned period;
  bool finished;
} ImpactPart;

static void begin_impact_note(ImpactPart *part, int16_t *tone, unsigned now) {
  uint32_t tick;
  const SoundEvent *event;
  part->period = 0;
  while((event = next_effect_event(&part->cursor,&tick))) {
    if(event->action == SOUND_INSTRUMENT) part->instrument = event->a;
    if(event->action == SOUND_VOLUME) part->volume = event->a;
    if(event->action == SOUND_FADE) {
      part->fadeStart = tick;
      part->fadeDuration = event->a;
    }
    if(event->action == SOUND_REST) break;
    if(event->action != SOUND_NOTE && event->action != SOUND_DRUM) continue;
    unsigned volume = part->volume;
    if(part->fadeDuration) {
      unsigned elapsed = tick-part->fadeStart+1;
      volume = elapsed >= part->fadeDuration ? 0 :
               volume*(part->fadeDuration-elapsed)/part->fadeDuration;
    }
    part->level = effect_level(volume,part->cursor.velocity,10);
    part->start = now;
    part->next = now+frames(part->cursor.duration);
    if(part->next > HIT_FRAMES) part->next = HIT_FRAMES;
    if(event->action == SOUND_DRUM) {
      unsigned slot = BATTLE_DRUM_BASE+event->a;
      if(slot >= BANK_SAMPLES) {
        if(slot-BANK_SAMPLES >= 16) break;
        part->period = noise_period(slot-BANK_SAMPLES);
      } else {
        const Instrument *sample = &instruments[1][slot];
        for(unsigned i = 0; i < part->next-now && i+3 < sample->blocks*BRR_FRAMES; i++)
          tone[now+i] = (((interpolate(sample->pcm+i,0)*2039>>11)&~1)*part->level)>>7;
      }
    } else if(event->a) {
      /* The low descending notes on voice 7 share instrument 7.
       * The final note has zero playback speed. */
      if(part->instrument >= BANK_SAMPLES) break;
      const Instrument *sound = &instruments[1][part->instrument];
      SampleVoice voice;
      uint8_t encoded[2048];
      if(!encode_sample(sound,encoded,sizeof encoded) ||
         !start_sample(&voice,sound,encoded,sizeof encoded)) break;
      const EffectCursor *cursor = &part->cursor;
      const SoundEvent *next = cursor->next < cursor->part->count ?
                               cursor->part->events+cursor->next : NULL;
      PitchSlide bend = {event->a,sound->tuning,0,next};
      play_note(tone+now,part->next-now,pitch(event->a,0,sound->tuning),
                part->level,0,now,voice,next && next->action == SOUND_SLIDE ? &bend : NULL);
    }
    return;
  }
  part->finished = true;
}

/* Effect 8 starts on voices 7 and 6. One video frame later the game
 * overlays effect 29 on voice 5. The latest noise command sets the
 * frequency used by all active noise voices. */
static void impact(SoundClip *clip, SoundCue cue) {
  ImpactPart parts[3] = {{.cursor.part=effect_part(1,cue,0)}};
  unsigned voices = 1;
  if(cue == CUE_SHOCK_HIT) {
    parts[1].cursor.part = effect_part(1,cue,1);
    parts[2].cursor.part = effect_part(1,CUE_HEAVY_STRIKE,0);
    parts[2].next = SOUND_RATE/60;
    voices = 3;
  }
  int16_t tones[3][HIT_FRAMES] = {{0}};
  Noise noise = {0x4000,1};
  for(unsigned i = 0; i < HIT_FRAMES; i++) {
    int sum = 0;
    for(unsigned v = 0; v < voices; v++) {
      ImpactPart *part = parts+v;
      if(!part->finished && i == part->next) {
        begin_impact_note(part,tones[v],i);
        if(part->period) noise.period = part->period;
      }
      if(voices == 1 && part->finished) {
        clip->frames = i;
        return;
      }
      sum += tones[v][i];
    }
    int sample = noise_sample(&noise,i);
    for(unsigned v = 0; v < voices; v++) {
      ImpactPart *part = parts+v;
      if(!part->period) continue;
      unsigned age = i-part->start;
      int gain = age < 5 ? 0 : age == 5 ? 1024 : 2047;
      if(!part->cursor.gate && age >= frames(1))
        gain = age-frames(1) < 256 ? 2047-8*(int)(age-frames(1)) : 0;
      sum += (((sample*gain>>11)&~1)*part->level)>>7;
    }
    clip->pcm[i] = sum < -32768 ? -32768 : sum > 32767 ? 32767 : sum;
  }
  clip->frames = HIT_FRAMES;
}

/* The orb and beam share the same sampled instrument. Render the
 * rising and falling slides from the score, including partial notes
 * cut short by the stop commands on frames 4751 and 4915. */
static void beam_melody(SoundClip *clip, SoundCue cue) {
  EffectCursor cursor = {.part=effect_part(1,cue,cue == CUE_DEFLECT)};
  unsigned tune = 0, fade = 0, target = 0;
  const Instrument *sound = NULL;
  SampleVoice voice;
  uint8_t encoded[2048];
  unsigned volume = 0, offset = 0;
  uint32_t tick;
  const SoundEvent *event;
  while((event = next_effect_event(&cursor,&tick))) {
    if(event->action == SOUND_INSTRUMENT) {
      if(event->a >= BANK_SAMPLES) return;
      sound = &instruments[1][event->a];
      if(!encode_sample(sound,encoded,sizeof encoded) ||
         !start_sample(&voice,sound,encoded,sizeof encoded)) return;
    }
    if(event->action == SOUND_VOLUME) volume = event->a;
    if(event->action == SOUND_TUNE) tune = event->a;
    if(event->action == SOUND_FADE) {
      fade = beam_time(event->a);
      target = event->b;
    }
    if(event->action != SOUND_NOTE || !sound) continue;
    unsigned start = beam_time(tick+offset);
    if(start >= clip->frames) break;
    const SoundEvent *next = cursor.next < cursor.part->count ?
                             cursor.part->events+cursor.next : NULL;
    PitchSlide bend = {event->a,sound->tuning,tune,
                       next && next->action == SOUND_SLIDE ? next : NULL};
    if(next && next->action == SOUND_LOOP) offset++;
    unsigned end = beam_time(cursor.tick+offset);
    if(end > clip->frames) end = clip->frames;
    unsigned gain = effect_level(fade ? target : volume,cursor.velocity,10);
    play_note(clip->pcm+start,end-start,0,gain,0,start,voice,&bend);
    if(fade && gain) {
      for(unsigned i = start; i < end && i-start < fade; i++) {
        unsigned age = i-start;
        unsigned level = (volume*(fade-age)+target*age)/fade;
        clip->pcm[i] = clip->pcm[i]*(int)effect_level(level,cursor.velocity,10)/(int)gain;
      }
    }
  }
}

/* Beam flight adds a second voice to the melody. The explosion uses
 * the same noise presets and sustains the last drum across two ties. */
static void beam_noise(SoundClip *clip, SoundCue cue) {
  unsigned voice = cue == CUE_BEAM_FLIGHT || cue == CUE_BARRAGE_CAST;
  EffectCursor cursor = {.part=effect_part(1,cue,voice)};
  unsigned pan = 10;
  Noise noise = {0x4000,1};
  unsigned volume = 0, offset = 0, fade = 0, origin = 0;
  uint32_t tick;
  const SoundEvent *event;
  while((event = next_effect_event(&cursor,&tick))) {
    if(event->action == SOUND_VOLUME) volume = event->a;
    if(event->action == SOUND_FADE) {
      fade = beam_time(event->a);
      origin = beam_time(tick);
    }
    if(event->action == SOUND_PAN) pan = event->a;
    if(event->action != SOUND_DRUM && event->action != SOUND_TIE) continue;
    unsigned start = beam_time(tick+offset);
    if(start >= clip->frames) break;
    if(event->action == SOUND_DRUM) {
      unsigned preset = BATTLE_DRUM_BASE+event->a-BANK_SAMPLES;
      if(preset >= 16) return;
      noise.period = noise_period(preset);
    }
    if(cursor.next < cursor.part->count &&
       cursor.part->events[cursor.next].action == SOUND_LOOP) offset++;
    unsigned end = beam_time(cursor.tick+offset);
    if(end > clip->frames) end = clip->frames;
    for(unsigned i = start; i < end; i++) {
      unsigned level = volume;
      if(fade) level = i-origin < fade ? volume*(fade-(i-origin))/fade : 0;
      /* Downmix the original left and right levels for the mono host. */
      int gain = (effect_level(level,cursor.velocity,pan)+
                  effect_level(level,cursor.velocity,20-pan))/2;
      if(cue == CUE_SOLAR_FLARE && end-i <= beam_time(2)) {
        unsigned release = beam_time(2)-(end-i);
        gain = release >= 256 ? 0 : gain*(256-(int)release)/256;
      }
      int mixed = clip->pcm[i]+((noise_sample(&noise,i)*gain)>>7);
      clip->pcm[i] = mixed < -32768 ? -32768 : mixed > 32767 ? 32767 : mixed;
    }
  }
}

void render_sound(SoundClip *clip, unsigned bank, SoundCue cue) {
  clip->frames = 0;
  if(bank == 1) {
    /* Bound looping scores by the longest interval before the game
     * replaces or stops them. Finite scores end on their last beat. */
    switch(cue) {
      case CUE_BEAM_ORB: clip->frames = 66*SOUND_RATE/60; break;
      case CUE_BEAM_FLIGHT: clip->frames = 161*SOUND_RATE/60; break;
      case CUE_BEAM_HIT: clip->frames = beam_time(288); break;
      case CUE_BARRAGE_CAST: clip->frames = beam_time(192); break;
      case CUE_BARRAGE_FLIGHT: clip->frames = 119*SOUND_RATE/60; break;
      case CUE_DEFLECT: clip->frames = beam_time(192); break;
      case CUE_DODGE: clip->frames = beam_time(30); break;
      case CUE_SOLAR_FLARE: clip->frames = beam_time(115); break;
      default: break;
    }
    if(clip->frames) {
      memset(clip->pcm,0,clip->frames*sizeof *clip->pcm);
      if(cue == CUE_BEAM_ORB || cue == CUE_BEAM_FLIGHT ||
         cue == CUE_DODGE || cue == CUE_DEFLECT) beam_melody(clip,cue);
      if(cue != CUE_BEAM_ORB && cue != CUE_DODGE) beam_noise(clip,cue);
      return;
    }
  }
  if(bank == 1 && cue == CUE_SHOCK_CHARGE) {
    charge(clip);
    return;
  }
  if(bank == 1 && (cue == CUE_SHOCK_HIT || cue == CUE_STRIKE || cue == CUE_HEAVY_STRIKE)) {
    impact(clip,cue);
    return;
  }
  /* Bank B uses slot 3 for a looping battle effect. */
  if(bank >= SAMPLE_BANKS || cue <= CUE_SILENT || cue > CUE_RESCUE ||
     (cue == CUE_RESCUE && bank)) return;
  EffectCursor cursor = {.part=effect_part(bank,cue,0)};
  uint8_t encoded[2048];
  SampleVoice voice = {0};
  const Instrument *sound = NULL;
  /* The lower opening octave costs an extra shift. In the isolated
   * cue trace this moves key-on to the next two-frame boundary. */
  unsigned clockOffset = cue == CUE_RESCUE ? 2 : 0;
  unsigned tune = 0, volume = 0;
  const SoundEvent *event;
  uint32_t start;
  while((event = next_effect_event(&cursor,&start))) {
    switch(event->action) {
      case SOUND_INSTRUMENT:
        if(event->a >= BANK_SAMPLES) return;
        sound = &instruments[bank][event->a];
        if(!encode_sample(sound,encoded,sizeof encoded) ||
           !start_sample(&voice,sound,encoded,sizeof encoded)) return;
        break;
      case SOUND_VOLUME: volume = event->a; break;
      case SOUND_TUNE: tune = event->a; break;
      case SOUND_NOTE: {
        unsigned end = frames(cursor.tick);
        if(!sound || end > CLIP_CAPACITY || frames(start) != clip->frames) return;
        play_note(clip->pcm+clip->frames,end-clip->frames,
                  pitch(event->a,tune,sound->tuning),effect_level(volume,cursor.velocity,10),
                  sound->envelope == 0xec ? 160 : 96,clip->frames+clockOffset,voice,NULL);
        clip->frames = end;
        break;
      }
      default: break;
    }
  }
}
