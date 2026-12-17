/* Song A01 */
static const SongStep orderA01[] = {
  Play(0), Play(1), Play(1), Play(2), Play(3), Play(4), Play(5), Repeat(255, 4),
};
static const Phrase phrasesA01[] = {
  { /* Phrase 0 */
    [0] = Voice(
      DrumBase(11), Echo(255, 60, 70), EchoDelay(2, 25, 1), MasterVolume(210), Volume(255),
      Tempo(31), Pan(10), Beat(1, 7, 15), Drum(1), Ticks(5), Drum(2), Ticks(18), Drum(2),
      Ticks(12), Drum(1), Ticks(1), Drum(1), Ticks(5), Drum(2), Ticks(18), Drum(2), Ticks(12),
      Drum(1), Ticks(1), Drum(1), Ticks(5), Drum(2), Ticks(6), Drum(2), Drum(2), Drum(2),
      EndPhrase),
    [1] = Voice(
      InstrumentSlot(2), Pan(10), Volume(255), Ticks(48), Rest, Beat(12, 7, 15), Note(17),
      Note(19), Note(21), Note(24)),
    [2] = Voice(
      InstrumentSlot(7), Pan(6), Volume(200), Ticks(48), Rest, Beat(12, 6, 13), Note(17),
      Note(19), Note(21), Note(24)),
    [3] = Voice(
      Volume(200), Pan(11), InstrumentSlot(6), Ticks(12), Rest, Beat(12, 7, 15), Note(33),
      Pan(16), Ticks(24), Note(28), Pan(11), Ticks(12), Note(33), Pan(16), Ticks(36), Note(28)),
  },
  { /* Phrase 1 */
    [0] = Voice(
      Volume(255), Pan(10), Beat(24, 7, 15), Drum(1), Drum(2), Drum(1), Drum(2), Drum(1),
      Drum(2), Ticks(12), Drum(1), InstrumentSlot(6), Volume(200), Pan(11), Note(33), Pan(16),
      Note(28), Volume(255), Pan(10), Drum(1), Ticks(24), Rest, Drum(2), Drum(1), Drum(2),
      Drum(1), Ticks(18), Drum(2), Beat(6, 7, 9), Drum(2), Beat(12, 7, 15), Drum(2),
      InstrumentSlot(6), Volume(200), Pan(4), Note(36), Pan(11), Note(33), Pan(16), Note(28),
      EndPhrase),
    [1] = Voice(
      Beat(12, 4, 15), Note(24), Note(24), Note(24), Note(24), Note(24), Note(24), Note(24),
      Note(24), Note(24), Note(24), Note(24), Note(24), Note(24), Note(24), Note(23), Note(22),
      Tie, Note(22), Note(22), Note(22), Note(22), Note(22), Note(22), Note(22), Note(22),
      Note(22), Note(34), Note(22), Note(29), Note(22), Note(34), Note(22)),
    [2] = Voice(
      Beat(96, 7, 13), Note(24), Ticks(72), Tie, Ticks(12), Note(23), Note(22), Ticks(96), Tie,
      Tie),
    [3] = Voice(
      InstrumentSlot(7), Volume(190), Pan(4), Ticks(24), Rest, Beat(36, 2, 13), Note(40),
      Note(41), Note(38), Beat(24, 3, 13), Note(40), Beat(12, 2, 13), Note(40), Note(39),
      Beat(12, 6, 13), Note(38), Ticks(96), Tie, Tie),
    [4] = Voice(
      InstrumentSlot(7), Volume(190), Pan(16), Tune(20), Ticks(24), Rest, Beat(36, 2, 13),
      Note(36), Note(36), Note(36), Beat(24, 3, 13), Note(36), Beat(12, 2, 13), Note(36),
      Note(35), Beat(12, 6, 13), Note(34), Ticks(96), Tie, Tie),
    [5] = Voice(
      Ticks(96), Rest, Volume(150), Pan(1), Ticks(84), Rest, Fade(96, 0), Beat(12, 7, 5),
      Drum(17), Ticks(96), Tie, InstrumentSlot(8), Pan(14), Volume(180), Ticks(11), Rest,
      Beat(1, 7, 15), Note(58), Ticks(24), Note(46), Slide(12, 2, 58), Beat(24, 7, 11), Note(46),
      Slide(12, 2, 58), Beat(24, 7, 7), Note(46), Slide(12, 2, 58), Beat(12, 7, 3), Note(46)),
    [6] = Voice(
      Volume(150), Pan(19), Fade(96, 0), Beat(96, 7, 5), Drum(17), InstrumentSlot(3), Pan(5),
      Rest, Fade(96, 150), Beat(6, 6, 13), Note(34), Note(46), Note(34), Note(46), Note(34),
      Note(46), Note(34), Note(46), Note(34), Note(46), Note(34), Note(46), Note(34), Note(46),
      Note(34), Note(46), Note(34), Note(46), Note(34), Note(46), Note(34), Note(46), Note(34),
      Note(46), Note(34), Note(46), Note(34), Note(46), Note(34), Note(46), Note(34), Note(46)),
    [7] = Voice(
      Pan(2), Volume(150), Ticks(24), Rest, Beat(12, 0, 11), Drum(0), Beat(12, 0, 7), Drum(0),
      Beat(12, 0, 13), Drum(0), Beat(12, 0, 9), Drum(0), Beat(12, 0, 15), Drum(0),
      Beat(12, 0, 11), Drum(0), Beat(12, 0, 9), Drum(0), Beat(12, 0, 5), Drum(0),
      Beat(12, 0, 11), Drum(0), Beat(60, 7, 15), Drum(0), Ticks(24), Rest, Drum(0), Drum(0),
      Drum(0), Drum(0), Ticks(72), Drum(0)),
  },
  { /* Phrase 2 */
    [0] = Voice(
      Volume(255), Pan(10), Beat(24, 7, 15), Drum(1), Drum(1), Drum(1), Drum(1), Drum(1),
      Drum(1), Ticks(12), Drum(1), Drum(2), Drum(2), Drum(1), Ticks(24), Rest, Drum(1), Drum(1),
      Drum(1), Ticks(1), Drum(1), Ticks(5), Drum(2), Ticks(18), Drum(2), Ticks(12), Drum(1),
      Ticks(1), Drum(1), Ticks(5), Drum(2), Ticks(18), Drum(2), Ticks(12), Drum(1), Ticks(1),
      Drum(1), Ticks(5), Drum(2), Ticks(6), Drum(2), Drum(2), Drum(2), EndPhrase),
    [1] = Voice(
      Beat(96, 7, 15), Note(12), Tie, Tie, Ticks(48), Rest, Beat(12, 6, 15), Note(12), Note(19),
      Note(24), Ticks(6), Note(16), Note(12)),
    [2] = Voice(
      InstrumentSlot(7), Volume(180), Tune(20), Vibrato(14, 20, 50), Ticks(8), Rest,
      Beat(96, 7, 15), Note(24), Tie, Slide(48, 48, 36), Tie, Slide(48, 48, 48), Fade(96, 40),
      Ticks(88), Tie, VibratoOff),
    [3] = Voice(
      Volume(160), Pan(19), Fade(96, 0), Beat(96, 7, 5), Drum(17), Volume(160), Pan(1),
      Ticks(84), Rest, Fade(96, 0), Ticks(12), Drum(17), Ticks(96), Tie, Rest),
    [4] = Voice(
      Pan(10), InstrumentSlot(7), Volume(180), Beat(96, 7, 15), Note(24), Tie, Tie,
      Slide(48, 48, 36), Fade(96, 40), Tie),
    [5] = Voice(
      InstrumentSlot(7), Volume(200), Beat(96, 7, 15), Note(24), Tie, Slide(48, 48, 36), Tie,
      Slide(48, 48, 48), Fade(96, 40), Tie),
    [6] = Voice(
      Volume(200), Pan(11), InstrumentSlot(6), Ticks(96), Rest, Rest, Rest, Ticks(12), Rest,
      Beat(12, 7, 15), Note(33), Pan(16), Ticks(24), Note(28), Pan(11), Ticks(12), Note(33),
      Pan(16), Ticks(36), Note(28)),
    [7] = Voice(
      Ticks(24), Rest, Beat(48, 7, 13), Drum(0), Ticks(24), Drum(0), Rest, Ticks(72), Drum(0),
      Ticks(24), Rest, Ticks(48), Drum(0), Ticks(24), Drum(0), Rest, Ticks(48), Drum(0),
      Ticks(24), Drum(0)),
  },
  { /* Phrase 3 */
    [0] = Voice(
      Beat(24, 7, 15), Drum(1), Drum(2), Drum(1), Drum(2), Drum(1), Drum(2), Ticks(12), Drum(1),
      Drum(1), Drum(2), Drum(1), Ticks(24), Rest, Drum(2), Drum(1), Drum(2), Drum(1), Drum(2),
      Ticks(12), Drum(1), Drum(1), Drum(2), Drum(1), Ticks(24), Rest, Drum(2), Drum(1), Drum(2),
      Drum(1), Drum(2), Ticks(12), Drum(1), Drum(1), Drum(2), Drum(1), Ticks(24), Rest, Drum(2),
      Drum(1), Drum(2), Drum(1), Drum(2), Ticks(12), Drum(1), Drum(1), Drum(2), Drum(2),
      EndPhrase),
    [1] = Voice(
      Beat(12, 4, 15), Note(24), Note(24), Note(24), Note(24), Note(24), Note(24), Note(24),
      Note(24), Note(24), Note(24), Note(24), Note(24), Note(24), Note(24), Note(25), Note(26),
      Beat(12, 7, 15), Tie, Beat(12, 4, 15), Note(26), Note(26), Note(26), Note(26), Note(26),
      Note(26), Note(26), Note(26), Note(26), Note(26), Note(26), Note(26), Note(26), Note(28),
      Note(29), Beat(12, 7, 15), Tie, Beat(12, 4, 15), Note(29), Note(29), Note(29), Note(29),
      Note(29), Note(29), Note(29), Note(29), Note(29), Note(29), Note(29), Note(29), Note(28),
      Note(26), Note(24), Beat(12, 7, 15), Tie, Beat(12, 4, 15), Note(24), Note(24), Note(24),
      Note(24), Note(24), Note(24), Note(24), Note(24), Note(24), Note(31), Note(24), Note(24),
      Note(24), Note(31), Note(24)),
    [2] = Voice(
      Volume(170), InstrumentSlot(0), Pan(13), Ticks(24), Rest, Beat(24, 6, 13), Note(50),
      Slide(4, 2, 52), Note(55), Note(60), Ticks(48), Note(59), Ticks(12), Note(57), Ticks(24),
      Note(55), Ticks(12), Note(54), Ticks(60), Tie, Ticks(12), Note(54), Note(52), Note(50),
      Slide(72, 24, 48), Ticks(96), Tie, Ticks(24), Rest, Note(52), Slide(2, 2, 53), Note(53),
      Note(55), Ticks(48), Note(57), Ticks(12), Note(55), Ticks(24), Note(53), Ticks(12),
      Note(52), Ticks(96), Tie, Fade(96, 0), Tie),
    [3] = Voice(
      InstrumentSlot(7), Pan(4), Volume(150), Ticks(24), Rest, Beat(36, 2, 13), Note(43),
      Note(43), Note(43), Beat(24, 3, 13), Note(43), Beat(36, 5, 13), Note(43), Ticks(24), Rest,
      Beat(36, 2, 13), Note(45), Note(45), Note(45), Beat(24, 3, 13), Note(45), Beat(36, 5, 13),
      Note(45), Ticks(24), Rest, Beat(36, 2, 13), Note(45), Note(45), Note(45), Beat(24, 3, 13),
      Note(45), Beat(36, 5, 13), Note(45), Ticks(24), Rest, Beat(36, 2, 13), Note(43), Note(43),
      Note(43), Beat(24, 3, 13), Note(43), Beat(36, 5, 13), Note(43)),
    [4] = Voice(
      Pan(16), Volume(150), Ticks(24), Rest, Beat(36, 2, 13), Note(40), Note(41), Note(38),
      Beat(24, 3, 13), Note(40), Beat(36, 5, 13), Note(40), Ticks(24), Rest, Beat(36, 2, 13),
      Note(42), Note(42), Beat(24, 3, 13), Note(42), Beat(36, 5, 13), Note(42), Note(42),
      Ticks(24), Rest, Beat(36, 2, 13), Note(41), Note(41), Note(41), Beat(24, 3, 13), Note(41),
      Beat(36, 5, 13), Note(41), Ticks(24), Rest, Beat(36, 2, 13), Note(40), Note(41), Note(38),
      Beat(24, 3, 13), Note(40), Beat(36, 5, 13), Note(40)),
    [5] = Voice(
      Volume(150), Pan(19), Fade(96, 0), Beat(96, 7, 5), Drum(17), Rest, InstrumentSlot(8),
      Pan(14), Volume(200), Rest, Ticks(11), Rest, Beat(1, 7, 15), Note(50), Ticks(24), Note(38),
      Slide(12, 2, 50), Beat(24, 7, 11), Note(38), Slide(12, 2, 50), Beat(24, 7, 7), Note(38),
      Slide(12, 2, 50), Beat(12, 7, 3), Note(38), Ticks(96), Rest, Volume(0), Rest,
      Vibrato(2, 90, 90), Fade(60, 200), Beat(96, 7, 13), Note(48), VibratoOff, Beat(12, 6, 13),
      Note(48), Slide(2, 4, 53), Note(52), Note(50), Ticks(60), Note(52), VibratoOff),
    [6] = Voice(
      Volume(130), InstrumentSlot(0), Pan(7), Tune(20), Ticks(34), Rest, Beat(24, 6, 13),
      Note(50), Slide(4, 2, 52), Note(55), Note(60), Ticks(48), Note(59), Ticks(12), Note(57),
      Ticks(24), Note(55), Ticks(12), Note(54), Ticks(60), Tie, Ticks(12), Note(54), Note(52),
      Note(50), Slide(60, 36, 48), Ticks(96), Tie, Ticks(24), Rest, Note(52), Slide(2, 2, 53),
      Note(53), Note(55), Ticks(48), Note(57), Ticks(12), Note(55), Ticks(24), Note(53),
      Ticks(12), Note(52), Ticks(96), Tie, Fade(96, 0), Ticks(86), Tie),
    [7] = Voice(
      Volume(150), Pan(2), Ticks(24), Rest, Beat(12, 0, 13), Drum(0), Beat(12, 0, 9), Drum(0),
      Beat(12, 0, 11), Drum(0), Beat(12, 0, 7), Drum(0), Beat(12, 0, 15), Drum(0),
      Beat(12, 0, 11), Drum(0), Beat(12, 1, 7), Drum(0), Beat(12, 0, 5), Drum(0),
      Beat(12, 0, 13), Drum(0), Beat(12, 0, 9), Drum(0), Beat(12, 0, 11), Drum(0),
      Beat(12, 0, 7), Drum(0), Beat(12, 0, 15), Drum(0), Beat(12, 7, 11), Drum(0), Tie,
      Beat(12, 0, 5), Drum(0), Beat(12, 0, 13), Drum(0), Beat(12, 0, 9), Drum(0),
      Beat(12, 0, 11), Drum(0), Beat(12, 0, 7), Drum(0), Beat(12, 0, 15), Drum(0),
      Beat(12, 0, 11), Drum(0), Beat(12, 1, 7), Drum(0), Beat(12, 0, 5), Drum(0),
      Beat(12, 0, 13), Drum(0), Beat(12, 0, 9), Drum(0), Beat(12, 0, 11), Drum(0),
      Beat(12, 0, 7), Drum(0), Beat(12, 0, 15), Drum(0), Beat(12, 7, 11), Drum(0), Tie,
      Beat(12, 1, 5), Drum(0), Beat(12, 0, 13), Drum(0), Beat(12, 0, 9), Drum(0),
      Beat(12, 0, 11), Drum(0), Beat(12, 0, 7), Drum(0), Beat(12, 0, 15), Drum(0),
      Beat(12, 0, 11), Drum(0), Beat(12, 1, 7), Drum(0), Beat(12, 0, 5), Drum(0),
      Beat(12, 0, 13), Drum(0), Beat(12, 0, 9), Drum(0), Beat(12, 0, 11), Drum(0),
      Beat(12, 0, 7), Drum(0), Beat(12, 0, 15), Drum(0), Beat(12, 7, 11), Drum(0), Tie,
      Beat(12, 0, 5), Drum(0), Beat(12, 0, 13), Drum(0), Beat(12, 0, 9), Drum(0),
      Beat(12, 0, 11), Drum(0), Beat(12, 0, 7), Drum(0), Beat(12, 0, 15), Drum(0),
      Beat(12, 0, 11), Drum(0), Beat(12, 1, 7), Drum(0), Beat(12, 0, 5), Drum(0),
      Beat(12, 0, 13), Drum(0), Beat(12, 0, 9), Drum(0), Beat(12, 0, 11), Drum(0),
      Beat(18, 7, 15), Drum(0), Volume(255), Drum(2)),
  },
  { /* Phrase 4 */
    [0] = Voice(
      Beat(24, 7, 15), Drum(1), Drum(2), Drum(1), Drum(2), Drum(1), Drum(2), Ticks(12), Drum(1),
      Drum(1), Drum(2), Drum(1), Ticks(24), Rest, Drum(2), Drum(1), Drum(2), Drum(1), Drum(2),
      Ticks(12), Drum(1), Drum(1), Drum(2), Drum(1), Ticks(24), Rest, Drum(2), Drum(1), Drum(2),
      Drum(1), Drum(2), Ticks(12), Drum(1), Drum(1), Drum(2), Drum(1), Ticks(24), Rest, Drum(2),
      Drum(1), Drum(2), Drum(1), Ticks(18), Drum(2), Beat(6, 7, 9), Drum(2), Beat(1, 7, 15),
      Drum(1), Ticks(23), Drum(2), Ticks(24), Drum(1), EndPhrase),
    [1] = Voice(
      Beat(12, 4, 15), Note(24), Note(24), Note(24), Note(24), Note(24), Note(24), Note(24),
      Note(24), Note(24), Note(24), Note(24), Note(24), Note(24), Note(24), Note(25), Note(26),
      Beat(12, 7, 15), Tie, Beat(12, 4, 15), Note(26), Note(26), Note(26), Note(26), Note(26),
      Note(26), Note(26), Note(26), Note(26), Note(26), Note(26), Note(26), Note(26), Note(28),
      Note(29), Beat(12, 7, 15), Tie, Beat(12, 4, 15), Note(29), Note(29), Note(29), Note(29),
      Note(29), Note(29), Note(29), Note(29), Note(29), Note(29), Note(29), Note(29), Note(28),
      Note(26), Note(24), Beat(12, 7, 15), Tie, Beat(12, 4, 15), Note(24), Note(24), Note(24),
      Note(24), Note(24), Note(24), Note(24), Note(36), Note(24), Note(31), Note(24), Note(24),
      Note(24), Note(24), Note(24)),
    [2] = Voice(
      Volume(170), Ticks(24), Rest, Beat(24, 6, 13), Note(50), Slide(4, 2, 52), Note(55),
      Note(60), Ticks(48), Note(59), Ticks(12), Note(57), Ticks(24), Note(55), Ticks(12),
      Note(54), Ticks(60), Tie, Ticks(12), Note(54), Note(52), Note(50), Slide(72, 24, 48),
      Ticks(96), Tie, Ticks(24), Rest, Note(52), Slide(2, 2, 53), Note(53), Note(55), Ticks(60),
      Note(57), Ticks(36), Note(60), Slide(2, 4, 62), Ticks(96), Note(60), Fade(96, 0), Tie),
    [3] = Voice(
      InstrumentSlot(7), Pan(4), Volume(150), Ticks(24), Rest, Beat(36, 2, 13), Note(43),
      Note(43), Note(43), Beat(24, 3, 13), Note(43), Beat(36, 5, 13), Note(43), Ticks(24), Rest,
      Beat(36, 2, 13), Note(45), Note(45), Note(45), Beat(24, 3, 13), Note(45), Beat(36, 5, 13),
      Note(45), Ticks(24), Rest, Beat(36, 2, 13), Note(45), Note(45), Note(45), Beat(24, 3, 13),
      Note(45), Beat(36, 5, 13), Note(45), Ticks(24), Rest, Beat(36, 2, 13), Note(43), Note(43),
      Note(43), Beat(24, 3, 13), Note(43), Beat(36, 5, 13), Note(43)),
    [4] = Voice(
      Pan(16), Volume(150), Ticks(24), Rest, Beat(36, 2, 13), Note(40), Note(41), Note(38),
      Beat(24, 3, 13), Note(40), Beat(36, 5, 13), Note(40), Ticks(24), Rest, Beat(36, 2, 13),
      Note(42), Note(42), Beat(24, 3, 13), Note(42), Beat(36, 5, 13), Note(42), Note(42),
      Ticks(24), Rest, Beat(36, 2, 13), Note(41), Note(41), Note(41), Beat(24, 3, 13), Note(41),
      Beat(36, 5, 13), Note(41), Ticks(24), Rest, Beat(36, 2, 13), Note(40), Note(41), Note(38),
      Beat(24, 3, 13), Note(40), Beat(36, 5, 13), Note(40)),
    [5] = Voice(
      Fade(192, 0), Beat(96, 7, 13), Note(36), VibratoOff, Tie, Volume(200), Rest, Ticks(11),
      Rest, Beat(1, 7, 15), Note(50), Ticks(24), Note(38), Slide(12, 2, 50), Beat(24, 7, 11),
      Note(38), Slide(12, 2, 50), Beat(24, 7, 7), Note(38), Slide(12, 2, 50), Beat(12, 7, 3),
      Note(38), Ticks(96), Rest, Volume(0), Rest, Fade(142, 200), Beat(6, 7, 13), Note(48),
      Note(48), Note(48), Note(48), Note(48), Note(48), Note(48), Note(48), Note(48), Note(48),
      Note(48), Note(48), Note(48), Note(48), Note(48), Note(48), Note(48), Note(48), Note(48),
      Note(48), Note(48), Note(48), Note(48), Note(48), Note(48), Note(48), Note(48), Note(48),
      Note(48), Note(48), Note(48), Note(48)),
    [6] = Voice(
      Volume(130), Ticks(34), Rest, Beat(24, 6, 13), Note(50), Slide(4, 2, 52), Note(55),
      Note(60), Ticks(48), Note(59), Ticks(12), Note(57), Ticks(24), Note(55), Ticks(12),
      Note(54), Ticks(60), Tie, Ticks(12), Note(54), Note(52), Note(50), Slide(72, 24, 48),
      Ticks(96), Tie, Ticks(24), Rest, Note(52), Slide(2, 2, 53), Note(53), Note(55), Ticks(60),
      Note(57), Ticks(36), Note(60), Slide(2, 4, 62), Ticks(96), Note(60), Fade(96, 0),
      Ticks(86), Tie),
    [7] = Voice(
      Volume(150), Ticks(24), Rest, Beat(12, 0, 13), Drum(0), Beat(12, 0, 9), Drum(0),
      Beat(12, 0, 11), Drum(0), Beat(12, 0, 7), Drum(0), Beat(12, 0, 15), Drum(0),
      Beat(12, 0, 11), Drum(0), Beat(12, 1, 7), Drum(0), Beat(12, 0, 5), Drum(0),
      Beat(12, 0, 13), Drum(0), Beat(12, 0, 9), Drum(0), Beat(12, 0, 11), Drum(0),
      Beat(12, 0, 7), Drum(0), Beat(12, 0, 15), Drum(0), Beat(12, 7, 11), Drum(0), Tie,
      Beat(12, 0, 5), Drum(0), Beat(12, 0, 13), Drum(0), Beat(12, 0, 9), Drum(0),
      Beat(12, 0, 11), Drum(0), Beat(12, 0, 7), Drum(0), Beat(12, 0, 15), Drum(0),
      Beat(12, 0, 11), Drum(0), Beat(12, 1, 7), Drum(0), Beat(12, 0, 5), Drum(0),
      Beat(12, 0, 13), Drum(0), Beat(12, 0, 9), Drum(0), Beat(12, 0, 11), Drum(0),
      Beat(12, 0, 7), Drum(0), Beat(12, 0, 15), Drum(0), Beat(12, 7, 11), Drum(0), Tie,
      Beat(12, 1, 5), Drum(0), Beat(12, 0, 13), Drum(0), Beat(12, 0, 9), Drum(0),
      Beat(12, 0, 11), Drum(0), Beat(12, 0, 7), Drum(0), Beat(12, 0, 15), Drum(0),
      Beat(12, 0, 11), Drum(0), Beat(12, 1, 7), Drum(0), Beat(12, 0, 5), Drum(0),
      Beat(12, 0, 13), Drum(0), Beat(12, 0, 9), Drum(0), Beat(12, 0, 11), Drum(0),
      Beat(12, 0, 7), Drum(0), Beat(12, 0, 15), Drum(0), Beat(12, 7, 11), Drum(0), Tie,
      Beat(12, 0, 5), Drum(0), Beat(12, 0, 13), Drum(0), Beat(12, 0, 9), Drum(0),
      Beat(12, 0, 11), Drum(0), Beat(12, 0, 7), Drum(0), Beat(12, 0, 15), Drum(0),
      Beat(12, 0, 11), Drum(0), Beat(12, 1, 7), Drum(0), Beat(12, 0, 5), Drum(0),
      Beat(12, 0, 13), Drum(0), Beat(24, 7, 15), Drum(0), Volume(200), Pan(4), InstrumentSlot(6),
      Ticks(12), Note(36), Pan(11), Note(33), Pan(16), Note(28)),
  },
  { /* Phrase 5 */
    [0] = Voice(
      Beat(24, 7, 15), Drum(1), Ticks(12), Drum(2), Drum(1), Drum(2), Drum(1), Drum(2), Drum(1),
      Drum(2), Drum(1), Drum(2), Drum(1), Drum(2), Drum(1), Drum(2), Drum(1), Drum(2), Drum(1),
      Drum(2), Drum(1), Drum(2), Ticks(6), Drum(1), Drum(1), Ticks(12), Drum(2), Drum(1),
      Drum(2), Drum(1), Drum(2), Drum(1), Ticks(36), Drum(2), Ticks(12), Drum(1), Ticks(24),
      Rest, Drum(2), Ticks(12), Drum(1), Drum(1), Drum(2), Drum(1), Ticks(24), Rest, Drum(2),
      Drum(1), Drum(2), Drum(1), Drum(2), Ticks(12), Drum(1), Drum(1), Drum(2), Drum(1),
      Ticks(24), Rest, Drum(2), Drum(1), Drum(1), EndPhrase),
    [1] = Voice(
      Beat(12, 4, 15), Note(21), Note(21), Note(28), Note(21), Note(28), Note(21), Note(21),
      Note(21), Note(20), Note(20), Note(28), Note(20), Note(20), Note(28), Note(20), Note(20),
      Note(19), Note(19), Note(28), Note(19), Note(19), Note(28), Note(19), Note(19), Note(18),
      Note(18), Note(28), Note(18), Note(18), Note(28), Note(18), Beat(12, 7, 15), Note(17), Tie,
      Beat(12, 4, 15), Note(17), Note(24), Note(17), Note(17), Note(24), Note(17), Note(17),
      Note(19), Note(19), Note(26), Note(19), Note(19), Note(26), Note(19), Note(19), Note(24),
      Note(24), Note(24), Note(24), Note(24), Note(24), Note(24), Note(24), Note(24), Note(24),
      Note(24), Note(24), Note(24), Note(24), Note(24), Note(24)),
    [2] = Voice(
      Volume(170), Ticks(24), Rest, Beat(24, 6, 13), Note(55), Slide(2, 4, 57), Note(59),
      Note(60), Note(59), Note(59), Ticks(12), Note(60), Ticks(36), Note(62), Ticks(48),
      Note(64), Ticks(12), Note(62), Ticks(36), Note(60), Ticks(24), Note(62), Note(62),
      Ticks(12), Note(60), Ticks(36), Note(57), Ticks(24), Rest, Note(54), Slide(2, 4, 56),
      Note(56), Note(56), Note(58), Note(58), Ticks(12), Note(58), Ticks(36), Note(58),
      Ticks(96), Note(60), Fade(96, 0), Tie),
    [3] = Voice(
      Ticks(24), Rest, Beat(36, 6, 13), Note(45), Ticks(24), Note(45), Ticks(12), Note(45),
      Ticks(24), Rest, Ticks(36), Note(44), Note(44), Ticks(24), Rest, Ticks(36), Note(43),
      Ticks(24), Note(43), Ticks(12), Note(43), Ticks(24), Rest, Ticks(36), Note(42), Ticks(24),
      Note(42), Ticks(12), Rest, Ticks(24), Rest, Ticks(36), Note(44), Beat(36, 3, 13), Note(44),
      Ticks(24), Rest, Beat(36, 6, 13), Note(46), Beat(36, 3, 13), Note(46), Beat(96, 7, 13),
      Note(48), Note(48)),
    [4] = Voice(
      Ticks(24), Rest, Beat(36, 6, 13), Note(40), Ticks(24), Note(40), Ticks(12), Note(40),
      Ticks(24), Rest, Ticks(36), Note(40), Note(40), Ticks(24), Rest, Ticks(36), Note(40),
      Ticks(24), Note(40), Ticks(12), Note(40), Ticks(24), Rest, Ticks(36), Note(40), Ticks(24),
      Note(40), Ticks(12), Rest, Ticks(24), Rest, Ticks(36), Note(39), Beat(36, 3, 13), Note(39),
      Ticks(24), Rest, Beat(36, 6, 13), Note(38), Beat(36, 3, 13), Note(38), Beat(96, 7, 13),
      Note(41), Note(40)),
    [5] = Voice(
      Pan(10), Volume(180), Beat(96, 7, 13), Note(33), Note(32), Note(31), Ticks(84), Note(30),
      Ticks(12), Note(32), Ticks(96), Tie, Note(34), Note(36), Tie),
    [6] = Voice(
      Volume(130), Ticks(34), Rest, Beat(24, 6, 13), Note(55), Slide(2, 4, 57), Note(59),
      Note(60), Note(59), Note(59), Ticks(12), Note(60), Ticks(36), Note(62), Ticks(48),
      Note(64), Ticks(12), Note(62), Ticks(36), Note(60), Ticks(24), Note(62), Note(62),
      Ticks(12), Note(60), Ticks(36), Note(57), Ticks(24), Rest, Note(54), Slide(2, 4, 56),
      Note(56), Note(56), Note(58), Note(58), Ticks(12), Note(58), Ticks(36), Note(58),
      Ticks(96), Note(60), Fade(96, 0), Ticks(86), Tie),
    [7] = Voice(
      Volume(150), Fade(96, 0), Beat(96, 7, 5), Drum(17), Volume(150), Beat(24, 7, 15), Drum(0),
      Drum(0), Drum(0), Drum(0), Drum(0), Drum(0), Drum(0), Drum(0), Drum(0), Drum(0), Ticks(12),
      Drum(0), InstrumentSlot(6), Volume(200), Pan(4), Ticks(6), Note(36), Pan(11), Note(33),
      Pan(16), Ticks(12), Note(31), Fade(96, 0), Beat(12, 7, 5), Drum(17), Ticks(96), Tie,
      Volume(150), Pan(2), Beat(24, 7, 15), Drum(0), Drum(0), Drum(0), Drum(0), Drum(0), Drum(0),
      Drum(0), Drum(0), Drum(0), Drum(0), InstrumentSlot(6), Pan(4), Volume(200), Ticks(12),
      Note(36), Pan(11), Note(33), Pan(16), Note(31), Note(31), EndPhrase),
  },
};

/* Song A02 */
static const SongStep orderA02[] = {
  Play(0), Repeat(255, 0),
};
static const Phrase phrasesA02[] = {
  { /* Phrase 0 */
    [0] = Voice(
      DrumBase(11), Tempo(28), MasterVolume(200), Volume(255), Pan(10), Echo(255, 100, 110),
      EchoDelay(2, 40, 1), Beat(16, 7, 15), Drum(2), Ticks(8), Drum(1), Ticks(24), Rest, Drum(2),
      Drum(1), Drum(2), Drum(1), Drum(2), Ticks(16), Drum(1), Ticks(8), Drum(1), Ticks(16),
      Drum(2), Ticks(8), Drum(1), Ticks(24), Rest, Drum(2), Drum(1), Drum(2), Drum(1), Drum(2),
      Ticks(16), Drum(1), Ticks(8), Drum(1), Ticks(16), Drum(2), Ticks(8), Drum(1), Ticks(24),
      Rest, Drum(2), Drum(1), Drum(2), Drum(1), Drum(2), Ticks(16), Drum(1), Ticks(8), Drum(1),
      Ticks(16), Drum(2), Ticks(8), Drum(1), Ticks(24), Rest, Drum(2), Drum(1), Drum(2), Drum(1),
      Drum(2), Ticks(8), Drum(1), Drum(2), Drum(2), Drum(2), Drum(2), Drum(1), Ticks(24), Rest,
      Drum(2), Drum(1), Drum(2), Drum(1), Drum(2), Ticks(16), Drum(1), Ticks(8), Drum(1),
      Ticks(16), Drum(2), Ticks(8), Drum(1), Ticks(24), Rest, Drum(2), Drum(1), Drum(2), Drum(1),
      Drum(2), Ticks(16), Drum(1), Ticks(8), Drum(1), Ticks(16), Drum(2), Ticks(8), Drum(1),
      Ticks(24), Rest, Drum(2), Drum(1), Drum(2), Drum(1), Drum(2), Ticks(16), Drum(1), Ticks(8),
      Drum(1), Ticks(16), Drum(2), Ticks(8), Drum(1), Ticks(24), Rest, Drum(2), Drum(1), Drum(2),
      Drum(1), Drum(2), Ticks(8), Drum(2), Drum(2), Drum(1), EndPhrase),
    [1] = Voice(
      InstrumentSlot(2), Volume(255), Pan(10), Beat(16, 5, 15), Note(19), Ticks(8), Note(21),
      Ticks(24), Tie, Note(21), Note(21), Note(21), Note(21), Note(21), Ticks(16), Note(21),
      Ticks(8), Note(21), Ticks(16), Note(19), Ticks(8), Note(21), Ticks(24), Tie, Note(21),
      Note(21), Note(21), Note(21), Note(21), Ticks(16), Note(21), Ticks(8), Note(21), Ticks(16),
      Note(23), Ticks(8), Note(21), Ticks(24), Tie, Note(21), Note(21), Note(21), Note(21),
      Note(21), Ticks(16), Note(21), Ticks(8), Note(21), Ticks(16), Note(19), Ticks(8), Note(21),
      Ticks(24), Tie, Note(21), Note(21), Note(21), Note(21), Note(21), Ticks(8), Note(21),
      Note(28), Note(21), Note(33), Note(31), Note(21), Ticks(24), Tie, Note(21), Note(21),
      Note(21), Note(21), Note(21), Ticks(16), Note(21), Ticks(8), Note(21), Ticks(16), Note(19),
      Ticks(8), Note(21), Ticks(24), Tie, Note(21), Note(21), Note(21), Note(21), Note(21),
      Ticks(16), Note(21), Ticks(8), Note(21), Ticks(16), Note(23), Ticks(8), Note(21),
      Ticks(24), Tie, Note(21), Note(21), Note(21), Note(21), Note(21), Ticks(16), Note(21),
      Ticks(8), Note(21), Ticks(16), Note(19), Ticks(8), Note(21), Ticks(24), Tie, Note(21),
      Note(21), Note(21), Note(21), Note(21), Ticks(8), Note(21), Note(28), Note(21)),
    [2] = Voice(
      InstrumentSlot(3), Volume(190), Pan(5), Vibrato(8, 20, 50), Beat(16, 6, 13), Note(40),
      Ticks(8), Note(40), Ticks(96), Tie, Beat(72, 7, 13), Tie, Beat(16, 6, 13), Note(40),
      Ticks(8), Note(40), Ticks(96), Tie, Beat(72, 7, 13), Tie, Beat(16, 6, 13), Note(40),
      Ticks(8), Note(40), Ticks(96), Tie, Beat(72, 7, 13), Tie, Beat(16, 6, 13), Note(40),
      Ticks(8), Note(40), Ticks(96), Tie, Beat(88, 7, 13), Tie, Beat(8, 6, 13), Note(41),
      Ticks(96), Tie, Beat(72, 7, 13), Tie, Beat(16, 6, 13), Note(40), Ticks(8), Note(41),
      Ticks(96), Tie, Beat(72, 7, 13), Tie, Beat(16, 6, 13), Note(40), Ticks(8), Note(40),
      Ticks(96), Tie, Beat(72, 7, 13), Tie, Beat(16, 6, 13), Note(40), Ticks(8), Note(40),
      Ticks(96), Tie, Beat(72, 7, 8), Tie),
    [3] = Voice(
      InstrumentSlot(3), Volume(190), Pan(10), Vibrato(8, 20, 50), Beat(16, 6, 13), Note(35),
      Ticks(8), Note(36), Ticks(96), Tie, Beat(72, 7, 13), Tie, Beat(16, 6, 13), Note(35),
      Ticks(8), Note(36), Ticks(96), Tie, Beat(72, 7, 13), Tie, Beat(16, 6, 13), Note(35),
      Ticks(8), Note(36), Ticks(96), Tie, Beat(72, 7, 13), Tie, Beat(16, 6, 13), Note(35),
      Ticks(8), Note(36), Ticks(96), Tie, Beat(88, 7, 13), Tie, Beat(8, 6, 13), Note(38),
      Ticks(96), Tie, Beat(72, 7, 13), Tie, Beat(16, 6, 13), Note(36), Ticks(8), Note(38),
      Ticks(96), Tie, Beat(72, 7, 13), Tie, Beat(16, 6, 13), Note(35), Ticks(8), Note(36),
      Ticks(96), Tie, Beat(72, 7, 13), Tie, Beat(16, 6, 13), Note(35), Ticks(8), Note(36),
      Ticks(96), Tie, Beat(72, 7, 8), Tie),
    [4] = Voice(
      InstrumentSlot(3), Volume(190), Pan(15), Vibrato(8, 20, 50), Beat(16, 6, 13), Note(31),
      Ticks(8), Note(33), Ticks(96), Tie, Beat(72, 7, 13), Tie, Beat(16, 6, 13), Note(31),
      Ticks(8), Note(33), Ticks(96), Tie, Beat(72, 7, 13), Tie, Beat(16, 6, 13), Note(31),
      Ticks(8), Note(33), Ticks(96), Tie, Beat(72, 7, 13), Tie, Beat(16, 6, 13), Note(31),
      Ticks(8), Note(33), Ticks(96), Tie, Beat(88, 7, 13), Tie, Beat(8, 6, 13), Note(33),
      Ticks(96), Tie, Beat(72, 7, 13), Tie, Beat(16, 6, 13), Note(33), Ticks(8), Note(33),
      Ticks(96), Tie, Beat(72, 7, 13), Tie, Beat(16, 6, 13), Note(31), Ticks(8), Note(33),
      Ticks(96), Tie, Beat(72, 7, 13), Tie, Beat(16, 6, 13), Note(31), Ticks(8), Note(33),
      Ticks(96), Tie, Beat(72, 7, 8), Tie),
    [5] = Voice(
      InstrumentSlot(9), Volume(150), Pan(1), BendIn(1, 2, 250), Ticks(24), Rest, Fade(192, 0),
      Ticks(48), Rest, Beat(4, 5, 13), Note(69), Note(67), Note(65), Note(64), Note(62),
      Note(60), Note(59), Note(57), Note(55), Note(53), Note(52), Note(50), Note(48), Note(47),
      Note(45), Note(43), Note(41), Note(40), Note(38), Note(36), Note(35), Note(33), Note(31),
      Note(29), Note(28), Note(26), Note(24), Note(23), Note(21), Note(19), Note(17), Note(16),
      Note(14), Note(12), Note(11), Note(9), Volume(150), Ticks(96), Rest, Rest, Rest, Rest,
      Rest, Rest, Pan(19), Fade(192, 0), Ticks(48), Rest, Ticks(4), Note(69), Note(67), Note(65),
      Note(64), Note(62), Note(60), Note(59), Note(57), Note(55), Note(53), Note(52), Note(50),
      Note(48), Note(47), Note(45), Note(43), Note(41), Note(40), Note(38), Note(36), Note(35),
      Note(33), Note(31), Note(29), Note(28), Note(26), Note(24), Note(23), Note(21), Note(19),
      Note(17), Note(16), Note(14), Note(12), Note(11), Note(9), Volume(150), Ticks(96), Rest,
      Rest, Rest, Rest, Rest, Ticks(72), Rest),
    [6] = Voice(
      InstrumentSlot(9), Volume(120), Pan(15), BendIn(1, 2, 250), Ticks(30), Rest, Fade(192, 0),
      Ticks(48), Rest, Beat(4, 5, 13), Note(69), Note(67), Note(65), Note(64), Note(62),
      Note(60), Note(59), Note(57), Note(55), Note(53), Note(52), Note(50), Note(48), Note(47),
      Note(45), Note(43), Note(41), Note(40), Note(38), Note(36), Note(35), Note(33), Note(31),
      Note(29), Note(28), Note(26), Note(24), Note(23), Note(21), Note(19), Note(17), Note(16),
      Note(14), Note(12), Note(11), Note(9), Volume(120), Ticks(96), Rest, Rest, Rest, Rest,
      Rest, Rest, Pan(5), Fade(192, 0), Ticks(48), Rest, Ticks(4), Note(69), Note(67), Note(65),
      Note(64), Note(62), Note(60), Note(59), Note(57), Note(55), Note(53), Note(52), Note(50),
      Note(48), Note(47), Note(45), Note(43), Note(41), Note(40), Note(38), Note(36), Note(35),
      Note(33), Note(31), Note(29), Note(28), Note(26), Note(24), Note(23), Note(21), Note(19),
      Note(17), Note(16), Note(14), Note(12), Note(11), Note(9), Volume(150), Ticks(96), Rest,
      Rest, Rest, Rest, Rest, Ticks(66), Rest),
    [7] = Voice(
      Volume(180), Pan(2), Beat(16, 0, 9), Drum(0), Beat(8, 7, 15), Drum(0), Beat(24, 6, 11),
      Tie, Drum(0), Beat(24, 6, 7), Drum(0), Beat(24, 6, 15), Drum(0), Beat(24, 6, 9), Drum(0),
      Beat(24, 6, 11), Drum(0), Beat(40, 6, 7), Drum(0), Beat(8, 6, 15), Drum(0), Ticks(24), Tie,
      Beat(24, 6, 11), Drum(0), Beat(24, 6, 7), Drum(0), Beat(24, 6, 15), Drum(0),
      Beat(24, 6, 9), Drum(0), Beat(24, 6, 11), Drum(0), Beat(40, 6, 7), Drum(0), Beat(8, 6, 15),
      Drum(0), Ticks(24), Tie, Beat(24, 6, 11), Drum(0), Beat(24, 6, 7), Drum(0),
      Beat(24, 6, 15), Drum(0), Beat(24, 6, 9), Drum(0), Beat(24, 6, 11), Drum(0),
      Beat(40, 6, 7), Drum(0), Beat(8, 6, 15), Drum(0), Ticks(24), Tie, Beat(24, 6, 11), Drum(0),
      Beat(24, 6, 7), Drum(0), Beat(24, 6, 15), Drum(0), Beat(24, 6, 9), Drum(0),
      Beat(24, 6, 11), Drum(0), Beat(40, 6, 7), Drum(0), Beat(8, 6, 15), Drum(0), Ticks(24), Tie,
      Beat(24, 6, 11), Drum(0), Beat(24, 6, 7), Drum(0), Beat(24, 6, 15), Drum(0),
      Beat(24, 6, 9), Drum(0), Beat(24, 6, 11), Drum(0), Beat(40, 6, 7), Drum(0), Beat(8, 6, 15),
      Drum(0), Ticks(24), Tie, Beat(24, 6, 11), Drum(0), Beat(24, 6, 7), Drum(0),
      Beat(24, 6, 15), Drum(0), Beat(24, 6, 9), Drum(0), Beat(24, 6, 11), Drum(0),
      Beat(40, 6, 7), Drum(0), Beat(8, 6, 15), Drum(0), Ticks(24), Tie, Beat(24, 6, 11), Drum(0),
      Beat(24, 6, 7), Drum(0), Beat(24, 6, 15), Drum(0), Beat(24, 6, 9), Drum(0),
      Beat(24, 6, 11), Drum(0), Beat(40, 6, 7), Drum(0), Beat(8, 6, 15), Drum(0), Ticks(24), Tie,
      Beat(24, 6, 11), Drum(0), Beat(24, 6, 7), Drum(0), Beat(24, 6, 15), Drum(0),
      Beat(24, 6, 9), Drum(0), Beat(48, 6, 11), Drum(0), EndPhrase),
  },
};

/* Song A03 */
static const SongStep orderA03[] = {
  Play(0), Play(0), Play(1), Play(2), Play(1), Play(3), Repeat(255, 0),
};
static const Phrase phrasesA03[] = {
  { /* Phrase 0 */
    [0] = Voice(
      DrumBase(11), Echo(255, 50, 60), EchoDelay(2, 50, 1), MasterVolume(200), Tempo(25),
      Volume(255), Pan(10), Beat(12, 7, 15), Drum(1), Drum(1), Drum(2), Drum(1), Ticks(18),
      Drum(1), Drum(2), Ticks(12), Drum(1), Drum(1), Drum(1), Drum(2), Drum(1), Ticks(18),
      Drum(1), Drum(2), Ticks(12), Drum(1), Drum(1), Drum(1), Drum(2), Drum(1), Ticks(18),
      Drum(1), Drum(2), Ticks(12), Drum(1), Drum(1), Drum(1), Drum(2), Drum(1), Ticks(18),
      Drum(1), Drum(2), Ticks(12), Drum(1), EndPhrase),
    [1] = Voice(
      Volume(190), Pan(13), InstrumentSlot(0), Beat(12, 3, 13), Note(50), Note(50),
      Beat(12, 4, 13), Note(53), Note(50), Beat(18, 6, 13), Note(53), Note(55), Ticks(12),
      Note(50), Tie, Beat(12, 3, 13), Note(50), Beat(12, 4, 13), Note(53), Note(50),
      Beat(18, 6, 13), Note(53), Beat(30, 3, 13), Note(55), Ticks(12), Note(57), Note(57),
      Note(57), Beat(12, 4, 13), Note(60), Beat(18, 6, 13), Note(57), Note(55), Ticks(12),
      Note(53), Ticks(18), Note(50), Note(50), Ticks(12), Note(48), Beat(48, 5, 13), Note(50)),
    [2] = Voice(
      Volume(110), Pan(8), InstrumentSlot(9), Beat(12, 3, 13), Note(38), Note(38),
      Beat(12, 4, 13), Note(41), Note(38), Beat(18, 6, 13), Note(41), Note(43), Ticks(12),
      Note(38), Tie, Beat(12, 3, 13), Note(38), Beat(12, 4, 13), Note(41), Note(38),
      Beat(18, 6, 13), Note(41), Beat(30, 3, 13), Note(43), Ticks(12), Note(45), Note(45),
      Note(45), Beat(12, 4, 13), Note(48), Beat(18, 6, 13), Note(45), Note(43), Ticks(12),
      Note(41), Ticks(18), Note(38), Note(38), Ticks(12), Note(36), Beat(48, 5, 13), Note(38)),
    [3] = Voice(
      Volume(255), Pan(10), InstrumentSlot(2), Beat(12, 3, 15), Note(26), Note(26), Note(26),
      Note(26), Note(26), Ticks(6), Note(26), Beat(18, 6, 15), Note(26), Beat(12, 3, 15),
      Note(26), Note(26), Note(26), Note(26), Note(26), Note(26), Ticks(6), Note(26),
      Beat(18, 6, 15), Note(26), Beat(12, 3, 15), Note(26), Note(21), Note(21), Note(21),
      Note(21), Note(21), Ticks(6), Note(21), Beat(18, 6, 15), Note(21), Beat(12, 3, 15),
      Note(24), Note(26), Note(26), Note(26), Note(26), Note(26), Ticks(6), Note(26),
      Beat(18, 6, 15), Note(26), Beat(12, 3, 15), Note(26)),
    [4] = Voice(
      Volume(220), Pan(5), InstrumentSlot(0), Ticks(84), Rest, Beat(3, 6, 13), Note(57),
      Note(55), Note(53), Note(52), Ticks(6), Note(50), Ticks(78), Rest, Ticks(3), Note(45),
      Note(43), Note(41), Note(40), Ticks(6), Note(38), Ticks(90), Rest, Volume(140), Ticks(18),
      Note(53), Note(53), Ticks(12), Note(52), Ticks(48), Note(53)),
    [5] = Voice(
      Volume(200), Pan(15), InstrumentSlot(4), Ticks(12), Rest, Beat(12, 6, 13), Note(41),
      Note(45), Note(41), Rest, Note(43), Note(47), Note(43), Rest, Note(41), Note(45), Note(41),
      Rest, Note(43), Note(47), Note(43), Rest, Note(45), Note(48), Note(45), Rest, Note(45),
      Note(48), Note(45), Rest, Note(41), Note(45), Note(41), Rest, Note(41), Note(45), Note(41)),
    [6] = Voice(
      Volume(170), Pan(4), Ticks(12), Rest, Beat(24, 1, 15), Drum(0), Beat(24, 1, 10), Drum(0),
      Beat(24, 1, 13), Drum(0), Beat(12, 1, 11), Drum(0), Tie, Beat(24, 1, 15), Drum(0),
      Beat(24, 1, 10), Drum(0), Beat(24, 1, 13), Drum(0), Beat(12, 1, 11), Drum(0), Tie,
      Beat(24, 1, 15), Drum(0), Beat(24, 1, 10), Drum(0), Beat(24, 1, 13), Drum(0),
      Beat(12, 1, 11), Drum(0), Tie, Beat(24, 1, 15), Drum(0), Beat(24, 1, 10), Drum(0),
      Beat(24, 1, 13), Drum(0), Beat(12, 1, 11), Drum(0)),
  },
  { /* Phrase 1 */
    [0] = Voice(
      Beat(12, 7, 15), Drum(1), Drum(1), Ticks(24), Drum(2), Ticks(18), Drum(1), Ticks(30),
      Drum(2), Ticks(12), Drum(1), Drum(1), Ticks(24), Drum(2), Ticks(18), Drum(1), Drum(2),
      Ticks(12), Drum(1), EndPhrase),
    [1] = Voice(
      Beat(12, 3, 13), Note(55), Note(55), Note(55), Beat(12, 5, 13), Note(53), Beat(18, 6, 13),
      Note(55), Note(53), Beat(12, 5, 13), Note(55), Beat(12, 3, 13), Note(57), Note(57),
      Note(57), Beat(12, 5, 13), Note(60), Beat(18, 6, 13), Note(57), Note(55), Beat(12, 5, 13),
      Note(53)),
    [2] = Voice(
      Beat(12, 3, 13), Note(43), Note(43), Note(43), Beat(12, 5, 13), Note(41), Beat(18, 6, 13),
      Note(43), Note(41), Beat(12, 5, 13), Note(43), Beat(12, 3, 13), Note(45), Note(45),
      Note(45), Beat(12, 5, 13), Note(48), Beat(18, 6, 13), Note(45), Note(43), Beat(12, 5, 13),
      Note(41)),
    [3] = Voice(
      Beat(12, 3, 15), Note(19), Note(19), Note(19), Note(19), Note(19), Ticks(6), Note(19),
      Beat(18, 6, 15), Note(19), Beat(12, 3, 15), Note(19), Note(17), Note(17), Note(17),
      Note(17), Note(17), Ticks(6), Note(17), Beat(18, 6, 15), Note(17), Beat(12, 3, 15),
      Note(17)),
    [4] = Voice(
      Beat(72, 7, 13), Note(55), Ticks(12), Note(57), Note(58), Ticks(72), Note(60), Ticks(12),
      Note(62), Note(64)),
    [5] = Voice(
      Ticks(12), Rest, Beat(12, 6, 13), Note(43), Note(46), Note(43), Rest, Note(43), Note(46),
      Note(43), Rest, Note(41), Note(45), Note(41), Rest, Note(41), Note(45), Note(41)),
    [6] = Voice(
      Ticks(12), Rest, Beat(24, 1, 15), Drum(0), Beat(24, 1, 10), Drum(0), Beat(24, 1, 13),
      Drum(0), Beat(12, 1, 11), Drum(0), Tie, Beat(24, 1, 15), Drum(0), Beat(24, 1, 10), Drum(0),
      Beat(24, 1, 13), Drum(0), Beat(12, 1, 11), Drum(0)),
  },
  { /* Phrase 2 */
    [0] = Voice(
      Beat(12, 7, 15), Drum(1), Drum(1), Ticks(24), Drum(2), Ticks(18), Drum(1), Ticks(30),
      Drum(2), Ticks(12), Drum(1), Drum(1), Ticks(24), Drum(2), Ticks(18), Drum(1), Drum(2),
      Ticks(12), Drum(1), EndPhrase),
    [1] = Voice(
      Beat(12, 3, 13), Note(55), Note(55), Note(55), Beat(12, 5, 13), Note(53), Beat(18, 6, 13),
      Note(55), Note(53), Beat(12, 5, 13), Note(55), Beat(12, 3, 13), Note(57), Note(57),
      Note(57), Note(57), Beat(48, 4, 13), Note(57)),
    [2] = Voice(
      Beat(12, 3, 13), Note(43), Note(43), Note(43), Beat(12, 5, 13), Note(41), Beat(18, 6, 13),
      Note(43), Note(41), Beat(12, 5, 13), Note(43), Beat(12, 3, 13), Note(45), Note(45),
      Note(45), Note(45), Beat(48, 4, 13), Note(45)),
    [3] = Voice(
      Beat(12, 3, 15), Note(19), Note(19), Note(19), Note(19), Note(19), Ticks(6), Note(19),
      Beat(18, 6, 15), Note(19), Beat(12, 3, 15), Note(19), Note(26), Note(26), Note(26),
      Note(26), Note(26), Ticks(6), Note(26), Beat(18, 6, 15), Note(26), Beat(12, 3, 15),
      Note(26)),
    [4] = Voice(
      Beat(84, 7, 13), Note(62), Ticks(12), Note(64), Ticks(66), Note(65), Ticks(18), Note(64),
      Ticks(12), Note(62)),
    [5] = Voice(
      Ticks(12), Rest, Beat(12, 6, 13), Note(43), Note(46), Note(43), Rest, Note(43), Note(46),
      Note(43), Rest, Note(41), Note(45), Note(41), Rest, Note(41), Note(45), Note(41)),
    [6] = Voice(
      Ticks(12), Rest, Beat(24, 1, 15), Drum(0), Beat(24, 1, 10), Drum(0), Beat(24, 1, 13),
      Drum(0), Beat(12, 1, 11), Drum(0), Tie, Beat(24, 1, 15), Drum(0), Beat(24, 1, 10), Drum(0),
      Beat(24, 1, 13), Drum(0), Beat(12, 1, 11), Drum(0)),
  },
  { /* Phrase 3 */
    [0] = Voice(
      Beat(24, 7, 15), Drum(1), Ticks(12), Drum(2), Drum(1), Ticks(11), Drum(1), Beat(1, 6, 9),
      Drum(2), Beat(6, 7, 15), Drum(2), Drum(2), Drum(2), Drum(2), Drum(2), Drum(2),
      Beat(12, 4, 15), Drum(2), Drum(2), Drum(2), Drum(2), Beat(1, 6, 9), Drum(2),
      Beat(23, 4, 15), Drum(2), Beat(1, 7, 15), Drum(1), Ticks(23), Drum(2), Ticks(12), Drum(1),
      Drum(1), Ticks(24), Drum(2), Ticks(17), Drum(1), Beat(1, 6, 9), Drum(2), Beat(30, 7, 15),
      Drum(2), EndPhrase),
    [1] = Voice(
      Beat(12, 3, 13), Note(55), Note(55), Note(55), Beat(12, 5, 13), Note(53), Beat(18, 6, 13),
      Note(55), Note(53), Beat(12, 5, 13), Note(55), Beat(12, 2, 13), Note(57), Note(57),
      Note(57), Note(57), Ticks(24), Note(57), Beat(12, 4, 13), Note(50), Note(48), Ticks(96),
      Note(50)),
    [2] = Voice(
      Beat(12, 3, 13), Note(43), Note(43), Note(43), Beat(12, 5, 13), Note(41), Beat(18, 6, 13),
      Note(43), Note(41), Beat(12, 5, 13), Note(43), Beat(12, 2, 13), Note(45), Note(45),
      Note(45), Note(45), Ticks(24), Note(45), Beat(12, 4, 13), Note(38), Note(36), Ticks(96),
      Note(38)),
    [3] = Voice(
      Beat(12, 3, 15), Note(19), Note(19), Note(19), Note(19), Note(19), Ticks(6), Note(19),
      Beat(18, 6, 15), Note(19), Beat(12, 3, 15), Note(20), Note(21), Note(21), Note(21),
      Note(21), Note(21), Rest, Beat(24, 6, 11), Note(33), Slide(2, 20, 21), Beat(12, 3, 15),
      Note(26), Note(26), Note(26), Note(26), Note(26), Ticks(6), Note(26), Beat(18, 6, 15),
      Note(26), Beat(12, 3, 15), Note(26)),
    [4] = Voice(
      Beat(72, 7, 13), Note(62), Ticks(12), Note(65), Note(67), Ticks(96), Note(69), Tie),
    [5] = Voice(
      Ticks(12), Rest, Beat(12, 6, 13), Note(43), Note(46), Note(43), Rest, Note(43), Note(46),
      Note(43), Note(40), Note(40), Note(40), Note(40), Ticks(48), Note(40), Ticks(12), Rest,
      Note(41), Note(45), Note(41), Rest, Note(41), Note(45), Note(41)),
    [6] = Voice(
      Ticks(12), Rest, Beat(24, 1, 15), Drum(0), Beat(12, 1, 10), Drum(0), Beat(48, 7, 13),
      Drum(0), Beat(12, 4, 13), Drum(0), Drum(0), Drum(0), Drum(0), Ticks(24), Drum(0), Drum(0),
      Ticks(12), Rest, Beat(24, 1, 15), Drum(0), Beat(24, 1, 10), Drum(0), Beat(24, 1, 13),
      Drum(0), Beat(12, 1, 11), Drum(0), EndPhrase),
  },
};

/* Song A04 */
static const SongStep orderA04[] = {
  Play(0), Repeat(255, 0),
};
static const Phrase phrasesA04[] = {
  { /* Phrase 0 */
    [0] = Voice(
      DrumBase(11), Echo(255, 100, 110), EchoDelay(2, 45, 1), Tempo(25), MasterVolume(200),
      Pan(15), Volume(160), InstrumentSlot(9), Beat(60, 6, 13), Note(47), Ticks(12), Note(45),
      Note(47), Note(48), Ticks(24), Tie, Beat(12, 4, 13), Note(50), Beat(24, 6, 13), Note(48),
      Note(45), Ticks(12), Note(47), Ticks(60), Tie, Beat(12, 4, 13), Note(45), Note(43),
      Note(45), Ticks(96), Tie, EndPhrase),
    [1] = Voice(
      Pan(10), Volume(255), Beat(24, 7, 15), Drum(1), Ticks(12), Drum(2), Ticks(36), Drum(1),
      Ticks(24), Drum(2), Drum(1), Ticks(12), Drum(2), Ticks(36), Drum(1), Ticks(24), Drum(2),
      Drum(1), Ticks(12), Drum(2), Ticks(36), Drum(1), Ticks(24), Drum(2), Drum(1), Ticks(12),
      Drum(2), Ticks(24), Drum(1), Ticks(12), Drum(2), Ticks(24), Drum(2)),
    [2] = Voice(
      Pan(5), Volume(130), InstrumentSlot(9), Tune(10), Ticks(4), Rest, Beat(60, 6, 13),
      Note(47), Ticks(12), Note(45), Note(47), Note(48), Ticks(24), Tie, Beat(12, 4, 13),
      Note(50), Beat(24, 6, 13), Note(48), Note(45), Ticks(12), Note(47), Ticks(60), Tie,
      Beat(12, 4, 13), Note(45), Note(43), Note(45), Ticks(92), Tie),
    [3] = Voice(
      InstrumentSlot(0), Volume(200), Pan(10), Beat(96, 7, 13), Note(12), Note(14), Note(12),
      Note(14)),
    [4] = Voice(
      InstrumentSlot(3), Volume(160), Pan(14), Beat(96, 7, 13), Note(43), Note(45), Note(43),
      Note(45)),
    [5] = Voice(
      InstrumentSlot(3), Volume(160), Pan(4), Beat(96, 7, 13), Note(40), Note(41), Note(40),
      Note(41)),
    [6] = Voice(
      InstrumentSlot(4), Volume(170), Pan(20), Ticks(12), Rest, Beat(12, 7, 13), Note(40),
      Note(43), Ticks(60), Note(47), Ticks(96), Rest, Ticks(12), Rest, Note(40), Note(43),
      Ticks(60), Note(47), Ticks(96), Rest),
    [7] = Voice(
      InstrumentSlot(4), Volume(150), Pan(0), Ticks(5), Rest, Ticks(12), Rest, Beat(12, 7, 13),
      Note(40), Note(43), Ticks(60), Note(47), Ticks(96), Rest, Ticks(12), Rest, Note(40),
      Note(43), Ticks(60), Note(47), Ticks(91), Rest, EndPhrase),
  },
};

/* Song A05 */
static const SongStep orderA05[] = {
  Play(0), Play(1), Play(0), Play(2), Repeat(255, 0),
};
static const Phrase phrasesA05[] = {
  { /* Phrase 0 */
    [0] = Voice(
      DrumBase(11), Echo(255, 80, 90), EchoDelay(2, 35, 1), Tempo(27), MasterVolume(200),
      Volume(255), Pan(10), Beat(24, 7, 15), Drum(1), Ticks(12), Drum(2), Drum(1), Ticks(24),
      Drum(1), Drum(2), Drum(1), Ticks(12), Drum(2), Drum(1), Ticks(24), Drum(1), Drum(2),
      EndPhrase),
    [1] = Voice(
      InstrumentSlot(7), Volume(220), Pan(10), Beat(24, 6, 13), Note(33), Note(40), Ticks(36),
      Note(38), Ticks(6), Note(40), Note(41), Ticks(24), Note(43), Note(41), Note(40),
      Beat(12, 4, 13), Note(40), Note(38)),
    [2] = Voice(
      InstrumentSlot(0), Volume(160), Pan(4), Ticks(96), Rest, Ticks(72), Rest, Beat(18, 6, 13),
      Note(45), Ticks(6), Note(43)),
    [3] = Voice(
      InstrumentSlot(2), Volume(255), Pan(10), Beat(36, 6, 15), Note(9), Ticks(6), Note(21),
      Note(9), Ticks(36), Note(9), Ticks(12), Note(9), Ticks(36), Note(9), Ticks(12), Note(21),
      Ticks(6), Note(9), Ticks(12), Note(21), Ticks(6), Note(21), Ticks(12), Note(9), Note(9)),
    [4] = Voice(
      InstrumentSlot(0), Volume(110), Pan(20), Beat(6, 1, 13), Note(60), Note(60), Note(57),
      Note(57), Note(52), Note(52), Note(60), Note(60), Note(57), Note(57), Note(53), Note(53),
      Note(62), Note(62), Note(57), Note(57), Note(55), Note(55), Note(62), Note(62), Note(59),
      Note(59), Note(55), Note(55), Note(64), Note(64), Note(60), Note(60), Note(55), Note(55),
      Note(64), Note(64)),
    [5] = Voice(
      InstrumentSlot(0), Volume(110), Pan(9), Beat(6, 1, 13), Note(57), Note(57), Note(52),
      Note(52), Note(48), Note(48), Note(57), Note(57), Note(53), Note(53), Note(50), Note(50),
      Note(57), Note(57), Note(53), Note(53), Note(50), Note(50), Note(59), Note(59), Note(55),
      Note(55), Note(50), Note(50), Note(60), Note(60), Note(55), Note(55), Note(52), Note(52),
      Note(60), Note(60)),
    [6] = Voice(
      Volume(180), Pan(1), Beat(12, 0, 11), Drum(0), Beat(12, 0, 7), Drum(0), Beat(12, 0, 15),
      Drum(0), Beat(12, 0, 9), Drum(0), Beat(12, 0, 12), Drum(0), Beat(12, 0, 8), Drum(0),
      Beat(12, 0, 15), Drum(0), Beat(12, 0, 10), Drum(0), Beat(12, 0, 11), Drum(0),
      Beat(12, 0, 7), Drum(0), Beat(12, 0, 15), Drum(0), Beat(12, 0, 9), Drum(0),
      Beat(12, 0, 12), Drum(0), Beat(12, 0, 8), Drum(0), Beat(12, 0, 15), Drum(0),
      Beat(12, 0, 10), Drum(0)),
  },
  { /* Phrase 1 */
    [0] = Voice(
      Beat(24, 7, 15), Drum(1), Ticks(12), Drum(2), Drum(1), Ticks(24), Drum(1), Drum(2),
      Drum(1), Ticks(12), Drum(2), Drum(1), Ticks(24), Drum(1), Drum(2), EndPhrase),
    [1] = Voice(
      Beat(72, 6, 13), Note(36), Ticks(12), Note(38), Note(40), Ticks(48), Note(38),
      Beat(48, 1, 13), Note(40)),
    [2] = Voice(
      Beat(96, 6, 13), Note(45), Rest),
    [3] = Voice(
      Beat(36, 6, 15), Note(9), Ticks(6), Note(21), Note(9), Ticks(36), Note(9), Ticks(12),
      Note(9), Ticks(24), Note(7), Ticks(12), Note(19), Note(7), Ticks(6), Note(8), Ticks(12),
      Note(20), Ticks(6), Note(20), Ticks(12), Note(8), Note(20)),
    [4] = Voice(
      Beat(6, 1, 13), Note(60), Note(60), Note(60), Note(60), Note(57), Note(57), Note(60),
      Note(60), Note(60), Note(60), Note(60), Note(60), Note(57), Note(57), Note(60), Note(60),
      Note(62), Note(62), Note(62), Note(62), Note(59), Note(59), Note(62), Note(62), Note(62),
      Note(62), Note(59), Note(59), Note(59), Note(59), Note(62), Note(59)),
    [5] = Voice(
      Beat(6, 1, 13), Note(57), Note(57), Note(57), Note(57), Note(52), Note(52), Note(57),
      Note(57), Note(57), Note(57), Note(57), Note(57), Note(52), Note(52), Note(57), Note(57),
      Note(59), Note(59), Note(59), Note(59), Note(55), Note(55), Note(59), Note(59), Note(59),
      Note(59), Note(56), Note(56), Note(56), Note(56), Note(59), Note(56)),
    [6] = Voice(
      Beat(12, 0, 11), Drum(0), Beat(12, 0, 7), Drum(0), Beat(12, 0, 15), Drum(0),
      Beat(12, 0, 9), Drum(0), Beat(12, 0, 12), Drum(0), Beat(12, 0, 8), Drum(0),
      Beat(12, 0, 15), Drum(0), Beat(12, 0, 10), Drum(0), Beat(12, 0, 11), Drum(0),
      Beat(12, 0, 7), Drum(0), Beat(12, 0, 15), Drum(0), Beat(12, 0, 9), Drum(0),
      Beat(12, 0, 12), Drum(0), Beat(12, 0, 8), Drum(0), Beat(12, 0, 15), Drum(0),
      Beat(12, 7, 10), Drum(0)),
  },
  { /* Phrase 2 */
    [0] = Voice(
      Beat(24, 7, 15), Drum(1), Ticks(12), Drum(2), Drum(1), Ticks(24), Drum(1), Drum(2),
      Drum(1), Ticks(12), Drum(2), Drum(1), Drum(1), Ticks(6), Drum(2), Drum(2), Ticks(12),
      Drum(1), Ticks(6), Drum(2), Drum(2), EndPhrase),
    [1] = Voice(
      Beat(72, 6, 13), Note(36), Ticks(12), Note(38), Note(40), Ticks(36), Note(38),
      Beat(12, 3, 13), Note(36), Ticks(48), Note(36)),
    [2] = Voice(
      Beat(96, 6, 13), Note(45), Rest),
    [3] = Voice(
      Beat(36, 6, 15), Note(9), Ticks(6), Note(21), Note(9), Ticks(24), Note(9), Note(9),
      Ticks(18), Note(7), Note(19), Ticks(12), Note(7), Note(12), Ticks(6), Note(12), Note(12),
      Ticks(12), Note(12), Note(12)),
    [4] = Voice(
      Beat(6, 1, 13), Note(60), Note(60), Note(60), Note(60), Note(57), Note(57), Note(60),
      Note(60), Note(60), Note(60), Note(60), Note(60), Note(57), Note(57), Note(60), Note(60),
      Note(62), Note(62), Note(59), Note(59), Note(59), Note(59), Note(62), Note(62), Note(64),
      Note(64), Note(60), Note(60), Note(64), Note(64), Note(60), Note(60)),
    [5] = Voice(
      Beat(6, 1, 13), Note(57), Note(57), Note(57), Note(57), Note(52), Note(52), Note(57),
      Note(57), Note(57), Note(57), Note(57), Note(57), Note(52), Note(52), Note(57), Note(57),
      Note(59), Note(59), Note(59), Note(59), Note(55), Note(55), Note(59), Note(59), Note(60),
      Note(60), Note(55), Note(55), Note(60), Note(60), Note(55), Note(55)),
    [6] = Voice(
      Beat(12, 0, 11), Drum(0), Beat(12, 0, 7), Drum(0), Beat(12, 0, 15), Drum(0),
      Beat(12, 0, 9), Drum(0), Beat(12, 0, 12), Drum(0), Beat(12, 0, 8), Drum(0),
      Beat(12, 0, 15), Drum(0), Beat(12, 0, 10), Drum(0), Beat(12, 0, 11), Drum(0),
      Beat(12, 0, 7), Drum(0), Beat(12, 0, 15), Drum(0), Beat(12, 0, 9), Drum(0),
      Beat(12, 7, 12), Drum(0), Beat(12, 0, 8), Drum(0), Beat(12, 7, 15), Drum(0),
      Beat(12, 0, 10), Drum(0), EndPhrase),
  },
};

/* Song A06 */
static const SongStep orderA06[] = {
  Play(0), Play(0), Play(1), Play(0), Play(0), Play(1), Play(2), Repeat(255, 0),
};
static const Phrase phrasesA06[] = {
  { /* Phrase 0 */
    [0] = Voice(
      DrumBase(11), Echo(255, 80, 90), EchoDelay(2, 30, 1), Tempo(31), MasterVolume(200),
      Volume(255), Pan(10), Beat(24, 7, 15), Drum(1), Drum(2), Drum(1), Drum(2), Ticks(16),
      Drum(1), Ticks(8), Drum(1), Drum(2), Drum(1), Drum(1), Ticks(24), Drum(1), Drum(2),
      EndPhrase),
    [1] = Voice(
      InstrumentSlot(2), Volume(255), Pan(10), Beat(8, 5, 15), Note(21), Note(21), Note(21),
      Note(28), Note(33), Note(28), Note(19), Note(19), Note(19), Note(26), Note(31), Note(26),
      Note(17), Note(17), Note(17), Note(24), Note(29), Note(24), Note(16), Note(16), Note(16),
      Note(23), Note(28), Note(23)),
    [2] = Voice(
      InstrumentSlot(0), Volume(180), Pan(15), Beat(8, 3, 13), Note(48), Note(48), Note(48),
      Beat(24, 5, 13), Note(48), Beat(8, 3, 13), Note(47), Note(47), Note(47), Beat(24, 5, 13),
      Note(47), Beat(8, 3, 13), Note(45), Note(45), Note(45), Beat(24, 5, 13), Note(45),
      Note(44), Note(44)),
    [3] = Voice(
      InstrumentSlot(0), Volume(180), Pan(5), Beat(8, 3, 13), Note(52), Note(52), Note(52),
      Beat(24, 5, 13), Note(52), Beat(8, 3, 13), Note(50), Note(50), Note(50), Beat(24, 5, 13),
      Note(50), Beat(8, 3, 13), Note(48), Note(48), Note(48), Beat(24, 5, 13), Note(48),
      Note(47), Note(47)),
    [4] = Voice(
      InstrumentSlot(8), Volume(160), Pan(18), Ticks(24), Rest, Beat(24, 5, 13), Note(43),
      Slide(13, 3, 45), Rest, Note(43), Slide(13, 3, 45), Rest, Note(43), Slide(13, 3, 45),
      Beat(1, 5, 9), Note(47), Beat(23, 5, 13), Note(48), Ticks(24), Note(47)),
    [5] = Voice(
      InstrumentSlot(8), Volume(150), Pan(8), Tune(20), Ticks(29), Rest, Beat(24, 5, 13),
      Note(43), Slide(13, 3, 45), Rest, Note(43), Slide(13, 3, 45), Rest, Note(43),
      Slide(13, 3, 45), Beat(1, 5, 9), Note(47), Beat(23, 5, 13), Note(48), Ticks(19), Note(47)),
    [6] = Voice(
      Volume(200), Pan(2), Beat(24, 7, 9), Drum(0), Beat(24, 7, 13), Drum(0), Beat(24, 7, 11),
      Drum(0), Beat(24, 7, 15), Drum(0), Beat(24, 7, 9), Drum(0), Beat(24, 7, 13), Drum(0),
      Beat(24, 7, 11), Drum(0), Beat(24, 7, 15), Drum(0)),
  },
  { /* Phrase 1 */
    [0] = Voice(
      Beat(24, 7, 15), Drum(1), Drum(2), Drum(1), Drum(2), Ticks(16), Drum(1), Ticks(8), Drum(1),
      Drum(2), Drum(1), Drum(1), Ticks(24), Drum(1), Drum(2), EndPhrase),
    [1] = Voice(
      Beat(16, 4, 15), Note(21), Beat(8, 5, 15), Note(24), Note(24), Note(21), Note(21),
      Note(21), Note(28), Note(28), Note(28), Note(24), Note(21), Beat(16, 4, 15), Note(21),
      Beat(8, 5, 15), Note(24), Note(24), Note(21), Note(21), Note(21), Note(28), Note(28),
      Note(28), Note(24), Note(21)),
    [2] = Voice(
      Beat(96, 7, 13), Note(45), Tie, Slide(80, 15, 42)),
    [3] = Voice(
      Beat(96, 7, 13), Note(52), Tie, Slide(80, 15, 49)),
    [4] = Voice(
      Ticks(96), Rest, Beat(12, 7, 10), Note(33), Slide(0, 8, 57), Ticks(1), Note(57), Note(57),
      Ticks(82), Note(57), Slide(70, 12, 45)),
    [5] = Voice(
      InstrumentSlot(3), Volume(10), Pan(5), Fade(190, 220), Ticks(48), Rest, Beat(8, 1, 13),
      Note(57), Note(45), Note(57), Note(45), Note(57), Note(45), Note(57), Note(45), Note(57),
      Note(45), Note(57), Note(45), Note(57), Note(45), Note(57), Note(45), Note(57), Note(45)),
    [6] = Voice(
      Beat(24, 7, 9), Drum(0), Beat(24, 7, 13), Drum(0), Beat(24, 7, 11), Drum(0),
      Beat(24, 7, 15), Drum(0), Beat(24, 7, 9), Drum(0), Beat(24, 7, 13), Drum(0),
      Beat(24, 7, 11), Drum(0), Beat(24, 7, 15), Drum(0)),
  },
  { /* Phrase 2 */
    [0] = Voice(
      Beat(24, 7, 15), Drum(1), Drum(2), Drum(1), Drum(2), Ticks(16), Drum(1), Ticks(8), Drum(1),
      Drum(2), Drum(1), Drum(1), Ticks(24), Drum(1), Drum(2), Drum(1), Drum(2), Drum(1), Drum(2),
      Drum(1), Drum(1), Drum(1), Ticks(1), Drum(1), Ticks(23), Drum(2), EndPhrase),
    [1] = Voice(
      Beat(16, 4, 15), Note(17), Beat(8, 5, 15), Note(17), Beat(16, 4, 15), Note(17),
      Beat(8, 5, 15), Note(17), Beat(16, 4, 15), Note(17), Beat(8, 5, 15), Note(17),
      Beat(16, 4, 15), Note(17), Beat(8, 5, 15), Note(17), Beat(16, 4, 15), Note(17),
      Beat(8, 5, 15), Note(17), Beat(16, 4, 15), Note(17), Beat(8, 5, 15), Note(17),
      Beat(16, 4, 15), Note(17), Beat(8, 5, 15), Note(17), Beat(8, 4, 15), Note(24),
      Beat(8, 5, 15), Note(21), Note(17), Beat(16, 4, 15), Note(19), Beat(8, 5, 15), Note(19),
      Beat(16, 4, 15), Note(19), Beat(8, 5, 15), Note(19), Beat(16, 4, 15), Note(19),
      Beat(8, 5, 15), Note(19), Beat(16, 4, 15), Note(19), Beat(8, 5, 15), Note(19),
      Beat(16, 4, 15), Note(19), Beat(8, 5, 15), Note(19), Beat(16, 4, 15), Note(19),
      Beat(8, 5, 15), Note(19), Beat(16, 4, 15), Note(19), Beat(8, 5, 15), Note(19),
      Beat(8, 4, 15), Note(26), Beat(8, 5, 15), Note(23), Note(19)),
    [2] = Voice(
      Beat(8, 4, 13), Note(45), Note(45), Note(45), Beat(72, 7, 13), Note(45), Ticks(96), Tie,
      Beat(8, 4, 13), Note(47), Note(47), Note(47), Beat(72, 7, 13), Note(47), Ticks(96), Tie),
    [3] = Voice(
      Beat(8, 4, 13), Note(48), Note(48), Note(48), Beat(72, 7, 13), Note(48), Ticks(96), Tie,
      Beat(8, 4, 13), Note(50), Note(50), Note(50), Beat(72, 7, 13), Note(50), Ticks(96), Tie),
    [4] = Voice(
      Vibrato(0, 20, 20), VibratoFade(20), Ticks(96), Rest, Beat(40, 7, 13), Note(40),
      Slide(0, 4, 47), Beat(56, 6, 13), Note(48), Ticks(96), Rest, Beat(40, 7, 13), Note(41),
      Slide(0, 4, 48), Beat(56, 6, 13), Note(50), VibratoOff),
    [5] = Voice(
      Volume(10), Ticks(96), Rest, Fade(96, 200), Beat(8, 1, 13), Note(53), Note(41), Note(53),
      Note(41), Note(53), Note(41), Note(53), Note(41), Note(53), Note(41), Note(53), Note(41),
      Volume(10), Ticks(96), Rest, Fade(96, 200), Ticks(8), Note(55), Note(43), Note(55),
      Note(43), Note(55), Note(43), Note(55), Note(43), Note(55), Note(43), Note(55), Note(43)),
    [6] = Voice(
      Beat(24, 7, 9), Drum(0), Beat(24, 7, 13), Drum(0), Beat(24, 7, 11), Drum(0),
      Beat(24, 7, 15), Drum(0), Beat(24, 7, 9), Drum(0), Beat(24, 7, 13), Drum(0),
      Beat(24, 7, 11), Drum(0), Beat(24, 7, 15), Drum(0), Beat(24, 7, 9), Drum(0),
      Beat(24, 7, 13), Drum(0), Beat(24, 7, 11), Drum(0), Beat(24, 7, 15), Drum(0),
      InstrumentSlot(6), Ticks(1), Note(36), Ticks(15), Note(36), Ticks(7), Note(36), Pan(11),
      Ticks(1), Note(31), Ticks(8), Note(31), Note(31), Ticks(7), Note(31), Pan(16), Ticks(1),
      Note(28), Ticks(8), Note(28), Note(28), Note(28), Ticks(24), Drum(0), EndPhrase),
  },
};

/* Song A07 */
static const SongStep orderA07[] = {
  Play(0), Play(1), Play(2), Play(2), Play(2), Play(3), Repeat(255, 0),
};
static const Phrase phrasesA07[] = {
  { /* Phrase 0 */
    [0] = Voice(
      DrumBase(11), Echo(255, 130, 140), EchoDelay(2, 50, 1), MasterVolume(200), Tempo(20),
      Volume(255), Pan(10), Beat(6, 7, 15), Drum(1), Ticks(18), Drum(1), Ticks(36), Drum(2),
      Ticks(12), Drum(1), Ticks(24), Drum(2), Ticks(6), Drum(1), Ticks(18), Drum(1), Ticks(36),
      Drum(2), Ticks(12), Drum(1), Ticks(24), Drum(2), Ticks(6), Drum(1), Ticks(18), Drum(1),
      Ticks(36), Drum(2), Ticks(12), Drum(1), Ticks(24), Drum(2), Ticks(6), Drum(1), Ticks(18),
      Drum(1), Ticks(36), Drum(2), Ticks(12), Drum(1), Ticks(24), Drum(2), Ticks(6), Drum(1),
      Ticks(18), Drum(1), Ticks(36), Drum(2), Ticks(12), Drum(1), Ticks(24), Drum(2), Ticks(6),
      Drum(1), Ticks(18), Drum(1), Ticks(36), Drum(2), Ticks(12), Drum(1), Ticks(24), Drum(2),
      Ticks(6), Drum(1), Ticks(18), Drum(1), Ticks(36), Drum(2), Ticks(12), Drum(1), Ticks(24),
      Drum(2), Ticks(6), Drum(1), Ticks(18), Drum(1), Ticks(36), Drum(2), Ticks(12), Drum(1),
      Ticks(24), Drum(2), EndPhrase),
    [1] = Voice(
      Volume(170), Pan(14), InstrumentSlot(8), Beat(84, 7, 13), Note(40), Beat(6, 6, 13),
      Note(41), Note(43), Beat(84, 7, 13), Note(45), Beat(6, 6, 13), Note(47), Note(48),
      Beat(84, 7, 13), Note(47), Beat(12, 6, 13), Note(48), Beat(84, 7, 13), Note(50),
      Beat(12, 6, 13), Note(47), Ticks(6), Note(48), Note(47), Beat(84, 7, 13), Note(45),
      Vibrato(12, 40, 50), VibratoFade(48), Ticks(96), Tie, Fade(96, 0), Tie, Ticks(90), Rest,
      VibratoOff, Volume(170), Beat(6, 6, 13), Note(41)),
    [2] = Voice(
      Volume(255), Pan(10), InstrumentSlot(2), Beat(6, 4, 15), Note(21), Note(21), Ticks(12),
      Rest, Beat(12, 2, 15), Note(24), Beat(6, 4, 15), Note(21), Beat(12, 2, 15), Note(21),
      Beat(6, 4, 15), Note(21), Ticks(12), Note(16), Beat(24, 2, 15), Note(21), Beat(6, 4, 15),
      Note(21), Note(21), Ticks(12), Rest, Beat(12, 2, 15), Note(24), Beat(6, 4, 15), Note(21),
      Beat(12, 2, 15), Note(21), Beat(6, 4, 15), Note(21), Ticks(12), Note(16), Beat(24, 2, 15),
      Note(21), Beat(6, 4, 15), Note(19), Note(19), Ticks(12), Rest, Beat(12, 2, 15), Note(23),
      Beat(6, 4, 15), Note(19), Beat(12, 2, 15), Note(19), Beat(6, 4, 15), Note(19), Ticks(12),
      Note(14), Beat(24, 2, 15), Note(19), Beat(6, 4, 15), Note(19), Note(19), Ticks(12), Rest,
      Beat(12, 2, 15), Note(23), Beat(6, 4, 15), Note(19), Beat(12, 2, 15), Note(19),
      Beat(6, 4, 15), Note(19), Ticks(12), Note(14), Beat(24, 2, 15), Note(19), Beat(6, 4, 15),
      Note(21), Note(21), Ticks(12), Rest, Beat(12, 2, 15), Note(24), Beat(6, 4, 15), Note(21),
      Beat(12, 2, 15), Note(21), Beat(6, 4, 15), Note(21), Ticks(12), Note(16), Beat(24, 2, 15),
      Note(21), Beat(6, 4, 15), Note(21), Note(21), Ticks(12), Rest, Beat(12, 2, 15), Note(24),
      Beat(6, 4, 15), Note(21), Beat(12, 2, 15), Note(21), Beat(6, 4, 15), Note(21), Ticks(12),
      Note(16), Beat(24, 2, 15), Note(21), Beat(6, 4, 15), Note(21), Note(21), Ticks(12), Rest,
      Beat(12, 2, 15), Note(24), Beat(6, 4, 15), Note(21), Beat(12, 2, 15), Note(21),
      Beat(6, 4, 15), Note(21), Ticks(12), Note(16), Beat(24, 2, 15), Note(21), Beat(6, 4, 15),
      Note(21), Note(21), Ticks(12), Rest, Beat(12, 2, 15), Note(24), Beat(6, 4, 15), Note(21),
      Beat(12, 2, 15), Note(21), Beat(6, 4, 15), Note(21), Ticks(12), Note(16), Beat(24, 2, 15),
      Note(21)),
    [3] = Voice(
      Volume(130), Pan(7), InstrumentSlot(8), Tune(2), Ticks(5), Rest, Beat(84, 7, 13), Note(40),
      Beat(6, 6, 13), Note(41), Note(43), Beat(84, 7, 13), Note(45), Beat(6, 6, 13), Note(47),
      Note(48), Beat(84, 7, 13), Note(47), Beat(12, 6, 13), Note(48), Beat(84, 7, 13), Note(50),
      Beat(12, 6, 13), Note(47), Ticks(6), Note(48), Note(47), Beat(84, 7, 13), Note(45),
      Vibrato(12, 38, 50), VibratoFade(48), Ticks(96), Tie, Fade(96, 0), Tie, Ticks(90), Rest,
      VibratoOff, Volume(130), Beat(1, 6, 13), Note(41)),
    [4] = Voice(
      InstrumentSlot(4), Pan(17), Volume(180), Beat(36, 7, 13), Note(45), Ticks(24), Note(57),
      Ticks(36), Note(45), Ticks(96), Rest, Ticks(36), Note(43), Ticks(24), Note(55), Ticks(36),
      Note(43), Ticks(96), Rest, Ticks(36), Note(45), Ticks(24), Note(57), Ticks(36), Note(45),
      Ticks(96), Rest, Ticks(36), Note(45), Ticks(24), Note(57), Ticks(36), Note(45), Ticks(12),
      Note(45), Ticks(6), Note(52), Ticks(12), Note(45), Ticks(6), Note(53), Ticks(12), Note(45),
      Note(55), Ticks(6), Note(45), Ticks(30), Note(57)),
    [5] = Voice(
      InstrumentSlot(4), Pan(3), Volume(150), Ticks(7), Rest, Beat(36, 7, 13), Note(45),
      Ticks(24), Note(57), Ticks(36), Note(45), Ticks(96), Rest, Ticks(36), Note(43), Ticks(24),
      Note(55), Ticks(36), Note(43), Ticks(96), Rest, Ticks(36), Note(45), Ticks(24), Note(57),
      Ticks(36), Note(45), Ticks(96), Rest, Ticks(36), Note(45), Ticks(24), Note(57), Ticks(36),
      Note(45), Ticks(12), Note(45), Ticks(6), Note(52), Ticks(12), Note(45), Ticks(6), Note(53),
      Ticks(12), Note(45), Note(55), Ticks(6), Note(45), Ticks(23), Note(57)),
    [6] = Voice(
      InstrumentSlot(3), Pan(7), Volume(255), Beat(96, 7, 9), Note(40), Note(40), Note(38),
      Note(38), Note(40), Note(40), Note(40), Note(40)),
    [7] = Voice(
      InstrumentSlot(3), Pan(13), Volume(255), Beat(96, 7, 9), Note(36), Note(36), Note(35),
      Note(35), Note(36), Note(36), Note(36), Note(36)),
  },
  { /* Phrase 1 */
    [0] = Voice(
      Beat(6, 7, 15), Drum(1), Ticks(18), Drum(1), Ticks(36), Drum(2), Ticks(12), Drum(1),
      Ticks(24), Drum(2), Ticks(6), Drum(1), Ticks(18), Drum(1), Ticks(36), Drum(2), Ticks(12),
      Drum(1), Ticks(24), Drum(2), Ticks(6), Drum(1), Ticks(18), Drum(1), Ticks(36), Drum(2),
      Ticks(12), Drum(1), Ticks(24), Drum(2), Ticks(6), Drum(1), Ticks(18), Drum(1), Ticks(36),
      Drum(2), Ticks(12), Drum(1), Ticks(24), Drum(2), Ticks(6), Drum(1), Ticks(18), Drum(1),
      Ticks(36), Drum(2), Ticks(12), Drum(1), Ticks(24), Drum(2), Ticks(6), Drum(1), Ticks(18),
      Drum(1), Ticks(36), Drum(2), Ticks(12), Drum(1), Ticks(24), Drum(2), Ticks(6), Drum(1),
      Ticks(18), Drum(1), Ticks(36), Drum(2), Ticks(12), Drum(1), Ticks(24), Drum(2), Ticks(6),
      Drum(1), Ticks(18), Drum(1), Ticks(36), Drum(2), Ticks(12), Drum(1), Ticks(6), Drum(2),
      Drum(2), Ticks(12), Drum(2), EndPhrase),
    [1] = Voice(
      Beat(84, 7, 13), Note(40), Beat(6, 6, 13), Note(41), Note(43), Beat(48, 7, 13), Note(45),
      Beat(16, 6, 13), Note(52), Note(57), Note(57), Beat(84, 7, 13), Note(55), Beat(12, 6, 13),
      Note(57), Beat(48, 7, 13), Note(59), Beat(18, 6, 13), Note(59), Note(60), Ticks(12),
      Note(62), Ticks(6), Note(60), Note(59), Beat(84, 7, 13), Note(57), Vibrato(12, 30, 50),
      VibratoFade(48), Ticks(96), Tie, Fade(96, 0), Tie, VibratoOff, Rest),
    [2] = Voice(
      Beat(6, 4, 15), Note(21), Note(21), Ticks(12), Rest, Beat(12, 2, 15), Note(24),
      Beat(6, 4, 15), Note(21), Beat(12, 2, 15), Note(21), Beat(6, 4, 15), Note(21), Ticks(12),
      Note(16), Beat(24, 2, 15), Note(21), Beat(6, 4, 15), Note(21), Note(21), Ticks(12), Rest,
      Beat(12, 2, 15), Note(24), Beat(6, 4, 15), Note(21), Beat(12, 2, 15), Note(21),
      Beat(6, 4, 15), Note(21), Ticks(12), Note(16), Beat(24, 2, 15), Note(21), Beat(6, 4, 15),
      Note(19), Note(19), Ticks(12), Rest, Beat(12, 2, 15), Note(23), Beat(6, 4, 15), Note(19),
      Beat(12, 2, 15), Note(19), Beat(6, 4, 15), Note(19), Ticks(12), Note(14), Beat(24, 2, 15),
      Note(19), Beat(6, 4, 15), Note(19), Note(19), Ticks(12), Rest, Beat(12, 2, 15), Note(23),
      Beat(6, 4, 15), Note(19), Beat(12, 2, 15), Note(19), Beat(6, 4, 15), Note(19), Ticks(12),
      Note(14), Beat(24, 2, 15), Note(19), Beat(6, 4, 15), Note(21), Note(21), Ticks(12), Rest,
      Beat(12, 2, 15), Note(24), Beat(6, 4, 15), Note(21), Beat(12, 2, 15), Note(21),
      Beat(6, 4, 15), Note(21), Ticks(12), Note(16), Beat(24, 2, 15), Note(21), Beat(6, 4, 15),
      Note(21), Note(21), Ticks(12), Rest, Beat(12, 2, 15), Note(24), Beat(6, 4, 15), Note(21),
      Beat(12, 2, 15), Note(21), Beat(6, 4, 15), Note(21), Ticks(12), Note(16), Beat(24, 2, 15),
      Note(21), Beat(6, 4, 15), Note(21), Note(21), Ticks(12), Rest, Beat(12, 2, 15), Note(24),
      Beat(6, 4, 15), Note(21), Beat(12, 2, 15), Note(21), Beat(6, 4, 15), Note(21), Ticks(12),
      Note(16), Beat(24, 2, 15), Note(21), Beat(6, 4, 15), Note(21), Note(21), Ticks(12), Rest,
      Beat(12, 2, 15), Note(24), Beat(6, 4, 15), Note(21), Beat(12, 2, 15), Note(21),
      Beat(6, 4, 15), Note(21), Ticks(12), Note(16), Beat(24, 2, 15), Note(21)),
    [3] = Voice(
      Ticks(5), Rest, Beat(84, 7, 13), Note(40), Beat(6, 6, 13), Note(41), Note(43),
      Beat(48, 7, 13), Note(45), Beat(16, 6, 13), Note(52), Note(57), Note(57), Beat(84, 7, 13),
      Note(55), Beat(12, 6, 13), Note(57), Beat(48, 7, 13), Note(59), Beat(18, 6, 13), Note(59),
      Note(60), Ticks(12), Note(62), Ticks(6), Note(60), Note(59), Beat(84, 7, 13), Note(57),
      Vibrato(12, 30, 50), VibratoFade(48), Ticks(96), Tie, Fade(96, 0), Tie, VibratoOff,
      Ticks(91), Rest),
    [4] = Voice(
      InstrumentSlot(4), Pan(17), Volume(180), Beat(36, 7, 13), Note(45), Ticks(24), Note(57),
      Ticks(36), Note(45), Ticks(96), Rest, Ticks(36), Note(43), Ticks(24), Note(55), Ticks(36),
      Note(43), Ticks(96), Rest, Ticks(36), Note(45), Ticks(24), Note(57), Ticks(36), Note(45),
      Ticks(96), Rest, Ticks(36), Note(45), Ticks(24), Note(57), Ticks(36), Note(45), Ticks(6),
      Note(57), Note(48), Note(52), Note(45), Note(48), Note(40), Note(45), Note(36), Note(40),
      Note(33), Note(36), Note(28), Note(33), Note(24), Note(28), Note(21)),
    [5] = Voice(
      InstrumentSlot(4), Pan(3), Volume(150), Ticks(7), Rest, Beat(36, 7, 13), Note(45),
      Ticks(24), Note(57), Ticks(36), Note(45), Ticks(96), Rest, Ticks(36), Note(43), Ticks(24),
      Note(55), Ticks(36), Note(43), Ticks(96), Rest, Ticks(36), Note(45), Ticks(24), Note(57),
      Ticks(36), Note(45), Ticks(96), Rest, Ticks(36), Note(45), Ticks(24), Note(57), Ticks(36),
      Note(45), Ticks(6), Note(57), Note(48), Note(52), Note(45), Note(48), Note(40), Note(45),
      Note(36), Note(40), Note(33), Note(36), Note(28), Note(33), Note(24), Ticks(5), Note(28)),
    [6] = Voice(
      InstrumentSlot(3), Pan(7), Volume(255), Beat(96, 7, 9), Note(40), Note(40), Note(38),
      Note(38), Note(40), Note(40), Note(40), Note(40)),
    [7] = Voice(
      InstrumentSlot(3), Pan(13), Volume(255), Beat(96, 7, 9), Note(36), Note(36), Note(35),
      Note(35), Note(36), Note(36), Note(36), Note(36)),
  },
  { /* Phrase 2 */
    [0] = Voice(
      Beat(6, 7, 15), Drum(1), Ticks(18), Drum(1), Ticks(12), Drum(2), Ticks(24), Drum(1),
      Ticks(12), Drum(1), Ticks(24), Drum(2), Ticks(6), Drum(1), Ticks(18), Drum(1), Ticks(36),
      Drum(2), Ticks(12), Drum(1), Ticks(18), Drum(2), Ticks(6), Drum(1), EndPhrase),
    [1] = Voice(
      Volume(170), Beat(12, 6, 13), Note(57), Ticks(6), Note(57), Ticks(12), Note(57), Ticks(6),
      Note(55), Note(57), Note(55), Beat(36, 4, 13), Note(57), Beat(6, 6, 13), Note(57),
      Note(57), Ticks(12), Note(59), Ticks(6), Note(59), Ticks(18), Note(59), Ticks(12),
      Note(59), Ticks(24), Note(60), Note(59)),
    [2] = Voice(
      Beat(6, 4, 15), Note(21), Ticks(18), Note(21), Ticks(12), Note(24), Note(21), Ticks(6),
      Note(17), Ticks(18), Note(17), Ticks(12), Note(21), Note(17), Ticks(6), Note(19),
      Ticks(18), Note(19), Ticks(12), Note(23), Note(19), Ticks(6), Note(24), Ticks(12),
      Note(24), Ticks(6), Note(19), Note(23), Ticks(12), Note(23), Ticks(6), Note(19)),
    [3] = Voice(
      Volume(130), Beat(5, 6, 13), Tie, Ticks(12), Note(57), Ticks(6), Note(57), Ticks(12),
      Note(57), Ticks(6), Note(55), Note(57), Note(55), Beat(36, 4, 13), Note(57),
      Beat(6, 6, 13), Note(57), Note(57), Ticks(12), Note(59), Ticks(6), Note(59), Ticks(18),
      Note(59), Ticks(12), Note(59), Ticks(24), Note(60), Ticks(19), Note(59)),
    [4] = Voice(
      Beat(60, 7, 13), Note(52), Ticks(12), Note(41), Note(45), Note(48), Ticks(60), Note(50),
      Ticks(12), Note(43), Note(47), Note(50)),
    [5] = Voice(
      Beat(7, 7, 13), Tie, Ticks(60), Note(52), Ticks(12), Note(41), Note(45), Note(48),
      Ticks(60), Note(50), Ticks(12), Note(43), Note(47), Ticks(5), Note(50)),
    [6] = Voice(
      Beat(48, 7, 9), Note(40), Note(41), Note(43), Note(43)),
    [7] = Voice(
      Beat(48, 7, 9), Note(36), Note(36), Note(38), Note(40)),
  },
  { /* Phrase 3 */
    [0] = Voice(
      Beat(6, 7, 15), Drum(1), Ticks(18), Drum(1), Ticks(12), Drum(2), Ticks(24), Drum(1),
      Ticks(12), Drum(1), Ticks(24), Drum(2), Ticks(6), Drum(1), Ticks(18), Drum(1), Ticks(12),
      Drum(2), Ticks(11), Drum(1), Beat(1, 7, 9), Drum(2), Beat(12, 7, 15), Drum(2), Ticks(11),
      Drum(1), Beat(1, 7, 9), Drum(2), Beat(12, 7, 15), Drum(2), Drum(1), EndPhrase),
    [1] = Voice(
      Beat(12, 6, 13), Note(57), Ticks(6), Note(57), Ticks(12), Note(57), Ticks(6), Note(55),
      Note(57), Note(55), Beat(36, 4, 13), Note(57), Beat(6, 6, 13), Note(57), Note(57),
      Ticks(12), Note(55), Ticks(6), Note(55), Ticks(12), Note(55), Ticks(6), Note(52),
      Ticks(12), Note(55), Ticks(48), Note(57)),
    [2] = Voice(
      Beat(6, 4, 15), Note(21), Ticks(18), Note(21), Ticks(12), Note(24), Note(21), Ticks(6),
      Note(17), Ticks(18), Note(17), Ticks(12), Note(21), Note(17), Ticks(6), Note(19),
      Ticks(18), Note(19), Ticks(12), Note(23), Note(19), Ticks(24), Note(21), Note(21)),
    [3] = Voice(
      Volume(140), Beat(5, 6, 13), Tie, Ticks(12), Note(57), Ticks(6), Note(57), Ticks(12),
      Note(57), Ticks(6), Note(55), Note(57), Note(55), Beat(36, 4, 13), Note(57),
      Beat(6, 6, 13), Note(57), Note(57), Ticks(12), Note(55), Ticks(6), Note(55), Ticks(12),
      Note(55), Ticks(6), Note(52), Ticks(12), Note(55), Ticks(43), Note(57)),
    [4] = Voice(
      Beat(60, 7, 13), Note(52), Ticks(12), Note(41), Note(45), Note(48), Ticks(48), Note(50),
      Ticks(24), Note(52), Note(52)),
    [5] = Voice(
      Beat(7, 7, 13), Tie, Ticks(60), Note(52), Ticks(12), Note(41), Note(45), Note(48),
      Ticks(48), Note(50), Ticks(24), Note(52), Ticks(17), Note(52)),
    [6] = Voice(
      Beat(48, 7, 9), Note(40), Note(41), Note(43), Note(45)),
    [7] = Voice(
      Beat(48, 7, 9), Note(36), Note(36), Note(38), Note(40), EndPhrase),
  },
};

/* Song A08 */
static const SongStep orderA08[] = {
  Play(0), Play(0), Play(1), Play(2), Repeat(255, 0),
};
static const Phrase phrasesA08[] = {
  { /* Phrase 0 */
    [0] = Voice(
      DrumBase(11), InstrumentSlot(0), Pan(15), Volume(220), MasterVolume(180), Tempo(18),
      Echo(255, 70, 80), EchoDelay(2, 50, 1), Ticks(24), Rest, Beat(24, 6, 15), Note(44),
      Ticks(48), Note(43), Ticks(12), Tie, Note(39), Note(44), Ticks(24), Note(43), Ticks(12),
      Note(39), Note(44), Note(43), Ticks(72), Note(42), Ticks(6), Note(40), Note(39), Ticks(12),
      Note(37), Ticks(96), Note(39), EndPhrase),
    [1] = Voice(
      InstrumentSlot(0), Pan(10), Volume(200), Ticks(24), Rest, Beat(24, 6, 15), Note(35),
      Ticks(48), Note(35), Ticks(12), Tie, Note(35), Note(35), Ticks(24), Note(35), Ticks(12),
      Note(35), Note(35), Note(35), Ticks(72), Note(35), Ticks(6), Note(35), Note(35), Ticks(12),
      Note(35), Ticks(96), Note(35)),
    [2] = Voice(
      InstrumentSlot(0), Pan(11), Volume(255), Beat(96, 7, 15), Note(20), Tie, Tie, Tie),
    [3] = Voice(
      InstrumentSlot(0), Pan(9), Volume(200), Beat(96, 7, 15), Note(32), Tie, Tie, Tie),
    [4] = Voice(
      InstrumentSlot(1), Pan(5), Volume(230), Beat(6, 6, 13), Note(44), Note(47), Note(44),
      Note(39), Note(44), Note(47), Note(44), Note(39), Note(44), Note(47), Note(44), Note(39),
      Note(44), Note(47), Note(44), Note(39), Note(44), Note(47), Note(44), Note(39), Note(44),
      Note(47), Note(44), Note(39), Note(44), Note(47), Note(44), Note(39), Note(44), Note(47),
      Note(44), Note(39), Note(44), Note(47), Note(44), Note(39), Note(44), Note(47), Note(44),
      Note(39), Note(44), Note(47), Note(44), Note(39), Note(44), Note(47), Note(44), Note(39),
      Note(44), Note(47), Note(44), Note(39), Note(44), Note(47), Note(44), Note(39), Note(44),
      Note(47), Note(44), Note(39), Note(44), Note(47), Note(44), Note(39)),
    [5] = Voice(
      InstrumentSlot(4), Pan(19), Volume(180), Ticks(96), Rest, Rest, Rest, Beat(6, 4, 13),
      Note(49), Note(51), Note(47), Note(49), Note(44), Note(47), Note(42), Note(44), Note(39),
      Note(42), Note(37), Note(39), Note(35), Note(37), Note(32), Note(35)),
    [6] = Voice(
      InstrumentSlot(0), Pan(5), Volume(180), Ticks(29), Rest, Beat(24, 6, 15), Note(44),
      Ticks(48), Note(43), Ticks(12), Tie, Note(39), Note(44), Ticks(24), Note(43), Ticks(12),
      Note(39), Note(44), Note(43), Ticks(72), Note(42), Ticks(6), Note(40), Note(39), Ticks(12),
      Note(37), Ticks(91), Note(39)),
    [7] = Voice(
      InstrumentSlot(4), Pan(1), Volume(150), Tune(20), Ticks(101), Rest, Ticks(96), Rest, Rest,
      Beat(6, 4, 13), Note(49), Note(51), Note(47), Note(49), Note(44), Note(47), Note(42),
      Note(44), Note(39), Note(42), Note(37), Note(39), Note(35), Note(37), Note(32), Ticks(1),
      Note(35)),
  },
  { /* Phrase 1 */
    [0] = Voice(
      Ticks(24), Rest, Beat(24, 4, 8), Note(39), Note(39), Note(39), Note(38), Note(38),
      Note(38), Note(38), Rest, Note(39), Note(39), Note(39), Note(39), Note(39), Note(39),
      Note(39), EndPhrase),
    [1] = Voice(
      Ticks(24), Rest, Beat(24, 4, 8), Note(35), Note(35), Note(35), Note(35), Note(35),
      Note(35), Note(35), Rest, Note(37), Note(37), Note(37), Note(35), Note(35), Note(35),
      Note(35)),
    [2] = Voice(
      Beat(96, 7, 9), Note(20), Tie, Note(20), Ticks(48), Tie, Beat(16, 7, 5), Note(23),
      Note(22), Note(18)),
    [3] = Voice(
      Beat(96, 7, 9), Note(32), Tie, Note(32), Ticks(48), Tie, Beat(16, 7, 5), Note(35),
      Note(34), Note(30)),
    [4] = Voice(
      Volume(170), Beat(6, 6, 13), Note(44), Note(47), Note(44), Note(39), Note(44), Note(47),
      Note(44), Note(39), Note(44), Note(47), Note(44), Note(39), Note(44), Note(47), Note(44),
      Note(39), Note(44), Note(47), Note(44), Note(38), Note(44), Note(47), Note(44), Note(38),
      Note(44), Note(47), Note(44), Note(38), Note(44), Note(47), Note(44), Note(38), Note(44),
      Note(49), Note(44), Note(39), Note(44), Note(49), Note(44), Note(39), Note(44), Note(49),
      Note(44), Note(39), Note(44), Note(49), Note(44), Note(39), Note(44), Note(47), Note(44),
      Note(39), Note(44), Note(47), Note(44), Note(39), Note(44), Note(47), Note(44), Note(39),
      Note(44), Note(47), Note(44), Note(39)),
    [5] = Voice(
      InstrumentSlot(0), Pan(5), Volume(180), Ticks(29), Rest, Beat(24, 4, 8), Note(39),
      Note(39), Note(39), Note(38), Note(38), Note(38), Note(38), Rest, Note(39), Note(39),
      Note(39), Note(39), Note(39), Note(39), Ticks(19), Note(39)),
  },
  { /* Phrase 2 */
    [0] = Voice(
      Ticks(24), Rest, Beat(24, 4, 15), Note(39), Note(39), Note(39), Note(38), Note(38),
      Note(38), Note(38), Rest, Beat(24, 4, 9), Note(39), Note(39), Note(39), Note(39), Note(39),
      Note(39), Note(39), EndPhrase),
    [1] = Voice(
      Ticks(24), Rest, Beat(24, 4, 15), Note(35), Note(35), Note(35), Note(35), Note(35),
      Note(35), Note(35), Rest, Beat(24, 4, 9), Note(37), Note(37), Note(37), Note(35), Note(35),
      Note(35), Note(35)),
    [2] = Voice(
      Beat(96, 7, 15), Note(20), Tie, Beat(96, 7, 11), Note(20), Ticks(48), Tie, Ticks(18),
      Note(16), Note(18), Ticks(12), Note(22)),
    [3] = Voice(
      Beat(96, 7, 15), Note(32), Tie, Beat(96, 7, 11), Note(32), Ticks(48), Tie, Ticks(18),
      Note(28), Note(30), Ticks(12), Note(34)),
    [4] = Voice(
      Volume(255), Beat(6, 6, 13), Note(44), Note(47), Note(44), Note(39), Note(44), Note(47),
      Note(44), Note(39), Note(44), Note(47), Note(44), Note(39), Note(44), Note(47), Note(44),
      Note(39), Note(44), Note(47), Note(44), Note(38), Note(44), Note(47), Note(44), Note(38),
      Note(44), Note(47), Note(44), Note(38), Note(44), Note(47), Note(44), Note(38),
      Volume(170), Note(44), Note(49), Note(44), Note(39), Note(44), Note(49), Note(44),
      Note(39), Note(44), Note(49), Note(44), Note(39), Note(44), Note(49), Note(44), Note(39),
      Note(44), Note(47), Note(44), Note(39), Note(44), Note(47), Note(44), Note(39), Note(44),
      Note(47), Note(44), Note(39), Note(44), Note(47), Note(44), Note(39)),
    [5] = Voice(
      Ticks(29), Rest, Beat(24, 4, 15), Note(39), Note(39), Note(39), Note(38), Note(38),
      Note(38), Note(38), Rest, Beat(24, 4, 9), Note(39), Note(39), Note(39), Note(39), Note(39),
      Note(39), Ticks(19), Note(39), EndPhrase),
  },
};

/* Song A09 */
static const SongStep orderA09[] = {
  Play(0), Play(1), Play(0), Play(2), Play(3), Play(4), Play(5), Repeat(255, 0),
};
static const Phrase phrasesA09[] = {
  { /* Phrase 0 */
    [0] = Voice(
      DrumBase(11), Echo(255, 65, 75), EchoDelay(2, 35, 1), MasterVolume(200), Volume(255),
      Pan(10), Tempo(24), Beat(1, 7, 15), Drum(1), Ticks(23), Drum(2), Ticks(1), Drum(1),
      Ticks(35), Drum(2), Ticks(12), Drum(1), Ticks(24), Drum(2), Drum(1), Ticks(12), Drum(2),
      Drum(1), Ticks(24), Drum(1), Drum(2), Drum(1), Ticks(12), Drum(2), Drum(1), Ticks(24),
      Drum(1), Drum(2), EndPhrase),
    [1] = Voice(
      InstrumentSlot(1), Volume(190), Pan(15), Beat(24, 2, 13), Note(52), Note(55),
      Beat(12, 1, 13), Note(60), Beat(24, 6, 13), Note(60), Beat(12, 3, 13), Note(64), Note(62),
      Note(60), Note(59), Note(57), Note(55), Note(53), Beat(24, 4, 13), Note(55),
      Beat(12, 2, 13), Note(57), Beat(6, 6, 13), Note(57), Note(55), Beat(24, 5, 13), Note(53),
      Beat(12, 2, 13), Note(55), Beat(6, 6, 13), Note(55), Note(53), Beat(24, 5, 13), Note(52)),
    [2] = Voice(
      InstrumentSlot(1), Volume(190), Pan(5), Beat(24, 2, 13), Note(52), Note(55),
      Beat(12, 1, 13), Note(60), Beat(24, 6, 13), Note(60), Beat(12, 3, 13), Note(64), Note(62),
      Note(60), Note(59), Note(57), Note(55), Note(53), Beat(24, 4, 13), Note(55),
      Beat(12, 2, 13), Note(57), Beat(6, 6, 13), Note(57), Note(55), Beat(24, 5, 13), Note(53),
      Beat(12, 2, 13), Note(55), Beat(6, 6, 13), Note(55), Note(53), Beat(24, 5, 13), Note(52)),
    [3] = Voice(
      InstrumentSlot(0), Volume(180), Pan(10), Beat(24, 6, 15), Note(24), Beat(36, 1, 15),
      Note(23), Beat(24, 6, 15), Note(21), Ticks(12), Note(19), Ticks(24), Note(26), Note(26),
      Note(19), Note(19), Note(17), Note(17), Note(24), Note(24)),
    [4] = Voice(
      InstrumentSlot(0), Volume(130), Pan(3), Beat(24, 6, 13), Note(43), Beat(36, 1, 13),
      Note(43), Beat(24, 6, 13), Note(43), Ticks(12), Note(43), Ticks(48), Note(45), Note(47),
      Note(45), Note(43)),
    [5] = Voice(
      InstrumentSlot(0), Volume(130), Pan(11), Beat(24, 6, 13), Note(40), Beat(36, 1, 13),
      Note(40), Beat(24, 6, 13), Note(40), Ticks(12), Note(40), Ticks(48), Note(41), Note(43),
      Note(41), Note(40)),
    [6] = Voice(
      Volume(180), Pan(3), Beat(24, 0, 13), Drum(0), Beat(24, 0, 9), Drum(0), Ticks(12), Rest,
      Beat(12, 0, 11), Drum(0), Beat(12, 7, 15), Drum(0), Beat(12, 7, 3), Drum(0),
      Beat(12, 0, 11), Drum(0), Beat(12, 0, 3), Drum(0), Beat(12, 0, 15), Drum(0),
      Beat(12, 0, 7), Drum(0), Beat(12, 5, 11), Drum(0), Beat(12, 0, 3), Drum(0),
      Beat(12, 0, 15), Drum(0), Beat(12, 0, 7), Drum(0), Beat(12, 0, 11), Drum(0),
      Beat(12, 0, 3), Drum(0), Beat(12, 0, 15), Drum(0), Beat(12, 0, 7), Drum(0),
      Beat(12, 0, 11), Drum(0), Beat(12, 0, 3), Drum(0), Beat(12, 0, 15), Drum(0),
      Beat(12, 0, 7), Drum(0)),
  },
  { /* Phrase 1 */
    [0] = Voice(
      Beat(24, 7, 15), Drum(1), Drum(2), Ticks(12), Drum(1), Drum(1), Drum(2), Drum(1),
      EndPhrase),
    [1] = Voice(
      Beat(12, 2, 13), Note(50), Beat(6, 6, 13), Note(50), Note(48), Beat(12, 1, 13), Note(50),
      Beat(12, 3, 13), Note(52), Beat(24, 6, 13), Note(53), Note(55)),
    [2] = Voice(
      Beat(12, 2, 13), Note(50), Beat(6, 6, 13), Note(50), Note(48), Beat(12, 1, 13), Note(50),
      Beat(12, 3, 13), Note(52), Beat(24, 6, 13), Note(53), Note(55)),
    [3] = Voice(
      Beat(24, 6, 15), Note(26), Note(26), Note(19), Ticks(12), Note(21), Note(23)),
    [4] = Voice(
      Beat(48, 6, 13), Note(45), Note(47)),
    [5] = Voice(
      Beat(48, 6, 13), Note(41), Note(43)),
    [6] = Voice(
      Beat(12, 0, 11), Drum(0), Beat(12, 0, 3), Drum(0), Beat(12, 0, 15), Drum(0),
      Beat(12, 0, 7), Drum(0), Beat(12, 7, 11), Drum(0), Beat(12, 0, 3), Drum(0),
      Beat(12, 7, 15), Drum(0), Beat(12, 7, 3), Drum(0)),
  },
  { /* Phrase 2 */
    [0] = Voice(
      Beat(12, 7, 15), Drum(2), Drum(1), Drum(2), Drum(1), Drum(2), Ticks(6), Drum(2), Drum(2),
      Ticks(18), Drum(2), Ticks(6), Drum(2), EndPhrase),
    [1] = Voice(
      Beat(12, 2, 13), Note(50), Beat(6, 6, 13), Note(50), Note(48), Beat(12, 1, 13), Note(50),
      Beat(12, 6, 13), Note(52), Ticks(48), Note(48)),
    [2] = Voice(
      Beat(12, 2, 13), Note(50), Beat(6, 6, 13), Note(50), Note(48), Beat(12, 1, 13), Note(50),
      Beat(12, 6, 13), Note(52), Ticks(48), Note(48)),
    [3] = Voice(
      Beat(24, 6, 15), Note(26), Note(19), Ticks(48), Note(24)),
    [4] = Voice(
      Beat(24, 6, 13), Note(45), Note(47), Ticks(48), Note(48)),
    [5] = Voice(
      Beat(24, 6, 13), Note(41), Note(43), Ticks(48), Note(43)),
    [6] = Voice(
      Beat(12, 0, 11), Drum(0), Beat(12, 0, 3), Drum(0), Beat(12, 0, 15), Drum(0),
      Beat(12, 0, 7), Drum(0), Beat(12, 0, 11), Drum(0), Beat(12, 0, 3), Drum(0),
      Beat(12, 0, 15), Drum(0), Beat(12, 7, 7), Drum(0)),
  },
  { /* Phrase 3 */
    [0] = Voice(
      Beat(24, 7, 15), Drum(1), Ticks(12), Drum(2), Drum(1), Ticks(24), Drum(1), Drum(2),
      Drum(1), Ticks(12), Drum(2), Drum(1), Ticks(24), Drum(1), Drum(2), Drum(1), Ticks(12),
      Drum(2), Drum(1), Ticks(24), Drum(1), Drum(2), Drum(1), Ticks(12), Drum(2), Drum(1),
      Ticks(24), Drum(1), Drum(2), EndPhrase),
    [1] = Voice(
      Ticks(12), Rest, Beat(12, 4, 13), Note(50), Note(50), Beat(12, 6, 13), Note(52), Note(53),
      Ticks(24), Note(52), Ticks(12), Note(53), Ticks(36), Note(55), Ticks(6), Note(55),
      Note(57), Ticks(24), Note(55), Note(52), Ticks(12), Rest, Beat(12, 4, 13), Note(50),
      Note(50), Beat(12, 6, 13), Note(52), Ticks(18), Note(53), Note(52), Ticks(12), Note(53),
      Ticks(96), Note(55)),
    [2] = Voice(
      Ticks(12), Rest, Beat(12, 4, 13), Note(50), Note(50), Beat(12, 6, 13), Note(52), Note(53),
      Ticks(24), Note(52), Ticks(12), Note(53), Ticks(36), Note(55), Ticks(6), Note(55),
      Note(57), Ticks(24), Note(55), Note(52), Ticks(12), Rest, Beat(12, 4, 13), Note(50),
      Note(50), Beat(12, 6, 13), Note(52), Ticks(18), Note(53), Note(52), Ticks(12), Note(53),
      Ticks(96), Note(55)),
    [3] = Voice(
      Beat(24, 6, 15), Note(26), Note(26), Note(26), Note(26), Note(28), Note(28), Note(28),
      Note(28), Note(26), Note(26), Note(26), Note(26), Note(19), Note(19), Note(19), Note(19)),
    [4] = Voice(
      Beat(96, 6, 13), Note(45), Note(47), Note(45), Note(47)),
    [5] = Voice(
      Beat(96, 6, 13), Note(41), Note(43), Note(41), Note(43)),
    [6] = Voice(
      Beat(12, 0, 11), Drum(0), Beat(12, 0, 3), Drum(0), Beat(12, 0, 15), Drum(0),
      Beat(12, 0, 7), Drum(0), Beat(12, 0, 11), Drum(0), Beat(12, 0, 3), Drum(0),
      Beat(12, 0, 15), Drum(0), Beat(12, 0, 7), Drum(0), Beat(12, 0, 11), Drum(0),
      Beat(12, 0, 3), Drum(0), Beat(12, 0, 15), Drum(0), Beat(12, 0, 7), Drum(0),
      Beat(12, 0, 11), Drum(0), Beat(12, 0, 3), Drum(0), Beat(12, 0, 15), Drum(0),
      Beat(12, 0, 7), Drum(0), Beat(12, 0, 11), Drum(0), Beat(12, 0, 3), Drum(0),
      Beat(12, 0, 15), Drum(0), Beat(12, 0, 7), Drum(0), Beat(12, 0, 11), Drum(0),
      Beat(12, 0, 3), Drum(0), Beat(12, 0, 15), Drum(0), Beat(12, 0, 7), Drum(0),
      Beat(12, 0, 11), Drum(0), Beat(12, 0, 3), Drum(0), Beat(12, 0, 15), Drum(0),
      Beat(12, 0, 7), Drum(0), Beat(12, 0, 11), Drum(0), Beat(12, 0, 3), Drum(0),
      Beat(12, 0, 15), Drum(0), Beat(12, 7, 7), Drum(0)),
  },
  { /* Phrase 4 */
    [0] = Voice(
      Beat(24, 7, 15), Drum(1), Ticks(12), Drum(2), Drum(1), Ticks(24), Drum(1), Drum(2),
      Drum(1), Ticks(12), Drum(2), Drum(1), Ticks(24), Drum(1), Drum(2), Drum(1), Ticks(12),
      Drum(2), Drum(1), Ticks(24), Drum(1), Drum(2), Drum(1), Ticks(12), Drum(2), Drum(1),
      Ticks(24), Drum(1), Drum(2), EndPhrase),
    [1] = Voice(
      Volume(240), Ticks(12), Rest, Beat(12, 4, 13), Note(50), Note(50), Beat(12, 6, 13),
      Note(52), Note(53), Ticks(24), Note(52), Ticks(12), Note(53), Ticks(36), Note(55),
      Ticks(6), Note(55), Note(57), Ticks(24), Note(55), Note(52), Ticks(12), Rest,
      Beat(12, 4, 13), Note(50), Note(50), Beat(12, 6, 13), Note(52), Note(53), Ticks(24),
      Note(52), Ticks(12), Note(53), Ticks(72), Note(55), Ticks(24), Note(57)),
    [2] = Voice(
      Volume(220), Ticks(12), Rest, Beat(12, 4, 13), Note(47), Note(47), Beat(12, 6, 13),
      Note(48), Note(50), Ticks(24), Note(48), Ticks(12), Note(50), Ticks(36), Note(52),
      Ticks(6), Note(52), Note(53), Ticks(24), Note(52), Note(48), Ticks(12), Rest,
      Beat(12, 4, 13), Note(47), Note(47), Beat(12, 6, 13), Note(48), Note(50), Ticks(24),
      Note(48), Ticks(12), Note(50), Ticks(72), Note(50), Ticks(24), Note(52)),
    [3] = Voice(
      Beat(24, 6, 15), Note(26), Note(26), Note(26), Note(26), Note(28), Note(28), Note(28),
      Note(28), Note(26), Note(26), Note(26), Note(26), Note(19), Note(19), Note(19), Note(21)),
    [4] = Voice(
      Beat(96, 6, 13), Note(45), Note(47), Note(45), Ticks(72), Note(47), Ticks(24), Note(40)),
    [5] = Voice(
      Beat(96, 6, 13), Note(41), Note(43), Note(41), Ticks(72), Note(43), Ticks(24), Note(48)),
    [6] = Voice(
      Beat(12, 0, 11), Drum(0), Beat(12, 0, 3), Drum(0), Beat(12, 0, 15), Drum(0),
      Beat(12, 0, 7), Drum(0), Beat(12, 0, 11), Drum(0), Beat(12, 0, 3), Drum(0),
      Beat(12, 0, 15), Drum(0), Beat(12, 0, 7), Drum(0), Beat(12, 0, 11), Drum(0),
      Beat(12, 0, 3), Drum(0), Beat(12, 0, 15), Drum(0), Beat(12, 0, 7), Drum(0),
      Beat(12, 0, 11), Drum(0), Beat(12, 0, 3), Drum(0), Beat(12, 0, 15), Drum(0),
      Beat(12, 0, 7), Drum(0), Beat(12, 0, 11), Drum(0), Beat(12, 0, 3), Drum(0),
      Beat(12, 0, 15), Drum(0), Beat(12, 0, 7), Drum(0), Beat(12, 0, 11), Drum(0),
      Beat(12, 0, 3), Drum(0), Beat(12, 0, 15), Drum(0), Beat(12, 0, 7), Drum(0),
      Beat(12, 0, 11), Drum(0), Beat(12, 0, 3), Drum(0), Beat(12, 0, 15), Drum(0),
      Beat(12, 0, 7), Drum(0), Beat(12, 0, 11), Drum(0), Beat(12, 0, 3), Drum(0),
      Beat(12, 7, 15), Drum(0), Beat(12, 7, 3), Drum(0)),
  },
  { /* Phrase 5 */
    [0] = Voice(
      Beat(24, 7, 15), Drum(1), Ticks(12), Drum(2), Drum(1), Drum(1), Drum(2), Ticks(24),
      Drum(2), EndPhrase),
    [1] = Voice(
      Beat(24, 2, 13), Note(55), Beat(24, 6, 13), Note(57), Beat(24, 2, 13), Note(55), Rest),
    [2] = Voice(
      Beat(24, 2, 13), Note(50), Beat(24, 6, 13), Note(52), Beat(24, 2, 13), Note(50), Rest),
    [3] = Voice(
      Beat(24, 6, 15), Note(19), Note(21), Note(19), Note(19)),
    [4] = Voice(
      Beat(24, 6, 13), Note(47), Note(48), Ticks(48), Note(47)),
    [5] = Voice(
      Beat(24, 6, 13), Note(38), Note(40), Ticks(48), Note(38)),
    [6] = Voice(
      Beat(12, 0, 11), Drum(0), Beat(12, 0, 3), Drum(0), Beat(12, 0, 15), Drum(0),
      Beat(12, 0, 7), Drum(0), Beat(12, 0, 11), Drum(0), Beat(12, 0, 3), Drum(0),
      Beat(12, 0, 15), Drum(0), Beat(12, 0, 7), Drum(0), EndPhrase),
  },
};

/* Song A10 */
static const SongStep orderA10[] = {
  Play(0), Play(1), Play(0), Play(2), Repeat(255, 0),
};
static const Phrase phrasesA10[] = {
  { /* Phrase 0 */
    [0] = Voice(
      DrumBase(11), Echo(255, 100, 120), EchoDelay(2, 45, 1), MasterVolume(180), Tempo(16),
      InstrumentSlot(1), Volume(180), Pan(15), Beat(12, 5, 15), Note(64), Note(62), Note(60),
      Note(59), Ticks(36), Note(57), Ticks(6), Note(59), Note(60), EndPhrase),
    [1] = Voice(
      InstrumentSlot(2), Volume(255), Pan(10), Beat(60, 6, 15), Note(21), Ticks(6), Note(21),
      Ticks(12), Note(23), Note(24), Ticks(6), Note(21)),
    [2] = Voice(
      InstrumentSlot(5), Volume(150), Pan(18), Beat(48, 7, 13), Note(36), Note(36)),
    [3] = Voice(
      InstrumentSlot(5), Volume(150), Pan(2), Beat(48, 7, 13), Note(40), Note(41)),
    [4] = Voice(
      InstrumentSlot(1), Volume(150), Pan(9), Beat(48, 7, 13), Note(45), Note(45)),
    [5] = Voice(
      InstrumentSlot(1), Volume(160), Pan(5), Ticks(4), Rest, Beat(12, 5, 15), Note(64),
      Note(62), Note(60), Note(59), Ticks(36), Note(57), Ticks(6), Note(59), Ticks(2), Note(60)),
    [6] = Voice(
      InstrumentSlot(4), Volume(200), Pan(19), Ticks(48), Rest, Beat(6, 4, 13), Note(45),
      Note(57), Beat(6, 4, 9), Note(45), Note(57), Beat(6, 4, 5), Note(45), Note(57),
      Beat(6, 4, 1), Note(45), Note(57)),
    [7] = Voice(
      InstrumentSlot(4), Volume(170), Pan(1), Ticks(50), Rest, Beat(6, 4, 13), Note(45),
      Note(57), Beat(6, 4, 9), Note(45), Note(57), Beat(6, 4, 5), Note(45), Note(57),
      Beat(6, 4, 1), Note(45), Ticks(4), Note(57)),
  },
  { /* Phrase 1 */
    [0] = Voice(
      Beat(36, 6, 15), Note(59), Ticks(6), Note(60), Note(62), Ticks(24), Note(60),
      Beat(24, 4, 15), Note(62), EndPhrase),
    [1] = Voice(
      Beat(48, 6, 15), Note(23), Ticks(36), Note(24), Ticks(6), Note(31), Note(24)),
    [2] = Voice(
      Beat(48, 7, 13), Note(38), Ticks(24), Note(40), Note(38)),
    [3] = Voice(
      Beat(48, 7, 13), Note(43), Ticks(24), Note(43), Note(43)),
    [4] = Voice(
      Beat(48, 7, 13), Note(47), Ticks(24), Note(48), Note(47)),
    [5] = Voice(
      Ticks(4), Rest, Beat(36, 6, 15), Note(59), Ticks(6), Note(60), Note(62), Ticks(24),
      Note(60), Beat(20, 4, 15), Note(62)),
  },
  { /* Phrase 2 */
    [0] = Voice(
      Beat(36, 6, 15), Note(59), Ticks(12), Note(60), Ticks(48), Note(57), EndPhrase),
    [1] = Voice(
      Beat(48, 6, 15), Note(23), Ticks(24), Note(21), Ticks(12), Note(28), Note(24)),
    [2] = Voice(
      Beat(48, 7, 13), Note(38), Note(36)),
    [3] = Voice(
      Beat(48, 7, 13), Note(43), Note(40)),
    [4] = Voice(
      Beat(48, 7, 13), Note(47), Note(45)),
    [5] = Voice(
      Ticks(4), Rest, Beat(36, 6, 15), Note(59), Ticks(12), Note(60), Ticks(44), Note(57),
      EndPhrase),
  },
};

/* Song A11 */
static const SongStep orderA11[] = {
  Play(0), Play(0), Play(1), Play(2), Play(1), Play(3), Play(4), Play(5),
  Repeat(255, 0),
};
static const Phrase phrasesA11[] = {
  { /* Phrase 0 */
    [0] = Voice(
      DrumBase(11), Echo(255, 80, 90), EchoDelay(2, 40, 1), MasterVolume(200), Tempo(23),
      Volume(255), Pan(10), Beat(24, 7, 15), Drum(1), Drum(2), Drum(1), Drum(2), Drum(1),
      Drum(2), Drum(1), Drum(2), Drum(1), Drum(2), Drum(1), Drum(2), Drum(1), Drum(2), Ticks(12),
      Drum(2), Ticks(36), Drum(1), EndPhrase),
    [1] = Voice(
      Volume(180), Pan(8), InstrumentSlot(0), Beat(24, 7, 13), Note(44), Note(45),
      Beat(48, 6, 13), Note(41), Ticks(12), Note(44), Note(45), Ticks(72), Note(41),
      Beat(24, 7, 13), Note(44), Note(45), Beat(48, 6, 13), Note(41), Ticks(12), Note(44),
      Note(45), Ticks(24), Note(41), Ticks(12), Note(39), Note(41), Ticks(24), Rest),
    [2] = Voice(
      Volume(200), Pan(12), InstrumentSlot(7), Beat(24, 7, 13), Note(44), Note(45),
      Beat(48, 6, 13), Note(41), Ticks(12), Note(44), Note(45), Ticks(72), Note(41),
      Beat(24, 7, 13), Note(44), Note(45), Beat(48, 6, 13), Note(41), Ticks(12), Note(44),
      Note(45), Ticks(24), Note(41), Ticks(12), Note(39), Note(41), Ticks(24), Rest),
    [3] = Voice(
      Volume(255), Pan(10), InstrumentSlot(2), Beat(12, 4, 15), Note(24), Note(24), Note(24),
      Note(24), Note(24), Note(24), Note(24), Note(24), Note(24), Note(24), Note(24), Note(24),
      Note(24), Note(24), Note(24), Note(24), Note(24), Note(24), Note(24), Note(24), Note(24),
      Note(24), Note(24), Note(24), Note(24), Note(24), Note(24), Note(24), Beat(12, 5, 15),
      Note(22), Beat(12, 7, 15), Note(24), Ticks(24), Rest),
    [4] = Voice(
      Volume(200), Pan(18), InstrumentSlot(4), Ticks(60), Rest, Beat(12, 6, 13), Note(53),
      Note(56), Note(57), Ticks(96), Tie, Ticks(60), Rest, Ticks(12), Note(53), Note(56),
      Note(57), Ticks(96), Tie),
    [5] = Voice(
      Volume(170), Pan(2), InstrumentSlot(4), Ticks(5), Rest, Ticks(60), Rest, Beat(12, 6, 13),
      Note(53), Note(56), Note(57), Ticks(96), Tie, Ticks(60), Rest, Ticks(12), Note(53),
      Note(56), Note(57), Ticks(91), Tie),
    [6] = Voice(
      Volume(150), Pan(1), InstrumentSlot(3), Beat(6, 1, 13), Note(56), Note(57), Note(56),
      Note(53), Note(56), Note(57), Note(56), Note(53), Note(56), Note(57), Note(56), Note(53),
      Note(56), Note(57), Note(56), Note(53), Note(56), Note(57), Note(56), Note(53), Note(56),
      Note(57), Note(56), Note(53), Note(56), Note(57), Note(56), Note(53), Note(56), Note(57),
      Note(56), Note(53), Note(56), Note(57), Note(56), Note(53), Note(56), Note(57), Note(56),
      Note(53), Note(56), Note(57), Note(56), Note(53), Note(56), Note(57), Note(56), Note(53),
      Note(56), Note(57), Note(56), Note(53), Note(56), Note(57), Note(56), Note(53), Note(51),
      Note(51), Note(53), Ticks(30), Rest),
  },
  { /* Phrase 1 */
    [0] = Voice(
      Beat(24, 7, 15), Drum(1), Drum(2), Drum(1), Drum(2), EndPhrase),
    [1] = Voice(
      Beat(12, 6, 13), Note(44), Beat(12, 2, 13), Note(41), Note(41), Note(41), Beat(12, 6, 13),
      Note(46), Beat(12, 2, 13), Note(41), Note(41), Note(41)),
    [2] = Voice(
      Beat(12, 6, 13), Note(44), Beat(12, 2, 13), Note(41), Note(41), Note(41), Beat(12, 6, 13),
      Note(46), Beat(12, 2, 13), Note(41), Note(41), Note(41)),
    [3] = Voice(
      Beat(12, 4, 15), Note(17), Note(17), Note(17), Note(17), Note(22), Note(22), Note(22),
      Note(22)),
    [4] = Voice(
      Ticks(12), Rest, Beat(12, 6, 13), Note(53), Ticks(6), Note(56), Ticks(12), Note(58),
      Ticks(54), Note(53)),
    [5] = Voice(
      Ticks(17), Rest, Beat(12, 6, 13), Note(53), Ticks(6), Note(56), Ticks(12), Note(58),
      Ticks(49), Note(53)),
    [6] = Voice(
      Beat(6, 1, 13), Note(56), Note(57), Note(56), Note(53), Note(56), Note(57), Note(56),
      Note(53), Note(58), Note(59), Note(58), Note(53), Note(58), Note(59), Note(58), Note(53)),
  },
  { /* Phrase 2 */
    [0] = Voice(
      Beat(24, 7, 15), Drum(1), Drum(2), Drum(1), Drum(2), EndPhrase),
    [1] = Voice(
      Beat(6, 6, 13), Note(44), Note(41), Beat(12, 3, 13), Note(41), Beat(6, 6, 13), Note(46),
      Note(41), Beat(12, 3, 13), Note(41), Beat(6, 6, 13), Note(48), Note(41), Beat(12, 2, 13),
      Note(41), Note(41), Beat(12, 6, 13), Note(41)),
    [2] = Voice(
      Beat(6, 6, 13), Note(44), Note(41), Beat(12, 3, 13), Note(41), Beat(6, 6, 13), Note(46),
      Note(41), Beat(12, 3, 13), Note(41), Beat(6, 6, 13), Note(48), Note(41), Beat(12, 2, 13),
      Note(41), Note(41), Beat(12, 6, 13), Note(41)),
    [3] = Voice(
      Beat(12, 4, 15), Note(17), Note(17), Note(17), Note(17), Note(24), Note(24), Note(24),
      Note(24)),
    [4] = Voice(
      Ticks(12), Rest, Beat(12, 6, 13), Note(53), Ticks(6), Note(60), Ticks(12), Note(53),
      Ticks(54), Note(53)),
    [5] = Voice(
      Ticks(17), Rest, Beat(12, 6, 13), Note(53), Ticks(6), Note(60), Ticks(12), Note(53),
      Ticks(49), Note(53)),
    [6] = Voice(
      Beat(6, 1, 13), Note(56), Note(57), Note(56), Note(53), Note(56), Note(57), Note(56),
      Note(53), Note(58), Note(59), Note(58), Note(53), Note(58), Note(59), Note(58), Note(53)),
  },
  { /* Phrase 3 */
    [0] = Voice(
      Beat(24, 7, 15), Drum(1), Drum(2), Drum(1), Drum(2), EndPhrase),
    [1] = Voice(
      Beat(6, 6, 13), Note(44), Note(41), Beat(12, 3, 13), Note(41), Beat(12, 6, 13), Note(46),
      Beat(12, 2, 13), Note(41), Beat(12, 6, 13), Note(48), Beat(12, 2, 13), Note(41), Note(41),
      Beat(12, 6, 13), Note(41)),
    [2] = Voice(
      Beat(6, 6, 13), Note(44), Note(41), Beat(12, 3, 13), Note(41), Beat(12, 6, 13), Note(46),
      Beat(12, 2, 13), Note(41), Beat(12, 6, 13), Note(48), Beat(12, 2, 13), Note(41), Note(41),
      Beat(12, 6, 13), Note(41)),
    [3] = Voice(
      Beat(12, 4, 15), Note(17), Note(17), Note(17), Note(17), Note(24), Note(24), Note(24),
      Note(24)),
    [4] = Voice(
      Ticks(12), Rest, Beat(12, 6, 13), Note(53), Ticks(6), Note(60), Ticks(12), Note(53),
      Ticks(54), Note(53)),
    [5] = Voice(
      Ticks(17), Rest, Beat(12, 6, 13), Note(53), Ticks(6), Note(60), Ticks(12), Note(53),
      Ticks(49), Note(53)),
    [6] = Voice(
      Beat(6, 1, 13), Note(56), Note(57), Note(56), Note(53), Note(56), Note(57), Note(56),
      Note(53), Note(58), Note(59), Note(58), Note(53), Note(58), Note(59), Note(58), Note(53)),
  },
  { /* Phrase 4 */
    [0] = Voice(
      Beat(24, 7, 15), Drum(1), Drum(2), Drum(1), Drum(2), Drum(1), Drum(2), Ticks(12), Drum(1),
      Drum(1), Ticks(24), Drum(2), EndPhrase),
    [1] = Voice(
      Beat(6, 6, 13), Note(34), Note(35), Note(36), Note(37), Note(38), Note(39), Note(40),
      Note(41), Note(42), Note(43), Note(44), Note(45), Note(46), Note(47), Note(48), Note(49),
      Ticks(96), Note(48)),
    [2] = Voice(
      Beat(6, 6, 13), Note(34), Note(35), Note(36), Note(37), Note(38), Note(39), Note(40),
      Note(41), Note(42), Note(43), Note(44), Note(45), Note(46), Note(47), Note(48), Note(49),
      Ticks(96), Note(48)),
    [3] = Voice(
      Beat(12, 4, 15), Note(25), Note(25), Note(25), Note(25), Note(25), Note(25), Note(25),
      Note(25), Note(24), Note(23), Note(24), Note(23), Note(24), Note(23), Note(24), Note(23)),
    [4] = Voice(
      Ticks(96), Rest, Beat(24, 6, 13), Note(60), Note(60), Note(60), Note(60)),
    [5] = Voice(
      Ticks(96), Rest, Ticks(5), Rest, Beat(24, 6, 13), Note(60), Note(60), Note(60), Ticks(19),
      Note(60)),
    [6] = Voice(
      Beat(6, 1, 13), Note(61), Note(60), Note(59), Note(60), Note(61), Note(60), Note(59),
      Note(60), Note(61), Note(60), Note(59), Note(60), Note(61), Note(60), Note(59), Note(60),
      Note(60), Note(59), Note(58), Note(59), Note(60), Note(59), Note(58), Note(59), Note(60),
      Note(59), Note(58), Note(59), Note(60), Note(59), Note(58), Note(59)),
  },
  { /* Phrase 5 */
    [0] = Voice(
      Beat(24, 7, 15), Drum(1), Drum(2), Drum(1), Drum(2), Drum(1), Drum(2), Ticks(12), Drum(1),
      Drum(1), Ticks(24), Drum(2), EndPhrase),
    [1] = Voice(
      InstrumentSlot(8), Beat(6, 6, 13), Note(34), Note(35), Note(36), Note(37), Note(38),
      Note(39), Note(40), Note(41), Note(42), Note(43), Note(44), Note(45), Note(46), Note(47),
      Note(48), Note(49), Beat(96, 7, 13), Note(48)),
    [2] = Voice(
      InstrumentSlot(8), Volume(150), Ticks(4), Rest, Beat(6, 6, 13), Note(34), Note(35),
      Note(36), Note(37), Note(38), Note(39), Note(40), Note(41), Note(42), Note(43), Note(44),
      Note(45), Note(46), Note(47), Note(48), Note(49), Beat(92, 7, 13), Note(48)),
    [3] = Voice(
      Beat(12, 4, 15), Note(25), Note(25), Note(25), Note(25), Note(25), Note(25), Note(25),
      Note(25), Note(24), Note(23), Note(24), Note(23), Note(24), Note(23), Note(24), Note(23)),
    [4] = Voice(
      Ticks(96), Rest, Beat(24, 6, 13), Note(60), Note(60), Note(60), Note(60)),
    [5] = Voice(
      Ticks(96), Rest, Ticks(5), Rest, Beat(24, 6, 13), Note(60), Note(60), Note(60), Ticks(19),
      Note(60)),
    [6] = Voice(
      Beat(6, 1, 13), Note(61), Note(60), Note(59), Note(60), Note(61), Note(60), Note(59),
      Note(60), Note(61), Note(60), Note(59), Note(60), Note(61), Note(60), Note(59), Note(60),
      Note(60), Note(59), Note(58), Note(59), Note(60), Note(59), Note(58), Note(59), Note(60),
      Note(59), Note(58), Note(59), Note(60), Note(59), Note(58), Note(59), EndPhrase),
  },
};

/* Song A12 */
static const SongStep orderA12[] = {
  Play(0), Play(1), Play(0), Play(2), Play(0), Play(1), Play(0), Play(2),
  Play(3), Play(4), Play(3), Play(5), Repeat(255, 0),
};
static const Phrase phrasesA12[] = {
  { /* Phrase 0 */
    [0] = Voice(
      DrumBase(11), Echo(255, 80, 90), EchoDelay(2, 40, 1), MasterVolume(200), Tempo(27),
      Volume(255), Pan(10), Beat(24, 7, 15), Drum(1), Ticks(12), Drum(2), Drum(1), Ticks(24),
      Drum(1), Drum(2), EndPhrase),
    [1] = Voice(
      Volume(255), InstrumentSlot(2), Pan(10), Beat(6, 4, 15), Note(23), Ticks(18), Note(23),
      Ticks(12), Note(23), Note(21), Ticks(6), Note(23), Ticks(12), Note(23), Ticks(6), Note(23),
      Ticks(12), Note(23), Note(23)),
    [2] = Voice(
      Volume(230), InstrumentSlot(7), Pan(10), Beat(6, 5, 13), Note(35), Ticks(18), Note(35),
      Beat(12, 2, 13), Note(35), Note(33), Beat(36, 5, 13), Note(35), Ticks(12), Note(37)),
    [3] = Voice(
      Volume(150), InstrumentSlot(0), Pan(5), Beat(24, 6, 13), Note(50), Beat(12, 2, 13),
      Note(50), Note(49), Beat(48, 6, 13), Note(50)),
    [4] = Voice(
      Volume(150), InstrumentSlot(0), Pan(15), Beat(24, 6, 13), Note(47), Beat(12, 2, 13),
      Note(47), Note(45), Beat(48, 6, 13), Note(47)),
    [5] = Voice(
      Volume(150), InstrumentSlot(3), Pan(17), Beat(6, 1, 13), Note(62), Ticks(12), Note(62),
      Ticks(6), Note(62), Ticks(12), Note(62), Note(61), Ticks(6), Note(59), Ticks(12), Note(59),
      Ticks(6), Note(59), Ticks(12), Note(59), Note(59)),
    [6] = Voice(
      Volume(150), Pan(3), Beat(12, 0, 12), Drum(0), Beat(12, 0, 8), Drum(0), Beat(12, 0, 14),
      Drum(0), Beat(12, 0, 10), Drum(0), Beat(12, 0, 13), Drum(0), Beat(12, 0, 9), Drum(0),
      Beat(12, 0, 15), Drum(0), Beat(12, 0, 11), Drum(0)),
  },
  { /* Phrase 1 */
    [0] = Voice(
      Beat(12, 7, 15), Drum(1), Drum(1), Drum(2), Drum(1), Ticks(6), Drum(1), Ticks(18), Drum(1),
      Ticks(12), Drum(2), Drum(1), EndPhrase),
    [1] = Voice(
      Beat(12, 2, 15), Note(19), Note(19), Beat(24, 4, 15), Note(19), Ticks(6), Note(21),
      Ticks(12), Note(21), Ticks(6), Note(21), Beat(12, 2, 15), Note(21), Beat(12, 4, 15),
      Note(21)),
    [2] = Voice(
      Beat(12, 2, 13), Note(38), Beat(12, 3, 13), Note(38), Note(38), Beat(12, 6, 13), Note(40),
      Ticks(6), Note(37), Ticks(18), Note(37), Beat(12, 2, 13), Note(35), Beat(12, 4, 13),
      Note(33)),
    [3] = Voice(
      Beat(48, 7, 13), Note(47), Note(49)),
    [4] = Voice(
      Beat(48, 7, 13), Note(43), Note(45)),
    [5] = Voice(
      Beat(6, 1, 13), Note(59), Ticks(12), Note(59), Ticks(6), Note(59), Ticks(12), Note(62),
      Note(59), Ticks(6), Note(61), Ticks(12), Note(61), Ticks(6), Note(61), Note(64), Note(61),
      Note(64), Note(61)),
    [6] = Voice(
      Beat(12, 0, 12), Drum(0), Beat(12, 0, 8), Drum(0), Beat(12, 0, 14), Drum(0),
      Beat(12, 0, 10), Drum(0), Beat(12, 0, 13), Drum(0), Beat(12, 0, 9), Drum(0),
      Beat(12, 0, 15), Drum(0), Beat(12, 7, 11), Drum(0)),
  },
  { /* Phrase 2 */
    [0] = Voice(
      Beat(12, 7, 15), Drum(1), Drum(1), Drum(2), Drum(1), Ticks(6), Drum(1), Ticks(18), Drum(1),
      Ticks(12), Drum(2), Drum(1), EndPhrase),
    [1] = Voice(
      Beat(12, 2, 15), Note(19), Note(19), Beat(24, 4, 15), Note(19), Ticks(6), Note(18),
      Ticks(12), Note(18), Ticks(6), Note(18), Ticks(12), Note(18), Note(18)),
    [2] = Voice(
      Beat(12, 2, 13), Note(38), Beat(12, 3, 13), Note(38), Note(38), Beat(12, 4, 13), Note(40),
      Beat(48, 6, 13), Note(42)),
    [3] = Voice(
      Beat(48, 7, 13), Note(47), Note(45)),
    [4] = Voice(
      Beat(48, 7, 13), Note(43), Note(42)),
    [5] = Voice(
      Beat(6, 1, 13), Note(59), Note(59), Ticks(12), Note(59), Note(62), Note(59), Ticks(6),
      Note(57), Note(57), Ticks(12), Note(57), Note(61), Note(57)),
    [6] = Voice(
      Beat(12, 0, 12), Drum(0), Beat(12, 0, 8), Drum(0), Beat(12, 0, 14), Drum(0),
      Beat(12, 0, 10), Drum(0), Beat(12, 0, 13), Drum(0), Beat(12, 0, 9), Drum(0),
      Beat(12, 0, 15), Drum(0), Beat(12, 7, 11), Drum(0)),
  },
  { /* Phrase 3 */
    [0] = Voice(
      Beat(24, 7, 15), Drum(1), Ticks(12), Drum(2), Drum(1), Ticks(24), Drum(1), Ticks(12),
      Drum(2), Drum(1), Ticks(24), Drum(1), Ticks(12), Drum(2), Drum(1), Ticks(24), Drum(1),
      Drum(2), EndPhrase),
    [1] = Voice(
      Beat(36, 4, 15), Note(16), Ticks(6), Note(16), Note(16), Beat(24, 6, 15), Note(21),
      Beat(12, 4, 15), Note(21), Note(21), Ticks(36), Note(26), Ticks(6), Note(26), Note(26),
      Ticks(12), Note(26), Ticks(6), Note(26), Note(26), Note(26), Ticks(12), Note(26), Ticks(6),
      Note(26)),
    [2] = Voice(
      Beat(36, 4, 13), Note(40), Beat(12, 3, 13), Note(40), Beat(12, 4, 13), Note(45), Note(43),
      Note(42), Note(40), Ticks(36), Note(38), Ticks(12), Note(40), Beat(48, 5, 13), Note(42)),
    [3] = Voice(
      Beat(48, 7, 13), Note(47), Note(49), Ticks(96), Note(50)),
    [4] = Voice(
      Beat(48, 7, 13), Note(43), Note(45), Ticks(96), Note(45)),
    [5] = Voice(
      Beat(6, 1, 13), Note(59), Note(59), Note(55), Note(55), Note(52), Note(52), Note(59),
      Note(59), Note(57), Note(57), Note(52), Note(52), Note(61), Note(61), Note(57), Note(57),
      Note(62), Note(62), Note(57), Note(57), Note(54), Note(54), Note(62), Note(62), Note(57),
      Note(57), Note(54), Note(54), Note(62), Note(62), Note(57), Note(57)),
    [6] = Voice(
      Beat(12, 0, 12), Drum(0), Beat(12, 0, 8), Drum(0), Beat(12, 0, 14), Drum(0),
      Beat(12, 0, 10), Drum(0), Beat(12, 0, 13), Drum(0), Beat(12, 0, 9), Drum(0),
      Beat(12, 0, 15), Drum(0), Beat(12, 0, 11), Drum(0), Beat(12, 0, 12), Drum(0),
      Beat(12, 0, 8), Drum(0), Beat(12, 0, 14), Drum(0), Beat(12, 0, 10), Drum(0),
      Beat(12, 0, 13), Drum(0), Beat(12, 0, 9), Drum(0), Beat(12, 0, 15), Drum(0),
      Beat(12, 0, 11), Drum(0)),
  },
  { /* Phrase 4 */
    [0] = Voice(
      Beat(24, 7, 15), Drum(1), Ticks(12), Drum(2), Drum(1), Ticks(24), Drum(1), Ticks(12),
      Drum(2), Drum(1), Ticks(24), Drum(1), Ticks(12), Drum(2), Drum(1), Drum(2), Drum(1),
      Drum(2), Drum(1), EndPhrase),
    [1] = Voice(
      Beat(36, 4, 15), Note(16), Ticks(6), Note(16), Note(16), Beat(24, 6, 15), Note(21),
      Beat(12, 4, 15), Note(21), Note(21), Beat(36, 6, 15), Note(26), Beat(6, 4, 15), Note(26),
      Note(26), Ticks(12), Note(26), Ticks(6), Note(26), Note(26), Note(26), Ticks(12), Note(26),
      Ticks(6), Note(26)),
    [2] = Voice(
      Beat(36, 4, 13), Note(40), Beat(12, 3, 13), Note(40), Beat(12, 4, 13), Note(45), Note(43),
      Note(42), Note(40), Ticks(36), Note(42), Ticks(12), Note(43), Beat(48, 5, 13), Note(42)),
    [3] = Voice(
      Beat(48, 7, 13), Note(47), Note(49), Ticks(96), Note(50)),
    [4] = Voice(
      Beat(48, 7, 13), Note(43), Note(45), Ticks(96), Note(45)),
    [5] = Voice(
      Beat(6, 1, 13), Note(59), Note(59), Note(55), Note(55), Note(52), Note(52), Note(59),
      Note(59), Note(57), Note(57), Note(52), Note(52), Note(61), Note(61), Note(57), Note(57),
      Note(62), Note(62), Note(57), Note(57), Note(54), Note(54), Note(62), Note(62), Note(57),
      Note(57), Note(54), Note(54), Note(62), Note(62), Note(57), Note(57)),
    [6] = Voice(
      Beat(12, 0, 12), Drum(0), Beat(12, 0, 8), Drum(0), Beat(12, 0, 14), Drum(0),
      Beat(12, 0, 10), Drum(0), Beat(12, 0, 13), Drum(0), Beat(12, 0, 9), Drum(0),
      Beat(12, 0, 15), Drum(0), Beat(12, 0, 11), Drum(0), Beat(12, 0, 12), Drum(0),
      Beat(12, 0, 8), Drum(0), Beat(12, 0, 14), Drum(0), Beat(12, 0, 10), Drum(0),
      Beat(24, 7, 15), Drum(0), Drum(0)),
  },
  { /* Phrase 5 */
    [0] = Voice(
      Beat(24, 7, 15), Drum(1), Ticks(12), Drum(2), Drum(1), Drum(1), Ticks(6), Drum(2), Drum(2),
      Drum(2), Drum(2), Drum(2), Drum(2), Drum(2), Drum(2), Drum(2), Drum(1), Drum(1), Drum(1),
      Drum(2), Drum(2), Ticks(24), Drum(1), Drum(1), EndPhrase),
    [1] = Voice(
      Beat(36, 4, 15), Note(16), Ticks(6), Note(16), Note(16), Beat(24, 6, 15), Note(21),
      Beat(12, 4, 15), Note(21), Note(21), Ticks(6), Note(18), Note(18), Beat(24, 6, 15),
      Note(18), Beat(6, 4, 15), Note(18), Note(18), Beat(48, 6, 15), Note(18)),
    [2] = Voice(
      Beat(36, 4, 13), Note(40), Beat(12, 3, 13), Note(40), Beat(12, 4, 13), Note(45), Note(43),
      Note(42), Note(40), Ticks(6), Note(42), Note(42), Beat(24, 1, 13), Note(42),
      Beat(6, 4, 13), Note(42), Note(42), Beat(48, 0, 13), Note(42)),
    [3] = Voice(
      Beat(48, 7, 13), Note(47), Note(49), Ticks(96), Tie),
    [4] = Voice(
      Beat(48, 7, 13), Note(43), Note(45), Ticks(96), Tie),
    [5] = Voice(
      Beat(6, 1, 13), Note(59), Note(59), Note(55), Note(55), Note(52), Note(52), Note(59),
      Note(59), Note(57), Note(57), Note(52), Note(52), Note(61), Note(61), Note(57), Note(57),
      Pan(0), Note(61), Note(61), Note(61), Note(61), Pan(20), Note(61), Note(61), Note(61),
      Note(61), Pan(0), Note(61), Note(61), Note(61), Note(61), Pan(20), Note(61), Note(61),
      Note(61), Note(61)),
    [6] = Voice(
      Beat(12, 0, 12), Drum(0), Beat(12, 0, 8), Drum(0), Beat(12, 0, 14), Drum(0),
      Beat(12, 0, 10), Drum(0), Beat(12, 0, 13), Drum(0), Beat(12, 0, 9), Drum(0),
      Beat(24, 7, 15), Drum(0), Beat(24, 0, 12), Drum(0), Beat(24, 0, 8), Drum(0),
      Beat(12, 7, 14), Drum(0), Volume(200), InstrumentSlot(6), Pan(4), Beat(6, 7, 15), Note(36),
      Note(36), Pan(11), Note(31), Note(31), Pan(16), Note(28), Note(28), EndPhrase),
  },
};

/* Song A13 */
static const SongStep orderA13[] = {
  Play(0),
};
static const Phrase phrasesA13[] = {
  { /* Phrase 0 */
    [0] = Voice(
      DrumBase(11), Tempo(33), MasterVolume(200), InstrumentSlot(7), Pan(14), Volume(220),
      Beat(16, 5, 13), Note(33), Note(35), Note(36), Ticks(8), Note(35), Note(36), Note(38),
      Note(36), Note(38), Note(40), EndPhrase),
    [1] = Voice(
      InstrumentSlot(0), Pan(6), Volume(220), Beat(16, 5, 13), Note(45), Note(47), Note(48),
      Ticks(8), Note(47), Note(48), Note(50), Note(48), Note(50), Note(52)),
    [2] = Voice(
      InstrumentSlot(7), Pan(9), Volume(200), Beat(16, 5, 13), Note(26), Note(28), Note(29),
      Ticks(8), Note(28), Note(29), Note(31), Note(29), Note(31), Note(33)),
    [3] = Voice(
      InstrumentSlot(2), Pan(11), Volume(255), Beat(16, 7, 15), Note(21), Note(21), Note(21),
      Beat(8, 5, 15), Note(9), Note(9), Note(9), Note(9), Note(9), Note(9)),
    [4] = Voice(
      Pan(12), Volume(255), Beat(4, 7, 15), Drum(2), Beat(4, 7, 7), Drum(2), Drum(2), Drum(2),
      Drum(2), Drum(2), Beat(8, 7, 3), Drum(2), Drum(2), Beat(8, 7, 7), Drum(2), Beat(8, 7, 11),
      Drum(2), Beat(8, 7, 15), Drum(2), Drum(2), Drum(2), Drum(2), Drum(2)),
    [5] = Voice(
      Pan(10), Volume(255), Beat(24, 7, 15), Drum(1), Drum(1), Drum(1), Drum(1), EndPhrase),
  },
};

/* Song A14 */
static const SongStep orderA14[] = {
  Play(2), Play(0), Play(1), Play(0), Play(3), Play(4),
};
static const Phrase phrasesA14[] = {
  { /* Phrase 0 */
    [0] = Voice(
      Echo(255, 120, 130), EchoDelay(2, 50, 1), MasterVolume(200), Tempo(15), Volume(190),
      InstrumentSlot(3), Pan(13), Vibrato(4, 20, 30), Beat(24, 6, 13), Note(47), Ticks(12),
      Note(45), Note(43), Ticks(24), Note(45), Ticks(12), Note(43), Note(40), Ticks(24),
      Note(43), Ticks(12), Note(41), Note(40), Ticks(24), Note(37), Ticks(12), Note(38),
      Ticks(10), Note(40), Beat(1, 5, 5), Note(38), Beat(1, 5, 9), Note(40), EndPhrase),
    [1] = Voice(
      InstrumentSlot(3), Volume(180), Pan(10), Vibrato(4, 25, 30), Beat(48, 6, 13), Note(36),
      Note(35), Note(34), Note(33)),
    [2] = Voice(
      InstrumentSlot(3), Volume(180), Pan(13), Vibrato(4, 25, 35), Ticks(12), Rest,
      Beat(36, 6, 13), Note(40), Ticks(12), Rest, Ticks(36), Note(40), Ticks(12), Rest,
      Ticks(36), Note(40), Ticks(12), Rest, Ticks(36), Note(40)),
    [3] = Voice(
      InstrumentSlot(3), Volume(180), Pan(7), Vibrato(4, 30, 35), Ticks(24), Rest,
      Beat(24, 6, 13), Note(43), Rest, Note(43), Rest, Note(43), Rest, Note(43)),
    [4] = Voice(
      Volume(130), InstrumentSlot(3), Pan(7), Vibrato(4, 20, 35), Tune(50), Ticks(3), Rest,
      Beat(1, 5, 5), Note(43), Beat(1, 5, 9), Note(45), Beat(24, 6, 13), Note(47), Ticks(12),
      Note(45), Note(43), Ticks(24), Note(45), Ticks(12), Note(43), Note(40), Ticks(24),
      Note(43), Ticks(12), Note(41), Note(40), Ticks(24), Note(37), Ticks(12), Note(38),
      Ticks(7), Note(40)),
    [5] = Voice(
      Volume(200), Pan(10), Beat(6, 7, 15), Drum(1), Beat(6, 7, 9), Drum(1), Beat(24, 7, 5),
      Drum(1), Beat(6, 7, 15), Drum(1), Beat(6, 7, 9), Drum(1), Beat(6, 7, 15), Drum(1),
      Beat(6, 7, 9), Drum(1), Beat(36, 7, 5), Drum(1), Beat(6, 7, 15), Drum(1), Beat(6, 7, 9),
      Drum(1), Beat(24, 7, 5), Drum(1), Beat(6, 7, 15), Drum(1), Beat(6, 7, 9), Drum(1),
      Beat(6, 7, 15), Drum(1), Beat(6, 7, 9), Drum(1), Beat(12, 7, 5), Drum(1), Beat(12, 7, 15),
      Drum(2), Beat(12, 7, 7), Drum(2)),
    [6] = Voice(
      Volume(200), Pan(10), Ticks(24), Rest, Beat(24, 0, 5), Drum(0), Rest, Drum(0), Rest,
      Drum(0), Ticks(30), Rest, Beat(12, 7, 11), Drum(2), Beat(6, 7, 3), Drum(2)),
    [7] = Voice(
      InstrumentSlot(0), Volume(190), Pan(10), Beat(48, 7, 13), Note(24), Note(23), Note(22),
      Ticks(24), Note(21), Ticks(12), Note(23), Note(21)),
  },
  { /* Phrase 1 */
    [0] = Voice(
      Beat(71, 6, 13), Note(41), Beat(1, 5, 7), Note(41), Beat(8, 6, 13), Note(43), Note(41),
      Note(40), Ticks(36), Note(41), Ticks(12), Note(43), Ticks(24), Note(45), Ticks(22),
      Note(47), Beat(1, 5, 5), Note(43), Beat(1, 5, 9), Note(45), EndPhrase),
    [1] = Voice(
      Beat(48, 6, 13), Note(38), Note(37), Note(36), Ticks(36), Note(38), Ticks(12), Note(47)),
    [2] = Voice(
      Ticks(12), Rest, Beat(36, 6, 13), Note(41), Ticks(12), Rest, Ticks(36), Note(41),
      Ticks(12), Rest, Ticks(36), Note(41), Ticks(12), Rest, Ticks(36), Note(41)),
    [3] = Voice(
      Ticks(24), Rest, Beat(24, 6, 13), Note(45), Rest, Note(45), Rest, Note(45), Rest, Note(43)),
    [4] = Voice(
      Ticks(3), Rest, Beat(1, 5, 5), Note(38), Beat(1, 5, 9), Note(40), Beat(71, 6, 13),
      Note(41), Beat(1, 5, 7), Note(41), Beat(8, 6, 13), Note(43), Note(41), Note(40), Ticks(36),
      Note(41), Ticks(12), Note(43), Ticks(24), Note(45), Ticks(19), Note(47)),
    [5] = Voice(
      Beat(6, 7, 15), Drum(1), Beat(6, 7, 9), Drum(1), Beat(24, 7, 5), Drum(1), Beat(6, 7, 15),
      Drum(1), Beat(6, 7, 9), Drum(1), Beat(6, 7, 15), Drum(1), Beat(6, 7, 9), Drum(1),
      Beat(36, 7, 5), Drum(1), Beat(6, 7, 15), Drum(1), Beat(6, 7, 9), Drum(1), Beat(24, 7, 5),
      Drum(1), Beat(6, 7, 15), Drum(1), Beat(6, 7, 9), Drum(1), Beat(6, 7, 15), Drum(1),
      Beat(6, 7, 9), Drum(1), Beat(12, 7, 5), Drum(1), Beat(12, 7, 15), Drum(2), Beat(12, 7, 7),
      Drum(2)),
    [6] = Voice(
      Ticks(24), Rest, Beat(24, 0, 5), Drum(0), Rest, Drum(0), Rest, Drum(0), Ticks(30), Rest,
      Beat(12, 7, 11), Drum(2), Beat(6, 7, 3), Drum(2)),
    [7] = Voice(
      Beat(48, 7, 13), Note(26), Note(25), Note(24), Ticks(24), Note(21), Note(23)),
  },
  { /* Phrase 2 */
    [0] = Voice(
      DrumBase(11), MasterVolume(210), Tempo(16), Volume(220), InstrumentSlot(3), Pan(13),
      Vibrato(4, 20, 30), Beat(1, 5, 5), Note(43), Beat(1, 5, 9), Note(45), EndPhrase),
    [1] = Voice(
      InstrumentSlot(3), Volume(190), Pan(17), Vibrato(4, 25, 30), Ticks(2), Rest),
    [2] = Voice(
      InstrumentSlot(3), Volume(190), Pan(3), Vibrato(4, 25, 35), Ticks(2), Rest),
    [3] = Voice(
      InstrumentSlot(3), Volume(190), Pan(10), Vibrato(4, 30, 35), Ticks(2), Rest),
    [4] = Voice(
      Volume(140), InstrumentSlot(3), Pan(7), Vibrato(4, 20, 35), Tune(50), Ticks(2), Rest),
  },
  { /* Phrase 3 */
    [0] = Voice(
      Beat(72, 6, 13), Note(41), Ticks(12), Note(41), Ticks(11), Note(43), Beat(1, 5, 3),
      Note(43), Beat(48, 6, 13), Note(45), Ticks(24), Note(47), Note(52), EndPhrase),
    [1] = Voice(
      Beat(48, 6, 13), Note(38), Note(37), Note(36), Ticks(36), Note(38), Ticks(12), Note(50)),
    [2] = Voice(
      Ticks(12), Rest, Beat(36, 6, 13), Note(41), Ticks(12), Rest, Ticks(36), Note(41),
      Ticks(12), Rest, Ticks(36), Note(41), Ticks(12), Rest, Ticks(36), Note(43)),
    [3] = Voice(
      Ticks(24), Rest, Beat(24, 6, 13), Note(45), Rest, Note(45), Rest, Note(45), Rest, Note(47)),
    [4] = Voice(
      Ticks(3), Rest, Beat(1, 5, 5), Note(38), Beat(1, 5, 9), Note(40), Beat(72, 6, 13),
      Note(41), Ticks(12), Note(41), Ticks(11), Note(43), Beat(1, 5, 3), Note(43),
      Beat(48, 6, 13), Note(45), Ticks(24), Note(47), Ticks(19), Note(52)),
    [5] = Voice(
      Beat(6, 7, 15), Drum(1), Beat(6, 7, 9), Drum(1), Beat(24, 7, 5), Drum(1), Beat(6, 7, 15),
      Drum(1), Beat(6, 7, 9), Drum(1), Beat(6, 7, 15), Drum(1), Beat(6, 7, 9), Drum(1),
      Beat(36, 7, 5), Drum(1), Beat(6, 7, 15), Drum(1), Beat(6, 7, 9), Drum(1), Beat(24, 7, 5),
      Drum(1), Beat(6, 7, 15), Drum(1), Beat(6, 7, 9), Drum(1), Beat(6, 7, 15), Drum(1),
      Beat(6, 7, 9), Drum(1), Beat(12, 7, 5), Drum(1), Beat(12, 7, 15), Drum(2), Beat(12, 7, 7),
      Drum(2)),
    [6] = Voice(
      Ticks(24), Rest, Beat(24, 0, 5), Drum(0), Rest, Drum(0), Rest, Drum(0), Ticks(30), Rest,
      Beat(12, 7, 11), Drum(2), Beat(6, 7, 3), Drum(2)),
    [7] = Voice(
      Beat(48, 7, 13), Note(26), Note(25), Note(24), Ticks(24), Note(23), Note(26)),
  },
  { /* Phrase 4 */
    [0] = Voice(
      Beat(12, 6, 13), Note(50), Ticks(24), Note(48), Beat(60, 7, 13), Note(50), Ticks(36), Rest,
      Ticks(60), Note(50), Ticks(36), Rest, Ticks(60), Note(50), Tempo(14), Ticks(36), Rest,
      Ticks(12), Note(50), Tempo(13), Ticks(24), Note(52), Tempo(12), Note(53), Tempo(11),
      Beat(2, 5, 5), Note(53), Beat(94, 7, 13), Note(55), Ticks(96), Tie, EndPhrase),
    [1] = Voice(
      Beat(96, 7, 13), Note(40), Beat(1, 5, 9), Note(40), Beat(95, 7, 13), Note(41),
      Beat(1, 5, 9), Note(38), Beat(95, 7, 13), Note(40), Beat(1, 5, 9), Note(40),
      Beat(95, 7, 13), Note(41), Beat(1, 5, 9), Note(38), Beat(95, 7, 13), Note(40), Ticks(96),
      Tie),
    [2] = Voice(
      Ticks(12), Rest, Beat(84, 7, 13), Note(43), Ticks(12), Rest, Ticks(84), Note(44),
      Ticks(12), Rest, Ticks(84), Note(43), Ticks(12), Rest, Ticks(84), Note(44), Ticks(12),
      Rest, Ticks(24), Note(43), Ticks(60), Note(48), Ticks(96), Tie),
    [3] = Voice(
      Ticks(24), Rest, Beat(72, 7, 13), Note(48), Ticks(24), Rest, Ticks(72), Note(48),
      Ticks(24), Rest, Ticks(72), Note(48), Ticks(24), Rest, Ticks(72), Note(48), Ticks(24),
      Rest, Ticks(72), Note(50), Ticks(96), Tie),
    [4] = Voice(
      Ticks(5), Rest, Beat(12, 6, 13), Note(50), Ticks(24), Note(48), Beat(60, 7, 13), Note(50),
      Ticks(36), Rest, Ticks(60), Note(50), Ticks(36), Rest, Ticks(60), Note(50), Ticks(34),
      Rest, Ticks(12), Note(50), Ticks(24), Note(52), Note(53), Beat(2, 5, 5), Note(53),
      Beat(94, 7, 13), Note(55), Ticks(93), Tie),
    [5] = Voice(
      Beat(6, 7, 15), Drum(1), Beat(6, 7, 9), Drum(1), Beat(24, 7, 5), Drum(1), Beat(6, 7, 15),
      Drum(1), Beat(6, 7, 9), Drum(1), Beat(48, 7, 5), Drum(1), Beat(6, 7, 15), Drum(1),
      Beat(6, 7, 9), Drum(1), Beat(24, 7, 5), Drum(1), Beat(6, 7, 15), Drum(1), Beat(6, 7, 9),
      Drum(1), Beat(24, 7, 5), Drum(1), Beat(12, 7, 15), Drum(2), Beat(12, 7, 7), Drum(2),
      Beat(6, 7, 15), Drum(1), Beat(6, 7, 9), Drum(1), Beat(24, 7, 5), Drum(1), Beat(6, 7, 15),
      Drum(1), Beat(6, 7, 9), Drum(1), Beat(48, 7, 5), Drum(1), Beat(6, 7, 15), Drum(1),
      Beat(6, 7, 9), Drum(1), Beat(24, 7, 5), Drum(1), Beat(6, 7, 15), Drum(1), Beat(6, 7, 9),
      Drum(1), Beat(24, 7, 5), Drum(1), Beat(12, 7, 15), Drum(2), Beat(12, 7, 6), Drum(2),
      Beat(96, 7, 7), Drum(1), Ticks(24), Rest, Rest, Rest, Rest),
    [6] = Voice(
      Ticks(24), Rest, Beat(24, 0, 5), Drum(0), Rest, Drum(0), Rest, Drum(0), Ticks(30), Rest,
      Beat(12, 7, 11), Drum(2), Beat(6, 7, 3), Drum(2), Ticks(24), Rest, Beat(24, 0, 5), Drum(0),
      Rest, Drum(0), Rest, Drum(0), Ticks(30), Rest, Beat(12, 7, 9), Drum(2), Beat(6, 7, 3),
      Drum(2), Ticks(96), Rest, Rest),
    [7] = Voice(
      Beat(96, 7, 13), Note(24), Note(24), Note(24), Ticks(48), Note(24), Ticks(24), Note(19),
      Note(17), Fade(192, 0), Ticks(96), Note(16), Tie, EndPhrase),
  },
};
