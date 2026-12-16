#ifndef ENGINE_DIALOGUE_H
#define ENGINE_DIALOGUE_H
#include "interaction.h"

enum { DIALOGUE_SPEAKERS = 103, MAX_REPLIES = 6, NO_DIALOGUE = 65535 };
typedef struct {
  uint32_t required, forbidden, setFlags;
  uint16_t script;
} Reply;

typedef struct {
  Reply replies[MAX_REPLIES];
  unsigned count;
} Conversation;

typedef struct {
  Conversation speakers[DIALOGUE_SPEAKERS];
} DialogueBook;

typedef struct {
  uint16_t presentPaths, leaderHp;
  bool hasItem9;
} TalkContext;

typedef struct {
  unsigned slot;
  uint16_t script, inserts[2];
  uint8_t event;
  bool showQuantity, requestService, clearColor;
} TalkResult;

/* Select a script and apply its first-visit flags. An empty search uses
 * the game's fallback line. A silent interaction can still start an event. */
bool talk_to_character(TalkResult *out, const DialogueBook *book, const InteractionQuery *query,
                       const WorldObject walkers[WALKER_SLOTS], bool acrossCounter,
                       TalkContext context, uint8_t flags[4]);
enum { SUPPORT_TYPES = 40, SUPPORT_CAPACITY = 24, GIVE_SUPPORT_CARD = 12 };
typedef struct { uint8_t type, attributes; } SupportCard;
typedef struct {
  SupportCard cards[SUPPORT_CAPACITY];
  unsigned count;
} SupportInventory;
typedef enum { INVALID_SUPPORT_CARD, SUPPORT_FULL, SUPPORT_ADDED } SupportResult;

SupportResult give_support_card(SupportInventory *inventory, const uint8_t attributes[SUPPORT_TYPES],
                                unsigned type, unsigned scene);
#endif
