#ifndef LAYOUT_ADDRESS_H
#define LAYOUT_ADDRESS_H
#include "engine/landscape.h"

/* Bank 6 stores the shared one-page layout for map 1 after map 4. */
static inline unsigned layout_address(unsigned map) {
  if(map >= LAYOUT_IDS) return 0;
  unsigned address = 0xf35e;
  for(unsigned i = 0; i < LAYOUT_IDS; i++) {
    unsigned id = i == 4 ? 1 : i >= 1 && i < 4 ? i+1 : i;
    if(layout_sources[id] != id) continue;
    if(id == layout_sources[map]) return address;
    address += 2 + layouts[id].width*layouts[id].height;
  }
  return 0;
}
#endif
