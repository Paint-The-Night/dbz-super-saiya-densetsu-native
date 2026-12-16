#include "battle_check.h"
#include "terrain_check.h"
#include "actor_check.h"
#include "interaction_check.h"
#include "engine/random.h"
#include "engine/graphics.h"
/* Game-specific reconstruction for Japanese Rev 1. The host verifies the full
 * ROM hash before enabling these fixed-address replacements.
 *
 * Each call performs one statically known instruction of a named game routine.
 * Bus transactions and interrupt sampling stay at their original boundaries;
 * the opcode bytes are fetched for bus timing, not decoded by an interpreter.
 * This intentionally conservative ABI lets interrupts resume in mid-routine.
 * Scheduling semantics follow the MIT LakeSnes reference (see its notice).
 */
#include "native.h"
#include "i18n.h"
#include "text_script.h"
#include "snes.h"
#include "cart.h"
#include <inttypes.h>
#include <stdlib.h>

static FILE *entry_trace_file;
static uint32_t entry_trace_pc;
static bool entry_trace_initialized;
static DbzExecution *active;
static bool native_disable_initialized;
static uint32_t native_disable_pc;
static bool native_disable_valid;
static bool native_disabled_at(uint32_t pc) {
  if(!native_disable_initialized) {
    native_disable_initialized = true;
    const char *spec = getenv("DBZ_DISABLE_NATIVE_AT");
    unsigned bank, address;
    if(spec && sscanf(spec, "%x:%x", &bank, &address) == 2 && bank < 0x80 && address >= 0x8000 && address <= 0xffff) {
      native_disable_pc = (bank << 16) | address; native_disable_valid = true;
    }
  }
  return native_disable_valid && pc == native_disable_pc;
}
static bool entry_state_dumped[2];
static void dump_entry_state(const Cpu *c, unsigned mode) {
  if(entry_state_dumped[mode]) return;
  int size = snes_saveState((Snes *)c->mem, NULL);
  if(size <= 0) return;
  uint8_t *data = malloc((size_t)size);
  if(!data || snes_saveState((Snes *)c->mem, data) != size) { free(data); return; }
  const char *name = mode ? "entry-snapshot-reference.state" : "entry-snapshot-native.state";
  FILE *f = fopen(name, "wb");
  if(f) { fwrite(data, 1, (size_t)size, f); fclose(f); entry_state_dumped[mode] = true; }
  free(data);
}
static void trace_entry(const Cpu *c) {
  if(!entry_trace_initialized) {
    entry_trace_initialized = true;
    const char *spec = getenv("DBZ_ENTRY_TRACE");
    if(spec) {
      unsigned bank, pc;
      if(sscanf(spec, "%x:%x", &bank, &pc) == 2 && bank < 0x80 && pc >= 0x8000 && pc <= 0xffff) {
        entry_trace_pc = (bank << 16) | pc;
        entry_trace_file = fopen("entry-snapshots.csv", "w");
        if(entry_trace_file) fputs("mode,cycles,bank,pc,a,x,y,sp,dp,k,db,c,z,v,n,i,d,xf,mf,e\n", entry_trace_file);
      }
    }
  }
  if(entry_trace_file && (((uint32_t)(c->k & 0x7f) << 16) | c->pc) == entry_trace_pc) {
    dump_entry_state(c, active->enabled ? 0u : 1u);
    fprintf(entry_trace_file, "%s,%" PRIu64 ",%02x,%04x,%04x,%04x,%04x,%04x,%04x,%02x,%02x,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",
            active->enabled ? "native" : "reference", ((Snes *)c->mem)->cycles, c->k & 0x7f, c->pc, c->a, c->x, c->y, c->sp, c->dp, c->k, c->db,
            c->c, c->z, c->v, c->n, c->i, c->d, c->xf, c->mf, c->e);
  }
  if(entry_trace_file) fflush(entry_trace_file);
}

void dbz_set_execution(DbzExecution *execution) { active = execution; }

static void sample_interrupt(Cpu *c) {
  c->intWanted = c->nmiWanted || (c->irqWanted && !c->i);
}
static uint8_t fetch(Cpu *c) {
  uint32_t address = ((uint32_t)c->k << 16) | c->pc++;
  return c->read(c->mem, address);
}
static void idle(Cpu *c) { c->idle(c->mem, false); }
static void implied(Cpu *c) {
  sample_interrupt(c);
  if(c->intWanted) c->read(c->mem, ((uint32_t)c->k << 16) | c->pc);
  else idle(c);
}
static void zn(Cpu *c, uint16_t value, bool byte) {
  c->z = (byte ? value & 255u : value) == 0;
  c->n = (value & (byte ? 0x80u : 0x8000u)) != 0;
}
static void set_a8(Cpu *c, uint8_t v) {
  c->a = (c->a & 0xff00u) | v;
  zn(c, v, true);
}
static void set_m(Cpu *c, bool m) {
  (void)fetch(c); // REP/SEP operand bus cycle
  sample_interrupt(c);
  c->mf = c->e || m;
  idle(c);
}
static uint16_t dp_address(Cpu *c, uint8_t offset) {
  (void)fetch(c);
  if(c->dp & 255u) idle(c);
  return (uint16_t)(c->dp + offset);
}
static uint16_t read16(Cpu *c, uint16_t addr) {
  uint16_t low = c->read(c->mem, addr);
  sample_interrupt(c);
  return low | ((uint16_t)c->read(c->mem, (uint16_t)(addr + 1)) << 8);
}
static void store_dp(Cpu *c, uint8_t offset, bool byte) {
  uint16_t address = dp_address(c, offset);
  if(byte) sample_interrupt(c);
  c->write(c->mem, address, (uint8_t)c->a);
  if(!byte) {
    sample_interrupt(c);
    c->write(c->mem, (uint16_t)(address + 1), (uint8_t)(c->a >> 8));
  }
}
static void store_register8(Cpu *c, uint16_t address) {
  (void)fetch(c); (void)fetch(c);
  sample_interrupt(c);
  c->write(c->mem, ((uint32_t)c->db << 16) | address, (uint8_t)c->a);
}
static uint8_t pull(Cpu *c) {
  c->sp++;
  if(c->e) c->sp = 0x100u | (c->sp & 255u);
  return c->read(c->mem, c->sp);
}
static void return_long(Cpu *c) {
  idle(c); idle(c);
  uint16_t low = pull(c);
  uint16_t high = pull(c);
  c->pc = (uint16_t)((high << 8) + low + 1u);
  sample_interrupt(c);
  c->k = pull(c);
}
static void return_short(Cpu *c) {
  idle(c); idle(c);
  uint16_t low = pull(c), high = pull(c);
  c->pc = (uint16_t)((high << 8) + low + 1u);
  sample_interrupt(c); idle(c);
}
static void load_dp8(Cpu *c, uint8_t offset) {
  uint16_t address = dp_address(c, offset);
  sample_interrupt(c); set_a8(c, c->read(c->mem, address));
}

/* Upload four cached scroll words, low byte then high byte to each PPU latch.
 * DP+$33/$35 are BG2 H/V; DP+$37/$39 are BG1 H/V. */
static bool scroll_step(Cpu *c, uint16_t pc) {
  unsigned off = pc - 0x82fb;
  if(!c->mf || (off != 40 && off % 5 != 0 && off % 5 != 2)) return false;
  static const uint16_t registers[] = {0x210f,0x210f,0x2110,0x2110,0x210d,0x210d,0x210e,0x210e};
  (void)fetch(c);
  if(off == 40) return_short(c);
  else if(off % 5 == 0) load_dp8(c, (uint8_t)(0x33 + off / 5));
  else store_register8(c, registers[off / 5]);
  return true;
}

/* Wait for auto-joypad completion, then update both ports:
 * pressed = held & ~previous; previous = held. */
static bool controller_step(Cpu *c, uint16_t pc) {
  if(c->e || c->xf) return false;
  bool byte = pc <= 0x82da || pc == 0x82fa;
  if(c->mf != byte) return false;
  switch(pc) {
    case 0x82d4: case 0x82d7: case 0x82d8: case 0x82da:
    case 0x82dc: case 0x82df: case 0x82e1: case 0x82e2:
    case 0x82e4: case 0x82e6: case 0x82e8: case 0x82ea:
    case 0x82ed: case 0x82ef: case 0x82f0: case 0x82f2:
    case 0x82f4: case 0x82f6: case 0x82f8: case 0x82fa: break;
    default: return false;
  }
  (void)fetch(c);
  switch(pc) {
    case 0x82d4:
      (void)fetch(c); (void)fetch(c); sample_interrupt(c);
      set_a8(c, c->read(c->mem, ((uint32_t)c->db << 16) | 0x4212)); break;
    case 0x82d7:
      implied(c); c->c = c->a & 1u; set_a8(c, (uint8_t)c->a >> 1); break;
    case 0x82d8:
      if(!c->c) sample_interrupt(c);
      (void)fetch(c);
      if(c->c) { sample_interrupt(c); idle(c); c->pc = 0x82d4; }
      break;
    case 0x82da: set_m(c, false); break;
    case 0x82f8: set_m(c, true); break;
    case 0x82dc: case 0x82ea: {
      (void)fetch(c); (void)fetch(c);
      uint32_t address = ((uint32_t)c->db << 16) | (pc == 0x82dc ? 0x4218 : 0x421a);
      uint16_t low = c->read(c->mem, address); sample_interrupt(c);
      c->a = low | ((uint16_t)c->read(c->mem, address + 1) << 8);
      zn(c, c->a, false); break;
    }
    case 0x82df: store_dp(c, 0x43, false); break;
    case 0x82ed: store_dp(c, 0x45, false); break;
    case 0x82e6: store_dp(c, 0x47, false); break;
    case 0x82f4: store_dp(c, 0x49, false); break;
    case 0x82e1: case 0x82ef: implied(c); c->x = c->a; zn(c, c->x, false); break;
    case 0x82e2: case 0x82f0: case 0x82e4: case 0x82f2: {
      bool exclusive = pc == 0x82e2 || pc == 0x82f0;
      uint8_t offset = pc >= 0x82f0 ? (exclusive ? 0x4d : 0x45) : (exclusive ? 0x4b : 0x43);
      uint16_t address = dp_address(c, offset), value = read16(c, address);
      c->a = exclusive ? c->a ^ value : c->a & value; zn(c, c->a, false); break;
    }
    case 0x82e8: case 0x82f6: {
      uint16_t address = dp_address(c, pc == 0x82e8 ? 0x4b : 0x4d);
      c->write(c->mem, address, (uint8_t)c->x); sample_interrupt(c);
      c->write(c->mem, (uint16_t)(address + 1), (uint8_t)(c->x >> 8)); break;
    }
    case 0x82fa: return_short(c); break;
  }
  return true;
}

static void rng_add(Cpu *c, uint16_t value, uint16_t result) {
  /* Carry and overflow must reflect the actual operands at this boundary. */
  uint32_t sum = (uint32_t)c->a + value + c->c;
  c->v = ((~(c->a ^ value) & (c->a ^ sum)) & 0x8000u) != 0;
  c->c = sum > 65535u;
  c->a = result;
  zn(c, c->a, false);
}

/* $00828F: clear forced blank. $008299: set forced blank.
 * Both preserve the brightness bits in the cached INIDISP byte at DP+$29. */
static bool display_step(Cpu *c, uint16_t pc) {
  if(!c->mf) return false;
  uint16_t offset = pc >= 0x8299 ? pc - 0x8299 : pc - 0x828f;
  if(offset != 0 && offset != 2 && offset != 4 && offset != 6 && offset != 9) return false;
  bool blank = pc >= 0x8299;
  (void)fetch(c);
  switch(offset) {
    case 0: {
      uint16_t address = dp_address(c, 0x29);
      sample_interrupt(c);
      set_a8(c, c->read(c->mem, address));
      break;
    }
    case 2:
      sample_interrupt(c); (void)fetch(c);
      set_a8(c, blank ? (uint8_t)(c->a | 0x80u) : (uint8_t)(c->a & 0x7fu));
      break;
    case 4: store_dp(c, 0x29, true); break;
    case 6: store_register8(c, 0x2100); break;
    case 9: return_long(c); break;
  }
  return true;
}

/* $0082A3/$0082B5: independent 16-bit LCG streams at DP+$2F/DP+$31.
 * Recovered transition: seed = (seed * 5 + 17) modulo 65536.
 * The original adds in two stages, so its carry/overflow flags must also be
 * retained. Decimal arithmetic and emulation-mode entries use the baseline. */
static bool rng_step(Cpu *c, uint16_t pc, DbzExecution *x) {
  if(c->e || c->d) return false;
  bool second = pc >= 0x82b5;
  uint16_t off = pc - (second ? 0x82b5 : 0x82a3);
  if(off != 0 && off != 2 && off != 4 && off != 5 && off != 6 &&
     off != 7 && off != 9 && off != 10 && off != 13 && off != 15 && off != 17) return false;
  if(off != 0 && off != 17 && c->mf) return false;
  if(off == 17 && !c->mf) return false;
  uint8_t seed_offset = second ? 0x31 : 0x2f;
  (void)fetch(c);
  switch(off) {
    case 0: set_m(c, false); x->rng_entries[second]++; break;
    case 2: {
      uint16_t addr = dp_address(c, seed_offset);
      c->a = read16(c, addr); zn(c, c->a, false); break;
    }
    case 4: case 5:
      implied(c); c->c = (c->a & 0x8000u) != 0;
      c->a = (uint16_t)(c->a << 1); zn(c, c->a, false); break;
    case 6: case 9: implied(c); c->c = false; break;
    case 7: {
      uint16_t addr = dp_address(c, seed_offset);
      uint16_t seed = read16(c, addr);
      /* If an interrupt changed the seed between reads, preserve the
       * partial calculation already in flight. */
      uint16_t product = !c->c && c->a == (uint16_t)(seed * 4u)
        ? random_product(seed) : (uint16_t)(c->a + seed + c->c);
      rng_add(c, seed, product);
      break;
    }
    case 10:
      // Immediate word addressing advances PC before the operand bus reads.
      { uint16_t low = c->pc++; uint16_t high = c->pc++;
        (void)c->read(c->mem, ((uint32_t)c->k << 16) | low);
        sample_interrupt(c);
        (void)c->read(c->mem, ((uint32_t)c->k << 16) | high);
        rng_add(c, RANDOM_INCREMENT, (uint16_t)(c->a + RANDOM_INCREMENT + c->c)); }
      break;
    case 13: store_dp(c, seed_offset, false); break;
    case 15: set_m(c, true); break;
    case 17: return_long(c); break;
  }
  return true;
}

#include "native_video.inc"
#include "interaction_timing.inc"

/* Timing boundary for the three draws and frame signal at $00:80CE.
 * Return to the scheduler after each instruction so NMI can change the
 * signal or the random state at any point in a wait. */
static bool frame_wait_step(Cpu *c) {
  if(c->e || !c->mf || c->d) return false;
  unsigned offset = c->pc - 0x80ce;
  if(offset < 12 && offset % 4 == 0) {
    RandomStream stream = wait_order[offset / 4];
    (void)fetch(c);
    jsl_to(c, stream == FIRST_STREAM ? 0x82a3 : 0x82b5);
  } else if(c->pc == 0x80da) {
    (void)fetch(c);
    load_dp8(c, 0x24);
  } else if(c->pc == 0x80dc) {
    (void)fetch(c);
    branch_to(c, !c->n, 0x80ce);
  } else return false;
  return true;
}

/* Timing adapters for the two object lists. Each axis uses the same
 * 13-byte sequence, with different coordinate bases and clipping exits. */
static bool camera_axis(Cpu *c, unsigned offset, uint16_t base, uint16_t clipped) {
  bool vertical = offset >= 13;
  switch(offset % 13) {
    case 0: fetch(c); load_a_abs_x16_native(c, base + (vertical ? 4 : 2)); break;
    case 3: fetch(c); implied(c); c->c = true; break;
    case 4: fetch(c); sbc_dp16(c, vertical ? 0x35 : 0x33); break;
    case 6: fetch(c); store_dp(c, vertical ? 10 : 12, false); break;
    case 8: fetch(c); cmp_constant16(c, WORLD_VIEW_LIMIT); break;
    case 11: fetch(c); branch_to(c, c->c, clipped); break;
    default: return false;
  }
  return true;
}

static bool walker_step(Cpu *c, uint16_t pc) {
  if(c->e || c->xf || c->d) return false;
  bool wide = (pc >= 0x94c0 && pc <= 0x94cb) || pc == 0x94da ||
              (pc >= 0x94e8 && pc <= 0x9513);
  if(wide == c->mf) return false;
  if(pc >= 0x94f9 && pc < 0x9513) return camera_axis(c, pc - 0x94f9, 0x1180, 0x952e);
  switch(pc) {
    case 0x94a7: fetch(c); index_constant(c, false, 0); break;
    case 0x94aa: case 0x94b9: fetch(c); load_a_abs_x8(c, 0x1180); break;
    case 0x94ad: fetch(c); branch_to(c, c->n, 0x94b2); break;
    case 0x94af: fetch(c); jmp_abs_native(c, 0x952e); break;
    case 0x94b2: fetch(c); byte_constant(c, 2); break;
    case 0x94b4: fetch(c); store_dp(c, 2, true); break;
    case 0x94b6: case 0x94cd: fetch(c); byte_constant(c, 0); break;
    case 0x94b8: case 0x94cf: fetch(c); xba_native(c); break;
    case 0x94bc: fetch(c); and_constant8(c, 63); break;
    case 0x94be: case 0x94d8: case 0x94e6: fetch(c); set_m(c, false); break;
    case 0x94c0: fetch(c); asl_a16(c); break;
    case 0x94c1: case 0x94f1: fetch(c); implied(c); c->c = false; break;
    case 0x94c2: fetch(c); adc16_constant(c, 0x806c); break;
    case 0x94c5: case 0x94c9: case 0x94f7: fetch(c); store_dp(c, 0, false); break;
    case 0x94c7: fetch(c); lda_indirect_long16(c, 0); break;
    case 0x94cb: case 0x94dc: case 0x9513: fetch(c); set_m(c, true); break;
    case 0x94d0: case 0x94de: case 0x9517: fetch(c); load_a_abs_x8(c, 0x1186); break;
    case 0x94d3: fetch(c); branch_to(c, !c->n, 0x94dc); break;
    case 0x94d5: case 0x951a: fetch(c); and_constant8(c, 127); break;
    case 0x94d7: case 0x94e1: fetch(c); asl_a8(c); break;
    case 0x94da: fetch(c); branch_to(c, true, 0x94f4); break;
    case 0x94e2: case 0x9526: fetch(c); store_dp(c, 0x10, true); break;
    case 0x94e4: fetch(c); stz_dp8(c, 0x11); break;
    case 0x94e8: fetch(c); load_a_abs16(c, 0x4f); break;
    case 0x94eb: case 0x94ec: case 0x94ed: fetch(c); lsr_a16(c); break;
    case 0x94ee: fetch(c); and_constant16(c, 2); break;
    case 0x94f2: fetch(c); adc_dp16(c, 0x10); break;
    case 0x94f4: fetch(c); tay16(c); break;
    case 0x94f5: fetch(c); lda_indirect_long_y16(c, 0); break;
    case 0x9515: fetch(c); stz_dp8(c, 3); break;
    case 0x951c: fetch(c); cmp_constant8(c, WALKER_MIRROR_FRAME); break;
    case 0x951e: fetch(c); branch_to(c, !c->c, 0x9524); break;
    case 0x9520: fetch(c); byte_constant(c, 0x40); break;
    case 0x9522: fetch(c); store_dp(c, 3, true); break;
    case 0x9524: fetch(c); byte_constant(c, 1); break;
    case 0x9528: fetch(c); stz_dp8(c, 0x12); break;
    case 0x952a: fetch(c); jsl_to(c, 0x85f5); break;
    default: return false;
  }
  return true;
}

/* The live host must expose the intermediate coordinates to NMI. Keep the
 * two axes in one adapter and compare the resulting sprites to draw_world. */
static bool world_step(Cpu *c, uint16_t pc) {
  if(c->e || c->xf || c->d) return false;
  /* The alternate path defers clipping to the sprite walker. Its pose
   * pointer lookup is identical to the one shared by normal world actors. */
  if(pc >= 0x919b && pc <= 0x91b3) pc += 0x91d4 - 0x919b;
  bool wide = (pc >= 0x91b4 && pc <= 0x91be) || (pc >= 0x9167 && pc <= 0x9181) || (pc >= 0x91e2 && pc <= 0x91ed);
  /* Both empty (byte) and clipped (word) slots reach the width reset. */
  if(pc != 0x9187 && wide == c->mf) return false;
  if(pc >= 0x9167 && pc < 0x9181) return camera_axis(c, pc - 0x9167, 0x1000, 0x9187);
  switch(pc) {
    case 0x9158: fetch(c); video_load(c, 0x01e7, false); break;
    case 0x915b: fetch(c); branch_to(c, c->n, 0x9193); break;
    case 0x915d: case 0x9193: fetch(c); index_constant(c, false, 0); break;
    case 0x9160: case 0x9196: case 0x91db: fetch(c); load_a_abs_x8(c, 0x1000); break;
    case 0x9163: fetch(c); branch_to(c, !c->n, 0x9187); break;
    case 0x9165: case 0x91e0: fetch(c); set_m(c, false); break;
    case 0x9181: case 0x9187: case 0x91ed: fetch(c); set_m(c, true); break;
    case 0x9183: fetch(c); jsl_to(c, 0x91d4); break;
    case 0x9189: case 0x91ca: fetch(c); jsl_to(c, 0x8b0e); break;
    case 0x918d: case 0x91ce: fetch(c); cpx16_constant(c, WORLD_SLOTS * 6); break;
    case 0x9190: fetch(c); branch_to(c, !c->c, 0x9160); break;
    case 0x9199: fetch(c); branch_to(c, !c->n, 0x91ca); break;
    case 0x91b4: fetch(c); load_a_abs_x16_native(c, 0x1002); break;
    case 0x91b7: fetch(c); store_dp(c, 0x0c, false); break;
    case 0x91b9: fetch(c); load_a_abs_x16_native(c, 0x1004); break;
    case 0x91bc: fetch(c); store_dp(c, 0x0a, false); break;
    case 0x91be: fetch(c); set_m(c, true); break;
    case 0x91c0: fetch(c); stz_dp8(c, 3); break;
    case 0x91c2: fetch(c); byte_constant(c, 1); break;
    case 0x91c4: fetch(c); store_dp(c, 9, true); break;
    case 0x91c6: fetch(c); jsl_to(c, 0x85b9); break;
    case 0x91d1: fetch(c); branch_to(c, !c->c, 0x9196); break;
    case 0x9192: case 0x91d3: case 0x91fb: fetch(c); return_long(c); break;
    case 0x91d4: fetch(c); byte_constant(c, 2); break;
    case 0x91d6: fetch(c); store_dp(c, 2, true); break;
    case 0x91d8: fetch(c); byte_constant(c, 0); break;
    case 0x91da: fetch(c); xba_native(c); break;
    case 0x91de: fetch(c); and_constant8(c, 31); break;
    case 0x91e2: fetch(c); asl_a16(c); break;
    case 0x91e3: fetch(c); implied(c); c->c = false; break;
    case 0x91e4: fetch(c); adc16_constant(c, 0x802e); break;
    case 0x91e7: case 0x91eb: fetch(c); store_dp(c, 0, false); break;
    case 0x91e9: fetch(c); lda_indirect_long16(c, 0); break;
    case 0x91ef: fetch(c); stz_dp8(c, 3); break;
    case 0x91f1: fetch(c); byte_constant(c, 1); break;
    case 0x91f3: fetch(c); store_dp(c, 0x10, true); break;
    case 0x91f5: fetch(c); stz_dp8(c, 0x12); break;
    case 0x91f7: fetch(c); jsl_to(c, 0x85f5); break;
    default: return false;
  }
  return true;
}

/* Reset prefix $008000-$00800D. The following JSL and remaining initialization
 * stay in the reference CPU until reconstructed and verified separately. */
static bool reset_step(Cpu *c, uint16_t pc) {
  if(pc > 0x800b || (pc > 0x8004 && !c->mf)) return false;
  if(pc == 0x8005 || pc == 0x8007 || pc == 0x800a) return false;
  (void)fetch(c);
  switch(pc) {
    case 0x8000: implied(c); c->i = true; break;
    case 0x8001: implied(c); c->d = false; break;
    case 0x8002: implied(c); c->c = false; break;
    case 0x8003: {
      implied(c); bool previous_c = c->c; c->c = c->e; c->e = previous_c;
      if(c->e) { c->mf = c->xf = true; c->sp = 0x100u | (c->sp & 255u); }
      if(c->xf) { c->x &= 255u; c->y &= 255u; }
      break;
    }
    case 0x8004: set_m(c, true); break;
    case 0x8006: case 0x8009:
      sample_interrupt(c); (void)fetch(c); set_a8(c, 0); break;
    case 0x8008:
      c->a = (uint16_t)((c->a << 8) | (c->a >> 8)); zn(c, c->a, true);
      idle(c); sample_interrupt(c); idle(c); break;
    case 0x800b: store_register8(c, 0x4200); break;
    default: return false;
  }
  return true;
}

bool dbz_native_step(Cpu *c, DbzExecution *x) {
  uint8_t bank = (uint8_t)(c->k & 0x7fu);
  if(c->resetWanted || c->waiting || c->stopped || c->intWanted ||
     (bank != 0 && bank != 1 && bank != 2 && bank != 3 && bank != 4 && bank != 5 && bank != 6 && bank != 0x1d))
    return false;
  bool done = false;
  if(bank == 1) {
    if(c->pc >= 0x8092 && c->pc <= 0x80a1) {
      done = actor_index_8092_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0x8241 && c->pc <= 0x824f) {
      done = actor_index_8241_step(c, c->pc); x->display_control_steps += done;
    } else if((c->pc >= 0xba10 && c->pc <= 0xba1c) || (c->pc >= 0xba1d && c->pc <= 0xba29)) {
      done = actor_flag_ba10_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xce57 && c->pc <= 0xce6c) {
      done = actor_status_ce57_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xce96 && c->pc <= 0xceab) {
      done = actor_status_ce96_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xceac && c->pc <= 0xceb8) {
      done = actor_status_ceac_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xccef && c->pc <= 0xcd01) {
      done = actor_status_ccef_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xbbf7 && c->pc <= 0xbc03) {
      done = actor_index_bbf7_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xc91f && c->pc <= 0xc959) {
      done = actor_graphics_c91f_step(c,c->pc); x->upload_steps += done;
    } else if(c->pc >= 0xb61e && c->pc <= 0xb65c) {
      done = wram_fill_b61e_step(c, c->pc); x->upload_steps += done;
    } else if(c->pc >= 0xb65d && c->pc <= 0xb674) {
      done = wram_tail_b65d_step(c, c->pc); x->upload_steps += done;
    } else if(c->pc >= 0xb675 && c->pc <= 0xb6ab) {
      done = vram_seed_b67a_step(c, c->pc); x->upload_steps += done;
    } else if(c->pc >= 0xb6ac && c->pc <= 0xb6be) {
      done = wram_fill_b6ac_step(c, c->pc); x->upload_steps += done;
    } else if(c->pc >= 0xb6bf && c->pc <= 0xb6ec) {
      done = vram_seed_b6bf_step(c, c->pc); x->upload_steps += done;
    } else if(c->pc >= 0xb6ed && c->pc <= 0xb6ff) {
      done = wram_fill_b6ed_step(c, c->pc); x->upload_steps += done;
    } else if(c->pc >= 0xb700 && c->pc <= 0xb72a) {
      done = vram_seed_b700_step(c, c->pc); x->upload_steps += done;
    } else if(c->pc >= 0xb55a && c->pc <= 0xb61d) {
      done = wram_pattern_b55a_step(c, c->pc); x->upload_steps += done;
    } else if(c->pc >= 0xb72b && c->pc <= 0xb7b9) {
      done = table_dispatch_b72b_step(c, c->pc); x->upload_steps += done;
    } else if(c->pc >= 0xf4b2 && c->pc <= 0xf53a) {
      done = actor_prep_f4b2_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xf53b && c->pc <= 0xf65f) {
      done = actor_prep_f53b_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xf660 && c->pc <= 0xf67a) {
      done = type_gate_f660_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xf67b && c->pc <= 0xf691) {
      done = decompress_setup_f67b_step(c, c->pc); x->upload_steps += done;
    } else if(c->pc >= 0xf692 && c->pc <= 0xf6db) {
      done = actor_fill_f692_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xf719 && c->pc <= 0xf7f1) {
      done = actor_scale_f719_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xf802 && c->pc <= 0xf83c) {
      done = actor_prep_f802_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xf983 && c->pc <= 0xf99f) {
      done = actor_ptr_f983_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xf9a0 && c->pc <= 0xf9ab) {
      done = actor_wrap_f9a0_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xfb2a && c->pc <= 0xfbb2) {
      done = actor_expand_fb2a_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc == 0xedf9) {
      done = actor_return_edf9_step(c, c->pc); x->display_control_steps += done;
    } else if((c->pc >= 0xdc60 && c->pc <= 0xdc63) || (c->pc >= 0xde10 && c->pc <= 0xde13) ||
              (c->pc >= 0xde46 && c->pc <= 0xde49) || (c->pc >= 0xde7c && c->pc <= 0xde7f) ||
              (c->pc >= 0xdecd && c->pc <= 0xded0) || (c->pc >= 0xdf03 && c->pc <= 0xdf06) ||
              (c->pc >= 0xdfcc && c->pc <= 0xdfcf) || (c->pc >= 0xe01b && c->pc <= 0xe01e) ||
              (c->pc >= 0xe066 && c->pc <= 0xe069) || (c->pc >= 0xe0b7 && c->pc <= 0xe0ba) ||
              (c->pc >= 0xe0f9 && c->pc <= 0xe0fc) || (c->pc >= 0xe124 && c->pc <= 0xe127) ||
              (c->pc >= 0xe14f && c->pc <= 0xe152) || (c->pc >= 0xe1d3 && c->pc <= 0xe1d6) ||
              (c->pc >= 0xe2a5 && c->pc <= 0xe2a8) || (c->pc >= 0xe615 && c->pc <= 0xe618) ||
              (c->pc >= 0xea64 && c->pc <= 0xea67) || (c->pc >= 0xeb48 && c->pc <= 0xeb4b) ||
              (c->pc >= 0xeb73 && c->pc <= 0xeb76) || (c->pc >= 0xebe4 && c->pc <= 0xebe7) ||
              (c->pc >= 0xec51 && c->pc <= 0xec54) || (c->pc >= 0xecaa && c->pc <= 0xecad) ||
              (c->pc >= 0xeced && c->pc <= 0xecf0) || (c->pc >= 0xed2e && c->pc <= 0xed31)) {
      done = actor_load_073c_prefix_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc == 0xec9d || c->pc == 0xeca0 || c->pc == 0xeca2 || c->pc == 0xeca5) {
      done = actor_status_ec9d_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0x8a0e && c->pc <= 0x8a21) {
      done = actor_index_8a0e_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xc8ab && c->pc <= 0xc8c7) {
      done = actor_table_c8ab_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xc8e5 && c->pc <= 0xc901) {
      done = actor_table_c8e5_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xc902 && c->pc <= 0xc91e) {
      done = actor_table_c902_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xc236 && c->pc <= 0xc256) {
      done = actor_copy_c236_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xd3c0 && c->pc <= 0xd3dc) {
      done = actor_pointer_d3c0_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xd1dc && c->pc <= 0xd201) {
      done = actor_marker_d1dc_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0x863a && c->pc <= 0x8650) {
      done = actor_pointer_863a_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc == 0xd433 || c->pc == 0xd436 || c->pc == 0xd438) {
      done = actor_load_072e_prefix_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xa3db && c->pc <= 0xa3e2) {
      done = actor_init_a3db_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xcf3a && c->pc <= 0xcfa0) {
      done = text_script_cf3a_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xcfb2 && c->pc <= 0xcfc3) {
      done = text_script_cfb2_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xd00b && c->pc <= 0xd012) {
      done = actor_timer_d00b_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xceba && c->pc <= 0xcec5) {
      done = actor_reset_ceba_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xa4eb && c->pc <= 0xa4f2) {
      done = actor_table_a4eb_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc == 0x8481) {
      done = actor_jump_8481_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0x8587 && c->pc <= 0x859b) {
      done = scene_gate_8587_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc == 0xcd1e) {
      done = actor_call_cd1e_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc == 0xec4c) {
      done = actor_call_ec4c_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc == 0xedf4) {
      done = actor_call_edf4_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc == 0xcd27 || c->pc == 0xcd4b || c->pc == 0xcd8a) {
      done = actor_call_cdb2_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xfa1a && c->pc <= 0xfa85) {
      done = actor_adjust_fa1a_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xfa86 && c->pc <= 0xfae8) {
      done = actor_copy_fa86_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xfae9 && c->pc <= 0xfb29) {
      done = actor_blit_fae9_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xfbbc && c->pc <= 0xfbff) {
      done = actor_optional_fbbc_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xfc00 && c->pc <= 0xfc22) {
      done = actor_scale_fc00_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xc535 && c->pc <= 0xc583) {
      done = flag_rewrite_c535_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xc885 && c->pc <= 0xc8aa) {
      done = palette_copy_c885_step(c, c->pc); x->palette_steps += done;
    } else if(c->pc >= 0xc8c8 && c->pc <= 0xc8e4) {
      done = palette_select_c8c8_step(c, c->pc); x->palette_steps += done;
    } else if(c->pc >= 0xc987 && c->pc <= 0xc9f8) {
      done = actor_sec_c987_step(c, c->pc); x->upload_steps += done;
    } else if(c->pc >= 0xc9f9 && c->pc <= 0xcaca) {
      done = actor_gfx_c9f9_step(c, c->pc); x->upload_steps += done;
    }
    return done;
  }
  if(bank == 3) {
    if(c->pc >= 0x9158 && c->pc <= 0x91fb) {
      done = world_step(c, c->pc); x->sprite_steps += done;
    } else if(c->pc >= 0x94a7 && c->pc < 0x952e) {
      done = walker_step(c, c->pc); x->sprite_steps += done;
    } else if(c->pc == 0x952e || c->pc == 0x9530 || c->pc == 0x9534 || c->pc == 0x9535 || c->pc == 0x9538 || c->pc == 0x953a || c->pc == 0x953d) {
      done = scene_actor_dispatch_952e_step(c, c->pc); x->display_control_steps += done;
    } else if((c->pc >= 0x9752 && c->pc <= 0x977b) || (c->pc >= 0x95d2 && c->pc <= 0x95fb)) {
      done = actor_bounds_step(c, c->pc, c->pc < 0x9752); x->display_control_steps += done;
    } else if((c->pc >= 0x954e && c->pc <= 0x9589) ||
              (c->pc >= 0x967e && c->pc <= 0x96b8) || (c->pc >= 0x972d && c->pc <= 0x973c)) {
      done = contact_scan_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0x958a && c->pc <= 0x9599) {
      done = scene_actor_958a_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xfb8d && c->pc <= 0xfbd9) {
      done = early_exit_fb8d_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xfbda && c->pc <= 0xfc32) {
      done = scene_entry_fbda_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xfc33 && c->pc <= 0xfc73) {
      done = scene_specialty_fc47_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xfc74 && c->pc <= 0xfc92) {
      done = scene_pred_fc74_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xe32e && c->pc <= 0xe33f) {
      done = swap_epilogue_e32e_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xe340 && c->pc <= 0xe36a) {
      done = early_gate_e340_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xe36b && c->pc <= 0xe418) {
      done = mvn_restore_e36b_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xa6cb && c->pc <= 0xa6e0) {
      done = scene_gate_a6cb_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0x9255 && c->pc <= 0x9266) {
      done = clear_1000_9255_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xef29 && c->pc <= 0xefd6) {
      done = scene_actor_ef29_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xefd7 && c->pc <= 0xf020) {
      done = clear_siblings_efd7_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xe419 && c->pc <= 0xe460) {
      done = actor_backup_e419_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xe461 && c->pc <= 0xe48f) {
      done = actor_restore_e461_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xe4d1 && c->pc <= 0xe513) {
      done = actor_type_list_e4d1_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xbb46 && c->pc <= 0xbb86) {
      done = wipe_actor_bb46_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xf021 && c->pc <= 0xf03f) {
      done = actor_scan_f021_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xf06f && c->pc <= 0xf08c) {
      done = actor_type_f06f_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xfd64 && c->pc <= 0xfe0d) {
      done = scene_gate_fd64_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xfe0e && c->pc <= 0xfe29) {
      done = scene_snap_fe0e_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc == 0xf246 || c->pc == 0xf39e || c->pc == 0xf39f || c->pc == 0xf3a0 || c->pc == 0xf4ad || c->pc == 0xf560 || c->pc == 0xf582 || c->pc == 0xf5a2) {
      done = scene_return_bank3_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xf375 && c->pc <= 0xf39d) {
      done = scene_gate_f375_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc == 0xe8aa || c->pc == 0xe8ad) {
      done = scene_actor_e8aa_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xe757 && c->pc <= 0xe768) {
      done = copy_span_e757_step(c, c->pc); x->display_control_steps += done;
    } else if((c->pc >= 0xe769 && c->pc <= 0xe77a) || (c->pc >= 0xe77b && c->pc <= 0xe78c)) {
      done = copy_span_e769_e77b_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xe655 && c->pc <= 0xe66a) {
      done = copy_span_e655_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xa3a8 && c->pc <= 0xa3b8) {
      done = actor_gate_a3a8_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xf7de && c->pc <= 0xf7e6) {
      done = actor_phase_f7de_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xf561 && c->pc <= 0xf581) {
      done = actor_gate_f561_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xf583 && c->pc <= 0xf5a1) {
      done = actor_gate_f583_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xf5a3 && c->pc <= 0xf5ca) {
      done = actor_gate_f5a3_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xf5cb && c->pc <= 0xf5f5) {
      done = actor_gate_f5cb_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xf5f6 && c->pc <= 0xf5fd) {
      done = actor_setup_f5f6_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0x953e && c->pc <= 0x954b) {
      done = actor_prefix_953e_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xb7cb && c->pc <= 0xb7d6) {
      done = actor_scratch_b7cb_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xb7f4 && c->pc <= 0xb7ff) {
      done = actor_scratch_b7f4_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xc232 && c->pc <= 0xc24a) {
      done = actor_seed_c232_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xe6f0 && c->pc <= 0xe70d) {
      done = actor_fill_e6f0_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xf2dd && c->pc <= 0xf2ff) {
      done = actor_bounds_f2dd_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0x9b7f && c->pc <= 0x9b9a) {
      done = actor_selector_9b7f_step(c, c->pc); x->display_control_steps += done;
    }
    return done;
  }

  if(bank == 5) {
    if(c->pc >= 0x9626 && c->pc <= 0x96d6) {
      done = oam_place_9626_step(c, c->pc); x->sprite_steps += done;
    } else if(c->pc >= 0x96d7 && c->pc <= 0x96e1) {
      done = index_add20_96d7_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0x96e2 && c->pc <= 0x96ec) {
      done = index_add20_96e2_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0x96ed && c->pc <= 0x9700) {
      done = gfx_vmain_96f3_step(c, c->pc); x->upload_steps += done;
    } else if(c->pc >= 0xbe54 && c->pc <= 0xbeca) {
      done = actor_pack_be54_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xc029 && c->pc <= 0xc07a) {
      done = actor_stream_c029_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xbecb && c->pc <= 0xc010) {
      done = actor_stream_becb_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xc07b && c->pc <= 0xc0ec) {
      done = actor_palette_c07b_step(c, c->pc); x->palette_steps += done;
    } else if(c->pc >= 0x9aff && c->pc <= 0x9b36) {
      done = actor_becb_caller_9aff_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0x9b37 && c->pc <= 0x9b88) {
      done = actor_prep_9b37_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0x9b91 && c->pc <= 0x9c0a) {
      done = actor_adjust_9b91_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xb572 && c->pc <= 0xb581) {
      done = type_lookup_b572_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xb582 && c->pc <= 0xb593) {
      done = type_lookup_b582_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xb594 && c->pc <= 0xb5c3) {
      done = type_remap_b594_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xc0ed && c->pc <= 0xc115) {
      done = palette_push_c0ed_step(c, c->pc); x->palette_steps += done;
    } else if(c->pc >= 0xc116 && c->pc <= 0xc1bb) {
      done = palette_slot_c116_step(c, c->pc); x->palette_steps += done;
    } else if(c->pc >= 0xc1c8 && c->pc <= 0xc1ed) {
      done = actor_flag_c1c8_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xc1ee && c->pc <= 0xc272) {
      done = actor_timer_c1ee_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xe24f && c->pc <= 0xe25f) {
      done = actor_hdl_e24f_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xe260 && c->pc <= 0xe2bb) {
      done = actor_hdl_e260_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xe2bd && c->pc <= 0xe2f3) {
      done = actor_hdl_e2bd_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xe2f8 && c->pc <= 0xe31e) {
      done = actor_hdl_e2f8_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xe31f && c->pc <= 0xe341) {
      done = actor_hdl_e31f_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xe342 && c->pc <= 0xe38d) {
      done = actor_hdl_e342_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xe38e && c->pc <= 0xe3cb) {
      done = oam_caller_e38e_step(c, c->pc); x->sprite_steps += done;
    } else if(c->pc >= 0xe3cc && c->pc <= 0xe3f1) {
      done = scale_helper_e3cc_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0x86de && c->pc <= 0x871c) {
      done = actor_flag_wrap_86f5_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0x8857 && c->pc <= 0x8886) {
      done = actor_c07b_caller_8857_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xb0b1 && c->pc <= 0xb0bd) {
      done = actor_dual_c07b_b0b1_step(c, c->pc); x->palette_steps += done;
    } else if(c->pc >= 0xb045 && c->pc <= 0xb0b0) {
      done = actor_seed_b045_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xb0be && c->pc <= 0xb0f8) {
      done = actor_seed_b0be_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xb0f9 && c->pc <= 0xb10f) {
      done = actor_seed_b0f9_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xb110 && c->pc <= 0xb11c) {
      done = actor_clear_b110_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0x9768 && c->pc <= 0x97c8) {
      done = actor_clear_9768_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0x97c9 && c->pc <= 0x9882) {
      done = actor_walk_97c9_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0x8116 && c->pc <= 0x81ea) {
      done = actor_c07b_caller_8116_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0x90cc && c->pc <= 0x9114) {
      done = actor_c07b_caller_90cc_step(c, c->pc); x->palette_steps += done;
    } else if(c->pc >= 0x9115 && c->pc <= 0x9200) {
      done = actor_cont_9115_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0x9488 && c->pc <= 0x9490) {
      done = early_exit_9488_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xca10 && c->pc <= 0xca88) {
      done = actor_ca10_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xca8d && c->pc <= 0xcaf7) {
      done = actor_jt_ca90_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xdec3 && c->pc <= 0xdf5f) {
      done = actor_script_dec3_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xb00a && c->pc <= 0xb044) {
      done = actor_seed_b00a_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0x9883 && c->pc <= 0x98c7) {
      done = scene_seed_9886_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xc41f && c->pc <= 0xc44f) {
      done = scene_index_c41f_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0x90a5 && c->pc <= 0x90b2) {
      done = carry_pred_90a5_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xda64 && c->pc <= 0xda7b) {
      done = face_merge_da64_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xc9fa && c->pc <= 0xca06) {
      done = clear_1502_c9fa_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xdfe3 && c->pc <= 0xdff2) {
      done = gate_dfe3_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xc98f && c->pc <= 0xc9f9) {
      done = actor_init_c98f_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xb6b2 && c->pc <= 0xb6cd) {
      done = slot_select_b6b2_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xdf60 && c->pc <= 0xdfc1) {
      done = actor_face_df60_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xe102 && c->pc <= 0xe116) {
      done = actor_dispatch_e102_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0x93a9 && c->pc <= 0x9487) {
      done = actor_seed_93a9_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xa435 && c->pc <= 0xa52d) {
      done = actor_probe_a435_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xa52e && c->pc <= 0xa580) {
      done = actor_probe_a52e_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0x95c9 && c->pc <= 0x95f5) {
      done = actor_face_95c9_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0x95f6 && c->pc <= 0x9625) {
      done = actor_face_95f6_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0x9491 && c->pc <= 0x94a0) {
      done = actor_remap_9491_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xa9f4 && c->pc <= 0xaa0a) {
      done = actor_bit_a9f4_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xb124 && c->pc <= 0xb130) {
      done = actor_seed_b124_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xbddc && c->pc <= 0xbe11) {
      done = actor_probe_bddc_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xd485 && c->pc <= 0xd520) {
      done = actor_op_d48f_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xd521 && c->pc <= 0xd571) {
      done = actor_op_d521_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xf3aa && c->pc <= 0xf40f) {
      done = actor_hdl_f3aa_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xf998 && c->pc <= 0xf9af) {
      done = clear_7f_f998_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xf91e && c->pc <= 0xf951) {
      done = queue_seed_f91e_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xf952 && c->pc <= 0xf997) {
      done = mirror_xor_f952_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xdd51 && c->pc <= 0xdd68) {
      done = actor_wrap_dd51_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xdd69 && c->pc <= 0xddd0) {
      done = actor_move_dd69_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xddd1 && c->pc <= 0xde25) {
      done = actor_helper_ddd1_step(c, c->pc); x->display_control_steps += done;
    } else if((c->pc >= 0xde26 && c->pc <= 0xde62) || (c->pc >= 0xdea1 && c->pc <= 0xdeb1)) {
      done = actor_helper_de26_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xdff3 && c->pc <= 0xe017) {
      done = actor_scale_dff3_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xe018 && c->pc <= 0xe088) {
      done = actor_helper_e018_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xf548 && c->pc <= 0xf54e) {
      done = actor_ora_f548_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xf54f && c->pc <= 0xf684) {
      done = actor_hdl_f54f_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xf685 && c->pc <= 0xf6a7) {
      done = queue_seed_f685_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xf6a8 && c->pc <= 0xf6b8) {
      done = actor_adj_f6a8_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xf6b9 && c->pc <= 0xf6ee) {
      done = actor_fill_f6b9_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xf6ef && c->pc <= 0xf76a) {
      done = actor_hdl_f708_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xf76b && c->pc <= 0xf82a) {
      done = actor_hdl_f76b_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xd572 && c->pc <= 0xd60e) {
      done = actor_op_d5b9_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xd60f && c->pc <= 0xd6d8) {
      done = actor_op_d60f_step(c, c->pc); x->display_control_steps += done;
    } else if((c->pc >= 0xd6d9 && c->pc <= 0xd6e9) || (c->pc >= 0xd6eb && c->pc <= 0xd7f3)) {
      done = actor_op_d743_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xd7f4 && c->pc <= 0xd81d) {
      done = actor_op_d7f4_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xd81e && c->pc <= 0xd848) {
      done = actor_op_d81e_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xd849 && c->pc <= 0xd857) {
      done = actor_op_d849_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xd858 && c->pc <= 0xd8d8) {
      done = actor_op_d873_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xf410 && c->pc <= 0xf47f) {
      done = actor_hdl_f410_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xa581 && c->pc <= 0xa5f6) {
      done = actor_probe_a581_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xa5f7 && c->pc <= 0xa8e8) {
      done = actor_probe_a5f7_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xa8e9 && c->pc <= 0xa90c) {
      done = actor_exit_a8e9_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xa90d && c->pc <= 0xa93c) {
      done = actor_mask_a90d_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xa93d && c->pc <= 0xa960) {
      done = actor_index_a93d_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xb11d && c->pc <= 0xb123) {
      done = actor_seed_b11d_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xd8db && c->pc <= 0xda40) {
      done = actor_op_d8db_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xda45 && c->pc <= 0xda63) {
      done = actor_op_da45_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xda7c && c->pc <= 0xda8c) {
      done = actor_op_da7c_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xda8d && c->pc <= 0xda9b) {
      done = actor_op_da8d_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xda9c && c->pc <= 0xdb2a) {
      done = actor_op_da9c_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xcc04 && c->pc <= 0xcd01) {
      done = actor_op_cc04_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xcd02 && c->pc <= 0xcde0) {
      done = actor_op_cd02_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xcde1 && c->pc <= 0xcf07) {
      done = actor_op_ce13_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xcf08 && c->pc <= 0xcf5f) {
      done = actor_op_cf08_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xcf60 && c->pc <= 0xcfb0) {
      done = actor_op_cf60_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xcfb1 && c->pc <= 0xcfb8) {
      done = actor_op_cfb1_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xcfb9 && c->pc <= 0xd037) {
      done = actor_op_cfb9_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xd038 && c->pc <= 0xd059) {
      done = actor_op_d038_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xd05a && c->pc <= 0xd06c) {
      done = actor_op_d05a_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xd06d && c->pc <= 0xd094) {
      done = actor_op_d06d_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xd095 && c->pc <= 0xd0b9) {
      done = actor_op_d095_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xd0ba && c->pc <= 0xd117) {
      done = actor_op_d0ba_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xd118 && c->pc <= 0xd13d) {
      done = actor_op_d118_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xd13e && c->pc <= 0xd1d5) {
      done = actor_op_d13e_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xd1d6 && c->pc <= 0xd1e0) {
      done = actor_op_d1d6_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xd1e1 && c->pc <= 0xd1f3) {
      done = actor_op_d1e1_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xd1f4 && c->pc <= 0xd25f) {
      done = actor_op_d1f4_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xd260 && c->pc <= 0xd273) {
      done = actor_op_d260_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xd274 && c->pc <= 0xd305) {
      done = actor_op_d274_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xd306 && c->pc <= 0xd32f) {
      done = actor_op_d306_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xd330 && c->pc <= 0xd3d5) {
      done = actor_op_d330_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xd3d6 && c->pc <= 0xd484) {
      done = actor_op_d3d6_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xdb2b && c->pc <= 0xdc3a) {
      done = actor_op_db2b_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xdc3b && c->pc <= 0xdd50) {
      done = actor_op_dc3b_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xe089 && c->pc <= 0xe0b0) {
      done = stream_ptr_e089_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xf480 && c->pc <= 0xf547) {
      done = actor_hdl_f480_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xf000 && c->pc <= 0xf069) {
      done = actor_setup_f000_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xf06a && c->pc <= 0xf0e9) {
      done = actor_setup_f06a_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xf0ea && c->pc <= 0xf118) {
      done = actor_setup_f0ea_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xf119 && c->pc <= 0xf13a) {
      done = actor_hdl_f119_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xf13b && c->pc <= 0xf164) {
      done = actor_hdl_f13b_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xf167 && c->pc <= 0xf352) {
      done = actor_hdl_f167_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xf353 && c->pc <= 0xf363) {
      done = actor_gate_f353_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xf364 && c->pc <= 0xf385) {
      done = actor_scale_f364_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xe446 && c->pc <= 0xe564) {
      done = actor_hdl_e446_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xe565 && c->pc <= 0xe5a9) {
      done = actor_hdl_e565_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xe5aa && c->pc <= 0xe61a) {
      done = actor_hdl_e5aa_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xe61b && c->pc <= 0xe6b0) {
      done = actor_hdl_e61b_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xe6b1 && c->pc <= 0xe6d5) {
      done = actor_hdl_e6b1_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xe6d6 && c->pc <= 0xe7fe) {
      done = actor_hdl_e6d6_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xe7ff && c->pc <= 0xe844) {
      done = actor_hdl_e7ff_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xe845 && c->pc <= 0xe87e) {
      done = actor_hdl_e845_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xe87f && c->pc <= 0xe8db) {
      done = actor_hdl_e87f_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xe8dc && c->pc <= 0xe920) {
      done = actor_hdl_e8dc_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xe921 && c->pc <= 0xe97a) {
      done = actor_hdl_e921_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xe97b && c->pc <= 0xe9a1) {
      done = actor_hdl_e97b_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xe9a2 && c->pc <= 0xe9d3) {
      done = actor_hdl_e9a2_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xe9d4 && c->pc <= 0xea51) {
      done = actor_hdl_e9d4_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xea52 && c->pc <= 0xea8b) {
      done = stream_prolog_ea52_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xea8c && c->pc <= 0xeacf) {
      done = stream_expand_eaa4_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xead0 && c->pc <= 0xeb30) {
      done = queue_stream_ead0_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xeb31 && c->pc <= 0xecd3) {
      done = actor_hdl_eb36_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xece4 && c->pc <= 0xed45) {
      done = actor_hdl_ece4_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xed46 && c->pc <= 0xed87) {
      done = actor_hdl_ed4a_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xed88 && c->pc <= 0xedb3) {
      done = actor_hdl_ed88_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xedb4 && c->pc <= 0xedfa) {
      done = actor_hdl_edb4_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xee01 && c->pc <= 0xee55) {
      done = actor_hdl_ee01_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xee5e && c->pc <= 0xeed3) {
      done = actor_hdl_ee5e_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xeed4 && c->pc <= 0xef1f) {
      done = actor_hdl_eed4_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xef26 && c->pc <= 0xefff) {
      done = actor_hdl_ef26_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xf386 && c->pc <= 0xf3a1) {
      done = actor_adj_f386_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xf82b && c->pc <= 0xf85d) {
      done = actor_setup_f82b_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xf85e && c->pc <= 0xf885) {
      done = actor_clear_f85e_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xf8a1 && c->pc <= 0xf8b1) {
      done = actor_type_f8a1_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xf8b2 && c->pc <= 0xf90f) {
      done = tile_expand_f8b2_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xf910 && c->pc <= 0xf91d) {
      done = queue_len_f910_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc == 0x9390) {
      done = actor_return_9390_step(c, c->pc); x->display_control_steps += done;
    }
    return done;
  }
  if(bank == 0x1d) {
    if(c->pc >= 0x8807 && c->pc <= 0x8842) {
      done = slot_seed_1d8807_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0x8843 && c->pc <= 0x8905) {
      done = timer_walk_1d8843_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0x8906 && c->pc <= 0x8967) {
      done = timer_leaf_1d8906_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0x8a77 && c->pc <= 0x8a84) {
      done = slot_select_1d8a77_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0x8a85 && c->pc <= 0x8aa1) {
      done = list_scan_1d8a85_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0x8aa2 && c->pc <= 0x8ab2) {
      done = list_append_1d8aa2_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0x8ab3 && c->pc <= 0x8abc) {
      done = list_clear_1d8ab3_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0x8abd && c->pc <= 0x8b45) {
      done = flight_input_1d8abd_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0x8b46 && c->pc <= 0x8b7b) {
      done = flight_cont_1d8b46_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0x8b7c && c->pc <= 0x8bdb) {
      done = flight_post_1d8b7c_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0x89d1 && c->pc <= 0x89f7) {
      done = timer_seed_1d89d1_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0x8583 && c->pc <= 0x85db) {
      done = face_queue_1d8583_step(c, c->pc); x->display_control_steps += done;
    }
    return done;
  }
  if(bank == 6) {
    if(c->pc >= 0xef11 && c->pc <= 0xef9a) {
      done = queue_fill_ef11_step(c, c->pc); x->upload_steps += done;
    } else if(c->pc >= 0xf082 && c->pc <= 0xf14c) {
      done = tile_fetch_f089_step(c, c->pc); x->upload_steps += done;
    } else if(c->pc >= 0xf14d && c->pc <= 0xf1eb) {
      done = scroll_clamp_f14d_step(c, c->pc); x->scroll_steps += done;
    } else if(c->pc >= 0xe837 && c->pc <= 0xe8ed) {
      done = scene_wipe_e837_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xe8ee && c->pc <= 0xe941) {
      done = actor_attr_e8ee_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xe942 && c->pc <= 0xe968) {
      done = wipe_gate_e942_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xead4 && c->pc <= 0xeb51) {
      done = palette_select_ead4_step(c, c->pc); x->palette_steps += done;
    } else if(c->pc >= 0xeb52 && c->pc <= 0xebc0) {
      done = gfx_select_eb52_step(c, c->pc); x->upload_steps += done;
    } else if(c->pc >= 0xebc1 && c->pc <= 0xec09) {
      done = scroll_blit_ebc1_step(c, c->pc); x->upload_steps += done;
    }
    return done;
  }
  if(bank == 4) {
    if(c->pc >= 0x8282 && c->pc <= 0x82eb) {
      done = stream_unpack_8282_step(c, c->pc); x->upload_steps += done;
    } else if(c->pc >= 0x83b2 && c->pc <= 0x8410) {
      done = bitplane_83b2_step(c, c->pc); x->upload_steps += done;
    } else if(c->pc >= 0x8411 && c->pc <= 0x8449) {
      done = wram_copy_8411_step(c, c->pc); x->upload_steps += done;
    } else if(c->pc >= 0x844a && c->pc <= 0x848f) {
      done = specialty_sync_844a_step(c, c->pc); x->display_control_steps += done;
    } else if((c->pc >= 0x8490 && c->pc <= 0x84b8) ||
              (c->pc >= 0x84b9 && c->pc <= 0x84e1)) {
      done = apu_boot_8490_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0x84e2 && c->pc <= 0x8513) {
      done = apu_handshake_84e2_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0x8514 && c->pc <= 0x85a0) {
      done = apu_command_8514_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0x85a1 && c->pc <= 0x85b5) {
      done = specialty_cmd_85a1_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0x85b6 && c->pc <= 0x85f0) {
      done = slot_alloc_85b6_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0x85f1 && c->pc <= 0x8673) {
      done = apu_transfer_85f1_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0x8674 && c->pc <= 0x869d) {
      done = frame_tail_8674_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0x871e && c->pc <= 0x8802) {
      done = frame_gfx_871e_step(c, c->pc); x->upload_steps += done;
    } else if(c->pc >= 0x889e && c->pc <= 0x88c5) {
      done = wram_fill_889e_step(c, c->pc); x->upload_steps += done;
    } else if(c->pc >= 0x8938 && c->pc <= 0x8973) {
      done = vram_seed_8938_step(c, c->pc); x->upload_steps += done;
    } else if(c->pc >= 0x8974 && c->pc <= 0x89e1) {
      done = vram_queue_8974_step(c, c->pc); x->upload_steps += done;
    } else if(c->pc >= 0x89e2 && c->pc <= 0x8a4e) {
      done = mode7_ppu_89e2_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0x8e3c && c->pc <= 0x8e49) {
      done = actor_counter_8e3c_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0x8e4a && c->pc <= 0x8e5e) {
      done = actor_counter_8e4a_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0x8e74 && c->pc <= 0x8e83) {
      done = actor_counter_8e74_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc == 0x8c4f) {
      done = audio_return_8c4f_step(c, c->pc); x->display_control_steps += done;
    }
    return done;
  }
  if(bank == 2) {
    if(c->pc >= 0xd37d && c->pc <= 0xd38a) {
      done = actor_gate_d37d_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc == 0xf463) {
      done = actor_return_2f463_step(c, c->pc); x->display_control_steps += done;
    } else if(c->pc >= 0xd812 && c->pc <= 0xd843) {
      done = scroll_snapshot_d812_step(c, c->pc); x->scroll_steps += done;
    }
    return done;
  }
  if(c->pc >= 0x8000 && c->pc <= 0x800d) {
    done = reset_step(c, c->pc); x->reset_steps += done;
  } else if(c->pc >= 0x80ce && c->pc <= 0x80dc) {
    done = frame_wait_step(c); x->wait_steps += done;
  } else if(c->pc >= 0x9acd && c->pc <= 0x9ae2) {
    done = scene_status_9acd_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc >= 0xab2c && c->pc <= 0xab5e) {
    done = ppu_start_ab2c_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc >= 0xab96 && c->pc <= 0xabb4) {
    done = actor_seed_ab96_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc >= 0xbc3e && c->pc <= 0xbc54) {
    done = actor_counter_bc3e_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc >= 0x828f && c->pc <= 0x82a2) {
    done = display_step(c, c->pc); x->display_steps += done;
  } else if(c->pc >= 0x82a3 && c->pc <= 0x82c6) {
    done = rng_step(c, c->pc, x); x->rng_steps += done;
  } else if(c->pc >= 0x82d4 && c->pc <= 0x82fa) {
    done = controller_step(c, c->pc); x->controller_steps += done;
  } else if(c->pc >= 0x82fb && c->pc <= 0x8323) {
    done = scroll_step(c, c->pc); x->scroll_steps += done;
  } else if(c->pc >= 0x8324 && c->pc <= 0x83cb) {
    done = frame_upload_step(c, c->pc); x->upload_steps += done;
  } else if(c->pc >= 0x86a0 && c->pc <= 0x86b5) {
    done = sprite_tail_step(c, c->pc); x->sprite_steps += done;
  } else if(c->pc >= 0x86b6 && c->pc <= 0x86c7) {
    done = palette_clear_step(c, c->pc); x->palette_steps += done;
  } else if((c->pc >= 0x8275 && c->pc <= 0x828e) || (c->pc >= 0x8460 && c->pc <= 0x8470)) {
    done = display_control_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc >= 0x83e4 && c->pc <= 0x8401) {
    done = display_transition_init_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc >= 0x8433 && c->pc <= 0x845f) {
    done = display_transition_finish_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc >= 0x83cc && c->pc <= 0x83d9) {
    done = display_transition_dispatch_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc >= 0x8471 && c->pc <= 0x849b) {
    done = mosaic_step(c, c->pc); x->display_control_steps += done;
  } else if((c->pc >= 0x849c && c->pc <= 0x8586) ||
            (c->pc >= 0x85b9 && c->pc <= 0x85e6)) {
    done = oam_writeback_849c_step(c, c->pc); x->sprite_steps += done;
  } else if(c->pc >= 0x85e9 && c->pc <= 0x869d) {
    done = oam_writeback_85e9_step(c, c->pc); x->sprite_steps += done;
  } else if(c->pc >= 0x8402 && c->pc <= 0x8432) {
    done = transition_timing_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc >= 0x86fc && c->pc <= 0x8710) {
    done = ppu_multiply_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc >= 0x8711 && c->pc <= 0x8723) {
    done = vram_queue_find_step(c, c->pc); x->upload_steps += done;
  } else if(c->pc >= 0x8724 && c->pc <= 0x8731) {
    done = vram_queue_mark_step(c, c->pc); x->upload_steps += done;
  } else if(c->pc >= 0x8887 && c->pc <= 0x88ad) {
    done = vram_dma_setup_step(c, c->pc); x->upload_steps += done;
  } else if(c->pc >= 0x86c8 && c->pc <= 0x86fb) {
    done = attr_nibble_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc >= 0x8732 && c->pc <= 0x877d) {
    done = vram_cpu_copy_step(c, c->pc); x->upload_steps += done;
  } else if(c->pc >= 0x877e && c->pc <= 0x87e8) {
    done = specialty_table_877e_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc >= 0x87e9 && c->pc <= 0x87f8) {
    done = specialty_wrap_87e9_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc >= 0x87f9 && c->pc <= 0x8885) {
    done = specialty_gfx_87f9_step(c, c->pc); x->upload_steps += done;
  } else if(c->pc >= 0x88ae && c->pc <= 0x88c4) {
    done = pointer_preset_88ae_step(c, c->pc); x->palette_steps += done;
  } else if(c->pc >= 0x88c5 && c->pc <= 0x88d7) {
    done = palette_copy_step(c, c->pc); x->palette_steps += done;
  } else if(c->pc >= 0x88d8 && c->pc <= 0x88e9) {
    done = pointer_preset_88d8_step(c, c->pc); x->palette_steps += done;
  } else if(c->pc >= 0x88ea && c->pc <= 0x8907) {
    done = pointer_resolve_step(c, c->pc); x->palette_steps += done;
  } else if(c->pc >= 0x8908 && c->pc <= 0x8920) {
    done = palette_rom_copy_step(c, c->pc); x->palette_steps += done;
  } else if(c->pc >= 0x8921 && c->pc <= 0x8953) {
    done = dual_palette_load_step(c, c->pc); x->palette_steps += done;
  } else if(c->pc >= 0x89b8 && c->pc <= 0x8a06) {
    done = actor_accum_89b8_step(c, c->pc); x->display_control_steps += done;
  } else if((c->pc >= 0x89ac && c->pc <= 0x89b7) ||
            (c->pc >= 0x8ad6 && c->pc <= 0x8ae4) ||
            (c->pc >= 0x8af1 && c->pc <= 0x8b26)) {
    done = small_helper_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc >= 0x8b28 && c->pc <= 0x8b51) {
    done = hdma_queue_wipe_step(c, c->pc); x->upload_steps += done;
  } else if(c->pc >= 0x8996 && c->pc <= 0x89ab) {
    done = wram_fill_ffff_step(c, c->pc); x->palette_steps += done;
  } else if(c->pc >= 0x9b36 && c->pc <= 0x9b78) {
    done = vram_queue_enqueue_desc_step(c, c->pc); x->upload_steps += done;
  } else if(c->pc >= 0x9b79 && c->pc <= 0x9bbe) {
    done = vram_queue_enqueue_dp_step(c, c->pc); x->upload_steps += done;
  } else if(c->pc >= 0x9bbf && c->pc <= 0x9c4a) {
    done = vram_queue_enqueue_tiled_step(c, c->pc); x->upload_steps += done;
  } else if(c->pc >= 0x8954 && c->pc <= 0x8995) {
    done = palette_index_load_step(c, c->pc); x->palette_steps += done;
  } else if(c->pc >= 0x8e26 && c->pc <= 0x8e75) {
    done = scene_pointer_build_step(c, c->pc); x->palette_steps += done;
  } else if((c->pc >= 0x8dfa && c->pc <= 0x8e25)) {
    done = scene_setup_8dfe_step(c, c->pc); x->palette_steps += done;
  } else if(c->pc >= 0x8d2b && c->pc <= 0x8d4d) {
    done = mul_table_8d2b_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc >= 0x91b6 && c->pc <= 0x91bc) {
    done = scene_thunk_91b6_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc >= 0x943f && c->pc <= 0x9443) {
    done = scene_thunk_943f_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc == 0x9535 || c->pc == 0x9538 || c->pc == 0x953a || c->pc == 0x953c || c->pc == 0x953e || c->pc == 0x9540 || c->pc == 0x9543 || c->pc == 0x9544 || c->pc == 0x9546 || c->pc == 0x954c || c->pc == 0x954e || c->pc == 0x9550 || c->pc == 0x9554 || c->pc == 0x9556 || c->pc == 0x9559 || c->pc == 0x955d || c->pc == 0x9560 || c->pc == 0x9563 || c->pc == 0x9566) {
    done = scene_read_9535_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc >= 0x952b && c->pc <= 0x9534) {
    done = scene_thunk_952b_9530_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc >= 0x9569 && c->pc <= 0x9578) {
    done = scene_status_9569_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc == 0x9579 || c->pc == 0x957c || c->pc == 0x957f || c->pc == 0x9581 || c->pc == 0x9583) {
    done = scene_entry_9579_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc >= 0x9599 && c->pc <= 0x95a8) {
    done = scene_cleanup_9599_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc == 0x9251 || c->pc == 0x9254 || c->pc == 0x9256 || c->pc == 0x9259 || c->pc == 0x925c || c->pc == 0x925e || c->pc == 0x9261 || c->pc == 0x9263 || (c->pc >= 0x9265 && c->pc <= 0x9299)) {
    done = scene_entry_9251_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc >= 0x929c && c->pc <= 0x92a1) {
    done = scene_callee_929c_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc >= 0x92a4 && c->pc <= 0x92bd) {
    done = scene_alt_92a4_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc == 0x92bf) {
    done = scene_read_92bf_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc >= 0x95a9 && c->pc <= 0x95b6) {
    done = scene_thunk_95a9_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc >= 0x9444 && c->pc <= 0x9458) {
    done = scene_thunk_9444_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc >= 0x9459 && c->pc <= 0x946e) {
    done = scene_thunk_9459_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc >= 0x97e9 && c->pc <= 0x97fc) {
    done = scene_seed_97e9_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc == 0x99c2) {
    done = scene_return_99c2_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc == 0x9735) {
    done = scene_return_9735_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc == 0x9ac8) {
    done = scene_call_9ac8_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc >= 0x987a && c->pc <= 0x9883) {
    done = scene_branch_987a_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc >= 0x991d && c->pc <= 0x9926) {
    done = scene_branch_991d_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc >= 0x99ad && c->pc <= 0x99c1) {
    done = scene_post_99ad_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc == 0x9af5) {
    done = scene_call_9af5_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc == 0x9afa) {
    done = scene_call_9afa_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc == 0xfcd8) {
    done = scene_call_fcd8_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc >= 0x99c3 && c->pc <= 0x99cb) {
    done = scene_trampoline_99c3_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc == 0xfce2 || c->pc == 0xfce6) {
    done = scene_wrap_fce2_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc == 0x9ae3 || c->pc == 0x9ae7) {
    done = scene_wrap_9ae3_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc == 0x9aff || c->pc == 0x9b03) {
    done = scene_wrap_9aff_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc >= 0x9aec && c->pc <= 0x9af4) {
    done = scene_wrap_9aec_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc >= 0x8d4e && c->pc <= 0x8dab) {
    done = specialty_select_8d4e_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc >= 0x8e76 && c->pc <= 0x8e93) {
    done = scene_path_8e76_step(c, c->pc); x->palette_steps += done;
  } else if(c->pc >= 0x8b7a && c->pc <= 0x8c83) {
    done = scene_mode0_8b7a_step(c, c->pc); x->palette_steps += done;
  } else if(c->pc >= 0x8c84 && c->pc <= 0x8d2a) {
    done = scene_cont_8c84_step(c, c->pc); x->palette_steps += done;
  } else if(c->pc >= 0x8dac && c->pc <= 0x8de3) {
    done = actor_slot_walk_8dac_step(c, c->pc); x->palette_steps += done;
  } else if(c->pc >= 0x8f46 && c->pc <= 0x8fb1) {
    done = scene_body_8f46_step(c, c->pc); x->palette_steps += done;
  } else if(c->pc >= 0x8fb2 && c->pc <= 0x9082) {
    done = scene_cont_8fb2_step(c, c->pc); x->palette_steps += done;
  } else if(c->pc >= 0x9083 && c->pc <= 0x90c0) {
    done = scene_cont_9083_step(c, c->pc); x->palette_steps += done;
  } else if(c->pc >= 0x98d5 && c->pc <= 0x990e) {
    done = actor_slot_dispatch_98d5_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc >= 0x8e96 && c->pc <= 0x8f45) {
    done = scene_mode2_8e96_step(c, c->pc); x->palette_steps += done;
  } else if(c->pc >= 0xa956 && c->pc <= 0xa960) {
    done = hblank_wait_a95b_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc >= 0xa961 && c->pc <= 0xa99a) {
    done = mode7_matrix_a961_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc >= 0xa99b && c->pc <= 0xaad8) {
    done = mode7_epilogue_a99b_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc >= 0xae29 && c->pc <= 0xae37) {
    done = mode7_prepare_ae29_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc >= 0xae38 && c->pc <= 0xae69) {
    done = mode7_dma_ae38_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc >= 0xab00 && c->pc <= 0xab2b) {
    done = scroll_latch_ab00_step(c, c->pc); x->scroll_steps += done;
  } else if(c->pc >= 0xb960 && c->pc <= 0xb9a4) {
    done = mode7_hdma_b960_step(c, c->pc); x->display_control_steps += done;
  } else if(c->pc >= 0x90c1 && c->pc <= 0x90e5) {
    done = scene_gfx_90c1_step(c, c->pc); x->upload_steps += done;
  } else if(c->pc >= 0x90e6 && c->pc <= 0x9101) {
    done = dma_vram_from_7e9000_step(c, c->pc); x->upload_steps += done;
  } else if(c->pc >= 0x946f && c->pc <= 0x9484) {
    done = palette_dd44_step(c, c->pc); x->palette_steps += done;
  } else if(c->pc >= 0x9485 && c->pc <= 0x94e6) {
    done = ppu_preset_9485_step(c, c->pc); x->palette_steps += done;
  } else if(c->pc >= 0x94e7 && c->pc <= 0x9518) {
    done = actor_clear_94e7_step(c, c->pc); x->palette_steps += done;
  } else if(c->pc >= 0xc559 && c->pc <= 0xc5ec) {
    done = decompress_c559_step(c, c->pc); x->upload_steps += done;
  } else if(c->pc >= 0xc5ed && c->pc <= 0xc68b) {
    done = decompress_c5ed_step(c, c->pc); x->upload_steps += done;
  } else if(c->pc >= 0xc68c && c->pc <= 0xc781) {
    done = tile_rearrange_step(c, c->pc); x->upload_steps += done;
  }
  return done;
}

void cpu_runOpcode(Cpu *cpu) {
  if(!active || cpu != active->cpu) { lakesnes_cpu_runOpcode(cpu); return; }
  Snes *snes = cpu->mem;
  uint64_t before = snes->cycles;
  uint32_t pc = ((uint32_t)cpu->k << 16) | cpu->pc;
  ActorCheck *check = active->actor_check;
  if((check || active->terrain_check || active->battle_check) && active->enabled && !cpu->resetWanted && !cpu->intWanted &&
     !cpu->waiting && !cpu->stopped) {
    unsigned site = pc & 0x7fffff;
    bool mapped = !cpu->dp && ((cpu->db & 0x7f) < 0x40 || cpu->db == 0x7e);
    if(active->battle_check && ((site >= 0x01f611 && site <= 0x01f90e) ||
       site == 0x02d914 ||
       site == 0x03b203 || site == 0x03b25f || site == 0x03eab2 ||
       site == 0x0198b3 || site == 0x0198bb ||
       site == 0x01d4d5 || site == 0x01d4fe || site == 0x01ad04 || site == 0x01ad2b ||
       site == 0x01f4b6 || site == 0x01f4e8 || site == 0x01f525 ||
       site == 0x059caf || site == 0x059d4a ||
       site == 0x0389f2 || site == 0x038a02 || site == 0x038a07 ||
       site == 0x0580c1 || site == 0x0580c9 ||
       site == 0x038f5f || site == 0x038fa0 ||
       site == 0x05b20e || site == 0x05b2b8 ||
       site == 0x05a291 || site == 0x05a581 || site == 0x0585c9 ||
       site == 0x05a8e9 || site == 0x05a907 ||
       site == 0x06e85c || site == 0x06e8ed ||
       site == 0x01c257 || site == 0x01c28d ||
       site == 0x05b5e3 || site == 0x05b5f6 || site == 0x05b62b || site == 0x05b654 ||
       site == 0x05ba8b || site == 0x05bab1 || site == 0x05bb51 ||
       site == 0x05bbf1 || site == 0x05bc5a ||
       site == 0x05b7fc || site == 0x05b801 || site == 0x05b9bd ||
       site == 0x05a46b || site == 0x05a483 || site == 0x05a4a7 || site == 0x05a4ac ||
       site == 0x059701 || site == 0x059767 || site == 0x1d8c33 || site == 0x1d8c66 ||
       site == 0x058fae || site == 0x058fe1 || site == 0x0594a1 || site == 0x059569))
      observe_battle(active->battle_check, site, snes->ram, mapped, cpu->a, cpu->y);
    if(active->terrain_check && ((site >= 0x0180a2 && site <= 0x01901f) ||
       (site >= 0x02d1f6 && site <= 0x02d424) || site == 0x008ff1 || site == 0x008fff))
      observe_flight(&active->terrain_check->flight, site, snes->cart->rom, snes->ram, mapped);
    if(active->terrain_check && site >= 0x0182e3 && site <= 0x0186d7)
      observe_motion(active->terrain_check, cpu->pc, snes->cart->rom, snes->ram, mapped, cpu->c);
    if(active->terrain_check && site >= 0x06ec12 && site <= 0x06f1eb)
      observe_terrain(active->terrain_check, cpu->pc, snes->cart->rom, snes->ram, mapped);
    if(check) switch(site) {
      case 0x00976e:
        if(active->terrain_check && mapped) {
          FieldObjects objects = read_field_objects(&check->interaction, snes->ram);
          predict_field(active->terrain_check, snes->cart->rom, snes->ram, &objects);
        }
        break;
      case 0x00978c:
        if(active->terrain_check) check_field(active->terrain_check, snes->ram);
        break;
      case 0x0098d5:
        if(mapped) predict_actors(check, snes->ram);
        else check->skipped++;
        break;
      case 0x039158:
        if(mapped) predict_world(check, snes->ram);
        else check->world_skipped++;
        break;
      case 0x0394a7:
        if(mapped) predict_walkers(check, snes->ram);
        else check->walker_skipped++;
        break;
      case 0x00990e: if(check->pass == SLOT_PASS) check_actors(check, snes->ram); break;
      case 0x039192: case 0x0391d3:
        if(check->pass == WORLD_PASS) check_actors(check, snes->ram);
        break;
      case 0x03953d: if(check->pass == WALKER_PASS) check_actors(check, snes->ram); break;
      case 0x03953e:
        if(mapped) predict_walker_contact(&check->interaction, snes->ram);
        else check->interaction.walkerSkipped++;
        break;
      case 0x039579: case 0x039589:
        if(check->interaction.walker) check_contact(&check->interaction, snes->ram, cpu->c);
        break;
      case 0x03967e:
        if(mapped) predict_contact(&check->interaction, snes->ram);
        else check->interaction.skipped++;
        break;
      case 0x039689: case 0x039709: case 0x03972c: case 0x03973c: case 0x039751:
        if(!check->interaction.walker) check_contact(&check->interaction, snes->ram, cpu->c);
        break;
    }
  }
  trace_entry(cpu);
  active->recent_pc[active->recent_index++ & 31u] = pc;
  if(!cpu->resetWanted && !cpu->intWanted && !cpu->waiting && !cpu->stopped &&
      (pc & 0xffffu) >= 0x8000 && (pc >> 16 & 0x7fu) < 0x20)
    active->visited[((pc >> 16 & 0x1fu) * 32768u) + (pc & 0x7fffu)]++;
  if(active->enabled && !native_disabled_at(pc) && dbz_native_step(cpu, active)) {
    active->native_steps++; active->cycles_native += snes->cycles - before;
  } else {
    lakesnes_cpu_runOpcode(cpu);
    active->interpreted_steps++; active->cycles_interpreted += snes->cycles - before;
  }
}

void dbz_write_execution(FILE *f, const DbzExecution *x) {
  unsigned unique = 0;
  for(unsigned i = 0; i < 0x100000; i++) unique += x->visited[i] != 0;
  fprintf(f, "\"wait_steps\":%" PRIu64 ",", x->wait_steps);
  fprintf(f, "\"native_steps\":%" PRIu64 ",\"interpreted_steps\":%" PRIu64
    ",\"native_master_cycles\":%" PRIu64 ",\"interpreted_master_cycles\":%" PRIu64
    ",\"reset_steps\":%" PRIu64 ",\"display_steps\":%" PRIu64 ",\"rng_steps\":%" PRIu64
    ",\"rng_entries\":[%" PRIu64 ",%" PRIu64 "],\"unique_executed_rom_offsets\":%u",
    x->native_steps, x->interpreted_steps, x->cycles_native, x->cycles_interpreted,
    x->reset_steps, x->display_steps, x->rng_steps, x->rng_entries[0], x->rng_entries[1], unique);
  fprintf(f, ",\"controller_steps\":%" PRIu64 ",\"scroll_steps\":%" PRIu64,
    x->controller_steps, x->scroll_steps);
  fprintf(f, ",\"upload_steps\":%" PRIu64, x->upload_steps);
  fprintf(f, ",\"sprite_steps\":%" PRIu64 ",\"palette_steps\":%" PRIu64, x->sprite_steps, x->palette_steps);
  fprintf(f, ",\"display_control_steps\":%" PRIu64, x->display_control_steps);
}
