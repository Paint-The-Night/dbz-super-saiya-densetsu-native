#include "rom.h"
#include "terrain_assets.h"
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv) {
  if(argc != 3) {
    fprintf(stderr, "Usage: dbz-overworld rev1.sfc map.ppm\n");
    return 1;
  }
  size_t size;
  uint8_t *rom = dbz_read_rom(argv[1], &size);
  static TerrainAssets assets;
  static TerrainArt art;
  if(!rom || !load_overworld(&assets, &art, rom)) {
    fprintf(stderr, "Cannot decode Japanese Rev 1 overworld\n");
    free(rom);
    return 1;
  }

  unsigned width = assets.map.width * 256, height = assets.map.height * 256;
  uint8_t *line = malloc(3 * width);
  FILE *out = line ? fopen(argv[2], "wbx") : NULL;
  bool ok = out && fprintf(out, "P6\n%u %u\n255\n", width, height) > 0;
  for(unsigned y = 0; ok && y < height; y++) {
    terrain_scanline(&assets.map, &art, (WorldPoint){0,y}, width, line);
    ok = fwrite(line, 3, width, out) == width;
  }
  if(out && fclose(out)) ok = false;
  if(!ok) fprintf(stderr, "Cannot write new file %s\n", argv[2]);
  free(line);
  free(rom);
  return ok ? 0 : 1;
}
