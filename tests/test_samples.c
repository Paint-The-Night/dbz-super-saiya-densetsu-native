#include "engine/samples.h"
#include "engine/effect_audio.h"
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
  /* Run each Rev 1 bank for 102400 APU cycles before sending the cue.
   * Compare channel 7, after voice volume and before the master mix,
   * from frame 464 up to the first release envelope change. */
  static SoundClip clip;
  render_sound(&clip,1,CUE_FINAL_BLAST);
  CHECK(clip.frames == 392*SOUND_RATE/70);
  unsigned sustained = 0;
  for(unsigned i = 300*SOUND_RATE/70; i < clip.frames; i++) sustained += clip.pcm[i] != 0;
  CHECK(sustained > 1000);
  render_sound(&clip,1,CUE_APE_ROAR);
  CHECK(clip.frames == 138*SOUND_RATE/60);
  for(unsigned frame = 0; frame < 138; frame++) {
    unsigned audible = 0;
    for(unsigned i = frame*SOUND_RATE/60; i < (frame+1)*SOUND_RATE/60; i++)
      audible += clip.pcm[i] != 0;
    CHECK(audible > 100);
  }
  render_sound(&clip,1,CUE_ARMOR_BREAK);
  CHECK(clip.frames == 96*SOUND_RATE/70);
  unsigned fragments = 0;
  for(unsigned i = 0; i < clip.frames; i++) fragments += clip.pcm[i] != 0;
  CHECK(fragments > 1000);
  render_sound(&clip,1,CUE_FORM_CHANGE);
  CHECK(clip.frames == 37*SOUND_RATE/70);
  unsigned echoSamples = 0;
  for(unsigned i = 32*SOUND_RATE/70; i < clip.frames; i++) echoSamples += clip.pcm[i] != 0;
  CHECK(echoSamples > 0);
  render_sound(&clip,1,CUE_DENIED);
  CHECK(clip.frames == 23*SOUND_RATE/75);
  unsigned audibleTail = 0;
  for(unsigned j = 3*SOUND_RATE/75; j < clip.frames; j++) audibleTail += clip.pcm[j] != 0;
  CHECK(audibleTail > 0);
  const SoundCue scanner[] = {CUE_SCAN,CUE_OVERLOAD};
  for(unsigned i = 0; i < 2; i++) {
    render_sound(&clip,0,scanner[i]);
    CHECK(!clip.frames);
    render_sound(&clip,1,scanner[i]);
    CHECK(clip.frames == (8u<<i)*SOUND_RATE/75);
    unsigned release = (4u<<i)*SOUND_RATE/75;
    bool audible = false;
    for(unsigned j = 0; j < release; j++) audible |= clip.pcm[j] != 0;
    CHECK(audible);
    for(unsigned j = release; j < clip.frames; j++) CHECK(!clip.pcm[j]);
  }
  used = 0;
  for(unsigned cue = CUE_MOVE; cue <= CUE_CONFIRM; cue++) {
    for(unsigned bank = 0; bank < SAMPLE_BANKS; bank++) {
      render_sound(&clip,bank,cue);
      CHECK(clip.frames == (cue == CUE_MOVE ? 5120 : 8960));
      for(unsigned j = 0; j < 243; j++) {
        reference[used++] = (uint8_t)clip.pcm[j];
        reference[used++] = (uint16_t)clip.pcm[j]>>8;
      }
      for(unsigned start = 0; start < clip.frames; start += 1280) {
        bool audible = false;
        for(unsigned j = start; j < start+1280; j++) audible |= clip.pcm[j] != 0;
        CHECK(audible);
      }
    }
  }
  dbz_sha256(reference,used,digest);
  CHECK(!strcmp(digest,"78df09357f631321c8a843fb60a9292486cbc7207f0ade517b10f6a8cfe40234"));
  for(unsigned i = 0; i < 2; i++) {
    render_sound(&clip,0,i ? CUE_RADAR_ZOOM : CUE_RADAR);
    CHECK(clip.frames == (i ? 6u : 21u)*SOUND_RATE/75);
    unsigned audible = 0;
    for(unsigned frame = 0; frame < clip.frames; frame++) audible += clip.pcm[frame] != 0;
    CHECK(audible > 100);
  }
  render_sound(&clip,0,CUE_FIELD_BURST);
  CHECK(clip.frames == 192*SOUND_RATE/75);
  unsigned burst = 0;
  for(unsigned j = 0; j < 8*SOUND_RATE/60; j++) burst += clip.pcm[j] != 0;
  CHECK(burst > 1000);
  render_sound(&clip,0,CUE_POD_PASS);
  CHECK(clip.frames == 96*SOUND_RATE/75);
  for(unsigned part = 0; part < 4; part++) {
    unsigned audible = 0;
    for(unsigned i = part*clip.frames/4; i < (part+1)*clip.frames/4; i++)
      audible += clip.pcm[i] != 0;
    CHECK(audible > 1000);
  }
  render_sound(&clip,0,CUE_MACHINE);
  CHECK(clip.frames == 2*SOUND_RATE);
  unsigned motor = 0;
  for(unsigned j = SOUND_RATE/2; j < 2*SOUND_RATE/3; j++) motor += clip.pcm[j] != 0;
  CHECK(motor > 100);
  render_sound(&clip,0,CUE_END_MACHINE);
  CHECK(clip.frames == 0);
  render_sound(&clip,0,CUE_SWITCH);
  CHECK(clip.frames == 30*SOUND_RATE/75 && clip.pcm[0]);
  render_sound(&clip,0,CUE_END_SWITCH);
  CHECK(!clip.frames);
  /* The rescue cue starts at reference frame 466. Compare 32 ms,
   * then check that the silent last beat stays in the score. */
  render_sound(&clip,0,CUE_RESCUE);
  CHECK(clip.frames == 22186);
  for(unsigned i = 0; i < 1024; i++) {
    reference[2*i] = (uint8_t)clip.pcm[i];
    reference[2*i+1] = (uint16_t)clip.pcm[i]>>8;
  }
  dbz_sha256(reference,2048,digest);
  CHECK(!strcmp(digest,"1091c38506ab3062346100c15701bae6b2a76b0b81fb9ef26e60b72c4ed6fb08"));
  for(unsigned i = 44*SOUND_RATE/75; i < clip.frames; i++) CHECK(!clip.pcm[i]);
  render_sound(&clip,1,CUE_RESCUE);
  CHECK(!clip.frames);
  render_sound(&clip,2,CUE_MOVE);
  CHECK(!clip.frames);
  render_sound(&clip,0,CUE_SILENT);
  CHECK(!clip.frames);
  /* The first 1,024 frames of the isolated orb on voice 7, starting
   * at frame 474 in the same Rev 1 driver setup as the menu cues. */
  render_sound(&clip,1,CUE_BEAM_ORB);
  CHECK(clip.frames == 35200);
  for(unsigned i = 0; i < 1024; i++) {
    reference[2*i] = (uint8_t)clip.pcm[i];
    reference[2*i+1] = (uint16_t)clip.pcm[i]>>8;
  }
  dbz_sha256(reference,2048,digest);
  CHECK(!strcmp(digest,"74c5902ff3697f9d52f51b074343e144d565b8a7e085122e24def7079f62bf64"));
  /* Regression fingerprints of the portable mix. The shared noise
   * generator starts at a known phase, independently of music. */
  static const SoundCue cues[] = {
    CUE_SHOCK_CHARGE,CUE_SHOCK_HIT,CUE_BEAM_ORB,CUE_BEAM_FLIGHT,CUE_BEAM_HIT,
    CUE_DODGE,CUE_BARRAGE_FLIGHT,CUE_DEFLECT,CUE_BARRAGE_CAST,CUE_SOLAR_FLARE,
    CUE_STRIKE,CUE_HEAVY_STRIKE,CUE_RUSH,CUE_DIVE,CUE_CRASH
  };
  static const unsigned lengths[] = {81600,14506,35200,85866,131657,
                                     13714,63466,87771,87771,52571,10664,6393,65600,70400,7679};
  static uint8_t mix[2*CLIP_CAPACITY];
  static const char *const mixes[] = {
    "c30a7afc2bddc4e56664353c74acb294088ebdb44268401aad9e4a8625936929",
    "0ccf0afbf8aa5fdd3a217eacd685aa18e4c988e8ce294454aec8db972458f148",
    "597b0b762e912c73a4312a5a855fac1b3404a3445b1ad76f2081429fc6a8dccd",
    "ee01fc06cc207e1eb6932c8153b6c410d1d7c7b04b3a9042a55e3b199435c72f",
    "a147a850be980ff6ef2331a5f148cf34839a8244b63e93bc3d47d26ff81b9337",
    "80785e3dd8249308db5cf2a0b351789ab9868d6cdb96601967b574493ebc9761",
    "efc90e17d5e02402c2e009630061f0a36ffe0ef6c00eb54c9050d5971982bb5d",
    "2d1aeda23385c6534a9a7630dc4850ae14adfc52260ac36d38be22159f0f9492",
    "d64882c881892ca32d78e687d5a71a61b6c4a7afaa771a68cdc4ac88faf9f160",
    "a8c9c0011e0b1bd459130270a1ff34af832e2e8dd5beb2a1e7b573e34b9537b7",
    "94843d89194911558b36dc2ad4a817d6c69ab29f7b001e52b9ae94b4f5fc7a5e",
    "da2dd0625a78c0d13d0a245b1308fef7837beaee195c899a3c71e2371b76c68b",
    "b6e17092508016f275c3016efeb43d15295c970f04030a3ffad0231a71ca92bc",
    "cd9629b02cee15eee16bc9ab5d82c71acb80dcceff300eda363a37f3ebd0900c",
    "33f293c108a67ae6dbcc0ad814ee04faac2e827ac6941a96aea283cb1bc8663f"
  };
  for(unsigned i = 0; i < sizeof cues/sizeof *cues; i++) {
    render_sound(&clip,1,cues[i]);
    CHECK(clip.frames == lengths[i] && clip.frames <= CLIP_CAPACITY);
    for(unsigned j = 0; j < clip.frames; j++) {
      mix[2*j] = (uint8_t)clip.pcm[j];
      mix[2*j+1] = (uint16_t)clip.pcm[j]>>8;
    }
    dbz_sha256(mix,2*clip.frames,digest);
    CHECK(!strcmp(digest,mixes[i]));
  }
  /* A charge misses at age 196. Stop only the rush at age 211. */
  static SoundPlayer player;
  render_sound(&clip,1,CUE_DODGE);
  CHECK(play_sound(&player,1,CUE_RUSH,92)->frames == 65600);
  const SoundClip *mixed = play_sound(&player,1,CUE_DODGE,196);
  CHECK(mixed->frames == clip.frames && memcmp(mixed->pcm,clip.pcm,8000*sizeof(int16_t)));
  const SoundClip *tail = play_sound(&player,1,CUE_END_RUSH,211);
  CHECK(tail->frames == clip.frames-8000);
  CHECK(!memcmp(tail->pcm,clip.pcm+8000,tail->frames*sizeof(int16_t)));
  CHECK(play_sound(&player,1,CUE_RUSH,259)->frames && player.rushing);
  CHECK(!play_sound(&player,1,CUE_END_RUSH,283)->frames);
  play_sound(&player,1,CUE_RUSH,400);
  CHECK(!play_sound(&player,1,CUE_STOP,401)->frames && !player.rushing);
  render_sound(&clip,1,CUE_STOP);
  CHECK(!clip.frames);
  render_sound(&clip,0,CUE_SHOCK_HIT);
  CHECK(!clip.frames);
  int16_t odd[BRR_FRAMES] = {1};
  Instrument invalid = {.pcm=odd,.blocks=1};
  CHECK(!encode_sample(&invalid,packed,sizeof packed));
  invalid.loopBlock = 1;
  CHECK(!start_sample(&(SampleVoice){0},&invalid,packed,sizeof packed));
  return 0;
}
