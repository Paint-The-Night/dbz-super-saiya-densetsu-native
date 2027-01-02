#ifndef STORY_ASSETS_H
#define STORY_ASSETS_H
#include "engine/dialogue.h"
#include "engine/flyers.h"
#include "engine/impact.h"

enum { FORCE_COUNT = 5, FORCE_ZOOM_STEPS = 7 };
typedef struct { Flyer flyer; int scale, x, y; } ForceEntry;
extern const ForceEntry forceEntries[FORCE_COUNT];
extern const ZoomStage forceZoom[FORCE_ZOOM_STEPS];
typedef struct {
  int scale, angle, x, y, pan;
  unsigned tick, pause, transition, zoomStage;
  int pivotX, pivotY, scrollY;
  FlightMatrix pending, display;
} ForceCamera;
ForceCamera begin_force_camera(unsigned member);
void step_force_camera(ForceCamera *camera, unsigned member);
typedef struct { unsigned x,y; uint8_t art,pose,facing; } ChapterPlayer;
extern const ChapterPlayer chapterPlayers[12];
extern const uint16_t recoveryStops[5];
enum {
  RECOVERY_BOARD = 5, RECOVERY_HALL = 6, RECOVERY_ROOM = 7, RECOVERY_EXIT = 8, RECOVERY_WAKE = 11,
  RECOVERY_SHIP = 5, RECOVERY_SCENERY = 6
};
typedef struct { unsigned fade, chamber, dialogue; } RecoveryTiming;
RecoveryTiming recovery_timing(void);
typedef struct { unsigned x,y,pose,leg; } CarryPose;
CarryPose recovery_pose(unsigned tick);

enum { SAIYAN_PAIR = 2, FALLING_PODS = 1, LANDED_PODS = 2 };
typedef struct {
  uint8_t kind;
  uint16_t x, y;
  uint8_t pose;
} ChapterPlacement;
typedef struct {
  unsigned count;
  ChapterPlacement members[4];
} ChapterGroup;
extern const ChapterGroup chapterCast[10], chapterScenery[7];
extern const uint8_t chapterCastIndex[12], chapterSceneryIndex[8];
extern const uint16_t arrivalSoil[4];
typedef struct {
  int angle, scale, centerX, centerY, screenX, screenY;
} ApproachCamera;
extern const ApproachCamera saiyanCameras[2];


enum { REV1_EVENTS = 83, REV1_PATHS = 16, REV1_COMMANDS = 1389 };
typedef struct {
  uint32_t piccoloPowers[PICCOLO_POWER_ROWS];
  uint16_t gravityRewards[GRAVITY_ROWS];
  StoryPath paths[REV1_PATHS];
  StoryCommand commands[REV1_COMMANDS];
  uint16_t entries[REV1_EVENTS];
} StoryAssets;

extern const StoryAssets rev1_story;

enum { NARRATION_COUNT = 32, KEEP_CURRENT = 255, RETURN_TO_FIELD = 6, PLAY_SCENE = 7 };
typedef struct {
  uint16_t script;
  uint8_t mode, scene, map, event;
} Narration;
extern const Narration narrations[NARRATION_COUNT];
extern const FieldLossRule field_loss_rules[32];
bool field_loss_rule(FieldLossRule *out, unsigned map, int building,
                     unsigned group);
StoryProgram story_program(const StoryAssets *assets);
#endif
