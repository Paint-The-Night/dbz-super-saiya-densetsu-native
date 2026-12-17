#ifndef FIELD_STRIP_H
#define FIELD_STRIP_H
#include "field_game.h"
#include "engine/graphics.h"

static void paint_strip(FieldScreen screen, int left, int top, unsigned width, unsigned height,
                        const char *pixels, const uint16_t *colors) {
  for(unsigned y = 0; y < height; y++, pixels += width+1) {
    int dy = top+(int)y;
    if(dy < 0 || dy >= FIELD_HEIGHT) continue;
    for(unsigned x = 0; x < width; x++) {
      int dx = left+(int)x;
      if(dx >= 0 && dx < FIELD_WIDTH && pixels[x] != '.')
        color_pixel(screen[dy][dx], colors[pixels[x]-'A']);
    }
  }
}

#define PAINT(name,x,y) paint_strip(screen, x, y, sizeof name[0]-1, sizeof name/sizeof name[0], \
                                    (const char *)name, name##Colors)

#endif
