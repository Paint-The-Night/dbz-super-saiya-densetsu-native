#ifndef ENGINE_FIELD_ART_H
#define ENGINE_FIELD_ART_H
#include "scenery.h"
#include <stddef.h>

enum { FIELD_SHEETS = 38, FIELD_TRANSFERS = 43, FIELD_SCHEMES = 23, MAX_FIELD_TILES = 141 };
typedef struct { unsigned sheet, destination, first, count; } FieldTransfer;
typedef struct { uint8_t count, transfers[10]; } FieldSet;
typedef struct { uint8_t player, field; } OutdoorArt;

enum { FIELD_ART_SETS = 24, FIELD_SPRITE_BYTES = 16384 };
typedef struct {
  uint8_t tiles[FIELD_SPRITE_BYTES];
  Palette palettes[ACTOR_SLOTS];
  uint8_t loadedPlayer, loadedField;
} FieldSpriteArt;

extern const FieldTransfer field_transfers[FIELD_TRANSFERS];
extern const FieldSet field_sets[FIELD_ART_SETS];
extern const OutdoorArt outdoor_art[MAP_COUNT];
extern const uint8_t indoor_art[BUILDING_COUNT], field_scheme[FIELD_ART_SETS];
extern const Palette field_colors[FIELD_SCHEMES][ACTOR_SLOTS];
void encode_sprite_tiles(uint8_t *out, uint8_t pixels[][8][8], unsigned count);
unsigned field_sheet(unsigned id, uint8_t tiles[MAX_FIELD_TILES][8][8]);

/* Pass -1 outdoors and a building ID indoors. A null event selects ordinary
 * travel. Initialize the destination to zero before loading the first sets.
 * Subsequent loads preserve tiles outside the new lists. */
uint8_t field_palette_slot(unsigned map, int building);
bool select_field_appearance(FieldAppearance *look, unsigned map,
                             int building, const StoryCursor *event, bool keepPlayer);
bool load_field_palettes(Palette out[ACTOR_SLOTS], FieldAppearance look);
bool load_field_sprites(FieldSpriteArt *out, FieldAppearance look);

/* For actor art, supply scratch space. For a screen effect, supply the
 * current 2048-byte screen block. Keep tiles alive until the fade ends. */
bool load_story_art(StoryArt *art, StoryCommand cue,
                    uint8_t *tiles, size_t capacity);

/* Composite in reverse slot order over the current background. */
void paint_field_sprites(uint8_t screen[][256][3], unsigned height,
                         const FieldSpriteArt *art, const ActorFrame *frame);
#endif
