/* Song B01 */
static const SongStep orderB01[] = {
  Play(0), Play(1), Play(2), Play(2), Play(3), Play(3), Play(4), Repeat(255, 1),
};
static const Phrase phrasesB01[] = {
  { /* Phrase 0 */
    [0] = Voice(
      DrumBase(11), Echo(255, 60, 70), EchoDelay(2, 30, 1), MasterVolume(200), Tempo(33),
      Volume(255), Pan(10), Beat(24, 7, 15), Drum(1), Drum(1), Drum(1), Drum(1), Drum(1),
      Drum(1), Drum(1), Ticks(12), Drum(1), Drum(2), Ticks(24), Drum(1), Drum(1), Drum(1),
      Drum(1), Drum(1), Drum(1), Drum(1), Drum(1), Drum(1), Drum(1), Drum(1), Drum(1), Drum(1),
      Drum(1), Drum(1), Ticks(12), Drum(1), Drum(2), Ticks(24), Drum(1), Drum(1), Drum(1),
      Drum(1), Drum(1), Drum(1), Drum(1), Drum(2), Drum(1), Drum(1), Drum(1), Drum(1), Drum(1),
      Drum(1), Drum(1), Drum(2), Drum(1), Drum(1), Drum(1), Drum(1), Drum(1), Drum(1), Drum(1),
      Ticks(6), Drum(2), Drum(2), Ticks(12), Drum(2), EndPhrase),
    [1] = Voice(
      InstrumentSlot(0), Volume(220), Pan(12), Beat(18, 6, 13), Note(45), Note(45),
      Beat(12, 3, 13), Note(45), Beat(12, 2, 13), Note(45), Note(45), Beat(12, 6, 13), Note(48),
      Beat(12, 4, 13), Note(45), Beat(18, 6, 13), Note(50), Beat(12, 3, 13), Note(50), Ticks(18),
      Rest, Beat(18, 6, 13), Note(52), Beat(12, 3, 13), Note(52), Ticks(18), Rest,
      Beat(18, 6, 13), Note(45), Note(45), Beat(12, 3, 13), Note(45), Beat(12, 2, 13), Note(45),
      Note(45), Beat(12, 6, 13), Note(48), Beat(12, 4, 13), Note(45), Beat(18, 6, 13), Note(50),
      Beat(12, 3, 13), Note(50), Ticks(18), Rest, Beat(18, 6, 13), Note(52), Beat(12, 3, 13),
      Note(52), Ticks(18), Rest, Beat(18, 6, 13), Note(45), Note(45), Beat(12, 3, 13), Note(45),
      Beat(12, 2, 13), Note(45), Note(45), Beat(12, 6, 13), Note(48), Beat(12, 4, 13), Note(45),
      Beat(18, 6, 13), Note(50), Beat(12, 3, 13), Note(50), Ticks(18), Rest, Beat(18, 6, 13),
      Note(52), Beat(12, 3, 13), Note(52), Ticks(18), Rest, Beat(18, 6, 13), Note(45), Note(45),
      Beat(12, 3, 13), Note(45), Beat(12, 2, 13), Note(45), Note(45), Beat(12, 6, 13), Note(48),
      Beat(12, 4, 13), Note(45), Beat(6, 6, 13), Note(50), Ticks(12), Note(50), Beat(12, 2, 13),
      Note(50), Ticks(18), Rest, Beat(18, 6, 13), Note(52), Beat(12, 3, 13), Note(52), Ticks(18),
      Rest, Ticks(96), Rest, Rest, Rest, Rest),
    [2] = Voice(
      InstrumentSlot(2), Volume(255), Pan(10), Beat(12, 3, 15), Note(21), Ticks(6), Note(21),
      Note(21), Ticks(12), Note(21), Ticks(6), Note(21), Note(21), Ticks(12), Note(21), Ticks(6),
      Note(21), Note(21), Ticks(12), Note(21), Ticks(6), Note(21), Note(21), Ticks(12), Note(14),
      Ticks(6), Note(14), Note(14), Ticks(12), Note(14), Ticks(6), Note(14), Note(14), Ticks(12),
      Note(16), Ticks(6), Note(16), Note(16), Ticks(12), Note(16), Ticks(6), Note(16), Note(16),
      Ticks(12), Note(21), Ticks(6), Note(21), Note(21), Ticks(12), Note(21), Ticks(6), Note(21),
      Note(21), Ticks(12), Note(21), Ticks(6), Note(21), Note(21), Ticks(12), Note(21), Ticks(6),
      Note(21), Note(21), Ticks(12), Note(14), Ticks(6), Note(14), Note(14), Ticks(12), Note(14),
      Ticks(6), Note(14), Note(14), Ticks(12), Note(16), Ticks(6), Note(16), Note(16), Ticks(12),
      Note(16), Ticks(6), Note(16), Note(16), Ticks(12), Note(21), Ticks(6), Note(21), Note(21),
      Ticks(12), Note(21), Ticks(6), Note(21), Note(21), Ticks(12), Note(21), Ticks(6), Note(21),
      Note(21), Ticks(12), Note(21), Ticks(6), Note(21), Note(21), Ticks(12), Note(14), Ticks(6),
      Note(14), Note(14), Ticks(12), Note(14), Ticks(6), Note(14), Note(14), Ticks(12), Note(16),
      Ticks(6), Note(16), Note(16), Ticks(12), Note(16), Ticks(6), Note(16), Note(16), Ticks(12),
      Note(21), Ticks(6), Note(21), Note(21), Ticks(12), Note(21), Ticks(6), Note(21), Note(21),
      Ticks(12), Note(21), Ticks(6), Note(21), Note(21), Ticks(12), Note(21), Ticks(6), Note(21),
      Note(21), Ticks(12), Note(14), Ticks(6), Note(14), Note(14), Ticks(12), Note(14), Ticks(6),
      Note(14), Note(14), Ticks(12), Note(16), Ticks(6), Note(16), Note(16), Ticks(12), Note(16),
      Ticks(6), Note(16), Note(16), Ticks(12), Note(21), Ticks(6), Note(21), Note(21), Ticks(12),
      Note(21), Ticks(6), Note(21), Note(21), Ticks(12), Note(21), Ticks(6), Note(21), Note(21),
      Ticks(12), Note(19), Note(21), Note(21), Ticks(6), Note(21), Note(21), Ticks(12), Note(21),
      Ticks(6), Note(21), Note(21), Ticks(12), Note(21), Ticks(6), Note(21), Note(21), Ticks(12),
      Note(24), Note(23), Note(21), Ticks(6), Note(21), Note(21), Ticks(12), Note(21), Ticks(6),
      Note(21), Note(21), Ticks(12), Note(21), Ticks(6), Note(21), Note(21), Ticks(12), Note(19),
      Note(21), Note(21), Ticks(6), Note(21), Note(21), Ticks(12), Note(21), Ticks(6), Note(21),
      Note(21), Ticks(12), Note(21), Ticks(6), Note(21), Note(21), Ticks(12), Note(24), Note(23)),
    [3] = Voice(
      InstrumentSlot(7), Volume(140), Pan(16), Beat(6, 0, 13), Note(57), Note(57), Note(57),
      Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57),
      Note(57), Note(57), Note(57), Note(57), Ticks(96), Rest, Ticks(6), Note(57), Note(57),
      Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57),
      Note(57), Note(57), Note(57), Note(57), Note(57), Ticks(96), Rest, Ticks(6), Note(57),
      Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57),
      Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Ticks(96), Rest, Ticks(6),
      Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57),
      Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Ticks(96), Rest,
      Ticks(6), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57),
      Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Ticks(96),
      Rest, Ticks(6), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57),
      Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57),
      Ticks(96), Rest),
    [4] = Voice(
      InstrumentSlot(6), Volume(190), Pan(8), Beat(18, 6, 13), Note(45), Note(45),
      Beat(12, 3, 13), Note(45), Beat(12, 2, 13), Note(45), Note(45), Beat(12, 6, 13), Note(43),
      Beat(12, 4, 13), Note(45), Beat(18, 6, 13), Note(45), Beat(12, 3, 13), Note(45), Ticks(18),
      Rest, Beat(18, 6, 13), Note(47), Beat(12, 3, 13), Note(47), Ticks(18), Rest,
      Beat(18, 6, 13), Note(45), Note(45), Beat(12, 3, 13), Note(45), Beat(12, 2, 13), Note(45),
      Note(45), Beat(12, 6, 13), Note(43), Beat(12, 4, 13), Note(45), Beat(18, 6, 13), Note(45),
      Beat(12, 3, 13), Note(45), Ticks(18), Rest, Beat(18, 6, 13), Note(47), Beat(12, 3, 13),
      Note(47), Ticks(18), Rest, Beat(18, 6, 13), Note(45), Note(45), Beat(12, 3, 13), Note(45),
      Beat(12, 2, 13), Note(45), Note(45), Beat(12, 6, 13), Note(43), Beat(12, 4, 13), Note(45),
      Beat(18, 6, 13), Note(45), Beat(12, 3, 13), Note(45), Ticks(18), Rest, Beat(18, 6, 13),
      Note(47), Beat(12, 3, 13), Note(47), Ticks(18), Rest, Beat(18, 6, 13), Note(45), Note(45),
      Beat(12, 3, 13), Note(45), Beat(12, 2, 13), Note(45), Note(45), Beat(12, 6, 13), Note(43),
      Beat(12, 4, 13), Note(45), Beat(6, 6, 13), Note(45), Ticks(12), Note(45), Beat(12, 2, 13),
      Note(45), Ticks(18), Rest, Beat(18, 6, 13), Note(47), Beat(12, 3, 13), Note(47), Ticks(18),
      Rest, Ticks(96), Rest, Rest, Rest, Rest),
    [5] = Voice(
      Volume(170), Pan(4), Beat(12, 0, 11), Drum(0), Beat(12, 0, 9), Drum(0), Beat(12, 0, 15),
      Drum(0), Beat(12, 0, 7), Drum(0), Beat(12, 0, 11), Drum(0), Beat(12, 0, 7), Drum(0),
      Beat(12, 0, 15), Drum(0), Beat(12, 0, 5), Drum(0), Beat(12, 0, 11), Drum(0),
      Beat(12, 0, 9), Drum(0), Beat(12, 0, 15), Drum(0), Beat(12, 0, 7), Drum(0),
      Beat(12, 0, 11), Drum(0), Beat(12, 0, 7), Drum(0), Beat(12, 0, 15), Drum(0),
      Beat(12, 0, 5), Drum(0), Beat(12, 0, 11), Drum(0), Beat(12, 0, 9), Drum(0),
      Beat(12, 0, 15), Drum(0), Beat(12, 0, 7), Drum(0), Beat(12, 0, 11), Drum(0),
      Beat(12, 0, 7), Drum(0), Beat(12, 0, 15), Drum(0), Beat(12, 0, 5), Drum(0),
      Beat(12, 0, 11), Drum(0), Beat(12, 0, 9), Drum(0), Beat(12, 0, 15), Drum(0),
      Beat(12, 0, 7), Drum(0), Beat(12, 0, 11), Drum(0), Beat(12, 0, 7), Drum(0),
      Beat(12, 0, 15), Drum(0), Beat(12, 0, 5), Drum(0), Beat(12, 0, 11), Drum(0),
      Beat(12, 0, 9), Drum(0), Beat(12, 0, 15), Drum(0), Beat(12, 0, 7), Drum(0),
      Beat(12, 0, 11), Drum(0), Beat(12, 0, 7), Drum(0), Beat(12, 0, 15), Drum(0),
      Beat(12, 0, 5), Drum(0), Beat(12, 0, 11), Drum(0), Beat(12, 0, 9), Drum(0),
      Beat(12, 0, 15), Drum(0), Beat(12, 0, 7), Drum(0), Beat(12, 0, 11), Drum(0),
      Beat(12, 0, 7), Drum(0), Beat(12, 0, 15), Drum(0), Beat(12, 0, 5), Drum(0),
      Beat(12, 0, 11), Drum(0), Beat(12, 0, 9), Drum(0), Beat(12, 0, 15), Drum(0),
      Beat(12, 0, 7), Drum(0), Beat(12, 0, 11), Drum(0), Beat(12, 0, 7), Drum(0),
      Beat(12, 0, 15), Drum(0), Beat(12, 0, 5), Drum(0), Beat(12, 0, 11), Drum(0),
      Beat(12, 0, 9), Drum(0), Beat(12, 0, 15), Drum(0), Beat(12, 0, 7), Drum(0),
      Beat(12, 0, 11), Drum(0), Beat(12, 0, 7), Drum(0), Beat(12, 0, 15), Drum(0),
      Beat(12, 0, 5), Drum(0), Beat(12, 0, 11), Drum(0), Beat(12, 0, 9), Drum(0),
      Beat(12, 0, 15), Drum(0), Beat(12, 0, 7), Drum(0), Beat(12, 0, 11), Drum(0),
      Beat(12, 0, 7), Drum(0), Beat(12, 0, 15), Drum(0), Beat(12, 0, 5), Drum(0),
      Beat(12, 0, 11), Drum(0), Beat(12, 0, 9), Drum(0), Beat(12, 0, 15), Drum(0),
      Beat(12, 0, 7), Drum(0), Beat(12, 0, 11), Drum(0), Beat(12, 0, 7), Drum(0),
      Beat(12, 0, 15), Drum(0), Beat(12, 7, 11), Drum(0), Beat(12, 0, 11), Drum(0),
      Beat(12, 0, 9), Drum(0), Beat(12, 0, 15), Drum(0), Beat(12, 0, 7), Drum(0),
      Beat(12, 0, 11), Drum(0), Beat(12, 0, 7), Drum(0), Beat(12, 0, 15), Drum(0),
      Beat(12, 0, 5), Drum(0), Beat(12, 0, 11), Drum(0), Ticks(84), Rest),
    [6] = Voice(
      InstrumentSlot(5), Volume(240), Pan(4), Ticks(96), Rest, Rest, Rest, Ticks(72), Rest,
      Beat(24, 7, 15), Note(28), Ticks(96), Rest, Rest, Rest, Rest, Rest, Rest, Rest, Ticks(12),
      Rest, Pan(4), Ticks(18), Note(36), Pan(10), Note(31), Note(31), Pan(16), Note(28),
      Ticks(12), Rest),
  },
  { /* Phrase 1 */
    [0] = Voice(
      Beat(24, 7, 15), Drum(1), Drum(2), Drum(1), Drum(2), Drum(1), Drum(2), Drum(1), Drum(2),
      Drum(1), Drum(2), Drum(1), Drum(2), Drum(1), Drum(2), Drum(1), Drum(2), Drum(1), Drum(2),
      Drum(1), Drum(2), Drum(1), Drum(2), Drum(1), Drum(2), Drum(1), Drum(2), Drum(1), Drum(2),
      Drum(1), Drum(2), Drum(1), Ticks(6), Drum(2), Drum(2), Ticks(12), Drum(2), EndPhrase),
    [1] = Voice(
      Volume(200), InstrumentSlot(6), Pan(9), Beat(60, 6, 13), Note(45), Ticks(12), Note(45),
      Note(48), Note(45), Ticks(48), Note(50), Ticks(24), Note(48), Note(47), Ticks(12),
      Note(43), Note(45), Ticks(72), Rest, Pan(5), Ticks(12), Note(31), Note(33), Ticks(72),
      Rest, Pan(10), Ticks(60), Note(45), Ticks(12), Note(45), Note(48), Note(45), Ticks(48),
      Note(50), Ticks(24), Note(48), Note(47), Ticks(12), Note(43), Note(45), Ticks(72), Rest,
      Pan(5), Ticks(12), Note(31), Note(33), Ticks(72), Rest),
    [2] = Voice(
      Beat(12, 3, 15), Note(21), Ticks(6), Note(21), Note(21), Ticks(12), Note(21), Ticks(6),
      Note(21), Note(21), Ticks(12), Note(21), Ticks(6), Note(21), Note(21), Ticks(12), Note(21),
      Ticks(6), Note(21), Note(21), Ticks(12), Note(26), Ticks(6), Note(26), Note(26), Ticks(12),
      Note(26), Ticks(6), Note(26), Note(26), Ticks(12), Note(26), Ticks(6), Note(26), Note(26),
      Ticks(12), Note(26), Ticks(6), Note(26), Note(26), Ticks(12), Note(21), Ticks(6), Note(21),
      Note(21), Ticks(12), Note(21), Ticks(6), Note(21), Note(21), Ticks(12), Note(21), Ticks(6),
      Note(21), Note(21), Ticks(12), Note(21), Ticks(6), Note(21), Note(21), Ticks(12), Note(21),
      Ticks(6), Note(21), Note(21), Ticks(12), Note(21), Ticks(6), Note(21), Note(21), Ticks(12),
      Note(21), Ticks(6), Note(21), Note(21), Ticks(12), Note(21), Ticks(6), Note(21), Note(21),
      Ticks(12), Note(21), Ticks(6), Note(21), Note(21), Ticks(12), Note(21), Ticks(6), Note(21),
      Note(21), Ticks(12), Note(21), Ticks(6), Note(21), Note(21), Ticks(12), Note(21), Ticks(6),
      Note(21), Note(21), Ticks(12), Note(26), Ticks(6), Note(26), Note(26), Ticks(12), Note(26),
      Ticks(6), Note(26), Note(26), Ticks(12), Note(26), Ticks(6), Note(26), Note(26), Ticks(12),
      Note(26), Ticks(6), Note(26), Note(26), Ticks(12), Note(21), Ticks(6), Note(21), Note(21),
      Ticks(12), Note(21), Ticks(6), Note(21), Note(21), Ticks(12), Note(21), Ticks(6), Note(21),
      Note(21), Ticks(12), Note(21), Ticks(6), Note(21), Note(21), Ticks(12), Note(21), Ticks(6),
      Note(21), Note(21), Ticks(12), Note(21), Ticks(6), Note(21), Note(21), Ticks(12), Note(21),
      Ticks(6), Note(21), Note(21), Note(28), Note(21), Note(21), Note(21)),
    [3] = Voice(
      Beat(6, 0, 13), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57),
      Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57),
      Ticks(96), Rest, Ticks(6), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57),
      Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57),
      Note(57), Ticks(96), Rest, Ticks(6), Note(57), Note(57), Note(57), Note(57), Note(57),
      Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57),
      Note(57), Note(57), Ticks(96), Rest, Ticks(6), Note(57), Note(57), Note(57), Note(57),
      Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57),
      Note(57), Note(57), Note(57), Ticks(96), Rest),
    [4] = Voice(
      Volume(170), Pan(12), InstrumentSlot(0), Beat(60, 6, 13), Note(45), Ticks(12), Note(45),
      Note(48), Note(45), Ticks(48), Note(50), Ticks(24), Note(48), Note(47), Ticks(12),
      Note(43), Note(45), Pan(15), Ticks(48), Rest, Ticks(12), Note(55), Note(57), Ticks(96),
      Rest, Ticks(60), Note(45), Ticks(12), Note(45), Note(48), Note(45), Ticks(48), Note(50),
      Ticks(24), Note(48), Note(47), Ticks(12), Note(43), Note(45), Pan(15), Ticks(48), Rest,
      Ticks(12), Note(55), Note(57), Ticks(96), Rest),
    [5] = Voice(
      Beat(12, 0, 11), Drum(0), Beat(12, 0, 9), Drum(0), Beat(12, 0, 15), Drum(0),
      Beat(12, 0, 7), Drum(0), Beat(12, 0, 11), Drum(0), Beat(12, 0, 7), Drum(0),
      Beat(12, 0, 15), Drum(0), Beat(12, 0, 5), Drum(0), Beat(12, 0, 11), Drum(0),
      Beat(12, 0, 9), Drum(0), Beat(12, 0, 15), Drum(0), Beat(12, 0, 7), Drum(0),
      Beat(12, 0, 11), Drum(0), Beat(12, 0, 7), Drum(0), Beat(12, 0, 15), Drum(0),
      Beat(12, 0, 5), Drum(0), Beat(12, 0, 11), Drum(0), Beat(12, 0, 9), Drum(0),
      Beat(12, 0, 15), Drum(0), Beat(12, 0, 7), Drum(0), Beat(12, 0, 11), Drum(0),
      Beat(12, 0, 7), Drum(0), Beat(12, 0, 15), Drum(0), Beat(12, 0, 5), Drum(0),
      Beat(12, 0, 11), Drum(0), Beat(12, 0, 9), Drum(0), Beat(12, 0, 15), Drum(0),
      Beat(12, 0, 7), Drum(0), Beat(12, 0, 11), Drum(0), Beat(12, 0, 7), Drum(0),
      Beat(12, 0, 15), Drum(0), Beat(12, 7, 11), Drum(0), Beat(12, 0, 11), Drum(0),
      Beat(12, 0, 9), Drum(0), Beat(12, 0, 15), Drum(0), Beat(12, 0, 7), Drum(0),
      Beat(12, 0, 11), Drum(0), Beat(12, 0, 7), Drum(0), Beat(12, 0, 15), Drum(0),
      Beat(12, 0, 5), Drum(0), Beat(12, 0, 11), Drum(0), Beat(12, 0, 9), Drum(0),
      Beat(12, 0, 15), Drum(0), Beat(12, 0, 7), Drum(0), Beat(12, 0, 11), Drum(0),
      Beat(12, 0, 7), Drum(0), Beat(12, 0, 15), Drum(0), Beat(12, 0, 5), Drum(0),
      Beat(12, 0, 11), Drum(0), Beat(12, 0, 9), Drum(0), Beat(12, 0, 15), Drum(0),
      Beat(12, 0, 7), Drum(0), Beat(12, 0, 11), Drum(0), Beat(12, 0, 7), Drum(0),
      Beat(12, 0, 15), Drum(0), Beat(12, 0, 5), Drum(0), Beat(12, 0, 11), Drum(0),
      Beat(12, 0, 9), Drum(0), Beat(12, 0, 15), Drum(0), Beat(12, 0, 7), Drum(0),
      Beat(12, 0, 11), Drum(0), Beat(12, 0, 7), Drum(0), Beat(12, 0, 15), Drum(0),
      Beat(12, 7, 11), Drum(0)),
  },
  { /* Phrase 2 */
    [0] = Voice(
      Beat(12, 7, 15), Drum(1), Ticks(6), Drum(1), Drum(1), Ticks(12), Drum(2), Drum(1), Drum(1),
      Drum(1), Drum(2), Drum(1), Drum(1), Ticks(6), Drum(1), Drum(1), Ticks(12), Drum(2),
      Drum(1), Drum(1), Drum(1), Drum(2), Drum(1), EndPhrase),
    [1] = Voice(
      InstrumentSlot(0), Pan(10), Beat(6, 6, 13), Note(57), Note(57), Ticks(12), Note(57),
      Ticks(6), Note(55), Note(55), Ticks(12), Note(55), Ticks(6), Note(53), Note(53), Ticks(12),
      Note(53), Ticks(6), Note(52), Note(52), Ticks(12), Note(52), Ticks(24), Note(50), Note(52),
      Note(53), Note(55)),
    [2] = Voice(
      Beat(12, 3, 13), Note(21), Ticks(6), Note(21), Note(21), Ticks(12), Note(19), Ticks(6),
      Note(19), Note(19), Ticks(12), Note(17), Ticks(6), Note(17), Note(17), Ticks(12), Note(16),
      Ticks(6), Note(16), Note(16), Ticks(12), Note(14), Ticks(6), Note(14), Note(14), Ticks(12),
      Note(16), Ticks(6), Note(16), Note(16), Ticks(12), Note(17), Ticks(6), Note(17), Note(17),
      Ticks(12), Note(19), Ticks(6), Note(19), Note(19)),
    [3] = Voice(
      Beat(6, 0, 13), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57),
      Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57),
      Ticks(96), Rest),
    [4] = Voice(
      InstrumentSlot(6), Volume(140), Beat(6, 6, 13), Note(45), Note(45), Ticks(12), Note(45),
      Ticks(6), Note(43), Note(43), Ticks(12), Note(43), Ticks(6), Note(41), Note(41), Ticks(12),
      Note(41), Ticks(6), Note(40), Note(40), Ticks(12), Note(40), Beat(24, 5, 13), Note(45),
      Note(45), Note(45), Note(45)),
    [5] = Voice(
      Beat(12, 0, 11), Drum(0), Beat(12, 0, 9), Drum(0), Beat(12, 0, 15), Drum(0),
      Beat(12, 0, 7), Drum(0), Beat(12, 0, 11), Drum(0), Beat(12, 0, 7), Drum(0),
      Beat(12, 0, 15), Drum(0), Beat(12, 0, 5), Drum(0), Beat(12, 0, 11), Drum(0),
      Beat(12, 0, 9), Drum(0), Beat(12, 0, 15), Drum(0), Beat(12, 0, 7), Drum(0),
      Beat(12, 0, 11), Drum(0), Beat(12, 0, 7), Drum(0), Beat(12, 0, 15), Drum(0),
      Beat(12, 0, 5), Drum(0)),
  },
  { /* Phrase 3 */
    [0] = Voice(
      Beat(12, 7, 15), Drum(1), Ticks(6), Drum(1), Drum(1), Ticks(12), Drum(2), Drum(1), Drum(1),
      Drum(1), Drum(2), Drum(1), Drum(1), Ticks(6), Drum(1), Drum(1), Ticks(12), Drum(2),
      Drum(1), Drum(1), Drum(1), Drum(2), Drum(1), EndPhrase),
    [1] = Voice(
      Beat(6, 6, 13), Note(57), Note(57), Ticks(12), Note(57), Ticks(6), Note(55), Note(55),
      Ticks(12), Note(55), Ticks(6), Note(53), Note(53), Ticks(12), Note(53), Ticks(6), Note(52),
      Note(52), Ticks(12), Note(52), Ticks(6), Note(48), Note(50), Ticks(12), Note(52), Ticks(6),
      Note(50), Note(52), Ticks(12), Note(53), Ticks(6), Note(52), Note(53), Ticks(12), Note(55),
      Ticks(6), Note(53), Note(55), Ticks(12), Note(57)),
    [2] = Voice(
      Beat(12, 3, 13), Note(21), Ticks(6), Note(21), Note(21), Ticks(12), Note(19), Ticks(6),
      Note(19), Note(19), Ticks(12), Note(17), Ticks(6), Note(17), Note(17), Ticks(12), Note(16),
      Ticks(6), Note(16), Note(16), Ticks(12), Note(14), Ticks(6), Note(14), Note(14), Ticks(12),
      Note(16), Ticks(6), Note(16), Note(16), Ticks(12), Note(17), Ticks(6), Note(17), Note(17),
      Ticks(12), Note(19), Ticks(6), Note(19), Note(19)),
    [3] = Voice(
      Beat(6, 0, 13), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57),
      Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57),
      Ticks(96), Rest),
    [4] = Voice(
      Beat(6, 6, 13), Note(45), Note(45), Ticks(12), Note(45), Ticks(6), Note(43), Note(43),
      Ticks(12), Note(43), Ticks(6), Note(41), Note(41), Ticks(12), Note(41), Ticks(6), Note(40),
      Note(40), Ticks(12), Note(40), Beat(24, 5, 13), Note(45), Note(45), Note(45), Note(45)),
    [5] = Voice(
      Beat(12, 0, 11), Drum(0), Beat(12, 0, 9), Drum(0), Beat(12, 0, 15), Drum(0),
      Beat(12, 0, 7), Drum(0), Beat(12, 0, 11), Drum(0), Beat(12, 0, 7), Drum(0),
      Beat(12, 0, 15), Drum(0), Beat(12, 0, 5), Drum(0), Beat(12, 0, 11), Drum(0),
      Beat(12, 0, 9), Drum(0), Beat(12, 0, 15), Drum(0), Beat(12, 0, 7), Drum(0),
      Beat(12, 0, 11), Drum(0), Beat(12, 0, 7), Drum(0), Beat(12, 0, 15), Drum(0),
      Beat(12, 0, 5), Drum(0)),
  },
  { /* Phrase 4 */
    [0] = Voice(
      Beat(12, 7, 15), Drum(1), Ticks(6), Drum(1), Drum(1), Ticks(12), Drum(2), Drum(1), Drum(1),
      Drum(1), Drum(2), Drum(1), Drum(1), Ticks(6), Drum(1), Drum(1), Ticks(12), Drum(2),
      Drum(1), Drum(1), Drum(1), Drum(2), Drum(1), Drum(1), Ticks(6), Drum(1), Drum(1),
      Ticks(12), Drum(2), Drum(1), Drum(1), Drum(1), Drum(2), Drum(1), Drum(1), Ticks(6),
      Drum(1), Drum(1), Ticks(12), Drum(1), Drum(1), Ticks(18), Drum(1), Ticks(6), Drum(2),
      Drum(2), Drum(2), Ticks(12), Drum(2), EndPhrase),
    [1] = Voice(
      Beat(24, 4, 13), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57),
      Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57)),
    [2] = Voice(
      Beat(12, 3, 13), Note(21), Ticks(6), Note(21), Note(21), Ticks(12), Note(21), Ticks(6),
      Note(21), Note(21), Ticks(12), Note(21), Ticks(6), Note(21), Note(21), Ticks(12), Note(21),
      Ticks(6), Note(21), Note(21), Ticks(12), Note(21), Ticks(6), Note(21), Note(21), Ticks(12),
      Note(21), Ticks(6), Note(21), Note(21), Ticks(12), Note(21), Ticks(6), Note(21), Note(21),
      Ticks(12), Note(21), Ticks(6), Note(21), Note(21), Ticks(12), Note(21), Ticks(6), Note(21),
      Note(21), Ticks(12), Note(21), Ticks(6), Note(21), Note(21), Ticks(12), Note(21), Ticks(6),
      Note(21), Note(21), Ticks(12), Note(21), Ticks(6), Note(21), Note(21), Ticks(12), Note(21),
      Ticks(6), Note(21), Note(21), Ticks(12), Note(21), Ticks(6), Note(21), Note(21), Ticks(12),
      Note(21), Ticks(6), Note(21), Note(21), Ticks(12), Note(21), Ticks(6), Note(21), Note(21)),
    [3] = Voice(
      Beat(6, 0, 13), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57),
      Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57),
      Ticks(96), Rest, Ticks(6), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57),
      Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57),
      Note(57), Ticks(96), Rest),
    [4] = Voice(
      Beat(24, 4, 13), Note(45), Note(45), Note(45), Note(45), Note(45), Note(45), Note(45),
      Note(45), Note(45), Note(45), Note(45), Note(45), Note(45), Note(45), Note(45), Note(45)),
    [5] = Voice(
      Beat(12, 0, 11), Drum(0), Beat(12, 0, 9), Drum(0), Beat(12, 0, 15), Drum(0),
      Beat(12, 0, 7), Drum(0), Beat(12, 0, 11), Drum(0), Beat(12, 0, 7), Drum(0),
      Beat(12, 0, 15), Drum(0), Beat(12, 0, 5), Drum(0), Beat(12, 0, 11), Drum(0),
      Beat(12, 0, 9), Drum(0), Beat(12, 0, 15), Drum(0), Beat(12, 0, 7), Drum(0),
      Beat(12, 0, 11), Drum(0), Beat(12, 0, 7), Drum(0), Beat(12, 0, 15), Drum(0),
      Beat(12, 7, 11), Drum(0), Beat(12, 0, 11), Drum(0), Beat(12, 0, 9), Drum(0),
      Beat(12, 0, 15), Drum(0), Beat(12, 0, 7), Drum(0), Beat(12, 0, 11), Drum(0),
      Beat(12, 0, 7), Drum(0), Beat(12, 0, 15), Drum(0), Beat(12, 0, 5), Drum(0),
      Beat(12, 0, 11), Drum(0), Beat(12, 0, 9), Drum(0), Beat(12, 0, 15), Drum(0),
      Beat(12, 0, 7), Drum(0), Beat(12, 0, 11), Drum(0), Beat(12, 0, 7), Drum(0),
      Beat(12, 0, 15), Drum(0), Beat(12, 7, 11), Drum(0)),
    [6] = Voice(
      Ticks(96), Rest, Rest, Rest, Volume(240), Pan(4), InstrumentSlot(5), Ticks(12), Rest,
      Beat(18, 7, 15), Note(36), Pan(10), Note(31), Pan(16), Note(28), Ticks(30), Rest,
      EndPhrase),
  },
};

/* Song B02 */
static const SongStep orderB02[] = {
  Play(0),
};
static const Phrase phrasesB02[] = {
  { /* Phrase 0 */
    [0] = Voice(
      DrumBase(11), Echo(255, 70, 80), EchoDelay(2, 35, 1), Tempo(33), MasterVolume(200),
      Pan(10), Volume(255), Ticks(24), Rest, Beat(24, 7, 15), Drum(1), Ticks(47), Drum(1),
      Ticks(1), Drum(1), EndPhrase),
    [1] = Voice(
      InstrumentSlot(6), Volume(255), Pan(4), Beat(24, 6, 13), Note(24), Slide(2, 24, 36),
      Ticks(8), Note(36), Note(35), Note(31), Ticks(48), Note(33)),
    [2] = Voice(
      InstrumentSlot(6), Volume(200), Pan(16), Beat(24, 6, 13), Note(36), Slide(2, 24, 48),
      Ticks(8), Note(48), Note(47), Note(43), Ticks(48), Note(45)),
    [3] = Voice(
      InstrumentSlot(0), Volume(200), Pan(8), Beat(24, 6, 13), Note(31), Slide(2, 24, 43),
      Ticks(8), Note(43), Note(41), Note(38), Ticks(48), Note(40)),
    [4] = Voice(
      InstrumentSlot(2), Pan(11), Volume(255), Beat(24, 6, 13), Note(33), Slide(2, 24, 21),
      Ticks(8), Note(21), Note(21), Note(21), Ticks(48), Note(21)),
    [5] = Voice(
      InstrumentSlot(5), Pan(5), Volume(255), Ticks(24), Rest, Beat(8, 7, 15), Note(36), Pan(11),
      Ticks(4), Note(31), Note(31), Pan(15), Ticks(8), Note(28), Ticks(39), Drum(0),
      InstrumentSlot(5), Ticks(2), Note(28), Ticks(7), Note(28), EndPhrase),
  },
};

/* Song B03 */
static const SongStep orderB03[] = {
  Play(0),
};
static const Phrase phrasesB03[] = {
  { /* Phrase 0 */
    [0] = Voice(
      DrumBase(11), Tempo(27), InstrumentSlot(6), MasterVolume(220), Volume(255), Pan(5),
      Beat(6, 6, 15), Note(33), Note(31), Note(33), Note(33), Rest, Note(36), Rest, Note(38),
      Rest, Note(40), Rest, Note(43), Ticks(24), Note(45), Slide(12, 12, 39), EndPhrase),
    [1] = Voice(
      InstrumentSlot(6), Volume(255), Pan(15), Beat(6, 6, 15), Note(28), Note(26), Note(28),
      Note(28), Rest, Note(31), Rest, Note(33), Rest, Note(35), Rest, Note(38), Ticks(24),
      Note(40), Slide(12, 12, 34)),
    [2] = Voice(
      InstrumentSlot(5), Volume(170), Pan(4), Beat(6, 7, 15), Note(36), Note(36), Note(36),
      Pan(11), Ticks(12), Note(31), Note(31), Note(31), Pan(16), Note(28), Ticks(6), Note(28),
      Ticks(24), Drum(0)),
    [3] = Voice(
      Volume(200), Pan(10), Beat(6, 7, 15), Drum(1), Drum(1), Drum(1), Drum(1), Drum(1), Drum(1),
      Drum(1), Drum(1), Drum(1), Drum(1), Drum(1), Drum(1), Ticks(24), Drum(1)),
    [4] = Voice(
      InstrumentSlot(2), Volume(255), Pan(10), Beat(6, 5, 15), Note(21), Note(33), Note(21),
      Ticks(12), Note(21), Ticks(6), Note(33), Note(21), Ticks(12), Note(21), Ticks(6), Note(28),
      Note(16), Note(28), Ticks(24), Note(21), EndPhrase),
  },
};

/* Song B04 */
static const SongStep orderB04[] = {
  Play(0), Play(1), Play(1), Play(2), Play(3), Repeat(255, 1),
};
static const Phrase phrasesB04[] = {
  { /* Phrase 0 */
    [0] = Voice(
      DrumBase(11), Echo(255, 70, 80), EchoDelay(2, 30, 1), Tempo(33), MasterVolume(200),
      Volume(255), Pan(10), Beat(24, 7, 15), Drum(1), Drum(1), Drum(1), Drum(1), Drum(1),
      Drum(1), Drum(1), Drum(1), Drum(1), Drum(1), Drum(1), Drum(1), Drum(1), Drum(1), Drum(1),
      Drum(1), EndPhrase),
    [1] = Voice(
      InstrumentSlot(2), Volume(255), Pan(11), Beat(12, 5, 15), Note(21), Note(33), Note(21),
      Note(33), Note(21), Note(33), Note(21), Note(33), Note(21), Note(33), Note(21), Note(33),
      Note(21), Note(33), Note(21), Note(33), Note(21), Note(33), Note(21), Note(33), Note(21),
      Note(33), Note(21), Note(33), Note(21), Note(33), Note(21), Note(33), Note(21), Ticks(6),
      Note(33), Note(33), Ticks(12), Note(21), Note(33)),
    [2] = Voice(
      InstrumentSlot(0), Volume(200), Pan(10), Beat(96, 7, 13), Note(40), Tie, Tie, Tie),
    [3] = Voice(
      InstrumentSlot(0), Volume(150), Pan(18), Beat(6, 4, 13), Note(52), Note(52), Note(52),
      Note(48), Note(48), Note(48), Note(52), Note(48), Note(52), Note(52), Note(52), Note(48),
      Note(48), Note(48), Note(52), Note(48), Note(52), Note(52), Note(52), Note(48), Note(48),
      Note(48), Note(52), Note(48), Note(52), Note(52), Note(52), Note(48), Note(48), Note(48),
      Note(52), Note(48), Note(52), Note(52), Note(52), Note(48), Note(48), Note(48), Note(52),
      Note(48), Note(52), Note(52), Note(52), Note(48), Note(48), Note(48), Note(52), Note(48),
      Note(52), Note(52), Note(52), Note(48), Note(48), Note(48), Note(52), Note(48), Note(52),
      Note(52), Note(52), Note(48), Note(48), Note(48), Note(52), Note(48)),
    [4] = Voice(
      InstrumentSlot(0), Volume(150), Pan(8), Beat(6, 4, 13), Note(48), Note(48), Note(48),
      Note(45), Note(45), Note(45), Note(48), Note(45), Note(48), Note(48), Note(48), Note(45),
      Note(45), Note(45), Note(48), Note(45), Note(48), Note(48), Note(48), Note(45), Note(45),
      Note(45), Note(48), Note(45), Note(48), Note(48), Note(48), Note(45), Note(45), Note(45),
      Note(48), Note(45), Note(48), Note(48), Note(48), Note(45), Note(45), Note(45), Note(48),
      Note(45), Note(48), Note(48), Note(48), Note(45), Note(45), Note(45), Note(48), Note(45),
      Note(48), Note(48), Note(48), Note(45), Note(45), Note(45), Note(48), Note(45), Note(48),
      Note(48), Note(48), Note(45), Note(45), Note(45), Note(48), Note(45)),
    [5] = Voice(
      Volume(255), Pan(9), Ticks(24), Rest, Beat(48, 7, 15), Drum(2), Ticks(24), Drum(2), Rest,
      Ticks(48), Drum(2), Ticks(24), Drum(2), Rest, Ticks(48), Drum(2), Ticks(24), Drum(2), Rest,
      Ticks(48), Drum(2), Ticks(12), Drum(2), InstrumentSlot(5), Pan(5), Volume(200), Ticks(6),
      Note(36), Pan(11), Note(31)),
    [6] = Voice(
      Volume(190), Pan(0), Beat(12, 0, 11), Drum(0), Beat(12, 0, 7), Drum(0), Beat(12, 0, 15),
      Drum(0), Beat(12, 0, 9), Drum(0), Beat(12, 0, 11), Drum(0), Beat(12, 0, 7), Drum(0),
      Beat(12, 0, 15), Drum(0), Beat(12, 0, 9), Drum(0), Beat(12, 0, 11), Drum(0),
      Beat(12, 0, 7), Drum(0), Beat(12, 0, 15), Drum(0), Beat(12, 0, 9), Drum(0),
      Beat(12, 0, 11), Drum(0), Beat(12, 0, 7), Drum(0), Beat(12, 0, 15), Drum(0),
      Beat(12, 0, 9), Drum(0), Beat(12, 0, 11), Drum(0), Beat(12, 0, 7), Drum(0),
      Beat(12, 0, 15), Drum(0), Beat(12, 0, 9), Drum(0), Beat(12, 0, 11), Drum(0),
      Beat(12, 0, 7), Drum(0), Beat(12, 0, 15), Drum(0), Beat(12, 0, 9), Drum(0),
      Beat(12, 0, 11), Drum(0), Beat(12, 0, 7), Drum(0), Beat(12, 0, 15), Drum(0),
      Beat(12, 0, 9), Drum(0), Beat(12, 0, 11), Drum(0), Beat(12, 0, 7), Drum(0),
      Beat(12, 0, 15), Drum(0), Beat(12, 0, 9), Drum(0)),
  },
  { /* Phrase 1 */
    [0] = Voice(
      Beat(24, 7, 15), Drum(1), Drum(1), Drum(1), Drum(1), Drum(1), Drum(1), Drum(1), Drum(1),
      Drum(1), Drum(1), Drum(1), Drum(1), Drum(1), Drum(1), Drum(1), Drum(1), EndPhrase),
    [1] = Voice(
      InstrumentSlot(2), Volume(255), Pan(11), Beat(12, 5, 15), Note(21), Note(33), Note(21),
      Note(33), Note(21), Note(33), Note(21), Note(33), Note(20), Note(32), Note(20), Note(32),
      Note(20), Note(32), Note(20), Note(32), Note(19), Note(31), Note(19), Note(31), Note(19),
      Note(31), Note(19), Note(31), Note(18), Note(30), Note(18), Note(30), Note(18), Ticks(6),
      Note(30), Note(30), Ticks(12), Note(18), Note(30)),
    [2] = Voice(
      Beat(60, 7, 13), Note(45), Ticks(12), Note(40), Note(45), Note(40), Ticks(60), Note(44),
      Ticks(12), Note(39), Note(44), Note(39), Ticks(60), Note(43), Ticks(12), Note(38),
      Note(43), Note(38), Ticks(60), Note(42), Ticks(12), Note(42), Note(43), Note(44)),
    [3] = Voice(
      InstrumentSlot(0), Volume(130), Pan(18), Beat(6, 4, 13), Note(52), Note(52), Note(52),
      Note(48), Note(48), Note(48), Note(52), Note(48), Note(52), Note(52), Note(52), Note(48),
      Note(48), Note(48), Note(52), Note(48), Note(52), Note(52), Note(52), Note(48), Note(48),
      Note(48), Note(52), Note(48), Note(52), Note(52), Note(52), Note(48), Note(48), Note(48),
      Note(52), Note(48), Note(52), Note(52), Note(52), Note(48), Note(48), Note(48), Note(52),
      Note(48), Note(52), Note(52), Note(52), Note(48), Note(48), Note(48), Note(52), Note(48),
      Note(52), Note(52), Note(52), Note(48), Note(48), Note(48), Note(52), Note(48), Note(52),
      Note(52), Note(52), Note(48), Note(48), Note(48), Note(52), Note(48)),
    [4] = Voice(
      InstrumentSlot(0), Volume(130), Pan(8), Beat(6, 4, 13), Note(48), Note(48), Note(48),
      Note(45), Note(45), Note(45), Note(48), Note(45), Note(48), Note(48), Note(48), Note(45),
      Note(45), Note(45), Note(48), Note(45), Note(48), Note(48), Note(48), Note(45), Note(45),
      Note(45), Note(48), Note(45), Note(48), Note(48), Note(48), Note(45), Note(45), Note(45),
      Note(48), Note(45), Note(48), Note(48), Note(48), Note(45), Note(45), Note(45), Note(48),
      Note(45), Note(48), Note(48), Note(48), Note(45), Note(45), Note(45), Note(48), Note(45),
      Note(48), Note(48), Note(48), Note(45), Note(45), Note(45), Note(48), Note(45), Note(48),
      Note(48), Note(48), Note(45), Note(45), Note(45), Note(48), Note(45)),
    [5] = Voice(
      Volume(255), Pan(9), Ticks(24), Rest, Beat(48, 7, 15), Drum(2), Ticks(24), Drum(2), Rest,
      Ticks(48), Drum(2), Ticks(24), Drum(2), Rest, Ticks(48), Drum(2), Ticks(24), Drum(2), Rest,
      Ticks(48), Drum(2), Ticks(24), Drum(2)),
    [6] = Voice(
      Volume(190), Pan(0), Beat(12, 0, 11), Drum(0), Beat(12, 0, 7), Drum(0), Beat(12, 0, 15),
      Drum(0), Beat(12, 0, 9), Drum(0), Beat(12, 0, 11), Drum(0), Beat(12, 0, 7), Drum(0),
      Beat(12, 0, 15), Drum(0), Beat(12, 0, 9), Drum(0), Beat(12, 0, 11), Drum(0),
      Beat(12, 0, 7), Drum(0), Beat(12, 0, 15), Drum(0), Beat(12, 0, 9), Drum(0),
      Beat(12, 0, 11), Drum(0), Beat(12, 0, 7), Drum(0), Beat(12, 0, 15), Drum(0),
      Beat(12, 0, 9), Drum(0), Beat(12, 0, 11), Drum(0), Beat(12, 0, 7), Drum(0),
      Beat(12, 0, 15), Drum(0), Beat(12, 0, 9), Drum(0), Beat(12, 0, 11), Drum(0),
      Beat(12, 0, 7), Drum(0), Beat(12, 0, 15), Drum(0), Beat(12, 0, 9), Drum(0),
      Beat(12, 0, 11), Drum(0), Beat(12, 0, 7), Drum(0), Beat(12, 0, 15), Drum(0),
      Beat(12, 0, 9), Drum(0), Beat(12, 0, 11), Drum(0), Beat(12, 0, 7), Drum(0),
      Beat(12, 0, 15), Drum(0), Beat(12, 7, 15), Drum(0)),
  },
  { /* Phrase 2 */
    [0] = Voice(
      Beat(36, 7, 15), Drum(1), Ticks(12), Drum(1), Ticks(36), Drum(1), Ticks(12), Drum(1), Rest,
      Ticks(24), Drum(1), Ticks(12), Drum(1), Ticks(48), Drum(1), Ticks(36), Drum(1), Ticks(12),
      Drum(1), Ticks(36), Drum(1), Ticks(12), Drum(1), Rest, Ticks(24), Drum(1), Ticks(12),
      Drum(1), Ticks(36), Drum(1), Ticks(12), Drum(1), EndPhrase),
    [1] = Voice(
      Beat(36, 4, 15), Note(21), Beat(12, 2, 15), Note(21), Beat(36, 4, 15), Note(21),
      Beat(12, 6, 15), Note(21), Beat(12, 0, 15), Tie, Beat(24, 4, 15), Note(21),
      Beat(12, 2, 15), Note(21), Beat(36, 5, 15), Note(21), Beat(6, 3, 15), Note(33), Note(21),
      Beat(36, 4, 15), Note(21), Beat(12, 2, 15), Note(21), Beat(36, 4, 15), Note(21),
      Beat(12, 5, 15), Note(21), Beat(12, 0, 15), Tie, Beat(12, 4, 15), Note(21), Note(21),
      Note(21), Note(21), Beat(6, 2, 15), Note(21), Note(21), Beat(18, 4, 15), Note(21),
      Ticks(6), Note(21)),
    [2] = Voice(
      Beat(96, 7, 13), Note(33), Tie, Tie, Tie),
    [3] = Voice(
      InstrumentSlot(6), Volume(200), Beat(36, 4, 13), Note(36), Beat(12, 2, 13), Note(36),
      Beat(36, 4, 13), Note(36), Beat(12, 6, 13), Note(36), Beat(12, 0, 13), Tie,
      Beat(24, 4, 13), Note(36), Beat(12, 2, 13), Note(35), Beat(36, 5, 13), Note(36),
      Beat(12, 2, 13), Note(36), Beat(36, 4, 13), Note(36), Beat(12, 2, 13), Note(36),
      Beat(24, 4, 13), Note(36), Beat(12, 2, 13), Note(36), Beat(12, 4, 13), Note(38),
      Beat(12, 0, 13), Tie, Beat(24, 4, 13), Note(38), Beat(12, 2, 13), Note(35),
      Beat(48, 4, 13), Note(36)),
    [4] = Voice(
      InstrumentSlot(6), Volume(200), Beat(36, 4, 13), Note(33), Beat(12, 2, 13), Note(33),
      Beat(36, 4, 13), Note(33), Beat(12, 6, 13), Note(33), Beat(12, 0, 13), Tie,
      Beat(24, 4, 13), Note(33), Beat(12, 2, 13), Note(33), Beat(36, 5, 13), Note(33),
      Beat(12, 2, 13), Note(33), Beat(36, 4, 13), Note(33), Beat(12, 2, 13), Note(33),
      Beat(24, 4, 13), Note(33), Beat(12, 2, 13), Note(33), Beat(12, 4, 13), Note(33),
      Beat(12, 0, 13), Tie, Beat(24, 4, 13), Note(33), Beat(12, 2, 13), Note(33),
      Beat(48, 4, 13), Note(33)),
    [5] = Voice(
      Ticks(24), Rest, Beat(48, 7, 15), Drum(2), Ticks(24), Drum(2), Rest, Ticks(48), Drum(2),
      Ticks(24), Drum(2), Rest, Ticks(48), Drum(2), Ticks(24), Drum(2), Rest, Ticks(48), Drum(2),
      Ticks(24), Drum(2)),
    [6] = Voice(
      Beat(24, 7, 11), Drum(0), Beat(24, 7, 13), Drum(0), Beat(24, 7, 11), Drum(0),
      Beat(24, 7, 15), Drum(0), Beat(24, 7, 11), Drum(0), Beat(24, 7, 13), Drum(0),
      Beat(24, 7, 11), Drum(0), Beat(24, 7, 15), Drum(0), Beat(24, 7, 11), Drum(0),
      Beat(24, 7, 13), Drum(0), Beat(24, 7, 11), Drum(0), Beat(24, 7, 15), Drum(0),
      Beat(24, 7, 11), Drum(0), Beat(24, 7, 13), Drum(0), Beat(24, 7, 11), Drum(0),
      Beat(24, 7, 15), Drum(0)),
  },
  { /* Phrase 3 */
    [0] = Voice(
      Beat(36, 7, 15), Drum(1), Ticks(12), Drum(1), Ticks(36), Drum(1), Ticks(12), Drum(1), Rest,
      Ticks(24), Drum(1), Ticks(12), Drum(1), Ticks(48), Drum(1), Ticks(36), Drum(1), Ticks(12),
      Drum(1), Ticks(36), Drum(1), Ticks(12), Drum(1), Rest, Ticks(24), Drum(1), Ticks(12),
      Drum(1), Ticks(36), Drum(1), Ticks(12), Drum(1), EndPhrase),
    [1] = Voice(
      Beat(36, 4, 15), Note(21), Beat(12, 2, 15), Note(21), Beat(36, 4, 15), Note(21),
      Beat(12, 6, 15), Note(21), Beat(12, 0, 15), Tie, Beat(24, 4, 15), Note(21),
      Beat(12, 2, 15), Note(21), Beat(36, 5, 15), Note(21), Beat(6, 3, 15), Note(33), Note(21),
      Beat(36, 4, 15), Note(21), Beat(12, 2, 15), Note(21), Beat(24, 4, 15), Note(21), Ticks(12),
      Note(33), Beat(12, 5, 15), Note(21), Beat(12, 4, 15), Note(21), Note(33), Ticks(6),
      Note(21), Note(21), Note(19), Note(19), Beat(12, 2, 15), Note(28), Beat(6, 4, 15),
      Note(21), Note(21), Note(26), Ticks(12), Note(21), Ticks(6), Note(24)),
    [2] = Voice(
      Beat(96, 7, 13), Note(33), Tie, Tie, Tie),
    [3] = Voice(
      InstrumentSlot(6), Volume(190), Beat(36, 4, 13), Note(36), Beat(12, 2, 13), Note(36),
      Beat(36, 4, 13), Note(36), Beat(12, 6, 13), Note(36), Beat(12, 0, 13), Tie,
      Beat(24, 4, 13), Note(36), Beat(12, 2, 13), Note(35), Beat(36, 5, 13), Note(36),
      Beat(12, 2, 13), Note(36), Beat(36, 4, 13), Note(36), Beat(12, 2, 13), Note(36),
      Beat(24, 4, 13), Note(36), Beat(12, 2, 13), Note(36), Beat(12, 4, 13), Note(38),
      Beat(12, 0, 13), Tie, Beat(24, 4, 13), Note(38), Beat(12, 2, 13), Note(35),
      Beat(12, 4, 13), Note(36), Note(36), Ticks(24), Note(36)),
    [4] = Voice(
      InstrumentSlot(6), Volume(190), Beat(36, 4, 13), Note(33), Beat(12, 2, 13), Note(33),
      Beat(36, 4, 13), Note(33), Beat(12, 6, 13), Note(33), Beat(12, 0, 13), Tie,
      Beat(24, 4, 13), Note(33), Beat(12, 2, 13), Note(33), Beat(36, 5, 13), Note(33),
      Beat(12, 2, 13), Note(33), Beat(36, 4, 13), Note(33), Beat(12, 2, 13), Note(33),
      Beat(24, 4, 13), Note(33), Beat(12, 2, 13), Note(33), Beat(12, 4, 13), Note(33),
      Beat(12, 0, 13), Tie, Beat(24, 4, 13), Note(33), Beat(12, 2, 13), Note(33),
      Beat(12, 4, 13), Note(33), Note(33), Ticks(24), Note(33)),
    [5] = Voice(
      Ticks(24), Rest, Beat(48, 7, 15), Drum(2), Ticks(24), Drum(2), Rest, Ticks(48), Drum(2),
      Ticks(24), Drum(2), Rest, Ticks(48), Drum(2), Ticks(24), Drum(2), Rest, Ticks(48), Drum(2),
      InstrumentSlot(5), Pan(5), Volume(220), Ticks(12), Note(36), Pan(11), Ticks(6), Note(31),
      Pan(15), Note(28)),
    [6] = Voice(
      Beat(24, 7, 11), Drum(0), Beat(24, 7, 13), Drum(0), Beat(24, 7, 11), Drum(0),
      Beat(24, 7, 15), Drum(0), Beat(24, 7, 11), Drum(0), Beat(24, 7, 13), Drum(0),
      Beat(24, 7, 11), Drum(0), Beat(24, 7, 15), Drum(0), Beat(24, 7, 11), Drum(0),
      Beat(24, 7, 13), Drum(0), Beat(24, 7, 11), Drum(0), Beat(24, 7, 15), Drum(0),
      Beat(24, 7, 11), Drum(0), Beat(24, 7, 13), Drum(0), Beat(24, 7, 11), Drum(0),
      Beat(24, 7, 15), Drum(0), EndPhrase),
  },
};

/* Song B05 */
static const SongStep orderB05[] = {
  Play(0), Play(1), Play(1), Play(2), Play(3), Play(2), Play(4), Repeat(255, 1),
};
static const Phrase phrasesB05[] = {
  { /* Phrase 0 */
    [0] = Voice(
      DrumBase(11), Echo(255, 70, 80), EchoDelay(2, 30, 1), Tempo(28), MasterVolume(200),
      Volume(255), Pan(10), Beat(24, 7, 15), Drum(1), Drum(1), Drum(1), Drum(1), EndPhrase),
    [1] = Voice(
      Volume(140), Pan(18), InstrumentSlot(3), Beat(4, 4, 13), Note(57), Note(56), Note(55),
      Note(54), Note(53), Note(52), Note(51), Note(50), Note(49), Note(48), Note(47), Note(46),
      Note(45), Note(44), Note(43), Note(42), Note(41), Note(40), Note(39), Note(38), Note(37),
      Note(36), Note(35), Note(34)),
    [2] = Voice(
      Volume(180), Pan(2), Beat(24, 1, 11), Drum(0), Beat(24, 7, 13), Drum(0), Beat(8, 1, 11),
      Drum(0), Beat(8, 1, 9), Drum(0), Beat(8, 1, 11), Drum(0), Beat(24, 1, 15), Drum(0)),
  },
  { /* Phrase 1 */
    [0] = Voice(
      Beat(12, 7, 15), Drum(1), Drum(1), Ticks(24), Drum(2), Drum(1), Ticks(12), Drum(2),
      Drum(1), Drum(1), Drum(1), Ticks(24), Drum(2), Drum(1), Ticks(12), Drum(2), Drum(1),
      Drum(1), Drum(1), Ticks(24), Drum(2), Drum(1), Ticks(12), Drum(2), Drum(1), Drum(1),
      Drum(1), Ticks(24), Drum(2), Drum(1), Ticks(12), Drum(2), Drum(1), EndPhrase),
    [1] = Voice(
      InstrumentSlot(1), Pan(15), Volume(180), Beat(96, 6, 13), Note(57), Beat(84, 7, 13), Tie,
      Beat(6, 6, 13), Note(55), Note(53), Beat(84, 7, 13), Note(52), Beat(6, 6, 13), Note(50),
      Note(48), Beat(96, 7, 13), Note(45)),
    [2] = Voice(
      InstrumentSlot(0), Pan(9), Volume(170), Vibrato(12, 20, 50), VibratoFade(6),
      Beat(36, 6, 13), Note(59), Slide(2, 3, 60), Ticks(12), Note(62), Ticks(36), Note(64),
      Ticks(12), Note(67), Ticks(18), Note(62), Slide(2, 2, 64), Note(62), Beat(12, 4, 13),
      Note(60), Beat(24, 6, 13), Note(59), Slide(1, 1, 60), Beat(24, 3, 13), Note(62),
      Beat(36, 6, 13), Note(57), Ticks(12), Note(60), Ticks(24), Note(55), Slide(2, 2, 57),
      Note(55), Ticks(18), Note(57), Note(57), Ticks(12), Note(59), Slide(1, 1, 60),
      Beat(48, 5, 13), Note(57)),
    [3] = Voice(
      InstrumentSlot(2), Pan(10), Volume(255), Beat(12, 4, 15), Note(21), Note(21),
      Beat(24, 5, 15), Note(24), Note(26), Beat(12, 4, 15), Note(28), Note(24), Note(21),
      Note(21), Beat(24, 5, 15), Note(24), Note(26), Beat(12, 4, 15), Note(28), Note(24),
      Note(21), Note(21), Beat(24, 5, 15), Note(24), Note(26), Beat(12, 4, 15), Note(28),
      Note(24), Note(21), Note(21), Beat(24, 5, 15), Note(24), Note(26), Beat(12, 4, 15),
      Note(28), Note(24)),
    [4] = Voice(
      InstrumentSlot(4), Pan(3), Volume(190), Beat(18, 6, 13), Note(52), Note(52), Ticks(12),
      Note(52), Ticks(48), Note(52), Ticks(84), Rest, Ticks(6), Note(52), Note(52), Ticks(18),
      Note(52), Note(52), Ticks(12), Note(52), Ticks(48), Note(52), Ticks(84), Rest, Ticks(6),
      Note(52), Note(52)),
    [5] = Voice(
      InstrumentSlot(4), Pan(9), Volume(190), Beat(18, 6, 13), Note(45), Note(45), Ticks(12),
      Note(45), Ticks(48), Note(45), Ticks(84), Rest, Ticks(6), Note(45), Note(45), Ticks(18),
      Note(45), Note(45), Ticks(12), Note(45), Ticks(48), Note(45), Ticks(84), Rest, Ticks(6),
      Note(45), Note(45)),
    [6] = Voice(
      InstrumentSlot(3), Pan(18), Volume(50), Ticks(96), Rest, Fade(72, 200), Beat(6, 4, 13),
      Note(57), Note(45), Note(57), Note(45), Note(57), Note(45), Note(57), Note(45), Note(57),
      Note(45), Note(57), Note(45), Note(57), Note(45), Note(57), Note(45), Volume(50),
      Ticks(96), Rest, Fade(72, 200), Ticks(6), Note(57), Note(45), Note(57), Note(45), Note(57),
      Note(45), Note(57), Note(45), Note(57), Note(45), Note(57), Note(45), Note(57), Note(45),
      Note(57), Note(45)),
  },
  { /* Phrase 2 */
    [0] = Voice(
      Beat(12, 7, 15), Drum(1), Drum(1), Drum(2), Drum(1), Ticks(6), Drum(1), Drum(2), Ticks(12),
      Drum(1), Drum(2), Drum(1), Drum(1), Drum(1), Drum(2), Drum(1), Ticks(6), Drum(1), Drum(2),
      Ticks(12), Drum(1), Drum(2), Drum(1), EndPhrase),
    [2] = Voice(
      Beat(12, 2, 13), Note(62), Note(62), Beat(12, 6, 13), Note(62), Beat(12, 4, 13), Note(60),
      Beat(18, 6, 13), Note(62), Slide(1, 3, 64), Ticks(6), Note(62), Ticks(24), Rest,
      Beat(12, 2, 13), Note(62), Note(62), Beat(12, 6, 13), Note(62), Beat(12, 4, 13), Note(60),
      Beat(18, 6, 13), Note(62), Slide(1, 3, 64), Ticks(6), Note(62), Ticks(24), Rest),
    [3] = Voice(
      Beat(12, 4, 15), Note(14), Note(14), Note(26), Note(14), Ticks(6), Note(16), Ticks(18),
      Note(28), Ticks(12), Note(28), Note(16), Note(14), Note(14), Note(26), Note(14), Ticks(6),
      Note(16), Ticks(18), Note(28), Ticks(12), Note(28), Note(16)),
    [4] = Voice(
      Volume(240), Beat(18, 6, 13), Note(50), Note(50), Ticks(12), Note(50), Ticks(48), Rest,
      Ticks(18), Note(50), Note(50), Ticks(12), Note(50), Ticks(48), Rest),
    [5] = Voice(
      Volume(240), Beat(18, 6, 13), Note(45), Note(45), Ticks(12), Note(45), Ticks(48), Rest,
      Ticks(18), Note(45), Note(45), Ticks(12), Note(45), Ticks(48), Rest),
    [6] = Voice(
      Ticks(72), Rest, Beat(6, 2, 13), Note(50), Note(48), Ticks(12), Note(50), Ticks(72), Rest,
      Ticks(6), Note(50), Note(48), Ticks(12), Note(50)),
  },
  { /* Phrase 3 */
    [0] = Voice(
      Beat(12, 7, 15), Drum(1), Drum(1), Drum(2), Drum(1), Ticks(6), Drum(1), Drum(2), Ticks(12),
      Drum(1), Drum(2), Drum(1), Drum(1), Drum(1), Drum(2), Drum(1), Drum(1), Drum(1), Drum(2),
      Drum(1), EndPhrase),
    [1] = Voice(
      Ticks(96), Rest, Beat(24, 6, 13), Note(48), Slide(2, 2, 50), Note(50), Slide(0, 1, 52),
      Note(53), Slide(0, 1, 55), Note(55), Slide(0, 1, 57)),
    [2] = Voice(
      Beat(12, 2, 13), Note(62), Note(62), Beat(12, 6, 13), Note(62), Beat(12, 4, 13), Note(60),
      Beat(18, 6, 13), Note(62), Slide(1, 3, 64), Note(62), Ticks(12), Note(60), Ticks(24),
      Note(60), Slide(2, 2, 62), Note(62), Slide(0, 1, 64), Note(65), Slide(0, 1, 67), Note(67),
      Slide(0, 1, 69)),
    [3] = Voice(
      Beat(12, 4, 15), Note(14), Note(14), Note(26), Note(14), Ticks(6), Note(16), Ticks(18),
      Note(28), Ticks(12), Note(28), Note(16), Beat(12, 6, 15), Note(14), Beat(12, 2, 15),
      Note(26), Beat(12, 6, 15), Note(16), Beat(12, 2, 15), Note(28), Beat(12, 6, 15), Note(19),
      Beat(12, 2, 15), Note(31), Beat(12, 6, 15), Note(21), Beat(12, 2, 15), Note(33)),
    [4] = Voice(
      Beat(18, 6, 13), Note(50), Note(50), Ticks(12), Note(50), Ticks(48), Rest, Ticks(96), Rest),
    [5] = Voice(
      Beat(18, 6, 13), Note(45), Note(45), Ticks(12), Note(45), Ticks(48), Rest, Ticks(96), Rest),
    [6] = Voice(
      Volume(50), Ticks(96), Rest, Fade(72, 200), Ticks(12), Rest, Beat(6, 4, 13), Note(57),
      Note(45), Note(59), Note(47), Note(59), Note(47), Note(62), Note(50), Note(62), Note(50),
      Note(64), Note(52), Note(64), Note(52)),
  },
  { /* Phrase 4 */
    [0] = Voice(
      Beat(12, 7, 15), Drum(1), Drum(1), Drum(2), Drum(1), Drum(1), Drum(1), Drum(2), Drum(1),
      Drum(2), Drum(2), Drum(2), Drum(2), Ticks(24), Drum(2), Ticks(1), Drum(1), Ticks(23),
      Drum(2), EndPhrase),
    [1] = Voice(
      Beat(48, 7, 13), Note(50), Slide(1, 2, 52), Note(53), Slide(1, 2, 55), Beat(12, 2, 13),
      Note(57), Note(57), Note(57), Note(57), Note(57), Ticks(36), Rest),
    [2] = Voice(
      Beat(6, 6, 13), Note(64), Note(64), Note(64), Ticks(30), Rest, Ticks(6), Note(67),
      Note(67), Note(67), Ticks(30), Rest, Beat(12, 2, 13), Note(69), Note(69), Note(69),
      Note(69), Beat(12, 6, 13), Note(69), VibratoOff, Ticks(36), Rest),
    [3] = Voice(
      Beat(12, 6, 15), Note(17), Beat(12, 2, 15), Note(29), Beat(12, 6, 15), Note(17),
      Beat(12, 2, 15), Note(29), Beat(12, 6, 15), Note(16), Beat(12, 2, 15), Note(28),
      Beat(12, 6, 15), Note(16), Beat(12, 2, 15), Note(28), Beat(12, 4, 15), Note(21), Note(21),
      Note(21), Note(21), Note(21), Ticks(6), Rest, Beat(6, 4, 11), Note(12), Beat(24, 4, 15),
      Note(24), Slide(2, 20, 12)),
    [4] = Voice(
      Beat(48, 6, 13), Note(52), Note(55), Ticks(12), Note(57), Note(57), Note(57), Note(57),
      Note(57), Ticks(36), Rest),
    [5] = Voice(
      Beat(48, 6, 13), Note(47), Note(50), Ticks(12), Note(52), Note(52), Note(52), Note(52),
      Note(52), Ticks(36), Rest, EndPhrase),
  },
};

/* Song B06 */
static const SongStep orderB06[] = {
  Play(0), Play(1), Play(2), Play(1), Play(3), Play(1), Play(2), Play(1),
  Play(0), Play(4), Play(4), Play(4), Play(5), Play(6), Play(7), Play(8),
  Play(4), Play(4), Play(4), Play(5), Play(6), Play(7), Play(8), Repeat(255, 9),
};
static const Phrase phrasesB06[] = {
  { /* Phrase 0 */
    [0] = Voice(
      DrumBase(11), Echo(255, 40, 50), EchoDelay(2, 30, 1), Tempo(33), MasterVolume(220),
      Volume(255), Pan(10), Beat(8, 7, 15), Drum(1), Drum(1), Drum(1), Drum(1), Drum(1), Drum(1),
      Drum(1), Drum(1), Drum(1), Ticks(16), Drum(2), Ticks(8), Drum(1), EndPhrase),
    [1] = Voice(
      Volume(220), InstrumentSlot(5), Pan(5), Beat(8, 7, 15), Note(36), Ticks(4), Note(36),
      Note(36), Ticks(8), Note(36), Pan(9), Note(31), Note(31), Note(31), Pan(15), Note(28),
      Note(28), Note(28), Ticks(24), Rest),
    [2] = Voice(
      Volume(200), Pan(2), Ticks(72), Rest, Beat(24, 7, 15), Drum(0)),
  },
  { /* Phrase 1 */
    [0] = Voice(
      Beat(24, 7, 15), Drum(1), Drum(2), Drum(1), Drum(2), EndPhrase),
    [1] = Voice(
      InstrumentSlot(6), Volume(180), Pan(12), Beat(8, 4, 13), Note(45), Note(45), Note(45),
      Beat(24, 5, 13), Note(45), Beat(8, 4, 13), Note(45), Note(45), Note(45), Beat(24, 5, 13),
      Note(45)),
    [2] = Voice(
      InstrumentSlot(0), Volume(190), Pan(8), Tune(10), Beat(8, 4, 13), Note(45), Note(45),
      Note(45), Beat(24, 5, 13), Note(45), Beat(8, 4, 13), Note(45), Note(45), Note(45),
      Beat(24, 5, 13), Note(45)),
    [3] = Voice(
      InstrumentSlot(2), Volume(255), Pan(10), Beat(8, 4, 15), Note(21), Note(21), Note(21),
      Note(33), Note(21), Note(21), Note(28), Note(21), Note(21), Note(33), Note(21), Note(21)),
    [4] = Voice(
      InstrumentSlot(4), Volume(160), Pan(18), Beat(8, 5, 13), Note(45), Note(57), Note(45),
      Note(57), Note(45), Note(57), Note(45), Note(57), Note(45), Note(57), Note(45), Note(57)),
    [5] = Voice(
      InstrumentSlot(4), Volume(130), Pan(3), Ticks(4), Rest, Beat(8, 5, 13), Note(45), Note(57),
      Note(45), Note(57), Note(45), Note(57), Note(45), Note(57), Note(45), Note(57), Note(45),
      Ticks(4), Note(57)),
    [6] = Voice(
      Volume(200), Pan(2), Beat(24, 6, 11), Drum(0), Beat(24, 6, 15), Drum(0), Beat(24, 6, 9),
      Drum(0), Beat(24, 6, 13), Drum(0)),
  },
  { /* Phrase 2 */
    [0] = Voice(
      Beat(16, 7, 15), Drum(1), Ticks(8), Drum(1), Drum(2), Drum(1), Drum(1), Ticks(24), Drum(1),
      Drum(2), EndPhrase),
    [1] = Voice(
      Beat(8, 5, 13), Note(40), Note(38), Note(40), Note(38), Note(40), Note(38),
      Beat(24, 3, 13), Note(40), Note(43)),
    [2] = Voice(
      Beat(8, 5, 13), Note(40), Note(38), Note(40), Note(38), Note(40), Note(38),
      Beat(24, 3, 13), Note(40), Note(43)),
    [3] = Voice(
      Beat(8, 4, 15), Note(16), Note(16), Note(16), Note(28), Note(16), Note(16), Note(23),
      Note(16), Note(16), Note(19), Note(31), Note(19)),
    [5] = Voice(
      Beat(4, 6, 8), Tie, Ticks(92), Rest),
    [6] = Voice(
      Beat(24, 6, 11), Drum(0), Beat(24, 6, 15), Drum(0), Beat(24, 6, 9), Drum(0),
      Beat(24, 6, 13), Drum(0)),
  },
  { /* Phrase 3 */
    [0] = Voice(
      Beat(16, 7, 15), Drum(1), Ticks(8), Drum(1), Drum(2), Drum(1), Drum(1), Ticks(24), Drum(1),
      Drum(2), EndPhrase),
    [1] = Voice(
      Beat(16, 3, 13), Note(52), Beat(8, 4, 13), Note(52), Note(52), Note(50), Note(48),
      Beat(24, 3, 13), Note(50), Ticks(16), Note(48), Beat(8, 5, 13), Note(47)),
    [2] = Voice(
      Beat(16, 3, 13), Note(52), Beat(8, 4, 13), Note(52), Note(52), Note(50), Note(48),
      Beat(24, 3, 13), Note(50), Ticks(16), Note(48), Beat(8, 5, 13), Note(47)),
    [3] = Voice(
      Beat(8, 4, 15), Note(16), Note(16), Note(16), Note(28), Note(16), Note(16), Note(23),
      Note(16), Note(16), Note(19), Note(31), Note(19)),
    [5] = Voice(
      Beat(4, 6, 8), Tie, Ticks(92), Rest),
    [6] = Voice(
      Beat(24, 6, 11), Drum(0), Beat(24, 6, 15), Drum(0), Beat(24, 6, 9), Drum(0),
      Beat(24, 6, 13), Drum(0)),
  },
  { /* Phrase 4 */
    [0] = Voice(
      Beat(24, 7, 15), Drum(1), Drum(2), Drum(1), Drum(2), Ticks(16), Drum(1), Ticks(8), Drum(1),
      Drum(2), Drum(1), Drum(1), Ticks(24), Drum(1), Drum(2), EndPhrase),
    [1] = Voice(
      InstrumentSlot(0), Volume(170), Pan(13), Beat(16, 4, 13), Note(46), Ticks(8), Note(46),
      Beat(24, 6, 13), Note(53), Note(51), Note(49), Beat(8, 4, 13), Note(48), Note(46),
      Note(48), Note(49), Note(48), Note(49), Note(51), Note(49), Note(51), Ticks(24), Note(53)),
    [2] = Voice(
      InstrumentSlot(0), Volume(130), Pan(7), Ticks(8), Rest, Beat(16, 4, 13), Note(46),
      Ticks(8), Note(46), Beat(24, 6, 13), Note(53), Note(51), Note(49), Beat(8, 4, 13),
      Note(48), Note(46), Note(48), Note(49), Note(48), Note(49), Note(51), Note(49), Note(51),
      Ticks(16), Note(53)),
    [3] = Voice(
      InstrumentSlot(2), Pan(10), Volume(255), Beat(8, 4, 15), Note(22), Note(22), Note(22),
      Note(22), Note(34), Note(22), Note(22), Note(22), Note(22), Note(34), Note(22), Note(22),
      Note(17), Note(29), Note(17), Note(17), Note(17), Note(17), Note(29), Note(29), Note(17),
      Note(29), Note(29), Note(17)),
    [4] = Voice(
      InstrumentSlot(4), Volume(160), Pan(18), Beat(8, 5, 13), Note(46), Note(58), Note(46),
      Note(58), Note(46), Note(58), Note(46), Note(58), Note(46), Note(58), Note(46), Note(58),
      Ticks(96), Rest),
    [5] = Voice(
      Ticks(4), Rest, Beat(8, 5, 13), Note(46), Note(58), Note(46), Note(58), Note(46), Note(58),
      Note(46), Note(58), Note(46), Note(58), Note(46), Ticks(4), Note(58), Beat(4, 6, 8), Tie,
      Ticks(92), Rest),
    [6] = Voice(
      Beat(24, 6, 11), Drum(0), Beat(24, 6, 15), Drum(0), Beat(24, 6, 9), Drum(0),
      Beat(24, 6, 13), Drum(0), Beat(24, 6, 11), Drum(0), Beat(24, 6, 15), Drum(0),
      Beat(24, 6, 9), Drum(0), Beat(24, 6, 13), Drum(0)),
  },
  { /* Phrase 5 */
    [0] = Voice(
      Beat(24, 7, 15), Drum(1), Drum(2), Drum(1), Drum(2), Ticks(16), Drum(2), Ticks(8), Drum(1),
      Drum(2), Drum(1), Drum(1), Ticks(24), Drum(2), Drum(1), EndPhrase),
    [1] = Voice(
      Beat(16, 4, 13), Note(46), Ticks(8), Note(46), Beat(24, 6, 13), Note(53), Note(51),
      Note(49), Beat(24, 2, 13), Note(54), Note(56), Note(58), Rest),
    [2] = Voice(
      Ticks(8), Rest, Beat(16, 4, 13), Note(46), Ticks(8), Note(46), Beat(24, 6, 13), Note(53),
      Note(51), Note(49), Beat(24, 2, 13), Note(54), Note(56), Note(58), Ticks(16), Rest),
    [3] = Voice(
      Beat(8, 4, 15), Note(22), Note(22), Note(22), Note(22), Note(34), Note(22), Note(22),
      Note(22), Note(22), Note(34), Note(22), Note(22), Note(15), Note(27), Note(15), Note(17),
      Note(17), Note(17), Note(34), Note(34), Note(22), Note(34), Note(34), Note(22)),
    [4] = Voice(
      Beat(8, 5, 13), Note(46), Note(58), Note(46), Note(58), Note(46), Note(58), Note(46),
      Note(58), Note(46), Note(58), Note(46), Note(58), Ticks(96), Rest),
    [5] = Voice(
      Ticks(4), Rest, Beat(8, 5, 13), Note(46), Note(58), Note(46), Note(58), Note(46), Note(58),
      Note(46), Note(58), Note(46), Note(58), Note(46), Ticks(4), Note(58), Beat(4, 6, 8), Tie,
      Ticks(92), Rest),
    [6] = Voice(
      Beat(24, 6, 11), Drum(0), Beat(24, 6, 15), Drum(0), Beat(24, 6, 9), Drum(0),
      Beat(24, 7, 15), Drum(0), Beat(24, 7, 13), Drum(0), Drum(0), Ticks(16), Drum(0),
      InstrumentSlot(5), Volume(220), Pan(5), Beat(8, 7, 15), Note(36), Pan(15), Ticks(24),
      Note(28)),
  },
  { /* Phrase 6 */
    [0] = Voice(
      Beat(24, 7, 15), Drum(1), Drum(1), Drum(1), Drum(1), Drum(1), Drum(1), Drum(1), Drum(1),
      Drum(1), Drum(1), Drum(1), Drum(1), Drum(1), Drum(1), Drum(1), Drum(1), EndPhrase),
    [1] = Voice(
      Volume(170), InstrumentSlot(6), Beat(16, 4, 15), Note(46), Ticks(32), Rest, Beat(8, 3, 15),
      Note(46), Note(46), Note(46), Beat(24, 3, 15), Note(46), Rest, Note(46), Note(46), Rest,
      Beat(8, 3, 15), Note(46), Note(46), Note(46), Beat(24, 3, 15), Note(46), Rest, Note(46),
      Note(46), Rest, Beat(8, 3, 15), Note(46), Note(46), Note(46), Beat(24, 3, 15), Note(46)),
    [2] = Voice(
      Volume(170), InstrumentSlot(0), Beat(16, 4, 15), Note(53), Ticks(32), Rest, Beat(8, 3, 15),
      Note(53), Note(53), Note(53), Beat(24, 3, 15), Note(53), Rest, Note(53), Note(53), Rest,
      Beat(8, 3, 15), Note(53), Note(53), Note(53), Beat(24, 3, 15), Note(53), Rest, Note(53),
      Note(53), Rest, Beat(8, 3, 15), Note(53), Note(53), Note(53), Beat(24, 3, 15), Note(53)),
    [3] = Voice(
      InstrumentSlot(6), Pan(14), Volume(150), Beat(96, 7, 13), Note(34), Tie, Tie, Tie),
    [4] = Voice(
      InstrumentSlot(6), Pan(6), Volume(150), Beat(96, 7, 13), Note(41), Tie, Tie, Tie),
    [5] = Voice(
      InstrumentSlot(2), Volume(255), Pan(10), Beat(16, 3, 15), Note(22), Ticks(32), Rest,
      Ticks(8), Note(22), Note(22), Note(22), Beat(24, 3, 15), Note(22), Rest, Note(22),
      Note(22), Rest, Beat(8, 3, 15), Note(22), Note(22), Note(22), Beat(24, 3, 15), Note(22),
      Rest, Note(22), Note(22), Rest, Beat(8, 3, 15), Note(22), Note(22), Note(22),
      Beat(24, 3, 15), Note(22)),
    [6] = Voice(
      Volume(255), Pan(10), Beat(48, 7, 15), Drum(2), Ticks(24), Drum(2), Drum(2), Rest, Drum(2),
      Ticks(48), Drum(2), Ticks(24), Drum(2), Ticks(48), Drum(2), Ticks(24), Drum(2), Ticks(48),
      Drum(2), Ticks(8), Drum(2), Drum(2), Drum(2), Ticks(24), Drum(2)),
  },
  { /* Phrase 7 */
    [0] = Voice(
      Beat(24, 7, 15), Drum(1), Drum(1), Drum(1), Drum(1), Drum(1), Drum(1), Drum(1), Drum(1),
      Drum(1), Drum(1), Drum(1), Drum(1), Drum(1), Drum(1), Drum(1), Drum(1), EndPhrase),
    [1] = Voice(
      Beat(16, 4, 15), Note(47), Ticks(32), Rest, Beat(8, 3, 15), Note(47), Note(47), Note(47),
      Beat(24, 3, 15), Note(47), Rest, Note(47), Note(47), Rest, Beat(8, 3, 15), Note(47),
      Note(47), Note(47), Beat(24, 3, 15), Note(47), Rest, Note(47), Note(47), Rest,
      Beat(8, 3, 15), Note(47), Note(47), Note(47), Beat(24, 3, 15), Note(47)),
    [2] = Voice(
      Beat(16, 4, 15), Note(54), Ticks(32), Rest, Beat(8, 3, 15), Note(54), Note(54), Note(54),
      Beat(24, 3, 15), Note(54), Rest, Note(54), Note(54), Rest, Beat(8, 3, 15), Note(54),
      Note(54), Note(54), Beat(24, 3, 15), Note(54), Rest, Note(54), Note(54), Rest,
      Beat(8, 3, 15), Note(54), Note(54), Note(54), Beat(24, 3, 15), Note(54)),
    [3] = Voice(
      Beat(96, 7, 13), Note(35), Tie, Tie, Tie),
    [4] = Voice(
      Beat(96, 7, 13), Note(42), Tie, Tie, Tie),
    [5] = Voice(
      Beat(16, 3, 15), Note(23), Ticks(32), Rest, Ticks(8), Note(23), Note(23), Note(23),
      Beat(24, 3, 15), Note(23), Rest, Note(23), Note(23), Rest, Beat(8, 3, 15), Note(23),
      Note(23), Note(23), Beat(24, 3, 15), Note(23), Rest, Note(23), Note(23), Rest,
      Beat(8, 3, 15), Note(23), Note(23), Note(23), Beat(24, 3, 15), Note(23)),
    [6] = Voice(
      Beat(48, 7, 15), Drum(2), Ticks(24), Drum(2), Drum(2), Rest, Drum(2), Ticks(48), Drum(2),
      Ticks(24), Drum(2), Ticks(48), Drum(2), Ticks(24), Drum(2), Ticks(48), Drum(2), Ticks(8),
      Drum(2), Drum(2), Drum(2), Ticks(24), Drum(2)),
  },
  { /* Phrase 8 */
    [0] = Voice(
      Beat(24, 7, 15), Drum(1), Drum(1), Drum(1), Drum(1), Drum(1), Drum(1), Drum(1), Drum(1),
      EndPhrase),
    [1] = Voice(
      Beat(8, 6, 13), Note(46), Note(44), Note(45), Note(43), Note(44), Note(45), Note(46),
      Note(44), Note(46), Note(43), Note(44), Note(45), Note(46), Note(44), Note(45), Note(43),
      Note(44), Note(45), Note(46), Note(44), Note(46), Note(43), Note(44), Note(45)),
    [2] = Voice(
      Ticks(96), Rest, Beat(8, 6, 13), Note(58), Note(56), Note(57), Note(55), Note(56),
      Note(57), Note(58), Note(56), Note(58), Note(55), Note(56), Note(57)),
    [3] = Voice(
      InstrumentSlot(2), Volume(255), Pan(10), Ticks(96), Rest, Beat(8, 4, 15), Note(34),
      Note(29), Note(34), Note(34), Note(29), Note(34), Note(29), Note(34), Note(29), Note(22),
      Note(34), Note(22)),
    [4] = Voice(
      Volume(255), Pan(9), Ticks(96), Rest, Beat(4, 6, 3), Drum(2), Beat(4, 6, 2), Drum(2),
      Drum(2), Drum(2), Drum(2), Drum(2), Beat(4, 6, 7), Drum(2), Beat(4, 6, 5), Drum(2),
      Drum(2), Drum(2), Drum(2), Drum(2), Beat(4, 6, 11), Drum(2), Beat(4, 6, 9), Drum(2),
      Drum(2), Drum(2), Drum(2), Drum(2), Beat(4, 6, 15), Drum(2), Beat(4, 6, 13), Drum(2),
      Drum(2), Drum(2), Drum(2), Drum(2)),
    [5] = Voice(
      InstrumentSlot(4), Volume(130), Pan(3), Ticks(96), Rest, Rest, EndPhrase),
  },
};

/* Song B07 */
static const SongStep orderB07[] = {
  Play(0), Play(1), Play(0), Play(2), Play(0), Play(1), Play(0), Play(3),
  Play(4), Play(5), Play(6), Play(7), Repeat(255, 0),
};
static const Phrase phrasesB07[] = {
  { /* Phrase 0 */
    [0] = Voice(
      DrumBase(11), Echo(255, 40, 50), EchoDelay(1, 40, 1), Tempo(30), MasterVolume(210),
      Volume(255), Pan(10), Beat(18, 7, 15), Drum(1), Ticks(6), Drum(1), Ticks(12), Drum(2),
      Drum(1), Ticks(24), Drum(1), Drum(2), EndPhrase),
    [1] = Voice(
      InstrumentSlot(2), Pan(11), Volume(255), Beat(18, 4, 15), Note(21), Note(33), Ticks(12),
      Note(21), Ticks(36), Note(21), Ticks(6), Note(33), Note(21)),
    [2] = Voice(
      InstrumentSlot(6), Pan(13), Volume(230), Beat(6, 5, 13), Note(33), Beat(12, 3, 13),
      Note(35), Beat(18, 5, 13), Note(36), Beat(12, 2, 13), Note(40), Beat(12, 3, 13), Note(38),
      Note(36), Note(35), Note(31)),
    [3] = Voice(
      InstrumentSlot(4), Pan(18), Volume(180), Ticks(12), Rest, Beat(6, 5, 13), Note(52),
      Note(52), Ticks(12), Rest, Ticks(6), Note(52), Note(52), Ticks(12), Rest, Ticks(6),
      Note(54), Note(54), Ticks(12), Rest, Ticks(6), Note(54), Note(54)),
    [4] = Voice(
      InstrumentSlot(4), Pan(14), Volume(180), Ticks(12), Rest, Beat(6, 5, 13), Note(48),
      Note(48), Ticks(12), Rest, Ticks(6), Note(48), Note(48), Ticks(12), Rest, Ticks(6),
      Note(50), Note(50), Ticks(12), Rest, Ticks(6), Note(50), Note(50)),
    [5] = Voice(
      InstrumentSlot(6), Pan(4), Volume(170), Ticks(3), Rest, Beat(6, 5, 13), Note(33),
      Beat(12, 3, 13), Note(35), Beat(18, 5, 13), Note(36), Beat(12, 3, 13), Note(40), Note(38),
      Note(36), Note(35), Ticks(9), Note(31)),
  },
  { /* Phrase 1 */
    [0] = Voice(
      Beat(24, 7, 15), Drum(1), Ticks(12), Drum(2), Drum(1), Drum(1), Ticks(6), Drum(1), Drum(1),
      Ticks(24), Drum(2), EndPhrase),
    [1] = Voice(
      Beat(24, 6, 15), Note(21), Beat(12, 4, 15), Note(33), Note(21), Note(16), Note(28),
      Note(16), Ticks(6), Note(28), Note(28)),
    [2] = Voice(
      Beat(36, 6, 13), Note(33), Beat(12, 4, 13), Note(31), Beat(24, 6, 13), Note(28), Note(31)),
    [3] = Voice(
      Volume(130), InstrumentSlot(7), Beat(6, 3, 13), Note(57), Note(57), Beat(12, 0, 13),
      Note(55), Note(57), Note(59), Beat(6, 3, 13), Note(57), Note(57), Beat(12, 0, 13),
      Note(55), Note(57), Note(59)),
    [4] = Voice(
      InstrumentSlot(7), Pan(5), Volume(100), Ticks(4), Rest, Beat(6, 3, 13), Note(57), Note(57),
      Beat(12, 0, 13), Note(55), Note(57), Note(59), Beat(6, 3, 13), Note(57), Note(57),
      Beat(12, 0, 13), Note(55), Note(57), Ticks(8), Note(59)),
    [5] = Voice(
      Ticks(3), Rest, Beat(36, 6, 13), Note(33), Beat(12, 4, 13), Note(31), Beat(24, 6, 13),
      Note(28), Ticks(21), Note(31)),
  },
  { /* Phrase 2 */
    [0] = Voice(
      Beat(24, 7, 15), Drum(1), Ticks(12), Drum(2), Drum(1), Drum(1), Ticks(6), Drum(1), Drum(1),
      Ticks(24), Drum(2), EndPhrase),
    [1] = Voice(
      Beat(24, 6, 15), Note(21), Beat(12, 2, 15), Note(33), Beat(12, 4, 15), Note(21), Note(21),
      Beat(12, 3, 15), Note(33), Beat(12, 4, 15), Note(21), Beat(12, 3, 15), Note(33)),
    [2] = Voice(
      Beat(36, 6, 13), Note(33), Beat(12, 3, 13), Note(33), Beat(48, 6, 13), Note(33)),
    [3] = Voice(
      Volume(130), InstrumentSlot(7), Beat(6, 3, 13), Note(57), Note(57), Beat(12, 0, 13),
      Note(55), Note(57), Note(59), Beat(6, 3, 13), Note(57), Note(57), Beat(12, 0, 13),
      Note(55), Note(57), Note(59)),
    [4] = Voice(
      InstrumentSlot(7), Pan(5), Volume(100), Ticks(4), Rest, Beat(6, 3, 13), Note(57), Note(57),
      Beat(12, 0, 13), Note(55), Note(57), Note(59), Beat(6, 3, 13), Note(57), Note(57),
      Beat(12, 0, 13), Note(55), Note(57), Ticks(8), Note(59)),
    [5] = Voice(
      Ticks(3), Rest, Beat(36, 6, 13), Note(33), Beat(12, 3, 13), Note(33), Beat(45, 6, 13),
      Note(33)),
  },
  { /* Phrase 3 */
    [0] = Voice(
      Beat(24, 7, 15), Drum(1), Ticks(12), Drum(2), Drum(1), Drum(2), Drum(1), Drum(2), Drum(1),
      EndPhrase),
    [1] = Voice(
      Beat(24, 6, 15), Note(21), Beat(12, 2, 15), Note(33), Beat(12, 4, 15), Note(21), Note(33),
      Beat(12, 3, 15), Note(21), Beat(12, 4, 15), Note(33), Beat(12, 3, 15), Note(21)),
    [2] = Voice(
      Beat(36, 6, 13), Note(33), Beat(12, 3, 13), Note(31), Beat(24, 6, 13), Note(33),
      InstrumentSlot(7), Volume(160), Vibrato(4, 20, 30), VibratoFade(12), Beat(12, 5, 13),
      Note(45), Note(47)),
    [3] = Voice(
      Volume(130), InstrumentSlot(7), Beat(6, 3, 13), Note(57), Note(57), Beat(12, 0, 13),
      Note(55), Note(57), Note(59), Beat(6, 3, 13), Note(57), Note(57), Beat(12, 0, 13),
      Note(55), Note(57), Note(59)),
    [4] = Voice(
      InstrumentSlot(7), Pan(5), Volume(100), Ticks(4), Rest, Beat(6, 3, 13), Note(57), Note(57),
      Beat(12, 0, 13), Note(55), Note(57), Note(59), Beat(6, 3, 13), Note(57), Note(57),
      Beat(12, 0, 13), Note(55), Note(57), Ticks(8), Note(59)),
    [5] = Voice(
      Ticks(5), Rest, Beat(36, 6, 13), Note(33), Beat(12, 3, 13), Note(31), Beat(24, 6, 13),
      Note(33), Ticks(2), Rest, InstrumentSlot(7), Volume(120), Vibrato(4, 20, 30),
      VibratoFade(12), Beat(12, 5, 13), Note(45), Ticks(5), Note(47)),
  },
  { /* Phrase 4 */
    [0] = Voice(
      Beat(18, 7, 15), Drum(1), Ticks(6), Drum(1), Ticks(12), Drum(2), Drum(1), Ticks(24),
      Drum(1), Drum(2), Ticks(18), Drum(1), Ticks(6), Drum(1), Ticks(12), Drum(2), Drum(1),
      Ticks(24), Drum(1), Drum(2), EndPhrase),
    [1] = Voice(
      Beat(18, 5, 15), Note(21), Note(28), Ticks(12), Note(21), Note(19), Beat(12, 2, 15),
      Note(26), Beat(12, 5, 15), Note(19), Beat(12, 2, 15), Note(26), Beat(18, 5, 15), Note(19),
      Note(26), Ticks(12), Note(19), Note(21), Beat(12, 2, 15), Note(28), Beat(12, 5, 15),
      Note(21), Beat(12, 2, 15), Note(28)),
    [2] = Voice(
      Beat(18, 5, 13), Note(47), Slide(0, 4, 48), Note(47), Ticks(12), Note(48), Ticks(36),
      Note(50), Beat(12, 7, 13), Note(48), Beat(18, 5, 13), Note(48), Slide(0, 4, 50), Note(48),
      Ticks(12), Note(50), Beat(48, 7, 13), Note(52)),
    [3] = Voice(
      InstrumentSlot(3), Volume(150), Pan(17), Beat(36, 6, 13), Note(40), Ticks(12), Note(40),
      Ticks(48), Note(38), Ticks(36), Note(38), Ticks(12), Note(38), Ticks(48), Note(40)),
    [4] = Voice(
      InstrumentSlot(3), Volume(150), Pan(12), Beat(36, 6, 13), Note(36), Ticks(12), Note(36),
      Ticks(48), Note(35), Ticks(36), Note(35), Ticks(12), Note(35), Ticks(48), Note(36)),
    [5] = Voice(
      Ticks(7), Rest, Beat(18, 5, 13), Note(47), Slide(0, 4, 48), Note(47), Ticks(12), Note(48),
      Ticks(36), Note(50), Beat(12, 7, 13), Note(48), Beat(18, 5, 13), Note(48), Slide(0, 4, 50),
      Note(48), Ticks(12), Note(50), Beat(41, 7, 13), Note(52)),
  },
  { /* Phrase 5 */
    [0] = Voice(
      Beat(18, 7, 15), Drum(1), Ticks(6), Drum(1), Ticks(12), Drum(2), Drum(1), Ticks(24),
      Drum(1), Drum(2), Ticks(18), Drum(1), Ticks(6), Drum(1), Ticks(12), Drum(2), Drum(1),
      Drum(1), Drum(2), Drum(1), Drum(2), EndPhrase),
    [1] = Voice(
      Beat(18, 5, 15), Note(21), Note(28), Ticks(12), Note(21), Note(19), Beat(12, 2, 15),
      Note(26), Beat(12, 5, 15), Note(19), Beat(12, 2, 15), Note(26), Beat(18, 5, 15), Note(19),
      Note(26), Ticks(12), Note(19), Note(24), Beat(12, 2, 15), Note(31), Beat(12, 5, 15),
      Note(24), Beat(12, 2, 15), Note(31)),
    [2] = Voice(
      Beat(18, 6, 13), Note(47), Slide(0, 4, 48), Note(47), Ticks(12), Note(48), Ticks(24),
      Note(50), Note(48), Ticks(18), Note(48), Slide(0, 4, 50), Note(48), Ticks(12), Note(50),
      Ticks(24), Note(52), Ticks(12), Note(45), Note(47)),
    [3] = Voice(
      Beat(36, 6, 13), Note(40), Ticks(12), Note(40), Ticks(48), Note(38), Ticks(36), Note(38),
      Ticks(12), Note(38), Ticks(24), Note(40), Note(40)),
    [4] = Voice(
      Beat(36, 6, 13), Note(36), Ticks(12), Note(36), Ticks(48), Note(35), Ticks(36), Note(35),
      Ticks(12), Note(35), Ticks(24), Note(36), Note(36)),
    [5] = Voice(
      Ticks(7), Rest, Beat(18, 6, 13), Note(47), Slide(0, 4, 48), Note(47), Ticks(12), Note(48),
      Ticks(24), Note(50), Note(48), Ticks(18), Note(48), Slide(0, 4, 50), Note(48), Ticks(12),
      Note(50), Ticks(24), Note(52), Ticks(12), Note(45), Ticks(5), Note(47)),
  },
  { /* Phrase 6 */
    [0] = Voice(
      Beat(18, 7, 15), Drum(1), Ticks(6), Drum(1), Ticks(12), Drum(2), Drum(1), Ticks(24),
      Drum(1), Drum(2), Ticks(18), Drum(1), Ticks(6), Drum(1), Ticks(12), Drum(2), Drum(1),
      Ticks(24), Drum(1), Ticks(12), Drum(2), Drum(2), EndPhrase),
    [1] = Voice(
      Beat(18, 5, 15), Note(21), Note(28), Ticks(12), Note(21), Note(19), Beat(12, 2, 15),
      Note(26), Beat(12, 5, 15), Note(19), Beat(12, 2, 15), Note(26), Beat(18, 5, 15), Note(19),
      Note(26), Ticks(12), Note(19), Note(21), Beat(12, 2, 15), Note(28), Beat(12, 5, 15),
      Note(21), Beat(12, 2, 15), Note(28)),
    [2] = Voice(
      Beat(18, 5, 13), Note(47), Slide(0, 4, 48), Note(47), Ticks(12), Note(48), Ticks(48),
      Note(50), Ticks(18), Note(48), Slide(0, 4, 50), Note(48), Ticks(12), Note(50),
      Beat(24, 7, 13), Note(52), Ticks(12), Note(48), Note(50)),
    [3] = Voice(
      Beat(36, 6, 13), Note(40), Ticks(12), Note(40), Ticks(48), Note(38), Ticks(36), Note(38),
      Ticks(12), Note(38), Ticks(36), Note(40), Ticks(12), Note(40)),
    [4] = Voice(
      Beat(36, 6, 13), Note(36), Ticks(12), Note(36), Ticks(48), Note(35), Ticks(36), Note(35),
      Ticks(12), Note(35), Ticks(36), Note(36), Ticks(12), Note(36)),
    [5] = Voice(
      Ticks(7), Rest, Beat(18, 5, 13), Note(47), Slide(0, 4, 48), Note(47), Ticks(12), Note(48),
      Ticks(48), Note(50), Ticks(18), Note(48), Slide(0, 4, 50), Note(48), Ticks(12), Note(50),
      Beat(24, 7, 13), Note(52), Ticks(12), Note(48), Ticks(5), Note(50)),
  },
  { /* Phrase 7 */
    [0] = Voice(
      Beat(12, 7, 15), Drum(1), Drum(1), Ticks(24), Drum(2), Ticks(12), Drum(1), Drum(1),
      Ticks(24), Drum(2), Ticks(12), Drum(2), Ticks(6), Drum(1), Drum(1), Ticks(12), Drum(2),
      Drum(1), Drum(2), Drum(1), Drum(2), Drum(1), EndPhrase),
    [1] = Voice(
      Beat(18, 5, 15), Note(16), Note(23), Ticks(12), Note(16), Note(23), Note(16), Note(16),
      Note(16), Note(23), Note(16), Note(23), Note(16), Note(16), Note(28), Note(16), Note(23)),
    [2] = Voice(
      Beat(96, 6, 13), Note(52), Ticks(24), Note(50), Slide(0, 4, 52), Note(50), Note(48),
      Note(47)),
    [3] = Voice(
      Beat(36, 6, 13), Note(40), Ticks(12), Note(40), Ticks(36), Note(40), Ticks(12), Note(40),
      Ticks(6), Note(40), Note(40), Ticks(12), Note(40), Ticks(6), Note(40), Note(40), Ticks(12),
      Note(40), Ticks(6), Note(40), Note(40), Ticks(12), Note(40), Ticks(6), Note(40), Note(40),
      Ticks(12), Note(40)),
    [4] = Voice(
      Beat(36, 6, 13), Note(35), Ticks(12), Note(35), Ticks(36), Note(35), Ticks(12), Note(35),
      Ticks(6), Note(35), Note(35), Ticks(12), Note(35), Ticks(6), Note(35), Note(35), Ticks(12),
      Note(35), Ticks(6), Note(35), Note(35), Ticks(12), Note(35), Ticks(6), Note(35), Note(35),
      Ticks(12), Note(35)),
    [5] = Voice(
      Ticks(7), Rest, Beat(96, 6, 13), Note(52), Ticks(24), Note(50), Slide(0, 4, 52), Note(50),
      Note(48), Ticks(17), Note(47), EndPhrase),
  },
};

/* Song B08 */
static const SongStep orderB08[] = {
  Play(0), Play(1), Play(0), Play(2), Play(3), Play(4), Play(3), Play(5),
  Play(3), Play(6), Play(7), Play(7), Play(8), Repeat(2, 0), Play(9), Play(10),
  Play(11), Play(9), Play(10), Play(12), Play(13), Repeat(255, 20),
};
static const Phrase phrasesB08[] = {
  { /* Phrase 0 */
    [0] = Voice(
      DrumBase(11), Echo(255, 60, 65), EchoDelay(2, 30, 1), Tempo(28), MasterVolume(210),
      Volume(255), Pan(10), Beat(24, 7, 15), Drum(1), Drum(2), Ticks(18), Drum(1), Ticks(30),
      Drum(2), Ticks(12), Drum(1), Drum(1), Drum(2), Drum(1), Ticks(18), Drum(1), Ticks(30),
      Drum(2), Ticks(24), Drum(1), Drum(2), Ticks(18), Drum(1), Drum(2), Ticks(12), Drum(1),
      EndPhrase),
    [1] = Voice(
      InstrumentSlot(7), Volume(140), Pan(14), Beat(24, 6, 13), Note(52), Note(50),
      Slide(0, 2, 52), Ticks(18), Note(53), Ticks(6), Note(53), Ticks(12), Rest, Note(48),
      Beat(12, 2, 13), Note(50), Note(50), Beat(24, 6, 13), Note(50), Ticks(18), Note(52),
      Ticks(6), Note(52), Ticks(24), Rest, Note(52), Note(50), Slide(0, 2, 52), Ticks(18),
      Note(53), Note(53), Ticks(12), Note(52)),
    [2] = Voice(
      InstrumentSlot(2), Volume(255), Pan(10), Beat(24, 5, 15), Note(24), Note(24), Ticks(18),
      Note(24), Beat(6, 3, 15), Note(24), Ticks(24), Rest, Ticks(12), Note(24), Note(24),
      Note(24), Beat(12, 5, 15), Note(24), Ticks(18), Note(24), Beat(6, 3, 15), Note(24),
      Ticks(24), Rest, Beat(24, 5, 15), Note(24), Note(24), Ticks(18), Note(24), Note(24),
      Beat(12, 3, 15), Note(24)),
    [3] = Voice(
      InstrumentSlot(0), Volume(160), Pan(5), Beat(24, 5, 13), Note(43), Note(43), Ticks(18),
      Note(43), Ticks(6), Note(43), Ticks(24), Rest, Beat(12, 3, 13), Note(43), Note(43),
      Note(43), Beat(12, 5, 13), Note(43), Ticks(18), Note(43), Ticks(6), Note(43), Ticks(24),
      Rest, Beat(24, 3, 13), Note(43), Beat(24, 5, 13), Note(43), Ticks(18), Note(43), Note(43),
      Ticks(12), Note(43)),
    [4] = Voice(
      InstrumentSlot(0), Volume(160), Pan(15), Beat(24, 5, 13), Note(40), Note(40), Ticks(18),
      Note(41), Ticks(6), Note(41), Ticks(24), Rest, Beat(12, 3, 13), Note(38), Note(38),
      Note(38), Beat(12, 5, 13), Note(38), Ticks(18), Note(40), Ticks(6), Note(40), Ticks(24),
      Rest, Beat(24, 3, 13), Note(40), Beat(24, 5, 13), Note(40), Ticks(18), Note(41), Note(41),
      Ticks(12), Note(41)),
    [5] = Voice(
      InstrumentSlot(7), Volume(120), Pan(6), Tune(22), Ticks(5), Rest, Beat(24, 6, 13),
      Note(52), Note(50), Slide(0, 2, 52), Ticks(18), Note(53), Ticks(6), Note(53), Ticks(12),
      Rest, Note(48), Beat(12, 2, 13), Note(50), Note(50), Beat(24, 6, 13), Note(50), Ticks(18),
      Note(52), Ticks(6), Note(52), Ticks(24), Rest, Note(52), Note(50), Slide(0, 2, 52),
      Ticks(18), Note(53), Note(53), Ticks(7), Note(52)),
    [6] = Voice(
      InstrumentSlot(3), Pan(13), Volume(130), Beat(6, 0, 13), Note(52), Note(52), Note(52),
      Note(52), Note(52), Rest, Note(52), Note(52), Note(53), Note(53), Note(53), Note(53),
      Note(53), Note(53), Rest, Note(53), Note(50), Note(50), Note(50), Note(50), Note(50), Rest,
      Note(50), Note(50), Note(52), Note(52), Note(52), Note(52), Note(52), Note(52), Rest,
      Note(52), Note(52), Note(52), Note(52), Note(52), Note(52), Rest, Note(52), Note(52),
      Note(53), Note(53), Note(53), Note(53), Note(53), Note(53), Rest, Note(53)),
    [7] = Voice(
      Volume(170), Pan(2), Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13), Drum(0),
      Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13), Drum(0), Beat(6, 0, 13), Drum(0),
      Drum(0), Beat(12, 7, 13), Drum(0), Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13),
      Drum(0), Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13), Drum(0), Beat(6, 0, 13),
      Drum(0), Drum(0), Beat(12, 7, 13), Drum(0), Beat(6, 0, 13), Drum(0), Drum(0),
      Beat(12, 7, 13), Drum(0), Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13), Drum(0),
      Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13), Drum(0), Beat(6, 0, 13), Drum(0),
      Drum(0), Beat(12, 7, 13), Drum(0), Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13),
      Drum(0), Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13), Drum(0)),
  },
  { /* Phrase 1 */
    [0] = Voice(
      Beat(12, 7, 15), Drum(1), Drum(1), Drum(2), Drum(1), Ticks(18), Drum(1), Drum(2),
      Ticks(12), Drum(1), EndPhrase),
    [1] = Voice(
      Beat(18, 6, 13), Note(52), Slide(0, 4, 53), Note(53), Ticks(12), Note(52), Ticks(18),
      Note(53), Slide(0, 4, 55), Note(55), Ticks(12), Note(53)),
    [2] = Voice(
      Beat(6, 6, 15), Note(17), Ticks(12), Note(21), Ticks(18), Note(24), Ticks(12), Note(21),
      Ticks(6), Note(19), Ticks(12), Note(23), Ticks(18), Note(26), Ticks(12), Note(23)),
    [3] = Voice(
      Beat(6, 5, 13), Note(45), Beat(12, 2, 13), Note(45), Beat(18, 6, 13), Note(45), Ticks(12),
      Note(45), Beat(6, 5, 13), Note(47), Beat(12, 2, 13), Note(47), Beat(18, 6, 13), Note(47),
      Ticks(12), Note(47)),
    [4] = Voice(
      Beat(6, 5, 13), Note(41), Beat(12, 2, 13), Note(41), Beat(18, 6, 13), Note(41), Ticks(12),
      Note(41), Beat(6, 5, 13), Note(43), Beat(12, 2, 13), Note(43), Beat(18, 6, 13), Note(43),
      Ticks(12), Note(43)),
    [5] = Voice(
      Ticks(5), Rest, Beat(18, 6, 13), Note(52), Slide(0, 4, 53), Note(53), Ticks(12), Note(52),
      Ticks(18), Note(53), Slide(0, 4, 55), Note(55), Ticks(7), Note(53)),
    [6] = Voice(
      Beat(6, 0, 13), Note(53), Note(53), Note(53), Note(53), Note(53), Rest, Note(53), Note(53),
      Note(55), Note(55), Note(55), Note(55), Note(55), Note(55), Rest, Note(55)),
    [7] = Voice(
      Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13), Drum(0), Beat(6, 0, 13), Drum(0),
      Drum(0), Beat(12, 7, 13), Drum(0), Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13),
      Drum(0), Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13), Drum(0)),
  },
  { /* Phrase 2 */
    [0] = Voice(
      Beat(12, 7, 15), Drum(1), Drum(1), Drum(2), Drum(1), Drum(1), InstrumentSlot(5), Pan(4),
      Beat(6, 7, 13), Note(40), Note(40), Pan(11), Note(36), Note(36), Pan(16), Note(31),
      Note(31), EndPhrase),
    [1] = Voice(
      Beat(18, 6, 13), Note(52), Slide(0, 4, 53), Note(52), Ticks(12), Note(50), Ticks(48),
      Note(48)),
    [2] = Voice(
      Beat(6, 6, 15), Note(19), Ticks(12), Note(23), Ticks(18), Note(26), Ticks(12), Note(19),
      Ticks(6), Note(24), Ticks(12), Note(24), Ticks(18), Note(24), Ticks(12), Note(24)),
    [3] = Voice(
      Beat(6, 5, 13), Note(43), Beat(12, 2, 13), Note(43), Beat(18, 6, 13), Note(43), Ticks(12),
      Note(43), Beat(6, 5, 13), Note(43), Beat(12, 2, 13), Note(43), Beat(18, 6, 13), Note(43),
      Ticks(12), Note(43)),
    [4] = Voice(
      Beat(6, 5, 13), Note(38), Beat(12, 2, 13), Note(38), Beat(18, 6, 13), Note(38), Ticks(12),
      Note(38), Beat(6, 5, 13), Note(40), Beat(12, 2, 13), Note(40), Beat(18, 6, 13), Note(40),
      Ticks(12), Note(40)),
    [5] = Voice(
      Ticks(5), Rest, Beat(18, 6, 13), Note(52), Slide(0, 4, 53), Note(52), Ticks(12), Note(50),
      Ticks(43), Note(48)),
    [6] = Voice(
      Beat(6, 0, 13), Note(55), Note(55), Note(55), Note(55), Note(55), Rest, Note(55), Note(55),
      Note(48), Note(48), Note(48), Note(48), Note(48), Note(48), Rest, Note(48)),
    [7] = Voice(
      Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13), Drum(0), Beat(6, 0, 13), Drum(0),
      Drum(0), Beat(12, 7, 13), Drum(0), Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13),
      Drum(0), Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13), Drum(0)),
  },
  { /* Phrase 3 */
    [0] = Voice(
      Pan(10), Beat(24, 7, 15), Drum(1), Ticks(12), Drum(2), Drum(1), Ticks(18), Drum(1),
      Drum(2), Ticks(12), Drum(1), EndPhrase),
    [1] = Voice(
      Ticks(12), Rest, Beat(12, 6, 13), Note(53), Note(57), Note(53), Ticks(18), Note(55),
      Note(59), Ticks(12), Note(55)),
    [2] = Voice(
      Beat(12, 6, 15), Note(17), Note(17), Note(24), Note(17), Ticks(18), Note(19), Note(26),
      Ticks(12), Note(19)),
    [3] = Voice(
      Beat(48, 7, 13), Note(45), Note(47)),
    [4] = Voice(
      Beat(48, 7, 13), Note(41), Note(43)),
    [5] = Voice(
      Ticks(17), Rest, Beat(12, 6, 13), Note(53), Note(57), Note(53), Ticks(18), Note(55),
      Note(59), Ticks(7), Note(55)),
    [6] = Voice(
      Beat(6, 2, 13), Note(53), Note(53), Note(53), Note(53), Note(53), Note(53), Rest, Note(53),
      Note(55), Note(55), Note(55), Note(55), Note(55), Rest, Note(55), Note(55)),
    [7] = Voice(
      Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13), Drum(0), Beat(6, 0, 13), Drum(0),
      Drum(0), Beat(12, 7, 13), Drum(0), Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13),
      Drum(0), Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13), Drum(0)),
  },
  { /* Phrase 4 */
    [0] = Voice(
      Beat(24, 7, 15), Drum(1), Ticks(12), Drum(2), Drum(1), Ticks(24), Drum(1), Ticks(12),
      Drum(2), Drum(1), EndPhrase),
    [1] = Voice(
      Beat(36, 6, 13), Note(60), Ticks(12), Note(60), Beat(12, 4, 13), Note(60), Note(60),
      Note(59), Beat(12, 6, 13), Note(57)),
    [2] = Voice(
      Beat(36, 6, 15), Note(24), Ticks(6), Note(24), Note(24), Ticks(24), Note(24), Ticks(12),
      Note(24), Note(24)),
    [3] = Voice(
      Beat(96, 7, 13), Note(48)),
    [4] = Voice(
      Beat(96, 7, 13), Note(43)),
    [5] = Voice(
      Ticks(5), Rest, Beat(36, 6, 13), Note(60), Ticks(12), Note(60), Beat(12, 4, 13), Note(60),
      Note(60), Note(59), Beat(7, 6, 13), Note(57)),
    [6] = Voice(
      Beat(6, 2, 13), Note(60), Note(60), Note(60), Note(60), Note(60), Note(60), Note(60),
      Note(60), Note(60), Rest, Note(60), Note(60), Note(60), Rest, Note(60), Note(60)),
    [7] = Voice(
      Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13), Drum(0), Beat(6, 0, 13), Drum(0),
      Drum(0), Beat(12, 7, 13), Drum(0), Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13),
      Drum(0), Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13), Drum(0)),
  },
  { /* Phrase 5 */
    [0] = Voice(
      Beat(24, 7, 15), Drum(1), Ticks(12), Drum(2), Drum(1), Ticks(24), Drum(1), Ticks(12),
      Drum(2), Drum(1), EndPhrase),
    [1] = Voice(
      Beat(36, 6, 13), Note(60), Ticks(12), Note(60), Ticks(48), Note(60)),
    [2] = Voice(
      Beat(36, 6, 15), Note(24), Ticks(6), Note(24), Note(24), Ticks(12), Note(24), Ticks(6),
      Note(24), Note(24), Note(24), Ticks(12), Note(24), Ticks(6), Note(24)),
    [3] = Voice(
      Beat(96, 7, 13), Note(48)),
    [4] = Voice(
      Beat(96, 7, 13), Note(43)),
    [5] = Voice(
      Ticks(5), Rest, Beat(36, 6, 13), Note(60), Ticks(12), Note(60), Ticks(43), Note(60)),
    [6] = Voice(
      Beat(6, 2, 13), Note(60), Note(60), Note(60), Note(60), Note(60), Note(60), Rest, Note(60),
      Note(60), Note(60), Note(60), Note(60), Note(60), Note(60), Rest, Note(60)),
    [7] = Voice(
      Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13), Drum(0), Beat(6, 0, 13), Drum(0),
      Drum(0), Beat(12, 7, 13), Drum(0), Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13),
      Drum(0), Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13), Drum(0)),
  },
  { /* Phrase 6 */
    [0] = Voice(
      Beat(12, 7, 15), Drum(1), Drum(1), Drum(2), Drum(1), Ticks(18), Drum(1), Drum(2),
      Ticks(12), Drum(1), EndPhrase),
    [1] = Voice(
      Beat(36, 6, 13), Note(60), Ticks(12), Note(60), Beat(12, 4, 13), Note(60), Note(60),
      Note(59), Beat(12, 6, 13), Note(57)),
    [2] = Voice(
      Beat(36, 6, 15), Note(21), Ticks(6), Note(21), Ticks(18), Note(21), Ticks(12), Note(28),
      Ticks(6), Note(21), Ticks(12), Note(21), Ticks(6), Note(21)),
    [3] = Voice(
      Beat(96, 7, 13), Note(48)),
    [4] = Voice(
      Beat(96, 7, 13), Note(45)),
    [5] = Voice(
      Ticks(5), Rest, Beat(36, 6, 13), Note(60), Ticks(12), Note(60), Beat(12, 4, 13), Note(60),
      Note(60), Note(59), Beat(7, 6, 13), Note(57)),
    [6] = Voice(
      Beat(6, 2, 13), Note(57), Note(57), Note(57), Note(57), Note(57), Rest, Note(57), Note(57),
      Note(57), Note(57), Note(57), Note(57), Rest, Note(57), Note(57), Note(57)),
    [7] = Voice(
      Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13), Drum(0), Beat(6, 0, 13), Drum(0),
      Drum(0), Beat(12, 7, 13), Drum(0), Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13),
      Drum(0), Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13), Drum(0)),
  },
  { /* Phrase 7 */
    [0] = Voice(
      Beat(12, 7, 15), Drum(1), Drum(1), Drum(2), Drum(1), Ticks(18), Drum(1), Drum(2),
      Ticks(12), Drum(1), EndPhrase),
    [1] = Voice(
      Ticks(12), Rest, Beat(12, 6, 13), Note(53), Note(57), Note(53), Ticks(18), Note(53),
      Note(57), Ticks(12), Note(53)),
    [2] = Voice(
      Beat(18, 6, 15), Note(17), Ticks(6), Note(17), Ticks(12), Note(17), Note(24), Ticks(18),
      Note(17), Note(17), Ticks(12), Note(17)),
    [3] = Voice(
      Beat(96, 7, 13), Note(48)),
    [4] = Voice(
      Beat(96, 7, 13), Note(45)),
    [5] = Voice(
      Ticks(17), Rest, Beat(12, 6, 13), Note(53), Note(57), Note(53), Ticks(18), Note(53),
      Note(57), Ticks(7), Note(53)),
    [6] = Voice(
      Beat(6, 2, 13), Note(53), Note(53), Note(53), Note(53), Note(53), Rest, Note(53), Note(53),
      Note(53), Rest, Note(53), Note(53), Note(53), Note(53), Note(53), Note(53)),
    [7] = Voice(
      Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13), Drum(0), Beat(6, 0, 13), Drum(0),
      Drum(0), Beat(12, 7, 13), Drum(0), Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13),
      Drum(0), Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13), Drum(0)),
  },
  { /* Phrase 8 */
    [0] = Voice(
      Beat(12, 7, 15), Drum(1), Drum(1), Drum(2), Drum(1), Ticks(18), Drum(1), Drum(2),
      Ticks(12), Drum(1), Drum(2), Drum(1), Drum(2), Drum(1), Drum(2), Ticks(6), Drum(1),
      Drum(1), Ticks(12), Drum(2), Drum(1), EndPhrase),
    [1] = Voice(
      Ticks(12), Rest, Beat(12, 6, 13), Note(55), Note(59), Note(55), Ticks(18), Note(55),
      Note(59), Ticks(12), Note(55), Ticks(24), Note(65), Note(62), Note(59), Note(55)),
    [2] = Voice(
      Beat(12, 6, 15), Note(19), Note(19), Note(19), Note(19), Ticks(18), Note(19), Note(26),
      Ticks(12), Note(19), Note(26), Note(19), Note(26), Note(19), Note(26), Ticks(6), Note(19),
      Note(19), Ticks(12), Note(26), Note(19)),
    [3] = Voice(
      Beat(96, 7, 13), Note(47), Ticks(24), Note(47), Note(47), Note(47), Note(47)),
    [4] = Voice(
      Beat(96, 7, 13), Note(43), Ticks(24), Note(41), Note(41), Note(41), Note(41)),
    [5] = Voice(
      Ticks(17), Rest, Beat(12, 6, 13), Note(55), Note(59), Note(55), Ticks(18), Note(55),
      Note(59), Ticks(12), Note(55), Ticks(24), Note(65), Note(62), Note(59), Ticks(19),
      Note(55)),
    [6] = Voice(
      Beat(6, 2, 13), Note(55), Note(55), Note(55), Note(55), Rest, Note(55), Note(55), Note(55),
      Note(55), Note(55), Rest, Note(55), Note(55), Note(55), Rest, Note(55), Note(55), Note(55),
      Note(55), Note(55), Rest, Note(55), Note(55), Note(55), Note(55), Note(55), Rest, Note(55),
      Note(55), Note(55), Rest, Note(55)),
    [7] = Voice(
      Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13), Drum(0), Beat(6, 0, 13), Drum(0),
      Drum(0), Beat(12, 7, 13), Drum(0), Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13),
      Drum(0), Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13), Drum(0), Beat(6, 0, 13),
      Drum(0), Drum(0), Beat(12, 7, 13), Drum(0), Beat(6, 0, 13), Drum(0), Drum(0),
      Beat(12, 7, 13), Drum(0), Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13), Drum(0),
      Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13), Drum(0)),
  },
  { /* Phrase 9 */
    [0] = Voice(
      Beat(24, 7, 15), Drum(1), Ticks(12), Drum(2), Drum(1), Ticks(24), Drum(1), Ticks(12),
      Drum(2), Drum(1), Ticks(24), Drum(1), Ticks(12), Drum(2), Drum(1), Ticks(24), Drum(1),
      Ticks(12), Drum(2), Drum(1), Ticks(24), Drum(1), Ticks(12), Drum(2), Drum(1), Ticks(24),
      Drum(1), Ticks(12), Drum(2), Drum(1), Drum(1), Drum(1), Drum(2), Drum(1), Drum(1), Drum(1),
      Drum(2), Drum(1), EndPhrase),
    [1] = Voice(
      Beat(48, 6, 13), Note(52), Ticks(18), Note(52), Slide(0, 4, 53), Note(52), Ticks(12),
      Note(50), Ticks(48), Note(52), Ticks(18), Note(52), Slide(0, 4, 53), Note(52), Ticks(12),
      Note(50), Ticks(60), Note(52), Ticks(12), Note(52), Slide(0, 4, 53), Note(52), Note(50),
      Ticks(24), Note(49), Note(49), Note(50), Note(52)),
    [2] = Voice(
      Beat(36, 6, 15), Note(24), Ticks(6), Note(24), Note(24), Ticks(18), Note(31), Note(24),
      Ticks(12), Note(24), Ticks(36), Note(23), Ticks(6), Note(23), Note(23), Ticks(18),
      Note(31), Note(23), Ticks(12), Note(23), Ticks(36), Note(22), Ticks(6), Note(22), Note(22),
      Ticks(18), Note(31), Note(22), Ticks(12), Note(22), Ticks(36), Note(21), Ticks(6),
      Note(21), Note(21), Ticks(12), Note(31), Ticks(6), Note(21), Note(21), Note(21), Ticks(12),
      Note(21), Ticks(6), Note(21)),
    [3] = Voice(
      Beat(96, 7, 13), Note(40), Note(40), Note(40), Note(40)),
    [4] = Voice(
      Beat(96, 7, 15), Note(36), Note(35), Note(34), Note(33)),
    [5] = Voice(
      Ticks(5), Rest, Beat(48, 6, 13), Note(52), Ticks(18), Note(52), Slide(0, 4, 53), Note(52),
      Ticks(12), Note(50), Ticks(48), Note(52), Ticks(18), Note(52), Slide(0, 4, 53), Note(52),
      Ticks(12), Note(50), Ticks(60), Note(52), Ticks(12), Note(52), Slide(0, 4, 53), Note(52),
      Note(50), Ticks(24), Note(49), Note(49), Note(50), Ticks(19), Note(52)),
    [6] = Voice(
      Beat(6, 2, 13), Note(55), Note(55), Note(55), Note(55), Note(55), Note(55), Rest, Note(55),
      Note(55), Note(55), Rest, Note(55), Note(55), Note(55), Note(55), Note(55), Note(55),
      Note(55), Note(55), Note(55), Note(55), Note(55), Rest, Note(55), Note(55), Note(55), Rest,
      Note(55), Note(55), Note(55), Note(55), Note(55), Note(55), Note(55), Note(55), Note(55),
      Note(55), Note(55), Rest, Note(55), Note(55), Note(55), Rest, Note(55), Note(55), Note(55),
      Note(55), Note(55), Note(55), Note(55), Note(55), Note(55), Note(55), Note(55), Rest,
      Note(55), Note(55), Note(55), Rest, Note(55), Note(55), Note(55), Note(55), Note(55)),
    [7] = Voice(
      Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13), Drum(0), Beat(6, 0, 13), Drum(0),
      Drum(0), Beat(12, 7, 13), Drum(0), Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13),
      Drum(0), Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13), Drum(0), Beat(6, 0, 13),
      Drum(0), Drum(0), Beat(12, 7, 13), Drum(0), Beat(6, 0, 13), Drum(0), Drum(0),
      Beat(12, 7, 13), Drum(0), Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13), Drum(0),
      Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13), Drum(0), Beat(6, 0, 13), Drum(0),
      Drum(0), Beat(12, 7, 13), Drum(0), Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13),
      Drum(0), Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13), Drum(0), Beat(6, 0, 13),
      Drum(0), Drum(0), Beat(12, 7, 13), Drum(0), Beat(6, 0, 13), Drum(0), Drum(0),
      Beat(12, 7, 13), Drum(0), Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13), Drum(0),
      Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13), Drum(0), Beat(6, 0, 13), Drum(0),
      Drum(0), Beat(12, 7, 13), Drum(0)),
  },
  { /* Phrase 10 */
    [0] = Voice(
      Beat(24, 7, 15), Drum(1), Ticks(12), Drum(2), Drum(1), Ticks(24), Drum(1), Ticks(12),
      Drum(2), Drum(1), Ticks(24), Drum(1), Ticks(12), Drum(2), Drum(1), Ticks(24), Drum(1),
      Ticks(12), Drum(2), Drum(1), Ticks(24), Drum(1), Ticks(12), Drum(2), Drum(1), Ticks(24),
      Drum(1), Ticks(12), Drum(2), Drum(1), EndPhrase),
    [1] = Voice(
      Beat(48, 6, 13), Note(53), Ticks(18), Note(53), Slide(0, 4, 55), Note(53), Ticks(12),
      Note(52), Ticks(48), Note(53), Ticks(18), Note(53), Slide(0, 4, 55), Note(53), Ticks(12),
      Note(52), Ticks(60), Note(53), Ticks(12), Note(53), Slide(0, 4, 55), Note(53), Note(52)),
    [2] = Voice(
      Beat(36, 6, 15), Note(26), Ticks(6), Note(26), Note(26), Ticks(18), Note(33), Note(26),
      Ticks(12), Note(26), Ticks(36), Note(25), Ticks(6), Note(25), Note(25), Ticks(18),
      Note(33), Note(25), Ticks(12), Note(25), Ticks(36), Note(24), Ticks(6), Note(24), Note(24),
      Ticks(18), Note(33), Note(24), Ticks(12), Note(24)),
    [3] = Voice(
      Beat(96, 7, 13), Note(41), Note(41), Note(41)),
    [4] = Voice(
      Beat(96, 7, 15), Note(38), Note(37), Note(36)),
    [5] = Voice(
      Ticks(5), Rest, Beat(48, 6, 13), Note(53), Ticks(18), Note(53), Slide(0, 4, 55), Note(53),
      Ticks(12), Note(52), Ticks(48), Note(53), Ticks(18), Note(53), Slide(0, 4, 55), Note(53),
      Ticks(12), Note(52), Ticks(60), Note(53), Ticks(12), Note(53), Slide(0, 4, 55), Note(53),
      Ticks(7), Note(52)),
    [6] = Voice(
      Beat(6, 2, 13), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Rest, Note(57),
      Note(57), Note(57), Rest, Note(57), Note(57), Note(57), Note(57), Note(57), Note(57),
      Note(57), Note(57), Note(57), Note(57), Note(57), Rest, Note(57), Note(57), Note(57), Rest,
      Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57),
      Note(57), Note(57), Rest, Note(57), Note(57), Note(57), Rest, Note(57), Note(57), Note(57),
      Note(57), Note(57)),
    [7] = Voice(
      Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13), Drum(0), Beat(6, 0, 13), Drum(0),
      Drum(0), Beat(12, 7, 13), Drum(0), Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13),
      Drum(0), Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13), Drum(0), Beat(6, 0, 13),
      Drum(0), Drum(0), Beat(12, 7, 13), Drum(0), Beat(6, 0, 13), Drum(0), Drum(0),
      Beat(12, 7, 13), Drum(0), Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13), Drum(0),
      Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13), Drum(0), Beat(6, 0, 13), Drum(0),
      Drum(0), Beat(12, 7, 13), Drum(0), Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13),
      Drum(0), Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13), Drum(0), Beat(6, 0, 13),
      Drum(0), Drum(0), Beat(12, 7, 13), Drum(0)),
  },
  { /* Phrase 11 */
    [0] = Voice(
      Beat(12, 7, 15), Drum(1), Drum(1), Drum(2), Drum(1), Drum(2), Ticks(6), Drum(1), Drum(1),
      Ticks(12), Drum(2), Drum(1), EndPhrase),
    [1] = Voice(
      Beat(24, 6, 13), Note(50), Note(50), Note(52), Note(53)),
    [2] = Voice(
      Beat(24, 6, 15), Note(26), Ticks(12), Note(26), Note(26), Note(19), Ticks(6), Note(19),
      Note(19), Note(19), Ticks(12), Note(19), Ticks(6), Note(19)),
    [3] = Voice(
      Beat(48, 7, 13), Note(41), Note(43)),
    [4] = Voice(
      Beat(96, 7, 15), Note(38)),
    [5] = Voice(
      Ticks(5), Rest, Beat(24, 6, 13), Note(50), Note(50), Note(52), Ticks(19), Note(53)),
    [6] = Voice(
      Beat(6, 2, 13), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Rest, Note(57),
      Note(55), Note(55), Rest, Note(55), Note(55), Note(55), Note(55), Note(55)),
    [7] = Voice(
      Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13), Drum(0), Beat(6, 0, 13), Drum(0),
      Drum(0), Beat(12, 7, 13), Drum(0), Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13),
      Drum(0), Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13), Drum(0)),
  },
  { /* Phrase 12 */
    [0] = Voice(
      Beat(12, 7, 15), Drum(1), Drum(1), Drum(2), Drum(1), Drum(1), InstrumentSlot(5), Pan(4),
      Beat(6, 7, 13), Note(40), Note(40), Pan(11), Note(36), Note(36), Pan(16), Note(31),
      Note(31), Beat(96, 7, 15), Drum(1), InstrumentSlot(5), Pan(4), Beat(1, 7, 11), Note(40),
      Beat(16, 7, 13), Note(40), Pan(11), Beat(1, 7, 11), Note(36), Beat(17, 7, 13), Note(36),
      Pan(16), Beat(1, 7, 11), Note(31), Beat(24, 7, 13), Note(31), Pan(10), Beat(6, 7, 15),
      Drum(1), Drum(1), Ticks(1), Drum(1), Ticks(23), Drum(2), EndPhrase),
    [1] = Voice(
      Beat(24, 6, 13), Note(53), Note(53), Note(55), Note(59), Ticks(96), Note(60), Tie),
    [2] = Voice(
      Beat(24, 6, 15), Note(26), Ticks(6), Note(26), Ticks(12), Note(26), Ticks(6), Note(26),
      Note(19), Ticks(12), Note(19), Ticks(6), Note(19), Note(19), Ticks(12), Note(19), Ticks(6),
      Note(19), Ticks(36), Note(17), Ticks(6), Note(17), Note(17), Ticks(36), Note(17), Ticks(6),
      Note(17), Note(17), Ticks(18), Note(17), Note(17), Ticks(12), Note(17), Note(17), Ticks(6),
      Note(17), Note(17), Note(17), Ticks(12), Note(17), Ticks(6), Note(17)),
    [3] = Voice(
      Beat(48, 7, 13), Note(41), Note(43), Beat(96, 6, 13), Note(41), Tie),
    [4] = Voice(
      Beat(96, 7, 15), Note(38), Beat(96, 6, 15), Note(45), Tie),
    [5] = Voice(
      Ticks(5), Rest, Beat(24, 6, 13), Note(53), Note(53), Note(55), Note(59), Ticks(96),
      Note(60), Ticks(91), Tie),
    [6] = Voice(
      Beat(6, 2, 13), Note(57), Note(57), Note(57), Note(57), Note(57), Note(57), Rest, Note(57),
      Note(55), Note(55), Rest, Note(55), Note(55), Note(55), Note(55), Note(55),
      InstrumentSlot(4), Volume(160), Beat(8, 6, 13), Note(29), Note(33), Note(36), Note(41),
      Note(45), Note(48), Note(53), Note(48), Note(45), Note(41), Note(36), Note(33), Note(29),
      Note(33), Note(36), Note(41), Note(45), Note(48), Note(53), Note(48), Note(45), Note(41),
      Note(36), Note(33)),
    [7] = Voice(
      Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13), Drum(0), Beat(6, 0, 13), Drum(0),
      Drum(0), Beat(12, 7, 13), Drum(0), Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13),
      Drum(0), Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13), Drum(0), Beat(6, 0, 13),
      Drum(0), Drum(0), Beat(12, 7, 13), Drum(0), Beat(6, 0, 13), Drum(0), Drum(0),
      Beat(12, 7, 13), Drum(0), Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13), Drum(0),
      Beat(6, 0, 13), Drum(0), Drum(0), Beat(12, 7, 13), Drum(0), Drum(0), Beat(6, 0, 13),
      Drum(0), Drum(0), Drum(0), Beat(12, 7, 13), Drum(0), Beat(6, 0, 13), Drum(0), Ticks(4),
      Drum(0), Drum(0), Drum(0), Drum(0), Drum(0), Drum(0), Beat(24, 7, 15), Drum(0)),
  },
  { /* Phrase 13 */
    [0] = Voice(
      Beat(48, 7, 15), Drum(1), Ticks(20), Drum(1), Ticks(4), Drum(1), Ticks(8), Drum(2),
      Drum(1), Drum(1), EndPhrase),
    [1] = Voice(
      Tempo(14), InstrumentSlot(4), Volume(130), Pan(19), Beat(4, 3, 13), Note(38), Note(40),
      Note(43), Note(38), Note(40), Note(43), Note(38), Note(40), Note(43), Note(38), Note(40),
      Note(43), Note(38), Note(41), Note(44), Note(38), Note(41), Note(44), Note(38), Note(41),
      Note(44), Note(38), Note(41), Note(44)),
    [2] = Voice(
      Beat(72, 7, 15), Note(12), Ticks(8), Note(14), Note(12), Note(11)),
    [3] = Voice(
      InstrumentSlot(4), Volume(110), Pan(1), Ticks(2), Rest, Beat(4, 3, 13), Note(38), Note(40),
      Note(43), Note(38), Note(40), Note(43), Note(38), Note(40), Note(43), Note(38), Note(40),
      Note(43), Note(38), Note(41), Note(44), Note(38), Note(41), Note(44), Note(38), Note(41),
      Note(44), Note(38), Note(41), Ticks(2), Note(44)),
    [4] = Voice(
      InstrumentSlot(4), Volume(100), Pan(10), Ticks(3), Rest, Beat(4, 3, 13), Note(38),
      Note(40), Note(43), Note(38), Note(40), Note(43), Note(38), Note(40), Note(43), Note(38),
      Note(40), Note(43), Note(38), Note(41), Note(44), Note(38), Note(41), Note(44), Note(38),
      Note(41), Note(44), Note(38), Note(41), Ticks(1), Note(44)),
    [5] = Voice(
      Pan(12), Ticks(4), Rest, Beat(4, 7, 14), Drum(1), Beat(44, 7, 13), Drum(1), Beat(4, 7, 14),
      Drum(1), Beat(16, 7, 13), Drum(1), Beat(4, 7, 14), Drum(1), Drum(2), Beat(4, 7, 13),
      Drum(2), Beat(4, 7, 14), Drum(1), Beat(4, 7, 13), Drum(1), Beat(4, 7, 14), Drum(1)),
    [7] = Voice(
      Ticks(12), Rest, Beat(24, 0, 13), Drum(0), Drum(0), Drum(0), Ticks(12), Drum(0), EndPhrase),
  },
};
