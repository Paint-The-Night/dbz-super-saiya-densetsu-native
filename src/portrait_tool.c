#include "engine/portraits.h"
#include "engine/flyers.h"
#include "compress.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool read_exact(const char *path, uint8_t *bytes, size_t length) {
  FILE *file = fopen(path, "rb");
  if(!file) return false;
  bool ok = fread(bytes, 1, length, file) == length && fgetc(file) == EOF && !ferror(file);
  fclose(file);
  return ok;
}

static bool save_new(const char *path, const uint8_t *bytes, size_t length) {
  FILE *file = fopen(path, "wbx");
  if(!file) return false;
  bool ok = fwrite(bytes, 1, length, file) == length;
  if(fclose(file)) ok = false;
  if(!ok) remove(path);
  return ok;
}

static bool preview(const char *path, const Portrait *face) {
  static const char header[] = "P6\n32 32\n255\n";
  uint8_t image[sizeof header-1+3*PORTRAIT_SIZE*PORTRAIT_SIZE];
  size_t cursor = sizeof header-1;
  memcpy(image, header, cursor);
  for(unsigned y = 0; y < PORTRAIT_SIZE; y++)
    for(unsigned x = 0; x < PORTRAIT_SIZE; x++) {
      unsigned ink = face->pixels[y][x];
      unsigned color = ink ? face->palette.colors[ink] : 0x20c4;
      for(unsigned i = 0; i < 3; i++, color >>= 5) {
        unsigned level = color & 31;
        image[cursor++] = (level<<3) | (level>>2);
      }
    }
  return save_new(path, image, cursor);
}

/* Preserve the original pivot so the same image can be compared
 * across characters and palette variants. */
static bool preview_flight(const char *path, Flyer id) {
  static const char header[] = "P6\n144 104\n255\n";
  uint8_t image[sizeof header-1+144*104*3];
  size_t cursor = sizeof header-1;
  memcpy(image,header,cursor);
  const FlightStyle *style = &flightStyles[id];
  const FlightDrawing *art = &flightDrawings[style->drawing];
  for(int y = 64; y < 168; y++)
    for(int x = 56; x < 200; x++) {
      int u = x-art->left, v = y-art->top;
      unsigned color = 0x6628;
      if(u >= 0 && v >= 0 && u < art->width && v < art->height) {
        char ink = art->pixels[v*(art->width+1)+u];
        if(ink != '.') {
          unsigned index = ink-'A'+1;
          if(!index || index >= style->colorCount) return false;
          color = style->colors[index];
        }
      }
      for(unsigned i = 0; i < 3; i++, color >>= 5) {
        unsigned level = color & 31;
        image[cursor++] = (level<<3) | (level>>2);
      }
    }
  return save_new(path,image,cursor);
}

static bool external_face(Portrait *face, const char *tiles, const char *colors) {
  uint8_t data[512], words[32];
  Palette palette = {0};
  if(!read_exact(tiles, data, sizeof data)) return false;
  if(colors) {
    if(!read_exact(colors, words, sizeof words)) return false;
    for(unsigned i = 0; i < PALETTE_COLORS; i++)
      palette.colors[i] = words[2*i] + 256u*words[2*i+1];
  }
  return portrait_from_tiles(face, data, &palette);
}

int main(int argc, char **argv) {
  Portrait first, second;
  bool ok = false;
  if(argc == 4 && !strcmp(argv[1], "show")) {
    char *end;
    unsigned long id = strtoul(argv[2], &end, 10);
    ok = end != argv[2] && !*end && id < ACTOR_PALETTES &&
         load_portrait(&first, id) && preview(argv[3], &first);
  } else if(argc == 4 && !strcmp(argv[1], "flight")) {
    char *end;
    unsigned long id = strtoul(argv[2], &end, 10);
    ok = end != argv[2] && !*end && id < FLYER_COUNT && preview_flight(argv[3], (Flyer)id);
  } else if(argc == 5 && !strcmp(argv[1], "preview")) {
    ok = external_face(&first, argv[2], argv[3]) && preview(argv[4], &first);
  } else if(argc == 5 && !strcmp(argv[1], "pack")) {
    uint8_t raw[1024], packed[PACKED_CAPACITY(1024)];
    if(external_face(&first, argv[2], NULL) && external_face(&second, argv[3], NULL) &&
       encode_portrait_pair(raw, &first, &second)) {
      size_t length = pack_graphics(raw, sizeof raw, packed);
      ok = length && save_new(argv[4], packed, length);
    }
  } else {
    fprintf(stderr, "dbz-portraits show speaker-id output.ppm\n"
                    "dbz-portraits flight flyer-id output.ppm\n"
                    "dbz-portraits preview face.4bpp face.pal output.ppm\n"
                    "dbz-portraits pack first.4bpp second.4bpp output.lz\n");
    return 1;
  }
  if(!ok) fprintf(stderr, "Check the speaker (0-151) or flyer (0-44), input files and unused output path.\n");
  return !ok;
}
