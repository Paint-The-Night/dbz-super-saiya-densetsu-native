#ifndef CARTRIDGE_COMPRESS_H
#define CARTRIDGE_COMPRESS_H
#include <stddef.h>
#include <stdint.h>

#define PACKED_CAPACITY(n) (2 + (n) + ((n)+7)/8)

/* Encode a Rev 1 graphics block. Supply PACKED_CAPACITY(length) bytes.
 * Returns zero on invalid input or allocation failure. */
size_t pack_graphics(const uint8_t *data, size_t length, uint8_t *output);
#endif
