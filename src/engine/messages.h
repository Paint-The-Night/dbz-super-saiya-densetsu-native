#ifndef ENGINE_MESSAGES_H
#define ENGINE_MESSAGES_H
#include "conversations.h"
enum { MESSAGE_COUNT = 791, MESSAGE_CAPACITY = 256 };
typedef struct { uint8_t bytes[MESSAGE_CAPACITY]; size_t size; } MessageBuffer;
typedef struct { const uint16_t *ids; unsigned count; } MessageBank;
extern const char *const japanese_messages[MESSAGE_COUNT];
extern const MessageBank message_banks[TEXT_BANKS];
const char *message_text(unsigned bank, unsigned index);
bool encode_message(MessageBuffer *out, const char *text);
#endif
