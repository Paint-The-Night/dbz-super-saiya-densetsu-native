#ifndef CARTRIDGE_ART_H
#define CARTRIDGE_ART_H
#include "engine/sprites.h"
#include "engine/backdrops.h"
#include "engine/scenery.h"

typedef struct {
  size_t start, length;
  const uint8_t *data;
} Section;

/* One section per block, palette, shared list and sheet, plus three tables and five standalone blocks. */
enum { MAX_ART_SECTIONS = TILE_BLOCK_COUNT + COLOR_SET_COUNT + DRAWING_COUNT + SHEET_COUNT + 8
                           + POSE_LAYOUT_COUNT + SHEET_COUNT*SHEET_SLOTS };
bool read_indexed_tile(SpriteTile tile, const char *pixels, unsigned stride);
enum { TITLE_SECTIONS = 19, FLYER_SECTIONS = 34 };
enum { MENU_SECTIONS = 30 };
enum { BATTLE_SCENE_SECTIONS = 10 };
void pack_scripted_battles(Section out[BATTLE_SCENE_SECTIONS]);
enum { TECHNIQUE_SECTIONS = 7, SPECIAL_MOVE_SECTIONS = 57 };
void pack_special_moves(Section out[SPECIAL_MOVE_SECTIONS]);
bool pack_techniques(Section out[TECHNIQUE_SECTIONS]);
enum { MELEE_SECTIONS = 20 };
bool pack_melee(Section out[MELEE_SECTIONS]);
enum { TRAINING_MOTION_SECTIONS = 3 };
bool pack_training_motion(Section out[TRAINING_MOTION_SECTIONS]);
enum { APE_SECTIONS = 8 };
bool pack_ape_art(Section out[APE_SECTIONS]);
enum { EFFECT_MAP_SECTIONS = 28 };
size_t pack_battle_layer(const uint16_t *cells, size_t count, uint8_t *packed);
Section pack_backdrop(BattleBackdrop id);
bool pack_effect_maps(Section out[EFFECT_MAP_SECTIONS]);
bool pack_menu_sections(Section *sections, size_t count);
enum { AUDIO_SECTIONS = 18 };
bool pack_audio(Section out[AUDIO_SECTIONS]);
enum { IMPACT_SECTIONS = 54 };
bool pack_impacts(Section out[IMPACT_SECTIONS]);
bool pack_flyers(Section out[FLYER_SECTIONS]);
bool pack_title(Section out[TITLE_SECTIONS]);
enum { NIMBUS_SECTIONS = 4 };
bool pack_nimbus(Section out[NIMBUS_SECTIONS]);
enum { STORY_SECTIONS = 181 };
bool pack_story(Section out[STORY_SECTIONS]);
enum { NAME_SECTIONS = 4 };
bool pack_actor_names(Section out[NAME_SECTIONS]);
enum { MESSAGE_SECTIONS = 4 };
bool pack_messages(Section out[MESSAGE_SECTIONS]);
enum { CONVERSATION_SECTIONS = 4 };
bool pack_conversations(Section out[CONVERSATION_SECTIONS]);
enum { TRAVEL_SECTIONS = 3 };
bool pack_travel(Section out[TRAVEL_SECTIONS]);
enum { MAX_CAST_SECTIONS = 224 };
size_t pack_pose(uint8_t *out, const ActorPose *pose);
size_t pack_cast(Section *out);
enum { MAX_FIELD_SECTIONS = 160 };
size_t pack_field_art(Section *out);
enum { SCREEN_SECTIONS = 19, MAX_PORTRAIT_SECTIONS = 192 };
enum { LANDSCAPE_SECTIONS = 12 + ROOM_SCHEMES + OUTDOOR_SCHEMES };
bool pack_landscapes(Section out[LANDSCAPE_SECTIONS]);
size_t compress_tiles(SpriteTile *tiles, unsigned count, unsigned planes, uint8_t *output);
size_t pack_portrait_sections(Section *sections);
bool pack_screen_sections(Section sections[SCREEN_SECTIONS]);
size_t pack_sprite_sections(Section *sections);
#endif
