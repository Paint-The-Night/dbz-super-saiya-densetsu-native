#include "engine/training_motion.h"
#include "engine/scenery.h"
#include "engine/growth.h"
#include "engine/portraits.h"
#include "engine/battle_screen.h"
#include "engine/impact.h"
#include "engine/names.h"
#include "engine/melee.h"
#include "engine/profiles.h"
#include "engine/save.h"
#include "engine/ending.h"
#include "engine/roster.h"
#include "engine/dialogue.h"
#include "story_assets.h"
#include "engine/encounter.h"
#include "battle_check.h"
#include "native.h"
#include "rom.h"
#include <stdlib.h>
#include <string.h>

static uint8_t *rom, ram[0x5300];
static BattleCheck check;
static Battery cartridge;
/* The original movement code uses the signed Mode 7 multiplier. */
static uint16_t mode7Factor;
static uint32_t mode7Product;
static unsigned dividend, quotient, factor, product, entry, type, first, second;
#define CHECK(expr) do { if(!(expr)) { \
  fprintf(stderr, "entry %06x type %u seeds %u/%u line %d: %s\n", \
          entry, type, first, second, __LINE__, #expr); exit(1); } } while(0)

static uint8_t read_byte(void *bus, uint32_t address) {
  (void)bus;
  unsigned offset = address & 65535;
  if(address >= 0x700000 && address < 0x702000) return cartridge.bytes[offset];
  if(entry == 0x019430 && address >= 0x7e3800 && address < 0x7e3920) return ram[offset];
  if(offset < 8192 || (address >= 0x7e2800 && address < 0x7e2bf0) ||
     (address >= 0x7e4c00 && address <= 0x7e4e20)) return ram[offset];
  if(offset >= 0x2134 && offset <= 0x2136) return mode7Product >> (8*(offset-0x2134));
  if(offset == 0x4214) return quotient;
  if(offset == 0x4215) return quotient >> 8;
  if(offset == 0x4216) return product;
  if(offset == 0x4217) return product >> 8;
  CHECK(offset >= 0x8000 && address < 0x200000);
  return rom[(address >> 16) * 32768 + offset - 32768];
}

static uint8_t scanScroll[8], scanDma[8];
static void write_byte(void *bus, uint32_t address, uint8_t value) {
  (void)bus;
  if(entry == 0x05c468 && address == 0x210b) return;
  if(address >= 0x700000 && address < 0x702000) cartridge.bytes[address & 65535] = value;
  else if(entry == 0x019547 && address >= 0x7e3800 && address < 0x7e3920)
    ram[address & 65535] = value;
  else if(address >= 0x7e2800 && address < 0x7e2bf0) ram[address & 65535] = value;
  else if(entry == 0x01e88f && address >= 0x7e6c00 && address < 0x7e6c08)
    scanScroll[address-0x7e6c00] = value;
  else if(entry == 0x01e88f && address >= 0x4330 && address < 0x4338)
    scanDma[address-0x4330] = value;
  else if((entry == 0x009c67 || entry == 0x01e70d || entry == 0x01af27 || entry == 0x01ae52 ||
           entry == 0x01ace5 || entry == 0x01acee || entry == 0x01acf2 ||
           entry == 0x01b474 || entry == 0x01b35d || entry == 0x01b434 || entry == 0x01b453 ||
           entry == 0x0196d9 || entry == 0x01a66c || entry == 0x01a595 || entry == 0x01a5bd || entry == 0x01a68c || entry == 0x01b348 || entry == 0x01a674 ||
           entry == 0x01a65a || entry == 0x01a63c || entry == 0x01b28f ||
           entry == 0x01904b || entry == 0x01907c ||
           entry == 0x018f4b || entry == 0x01b90f || entry == 0x01b72b || entry == 0x01a77b || entry == 0x0190d4 || entry == 0x019245 ||
           entry == 0x01a808 || entry == 0x01a976 || entry == 0x01a999 || entry == 0x01a9d0) && address >= 0x7e3000 && address < 0x7e3800)
    ram[address & 65535] = value;
  else if(address == 0x7e3132 || address == 0x7e3133) ram[address & 65535] = value;
  else if(address >= 0x7e3a00 && address <= 0x7e3b20) ram[address & 65535] = value;
  else if(address >= 0x7e4000 && address < 0x7e5300) ram[address & 65535] = value;
  else if(address < 8192) ram[address] = value;
  else if(address == 0x2132 && entry == 0x03f612) CHECK(value == 0xe0);
  else if(address == 0x211b) mode7Factor = (mode7Factor>>8) | (value<<8);
  else if(address == 0x211c) mode7Product = (int16_t)mode7Factor * (int8_t)value;
  else if(address == 0x4202) factor = value;
  else if(address == 0x4203) product = factor * value;
  else if(address == 0x4204) dividend = value;
  else if(address == 0x4205) dividend |= 256u * value;
  else if(address == 0x4206) {
    CHECK(value != 0);
    quotient = dividend / value;
    product = dividend % value;
  } else { fprintf(stderr,"unexpected write %x=%x\n",address,value); CHECK(false); }
}

static void idle(void *bus, bool waiting) { (void)bus; (void)waiting; }

static CommandStep prompt;
static bool missingFamily, encounterBlocked;
static unsigned inspectCue;
static void run_with_x(unsigned routine, uint16_t x) {
  entry = routine;
  /* Keep the native stack out of the saved progress page. */
  unsigned stack = routine == 0x03e556 || routine == 0x03e5fc ? 0xfff : 0x1ff;
  Cpu cpu = {.x=x, .read=read_byte, .write=write_byte, .idle=idle, .a=type,
             .k=entry >> 16, .pc=(uint16_t)entry, .sp=stack, .mf=true, .i=true};
  if(entry == 0x059b91 || entry == 0x01e70d || entry == 0x01e88f || entry == 0x05c07b || entry == 0x05c341) cpu.y = x;
  if(entry == 0x01e54b) cpu.y = ram[0x748] + 256u*ram[0x749];
  unsigned limit = routine == 0x039105 || routine == 0x038838 ? 150000 : 40000;
  if(routine == 0x03e70e) limit = 200000;
  for(unsigned i = 0; i < limit; i++) {
    unsigned pc = (cpu.k << 16) | cpu.pc;
    if(entry == 0x05865d && (pc == 0x0586bb || pc == 0x0586c0)) return;
    if(entry == 0x058bfa) {
      if(pc == 0x059c57 || pc == 0x058c21) return;
      if(pc == 0x058c0b) { cpu.pc += 4; continue; } /* Skip counter message. */
    }
    if(entry == 0x058cdd && (pc == 0x058d16 || pc == 0x058d2c)) return;
    if(entry == 0x0592a4) {
      unsigned op = read_byte(NULL,pc);
      if(pc == 0x0592c2 || (op == 0x6b && cpu.sp == stack)) return;
      if(op == 0x22) {
        if(read_byte(NULL,pc+1) == 0xa9 && read_byte(NULL,pc+2) == 0x93)
          inspectCue = 256u+cpu.y;
        cpu.pc += 4;
        continue;
      }
      if(op == 0x20) {
        unsigned target = read_byte(NULL,pc+1) + 256u*read_byte(NULL,pc+2);
        if(target == 0xc779) inspectCue = ram[0xb7] = cpu.a & 255;
        if(target == 0xc779 || target == 0x9886 || target == 0xb045) {
          cpu.pc += 3;
          continue;
        }
      }
    }
    if(entry == 0x05c468) {
      unsigned op = read_byte(NULL,pc);
      if(cpu.sp == stack && op == 0x60) {
        inspectCue = ram[0xb7];
        return;
      }
      if(pc == 0x05c4e2) { inspectCue = 255; return; } /* Stack unwind. */
      /* Run the original dispatch, actor substitutions and both party
       * searches. Bypass display, audio and sprite loading. */
      if(op == 0x22) { cpu.pc += 4; continue; }
      if(op == 0x20) {
        unsigned target = read_byte(NULL,pc+1) + 256u*read_byte(NULL,pc+2);
        if(target == 0xc4c0 || target == 0xb110 || target == 0xb045 ||
           target == 0x9886 || target == 0xc07b) {
          cpu.pc += 3;
          continue;
        }
      }
    }
    if(entry == 0x05c1c8 && cpu.sp == stack && read_byte(NULL,pc) == 0x60) {
      inspectCue = cpu.a & 255;
      return;
    }
    if(entry == 0x05c2e2 && pc == 0x05c314) {
      inspectCue = 1; /* Both shadows requested. */
      return;
    }
    if(entry == 0x05c2b3 && pc == 0x05c418) {
      inspectCue = cpu.x/2;
      cpu.pc += 4; /* Skip the sprite writer, keep the timer update. */
      continue;
    }
    if(entry == 0x05c341 && pc == 0x0085b9) {
      inspectCue = cpu.x/2; /* Stop at the sprite writer. */
      return;
    }
    if(entry == 0x05c41f && pc == 0x05c448) {
      inspectCue = cpu.a & 255;
      cpu.pc += 4; /* Skip the sound driver. */
      continue;
    }
    if(entry == 0x01904b || entry == 0x01907c) {
      if(pc == 0x019077 || pc == 0x0190ac) {
        cpu.pc += 4; /* Skip the VRAM transfer after drawing the hand. */
        continue;
      }
    }
    if(entry == 0x01a77b && pc == 0x01a7ac) return; /* Before the background transfer. */
    if(entry == 0x01a999 && pc == 0x01a9a8) return; /* Cost written. */
    if(entry == 0x019547 && pc == 0x019589) return; /* Record copied, before name redraw. */
    if(entry == 0x019430 && pc == 0x019444) return; /* Order applied, before guest cleanup. */
    if(entry == 0x0196ad && pc == 0x01bead) return;
    if(entry == 0x0197a1 && pc == 0x0485b6) {
      inspectCue = cpu.a & 255;
      return;
    }
    if((entry == 0x05899c || entry == 0x01bd44 || entry == 0x05ac26 || entry == 0x05acde || entry == 0x05a056 || entry == 0x05a0c6) &&
       cpu.sp == stack && read_byte(NULL,pc) == 0x60) return;
    /* Stop before the next attack is chosen on the continue branch. */
    if(entry == 0x059fa8 && pc == 0x05a00a) return;
    if(entry == 0x009535) {
      if(pc == 0x009559) cpu.pc += 4; /* Skip the presentation. */
      if(pc == 0x008000 || pc == 0x008b7a) {
        CHECK(pc == (ram[0x1d8] == 4 ? 0x008b7a : 0x008000));
        return;
      }
    }
    /* The exit state has been written. Stop before the fade. */
    if(entry == 0x058de3 && pc == 0x059863) return;
    if(entry == 0x059f07 && (pc == 0x059fa8 || pc == 0x05a056 || pc == 0x05a0c6)) return;
    if(entry == 0x05860a) {
      if(pc == 0x058651) return;
      if(pc == 0x0593a9) {
        /* The message routine starts by saving Y. Stop before drawing. */
        lakesnes_cpu_runOpcode(&cpu);
        return;
      }
    }
    if(entry == 0x058db2 && (pc == 0x058887 || pc == 0x059c57)) {
      CHECK((pc == 0x058887) == (ram[0x14e4] == 0xef));
      return;
    }
    if(entry == 0x0096a9 && pc == 0x0096e7) return;
    if(entry == 0x02d428 && pc == 0x03f300) return; /* Separate Saiyan arrival check. */
    if(entry == 0x02d289 && (pc == 0x02d2cb || pc == 0x02d2e4)) {
      cpu.pc += 4; /* Skip only the sound request. */
      continue;
    }
    if(pc == 0x038838 && (entry == 0x0390a6 || entry == 0x039105)) {
      /* Count off-list lookups but let the original search finish. */
      unsigned list = ram[0x1a] + 256u*ram[0x1b] + 65536u*ram[0x1c];
      unsigned count = read_byte(NULL, list);
      unsigned row = 1;
      while(row <= count && read_byte(NULL, list+row) != ram[0x10]) row++;
      if(row > count) missingFamily = true;
    }
    if(entry == 0x03fd64 && pc == 0x03e4f4) return; /* Party order ready for loading. */
    if(entry == 0x03f3a1 && pc == 0x0089ac) {
      CHECK(cpu.y == 0xd1);
      ram[0x25] = 1;
      return;
    }
    if(entry == 0x058e3f && pc == 0x058e55) return;
    if((entry == 0x059b91 || entry == 0x05b045 || entry == 0x05c07b || entry == 0x05af89 || entry == 0x05ba04) && cpu.sp == stack && read_byte(NULL, pc) == 0x60) return;
    if(entry == 0x05da9c && (pc == 0x05ca8d || pc == 0x05dd51 || pc == 0x05d8a2)) return;
    if(entry == 0x05dd29 && pc == 0x05ca8d) return;
    if(entry == 0x05ddf4 && cpu.sp == stack && read_byte(NULL,pc) == 0x60) return;
    if((entry == 0x05df60 || entry == 0x05dec3 || entry == 0x05ca90) && pc == 0x059621) {
      inspectCue = cpu.a & 255;
      cpu.pc += 4; /* Observe the cue without running the audio driver. */
      continue;
    }
    if((entry == 0x05df60 || entry == 0x05dec3) && cpu.sp == stack &&
       read_byte(NULL,pc) == 0x60) return;
    if(entry == 0x05ca90) {
      if(i && (pc == entry || (cpu.sp == stack && read_byte(NULL,pc) == 0x60))) return;
      /* Omit window drawing and decimal formatting, retaining the
       * original message ID and the numeric argument. */
      if(pc == 0x05d140) {
        ram[0x14e4] = cpu.y;
        ram[0x14e5] = cpu.y >> 8;
        cpu.pc += 4;
        continue;
      }
      if(pc == 0x05d1cd) {
        inspectCue = ram[0]+256u*ram[1];
        cpu.pc += 4;
        continue;
      }
    }
    if(entry == 0x059327 && pc == 0x0597c9) return;
    if(entry == 0x03b1e3 && pc == 0x03acd7) return;
    if(entry == 0x05b19d && pc == 0x05b1f8) return;
    if(entry == 0x05ae3d && pc == 0x05ae84) return;
    if(entry == 0x05d8db && pc == 0x05ca8d) return;
    if(entry == 0x058560 && pc == 0x058575) return;
    if(entry == 0x05aa2a && pc == 0x05aa84) return;
    if(entry == 0x059c81 && pc == 0x059caf) return;
    /* Stop before the ordinary-action observer or the animation loader. */
    if(entry == 0x05aed7 && (pc == 0x05c98f || pc == 0x05af82 || pc == 0x05af59)) {
      inspectCue = pc == 0x05af59 ? 0 : cpu.a & 255;
      return;
    }
    observe_battle(&check, pc, ram, true, cpu.a, cpu.y);
    if(entry == 0x05af59 && pc == 0x05af84) return;
    if(check.failed) {
      fprintf(stderr, "score %u/%u flags %x/%x effects %x/%x action %x\n",
              ram[16],check.score,ram[0x14c2],check.exchangeFlags,ram[0x14c7],check.effectFlags,ram[0xb7]);
      fprintf(stderr, "damage %u/%u grade %u/%u hp %u/%u defeated %u\n",
              ram[0x14cf]+256u*ram[0x14d0]+65536u*ram[0x14d1],check.roll.damage,
              ram[0x14cd],check.roll.grade,
              ram[check.targetAddress+3]+256u*ram[check.targetAddress+4],
              check.hit.hp,check.hit.defeated);
      fprintf(stderr, "flags %02x/%02x allies %u/%u enemies %u/%u\n",ram[0xea2],check.openingFlags,
              ram[99]+256*ram[100]+65536*ram[101],check.allies,
              ram[103]+256*ram[104]+65536*ram[105],check.enemies);
      fprintf(stderr, "pc %06x card %u/%u/%u expected %u/%u/%u\n",
              pc, ram[0], ram[1], ram[2], check.card.attack, check.card.defense, check.card.suit);
    }
    CHECK(!check.failed && !check.skipped);
    if(entry == 0x01ad04 && pc == 0x01ad2b) return;
    if(entry == 0x019fbc && (pc == 0x01a052 || pc == 0x019f50 || pc == 0x019d4c)) return;
    if(entry == 0x019cfc && pc == 0x019d4c) return;
    if(entry == 0x019ecb && (pc == 0x019fa4 || pc == 0x019f50 || pc == 0x019d4c)) return;
    if(entry == 0x059caf && pc == 0x059d8d) return;
    if(entry == 0x05adc7 && pc == 0x05ae19) return;
    if(entry == 0x019c33 && (pc == 0x019c82 || pc == 0x019cc7)) {
      prompt = pc == 0x019cc7 ? CONFIRM_AUTO :
               (uint8_t)cpu.a == 0x1d ? CHOOSE_TECHNIQUE : CHOOSE_TARGET;
      return;
    }
    if((entry == 0x019d0c || entry == 0x01a0a2) && pc == 0x019d4c) return;
    if(entry == 0x06e88b && pc == 0x06e8b8) return;
    if(entry == 0x05b760 && (pc == 0x05b77c || pc == 0x05b788)) return;
    if(entry == 0x05a46b && (pc == 0x05a483 || pc == 0x05a4a7 || pc == 0x05a4ac)) return;
    if(entry == 0x058fae && pc == 0x058fe1) return;
    if(entry == 0x01a456 && pc == 0x01a480) return; /* Before the story flag check. */
    if(entry == 0x008fb6 && pc == 0x008fbe) return;
    if(entry == 0x01e70d && pc == 0x01f307) cpu.pc += 4; /* Skip VRAM queue setup. */
    if(entry == 0x01ab69 && pc == 0x01ab7e) return;
    if(entry == 0x01e63b && pc == 0x01ddcf) return;
    if(entry == 0x01e69f) {
      if(pc == 0x01e70d) return; /* Before drawing the number. */
      if(pc == 0x01f43c || pc == 0x01e6b9) {
        CHECK((cpu.a&255) == (pc == 0x01f43c ? CUE_OVERLOAD : CUE_SCAN));
        cpu.pc += 4; /* Skip the audio driver. */
      }
    }
    if(entry == 0x01e074 && (pc == 0x01e09c || pc == 0x01e0a6)) return; /* Menu redraw or refusal. */
    if(entry == 0x009222 && pc == 0x00922f) return;
    if(entry == 0x01df13 && pc == 0x01df9a) return; /* Rejection message. */
    if(entry == 0x01f4b6 && pc == 0x01f525) return;
    if(cpu.sp == stack && read_byte(NULL, pc) == 0x6b) {
      if(entry == 0x02d289) encounterBlocked = cpu.c;
      if(entry == 0x0387d6)
        CHECK(cpu.c == can_use_technique(&check.assets.moves[type], ram[0x1e] + 256u*ram[0x1f]));
      return;
    }
    lakesnes_cpu_runOpcode(&cpu);
  }
  CHECK(false);
}

static void run(unsigned routine) {
  run_with_x(routine, 0);
}

static void seed(unsigned a, unsigned b) {
  first = a;
  second = b;
  ram[0x2f] = a;
  ram[0x30] = a >> 8;
  ram[0x31] = b;
  ram[0x32] = b >> 8;
}

static void place(unsigned offset, unsigned power) {
  ram[offset] = 0xc0;
  ram[offset + 7] = power;
  ram[offset + 8] = power >> 8;
  ram[offset + 9] = power >> 16;
}

static void test_enemy_commands(void) {
  for(type = 0; type < REV1_ENEMIES; type++) {
    for(unsigned position = 0; position < 8; position++) {
      for(unsigned ki = 0; ki <= 42; ki++) {
        memset(ram, 0, sizeof ram);
        for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
          uint8_t *p = ram + 0xe00 + 32*i;
          p[0] = i == 4 ? 0 : 0x40;
          p[1] = type;
          p[5] = ki;
          p[18] = 23;
          p[19] = position == 7 ? 255 : position;
          p[22] = i == 1 ? 7 : i == 2 ? 2 : 5;
          p[27] = 2;
        }
        run(0x038f5f);
      }
    }
  }
  CHECK(check.plans == REV1_ENEMIES * 8 * 43);
}

static void test_techniques(void) {
  unsigned cases = 0;
  for(type = 0; type < REV1_ENEMIES; type++) {
    const MoveList *moves = &check.assets.moves[type];
    unsigned row = 0;
    for(unsigned index = 1; index < moves->count; index++) {
      BattleMove move = moves->entries[index];
      if(move.id == 0xff) continue;
      CHECK(technique_index(moves, row) == index);
      for(unsigned flags = 0; flags < 16; flags++) {
        for(unsigned ki = 0; ki <= 42; ki++) {
          memset(ram, 0, sizeof ram);
          CommandMenu menu = {.step=CHOOSE_TECHNIQUE, .cursor=row,
                              .pathZeroSurcharge=flags&1, .move33Selected=flags&2};
          menu.heroes[0] = (CommandHero){.available=true, .moves=moves, .ki=ki,
                                         .path=(flags>>2)&1, .forceAuto=flags&8};
          BattleRound round = {0};
          EnemyParty party = {0};
          party.slots[2].present = true;
          PlayerHand hand = {.cards={{4,2,5}}, .count=1};
          ram[0x145] = 5;
          ram[0x144] = 2;
          ram[0x143] = 4;
          ram[0xe40] = 0x40;
          ram[0xb00] = flags&8 ? 0xd8 : 0xc8;
          ram[0xb01] = type;
          ram[0xb05] = ki;
          ram[0xb1c] = menu.heroes[0].path;
          ram[0xd62] = row;
          ram[0xc36] = (flags&1 ? 128 : 0) | (flags&2 ? 64 : 0);
          run(0x019ecb);
          CHECK(ram[0xb12] == move.id && ram[0xb1f] == index);
          bool accepted = confirm_command(&menu, &round, &hand, &party);
          CHECK(accepted == (ram[0xd69] != 128));
          CHECK(menu.pathZeroSurcharge == !!(ram[0xc36]&128));
          CHECK(menu.move33Selected == !!(ram[0xc36]&64));
          CHECK(menu.move35Selected == !!(ram[0xc37]&128));
          if(!accepted) {
            CHECK(hand.count == 1 && menu.step == CHOOSE_TECHNIQUE);
          } else {
            if(!ram[0xc3a]) {
              CHECK(menu.step == CHOOSE_TARGET && menu.cursor == ram[0x1128]);
              ram[0xd62] = menu.cursor;
              ram[0x47] = 128;
              run(0x019d0c);
              CHECK(confirm_command(&menu, &round, &hand, &party));
            }
            CHECK(!hand.count && menu.step == COMMANDS_DONE && menu.moveIndices[0] == index);
            CHECK(ram[0xb18] == (menu.targets[0] == AUTO_TARGET ? 0x88 : 0x80 + menu.targets[0]));
          }
          cases++;
        }
      }
      row++;
    }
    CHECK(!technique_index(moves, row));
  }
  printf("Technique confirmations: %u\n", cases);
}

static void test_commands(void) {
  for(unsigned mask = 1; mask < 32; mask++) {
    for(unsigned suit = 0; suit < 8; suit++) {
      for(unsigned index = 0; index < HAND_SIZE; index++) {
        memset(ram, 0, sizeof ram);
        EnemyParty party = {0};
        for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
          if(mask & (1u << i)) {
            party.slots[i].present = true;
            ram[0xe00 + 32*i] = 0x40;
          }
        }
        if(suit == 0 && index == 0) {
          for(unsigned target = 0; target <= AUTO_TARGET; target++) {
            ram[0x1418] = target == AUTO_TARGET ? 0x88 : 0x80 + target;
            run(0x05adc7);
            CHECK(ram[0x14c5] == 32 * resolve_target(&party, target));
          }
        }
        CommandMenu menu = {0};
        BattleRound round = {0};
        PlayerHand hand = {.count=HAND_SIZE};
        menu.heroes[0] = (CommandHero){.available=true, .school=2, .forceAuto=index==3};
        ram[0xb00] = index == 3 ? 0xd0 : 0xc0;
        ram[0xb1b] = 2;
        ram[0xb05] = index % 2 ? 100 : 0;
        menu.heroes[0].moves = &check.assets.moves[0];
        menu.heroes[0].ki = ram[0xb05];
        ram[0x1129] = index;
        ram[0x143 + 6*index] = 1 + index;
        ram[0x144 + 6*index] = 6;
        ram[0x145 + 6*index] = suit;
        hand.cards[index] = (BattleCard){1+index, 6, suit};
        start_commands(&menu, &round, &hand);
        CHECK(confirm_command(&menu, &round, &hand, &party));
        menu.cursor = index;
        CHECK(confirm_command(&menu, &round, &hand, &party));
        run(0x019c33);
        CHECK(ram[0xc39] == menu.card * 6);
        CHECK(menu.step == prompt);
        if(prompt == CHOOSE_TECHNIQUE) continue;
        if(menu.step == CHOOSE_TARGET) CHECK(menu.cursor == ram[0x1128]);
        ram[0xd62] = menu.cursor;
        ram[0x47] = 128;
        run(prompt == CONFIRM_AUTO ? 0x01a0a2 : 0x019d0c);
        CHECK(confirm_command(&menu, &round, &hand, &party));
        CHECK(menu.step == COMMANDS_DONE && hand.count == 4);
        CHECK(ram[0xb18] == (menu.targets[0] == AUTO_TARGET ? 0x88 : 0x80 + menu.targets[0]));
        BattleCard card = round.allies[0].card;
        CHECK(ram[0xb14] == card.attack && ram[0xb15] == card.defense && ram[0xb16] == card.suit);
        CHECK(ram[0x140+6*index] == 0x80 && ram[0xc3a] == 1 && ram[0x74b] == 1);
      }
    }
  }
}

static void test_turns(void) {
  /* All occupied subsets, with exact ties and with mixed ranks, ratings
   * and command states. Include spent allies and untouched opponents. */
  for(unsigned mask = 0; mask < (1u << (ALLY_SLOTS + ENEMY_SLOTS)); mask++) {
    for(unsigned mixed = 0; mixed < 2; mixed++) {
      memset(ram, 0, sizeof ram);
      seed(mask, 0x2323);
      for(unsigned i = 0; i < ALLY_SLOTS + ENEMY_SLOTS; i++) {
        bool ally = i < ALLY_SLOTS;
        uint8_t *p = ram + (ally ? 0xb00 + 32*i : 0xe00 + 32*(i-ALLY_SLOTS));
        p[0] = mask & (1u << i) ? 0xc0 : 0x80;
        p[14] = mixed ? (mask+i) % 13 : 5;
        p[20] = mixed ? 1 + (mask >> i) % 3 : 2;
        p[21] = mixed ? 1 + (mask+i) % 2 : 3;
        p[24] = mixed ? (uint8_t)(mask + 37*i) : (ally ? 0x88 : 0);
      }
      run(0x05b20e);
    }
  }
  CHECK(check.turns == 32768);
}

static void test_substitution(void) {
  for(unsigned group = 0; group < REV1_GROUPS; group++) {
    EnemyParty party = {0}, lineup;
    arrange_enemies(&party, &check.assets.groups[group]);
    for(unsigned flag = 0; flag < 256; flag++) {
      CHECK(make_enemy_lineup(&lineup, &party, &check.assets.catalog,
                              flag ? SUBSTITUTE_ONE : SUBSTITUTE_ZERO));
      Cpu cpu = {.read=read_byte, .write=write_byte, .idle=idle,
                 .pc=0x965a, .sp=0x1ff, .mf=true, .i=true};
      ram[0x1e2] = flag;
      ram[0xe01] = party.slots[0].type;
      for(unsigned i = 0; i < 8 && cpu.pc != 0x9668; i++) lakesnes_cpu_runOpcode(&cpu);
      CHECK(cpu.pc == 0x9668 && ram[0xe01] == lineup.slots[0].type);
      /* The intervening drawing call is tested separately. */
      cpu.pc = 0x966c;
      lakesnes_cpu_runOpcode(&cpu);
      lakesnes_cpu_runOpcode(&cpu);
      CHECK(cpu.pc == 0x9670 && ram[0xe01] == party.slots[0].type && cpu.sp == 0x1ff);
    }
  }
}

static void put24(unsigned offset, unsigned value) {
  ram[offset] = value;
  ram[offset+1] = value >> 8;
  ram[offset+2] = value >> 16;
}

static uint32_t power_value(unsigned p) {
  return ram[p] + 256u*ram[p+1] + 65536u*ram[p+2];
}

static void test_power_cards(void) {
  const unsigned limits[] = {5,1024,5120,9984,49920,65536,131072,524288,983040,4980736,9961472};
  for(unsigned card = CARD_KING_KAI; card <= CARD_GRAND_ELDER; card++)
    for(unsigned n = 0; n < sizeof limits/sizeof *limits; n++)
      for(int delta = -2; delta <= 2; delta++) {
        unsigned power = limits[n]*4/(card == CARD_KING_KAI ? 5 : 6) + delta;
        unsigned slot = n%ALLY_SLOTS, offset = slot*32;
        Encounter battle = {0};
        battle.heroes[slot] = (Hero){.active=true,.hp=1,.power=power};
        memset(ram,0,sizeof ram);
        put24(0x748,offset);
        ram[0xd62] = slot;
        ram[0xd7c] = card;
        ram[0xb00+offset] = 0xc0;
        put24(0xb07+offset,power);
        run(0x01df13);
        CHECK(begin_power_card(&battle,card,slot));
        CHECK(ram[0x73c] == 1 && power_value(0x744) == battle.powerCards[slot].goal);
        CHECK(ram[0xb00+offset] == (card == CARD_KING_KAI ? 0xe0 : 0xe4));
        for(unsigned tick = 0; ; tick++) {
          CHECK(tick < 512);
          run(0x01e54b); /* Skip only the sound call at $01:E547. */
          bool done = tick_power_card(&battle,slot);
          CHECK(battle.heroes[slot].power == power_value(0xb07+offset));
          CHECK(done == (power_value(0x744) == power_value(0xb07+offset)));
          if(done) break;
        }
        ram[0xd7c] = card == CARD_KING_KAI ? CARD_GRAND_ELDER : CARD_KING_KAI;
        run(0x01df13);
        CHECK(ram[0x73c] == 4 && !begin_power_card(&battle,ram[0xd7c],slot));
      }
}

static void check_hand(const PlayerHand *hand) {
  for(unsigned i = 0; i < HAND_SIZE; i++) {
    const uint8_t *p = ram + 0x140 + 6*i;
    CHECK((p[0] < 128) == (i < hand->count));
    if(i < hand->count) {
      BattleCard card = hand->cards[i];
      CHECK(p[3] == card.attack && p[4] == card.defense && p[5] == card.suit);
    }
  }
}

static unsigned sample(unsigned limit) {
  static uint32_t state = 17;
  state = state * 1664525u + 1013904223u;
  return (state >> 8) % limit;
}

static void check_tactic(unsigned slot) {
  Cpu cpu = {.read=read_byte, .write=write_byte, .idle=idle, .a=type, .y=32*slot,
             .k=3, .pc=0x89f2, .sp=0x1ff, .mf=true, .i=true};
  for(unsigned step = 0; ; step++) {
    CHECK(step < 2000);
    observe_battle(&check, (cpu.k<<16) | cpu.pc, ram, true, cpu.a, cpu.y);
    CHECK(!check.failed && !check.skipped);
    if(cpu.sp == 0x1ff && read_byte(NULL, 0x30000+cpu.pc) == 0x6b) {
      /* On success the caller copies the selected family before looking
       * up its row. A declined choice leaves the last comparison in place. */
      unsigned mask = check.decision.id == KEEP_MOVE ? ram[0x10] : ram[0xd84];
      CHECK(check.decision.nextMask == mask);
      break;
    }
    lakesnes_cpu_runOpcode(&cpu);
  }
}

static void test_tactics(void) {
  entry = 0x0389f2;
  for(type = 0; type < REV1_ENEMIES; type++) {
    for(unsigned n = 0; n < 1024; n++) {
      memset(ram, 0, sizeof ram);
      unsigned slot = sample(ENEMY_SLOTS);
      seed(sample(65536), 321);
      ram[0x1bb] = 1 + sample(ALLY_SLOTS);
      ram[0xea0] = sample(ENEMY_SLOTS+1);
      ram[0] = 1 + sample(8);
      ram[0x10] = sample(256);
      put24(0x1e, sample(70) + (n%4 == 0 ? 256 : 0));
      ram[0x10c1] = sample(256);
      ram[0x10c2] = sample(256);
      ram[0x10c3] = sample(16)*16;
      if(sample(2)) ram[0xc37] = 128 + sample(16) + 64*(n%2);
      for(unsigned i = 0; i < ALLY_SLOTS; i++) {
        unsigned p = 0xb00 + 32*i;
        ram[p] = sample(4) ? 0xc0 : 0;
        if(!sample(15)) ram[p] |= 2;
        ram[p+1] = type;
        put24(p+3, sample(320));
        put24(p+7, sample(0x20000));
        put24(p+10, sample(512));
        put24(p+12, sample(600));
        ram[p+27] = sample(5) ? 2 : 6;
        ram[p+28] = sample(2);
      }
      for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
        unsigned p = 0xe00 + 32*i;
        put24(p+3, sample(400));
        put24(p+7, sample(0x20000));
        put24(p+10, sample(600));
      }
      check_tactic(slot);
    }
  }
  CHECK(check.decisions == REV1_ENEMIES * 1024);

  /* Recovery shares the enemy slot-mask lookup, including for heroes
   * beyond the fifth position. Exercise all history bits at the Ki cutoff. */
  const unsigned forms[] = {F_GOKU60,F_KRILLIN64};
  for(unsigned form = 0; form < 2; form++)
    for(unsigned slot = 0; slot < ALLY_SLOTS; slot++)
      for(unsigned used = 0; used < 256; used++)
        for(unsigned ki = 59; ki <= 60; ki++) {
          type = forms[form];
          memset(ram,0,sizeof ram);
          seed(slot,used);
          ram[0x1bb] = ALLY_SLOTS;
          ram[0xb00+32*slot] = 0xc0;
          ram[0xb01+32*slot] = type;
          ram[0x10c2] = used;
          ram[0x1e] = ki;
          check_tactic(slot);
        }
  CHECK(check.decisions == REV1_ENEMIES*1024 + 2*ALLY_SLOTS*256*2);
}

static void check_order(const PlannedMove *order, unsigned actor) {
  CHECK(ram[actor+18] == order->move.id);
  CHECK(ram[actor+29] == order->move.parameter && ram[actor+30] == order->move.strength);
  CHECK(!!(ram[actor+24] & 8) == order->groupAttack);
}

static void test_round_orders(void) {
  const BattleAssets *assets = &check.assets;
  BattleRules rules = battle_rules(assets);
  /* The last lineup puts Rakuto immediately after two hero decisions.
   * Even a declined technique can affect his one-time power boost. */
  const unsigned kinds[][7] = {
    {56,2, 56,47,51,2,2}, {56,2, 56,47,51,4,10}, {56,2, 56,47,51,57,58},
    {F_TIEN,F_GOKU60, F_RAKUTO,F_GULDO,F_RECOOME,F_DODORIA,F_ZARBON}
  };
  unsigned offList = 0;
  for(unsigned trial = 0; trial < 1024*sizeof kinds/sizeof kinds[0]; trial++) {
    unsigned party = trial / 1024, n = trial % 1024;
    memset(ram, 0, sizeof ram);
    Encounter b = {.phase=TAKING_TURNS, .rules=rules, .autoHeroes=n&1};
    ram[0xd81] = b.autoHeroes ? 128 : 0;
    ram[0x1bb] = 2;
    ram[0xea0] = b.enemies.count = ENEMY_SLOTS;
    for(unsigned i = 0; i < 2 + ENEMY_SLOTS; i++) {
      bool enemy = i >= 2;
      unsigned slot = enemy ? i-2 : i;
      type = kinds[party][i];
      unsigned actor = (enemy ? 0xe00 : 0xb00) + slot*32;
      unsigned hp = n & 2 ? 50 : 51;
      unsigned ki = n & 4 ? 80 : 3;
      unsigned rank = 1 + ((n / 8 + i) % 8);
      unsigned suit = n & (64u << (i%4)) ? 5 : 3;
      place(actor, 400);
      ram[actor+1] = type;
      ram[actor+3] = hp;
      ram[actor+5] = ki;
      ram[actor+10] = 100;
      ram[actor+18] = 0;
      ram[actor+20] = rank;
      ram[actor+22] = suit;
      ram[actor+24] = 128;
      ram[actor+27] = assets->types[type].school;
      ram[actor+28] = 1;
      Initiative ready = {{rank,0,suit},0,READY_TO_ACT};
      if(enemy) {
        b.enemies.slots[slot] = (Enemy){.present=true, .type=type, .card=ready.card,
          .hp=hp, .maxHp=100, .ki=ki, .power=400};
        b.round.enemies[slot] = ready;
      } else {
        b.heroes[slot] = (Hero){.active=true, .type=type, .hp=hp, .maxHp=100,
          .ki=ki, .path=1, .power=400};
        b.round.allies[slot] = ready;
      }
    }
    seed(n, 123);
    RandomStreams rng = {n, 123};
    CHECK(prepare_round_moves(&b, &rng));
    unsigned before = check.rounds;
    observe_battle(&check, 0x0580c1, ram, true, 0, 0);
    missingFamily = false;
    run(0x0390a6);
    run(0x039105);
    offList += missingFamily;
    observe_battle(&check, 0x0580c9, ram, true, 0, 0);
    CHECK(!check.failed && check.rounds == before + 1);
    for(unsigned i = 0; i < 2; i++) check_order(&b.orders.heroes[i], 0xb00 + i*32);
    for(unsigned i = 0; i < ENEMY_SLOTS; i++) check_order(&b.orders.enemies[i], 0xe00 + i*32);
    CHECK(rng.first == ram[0x2f]+256u*ram[0x30] && rng.second == ram[0x31]+256u*ram[0x32]);
    CHECK(b.tactics.specialUsed == ram[0x10c1]);
    CHECK(b.lookupFamily == ram[0xd84]);
    RandomStreams saved = rng;
    CHECK(prepare_round_moves(&b, &rng) && saved.first == rng.first);
  }
  CHECK(offList == 616);
}

static void test_auto_commands(void) {
  const BattleAssets *assets = &check.assets;
  BattleRules rules = battle_rules(assets);
  unsigned initialDraws = check.playerDraws;
  unsigned guestDraws = 0, returned = 0;
  for(unsigned n = 0; n < 22000; n++) {
    memset(ram, 0, sizeof ram);
    bool charging = n >= 20000;
    unsigned count = charging ? 6 + n%4 : 1 + n % ALLY_SLOTS;
    ram[0xd81] = 128;
    ram[0x1bb] = count;
    Hero heroes[ALLY_SLOTS] = {0};
    EnemyParty party = {.count=1, .slots={{.type=3, .present=true, .hp=120}}};
    PlayerHand hand = {.count=HAND_SIZE};
    for(unsigned i = 0; i < HAND_SIZE; i++) {
      uint8_t *p = ram + 0x140 + 6*i;
      p[3] = 1 + sample(8);
      p[4] = 1 + sample(8);
      p[5] = n%5 == 0 ? 5 : sample(7);
      hand.cards[i] = (BattleCard){p[3],p[4],p[5]};
    }
    for(unsigned i = 0; i < count; i++) {
      unsigned address = 0xb00 + i*32;
      uint8_t *p = ram + address;
      type = sample(REV1_ENEMIES);
      unsigned power = n%3 ? sample(100000) : 400;
      if(n >= 10000 && i == 7) {
        type = 0x4a;
        power = 1;
      }
      if(charging && !i) type = 0x3a;
      place(address, power);
      p[1] = type;
      p[3] = 100;
      p[5] = sample(32);
      p[19] = sample(8);
      p[27] = assets->types[type].school;
      p[28] = n < 10000 ? i % 7 : i == 7 ? 7 : i % 3 == 0 ? 11 + i%2 : i;
      if(charging && !i) p[28] = 0;
      heroes[i] = (Hero){.active=true, .type=type, .hp=100, .ki=p[5], .power=power, .path=p[28]};
    }
    Encounter battle;
    CHECK(begin_encounter(&battle, rules, 0, heroes, &party, &hand));
    if(charging) {
      ram[0xc37] = 0x81;
      ram[0xb12] = 6;
      ram[0xb14] = 8;
      ram[0xb15] = 3;
      ram[0xb16] = 5;
      battle.tactics.charging = true;
      battle.tactics.chargeCount = 1;
      battle.menu.charge = (HeldCharge){.active=true, .hero=0, .moveIndex=6, .card={8,3,5}};
    }
    for(unsigned i = 0; i < count; i++) battle.heroCycles[i] = ram[0xb13+i*32];
    seed(n, n*3);
    ram[0x51] = n;
    RandomStreams rng = {n, n*3};
    CHECK(battle_auto(&battle, &assets->deck, &rng, ram[0x51]));
    run(0x03812d);
    CHECK(rng.first == ram[0x2f]+256u*ram[0x30] && rng.second == ram[0x31]+256u*ram[0x32]);
    guestDraws += rng.first != n;
    unsigned used = 0;
    for(unsigned i = 0; i < HAND_SIZE; i++) used += !!(ram[0x140+6*i]&128);
    CHECK(battle.hand.count + used == HAND_SIZE);
    CHECK(used <= ram[0xc3a]);
    returned += ram[0xc3a] - used;
    for(unsigned i = 0; i < count; i++) {
      const uint8_t *p = ram + 0xb00 + i*32;
      Initiative order = battle.round.allies[i];
      CHECK((order.state == READY_TO_ACT) == !!(p[24]&128));
      if(order.state != READY_TO_ACT) continue;
      CHECK(order.card.attack == p[20] && order.card.defense == p[21] && order.card.suit == p[22]);
      CHECK(battle.menu.moveIndices[i] == p[18] && battle.heroCycles[i] == p[19]);
      CHECK((battle.menu.targets[i] == AUTO_TARGET) == !!(p[24]&8));
    }
    for(unsigned i = 0; i < battle.hand.count; i++) {
      const uint8_t *p = ram + 0x143 + 6*i;
      BattleCard card = battle.hand.cards[i];
      CHECK(card.attack == p[0] && card.defense == p[1] && card.suit == p[2]);
    }
  }
  CHECK(guestDraws && returned && check.playerDraws == initialDraws + guestDraws);
}

static void test_family_search(void) {
  memset(ram, 0, sizeof ram);
  for(type = 0; type < REV1_ENEMIES; type++) {
    const MoveList *moves = &check.assets.moves[type];
    run(0x038752);
    for(unsigned family = 0; family < 256; family++) {
      ram[0x10] = family;
      run(0x038838);
      MoveOverride choice = {.id=1, .family=family};
      ResolvedMove move;
      CHECK(finish_move(moves, 0, choice, NULL, NULL, &move));
      run(0x038808);
      CHECK(move.id == 1 && ram[0] == move.parameter);
      run(0x03881d);
      CHECK(ram[0] == move.strength);
    }
    for(unsigned i = 0; i < 2; i++) {
      ram[0xd83] = moves->count + i;
      MoveParameters extra = moves->extras->extraTiers[i];
      run(0x038808);
      CHECK(extra.available && ram[0] == extra.parameter);
      run(0x03881d);
      CHECK(ram[0] == extra.strength);
    }
  }
}

static void test_move_overrides(unsigned ki) {
  const BattleAssets *assets = &check.assets;
  BattleRules rules = battle_rules(assets);
  unsigned comparisons = 0;
  for(type = 0; type < REV1_ENEMIES; type++) {
    const MoveList *moves = &assets->moves[type];
    for(unsigned index = 0; index < moves->count; index++) {
      if(moves->entries[index].id == 255) continue;
      for(unsigned rank = 1; rank <= 8; rank++) {
        for(unsigned side = 0; side < 2; side++) {
          memset(ram, 0, sizeof ram);
          unsigned actor = side ? 0xe00 : 0xb00;
          ram[0xe03] = ram[0xe0a] = 100;
          ram[actor+1] = type;
          ram[actor+5] = ki;
          ram[actor+18] = index;
          ram[actor+20] = rank;
          ram[actor+22] = 5;
          ram[0xd81] = 128;
          ram[0x1bb] = 1;
          ram[0xea0] = 1;
          seed(rank, 123);
          Encounter battle = {.rules=rules, .phase=TAKING_TURNS, .autoHeroes=true};
          Initiative turn = {{rank,0,5},0,READY_TO_ACT};
          battle.enemies.count = 1;
          battle.enemies.slots[0] = (Enemy){.present=true, .hp=100, .maxHp=100};
          ram[actor+24] = 128;
          if(side) {
            battle.enemies.slots[0].type = type;
            battle.enemies.slots[0].ki = ki;
            battle.enemies.slots[0].card = turn.card;
            battle.plans[0].moveIndex = index;
            battle.round.enemies[0] = turn;
          } else {
            battle.heroes[0] = (Hero){.active=true, .type=type, .ki=ki};
            battle.menu.moveIndices[0] = index;
            battle.round.allies[0] = turn;
          }
          RandomStreams rng = {rank, 123};
          CHECK(prepare_round_moves(&battle, &rng));
          run(side ? 0x03911b : 0x0390c8);
          check_order(side ? battle.orders.enemies : battle.orders.heroes, actor);
          comparisons++;
        }
      }
    }
  }
  CHECK(comparisons == 4800);
}

/* Stop after the battle state writes, before decimal formatting and animation. */
static uint8_t run_effect(unsigned pc, unsigned action, unsigned stop) {
  entry = 0x050000 + pc;
  ram[0xb7] = action;
  Cpu cpu = {.read=read_byte, .write=write_byte, .idle=idle,
             .k=5, .pc=pc, .a=action, .sp=0x1ff, .mf=true, .i=true};
  if(pc == 0xa9e2) cpu.y = 0x1400;
  for(unsigned i = 0; i < 600; i++) {
    if(pc == 0xd531 && cpu.k == 5 && cpu.pc == 0xd555) return cpu.a; /* Still holding. */
    if(cpu.k == 5 && (cpu.pc == stop ||
       (pc == 0xa7e5 && (cpu.pc == 0xa846 || cpu.pc == 0xa852)))) return cpu.a;
    lakesnes_cpu_runOpcode(&cpu);
  }
  CHECK(false);
  return 0;
}

static unsigned status_byte(TurnStatus s) {
  return s.active ? 128 + s.turnsLeft : 0;
}

static void test_launch_card(void) {
  for(unsigned slot = 0; slot < ALLY_SLOTS; slot++) {
    unsigned offset = 32*slot;
    for(unsigned flags = 0; flags < 16; flags++) {
      Encounter b = {.phase=ENTER_COMMANDS};
      CHECK(!play_launch(&b,slot));
      b.menu.heroes[slot] = (CommandHero){.available=true,.school=1};
      memset(ram,0,sizeof ram);
      put24(0x748,offset);
      ram[0xb00+offset] = 0xc0|flags;
      run(0x01e074);
      CHECK(play_launch(&b,slot) && ram[0x73c] == 1);
      CHECK(ram[0xb00+offset] == (0xd0|flags) && ram[0xb18+offset] == 8);
      CHECK(ram[0x3132] == 0x16 && ram[0x3133] == 0x29);
      run(0x01e074);
      CHECK(!play_launch(&b,slot) && ram[0x73c] == 3);

      /* The automatic player ORs its commitment into the existing target. */
      ram[0x143] = 4;
      ram[0x144] = 2;
      ram[0x145] = 3;
      run_with_x(0x038322,offset);
      b.hand = (PlayerHand){.count=1,.cards={{4,2,3}}};
      CHECK(assign_auto_card(&b.menu,&b.round,&b.hand,slot,&b.heroCycles[slot]));
      CHECK(b.menu.targets[slot] == AUTO_TARGET && ram[0xb18+offset] == 0x88);
      run_with_x(0x009222,offset);
      CHECK(ram[0xb00+offset] == (0xc0|flags) && !ram[0xb18+offset]);
    }
  }
}

static void test_grandpa_card(void) {
  for(unsigned column = 0; column < ENEMY_SLOTS; column++) {
    unsigned slot = enemy_at_column(column);
    Encounter b = {.phase=ENTER_COMMANDS};
    CHECK(!play_grandpa_card(&b,column));
    b.enemies.slots[slot].present = true;
    CHECK(!play_grandpa_card(&b,ENEMY_SLOTS));
    for(unsigned value = 0; value <= 128; value++) {
      memset(ram,0,sizeof ram);
      ram[0xd62] = column;
      ram[0x47] = 0x80;
      ram[0xc35] = 0x24;
      ram[0x73c] = 1;
      b.grandpaUsed = false;
      TurnStatus *status = &b.enemyStatus[slot];
      *status = (TurnStatus){.kind=GROUP_DISABLE,.active=value != 0,.turnsLeft=value ? value-1 : 0};
      ram[0xe19+32*slot] = status_byte(*status);
      run(0x01dfe3);
      CHECK(play_grandpa_card(&b,column));
      CHECK(ram[0x73c] == 2 && ram[0xc35] == 0xa4 && status->kind == GROUP_DISABLE);
      for(unsigned i = 0; i < ENEMY_SLOTS; i++)
        CHECK(status_byte(b.enemyStatus[i]) == ram[0xe19+32*i]);
      ram[0x61] = 1;
      ram[0x100] = ram[0x104] = CARD_GRANDPA;
      ram[0x102] = CARD_KING_KAI;
      ram[0x101] = ram[0x105] = CARD_BATTLE;
      ram[0xc35] &= 0x80; /* Isolate Grandpa from the other card restrictions. */
      run(0x01a456);
      CHECK(ram[0x101] == (CARD_BATTLE|CARD_LOCKED) && ram[0x105] == ram[0x101]);
      CHECK(!ram[0x103] && !play_grandpa_card(&b,column));
      run(0x008fb6);
      CHECK(!ram[0xc35]);
    }
  }
}

static void test_contact_rules(void) {
  for(unsigned move = 0; move < MOVE_RULE_COUNT; move++)
    for(unsigned side = 0; side < 2; side++)
      for(unsigned input = 0; input < 20; input++) {
        memset(ram,0,sizeof ram);
        ram[0x14c2] = side;
        ram[0x1412+64*side] = move;
        uint8_t score = ram[0x14cc] = input%4;
        DamageRoll roll = {.grade=input/4};
        ram[0x14cd] = roll.grade;
        run(0x05bdaf);
        apply_contact_rules(move,&score,&roll);
        CHECK(score == ram[0x14cc] && roll.grade == ram[0x14cd]);
      }
}

static void test_disable_moves(void) {
  static const unsigned moves[] = {4,0x1f,0x1a,0x22,0x31};
  static const uint8_t kinds[] = {0,1,2,4,8};
  for(unsigned index = 0; index < 5; index++) {
    unsigned move = moves[index], action = move+0x1f;
    for(unsigned i = 0; i < 4096; i++) {
      memset(ram, 0, sizeof ram);
      bool enemy = i & 1;
      unsigned actor = enemy ? 0x1440 : 0x1400;
      unsigned target = enemy ? 0x1400 : 0x1440;
      unsigned slot = (i/2) % (enemy ? ALLY_SLOTS : ENEMY_SLOTS);
      unsigned effect = 0x152d + (enemy ? 0 : ALLY_SLOTS) + slot;
      ram[0x14c2] = enemy;
      put24(enemy ? 0x14c3 : 0x14c5, slot*32);
      ram[actor+18] = move;
      Accuracy attack = {0};
      attack.attacker.power = 300 + 50*(i/8%5);
      attack.target.power = 400;
      attack.attacker.schoolBonusAllowed = attack.target.schoolBonusAllowed = true;
      attack.attacker.card.suit = ram[actor+22] = i/16%2;
      attack.target.card.suit = ram[target+22] = i/32%2;
      put24(actor+7, attack.attacker.power);
      put24(target+7, attack.target.power);
      TurnStatus state = {.kind=(DisableKind)(i/64%5), .active=(i&512)!=0};
      if(state.active) state.turnsLeft = (i&1024) ? 126 : (i/11)%4;
      ram[effect] = kinds[state.kind];
      ram[target+25] = status_byte(state);
      unsigned sample = ram[0x2f] = i/2%4;
      uint8_t score = ram[0x14cc] = i/128%4;
      DamageRoll roll = {.grade=i/256%5};
      ram[0x14cd] = roll.grade;
      if(move == 4 || move == 0x1f || move == 0x1a)
        run_effect(0xa291, action, move == 0x1a ? 0xa2bd : 0xa2ab);
      run(0x05bdaf);
      run_effect(0xa581, action, move == 0x22 ? 0xa907 : 0xa8e9);
      disable_target(&state, move, &attack, sample, &score, &roll);
      CHECK(score == ram[0x14cc] && roll.grade == ram[0x14cd]);
      CHECK(kinds[state.kind] == ram[effect]);
      CHECK(status_byte(state) == ram[target+25]);
    }
  }
}

static void test_disabled_turns(void) {
  for(unsigned side = 0; side < 2; side++) {
    for(unsigned value = 0; value <= 128; value++) {
      memset(ram, 0, sizeof ram);
      ram[0x14c2] = side;
      unsigned actor = side ? 0x1440 : 0x1400;
      unsigned roster = side ? 0xe00 : 0xb00;
      TurnStatus status = {.active=value != 0, .turnsLeft=value ? value-1 : 0};
      ram[actor+25] = status_byte(status);
      run_effect(0x85bb, 0, value ? 0x85c9 : 0x85d3);
      CHECK(skip_disabled_turn(&status) == (value != 0));
      CHECK(status_byte(status) == ram[actor+25]);
      if(value) {
        /* Scene $55 marks the skipped action before the Ki payment. */
        ram[actor+5] = 100;
        ram[roster+18] = 0x12;
        run_effect(0x8821, 0, 0x8829);
        run_effect(0x9caf, 0, 0x9d4a);
        CHECK(ram[actor+5] == 100);
      }
      ram[roster+25] = ram[actor+25];
      run_effect(0x9768, 0, 0x9796);
      finish_status_round(&status);
      CHECK(status_byte(status) == ram[roster+25]);
    }
  }
}

static void test_hp_transfer(void) {
  static const uint16_t amounts[] = {0,1,2,3,4,7,8,255,1024,1025,65535};
  for(unsigned i = 0; i < 2*2*5*11; i++) {
    memset(ram, 0, sizeof ram);
    bool enemy = ram[0x14c2] = i%2;
    unsigned actor = enemy ? 0x1440 : 0x1400;
    unsigned target = enemy ? 0x1400 : 0x1440;
    unsigned score = ram[0x14cc] = i/2%2;
    unsigned grade = ram[0x14cd] = i/4%5;
    uint16_t hp = amounts[i/20], attacker = 65000;
    put24(target+3, hp);
    put24(actor+3, attacker);
    put24(0x14cf, 0xabcdef);
    run_effect(0xa291, 0x4e, 0xa349);
    run_effect(0xa6ba, 0x4e, 0xa6f7);
    DamageRoll roll = {0xabcdef,grade};
    unsigned amount = transfer_hp(&attacker, &hp, score, &roll);
    CHECK(amount == amounts[i/20] - (unsigned)hp);
    CHECK(attacker == ram[actor+3] + 256u*ram[actor+4]);
    CHECK(hp == ram[target+3] + 256u*ram[target+4]);
    CHECK(roll.grade == ram[0x14cd]);
    CHECK(roll.damage == ram[0x14cf] + 256u*ram[0x14d0] + 65536u*ram[0x14d1]);
  }
}

static void test_ki_drain(void) {
  for(unsigned i = 0; i < 2048; i++) {
    memset(ram, 0, sizeof ram);
    ram[0x14c2] = 1;
    ram[0x1441] = 48;
    ram[0x1452] = 0x2d;
    ram[0x1454] = 6;
    ram[0x145e] = 10;
    put24(0x1447, 500);
    put24(0x1407, 420);
    ram[0x140a] = 100;
    Strike strike = {0};
    strike.target.defense = ram[0x1417] = (i*37)%256;
    strike.target.card.defense = ram[0x1415] = 1+i/8%8;
    strike.attackNumber = ram[0x14df] = 1+i/16%4;
    run(0x05b801);
    unsigned score = ram[0x14cc] = i/64%2;
    unsigned grade = ram[0x14cd] = i/128%5;
    unsigned sample = ram[0x2f] = i%8;
    uint16_t ki = i%3 ? 1000 : i%29;
    put24(0x1405, ki);
    put24(0x140c, 1234);
    run_effect(0xa7e5, 0x4c, 0xa849);
    DamageRoll roll = {0, grade};
    unsigned initial = ki;
    unsigned drained = drain_ki(&strike, &ki, score, &roll, sample);
    CHECK(drained == initial - ki);
    CHECK(roll.grade == ram[0x14cd]);
    CHECK(ki == ram[0x1405] + 256u*ram[0x1406]);
  }
}

static void test_defense_reduction(void) {
  for(unsigned slot = 0; slot < ALLY_SLOTS; slot++) {
    for(unsigned defense = 0; defense < 256; defense++) {
      memset(ram, 0, sizeof ram);
      ram[0x14c2] = 1;
      ram[0x14c3] = slot*32;
      ram[0x14c4] = slot/8;
      ram[0x1417] = defense;
      for(unsigned n = 0; n < 2; n++) {
        run_effect(0xa7ac, 0x2b, 0xa7e4);
        CHECK(ram[0x1417] == reduced_defense(defense));
        CHECK(ram[0x152a] + 256u*ram[0x152b] == (1u << (slot%8)));
      }
    }
  }
}

static void test_enemy_boosts(void) {
  for(unsigned mask = 1; mask < 32; mask++) {
    for(unsigned sample = 0; sample < 256; sample++) {
      memset(ram, 0, sizeof ram);
      EnemyParty party = {0};
      for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
        if(!(mask & (1u << i))) continue;
        party.slots[i].present = true;
        party.count++;
        ram[0xe00+32*i] = 64;
        ram[0xe01+32*i] = i;
        party.slots[i].defense = ram[0xe17+32*i] = sample;
      }
      seed(sample, 0);
      run_effect(0xa34a, 0x44, 0xa38c);
      RandomStreams rng = {sample,0};
      unsigned slot = bolster_enemy(&party, &rng);
      CHECK(slot == ram[0x14d5] && rng.first == ram[0x2f] + 256u*ram[0x30]);
      for(unsigned i = 0; i < ENEMY_SLOTS; i++)
        CHECK(party.slots[i].defense == ram[0xe17+32*i]);
    }
  }
  for(unsigned i = 0; i < 1024; i++) {
    memset(ram, 0, sizeof ram);
    type = ram[0x1441] = i%2 ? 47 : 51;
    ram[0x14c2] = 1;
    unsigned slot = i%5;
    ram[0x14c5] = 32*slot;
    unsigned power = (i*39991u) & 0xffffff;
    put24(0x1447, power);
    for(unsigned n = 0; n < 2; n++) {
      run_effect(0xa700, 0x4b, 0xa768);
      CHECK(ram[0x1529] == (1u << slot));
      CHECK(raise_power(type, power) == ram[0x1447] + 256u*ram[0x1448] + 65536u*ram[0x1449]);
    }
  }
}

static void check_announcement(AttackContext a, unsigned side, unsigned fighter, unsigned charge) {
  memset(ram,0,sizeof ram);
  unsigned p = side ? 0x1440 : 0x1400;
  ram[0x14c2] = side;
  ram[p] = 0xc0 | a.status;
  ram[p+1] = fighter;
  ram[p+2] = 12;
  ram[p+18] = a.move;
  ram[p+20] = 4;
  ram[p+22] = a.suit;
  ram[p+27] = a.school;
  ram[0x1f] = a.opponents;
  ram[0x14c7] = a.group ? 4 : 0;
  ram[0xc37] = charge;
  ram[0x14e0] = 234;
  ram[0xb6] = 2;
  run(0x05aa84);
  TacticalMemory memory = {.charging=(charge & 128) != 0, .releaseCharge=(charge & 64) != 0,
                           .chargeCount=charge & 15};
  a.goku = check.assets.catalog.types[fighter].identity == F_GOKU;
  unsigned line = attack_message(a,&memory,234);
  CHECK(line == ram[0x14e0] && !ram[0x14e1]);
  CHECK(ram[0xb6] == (line == 182 ? 3 : 2));
}

static void test_attack_messages(void) {
  const unsigned counts[] = {0,1,2,9}, fighters[] = {0,1,0x39,0x3a,0x3b,0x3c};
  const unsigned charges[] = {0,0x80,0x84,0x85,0xc0,0xc4,0xc5};
  for(unsigned side = 0; side < 2; side++) {
    for(unsigned suit = 0; suit < 8; suit++)
      for(unsigned school = 0; school < 8; school++)
        for(unsigned flags = 0; flags < 8; flags++)
          for(unsigned i = 0; i < 4; i++)
            for(unsigned group = 0; group < 2; group++) {
              AttackContext a = {.suit=suit,.school=school,.opponents=counts[i],.group=group,
                                 .status=(flags & 4) | ((flags & 3) << 4)};
              check_announcement(a,side,1,0);
            }
    for(unsigned move = 0; move < TECHNIQUE_LINES; move++)
      for(unsigned i = 0; i < sizeof fighters/sizeof *fighters; i++)
        for(unsigned j = 0; j < sizeof charges/sizeof *charges; j++) {
          AttackContext a = {.move=move,.suit=7,.opponents=3,.group=true};
          check_announcement(a,side,fighters[i],charges[j]);
        }
  }
}

static void test_boost(void) {
  const uint32_t powers[] = {1, 337, 999, 65535, 65536, 1000000, 0x800001, 0xffffff};
  for(unsigned level = 1; level <= MAX_LEVEL; level++) {
    for(unsigned rank = 1; rank <= 8; rank++) {
      for(unsigned i = 0; i < sizeof powers/sizeof *powers; i++) {
        memset(ram, 0, sizeof ram);
        ram[0x1402] = level;
        put24(0x1407, powers[i]);
        Cpu cpu = {.read=read_byte, .write=write_byte, .idle=idle, .k=5, .pc=0xab60,
                   .y=0x1400, .sp=0x1ff, .mf=true, .i=true};
        /* A second rank uses the saved base, even when the previous
         * multiplication wrapped at 24 bits. Include the text insert. */
        for(unsigned pass = 0; pass < 2; pass++) {
          unsigned attack = pass ? 9-rank : rank;
          ram[0x1414] = attack;
          cpu.pc = 0xab60;
          cpu.y = 0x1400;
          for(unsigned step = 0; step < 1000 && cpu.pc != 0xabe3; step++)
            lakesnes_cpu_runOpcode(&cpu);
          CHECK(cpu.k == 5 && cpu.pc == 0xabe3);
          uint32_t power;
          CHECK(boosted_power(&check.assets.boosts, level, attack, powers[i], &power));
          CHECK(power == ram[0x1407] + 256u*ram[0x1408] + 65536u*ram[0x1409]);
          CHECK(powers[i] == ram[0x1eb] + 256u*ram[0x1ec] + 65536u*ram[0x1ed]);
          unsigned row = level > 11 ? level-11 : 0;
          unsigned boost = check.assets.boosts.factors[row][attack-1];
          uint8_t digits[8];
          TextSpan expected = amount_text(digits,boost);
          CHECK(ram[0x1ef] == boost && !memcmp(ram+0x1610,expected.data,expected.size));
          CHECK(ram[0x1610+expected.size] == 255);
        }
        /* Run the corresponding form-change effect through its state writes. */
        cpu.pc = 0xa87b;
        cpu.a = 0x52;
        cpu.y = 0x1400;
        ram[0x1401] = 0x39;
        for(unsigned step = 0; step < 20 && cpu.pc != 0xa907; step++)
          lakesnes_cpu_runOpcode(&cpu);
        CHECK(cpu.pc == 0xa907 && ram[0x1401] == 0x3a && ram[0xc36] == 128);
      }
    }
  }
}

static void test_charge_prompt(void) {
  const BattleAssets *assets = &check.assets;
  BattleRules rules = battle_rules(assets);
  const unsigned amounts[] = {0, 19, 20, 29, 30, 31, 255, 256, 65535};
  for(unsigned mask = 1; mask < 32; mask++) {
    for(unsigned choice = 0; choice < 2; choice++) {
      for(unsigned k = 0; k < sizeof amounts / sizeof *amounts; k++) {
        memset(ram, 0, sizeof ram);
        unsigned ki = amounts[k];
        Hero heroes[ALLY_SLOTS] = {{.active=true, .type=0x3a, .hp=100, .ki=ki}};
        EnemyParty party = {0};
        for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
          if(!(mask & (1u << i))) continue;
          party.slots[i] = (Enemy){.present=true, .type=3, .hp=100};
          party.count++;
          ram[0xe00 + 32*i] = 0x40;
        }
        PlayerHand hand = {.count=1, .cards={{1,2,3}}};
        Encounter b;
        CHECK(begin_encounter(&b, rules, 0, heroes, &party, &hand));
        b.menu.charge = (HeldCharge){.active=true, .hero=0, .moveIndex=6, .card={8,4,5}};
        b.tactics.charging = true;
        b.tactics.chargeCount = 2;
        CHECK(battle_confirm(&b, 0) && b.menu.step == CHOOSE_CHARGE);
        ram[0x47] = 128;
        ram[0xc37] = 0x82;
        ram[0xd62] = choice;
        ram[0xb05] = ki;
        ram[0xb06] = ki >> 8;
        ram[0xb14] = 8;
        ram[0xb15] = 4;
        ram[0xb16] = 5;
        ram[0xb1f] = 6;
        run(0x019fbc);
        CHECK(battle_confirm(&b, choice) == (ram[0xd68] != 13));
        if(ki < 30) {
          CHECK(b.menu.step == CHOOSE_CHARGE && b.hand.count == 1);
          /* Accepted cancellation after the prompt sound at $01:A19A. */
          run(0x01a19e);
          CHECK(cancel_charge(&b) && !b.tactics.charging && !ram[0xc37]);
          CHECK(b.menu.step == CHOOSE_HERO && !ram[0xd68]);
          continue;
        }
        CHECK(b.tactics.releaseCharge == !!(ram[0xc37]&64));
        if(!choice) {
          CHECK(b.menu.step == CHOOSE_TARGET && b.menu.cursor == ram[0x1128]);
          ram[0xd62] = b.menu.cursor;
          run(0x019cfc);
          CHECK(battle_confirm(&b, b.menu.cursor));
        }
        CHECK(b.phase == TAKING_TURNS && b.hand.count == 1 && !ram[0xc3a]);
        CHECK(b.menu.targets[0] + 128 == ram[0xb18]);
        CHECK(b.menu.moveIndices[0] == ram[0xb1f] && ram[0xb12] == 0x35);
        BattleCard card = b.round.allies[0].card;
        CHECK(card.attack == ram[0xb14] && card.defense == ram[0xb15] && card.suit == ram[0xb16]);
      }
    }
  }
}

static void test_charge_effect(void) {
  for(unsigned count = 0; count <= 5; count++) {
    for(unsigned release = 0; release < 2; release++) {
      for(unsigned move = 0x35; move <= 0x36; move++) {
        memset(ram, 0, sizeof ram);
        ram[0xc37] = 128 + 64*release + count;
        ram[0x12] = move;
        Cpu cpu = {.read=read_byte, .write=write_byte, .idle=idle,
                   .k=5, .pc=0x88a9, .sp=0x1ff, .mf=true, .i=true};
        /* Skip the animation script between action selection and effect. */
        for(unsigned i = 0; i < 16 && cpu.pc != 0x88bc; i++) lakesnes_cpu_runOpcode(&cpu);
        CHECK(cpu.pc == 0x88bc);
        cpu.pc = 0xa896;
        for(unsigned i = 0; i < 24 && cpu.pc != 0xa8ac && cpu.pc != 0xa907; i++)
          lakesnes_cpu_runOpcode(&cpu);
        CHECK(cpu.pc == 0xa8ac || cpu.pc == 0xa907);
        TacticalMemory state = {.charging=true, .releaseCharge=release, .chargeCount=count};
        ChargeEffect effect = apply_charge(&state, move);
        CHECK(effect == (cpu.pc == 0xa907 ? BUILD_CHARGE : RELEASE_CHARGE));
        CHECK(state.charging == !!(ram[0xc37]&128) && state.releaseCharge == !!(ram[0xc37]&64));
        CHECK(state.chargeCount == (ram[0xc37]&15));
      }
    }
  }
}

/* A failed body exchange changes the active move to an energy wave.
 * Payment still looks up the command held by the party record. */
static void test_exchange_cost(void) {
  BattleRules rules = battle_rules(&check.assets);
  for(unsigned rank = 1; rank <= 8; rank++) {
    memset(ram,0,sizeof ram);
    type = F_GINYU;
    ram[0x14c2] = 1;
    ram[0x1441] = ram[0xe01] = type;
    ram[0x1445] = 40;
    ram[0x1452] = ram[0xe12] = 0x2e;
    ram[0x1454] = rank;
    ram[0x1456] = 5;
    put24(0x1447,800);
    place(0xb00,350);
    ram[0xb18] = 128;
    seed(0,0);
    run(0x05ae3d);
    unsigned replacement = ram[0x1452];
    CHECK(replacement == (rank < 4 ? 2 : rank < 7 ? 3 : 10));
    run(0x059caf);
    CHECK(ram[0xe12] == 0x2e && ram[0xe05] == 40);

    Hero heroes[ALLY_SLOTS] = {{.active=true,.hp=4000,.maxHp=4000,.power=350,.level=1}};
    PlayerHand hand = {.count=1,.cards={{1,1,3}}};
    EnemyParty party = {.count=1,.slots={{.present=true,.type=F_GINYU,.hp=50,.maxHp=100,
      .ki=40,.maxKi=40,.power=800,.card={rank,8,5}}}};
    Encounter b;
    CHECK(begin_encounter(&b,rules,0,heroes,&party,&hand));
    while(b.phase == ENTER_COMMANDS) CHECK(battle_confirm(&b,b.menu.cursor));
    RandomStreams rng = {0};
    CHECK(prepare_round_moves(&b,&rng));
    CHECK(b.orders.enemies[0].move.id == 0x2e);
    TurnResult result;
    CHECK(play_turn(&b,&rng,(TurnInput){.blockReactions=true},&result));
    CHECK(result.actor.side == ENEMY_TURN && result.move.id == replacement);
    CHECK(b.enemies.slots[0].ki == ram[0xe05]);
    CHECK(b.orders.enemies[0].move.id == ram[0xe12]);
  }
}

static void test_ki(void) {
  const unsigned amounts[] = {0, 1, 2, 9, 10, 11, 12, 20, 30, 255, 256, 65535};
  for(unsigned side = 0; side < 3; side++) {
    for(unsigned flags = 0; flags < 64; flags++) {
      for(unsigned move = 0; move < 72; move++) {
        for(unsigned i = 0; i < sizeof amounts/sizeof *amounts; i++) {
          memset(ram, 0, sizeof ram);
          ram[0x14c2] = side == 2;
          ram[0x14c7] = flags >> 2;
          ram[0x14c3] = ram[0x14c5] = 64;
          ram[side == 2 ? 0xe52 : 0xb52] = move;
          ram[0xc36] = flags & 1 ? 0xc0 : 0;
          ram[0x1ee] = flags & 2 ? 0x80 : 0;
          ram[0xc37] = 0x85;
          put24(0x1eb, 0x123456);
          unsigned actor = side == 2 ? 0x1440 : 0x1400;
          ram[actor+1] = side == 0 ? 0x3a : 1;
          put24(actor+5, amounts[i]);
          put24(actor+7, 0x234567);
          run(0x059caf);
          /* Both temporary fighters are copied back, except that their
           * selected move IDs survive the copy. Check the charged actor. */
          unsigned slot = side == 2 ? 0xe40 : 0xb40;
          CHECK(ram[slot + 18] == move);
          CHECK(ram[slot + 1] == check.kiState.type);
          CHECK(ram[slot + 5] + 256u*ram[slot + 6] == check.kiState.ki);
          CHECK(ram[slot + 7] + 256u*ram[slot + 8] + 65536u*ram[slot + 9] ==
                check.kiState.power);
        }
      }
    }
  }
  CHECK(check.charges == 165888);
}

static void test_move_tables(void) {
  unsigned entries = 0;
  for(type = 0; type < REV1_ENEMIES; type++) {
    const MoveList *moves = &check.assets.moves[type];
    const uint8_t *pointer = rom + 0x18fb5 + 2*rom[0x1903d+type];
    const uint8_t *cycle = rom + 0x10000 + pointer[0] + 256*pointer[1];
    for(unsigned i = 0; i < MOVE_CYCLE; i++)
      CHECK(moves->cycle[i] == (cycle[i] == 255 ? 0 : cycle[i]));
    for(unsigned ki = 0; ki <= 256; ki++) {
      ram[0x1e] = ki;
      ram[0x1f] = ki >> 8;
      run(0x0387d6);
    }
    run(0x038752);
    CHECK(moves->entries[0].id == 0);
    for(unsigned i = 0; i < moves->count; i++) {
      ram[0xd83] = i;
      run(0x038808);
      CHECK(ram[0] == moves->entries[i].parameter);
      run(0x03881d);
      CHECK(ram[0] == moves->entries[i].strength);
      ram[0x10] = moves->entries[i].id;
      run(0x0387c5);
      CHECK(ram[0] == moves->entries[i].kiCost);
      if(moves->entries[i].id != 0xff) {
        for(unsigned rank = 1; rank <= 8; rank++) {
          for(unsigned state = 0; state < 3; state++) {
            ram[0xc37] = state == 0 ? 5 : state == 1 ? 0x84 : 0x85;
            ram[0xe12] = moves->entries[i].id;
            ram[0xe14] = rank;
            ram[0xd83] = i;
            run(0x0388a5);
            ResolvedMove action;
            CHECK(resolve_move(moves, i, rank, state != 0, ram[0xc37]&15, &action));
            CHECK(action.id == ram[0xe12]);
            run(0x038808);
            CHECK(action.parameter == ram[0]);
            run(0x03881d);
            CHECK(action.strength == ram[0]);
          }
        }
      }
      entries++;
    }
  }
  CHECK(entries == 390);
}

static void test_player_cards(void) {
  unsigned initialDraws = check.playerDraws;
  memset(ram, 0, sizeof ram);
  /* Suit retries and the borrow depend on all 16 first-stream bits.
   * The second stream affects only the defense index. */
  for(unsigned phase = 0; phase < 8; phase++) {
    ram[0x51] = phase;
    for(unsigned a = 0; a < 65536; a++) {
      seed(a, a/32);
      run(0x01c257);
    }
  }
  CHECK(check.playerDraws == initialDraws + 8 * 65536);
  for(unsigned phase = 0; phase < 8; phase++) {
    for(unsigned selected = 0; selected < HAND_SIZE; selected++) {
      for(unsigned count = selected+1; count <= HAND_SIZE; count++) {
        memset(ram, 0, sizeof ram);
        ram[0x51] = phase;
        seed(phase * 17, selected * 3);
        RandomStreams rng = {first, second};
        PlayerHand hand = {0};
        refill_hand(&hand, &check.assets.deck, &rng, phase);
        run(0x01c236);
        check_hand(&hand);
        hand.count = count;
        for(unsigned i = count; i < HAND_SIZE; i++) ram[0x140 + 6*i] = 128;
        ram[0x140 + 6*selected] = 128;
        BattleCard played;
        CHECK(play_card(&hand, selected, &played));
        run(0x01c2ae);
        check_hand(&hand);
        refill_hand(&hand, &check.assets.deck, &rng, phase);
        run(0x06e88b);
        check_hand(&hand);
        CHECK(rng.first == ram[0x2f]+256u*ram[0x30] && rng.second == ram[0x31]+256u*ram[0x32]);
      }
    }
  }
}

/* Match the ordinary round change with stale types in vacant slots.
 * Only the presentation delay between the two deals is supplied. */
static void test_redeal(void) {
  for(type = 0; type < REV1_ENEMIES; type++) {
    for(unsigned kept = 0; kept <= HAND_SIZE; kept++) {
      for(unsigned phase = 0; phase < 8; phase++) {
        memset(ram, 0, sizeof ram);
        Encounter b = {.phase=NEED_CARDS, .rules=battle_rules(&check.assets)};
        b.heroes[0] = (Hero){.active=true, .hp=1};
        b.hand.count = kept;
        for(unsigned i = 0; i < HAND_SIZE; i++) {
          uint8_t *card = ram+0x140+6*i;
          card[0] = i < kept ? 0 : 128;
          b.hand.cards[i] = (BattleCard){1+i,8-i,i};
          card[3] = 1+i;
          card[4] = 8-i;
          card[5] = i;
        }
        for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
          Enemy *enemy = &b.enemies.slots[i];
          enemy->type = ram[0xe01+32*i] = (type+i)%REV1_ENEMIES;
          enemy->present = i == 0 || (type & (1u << i));
          if(enemy->present) {
            ram[0xe00+32*i] = 0x40;
            b.enemies.count++;
            enemy->hp = 100;
          }
        }
        seed(type*503 + kept, phase*197 + type);
        RandomStreams rng = {first,second};
        unsigned waits = (type+kept+phase)%9;
        CHECK(deal_next_round(&b, &check.assets.deck, &rng, waits, phase));
        CHECK(b.phase == ENTER_COMMANDS && b.hand.count == HAND_SIZE);
        run(0x01f802);
        for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
          BattleCard card = b.enemies.slots[i].card;
          const uint8_t *p = ram+0xe14+32*i;
          CHECK(card.attack == p[0] && card.defense == p[1] && card.suit == p[2]);
        }
        for(unsigned i = 0; i < waits; i++) {
          run(0x0082a3);
          run(0x0082b5);
          run(0x0082b5);
        }
        ram[0x51] = phase;
        ram[0xc3e] = 128;
        run(0x01c2ae);
        check_hand(&b.hand);
        CHECK(rng.first == ram[0x2f]+256u*ram[0x30] && rng.second == ram[0x31]+256u*ram[0x32]);
      }
    }
  }
}

static void test_hero_targets(void) {
  Encounter battle = {.rules=battle_rules(&check.assets)};
  for(type = 0; type < REV1_ENEMIES; type++) {
    for(unsigned mask = 1; mask < (1u << ALLY_SLOTS); mask++) {
      memset(ram, 0, sizeof ram);
      ram[0x14c2] = 1;
      ram[0x1441] = type;
      Enemy enemy = {.type=type, .power=(mask % 4)*50000,
                     .card={1 + mask%9, 1, mask%3 ? 5 : 3}};
      battle.enemies.slots[0] = enemy;
      ram[0x1454] = enemy.card.attack;
      ram[0x1456] = enemy.card.suit;
      put24(0x1447, enemy.power);
      for(unsigned i = 0; i < ALLY_SLOTS; i++) {
        bool committed = mask & (1u << i);
        battle.round.allies[i].state = !committed ? UNCOMMITTED :
                                        i%2 ? ALREADY_ACTED : READY_TO_ACT;
        Hero *hero = &battle.heroes[i];
        static const unsigned forms[] = {2, 9, 16, 57, 0, 76, 4, 7, 3};
        hero->type = forms[(i+mask)%ALLY_SLOTS];
        hero->level = 1 + (mask+i)%40;
        hero->hp = 1 + (mask + 256*i + 77*(i%3))%1000;
        hero->power = 1 + ((mask + 47*i)%7)*20000;
        unsigned p = 0xb00+32*i;
        ram[p] = committed || i%2 ? 0xc0 : 0;
        ram[p+1] = hero->type;
        ram[p+2] = hero->level;
        put24(p+3, hero->hp);
        put24(p+7, hero->power);
        ram[p+24] = committed ? 128 : 0;
      }
      for(unsigned option = 0; option < 2; option++) {
        uint8_t move = ram[0x1452] = mask%5 ? 0x2e : 0;
        RandomStreams rng = {mask+64*option, 0x3456};
        seed(rng.first, rng.second);
        unsigned chosen = choose_ai_target(&battle, (Turn){ENEMY_TURN,0}, &move, &rng);
        run(0x05ae3d);
        if(chosen*32 != ram[0x14c3] + 256u*ram[0x14c4])
          fprintf(stderr, "mask %x target %u expected %u move %u/%u\n", mask, chosen,
                  (ram[0x14c3]+256u*ram[0x14c4])/32, move, ram[0x1452]);
        CHECK(chosen*32 == ram[0x14c3] + 256u*ram[0x14c4]);
        CHECK(move == ram[0x1452]);
        CHECK(rng.first == ram[0x2f] + 256u*ram[0x30]);
        CHECK(rng.second == ram[0x31] + 256u*ram[0x32]);
      }
    }
  }
}

/* Piccolo uses front weighting with either strategy bit. Every low
 * five-bit roll occurs once across these seeds. Start with an empty
 * prefix so the ordinal must be translated back to a roster slot. */
static void test_front_weights(void) {
  type = F_PICCOLO;
  for(unsigned count = 1; count <= ALLY_SLOTS; count++) {
    Encounter b = {.rules=battle_rules(&check.assets)};
    unsigned firstSlot = ALLY_SLOTS-count;
    unsigned hits[ALLY_SLOTS] = {0};
    memset(ram,0,sizeof ram);
    ram[0x14c2] = 1;
    b.enemies.slots[0].type = ram[0x1441] = type;
    for(unsigned i = 0; i < ALLY_SLOTS; i++) {
      ram[0xb00+32*i] = 0xc0;
      if(i < firstSlot) continue;
      ram[0xb18+32*i] = 0xf0;
      b.round.allies[i].state = ALREADY_ACTED;
    }
    for(unsigned n = 0; n < 32; n++) {
      uint8_t move = 0;
      RandomStreams rng = {n,0};
      seed(n,0);
      unsigned slot = choose_ai_target(&b,(Turn){ENEMY_TURN,0},&move,&rng);
      run(0x05ae3d);
      CHECK(slot >= firstSlot && slot < ALLY_SLOTS);
      CHECK(32*slot == ram[0x14c3] + 256u*ram[0x14c4]);
      CHECK(rng.first == ram[0x2f] + 256u*ram[0x30]);
      hits[slot-firstSlot]++;
    }
    if(count > ENEMY_SLOTS) CHECK(hits[0] == 32);
    else for(unsigned i = 0; i < count; i++) CHECK(hits[i] == front_weights[count-1][i]);
  }
}

static void test_auto_targets(void) {
  Encounter battle = {.rules=battle_rules(&check.assets)};
  for(type = 0; type < REV1_ENEMIES; type++) {
    for(unsigned mask = 1; mask < (1u << ENEMY_SLOTS); mask++) {
      memset(ram, 0, sizeof ram);

      battle.heroes[0].type = ram[0x1401] = type;
      battle.round.allies[0].card.attack = ram[0x1414] = 1+mask%8;
      battle.round.allies[0].card.suit = ram[0x1416] = mask%2 ? 5 : 2;
      for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
        if(!(mask & (1u << i))) {
          battle.round.enemies[i].state = UNCOMMITTED;
          continue;
        }
        battle.round.enemies[i].state = READY_TO_ACT;
        Enemy *enemy = &battle.enemies.slots[i];
        unsigned p = 0xe00+32*i;
        ram[p] = 0x40;
        enemy->level = ram[p+2] = 1+i;
        enemy->hp = 1000 - i*123;
        enemy->power = (i+1)*65537;
        put24(p+3, enemy->hp);
        put24(p+7, enemy->power);
      }
      /* Code seven forces a new strategy draw after a repeat, even
       * under manual control and even for the guest attack. */
      for(unsigned trial = 0; trial < 6; trial++) {
        unsigned option = trial%2;
        bool repeat = trial >= 2;
        ram[0x1418] = repeat ? 0xc7 : 0x80;
        ram[0xd81] = trial < 4 ? 128 : 0;
        battle.autoHeroes = ram[0xd81] != 0;
        battle.orders.allySpent[0] = repeat ? 4 : 0;
        uint8_t move = ram[0x1412] = 1;
        RandomStreams rng = {mask+64*option, 0x3456};
        seed(rng.first, rng.second);
        unsigned chosen = choose_ai_target(&battle, (Turn){ALLY_TURN,0}, &move, &rng);
        run(0x05adc7);
        CHECK(chosen*32 == ram[0x14c5] + 256u*ram[0x14c6]);
        CHECK(move == ram[0x1412]);
        CHECK(rng.first == ram[0x2f] + 256u*ram[0x30]);
        CHECK(rng.second == ram[0x31] + 256u*ram[0x32]);
      }
    }
  }
}

static void test_group_targets(void) {
  for(unsigned enemy = 0; enemy < 2; enemy++) {
    TurnSide side = enemy ? ENEMY_TURN : ALLY_TURN;
    unsigned actor = enemy ? 0xe00 : 0xb00;
    for(type = 0x26; type <= 0x27; type++) {
      for(unsigned move = 0; move < KI_COST_COUNT; move++) {
        for(unsigned automatic = 0; automatic < 2; automatic++) {
          memset(ram, 0, sizeof ram);
          ram[actor] = 0xc0;
          ram[actor+1] = type;
          ram[actor+18] = move;
          ram[actor+24] = 0x80 | (automatic ? 8 : 0);
          run(0x05b19d);
          CHECK(!!(ram[actor+24] & 8) == targets_party(automatic, side, type, move));
        }
      }
    }
    unsigned count = enemy ? ALLY_SLOTS : ENEMY_SLOTS;
    unsigned offset = enemy ? 0x14c3 : 0x14c5;
    unsigned command = enemy ? 0x1458 : 0x1418;
    for(unsigned mask = 1; mask < (1u << count); mask++) {
      memset(ram, 0, sizeof ram);
      BattleRound round = {0};
      ram[0x14c2] = enemy;
      ram[command] = 0x88;
      for(unsigned i = 0; i < count; i++) {
        bool active = mask & (1u << i);
        unsigned slot = (enemy ? 0xb00 : 0xe00) + i*32;
        ram[slot] = active || (enemy && i%2) ? 0x40 : 0;
        ram[slot+24] = active ? 0x80 : 0;
        if(active) (enemy ? round.allies : round.enemies)[i].state =
          i%2 ? READY_TO_ACT : ALREADY_ACTED;
      }
      TargetList targets = group_targets(&round, side);
      run(enemy ? 0x05ae3d : 0x05adc7);
      run(0x05aa2a);
      CHECK(targets.count == ram[0x1f]);
      CHECK(!!(ram[command] & 8) == (targets.count > 1));
      CHECK(!!(ram[0x14c7] & 4) == (targets.count > 1));
      for(unsigned i = 0; i < targets.count; i++) {
        CHECK(ram[offset] + 256u*ram[offset+1] == 32u*targets.slots[i]);
        bool more = i+1 < targets.count;
        /* The group flag is still live for the last action. Choose a
         * power punch on a single target to test override priority. */
        unsigned attacker = enemy ? 0x1440 : 0x1400;
        ram[0x1401] = F_GOKU;
        ram[0x1441] = F_KAIWAREMAN;
        ram[attacker+2] = ram[attacker+20] = 1;
        put24(attacker+7,400);
        put24((enemy ? 0x1400 : 0x1440)+7,100);
        seed(0,0);
        for(unsigned air = 0; air < 2; air++) {
          ram[0x17d2] = air;
          run(0x05af59);
          CHECK(ram[0xb7] == (targets.count > 1 ? 15 : 20)-air);
        }
        Cpu gate = {.read=read_byte, .write=write_byte, .idle=idle,
                    .k=5, .pc=0x8b36, .sp=0x1ff, .mf=true, .i=true};
        for(unsigned step = 0; step < 4 && gate.pc != 0x8b40; step++)
          lakesnes_cpu_runOpcode(&gate);
        CHECK(gate.pc == (targets.count > 1 ? 0x9c57 : 0x8b40));
        run(0x059c81);
        CHECK(!!(ram[0x14c7] & 4) == more);
        run(0x05bd3b);
        CHECK(ram[0x10] == more);
      }
    }
  }
}

static void test_targets(void) {
  for(unsigned i = 0; i < ALLY_SLOTS + ENEMY_SLOTS; i++) {
    bool hero = i < ALLY_SLOTS;
    unsigned slot = hero ? i : i - ALLY_SLOTS;
    for(unsigned count = 0; count < 256; count++) {
      for(unsigned change = 0; change < 3; change++) {
        AttackSequence seq = {.targetsHero=hero, .slot=slot, .count=count};
        bool nextHero = change == 1 ? !hero : hero;
        unsigned nextSlot = (slot + (change == 2)) % (nextHero ? ALLY_SLOTS : ENEMY_SLOTS);
        ram[0x14dc] = hero;
        ram[0x14dd] = slot * 32;
        ram[0x14de] = slot / 8;
        ram[0x14df] = count;
        ram[0x14c2] = nextHero;
        ram[0x14c3] = ram[0x14c5] = nextSlot * 32;
        ram[0x14c4] = ram[0x14c6] = nextSlot / 8;
        run(0x05b760);
        CHECK(record_target(&seq, nextHero, nextSlot) == ram[0x14df]);
        CHECK(seq.targetsHero == ram[0x14dc] && 32*seq.slot == ram[0x14dd]+256u*ram[0x14de]);
      }
    }
  }
}

/* Use an origin near the edge so negative shifts wrap in the
 * cartridge's 16-bit coordinates. Include sheet flags and all poses. */
static void test_pose_alignment(void) {
  memset(ram,0,sizeof ram);
  for(unsigned sheet = 0; sheet < 64; sheet++)
    for(unsigned pose = 0; pose < 256; pose++)
      for(unsigned mirror = 0; mirror < 2; mirror++) {
        ram[0x1421] = pose;
        ram[0x1422] = mirror ? 0x40 : 0;
        ram[0x1434] = sheet;
        ram[10] = ram[12] = 1;
        ram[11] = ram[13] = 0;
        run_with_x(0x059b91,0x1400);
        PoseOffset offset = battle_pose_offset(sheet,pose,mirror);
        CHECK((uint16_t)(1+offset.x) == ram[12]+256u*ram[13]);
        CHECK((uint16_t)(1+offset.y) == ram[10]+256u*ram[11]);
      }
}

/* $05:AF89 reads two low bits on King Kai's planet and the sign bit
 * elsewhere. Exercise both sides of each level boundary, including
 * rank eight's overlap with the next row. */
static void test_retreat(void) {
  for(unsigned mode = 0; mode < 5; mode++) {
    memset(ram,0,sizeof ram);
    Encounter b = {.rules=battle_rules(&check.assets),.roundCounter=mode+1,
                   .escapedEnemies=mode%2,.enemies.count=2};
    b.enemies.slots[0] = (Enemy){.present=true,.power=65580,.hp=20,.ki=mode};
    b.enemies.slots[3].present = true;
    ram[0xe00] = ram[0xe60] = 64;
    ram[0xc40] = b.roundCounter;
    ram[0xea0] = b.enemies.count + b.escapedEnemies;
    put24(0xe03,20);
    put24(0xe05,mode);
    put24(0xe07,65580);
    for(unsigned i = 1; i <= 2; i++) {
      Hero *h = &b.heroes[i];
      *h = (Hero){.active=true,.hp=10,.power=i == 1 ? 65579 : 44,
                  .type=i == 1 || !mode ? F_GOKU : F_VEGETA};
      unsigned at = 0xb00+32*i;
      ram[at] = 64;
      ram[at+1] = h->type;
      put24(at+7,h->power);
    }
    RetreatContext context = {.powerHigh=mode/2,.previousQuotient=18+mode};
    ram[0x1909] = context.powerHigh;
    quotient = context.previousQuotient;
    for(type = 0; type < REV1_ENEMIES; type++) {
      b.enemies.slots[3].type = type;
      for(unsigned roll = 0; roll < 256; roll++) {
        ram[0x2f] = roll;
        run(0x05bc5b);
        CHECK(enemy_attempts_retreat(&b,3,roll,context) == ram[16]);
      }
    }
  }
  type = quotient = 0;
}

static void test_group_camera(void) {
  memset(ram,0,sizeof ram);
  const unsigned layers[] = {0x17df,0x17e3};
  const MeleeMove moves[] = {FLYING_KICK,GUARDED_KICK,FLYING_KICK_DODGE};
  for(unsigned scroll = 0; scroll < 512; scroll++) {
    for(unsigned i = 0; i < 3; i++) {
      MeleeScene shot = {.move=moves[i],.cameraOffset=(scroll+256)%512};
      for(unsigned layer = 0; layer < 2; layer++) {
        ram[layers[layer]] = scroll;
        ram[layers[layer]+1] = scroll >> 8;
      }
      /* Only a connecting kick runs the horizontal pan command.
       * The page flip also runs after a guard or miss. */
      if(shot.move == FLYING_KICK) {
        ram[4] = 1;
        run(0x05d8db);
      }
      run(0x058560);
      for(unsigned layer = 0; layer < 2; layer++) {
        unsigned p = layers[layer];
        unsigned position = ram[p]+256u*ram[p+1];
        CHECK(position%512 == (256+next_kick_offset(&shot))%512);
      }
    }
  }
}

static void test_basic_actions(void) {
  static const uint8_t fields[] = {0,1,2,0x80,0x81};
  static const uint8_t rolls[] = {0,1,2,3,127,128,254,255};
  unsigned seen = 0;
  memset(ram,0,sizeof ram);
  for(unsigned field = 0; field < sizeof fields; field++)
    for(unsigned sea = 0; sea < 2; sea++)
      for(unsigned flying = 0; flying < 2; flying++)
        for(unsigned level = 1; level <= 50; level++)
          for(unsigned rank = 1; rank <= 8; rank++)
            for(unsigned i = 0; i < sizeof rolls; i++) {
              unsigned side = i%2;
              unsigned actor = side ? 0x1440 : 0x1400;
              ram[0x14c2] = side;
              ram[0x1e7] = fields[field] | (sea ? 4 : 0);
              ram[0x17d2] = flying;
              ram[actor+2] = level;
              ram[actor+20] = rank;
              seed(rolls[i],255-rolls[i]);
              run(0x05af89);
              unsigned action = basic_action(field,sea ? SEA_CELL : LAND_CELL,level,rank,flying,first);
              CHECK(action < 16 && action == ram[0xb7]);
              seen |= 1u << action;
            }
  CHECK(seen == 0xffff);
}

static void test_power_attacks(void) {
  static const unsigned powers[] = {0,1,2,399,400,401,0x3fffff,0x400000,0x800000,0xffffff};
  memset(ram,0,sizeof ram);
  ram[0x1401] = F_GOKU;
  ram[0x1441] = F_KAIWAREMAN;
  unsigned before = check.basicActions;
  for(unsigned i = 0; i < 8192; i++) {
    unsigned side = i%2;
    ram[0x14c2] = side;
    Fighter pair[2];
    for(unsigned j = 0; j < 2; j++) {
      unsigned p = j ? 0x1440 : 0x1400;
      unsigned power = i < 800 ? powers[(i/(j ? 80 : 8))%10] : sample(0x1000000);
      put24(p+7,power);
      ram[p+22] = i < 800 ? 1 : sample(8);
      ram[p+27] = sample(8);
      pair[j] = (Fighter){.power=power,.card.suit=ram[p+22],.school=ram[p+27],
        .schoolBonusAllowed=!check.assets.types[ram[p+1]].noSchoolBonus};
    }
    seed(i/2%4,0);
    run(0x05ba04);
    unsigned chance = power_attack_chance(&pair[side],&pair[1-side]);
    CHECK(ram[0x11] == chance && ram[0x10] == (first < chance));
    /* Run the selector with the same pair, including forced kicks. */
    ram[0x14c7] = (i/8%2 ? 4 : 0) | (i/16%2 ? 64 : 0);
    ram[0x17d2] = i/32%2;
    ram[0x1e7] = i/64%2 ? 4 : 0;
    ram[0x1402+side*64] = 1+sample(50);
    ram[0x1414+side*64] = 1+sample(8);
    run(0x05af59);
    CHECK(!check.failed && check.basicActions == before+i+1);
  }
}

static void test_impacts(void) {
  const unsigned amounts[] = {0, 1, 256, 65536, 0xffffff};
  for(unsigned score = 0; score <= 4; score++) {
    for(unsigned grade = 0; grade <= 4; grade++) {
      for(unsigned i = 0; i < sizeof amounts / sizeof *amounts; i++) {
        entry = 0x05a446;
        Cpu cpu = {.read=read_byte, .write=write_byte, .idle=idle,
                   .k=5, .pc=0xa446, .sp=0x1ff, .mf=true, .i=true};
        ram[0x14cc] = score;
        ram[0x14cd] = grade;
        put24(0x14cf, amounts[i]);
        for(unsigned step = 0; cpu.pc != 0xa46a && cpu.pc != 0xa46b; step++) {
          CHECK(step < 24);
          lakesnes_cpu_runOpcode(&cpu);
        }
        Impact result = classify_impact(score, (DamageRoll){amounts[i], grade});
        CHECK((cpu.pc == 0xa46b) == (result == DEAL_DAMAGE));
        CHECK(cpu.y == (result == ATTACK_MISSED ? 4 : result == GRADE_ZERO ? 7 : 3));
      }
    }
  }
}

static void test_accuracy(void) {
  for(unsigned i = 0; i < 32768; i++) {
    memset(ram, 0, sizeof ram);
    seed(sample(65536), 0);
    ram[0x14c2] = sample(16);
    ram[0x14c7] = sample(4) ? 64 : 8;
    ram[0x14df] = sample(10);
    ram[0x14e8] = sample(12) ? 0 : 2;
    ram[0x14cc] = sample(4);
    ram[0x14cd] = sample(5);
    ram[0x1527] = sample(4) ? 0 : 32;
    ram[0x1528] = sample(4) ? 0 : 128;
    ram[0xb7] = i % 128;
    for(unsigned p = 0x1400; p <= 0x1440; p += 64) {
      ram[p+1] = sample(REV1_ENEMIES);
      ram[p+2] = sample(50);
      put24(p+7, sample(0x1000000));
      ram[p+14] = sample(32);
      ram[p+20] = 1+sample(8);
      ram[p+22] = sample(8);
      ram[p+25] = sample(8) ? 0 : 128;
      ram[p+27] = sample(8);
      ram[p+29] = sample(8) ? sample(30) : 255;
    }
    run(0x05b5e3);
    run(0x05ba8b);
    run(0x05bbf1);
  }
  CHECK(check.accuracyChecks == 32768 && check.followUps == 32768 && check.counters == 32768);
}

static void test_training_duels(void) {
  const unsigned events[] = {67,76};
  const unsigned groups[] = {26,27,82,91};
  for(unsigned e = 0; e < 2; e++)
    for(unsigned g = 0; g < 4; g++)
      for(unsigned time = 0; time < 256; time++) {
        memset(ram, 0, 8192);
        ram[0x1648] = 128;
        ram[0x1d8] = events[e];
        ram[0xea3] = groups[g];
        ram[0x1b6] = time;
        run(0x03d4bf);
        CHECK(ram[0x1b6] == (uint8_t)(time + king_kai_duel(events[e], groups[g])));
      }
}

static void test_goku_return_time(void) {
  for(unsigned time = 0; time < 256; time++) {
    memset(ram, 0, sizeof ram);
    uint8_t flags[32] = {0};
    ram[0x1b6] = time;
    run(0x03ebc9);
    schedule_goku_return(flags, time);
    CHECK(!memcmp(flags, ram+0x170, sizeof flags));
    CHECK(ram[0x1d8] == 78 && ram[0x1648] == 128);
  }
}

static void test_raditz(void) {
  uint8_t flags[32];
  for(unsigned i = 0; i < sizeof flags; i++) flags[i] = ram[0x170+i] = i+1;
  run(0x03ef1a);
  reset_chapter_flags(flags);
  CHECK(!memcmp(flags, ram+0x170, sizeof flags));
  memset(ram, 0, sizeof ram);
  ram[0xea3] = 5;
  for(unsigned phase = 0; phase <= 3; phase++) {
    ram[0x14e8] = phase;
    for(unsigned grade = 0; grade <= 4; grade++) {
      ram[0x14cd] = grade;
      run_effect(0xb9d3, 0, phase == 3 ? 0xba03 : 0xba02);
      CHECK(ram[0x14cd] == raditz_grade(phase, grade));
    }
  }
  for(unsigned sample = 0; sample < 256; sample++) {
    ram[0x2f] = sample;
    run_effect(0x924b, 0, 0x925c);
    CHECK(ram[0x14cf] == struggle_damage(sample));
  }
  static const unsigned amounts[] = {0,1,2,3,127,255,256,511,65535,65536,0xffffff};
  for(unsigned i = 0; i < sizeof amounts / sizeof *amounts; i++) {
    put24(0x14cf, amounts[i]);
    run_effect(0x8a62, 0, 0x8a7f);
    CHECK(shared_damage(amounts[i]) == ram[0x14cf] + 256u*ram[0x14d0] + 65536u*ram[0x14d1]);
  }
  ram[0x14e8] = 2;
  put24(0x14cf, 0);
  run_effect(0xa394, 0x28, 0xa3ad);
  CHECK(ram[0x14cc] == 3 && ram[0x14cd] == 3 && ram[0x14cf] == 255 && ram[0x14d0] == 255);

  memset(ram, 0, sizeof ram);
  ram[0xc35] = 0x20;
  run_effect(0x84e5, 0, 0x854a);
  CHECK(ram[0xc35] == 0x30 && ram[0xc42] == 0x40 && ram[0x1412] == 0x3d);
  run_effect(0x84e5, 0, 0x850f);
  ram[0xc42] = 0xe0;
  ram[0xb00] = 0xc0;
  run_effect(0xac03, 0, 0xac24);
  CHECK(ram[0x14e8] == GOKU_COMMITTED && ram[0xb12] == 0x3c);
  run_effect(0xa8d4, 0x5b, 0xa907);
  CHECK(ram[0x14e8] == RADITZ_HELD);
}

static uint64_t read40(unsigned address) {
  uint64_t value = 0;
  for(unsigned i = 5; i; i--) value = 256*value+ram[address+i-1];
  return value;
}

static void test_damage_arithmetic(void) {
  const uint64_t limit = (UINT64_C(1)<<40)-1;
  const uint64_t values[] = {0,1,2,9,10,255,256,65535,65536,0xffffff,
                             0x1000000,0xffffffff,UINT64_C(1)<<39,limit};
  for(unsigned i = 0; i < sizeof values/sizeof values[0]; i++) {
    for(unsigned j = 0; j < sizeof values/sizeof values[0]; j++) {
      uint64_t a = values[i], b = values[j];
      put24(0x17ea,a);
      ram[0x17ed] = b;
      ram[0x17ee] = b>>8;
      run(0x1c806c);
      CHECK(read40(0x17ef) == (a&0xffffff)*(b&0xffff));
      for(unsigned byte = 0; byte < 5; byte++) {
        ram[0x17ea+byte] = a>>(8*byte);
        ram[0x17ef+byte] = b>>(8*byte);
      }
      run(0x1c8136);
      CHECK(read40(0x17ea) == (b ? a/b : limit));
      CHECK(read40(0x17f4) == (b ? a%b : a));
    }
  }
}

static void test_amount_text(void) {
  for(unsigned amount = 0; ; amount += 4095) {
    uint8_t digits[8];
    TextSpan expected = amount_text(digits,amount);
    put24(0,amount);
    run(0x1c8044);
    CHECK(!memcmp(ram+0x1610,expected.data,expected.size));
    CHECK(ram[0x1610+expected.size] == 255);
    if(amount == 0xffffff) break;
  }
}

static void test_technique_bonus(void) {
  memset(ram,0,sizeof ram);
  for(unsigned move = 0; move < NAMED_TECHNIQUES; move++) {
    for(type = 0; type < REV1_ENEMIES; type++) {
      bool allowed = !check.assets.types[type].noSchoolBonus;
      for(unsigned held = 0; held < 2; held++) {
        for(first = 0; first < 16; first++) {
          bool enemy = (move+type+first)&1;
          ram[0x14c2] = enemy;
          ram[0x14c7] = 0x40;
          ram[0x14e8] = held ? 2 : 0;
          ram[enemy ? 0x1452 : 0x1412] = move;
          ram[enemy ? 0x1401 : 0x1441] = type;
          ram[0x2f] = first+0x90;
          run(0x05b7ac);
          unsigned bonus = technique_bonus(move,allowed,held,first+0x90);
          CHECK(ram[0x10] == bonus);
          CHECK(ram[0x14c7] == (bonus ? 0x42 : 0x40));
          CHECK(ram[0x2f] == first+0x90);
        }
      }
    }
  }
}

static void test_damage(void) {
  static const unsigned powers[] = {0,1,10,338,408,416,6000,40000,800000,7000000,0xffffff};
  for(unsigned i = 0; i < 16384; i++) {
    memset(ram, 0, sizeof ram);
    type = i % REV1_ENEMIES;
    first = i;
    ram[0x14c2] = i & 11;
    ram[0x14c7] = i & 64;
    ram[0x14ea] = i & 128 ? 64 : 0;
    ram[0x14d3] = i / 11 % 8;
    ram[0x14df] = i / 17 % 9;
    ram[0x152d] = ram[0x1536] = i & 32 ? 4 : 0;
    unsigned attacker = i & 1 ? 0x1440 : 0x1400;
    unsigned target = i & 1 ? 0x1400 : 0x1440;
    ram[attacker+1] = type;
    ram[target+1] = (i/5) % REV1_ENEMIES;
    put24(attacker+7, powers[i/7 % 11]);
    put24(target+7, powers[i/11 % 11]);
    ram[target+10] = 1 + i % 250;
    ram[attacker+18] = i & 16 ? 0x21 : 0;
    ram[attacker+20] = i/3 % 9;
    ram[attacker+21] = i/9 % 9;
    ram[target+21] = i/29 % 9;
    ram[attacker+22] = i/13 % 8;
    ram[target+22] = i/31 % 8;
    ram[attacker+30] = i/23 % 43;
    ram[target+23] = i/19 % 70;
    run(i & 4 ? 0x05b7fc : 0x05b801);
  }
  CHECK(check.rolls == 16384);
}

static void check_actor_colors(unsigned slot, FighterSprite sprite) {
  unsigned start = 0x300+32*slot;
  CHECK(!memcmp(ram+start,ram+0x16e1+32*slot,32));
  /* Gravity has no sprite. Its null palette pointer reads scratch RAM. */
  if(sprite.colors == NO_COLORS) return;
  for(unsigned i = 0; i < 16; i++)
    CHECK(fighter_colors[sprite.colors][i] == ram[start+2*i]+256u*ram[start+2*i+1]);
}

static void test_impact_commands(void) {
  static const uint8_t environments[] = {0,1,2,0x80,0x81};
  for(unsigned field = EARTH_FIELD; field <= NAMEK_INTERIOR; field++)
    for(unsigned surface = SEA_CELL; surface <= ROCK_CELL; surface++)
      for(unsigned left = 0; left < 2; left++)
        for(unsigned action = 0; action <= 20; action++)
          for(unsigned grade = 0; grade <= 4; grade++) {
            memset(ram,0,sizeof ram);
            ram[4] = 2;
            ram[0x14cd] = grade;
            ram[0x1e7] = environments[field] | (surface == SEA_CELL ? 4 : 0);
            ram[0xb7] = action;
            ram[0x2f] = left;
            run(0x05da9c);
            ImpactScene scene = impact_scene(field,surface,action,left);
            if(grade != 4 || scene.view == IMPACT_VIEWS) {
              CHECK(!ram[0x15e8]);
            } else {
              CHECK(ram[0x15e8] == 2);
              CHECK(ram[0x121b] == 128+scene.view);
              CHECK(ram[0x121c] == 4+scene.motion);
            }
          }
}

static void test_attack_effects(void) {
  uint8_t effect;
  for(unsigned command = 0xe3; command < 0xf0; command++)
    CHECK(!select_attack_effect(&effect,command,F_GOKU,F_GOKU));
  for(unsigned side = 0; side < 2; side++) {
    unsigned attacker = side ? 0x1440 : 0x1400;
    unsigned actor = side ? 0x1400 : 0x1440;
    memset(ram,0,sizeof ram);
    ram[0x14c2] = side;
    ram[0x20] = actor;
    ram[0x21] = actor>>8;
    for(unsigned command = 0; command < 256; command++) {
      ram[4] = command;
      run(0x05dd29);
      CHECK(ram[0xb6] == battle_focus(command,side));
      if(command >= 0xe3 && command < 0xf0) continue;
      for(unsigned fighter = 0; fighter < REV1_ENEMIES; fighter++) {
        unsigned current = (fighter+1)%REV1_ENEMIES;
        ram[4] = command;
        ram[attacker+0x20] = fighter;
        ram[actor+1] = current;
        run(0x05ddf4);
        CHECK(select_attack_effect(&effect,command,fighter,current));
        CHECK(effect == ram[4]);
      }
    }
  }
}

static void test_contacts(void) {
  EnemyPosition hit;
  CHECK(!melee_contact(&hit,SHEET_COUNT,1,false,128,112));
  CHECK(!melee_contact(&hit,0,0,false,128,112));
  CHECK(!melee_contact(&hit,0,CONTACT_POINTS+1,true,128,112));
  const int positions[] = {-24,-1,0,12,128,244,255,256,279};
  for(unsigned left = 0; left < 2; left++) {
    unsigned target = left ? 0x1400 : 0x1440;
    unsigned attacker = left ? 0x1440 : 0x1400;
    memset(ram,0,sizeof ram);
    ram[0x14c2] = left;
    for(unsigned sheet = 0; sheet < SHEET_COUNT; sheet++)
      for(unsigned point = 1; point <= CONTACT_POINTS; point++)
        for(unsigned i = 0; i < sizeof positions/sizeof *positions; i++) {
          int x = positions[i], y = (point+sheet+i)%3*127;
          unsigned pose = (sheet*10+point)%128;
          ram[4] = point;
          ram[0x4f] = i;
          ram[attacker+0x21] = 128+pose;
          ram[target+0x34] = sheet;
          ram[target+0x24] = x;
          ram[target+0x25] = (uint16_t)x >> 8;
          ram[target+0x26] = y;
          ram[0x1552] = 0;
          inspectCue = CUE_SILENT;
          run(0x05df60);
          bool shown = melee_contact(&hit,sheet,point,left,x,y);
          CHECK(shown == (ram[0x1552] == 128));
          CHECK(inspectCue == strike_sound(pose,i&1));
          if(shown) CHECK(hit.x == ram[0x1554] && hit.y == ram[0x1556]);
        }
  }
}

static void test_combinations(void) {
  for(unsigned side = 0; side < 2; side++)
    for(unsigned id = 0; id < COMBINATIONS; id++) {
      memset(ram,0,sizeof ram);
      unsigned attack = side ? 0x1440 : 0x1400;
      unsigned guard = side ? 0x1400 : 0x1440;
      ram[0x14c2] = side;
      ram[attack+0x2c] = ram[guard+0x2c] = 128+id;
      ram[attack+0x21] = ram[guard+0x21] = 9;
      ram[guard+0x24] = 128;
      ram[guard+0x26] = 112;
      ram[guard+0x34] = SHEET_NAPPA;
      for(unsigned tick = 0; ; tick++) {
        CHECK(tick < 256);
        CombinationFrame frame = combination_frame(&combinations[id],tick,0);
        ram[0x1552] = 0;
        ram[0x4f] = tick;
        inspectCue = CUE_SILENT;
        /* Let the guard request contact while the previous attack
         * pose is still visible. No sprite transfer delays here. */
        ram[0x20] = guard;
        ram[0x21] = guard >> 8;
        run(0x05dec3);
        ram[0x20] = attack;
        ram[0x21] = attack >> 8;
        run(0x05dec3);
        CHECK(frame.finished == (ram[guard+0x30] == 255));
        CHECK(frame.finished == (ram[attack+0x30] == 255));
        CHECK(frame.attack == (ram[attack+0x21]&127));
        CHECK(frame.guard == (ram[guard+0x21]&127));
        bool contact = frame.point && !frame.flashAge;
        CHECK(contact == !!ram[0x1552]);
        CHECK(inspectCue == (contact ? strike_sound(frame.previousAttack,tick&1) : CUE_SILENT));
        if(contact) {
          EnemyPosition hit;
          CHECK(melee_contact(&hit,SHEET_NAPPA,frame.point,side,128,112));
          CHECK(hit.x == ram[0x1554] && hit.y == ram[0x1556]);
        }
        if(frame.finished) break;
      }
    }
}

static void test_battle_sequences(void) {
  /* Compare each handoff to an action, a line of dialogue or the exit.
   * Every nonempty party mask exercises the scan for the nth hero. */
  for(unsigned mask = 0; mask < (1u<<ALLY_SLOTS); mask++) {
    unsigned cue = mask ? 23 : 19;
    Hero party[ALLY_SLOTS] = {0};
    memset(ram,0,sizeof ram);
    for(unsigned i = 0; i < ALLY_SLOTS; i++) {
      bool present = (mask>>i)&1;
      party[i] = (Hero){.active=true,.type=i+1,.hp=present};
      ram[0xb00+32*i] = present ? 0xc0 : 0x80;
      ram[0xb01+32*i] = party[i].type;
    }
    ram[0x15e8] = cue;
    run(0x05c468);
    ScriptedBattle scene;
    CHECK(prepare_scripted_battle(&scene,cue,false,party,NULL,0));
    for(unsigned n = 0; ; n++) {
      CHECK(n <= 14);
      inspectCue = 0;
      run(0x0592a4);
      BattleScriptStep step = advance_scripted_battle(&scene,party);
      CHECK(scene.step == ram[0xac]);
      CHECK(scene.hero == ram[0x1401] && scene.enemyFirst == ram[0x14c2]);
      CHECK(scene.action == ram[0xb7] && scene.score == ram[0x14cc] && scene.grade == ram[0x14cd]);
      CHECK(scene.damage == ram[0x14cf]+256u*ram[0x14d0]);
      if(step == BATTLE_SCRIPT_END) { CHECK(!inspectCue); break; }
      if(step == BATTLE_SCRIPT_LINE) CHECK(inspectCue == 256u+scene.line);
      else CHECK(inspectCue == scene.action);
    }
  }
}

static void test_scripted_battles(void) {
  Hero party[ALLY_SLOTS] = {0};
  ScriptedBattle scene;
  uint8_t selections[3] = {255,255,255};
  CHECK(!prepare_scripted_battle(&scene,31,false,party,selections,0));
  CHECK(!prepare_scripted_battle(&scene,23,false,party,selections,0));
  CHECK(!prepare_scripted_battle(&scene,30,false,party,selections,0));
  for(unsigned slot = 0; slot < ALLY_SLOTS; slot++) {
    for(unsigned cue = 15; cue <= 31; cue++) {
      bool exercise = cue == 31;
      memset(ram,0,sizeof ram);
      ram[0x1d6] = exercise ? 0x60 : (slot%3)*32;
      ram[0x15e8] = cue;
      ram[0xb8] = ram[0xb9] = ram[0x1433] = ram[0x1473] = 0xff;
      memset(ram+0x1502,0xff,4);
      ram[0x14e8] = 7;
      ram[0x14c2] = ram[0x14cc] = ram[0x14cd] = 255;
      for(unsigned i = 0; i < ALLY_SLOTS; i++) {
        party[i] = (Hero){.active=true,.hp=i >= slot,.type=i+1};
        ram[0xb00+32*i] = i >= slot ? 0xc0 : 0x80;
        ram[0xb01+32*i] = party[i].type;
      }
      for(unsigned i = 0; i < 3; i++) {
        selections[i] = i < slot%3 ? 255 : (slot+i+1)%ALLY_SLOTS;
        ram[0xd92+i] = selections[i] == 255 ? 255 : 16*selections[i];
      }
      CHECK(prepare_scripted_battle(&scene,cue,exercise,party,selections,7));
      inspectCue = 0;
      run(0x05c468);
      CHECK(ram[0x15e8] == (exercise || cue < 16 ? cue : 0));
      if(!inspectCue) {
        CHECK(scene.kind == SCENE_PASS);
      } else if(inspectCue == 255) {
        CHECK(scene.kind == SCENE_CANCEL);
      } else {
        CHECK(scene.kind == (ram[0xab] == 28 ? SCENE_EXERCISE : SCENE_PAIR));
        CHECK(scene.action == inspectCue && scene.hero == ram[0x1401] && scene.enemy == ram[0x1441]);
        CHECK(!ram[0xb8] && !ram[0xb9] && !ram[0x1433] && !ram[0x1473]);
        for(unsigned i = 0; i < 4; i++) CHECK(!ram[0x1502+i]);
        CHECK(scene.score == ram[0x14cc] && scene.grade == ram[0x14cd]);
        CHECK(scene.result == ram[0x14e8] && scene.savedResult == ram[0x14e9]);
        CHECK(scene.enemyFirst == ram[0x14c2]);
        CHECK(scene.guest == (ram[0x1480] ? ram[0x1480] : EMPTY_ENEMY));
        CHECK(scene.guestX == ram[0x1484] && scene.guestY == ram[0x1486]);
      }
    }
  }
}

static void test_battle_effects(void) {
  for(unsigned fighter = 0; fighter < REV1_ENEMIES; fighter++) {
    memset(ram,0,sizeof ram);
    ram[0x1420] = fighter;
    ram[0x1434] = fighter_sprites[fighter].sheet;
    ram[0x1424] = 64;
    ram[0x17ea] = 112;
    for(int height = -5; height <= 32; height++) {
      ram[0x1426] = 112-height;
      inspectCue = EMPTY_SHADOW;
      run_with_x(0x05c341,0x1400);
      CHECK(inspectCue == shadow_layout(fighter,height));
      if(inspectCue != EMPTY_SHADOW) {
        CHECK(ram[10] == 112+fighter_layouts[fighter].anchor.y);
        CHECK(ram[12] == (ram[0x1434] == 0 || ram[0x1434] == 5 ? 62 : 64));
      }
    }
    for(unsigned flags = 0; flags < 8; flags++) {
      ram[0x1400] = (flags & 2 ? 32 : 0) | (flags & 4 ? 4 : 0);
      ram[0x1ee] = flags & 1 ? 128 : 0;
      run_with_x(0x05c1c8,0x1400);
      CHECK(inspectCue == 128u+fighter_light(fighter,flags&1,flags&2,flags&4));
    }
  }
  for(unsigned action = 0; action < 128; action++)
    for(unsigned mode = 0; mode < 4; mode++)
      for(unsigned scene = 18; scene <= 24; scene++) {
        ram[0xb7] = action;
        ram[0x1506] = mode;
        ram[0x14c1] = scene;
        inspectCue = 0;
        run(0x05c2e2);
        CHECK(inspectCue == show_battle_shadows(action,scene,mode == 1));
      }

  const unsigned effects[] = {1,2,128};
  for(unsigned i = 0; i < sizeof effects/sizeof *effects; i++) {
    memset(ram,0,sizeof ram);
    ram[0x1552] = effects[i];
    ram[0x1553] = 12;
    for(int left = 12; left >= 0; left--) {
      inspectCue = EMPTY_SHADOW;
      run(0x05c2b3);
      CHECK(inspectCue == timed_ground_layout(effects[i],left));
      CHECK(ram[0x1552] == (left > 1 ? effects[i] : 0));
    }
  }

  for(unsigned sheet = 18; sheet <= 21; sheet++)
    for(unsigned d = 0; d < 2; d++)
      for(unsigned pending = 0; pending < 2; pending++)
        for(unsigned left = 0; left <= STORY_FADE_FRAMES; left++) {
          memset(ram,0,sizeof ram);
          ram[0x1474] = sheet;
          ram[0x1421] = pending ? 128 : 0;
          ram[0x1429] = (d == FADE_OUT ? 128 : 0) + left+1;
          ram[0x804] = 16; /* Pending eight-byte transfer at $00:1000. */
          ram[0x806] = 8;
          memset(ram+0x1000,255,8);
          run(0x05c1ee);
          FighterFade fade = {.remaining=left+1, .leaving=d == FADE_OUT, .reload=pending};
          uint8_t mask = 255;
          bool masked = tick_fighter_fade(&fade,sheet,&mask);
          CHECK(masked == (!pending && (fade.leaving || sheet == 18 || sheet == 21)));
          for(unsigned i = 0; i < 8; i++) CHECK(ram[0x1000+i] == mask);
          CHECK((ram[0x1429]&127) == fade.remaining && ram[0x1421] == 128*fade.reload);
        }

  for(unsigned scene = 16; scene <= 30; scene++) {
    memset(ram,0,sizeof ram);
    ram[0x14c1] = scene;
    ram[0x14e9] = 42;
    inspectCue = 0;
    run(0x05c41f);
    BattleExit exitState;
    CHECK(scripted_battle_exit(&exitState,scene,42));
    CHECK(exitState.state == ram[0x24] && exitState.result == ram[0x14e8]);
    CHECK(!ram[0x14c1] && ram[0x1220] == exitState.advance);
    CHECK(inspectCue == (exitState.playSound ? 0x84 : 0));
  }
}

static void test_actor_setup(void) {
  static const unsigned hp[] = {0,34,35,50};
  for(unsigned id = 0; id < REV1_ENEMIES; id++) {
    for(unsigned route = 0; route < 6; route++) {
      bool gravity = route < 4;
      unsigned action = gravity ? 0x70 : route == 4 ? 0x44 : 0x5c;
      MeleeScene scene = {.hero=id, .enemy=REV1_ENEMIES-1-id,
                          .enemyHp=gravity ? hp[route] : 50, .enemyMaxHp=50};
      memset(ram,0,sizeof ram);
      ram[0x1401] = scene.hero;
      ram[0x1441] = scene.enemy;
      ram[0x14d5] = scene.enemy;
      ram[0xb7] = action;
      ram[0x1d6] = gravity ? 128 : 0;
      ram[0xe03] = scene.enemyHp;
      ram[0xe0a] = scene.enemyMaxHp;
      run(0x05b045);
      CHECK(ram[0x715] == 2);
      for(unsigned side = 0; side < 2; side++) {
        FighterStart start;
        CHECK(place_battle_fighter(&start,&scene,side,action,scene.enemy,gravity));
        const uint8_t *actor = ram+0x1420+64*side;
        CHECK(actor[0] == start.fighter && actor[20] == start.sprite.sheet);
        CHECK((actor[1]&127) == start.pose && (actor[1]>>7) == start.visible);
        CHECK((actor[2]>>6) == start.mirror);
        CHECK(actor[4]+256u*actor[5] == start.x && actor[6]+256u*actor[7] == start.y);
        check_actor_colors(side+1,start.sprite);
      }
    }
  }
  /* Pose 30 selects the alternate colours even without action $5C. */
  memset(ram,0,sizeof ram);
  ram[0x1420] = F_GOHAN;
  ram[0x1421] = 128+30;
  ram[0x1422] = 2;
  run_with_x(0x05c07b,0x1400);
  check_actor_colors(1,battle_sprite(F_GOHAN,0,30));
}

/* The colour change happens once per eight frames. Test all RGB555
 * inputs in blocks of sixteen, including black and saturated channels. */
static void test_fighter_flashes(void) {
  for(unsigned light = RED_FLASH; light <= KNOCKOUT_FLASH; light++) {
    memset(ram,0,sizeof ram);
    ram[0x153b] = light;
    ram[0x4f] = 4;
    for(unsigned base = 0; base < 32768; base += PALETTE_COLORS) {
      Palette original;
      for(unsigned i = 0; i < PALETTE_COLORS; i++) {
        original.colors[i] = base+i;
        ram[0x320+2*i] = base+i;
        ram[0x321+2*i] = (base+i)>>8;
      }
      Palette current = original;
      CHECK(tick_fighter_flash(&current,&original,light,4));
      run(0x05c0ed);
      for(unsigned i = 0; i < PALETTE_COLORS; i++)
        CHECK(current.colors[i] == ram[0x320+2*i]+256u*ram[0x321+2*i]);
    }
  }

  memset(ram,0,sizeof ram);
  Palette original = {{0,0x318c,0x0421,0x7fff}}, current = original;
  for(unsigned i = 0; i < PALETTE_COLORS; i++) {
    ram[0x1721+2*i] = original.colors[i];
    ram[0x1722+2*i] = original.colors[i]>>8;
  }
  ram[0x153c] = KI_FLASH;
  for(unsigned frame = 0; frame <= 14; frame++) {
    ram[0x4f] = frame;
    if(frame == 14) ram[0x153c] = 128;
    unsigned uploads = ram[0x715];
    run(0x05c0ed);
    bool upload = tick_fighter_flash(&current,&original,frame == 14 ? NORMAL_POSE : KI_FLASH,frame);
    CHECK(ram[0x715] == uploads+upload);
    for(unsigned i = 0; i < PALETTE_COLORS; i++)
      CHECK(current.colors[i] == ram[0x340+2*i]+256u*ram[0x341+2*i]);
  }
  CHECK(!ram[0x153c]);
}

static void test_animation_selection(void) {
  static const unsigned limits[] = {0,1,9,10,50,101,1000,65535};
  unsigned seen = 0;
  for(unsigned i = 0; i < sizeof limits/sizeof *limits; i++) {
    unsigned max = limits[i];
    for(unsigned hp = 0; hp <= max; hp++) {
      /* Cover every HP for small encounters, both sides of each threshold
       * and the endpoints for larger training opponents. */
      if(max > 101 && hp && hp != max && (10*hp+10 < 4*max || 10*hp > 4*max+10) &&
         (10*hp+10 < 7*max || 10*hp > 7*max+10)) continue;
      for(unsigned side = 0; side < 2; side++) {
        for(unsigned roll = 0; roll < 4; roll++) {
          memset(ram,0,sizeof ram);
          seed(0xfffc+roll,123);
          ram[0x1d6] = 128;
          ram[0x14c2] = side;
          ram[0xe03] = hp;
          ram[0xe04] = hp>>8;
          ram[0xe0a] = max;
          ram[0xe0b] = max>>8;
          run(0x05aed7);
          unsigned action = training_action(hp,max,side,first);
          CHECK(inspectCue == action && ram[0xb6] == 2);
          CHECK(first == ram[0x2f]+256u*ram[0x30]);
          CHECK(action >= TRAINING_ACTION && action < TRAINING_ACTION+12);
          seen |= 1u << (action-TRAINING_ACTION);
        }
      }
    }
  }
  CHECK(seen == 0xfff);
  const unsigned heroes[] = {F_GOKU,F_YAJIROBE,F_GOHAN16};
  for(unsigned i = 0; i < 3; i++)
    for(unsigned large = 0; large < 2; large++)
      for(unsigned side = 0; side < 2; side++)
        for(unsigned message = 327; message <= 329; message++) {
          memset(ram,0,sizeof ram);
          ram[0x1401] = heroes[i];
          ram[0x1441] = large ? F_VEGETA17 : F_RADITZ;
          ram[0x14c2] = side;
          ram[0x14e4] = message;
          ram[0x14e5] = message>>8;
          Accuracy attack = {
            .attacker.schoolBonusAllowed = side ? !large : i != 2,
            .target.schoolBonusAllowed = side ? i != 2 : !large
          };
          run(0x05aed7);
          CHECK(inspectCue == special_action(heroes[i],message == 0x148,&attack));
        }
}

/* Map 7, script 301. Run the entire strike routine for either side,
 * varying both attack ranks, every accuracy sample and the prior miss. */
static void test_gravity_strikes(void) {
  BattleRules rules = battle_rules(&check.assets);
  Hero heroes[ALLY_SLOTS] = {{.active=true,.type=F_GOKU,.level=8,.hp=157,.maxHp=157,
                             .power=3150,.rating=2,.ki=40,.maxKi=40}};
  EnemyParty foes = {.count=1,.slots={{.present=true,.type=F_GRAVITY1,.level=5,.hp=50,
                                      .maxHp=50,.power=9800,.rating=2,.defense=20}}};
  unsigned misses = 0, hits = 0;
  for(unsigned n = 0; n < 4096; n++) {
    bool enemy = n & 1, bonus = n & 2;
    BattleCard goku = {1+n/4%8,1+n/32%8,n/16%8};
    BattleCard gravity = {1+n/32%8,1+n/4%8,n/8%8};
    foes.slots[0].card = gravity;
    PlayerHand hand = {.count=1,.cards={goku}};
    Encounter b;
    CHECK(begin_encounter(&b,rules,26,heroes,&foes,&hand));
    CHECK(choose_gravity_card(&b,0));
    b.gravityBonus = bonus;
    /* Start after initiative and targeting. Gravity has already
     * sampled the strategy and selected Goku by this point. */
    RandomStreams setup = {0};
    CHECK(prepare_round_moves(&b,&setup));
    b.pendingActor = (Turn){enemy ? ENEMY_TURN : ALLY_TURN,0};
    b.activeMove = enemy ? b.orders.enemies[0].move : b.orders.heroes[0].move;
    b.targets = (TargetList){.count=1};
    memset(ram,0,sizeof ram);
    seed(n/256,123);
    ram[0xb7] = enemy ? 0x71 : 0x72;
    ram[0x14c2] = enemy;
    ram[0x14d3] = bonus;
    for(unsigned i = 0; i < 2; i++) {
      unsigned at = i ? 0x1440 : 0x1400;
      BattleCard card = i ? gravity : goku;
      ram[at] = i ? 0x40 : 0xc0;
      ram[at+1] = i ? F_GRAVITY1 : F_GOKU;
      ram[at+2] = i ? 5 : 8;
      ram[at+3] = ram[at+10] = i ? 50 : 157;
      put24(at+7,i ? 9800 : 3150);
      ram[at+14] = 2;
      ram[at+20] = card.attack;
      ram[at+21] = card.defense;
      ram[at+22] = card.suit;
      ram[at+23] = i ? 20 : 30;
      ram[at+27] = i ? 0 : 1;
      ram[at+29] = 16;
      ram[at+30] = i ? 1 : 4;
    }
    run(0x05899c);
    RandomStreams rng = {first,second};
    TurnResult turn;
    CHECK(play_turn(&b,&rng,(TurnInput){.accuracy=first,.blockReactions=true},&turn));
    CHECK(turn.actor.side == (enemy ? ENEMY_TURN : ALLY_TURN));
    CHECK(turn.basicAction == training_action(50,50,enemy,first));
    CHECK(turn.score == ram[0x14cc] && b.gravityBonus == ram[0x14d3]);
    CHECK(turn.damage.damage == ram[0x14cf]+256u*ram[0x14d0]+65536u*ram[0x14d1]);
    CHECK(turn.damage.grade == ram[0x14cd]);
    CHECK(rng.first == ram[0x2f]+256u*ram[0x30] && rng.second == ram[0x31]+256u*ram[0x32]);
    if(turn.score) hits++;
    else misses++;
  }
  CHECK(misses && hits);
}

/* Start after target selection. Carry the same combatants through
 * $05:899C and the counter decision at $05:8BFA without resetting RAM. */
static void test_ordinary_strikes(void) {
  BattleRules rules = battle_rules(&check.assets);
  unsigned counters = 0, misses = 0, hits = 0;
  for(unsigned n = 0; n < 4096; n++) {
    memset(ram,0,sizeof ram);
    bool enemy = n & 1;
    Encounter b = {.rules=rules,.phase=TAKING_TURNS,.orders.ready=true,
      .pendingActor={enemy ? ENEMY_TURN : ALLY_TURN,0},.targets.count=1,
      .enemies.count=1,.orders.allySpent={7},.orders.enemySpent={7}};
    b.heroes[0] = (Hero){.active=true,.type=F_GOKU,.level=8,.power=500,
                         .hp=900,.maxHp=900,.rating=2};
    b.round.allies[0].card = (BattleCard){1+n/2%8,1+n/16%8,n/8%8};
    b.enemies.slots[0] = (Enemy){.present=true,.type=F_SAIBAMAN,.level=8,.power=600,
      .hp=900,.maxHp=900,.rating=2,.defense=25,.school=2,.card={1+n/16%8,1+n/2%8,n/32%8}};
    b.activeMove = (ResolvedMove){0,9,4};
    ram[0x14c2] = ram[0x14dc] = enemy;
    ram[0x14df] = 1;
    ram[0xb7] = 1;
    for(unsigned i = 0; i < 2; i++) {
      unsigned at = i ? 0x1440 : 0x1400;
      BattleCard card = i ? b.enemies.slots[0].card : b.round.allies[0].card;
      ram[at] = i ? 0x40 : 0xc0;
      ram[at+1] = i ? F_SAIBAMAN : F_GOKU;
      ram[at+2] = 8;
      put24(at+3,900);
      put24(at+7,i ? 600 : 500);
      put24(at+10,900);
      ram[at+14] = 2;
      ram[at+20] = card.attack;
      ram[at+21] = card.defense;
      ram[at+22] = card.suit;
      ram[at+23] = i ? 25 : rules.catalog->types[F_GOKU].defense;
      ram[at+27] = i ? 2 : rules.catalog->types[F_GOKU].school;
      ram[at+29] = 9;
      ram[at+30] = 4;
    }
    TurnInput input = {.action=1,.accuracy=n/128%16,.followUp=31,.counter=n/2048};
    seed(input.accuracy,0);
    run(0x05899c);
    RandomStreams rng = {0};
    TurnResult turn;
    CHECK(play_turn(&b,&rng,input,&turn));
    CHECK(turn.score == ram[0x14cc] && !turn.followedUp);
    CHECK(turn.damage.damage == ram[0x14cf]+256u*ram[0x14d0]+65536u*ram[0x14d1]);
    CHECK(turn.damage.grade == ram[0x14cd]);
    if(turn.score) hits++;
    else misses++;
    ram[0x2f] = input.counter;
    run(0x058bfa);
    CHECK(turn.countered == !!(ram[0x14c2] & 2));
    if(!turn.countered) continue;
    counters++;
    CHECK(turn.reactionDamage.damage == ram[0x14cf]+256u*ram[0x14d0]+65536u*ram[0x14d1]);
    CHECK(turn.reactionDamage.grade == ram[0x14cd]);
  }
  CHECK(counters && misses && hits);
}

static void test_pair_move(void) {
  BattleRules rules = battle_rules(&check.assets);
  for(unsigned n = 0; n < 512; n++) {
    memset(ram,0,sizeof ram);
    unsigned actor = n & 1 ? F_BURTER : F_JEICE;
    unsigned partner = n & 2 ? F_GINYU98 : actor == F_BURTER ? F_JEICE : F_BURTER;
    unsigned position = n/4%8, rank = 1+n/32%8, ki = n & 256 ? 100 : 0;
    Encounter b = {.rules=rules,.phase=TAKING_TURNS,.orders.ready=true,
      .pendingActor={ENEMY_TURN,2},.targets.count=1,.activeMove={41,16,24},
      .enemies.count=2,.orders.enemySpent={[2]=7}};
    b.heroes[0] = (Hero){.active=true,.type=F_GOKU,.hp=900,.maxHp=900,.power=1000};
    b.enemies.slots[1] = (Enemy){.present=true,.type=partner,.hp=100};
    b.enemies.slots[2] = (Enemy){.present=true,.type=actor,.hp=100,.ki=ki,
                                 .power=500,.card={rank,3,5}};
    b.plans[2] = (EnemyCommand){4,position,false};
    b.orders.enemies[2].move = b.activeMove;
    ram[0xe20] = ram[0xe40] = 64;
    ram[0xe21] = partner;
    ram[0xe41] = actor;
    ram[0xe45] = ki;
    ram[0xe52] = ram[0x1452] = 41;
    ram[0xe53] = position;
    ram[0xe54] = rank;
    ram[0xe56] = 5;
    ram[0x145d] = 16;
    ram[0x145e] = 24;
    ram[0x14c2] = 1;
    ram[0x14c5] = 64;
    type = actor;
    run(0x038752); /* Move list used by the Ki cost scan. */
    type = 0;
    run(0x05865d);
    TurnResult turn;
    RandomStreams rng = {0};
    CHECK(play_turn(&b,&rng,(TurnInput){.blockReactions=true},&turn));
    CHECK(turn.move.id == ram[0x1452] && turn.move.parameter == ram[0x145d]);
    CHECK(turn.move.strength == ram[0x145e] && b.plans[2].nextPosition == ram[0xe53]);
    CHECK(b.orders.enemies[2].move.id == ram[0xe52]);
  }
}

static void test_hits(void) {
  static const unsigned targets[] = {3,0x35,0x36,0x37,0x1e};
  static const unsigned amounts[] = {0,1,7,8,30,31,37,299,300,301,65535,65536,0xffffff};
  unsigned trials = 0;
  for(unsigned i = 0; i < 320; i++) {
    for(unsigned k = 0; k < sizeof amounts / sizeof *amounts; k++) {
      memset(ram, 0, sizeof ram);
      first = i;
      second = amounts[k];
      type = targets[i/64];
      ram[0x14c2] = i & 1;
      ram[0x1700] = i/2 % 4;
      ram[0xea3] = i & 8 ? 0x51 : 0;
      ram[0x15f1] = i & 16 ? 2 : 0;
      ram[0x14e8] = 2; /* avoid the animation upload */
      ram[0x17c1] = type;
      unsigned target = i & 1 ? 0x1400 : 0x1440;
      ram[target] = 0xc0;
      ram[target+1] = type;
      put24(target+3, i & 32 ? 310 : 8);
      put24(0x14cf, amounts[k]);
      run(0x05a46b);
      trials++;
    }
  }
  CHECK(check.hits == trials);
}

static void test_card_drops(void) {
  for(type = 0; type < REV1_GROUPS; type++) {
    for(unsigned roll = 0; roll < 16; roll++) {
      memset(ram,0,sizeof ram);
      ram[0xea3] = type;
      seed(0x7ab0+roll,0x2310);
      CardDrops drops = victory_cards(type,0x7ab0+roll);
      run(0x05b131);
      CHECK(!memcmp(drops.cards,ram+0x14f6,CARD_DROP_SLOTS));
      CHECK(ram[0x2f] == 0xb0+roll && ram[0x30] == 0x7a);
    }
  }
}

static void test_experience(void) {
  for(type = 0; type < REV1_ENEMIES; type++) {
    for(unsigned slot = 0; slot < ENEMY_SLOTS; slot++) {
      memset(ram, 0, sizeof ram);
      ram[0xe00 + 32*slot] = 0x40;
      ram[0xe01 + 32*slot] = type;
      ram[0x14c5] = 32 * slot;
      put24(0x14f3, 0xdeadbe);
      ram[0x14ea] = 0xc0;
      run(0x059701);
      CHECK(!ram[0x14ea]);
      run(0x1d8c33);
      put24(0x14f3, 0xfffffe);
      run(0x1d8c33);
    }
  }
  CHECK(check.rewardStarts == 525 && check.defeats == 1050);
  unsigned trials = 0;
  for(type = 0; type < GROWTH_PATHS; type++) {
    const GrowthPath *path = &check.assets.growth[type];
    for(unsigned level = 1; level <= MAX_LEVEL; level++) {
      unsigned threshold = level < path->maximum ? path->levels[level].experience : 100;
      unsigned amounts[] = {0, threshold-1, threshold, threshold+1, 1000000,
                            0x800000,0xffffff,1000000,1000000};
      for(unsigned k = 0; k < sizeof amounts / sizeof *amounts; k++) {
        memset(ram, 0, sizeof ram);
        unsigned offset = 32 * k;
        ram[0x14f9] = offset;
        ram[0x14fa] = offset >> 8;
        unsigned hero = 0xb00 + offset;
        ram[hero] = k == 7 ? 0x80 : 0xc0;
        ram[hero+1] = k == 8 ? 0x4a : 0;
        ram[hero+2] = level;
        ram[hero+28] = type;
        ram[hero+12] = 19;
        put24(hero+7, 0xfffffe);
        put24(hero+15, k >= 6 ? 100 : 0);
        put24(0x14f3, amounts[k]);
        first = level;
        second = k;
        run(0x058fae);
        trials++;
      }
    }
  }
  CHECK(check.awards == trials);
}

static void test_openings(void) {
  unsigned results[3] = {0};
  for(unsigned i = 0; i < 8192; i++) {
    memset(ram, 0, sizeof ram);
    ram[0xea2] = i >> 4;
    ram[0x1ae] = i >> 3;
    ram[0xea0] = i % 6;
    for(unsigned j = 0; j < i / 6 % 10; j++)
      place(0xb00 + j * 32, (i * 29 + j) * 401);
    for(unsigned j = 0; j < ram[0xea0]; j++)
      place(0xe00 + j * 32, (i * 53 + j) * 109);
    seed(i, 0xffff);
    run(0x01f871);
    CHECK((ram[0xea2] >> 6) < 3);
    results[ram[0xea2] >> 6]++;
    run(0x01d4d5);
    ram[0xc41] = (i / 32 % 4) * 32;
    run(0x01ad04);
  }
  CHECK(check.openings == 8192 && results[0] && results[1] && results[2]);
  CHECK(check.openingScripts == 8192 && check.retreats == results[2]);
  CHECK(check.escapeChecks == 8192);
}

static void test_escape_penalties(void) {
  unsigned before = check.penalties;
  /* Independently exercise each attack and defense rank at the floor,
   * one step above it and above the lockout threshold. */
  for(unsigned base = 1; base <= 2; base++) {
    for(unsigned mask = 0; mask < (1u << (HAND_SIZE * 2)); mask++) {
      memset(ram, 0, sizeof ram);
      ram[0xc41] = 128;
      for(unsigned i = 0; i < HAND_SIZE; i++) {
        uint8_t *p = ram + 0x143 + 6*i;
        p[0] = base + ((mask >> (2*i)) & 1);
        p[1] = base + ((mask >> (2*i+1)) & 1);
        p[2] = (mask+i)%7;
      }
      run(0x0198b3);
      CHECK((ram[0xc41] == 128) == (base == 1 || mask == 0));
    }
  }
  CHECK(check.penalties == before + 2048);
}

static void test_new_party(void) {
  memset(ram, 0, sizeof ram);
  run(0x01c236);
  run(0x03ea95);
  CHECK(check.newParties == 1 && check.recruits == 2);
  unsigned trials = 0;
  for(type = 0; type < 12; type++) {
    const GrowthPath *path = &check.assets.growth[type];
    unsigned levels = path->fixedStats ? check.assets.growth[0].maximum : path->maximum;
    for(unsigned level = 1; level <= levels; level++) {
      for(unsigned i = 0; i < ALLY_SLOTS; i++) {
        memset(ram, 0, sizeof ram);
        /* A new recruit replaces old totals even in a reused slot. */
        memset(ram + 0xb00 + 32*i, 0xa5, 32);
        ram[0x10] = type;
        ram[0x11] = level;
        run_with_x(0x03b203, 32*i);
        CHECK(ram[0xb1c+32*i] == type);
        trials++;
      }
    }
  }
  CHECK(trials == 4725 && check.recruits == trials + 2);

  /* $03:C30B requests path 8 at level 36. The template supplies level
   * 25, but the experience lookup still uses the requested level. */
  memset(ram, 0, sizeof ram);
  ram[0x10] = 8;
  ram[0x11] = 36;
  run(0x03b203);
  CHECK(check.recruit.level == 25 && check.recruit.hp == 375 && check.recruit.ki == 100);
  CHECK(check.recruit.experience == check.assets.growth[0].levels[35].experience);
  ram[0x1bb] = 1;
  check.exitPhase = VICTORY;
  run(0x06e835);
  CHECK(check.field.heroes[0].rating == check.assets.growth[0].levels[24].rating);
}

static void put_member(unsigned p, Hero hero) {
  if(!hero.active) return;
  ram[p] = hero_available(&hero) ? 0xc0 : 0x80;
  ram[p+1] = hero.type;
  ram[p+2] = hero.level;
  put24(p+3, hero.hp);
  put24(p+5, hero.ki);
  put24(p+7, hero.power);
  put24(p+10, hero.maxHp);
  put24(p+12, hero.maxKi);
  ram[p+14] = hero.rating;
  put24(p+15, hero.experience);
  ram[p+28] = hero.path;
}

static void test_interception(void) {
  const unsigned forms[] = {F_GOKU,F_VEGETA,F_VEGETA17,F_VEGETA80};
  for(unsigned i = 0; i < 1024; i++) {
    memset(ram,0,sizeof ram);
    Encounter b = {.rules=battle_rules(&check.assets),.group=23,.phase=TAKING_TURNS,
                   .pendingActor={ENEMY_TURN,0},.targets.count=1,.orders.ready=true};
    b.heroes[0] = (Hero){.type=F_GOKU,.active=true,.hp=100};
    b.heroes[3] = (Hero){.type=forms[i%4],.active=true,.hp=120,.power=100+i};
    b.round.allies[3].card = (BattleCard){1+i%8,2,3};
    b.orders.heroes[3].move.strength = 1+i%17;
    b.enemies.count = 2;
    b.enemies.slots[1].present = true;
    b.enemies.slots[0] = (Enemy){.present=true,.type=F_COPYMAN,.hp=80,.maxHp=80,
                                .power=300,.card={2,4,1},.defense=25,
                                .school=b.rules.catalog->types[F_COPYMAN].school};
    put_member(0xb00,b.heroes[0]);
    put_member(0xb60,b.heroes[3]);
    ram[0xb74] = b.round.allies[3].card.attack;
    ram[0xb76] = 3;
    ram[0xb7b] = b.rules.catalog->types[b.heroes[3].type].school;
    ram[0x145b] = b.enemies.slots[0].school;
    ram[0xb7e] = b.orders.heroes[3].move.strength;
    ram[0x1441] = F_COPYMAN;
    put24(0x1447,300);
    ram[0x144a] = 80;
    ram[0x1455] = 4;
    ram[0x1456] = 1;
    ram[0x1457] = 25;
    ram[0x14df] = b.sequence.count = i%5;
    ram[0x2f] = i/4;
    run(0x058cdd);
    RandomStreams rng = {0};
    TurnResult out;
    CHECK(play_turn(&b,&rng,(TurnInput){.followUp=i/4},&out));
    CHECK(out.intercepted == (ram[0x14cc] == 0xf0));
    CHECK(out.retreated != out.intercepted);
    if(out.intercepted) {
      CHECK(out.reactionDamage.grade == ram[0x14cd]);
      CHECK(out.reactionDamage.damage == ram[0x14cf]+256u*ram[0x14d0]+65536u*ram[0x14d1]);
      CHECK(!b.escapedEnemies && b.enemies.slots[0].present == !out.reactionHit.defeated);
    } else CHECK(b.escapedEnemies && !b.enemies.slots[0].present);
  }
}


/* The round scan and the later turn check are separate. Use the
 * original message selection to tell fear from the strength boost. */
static void test_gohan_reaction(void) {
  const unsigned forms[] = {F_GOHAN,F_GOHAN16,F_GOHAN63,F_GOHAN66,F_GOHAN76,F_GOHAN77,F_GOKU};
  const unsigned powers[][2] = {
    {400,3999}, {400,4000}, {400,4001}, {1677721,0xffffff}, {1677722,0xffffff}
  };
  const unsigned health[][2] = {
    {10,100}, {10,101}, {19,191}, {20,255}, {0,100}
  };
  BattleRules rules = battle_rules(&check.assets);
  for(unsigned form = 0; form < sizeof forms/sizeof forms[0]; form++)
    for(unsigned level = 10; level <= 11; level++)
      for(unsigned p = 0; p < sizeof powers/sizeof powers[0]; p++)
        for(unsigned h = 0; h < sizeof health/sizeof health[0]; h++)
          for(unsigned state = 0; state < 6; state++) {
            memset(ram,0,sizeof ram);
            type = forms[form];
            Encounter b = {.rules=rules,.phase=TAKING_TURNS};
            unsigned slot = (p+2*h)%ALLY_SLOTS;
            unsigned other = (slot+1)%ALLY_SLOTS;
            unsigned foe = (p+h)%ENEMY_SLOTS;
            b.heroes[slot] = (Hero){.active=true,.type=type,.level=level,.hp=100,.maxHp=100,
                                    .power=powers[p][0],.path=PATH_GOHAN};
            b.heroes[other] = (Hero){.active=true,.type=F_PICCOLO,.hp=health[h][0],
                                     .maxHp=health[h][1],.withdrawn=state == 5};
            put_member(0xb00+32*slot,b.heroes[slot]);
            put_member(0xb00+32*other,b.heroes[other]);
            if(state != 1) {
              b.round.allies[slot] = (Initiative){{4,2,3},0,READY_TO_ACT};
              ram[0xb18+32*slot] = 0x80;
            }
            b.enemies.slots[foe] = (Enemy){.present=state != 2,.power=powers[p][1]};
            ram[0xe00+32*foe] = state == 2 ? 0 : 0x40;
            put24(0xe07+32*foe,powers[p][1]);
            if(state == 3) b.gohan = GOHAN_POWER;
            if(state == 4) b.gohan = GOHAN_FEAR;
            ram[0x14ea] = state == 3 ? 0x51 : state == 4 ? 0x82 : 3;
            RandomStreams rng = {0};
            CHECK(prepare_round_moves(&b,&rng));
            run(0x05ac26);
            ram[0x1401] = type;
            run(0x05860a);
            unsigned message = ram[0x14e4];
            CHECK(message == (b.orders.gohan == GOHAN_POWER ? 0xef :
                              b.orders.gohan == GOHAN_FEAR ? 0xee : 0));
            if(message) run(0x058db2);
            CHECK(!!(ram[0x14ea]&0x40) == (b.gohan == GOHAN_POWER || b.orders.gohan == GOHAN_POWER));
            CHECK(!!(ram[0x14ea]&0x80) == (b.gohan == GOHAN_FEAR || b.orders.gohan == GOHAN_FEAR));
          }
}

/* Replay a replacement draw all the way through technique selection.
 * Include manual commands as well as both sides of Auto. */
static void test_repeat_moves(void) {
  BattleRules rules = battle_rules(&check.assets);
  for(type = 0; type < REV1_ENEMIES; type++)
    for(unsigned mode = 0; mode < 3; mode++)
      for(unsigned n = 0; n < 128; n++) {
        bool enemy = mode == 2;
        unsigned actor = enemy ? 0xe00 : 0xb00;
        unsigned ki = n < 32 ? 0 : n < 64 ? 3 : 80;
        unsigned position = n%8 == 7 ? 255 : n%8;
        memset(ram,0,sizeof ram);
        place(actor,400);
        ram[actor+1] = type;
        ram[actor+3] = ram[actor+10] = 100;
        ram[actor+5] = ki;
        ram[actor+19] = position;
        ram[actor+24] = 0xc0;
        ram[actor+27] = rules.catalog->types[type].school;
        ram[0xd81] = mode ? 128 : 0;
        ram[0x1bb] = ram[0xea0] = 1;
        seed(n*37,n*11+23);
        RandomStreams rng = {first,second};
        Encounter b = {.rules=rules,.phase=TAKING_TURNS,.autoHeroes=mode != 0};
        b.enemies.count = 1;
        if(enemy) {
          b.enemies.slots[0] = (Enemy){.present=true,.type=type,.hp=100,.maxHp=100,.ki=ki,.power=400};
          b.orders.enemySpent[0] = 4;
          b.plans[0].nextPosition = position;
        } else {
          b.heroes[0] = (Hero){.active=true,.type=type,.hp=100,.maxHp=100,.ki=ki,.power=400};
          b.orders.allySpent[0] = 4;
          b.heroCycles[0] = position;
        }
        Turn turn = {enemy ? ENEMY_TURN : ALLY_TURN,0};
        CHECK(prepare_repeat_move(&b,turn,&rng));
        run(enemy ? 0x05a0c6 : 0x05a056);
        Initiative ready = enemy ? b.round.enemies[0] : b.round.allies[0];
        const PlannedMove *order = enemy ? b.orders.enemies : b.orders.heroes;
        bool group = enemy ? b.plans[0].autoTarget : b.menu.targets[0] == AUTO_TARGET;
        CHECK(ready.state == READY_TO_ACT);
        CHECK(ready.card.attack == ram[actor+20] && ready.card.defense == ram[actor+21]);
        CHECK(ready.card.suit == ram[actor+22]);
        CHECK((enemy ? b.plans[0].nextPosition : b.heroCycles[0]) == ram[actor+19]);
        CHECK(order->move.id == ram[actor+18]);
        CHECK(order->move.parameter == ram[actor+29] && order->move.strength == ram[actor+30]);
        CHECK(ram[actor+24] == (group || order->groupAttack ? 0xcf : 0xc7));
        CHECK(rng.first == ram[0x2f]+256u*ram[0x30] && rng.second == ram[0x31]+256u*ram[0x32]);
      }
}

static void test_action_cost(void) {
  for(type = 0; type < REV1_ENEMIES; type++)
    for(unsigned enemy = 0; enemy < 2; enemy++)
      for(unsigned mode = 0; mode < 8; mode++)
        for(unsigned sample = 0; sample < 4; sample++)
          for(unsigned spent = 0; spent <= 7; spent++) {
            memset(ram,0,sizeof ram);
            unsigned actor = enemy ? 0x1440 : 0x1400;
            unsigned command = enemy ? 0xe18 : 0xb18;
            ram[actor+1] = type;
            ram[actor+25] = mode == 1 ? 128 : 0;
            ram[0x14c2] = enemy;
            ram[0x14c7] = mode == 2 ? 1 : mode == 3 ? 4 : mode == 4 ? 8 : 0;
            ram[0x14eb] = mode == 5 ? 0x81 : 0x82;
            ram[0x14ea] = mode == 6 ? 0x51 : mode == 7 ? 0x50 : 0;
            ram[command] = 0x8b | (spent << 4);
            ram[0x2f] = sample;
            ram[0] = 0x70;
            run(0x059f07);
            unsigned cost = action_cost(&check.assets.types[type],enemy ? ENEMY_TURN : ALLY_TURN,
                                        sample,mode >= 1 && mode <= 4,mode == 5,mode == 6);
            unsigned total = spent+cost < 7 ? spent+cost : 7;
            CHECK(ram[command] == (0x8b | (total << 4)));
            CHECK(ram[0x2f] == sample);
          }
}

static void test_vegeta_reaction(void) {
  BattleRules rules = battle_rules(&check.assets);
  for(unsigned slot = 0; slot < ALLY_SLOTS; slot++)
    for(unsigned frame = 0; frame < 8; frame++)
      for(unsigned start = 0; start < 4; start++)
        for(unsigned mode = 0; mode < 7; mode++) {
          memset(ram,0,sizeof ram);
          Encounter b = {.rules=rules,.vegetaUsed=mode == 1};
          ram[0x14ed] = b.vegetaUsed ? 0x83 : 0;
          ram[0x4f] = frame;
          ram[0x2f] = 32*start;
          for(unsigned i = 0; i < ALLY_SLOTS; i++) {
            bool vegeta = slot == i;
            unsigned path = vegeta ? PATH_VEGETA : mode == 5 && i < 5 ? 11 : PATH_GOKU;
            bool active = vegeta || mode != 6 || i == (slot+8)%ALLY_SLOTS;
            unsigned form = vegeta ? (mode == 2 ? F_VEGETA79 : F_VEGETA80) : F_GOKU;
            b.heroes[i] = (Hero){.active=active,.hp=30,.path=path,.type=form};
            unsigned p = 0xb00+32*i;
            put_member(p,b.heroes[i]);
            if(!active || (vegeta ? mode == 3 : mode == 4)) continue;
            b.round.allies[i] = (Initiative){{i+1,3,2},0,READY_TO_ACT};
            ram[p+24] = 0x80;
            ram[p+20] = i+1;
            ram[p+21] = 3;
            ram[p+22] = 2;
          }
          VegetaReaction v = check_vegeta(&b,frame,ram[0x2f]);
          run(0x05acde);
          CHECK(b.vegetaUsed == !!ram[0x14ed]);
          VegetaAction action = ram[0x14eb] == 0x80 ? VEGETA_REFUSES :
                                ram[0x14eb] == 0x83 ? VEGETA_SHIELD :
                                ram[0x14ed] == 0x81 ? VEGETA_FIRST : VEGETA_NORMAL;
          CHECK(v.action == action);
          if(action != VEGETA_NORMAL) CHECK(v.slot == slot);
          if(action == VEGETA_SHIELD) {
            CHECK(b.heroes[v.shield].type == ram[0x14ec]);
            CHECK(ram[0xb18+32*v.shield] == 0xf0);
          }
          for(unsigned i = 0; i < ALLY_SLOTS; i++) {
            Initiative t = b.round.allies[i];
            unsigned p = 0xb00+32*i;
            CHECK(ram[p+24] == (t.state == UNCOMMITTED ? 0 : t.state == READY_TO_ACT ? 0x80 : 0xf0));
            CHECK(ram[p+20] == t.card.attack && ram[p+21] == t.card.defense && ram[p+22] == t.card.suit);
          }
          CHECK(check_vegeta(&b,frame,0).action == VEGETA_NORMAL);
        }
}

static void compare_member(unsigned p, Hero hero) {
  const uint8_t *record = ram+p;
  CHECK(hero.active == ((record[0]&0xc0) != 0));
  if(!hero.active) return;
  CHECK(hero.path == record[28] && hero.type == record[1] && hero.level == record[2]);
  CHECK(hero.hp == record[3]+256u*record[4]);
  CHECK(hero.ki == record[5]+256u*record[6]);
  CHECK(hero.power == record[7]+256u*record[8]+65536u*record[9]);
  CHECK(hero.maxHp == record[10]+256u*record[11]);
  CHECK(hero.maxKi == record[12]+256u*record[13]);
  CHECK(hero.rating == record[14]);
  CHECK(hero.experience == record[15]+256u*record[16]+65536u*record[17]);
}

/* Run the real interruption, including the reserve list and the copy
 * of Frieza's record. Recovery training happens later in the chapter. */
static void test_frieza_interruption(void) {
  for(unsigned group = 85; group <= 110; group += 25)
    for(unsigned counter = 1; counter <= 6; counter++)
      for(unsigned mask = 0; mask < 256; mask++) {
        memset(ram,0,sizeof ram);
        StoryCursor story = {.event=63,.battleStage=3};
        Encounter fight = {.group=group,.roundCounter=counter-1,.rules=battle_rules(&check.assets)};
        FieldParty party = {0};
        ram[0x1648] = 128;
        ram[0x1d8] = story.event;
        ram[0x1661] = story.battleStage;
        ram[0xea3] = group;
        ram[0xc40] = counter;
        party.saved[PATH_GOKU] = (Hero){.active=true,.level=40,.hp=1,.maxHp=350};
        put_member(0x2800,party.saved[PATH_GOKU]);
        for(unsigned i = 0; i < 8; i++) {
          unsigned path = 8-i;
          Hero hero = {.active=true,.type=path,.path=path,.level=32,.power=80000+i,
                       .hp=mask&(1u<<i) ? 42+i : 0,.ki=30+i,.maxHp=300,.maxKi=95};
          fight.heroes[i] = hero;
          put_member(0xb00+32*i,hero);
        }
        put24(0xe03,1050+mask);
        put24(0xe0a,1800);
        run(0x03dd83);
        bool interrupt = goku_recovery_due(&story,&fight);
        CHECK(interrupt == !!(ram[0x171]&1));
        if(!interrupt) continue;
        CHECK(ram[0x24] == 135 && ram[0x2ae0] == counter && ram[0x1bb] == 1);
        CHECK(!memcmp(ram+0x2b00,ram+0xe00,32*ENEMY_SLOTS));
        CHECK(recover_goku(&party,&fight));
        CHECK(!memcmp(ram+0x2aa0,party.previousOrder,party.previousCount));
        CHECK(ram[0x2aa0+party.previousCount] == 255);
        for(unsigned path = 0; path <= 8; path++)
          compare_member(0x2800+32*path,party.saved[path]);
        compare_member(0xb00,party.saved[PATH_GOKU]);
        CHECK(party.heroes[0].level == 47 && party.heroes[0].hp == party.heroes[0].maxHp);
        for(unsigned i = 1; i < ALLY_SLOTS; i++) compare_member(0xb00+32*i,party.heroes[i]);
      }
}

/* Run one command through the ROM's actor dispatcher. The actor
 * stores a relative cursor, even for jumps to absolute addresses. */
static unsigned actor_command(unsigned action, unsigned actor, unsigned cursor) {
  ram[0xb7] = action;
  ram[0x20] = actor;
  ram[0x21] = actor>>8;
  ram[actor+0x35] = cursor;
  ram[actor+0x36] = cursor>>8;
  inspectCue = UINT32_MAX;
  run(0x05ca90);
  return ram[actor+0x35]+256u*ram[actor+0x36];
}

static void check_held_pose(unsigned action, unsigned actor, unsigned cursor,
                            unsigned duration, unsigned pose) {
  for(unsigned frame = 1; frame <= duration; frame++) {
    unsigned next = actor_command(action,actor,cursor);
    CHECK(next == cursor+(frame == duration ? 3 : 0));
    CHECK((ram[actor+0x21]&127) == pose);
  }
}

static void check_ape_travel(GreatApe *ape, unsigned target, unsigned cursor,
                             bool retreat, unsigned distance, unsigned tempo) {
  ram[0x14c8] = tempo;
  for(unsigned frame = 1; frame <= 120; frame++) {
    unsigned next = actor_command(0x20,target,cursor);
    bool finished = move_great_ape(ape,retreat,64,distance,tempo);
    CHECK(next == cursor+(finished ? 4 : 0));
    CHECK(ape->x == (int16_t)(ram[0x150b]+256*ram[0x150c]));
    CHECK(ape->travelFrames == ram[0x1512]);
    if(finished) return;
  }
  CHECK(false);
}

/* $1E:92BB is the Great Ape target branch of action $20. Follow both
 * sides through the approach and the recoil after a hit. */
static void test_ape_layer(void) {
  const unsigned branch = 0x92bb-0x918c;
  const unsigned tempos[] = {16,21,24,32};
  for(unsigned side = 0; side < 2; side++)
    for(unsigned gohan = 0; gohan < 2; gohan++)
      for(unsigned i = 0; i < sizeof tempos/sizeof tempos[0]; i++) {
        memset(ram,0,sizeof ram);
        ram[0x14c2] = side;
        unsigned target = side ? 0x1400 : 0x1440;
        unsigned id = gohan ? F_GOHAN16 : F_VEGETA17;
        ram[target+1] = id;
        GreatApe ape = great_ape_layer(id,!side,true,false);
        CHECK(actor_command(0x20,target,branch+12) == branch+16);
        CHECK(ram[0x1507] == 1 && ram[0x1508] == 2*ape.gohan);
        CHECK(ram[0x150f] == 64*ape.mirrored && ram[0x1510] == ape.defender);
        CHECK(actor_command(0x20,target,branch+16) == branch+21);
        enter_great_ape(&ape,16);
        CHECK(ram[0x150d] == ape.y && ram[0x150c] == 0x81);
        CHECK(actor_command(0x20,target,branch+21) == branch+21);
        ram[0x1507] = 5; /* Sprite upload complete. */
        CHECK(actor_command(0x20,target,branch+21) == branch+23);
        check_ape_travel(&ape,target,branch+27,false,160,tempos[i]);
        CHECK(actor_command(0x20,target,branch+58) == branch+63);
        place_great_ape(&ape,0,24);
        CHECK(ram[0x150d] == ape.y);
        check_ape_travel(&ape,target,branch+63,true,24,tempos[i]);
      }
}

static void test_ape_exit(void) {
  /* The first two reactions share the target slot. The last one
   * removes the attacker as soon as the beam leaves the screen. */
  static const struct {
    unsigned action, cursor, stop;
    bool attacker;
  } exits[] = {
    {0x6b,0xb96a-0xb8c8,0,false},
    {0x22,0x97cd-0x95b0,32,false},
    {0x21,0x93e2-0x933b,1,true}
  };
  for(unsigned i = 0; i < sizeof exits/sizeof exits[0]; i++) {
    memset(ram,0,sizeof ram);
    unsigned actor = exits[i].attacker ? 0x1400 : 0x1440;
    unsigned cursor = exits[i].cursor;
    GreatApe ape = great_ape_layer(F_GOHAN16,!exits[i].attacker,!exits[i].attacker,false);
    ram[0x1507] = 5;
    ram[0x1560] = 1;
    unsigned duration = exits[i].stop ? exits[i].stop : 148;
    for(unsigned frame = 0; frame < duration; frame++) {
      ram[0x4f] = frame;
      unsigned next = actor_command(exits[i].action,actor,cursor);
      bool done = lower_great_ape(&ape,exits[i].stop,frame);
      CHECK(done == (frame+1 == duration) && next == cursor+(done ? 3 : 0));
      CHECK(ape.x == (int16_t)(ram[0x150b]+256*ram[0x150c]));
      CHECK(ape.y == ram[0x150d]);
      CHECK(ape.visible == (ram[0x1507] != 0) && ape.visible == ram[0x1560]);
    }
  }
}

static void test_double_pass(void) {
  for(unsigned side = 0; side < 2; side++) {
    memset(ram,0,sizeof ram);
    ram[0x14c2] = side;
    unsigned actor = side ? 0x1440 : 0x1400;
    unsigned target = side ? 0x1400 : 0x1440;
    CHECK(actor_command(0x2c,actor,16) == 17 && ram[0x15e8] == 2);
    CHECK(actor_command(0x2c,actor,38) == 40 && inspectCue == CUE_RUSH);
    for(unsigned hit = 0; hit < 2; hit++) {
      ram[0x14cc] = hit;
      for(unsigned grade = 0; grade <= 4; grade++) {
        ram[0x14cd] = grade;
        CHECK(actor_command(0x2c,actor,64) == (hit ? 85 : 69));
        CHECK(actor_command(0x2c,target,23) == (hit ? 36 : 28));
      }
    }
    ram[actor+1] = F_TENNENMAN;
    CHECK(actor_command(0x2c,target,38) == 44);
    ram[actor+1] = F_SAIBAMAN;
    CHECK(actor_command(0x2c,target,38) == 41);
  }
}

/* The adjacent bytes $10 $0F are a fade with a duration operand.
 * A standalone $0F instead waits for the camera to stop. */
static void test_story_actor_commands(void) {
  for(unsigned side = 0; side < 2; side++) {
    memset(ram,0,sizeof ram);
    ram[0x14c2] = side;
    unsigned actor = side ? 0x1440 : 0x1400;
    unsigned target = side ? 0x1400 : 0x1440;
    ram[0x14ff] = 1;
    CHECK(actor_command(0x1b,actor,4) == 6 && ram[actor+0x29] == 15);
    CHECK(!ram[target+0x29]);
    CHECK(actor_command(0x1b,target,2) == 4 && ram[target+0x29] == 15);
    CHECK(ram[0x14ff] == 1);
    for(unsigned tick = 1; tick <= 30; tick++)
      CHECK(actor_command(0x1b,actor,6) == (tick == 30 ? 8 : 6));

    /* Nail and Frieza meet after entering from the same edge. */
    CHECK(actor_command(0x1a,actor,5) == 10);
    CHECK(actor_command(0x1a,target,0) == 5);
    CHECK(ram[actor+0x24] == 32 && ram[actor+0x25] == 1 && ram[actor+0x26] == 80);
    CHECK(ram[target+0x24] == 96 && ram[target+0x25] == 1 && ram[target+0x26] == 72);
    CHECK(actor_command(0x1a,actor,30) == 35);
    CHECK(actor_command(0x1a,target,17) == 22);
    CHECK(ram[actor+0x24] == 64 && ram[target+0x24] == 192);
    ram[0x14ff] = 128;
    CHECK(actor_command(3,target,97) == 97);
    ram[0x14ff] = 0;
    CHECK(actor_command(3,target,97) == 98);
  }
}

static void test_form_changes(void) {
  unsigned actor = 0x1440;
  memset(ram,0,sizeof ram);
  ram[0x14c2] = 1;
  ram[actor+1] = F_ZARBON;
  ram[actor+0x34] = SHEET_ZARBON;
  CHECK(actor_command(0x2a,actor,11) == 14);
  CHECK(actor_command(0x2a,actor,14) == 17);
  check_held_pose(0x2a,actor,23,ZARBON_WINDUP,PALM_READY);
  CHECK(actor_command(0x2a,actor,33) == 35 && inspectCue == CUE_FORM_CHANGE);
  CHECK(actor_command(0x2a,actor,37) == 39 && inspectCue == CUE_FORM_CHANGE);
  unsigned cursor = 35;
  for(unsigned tick = ZARBON_WINDUP; tick < ZARBON_SCRIPT_TICKS-FORM_HOLD; tick++) {
    unsigned next = actor_command(0x2a,actor,cursor);
    if(next != cursor) {
      if(next == 37) next = 39; /* second sound */
      cursor = actor_command(0x2a,actor,next);
      CHECK(ram[actor+1] == F_ZARBON);
      CHECK(ram[actor+0x20] == zarbon_form(tick+1));
      CHECK(ram[actor+0x34] == fighter_sprites[zarbon_form(tick+1)].sheet);
    }
  }
  CHECK(cursor == 57 && zarbon_form(ZARBON_SCRIPT_TICKS-1) == F_ZARBONCHANGED);

  ram[actor+1] = F_FRIEZA1;
  ram[actor+0x34] = SHEET_FRIEZA1;
  CHECK(actor_command(0x2a,actor,11) == 64);
  cursor = 98;
  for(unsigned stage = 0; stage < FRIEZA_STAGES; stage++) {
    for(unsigned cut = 0; cut < FRIEZA_STAGE_CUTS; cut++) {
      AwakeningPose pose = frieza_growth(stage,cut);
      check_held_pose(0x2a,actor,cursor,pose.frames,pose.pose);
      cursor += 3;
    }
  }
  CHECK(cursor == 206);
  CHECK(actor_command(0x2a,actor,212) == 214 && ram[actor+0x20] == F_FRIEZA2);
  ram[actor+1] = F_FRIEZA3;
  ram[actor+0x34] = SHEET_FRIEZA3;
  CHECK(actor_command(0x2a,actor,11) == 14);
  CHECK(actor_command(0x2a,actor,14) == 61);
  CHECK(actor_command(0x2a,actor,61) == 226);
  CHECK(actor_command(0x2a,actor,373) == 375 && ram[actor+0x20] == F_FRIEZA4);
}

static void test_projectile_casts(void) {
  /* Follow the selector and its long jumps until the first frame
   * command. Check even mismatched records and sheets so that either
   * kind of comparison taking priority by mistake will fail. */
  static const unsigned entrance[CAST_STYLE_COUNT] = {
    [CAST_STANDARD]=0x9a18, [CAST_NAPPA]=0x9a81, [CAST_SOFUTO]=0xacf5,
    [CAST_VEGETA]=0x9ab1, [CAST_DODORIA]=0x9b30, [CAST_ZARBON]=0x9b75,
    [CAST_GINYU]=0x9be1, [CAST_FRIEZA]=0x9c45, [CAST_FINAL_FORM]=0x9cb1
  };
  for(unsigned side = 0; side < 2; side++) {
    unsigned actor = side ? 0x1440 : 0x1400;
    unsigned target = side ? 0x1400 : 0x1440;
    memset(ram,0,sizeof ram);
    ram[0x14c2] = side;
    for(unsigned sheet = 0; sheet < SHEET_COUNT; sheet++) {
      ram[actor+0x34] = sheet;
      for(unsigned action = 0x27; action <= 0x29; action += 2) {
        for(unsigned fighter = 0; fighter < REV1_ENEMIES; fighter++) {
          ram[actor+1] = fighter;
          unsigned cursor = 2;
          while(cursor < 32) {
            unsigned next = actor_command(action,actor,cursor);
            CHECK(next > cursor);
            cursor = next;
          }
          if(cursor >= 119 && cursor <= 134) cursor = actor_command(action,actor,cursor);
          CHECK(0x99f8+cursor == entrance[projectile_cast(fighter,sheet)]);
        }
        CHECK(actor_command(action,actor,54) == (sheet == SHEET_GOHAN ? 63 : 57));
        CHECK(actor_command(action,actor,404) == (sheet == SHEET_ZARBON ? 415 : 407));
        CHECK(actor_command(action,actor,609) == (sheet == SHEET_FRIEZA2 ? 667 : 612));
      }
      static const unsigned actions[] = {0x24,0x27,0x28,0x29,0x30,0x3c,0x53,0x54,0x55};
      for(unsigned school = 0; school < 8; school++) {
        ram[actor+0x1b] = school;
        for(unsigned i = 0; i < sizeof actions/sizeof actions[0]; i++) {
          unsigned action = actions[i];
          unsigned cursor = actor_command(action,target,0);
          bool extended = uses_extended_impact(action-0x1f,sheet,school,F_GOKU,SHEET_GOKU);
          unsigned skip = action == 0x29 ? 10 : 5;
          CHECK(cursor == (extended ? skip : 2));
        }
      }
    }
    /* Isolate the shared target check at $05:D232. Scripted changes
     * can update the displayed fighter separately from the sheet. */
    ram[actor+0x1b] = 6;
    ram[actor+0x34] = SHEET_FRIEZA2;
    for(unsigned fighter = 0; fighter < REV1_ENEMIES; fighter++) {
      ram[target+0x20] = fighter;
      for(unsigned sheet = 0; sheet < SHEET_COUNT; sheet++) {
        ram[target+0x34] = sheet;
        bool beam = uses_extended_impact(5,SHEET_FRIEZA2,6,fighter,sheet);
        bool frieza = uses_extended_impact(10,SHEET_FRIEZA2,6,fighter,sheet);
        CHECK(actor_command(0x24,target,0) == (beam ? 5 : 2));
        CHECK(actor_command(0x29,target,0) == (frieza ? 10 : 2));
      }
    }
  }
}

static void test_barrage_scripts(void) {
  /* Ages of alternating stop and launch commands from the sound port.
   * The last launch is the explosion, which replaces the flight loop. */
  static const unsigned cues[4][8] = {
    {415,419,479,483,543,547,574,583},
    {415,419,479,483,512,559,587,596},
    {415,419,448,495,525,572,600,609},
    {384,428,458,505,535,582,610,619}
  };
  for(unsigned hits = 1; hits <= 4; hits++) {
    MeleeScene scene = {.beamImpact=DEAL_DAMAGE,.barrageHits=hits};
    unsigned next = 0;
    for(unsigned age = 297; age < barrage_duration(&scene); age++) {
      SoundCue expected = CUE_SILENT;
      if(next < 8 && age == cues[hits-1][next]) {
        expected = next == 7 ? CUE_BEAM_HIT : next%2 ? CUE_BARRAGE_FLIGHT : CUE_STOP;
        next++;
      }
      CHECK(barrage_sound(&scene,age) == expected);
    }
    CHECK(next == 8);
  }

  static const unsigned actions[] = {0x22,0x26,0x2e,0x49};
  static const unsigned cast[] = {216,241,266}, castJump[] = {303,342,381};
  static const unsigned defend[] = {26,48,73}, defendJump[] = {79,179,285};
  for(unsigned side = 0; side < 2; side++) {
    unsigned actor = side ? 0x1440 : 0x1400;
    unsigned target = side ? 0x1400 : 0x1440;
    memset(ram,0,sizeof ram);
    ram[0x14c2] = side;
    for(unsigned i = 0; i < 4; i++) {
      unsigned action = actions[i];
      /* $49 redirects both actors before the hit-count decisions. */
      CHECK(actor_command(action,actor,170) == (action == 0x49 ? 175 : 173));
      if(action == 0x49) continue;
      for(unsigned hits = 1; hits <= 4; hits++) {
        ram[0x14d3] = hits;
        for(unsigned j = 0; j < 3; j++) {
          bool taken = hits == 4-j;
          CHECK(actor_command(action,actor,cast[j]) == (taken ? castJump[j] : cast[j]+3));
          CHECK(actor_command(action,target,defend[j]) == (taken ? defendJump[j] : defend[j]+3));
          ram[0x14d4] = 0;
          CHECK(actor_command(action,actor,cast[j]+11) == cast[j]+13);
          CHECK(ram[0x14d4] == j+1);
        }
      }
    }
  }
}

static void test_technique_scripts(void) {
  for(unsigned side = 0; side < 2; side++) {
    unsigned actor = side ? 0x1440 : 0x1400;
    unsigned target = side ? 0x1400 : 0x1440;
    memset(ram,0,sizeof ram);
    ram[0x14c2] = side;
    /* Kamehameha branches on the sheet, not the party record. */
    for(unsigned sheet = 0; sheet < SHEET_COUNT; sheet++) {
      ram[actor+0x34] = sheet;
      BeamStyle style = beam_style(sheet);
      BeamEntrance entry = beam_entrance(style);
      unsigned start = actor_command(0x24,actor,13);
      if(start == 16) start = actor_command(0x24,actor,start);
      CHECK(rom[0xf1882+start+1] == entry.backdrop);
      unsigned position = start+(style == BEAM_CLOSEUPS ? 6 : 7);
      CHECK(actor_command(0x24,actor,position) == position+5);
      CHECK(ram[actor+0x24] == entry.x && ram[actor+0x26] == entry.y);
      CHECK(actor_command(0x24,actor,position+7) == position+9);
      CHECK((ram[actor+0x21]&127) == entry.charge);
      if(style != BEAM_CLOSEUPS)
        check_held_pose(0x24,actor,position+16,2,entry.release);
    }

    BeamEntrance goku = beam_entrance(BEAM_CLOSEUPS);
    ram[actor+0x34] = SHEET_GOKU;
    for(unsigned school = 0; school < 8; school++) {
      ram[actor+27] = school;
      for(unsigned i = 0; i < BEAM_CLOSEUP_COUNT; i++) {
        unsigned at = 129+16*i;
        CHECK(actor_command(0x24,actor,at) == at+1);
        CHECK(ram[actor+0x24] == 128 && ram[actor+0x26] == 95);
        check_held_pose(0x24,actor,at+3,BEAM_HOLD,school == 6 ? 39 : BEAM_CLOSEUP_POSE);
        CHECK(actor_command(0x24,actor,at+6) == at+11);
        CHECK(ram[actor+0x24] == BEAM_CAST_X && ram[actor+0x26] == BEAM_CAST_Y);
        bool last = i+1 == BEAM_CLOSEUP_COUNT;
        check_held_pose(0x24,actor,at+13,last ? 2 : BEAM_HOLD,last ? goku.release : goku.charge);
      }
    }
    CHECK(actor_command(0x24,actor,209) == 211 && inspectCue == kamehameha_sound(218));
    CHECK(actor_command(0x24,actor,216) == 218 && inspectCue == 128+kamehameha_sound(218));
    CHECK(kamehameha_sound(284) == CUE_STOP);
    CHECK(actor_command(0x24,actor,228) == 230 && inspectCue == kamehameha_sound(287));

    check_held_pose(0x20,actor,19,SHOCK_WINDUP,PALM_READY);
    CHECK(actor_command(0x20,actor,22) == 24 && (ram[actor+0x21]&127) == PALM_RELEASE);
    CHECK(actor_command(0x20,actor,27) == 29 && inspectCue == CUE_SHOCK_CHARGE);
    check_held_pose(0x23,actor,17,FLARE_WINDUP,PALM_READY);
    CHECK(actor_command(0x23,actor,24) == 26 && inspectCue == CUE_SOLAR_FLARE);
    for(unsigned i = 0; i < FLARE_REACTIONS; i++)
      check_held_pose(0x23,target,31+3*i,FLARE_HOLD,flare_reaction(i));
    /* A miss, a blocked hit and grade zero all keep the target
     * standing. The Great Ape and ordinary scripts differ in length. */
    for(unsigned hit = 0; hit < 2; hit++)
      for(unsigned grade = 0; grade <= 4; grade++) {
        ram[0x14cc] = hit;
        ram[0x14cd] = grade;
        bool blinded = hit && grade >= 2;
        CHECK(actor_command(0x23,target,61) == (blinded ? 71 : 67));
        CHECK(actor_command(0x23,target,94) == (blinded ? 103 : 100));
      }
    for(unsigned id = 0; id < REV1_ENEMIES; id++) {
      ram[target+1] = id;
      bool ape = great_ape_form(id);
      CHECK(actor_command(0x23,target,2) == (ape ? 7 : 5));
      CHECK(actor_command(0x23,target,23) == (ape ? 75 : 26));
      CHECK(actor_command(0x20,target,4) == (ape ? 9 : 7));
      ram[actor+1] = id;
      CHECK(actor_command(0x21,actor,2) == (ape ? 112 : 5));
    }
  }
}

/* Relative offsets of the paired exchange commands on a successful hit.
 * The ROM has separate attack and guard streams even when both actions
 * share a combination. Exercise each stream through its own pointer. */
static void test_melee_openings(void) {
  static const struct { unsigned action, attack, guard; } hits[] = {
    {0,50,38}, {1,42,38}, {2,8,5}, {3,34,22}, {4,50,38}, {5,18,38},
    {6,8,5}, {7,39,27}, {8,18,10}, {11,8,5}, {12,8,5}, {13,16,10}
  };
  for(unsigned side = 0; side < 2; side++)
    for(unsigned i = 0; i < sizeof hits/sizeof *hits; i++) {
      unsigned action = hits[i].action;
      unsigned attack = side ? 0x1440 : 0x1400;
      unsigned guard = side ? 0x1400 : 0x1440;
      memset(ram,0,sizeof ram);
      ram[0x14c2] = side;
      CHECK(actor_command(action,attack,hits[i].attack) == hits[i].attack+2);
      CHECK(actor_command(action,guard,hits[i].guard) == hits[i].guard+2);
      unsigned pair = ram[attack+0x2c];
      CHECK(pair >= 128 && pair < 128+COMBINATIONS && ram[guard+0x2c] == pair);
      for(unsigned grade = 0; grade <= 4; grade++) {
        MeleeMove move = melee_move(action,true,grade);
        CHECK(move != MELEE_MOVES);
        CHECK(melee_opening(move) == &combinations[pair-128]);
      }
    }
}

static void test_dash_scripts(void) {
  const unsigned actions[] = {14,15,16,17,19,20};
  for(unsigned side = 0; side < 2; side++)
    for(unsigned i = 0; i < sizeof actions/sizeof *actions; i++) {
      unsigned action = actions[i];
      unsigned attack = side ? 0x1440 : 0x1400;
      unsigned guard = side ? 0x1400 : 0x1440;
      memset(ram,0,sizeof ram);
      ram[0x14c2] = side;
      CHECK(actor_command(action,attack,0) == 2);
      CHECK(ram[attack+0x21] == 128+DASH_START);
      CHECK(actor_command(action,attack,5) == 7);
      CHECK(ram[attack+0x21] == 128+dash_strike_pose(action >= 19));
      /* The defender remains blocked until the attack reaches it. */
      CHECK(actor_command(action,guard,0) == 0);
      CHECK(actor_command(action,attack,10) == 12);
      CHECK(actor_command(action,guard,0) == 2);
      CHECK(actor_command(action,attack,12) == 12);
      CHECK(actor_command(action,guard,2) == 4);
      CHECK(actor_command(action,attack,12) == 14);
      CHECK(actor_command(action,attack,17) == 19);
      ram[0x14cc] = 1;
      for(unsigned grade = 0; grade <= 4; grade++) {
        ram[0x14cd] = grade;
        unsigned branch = actor_command(action,guard,4);
        CHECK(branch == (grade < 2 ? 9 : 23));
        CHECK(actor_command(action,guard,branch) == branch+2);
        if(grade < 2) continue;
        ram[0x1e7] = 128;
        CHECK(actor_command(action,guard,39) == 44);
        ram[0x1e7] = 0;
        CHECK(actor_command(action,guard,39) == 46);
        CHECK(actor_command(action,guard,60) == (grade == 2 ? 65 : 73));
        if(grade == 2) continue;
        /* The cliff selector recognizes 15 and 20 but neither gets
         * there. The other variants enter it and request no cut. */
        unsigned cursor = actor_command(action,guard,76);
        if(cursor == 79) cursor = actor_command(action,guard,cursor);
        CHECK(cursor == (action == 15 || action == 20 ? 84 : 82));
        if(cursor == 82) CHECK(actor_command(action,guard,cursor) == 84);
        CHECK(!ram[0x15e8]);
      }
      /* Score zero changes the script base. The shared dodge starts
       * with pose 10 and has a shorter jump in rooms. */
      ram[0x14cc] = 0;
      CHECK(actor_command(action,guard,4) == 0);
      CHECK(ram[guard+0x33] == 1);
      CHECK(actor_command(action,guard,3) == 4);
      CHECK(ram[guard+0x26] == 95);
      CHECK(actor_command(action,guard,4) == 6);
      CHECK(ram[guard+0x21] == 128+11);
      CHECK(actor_command(action,guard,8) == 13);
      ram[0x1e7] = 0x81;
      CHECK(actor_command(action,guard,8) == 32);

      /* Inside, the impact command runs earlier with operand one.
       * A heavy hit transfers to script three without a cliff view. */
      ram[guard+0x33] = 0;
      ram[0x14cc] = 1;
      ram[0x14cd] = 4;
      CHECK(actor_command(action,guard,44) == 0);
      CHECK(ram[guard+0x33] == 3 && !ram[0x15e8]);
      CHECK(actor_command(action,guard,7) == 12);
      CHECK(ram[guard+0x24] == (side ? 32 : 224));
      CHECK(ram[guard+0x25] == (side ? 1 : 255));
    }
}

static unsigned ki_command(unsigned offset) {
  return 0x3eb8 + actor_command(0x7c,0x1400,offset-0x3eb8);
}

static void test_ki_exercise(void) {
  /* The inactive opponent immediately sets its completion bit.
   * Swapping sides must still pick the same two scripts. */
  for(unsigned side = 0; side < 2; side++) {
    for(unsigned scene = 0; scene < 2; scene++) {
      memset(ram,0,sizeof ram);
      ram[0x14c2] = side;
      unsigned action = scene ? 0x7c : 0x68;
      unsigned last = scene ? 0x3f2f-0x3eb8 : 0x3cf1-0x3c2f;
      actor_command(action,side ? 0x1400 : 0x1440,0);
      CHECK(ram[0xb8] == 0x40);
      actor_command(action,side ? 0x1440 : 0x1400,last);
      CHECK(ram[0xb8] == 0xc0);
    }
  }
  for(type = 0; type < 16; type++) {
    memset(ram, 0, sizeof ram);
    KiExercise exercise = {.stage=KI_RUNNING};
    for(unsigned frame = 0; frame < 300; frame++) {
      first = frame;
      ram[0x47] = (type&3)<<6;
      ram[0x48] = (type&12)<<4;
      unsigned pressed = (type&1 ? 1u<<PAD_X : 0) | (type&2 ? 1u<<PAD_A : 0) |
                         (type&4 ? 1u<<PAD_Y : 0) | (type&8 ? 1u<<PAD_B : 0);
      ram[0x1540] = 0;
      unsigned next = ki_command(0x3ef9);
      unsigned tier = tick_ki_exercise(&exercise, pressed);
      CHECK(exercise.presses == ram[0x14cc]);
      CHECK(exercise.frames == ram[0x14cd]+256u*ram[0x14ce]);
      CHECK(ram[0x1540] == (tier ? 39+tier : 0));
      CHECK(next == 0x3ef9u + (exercise.frames == KI_EXERCISE_FRAMES));
    }
  }
  for(type = 0; type < 256; type++) {
    for(first = 1; first <= 1000; first += 37) {
      memset(ram, 0, sizeof ram);
      Hero hero = {.active=true,.hp=1,.maxKi=first,.ki=first/2};
      DialogueState state = {.heroes=&hero,.sessionsLeft=3};
      KiExercise exercise = {0};
      if(hero.ki && type == 0) {
        hero.ki--;
        put_member(0xb00, hero);
        CHECK(ki_command(0x3ece) == 0x3f2b);
        CHECK(start_ki_exercise(&exercise, &state) && exercise.stage == KI_TOO_LOW);
        CHECK(ki_command(0x3f2b) == 0x3f2e);
        ram[0x1e4] = 3;
        run(0x059327);
        CHECK(state.sessionsLeft == ram[0x1e4]);
        compare_member(0xb00, hero);
        hero.ki++;
        exercise = (KiExercise){0};
      }
      put_member(0xb00, hero);
      CHECK(ki_command(0x3ece) == 0x3ed0);
      CHECK(start_ki_exercise(&exercise, &state) && exercise.stage == KI_RUNNING);
      exercise.frames = KI_EXERCISE_FRAMES;
      ram[0x14cc] = exercise.presses = type;
      ram[0x1e4] = state.sessionsLeft;
      unsigned next = ki_command(0x3f15);
      CHECK(next == 0x3f18 || next == 0x3f1d);
      /* The miss message jumps past the gain message but rejoins
       * the success path at the wait preceding the cost message. */
      if(next == 0x3f18) {
        CHECK(ki_command(next) == 0x3f1b);
        CHECK(ki_command(0x3f1b) == 0x3f25);
      } else {
        CHECK(ki_command(0x3f22) == 0x3f25);
        CHECK(inspectCue == ki_gain[ki_tier(type)]);
      }
      CHECK(ki_command(0x3f26) == 0x3f29);
      run(0x059327);
      CHECK(resolve_ki_exercise(&exercise, &state));
      CHECK(exercise.spent == inspectCue);
      CHECK(exercise.stage == (next == 0x3f18 ? KI_MISSED : KI_GAINED));
      CHECK(state.sessionsLeft == ram[0x1e4]);
      compare_member(0xb00, hero);
    }
  }
}

/* Compare the entire one-byte script operand at the first legal level,
 * one below the cap and at the cap, including the target wrapping to zero. */
static void test_scripted_training(void) {
  BattleRules rules = battle_rules(&check.assets);
  for(type = 0; type < GROWTH_PATHS; type++) {
    unsigned cap = rules.growth[type].maximum;
    if(!cap) continue;
    const unsigned levels[] = {1, cap-1, cap};
    for(unsigned j = 0; j < 3; j++) {
      Hero initial;
      CHECK(create_hero(&initial, rules.growth, rules.catalog, type, levels[j]));
      initial.hp = 1;
      initial.ki = 0;
      initial.power = 0xfffff0;
      initial.maxKi = 65530;
      for(unsigned gain = 0; gain <= 255; gain++) {
        memset(ram, 0, sizeof ram);
        FieldParty party = {0};
        unsigned slot = gain % ALLY_SLOTS;
        party.heroes[slot] = initial;
        put_member(0xb00+32*slot, initial);
        ram[0x10] = gain;
        run_with_x(0x03851b, 32*slot);
        StoryCommand cue = {.op=STORY_TRAIN_HERO,.value=type,.detail=gain};
        uint8_t count = 1;
        CHECK(apply_story_party(&party, rules, cue, &count));
        CHECK(count == 1);
        compare_member(0xb00+32*slot, party.heroes[slot]);
      }
    }
  }
}

static void test_gravity_training(void) {
  StoryProgram program = story_program(&rev1_story);
  for(unsigned i = 0; i < program.count; i++) {
    if(program.commands[i].op != STORY_GRAVITY_REMAINING) continue;
    for(type = 0; type <= 10; type++) {
      memset(ram, 0, sizeof ram);
      uint8_t flags[32] = {0};
      flags[16] = ram[0x180] = type;
      /* A one-digit count leaves the byte after the terminator alone. */
      StoryCursor cursor = {.next=i,.number={0,0,0x55}};
      ram[0x1612] = 0x55;
      StoryCommand cue;
      run(0x03cdc5);
      CHECK(step_story(&cursor, &program, flags, &cue));
      CHECK(!memcmp(cursor.number, ram+0x1610, sizeof cursor.number));
    }
  }
  for(unsigned level = 14; level <= 32; level += 2) {
    memset(ram, 0, sizeof ram);
    Hero goku;
    CHECK(create_hero(&goku, check.assets.growth, &check.assets.catalog, 0, level));
    goku.type = F_GOKU57;
    goku.hp = 1;
    goku.ki = 0;
    put_member(0xb00, goku);
    run(0x058e3f);
    CHECK(advance_ship_training(&goku, check.assets.growth));
    compare_member(0xb00, goku);
  }
  /* Exercise both sides of the cutoff, including the hardware multiplier's
   * eight-bit wrap at 2,560 HP and the largest 16-bit maximum. */
  static const uint16_t extraMaxima[] = {2559,2560,2561,2570,5119,5120,65535};
  for(type = 0; type < 2*(1024 + sizeof extraMaxima/sizeof *extraMaxima); type++) {
    memset(ram, 0, sizeof ram);
    unsigned maximum = type/2 < 1024 ? type/2 : extraMaxima[type/2-1024];
    Hero leader = {.active=true,.maxHp=maximum,.hp=3*(uint8_t)(maximum/10)+type%2};
    put_member(0xb00, leader);
    uint8_t flags[32] = {0};
    flags[1] = ram[0x171] = 0xad;
    run(0x03ccd4);
    check_training_hp(&leader, flags);
    CHECK(flags[1] == ram[0x171]);
  }
  for(type = 0; type < 12; type++) {
    for(first = 1; first <= check.assets.growth[0].maximum; first++) {
      memset(ram, 0, sizeof ram);
      Hero hero;
      CHECK(create_hero(&hero, check.assets.growth, &check.assets.catalog, 0, first));
      put_member(0xb00, hero);
      GravityLog log = {0};
      uint8_t flags[32] = {0};
      StoryCursor story = {0};
      for(unsigned n = 0; n < 10; n++) {
        if(n == 5) flags[0] = ram[0x170] = 2;
        unsigned row = type < 10 ? type : (first+type*n+n)%10;
        CHECK(select_gravity(&story, 10*(row+1)) && story.group == 91+row);
        ram[0x1651] = row;
        ram[0x164c] = story.gravityGoal = n < 5 ? 5 : 10;
        run(0x03cd10);
        CHECK(record_gravity_win(&log, &story, flags));
        CHECK(!memcmp(ram+0x136, log.wins, GRAVITY_ROWS));
        CHECK(!memcmp(ram+0x170, flags, sizeof flags));
      }
      CHECK(!record_gravity_win(&log, &story, flags));
      run(0x03cd2e);
      CHECK(award_gravity_training(&story, &log, rev1_story.gravityRewards, &hero, check.assets.growth));
      compare_member(0xb00, hero);
      CHECK(!memcmp(ram+0x1610, story.number, 3));
    }
  }
}

static void check_saved_power(const StoryBattleState *state) {
  for(unsigned path = 0; path < GROWTH_PATHS; path++) {
    const uint8_t *bytes = ram+0x4c00+3*path;
    CHECK(state->basePowers[path] == bytes[0]+256u*bytes[1]+65536u*bytes[2]);
  }
}

static void test_training_loss_exit(void) {
  /* Building 8, group 4. The first hero is alive but Piccolo fell.
   * Training permits escape, not the loss of a required fighter. */
  memset(ram,0,sizeof ram);
  ram[0x1a1] = 0x80;
  ram[0x1bd] = 8;
  ram[0x1d6] = 0x40;
  ram[0xea3] = 4;
  ram[0xb00] = ram[0xe00] = 0xc0;
  ram[0xb18] = ram[0xb20] = 0x80;
  ram[0xb21] = F_PICCOLO;
  run(0x059fa8);
  CHECK(ram[0x15fa] == 0x81 && ram[0xab] == 19);
  run(0x058de3);
  CHECK(ram[0x24] == 13);
  ram[0x1648] = 0x80;
  ram[0x1d8] = 75;
  run(0x009535);
  CHECK(!ram[0x1648]);
  ram[0x1648] = 0x80;
  ram[0x1d8] = 4;
  run(0x009535);
  CHECK(ram[0x1648] == 0x80);
}

static void test_battle_loss(void) {
  BattleRules rules = battle_rules(&check.assets);
  /* Test every outdoor rule and every door, including the separate
   * group 38 check and Raditz's exception when his slot is empty. */
  for(unsigned area = 0; area < MAP_COUNT+BUILDING_COUNT; area++) {
    int building = area < MAP_COUNT ? -1 : (int)area-MAP_COUNT;
    for(unsigned sample = 0; sample < 128; sample++) {
      memset(ram,0,sizeof ram);
      unsigned group = sample >= 96 ? 38 : sample >= 64 ? 5 : 0;
      Encounter b = {.rules=rules,.group=group};
      CHECK(field_loss_rule(&b.lossRule,area%MAP_COUNT,building,group));
      ram[0x1a0] = area%MAP_COUNT;
      ram[0x1a1] = building < 0 ? 0 : 128;
      ram[0x1bd] = building < 0 ? 0 : building;
      ram[0xea3] = group;
      ram[0x1d6] = building < 0 ? 0 : 0x40;
      for(unsigned i = 0; i < 3; i++) {
        bool alive = i == 2 || (sample & (8u<<i));
        b.enemies.slots[i] = (Enemy){.type=35+i,.present=alive};
        ram[0xe00+32*i] = alive ? 0xc0 : 0;
        ram[0xe01+32*i] = 35+i;
      }
      static const unsigned types[] = {F_GOKU,F_PICCOLO,F_GOHAN,F_KRILLIN};
      for(unsigned i = 0; i < 4; i++) {
        if(!i && (sample&32)) continue;
        Hero hero = {.active=true,.type=types[i],.hp=i == 3 || (sample & (1u<<i)) ? 10 : 0};
        b.heroes[i] = hero;
        put_member(0xb00+32*i,hero);
        if((sample+i)%3) {
          b.round.allies[i].state = (sample+i)%2 ? ALREADY_ACTED : READY_TO_ACT;
          ram[0xb18+32*i] = b.round.allies[i].state == ALREADY_ACTED ? 0xf0 : 0x80;
        }
      }
      run(0x059fa8);
      CHECK(ram[0x15fa] == (battle_lost(&b) ? 0x81 : 0));
    }
  }
}

static void test_regroup_and_damage(void) {
  StoryCommand regroup = {0}, hit = {0};
  for(unsigned i = 0; i < REV1_COMMANDS; i++) {
    if(rev1_story.commands[i].op == STORY_REGROUP_PICCOLO) regroup = rev1_story.commands[i];
    if(rev1_story.commands[i].op == STORY_FIELD_DAMAGE) hit = rev1_story.commands[i];
  }
  BattleRules rules = battle_rules(&check.assets);
  for(type = 0; type < 64; type++) {
    memset(ram, 0, sizeof ram);
    FieldParty party = {0};
    uint8_t count = 1;
    Hero *piccolo = &party.heroes[0];
    CHECK(create_hero(piccolo, rules.growth, rules.catalog, 2, 33+type%8));
    piccolo->hp = 10;
    piccolo->ki = 0;
    put_member(0xb00, *piccolo);
    ram[0x1bb] = count;
    static const uint8_t paths[] = {1,3,4,5,6,7,0};
    unsigned size = type/8;
    for(unsigned i = 0; i < size; i++) {
      unsigned path = paths[i];
      Hero *ally = &party.saved[path];
      CHECK(create_hero(ally, rules.growth, rules.catalog, path, 22));
      ally->hp = i%2;
      ally->ki = 0;
      put_member(0x2800+32*path, *ally);
      ram[0x29a0+i] = path;
    }
    ram[0x29a0+size] = 255;
    FieldAppearance look = {.fieldArt=7};
    ram[0x1d3] = 7;
    run(0x03c522);
    CHECK(regroup_piccolo(&party, rules, &count, paths, size, rev1_story.piccoloPowers));
    CHECK(apply_appearance(&look, regroup) && look.savedFieldArt == ram[0x1d5]);
    CHECK(look.overridePlayer && ram[0x1d4] == 128+look.replacement);
    CHECK(count == ram[0x1bb] && party.previousCount == count);
    CHECK(!memcmp(party.previousOrder,ram+0x190,count) && ram[0x190+count] == 255);
    for(unsigned i = 0; i < ALLY_SLOTS; i++) compare_member(0xb00+32*i, party.heroes[i]);
    for(unsigned i = 0; i < GROWTH_PATHS; i++) compare_member(0x2800+32*i, party.saved[i]);
  }
  for(type = 0; type < 192*32; type++) {
    memset(ram, 0, sizeof ram);
    FieldParty party = {0};
    StoryCursor cursor = {0};
    EnemyParty enemies = {0};
    uint8_t count = 0;
    unsigned area = type/32, mask = type%32;
    unsigned group = mask >= 28 ? 38 : mask%2 ? 5 : 0;
    int building = area < 32 ? -1 : (int)area-32;
    ram[0x1a0] = area%32;
    ram[0x1a1] = building >= 0 ? 128 : 0;
    ram[0x1bd] = building >= 0 ? building : 0;
    ram[0xea3] = group;
    FieldLossRule rule;
    CHECK(field_loss_rule(&rule, area%32, building, group));
    for(unsigned i = 0; i < 2; i++) {
      enemies.slots[i].present = !!(mask & (1u<<i));
      enemies.slots[i].type = 35+i;
      ram[0xe00+32*i] = enemies.slots[i].present ? 0xc0 : 0;
      ram[0xe01+32*i] = 35+i;
    }
    static const unsigned paths[] = {0,1,2,3,11,12};
    for(unsigned i = 0; i < 6; i++) {
      if(i < 3 && !(mask & (1u<<i)) && area%2) continue;
      unsigned path = paths[i];
      Hero hero = {.active=true,.path=path,.type=path == 12 ? 74 : rules.growth[path].heroType,
                   .hp=mask&(1u<<(i%5)) ? 12 : 11,.maxHp=100};
      party.heroes[i] = hero;
      put_member(0xb00+32*i, hero);
      count++;
    }
    ram[0x1bb] = count;
    BattleRound round = {0};
    for(unsigned i = 0; i < ALLY_SLOTS; i++) {
      if(!((area+mask+i)%3)) continue;
      round.allies[i].state = READY_TO_ACT;
      ram[0xb18+32*i] = 128;
    }
    ram[0x1651] = 6;
    run(0x03c8f2);
    FieldDamage damage;
    CHECK(begin_field_damage(&damage, &party, 6, hit, rule, &round, &enemies, rules.catalog, group));
    for(unsigned i = 0; i < ALLY_SLOTS; i++) compare_member(0xb00+32*i, party.heroes[i]);
    for(unsigned tick = 0; damage.active; tick++) {
      CHECK(tick < 32);
      bool busy = damage.waiting && tick%2;
      ram[0x71b] = busy ? 128 : 0;
      run(0x03c8f2);
      bool show = tick_field_damage(&damage, &cursor, &party, &count, busy);
      CHECK(damage.active == !!ram[0x1669] && damage.waiting == (ram[0x1669] == 130));
      if(show) {
        CHECK(damage.message == ram[0x72c]+256*ram[0x72d]);
        CHECK(cursor.inserts[0] == ram[0x1640]+256*ram[0x1641]);
        CHECK(damage.gameOver == (ram[0x24] == 0x8d));
      }
    }
    CHECK(damage.gameOver == (ram[0x24] == 0x8d));
    CHECK(count == ram[0x1bb]);
    for(unsigned i = 0; i < ALLY_SLOTS; i++) compare_member(0xb00+32*i, party.heroes[i]);
    for(unsigned i = 0; i < GROWTH_PATHS; i++) compare_member(0x2800+32*i, party.saved[i]);
  }
}

static void test_story_handoffs(void) {
  StoryProgram program = story_program(&rev1_story);
  unsigned indices[STORY_OP_COUNT] = {0};
  for(unsigned i = 0; i < REV1_COMMANDS; i++) indices[rev1_story.commands[i].op] = i;
  BattleRules rules = battle_rules(&check.assets);
  for(type = 0; type < 512; type++) {
    FieldParty party = {0};
    uint32_t powers[GROWTH_PATHS] = {0};
    StoryRoster roster = {.incomingCount=2};
    uint8_t count = 0;
    memset(ram, 0, sizeof ram);
    for(unsigned i = 0; i < 2; i++) {
      roster.incoming[i] = (Hero){.active=true,.hp=29,.type=4+i,.path=3+i};
      put_member(0x29a0+32*i, roster.incoming[i]);
    }
    ram[0x2ac0] = roster.incomingCount;
    for(unsigned i = 0; i < ALLY_SLOTS; i++) {
      if(!(type & (1u<<i))) continue;
      unsigned path = (type+i)%ALLY_SLOTS;
      static const uint8_t forms[] = {0,16,17,77};
      Hero hero = {.type=forms[i%4],.path=path,.active=true,
                   .hp=(type+i)%5 ? 150 : 0,.power=1200+i};
      party.heroes[i] = hero;
      put_member(0xb00+32*i, hero);
      powers[path] = 0x123456+i;
      put24(0x4c00+3*path, powers[path]);
      count++;
    }
    ram[0x170] = type&32;
    ram[0x1bb] = count;
    put24(0x1a2,500);
    put24(0x1a4,720);
    put24(0x1aa,660);
    put24(0x1ac,810);
    run(0x03b89a);
    CHECK(swap_story_roster(&roster, &party, &count, type&32 ? powers : NULL,
                            (WorldPoint){500,720}, (WorldPoint){660,810}));
    CHECK(count == ram[0x1bb] && roster.departingCount == ram[0x3b20]);
    CHECK(roster.position.x == ram[0x2af0]+256*ram[0x2af1]);
    CHECK(roster.position.y == ram[0x2af2]+256*ram[0x2af3]);
    CHECK(roster.arrival.x == ram[0x2af4]+256*ram[0x2af5]);
    CHECK(roster.arrival.y == ram[0x2af6]+256*ram[0x2af7]);
    for(unsigned i = 0; i < ALLY_SLOTS; i++) {
      compare_member(0xb00+32*i, party.heroes[i]);
      compare_member(0x3a00+32*i, roster.departing[i]);
    }
    for(unsigned i = 0; i < GROWTH_PATHS; i++) compare_member(0x2800+32*i, party.saved[i]);
  }
  for(type = 0; type < 18; type++) {
    memset(ram, 0, sizeof ram);
    StoryOp op = type < 9 ? STORY_SOLO_BATTLE : STORY_REINFORCEMENTS;
    uint8_t flags[32] = {0}, count = 1;
    StoryCursor cursor = {.next=indices[op],.battleStage=3,.variant=2};
    StoryCommand cue;
    CHECK(step_story(&cursor, &program, flags, &cue) && cue.op == op && cursor.awaitingBattle);
    StoryBattleState state = {0};
    FieldParty party = {.hand={.count=HAND_SIZE}};
    unsigned size = type%9;
    uint8_t order[ALLY_SLOTS];
    for(unsigned j = 0; j <= size; j++) {
      Hero hero = {.active=true,.type=j,.path=j,.hp=30+j,.maxHp=100,.power=500+j,.level=1};
      party.saved[j] = hero;
      put_member(0x2800+32*j, hero);
      if(j) ram[0x2aa0+j-1] = order[j-1] = j;
    }
    ram[0x2aa0+size] = 255;
    party.heroes[0] = party.saved[0];
    party.heroes[0].power = 0x450123;
    put_member(0xb00, party.heroes[0]);
    ram[0x1661] = 3;
    ram[0x164b] = 2;
    if(op == STORY_SOLO_BATTLE) {
      run(0x03c2f2);
      CHECK(prepare_solo_battle(&party, rules, &count));
      CHECK(ram[0x1669] && ram[0x164b] == cursor.variant);
      run(0x03c2f2);
      CHECK(ram[0x1669] && ram[0x716] == cue.detail);
      ram[0x716] = 0;
      ram[0x15fa] = 128;
      run(0x03c2f2);
      FieldState field = {0};
      DialogueState view = {.travelMode=16};
      CHECK(finish_solo_battle(&cursor, &view, &field, cue));
      CHECK(!ram[0x1669] && !ram[0x15fa] && cursor.fieldStage == ram[0x165f]);
      CHECK(field.camera.position.x == ram[0x33]+256*ram[0x34]);
      CHECK(field.camera.position.y == ram[0x35]+256*ram[0x36]);
      CHECK(field.player.position.x == ram[0x1a2]+256*ram[0x1a3]);
      CHECK(field.player.position.y == ram[0x1a4]+256*ram[0x1a5]);
      CHECK(!memcmp(ram+0x1aa,ram+0x1a2,4) && ram[0x1bc] == view.travelMode);
    } else {
      Enemy previous = {.hp=540+size,.maxHp=1180,.ki=1,.maxKi=2};
      put24(0x2b03,previous.hp);
      put24(0x2b05,previous.ki);
      put24(0x2b0a,previous.maxHp);
      put24(0x2b0c,previous.maxKi);
      ram[0xe00] = 0xc0;
      seed(0xfff0+size,0xab00+size);
      RandomStreams rng = {first,second};
      run(0x03c7d1);
      FieldAppearance look = {.replacement=3};
      CHECK(apply_appearance(&look, cue));
      CHECK(look.overridePlayer == !!(ram[0x1d4]&128) && look.replacement == (ram[0x1d4]&7));
      CHECK(look.savedFieldArt == ram[0x1d5]);
      CHECK(prepare_reinforcements(&state, &party, &count, order, size));
      CHECK(count == ram[0xd9a] && ram[0x716] == cue.detail);
      check_saved_power(&state);
      Encounter battle = {0};
      CHECK(begin_reinforced_encounter(&battle, rules, &party, &cursor, &previous, &rng));
      Enemy enemy = battle.enemies.slots[0];
      CHECK(battle.roundCounter == ram[0xc40]);
      CHECK(enemy.ki == ram[0xe05]+256u*ram[0xe06] && enemy.maxKi == ram[0xe0c]+256u*ram[0xe0d]);
      CHECK(enemy.type == ram[0xe01] && enemy.level == ram[0xe02]);
      CHECK(enemy.hp == ram[0xe03]+256*ram[0xe04] && enemy.maxHp == ram[0xe0a]+256*ram[0xe0b]);
      CHECK(enemy.power == ram[0xe07]+256u*ram[0xe08]+65536u*ram[0xe09]);
      CHECK(resolve_story_battle(&cursor, true));
    }
    CHECK(count == ram[0x1bb] && cursor.group == ram[0xea3] && ram[0x24] == 2);
    CHECK(cursor.battleStage == ram[0x1661] && cursor.variant == ram[0x164b]);
    for(unsigned i = 0; i < ALLY_SLOTS; i++) compare_member(0xb00+32*i, party.heroes[i]);
    for(unsigned i = 0; i < GROWTH_PATHS; i++) compare_member(0x2800+32*i, party.saved[i]);
  }
}

static void test_story_battle_state(void) {
  StoryCommand cues[STORY_OP_COUNT] = {0};
  for(unsigned i = 0; i < REV1_COMMANDS; i++) {
    StoryCommand cmd = rev1_story.commands[i];
    cues[cmd.op] = cmd;
  }
  BattleRules rules = battle_rules(&check.assets);
  for(type = 0; type < 1u<<ALLY_SLOTS; type++) {
    memset(ram, 0, sizeof ram);
    StoryBattleState state = {0};
    FieldParty party = {0};
    uint8_t count = 0;
    for(unsigned i = 0; i < ALLY_SLOTS; i++) {
      if(!(type & (1u<<i))) continue;
      Hero hero = {.active=true,.path=i+1,.type=i+10,.hp=(i+type)%3 ? 230+i : 0,
                   .power=0x710000+2397*i+type,.ki=31,.level=14,.maxHp=250};
      party.heroes[i] = hero;
      put_member(0xb00+32*i, hero);
      count++;
    }
    ram[0x1bb] = count;
    for(unsigned i = 0; i < GROWTH_PATHS; i++) {
      state.basePowers[i] = 0xabcdef-i;
      put24(0x4c00+3*i, state.basePowers[i]);
    }
    run(0x01fe4b);
    CHECK(save_party_power(state.basePowers, party.heroes));
    check_saved_power(&state);
    party.saved[0] = (Hero){.active=true,.hp=217,.path=0,.power=0x912345,.type=41};
    put_member(0x2800, party.saved[0]);
    run(0x03c8a7);
    CHECK(apply_story_battle_state(&state, &party, cues[STORY_RETURN_LEADER], &count, NULL));
    CHECK(ram[0x1bb] == count);
    check_saved_power(&state);
    for(unsigned i = 0; i < ALLY_SLOTS; i++) compare_member(0xb00+32*i, party.heroes[i]);

    /* Rotate the roster and perturb every occupied slot, including casualties. */
    Hero firstHero = party.heroes[0];
    for(unsigned i = 1; i < ALLY_SLOTS; i++) party.heroes[i-1] = party.heroes[i];
    party.heroes[ALLY_SLOTS-1] = firstHero;
    memset(ram+0xb00, 0, 32*ALLY_SLOTS);
    for(unsigned i = 0; i < ALLY_SLOTS; i++) {
      Hero *hero = &party.heroes[i];
      if(hero->active) hero->power = 0x111111+i;
      put_member(0xb00+32*i, *hero);
    }
    run(0x03d2ab);
    CHECK(apply_story_battle_state(&state, &party, cues[STORY_RESTORE_POWER], &count, NULL));
    for(unsigned i = 0; i < ALLY_SLOTS; i++) compare_member(0xb00+32*i, party.heroes[i]);
    run(0x03d2d0);
    CHECK(apply_story_party(&party, rules, cues[STORY_RESET_FORM], &count));
    for(unsigned i = 0; i < ALLY_SLOTS; i++) compare_member(0xb00+32*i, party.heroes[i]);

    party.saved[2] = (Hero){.active=true,.path=2,.hp=type+1,.power=0x876543,.level=8,.ki=42};
    put_member(0x2840, party.saved[2]);
    run(0x03ba3a);
    CHECK(apply_story_battle_state(&state, &party, cues[STORY_SELECT_OPPONENT], &count, NULL));
    compare_member(0x2b00, state.savedOpponent);
    party.saved[2].hp = 0;
    put_member(0x2840, party.saved[2]);
    Enemy opponent = {0};
    run(0x03d633);
    CHECK(load_story_opponent(&opponent, &state));
    CHECK(opponent.hp == ram[0xe03]+256u*ram[0xe04]);
    opponent.hp = ram[0xe03] = 1+type%32;
    ram[0xe04] = 0;
    opponent.ki = ram[0xe05] = 6;
    run(0x03ba44);
    CHECK(apply_story_battle_state(&state, &party, cues[STORY_SAVE_OPPONENT], &count, &opponent));
    compare_member(0x2b00, state.savedOpponent);
    if(party.heroes[0].active) {
      run(0x03ba59);
      CHECK(apply_story_party(&party, rules, cues[STORY_REVIVE_LEADER], &count));
      compare_member(0xb00, party.heroes[0]);
    }
  }
}

static void compare_roster(const FieldParty *party, uint8_t count) {
  CHECK(count == ram[0x1bb]);
  CHECK(!memcmp(ram+0x190, party->previousOrder, party->previousCount));
  CHECK(ram[0x190+party->previousCount] == 255);
  for(unsigned i = 0; i < ALLY_SLOTS; i++) compare_member(0xb00+32*i, party->heroes[i]);
  for(unsigned i = 0; i < GROWTH_PATHS; i++) compare_member(0x2800+32*i, party->saved[i]);
}

static void test_story_forms(void) {
  StoryProgram program = story_program(&rev1_story);
  unsigned index[STORY_OP_COUNT] = {0};
  for(unsigned i = 0; i < REV1_COMMANDS; i++) index[rev1_story.commands[i].op] = i;
  BattleRules rules = battle_rules(&check.assets);
  for(type = 0; type < 48; type++) {
    for(first = 0; first < 3; first++) {
      memset(ram, 0, sizeof ram);
      FieldParty party = {0};
      uint8_t count = 0, flags[32] = {0};
      for(unsigned i = 0; i < 7; i++) {
        unsigned path = (i+type)%7;
        if(path != 2 && (type+i)%5 == 2) continue;
        Hero *hero = &party.heroes[i];
        unsigned level = 1+type%rules.growth[path].maximum;
        CHECK(create_hero(hero, rules.growth, rules.catalog, path, level));
        hero->rating = 0;
        hero->ki = 1;
        hero->hp = first == 2 && path != 2 ? 0 : 2;
        put_member(0xb00+32*i, *hero);
        count++;
      }
      ram[0x1bb] = count;
      StoryOp op = first ? STORY_TRAIN_PARTY : STORY_FUSE_PICCOLO;
      StoryCursor cursor = {.next=index[op]};
      StoryCommand cue;
      CHECK(step_story(&cursor, &program, flags, &cue) && cue.op == op);
      run(first ? 0x03cfba : 0x03d1b4);
      CHECK(apply_story_party(&party, rules, cue, &count));
      CHECK(!memcmp(flags, ram+0x170, sizeof flags) && ram[0x1bb] == count);
      for(unsigned i = 0; i < ALLY_SLOTS; i++) {
        compare_member(0xb00+32*i, party.heroes[i]);
        CHECK(hero_available(&party.heroes[i]) == !!(ram[0xb00+32*i]&64));
      }
    }
  }
  CHECK(rev1_story.commands[index[STORY_TRAIN_RESERVES]].op == STORY_TRAIN_RESERVES);
  for(type = 0; type < 16; type++) {
    for(first = 1; first <= 47; first++) {
      memset(ram, 0, sizeof ram);
      FieldParty party = {0};
      StoryBattleState state = {0};
      CHECK(recruit_hero(&party, rules, 2, first) == 0);
      put_member(0xb00, party.heroes[0]);
      for(unsigned path = 3; path <= 6; path++) {
        Hero *hero = &party.saved[path];
        CHECK(create_hero(hero, rules.growth, rules.catalog, path, 6+path));
        if(type & (1u<<(path-3))) hero->withdrawn = true;
        put_member(0x2800+32*path, *hero);
      }
      /* The original loop tests X while advancing Y. A leftover
       * opponent bounds its scan past the roster. Compare party state
       * only, without carrying that extra scan into the C engine. */
      ram[0xe00] = 128;
      ram[0xe1c] = 1;
      run(0x03d1bf);
      CHECK(train_story_reserves(&state, &party, rules));
      compare_roster(&party, 0);
      check_saved_power(&state);
    }
  }
}

static void test_story_roster_changes(void) {
  StoryProgram program = story_program(&rev1_story);
  unsigned index[STORY_OP_COUNT] = {0};
  for(unsigned i = 0; i < REV1_COMMANDS; i++) index[rev1_story.commands[i].op] = i;
  for(type = 0; type < 24; type++) {
    memset(ram, 0, sizeof ram);
    FieldParty party = {0};
    uint8_t count = ram[0x1bb] = type%8;
    for(unsigned i = 0; i < count; i++) {
      party.heroes[i] = (Hero){.active=true,.hp=115,.path=i};
      put_member(0xb00+32*i, party.heroes[i]);
    }
    if(type >= 8) {
      Hero guest = {.active=true,.path=12,.type=84,.hp=type>=16 ? 0 : 40,.ki=5};
      party.heroes[count] = guest;
      put_member(0xb00+32*count, guest);
    }
    StoryCommand pair = rev1_story.commands[index[STORY_RECRUIT_PAIR]];
    CHECK(pair.op == STORY_RECRUIT_PAIR);
    bool fits = count+2 < ALLY_SLOTS;
    CHECK(apply_story_party(&party, battle_rules(&check.assets), pair, &count) == fits);
    if(!fits) {
      CHECK(count == ram[0x1bb]);
      continue;
    }
    run(0x03bc75);
    CHECK(count == ram[0x1bb]);
    for(unsigned i = 0; i < ALLY_SLOTS; i++) compare_member(0xb00+32*i, party.heroes[i]);
  }
  const StoryOp changes[] = {STORY_SOLO_LEADER,STORY_LEAD_WITH_PICCOLO,STORY_GATHER_ALLIES,
                              STORY_SELECT_FIGHTERS,STORY_ADD_GUEST};
  for(unsigned test = 0; test < sizeof changes/sizeof *changes; test++) {
    StoryOp op = changes[test];
    unsigned cases = op == STORY_SELECT_FIGHTERS ? 2048 : 512;
    for(type = 0; type < cases; type++) {
      memset(ram, 0, sizeof ram);
      FieldParty party = {0};
      StoryBattleState state = {0};
      uint8_t count = 0, flags[32] = {0};
      for(unsigned i = 0; i < GROWTH_PATHS; i++) {
        party.saved[i] = (Hero){.active=true,.path=i,.type=35+i,.hp=50+i,.power=0x80000+i};
        if(op != STORY_SELECT_FIGHTERS && (type & (1u<<(i%9)))) party.saved[i].hp = 0;
        put_member(0x2800+32*i, party.saved[i]);
      }
      for(unsigned i = 0; i < ALLY_SLOTS; i++) {
        unsigned path = (type+i)%ALLY_SLOTS;
        if(op == STORY_SELECT_FIGHTERS && (path > 2 && path < 7)) continue;
        bool required = (op == STORY_SOLO_LEADER && path == 0) ||
                        (op == STORY_LEAD_WITH_PICCOLO && path == 2);
        if(!required && !(type & (1u<<i))) continue;
        Hero hero = party.saved[path];
        hero.power += 0x100;
        hero.hp = required || (type+i)%3 ? 72 : 0;
        party.heroes[i] = hero;
        put_member(0xb00+32*i, hero);
        count++;
      }
      ram[0x1bb] = count;
      flags[2] = ram[0x172] = type&15;
      flags[3] = ram[0x173] = (type>>4&15)*2;
      flags[4] = ram[0x174] = type&256 ? 8 : 0;
      if(op == STORY_SELECT_FIGHTERS) {
        /* Exercise each selector and the sticky completion bit separately.
         * Test selection directly even if the event would skip the battle. */
        flags[3] |= (type&512 ? 32 : 0) | (type&1024 ? 1 : 0);
        ram[0x173] = flags[3];
        StoryCursor progress = {.next=index[STORY_CHECK_PROGRESS]};
        StoryCommand checkProgress;
        run(0x03cb81);
        CHECK(step_story(&progress, &program, flags, &checkProgress));
        CHECK(checkProgress.op == STORY_CHECK_PROGRESS);
        CHECK(!memcmp(flags, ram+0x170, sizeof flags));
      }
      StoryCursor cursor = {.next=index[op]};
      StoryCommand cue;
      CHECK(step_story(&cursor, &program, flags, &cue) && cue.op == op);
      if(op == STORY_ADD_GUEST) {
        run(0x03bb08);
        CHECK(apply_story_party(&party, (BattleRules){0}, cue, &count));
        CHECK(count == ram[0x1bb]);
        for(unsigned i = 0; i < ALLY_SLOTS; i++) compare_member(0xb00+32*i, party.heroes[i]);
        continue;
      }
      if(op == STORY_SELECT_FIGHTERS) {
        run(0x03caf6);
        CHECK(apply_story_party(&party, (BattleRules){0}, cue, &count));
        compare_roster(&party, count);
        for(unsigned i = 0; i < count; i++) {
          if((type+i)%2) continue;
          party.heroes[i].hp = 0;
          ram[0xb03+32*i] = 0;
          ram[0xb00+32*i] = 128;
        }
        run(0x03cb59);
        CHECK(apply_story_party(&party, (BattleRules){0}, rev1_story.commands[index[STORY_RECALL_PARTY]], &count));
        for(unsigned path = 3; path <= 6; path++)
          CHECK(hero_available(&party.saved[path]) == !!(ram[0x2800+32*path]&64));
      } else {
        run(op == STORY_SOLO_LEADER ? 0x03c214 : op == STORY_GATHER_ALLIES ? 0x03c695 : 0x03c5d2);
        CHECK(apply_story_battle_state(&state, &party, cue, &count, NULL));
        if(op == STORY_SOLO_LEADER) {
          CHECK(state.reserveCount == ram[0x3b20]);
          for(unsigned i = 0; i < state.reserveCount; i++) compare_member(0x3a00+32*i, state.reserves[i]);
        }
        check_saved_power(&state);
      }
      compare_roster(&party, count);
    }
  }
}

static void test_story_party(void) {
  BattleRules rules = battle_rules(&check.assets);
  for(type = 0; type < (1u << ALLY_SLOTS); type++) {
    memset(ram, 0, sizeof ram);
    FieldParty party = {0};
    for(unsigned i = 0; i < ALLY_SLOTS; i++) {
      if(!(type & (1u << i))) continue;
      party.heroes[i] = (Hero){.active=true, .path=i, .hp=i%2};
      put_member(0xb00+32*i, party.heroes[i]);
      ram[0x1bb]++;
    }
    unsigned oldCount = ram[0x1bb];
    ram[0x10] = 3;
    ram[0x11] = 9;
    uint8_t count = oldCount;
    StoryCommand cue = {.op=STORY_RECRUIT,.value=3,.detail=9};
    CHECK(apply_story_party(&party, rules, cue, &count));
    run(0x03b1e3);
    CHECK(count == oldCount+1 && ram[0x1bb] == count);
    for(unsigned i = 0; i < ALLY_SLOTS; i++) compare_member(0xb00+32*i, party.heroes[i]);
  }

  for(type = 0; type < GROWTH_PATHS; type++) {
    for(first = 0; first < 8; first++) {
      memset(ram, 0, sizeof ram);
      FieldParty party = {0};
      uint8_t count = ram[0x1bb] = 3;
      for(unsigned i = 0; i < 3; i++) {
        unsigned path = (type+i)%GROWTH_PATHS;
        unsigned level = (first&1) && rules.growth[path].maximum ? rules.growth[path].maximum : 1;
        if(path == 12) party.heroes[i] = (Hero){.active=true,.path=12,.hp=10,.level=1};
        else CHECK(recruit_hero(&party, rules, path, level) == i);
        if(i == 1 && (first&2)) party.heroes[i].hp = 0;
        put_member(0xb00+32*i, party.heroes[i]);
      }
      run(0x03c229);
      CHECK(apply_story_party(&party, rules, (StoryCommand){.op=STORY_SNAPSHOT_PARTY}, &count));
      for(unsigned i = 0; i < GROWTH_PATHS; i++) compare_member(0x2800+32*i, party.saved[i]);
      run(0x03cbc8);
      StoryCommand reorder = {.op=STORY_MOVE_GUEST_BACK,.value=12};
      CHECK(apply_story_party(&party, rules, reorder, &count));
      CHECK(!memcmp(ram+0x190, party.previousOrder, party.previousCount));
      for(unsigned i = 0; i < ALLY_SLOTS; i++) compare_member(0xb00+32*i, party.heroes[i]);
      run(0x03e4d1);
      CHECK(apply_story_party(&party, rules, (StoryCommand){.op=STORY_SAVE_ORDER}, &count));
      CHECK(!memcmp(ram+0x190, party.previousOrder, party.previousCount));
      CHECK(ram[0x190+party.previousCount] == 255);
      unsigned path = ram[0x164c] = (type+1)%GROWTH_PATHS;
      if(first&4) {
        StoryCommand cue = {.op=STORY_REMOVE_HERO,.value=path};
        run(0x03cf8c);
        CHECK(apply_story_party(&party, rules, cue, &count));
        for(unsigned i = 0; i < GROWTH_PATHS; i++) compare_member(0x2800+32*i, party.saved[i]);
      } else {
        ram[0x164d] = first ? 20 : 2;
        StoryCommand cue = {.op=STORY_TRAIN_HERO,.value=path,.detail=ram[0x164d]};
        run(0x03c64a);
        CHECK(apply_story_party(&party, rules, cue, &count));
      }
      CHECK(ram[0x1bb] == count);
      for(unsigned i = 0; i < ALLY_SLOTS; i++) compare_member(0xb00+32*i, party.heroes[i]);
    }
  }

  for(type = 0; type < 32; type++) {
    for(first = 0; first < 48; first++) {
      memset(ram, 0, sizeof ram);
      FieldParty party = {0};
      ram[0x1a0] = type;
      ram[0x180] = first&1;
      if(!type) run(0x01c236);
      for(unsigned i = 0; i < GROWTH_PATHS; i++) {
        if(i >= 3 && first%5 == i%5) continue;
        party.saved[i] = (Hero){.active=true, .path=i, .type=i+3,
          .level=1+first%47, .hp=i>=3 && (first+i)%3 == 1 ? 0 : 7, .ki=3,
          .maxHp=318+i, .maxKi=294+i, .rating=12, .power=0xfffe00+i, .experience=74565};
        put_member(0x2800+32*i, party.saved[i]);
      }
      for(unsigned i = 0; i < ALLY_SLOTS; i++) {
        unsigned path = (i*5+first)%ALLY_SLOTS;
        if(!party.saved[path].active || (first+i)%4 == 0) continue;
        party.heroes[i] = party.saved[path];
        party.heroes[i].experience += 500;
        put_member(0xb00+32*i, party.heroes[i]);
      }
      party.previousCount = 2;
      ram[0x190] = party.previousOrder[0] = 2;
      ram[0x191] = party.previousOrder[1] = 1;
      ram[0x192] = 255;
      uint8_t flags[32], elapsed = ram[0x1b6] = first+1;
      memset(flags,0x5a,sizeof flags);
      flags[16] = first&1;
      memcpy(ram+0x170,flags,sizeof flags);
      DialogueState training = {.sessionsLeft=99,.trainingWins=3};
      int count = enter_story_map(&party, rules, type, first&1);
      initialize_chapter(&training,&party,type,flags,&elapsed);
      run(0x03ea1e);
      CHECK(training.sessionsLeft == ram[0x1e4] && elapsed == ram[0x1b6]);
      SupportInventory cards = {0};
      StoryCursor story = {0};
      uint8_t companions[5];
      switch(type) {
        case 8: case 9:
          set_landing_flags(flags,party.heroes,&cards);
          break;
        case 11: case 12: case 13: case 14: case 15:
          namek_farewell(&party,&story,flags);
          break;
        case 16: case 17:
          prepare_ginyu_force(flags,party.saved[PATH_GOKU].level,&cards);
          break;
        case 18: case 19: case 20:
          if(flags[16]) flags[0] |= 2;
          break;
        case 22:
          prepare_frieza_arrival(&party,flags,companions);
          break;
      }
      CHECK(!memcmp(flags,ram+0x170,sizeof flags));
      CHECK(count == ram[0x1bb]);
      CHECK(!memcmp(party.previousOrder, ram+0x190, party.previousCount));
      CHECK(ram[0x190+party.previousCount] == 255);
      for(unsigned i = 0; i < ALLY_SLOTS; i++) compare_member(0xb00+32*i, party.heroes[i]);
      for(unsigned i = 0; i < GROWTH_PATHS; i++) compare_member(0x2800+32*i, party.saved[i]);
    }
  }
}

/* Exercise the actual map 9 entry, including the support-card search
 * and the five-slot dialogue scan after Goku leaves the marching order. */
static void test_cave_boulder(void) {
  static const unsigned steps[] = {0x03f44b,0x03f608,0x03f612,0x03f6a6,0x03f70b};
  static const unsigned lanes[] = {1279,1280,1380,1381,1408,1436,1437};
  for(unsigned lane = 0; lane < sizeof lanes / sizeof lanes[0]; lane++) {
    for(unsigned path = 0; path < 4; path++) {
      memset(ram, 0, sizeof ram);
      CaveBoulder rock = {0};
      uint8_t flags[32] = {0};
      Hero heroes[ALLY_SLOTS] = {0};
      for(unsigned i = 0; i < ALLY_SLOTS; i++) {
        Hero h = {.active=i != 3,.hp=i*i*8,.path=i == 6 ? 12 : i};
        heroes[i] = h;
        ram[0xb00+32*i] = h.active ? 128 : 0;
        ram[0xb03+32*i] = h.hp;
        ram[0xb04+32*i] = h.hp>>8;
        ram[0xb1c+32*i] = h.path;
      }
      for(unsigned tick = 0; tick < 520; tick++) {
        unsigned y = 1279;
        if(path == 1 && tick < 160) y -= tick;
        if(path == 2 && tick > 180) y = 1280;
        if(path == 3) y = 1159;
        WorldPoint player = {lanes[lane],y};
        ram[0x1a2] = player.x;
        ram[0x1a3] = player.x>>8;
        ram[0x1a4] = player.y;
        ram[0x1a5] = player.y>>8;
        ram[0x4f] = tick;
        run(steps[rock.phase]);
        tick_cave_boulder(&rock, player, tick, heroes, flags);
        CHECK((rock.phase != BOULDER_IDLE) == (ram[0x25] == 6));
        if(rock.phase != BOULDER_IDLE) {
          CHECK((unsigned)rock.phase == ram[0x1da]+1u);
          CHECK(rock.y == ram[0x1675]+256*ram[0x1676]);
          CHECK(rock.pose == (ram[0x1677]&3));
        }
        CHECK(rock.fraction == ram[0x164d] && flags[2] == ram[0x172]);
        CHECK(rock.delay == ram[0x1649]);
        for(unsigned i = 0; i < ALLY_SLOTS; i++)
          CHECK(heroes[i].hp == ram[0xb03+32*i]+256*ram[0xb04+32*i]);
      }
    }
  }
}

static void test_namek_triggers(void) {
  static const WorldPoint edges[] = {
    {807,256},{808,256},{959,399},{960,399},{808,255},{959,400},
    {311,872},{312,872},{359,919},{360,919},{312,871},{359,920}
  };
  for(unsigned mask = 0; mask < 128; mask++) {
    for(unsigned i = 0; i < sizeof edges / sizeof edges[0]; i++) {
      memset(ram, 0, sizeof ram);
      uint8_t flags[32] = {0};
      flags[0] = (mask&1) | ((mask&2)<<2) | ((mask&4)<<5);
      flags[3] = ((mask&8)>>3) | ((mask&16)>>1) | (mask&96);
      memcpy(ram+0x170, flags, sizeof flags);
      WorldPoint p = edges[i];
      ram[0x1a2] = p.x;
      ram[0x1a3] = p.x>>8;
      ram[0x1a4] = p.y;
      ram[0x1a5] = p.y>>8;
      ram[0x1649] = i%2 ? 127 : 32;
      NamekTrigger trigger = namek_field_event(p, flags, ram[0x1649]);
      run(0x03f3a1);
      CHECK(trigger.event == ram[0x1d8] && trigger.actor == ram[0x1d3]);
      CHECK(ram[0x1648] == (trigger.event ? 128 : 0));
      CHECK(trigger.playSignal == ram[0x25] && trigger.timer == ram[0x1649]);
      CHECK(!memcmp(flags, ram+0x170, sizeof flags));
    }
  }
}

static void test_namek_return(void) {
  static const unsigned paths[] = {1,3,4,5,6,9,10,11,12};
  for(unsigned mask = 0; mask < 512; mask++) {
    memset(ram, 0, sizeof ram);
    FieldParty party = {0};
    uint8_t flags[32] = {0};
    StoryCursor story = {0};
    for(unsigned i = 0; i < 9; i++) {
      unsigned path = paths[i];
      Hero hero = {.active=true,.withdrawn=!(mask & (1u<<i)),.type=path+1,
                   .path=path,.hp=50,.level=9,.power=2300};
      party.saved[path] = hero;
      put_member(0x2800+32*path, hero);
    }
    run(0x03ecef);
    CHECK(enter_story_map(&party, battle_rules(&check.assets), 11, false) == ram[0x1bb]);
    for(unsigned i = 0; i < ALLY_SLOTS; i++) compare_member(0xb00+32*i, party.heroes[i]);
    namek_farewell(&party, &story, flags);
    CHECK(!memcmp(flags, ram+0x170, sizeof flags));
    for(unsigned i = 0; i < 2; i++)
      CHECK(story.inserts[i] == ram[0x1640+2*i]+256*ram[0x1641+2*i]);
    CHECK(ram[0x1d8] == 28 && ram[0x1648] == 128 && ram[0xd59] == FACE_UP);
  }
}

static void test_copy_man(void) {
  /* $05:D330 selects a party member and replaces the fighter record.
   * $05:A5C5 clears Ki after the animation. Stop before graphics and text. */
  for(unsigned i = 0; i < 512; i++) {
    memset(ram,0,sizeof ram);
    Encounter b = {.rules=battle_rules(&check.assets),.group=23,.phase=TAKING_TURNS};
    /* Keep the lead slot charged so Copy Man reaches the effect under test. */
    b.enemies.slots[0].ki = 120;
    unsigned slot = i%ENEMY_SLOTS;
    Enemy *enemy = &b.enemies.slots[slot];
    *enemy = (Enemy){.present=true,.type=F_COPYMAN,.level=3,.school=3,.defense=30,
                     .hp=53,.maxHp=80,.ki=120,.maxKi=150,.power=1000,.card={7,4,3}};
    b.enemies.count = 1;
    b.heroes[0] = (Hero){.active=true,.type=F_GOKU,.level=5,.hp=300,.maxHp=500,.power=501};
    b.heroes[1] = (Hero){.active=true,.type=F_PICCOLO,.hp=299+i%3,.maxHp=600,
                         .power=(i*39991u)&0xffffff,.withdrawn=(i&8)!=0};
    b.heroes[3] = (Hero){.active=true,.type=F_GOHAN,.hp=0,.maxHp=900};
    b.heroes[5] = (Hero){.active=true,.type=F_CARGO,.hp=850};
    b.heroes[6] = (Hero){.active=true,.type=F_DENDE,.hp=870};
    b.heroes[8] = (Hero){.active=true,.type=F_TIEN,.hp=i&16 ? 300 : 50,.maxHp=370,
                         .power=0xffffff-i};
    for(unsigned j = 0; j < ALLY_SLOTS; j++) put_member(0xb00+32*j,b.heroes[j]);
    put_member(0x1440,(Hero){.active=true,.type=enemy->type,.level=enemy->level,.hp=enemy->hp,
                             .maxHp=enemy->maxHp,.ki=enemy->ki,.maxKi=enemy->maxKi,.power=enemy->power});
    ram[0x14c2] = 1;
    run_effect(0xd330,0x5f,0xd3be);
    run_effect(0xa581,0x5f,0xa8e9);

    b.orders.ready = true;
    b.pendingActor = (Turn){ENEMY_TURN,slot};
    b.targets.count = 1;
    b.targets.slots[0] = 0;
    b.orders.enemySpent[slot] = 7;
    b.activeMove = (ResolvedMove){64,255,255};
    b.orders.enemies[slot].move = b.activeMove;
    RandomStreams rng = {123,456};
    TurnResult out;
    CHECK(play_turn(&b,&rng,(TurnInput){0},&out));
    CHECK(out.transformed && out.attackerType == F_COPYMAN && !out.hit.defeated);
    CHECK(!out.damage.damage && !out.countered && !out.followedUp && b.heroes[0].hp == 300);
    CHECK(enemy->type == ram[0x1441] && enemy->level == ram[0x1442]);
    CHECK(enemy->hp == ram[0x1443]+256*ram[0x1444] && enemy->maxHp == ram[0x144a]+256*ram[0x144b]);
    CHECK(enemy->power == ram[0x1447]+256u*ram[0x1448]+65536u*ram[0x1449]);
    CHECK(!enemy->ki && !ram[0x1445] && !ram[0x1446] && enemy->maxKi == 150);
    CHECK(enemy->school == 3 && enemy->defense == 30 && b.phase == TAKING_TURNS);
  }
}

static void test_rematch_exchange(void) {
  for(unsigned i = 0; i < 64; i++) {
    memset(ram,0,sizeof ram);
    unsigned ally = i%7, foe = 1;
    unsigned a = 0xb00+32*ally, e = 0xe00+32*foe;
    bool allyFalls = i&1;
    Encounter b = {.rules=battle_rules(&check.assets),.group=i&2 ? 79 : 104,.phase=TAKING_TURNS};
    Hero *hero = &b.heroes[ally];
    *hero = (Hero){.active=true,.type=F_PICCOLO,.path=PATH_PICCOLO,.level=24,
                   .hp=240+i,.maxHp=400,.ki=73+i,.maxKi=180,.power=80000+i,.rating=4};
    Enemy *enemy = &b.enemies.slots[foe];
    *enemy = (Enemy){.present=true,.type=i&2 ? F_GINYU98 : F_GINYU,.level=36,
                     .hp=50+i,.maxHp=396,.ki=290,.maxKi=300,.power=120000,.school=4,
                     .card={.attack=9,.defense=3,.suit=5}};
    b.enemies.count = 2;
    b.rewards.opponents.type[foe] = enemy->type;
    put_member(0x1400,*hero);
    put_member(0x1440,(Hero){.active=true,.type=enemy->type,.level=enemy->level,.hp=enemy->hp,
                             .maxHp=enemy->maxHp,.ki=enemy->ki,.maxKi=enemy->maxKi,.power=enemy->power});
    ram[0x1440] = 0x40;
    ram[0x141b] = b.rules.catalog->types[hero->type].school;
    ram[0x145b] = enemy->school;
    ram[0xea3] = b.group;
    ram[0x14c3] = 32*ally;
    ram[0x14c5] = 32*foe;
    run_effect(0xd28d,0,0xdd51);
    memcpy(ram+a,ram+0x1400,32);
    memcpy(ram+e,ram+0x1440,32);

    b.orders.ready = true;
    b.pendingActor = (Turn){ENEMY_TURN,foe};
    b.targets.count = 1;
    b.targets.slots[0] = ally;
    b.activeMove = (ResolvedMove){0x2e,16,255};
    b.orders.enemies[foe].move = b.activeMove;
    b.heroStatus[ally].active = true;
    RandomStreams rng = {123,456};
    TurnResult out;
    TurnInput input = {.blockReactions=true};
    CHECK(play_turn(&b,&rng,input,&out) && out.bodiesChanged && b.bodyChange.active);
    CHECK(b.phase == TAKING_TURNS && !out.damage.damage);
    compare_member(a,*hero);
    CHECK(enemy->type == ram[e+1] && enemy->hp == 240+i && enemy->power == 80000+i);

    /* $05:A2BE restores the first ally before the bag is consulted,
     * even when Ginyu targets someone else on the second attempt. */
    Encounter repeat = b;
    unsigned other = (ally+1)%7;
    repeat.heroes[other] = (Hero){.active=true,.type=F_GOHAN,.path=PATH_GOHAN,.hp=50,.maxHp=70};
    repeat.pendingActor = (Turn){ENEMY_TURN,foe};
    repeat.nextTarget = 0;
    repeat.targets.slots[0] = other;
    repeat.activeMove = (ResolvedMove){0x2e,16,255};
    CHECK(play_turn(&repeat,&rng,(TurnInput){.frogAvailable=true},&out));
    CHECK(out.frogUsed && !repeat.bodyChange.active && !repeat.enemies.slots[foe].present);
    CHECK(repeat.heroes[other].hp == 50 && repeat.heroes[other].type == F_GOHAN);
    /* $05:93D4 uses the saved captain but the new target's own name. */
    ram[0x14c2] = 1;
    ram[0x14c3] = 32*other;
    ram[0x1401] = F_GOHAN;
    run_effect(0x93d4,0,0x943f);
    CHECK(out.names.exchanged && out.names.actor == ram[0x1640] && out.names.target == ram[0x1642]);
    ram[0x14c3] = 32*ally;
    ram[0x1401] = F_GINYU;
    run_effect(0xa2be,0x4d,0xa30b);
    CHECK(!ram[0x15f1]);
    compare_member(a,repeat.heroes[ally]);

    /* Return to the first exchange and inflict a lethal basic hit
     * after both sides have spent some Ki. */
    memcpy(ram+a,ram+0x1400,32);
    ram[0x15f1] = 2;
    hero->ki = 100+i;
    enemy->ki = 30+i;
    ram[a+5] = hero->ki;
    ram[a+6] = 0;
    ram[e+5] = enemy->ki;
    ram[e+6] = 0;
    unsigned victim = allyFalls ? a : e;
    ram[victim+3] = ram[victim+4] = 0;
    ram[0x14c2] = allyFalls;
    run_effect(0x93d4,0,0x943f);
    run_effect(0x9d97,0,0x9e2d);
    b.nextTarget = 0;
    b.pendingActor = allyFalls ? (Turn){ENEMY_TURN,foe} : (Turn){ALLY_TURN,ally};
    b.targets.slots[0] = allyFalls ? ally : foe;
    b.activeMove = (ResolvedMove){0,16,255};
    b.orders.enemies[foe].move = b.activeMove;
    b.round.allies[ally].card = (BattleCard){.attack=9,.defense=2};
    b.enemyStatus[foe].active = !allyFalls;
    b.heroStatus[ally].active = allyFalls;
    if(allyFalls) hero->hp = 1;
    else enemy->hp = 1;
    CHECK(play_turn(&b,&rng,input,&out) && out.hit.defeated);
    CHECK(!b.bodyChange.active && !ram[0x15f1]);
    CHECK(out.names.exchanged && out.names.actor == ram[0x1640] && out.names.target == ram[0x1642]);
    CHECK(out.attackerType == (allyFalls ? F_PICCOLO : F_GINYU));
    compare_member(a,*hero);
    CHECK(enemy->type == ram[e+1] && enemy->school == ram[e+27]);
    CHECK(enemy->ki == ram[e+5] && enemy->hp == ram[e+3]+256u*ram[e+4]);
    CHECK(enemy->present == allyFalls && hero->hp == (allyFalls ? 0 : 6));
  }
}

static void test_body_change(void) {
  for(unsigned i = 0; i < 64; i++) {
    memset(ram, 0, sizeof ram);
    Encounter duel = {.rules=battle_rules(&check.assets),.group=81,.phase=TAKING_TURNS};
    Hero goku = {.active=true,.type=i&1 ? F_GOKU58 : F_GOKU57,.path=PATH_GOKU,
                 .level=15+i%30,.power=20000+i*13200,.maxHp=300+i,.hp=1+i*4,
                 .maxKi=128+i,.ki=2*i,.rating=4,.experience=88000+i};
    duel.heroes[0] = goku;
    Enemy *captain = &duel.enemies.slots[0];
    *captain = (Enemy){.type=F_GINYU,.present=true,.level=36,.hp=1+i,.maxHp=396,
                       .ki=300-i,.maxKi=300,.power=120000,.school=4,.rating=3};
    put_member(0x1400,goku);
    put_member(0x1440,(Hero){.active=true,.type=captain->type,.level=captain->level,
                             .hp=captain->hp,.maxHp=captain->maxHp,.ki=captain->ki,
                             .maxKi=captain->maxKi,.power=captain->power,.rating=captain->rating});
    ram[0x1440] = 0x40;
    ram[0x141b] = check.assets.catalog.types[goku.type].school;
    ram[0x145b] = captain->school;
    run_effect(0xd28d, 0, 0xdd51);
    CHECK(change_ginyu_bodies(&duel) && duel.phase == BODY_CHANGED);
    compare_member(0x1400,duel.heroes[0]);
    compare_member(0x1440,(Hero){.active=true,.type=captain->type,.level=captain->level,
                                 .hp=captain->hp,.maxHp=captain->maxHp,.ki=captain->ki,
                                 .maxKi=captain->maxKi,.power=captain->power,.rating=captain->rating});
    CHECK(captain->school == ram[0x145b] && ram[0x15f1] == 2);
  }
  for(unsigned mask = 0; mask < 8; mask++) {
    for(unsigned slot = 0; slot < 7; slot++) {
      memset(ram, 0, sizeof ram);
      FieldParty party = {.previousCount=7};
      for(unsigned i = 0; i < 7; i++) {
        unsigned path = i == slot ? 0 : i < slot ? i+1 : i;
        party.previousOrder[i] = ram[0x190+i] = path;
        party.saved[path] = (Hero){.active=true,.path=path,.hp=1};
      }
      ram[0x197] = 255;
      uint8_t flags[32] = {0};
      flags[3] = ram[0x173] = 0xc8 | ((mask&3)<<4);
      ram[0x1648] = 128;
      ram[0x1d8] = 50;
      ram[0xea3] = 81;
      ram[0x15fa] = 0x81;
      ram[0x15f1] = mask&4 ? 2 : 0;
      run(0x03fd64);
      CHECK(ginyu_rematch(&party, flags, mask&4) == ram[0xea3]);
      CHECK(!memcmp(flags, ram+0x170, sizeof flags));
      CHECK(party.previousCount == ram[0x1bb] && party.previousCount == 6);
      for(unsigned i = 0; i < 6; i++) CHECK(party.heroes[i].path == ram[0x190+i]);
    }
  }
}

static void test_ginyu_triggers(void) {
  static const WorldPoint edges[] = {
    {383,2048},{384,2048},{1407,2048},{1408,2048},{896,1535},{896,1536},{896,2559},{896,2560},
    {1855,864},{1856,864},{2111,864},{2112,864},{1920,735},{1920,736},{1920,991},{1920,992}
  };
  for(unsigned mask = 0; mask < 128; mask++) {
    for(unsigned i = 0; i < sizeof edges / sizeof edges[0]; i++) {
      memset(ram, 0, sizeof ram);
      uint8_t flags[32] = {0};
      flags[3] = ((mask&1)<<7) | ((mask&32)>>3);
      flags[4] = mask&6;
      memcpy(ram+0x170, flags, sizeof flags);
      WorldPoint p = edges[i];
      ram[0x1a2] = p.x;
      ram[0x1a3] = p.x>>8;
      ram[0x1a4] = p.y;
      ram[0x1a5] = p.y>>8;
      ram[0x1bc] = (mask&8) != 0;
      ram[0xd88] = mask&16;
      ram[0x1648] = mask&64 ? 128 : 0;
      run(0x03f4ae);
      NamekTrigger trigger = ginyu_field_event(p, flags, mask&8, mask&16, mask&64);
      CHECK(trigger.event == ram[0x1d8] && trigger.actor == ram[0x1d3]);
      CHECK(!memcmp(flags, ram+0x170, sizeof flags));
    }
  }
}

static void test_ginyu_arrival(void) {
  const unsigned paths[] = {1,3,4,5,6,7};
  for(unsigned mask = 0; mask < 64; mask++) {
    for(unsigned level = 33; level <= 36; level++) {
      memset(ram, 0, sizeof ram);
      FieldParty party = {0};
      uint8_t flags[32] = {0};
      ram[0x2802] = level;
      for(unsigned i = 0; i < 6; i++) {
        if(!(mask & (1u<<i))) continue;
        Hero hero = {.active=true,.type=66+i,.path=paths[i],.hp=50,.level=19,.power=2300};
        party.saved[paths[i]] = hero;
        put_member(0x2800+32*paths[i], hero);
      }
      SupportInventory cards = {0};
      for(unsigned i = 0; i < 9; i++) {
        if(i && i < 7 && !(mask & (1u<<(i-1)))) continue;
        unsigned type = !i ? CARD_GOKU : i == 8 ? CARD_PICCOLO : CARD_ONE_STAR+i-1;
        ram[0x100+2*cards.count] = type;
        ram[0x101+2*cards.count] = 128+i;
        cards.cards[cards.count++] = (SupportCard){type,128+i};
      }
      ram[0x1b2] = cards.count;
      run(0x03ed9c);
      CHECK(enter_story_map(&party, battle_rules(&check.assets), 16, false) == ram[0x1bb]);
      for(unsigned i = 0; i < ALLY_SLOTS; i++) compare_member(0xb00+32*i, party.heroes[i]);
      prepare_ginyu_force(flags, level, &cards);
      CHECK(!memcmp(flags, ram+0x170, sizeof flags));
      CHECK(cards.count == ram[0x1b2] && cards.count == 2);
      for(unsigned i = 0; i < cards.count; i++) {
        CHECK(cards.cards[i].type == ram[0x100+2*i]);
        CHECK(cards.cards[i].attributes == ram[0x101+2*i]);
      }
    }
  }
}

static void test_second_form_return(void) {
  static const unsigned paths[] = {2,1,3,4,5,6,7,11};
  for(unsigned mask = 0; mask < 256; mask++) {
    memset(ram, 0, sizeof ram);
    FieldParty party = {0};
    unsigned size = 0;
    for(unsigned i = 0; i < 8; i++) {
      if(!(mask & (1u<<i))) continue;
      Hero hero = {.active=true,.type=61+i,.path=paths[i],.hp=200+i,.level=37,.power=190000+i};
      party.heroes[size] = hero;
      ram[0x190+size++] = paths[i];
      put_member(0x2800+32*paths[i], hero);
    }
    ram[0x190+size] = 255;
    run(0x03eee2);
    CHECK(enter_story_map(&party, battle_rules(&check.assets), 24, false) == ram[0x1bb]);
    CHECK(ram[0x1bb] == size && ram[0x1d8] == 59 && ram[0x172] == 0xc0);
    for(unsigned i = 0; i < ALLY_SLOTS; i++) compare_member(0xb00+32*i, party.heroes[i]);
  }
}

static void test_awakening_staging(void) {
  memset(ram,0,sizeof ram);
  ram[0x21] = 0x14;
  memcpy(ram+4,rom+0xf3c32,4);
  for(unsigned line = ACCUSE_FRIEZA; line <= SUPER_SAIYAN; line++) {
    AwakeningStage stage = awakening_stage(line);
    if(line == ACCUSE_FRIEZA || line == NO_FORGIVENESS || line == SUPER_SAIYAN) {
      ram[0x142e] = ram[0x142f] = 255;
      run_effect(line == ACCUSE_FRIEZA ? 0xd955 : 0xd934,0,0xca8d);
      CHECK(!ram[0x142e] && !ram[0x142f]);
    }
    CHECK(stage.x == ram[0x1424]+256*ram[0x1425]);
    CHECK(stage.y == ram[0x1426]+256*ram[0x1427]);
    if(line != ACCUSE_FRIEZA && line != SUPER_SAIYAN) {
      CHECK(!stage.textDelay);
      continue;
    }
    unsigned at = line == ACCUSE_FRIEZA ? 0xf3c36 : 0xf3ce8;
    CHECK(rom[at] == 0x33 && stage.textDelay == rom[at+1]);
    memcpy(ram+4,rom+at+1,2);
    ram[0x1435] = 254;
    ram[0x1436] = 0xbc;
    for(unsigned frame = 0; frame < stage.textDelay; frame++) {
      run_effect(0xd531,0,0xdd68);
      CHECK(stage.pose == (ram[0x1421]&127));
      bool done = frame+1 == stage.textDelay;
      CHECK(ram[0x1435] == (done ? 1 : 254) && ram[0x1436] == (done ? 0xbd : 0xbc));
      CHECK(ram[0x142b] == (done ? 0 : frame+1));
    }
  }
  ram[0x71b] = 128;
  CHECK(run_effect(0xd1d6,0,0xd1db) == 128);
  ram[0x71b] = 0;
  CHECK(!run_effect(0xd1d6,0,0xca8d));
}

static void test_awakening_poses(void) {
  memset(ram,0,sizeof ram);
  ram[0x21] = 0x14;
  CHECK(rom[0xf3c6e] == 0x35 && rom[0xf3cef] == 0x35);
  ram[4] = rom[0xf3c6f];
  CHECK(run_effect(0xdcde,0,0x9621) == CUE_AWAKENING && ram[0x15da] == CUE_AWAKENING);
  ram[4] = rom[0xf3cf0];
  CHECK(run_effect(0xdcde,0,0x9621) == CUE_END_AWAKENING);
  unsigned age = 0;
  CHECK(rom[0xf3c6c] == 1 && rom[0xf3c6d] == AWAKENING_HOLD);
  while(age < rom[0xf3c6d]) {
    AwakeningPose pose = awakening_pose(SHOUT_FRIEZA,age++);
    CHECK(pose.fighter == F_GOKU && pose.pose == 37);
  }
  for(unsigned at = 0xf3c70; at < 0xf3cd8; at += 8) {
    CHECK(rom[at] == 0x44 && rom[at+2] == 0x4e && !rom[at+3] && rom[at+5] == 0x33);
    ram[4] = rom[at+1];
    run_effect(0xd7ce,0,0xd7dd); /* Stop at the sheet load. */
    ram[4] = rom[at+6];
    ram[5] = rom[at+7];
    ram[0x1435] = 0;
    for(unsigned frame = 0; frame < rom[at+6]; frame++) {
      run_effect(0xd531,0,0xdd68);
      AwakeningPose pose = awakening_pose(SHOUT_FRIEZA,age++);
      CHECK(pose.fighter == ram[0x1420] && pose.fighter == rom[at+4]);
      CHECK(pose.pose == (ram[0x1421]&127));
      CHECK(ram[0x1435] == (frame+1 == rom[at+6] ? 3 : 0));
    }
  }
  CHECK(age == 146 && awakening_pose(SHOUT_FRIEZA,age).fighter == F_GOKU59);
  CHECK(awakening_pose(SUPER_SAIYAN,0).pose == rom[0xf3cea]);
}

static void test_awakening_names(void) {
  for(unsigned fighter = 0; fighter < REV1_ENEMIES; fighter++) {
    memset(ram,0,sizeof ram);
    ram[0x1401] = fighter;
    run_effect(0xa9e2,0,0xa9f3);
    CHECK(fallen_ally_bit(check.assets.catalog.types[fighter].identity) == ram[0x14d2]);
  }
  for(unsigned mask = 1; mask < 128; mask++) {
    memset(ram,0,sizeof ram);
    ram[0x14d2] = mask;
    AwakeningSpeech speech = {.line=ACCUSE_FRIEZA,.remaining=mask};
    while(ram[0x14d2]) {
      run_effect(0x9447,0,0x947b);
      advance_awakening(&speech);
      CHECK(speech.line == REMEMBER_ALLIES && speech.remaining == ram[0x14d2]);
      CHECK(speech.first == ram[0x1640] && speech.second == ram[0x1642]);
      uint16_t resume = 0xbc2f + actor_command(0x68,0x1400,0xbc43-0xbc2f);
      CHECK(resume == (speech.remaining ? 0xbc3f : 0xbc46));
    }
    for(unsigned line = NO_FORGIVENESS; line <= SUPER_SAIYAN; line++) {
      advance_awakening(&speech);
      CHECK(speech.line == line);
    }
    advance_awakening(&speech);
    CHECK(!speech.line);
  }
}

static void test_super_saiyan(void) {
  for(unsigned flags = 0; flags < 128; flags++) {
    memset(ram, 0, sizeof ram);
    Encounter b = {.rules=battle_rules(&check.assets),.startingAllies=3,
                   .group=flags&1 ? 86 : 110,.surchargeDue=true};
    unsigned slot = flags&2 ? 8 : 0;
    b.heroes[slot] = (Hero){.active=true,.type=flags&4 ? F_GOKU58 : F_GOKU57,
      .level=flags&8 ? 47 : 46,.hp=flags&16 ? 0 : 30,.ki=3,.power=10000,.experience=178000};
    b.heroes[1] = (Hero){.active=true,.path=PATH_GOHAN,.type=F_GOHAN,.hp=flags&32 ? 0 : 80};
    b.heroes[3] = (Hero){.active=true,.path=PATH_TIEN,.type=F_TIEN,.hp=flags&64 ? 0 : 65};
    ram[0x1bb] = ram[0xd9a] = b.startingAllies;
    ram[0xea3] = b.group;
    ram[0xc36] = 1;
    for(unsigned i = 0; i < ALLY_SLOTS; i++) put_member(0xb00+32*i, b.heroes[i]);
    run(0x038683);
    bool transformed = awaken_super_saiyan(&b);
    CHECK(transformed == (ram[0xb1b+32*slot] == 6));
    CHECK(b.surchargeDue == !!ram[0xc36]);
    for(unsigned i = 0; i < ALLY_SLOTS; i++) compare_member(0xb00+32*i, b.heroes[i]);
    if(transformed) {
      CHECK(b.basePower == 4999999 && b.heroes[slot].hp == 800 && b.heroes[slot].ki == 189);
      b.heroes[slot].hp--;
      CHECK(!awaken_super_saiyan(&b) && b.heroes[slot].hp == 799);
    }
  }
}

static void test_battery(void) {
  Battery portable;
  memset(&portable, 0xa5, sizeof portable);
  cartridge = portable;
  for(unsigned slot = 0; slot < SAVE_SLOTS; slot++) {
    memset(ram, 0, sizeof ram);
    ram[0xd62] = slot;
    for(unsigned i = 0; i < 0x3f0; i++) ram[0x2800+i] = sample(256);
    for(unsigned i = 0; i < 0xfe; i++) ram[0x100+i] = sample(256);
    for(unsigned i = 0; i < 3; i++) ram[0x4c00+i] = sample(256);
    ram[0x1d7] = 0;
    ram[0x171] &= 0xfe; /* No suspended Goku flight on map 24. */
    ram[0x1a0] = slot == 0 ? 24 : slot == 1 ? 55 : 58;
    ram[0x33] = 87;
    ram[0x35] = 38;
    put_member(0xb00, (Hero){.active=true,.type=F_GOKU,.path=PATH_GOKU,.hp=50});
    put_member(0xb40, (Hero){.active=true,.type=F_PICCOLO,.path=PATH_PICCOLO,.hp=15});
    run(0x03e556);
    SaveRecord record;
    memcpy(record.roster, ram+0x2800, sizeof record.roster);
    memcpy(record.progress, ram+0x100, sizeof record.progress);
    CHECK(write_save(&portable, slot, &record));
    CHECK(!memcmp(&portable, &cartridge, sizeof portable));
    SaveRecord result;
    CHECK(read_save(&portable, slot, &result) == SAVE_PRIMARY);
    CHECK(!memcmp(&record, &result, sizeof result));
    memset(ram, 0, sizeof ram);
    ram[0xd8e] = slot;
    run(0x03e5fc);
    CHECK(!memcmp(result.roster, ram+0x2800, sizeof result.roster));
    CHECK(!memcmp(result.progress, ram+0x100, sizeof result.progress));
    CHECK(!memcmp(result.roster, ram+0xb00, 32));
    CHECK(!memcmp(result.roster+32*PATH_PICCOLO, ram+0xb20, 32));
    CHECK(ram[0xd87] == (slot == 0 ? 0 : slot == 1 ? 12 : 4));
  }

  /* Map 24 resumes the solo flight after the fourth-form battle.
   * Both event counters are reset when the party is restored. */
  SaveRecord solo;
  CHECK(read_save(&portable, 0, &solo) == SAVE_PRIMARY);
  solo.progress[0x71] |= 1;
  solo.progress[0xd2] = solo.progress[0xe2] = 7;
  CHECK(write_save(&cartridge, 0, &solo));
  memset(ram, 0, sizeof ram);
  run(0x03e5fc);
  CHECK(ram[0x1661] == 4 && !ram[0x1d2] && !ram[0x1e2]);

  /* Vary the three slots independently. A broken primary signature
   * suppresses the backup check, even with a good copy available. */
  for(unsigned pattern = 0; pattern < 125; pattern++) {
    Battery damaged = portable;
    unsigned choices = pattern;
    for(unsigned slot = 0; slot < SAVE_SLOTS; slot++, choices /= 5) {
      unsigned start = 0x100+0x500*slot;
      unsigned state = choices%5;
      if(state == 1) damaged.bytes[start+0x3e0] ^= 1;
      if(state == 2 || state == 3) damaged.bytes[start+0x4ee] ^= 1;
      if(state == 3 || state == 4) damaged.bytes[start+0x1000+55] ^= 128;
      static const SaveStatus expected[] = {
        SAVE_PRIMARY, SAVE_ABSENT, SAVE_BACKUP, SAVE_DAMAGED, SAVE_PRIMARY
      };
      CHECK(read_save(&damaged, slot, NULL) == expected[state]);
    }
    cartridge = damaged;
    memset(ram, 0, sizeof ram);
    run(0x03e70e);
    CHECK(recover_saves(&damaged) == ram[0x4e20]);
    CHECK(!memcmp(&damaged, &cartridge, sizeof damaged));
  }
}

static void test_fallen_heroes(void) {
  /* All 3^9 arrangements of empty, surviving and fallen slots. Use
   * distinct paths so a misplaced save cannot be hidden by a later one. */
  for(first = 0; first < 19683; first++) {
    memset(ram,0,sizeof ram);
    FieldParty party = {0};
    unsigned pattern = first;
    for(unsigned i = 0; i < ALLY_SLOTS; i++, pattern /= 3) {
      unsigned state = pattern%3;
      if(!state) continue;
      Hero hero = {.active=true,.type=i,.level=10+i,.path=8-i,.maxHp=280,
                   .hp=state == 1 ? 102 : 0,.ki=12+i,.maxKi=67,
                   .power=150000+i,.experience=5120+i,.rating=i};
      if(state == 2 && (i&1)) {
        hero.withdrawn = true;
        hero.hp = 6;
      }
      party.heroes[i] = hero;
      put_member(0xb00+32*i,hero);
      ram[0x1bb]++;
    }
    unsigned count = ram[0x1bb];
    run(0x03ef29);
    CHECK(count-remove_fallen_heroes(&party) == ram[0x1bb]);
    for(unsigned i = 0; i < ALLY_SLOTS; i++) {
      compare_member(0xb00+32*i,party.heroes[i]);
      CHECK(!party.heroes[i].active || hero_available(&party.heroes[i]));
    }
    for(unsigned i = 0; i < GROWTH_PATHS; i++)
      compare_member(0x2800+32*i,party.saved[i]);
    CHECK(!remove_fallen_heroes(&party));
  }
}

static void test_ending_cast(void) {
  for(unsigned mask = 0; mask < 512; mask++) {
    memset(ram, 0, sizeof ram);
    Hero heroes[ALLY_SLOTS] = {0};
    for(unsigned i = 0; i < 8; i++) {
      unsigned slot = 7-i;
      heroes[slot] = (Hero){.active=true,.path=i,.hp=(mask>>i)&1,
                            .type=!i && (mask&256) ? F_GOKU59 : i};
      put_member(0xb00+32*slot, heroes[slot]);
    }
    run(0x0096a9);
    CHECK(select_ending_cast(heroes) == ram[0x82]);
    for(unsigned i = 0; i < 8; i++)
      CHECK(hero_available(&heroes[i]) == (ram[0xb00+32*i] >= 0xc0));
  }
}

static void test_encounter_limits(void) {
  static const unsigned maps[] = {0,2,5,22,24,31,32,55};
  for(unsigned m = 0; m < sizeof maps / sizeof *maps; m++)
    for(unsigned mask = 0; mask < 128; mask++) {
      memset(ram, 0, sizeof ram);
      FieldParty party = {0};
      uint8_t flags[32] = {[1]=mask&1, [3]=(mask&6)<<4};
      memcpy(ram+0x170, flags, sizeof flags);
      ram[0x1a0] = maps[m];
      ram[0xd8b] = 2;
      ram[0xd8a] = 7;
      ram[0x1b0] = 3;
      FriezaPursuit pursuit = {.battles=3};
      for(unsigned i = 0; i < 2; i++) {
        Hero hero = {.active=(mask&(8u<<i)) != 0,.path=i ? PATH_PICCOLO : PATH_GOKU,
                     .hp=1,.level=4-i+!!(mask&(32u<<i))};
        party.heroes[i] = hero;
        put_member(0xb00+32*i, hero);
      }
      bool disabled = suppress_field_encounters(maps[m], &party, flags, &pursuit);
      run(0x02d428);
      CHECK(ram[0xd8b] == (disabled ? 0 : 2) && ram[0xd8a] == (disabled ? 0 : 7));
      CHECK(ram[0x1b0] == pursuit.battles);
    }
}

static void store_stats(unsigned slot, const Hero *hero) {
  unsigned at = 0xb00+32*slot;
  ram[at] = hero_available(hero) ? 0xc0 : 0x80;
  ram[at+1] = hero->type;
  ram[at+2] = hero->level;
  put24(at+3,hero->hp);
  put24(at+5,hero->ki);
  put24(at+7,hero->power);
  put24(at+10,hero->maxHp);
  put24(at+12,hero->maxKi);
  ram[at+14] = hero->rating;
  put24(at+15,hero->experience);
  ram[at+27] = check.assets.types[hero->type].school;
  ram[at+28] = hero->path;
}

static void check_status_page(const TextPage *page) {
  for(unsigned y = 0; y < TEXT_ROWS; y++)
    for(unsigned x = 0; x < TEXT_COLUMNS; x++) {
      unsigned at = 0x3000+2*(y*TEXT_COLUMNS+x);
      CHECK(page->tiles[y][x] == ram[at]+256*ram[at+1]);
    }
}

static void test_save_previews(void) {
  const unsigned routines[] = {0x01b35d,0x01b434,0x01b453};
  for(unsigned slot = 0; slot < SAVE_SLOTS; slot++)
    for(unsigned mask = 0; mask < 10; mask++) {
      memset(ram,0,sizeof ram);
      Hero heroes[3];
      SaveStatus status = mask == 9 ? SAVE_DAMAGED : mask == 8 ? SAVE_ABSENT : SAVE_PRIMARY;
      if(status != SAVE_ABSENT) memcpy(ram+0x2be0,rom+0x1e5f4,8);
      if(status == SAVE_DAMAGED) ram[0x4e20] = 1u<<slot;
      for(unsigned i = 0; i < 3; i++) {
        heroes[i] = (Hero){.active=true,.path=i,.type=standard_growth[i].heroType,
          .hp=(mask & (1u<<i)) ? 400+i : 0,.ki=i*11,.power=i*123456,.level=21};
        store_stats(i,&heroes[i]);
      }
      run(routines[slot]);
      TextPage page = {0};
      CHECK(draw_save_preview(&page,slot,status,heroes));
      check_status_page(&page);
    }
}

static void check_status_face(const StatusParty *party, unsigned slot, unsigned x, unsigned y) {
  unsigned first = portrait_origin(slot) | (status_palette(party,slot)<<10);
  const unsigned rows[] = {0,16,4,20};
  for(unsigned j = 0; j < 4; j++)
    for(unsigned i = 0; i < 4; i++) {
      unsigned at = 0x4000+2*((y+j)*32+x+i);
      CHECK(first+rows[j]+i == ram[at]+256u*ram[at+1]);
    }
}

static void check_face_colors(unsigned address, unsigned typeId) {
  Palette palette;
  CHECK(actor_palette(&palette,typeId));
  for(unsigned i = 0; i < PALETTE_COLORS; i++) {
    unsigned at = address+2*i;
    CHECK(palette.colors[i] == ram[at]+256*ram[at+1]);
  }
}

static void draw_rom_layout(unsigned layout) {
  type = layout;
  run(0x01be70);
  const MenuLayout *group = &menu_layouts[layout];
  CHECK(ram[3] == group->count+1);
  for(unsigned i = 0; i < group->count; i++) {
    ram[0xd66] = ram[0x4800+i];
    CHECK(ram[0xd66] == group->windows[i]);
    run(0x01b72b);
  }
  type = 0;
}

static void test_menu_layouts(void) {
  for(unsigned window = 0; window < MENU_WINDOWS; window++) {
    unsigned count = menu_cursors[window].count;
    if(window == 45) count = 7;
    for(unsigned i = 0; i < count; i++)
      for(unsigned blink = 0; blink < 2; blink++) {
        memset(ram,0,sizeof ram);
        ram[0x1bb] = ram[0x1b3] = ram[0xc34] = ram[0xea0] = count;
        ram[0xd66] = window;
        ram[0xd62] = i;
        ram[0xd6a] = window == SPEED_WINDOW ? 128 : 0;
        ram[0] = (window == SPEED_WINDOW ? 0x29 : 0x27)+blink;
        run(0x01b90f);
        CHECK(ram[0xd64] == count);
        TextPage page = {0};
        CHECK(draw_menu_cursor(&page,window,i,blink));
        check_status_page(&page);
      }
  }
  for(unsigned layout = 0; layout < MENU_LAYOUTS; layout++) {
    unsigned limit = 1;
    if(layout == 2) limit = 24; /* Three pages of eight cards. */
    if(layout == 6 || layout == LAYOUT_REORDER) limit = ALLY_SLOTS;
    for(unsigned count = 1; count <= limit; count++) {
      memset(ram,0,sizeof ram);
      unsigned rows = count;
      if(layout == 2) {
        ram[0x1b2] = count;
        ram[0xd63] = (count-1)/8;
        rows = 1+(count-1)%8;
      } else ram[0x1bb] = count;
      draw_rom_layout(layout);
      TextPage page = {0};
      CHECK(draw_menu_layout(&page,layout,rows));
      check_status_page(&page);
    }
  }
}

static void test_field_hand(void) {
  memset(ram,0,sizeof ram);
  PlayerHand hand = {.count=HAND_SIZE};
  for(unsigned i = 0; i < HAND_SIZE; i++) {
    hand.cards[i] = (BattleCard){i+1,8-i,i};
    ram[0x143+6*i] = i+1;
    ram[0x144+6*i] = 8-i;
    ram[0x145+6*i] = i;
  }
  for(unsigned age = 0; age <= HAND_REVEAL_TICKS; age++) {
    run(age ? 0x01907c : 0x01904b);
    CHECK(ram[0xd68] == (age == HAND_REVEAL_TICKS ? 2 : 1));
    TextPage page = {0};
    CHECK(field_hand_tiles(&page,&hand,age));
    check_status_page(&page);
  }
}

static void test_stats(void) {
  test_menu_layouts();
  test_field_hand();
  memset(ram,0,sizeof ram);
  run(0x008908);
  check_face_colors(0x2c0,F_GOKU);
  check_face_colors(0x2e0,F_PICCOLO);
  ram[0xb01] = F_GINYU;
  run(0x01c796);
  check_face_colors(0x2a0,F_GINYU);
  for(unsigned slot = 0; slot < ALLY_SLOTS; slot++)
    for(unsigned key = 0; key < 4; key++) {
      memset(ram,0,sizeof ram);
      ram[0xd62] = slot%3;
      ram[0xd63] = slot/3;
      ram[0x48] = 1u<<key;
      run(0x01bd44);
      CHECK(status_neighbor(slot,key >= 2,key%2) == ram[0xd62]+3u*ram[0xd63]);
    }
  for(unsigned battle = 0; battle < 2; battle++) {
    for(unsigned count = 1; count <= ALLY_SLOTS; count++) {
      Encounter fight = {0};
      Hero *heroes = fight.heroes;
      StatusParty party = {.heroes=heroes,.battle=battle ? &fight : NULL};
      memset(ram,0,sizeof ram);
      ram[0x61] = battle;
      ram[0x1bb] = count;
      for(unsigned i = 0; i < count; i++) {
        heroes[i] = (Hero){.active=true,.path=i,.type=standard_growth[i].heroType,
          .hp=i%3 ? 444+i : 0,.maxHp=1200,.ki=i*11,.maxKi=112,.power=400000+i,.level=21};
        store_stats(i,&heroes[i]);
        if(battle && i%3 == 1) {
          fight.marked[i] = true;
          ram[0xb00+32*i] |= 2;
        }
      }
      draw_rom_layout(LAYOUT_STATS);
      run(0x01a77b);
      run(0x0190d4);
      /* $01:9245 fills the trailing portrait spaces. */
      run(count < ALLY_SLOTS ? 0x019245 : 0x01925d);
      for(unsigned i = 0; i < count; i++)
        check_status_face(&party,i,10+8*(i%3),2+8*(i/3));
      TextPage page = {0};
      CHECK(draw_menu_layout(&page,LAYOUT_STATS,0));
      CHECK(party_status_tiles(&page,&party));
      check_status_page(&page);
    }
  }
  for(unsigned path = 0; path < PATH_GUEST; path++) {
    const GrowthPath *growth = &standard_growth[path];
    unsigned minimum = growth->minimum ? growth->minimum : 1;
    unsigned maximum = growth->fixedStats ? minimum : growth->maximum;
    for(unsigned battle = 0; battle < 2; battle++) {
      for(unsigned level = minimum; level <= maximum+battle; level++) {
        bool swapped = level > maximum;
        unsigned actual = swapped ? minimum : level;
        Hero hero = {.active=true,.type=growth->heroType,.path=path,.level=actual,.rating=level%9,
                     .hp=43,.maxHp=198,.ki=level%2 ? 0 : 56,.maxKi=87,.power=500+level,
                     .experience=growth->levels[actual-1].experience};
        memset(ram,0,sizeof ram);
        ram[0x61] = battle;
        unsigned slot = (level+path)%ALLY_SLOTS;
        draw_rom_layout(LAYOUT_FIGHTER);
        ram[0x1bb] = slot+1;
        ram[0xd62] = slot%3;
        ram[0xd63] = slot/3;
        ram[0xd68] = 3;
        store_stats(slot,&hero);
        Encounter fight = {.rules=battle_rules(&check.assets)};
        unsigned at = 0xb00+32*slot;
        if(swapped) {
          fight.bodyChange.active = true;
          fight.bodyChange.ally = slot;
          fight.bodyChange.originalAlly = hero.type;
          ram[0x15f1] = 2;
          put24(0x15f2,32*slot);
          ram[at+1] = hero.type = F_GINYU;
        }
        fight.heroes[slot] = hero;
        fight.heroStatus[slot].active = level&1;
        fight.powerCards[slot].card = level&2 ? 5 : 0;
        if(battle && (level&1)) ram[at+25] = 0x82;
        if(battle && (level&2)) ram[at] |= 0x20;
        StatusParty party = {fight.heroes,fight.rules,battle ? &fight : NULL};
        const MoveList *moves = status_moves(&party,slot);
        ram[0xd66] = 16;
        run(0x01a808);
        run(0x01a976);
        for(unsigned row = 0; !row || technique_index(moves,row); row++) {
          ram[0xd62] = row;
          run(0x01a999);
          if(!row) run(0x01a9d0);
          TextPage page = {0};
          CHECK(ram[at+1] == hero.type);
          CHECK(draw_menu_layout(&page,LAYOUT_FIGHTER,0));
          CHECK(fighter_status_tiles(&page,&party,slot,row));
          check_status_face(&party,slot,6,22);
          check_status_page(&page);
        }
      }
    }
  }
}

static void test_party_order(void) {
  for(unsigned count = 1; count <= ALLY_SLOTS; count++)
    for(unsigned firstSlot = 0; firstSlot < count; firstSlot++) {
      Encounter battle = {.phase=ENTER_COMMANDS};
      FieldParty party = {0};
      uint8_t order[ALLY_SLOTS] = {0};
      memset(ram,0,sizeof ram);
      ram[0x1bb] = count;
      for(unsigned i = 0; i < count; i++) {
        Hero hero = {.active=true,.type=i,.hp=100+i,.ki=31+i,.level=10+i};
        battle.heroes[i] = party.heroes[i] = hero;
        unsigned at = 0xb00+32*i;
        ram[at] = 0xc0;
        ram[at+1] = hero.type;
        ram[at+2] = hero.level;
        ram[at+3] = hero.hp;
        ram[at+5] = hero.ki;
        order[i] = (firstSlot+count-i)%count;
      }
      for(unsigned i = 0; i < count; i++) {
        ram[0xd62] = order[i];
        ram[0xd6b] = i;
        run(0x019547);
      }
      run(0x019430);
      FieldParty outdoor = party;
      CHECK(reorder_field_party(&outdoor,order));
      CHECK(reorder_party(&battle,&party,order));
      for(unsigned i = 0; i < count; i++) {
        unsigned at = 0xb00+32*i;
        CHECK(outdoor.heroes[i].type == ram[at+1] && outdoor.heroes[i].hp == ram[at+3]);
        CHECK(battle.heroes[i].type == ram[at+1] && party.heroes[i].type == ram[at+1]);
        CHECK(battle.heroes[i].level == ram[at+2] && battle.heroes[i].hp == ram[at+3]);
        CHECK(battle.heroes[i].ki == ram[at+5]);
      }
    }
}

static void test_battle_labels(void) {
  /* Use the cartridge's own pointer table and text printer, including
   * the item warning stored at two different block numbers. */
  static const struct { unsigned id; BattleLabels labels; } blocks[] = {
    {5,PARTY_SIZE_LABELS}, {7,CARD_USE_LABELS}, {8,CARD_ACTION_LABELS},
    {9,DEBUG_LABELS}, {10,SOUND_TEST_LABELS}, {43,KI_BP_LABELS},
    {50,CANNOT_USE_LABELS}, {51,CANNOT_DROP_LABELS}, {52,NO_EFFECT_LABELS},
    {65,NO_EFFECT_LABELS}, {68,SPIRIT_BOMB_LABELS}, {74,INDOOR_LABELS},
    {75,PRACTICE_LABELS}, {76,CONFIRM_LABELS}, {77,LOW_KI_LABELS},
    {78,MATCH_LABELS}, {79,DAMAGED_DATA_LABELS}
  };
  for(unsigned i = 0; i < sizeof blocks/sizeof *blocks; i++) {
    TextPage page = {0};
    memset(ram,0,sizeof ram);
    ram[0] = blocks[i].id;
    run(0x009c67);
    CHECK(draw_battle_labels(&page,blocks[i].labels));
    check_status_page(&page);
  }
  const unsigned routines[] = {0x01ace5,0x01acee,0x01acf2,0x01a65a,0x01a63c,0x01b28f,
                                0x01a595,0x01a5bd,0x01a68c,0x01b348,0x01a674,0x01b474};
  for(unsigned i = MAIN_LABELS; i <= LOAD_LABELS; i++) {
    memset(ram,0,sizeof ram);
    run(routines[i]);
    TextPage page = {0};
    CHECK(draw_battle_labels(&page,i));
    if(i == ORDER_LABELS) {
      uint8_t glyphs[10];
      TextSpan question;
      CHECK(encode_name(&question,glyphs,sizeof glyphs,"これで いいですか？"));
      CHECK(write_card_name(&page,18,23,question));
    }
    for(unsigned y = 0; y < TEXT_ROWS; y++)
      for(unsigned x = 0; x < TEXT_COLUMNS; x++) {
        unsigned at = 0x3000+2*(y*TEXT_COLUMNS+x);
        CHECK(page.tiles[y][x] == ram[at]+256*ram[at+1]);
      }
  }
  memset(ram,0,sizeof ram);
  run(0x01a66c);
  TextPage confirm = {0};
  uint8_t glyphs[10];
  TextSpan question;
  CHECK(encode_name(&question,glyphs,sizeof glyphs,menu_questions[1]));
  CHECK(write_card_name(&confirm,18,23,question) && draw_battle_labels(&confirm,ORDER_LABELS));
  check_status_page(&confirm);
  ram[0x47] = 0x80;
  ram[0xd66] = SAVE_WINDOW;
  run(0x0196d9);
  CHECK(ram[0x4800] == SLOT_WINDOW && ram[0xd68] == 1);
  for(unsigned choice = 0; choice < 5; choice++) {
    memset(ram,0,sizeof ram);
    ram[0x47] = 0x80;
    ram[0xd62] = choice;
    ram[0xd66] = FIELD_WINDOW;
    run(0x018f4b);
    const uint8_t pages[] = {0,15,ORDER_WINDOW,SPEED_WINDOW,SAVE_WINDOW};
    if(!choice) CHECK(ram[0xd5f] == 6 && ram[0xd60] == 6);
    else CHECK(ram[0x4800] == pages[choice]);
  }
  for(unsigned choice = 0; choice < 3; choice++) {
    memset(ram,0,sizeof ram);
    ram[0x47] = 0x80;
    ram[0xd62] = choice;
    run(0x019870);
    const uint8_t firstPage[] = {0x0f,2,5};
    CHECK(ram[0x4800] == firstPage[choice]);
  }
  for(unsigned speed = 0; speed < 5; speed++) {
    memset(ram,0,sizeof ram);
    ram[0x1d0] = speed;
    run(0x01a65a);
    CHECK(ram[0xd62] == speed);
    ram[0x47] = 0x80;
    ram[0x61] = 1;
    ram[0xd62] = 4-speed;
    run(0x0196ad);
    CHECK(ram[0x1d0] == 4-speed);
  }
}

static void test_enemy_status(void) {
  for(unsigned id = 0; id < REV1_ENEMIES; id++)
    for(unsigned present = 0; present < 2; present++) {
      EnemyParty enemies = {.slots={{.type=id,.present=present}}};
      memset(ram,0,sizeof ram);
      ram[0x47] = 0x40;
      ram[0xe00] = present ? 0x40 : 0;
      ram[0xe01] = id;
      inspectCue = 0;
      run(0x0197a1);
      CHECK(inspectCue == (can_inspect_enemies(&enemies) ? CUE_CONFIRM : CUE_DENIED));
    }
  const unsigned devices[] = {0,CARD_SCOUTER_A,CARD_SCOUTER_B};
  for(unsigned model = 0; model < 3; model++)
    for(unsigned trial = 0; trial < REV1_ENEMIES; trial++) {
      EnemyParty party = {0};
      memset(ram,0,sizeof ram);
      unsigned device = devices[model];
      ram[0x1ae] = device ? 0x82 : 0;
      ram[0x1af] = device;
      ram[0xc40] = trial%2;
      for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
        if(i && (trial & (1u<<i))) continue;
        unsigned at = 0xe00+i*32;
        Enemy *enemy = &party.slots[i];
        enemy->present = true;
        ram[at] = 0x40;
        enemy->type = ram[at+28] = (trial+i)%REV1_ENEMIES;
        enemy->maxHp = 100+trial*30;
        enemy->hp = trial*29+i;
        enemy->ki = trial+i;
        enemy->power = 31415*trial+i;
        put24(at+3,enemy->hp);
        put24(at+5,enemy->ki);
        put24(at+7,enemy->power);
        put24(at+10,enemy->maxHp);
        enemy->card.attack = ram[at+20] = 1+(trial+i)%8;
        enemy->card.defense = ram[at+21] = 8-(trial+i)%8;
        enemy->card.suit = ram[at+22] = (trial+i)%8;
      }
      for(unsigned target = 0; target < 3; target++) {
        memset(ram+0x3000,0,0x800);
        /* Item targeting skips the hand. Ordinary attacks redraw the chosen card. */
        ram[0x73b] = target == 2 ? 0 : 0x80;
        unsigned slot = ram[0xc39] = 6*(trial%HAND_SIZE);
        BattleCard chosen = party.slots[0].card;
        ram[0x143+slot] = chosen.attack;
        ram[0x144+slot] = chosen.defense;
        ram[0x145+slot] = chosen.suit;
        run(target ? 0x01ae52 : 0x01af27);
        TextPage page = {0};
        if(target) CHECK(enemy_target_tiles(&page,&party,device));
        else CHECK(enemy_status_tiles(&page,&party,device,trial%2));
        if(target == 2) {
          uint16_t tiles[6][4];
          CHECK(battle_card_tiles(tiles,chosen));
          for(unsigned row = 0; row < 6; row++)
            memcpy(&page.tiles[23+row][10],tiles[row],sizeof tiles[row]);
        }
        for(unsigned y = 0; y < TEXT_ROWS; y++)
          for(unsigned x = 0; x < TEXT_COLUMNS; x++) {
            unsigned at = 0x3000+2*(y*TEXT_COLUMNS+x);
            CHECK(page.tiles[y][x] == ram[at]+256*ram[at+1]);
          }
      }
    }
}

static void test_scouter_screen(void) {
  for(unsigned layer = 0; layer < 2; layer++) {
    unsigned slot = layer ? SPRITE_SLOTS : 0;
    for(unsigned fighter = 0; fighter < SCOUTER_TARGETS; fighter++) {
      memset(ram,0,sizeof ram);
      memset(scanScroll,255,sizeof scanScroll);
      ram[0xe01+slot*32] = fighter;
      run_with_x(0x01e88f,slot*32);
      ScouterScroll offset = scouter_scroll[layer][fighter];
      CHECK((int8_t)scanScroll[0] == offset.x && (int8_t)scanScroll[2] == offset.y);
      CHECK(!scanScroll[1] && !scanScroll[3] && !scanScroll[4] && !scanScroll[5] &&
            !scanScroll[6] && !scanScroll[7]);
      CHECK(scanDma[0] == 0x43 && scanDma[1] == 0x11 && ram[0x62] == 8);
      unsigned at = scanDma[2]+256*scanDma[3];
      CHECK(scanDma[4] == 1 && rom[at]+rom[at+3] == (layer ? 152 : 168));
    }
  }
  static const uint32_t readings[] = {0,5,1500,21999,22000,299999,300000};
  static const EnemyPosition centers[] = {{128,152},{88,144},{168,144},{48,112},{200,112}};
  for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
    memset(ram,0,sizeof ram);
    ram[0x1ae] = 0x82;
    EnemyPosition pos = centers[i];
    ram[0xe0f+32*i] = pos.x;
    ram[0xe10+32*i] = pos.y;
    for(unsigned j = 0; j < sizeof readings/sizeof *readings; j++) {
      for(unsigned phase = 0; phase < 4; phase++) {
        ram[0x51] = phase*4;
        put24(0x740,readings[j]);
        run_with_x(0x01e70d,32*i);
        TextPage page = {0};
        scouter_reading(&page,pos,i >= SPRITE_SLOTS,readings[j],phase*4);
        for(unsigned y = 0; y < TEXT_ROWS; y++)
          for(unsigned x = 0; x < TEXT_COLUMNS; x++) {
            unsigned at = 0x3000+2*(y*TEXT_COLUMNS+x);
            CHECK(page.tiles[y][x] == ram[at]+256*ram[at+1]);
          }
      }
    }
  }
}

static void test_scouters(void) {
  const unsigned powers[] = {0,5,75,1023,1024,5120,9984,21999,22000,22001,65536,
                             131072,299999,300000,300001,524288,983040,5000000};
  for(unsigned card = CARD_SCOUTER_A; card <= CARD_SCOUTER_B; card++) {
    EnemyParty enemies = {.count=1,.slots={{.present=true}}};
    memset(ram,0,sizeof ram);
    ram[0xd7c] = card;
    run(0x01ab69);
    run(0x01e63b);
    CHECK(ram[0x1af] == card && ram[0x1ae] == 0x81);
    Scouter device = equip_scouter(card);
    ScouterScan scan;
    for(unsigned i = 0; i < 7; i++) {
      run(0x02d314);
      CHECK(begin_scan(&scan,&device,&enemies) == !!ram[0x1ae]);
    }
    for(unsigned i = 0; i < sizeof powers/sizeof *powers; i++) {
      memset(ram,0,sizeof ram);
      ram[0x1af] = card;
      enemies.slots[0].power = powers[i];
      put24(0xe07,powers[i]);
      device = equip_scouter(card);
      CHECK(begin_scan(&scan,&device,&enemies));
      ram[0x73c] = 3;
      for(unsigned frame = 0; frame < 48; frame++) {
        run(0x01dd54);
        tick_scan(&scan,&device,&enemies);
        CHECK((ram[0x73c] == 3) == !!scan.pause && !scan.power);
      }
      for(unsigned frame = 0; !scan.complete; frame++) {
        CHECK(frame < 2000);
        ram[0x4f] = frame;
        run(0x01e69f);
        tick_scan(&scan,&device,&enemies);
        CHECK(scan.power == ram[0x740]+256u*ram[0x741]+65536u*ram[0x742]);
        CHECK(scan.complete == (ram[0x73c] != 4));
        CHECK(scan.broken == (ram[0x73c] == 8));
      }
      CHECK(scan.broken == !device.remaining);
    }
  }
}

static void test_bubbles(void) {
  for(unsigned map = 0; map <= 24; map++) {
    memset(ram,0,sizeof ram);
    ram[0x1a0] = map;
    ram[0x170] = ram[0x183] = 1;
    ram[0x1b0] = 5; /* Maps 22 and 24 would normally force a story event. */
    ram[0x1be] = 0x83;
    run(0x01eb73);
    CHECK(ram[0x1be] == 0x80 && ram[0x73c] == 1);
    BubblesEffect effect = {2};
    use_bubbles(&effect);
    for(unsigned i = 0; i < 6; i++) {
      run(0x02d289);
      BubblesResult result = check_bubbles(&effect);
      CHECK(!ram[0x1d8] && !ram[0x1b1]);
      CHECK(result == (encounterBlocked ? SKIP_FIGHT : ORDINARY_FIGHT));
      CHECK(effect.rollsLeft == (ram[0x1be] ? 0x86-ram[0x1be] : 0));
    }
    CHECK(check_bubbles(&effect) == NORMAL_ROLL);
    run(0x02d289);
    CHECK(encounterBlocked == (map == 22 || map == 24));
    CHECK(ram[0x1d8] == (map == 22 ? 66 : map == 24 ? 61 : 0));
  }
}

static void test_frieza_encounters(void) {
  static const WorldPoint island[] = {
    {2047,2688},{2048,2688},{2303,2688},{2304,2688},
    {2176,2559},{2176,2560},{2176,2815},{2176,2816}
  };
  for(unsigned active = 0; active < 2; active++)
    for(unsigned i = 0; i < sizeof island / sizeof *island; i++) {
      memset(ram, 0, sizeof ram);
      WorldPoint p = island[i];
      ram[0x171] = 0xfe | active;
      ram[0x1a2] = p.x;
      ram[0x1a3] = p.x>>8;
      ram[0x1a4] = p.y;
      ram[0x1a5] = p.y>>8;
      ram[0x1d9] = ram[0x1661] = 3;
      bool reached = goku_reaches_frieza(p, ram+0x170);
      run(0x03f561);
      CHECK(ram[0x1d8] == (reached ? 64 : 0));
      CHECK(ram[0x1d9] == (reached ? 0 : 3) && ram[0x1661] == ram[0x1d9]);
    }

  for(unsigned map = 22; map <= 24; map++)
    for(unsigned battles = 0; battles <= 6; battles++)
      for(unsigned seen = 0; seen < 4; seen++)
        for(unsigned mask = 0; mask < 16; mask++) {
          uint8_t flags[32] = {mask&1, (mask>>1)&1, [19]=0xfe | ((mask>>2)&1)};
          FriezaPursuit pursuit = {battles, seen};
          memset(ram, 0, sizeof ram);
          memcpy(ram+0x170, flags, sizeof flags);
          ram[0x1a0] = map;
          ram[0x1b0] = battles;
          ram[0x1b1] = seen;
          ram[0x4f] = mask>>3;
          run(0x02d289);
          unsigned event = frieza_encounter(&pursuit, map, flags, mask>>3);
          CHECK(event == ram[0x1d8] && !memcmp(flags, ram+0x170, sizeof flags));
          CHECK(pursuit.battles == ram[0x1b0]+!event && pursuit.interceptions == ram[0x1b1]);
          if(event == 66) CHECK(ram[0xea3] == 83);
        }
}

static void test_frieza_arrival(void) {
  static const unsigned paths[] = {1,3,4,5,6,7,11};
  for(unsigned mask = 0; mask < 64; mask++) {
    memset(ram, 0, sizeof ram);
    FieldParty party = {0};
    uint8_t flags[32] = {0}, companions[5];
    flags[2] = ram[0x172] = 0xff;
    flags[19] = ram[0x183] = mask>>5;
    for(unsigned i = 0; i < 7; i++) {
      unsigned path = paths[i];
      Hero hero = {.active=true,.type=66+i,.path=path,.hp=50,.level=30,.power=2300};
      if(i && i <= 5 && (mask & (1u<<(i-1)))) hero.hp = 0;
      else party.previousOrder[party.previousCount++] = path;
      party.saved[path] = hero;
      put_member(0x2800+32*path, hero);
    }
    memcpy(ram+0x190, party.previousOrder, party.previousCount);
    ram[0x190+party.previousCount] = 255;
    run(0x03ee74);
    CHECK(enter_story_map(&party, battle_rules(&check.assets), 22, false) == ram[0x1bb]);
    for(unsigned i = 0; i < ALLY_SLOTS; i++) compare_member(0xb00+32*i, party.heroes[i]);
    unsigned count = prepare_frieza_arrival(&party, flags, companions);
    CHECK(!memcmp(flags, ram+0x170, sizeof flags));
    CHECK(!memcmp(companions, ram+0x29a0, count) && ram[0x29a0+count] == 255);
    CHECK(ram[0x1d8] == 53);
  }
}

static void test_capsule_arrival(void) {
  BattleRules rules = battle_rules(&check.assets);
  for(unsigned wins = 0; wins <= 10; wins++) {
    for(unsigned level = wins ? 14 : 1; level <= (wins ? 20u : 13u); level++) {
      memset(ram, 0, sizeof ram);
      FieldParty party = {0};
      uint8_t flags[32] = {0};
      CHECK(create_hero(&party.saved[0], rules.growth, rules.catalog, 0, level));
      party.saved[0].type = F_GOKU57;
      put_member(0x2800, party.saved[0]);
      ram[0x180] = flags[16] = wins;
      run(0x03ee2a);
      CHECK(board_capsule(&party, rules, flags));
      compare_member(0xb00, party.heroes[0]);
      CHECK(!memcmp(flags, ram+0x170, sizeof flags));
      CHECK(ram[0x1bb] == 1 && ram[0x1d8] == 80 && ram[0x1648] == 128);
    }
  }
}

static void test_namek_arrival(void) {
  for(unsigned mask = 0; mask < (1u << ALLY_SLOTS); mask++) {
    for(unsigned radar = 0; radar < 2; radar++) {
      memset(ram, 0, sizeof ram);
      FieldParty party = {0};
      uint8_t flags[32] = {0};
      SupportInventory cards = {.count=mask%(SUPPORT_CAPACITY+1)};
      if(radar && !cards.count) cards.count = 1;
      if(radar) cards.cards[cards.count-1].type = CARD_DRAGON_RADAR;
      ram[0x1b2] = cards.count;
      for(unsigned i = 0; i < cards.count; i++) ram[0x100+2*i] = cards.cards[i].type;
      unsigned count = 0;
      for(unsigned i = 0; i < ALLY_SLOTS; i++) {
        if(!(mask & (1u << i))) continue;
        unsigned path = (5*i+mask)%ALLY_SLOTS;
        Hero hero = {.active=true,.type=path+1,.path=path,.hp=50,.level=9,.power=2300};
        ram[0x190+count] = path;
        party.heroes[count++] = hero;
        put_member(0x2800+32*path, hero);
      }
      ram[0x190+count] = 255;
      run(0x03ec63);
      int size = enter_story_map(&party, battle_rules(&check.assets), 9, false);
      CHECK(size == ram[0x1bb] && size == party.previousCount);
      CHECK(!memcmp(party.previousOrder, ram+0x190, size) && ram[0x190+size] == 255);
      for(unsigned i = 0; i < ALLY_SLOTS; i++) compare_member(0xb00+32*i, party.heroes[i]);
      set_landing_flags(flags, party.heroes, &cards);
      CHECK(!memcmp(flags, ram+0x170, sizeof flags));
      CHECK(ram[0x1d8] == 18 && ram[0x1648] == 128 && ram[0xd59] == FACE_UP);
    }
  }
}

static void test_party_return(void) {
  unsigned before = check.returns;
  for(unsigned mask = 1; mask < (1u << ALLY_SLOTS); mask++) {
    memset(ram, 0, sizeof ram);
    seed(mask*107 % 65536, mask*53);
    ram[0x51] = mask;
    ram[0x1bb] = ALLY_SLOTS;
    for(unsigned i = 0; i < ALLY_SLOTS; i++) {
      uint8_t *p = ram + 0xb00 + 32*i;
      bool alive = mask & (1u << i);
      p[0] = alive ? 0xf8 : 0xb8;
      p[1] = i == 0 ? 0x3a : i == 8 ? 0x54 : i;
      if(i == 4 && (mask & 1)) p[1] = 0x4a;
      p[2] = 1 + (mask+i)%47;
      p[3] = alive ? i+1 : 0;
      p[5] = mask+i;
      p[7] = i+17;
      p[14] = 255;
      p[18] = p[19] = p[25] = 42;
      p[28] = i;
    }
    for(unsigned i = 0; i < HAND_SIZE; i++) {
      uint8_t *card = ram + 0x140 + 6*i;
      card[0] = i < mask%(HAND_SIZE+1) ? 32 : 160;
      card[3] = i+1;
      card[4] = 8-i;
      card[5] = i;
    }
    check.exitPhase = VICTORY;
    run(0x06e835);
    CHECK(check.returns == before + mask);
  }
}

int main(int argc, char **argv) {
  size_t size;
  CHECK(argc == 2);
  rom = dbz_read_rom(argv[1], &size);
  CHECK(rom && size == 0x100000 && load_battle_assets(&check.assets));
  test_power_cards();
  test_ape_layer();
  test_ape_exit();
  test_double_pass();
  test_story_actor_commands();
  test_form_changes();
  test_projectile_casts();
  test_barrage_scripts();
  test_technique_scripts();
  test_melee_openings();
  test_dash_scripts();
  test_ki_exercise();
  test_new_party();
  test_story_party();
  test_story_battle_state();
  test_story_roster_changes();
  test_story_forms();
  test_scripted_training();
  test_gravity_training();
  test_defense_reduction();
  test_launch_card();
  test_grandpa_card();
  test_disabled_turns();
  test_contact_rules();
  test_disable_moves();
  test_hp_transfer();
  test_enemy_boosts();
  test_auto_targets();
  test_front_weights();
  test_hero_targets();
  for(type = 0; type < REV1_GROUPS; type++) {
    for(unsigned parity = 0; parity < 2; parity++) {
      memset(ram, 0, sizeof ram);
      /* Exercise stale type IDs in unused slots. */
      for(unsigned i = 0; i < ENEMY_SLOTS; i++) {
        ram[0xe00 + 32*i] = 0x40;
        ram[0xe01 + 32*i] = (type + i) % REV1_ENEMIES;
      }
      ram[0xea3] = type;
      seed(0xfffe + parity, 0xabcd);
      run(0x01f692);
      run(0x01f719);
      run(0x01f802);
    }
  }
  CHECK(check.formations == 224 && check.stats == 224 && check.hands == 224);
  for(type = 0; type < REV1_ENEMIES; type++) {
    /* Some types are used only in special battles. */
    memset(ram, 0, sizeof ram);
    for(unsigned slot = 0; slot < ENEMY_SLOTS; slot++) {
      ram[0xe00 + 32*slot] = 0x40;
      ram[0xe01 + 32*slot] = type;
    }
    run(0x01f611);
    if(check.assets.types[type].shape.width) {
      memset(ram + 0x4000, 0x55, 0x1300);
      run(0x01f4b6);
    }
    memset(ram, 0, sizeof ram);
    ram[0xea0] = 1;
    ram[0xe00] = 0x40;
    ram[0xe01] = type;
    for(unsigned parity = 0; parity < 2; parity++) {
      seed(parity, 0);
      run(0x01f719);
    }
    /* The draw uses eight low bits of the first stream and five of the
     * second. Cover every combination including rejection draws. */
    for(unsigned a = 0; a < 256; a++) {
      for(unsigned b = 0; b < 32; b++) {
        seed(a, b);
        run(0x0594a1);
      }
    }
  }
  CHECK(check.stats == 434 && check.draws == 224 * ENEMY_SLOTS + 105 * 256 * 32);
  CHECK(check.backdrops == 92 && check.positions == 105 && check.compositions == 92 * SPRITE_SLOTS);
  /* Check mixed type IDs, vacant slots and the actual pairs of backdrops. */
  for(type = 0; type < REV1_GROUPS; type++) {
    const EnemyFormation *group = &check.assets.groups[type];
    if(group->type[3] == EMPTY_ENEMY && group->type[4] == EMPTY_ENEMY) continue;
    memset(ram, 0, sizeof ram);
    ram[0xea3] = type;
    run(0x01f692);
    run(0x01f611);
    run(0x01f4b6);
  }
  CHECK(check.backdrops == 92 + 46);
  test_attack_messages();
  test_boost();
  test_charge_prompt();
  test_charge_effect();
  test_tactics();
  test_move_overrides(80);
  test_move_overrides(0);
  test_move_overrides(3);
  test_auto_commands();
  test_family_search();
  test_round_orders();
  test_openings();
  test_escape_penalties();
  test_substitution();
  test_card_drops();
  test_experience();
  test_move_tables();
  test_player_cards();
  test_redeal();
  test_targets();
  test_group_targets();
  test_accuracy();
  test_impacts();
  test_damage_arithmetic();
  test_amount_text();
  test_gohan_reaction();
  test_vegeta_reaction();
  test_action_cost();
  test_repeat_moves();
  test_technique_bonus();
  test_damage();
  test_training_duels();
  test_frieza_interruption();
  test_goku_return_time();
  test_namek_return();
  test_ginyu_arrival();
  test_awakening_staging();
  test_awakening_poses();
  test_awakening_names();
  test_super_saiyan();
  test_fallen_heroes();
  test_ending_cast();
  test_battery();
  test_encounter_limits();
  test_stats();
  test_party_order();
  test_save_previews();
  test_battle_labels();
  test_enemy_status();
  test_scouter_screen();
  test_scouters();
  test_bubbles();
  test_frieza_encounters();
  test_frieza_arrival();
  test_second_form_return();
  test_ginyu_triggers();
  test_copy_man();
  test_rematch_exchange();
  test_body_change();
  test_capsule_arrival();
  test_namek_arrival();
  test_namek_triggers();
  test_cave_boulder();
  test_raditz();
  test_ki_drain();
  test_hits();
  test_scripted_battles();
  test_impact_commands();
  test_attack_effects();
  test_contacts();
  test_combinations();
  test_battle_sequences();
  test_battle_effects();
  test_actor_setup();
  test_fighter_flashes();
  test_animation_selection();
  test_gravity_strikes();
  test_ordinary_strikes();
  test_pair_move();
  test_turns();
  test_commands();
  test_techniques();
  test_enemy_commands();
  test_ki();
  test_exchange_cost();
  test_party_return();
  test_training_loss_exit();
  test_battle_loss();
  test_regroup_and_damage();
  test_story_handoffs();
  test_pose_alignment();
  test_retreat();
  test_interception();
  test_group_camera();
  test_basic_actions();
  test_power_attacks();
  free(rom);
}
