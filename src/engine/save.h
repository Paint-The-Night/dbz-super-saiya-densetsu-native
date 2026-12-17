#ifndef ENGINE_SAVE_H
#define ENGINE_SAVE_H
#include <stdbool.h>
#include <stdint.h>

/* Rev 1 battery image. Slot numbers are zero-based. Keep the padding
 * between records and both unused ends of the battery image intact. */
enum { BATTERY_SIZE = 8192, SAVE_SLOTS = 3 };
typedef struct { uint8_t bytes[BATTERY_SIZE]; } Battery;

typedef enum {
  SAVE_ABSENT, SAVE_PRIMARY, SAVE_BACKUP, SAVE_DAMAGED
} SaveStatus;

/* Wire representation. Preserve the portions of the record that the
 * caller does not edit, including the bytes following the party list. */
typedef struct {
  uint8_t roster[0x3f0];
  uint8_t progress[0xfe];
} SaveRecord;

SaveStatus read_save(const Battery *battery, unsigned slot, SaveRecord *record);
bool write_save(Battery *battery, unsigned slot, const SaveRecord *record);
/* Apply the cartridge's startup check to a working copy. Returns the
 * bit mask of slots where neither checksum passed. */
uint8_t recover_saves(Battery *battery);

#endif
