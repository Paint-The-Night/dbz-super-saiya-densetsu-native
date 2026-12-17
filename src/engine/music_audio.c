#include "music_audio.h"
#include "synthesis.h"

/* Timer 0 divides 8 kHz by 16. The driver adds tempo to an eight-bit
 * counter at each interrupt. At 32 kHz one interrupt spans 64 frames. */
enum { TICK = 64*256 };
static const unsigned gateLength[] = {50,101,127,152,178,203,229,252};

bool start_music(MusicPlayer *player, unsigned bank, unsigned track) {
  if(bank >= SAMPLE_BANKS || !track || track > music_banks[bank].count) return false;
  *player = (MusicPlayer){.cursor.song=music_banks[bank].songs+track-1,
                          .bank=bank,.master=192,.tempo=32,.noise=0x4000,.clock=TICK};
  for(unsigned v = 0; v < MUSIC_VOICES; v++) {
    player->channels[v].volume = 255;
    player->channels[v].pan = 10;
  }
  return true;
}

static void attack(MusicPlayer *player, MusicChannel *ch, SoundEvent e) {
  unsigned slot = e.action == SOUND_DRUM ? player->drumBase+e.a : ch->instrument;
  ch->noise = slot >= BANK_SAMPLES;
  ch->sample = ch->noise ? NULL : &instruments[player->bank][slot];
  ch->note = e.action == SOUND_DRUM ? 36*256 : e.a*256+ch->tuning;
  ch->phase = ch->age = ch->envelope = ch->bendTicks = 0;
}

static void read_channel(MusicPlayer *player, MusicChannel *ch) {
  if(ch->wait) return;
  while(ch->next < ch->voice.count) {
    SoundEvent e = ch->voice.events[ch->next++];
    switch(e.action) {
      case SOUND_BEAT:
        ch->gate = e.b;
        ch->velocity = e.c;
        ch->duration = e.a;
        break;
      case SOUND_TICKS: ch->duration = e.a; break;
      case SOUND_INSTRUMENT: ch->instrument = e.a; break;
      case SOUND_DRUM_BASE: player->drumBase = e.a; break;
      case SOUND_TEMPO: player->tempo = e.a; break;
      case SOUND_MASTER_VOLUME: player->master = e.a; break;
      case SOUND_PAN: ch->pan = e.a; break;
      case SOUND_TUNE: ch->tuning = e.a; break;
      case SOUND_VOLUME: ch->volume = e.a; ch->fadeLength = 0; break;
      case SOUND_FADE:
        ch->fadeStart = ch->volume;
        ch->fadeTarget = e.b;
        ch->fadeLength = e.a;
        ch->fadeAge = 0;
        break;
      case SOUND_VIBRATO:
        ch->vibratoDelay = e.a;
        ch->vibratoRate = e.b;
        ch->vibratoDepth = e.c;
        ch->vibratoFade = 0;
        break;
      case SOUND_VIBRATO_OFF: ch->vibratoDepth = 0; break;
      case SOUND_VIBRATO_FADE: ch->vibratoFade = e.a; break;
      case SOUND_REST: ch->release = 0; ch->wait = ch->duration; return;
      case SOUND_DRUM: case SOUND_NOTE: case SOUND_TIE: {
        if(e.action != SOUND_TIE) attack(player,ch,e);
        ch->wait = ch->duration;
        if(ch->next < ch->voice.count && ch->voice.events[ch->next].action == SOUND_SLIDE) {
          SoundEvent slide = ch->voice.events[ch->next++];
          ch->bendStart = ch->note;
          ch->bendTarget = slide.c*256+ch->tuning;
          ch->bendDelay = slide.a;
          ch->bendTicks = slide.b;
          ch->bendAge = 0;
        }
        unsigned gate = ch->duration*gateLength[ch->gate]/256;
        ch->release = gate ? gate : 1;
        /* A tie after intervening controls keeps the key down. */
        for(size_t i = ch->next; i < ch->voice.count; i++) {
          SoundAction next = ch->voice.events[i].action;
          if(next == SOUND_TIE) ch->release = ch->duration+1;
          if(next <= SOUND_REST) break;
        }
        return;
      }
      default: break;
    }
  }
}

static void tick_channel(MusicChannel *ch, unsigned master) {
  if(ch->fadeAge < ch->fadeLength) {
    unsigned age = ++ch->fadeAge;
    ch->volume = (ch->fadeStart*(ch->fadeLength-age)+ch->fadeTarget*age)/ch->fadeLength;
  }
  if(ch->bendTicks && ch->bendAge++ >= ch->bendDelay) {
    int age = ch->bendAge-ch->bendDelay;
    ch->note = ch->bendStart+(ch->bendTarget-ch->bendStart)*age/(int)ch->bendTicks;
    if(age == (int)ch->bendTicks) ch->bendTicks = 0;
  }
  int note = ch->note;
  if(ch->vibratoDepth && ch->age >= ch->vibratoDelay) {
    unsigned age = ch->age-ch->vibratoDelay;
    int phase = (age*ch->vibratoRate)&255;
    int wave = phase < 64 ? phase : phase < 192 ? 128-phase : phase-256;
    int depth = ch->vibratoDepth;
    if(age < ch->vibratoFade) depth = depth*(int)age/(int)ch->vibratoFade;
    note += wave*depth/64;
  }
  ch->age++;
  if(ch->sample && note >= 0)
    ch->step = sample_pitch(note/256,note%256,ch->sample->tuning);
  unsigned volume = ch->volume*master/255;
  ch->left = effect_level(volume,ch->velocity,ch->pan);
  ch->right = effect_level(volume,ch->velocity,20-ch->pan);
}

static bool advance_music(MusicPlayer *player) {
  for(unsigned v = 0; v < MUSIC_VOICES; v++) {
    MusicChannel *ch = player->channels+v;
    if(ch->wait) ch->wait--;
    if(ch->release) ch->release--;
  }
  MusicChannel *lead = player->channels;
  if(!lead->wait && (lead->next == lead->voice.count ||
      lead->voice.events[lead->next].action == SOUND_END_PHRASE)) {
    const Phrase *phrase = next_phrase(&player->cursor);
    if(!phrase) return false;
    for(unsigned v = 0; v < MUSIC_VOICES; v++) {
      MusicChannel *ch = player->channels+v;
      ch->voice = (*phrase)[v];
      ch->next = ch->wait = 0;
      if(!ch->voice.count) ch->release = 0;
    }
  }
  for(unsigned v = 0; v < MUSIC_VOICES; v++) read_channel(player,player->channels+v);
  for(unsigned v = 0; v < MUSIC_VOICES; v++) tick_channel(player->channels+v,player->master);
  return true;
}

static int voice_sample(MusicChannel *ch, int noise) {
  if(ch->release) ch->envelope = ch->envelope < 1024 ? 1024 : 2047;
  else ch->envelope = ch->envelope > 8 ? ch->envelope-8 : 0;
  if(!ch->envelope) return 0;
  if(ch->noise) return noise*(int)ch->envelope/2048;
  const Instrument *s = ch->sample;
  if(!s) return 0;
  unsigned end = s->blocks*BRR_FRAMES, loop = s->loopBlock*BRR_FRAMES;
  unsigned pos = ch->phase>>12;
  if(pos >= end) {
    if(!loop) return 0;
    ch->phase -= (end-loop)<<12;
    pos = ch->phase>>12;
  }
  int16_t tail[4];
  const int16_t *pcm = s->pcm+pos;
  if(pos+4 > end) {
    for(unsigned i = 0; i < 4; i++)
      tail[i] = pos+i < end ? pcm[i] : loop ? s->pcm[loop+pos+i-end] : 0;
    pcm = tail;
  }
  int value = gaussian_sample(pcm,(ch->phase>>4)&255);
  ch->phase += ch->step;
  return value*(int)ch->envelope/2048;
}

size_t render_music(MusicPlayer *player, int16_t (*stereo)[2], size_t frames) {
  if(player->finished) return 0;
  for(size_t i = 0; i < frames; i++) {
    if(player->clock >= TICK) {
      player->clock -= TICK;
      if(!advance_music(player)) {
        player->finished = true;
        return i;
      }
    }
    player->clock += player->tempo;
    int left = 0, right = 0;
    /* Drum 17 is the only noise instrument in the music banks. */
    if(++player->noiseClock == 2) {
      unsigned n = player->noise;
      player->noise = (n>>1)|(((n^(n>>1))&1)<<14);
      player->noiseClock = 0;
    }
    for(unsigned v = 0; v < MUSIC_VOICES; v++) {
      MusicChannel *ch = player->channels+v;
      int sample = voice_sample(ch,(int16_t)(player->noise<<1));
      left += sample*ch->left/128;
      right += sample*ch->right/128;
    }
    stereo[i][0] = left < -32768 ? -32768 : left > 32767 ? 32767 : left;
    stereo[i][1] = right < -32768 ? -32768 : right > 32767 ? 32767 : right;
  }
  return frames;
}
