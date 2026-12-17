#ifndef BATTLE_CHECK_H
#define BATTLE_CHECK_H
#include "battle_assets.h"
#include "engine/encounter.h"

typedef struct BattleCheck {
  BattleAssets assets;
  Hero recruit;
  bool creatingHero;
  unsigned recruits, newParties;
  FieldParty field;
  RandomStreams fieldRng;
  BattlePhase exitPhase;
  bool returning;
  unsigned returns;
  RoundOrders orders;
  RandomStreams orderRng;
  unsigned rounds;
  TacticalMemory tactics;
  MoveOverride decision;
  RandomStreams decisionRng;
  bool deciding;
  unsigned decisions, decisionActor, decisionType;
  EnemyCommand commands[ENEMY_SLOTS];
  uint8_t commandFlags[ENEMY_SLOTS];
  bool planning;
  unsigned plans;
  TurnStatus status;
  unsigned statusTarget, statusIndex, statusChecks, lostTurns;
  uint8_t statusScore, statusGrade;
  bool checkingStatus;
  Turn turn;
  RandomStreams turnRng;
  bool choosing;
  unsigned turns;
  BattleCard playerCard;
  RandomStreams playerRng;
  bool playerDrawing;
  unsigned playerDraws;
  KiState kiState;
  unsigned initialKi, kiAddress, charges, kiSpent;
  bool charging, kiReset;
  unsigned basicActions, expectedAction;
  bool choosingAction;
  unsigned exchangeSite, accuracyChecks, followUps, counters;
  uint8_t score, exchangeFlags, effectFlags;
  DamageRoll roll;
  HitResult hit;
  bool rolling, applying;
  unsigned rolls, hits, targetAddress;
  BattleRewards rewards;
  uint32_t lastDefeatTotal;
  Hero hero;
  GrowthResult growth;
  unsigned heroOffset, rewardStarts, defeats, awards;
  bool starting, scoring, awarding;
  bool opening, comparePower;
  unsigned openings, openingScripts, retreats, escapeChecks;
  bool checkingScript, escaping, escaped;
  uint16_t openingScript;
  RandomStreams escapeRng;
  PlayerHand penaltyHand;
  bool checkingPenalty, escapeLocked;
  unsigned penalties;
  uint32_t allies, enemies;
  uint8_t openingFlags;
  EnemyParty party;
  EnemySprite sprites[SPRITE_SLOTS];
  EnemyBackdrop backdrop;
  unsigned backdrops;
  bool positioning, composing, painting;
  unsigned positions, compositions;
  BattleCard card;
  RandomStreams rng, cardRng;
  bool forming, initializing, dealing, drawing, failed;
  unsigned formations, stats, hands, draws, skipped;
} BattleCheck;

void observe_battle(BattleCheck *check, unsigned site, const uint8_t *ram,
                    bool mapped, uint8_t type, unsigned y);
#endif
