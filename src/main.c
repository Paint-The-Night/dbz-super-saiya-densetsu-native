#include "battle_check.h"
#include "terrain_check.h"
#include "actor_check.h"
#include "sdl_input.h"
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "snes.h"
#include "native.h"
#include "text_script.h"
#include "i18n.h"
#include "rom.h"
#include "checkpoint.h"

enum { WIDTH=512, HEIGHT=480, PIXEL_BYTES=WIDTH*HEIGHT*4, MAX_EVENTS=4096 };
typedef struct { unsigned start, duration, mask; } InputEvent;
static InputEvent events[MAX_EVENTS];
static unsigned event_count;
static uint8_t pixels[PIXEL_BYTES], reference_pixels[PIXEL_BYTES];
static int16_t samples[2048], reference_samples[2048];
static DbzExecution execution;

static void die(const char *message) { fprintf(stderr,"%s\n",message); exit(1); }
static FILE *open_output(const char *dir,const char *name,const char *mode) {
  char path[4096];
  if(snprintf(path,sizeof(path),"%s/%s",dir,name)>=(int)sizeof(path)) die("Output path too long");
  FILE *f=fopen(path,mode); if(!f) { perror(path);exit(1); } return f;
}
static void write_file(const char *dir,const char *name,const void *data,size_t size) {
  FILE *f=open_output(dir,name,"wb");
  bool ok=fwrite(data,1,size,f)==size;
  if(fclose(f)!=0 || !ok) die("Could not write artifact");
}
static uint64_t hash(const void *data,size_t size) {
  const uint8_t *p=data; uint64_t h=UINT64_C(14695981039346656037);
  for(size_t i=0;i<size;i++) h=(h^p[i])*UINT64_C(1099511628211);
  return h;
}
static void capture(const char *dir,unsigned frame) {
  char path[4096];
  snprintf(path,sizeof(path),"%s/frame-%06u.bmp",dir,frame);
  SDL_Surface *surface=SDL_CreateRGBSurfaceWithFormatFrom(pixels,WIDTH,HEIGHT,32,WIDTH*4,SDL_PIXELFORMAT_RGBX8888);
  if(!surface || SDL_SaveBMP(surface,path)) die(SDL_GetError());
  SDL_FreeSurface(surface);
}
static void read_inputs(const char *path) {
  FILE *f=fopen(path,"r");if(!f) die("Cannot open input replay");
  char line[256];unsigned number=0;
  while(fgets(line,sizeof(line),f)) {
    number++;if(line[0]=='#' || line[0]=='\n' || line[0]=='\r') continue;
    if(event_count==MAX_EVENTS) die("Too many replay events");
    InputEvent *e=&events[event_count];char trailing;
    if(sscanf(line,"%u %u %x %c",&e->start,&e->duration,&e->mask,&trailing)!=3 ||
       !e->start || !e->duration || e->mask>0xfff || e->start+e->duration<e->start) {
      fprintf(stderr,"Invalid input replay line %u\n",number);exit(1);
    }
    event_count++;
  }
  fclose(f);
}
static unsigned replay_mask(unsigned frame) {
  unsigned mask=0;
  for(unsigned i=0;i<event_count;i++) if(frame>=events[i].start && frame-events[i].start<events[i].duration) mask|=events[i].mask;
  return mask;
}
static void battery_load(Snes *s,const char *directory) {
  if(!directory) return;
  char path[4096];snprintf(path,sizeof(path),"%s/dbz-rev1.srm",directory);
  FILE *f=fopen(path,"rb");if(!f) return;
  uint8_t buffer[8193];size_t size=fread(buffer,1,sizeof(buffer),f);fclose(f);
  if(size!=8192 || !snes_loadBattery(s,buffer,(int)size)) die("Battery save has an unexpected format; left unchanged");
}
static void battery_save(Snes *s,const char *directory) {
  if(!directory) return;
  int size=snes_saveBattery(s,NULL); if(size!=8192) die("Unexpected battery size");
  uint8_t data[8192];snes_saveBattery(s,data);
  write_file(directory,"dbz-rev1.srm.tmp",data,sizeof(data));
  char temp[4096],final[4096];
  snprintf(temp,sizeof(temp),"%s/dbz-rev1.srm.tmp",directory);
  snprintf(final,sizeof(final),"%s/dbz-rev1.srm",directory);
  if(rename(temp,final)) die("Could not publish battery save");
}
// Checkpoints bind the machine state and exact audio phase to this ROM.
// Raw final.state artifacts remain available for differential diagnosis.
static void checkpoint_save(const char *dir,const uint8_t *state,int size,uint32_t phase) {
  if(!dbz_checkpoint_save_file(dir,state,size,phase)) die("Could not write checkpoint");
}
static uint32_t checkpoint_load(const char *path,Snes *game,Snes *reference,int size) {
  uint32_t phase=0;
  if(!dbz_checkpoint_load_file(path,game,reference,size,&phase))
    die("Invalid or incompatible checkpoint");
  return phase;
}
static void raw_state_load(const char *path,Snes *game,Snes *reference,int size) {
  FILE *f=fopen(path,"rb");if(!f) die("Cannot open raw state");
  uint8_t *data=malloc((size_t)size);if(!data) die("Raw state allocation failed");
  bool valid=fread(data,1,(size_t)size,f)==(size_t)size && fgetc(f)==EOF && !ferror(f);fclose(f);
  if(!valid || !snes_loadState(game,data,size) || (reference&&!snes_loadState(reference,data,size)))
    die("Invalid or incompatible raw state");
  free(data);
}
static void usage(void) {
  puts("dbz-port --rom GAME.sfc [--headless --frames N] [--verify] [--no-native]\n"
       "         [--lang en|ja] [--inputs replay.txt] [--dump-dir existing-directory] [--capture-every N]\n"
       "         [--save-dir existing-directory] [--load-checkpoint file.dbzstate]\n"
       "         [--load-state raw.state]\n"
       "Controls: arrows, Z/B, X/A, A/Y, S/X, Enter/Start, Right Shift/Select, D/L, C/R.\n"
       "P pauses, Tab accelerates, Escape quits. Only the pinned Japanese Rev 1 ROM is accepted.");
}

int main(int argc,char **argv) {
  const char *rom_path=NULL,*input_path=NULL,*dump_dir=NULL,*save_dir=NULL;
  const char *checkpoint_path=NULL,*state_path=NULL;
  bool headless=false,verify=false,native=true;
  unsigned frame_limit=0,capture_every=300;
  for(int i=1;i<argc;i++) {
    if(!strcmp(argv[i],"--headless")) headless=true;
    else if(!strcmp(argv[i],"--verify")) verify=true;
    else if(!strcmp(argv[i],"--no-native")) native=false;
    else if(!strcmp(argv[i],"--help")) { usage();return 0; }
    else if(i+1<argc && !strcmp(argv[i],"--rom")) rom_path=argv[++i];
    else if(i+1<argc && !strcmp(argv[i],"--inputs")) input_path=argv[++i];
    else if(i+1<argc && !strcmp(argv[i],"--load-checkpoint")) checkpoint_path=argv[++i];
    else if(i+1<argc && !strcmp(argv[i],"--load-state")) state_path=argv[++i];
    else if(i+1<argc && !strcmp(argv[i],"--dump-dir")) dump_dir=argv[++i];
    else if(i+1<argc && !strcmp(argv[i],"--save-dir")) save_dir=argv[++i];
    else if(i+1<argc && !strcmp(argv[i],"--lang")) {
      const char *l=argv[++i];
      if(!strcmp(l,"en")||!strcmp(l,"EN")||!strcmp(l,"english")) dbz_i18n_set(DBZ_LANG_EN);
      else if(!strcmp(l,"ja")||!strcmp(l,"JA")||!strcmp(l,"jp")||!strcmp(l,"japanese")) dbz_i18n_set(DBZ_LANG_JA);
      else die("Invalid --lang (en|ja)");
    } else if(i+1<argc && (!strcmp(argv[i],"--frames") || !strcmp(argv[i],"--capture-every"))) {
      bool frames=!strcmp(argv[i],"--frames");char *end;unsigned long v=strtoul(argv[++i],&end,10);
      if(*end || !v || v>10000000) die("Invalid frame count");
      if(frames) frame_limit=(unsigned)v;else capture_every=(unsigned)v;
    } else if(argv[i][0]!='-' && !rom_path) rom_path=argv[i];
    else { usage();return 1; }
  }
  if(headless && !frame_limit) die("Headless runs require --frames");
  if(input_path) read_inputs(input_path);
  if(SDL_Init(headless ? SDL_INIT_TIMER : SDL_INIT_VIDEO|SDL_INIT_AUDIO|SDL_INIT_TIMER)) die(SDL_GetError());
  char *preferences=SDL_GetPrefPath("GaryPerrigo","DBZNativePort");
  char remembered_rom[4096]={0};
  if(!rom_path && preferences) {
    char p[4096];snprintf(p,sizeof(p),"%slast-rom.txt",preferences);
    FILE *f=fopen(p,"r");if(f) { if(fgets(remembered_rom,sizeof(remembered_rom),f)) {
      remembered_rom[strcspn(remembered_rom,"\r\n")]=0;rom_path=remembered_rom; } fclose(f); }
  }
  SDL_Window *window=NULL;SDL_Renderer *renderer=NULL;SDL_Texture *texture=NULL;
  SDL_AudioDeviceID audio=0;
  if(!headless) {
    window=SDL_CreateWindow("Dragon Ball Z — Native port prototype",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,960,720,SDL_WINDOW_RESIZABLE|SDL_WINDOW_ALLOW_HIGHDPI);
    renderer=SDL_CreateRenderer(window,-1,SDL_RENDERER_ACCELERATED);
    if(!renderer) renderer=SDL_CreateRenderer(window,-1,SDL_RENDERER_SOFTWARE);
    if(!window || !renderer) die(SDL_GetError());
    SDL_RenderSetLogicalSize(renderer,640,480);
    texture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGBX8888,SDL_TEXTUREACCESS_STREAMING,WIDTH,HEIGHT);
    if(!texture) die(SDL_GetError());
    if(!rom_path) {
      SDL_SetWindowTitle(window,"Drop your Japanese Rev 1 ROM here");
      SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION,"Choose game ROM","Drop your original Japanese Rev 1 .sfc file onto this window.",window);
      SDL_Event event;
      while(!rom_path && SDL_WaitEvent(&event)) {
        if(event.type==SDL_QUIT) { SDL_Quit();return 0; }
        if(event.type==SDL_DROPFILE) {
          snprintf(remembered_rom,sizeof(remembered_rom),"%s",event.drop.file);
          SDL_free(event.drop.file);rom_path=remembered_rom;
        }
      }
    }
    SDL_AudioSpec want={0},got={0};want.freq=32040;want.format=AUDIO_S16SYS;want.channels=2;want.samples=1024;
    audio=SDL_OpenAudioDevice(NULL,0,&want,&got,0);
    if(audio) SDL_PauseAudioDevice(audio,0);else fprintf(stderr,"Audio unavailable: %s\n",SDL_GetError());
  }
  if(!rom_path) die("Use --rom to select the original ROM");
  size_t rom_size;uint8_t *rom=dbz_read_rom(rom_path,&rom_size);
  if(!rom) { if(window) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"Unsupported ROM","Use an unmodified Japanese Rev 1 ROM. The original file was not changed.",window);return 1; }
  Snes *game=snes_init(),*reference=verify?snes_init():NULL;
  dbz_text_en_install_leave_vblank_hook(game);
  if(reference) dbz_text_en_install_leave_vblank_hook(reference);
  if(!snes_loadRom(game,rom,(int)rom_size) || (verify&&!snes_loadRom(reference,rom,(int)rom_size))) die("Could not initialize ROM");
  static ActorCheck actors;
  static TerrainCheck terrain;
  static BattleCheck battle;
  if(verify && native) {
    if(!load_actor_assets(&actors.assets)) die("Invalid actor tables");
    load_interactions(&actors.interaction, rom);
    execution.actor_check = &actors;
    execution.terrain_check = &terrain;
    if(!load_battle_assets(&battle.assets)) die("Invalid battle tables");
    execution.battle_check = &battle;
  }
  free(rom);
  if(!headless && !save_dir) save_dir=preferences;
  battery_load(game,save_dir);if(verify) battery_load(reference,save_dir);
  if(!headless && preferences) {
    // Store an absolute path so later app launches do not depend on cwd.
    if(rom_path[0]=='/' || (strlen(rom_path)>2&&rom_path[1]==':')) {
      write_file(preferences,"last-rom.txt",rom_path,strlen(rom_path));
    }
    SDL_SetWindowTitle(window,"Dragon Ball Z — Native port prototype");
  }
  execution.cpu=game->cpu;execution.enabled=native;dbz_set_execution(&execution);
  int state_size=snes_saveState(game,NULL);
  uint32_t sample_phase=0;
  if(checkpoint_path && state_path) die("Choose only one state loader");
  if(checkpoint_path) sample_phase=checkpoint_load(checkpoint_path,game,reference,state_size);
  if(state_path) raw_state_load(state_path,game,reference,state_size);
  uint8_t *state=malloc((size_t)state_size),*reference_state=verify?malloc((size_t)state_size):NULL;
  if(!state || (verify&&!reference_state)) die("State allocation failed");
  snes_saveState(game,state);
  FILE *trace=dump_dir?open_output(dump_dir,"frames.jsonl","w"):NULL;
  const bool trace_reference = verify && getenv("DBZ_TRACE_REFERENCE") != NULL;
  unsigned frame=0,keys=0;bool running=true,paused=false,turbo=false,matched=true;
  /* DBZ_SKIP_SIM: headless mirror of web opening Skip (no WRAM warp). */
  const bool skip_sim = getenv("DBZ_SKIP_SIM") != NULL;
  int skip_arm = skip_sim ? 1 : 0;
  int skip_cooldown = 0, skip_saw_dialogue = 0, skip_past_intro = 0;
  int skip_start_count = 0, overworld_streak = 0, opening_done = 0;
  int skip_pulse_btn = -1, skip_pulse_left = 0;
  uint64_t started=SDL_GetPerformanceCounter(),deadline=started,frequency=SDL_GetPerformanceFrequency();
  uint64_t active_audio=0;
  while(running && (!frame_limit || frame<frame_limit)) {
    SDL_Event e;
    while(SDL_PollEvent(&e)) {
      if(e.type==SDL_QUIT) running=false;
      if(e.type==SDL_KEYDOWN || e.type==SDL_KEYUP) {
        bool down=e.type==SDL_KEYDOWN;int button=key_button(e.key.keysym.sym);
        input_set(&keys, button, down);
        if(e.key.keysym.sym==SDLK_ESCAPE && down) running=false;
        if(e.key.keysym.sym==SDLK_p && down&&!e.key.repeat) paused=!paused;
        if(e.key.keysym.sym==SDLK_TAB) turbo=down;
      }
      if(e.type==SDL_WINDOWEVENT && e.window.event==SDL_WINDOWEVENT_FOCUS_LOST) { keys=0;turbo=false; }
    }
    if(!running) break;
    if(paused) { SDL_Delay(16);deadline=SDL_GetPerformanceCounter();continue; }
    frame++;
    // Recorded game input must be reproducible even while the window is focused.
    unsigned mask=input_path?replay_mask(frame):keys;
    if(skip_sim && skip_arm && !opening_done) {
      mask = 0;
      if(skip_pulse_left > 0 && skip_pulse_btn >= 0) {
        mask = 1u << skip_pulse_btn;
        skip_pulse_left--;
        if(skip_pulse_left == 0) skip_pulse_btn = -1;
      }
    }
    for(int b=0;b<12;b++) { snes_setButtonState(game,1,b,(mask>>b)&1u);if(verify) snes_setButtonState(reference,1,b,(mask>>b)&1u); }
    snes_runFrame(game);
    if(battle.failed) {
      fprintf(stderr,"Battle mismatch at frame %u after %u formations, %u stat checks, %u cards and %u hands\n",
              frame, battle.formations, battle.stats, battle.draws, battle.hands);
      matched=false;
      running=false;
    }
    if(terrain.flight.failed) {
      fprintf(stderr,"Flight mismatch at frame %u after %u animation, %u control and %u encounter checks\n",
              frame, terrain.flight.animations, terrain.flight.controls, terrain.flight.ticks);
      matched=false;
      running=false;
    }
    if(terrain.failed) {
      fprintf(stderr,"Terrain mismatch at frame %u after %u tiles, %u rows, %u columns\n",
              frame, terrain.tiles, terrain.rows, terrain.columns);
      matched=false;
      running=false;
    }
    if(actors.interaction.failed) {
      fprintf(stderr,"Interaction mismatch at frame %u, check %u\n",frame,actors.interaction.checked + actors.interaction.walkerChecked);
      matched=false;
      running=false;
    }
    if(actors.failed) {
      fprintf(stderr,"Actor output mismatch at frame %u, check %u\n", frame, actors.checked + actors.world_checked + actors.walker_checked);
      matched=false;
      running=false;
    }
    if(skip_sim && skip_arm && !opening_done) {
      bool crawl = game->ppu && game->ppu->bgLayer[2].tilemapAdr == 0x7000u &&
                   game->ppu->bgLayer[2].tileAdr == 0x4000u;
      bool title = false;
      if(game->ppu && game->ppu->mode == 1u && !crawl) {
        const BgLayer *bg0 = &game->ppu->bgLayer[0];
        const BgLayer *bg1 = &game->ppu->bgLayer[1];
        const BgLayer *bg2 = &game->ppu->bgLayer[2];
        title = bg0->tileAdr == 0x5000u && bg1->tileAdr == 0x4000u &&
                bg2->tileAdr == 0x2000u && bg0->tilemapAdr == 0x6000u;
      }
      if(game->ram[0x0733] != 0) skip_saw_dialogue = 1;
      uint8_t mode = game->ram[0x0D66], max = game->ram[0x0D64], ui = game->ram[0x0025];
      if(!(title || crawl)) {
        if(skip_saw_dialogue || ui == 7 || mode == 9) skip_past_intro = 1;
      }
      int ow_ready = 0;
      if(!title && !crawl) {
        if(mode == 0 && max == 5 && ui == 1) ow_ready = 1;
        else if(skip_past_intro && mode == 0 && max == 5 && ui != 7 && ui != 9) ow_ready = 1;
      }
      if(ow_ready) {
        skip_pulse_btn = -1; skip_pulse_left = 0;
        if(++overworld_streak >= 12) {
          opening_done = 1; skip_arm = 0;
          fprintf(stderr,
            "SKIP_SIM OK frame=%u mode=%02x max=%02x ui=%02x $0733=%02x $0723=%02x\n",
            frame, mode, max, ui, game->ram[0x0733], game->ram[0x0723]);
        }
      } else {
        overworld_streak = 0;
        if(skip_cooldown > 0) skip_cooldown--;
        else if(skip_pulse_left <= 0) {
          int use_start = 0;
          if(!skip_past_intro) {
            if(title || crawl) use_start = 1;
            else if(!skip_saw_dialogue && skip_start_count < 4) use_start = 1;
          }
          if(use_start) {
            skip_pulse_btn = 3; skip_pulse_left = 4; skip_start_count++; skip_cooldown = 48;
          } else if(ui == 7 || (mode == 9 && max == 0)) {
            skip_pulse_btn = 8; skip_pulse_left = 2; skip_cooldown = 40;
          } else if(ui == 3 || ui == 0x0f) {
            skip_cooldown = 6;
          } else if(skip_past_intro && mode == 0 && ui == 0 && max != 5) {
            skip_pulse_btn = 8; skip_pulse_left = 2; skip_cooldown = 90;
          } else {
            skip_cooldown = 12;
          }
        }
      }
    }
    if(verify) {
      if(trace_reference) { execution.cpu=reference->cpu; execution.enabled=false; }
      snes_runFrame(reference);
      if(trace_reference) { execution.cpu=game->cpu; execution.enabled=native; }
    }
    snes_setPixels(game,pixels);if(verify) snes_setPixels(reference,reference_pixels);
    sample_phase+=320400000;int count=(int)(sample_phase/600988);sample_phase%=600988;
    snes_setSamples(game,samples,count);if(verify) snes_setSamples(reference,reference_samples,count);
    for(int i=0;i<count*2;i++) if(samples[i]) { active_audio++;break; }
    if(snes_saveState(game,state)!=state_size) die("State size changed unexpectedly");
    if(verify) {
      bool state_match=snes_saveState(reference,reference_state)==state_size && !memcmp(state,reference_state,(size_t)state_size);
      bool video_match=!memcmp(pixels,reference_pixels,sizeof(pixels));
      bool audio_match=!memcmp(samples,reference_samples,(size_t)count*4);
      if(!state_match || !video_match || !audio_match) {
        size_t state_diff=(size_t)-1;
        if(!state_match) for(size_t i=0;i<(size_t)state_size;i++) if(state[i]!=reference_state[i]) { state_diff=i; break; }
        fprintf(stderr,"Divergence frame %u: state=%d video=%d audio=%d PC=%02x:%04x state_diff=%lld\n",frame,state_match,video_match,audio_match,game->cpu->k,game->cpu->pc,state_diff==(size_t)-1?-1LL:(long long)state_diff);
        if(dump_dir) { write_file(dump_dir,"divergence-native.state",state,(size_t)state_size);write_file(dump_dir,"divergence-reference.state",reference_state,(size_t)state_size); }
        matched=false;running=false;
      }
    }
    if(trace) fprintf(trace,"{\"frame\":%u,\"input\":%u,\"state_hash\":\"%016" PRIx64 "\",\"video_hash\":\"%016" PRIx64 "\",\"audio_hash\":\"%016" PRIx64 "\",\"pc\":\"%02x:%04x\",\"native_steps\":%" PRIu64 "}\n",frame,mask,hash(state,(size_t)state_size),hash(pixels,sizeof(pixels)),hash(samples,(size_t)count*4),game->cpu->k,game->cpu->pc,execution.native_steps);
    if(dump_dir && (!(frame%capture_every) || (frame_limit&&frame==frame_limit) || !matched)) capture(dump_dir,frame);
    if(!headless) {
      if(audio&&!turbo&&SDL_GetQueuedAudioSize(audio)<(unsigned)count*4*5) SDL_QueueAudio(audio,samples,(unsigned)count*4);
      SDL_UpdateTexture(texture,NULL,pixels,WIDTH*4);SDL_RenderClear(renderer);SDL_RenderCopy(renderer,texture,NULL,NULL);SDL_RenderPresent(renderer);
      deadline+=(uint64_t)((double)frequency/60.0988);
      if(!turbo) { uint64_t now=SDL_GetPerformanceCounter();if(deadline>now) SDL_Delay((uint32_t)((deadline-now)*1000/frequency));else if(now-deadline>frequency/4) deadline=now; }
      else deadline=SDL_GetPerformanceCounter();
    }
  }
  if(trace) fclose(trace);
  if(skip_sim && !opening_done) {
    fprintf(stderr,
      "SKIP_SIM FAIL frame=%u mode=%02x max=%02x ui=%02x $0733=%02x streak=%d\n",
      frame, game->ram[0x0D66], game->ram[0x0D64], game->ram[0x0025],
      game->ram[0x0733], overworld_streak);
  }
  double elapsed=(double)(SDL_GetPerformanceCounter()-started)/(double)frequency;
  FILE *report=dump_dir?open_output(dump_dir,"report.json","w"):stdout;
  fprintf(report,"{\"rom_sha256\":\"%s\",\"frames\":%u,\"verification_enabled\":%s,\"equivalence_passed\":%s,\"elapsed_seconds\":%.3f,\"frames_with_audio\":%" PRIu64 ",",DBZ_ROM_SHA256,frame,verify?"true":"false",verify?(matched?"true":"false"):"null",elapsed,active_audio);
  fprintf(report,"\"actor_checks\":%u,\"actor_occupied\":%u,\"actor_skipped\":%u,",
          actors.checked,actors.occupied,actors.skipped);
  fprintf(report,"\"world_checks\":%u,\"world_skipped\":%u,",
          actors.world_checked,actors.world_skipped);
  fprintf(report,"\"player_card_checks\":%u,", battle.playerDraws);
  fprintf(report,"\"tactics_checks\":%u,", battle.decisions);
  fprintf(report,"\"round_move_checks\":%u,", battle.rounds);
  fprintf(report,"\"enemy_command_checks\":%u,", battle.plans);
  fprintf(report,"\"ki_checks\":%u,\"ki_spent\":%u,", battle.charges, battle.kiSpent);
  fprintf(report,"\"status_checks\":%u,\"lost_turns\":%u,", battle.statusChecks, battle.lostTurns);
  fprintf(report,"\"initiative_checks\":%u,", battle.turns);
  fprintf(report,"\"basic_action_checks\":%u,", battle.basicActions);
  fprintf(report,"\"accuracy_checks\":%u,\"follow_up_checks\":%u,\"counter_checks\":%u,",
          battle.accuracyChecks, battle.followUps, battle.counters);
  fprintf(report,"\"damage_checks\":%u,\"hit_checks\":%u,", battle.rolls, battle.hits);
  fprintf(report,"\"last_defeat_total\":%u,", battle.lastDefeatTotal);
  fprintf(report,"\"reward_start_checks\":%u,\"defeat_checks\":%u,\"experience_checks\":%u,",
          battle.rewardStarts, battle.defeats, battle.awards);
  fprintf(report,"\"hero_creation_checks\":%u,\"new_party_checks\":%u,", battle.recruits, battle.newParties);
  fprintf(report,"\"party_return_checks\":%u,", battle.returns);
  fprintf(report,"\"enemy_backdrop_checks\":%u,", battle.backdrops);
  fprintf(report,"\"enemy_position_checks\":%u,\"enemy_sprite_checks\":%u,",
          battle.positions, battle.compositions);
  fprintf(report,"\"escape_penalty_checks\":%u,", battle.penalties);
  fprintf(report,"\"opening_script_checks\":%u,\"enemy_retreats\":%u,\"escape_checks\":%u,",
          battle.openingScripts, battle.retreats, battle.escapeChecks);
  fprintf(report,"\"battle_opening_checks\":%u,", battle.openings);
  fprintf(report,"\"formation_checks\":%u,\"enemy_stat_checks\":%u,\"enemy_card_checks\":%u,"
          "\"enemy_hand_checks\":%u,\"battle_skipped\":%u,",
          battle.formations, battle.stats, battle.draws, battle.hands, battle.skipped);
  const FlightCheck *flight = &terrain.flight;
  fprintf(report,"\"region_checks\":%u,", flight->regions);
  fprintf(report,"\"flight_animation_checks\":%u,\"flight_control_checks\":%u,\"encounter_checks\":%u,"
          "\"encounters_due\":%u,\"group_checks\":%u,\"pause_checks\":%u,\"flight_skipped\":%u,",
          flight->animations, flight->controls, flight->ticks, flight->due,
          flight->groups, flight->pauses, flight->skipped);
  fprintf(report,"\"field_checks\":%u,", terrain.fields);
  fprintf(report,"\"heading_checks\":%u,\"movement_checks\":%u,\"collision_checks\":%u,",
          terrain.headings, terrain.steps, terrain.collisions);
  fprintf(report,"\"follow_checks\":%u,\"exit_lists\":%u,\"exit_checks\":%u,\"transitions\":%u,",
          terrain.moves, terrain.lists, terrain.attempts, terrain.transitions);
  fprintf(report,"\"tile_checks\":%u,\"row_checks\":%u,\"column_checks\":%u,\"camera_checks\":%u,\"terrain_skipped\":%u,",
          terrain.tiles, terrain.rows, terrain.columns,
          terrain.cameras, terrain.skipped);
  fprintf(report,"\"walker_checks\":%u,\"walker_skipped\":%u,\"contact_checks\":%u,\"contact_skipped\":%u,",
          actors.walker_checked,actors.walker_skipped,actors.interaction.checked,actors.interaction.skipped);
  fprintf(report,"\"walker_contact_checks\":%u,\"walker_contact_skipped\":%u,",
          actors.interaction.walkerChecked, actors.interaction.walkerSkipped);
  dbz_write_execution(report,&execution);fprintf(report,"}\n");
  if(dump_dir) {
    fclose(report);
    FILE *coverage=open_output(dump_dir,"executed-addresses.csv","w");
    fputs("rom_offset,cpu_address,hits\n",coverage);
    for(unsigned i=0;i<0x100000;i++) if(execution.visited[i]) fprintf(coverage,"%06x,%02x:%04x,%u\n",i,i/32768,0x8000+(i%32768),execution.visited[i]);
    fclose(coverage);
    write_file(dump_dir,"final.state",state,(size_t)state_size);
    if(matched) checkpoint_save(dump_dir,state,state_size,sample_phase);
  }
  fprintf(stderr,"Completed %u frames in %.2fs; native steps=%" PRIu64 ", baseline steps=%" PRIu64 "; verification=%s\n",frame,elapsed,execution.native_steps,execution.interpreted_steps,verify?(matched?"PASS":"FAIL"):"off");
  if(matched) battery_save(game,save_dir);
  free(state);free(reference_state);dbz_set_execution(NULL);snes_free(game);if(reference)snes_free(reference);
  if(audio) SDL_CloseAudioDevice(audio);
  SDL_DestroyTexture(texture);SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);
  SDL_free(preferences);SDL_Quit();return matched?0:2;
}
