#include "compress.h"
#include "engine/graphics.h"
#include <stdio.h>
#include <string.h>

static uint8_t data[UINT16_MAX], packed[PACKED_CAPACITY(UINT16_MAX)], restored[UINT16_MAX];

static bool round_trip(size_t length) {
  size_t size = pack_graphics(data, length, packed);
  return size && size <= PACKED_CAPACITY(length) &&
         unpack_graphics(packed, size, restored, length) == length &&
         !memcmp(data, restored, length);
}

int main(void) {
  if(pack_graphics(data, 0, packed) || pack_graphics(data, 65536, packed)) return 1;
  /* When the 4 KiB buffer wraps, the first byte breaks the tie for
   * the final nine zeroes. Rev 1 chooses distance 9 instead of 1. */
  data[0] = 1;
  if(pack_graphics(data,4096,packed) != 488 || packed[486] != 0x96 || packed[487]) {
    fprintf(stderr, "Final graphics match lost the wrapped lookahead\n");
    return 1;
  }
  const size_t lengths[] = {1, 2, 3, 8, 17, 18, 19, 4077, 4078, 4079, 4096, 14048, UINT16_MAX};
  for(unsigned mode = 0; mode < 4; mode++) {
    uint32_t state = 1;
    for(size_t i = 0; i < sizeof data; i++) {
      state = state*1664525u + 1013904223u;
      switch(mode) {
        case 0: data[i] = 0; break;
        case 1: data[i] = i%17; break;
        case 2: data[i] = state>>30; break;
        case 3: data[i] = state>>24; break;
      }
    }
    for(unsigned i = 0; i < sizeof lengths / sizeof lengths[0]; i++) {
      if(!round_trip(lengths[i])) {
        fprintf(stderr, "Graphics round trip failed for pattern %u, length %zu\n", mode, lengths[i]);
        return 1;
      }
    }
  }
  return 0;
}
