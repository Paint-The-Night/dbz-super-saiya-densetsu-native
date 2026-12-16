#ifndef ENGINE_NAMES_H
#define ENGINE_NAMES_H
#include "roster.h"
#include "support.h"

enum { FIGHTER_NAMES = 60, TECHNIQUE_NAMES = 53, NAMED_TECHNIQUES = 69, LABEL_NAMES = 3 };
extern const char *const fighter_names[FIGHTER_NAMES];
extern const char *const technique_names[TECHNIQUE_NAMES];
extern const char *const label_names[LABEL_NAMES];
extern const uint8_t fighter_name_index[REV1_ENEMIES], technique_name_index[NAMED_TECHNIQUES];
typedef struct { uint8_t glyphs[TEXT_COLUMNS]; } NameBuffer;

bool encode_name(TextSpan *span, uint8_t *out, size_t capacity, const char *name);
/* The returned span refers to the caller's buffer. */
bool dialogue_insert(TextSpan *out, NameBuffer *storage, uint16_t token);
#endif
