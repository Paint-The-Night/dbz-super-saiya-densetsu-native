#include "save.h"
#include <string.h>

enum {
  FIRST_SLOT = 0x100, SLOT_STRIDE = 0x500, BACKUP_DISTANCE = 0x1000,
  SIGNATURE = 0x3e0, CLEAR_SIZE = 0x4e0, CHECKSUM = 0x4ee,
  RECORD_SIZE = CHECKSUM+2
};
static const uint8_t signature[] = {0xfe,0xdc,0xba,0x98,0x76,0x54,0x32,0x10};
_Static_assert(sizeof(SaveRecord) == CHECKSUM, "Rev 1 save payload length");

static unsigned location(unsigned slot) {
  return FIRST_SLOT + SLOT_STRIDE*slot;
}

static uint16_t word(const uint8_t *data) {
  return data[0] | (uint16_t)data[1]<<8;
}

static uint16_t checksum(const uint8_t *data) {
  uint16_t sum = 0;
  for(unsigned i = 0; i < CHECKSUM; i += 2) sum += word(data+i);
  return sum;
}

static bool intact(const uint8_t *data) {
  return checksum(data) == word(data+CHECKSUM);
}

SaveStatus read_save(const Battery *battery, unsigned slot, SaveRecord *record) {
  if(!battery || slot >= SAVE_SLOTS) return SAVE_ABSENT;
  const uint8_t *data = battery->bytes+location(slot);
  /* Only the primary marker is tested, even when the backup is used. */
  if(memcmp(data+SIGNATURE, signature, sizeof signature)) return SAVE_ABSENT;
  SaveStatus result = SAVE_PRIMARY;
  if(!intact(data)) {
    data += BACKUP_DISTANCE;
    if(!intact(data)) return SAVE_DAMAGED;
    result = SAVE_BACKUP;
  }
  if(record) memcpy(record, data, sizeof *record);
  return result;
}

bool write_save(Battery *battery, unsigned slot, const SaveRecord *record) {
  if(!battery || !record || slot >= SAVE_SLOTS) return false;
  uint8_t *data = battery->bytes+location(slot);
  memcpy(data, record, sizeof *record);
  memcpy(data+SIGNATURE, signature, sizeof signature);
  uint16_t sum = checksum(data);
  data[CHECKSUM] = sum;
  data[CHECKSUM+1] = sum>>8;
  memcpy(data+BACKUP_DISTANCE, data, RECORD_SIZE);
  return true;
}

uint8_t recover_saves(Battery *battery) {
  uint8_t lost = 0;
  if(!battery) return lost;
  for(unsigned slot = 0; slot < SAVE_SLOTS; slot++) {
    uint8_t *primary = battery->bytes+location(slot);
    uint8_t *backup = primary+BACKUP_DISTANCE;
    switch(read_save(battery, slot, NULL)) {
      case SAVE_ABSENT: case SAVE_PRIMARY: break;
      case SAVE_BACKUP:
        memcpy(primary, backup, RECORD_SIZE);
        break;
      case SAVE_DAMAGED:
        /* The original erase loop leaves the final sixteen bytes alone. */
        memset(primary, 0, CLEAR_SIZE);
        memset(backup, 0, CLEAR_SIZE);
        lost |= 1u<<slot;
        break;
    }
  }
  return lost;
}
