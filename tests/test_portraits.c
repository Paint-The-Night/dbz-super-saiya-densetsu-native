#include "engine/portraits.h"
#include "engine/graphics.h"
#include "compress.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(expr) do { if(!(expr)) { fprintf(stderr, "line %d: %s\n", __LINE__, #expr); exit(1); } } while(0)

static void read_asset(const char *path, uint8_t *data, size_t length) {
  FILE *file = fopen(path, "rb");
  CHECK(file && fread(data, 1, length, file) == length);
  CHECK(fgetc(file) == EOF && !ferror(file));
  fclose(file);
}

int main(void) {
  Portrait face, copy;
  unsigned draws = 0, palettes = 0;
  for(unsigned i = 0; i < ACTOR_PALETTES; i++) {
    uint8_t tiles[512];
    CHECK(load_portrait(&face, i));
    CHECK(portrait_tiles(tiles, &face));
    CHECK(portrait_from_tiles(&copy, tiles, &face.palette));
    CHECK(!memcmp(copy.pixels, face.pixels, sizeof face.pixels));
    CHECK(!memcmp(copy.palette.colors, face.palette.colors, sizeof face.palette.colors));
    draws += portrait_sources[i].drawing == i;
    palettes += portrait_sources[i].colors == i;
  }
  CHECK(draws == 76 && palettes == 78);
  CHECK(!load_portrait(&face, ACTOR_PALETTES));
  CHECK(!load_portrait(NULL, F_GOKU));
  CHECK(load_portrait(&face, F_GOKU) && load_portrait(&copy, F_KRILLIN));
  CHECK(!memcmp(face.palette.colors, copy.palette.colors, sizeof face.palette.colors));
  CHECK(memcmp(face.pixels, copy.pixels, sizeof face.pixels));

  /* Keep the expansion pair outside the base roster. Verify both
   * halves of the compressed block against the two separate files. */
  Portrait extra[2];
  const char *paths[] = {"android-18.4bpp", "android-17.4bpp"};
  for(unsigned i = 0; i < 2; i++) {
    uint8_t tiles[512];
    read_asset(paths[i], tiles, sizeof tiles);
    CHECK(portrait_from_tiles(&extra[i], tiles, &(Palette){0}));
  }
  uint8_t raw[1024], decoded[1024], packed[PACKED_CAPACITY(1024)], reference[916];
  CHECK(encode_portrait_pair(raw, &extra[0], &extra[1]));
  read_asset("androids.lz", reference, sizeof reference);
  CHECK(unpack_graphics(reference, sizeof reference, decoded, sizeof decoded) == sizeof decoded);
  CHECK(!memcmp(raw, decoded, sizeof raw));
  size_t size = pack_graphics(raw, sizeof raw, packed);
  CHECK(size == sizeof reference && !memcmp(reference, packed, size));
  CHECK(size && unpack_graphics(packed, size, decoded, sizeof decoded) == sizeof decoded);
  CHECK(!memcmp(raw, decoded, sizeof raw));
  CHECK(encode_portrait_pair(raw, &extra[0], NULL));
  for(unsigned i = 0; i < 256; i++) CHECK(!raw[256+i] && !raw[768+i]);
  extra[0].pixels[1][2] = 16;
  CHECK(!encode_portrait_pair(raw, &extra[0], &extra[1]));
}
