#include "field_audio.h"
#include <string.h>

typedef struct { unsigned bank, number; } Track;
enum { FIELD_BANK, BATTLE_BANK };

/* $00:8D4E selects a room theme from the surrounding region. Rooms
 * have their own layouts, so look up the outdoor side of the door. */
static BattleField region(const FieldGame *game) {
  unsigned map = game->objects.map;
  Arrival outside;
  if(game->building >= 0 && building_return(&outside,game->building)) map = outside.map;
  return map < MAP_COUNT ? battleFields[map] : EARTH_FIELD;
}

static Track soundtrack(const FieldGame *game) {
  switch(game->opening) {
    case TITLE_RECAP:
      /* The music stops before the last columns disappear. */
      if(game->openingTick >= 3312) return (Track){0};
      return (Track){FIELD_BANK,1};
    case GAME_OVER: return (Track){FIELD_BANK,6};
    case CLOUD_FLIGHT: case TITLE_SCREEN: return (Track){FIELD_BANK,1};
    case RADITZ_ARRIVES: case OPENING_STORY: case RADITZ_DEPARTS:
      return (Track){FIELD_BANK,2};
    case PLAYING: break;
  }
  if(game->ending) return (Track){0};
  if(game->returnFrame && game->returnFrame < MAP_RELOAD_FRAMES) return (Track){0};
  /* $00:967E switches to bank B. Ki training ($60) selects track 7,
   * while a trainer battle uses the standard battle theme. */
  if(game->event.active && game->talk.visible && game->training.travelMode == 16) {
    if(game->event.cursor.event == 79) return (Track){BATTLE_BANK,7};
    if(game->event.cursor.event == 75) return (Track){BATTLE_BANK,1};
  }
  const FieldBattle *battle = &game->battle;
  if(battle->encounter.phase != NO_BATTLE && !game->event.intro.active) {
    if(battle->arrival.active && battle->arrival.tick < ENCOUNTER_SKY-1)
      return (Track){FIELD_BANK,13};
    /* Damage is resolved before the attack animation. Wait for the
     * visible victory sequence before replacing the battle theme. */
    if(battle->victory.count) return (Track){BATTLE_BANK,2};
    /* $00:9037 tests the scripted event before the environment. */
    if(game->event.active && game->event.cursor.event == 64) return (Track){BATTLE_BANK,6};
    return (Track){BATTLE_BANK,region(game) == KAI_FIELD ? 7 : 1};
  }

  BattleField field = region(game);
  if(game->building >= 0)
    return (Track){FIELD_BANK,field == NAMEK_FIELD || field == NAMEK_INTERIOR ? 10 : 4};
  switch(field) {
    case NO_FIELD: case NAMEK_INTERIOR: return (Track){FIELD_BANK,7};
    case KAI_FIELD: return (Track){FIELD_BANK,9};
    case NAMEK_FIELD: return (Track){FIELD_BANK,12};
    default: return (Track){FIELD_BANK,3};
  }
}

void mix_field_audio(FieldAudio *audio, const FieldGame *game) {
  Track track = soundtrack(game);
  if(track.number != audio->track || track.bank != audio->music.bank) {
    audio->track = track.number;
    if(track.number) start_music(&audio->music,track.bank,track.number);
    else audio->music = (MusicPlayer){0};
  }
  /* The game clock can restart on scene changes. Keep a monotonic
   * audio clock for the rush and its overlapping impact. */
  if(game->soundCue) {
    unsigned bank = game->battle.encounter.phase != NO_BATTLE;
    play_sound(&audio->effects,bank,game->soundCue,audio->frame);
    audio->effectOffset = 0;
    audio->loopEffect = bank == BATTLE_BANK ? game->soundCue == CUE_AWAKENING
                                            : game->soundCue == CUE_SWITCH;
  }
  audio->frame++;
  audio->fraction += SOUND_RATE;
  audio->frames = audio->fraction/60;
  audio->fraction %= 60;

  size_t filled = audio->track ? render_music(&audio->music,audio->pcm,audio->frames) : 0;
  memset(audio->pcm+filled,0,(audio->frames-filled)*sizeof audio->pcm[0]);
  const SoundClip *clip = &audio->effects.output;
  for(unsigned i = 0; i < audio->frames; i++) {
    if(audio->loopEffect && audio->effectOffset == clip->frames) audio->effectOffset = 0;
    int effect = audio->effectOffset < clip->frames ? clip->pcm[audio->effectOffset++] : 0;
    for(unsigned side = 0; side < 2; side++) {
      int sample = audio->pcm[i][side]*3/4+effect;
      audio->pcm[i][side] = sample < -32768 ? -32768 : sample > 32767 ? 32767 : sample;
    }
  }
}
