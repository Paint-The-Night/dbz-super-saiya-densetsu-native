#include "effects.h"

const uint8_t noise_rates[16] = {
  10,12,14,16,18,20,22,23,24,25,26,27,28,29,30,31
};

/* The extra entry in each curve supplies the next interpolation point. */
const uint16_t effect_scale[13] = {
  2143,2270,2405,2548,2700,2860,3030,3211,3402,3604,3818,4045,4286
};
const uint8_t effect_pan[22] = {
  0,1,3,7,13,21,30,41,52,66,81,94,103,110,115,119,122,124,125,126,127,127
};
const uint8_t note_velocity[16] = {
  25,50,76,101,114,127,140,152,165,178,191,203,216,229,242,252
};

/* Rev 1 sound driver $1477 and $1212. Each multiplication discards
 * its low byte before the next stage. Pan 10 is center. */
unsigned effect_level(unsigned volume, unsigned velocity, unsigned pan) {
  if(volume > 255 || velocity >= 16 || pan > 20) return 0;
  unsigned level = 255*230/256;
  level = level*note_velocity[velocity]/256;
  level = level*volume/256;
  level = level*level/256;
  return level*(effect_pan[pan]+pan)/256;
}

#define COUNT(a) (sizeof(a)/sizeof(*(a)))
#define Note(n) {SOUND_NOTE,n,0,0}
#define Drum(n) {SOUND_DRUM,n,0,0}
#define Tie {SOUND_TIE,0,0,0}
#define Rest {SOUND_REST,0,0,0}
#define Beat(ticks,gate,velocity) {SOUND_BEAT,ticks,gate,velocity}
#define Ticks(n) {SOUND_TICKS,n,0,0}
#define InstrumentSlot(n) {SOUND_INSTRUMENT,n,0,0}
#define Pan(n) {SOUND_PAN,n,0,0}
#define Volume(n) {SOUND_VOLUME,n,0,0}
#define Fade(ticks,target) {SOUND_FADE,ticks,target,0}
#define Tune(n) {SOUND_TUNE,n,0,0}
#define Vibrato(delay,rate,depth) {SOUND_VIBRATO,delay,rate,depth}
#define VibratoOff {SOUND_VIBRATO_OFF,0,0,0}
#define Tremolo(delay,rate,depth) {SOUND_TREMOLO,delay,rate,depth}
#define Slide(delay,ticks,target) {SOUND_SLIDE,delay,ticks,target}
#define Stop(padding) {SOUND_STOP,padding,0,0}
#define Loop(event) {SOUND_LOOP,event,0,0}

/* Bank A, in cartridge order. */
static const SoundEvent A01_1[] = {
  Volume(220), InstrumentSlot(3), Tune(5), Beat(2, 7, 15), Note(64), Note(57),
  Beat(4, 7, 9), Note(57), Beat(4, 7, 5), Note(57), Stop(2),
};
static const SoundEvent A02_1[] = {
  Volume(220), InstrumentSlot(3), Tune(10), Beat(3, 7, 15), Note(60), Ticks(6), Note(68),
  Beat(6, 7, 9), Note(68), Beat(6, 7, 3), Note(68), Stop(2),
};
static const SoundEvent A03_1[] = {
  Volume(220), InstrumentSlot(3), Tune(10), Beat(5, 7, 15), Note(50), Note(49), Note(48),
  Note(49), Ticks(8), Note(50), Beat(8, 7, 7), Note(50), Beat(8, 7, 2), Note(50),
  Beat(8, 7, 0), Note(50), Stop(2),
};
static const SoundEvent A04_1[] = {
  InstrumentSlot(5), Pan(15), Volume(200), Beat(4, 6, 13), Note(60), Note(36), Rest,
  Note(24), Ticks(8), Rest, Stop(1),
};
static const SoundEvent A04_2[] = {
  InstrumentSlot(8), Pan(10), Volume(255), Beat(4, 6, 15), Note(36), Note(36), Ticks(16),
  Rest, Stop(0),
};
static const SoundEvent A04_3[] = {
  InstrumentSlot(5), Volume(200), Pan(5), Beat(4, 6, 13), Note(48), Note(55), Note(60),
  Note(36), Note(43), Note(48), Stop(1),
};
static const SoundEvent A05_1[] = {
  InstrumentSlot(10), Volume(255), Pan(10), Beat(1, 7, 15), Note(57), Note(69),
  Fade(20, 10), Ticks(20), Note(71), Slide(1, 11, 12), Stop(1),
};
static const SoundEvent A06_1[] = {
  Volume(100), Pan(10), Beat(96, 7, 15), Drum(11), Tie, Tie, Tie, Loop(0),
};
static const SoundEvent A06_2[] = {
  InstrumentSlot(9), Pan(10), Volume(100), Beat(96, 7, 15), Note(19), Tie, Tie, Tie,
  Loop(0),
};
static const SoundEvent A07_1[] = {
  InstrumentSlot(10), Volume(100), Pan(10), Fade(60, 255), Beat(60, 7, 15), Note(12),
  Slide(2, 38, 24), Fade(92, 0), Ticks(46), Note(12), Ticks(48), Tie, Stop(1),
};
static const SoundEvent A07_2[] = {
  Volume(30), Pan(10), Fade(60, 255), Beat(60, 7, 13), Drum(11), Fade(92, 0), Ticks(46),
  Drum(5), Ticks(48), Tie, Stop(1),
};
static const SoundEvent A08_1[] = {
  Volume(80), Pan(10), Beat(1, 7, 13), Drum(17), Loop(0),
};
static const SoundEvent A08_2[] = {
  InstrumentSlot(9), Pan(10), Volume(150), Beat(1, 7, 15), Note(49), Loop(0),
};
static const SoundEvent A09_1[] = {
  InstrumentSlot(3), Volume(200), Pan(12), Beat(6, 7, 15), Note(55), Ticks(3), Rest,
  Stop(1),
};
static const SoundEvent A09_2[] = {
  InstrumentSlot(3), Volume(150), Pan(8), Ticks(3), Rest, Tune(20), Beat(6, 7, 15),
  Note(55), Stop(1),
};
static const SoundEvent A10_1[] = {
  InstrumentSlot(3), Volume(200), Pan(12), Beat(18, 2, 15), Note(60), Ticks(3), Rest,
  Stop(1),
};
static const SoundEvent A10_2[] = {
  InstrumentSlot(3), Volume(150), Pan(8), Ticks(3), Rest, Tune(20), Beat(18, 2, 15),
  Note(60), Stop(1),
};
static const SoundEvent A11_1[] = {
  InstrumentSlot(9), Volume(230), Pan(12), Vibrato(2, 70, 70), Beat(3, 7, 15), Note(36),
  Ticks(20), Note(36), Slide(1, 2, 24), Stop(1),
};
static const SoundEvent A11_2[] = {
  InstrumentSlot(9), Volume(200), Pan(8), Vibrato(2, 70, 70), Beat(3, 7, 15), Note(37),
  Ticks(20), Note(37), Slide(1, 2, 25), Stop(1),
};
static const SoundEvent A12_1[] = {
  InstrumentSlot(9), Pan(20), Volume(255), Beat(3, 7, 15), Note(71), Drum(0), Stop(2),
};
static const SoundEvent A13_1[] = {
  Volume(75), Pan(10), Beat(1, 7, 13), Drum(15), Loop(0),
};
static const SoundEvent A14_1[] = {
  InstrumentSlot(10), Volume(255), Beat(96, 6, 13), Note(62), Slide(0, 50, 2),
  Fade(96, 0), Tie, Stop(1),
};
static const SoundEvent A14_2[] = {
  Pan(10), Volume(150), Beat(1, 7, 15), Drum(18), Drum(17), Drum(16), Drum(15), Drum(14),
  Drum(13), Drum(12), Drum(11), Drum(10), Drum(9), Drum(8), Drum(7), Drum(6), Drum(5),
  Drum(4), Drum(3), Drum(3), Drum(3), Fade(120, 0), Ticks(78), Drum(5), Ticks(96),
  Drum(5), Stop(1),
};
static const SoundEvent A15_1[] = {
  Volume(30), Pan(0), Ticks(4), Rest, Fade(120, 230), Beat(120, 7, 13), Drum(12),
  Fade(92, 0), Ticks(46), Drum(6), Ticks(44), Tie, Stop(1),
};
static const SoundEvent A15_2[] = {
  Volume(30), Pan(20), Fade(120, 230), Beat(120, 7, 13), Drum(11), Fade(92, 0), Ticks(46),
  Drum(5), Ticks(48), Tie, Stop(1),
};
static const SoundEvent A16_1[] = {
  Volume(230), Pan(5), InstrumentSlot(9), Vibrato(1, 60, 220), Beat(96, 7, 13), Note(40),
  Slide(2, 96, 12), VibratoOff, Stop(1),
};
static const SoundEvent A16_2[] = {
  Volume(230), Pan(15), InstrumentSlot(9), Tune(230), Vibrato(1, 50, 240),
  Beat(94, 7, 13), Note(40), Slide(2, 96, 12), VibratoOff, Ticks(2), Rest, Stop(1),
};
static const SoundEvent A17_1[] = {
  InstrumentSlot(9), Pan(8), Volume(220), Tremolo(0, 30, 200), Beat(96, 7, 15), Note(39),
  Tie, Tie, Tie, Tie, Tie, Tie, Tie, Stop(1),
};
static const SoundEvent A17_2[] = {
  InstrumentSlot(9), Pan(12), Volume(255), Tremolo(0, 30, 200), Beat(96, 7, 15), Note(28),
  Tie, Tie, Tie, Tie, Tie, Tie, Tie, Stop(1),
};
static const SoundEvent A18_1[] = {
  Volume(200), Pan(10), Beat(1, 7, 15), Drum(5), Drum(4), Loop(0),
};
static const SoundPart layoutA[] = {
  { 1, A01_1, COUNT(A01_1)},
  { 2, A02_1, COUNT(A02_1)},
  { 3, A03_1, COUNT(A03_1)},
  { 4, A04_1, COUNT(A04_1)},
  { 4, A04_2, COUNT(A04_2)},
  { 4, A04_3, COUNT(A04_3)},
  { 5, A05_1, COUNT(A05_1)},
  { 5, A05_1, COUNT(A05_1)},
  { 6, A06_1, COUNT(A06_1)},
  { 6, A06_2, COUNT(A06_2)},
  { 7, A07_1, COUNT(A07_1)},
  { 7, A07_2, COUNT(A07_2)},
  { 8, A08_1, COUNT(A08_1)},
  { 8, A08_2, COUNT(A08_2)},
  { 9, A09_1, COUNT(A09_1)},
  { 9, A09_2, COUNT(A09_2)},
  {10, A10_1, COUNT(A10_1)},
  {10, A10_2, COUNT(A10_2)},
  {11, A11_1, COUNT(A11_1)},
  {11, A11_2, COUNT(A11_2)},
  {12, A12_1, COUNT(A12_1)},
  {13, A13_1, COUNT(A13_1)},
  {14, A14_1, COUNT(A14_1)},
  {14, A14_2, COUNT(A14_2)},
  {15, A15_1, COUNT(A15_1)},
  {15, A15_2, COUNT(A15_2)},
  {16, A16_1, COUNT(A16_1)},
  {16, A16_2, COUNT(A16_2)},
  {17, A17_1, COUNT(A17_1)},
  {17, A17_2, COUNT(A17_2)},
  {18, A18_1, COUNT(A18_1)},
};

/* Bank B, in cartridge order. */
static const SoundEvent B03_1[] = {
  Volume(230), Pan(5), InstrumentSlot(7), Beat(4, 7, 13), Note(37), Loop(0),
};
static const SoundEvent B03_2[] = {
  Volume(230), Pan(15), InstrumentSlot(7), Tune(230), Beat(4, 7, 13), Note(37), Loop(0),
};
static const SoundEvent B04_1[] = {
  Volume(50), Pan(10), InstrumentSlot(7), Tune(50), Fade(30, 255), Beat(30, 7, 15),
  Note(24), Slide(3, 27, 47), Stop(2),
};
static const SoundEvent B06_1[] = {
  Volume(210), Pan(11), Beat(2, 6, 13), Drum(13), Beat(6, 2, 15), Drum(18), Stop(2),
};
static const SoundEvent B07_1[] = {
  Volume(120), Pan(10), Beat(1, 7, 13), Drum(17), Loop(0),
};
static const SoundEvent B08_1[] = {
  Volume(255), Pan(10), Beat(6, 7, 15), Drum(1), InstrumentSlot(7), Beat(8, 7, 9),
  Note(24), Beat(8, 7, 15), Note(12), Ticks(12), Note(0), Ticks(62), Rest, Stop(1),
};
static const SoundEvent B08_2[] = {
  Volume(255), Pan(10), Beat(1, 0, 13), Drum(3), Drum(5), Drum(8), Drum(11), Drum(13),
  Drum(15), Drum(18), Drum(17), Drum(16), Drum(15), Ticks(2), Drum(14), Drum(13),
  Drum(12), Drum(11), Beat(2, 0, 11), Drum(10), Beat(2, 0, 9), Drum(9), Beat(2, 0, 7),
  Drum(8), Beat(2, 0, 5), Drum(7), Beat(2, 0, 3), Drum(6), Beat(2, 0, 2), Drum(5),
  Beat(2, 0, 1), Drum(4), Beat(2, 0, 0), Drum(3), Ticks(62), Rest, Stop(1),
};
static const SoundEvent B10_1[] = {
  InstrumentSlot(9), Volume(255), Pan(10), Beat(1, 7, 15), Note(57), Note(69),
  Fade(20, 10), Ticks(20), Note(71), Slide(1, 11, 12), Stop(1),
};
static const SoundEvent B11_1[] = {
  Pan(10), Volume(200), Beat(1, 7, 13), Drum(8), Loop(0),
};
static const SoundEvent B12_1[] = {
  Pan(10), Volume(200), Beat(1, 7, 5), Drum(13), Beat(1, 7, 9), Drum(15), Beat(1, 7, 13),
  Drum(17), Drum(18), Beat(1, 7, 11), Drum(13), Beat(1, 7, 7), Drum(12), Beat(1, 7, 3),
  Drum(11), Beat(1, 7, 1), Drum(10), Stop(2),
};
static const SoundEvent Unused[] = {
  InstrumentSlot(7), Pan(8), Volume(230), Tune(30), Ticks(2), Rest, Beat(2, 6, 13),
  Note(38), Ticks(6), Note(40), Stop(1),
};
static const SoundEvent B14_1[] = {
  Volume(130), Pan(10), Beat(1, 7, 15), Drum(11), Drum(11), Drum(11), Drum(11), Drum(11),
  Drum(11), Drum(11), Drum(11), Drum(11), Drum(11), Drum(11), Drum(11), Drum(11),
  Drum(11), Drum(11), Drum(11), Drum(11), Drum(11), Drum(11), Drum(11), Drum(11),
  Drum(11), Drum(11), Drum(11), Loop(0),
};
static const SoundEvent B16_1[] = {
  InstrumentSlot(7), Pan(8), Volume(220), Tremolo(0, 30, 200), Beat(96, 7, 15), Note(39),
  Tie, Tie, Tie, Tie, Tie, Tie, Tie, Stop(1),
};
static const SoundEvent B16_2[] = {
  InstrumentSlot(7), Pan(12), Volume(255), Tremolo(0, 30, 200), Beat(96, 7, 15), Note(28),
  Tie, Tie, Tie, Tie, Tie, Tie, Tie, Stop(1),
};
static const SoundEvent B17_1[] = {
  InstrumentSlot(9), Volume(100), Pan(10), Fade(60, 255), Beat(60, 7, 15), Note(12),
  Slide(2, 38, 24), Fade(92, 0), Ticks(46), Note(12), Ticks(48), Tie, Stop(1),
};
static const SoundEvent B18_1[] = {
  Volume(170), Pan(10), Beat(1, 7, 13), Drum(3), Drum(4), Drum(5), Drum(6), Drum(7),
  Drum(8), Drum(9), Drum(10), Drum(11), Drum(12), Drum(13), Drum(14), Drum(15), Drum(16),
  Drum(17), Drum(18), Drum(17), Drum(16), Drum(15), Drum(14), Drum(13), Drum(12),
  Drum(11), Drum(10), Beat(1, 7, 13), Drum(6), Loop(27),
};
static const SoundEvent B20_1[] = {
  Pan(9), Volume(190), Beat(96, 7, 15), Drum(9), Volume(255), Fade(96, 0),
  Beat(96, 7, 15), Drum(5), Stop(1),
};
static const SoundEvent B20_2[] = {
  InstrumentSlot(7), Volume(200), Pan(10), Beat(2, 0, 15), Note(51), Note(27), Note(51),
  Note(27), Note(51), Note(27), Note(51), Note(27), Note(51), Note(27), Note(51),
  Note(27), Note(51), Note(27), Note(51), Note(27), Note(51), Note(27), Note(51),
  Note(27), Note(51), Note(27), Note(51), Note(27), Note(51), Note(27), Note(51),
  Note(27), Note(51), Note(27), Note(51), Note(27), Note(51), Note(27), Note(51),
  Note(27), Note(51), Note(27), Note(51), Note(27), Note(51), Note(27), Note(51),
  Note(27), Note(51), Note(27), Note(51), Note(27), Stop(0),
};
static const SoundEvent B22_1[] = {
  Volume(200), Pan(10), Fade(24, 0), Beat(96, 7, 15), Drum(12), Stop(1),
};
static const SoundEvent B22_2[] = {
  Volume(255), Pan(10), Beat(96, 7, 15), Drum(1), Stop(1),
};
static const SoundEvent B24_1[] = {
  Pan(8), Volume(255), Beat(5, 7, 15), Drum(18), Ticks(6), Drum(15), Ticks(5), Drum(18),
  Ticks(6), Drum(15), Ticks(5), Drum(18), Ticks(6), Drum(15), Ticks(5), Drum(18),
  Ticks(6), Drum(15), Ticks(5), Drum(18), Ticks(6), Drum(15), Ticks(5), Drum(18),
  Ticks(6), Drum(15), Ticks(5), Drum(18), Ticks(6), Drum(15), Ticks(5), Drum(18),
  Ticks(6), Drum(15), Ticks(5), Drum(18), Ticks(6), Drum(15), Beat(8, 7, 7), Drum(15),
  Beat(8, 7, 2), Drum(15), Stop(2),
};
static const SoundEvent B27_1[] = {
  Volume(200), Pan(10), Beat(1, 7, 15), Drum(7), Drum(6), Loop(0),
};
static const SoundEvent B28_1[] = {
  Pan(10), Volume(255), Beat(2, 7, 15), Drum(1), Beat(8, 7, 13), Drum(13), Ticks(1),
  Drum(8), Drum(7), Drum(4), InstrumentSlot(9), Beat(12, 7, 15), Note(36),
  Slide(2, 10, 12), Stop(2),
};
static const SoundEvent B29_1[] = {
  Volume(255), Pan(10), Beat(4, 7, 15), Drum(2), Ticks(2), Drum(1), Beat(1, 7, 9),
  Drum(12), Beat(1, 7, 11), Drum(11), Beat(1, 7, 13), Drum(10), Fade(24, 0), Drum(9),
  Drum(8), Drum(7), Drum(6), Drum(5), Drum(4), Stop(2),
};
static const SoundEvent B30_1[] = {
  Pan(10), Volume(220), Beat(1, 7, 15), Drum(3), Drum(4), Drum(5), Drum(6), Drum(7),
  Drum(8), Drum(9), Drum(10), Drum(11), Drum(12), Drum(13), Drum(14), Drum(15), Drum(16),
  Drum(17), Drum(18), Drum(4), Ticks(79), Drum(5), Fade(192, 0), Ticks(96), Tie, Tie,
  Stop(2),
};
static const SoundEvent B31_1[] = {
  InstrumentSlot(10), Volume(255), Pan(10), Beat(4, 7, 15), Note(48), Ticks(14), Note(24),
  Stop(1),
};
static const SoundEvent B31_2[] = {
  Volume(255), Pan(10), Beat(3, 7, 15), Drum(1), Ticks(1), Drum(10), Drum(6), Drum(6),
  Drum(6), Ticks(11), Rest, Stop(1),
};
static const SoundEvent B32_1[] = {
  Volume(220), Pan(10), Beat(3, 7, 15), Drum(13), Ticks(5), Rest, Ticks(1), Drum(13),
  Drum(17), Drum(16), Drum(15), Drum(14), Drum(13), Drum(12), Drum(11), Fade(40, 0),
  Ticks(35), Drum(12), Ticks(24), Rest, Rest, Ticks(4), Rest, Stop(1),
};
static const SoundEvent B32_2[] = {
  InstrumentSlot(10), Pan(10), Volume(255), Ticks(13), Rest, Fade(50, 0), Beat(20, 7, 15),
  Note(24), Volume(70), Fade(70, 0), Ticks(70), Drum(15), Stop(1),
};
static const SoundEvent B33_1[] = {
  Volume(200), Pan(10), Beat(3, 7, 15), Drum(13), Ticks(5), Rest, Ticks(1), Drum(13),
  Drum(17), Drum(13), Drum(17), Fade(10, 0), Drum(13), Drum(17), Drum(13), Drum(17),
  Drum(14), Drum(13), Ticks(25), Rest, Stop(1),
};
static const SoundEvent B33_2[] = {
  InstrumentSlot(10), Pan(10), Volume(255), Ticks(13), Rest, Fade(30, 0), Beat(30, 7, 15),
  Note(24), Stop(1),
};
static const SoundEvent B34_1[] = {
  Volume(255), Pan(10), Beat(3, 7, 15), Drum(1), Ticks(5), Drum(7), Ticks(2), Drum(9),
  Drum(8), Drum(7), Drum(6), Stop(2),
};
static const SoundEvent B37_1[] = {
  InstrumentSlot(7), Volume(200), Pan(12), Beat(8, 2, 15), Note(60), Stop(2),
};
static const SoundEvent B38_1[] = {
  InstrumentSlot(7), Volume(230), Pan(12), Vibrato(2, 70, 70), Beat(3, 7, 15), Note(36),
  Ticks(20), Note(36), Slide(1, 2, 24), Stop(1),
};
static const SoundEvent B38_2[] = {
  InstrumentSlot(7), Volume(200), Pan(8), Vibrato(2, 70, 70), Beat(3, 7, 15), Note(37),
  Ticks(20), Note(37), Slide(1, 2, 25), Stop(1),
};
static const SoundEvent B41_1[] = {
  Volume(230), Pan(10), Beat(2, 7, 15), Drum(6), Drum(8), Drum(12), Ticks(12), Drum(16),
  Stop(2),
};
static const SoundEvent B42_1[] = {
  Pan(10), Volume(255), InstrumentSlot(0), Beat(20, 7, 15), Note(60), Slide(2, 18, 36),
  Stop(2),
};
static const SoundEvent B43_1[] = {
  InstrumentSlot(7), Volume(200), Pan(12), Beat(16, 2, 15), Note(55), Stop(2),
};
static const SoundEvent B45_1[] = {
  Volume(255), InstrumentSlot(0), Pan(10), Beat(24, 7, 15), Note(25), Slide(2, 22, 0),
  Note(25), Slide(2, 22, 0), Note(25), Slide(2, 22, 0), Note(25), Slide(2, 22, 0),
  Note(25), Slide(2, 22, 0), Note(25), Slide(2, 22, 0), Note(25), Slide(2, 22, 0),
  Note(25), Slide(2, 22, 0), Note(25), Slide(2, 22, 0), Stop(2),
};
static const SoundEvent B46_1[] = {
  InstrumentSlot(9), Volume(255), Pan(10), Beat(48, 7, 15), Note(45), Slide(2, 46, 57),
  Note(45), Slide(2, 46, 57), Ticks(40), Note(45), Slide(2, 38, 57), Ticks(32), Note(45),
  Slide(2, 30, 57), Ticks(24), Note(45), Slide(2, 22, 57), Ticks(20), Note(45),
  Slide(2, 18, 57), Ticks(16), Note(45), Slide(2, 14, 57), Ticks(14), Note(45),
  Slide(2, 12, 57), Ticks(12), Note(45), Slide(2, 10, 57), Ticks(10), Note(45),
  Slide(2, 8, 57), Note(45), Slide(2, 8, 57), Note(45), Slide(2, 8, 57), Note(45),
  Slide(2, 8, 57), Note(45), Slide(2, 8, 57), Note(45), Slide(2, 8, 57), Note(45),
  Slide(2, 8, 57), Note(45), Slide(2, 8, 57), Note(45), Slide(2, 8, 57), Note(45),
  Slide(2, 8, 57), Note(45), Slide(2, 8, 57), Note(45), Slide(2, 8, 57), Note(45),
  Slide(2, 8, 57), Note(45), Slide(2, 8, 57), Note(45), Slide(2, 8, 57), Note(45),
  Slide(2, 8, 57), Note(45), Slide(2, 8, 57), Note(45), Slide(2, 8, 57), Note(45),
  Slide(2, 8, 57), Note(45), Slide(2, 8, 57), Note(45), Slide(2, 8, 57), Note(45),
  Slide(2, 8, 57), Note(45), Slide(2, 8, 57), Note(45), Slide(2, 8, 57), Note(45),
  Slide(2, 8, 57), Note(45), Slide(2, 8, 57), Note(45), Slide(2, 8, 57), Note(45),
  Slide(2, 8, 57), Note(45), Slide(2, 8, 57), Note(45), Slide(2, 8, 57), Stop(2),
};
static const SoundEvent B47_1[] = {
  InstrumentSlot(9), Volume(255), Ticks(8), Rest, Beat(96, 6, 15), Note(62),
  Slide(2, 94, 2), Tie, Fade(192, 0), Tie, Tie, Stop(1),
};
static const SoundEvent B47_2[] = {
  Pan(10), Volume(255), Beat(1, 6, 13), Drum(10), Drum(11), Drum(12), Drum(13), Drum(14),
  Drum(15), Drum(16), Drum(17), Beat(1, 7, 15), Drum(18), Drum(17), Drum(16), Drum(15),
  Drum(14), Drum(13), Drum(12), Drum(11), Drum(10), Drum(9), Drum(8), Drum(7), Drum(6),
  Drum(5), Drum(12), Drum(11), Drum(10), Drum(9), Drum(8), Drum(7), Drum(6), Drum(5),
  Drum(4), Drum(3), Ticks(72), Drum(5), Ticks(96), Tie, Fade(192, 0), Tie, Tie, Stop(1),
};
static const SoundEvent B05_1[] = {
  InstrumentSlot(7), Volume(255), Pan(12), Beat(4, 6, 15), Note(23), Slide(0, 4, 11),
  Note(24), Slide(0, 4, 12), Note(26), Slide(0, 4, 14), Note(28), Slide(0, 4, 16),
  Note(29), Note(31), Note(33), Note(35), Ticks(5), Rest, Stop(1),
};
static const SoundEvent B05_2[] = {
  InstrumentSlot(7), Volume(170), Pan(5), Ticks(5), Rest, Beat(4, 6, 15), Note(23),
  Slide(0, 4, 11), Note(24), Slide(0, 4, 12), Note(26), Slide(0, 4, 14), Note(28),
  Slide(0, 4, 16), Note(29), Note(31), Note(33), Note(35), Stop(1),
};
static const SoundEvent B49_1[] = {
  InstrumentSlot(9), Volume(255), Beat(20, 6, 15), Note(62), Ticks(76), Note(62),
  Slide(2, 90, 2), Beat(1, 7, 15), Note(12), Loop(7),
};
static const SoundEvent B49_2[] = {
  Pan(10), Volume(255), Beat(1, 7, 15), Drum(18), Drum(17), Drum(16), Drum(15), Drum(14),
  Drum(13), Drum(12), Drum(11), Drum(10), Drum(9), Drum(8), Drum(7), Drum(6), Drum(5),
  Drum(4), Drum(3), Drum(3), Drum(3), Ticks(78), Drum(5), Beat(1, 7, 15), Drum(5),
  Loop(23),
};
static const SoundEvent B48_1[] = {
  InstrumentSlot(9), Volume(255), Beat(20, 6, 13), Note(57), Slide(2, 18, 33), Ticks(76),
  Note(62), Slide(2, 90, 2), Fade(96, 0), Ticks(96), Tie, Stop(1),
};
static const SoundEvent B09_1[] = {
  Volume(255), Pan(10), InstrumentSlot(9), Tremolo(2, 50, 80), Beat(127, 7, 15), Note(58),
  Tie, Tie, Stop(1),
};
static const SoundEvent B09_2[] = {
  Volume(120), Pan(10), Beat(1, 7, 15), Drum(12), Drum(13), Drum(14), Drum(15), Drum(16),
  Drum(17), Drum(18), Drum(17), Drum(16), Drum(15), Drum(14), Drum(13), Drum(12),
  Drum(11), Drum(10), Drum(9), Ticks(111), Drum(7), Ticks(127), Tie, Tie, Stop(1),
};
static const SoundEvent B13_1[] = {
  InstrumentSlot(9), Volume(255), Pan(10), Beat(4, 0, 15), Note(69), Note(69), Note(69),
  Beat(16, 7, 15), Note(69), Slide(0, 16, 21), Stop(2),
};
static const SoundEvent B15_1[] = {
  Volume(220), InstrumentSlot(3), Pan(10), Beat(4, 6, 13), Note(49), Note(51), Note(54),
  Beat(4, 6, 7), Note(54), Stop(1),
};
static const SoundEvent B15_2[] = {
  Volume(220), InstrumentSlot(3), Pan(5), Ticks(8), Rest, Beat(4, 6, 13), Note(46),
  Beat(4, 6, 7), Note(46), Stop(0),
};
static const SoundEvent B15_3[] = {
  Volume(220), InstrumentSlot(3), Pan(15), Ticks(8), Rest, Beat(4, 6, 13), Note(49),
  Beat(4, 6, 7), Note(49), Stop(1),
};
static const SoundEvent B50_1[] = {
  Volume(255), Pan(10), InstrumentSlot(9), Beat(2, 6, 15), Note(54), Note(60), Loop(0),
};
static const SoundPart layoutB[] = {
  { 1, A01_1, COUNT(A01_1)},
  { 2, A02_1, COUNT(A02_1)},
  { 3, B03_1, COUNT(B03_1)},
  { 3, B03_2, COUNT(B03_2)},
  { 4, B04_1, COUNT(B04_1)},
  { 6, B06_1, COUNT(B06_1)},
  { 7, B07_1, COUNT(B07_1)},
  { 8, B08_1, COUNT(B08_1)},
  { 8, B08_2, COUNT(B08_2)},
  {10, B10_1, COUNT(B10_1)},
  {10, B10_1, COUNT(B10_1)},
  {11, B11_1, COUNT(B11_1)},
  {12, B12_1, COUNT(B12_1)},
  { 0, Unused, COUNT(Unused)},
  {14, B14_1, COUNT(B14_1)},
  {16, B16_1, COUNT(B16_1)},
  {16, B16_2, COUNT(B16_2)},
  {17, B17_1, COUNT(B17_1)},
  {17, A07_2, COUNT(A07_2)},
  {18, B18_1, COUNT(B18_1)},
  {20, B20_1, COUNT(B20_1)},
  {20, B20_2, COUNT(B20_2)},
  {21, A14_2, COUNT(A14_2)},
  {22, B22_1, COUNT(B22_1)},
  {22, B22_2, COUNT(B22_2)},
  {24, B24_1, COUNT(B24_1)},
  {27, B27_1, COUNT(B27_1)},
  {28, B28_1, COUNT(B28_1)},
  {29, B29_1, COUNT(B29_1)},
  {30, B30_1, COUNT(B30_1)},
  {31, B31_1, COUNT(B31_1)},
  {31, B31_2, COUNT(B31_2)},
  {32, B32_1, COUNT(B32_1)},
  {32, B32_2, COUNT(B32_2)},
  {33, B33_1, COUNT(B33_1)},
  {33, B33_2, COUNT(B33_2)},
  {34, B34_1, COUNT(B34_1)},
  {35, A09_1, COUNT(A09_1)},
  {35, A09_2, COUNT(A09_2)},
  {37, B37_1, COUNT(B37_1)},
  {38, B38_1, COUNT(B38_1)},
  {38, B38_2, COUNT(B38_2)},
  {41, B41_1, COUNT(B41_1)},
  {42, B42_1, COUNT(B42_1)},
  {43, B43_1, COUNT(B43_1)},
  {44, A15_1, COUNT(A15_1)},
  {44, A15_2, COUNT(A15_2)},
  {45, B45_1, COUNT(B45_1)},
  {46, B46_1, COUNT(B46_1)},
  {47, B47_1, COUNT(B47_1)},
  {47, B47_2, COUNT(B47_2)},
  { 5, B05_1, COUNT(B05_1)},
  { 5, B05_2, COUNT(B05_2)},
  {49, B49_1, COUNT(B49_1)},
  {49, B49_2, COUNT(B49_2)},
  {48, B48_1, COUNT(B48_1)},
  {48, A14_2, COUNT(A14_2)},
  { 9, B09_1, COUNT(B09_1)},
  { 9, B09_2, COUNT(B09_2)},
  {13, B13_1, COUNT(B13_1)},
  {15, B15_1, COUNT(B15_1)},
  {15, B15_2, COUNT(B15_2)},
  {15, B15_3, COUNT(B15_3)},
  {50, B50_1, COUNT(B50_1)},
};

const SoundBank effect_banks[SAMPLE_BANKS] = {
  {layoutA, COUNT(layoutA), 18},
  {layoutB, COUNT(layoutB), 50}
};

/* The driver indexes a table of pointers, not a packed sequence of
 * zero-delimited scores. Three pairs share lists in the battle bank. */
unsigned effect_score(unsigned bank, unsigned cue) {
  if(bank >= SAMPLE_BANKS || cue > effect_banks[bank].lastCue) return 0;
  if(bank && (cue == 26 || cue == 36 || cue == 39)) return cue-1;
  return cue;
}

const SoundPart *effect_part(unsigned bank, unsigned cue, unsigned voice) {
  cue = effect_score(bank,cue);
  if(!cue) return NULL;
  /* Command 21 reserves voice 7 and plays its only part on voice 6. */
  if(bank && cue == 21) {
    if(!voice) return NULL;
    voice--;
  }
  const SoundBank *score = &effect_banks[bank];
  for(size_t i = 0; i < score->count; i++) {
    const SoundPart *part = score->parts+i;
    if(part->cue == cue && voice-- == 0) return part;
  }
  return NULL;
}

const SoundEvent *next_effect_event(EffectCursor *cursor, uint32_t *start) {
  const SoundPart *part = cursor->part;
  if(!part) return NULL;
  /* At most one pass through the part without a playable event. */
  for(size_t step = 0; step < part->count && cursor->next < part->count; step++) {
    const SoundEvent *event = part->events+cursor->next++;
    switch(event->action) {
      case SOUND_LOOP:
        cursor->next = event->a;
        continue;
      case SOUND_STOP:
        cursor->next = part->count;
        return NULL;
      case SOUND_BEAT:
        cursor->gate = event->b;
        cursor->velocity = event->c;
        cursor->duration = event->a;
        continue;
      case SOUND_TICKS:
        cursor->duration = event->a;
        continue;
      case SOUND_SLIDE:
        /* A slide follows its note in the score, but starts with it. */
        *start = cursor->tick-cursor->duration;
        return event;
      case SOUND_NOTE:
      case SOUND_DRUM:
      case SOUND_REST:
      case SOUND_TIE:
        *start = cursor->tick;
        cursor->tick += cursor->duration;
        return event;
      default:
        *start = cursor->tick;
        return event;
    }
  }
  return NULL;
}
