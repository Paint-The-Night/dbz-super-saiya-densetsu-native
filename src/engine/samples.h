#ifndef ENGINE_SAMPLES_H
#define ENGINE_SAMPLES_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum { SAMPLE_BANKS = 2, BANK_SAMPLES = 14, BRR_FRAMES = 16, BRR_BYTES = 9 };

typedef struct {
  const int16_t *pcm;
  unsigned blocks;
  unsigned loopBlock; /* Zero for the one-shot sounds in this game. */
  uint8_t envelope;
  uint16_t tuning;
} Instrument;

extern const Instrument instruments[SAMPLE_BANKS][BANK_SAMPLES];

/* Encode a complete waveform without changing any PCM values. */
bool encode_sample(const Instrument *sound, uint8_t *output, size_t capacity);

/* Raw sample clocks, before pitch interpolation, envelope and mixing. */
typedef struct {
  const uint8_t *data;
  unsigned block, blocks, loopBlock;
  int16_t previous, older;
  bool ended;
} SampleVoice;

/* Keep the encoded buffer alive and unchanged while playing. */
bool start_sample(SampleVoice *voice, const Instrument *sound,
                  const uint8_t *encoded, size_t size);
bool play_sample_block(SampleVoice *voice, int16_t output[BRR_FRAMES]);
#endif
