#ifndef ENGINE_MENU_AUDIO_H
#define ENGINE_MENU_AUDIO_H
#include <stdint.h>

enum { MENU_RATE = 32000, MENU_CAPACITY = 8960 };
typedef enum { CUE_SILENT, CUE_MOVE, CUE_CONFIRM } MenuSound;
typedef struct {
  int16_t pcm[MENU_CAPACITY];
  unsigned frames;
} MenuClip;

/* Render a centered interface cue, before master volume and echo. */
void render_menu_sound(MenuClip *clip, unsigned bank, MenuSound cue);
#endif
