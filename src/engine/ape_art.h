#ifndef ENGINE_APE_ART_H
#define ENGINE_APE_ART_H
#include "effect_maps.h"
#include "sprites.h"

typedef struct { int8_t x, y; uint8_t tile; } ApePiece;
typedef struct { unsigned size, count; const ApePiece *pieces; } ApeLayout;

typedef enum { VEGETA_BODY, VEGETA_ARM, GOHAN_BODY, GOHAN_ARM, APE_LAYERS } ApeLayer;
enum { APE_LAYOUTS = 7, APE_SHEET_TILES = 256 };
extern const ApeLayout apeLayouts[APE_LAYOUTS];
extern const BattleEffectMap apeMaps[APE_LAYERS];
extern const uint16_t apeFaceColors[16], apeBodyColors[64];

unsigned load_ape_face(SpriteTile *tiles, bool gohan);
unsigned load_ape_layer(SpriteTile *tiles, ApeLayer layer);
#endif
