#include "engine/battle.h"
#include "rom.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* File offsets in a headerless LoROM. The linker concatenates these
 * ranges without padding. The rank table follows the hand routine. */
enum { STARTUP_END = 0x049c, HEADER = 0x7fc0, CHECKSUM = HEADER+28,
       HAND = 0xc236, RANKS = 0xc28e, RANKS_END = RANKS+CARD_WEIGHTS };

static void put_word(uint8_t *out, unsigned value) {
  out[0] = value;
  out[1] = value >> 8;
}

static int build(const uint8_t *original, uint8_t *image, size_t size, FILE *linked) {
  static const struct { size_t start, end; } sections[] = {
    {0, STARTUP_END}, {0x06a0, 0x06c8}, {0x0887, 0x08ae},
    {HEADER, 0x8000}, {HAND, RANKS}
  };
  size_t cursor = 0, assembled = 0;
  for(unsigned i = 0; i < sizeof sections / sizeof sections[0]; i++) {
    size_t start = sections[i].start, end = sections[i].end;
    if(start < cursor || end <= start || end > size) return 0;
    memcpy(image+cursor, original+cursor, start-cursor);
    if(fread(image+start, 1, end-start, linked) != end-start) {
      fprintf(stderr, "Incomplete linked section at 0x%06zx\n", start);
      return 0;
    }
    assembled += end-start;
    cursor = end;
  }
  if(fgetc(linked) != EOF || ferror(linked) || cursor != RANKS || size < RANKS_END) {
    fprintf(stderr, "Unexpected linked section layout\n");
    return 0;
  }
  PlayerDeck deck = standard_player_deck();
  memcpy(image+RANKS, deck.ranks, CARD_WEIGHTS);
  memcpy(image+RANKS_END, original+RANKS_END, size-RANKS_END);

  /* Each checksum/complement byte pair contributes 255 to the sum. */
  unsigned sum = 510;
  for(size_t i = 0; i < size; i++)
    if(i < CHECKSUM || i >= CHECKSUM+4) sum += image[i];
  put_word(image+CHECKSUM, ~sum);
  put_word(image+CHECKSUM+2, sum);

  char hash[65];
  dbz_sha256(image, size, hash);
  if(strcmp(hash, DBZ_ROM_SHA256) || memcmp(original, image, size)) {
    for(size_t i = 0; i < size; i++) {
      if(original[i] != image[i] && (i < CHECKSUM || i >= CHECKSUM+4)) {
        fprintf(stderr, "Mismatch at file offset 0x%06zx: expected %02x, built %02x\n",
                i, original[i], image[i]);
        break;
      }
    }
    fprintf(stderr, "Rebuild rejected, SHA-256 %s\n", hash);
    return 0;
  }
  printf("Partial rebuild of %zu bytes\n", size);
  printf("  %zu assembled code, 60 header and vectors, 4 checksum, %d C rank table\n",
         assembled-64, CARD_WEIGHTS);
  printf("  %zu reconstructed, %zu copied from Rev 1\n",
         assembled+CARD_WEIGHTS, size-assembled-CARD_WEIGHTS);
  printf("Verified byte for byte, SHA-256 %s\n", hash);
  return 1;
}

int main(int argc, char **argv) {
  if(argc != 4) {
    fprintf(stderr, "Usage: dbz-rebuild original.sfc sections.bin new-output.sfc\n");
    return 1;
  }
  size_t size;
  uint8_t *original = dbz_read_rom(argv[1], &size);
  if(!original) return 1;
  FILE *linked = fopen(argv[2], "rb");
  uint8_t *image = malloc(size);
  if(!linked) perror(argv[2]);
  int ok = linked && image && build(original, image, size, linked);
  if(linked) fclose(linked);
  if(ok) {
    /* Never truncate the source image, including through a symlink. */
    FILE *out = fopen(argv[3], "wbx");
    if(!out) {
      perror(argv[3]);
      ok = 0;
    } else {
      ok = fwrite(image, 1, size, out) == size;
      if(fclose(out)) ok = 0;
      if(!ok) {
        fprintf(stderr, "Could not write %s\n", argv[3]);
        remove(argv[3]);
      }
    }
  }
  free(image);
  free(original);
  return ok ? 0 : 1;
}
