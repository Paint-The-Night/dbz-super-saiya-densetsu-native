#include "effect_audio.h"
#include <string.h>
#include "effects.h"
#include "synthesis.h"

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
  unsigned ticksPerSecond;
  const SoundEvent *vibrato;
} PitchSlide;

static unsigned slide_step(const PitchSlide *bend, unsigned frame) {
  const SoundEvent *slide = bend->slide;
  unsigned tick = frame*bend->ticksPerSecond/SOUND_RATE;
  int value = bend->note*256+bend->tune;
  if(slide && slide->b && tick > slide->a) {
    unsigned elapsed = tick-slide->a;
    if(elapsed > slide->b) elapsed = slide->b;
    int change = (int)slide->c-(int)bend->note;
    value += change*256*(int)elapsed/slide->b;
  }
  const SoundEvent *vibrato = bend->vibrato;
  if(vibrato && tick >= vibrato->a) {
    int phase = ((tick-vibrato->a)*vibrato->b)&255;
    int wave = phase < 64 ? phase : phase < 192 ? 128-phase : phase-256;
    value += wave*vibrato->c/64;
  }
  return sample_pitch(value/256,value%256,bend->tuning);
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
    int sample = gaussian_sample(samples+(phase>>12),(phase>>4)&255);
    output[i] = (((sample*gain>>11)&~1)*(int)volume)>>7;
    phase += bend ? slide_step(bend,i) : step;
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
          tone[now+i] = (((gaussian_sample(sample->pcm+i,0)*2039>>11)&~1)*part->level)>>7;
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
      PitchSlide bend = {event->a,sound->tuning,0,next,70,NULL};
      play_note(tone+now,part->next-now,sample_pitch(event->a,0,sound->tuning),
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
  if(cue == CUE_CRASH) {
    parts[1].cursor.part = effect_part(1,cue,1);
    voices = 2;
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
      if(cue != CUE_SHOCK_HIT && parts[0].finished && (voices == 1 || parts[1].finished)) {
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
static void slide_voice(int16_t *pcm, unsigned length, unsigned bank, SoundCue cue, unsigned lane) {
  unsigned (*time_at)(unsigned) = bank ? beam_time : frames;
  EffectCursor cursor = {.part=effect_part(bank,cue,lane)};
  bool flyby = !bank && cue == CUE_POD_PASS;
  unsigned tune = 0, fade = 0, target = 0, pan = 10;
  const SoundEvent *vibrato = NULL;
  const Instrument *sound = NULL;
  SampleVoice voice;
  uint8_t encoded[8192];
  unsigned volume = 0, offset = 0;
  uint32_t tick;
  const SoundEvent *event;
  while((event = next_effect_event(&cursor,&tick))) {
    if(event->action == SOUND_INSTRUMENT) {
      if(event->a >= BANK_SAMPLES) return;
      sound = &instruments[bank][event->a];
      if(!encode_sample(sound,encoded,sizeof encoded) ||
         !start_sample(&voice,sound,encoded,sizeof encoded)) return;
    }
    if(event->action == SOUND_VOLUME) volume = event->a;
    if(event->action == SOUND_TUNE) tune = event->a;
    if(flyby && event->action == SOUND_PAN) pan = event->a;
    if(flyby && event->action == SOUND_VIBRATO) vibrato = event;
    if(event->action == SOUND_FADE) {
      fade = time_at(event->a);
      target = event->b;
    }
    if(event->action != SOUND_NOTE || !sound) continue;
    unsigned start = time_at(tick+offset);
    if(start >= length) break;
    const SoundEvent *next = cursor.next < cursor.part->count ?
                             cursor.part->events+cursor.next : NULL;
    PitchSlide bend = {event->a,sound->tuning,tune,
                       next && next->action == SOUND_SLIDE ? next : NULL,bank ? 70u : 75u,vibrato};
    if(next && next->action == SOUND_LOOP) offset++;
    /* In field cue 14 the fade follows the slide and starts on the tie. */
    if(!bank && next && next->action == SOUND_SLIDE && cursor.next+1 < cursor.part->count) {
      const SoundEvent *tail = next+1;
      if(tail->action == SOUND_FADE) {
        fade = time_at(tail->a);
        target = tail->b;
      }
    }
    /* The last dive note sustains through the tie while fading out. */
    unsigned end = ((!bank && !flyby) || (cue == CUE_DIVE && tick)) ? length : time_at(cursor.tick+offset);
    /* Cue 47 sustains the slide for three ties and fades to
     * silence over the final two ties. */
    if(cue == CUE_FINAL_BLAST) {
      end = length;
      fade = beam_time(192);
      target = 0;
    }
    if(end > length) end = length;
    unsigned gain = effect_level(fade && target > volume ? target : volume,cursor.velocity,10);
    if(flyby) gain = (effect_level(volume,cursor.velocity,pan)+
                      effect_level(volume,cursor.velocity,20-pan))/2;
    play_note(pcm+start,end-start,0,gain,0,start,voice,&bend);
    if(fade && gain) {
      unsigned origin = cue == CUE_FINAL_BLAST ? beam_time(200) : bank ? start : time_at(cursor.tick);
      for(unsigned i = start; i < end; i++) {
        unsigned age = i < origin ? 0 : i-origin < fade ? i-origin : fade;
        unsigned level = (volume*(fade-age)+target*age)/fade;
        pcm[i] = pcm[i]*(int)effect_level(level,cursor.velocity,10)/(int)gain;
      }
      volume = target;
      fade = 0;
    }
  }
}

/* Beam flight adds a second voice to the melody. The explosion uses
 * the same noise presets and sustains the last drum across two ties. */
static void noise_voice(SoundClip *clip, unsigned bank, SoundCue cue) {
  unsigned voice = bank == 0 || cue == CUE_FINAL_BLAST || cue == CUE_BEAM_FLIGHT || cue == CUE_BARRAGE_CAST;
  unsigned (*time_at)(unsigned) = bank ? beam_time : frames;
  EffectCursor cursor = {.part=effect_part(bank,cue,voice)};
  unsigned pan = 10;
  Noise noise = {0x4000,1};
  unsigned volume = 0, offset = 0, fade = 0, origin = 0;
  uint32_t tick;
  const SoundEvent *event;
  while((event = next_effect_event(&cursor,&tick))) {
    if(event->action == SOUND_VOLUME) volume = event->a;
    if(event->action == SOUND_FADE) {
      fade = time_at(event->a);
      origin = time_at(tick);
    }
    if(event->action == SOUND_PAN) pan = event->a;
    if(event->action != SOUND_DRUM && event->action != SOUND_TIE) continue;
    unsigned start = time_at(tick+offset);
    if(start >= clip->frames) break;
    if(event->action == SOUND_DRUM) {
      unsigned preset = BATTLE_DRUM_BASE+event->a-BANK_SAMPLES;
      if(preset >= 16) return;
      noise.period = noise_period(preset);
    }
    if(cursor.next < cursor.part->count &&
       cursor.part->events[cursor.next].action == SOUND_LOOP) offset++;
    unsigned end = time_at(cursor.tick+offset);
    if(end > clip->frames) end = clip->frames;
    for(unsigned i = start; i < end; i++) {
      unsigned level = volume;
      if(fade) level = i-origin < fade ? volume*(fade-(i-origin))/fade : 0;
      /* Downmix the original left and right levels for the mono host. */
      int gain = (effect_level(level,cursor.velocity,pan)+
                  effect_level(level,cursor.velocity,20-pan))/2;
      if(cue == CUE_SOLAR_FLARE && end-i <= time_at(2)) {
        unsigned release = time_at(2)-(end-i);
        gain = release >= 256 ? 0 : gain*(256-(int)release)/256;
      }
      int mixed = clip->pcm[i]+((noise_sample(&noise,i)*gain)>>7);
      clip->pcm[i] = mixed < -32768 ? -32768 : mixed > 32767 ? 32767 : mixed;
    }
  }
}

/* The radar ping has two voices, the second delayed by three ticks.
 * The Scouter uses a single gated tone from the battle bank.
 * Mix the original pan positions down to the player's mono effect bus. */
static void scanner_sound(SoundClip *clip, unsigned bank, SoundCue cue) {
  enum { MAX_FRAMES = 23*SOUND_RATE/75 };
  int16_t part[MAX_FRAMES];
  memset(clip->pcm,0,sizeof part);
  for(unsigned layer = 0; layer < ((cue == CUE_RADAR || cue == CUE_DENIED) ? 2u : 1u); layer++) {
    EffectCursor cursor = {.part=effect_part(bank,cue,layer)};
    unsigned slot = 0, volume = 0, tune = 0, pan = 10;
    uint32_t start;
    const SoundEvent *event;
    while((event = next_effect_event(&cursor,&start))) {
      if(event->action == SOUND_INSTRUMENT) slot = event->a;
      if(event->action == SOUND_VOLUME) volume = event->a;
      if(event->action == SOUND_TUNE) tune = event->a;
      if(event->action == SOUND_PAN) pan = event->a;
      unsigned end = frames(cursor.tick);
      if(end > MAX_FRAMES) return;
      if(end > clip->frames) clip->frames = end;
      if(event->action != SOUND_NOTE && event->action != SOUND_DRUM) continue;
      bool drum = event->action == SOUND_DRUM;
      const Instrument *sound = &instruments[bank][drum ? 11u+event->a : slot];
      SampleVoice voice = {0};
      uint8_t encoded[4096];
      if(!encode_sample(sound,encoded,sizeof encoded) ||
         !start_sample(&voice,sound,encoded,sizeof encoded)) return;
      unsigned from = frames(start);
      /* Gate 2 holds for 127/256 of a beat. Include one release tick. */
      if(cursor.gate == 2) end = frames(start+cursor.duration*127/256+1);
      unsigned level = (effect_level(volume,cursor.velocity,pan) +
                        effect_level(volume,cursor.velocity,20-pan))/2;
      memset(part,0,sizeof part);
      play_note(part,end-from,sample_pitch(drum ? 36 : event->a,tune,sound->tuning),
                level,sound->envelope == 0xec ? 160 : 96,from,voice,NULL);
      for(unsigned i = from; i < end; i++) {
        int mixed = clip->pcm[i]+part[i-from];
        clip->pcm[i] = mixed < -32768 ? -32768 : mixed > 32767 ? 32767 : mixed;
      }
    }
  }
}

/* The cave switch alternates the two noise presets in field cue 18.
 * Render whole cycles so the host can repeat it until command 146. */
static void switch_sound(SoundClip *clip) {
  EffectCursor cursor = {.part=effect_part(0,CUE_SWITCH,0)};
  Noise noise = {0x4000,1};
  unsigned volume = 0, pan = 10;
  uint32_t tick;
  const SoundEvent *event;
  while((event = next_effect_event(&cursor,&tick)) && tick < 30) {
    if(event->action == SOUND_VOLUME) volume = event->a;
    if(event->action == SOUND_PAN) pan = event->a;
    if(event->action != SOUND_DRUM) continue;
    noise.period = noise_period(11+event->a-BANK_SAMPLES);
    unsigned gain = effect_level(volume,cursor.velocity,pan);
    for(unsigned i = frames(tick); i < frames(cursor.tick); i++)
      clip->pcm[i] = (noise_sample(&noise,i)*(int)gain)>>7;
    clip->frames = frames(cursor.tick);
  }
}

/* Field sound 17 sustains two voices. The machine stops after its
 * descent, while the gravity room holds the first tie for 97 frames. */
static void machine_motor(SoundClip *clip) {
  enum { LENGTH = 2*SOUND_RATE };
  int16_t part[LENGTH];
  memset(clip->pcm,0,sizeof part);
  for(unsigned layer = 0; layer < 2; layer++) {
    EffectCursor cursor = {.part=effect_part(0,CUE_MACHINE,layer)};
    unsigned slot = 0, volume = 0, pan = 10, rate = 0, depth = 0;
    uint32_t start;
    const SoundEvent *event;
    while((event = next_effect_event(&cursor,&start))) {
      if(event->action == SOUND_INSTRUMENT) slot = event->a;
      if(event->action == SOUND_VOLUME) volume = event->a;
      if(event->action == SOUND_PAN) pan = event->a;
      if(event->action == SOUND_TREMOLO) {
        rate = event->b;
        depth = event->c;
      }
      if(event->action != SOUND_NOTE) continue;
      const Instrument *sound = &instruments[0][slot];
      SampleVoice voice = {0};
      uint8_t encoded[8192];
      if(!encode_sample(sound,encoded,sizeof encoded) ||
         !start_sample(&voice,sound,encoded,sizeof encoded)) return;
      unsigned level = (effect_level(volume,cursor.velocity,pan)+
                        effect_level(volume,cursor.velocity,20-pan))/2;
      memset(part,0,sizeof part);
      play_note(part,LENGTH,sample_pitch(event->a,0,sound->tuning),level,
                sound->envelope == 0xec ? 160 : 96,0,voice,NULL);
      for(unsigned i = 0; i < LENGTH; i++) {
        /* Approximate the driver's tremolo with a triangle wave. */
        unsigned phase = i*75*rate/SOUND_RATE%256;
        int gain = 256-(phase < 128 ? phase : 255-phase)*depth/128;
        int mixed = clip->pcm[i]+part[i]*gain/256;
        clip->pcm[i] = mixed < -32768 ? -32768 : mixed > 32767 ? 32767 : mixed;
      }
      break;
    }
  }
  clip->frames = LENGTH;
}

void render_sound(SoundClip *clip, unsigned bank, SoundCue cue) {
  if(bank == 0 && cue == CUE_POD_PASS) {
    /* The second voice rests for the last two ticks of the descent. */
    enum { LENGTH = 96*SOUND_RATE/75 };
    int16_t second[LENGTH] = {0};
    clip->frames = LENGTH;
    memset(clip->pcm,0,sizeof second);
    slide_voice(clip->pcm,LENGTH,bank,cue,0);
    slide_voice(second,LENGTH,bank,cue,1);
    for(unsigned i = 0; i < LENGTH; i++) {
      int mixed = clip->pcm[i]+second[i];
      clip->pcm[i] = mixed < -32768 ? -32768 : mixed > 32767 ? 32767 : mixed;
    }
    return;
  }
  if(bank == 0 && cue == CUE_FIELD_BURST) {
    /* A fresh explosion interrupts this tail every eight field frames. */
    clip->frames = frames(192);
    memset(clip->pcm,0,clip->frames*sizeof *clip->pcm);
    slide_voice(clip->pcm,clip->frames,bank,cue,cue == CUE_DEFLECT);
    noise_voice(clip,bank,cue);
    return;
  }
  if(bank == 0 && cue == CUE_SWITCH) {
    switch_sound(clip);
    return;
  }
  if(bank == 0 && cue == CUE_MACHINE) {
    machine_motor(clip);
    return;
  }
  clip->frames = 0;
  if((!bank && (cue == CUE_RADAR || cue == CUE_RADAR_ZOOM)) ||
     (bank == 1 && (cue == CUE_SCAN || cue == CUE_DENIED || cue == CUE_OVERLOAD))) {
    scanner_sound(clip,bank,cue);
    return;
  }
  if(bank == 1) {
    /* Bound looping scores by the longest interval before the game
     * replaces or stops them. Finite scores end on their last beat. */
    switch(cue) {
      /* A whole number of two-tick drum loops. The dialogue can
       * remain open indefinitely, so the host repeats this buffer. */
      case CUE_AWAKENING: clip->frames = beam_time(140); break;
      case CUE_APE_ROAR: clip->frames = APE_ROAR_FRAMES*SOUND_RATE/60; break;
      case CUE_DIVE: clip->frames = beam_time(154); break;
      case CUE_RUSH: clip->frames = 123*SOUND_RATE/60; break;
      case CUE_BEAM_ORB: clip->frames = 66*SOUND_RATE/60; break;
      case CUE_FINAL_BLAST: clip->frames = beam_time(392); break;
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
      if(cue == CUE_DIVE || cue == CUE_BEAM_ORB || cue == CUE_BEAM_FLIGHT ||
         cue == CUE_FINAL_BLAST || cue == CUE_DODGE || cue == CUE_DEFLECT)
        slide_voice(clip->pcm,clip->frames,bank,cue,cue == CUE_DEFLECT);
      if(cue != CUE_DIVE && cue != CUE_BEAM_ORB && cue != CUE_DODGE) noise_voice(clip,bank,cue);
      return;
    }
  }
  if(bank == 1 && cue == CUE_ARMOR_BREAK) {
    /* The first voice fades the noise burst over the sampled drum. */
    ImpactPart drum = {.cursor.part=effect_part(bank,cue,1)};
    clip->frames = beam_time(96);
    memset(clip->pcm,0,clip->frames*sizeof *clip->pcm);
    begin_impact_note(&drum,clip->pcm,0);
    noise_voice(clip,bank,cue);
    return;
  }
  if(bank == 1 && cue == CUE_FORM_CHANGE) {
    /* The softer voice echoes the first five ticks later. */
    int16_t echo[37*SOUND_RATE/70] = {0};
    clip->frames = beam_time(37);
    memset(clip->pcm,0,clip->frames*sizeof *clip->pcm);
    slide_voice(clip->pcm,clip->frames,bank,cue,0);
    slide_voice(echo,clip->frames,bank,cue,1);
    for(unsigned i = 0; i < clip->frames; i++) {
      int sum = clip->pcm[i]+echo[i];
      clip->pcm[i] = sum < -32768 ? -32768 : sum > 32767 ? 32767 : sum;
    }
    return;
  }
  if(bank == 1 && cue == CUE_SHOCK_CHARGE) {
    charge(clip);
    return;
  }
  if(bank == 1 && (cue == CUE_SHOCK_HIT || cue == CUE_CRASH ||
                   cue == CUE_STRIKE || cue == CUE_HEAVY_STRIKE)) {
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
                  sample_pitch(event->a,tune,sound->tuning),effect_level(volume,cursor.velocity,10),
                  sound->envelope == 0xec ? 160 : 96,clip->frames+clockOffset,voice,NULL);
        clip->frames = end;
        break;
      }
      default: break;
    }
  }
}

/* The rush loops underneath one contact or dodge. When it ends,
 * queue just the remaining foreground samples. Both hosts replace
 * their queued buffer on a command, at 60 video frames per second. */
const SoundClip *play_sound(SoundPlayer *player, unsigned bank, SoundCue cue, unsigned frame) {
  SoundClip *out = &player->output;
  unsigned elapsed = frame-player->started;
  unsigned skip = elapsed >= CLIP_CAPACITY/SOUND_RATE*60 ? CLIP_CAPACITY : elapsed*SOUND_RATE/60;
  player->started = frame;
  if(bank == 1 && cue == CUE_END_RUSH) {
    SoundClip *tail = &player->foreground;
    out->frames = tail->frames > skip ? tail->frames-skip : 0;
    if(out->frames) memcpy(out->pcm,tail->pcm+skip,out->frames*sizeof *out->pcm);
    tail->frames = 0;
    player->rushing = false;
  } else if(bank == 1 && player->rushing && skip < out->frames &&
            (cue == CUE_DODGE || cue == CUE_STRIKE || cue == CUE_HEAVY_STRIKE)) {
    SoundClip *hit = &player->foreground;
    render_sound(hit,bank,cue);
    unsigned remaining = out->frames-skip;
    out->frames = hit->frames > remaining ? hit->frames : remaining;
    for(unsigned i = 0; i < out->frames; i++) {
      int mixed = i < remaining ? out->pcm[skip+i] : 0;
      if(i < hit->frames) mixed += hit->pcm[i];
      out->pcm[i] = mixed < -32768 ? -32768 : mixed > 32767 ? 32767 : mixed;
    }
    player->rushing = false;
  } else {
    player->foreground.frames = 0;
    player->rushing = bank == 1 && cue == CUE_RUSH;
    render_sound(out,bank,cue);
  }
  return out;
}
