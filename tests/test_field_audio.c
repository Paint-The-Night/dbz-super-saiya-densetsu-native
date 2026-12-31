#include "field_audio.h"
#include <stdio.h>
#include <string.h>

#define CHECK(x) do { if(!(x)) { fprintf(stderr,"Line %d failed: %s\n",__LINE__,#x); return 1; } } while(0)

static FieldGame game;
static FieldAudio audio;
static SoundClip confirm;

static bool track(unsigned bank, unsigned number) {
  mix_field_audio(&audio,&game);
  return audio.music.bank == bank && audio.track == number;
}

int main(void) {
  game.building = -1;
  game.opening = CLOUD_FLIGHT;
  MusicPlayer reference;
  CHECK(start_music(&reference,0,1));
  unsigned frames = 0;
  for(unsigned i = 0; i < 60; i++) {
    if(i == 20) game.opening = TITLE_SCREEN;
    if(i == 40) game.opening = TITLE_RECAP;
    CHECK(track(0,1));
    int16_t block[AUDIO_BLOCK][2];
    CHECK(audio.frames == (i%3 == 2 ? 534u : 533u));
    CHECK(render_music(&reference,block,audio.frames) == audio.frames);
    for(unsigned j = 0; j < audio.frames; j++)
      for(unsigned side = 0; side < 2; side++)
        CHECK(audio.pcm[j][side] == block[j][side]*3/4);
    frames += audio.frames;
  }
  CHECK(frames == SOUND_RATE);
  game.openingTick = 3312;
  CHECK(track(0,0));
  for(unsigned j = 0; j < audio.frames; j++) CHECK(!audio.pcm[j][0] && !audio.pcm[j][1]);

  /* The confirm effect spans 17 blocks while Raditz's theme plays. */
  game.opening = RADITZ_ARRIVES;
  game.openingTick = 0;
  game.soundCue = CUE_CONFIRM;
  render_sound(&confirm,0,CUE_CONFIRM);
  CHECK(confirm.frames == 8960 && start_music(&reference,0,2));
  unsigned offset = 0;
  while(offset < confirm.frames) {
    CHECK(track(0,2));
    int16_t block[AUDIO_BLOCK][2];
    CHECK(render_music(&reference,block,audio.frames) == audio.frames);
    for(unsigned j = 0; j < audio.frames; j++,offset++) {
      int effect = offset < confirm.frames ? confirm.pcm[offset] : 0;
      for(unsigned side = 0; side < 2; side++) {
        int sum = block[j][side]*3/4+effect;
        CHECK(audio.pcm[j][side] == (sum < -32768 ? -32768 : sum > 32767 ? 32767 : sum));
      }
    }
    game.soundCue = CUE_SILENT;
  }

  game.opening = PLAYING;
  CHECK(track(0,3));
  game.building = 0;
  CHECK(track(0,4));
  game.building = -1;
  game.objects.map = 1;
  CHECK(track(0,9));
  game.objects.map = 9;
  CHECK(track(0,12));
  game.soundCue = CUE_SWITCH;
  CHECK(track(0,12) && audio.loopEffect);
  game.soundCue = CUE_SILENT;
  for(unsigned tick = 0; tick < 60; tick++) {
    CHECK(track(0,12) && audio.loopEffect);
    CHECK(audio.effectOffset <= audio.effects.output.frames);
  }
  game.soundCue = CUE_END_SWITCH;
  CHECK(track(0,12) && !audio.loopEffect && !audio.effects.output.frames);
  game.soundCue = CUE_MACHINE;
  CHECK(track(0,12) && !audio.loopEffect);
  game.soundCue = CUE_SILENT;
  for(unsigned tick = 1; tick < 97; tick++)
    CHECK(track(0,12) && audio.effectOffset < audio.effects.output.frames);
  game.soundCue = CUE_END_MACHINE;
  CHECK(track(0,12) && !audio.effects.output.frames);
  game.soundCue = CUE_SILENT;
  game.objects.map = 8;
  CHECK(track(0,7));
  game.objects.map = 0;

  FieldBattle *b = &game.battle;
  b->encounter.phase = ENTER_COMMANDS;
  b->arrival.active = true;
  for(unsigned t = 0; t < 180; t++) {
    b->arrival.tick = t;
    CHECK(track(0,13));
    if(t > 90) CHECK(audio.music.finished);
  }
  b->arrival.tick = 180;
  CHECK(track(1,1));
  b->arrival.active = false;
  game.event.active = true;
  game.event.cursor.event = 75;
  game.training.travelMode = 16;
  game.event.cursor.awaitingBattle = true;
  CHECK(track(1,1));
  game.event.cursor.awaitingBattle = false;
  b->encounter.phase = NO_BATTLE;
  game.talk.visible = true;
  CHECK(track(1,1));
  game.event.cursor.event = 79;
  CHECK(track(1,7));
  game.talk.visible = false;
  CHECK(track(0,3));
  game.training.travelMode = 0;
  b->encounter.phase = ENTER_COMMANDS;
  game.objects.map = 1;
  CHECK(track(1,7));
  game.event.active = true;
  game.event.cursor.event = 64;
  CHECK(track(1,6));
  game.event.active = false;
  game.objects.map = 0;
  b->encounter.phase = VICTORY;
  b->rushFrames = 50;
  CHECK(track(1,1));
  b->rushFrames = 0;
  b->victory.count = 2;
  CHECK(track(1,2));
  b->victory.count = 0;
  game.soundCue = CUE_AWAKENING;
  for(unsigned i = 0; i < 301; i++) {
    CHECK(track(1,1));
    game.soundCue = CUE_SILENT;
    CHECK(audio.loopEffect && audio.effects.output.frames == 2*SOUND_RATE);
    bool audible = false;
    unsigned length = audio.effects.output.frames;
    for(unsigned j = 0; j < audio.frames; j++)
      audible |= audio.effects.output.pcm[(audio.effectOffset+length-1-j)%length] != 0;
    CHECK(audible);
  }
  game.soundCue = CUE_END_AWAKENING;
  CHECK(track(1,1) && !audio.loopEffect && !audio.effects.output.frames);
  game.soundCue = CUE_FINAL_BLAST;
  CHECK(track(1,1) && !audio.loopEffect && audio.effects.output.frames == 392*SOUND_RATE/70);
  game.soundCue = CUE_STOP;
  CHECK(track(1,1) && !audio.loopEffect && !audio.effects.output.frames);
  game.soundCue = CUE_SILENT;
  b->encounter.phase = NO_BATTLE;
  game.returnFrame = 1;
  CHECK(track(0,0));
  game.returnFrame = MAP_RELOAD_FRAMES;
  CHECK(track(0,3));
  return 0;
}
