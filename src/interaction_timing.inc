/* Interruptible host adapter for the two spatial queries. Portable object
 * selection and results are in engine/interaction.c. */
static bool contact_axis(Cpu *c, unsigned offset, bool walker) {
  bool y = offset >= 13;
  unsigned axis = y ? 2 : 0;
  switch(offset % 13) {
    case 0: fetch(c); load_a_abs_x16_native(c, (walker ? 0x1182 : 0x1002) + axis); break;
    case 3: fetch(c); implied(c); c->c = true; break;
    case 4: fetch(c); sbc_dp16(c, axis); break;
    case 6: fetch(c); implied(c); c->c = false; break;
    case 7: fetch(c); adc_dp16(c, 4 + axis); break;
    case 9: fetch(c); cmp_dp16(c, 0x14 + axis); break;
    case 11:
      fetch(c);
      if(walker) branch_to(c, c->c, 0x957a);
      else if(y) branch_to(c, !c->c, 0x96b8);
      else branch_to(c, c->c, 0x96b5);
      break;
    default: return false;
  }
  return true;
}

static bool contact_scan_step(Cpu *c, uint16_t pc) {
  if(c->e || c->xf || c->d) return false;
  if(pc >= 0x9556 && pc < 0x9570) return !c->mf && contact_axis(c, pc-0x9556, true);
  if(pc >= 0x969b && pc < 0x96b5) return !c->mf && contact_axis(c, pc-0x969b, false);
  bool wide = pc == 0x9570 || pc == 0x96b5 || pc == 0x96b8;
  if(pc != 0x957a && pc != 0x9730 && wide == c->mf) return false;
  switch(pc) {
    case 0x954e: fetch(c); branch_to(c, !c->n, 0x957a); break;
    case 0x9550: fetch(c); jsl_to(c, 0x95d2); break;
    case 0x9554: case 0x9699: fetch(c); set_m(c, false); break;
    case 0x9570: case 0x957a: case 0x96b8: case 0x9730: fetch(c); set_m(c, true); break;
    case 0x9572: fetch(c); phx16(c); break;
    case 0x9573: fetch(c); jsl_to(c, 0xf0a7); break;
    case 0x9577: fetch(c); plx16(c); break;
    case 0x9578: fetch(c); implied(c); c->c = false; break;
    case 0x9579: case 0x9589: case 0x9689: case 0x973c: fetch(c); return_long(c); break;
    case 0x957c: case 0x9732: fetch(c); jsl_to(c, 0x8b0e); break;
    case 0x9580: fetch(c); implied(c); c->x++; zn(c, c->x, false); break;
    case 0x9581: fetch(c); cpx16_constant(c, WALKER_SLOTS * 7); break;
    case 0x9584: fetch(c); branch_to(c, c->c, 0x9588); break;
    case 0x9586: fetch(c); branch_to(c, true, 0x954b); break;
    case 0x9588: case 0x9688: case 0x973b: fetch(c); implied(c); c->c = true; break;
    case 0x967e: fetch(c); jsl_to(c, 0x958a); break;
    case 0x9682: fetch(c); video_load(c, 0x01bc, false); break;
    case 0x9685: fetch(c); lsr_a8(c); break;
    case 0x9686: fetch(c); branch_to(c, !c->c, 0x968a); break;
    case 0x968a: fetch(c); index_constant(c, false, 0); break;
    case 0x968d: fetch(c); load_a_abs_x8(c, 0x1000); break;
    case 0x9690: fetch(c); branch_to(c, c->n, 0x9695); break;
    case 0x9692: case 0x96b5: fetch(c); jmp_abs_native(c, 0x9730); break;
    case 0x9695: fetch(c); jsl_to(c, 0x9752); break;
    case 0x972d: fetch(c); jmp_abs_native(c, 0x968d); break;
    case 0x9736: fetch(c); cpx16_constant(c, WORLD_SLOTS * 6); break;
    case 0x9739: fetch(c); branch_to(c, !c->c, 0x972d); break;
    default: return false;
  }
  return true;
}
