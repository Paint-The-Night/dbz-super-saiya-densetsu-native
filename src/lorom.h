#ifndef DBZ_LOROM_H
#define DBZ_LOROM_H
#include <stddef.h>
#include <stdint.h>

/* Single-bank views into a validated 1 MiB Rev 1 image. */
static inline const uint8_t *lorom_span(const uint8_t *rom, unsigned address, size_t length) {
  unsigned offset = address & 65535;
  if(address >= 0x200000 || offset < 32768 || length > 65536 - offset) return NULL;
  return rom + (address >> 16) * 32768 + (offset - 32768);
}

static inline unsigned lorom_pointer(const uint8_t *p) {
  return p[0] + 256u * p[1] + 65536u * p[2];
}
#endif
