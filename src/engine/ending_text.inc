/* A blank line separates pages. The ending font places Z at $8A. */
static const char *const passages[] = {
  [ENDING_VICTORY] =
    "だいげきせんのすえ ついに うちゅうのていおう\n"
    "フリーザをうちやぶった Ｚせんし‼\n"
    "\n"
    "ナメックせいに のこっていた フリーザのてしたも\n"
    "あわてて うちゅうへと にげだしていった。\n"
    "ナメックせいに ふたたびへいわが もどったのだ‼\n"
    "\n"
    "ゴクウのあに・ラディッツの しゅうげき。\n"
    "\n"
    "ドラゴンボールをてにいれようと ちきゅうに\n"
    "やってきた ベジータ・ナッパたちとの しとう。\n"
    "\n"
    "はるかかなた うちゅう ナメックせいでの\n"
    "フリーザたちとの ドラゴンボールそうだつせん。\n"
    "\n"
    "ながく きびしかった だいぼうけんもおわり\n"
    "ついに ちきゅうへと かえるときがやってきた‼\n"
    "\n"
    "ドラゴンボールのあらたな ぼうけんが またひとつ\n"
    "ここに きざまれたのだ‥‥‥。\n",
  [ENDING_CHALLENGE] =
    "「‼ ‥‥ベ・ベジータ‼」\n"
    "\n"
    "とつじょ Ｚせんしのまえに たちふさがる\n"
    "ベジータ‼‼ いったい なんのマネだ‥‥‼？\n"
    "\n"
    "「クックック‥‥フリーザのヤロウは くたばった‥\n"
    "ヤツをたおしたおかげで このオレさまは\n"
    "きゅうきょくのパワーを てにいれたぜ‥‥‼」\n"
    "\n"
    "「どういうことだ？ ベジータ‼」\n"
    "\n"
    "「フッ‥‥うちゅうをしはいするのは\n"
    "この スーパーサイヤじん ベジータさまだ‼」\n"
    "\n"
    "「ああ‼ ベ・ベジータが‥‼？」\n"
    "\n"
    "「クズヤロウめ‥‥ちきゅうのカリをかえしてやる‼\n"
    "あたらしいうちゅうのしはいしゃは このオレだ‼」\n",
  [ENDING_FAREWELL] =
    "「さようなら ナメックせい‼」 Ｚせんしは\n"
    "ナメックせいをしゅっぱつした‼ ナメックせいが\n"
    "ふたたびはんえいすることを いのりながら‥‥。\n",
  [ENDING_RIVALS] =
    "うちゅうを きょうふにおとしいれた フリーザ。\n"
    "スーパーサイヤじんとなって フリーザさえも\n"
    "こえるパワーをみにつけた ベジータ。\n",
  [ENDING_PEACE] =
    "ぜんうちゅうを きょうふにおとしいれるものは\n"
    "もう いないのだ‼ これで しんのへいわが\n"
    "おとずれるだろう。\n",
};

/* Page, column, row, type size and text. Tildes draw the green rule. */
static const CreditLine staff[] = {
  { 0, 0,2, SMALL, "~~~~~~~~~~~~~~~~~~~~~~~~"},
  { 0, 7,3, SMALL, "PRODUCTION"},
  { 0, 0,4, SMALL, "~~~~~~~~~~~~~~~~~~~~~~~~"},
  { 1, 0,0, SMALL, "~~~~~~~ DIRECTED ~~~~~~~"},
  { 1,11,2, SMALL, "BY"},
  { 1, 5,4, LARGE, "OGINOME HIROSHI"},
  { 1,14,6, SMALL, "AND"},
  { 1,18,6, LARGE, "A.K"},
  { 2, 0,0, SMALL, "~~~~~~~ PRODUCED ~~~~~~~"},
  { 2,11,2, SMALL, "BY"},
  { 2, 5,4, LARGE, "BANDAI CO.,LTD."},
  { 3, 0,0, SMALL, "~~~~~~ PROGRAMMED ~~~~~~"},
  { 3,11,2, SMALL, "BY"},
  { 3, 9,4, LARGE, "TRACEY"},
  { 4, 0,0, SMALL, "~~ EXECUTIVE PRODUCER ~~"},
  { 4, 4,4, LARGE, "NOBUYUKI TANAKA"},
  { 5, 0,0, SMALL, "~~~~ PRODUCE STAFF ~~~~~"},
  { 5, 0,2, LARGE, "N.TANAKA     M.ASANUMA"},
  { 5, 0,5, LARGE, "MEIJIN-HASHIMOTO"},
  { 6, 0,0, SMALL, "~~~~~~ PROGRAMMER ~~~~~~"},
  { 6, 0,2, LARGE, "TRACEY       NIKKOR"},
  { 6, 0,5, LARGE, "KEVIN        ALESSANDRO"},
  { 7, 0,0, SMALL, "~~~~~~~ DESIGNER ~~~~~~~"},
  { 7, 0,2, LARGE, "H.OGINOME    H.TAMAI"},
  { 7, 0,4, LARGE, "A.KUBOTA     OKKEY"},
  { 7, 0,6, LARGE, "G.MAKABE     M.ARAI"},
  { 8, 0,0, SMALL, "~~~~~~~ DESIGNER ~~~~~~~"},
  { 8, 0,2, LARGE, "SHINSAKU     M.TAKAHASHI"},
  { 8, 0,4, LARGE, "AKIKO        MARILIN"},
  { 8, 0,6, LARGE, "DENJIRO"},
  { 9, 0,0, SMALL, "~~~~~ SOUND DESIGN ~~~~~"},
  { 9, 9,3, LARGE, "TAKANO"},
  {10, 0,0, SMALL, "~~~~~~~ ASSISTANT ~~~~~~"},
  {10, 0,2, LARGE, "M.UCCHI      Y.OHKUBO"},
  {10, 0,5, LARGE, "E.MAKINO     H.WATANABE"},
  {11, 0,0, SMALL, "~~~~~~~ ASSISTANT ~~~~~~"},
  {11, 5,2, LARGE, "PRETY*HAYAKAWA"},
  {11, 9,5, LARGE, "MAMETA"},
  {12, 0,0, SMALL, "~~~~~ DESIGN OFFICE ~~~~"},
  {12, 8,4, LARGE, "D/D CORP."},
  {13, 1,0, SMALL, "@ BIRD STUDIO/SHUEISHA"},
  {13, 1,2, SMALL, "FUJI TV.TOEI ANIMATION"},
  {13, 5,4, SMALL, "@ BANDAI 1992"},
  {14, 6,0, LARGE, "DRAGONBALL Z"},
  {14, 9,5, LARGE, "E N D"},
};
