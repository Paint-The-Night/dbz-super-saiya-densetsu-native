# Portable C verification

The engine can draw an actor frame using only typed input data. A pose
describes the tiles and their offsets. An actor supplies its pose, position
and palette. The caller owns the output frame, which can already contain
sprites from earlier drawing passes. Vacant slots do nothing.

## Standalone field player

`src/field_game.c` owns the connection between input, field movement,
building arrivals, conversations and inventory. The field, menus and
battle renderer live in `src/field_render.c`. Allocate `FieldGame` once in place and
call `start_title(&game)` for the title and prologue or
`start_field_game(&game)` for direct entry on Earth. The terrain pages, move lists and pose
lists reference storage inside that instance. All gameplay data for
this route comes from C. Defeat starts a fresh session.
The SDL frontend in `src/field_main.c` supplies one `FieldControls` per
update and presents a 256 by 240 RGB image. Its 60 Hz clock is approximate.

The player opens with Goku and Gohan on the Flying Nimbus. The cloud
paths use the same sine table as the ending and a separate random seed.
The logo rises from the horizon using a depth calculation per scanline.
The native test compares frames 190–5269 against the original game with
no controller input. The sequence covers 1,025 flight frames, 512 title
frames and 3,543 recap frames including transitions. The next 30 frames
check that the clouds follow the correct paths when the flight restarts.

The 32 Japanese lines in `src/engine/recap.c` scroll over animated columns
of light. The scene uses the title font and mirrors seven poses of Goku.
Confirm skips the flight or returns from the recap to the title.

At $00:A9C1 the original checks for an eight-byte marker in each of the
three primary slots. With no marker, Start begins the prologue directly.
With a marker, it waits until the credits finish scrolling and opens
GAME START / CONTINUE. The strip expands for 16 frames. Left and Right
toggle the choice, clearing the arrow for one frame. The portable player
also accepts Back to return to the title and Menu to jump to the slot list.
The choice and the list share one snapshot of the battery.

With DBZ_TEST_ROM configured, the title_equivalence test compares all
256 by 240 pixels against the emulated cartridge on four routes.
Three movement routes run for 798 consecutive frames each. One starts
on foot near Kame House. Two start in flight over the ocean, one at
normal speed and one with boost.
It seeds slot three, skips Nimbus, presses Start at the title and moves
the arrow to Continue. The comparison starts at the tile map upload,
wraps from the first slot to the third, opens the party grid and moves
the cursor to No and back to Yes. It checks the confirmation fade, the
return to the map, the idle animation and travel in all four directions.
The C player also quick-saves and reloads during the first right turn
while the cartridge continues uninterrupted. Movement appears two video
frames after input, one for the position update and one for display.

The fourth route checks 1,079 consecutive frames. The party resumes on
foot, chooses Fly from the command window, hovers, chooses Land, then
opens the menu again and cancels. The offline browser test checks five
of these frames independently using the first save slot.

`src/field_opening.c` animates separate logo layers,
projects Raditz using the flight matrix and draws messages 692–694 with
the shared font and portraits. The camera cycles through 16 movements
while the player reads. It pauses as the message window opens and
starts the departure from the current angle and position. The ROM test
`raditz_camera_equivalence` compares 4,427 frames across four different
reading times, including a departure mid-turn. Confirm advances the current
scene immediately. Back skips to Earth. The original display sometimes
blanks part of scanline 1 during text updates. The player leaves the sky
visible there. Saving is disabled during the opening.

The offline browser player compiles the same C files to WebAssembly.
`src/field_web.c` accepts held, pressed and released buttons and
converts the RGB frame to RGBA. The HTML file embeds the module and
runs it at 60 updates per second while active. The browser and SDL
versions share the field simulation. Run `tests/field_web.mjs` with
Node and the built HTML path to check the opening and gameplay frames, advance
the first conversation and complete a battle. The native field tests
in `tests/test_field.c` run without a test ROM.

The Earth background uses the same loader as `dbz-overworld`. Indoors,
$00:8C64 requests the 217 tiles at $08:BF20. The room palette pointer
comes from $06:F876 plus three times the layout index. Sprite palettes
and tiles change with the building. The player uses the pose pointers
at $02:8000, with a separate shadow during takeoff and flight. The
software compositor draws the terrain, sprites and dialogue in order.
It approximates layer priority and flight shadows. It has no scanline
sprite limits or color effects.

The graphics comparison checks 192 walking, hovering and flight poses
against $01:8000 and $01:816F. It also checks dialogue windows 8 and 9
against $01:B72B. The portable test drives the player from the starting
position into building 0, through six dialogue pages, out and back.
The repeat conversation selects script 21 and leaves card 25 in the
inventory. The test then places the player beside the other two occupants
to check a 40-credit payment and card 23. A separate run takes off,
steers west and stops. Four hashes guard the portable renderer against
changes. They are snapshots of its own output. Full-frame comparisons
to the original console are still pending.


### Music selection

Both players call `mix_field_audio` once per game update. At 60 updates
per second, successive stereo blocks contain 533, 533 and 534 sample
frames for a total of 32,000 per second. A track continues across scene
changes that select the same music. Effects use a separate clock so a
rush can continue under an impact even when the animation timer resets.
Mute advances the score. Pausing discards queued browser audio, and
loading a save or restarting resets playback.

The cartridge chooses outdoor and indoor music at $00:8D4E and battle
music at $00:9037. The C player looks up the map outside a room to
identify its region. It switches to victory music when the rewards
appear, since the damage calculation can finish well before the last hit
is shown.

The table records changes on sound port 0 during a Rev 1 replay of
`tests/follow-up.inputs`. Frame numbers are reference observations.
The C player uses scene state so different inputs can change the timing.

| Cartridge frame | Cue |
| ---: | --- |
| 189 | A1, opening and title |
| 629 | A2, Raditz arrives |
| 1595 | $83, fade |
| 1704 | A3, Earth |
| 3315 | A13, encounter |
| 3496 | B1, battle |
| 5399 | B2, victory |
| 5535 | $84, fade |
| 5711 | A3, Earth again |

In `tests/escape.inputs`, the game requests the fade at frame 4432
and resumes A3 at 4609 without playing B2. The portable player cuts
between tracks and skips cartridge bank transfer delays. Some shorter
encounters skip the introduction or rewards. Scripted scenes and the
ending still have missing cues. Echo and pitch envelopes are absent.

### Scripted battle setup

`prepare_scripted_battle` in `src/engine/progression.c` resolves the
scene before an encounter. The field stores this separately from the
playable formation. For example, event 46 pairs Gohan with Vegeta before
the party fights Zarbon. In event 52, Nail faces Frieza record 53 for
the scene and record 78 in the playable duel.

The player now shows both scenes. In cue 22 Gohan and Vegeta appear
before Vegeta senses Zarbon. Press Z at the arrow to clear battle
message 229. Cue 25 follows Nail and Frieza across the Namek plain.
They fly left at 4½ pixels per update while the foreground pans eight
pixels and the sky pans four. They reappear facing one another.
X skips either scene without advancing the battle random sequence.

The field test hashes all 256 × 240 pixels of each frame through the
fade to black. The Rev 1 reference for cue 22 covers 111 frames with
a four-frame pause at the arrow. The 284-frame cue 25 reference
uses the same setup with the cue changed at $05:C468. This checks
the action in isolation. The C route separately checks that event 52
plays it before group 87. The prompt stays visible until confirmation
in the player. Longer waits and scene audio are outside these checks.

The cartridge builds both sides of actions $1A–1D, $60–67 and
$69–6C from `cartridge/battle_scenes.c`. This includes the pair
movements, dialogue numbers and the signals that keep the actors
in sync. The dispatcher test runs the position commands for Nail
and Frieza and the fade and delay commands for Gohan and Vegeta
with the attacker on either side. Command $10 takes a fade timer
operand. Command $0F on its own waits for the camera to stop.
The test holds the camera active and releases it to check both paths.

The Rev 1 dispatcher at $05:C468 consumes cues 26 and 27 immediately.
Cue 24 unwinds to the caller after display setup. Cue 23 searches the
party for the first available hero and cue 30 uses the first of three
occupied selections, preserving the pending battle result. The C API
rejects missing actors in those searches. Solo exercise takes precedence
over the story cue.

The ROM test runs 17 inputs across nine party positions, including a
below-range cue and the exercise override. It executes the dispatch,
party searches and action reset on the emulated CPU, skipping external
display, audio and sprite loaders. It checks the action, cast, guest
position, starting side, score, grade and result before playback.

Call `advance_scripted_battle` after an action or line finishes.
For scene 19 it switches sides during the Vegeta and Zarbon exchange.
In scene 23 Nappa attacks up to four available heroes in party order.
After the fourth response the script exits directly. The CPU test
compares every action, message index, fighter substitution, score,
grade and exit for scene 19 and all 511 nonempty party masks in
scene 23. It bypasses drawing and message display. The sequence
function supplies these steps to callers without rendering them.

### Field battles

The field player loads the Earth regions and starts the pressure clock
on field entry and after a fight. `tick_field` supplies the formation
when an encounter is due. `src/field_battle.c` hands that formation to
`begin_field_encounter`. Each manual selection uses `battle_confirm`.
The other options use `battle_auto` or `battle_escape`. The player
can undo the current hero's selection before the last command starts
the turn sequence. Each confirmation resolves one target. When the
round ends, `deal_next_round` supplies both hands. The field resumes
through `return_to_field`, with flight paused at the encounter point.

The fighter, planet and impact cameras use the zoom stages in
`src/engine/impact.c`. Each stage applies its step once more on the
frame when the scale first reaches or crosses the threshold. The
cartridge builder packs those same stages into four directories at
$04:8D17. Two directories share the fighter curve.

`flight_matrix` uses 256 angular steps per turn. At the peaks it
preserves the full scale, just as $04:80A9 does. The raw sprite
paths use the eight-bit samples directly. The graphics ROM test checks
all 256 angles at 121 scale combinations and replays each of the four
zoom directories for 160 ticks.

A follow-up attack can show the attacker flying toward the camera.
`battle_flyer` maps 105 fighter records to 45 flight styles or no close-up.
The C player draws this after resolving both hits. It pauses combat rolls
until the animation sequence finishes, X skips it or Z advances the turn.
The field test compares Goku’s entire close-up with frames 5064–5149
of `tests/follow-up.inputs`. A second test checks seven frames per style against captures
made by changing the selected style before the original animation loads.
The angle table determines the direction of entry and how far the attacker
turns. Seven styles use black speed lines against the bright background.
For basic follow-ups at grade two or higher, the attacker crosses
the screen twice. On the second pass the defender slides out of
view, reappears and shakes in place. Fighters such as Kaiwareman
start directly on this shot. Their portraits stay in the message
panel. Fighters such as Goku get an 86-frame close-up first. The
coastal dive includes 16 blank frames before the close-up and 22
more before the basic follow-up rush.

The low nibble of the fighter effect at $1D:95CD selects red, blue,
violet or green speed lines. The high nibble selects the aura. The
renderer scrolls horizontal streaks sixteen pixels per step and
alternates the bright and dim gradients. The cartridge writer packs
the same nine bands into four overlapping groups per palette at
$10:82BD. It uses the renderer’s streak positions and lengths to rebuild
the 22-row tilemap at $17:86AC, including the row behind the panel.
Both ordinary strikes and follow-ups leave one space before the
damage value. At normal speed one digit appears per frame. When the defender falls, the sprite flashes and
loses alternating columns while the portrait stays in view.

The field test checks all 229 frames of Goku’s rush and knockout
against frames 5172–5400 of `tests/follow-up.inputs`. The following
controlled variants use the same inputs. To change the damage, set
both current HP words ($1403 and $1443) to 2047, then set the damage
word at $14CF before the defender stops shaking. The test covers 7,
89, 543 and 1234 damage.

| Attacker and target | Surviving defender | Knockout |
| --- | ---: | ---: |
| Goku against Kaiwareman | 282–285 frames | 229 frames |
| Kaiwareman against Goku | 280–283 frames | 287 frames |
| Goku on the enemy side against Kaiwareman | 286 frames at 1234 damage | 290 frames |

To reverse the attack, change $14C2 from 8 to 9 on the first read at
$05:B6B8 after the follow-up succeeds. Swap $1402–141F with $1442–145F.
For the last row, also swap the identities at $1401 and $1441 and the
sprite IDs at $1420 and $1460. This keeps Goku’s close-up while the
camera moves in the other direction. All 3,352 frames in these twelve
replays matched. Other fighters’ timing still needs checking. Watching
or skipping the shots consumes no combat rolls.

The announcement and damage text each accept a separate confirmation.
The announcement starts on tick 19 and stays visible for 63 frames
after printing. The damage starts on tick 188 for Goku or 189 for
Kaiwareman. After printing finishes, the message remains for 60 frames
and the background switches pages ten frames later. Accelerating the
announcement leaves the impact frame unchanged.

For these captures start counting at frame 5172 for Goku and 5049 for
Kaiwareman. Keep the usual inputs up to that frame. During the rush,
press confirm once at the damage offset below, measured from the first
damage glyph. Repeat with an additional announcement press at tick 24
for Goku or 19 for Kaiwareman. Both sets match the original over
4,366 frames, including the last frame before each page switch.

| Damage | Confirm offset | Goku rush frames | Kaiwareman rush frames |
| ---: | ---: | ---: | ---: |
| 7 | −3 | 269 | 268 |
| 89 | +1 | 271 | 271 |
| 543 | +7 | 274 | 274 |
| 1234 | +14 | 278 | 278 |

#### Battle windows and contact rules

The C renderer and cartridge builder use the same five row fragments for
the two status windows. Some rows borrow blank tiles from the next fragment.
The graphics test runs the layout routine at $1D:80A4 and compares all 256
cells before the portraits, school symbols, cards and numbers go on top.

After the initial accuracy and damage rolls, $05:BDAF consults the move
flags. Forced contact sets the score to one even if it was higher. Unless
the move allows grade zero, a zero grade becomes one. This changes the
result shown to the player without changing the damage amount. The battle
test checks all 65 entries from both sides for four scores and five grades.
Power-based disabling moves make this check against their duration result.

#### Counterattacks

When the first strike misses or the defender blocks, the defender
can counter with action zero. Keep both cards and the original HP
display in place. Swap the attacking side and use the counter’s
damage grade to select the animation. The player starts with both
fighters visible again, skipping the sprite reload. Message 423
announces the counter, then the fighters close the gap. Grade zero
shows message 343, where the defender cancels the attack with ki.
Grade one uses the ordinary no-damage message. The last pose holds
until the damage text clears. A knockout uses the defender’s last
pose. Light hits leave them upright and stronger hits knock them back.
The columns of the sprite flash and disappear in two-frame steps.
If a party member falls, the text stays on screen longer.

To reproduce a counter in the Japanese ROM, replay
`tests/follow-up.inputs` and change the first hit’s grade at $14CD
from four to one when the CPU reaches $05:B9BD. Supply 31 for the
random read at $05:BB37 to prevent a follow-up, then zero at
$05:BC40 to allow a counter. On frame 4750 the game flips both low
bits of $14C2, exchanging sides and preventing a second counter.
Kaiwareman announces the counter and uses action zero for four damage.
The comparison starts at frame 4768. The strike begins at frame 4848.
For Goku’s counter, at the initial action table read in $1D:95A9–95CC
set bit zero of $14C2, swap $1402–141F with $1442–145F and keep action
three. Start comparing at frame 4764. For the other grades set $14CD
and $14CF on frame 4751, before the announcement appears.

| Grade | Damage, Kaiwareman / Goku countering | Kaiwareman frames | Goku frames |
| ---: | ---: | ---: | ---: |
| 0 | 0 / 0 | 305 | 290 |
| 1 | 0 / 0 | 302 | 289 |
| 2 | 4 / 5 | 343 | 345 |
| 3 | 37 / 37 | 367 | 354 |
| 4 | 39 / 39 | 367 | 354 |

For knockouts, set damage to 99 with the original HP values. At
grade two the captures last 350 frames when Kaiwareman counters
and 315 when Goku counters. At grade four they last 373 and 315
frames respectively. Stop before the screen fades or the next
message replaces the knockout panel.

The engine times the counter from the announcement and result text.
Five printer frames have elapsed when both fighters return. Confirm
on the first step after they appear to bring the strike forward by
three frames for Goku or five for Kaiwareman. The result starts nine
frames after its panel opens. The printer holds the completed result
for 60 frames and the camera switches nine frames after it clears.

The table below gives the total frames with no further input, with
confirmation on the first step, three frames after the first result
glyph, or at both points. The second press follows the shifted strike.
Damage values match the earlier grade table.

| Grade | No input | Announcement only, Goku / Kaiwareman | Result only, Goku / Kaiwareman | Both |
| ---: | ---: | ---: | ---: | ---: |
| 0 | 305 | 302 / 300 | 292 / 294 | 289 |
| 1 | 302 | 299 / 297 | 291 / 293 | 288 |
| 2 | 349 | 346 / 344 | 338 / 340 | 335 |
| 4 | 367 | 364 / 362 | 356 / 358 | 353 |

All 14,047 frames matched in 43 distinct coastal replays, including
the earlier fixed input sequence and knockouts. The field test also
checks that skipping a queued counter preserves the resolved battle
and random streams. Knockout fades still use fixed timings. Other
pairs and landscapes need comparisons.

#### Selecting a basic attack

The portable player handles all 16 basic attacks on a miss, a block
at grade zero or one, and a hit at grade two, three or four. Actions 14 and 15 share a kick with different
backgrounds. Actions 19 and 20 use the same approach with a punch.
The attacker switches to pose seven on the sixth frame. In a dodge
from the ground the sky scroll changes one scanline sooner.

At $05:AF89 the game combines a six-level band with the card’s attack
rank. Over water it takes the first airborne variant. On land it
selects an airborne or grounded pair and checks the high bit of the
random byte. King Kai’s planet uses the two low bits directly. At
$05:AF59 the enclosing routine can replace the result with a forced
kick or check both fighters’ effective power. The power check reuses
the two low bits from the same draw. For ordinary positive power
values the attacker needs at least twice the defender’s power and
a roll of zero out of four to substitute a punch. The cartridge
preserves 24-bit overflow behavior at extreme values.

The ROM test compares the base selector in 64,000 cases and checks
8,192 power comparisons and final decisions. The live verifier counts
completed selections in `basic_action_checks`. It checks the value at
$05:AF84 before the animation starts. The portable battle loop latches
the first random stream after target selection.

#### Attack announcements

At $05:AA84 the game chooses a line from message bank 1. A matching
school and the wild suit can change a basic attack's text. With two
eligible opponents the game can use the group wording even before it
sets group mode. With one opponent and no group flag it uses the solo
column. The cartridge also checks fighter status bits $10, $20 and $04.
The selector accepts those bits for replay tests. The portable encounter
currently supplies ordinary status, so special status wording can differ.

A technique replaces the basic line. Kaioken and Kaioken Kamehameha
insert the saved factor. Goku gathering energy takes precedence over
the move name and uses line 182. Releasing uses line 16 or, at five
charges, 183. For encounters starting in form $3A, callers can provide
the earlier Kaioken factor in `Encounter.boostFactor`.

The portable player prints technique text in the battle window. With
the opening of the text box as frame zero, both portraits normally
appear on frame 13. Gathering energy brings Goku in on frame 5.
Kaioken shows only Goku, starting on frame 11. Its text begins on
frame 29. In the paired shot, several glyphs appear together on frame
53. Confirm during printing speeds up the text two frames later.
Holding confirm before the shot has no effect on the original printer.
The player still allows skipping ahead before printing starts.

For the panel test, replay `tests/follow-up.inputs` and at $05:AA84
on frame 4340 set $1412 to 0, 5, $33, $34, $35, $35 or $36. For
$34 set $01EF to 3. For the two $35 cases set $0C37 to $80 and $C2.
Compare the bottom 72 rows from frames 4340 through 4439 inclusive.
Each pair compares an input run and a no-input control after frame
4337. Run the original 32-frame confirm cadence, a single press on
4394 (4373 for Kaioken), then a held button starting at 4341.
All 4,200 panel frames match. These checks isolate the text window.
The field player now opens single-target melee and paired techniques
on Earth and Namek with both fighters in the scene. Group attacks
and King Kai's planet still use the previous entry path. Solo Kaioken
uses the result screen. All four of Goku's opening techniques
have casting animations for the coastal battle. Other techniques return to the result
screen after the introduction.

#### Entering the combat view

The opening starts with ten frames of sky. The scenery appears before
the fighters. At frame 13 the game reveals one in four columns of each
fighter's ready pose. It changes the visible columns every three frames
until frame 52 when both fighters and their ground shadows appear in
full. A basic attack keeps the message for 60 frames after printing,
then clears the window for 14 frames before the two cards appear.

The field test covers 2,625 full airborne frames and 2,031 full ground
frames. Use the six action 3 landscapes below and the four land settings
with bit zero of $17D2 clear on reads. On the Earth sea and plains
also try the following variations at $05:AA84 on frame 4340.

- Set bit zero of $14C2 to give Kaiwareman the attack.
- Set the attacker's suit at $1416 or $1456 to 4 for the plain line.

Run each setup with and without confirm during printing. A separate
test joins the original 142-frame Earth sea introduction to the
212-frame downward strike. It checks every pixel of frames 4340–4693
in one run through the player, including the card switch at 4482.
Other fighter pairs and their text timings still need comparison.

The ROM tests compare 8,192 basic selections and 5,460 combinations
of move, fighter, side and charge state. The route test checks the
factor and held card through release. The battle tests exercise the
Japanese panel with all 105 fighters and 64 nonzero move indices.
When a repeat turn draws a fresh card, the field player bases the
completed strike's animation and both displayed cards on the saved strike.

#### Projectile flight

The narrow rapid-fire shot and the wider Kamehameha use the same
renderer. Their tile rows and trail columns come from
`src/engine/flight_patterns.inc`, which also supplies the cartridge
builder. Each shot advances six pixels per frame. The narrow shot
starts showing its trail on frame 8 and the wide shot on frame 13.
Only these two patterns currently play in this renderer.

The two directories at $17:8000 and $17:8018 select the leading
edge and the repeating trail. Read the head in rows aligned to the
right edge of a 32-tile page. Read each trail column from top to
bottom. The game transfers two columns at a time and wraps the
index independently of the screen position. Pattern $17 has an
alternate trail for the first actor slot. Slot $18 points to 20
and 2 individual tile references without the usual headers. Its
playback remains unresolved.

The graphics test runs the original dispatcher at $05:E102 for
each of the 11 complete patterns, both actor slots and all four
lane settings. It checks the initial tilemap, starting position,
trail destinations and source tiles through a full trail cycle.
The two stationary layouts use the same row format as the impact
effects. Only the smaller one is mirrored for the first actor.

#### Shared projectile entrances

Moves $08 and $0A (actions $27 and $29) start at $1E:99F8.
The game checks Nappa and Sofuto by fighter ID first. Sofuto uses
Recoome’s artwork, but only Sofuto takes the jump to action $45.
Nappa joins that sequence after the initial beam at $1E:AD26.

The remaining tests use the sprite sheet. Vegeta, Dodoria, Zarbon,
Ginyu, and Frieza have alternate casts. Both Zarbon sheets enter at
$9B75 and then select different backdrops. Frieza’s first two forms
share an entrance at $9C45. His third uses the standard route and
his fourth enters at $9CB1. Gohan changes the standard backdrop.

The target checks the attacker separately. Action $27 uses the ordinary
projectile response. Action $29 can use the extended impact for
Frieza’s second and fourth sheets. Actions $24, $28, $30, $3C, $53 and
$54 qualify for school 6. Action $55 skips the attacker check.

All qualifying actions then check the displayed defender at $05:D232.
Great Apes use the ordinary response. The extended response requires
the Goku, Piccolo, Gohan, Vegeta, third Frieza or final Frieza sheet.
The ROM tests vary the displayed fighter and sheet independently on
both sides of the battle.

The battle ROM test runs both sides through the original dispatcher
with every combination of fighter record and sheet. Separate tests
vary the school and check the target branch. This verifies selection
and the cartridge scripts. The field player still needs the additional
casting animations.

#### Rapid-fire energy waves

**The attack contains rapid flashes.** X skips the sequence, including
the explosion. To select move $03, use the inputs in `tests/disable.inputs`
through frame 5459, omitting the Down press at 4062. Release the controls
after that. The field test presses Z at 4393 to speed up the attack text
and omits redundant presses while the animation runs.

The comparison covers 2,825 consecutive RGB frames from 3102 through
5926. The player starts over water, enters battle, spends 4 Ki and
defeats Kaiwareman. The two heroes earn seven experience points each.
No support card drops. Skipping leaves the same party and inventory.

| Frame | What happens |
| ---: | --- |
| 4337 | Goku announces the attack |
| 4466 | The fighters disappear while the sky and message remain |
| 4506 | Horizontal speed lines start |
| 4547, 4588, 4629 | The first three shots grow as they approach the camera |
| 4670 | Goku holds the fourth ball against red rays |
| 4762 | The status cards replace the message |
| 4768 | The first narrow projectile enters from the left |
| 4848 | Kaiwareman sidesteps the first shot |
| 4918, 4995, 5076 | Three hits flash across the screen |
| 5116 | Two sizes of energy ball alternate before the explosion |
| 5253 | The knockout window opens |
| 5334 | The victory sequence begins |
| 5485 | The map reload starts at zero brightness |

The timeline above shows the three-hit result. Goku throws four balls
on every route. The same strength bonus used for damage tells both
actors how many of the last shots connect. The player keeps that bonus
with the resolved turn so playing the attack consumes no new random draws.

| Bonus | Shots that connect | Frames through the white flash | Last frame before damage text |
| ---: | --- | ---: | ---: |
| 1 | Fourth | 624 | 5226 |
| 2 | Third and fourth | 637 | 5239 |
| 3 | Second through fourth | 650 | 5252 |
| 4 | All four | 660 | 5262 |

To isolate the animation, release the controls after frame 4393 and
set only $14D3 after frame 4456, leaving damage and the knockout fixed.
The field test compares 3,119 RGB frames across the four runs starting
at 4466, including the 137 frames after each white flash. The defensive
replays and reward timing below use the original three-hit bonus.

In bank $1E, actions $22, $26 and $2E share the casting script at $93ED
and target script at $95B0. Action $49 uses the same cast with a different
target at $A477. The command tests exercise both sides of the screen.
The field player currently uses this animation for move $03.

The seven charging sizes mirror the upper left quadrant of the blast
tiles. The two energy ball layouts and two explosion layouts used after
impact also feed the cartridge builder. Each row starts at a byte offset
in a 32-column tilemap. $FFFE ends a row and $FFFF ends the layout.

The replay supplies 222,745 waits and one draw from each stream
after three directional inputs. At $05:B7AC on frame 4337 the game
samples $847A for the strength bonus. After another 220 waits and
one extra second-stream draw, $05:AF84 on frame 4343 sees $FB1E and
$FD01 during action selection. The accuracy roll at $05:B5E3 comes
5,038 waits later on frame 4456, with $7EC8 and $E095. The first
damage calculation yields 206 at grade four.
Checking damage separately matters because a smaller hit can also
defeat the enemy without changing a pixel. In a second run, advancing
only the first stream by eleven draws at $05:B7AC changes the hit
score from three to two while preserving 206 damage. The accuracy
sample is $E1CF. Sampling at action selection misses that change.

The player models the time from accuracy to rewards as 45,918 waits and
one extra draw from the first stream. That gives $02AB and $5689,
matching $05:B131 on frame 5394. Interactive timing remains approximate.
The comparison covers one airborne battle. A separate 255-frame
animation test sets damage to 19 at $05:B9BD and the follow-up
sample to 255 at $05:BB37. The speed lines continue to scroll while
the surviving enemy takes damage. A knockout freezes them behind
the messages.

##### Defensive outcomes

Three more comparisons isolate the animation after the combat calculation.
Use the same input route through 4393 and release all controls. Each
reference starts at 4466. In the C test the scene receives the selected
outcome while the encounter and both random streams stay unchanged.

| Outcome | Change to the Rev 1 reference on frame 4456 | Last frame | Frames |
| --- | --- | ---: | ---: |
| Miss | Set $10 to zero at $05:89A0 before the result is stored | 5235 | 770 |
| Deflection | Set $14CD to zero at $05:B9BD | 5237 | 772 |
| No damage | Set $14CD to one at $05:B9BD | 5368 | 903 |

For the two grade overrides, set the low byte of $2F to 255 at
$05:BB37 to suppress a follow-up. The timing of the miss matters.
Changing $14CC only at $05:B9BD leaves the wrong action queued.

All three paths share the first 447 frames. On a miss the defender
moves under the high shot, over the low shot and out of the top of the
screen. The camera follows the return with vertical speed lines.
Deflection uses three bursts of red rays. Each burst starts with the
target shaking two pixels sideways. A grade-one hit plays the full
explosion and brings the target back in its ready stance.

These captures verify the defensive animations in isolation. They
do not establish how frequently each outcome occurs in live play.

#### Taiyōken

**This sequence contains rapid flashes.** X skips the animation and
keeps the same Ki cost, status and random state.

On the coastal route in `tests/disable.inputs`, select Goku's third
technique. The comparison covers all 1,703 frames from 3102 through
4804, including the approach over water and both heroes' commands.

| Frame | First visible change |
| ---: | --- |
| 4337 | The attack introduction begins |
| 4469 | The background clears to sky |
| 4496 | Horizontal speed lines appear |
| 4498 | Goku appears |
| 4557 | Four shades of red cycle around the radial pattern |
| 4617 | The gold and white flash begins |
| 4629 | The target flinches against white and violet |
| 4668 | Vertical streaks appear behind the target |
| 4700 | The result window opens |
| 4709 | The first text appears |
| 4792 | The scene clears to violet |

Pressing Z at 4713 shortens the cast and result sequence from 345
frames to 336. Both versions match Rev 1. Goku spends 6 Ki and
Kaiwareman keeps all 45 HP but loses two turns. The next command
lets Piccolo deal 34 damage. The test checks that 11 HP remain.
The pixel comparison ends before Piccolo's attack.

To isolate resistance, a separate reference run sets the two low
bits of the first random stream at $05:A291. The C test changes
those bits before resolving the turn. The target stays upright,
the game prints the no-effect message and Goku still pays 6 Ki.
All 336 frames match this modified reference.

The replay supplies measured waits during flight and command entry.
For this airborne battle over water the first stream advances 4,912
times from action selection to the effect check. The second stream
advances 9,824 times over the same interval. The interactive player estimates wait times,
so selecting the same card alone does not guarantee this outcome.

#### Mirrored effects

The cartridge builder and the player share the edge tiles and solid
cores of nine glow layouts. `glow_row` returns the left half starting
at its outer edge. Round glows reflect their upper rows below row 11.
Ki training auras use a separate shape for each tier. The final strip
starts at row 10 because its handler skips one unused blank pointer.
The moving rush aura uses a different layout. It reflects four rows
around the flight path and repeats the last column behind the fighter.

#### Scrolling battle landscapes

Run `build-engine/dbz-formation --landscape 7 earth-plains.ppm` to export
two adjoining screen widths (512 × 168) without a ROM. Indices 0–14 follow
the cartridge directory at $1D:85F1. Seven outdoor records reuse the landing
art. Seven interiors share layouts with different palette pairs. Record 11
uses the gravity training room and its 107 floor tiles.

`battle_landscape` gives King Kai's field priority over gravity training,
then checks indoor map IDs or the outdoor surface and Namek page. Indoor
IDs outside the 35-entry table fall back to landscape 13. `landscape_layers`
returns west and east pages for the foreground, upper sky and lower sky.
`draw_battle_landscape` renders a 256 × 168 viewport with independent
foreground and sky offsets.

The opening camera at $05:9886 uses the lower sky at line 344 outdoors.
Add `--flying` to start at line 172 with the foreground hidden. Interiors
keep both layers at line zero. Gravity training on the ship uses only the
foreground. King Kai’s lesson uses the outdoor lawn. The training, pursuit,
retreat and ground attack views share this camera setup. Impacts and other
shots with mid-frame scroll changes use the same pixel renderer per scanline.
The battle display blanks its first line while exports retain it.

The graphics ROM test checks selection against the original loader, compares
the decoded pages and palettes, and checks three scroll positions per record.
It also runs the camera routine with flight on and off, checking both halves
of all 15 landscapes against the original tile buffers and visibility flags.
These initial views do not establish the timing of every camera move.

#### Battle effect layers

The player and cartridge share the sheet selection for all 156 effect
IDs. For example, Kamehameha uses layout $30 in `effect_maps.inc` and
the beam tiles in `effect_art.inc`. Edit the row positions to reshape
the shot or the tile pixels to change its shading. A dot represents
transparent ink. Letters start at palette index 1.

The 40 layouts in `effect_poses.inc` specify the tile, position and flip
flags of each sprite part. The C renderer uses these lists for the seven
energy ball sizes and smoke. The cartridge build packs the same lists
into bank $1B. The existing battle replays still use their
recorded puff positions because other scene activity also advances
the random streams.

For a new scene, zero a `BattleSmoke` and call `tick_smoke` once per
frame with the scene's random streams. Pass true for effect $95 and
false for $99. Both seed the two outer puffs at the start. Only $95
draws them and replaces each one when its timer expires. The central
cloud cycles through three poses and the effect lasts 63 frames.
The test runs the dispatcher and sprite pass together for 64 seed
pairs per effect, comparing coordinates, timers and both streams.

Call `energy_ball_frame` with the action, fighter sheet, pose, direction
and age of a held, pulsing or thrown ball. A thrown ball travels two
pixels horizontally and two pixels up per frame. Its first size lasts
eight frames and each subsequent size lasts two. The barrage uses this
function for all four shots.

Use `charge_sprite_frame` for the following effects. Age starts at zero.
The result gives the center before camera translation and the sprite
layout number. A false result ends the sequence.

| Effect IDs | Motion |
| --- | --- |
| $25 | Three poses held for eight frames each, repeated three times |
| $26, $7C | A delayed diagonal shot or four consecutive passes from the upper right |
| $27, $73 | Weaving shots that reverse direction as their horizontal speed reaches zero |
| $2D, $2E | Pulses positioned by the action and fighter sheet |
| $2F, $68 | Three poses cycling once every three frames |
| $6A, $71, $77 | Secondary and high priority pulses at three fixed positions |
| $8C, $8D | A rising ball or a charge that lifts after 30 frames |
| $8E, $8F, $90 | Secondary shard, secondary pulse and action-dependent shard |
| $9B | The secondary sprite used during Kamehameha |

For straight shots, `projectile_sprite_frame` returns the layout, center
and horizontal flip. The seven horizontal effects ($20, $24, $67, $6B,
$6E, $70, $7F) set up their origin on frame zero and first draw on frame
one. Lanes 0 and 3 center at y=96, lane 1 at 80 and lane 2 at 112.
The two falling effects ($74 and $75) start at (128,−32) and descend
three pixels per frame. The scene controls when straight shots stop.

Use `draw_impact_sprites` to append the shards ($65, $66, $6C, $6D, $6F),
debris ($78–$7A, $80), arcing wave ($7B), and energy balls ($7D, $7E,
$81, $82) to an actor frame. In $7E the balls meet after 44 frames,
hold for 16, then separate along each diagonal for 38 frames. Effect
$81 holds its last pose until the scene replaces it. The debris layers
use `draw_wrapped_pose`, where both coordinates wrap every 256 pixels
and y values 240–255 can draw across the top edge.

Pass the scene clock at launch and the elapsed frame count to
`draw_clocked_sprites` for $69 and $72. The alternating shard skips
an update whenever the clock is divisible by four. The charge cycles
through three sizes based on the current 16-bit clock.

For the vertical beam, build a 32 by 32 tile page with
`vertical_beam_map`. Pass false for $76 and true for $8B. The first
frame uploads the page. Start `vertical_beam_scroll` at age zero on
the next frame. It moves three pixels per update and returns false
when the beam has left the screen.

The graphics test compares these effects with the cartridge dispatcher.
The field player uses the charge routine for Kamehameha and the lane
heights for the barrage. The other effects are available independently
of the scenes that will eventually play them.

The eleven boulders and ten chips in `rockMotion` share a clock that
starts counting down their delays on tick 22. Use `rock_position` for
world coordinates, then apply the camera offset when drawing. Battle
uses tier 2. Training uses tiers 1 through 4, from half to double speed.
The graphics test checks 24 frames of motion against the cartridge for
each training speed and a regular battle.

For IDs $30 through $64, call `battle_effect_frame(id,tick)` with the
original ID and elapsed frames. Pass the returned map to
`battle_effect_scanline(ink,map,y)` to draw 256 palette indices.
This draws one isolated layer. The caller supplies scrolling, palette
cycles and compositing. For incremental tilemap edits,
`apply_battle_effect` preserves cells outside the specified runs.

The two lightning layouts exchange places before the first frame and
every eight frames thereafter. The other 51 layouts stay on screen
until replaced. The graphics test executes the original decoder and
checks every pixel of each layout against the decoded tile planes.
It also runs the original effect dispatcher through the lightning
counter wrap and checks the destination layer and transfer length.
These checks cover the graphics independently of which moves the
field player can currently perform.

#### Kamehameha

Move 5 cuts from the paired introduction to Goku charging his attack.
The player reuses the fighter sheet's large charging and release poses
(34 and 35). The background switches three frames before each of five
close-ups. The active school selects both the face and its background
strip. School 6 uses pose 39 and white. The other seven values use
pose 37 and orange. Pose 37 has 12, 10, 8 and 14 tiles in its four rows.
The sprite list skips the last tile on the top row.

**Extended impact.** When Goku uses school 6 and the defender qualifies,
a hit or guard takes the longer route through $1E:922E. The beam holds
while the camera centers on the defender. The ball expands through
seven sizes behind the fighter. After the flash, the same full blast
used for Frieza’s transformation expands and contracts twice. A guard
restores pose 19 and a damaging hit restores pose 1. A dodge cuts
to vertical speed lines and fades the defender back in, one set of
sprite columns at a time. A deflection returns to pose 19 against
the radial background. Neither reaction plays the final blast.

| Defender sheet | Dodge cue | Dodge result | Deflection cue | Deflection result |
| --- | ---: | ---: | ---: | ---: |
| Goku, Piccolo, Vegeta, final Frieza | 167 | 275 | 191 | 283 |
| Gohan | 167 | 260 | 191 | 283 |
| Third Frieza | 168 | 292 | 200 | 292 |

The hit and guard sequences have separate timings.

| Defender sheet | Orb sound | Blast sound | Result window |
| --- | ---: | ---: | ---: |
| Goku, Piccolo, Vegeta, final Frieza | 112 | 233 | 589 |
| Gohan | 112 | 231 | 586 |
| Third Frieza | 113 | 243 | 599 |

Frames count from the first flight frame, starting at zero. The test
forces move 5, fighter 59 and school 6 in the opening encounter, then
varies the defender. It compares the upper 168 rows through the first
result frame for six hits and one Goku guard. Small smoke positions
come from the Goku replay. For the other five sheets the test omits
the central 96 by 96 pixels during the 63 smoke frames. The lower
status window and battle scheduling are outside this comparison.

For the twelve dodge and deflection captures, the test forces the
reaction at $05:D209. It compares all 168 playfield rows through
the first result frame, then all 240 rows until the next action.
Gohan and third-form Frieza go into follow-up attacks after their
deflections in these captures. Their empty windows last nine frames.

At $1E:9882 the script tests the attacker's drawing sheet. Krillin
starts at (216,132), Goku at (224,56), and the default entrance at
(56,128). The dispatcher test checks both sides and every sheet,
including the two short entrances with poses 27 and 28. The field
renderer currently plays Goku's version only. The cartridge builder
uses the same entrance data and close-up durations as the C player.

The orb uses the original sprite layouts and the energy tiles in
`ChaseTiles.blasts`. It alternates sizes and cycles three gold palettes
before holding the smaller size. The beam uses the separate two-bit
sheet in `beam_art.inc`. The diagonal background pulses independently
of the beam palette. During the bright phase the beam moves down two
pixels. The shot ends with eight solid frames in the streak color.

For the reference capture, use `tests/follow-up.inputs` and set $1412
to 5 at $05:AA84 on frame 4340. Compare through frame 4823 inclusive.
The 127-frame opening leads into 357 frames of charging and release.
Repeat with $1401 set to fighter 57, 58, 59 or 60 at the same point.
For the Namek sea variant set $01E7 to 5 after frame 4291. The test
selects the move in the field menu, checks the eight Ki cost and
compares all 2,904 frames across the six runs. Changing $1401 alone
leaves school 1 in $141B. For a seventh run, set $1401 to 59 and
$141B to 6. All 484 frames matched, bringing the total to 3,388.
Compared with the same actor at school 1, only the five 16-frame
intervals starting at 4569, 4594, 4619, 4644 and 4669 change.
Skipping or watching the shot preserves the resolved battle and
the random streams.

On a damaging hit the beam crosses the horizontal streaks twice.
The attack message remains for two frames before the cards return
with the pre-attack stats. The defender enters from the right on
the second pass and stops at x = 118. A white flash covers the top
of the screen for 41 frames while the cards stay visible.

The impact starts at frame 4966. Two foreground layers alternate
over a four-color radial background. The second flash lasts 11 frames.
The explosion changes size before a 63-frame smoke effect. The main
cloud contracts every eight frames. The smaller puffs follow positions
from this particular encounter. Pose 3 shows the stunned defender
as the background stops cycling and the damage window replaces the cards.

When Kaiwareman survives, the damage text clears and the scene cuts
to solid red for 13 frames. The portrait remains for the first one.
The Earth sea test runs through frame 5289 with confirm at frame 5196,
or 5298 without confirm during the message. Those are 466 and 475
frames after release. In the ROM the next scene belongs to Piccolo.
The player still uses its regular battle controls between turns.

For a knockout, set $14CF to 59 after frame 4500. The first visual
difference is at frame 5184. Kaiwareman flashes and disappears in
alternating columns. Message 103 replaces the damage number. The
printer accepts input on alternate frames during the fade and every
frame once the line is visible. The arrow blinks until confirmation.
The test checks all 417 frames after release with confirms at 5197
and 5228, through the last frame before victory dialogue. A second
run checks 476 frames without input, then dismisses the prompt.

The ROM override kept ordinary cards and originally dealt 37 damage.
The tests substitute those cards after checking the selected technique
and Ki cost. The menu attack defeats Kaiwareman, so the survival
and defense tests substitute the matching display outcomes. The
player uses the encounter's score, grade, damage and defeat flag.
An ordinary field victory by Kamehameha or its follow-up now leads
into the Japanese victory dialogue. Other attacks retain the field
player's result screen.

Three defensive outcomes share the first pass. For controlled captures
zero $14CF after frame 4500 and change the indicated byte. Frame counts
start at 4824, the first frame after release.

| Outcome | Override | Action | Frames compared |
|---|---|---|---|
| Dodge | $14CC = 0 | Pose 11 rises nine pixels per frame. Pose 10 reappears against the recap's vertical light columns. | 287 or 275 with confirm at 5004 |
| Cancellation | $14CD = 0 | The beam stops short. The defender shakes in front of the radial background. | 263 |
| Guard | $14CD = 1 | The explosion plays with different smoke positions. The defender stays upright. | 473 or 551 with a follow-up |

In the guard capture with periodic input the damage line accelerates
at 5196. After nine empty message frames the game blanks the screen
for 16 frames and shows Goku's 86-frame close-up. The speed lines
start one step earlier in their cycle than after melee.

The rush after Kamehameha begins with 22 black frames at frame 5375.
The background turns red at 5397. Horizontal speed lines appear 15
frames later and their first dim phase starts at tick 20. Confirm at
5420 speeds up the announcement. The strike uses the resolved follow-up
damage and defeat flag. The comparison runs cover three outcomes.

| Follow-up capture | Frames from 5375 | Last frame |
|---|---:|---:|
| 89 damage, dismiss the knockout at 5644 | 282 | 5656 |
| 89 damage, wait at the blinking prompt | 374 | 5748 |
| Set $14CF to 19 after 5300, leaving 26 HP | 318 | 5692 |

The first run matches 1,317 consecutive frames starting at 4340,
including the charge, guard and close-up. The comparison forces the
move and defense result and supplies the captured follow-up to the
animation. It does not test the timing of the random roll that grants
the extra attack. The field player keeps combat state and random
streams unchanged during playback. Kaioken Kamehameha uses a different
sequence.

The victory window opens at frame 5657 after the rush, or 5241 for
the direct knockout. Confirm at offsets 19, 51, 83 and every 32 frames
thereafter. With the captured reward sample ($53), the party earns
seven experience points and a Bulma card. The 215 frames through
black bring the continuous comparison from frame 4340 to 5871 to
1,532 frames. The direct knockout has a different arrow phase.

Additional rush comparisons cover 120 frames waiting for input, 151
frames with a failed card roll and 277 frames with Goku reaching
level two. Set Goku to 65 experience and Piccolo to 75 just before
frame 5657 to see both reach level two. The test runs the C growth
routine with the seven-point reward and checks both totals after the
return. This comparison runs through frame 5996, or 1,657 consecutive
frames including the attack. The return sequence below follows
the final black frame.

The loop at $05:8FAE visits all nine party slots, one per frame. A
level gain pauses the scan until the player dismisses the message.
The portrait tiles switch to the new hero one frame before the
palette changes. Empty slots before the next hero delay the message.
Empty slots after the last hero delay the fade. Each announcement
shifts the arrow clock by one frame.

| Starting XP for Goku and Piccolo | Piccolo slot, counting from zero | Card | Victory frames |
|---|---:|---|---:|
| 65 and 75 | 1 | Bulma | 340 |
| 0 and 75 | 1 | Bulma | 276 |
| 65 and 75 | 1 | None | 276 |
| 321 and 331 | 1 | Bulma | 340 |
| 65 and 75 | 2 | Bulma | 339 |
| 0 and 75 | 4 | Bulma | 273 |
| 65 and 75 | 8 | None | 269 |
| 321 and 331 | 8 | Bulma | 333 |

The last four captures move Piccolo's 32-byte battle record from
$0B20 to the indicated slot. The higher XP trials force both fighters
from level one to level three to check that only the final level is
announced. The no-card trials set the low nibble of $2F to 15 at
$05:B131.

#### Returning to the sea after victory

After the animated victory, frame 5997 begins 160 more black frames.
In the two-hero trace the map reappears at 6157. Terrain mosaic blocks
shrink from 15 pixels to one over 15 frames as brightness rises.
The sprites brighten without mosaic. Goku hovers facing north with
his shadow fixed over the water. The C player accepts X to skip the
wait. Battles that use the summary screen still return directly.

The return test compares 278 frames through frame 6274. For the normal
seven-XP run without level gains, the same frames start at 5872.
The flight test reaches player position (2160, 2444) and camera
(2032, 2324) through movement. These coordinates carry through
the selected attack and the return without adjustment. Saving and
reloading while hovering preserves the water and pose cycle.

To test control timing, hold Up starting at successive offsets after
the victory. In the no-level run, presses through frame 6061 leave
Goku hovering. The first accepted press is 6062. A direction held
through the wait needs a fresh press. The test covers the input
boundary and the first movement step. It does not compare the
subsequent moving camera or random streams.

#### Group attacks

A group command with only one eligible target behaves like a single
attack. At $05:AA2A the game counts present enemies or heroes with
a committed card. Two or more targets keep group mode active. A
basic attack then uses kick 14 in flight or 15 on the ground, even
when the attacker qualifies for a dash punch. Techniques keep their
own actions. At $05:8B36 group attacks skip both follow-ups and
counters. The last opponent still counts as part of the group because
$05:9C81 clears the flag after the reaction check. The portable
player uses the original target count for those decisions and pays
the Ki cost once at the end.

The ROM test checks all 31 nonempty enemy and 511 nonempty hero
slot combinations. It runs both grounded and airborne selections
at each target, then checks the branch into reactions or cleanup.
For a two-target replay, use `tests/follow-up.inputs` and at
$05:AA2A on frame 4340 copy $0E00–0E1F to $0E20–0E3F and set
bit 3 at $0B18 and $1418. Goku uses action 14 on frames 4346 and
4682. Both Kaiwaremen go from 45 to 8 HP without a reaction.
The group flag clears on frame 5011.

The camera follows the current shot even when the player skips
the animation. The command at $05:D8DB advances both horizontal
coordinates by 96 pixels on a hit. At $05:8560 the next shot
switches to the other 256-pixel page of each 512-pixel background.
A guard or dodge skips the pan but still switches pages. The ROM
test checks all 512 starting positions with each of these outcomes.

For five targets, copy the same opponent into all four remaining
slots. For the ground replay, clear bit zero of $17D2 at $05:AF84
before each kick. Use the same coastal landscape for both runs.
The table gives the starting camera position modulo 512 and the
confirmation tick relative to the first frame of each kick.

| Target | Frame | Scroll before and after contact | Confirm tick |
| ---: | ---: | ---: | ---: |
| 1 | 4484 | 256 → 352 | 104 |
| 2 | 4828 | 96 → 192 | 112 |
| 3 | 5179 | 448 → 32 | 113 |
| 4 | 5531 | 288 → 384 | 113 |
| 5 | 5883 | 128 → 224 | 113 |

The group kick animation ends at the background page switch. Its
length depends on the fighter’s name, the damage, the result of the
attack and the time of the first confirmation. The input reaches
the printer two frames after the press. At maximum speed a frame
can print two inserted name glyphs or three ordinary glyphs.
The end command takes one slot. If the last glyph fills the frame
the command executes on the next frame. The message stays up for
60 more frames and the camera switches pages ten frames after the
text clears. Shortening a message keeps the current animation frame
and changes only the remaining time.

The damage, guard and dodge panels use lines 1, 3 and 4 of Japanese
message bank 1. The rush, cancellation and counter announcements use
lines 5, 7 and 87. Knockouts use line 2 for allies and 103 for enemies.
Editing the dialogue changes both the visible text and
the duration of a group kick. The same printer lays out complete pages
and draws the prefix visible at a given frame. Spaces advance the
cursor for free. A line break ends the current frame even when the
player has accelerated the text.

The graphics test runs the original printer and compares four tile
rows and the completion frame for lines 0–7, 87, 101 and 103. It cycles
through one to five digits across 105 fighters and varies confirmation
from frame 0 through 32. All 38,115 cases match over 612,229 frames.
The test also checks all three amount slots and all 217 name tokens
in each of three name slots. Some scenes still schedule confirmation
at a fixed frame, and knockout panels still have separate timing.

For mixed outcomes at $05:B9BD set $14CD to one on the first
target and clear $14CC on the third. The table gives the number
of frames from the start of each kick to the next page switch.
For the final three rows apply the indicated outcome to all five
targets. Grade two gives a light hit, grade one a guard and zero
accuracy a dodge.

| Goku against five Kaiwaremen | First | Second | Third | Fourth | Fifth |
| --- | ---: | ---: | ---: | ---: | ---: |
| Heavy hits in flight | 180 | 185 | 186 | 186 | 186 |
| Heavy hits on the ground | 180 | 185 | 186 | 186 | 186 |
| Mixed in flight | 137 | 179 | 191 | 187 | 177 |
| Mixed on the ground | 137 | 179 | 220 | 179 | 175 |
| Guards in flight | 137 | 137 | 128 | 134 | 135 |
| Dodges in flight | 182 | 191 | 180 | 191 | 188 |
| Light hits in flight | 157 | 158 | 163 | 160 | 164 |

All 6,012 frames match the controlled coastal replays. The field
test sends only confirmation presses in the text input window.
It checks that every shot ends on the expected frame without
advancing the random streams. Other fighters, landscapes and
the intervals between shots still need comparisons.

#### Timing of a single attack

| Decision in `tests/follow-up.inputs` | Frame | First stream |
| --- | ---: | ---: |
| Select action 3 | 4346 | $19CE |
| Check accuracy | 4475 | $873A |
| Choose the impact spin | 4693 | $0A25 |
| Allow a follow-up | 5047 | $76E5 |

The portable player resolves the turn before showing the animation.
For the spin it samples the low bit of the first stream after resolving
the turn. The ROM samples that bit at contact. The two agree in this
replay. Timing on other attacks still needs checking.

For the punch tests, set the action at $05:AF84 on frame 4346 to
19 or 20. Clear the low bit of $17D2 for the grounded shot. To
reverse the attack, set bit zero of $14C2 and swap $1402–141F
with $1442–145F. At $05:B9BD set $14CD to a grade
from zero through four or clear $14CC for a miss. Compare from frame 4482 on
offense and 4481 on defense. All 3,792 frames across the 24
Goku and Kaiwareman shots matched. Grades zero and one share the
same frames, as do grades three and four. The regression suite
stores a digest for each distinct sequence. The tests below set the action
and landscape explicitly for most comparisons.

For a grade-four basic hit with action 3 on Earth or Namek, the player
shows an airborne exchange before the camera dives. The five combinations
in `src/engine/melee.c` pair the two fighters’ poses with a shared delay
and an optional contact point. The guard starts two frames before the
strike. A sheet index selects one of eight sets of contact offsets.
The original routines at $05:DEE4 and $05:DEEA read the two scripts
separately. The player uses the paired steps directly. The hero
draws in front of the opponent even when defending. The attacker's card
overlaps the defender's card. The display uses health from before the
strike, including when the follow-up has already ended the fight.

The last 27 frames follow the falling target. The sky moves six pixels
per step and the ground alternates seven and eight. The two layers can
start moving on different scanlines. The fighter drops nine pixels per
step until the camera catches up. The landing scene reuses the same
terrain, falling pose and shadow.

The field test checks 2,556 frames across six stages in both directions.
The unmodified ocean exchange matches frames 4482–4693 of
`tests/follow-up.inputs`. For the other stages, change $01E7 after
frame 4291 to 0 for Earth plains, 5 for Namek sea or 1 for Namek
land. For Namek land, set $0D51 to 0, 21 or 2 for shore, hills or
rocky terrain. For the reverse test, set bit zero of $14C2 and exchange
$1402–141F with $1442–145F at the action lookup. That controlled
replay matches 214 frames from 4481–4694. Another test
varies the two cards and HP readings after frame 4340 and checks
the bottom 72 lines of frame 4495 for all 46 Kaiwareman HP readings.

For a miss, set the hit score at $14CC to zero at $05:B9BD. The
defender jumps nine pixels per frame and disappears above the screen.
The camera follows at six pixels per frame. The defender reappears
one group of columns at a time, and a message reports the dodge.
The field test checks 178 frames per replay in both directions on
the same six landscapes, 2,136 frames in total.

With the flight flag set, misses on actions 0, 1, 4 and 8 match
the same 178 frames as action 3 on all six landscapes, another
8,544 frames in controlled replays. A missed action 13 starts its
punch five frames earlier. The four land stages in both directions
add 1,424 frames for this variation.

For ground starts clear the low bit of $17D2 and select action 4, 5,
7 or 8. On the four land stages and King Kai’s planet, the camera
takes another 29 frames to climb. Shadows shrink as the defender
jumps. For action 7 the defender rises one frame early, pauses as
the attacker starts the kick, then resumes the usual flight path.
On King Kai’s planet the launch and kick share a change to the
scenery partway across the screen. The tests compare 207 frames
per direction and landscape. Actions 4 and 5 share the same digests.
The four sets of controlled replays total 8,280 frames.

When the single flying kick misses, the attacker pauses briefly and
the defender jumps straight up from the starting position. Select 14
in the six airborne replays or 15 on the four land stages with the
flight flag clear. Action 14 lasts 179 frames and action 15 lasts 208.
Both take one frame longer when the enemy attacks. These 3,822 frames
include the reappearance and the cleared message.

All 16 basic attacks now have a miss animation. For a missed chase,
body charge or double strike, use actions 2, 9 and 11 in flight or
6, 10 and 12 on the ground. The opening matches the corresponding
hit until the defender jumps. The camera starts to climb 18 frames
later as the attacker passes underneath.

| Miss | Frames in flight | Frames from the ground |
| --- | ---: | ---: |
| Chase | 454 | 472 |
| Body charge | 367 | 396 |
| Double strike | 455 | 472 |

These timings cover Goku and Kaiwareman in both attack directions.
The six airborne and four ground landscapes give 60 controlled ROM
replays totaling 26,032 frames. Timing for other fighters still
needs verification.

When the hit score is positive but the grade is zero or one, action 3
ends with both fighters backing away. The guard moves first and the
attacker follows two frames later. The message says the defender took
no damage. Set $14CD to 0 or 1 at $05:B9BD for the same replays.
Both grades matched the same 264 frames in each direction on each
of six landscapes. The field test keeps one set of 12 digests.

A blocked flying kick holds the attacker in the extended pose.
The defender remains upright and slides back 18 pixels in four steps.
The shadow follows those steps on land. The contact flash ends one
frame earlier than on a hit, and the no-damage message starts while
the kick is still extended.

Select action 14 in flight or 15 on the ground, with a positive hit
score and $14CD set to 0 or 1 at $05:B9BD. For each grade the six
air and four land stages in both directions give 20 replays of 120
frames each. The two grades matched across all 4,800 frames, so the
field test stores one set of digests for both grades.

Five more attacks end with both fighters pulling back on a block.
The defender moves two frames before the attacker. The camera follows
the exchange until the block, so the final position determines whether
they hop apart or drift backward. A blocked climbing strike ends in
the air even though the fighters started on the ground.

| Action | Start | Retreat | Stages | Frames |
| --- | --- | --- | ---: | ---: |
| 0 Air combination | Air | Air | 6 | 212 |
| 4 Side kick | Ground | Ground | 4 | 212 |
| 5 Climbing strike | Ground | Air | 5 | 214 |
| 1 Descending strike | Air | Ground | 4 | 214 |
| 7 Rising kick | Ground | Ground | 5 | 246 |

Use the same grade override as for the flying kick. Keep the original
damage value of 37 to isolate the animation. Both grades display the
no-damage message. With Goku and Kaiwareman each attacking once per
stage and grade, all 21,104 frames across 96 replays matched the ROM.
Ten of the 48 pairs differ in the timing of background scroll writes
during the climb or descent. The field test stores all 48 grade-one
sequences and the ten distinct grade-zero sequences. Other fighters
still need timing checks.

For action 13 the attacker holds the first downward blow. The defender
flips in place, then turns upright before the message appears. The
camera stays in the air. Use the four land stages with flight enabled.
The next scene first appears at frame 279, or 277 when Kaiwareman
attacks on the Earth plain. Both block grades matched across all
4,460 frames of these 16 replays.

When the defender blocks a chase, the camera stops at contact. The
defender slides back 48 pixels, then stands upright. A blocked charge
or double strike moves the defender 18 pixels. The aura keeps cycling
at full speed until two frames before the attacker straightens up.
The surprise mark appears over the attacker for 16 frames. On a
blocked launch the attacker flickers into view above the clouds and
the defender turns upside down in place, as in the blocked drop.

| Block | Flight action | Ground action | Frames |
| --- | ---: | ---: | ---: |
| Chase | 2 | 6 | 404 or 406 |
| Charge | 9 | 10 | 314, 316 or 318 |
| Double strike | 11 | 12 | 406, 408 or 410 |
| Launch | — | 8 | 414, 424, 426 or 429 |

Use the same positive score and grade override as for the flying kick.
For the three pursuits use the six flight stages and four land stages.
For the launch add King Kai’s house to the four land stages. Count up
to the first forced blank or visible change to the next shot. All
53,752 frames in 140 replays matched for Goku and Kaiwareman. Five of
the 70 pairs cut away two frames earlier at one grade than at the
other. The field test repeats these five at grade zero and checks the
duration and frame digest of every grade-one sequence. The cut times
are observations for this pair of fighters and input schedule.

Action 3 also has two lighter outcomes. Both share the opening and
downward pan with grade four. At grade two the camera slows as the
defender turns upright, just clear of the ground. At grade three the
defender stays upside down on land as the ground shakes. Over water
the fighter vanishes two frames before the spray rises. Neither
outcome uses the separate 97-frame camera dive.

To reproduce these comparisons use the six action 3 landscapes above.
At $05:B9BD change the first grade of 4 at $14CD to 2 or 3. Leave the
damage amount at 37 to isolate the animation. The field test checks
336 frames at grade two, then 346 on land or 396 over water at grade
three. Both attack directions together cover 8,384 frames through the
cleared message. The shadow sizes and text timing are based on this
Goku and Kaiwareman exchange.

At grade two the defender recovers before the damage message.
After a chase or a flying kick, the defender pauses for a frame,
then covers the last 18 pixels in four steps. A body charge or
double strike takes six steps instead. A rising kick uses the
same four-step recovery vertically. For a flying kick on land the
shadow follows the defender as they slow down.

To replay these eight actions, set $14CD to 2 at $05:B9BD and keep
damage at 37. Use the grade-four action and stage setups below.
Each replay ends after the message clears, before the next scene.
For the chase this gives a common 438-frame window across the six
landscapes, including the early fade on the Namek shore.

| Action | Frames per replay | Replays |
| --- | ---: | ---: |
| 0 · Airborne combination | 270 | 12 |
| 2 · Airborne chase | 438 | 12 |
| 5 · Climbing strike | 272 | 10 |
| 7 · Rising kick | 340 | 10 |
| 9 · Airborne charge | 376 | 12 |
| 11 · Airborne double strike | 444 | 12 |
| 14 · Flying kick in the air | 154 | 12 |
| 15 · Flying kick on land | 154 | 8 |

The 88 replays cover 27,536 frames with Goku and Kaiwareman in
both attack directions. The timing of the damage text depends on
the recorded confirm inputs and the length of the defender’s name.

At grade three, actions 0, 2, 5, 7, 9, 11, 14 and 15 use the same
fighter movements and damage messages as grade four. Repeat the
grade-four setups for these actions with $14CD set to 3 at $05:B9BD.
Keep the damage at 37. For Goku and Kaiwareman the 78 replays of
actions 0, 2, 7, 9, 11, 14 and 15 matched the grade-four frame
digests across 25,696 frames.

Action 5 has separate digests for its 2,800 frames. On Earth and
Namek, when Goku attacks, the ground scroll changes for one scanline
on frames 24, 25 and 46 counting from zero. On King Kai’s planet the
differences appear when Kaiwareman attacks, including a one-line
shift in the sky on frame 43. These timings are specific to the
controlled replays.

Five more attacks finish over land at grades two and three. They
share their final movements with the airborne attacks. During a
chase the target stops two pixels lower over land. The shadow
follows the last few steps of the recovery and the recoil. In the
descending combination the shadow reaches full size before the
target slows down.

| Action | Grade two frames | Grade three frames |
| --- | ---: | ---: |
| 1 · Descending combination | 272 | 280 |
| 4 · Side kick | 270 | 278 |
| 6 · Chase | 438 | 460 |
| 10 · Body charge | 376 | 376 |
| 12 · Double strike | 444 | 442 |

Use the four land stages in both directions, setting $14CD to 2
or 3 at $05:B9BD. Start action 1 in flight and the other four on
the ground. Keep damage at 37. The grade-three double strike ends
two frames earlier to stop before the transition. The 80 replays
cover 29,088 frames.

For action 13 the second hit sends the defender sideways just above
the ground. Grade two slows the last four steps as the defender
recovers. At grade three the defender spins a little longer and
stops in the recoil pose. Select action 13 in flight over the same
four land stages and set $14CD to 2 or 3 at $05:B9BD. The 16 replays
cover 432 frames each, including the cleared damage message.

For action 8 start on the ground and include King Kai’s planet.
The target falls back into view after the attack above the clouds.
At grade two the defender rights themselves while the camera slows.
At grade three the target stays upside down as the ground shakes.
The camera and shadow move one frame apart. The timing of the
scroll writes depends on the landscape and the attack direction.

At grade two the comparison runs for 554 frames when Goku attacks
on Earth or Namek and 540 when Kaiwareman attacks or the fight is
on King Kai’s planet. Grade three runs for 568 frames in both
directions. The 20 launch replays and 16 action 13 replays total
18,048 frames. Both sets hold damage at 37. Other fighters and
input timings still need verification.

Actions 0, 5 and 14 finish with the defender shaking in midair.
Action 0 starts like the sideways kick in action 4. Action 5 uses
the same exchange as action 1 as the fighters rise. The camera starts
on the ground, pauses during the exchange and ends above
the clouds. The sky can change tiles partway across a scanline.
Action 14 is the airborne version of the single kick in action 15.

Select 0 or 14 in the six action 3 settings, or use the grounded
action 8 setup below and select 5. The field test checks both
directions through the cleared damage message. Action 0 takes 278
frames, action 5 takes 280 and action 14 takes 180. Together these
replays cover 8,296 frames.

Action 7 uses the same paired exchange as action 8. Its rising kick
sends the defender above the clouds in a single blow. The camera moves
eight pixels per frame against the clouds and ten against the ground.
The defender holds the recoil pose as the cards give way to the damage
message. To reproduce this test use the grounded action 8 setup below
and select 7. The field test checks 340 frames through the cleared
message for each direction on five stages, 3,400 frames in total.
The test ends before the transition to the next combatant.

Action 8 shares the first 147 frames of action 3. The attacker launches
the opponent upward, then fades back into view in alternating columns.
The second strike sends the opponent spinning toward the ground. The
camera rises six pixels per frame and descends at half speed. On a
party member’s fall the foreground and sky change partway through a
scan, even on the same frame.

With the flight flag set, the test checks all 402 visible frames on seven landscapes in
both directions, for 5,628 frames in total. To reproduce these captures,
use the same setup as action 3 and select 8 at the action lookup in
$1D:95A9–95CC. For King Kai’s house use $01E7 = 2. The first visible
frame on Earth and Namek is 4482 or 4481 for the reverse attack. On
King Kai’s planet each starts one frame earlier. These controlled
comparisons include combinations that normal action selection can skip.

With the low bit of $17D2 clear, the camera starts at ground level.
It takes 29 more frames to climb above the clouds, then the same
motion resumes. The test checks 431 frames on each of the four land
settings and King Kai’s planet, in both directions, for another 4,310
frames. The grounded and flying shots start on the same frame.

Actions 1 and 4 send the target sideways into a cliff. In the flying replay
action 4 stays above the clouds. In action 1 the fighters descend while trading blows.
The camera follows the target from the opposite edge after a cut.
Both the fighter and shadow pause for one frame during the pose change.
The foreground scrolls twice as fast as the clouds during the sideways pan.

To reproduce the field test, use the same four land settings as action 3,
and select 1 or 4 on the action read. The test checks 158 frames for
action 1 and 156 for action 4 in each direction on every landscape,
starting at 4482 or 4481 for the reverse shot. These 2,512 frames end
before the camera dive.

Action 6 uses the third combination. The target retreats diagonally,
then the attacker follows six pixels across and one and a half pixels
up per step. The camera cuts twice before the cliff. The field test
checks 331 frames per landscape when Goku attacks and 332 in reverse.

Action 10 starts with a retreat and a running start. The camera
tracks the first pass at six pixels per frame, then cuts back to the
defender for the collision. The aura trails behind on both passes.
Select 10 in the same four land replays. The test checks 271 frames
on each landscape and 272 in reverse, 2,172 frames in total.

Action 12 uses the fifth combination. The first blow sends the target
spinning across the screen. The attacker rushes back for the second
hit. The aura uses tiles 81–109 of the combat effect sheet in
`src/engine/melee_art.inc`. The lower half reflects the upper half.
The trail grows two tiles at a time, and the three palette phases slow
to half speed as the attacker stops. The field test compares all 341
frames per landscape in each direction. Actions 6 and 12 use the same
controlled land replays as actions 1 and 4, with 6 or 12 selected at
the action read. Together they add 5,380 frames.

Actions 2, 9 and 11 follow the same camera paths as 6, 10 and 12
respectively. Instead of cutting to the cliff, the camera stays with
the defender. In the chase the defender shakes for 18 frames. In
the charge and double strike the defender finishes spinning, holds
the last pose for two frames and then recoils. The chase also delays
the damage panel by 19 frames compared with the other two moves,
measured from the end of their shared motion.

For the six action 3 landscapes, select 2, 9 or 11 at the action
lookup with the flight flag set. The field test compares 460, 376
and 444 frames respectively in both directions, 15,360 frames in
all. These comparisons stop after the damage text clears and before
the next camera cut.

Action 13 opens with the same exchange as action 3. After the first
downward blow, the camera follows the tumbling defender. The attacker
reappears just above the ground for a second blow toward the cliff.
The fighter and shadow share the same horizontal displacement across
the cut. To check this replay, select 13 in the same four land settings.
The field test compares all 322 frames per landscape and 325 in reverse,
2,588 frames in total.

Action 15 is a single flying kick from the ground. The camera cuts
to the defender, who shakes briefly and holds the recoil pose. Both
portraits remain on screen for the first frame of the switch from cards
to the damage message. The scene ends here without a cliff or landing.

For this test keep the low bit of $17D2 clear when read, then select 15
in the four land settings. The field test compares the first 180 frames
in each direction through the cleared message, 1,440 frames in all.
The original controlled replays for actions 0–4, 6 and 9–14 start with the flight flag set.
The field test also repeats actions 4, 6, 10 and 12 with $17D2 clear.
These 8,800 grounded frames cover both attack directions. The
foreground scrolls twice as fast as the clouds between cuts. Sprites
and shadows follow the same horizontal path, with the shadow shrinking
as a fighter rises. During the chase and the body charge, the fighters
return from above when grounded and from below when flying.

The rush palette comes from the upper half of the effect selection
byte at $1D:95CD indexed by fighter sheet. The two Vegeta entries 75
and 79 use gold. For a separate color check, replace $1401, $1420 and
the sheet at $1434 after frame 4741 of action 12 on the Earth plain.
The second ink in the aura matched palette entry 34 in frames
4744–4746 for all 82 attacking fighters with the required poses.
For action 10, change those entries after frame 4574. Frames 4577–4579
matched for all 85 eligible attackers.

The full frame comparisons cover Goku and Kaiwareman. Fighters with
the required poses reuse the same timings and use their own sheet’s
contact offsets. Their full timing remains unverified.

The cartridge builder and C player share the five opening combinations.
The dispatcher test reads the attack and guard commands for twelve
basic actions in both directions and compares their combination IDs
with the C choices for grades zero through four. The test starts at
the paired commands. It does not test every path leading to them.
The body charge and flying kick skip the paired exchange.

The C player uses `combination_frame` for both poses and strike timing.
The CPU comparison steps each of the five scripts on both sides without
sprite transfers. The renderer adds two frames per pose pair. The sound
uses the attack pose visible before contact. A step without contact lets
the last flash finish. Across 5,940 contact checks on 33 sheets, a strike
outside columns 0–255 still played its sound but drew no flash. Vertical
positions wrapped at 256.

The effect selector at $05:DDF4 uses the attacker's base identity for
$E0–E2, even when the defender runs the command. Commands $91 and $92
check the current actor for alternate Gohan instead. The cartridge and
C selector share the three lookup tables and their fallback choices.
The CPU test checks both sides for every fighter and skips $E3–EF,
which have no defined family. This verifies effect selection only.

The shared defender at $1E:8C23 explains why the flying kick ends
without a cliff. In the grounded Earth replay, frame 4533 reaches
offset $4C with action 15 and grade four. The action test jumps eight
bytes to $54, where the defender starts shaking. Action 20 takes the
second branch at $4F to the same destination. Actions 14 and 19 reach
the impact command at $52, but the view selector has no cliff for them.
Calling $05:DA9C directly bypasses these branches, so its raw view
selection includes cliffs for both 15 and 20. The field player checks
`melee_has_landing` before calling `impact_scene`.

The dispatcher test also checks the earlier indoor branch, where a
grade-four hit switches to the recoil at $1E:8240 without changing
the view. A miss restarts the defender at $1E:81F7. Actions 16 and 17
share the kick pointers, but the basic attack selector never chooses
them. These script checks do not establish full indoor rendering.

A separate roster check confirms which offsets the game reads. In the
Earth plains replay for action 1, replace $1441 and $1460 after frame
4347 with each of the 91 combatant IDs. At frame 4510 the sheet at
$1474 agreed with the C sheet for every target. Through frame 4530
the original code read 111 horizontal offsets at $05:DF8E. All matched
$1D:8FEC plus twenty bytes per set and two bytes per point, with
contact numbers starting at one. This check covers the coordinate
lookup only.

The 33 entries in the fighter directory select 31 sets of tile data.
The alternate Gohan and Vegeta entries share their base sheets. In
`src/engine/fighter_sheets.inc`, 847 slots select 661 drawings. Each
drawing in `fighter_poses.inc` names one or more blocks in tile order.
`read_fighter_pose` joins these blocks without needing cartridge addresses.
Goku’s flight on Snake Way uses slot 2. Slots 26 through 32 share his
turn in the opening recap. The graphics test compares each decoded tile
with the corresponding pixels from the original sheet directory.
The directory also names a layout table for each sheet. Nail uses
Piccolo’s positions. In 819 slots the game stores a sequential layout,
starting with the highest tile number and ending with tile zero. The
engine reads these in drawing order as signed horizontal and vertical
offsets from the fighter’s position. The two heavy hit sequences reflect
these offsets vertically around the falling origin (128, 98) or horizontally
around the cliff origin (122, 113). The graphics test compares the offsets
with the ROM. Goku’s face in slot 37 uses a mixed layout at $15:8727.
The first eleven tiles form the hair. The next 32 positions reference
tiles 12–43 explicitly. This skips tile 11, even though the sheet
supplies 44 tiles. The formation preview and both battle close-ups
share this layout.

Of the 847 upload slots, 842 have drawable layouts. Raditz slot 27
points to an empty list. Recoome 28, Burter 26, Jeice 28 and Frieza’s
second form 27 point into the next sheet directory. The builder preserves
all five links. It also preserves Zarbon’s extra layout pointer, which has
no matching upload. The renderer never interprets directory bytes as tiles.

A drawing contains up to four runs. Each run numbers tiles from zero
or names them explicitly. The game writes each run backwards. Command
$81 mirrors tiles, $84 restores their normal orientation and $83 selects
attributes per tile. The four Bubbles layouts on sheet 28 include changes of
orientation within a single drawing. At $14:9F5A, Frieza’s fourth form
uses one tile in all four orientations for slot 30. At $14:9942, his
third-form close-up places 37 uploaded tiles at 78 positions.

Of the 842 layouts, 788 fit their own uploads. The remaining 54 need
tiles beyond the end of that upload. A zero-initialized `PoseBank` stores
one actor’s tiles. Each `upload_pose` replaces the beginning of the bank.
Check `pose_fits(layout,bank.loaded)` before drawing. For previews,
`dbz-formation` accepts the upload order in `--action=slot,slot,...`.
This checks available tile numbers. It does not infer the animation
sequence or validate that the retained artwork belongs to the pose.

The graphics ROM test runs the original layout routine at $05:BF34 and
compares every expanded position, tile index and orientation. It also
runs the tile loader at $05:C029 in directory order and checks both
newly written tiles and the untouched part of each buffer.

At $05:9B91 the game adjusts the drawing origin after positioning a fighter.
`battle_pose_offset` uses the low five bits of the sheet number and the pose
direction. Vertical motion takes priority over horizontal motion. Mirroring
reverses only the horizontal shift. The approach, launch and training jump
renderers use this table for vertical placement. The battle ROM test checks
all 256 pose values, both facings and 64 sheet values, including wraparound
near the origin. The cartridge builder writes the same C tables at $05:9C0B.

Grade-four basic hits can trigger a 97-frame camera dive before the
follow-up. `src/engine/impact.c` selects a view from the current map,
the upper left cell of the player’s 32-pixel square and the attack
action. It reuses the coast drawings for Earth and Namek, with a
separate palette for each planet. The field test checks the full Earth
water sequence against frames 4727–4823 of `tests/follow-up.inputs`
and samples every combination of seven views and three camera paths.
The additional reference captures change the view and camera path
at the start of the animation. Some combinations are test cases only.

After the dive, a heavy hit can send a fighter on either side into the
ground or sea. `src/engine/landing.c` selects the Earth plains or ocean,
one of four landscapes on Namek, or the lawn outside King Kai’s house. The original map page number selects
the terrain on Namek before the engine resolves shared map artwork.
The falling fighter casts a shadow. The first burst of debris is common
to all seven scenes, then the effect expands into a dust cloud or water
spray. The text box uses the target’s name, portrait and rolled damage.

The player and cartridge builder both read `debris_row` for each of the
four stages. The last spray frame uses the second page of the tile
sheet. Its first tile is transparent and the third is solid ink 2.
The graphics test runs the original dispatcher and checks both sides
of every row, including blank cells inside the plume.

A straight dive can lead to a sideways hit against a cliff. Entry three
of the fighter sheet selects the sideways drawing. The camera pans across
two background layers as the fighter moves nine pixels per step. Eleven
boulders break loose in two waves, then ten smaller chips fly behind
the remaining cliff. The battle and training renderers share 15 layouts
in `src/engine/cliff_art.inc`. Each trajectory moves a center point.
The individual pieces retain their offsets from that point. The renderer counts the fighter’s tiles
toward the console limit of 34 sprite strips per scanline.

The portable player skips the black loading intervals between the dive,
landing and follow-up. The extra display frames for larger poses and
the timing of the damage message follow measurements with the recorded
confirm pulses and 37 damage. Other input timings and damage lengths
remain unverified.

On King Kai’s planet, action 8 leads to a spinning dive and a landing
outside the house. Landscape 10 uses 115 foreground tiles and repeats
the upper sky on all four pages. The lawn starts two pixels lower than
the ground on Earth. The dust colors and text speed change earlier.

To reproduce the comparison, set $01E7 to 2 after frame 4291 in
`tests/follow-up.inputs`. Select action 8 at $1D:95CC. The test checks
188 visible frames for Kaiwareman. For Goku, set bit zero of $14C2
and exchange $1402–141F with $1442–145F at the action read. The test
checks 187 frames. For other targets replace the two identity bytes
after frame 4992, using $1441 and $1460 on the enemy side or $1401
and $1420 on the party side. Across the 91 records the full comparison
matched 17,018 enemy and 17,036 party frames. The regression test keeps
11 samples per record on each side. These controlled replays exercise
more fighters than the story places on this planet.

Entry four of each fighter sheet selects the falling drawing. Piccolo
and Nail share the first block, while Appule and Cui share the second.
The 28 drawings cover 91 fighter records, including forms and recolors.
The first camera movement can begin partway down the screen. Its scanline
and the extra frame needed for some poses are stored in `src/engine/landing_art.inc`.

The field test checks all 193 frames of Kaiwareman taking 37 damage
against frames 4855–5047 of the same recording. To check each landscape,
set $01E7 after frame 4291, before the battle loads its graphics. Values
0 and 4 select Earth land and water. Values 1 and 5 select Namek land
and water. For Namek land, set $0D51 to page 0, 21 or 2 for the shore,
hills or rocky terrain. The test checks all 193 visible landing frames
for each of these six settings, ending before the next action.

To check other targets,
change the enemy identity at $1441 and $1460 before frame 4823, keeping
the damage and input timing fixed. Compare from the first visible
coastal frame. The test samples 11 frames per record from these captures.
Some targets occur only in these controlled tests.

When an enemy lands the hit, the fighter drawing flips horizontally,
the shadow stays anchored to the ground and the portrait moves to the
left. The background keeps its orientation. The two sides have different
camera timings, including single scanlines where only part of the scroll
offset has changed. For example, Krillin’s first camera move briefly
shows seven pixels of the adjacent sky page.

To reproduce the reverse shot, start with the six landscape settings
above. At the action selection read from $1D:95AD or $1D:95AE, set bit
zero of $14C2, exchange $1402–141F with $1442–145F and select action 3.
This keeps the two identities and gives Kaiwareman the stats to deal
37 damage to Goku. The test compares 191 frames per landscape. For
the roster comparison on Earth water, replace $1401 and $1420 after
frame 4822. The initial comparison matched all 17,400 frames. The
regression test checks 11 frames for each of the 91 targets.

For cliff hits, use the same four land settings and override the attack
selection read from $1D:95AD or $1D:95AE with action 1. The field test
checks all 188 visible frames per landscape for Kaiwareman and again
for Goku with the side and stat changes above. On the Earth plain,
change $1441 and $1460 for enemy targets or $1401 and $1420 for party
targets after frame 4762. The regression test samples 12 frames per
target, including the moments when fragments cross the screen edge.
The full comparison across 91 records matched 17,381 frames for enemy
targets and 17,413 for party targets.

For a party target the camera pans left and the fighter enters from
the right. The renderer reverses the cliff face and the motion and
orientation of each fragment. The landscape retains its orientation,
and the camera shake follows the same direction on both sides. The
battle test boosts Kaiwareman’s power for two seeds to exercise both
the cliff and water sequences without changing the game’s roster.

The portable player selects a basic attack before the animation begins.
The cartridge samples the first stream again for the dive at contact.
This difference can change the spin direction. Special attack overrides
remain incomplete.

The portable host normally takes one wait sample per field update.
During Redraw in the field menu, the cartridge advances the first random
stream 22,775 times and the second 45,550 times over 96 updates. These
counts were stable across six confirmation timings at Kame House.
The C player batches the extra waits immediately before drawing the
five cards. The suit calculation uses the menu clock, which advances
from 2 to 98 while the map clock is paused. The quick-use shortcut and
battle menu have separate timing.
It accounts separately for the airborne Earth encounter transition
described under [First flight from Kame House](#first-flight-from-kame-house).
Outside King Kai’s gravity lesson it draws effect and reaction
samples in a fixed order and supplies zero animation waits at
the next deal. These
choices allow interactive play before the animation timeline is
recovered. They can change encounters, damage and cards compared with
an original session.

### Standing battle scenery

The field player selects the standing background when a fight starts.
Flying uses the Earth or Namek sky. On the ground the gravity room takes
priority, followed by a scripted scene and finally the current map.
The cave uses the map's outdoor palette. The player caches the empty
scene and draws shadows and enemies during the reveal so defeated
fighters leave no marks on the ground. The separate attack animations
use their own landscapes.

The graphics test checks the map and palette selectors at $06:EB52
and $06:EAD4 across 48 maps, eight script settings and four combinations
of flight and gravity flags. For the image checks, a Rev 1 replay of
`technique.inputs` switches to group 17 at frame 3348. Each of seven
controlled scenes is compared against the visible playfield from
frame 3910, scanlines 1 through 175. These comparisons cover the scenery
and all five enemies. The command panel and the route leading to each
scene are outside those image checks.

[battle_screen.c](../src/engine/battle_screen.c) draws the sky, cards
and the shared font without a ROM. The [font](../src/engine/font_tiles.inc)
and [scenery](../src/engine/sky_tiles.inc) store indexed pixel rows in
eight-tile strips. The sky map retains all 32 rows, including the lower
rows that the command panel normally covers. The formation viewer's
`--battle` option combines the first 22 rows with an opening hand dealt
from the new game's random seeds. The hand occupies the lower 48 lines.

The Earth sky uses 439 tiles at $09:83FA, the map at $0A:E1D0 and
palettes at $08:DF84. The first 22 rows and the first card's 24 tile
words have independent hashes from video memory at frame 4080 of
`victory.inputs`. Rank and suit tiles come from the tables beginning
at $02:DC62. The compact menu uses English labels and a new layout.
The tests check a flight into combat, a change of selection, an undo,
a manual victory for seven experience points and a return to the same
coordinates. Another 512 encounters cover eight Earth formations and
64 seed pairs per formation, including automatic commands, both escape
outcomes and enemy retreats.

## Actor drawing

`draw_actors` visits eight slots in order and appends visible sprites. Shared
palette mode makes later actors replace the same palette. This remains true
even if the sprite list is full. Negative X coordinates are valid. The original
stores the sign separately in the sprite high table.

The engine in [cast.c](../src/engine/cast.c) resolves the 16 screen
poses from the same library as the field characters. The 152 palette selections come from the speaker table
in `src/engine/portraits.c`. The three palette bases at $02:A284,
$02:A356 and $02:A398 overlap. The opening uses index $83 from the first
base. Treating the second base as the end of the first list skips that actor.

`tests/test_actor_rom.c` starts the interpreter at $00:98D5 and runs through
the long return, including palette selection, palette copy, pose lookup and
sprite placement. It compares the following outputs with the portable function.

- All eight 16-color palettes and the wrapping update counter
- The final sprite count and each newly appended sprite's coordinates,
  tile, attributes and size

The test runs 4,096 deterministic combinations, an opening-specific case
and rejection checks for unsupported indices. It does not compare scratch
registers, unused sprite bytes or timing. The existing instruction tests
cover the timing-sensitive implementation separately.

Desktop `--verify` also predicts those outputs on entry and compares them
at $00:990E, immediately before the return. The report fields are
`actor_checks` for completed comparisons, `actor_occupied` for supported
entries with at least one occupied slot, and `actor_skipped` for unsupported
inputs or memory mappings. A mismatch fails the replay. Skips are counted
separately. The opening regression requires zero skips.

The 5,700-frame `tests/flight-event.inputs` replay on Japanese Rev 1 matched
state, audio and video. It completed 3,644 actor comparisons, including
573 occupied calls, plus 2,452 world actor and 2,452 animated character
comparisons. It also compared 833 world object scans and 834 character
scans. All five skip counts were zero. The manifest for `flight_equivalence` checks these counts.

## World rendering

`draw_world` handles 32 six-byte world records after the adapter decodes
them into positions and poses. The pose lookup uses 31 entries beginning
at $02:802E. Index 31 points outside the observed pose list, so it is
reported as unsupported. The largest supported pose has 60 parts.

The standard pass discards origins outside the interval 0 through 254 on
either axis relative to the camera. When bit 7 of $01E7 is set, the second
pass instead clips individual parts against a caller-supplied bottom edge.
The field player selects this mode for interior maps and uses a lower
boundary of 240. The cave replay loads a save with the capsule at
(344, 600) four pixels beyond the left edge, checks the visible part,
walks back into view and opens the four-row menu. It compares 869
consecutive frames starting at Continue.

Coordinates wrap at 65,536. The portable tests compare 2,048 generated world
scenes against the original interpreter. A further 128 cases compare the
timed adapter with the CPU state and ordered bus accesses after every step.

## Animated characters

The world also has 16 seven-byte records beginning at $1180. In the
portable renderer each active `Walker` supplies its position, pose list,
base frame and a flag that can freeze the animation. The [frame lists](../src/engine/pose_lists.inc)
cover 58 types and 197 frame references. The last four references
of type 57 overlap player set zero. They are retained for compatibility
with the existing renderer. Unsupported types and
visible out-of-range frames count as skipped checks.

`draw_walkers` alternates poses every 16 ticks. Base frames 6 and higher
mirror each part around the anchor, including an eight-pixel correction
for the tile width. The portable renderer shares the existing sprite list
and clipping limits. Tests cover 4,096 layouts plus 256 comparisons of the
timed host with the original instructions and bus operations.

The field renderer appends foreground sprites after walkers. The
[overlay lists](../src/engine/cast.c) place 15 sites on nine maps.
Map 0 uses both shapes. The cave at (856, 852) draws six mirrored
parts from the second sheet. The site at (800, 792) uses the shared
two-part shadow on the first sheet. These sprites have no collision
bounds. The ROM test checks the slot loader at $03:99B3 and drawing at
$03:994C, including clipping near all four edges. A separate Continue
test compares 798 frames with the Earth cave in view after loading.

The first three player kinds have separate 26-entry pose lists. The
field player uses the first 25 frames. Kinds 3 through 22 use the same
starting pointers as the corresponding walker types. The ROM test
compares all 575 combinations accepted by `load_player_poses`, including
the order, offsets, tile numbers and attributes of every sprite part.
The [pose library](../src/engine/actor_poses.inc) names each shared pose
after its first use. Two frames use scenery poses 22 and 28 directly.

## Loading buildings and characters

The engine keeps 231 building and scenery records in
[`scenery_data.inc`](../src/engine/scenery_data.inc). To relocate a
building, edit its center and outdoor return map, then check the scene
lists for both maps. The usual exit is 16 pixels south of the center.
The first 160 IDs are buildings. Each kind selects collision bounds,
a room layout and a [sprite pose](../src/engine/scenery_poses.inc).
For example, building 8 uses kind 2 at (660, 356) on map zero.
Its room layout is shared with the card shop at building 7.

Use `load_field_objects` with a field map index or `load_room_objects`
with the building ID and the 32 flag bytes starting at $0170. The
outdoor object lists at $02:E4C8 refer to five-byte records at $02:E629.
The game can change kind 15 to kind 16 or clear its slot when a story
flag is set. Characters use separate lists and close gaps when hidden.
Room occupants depend on the building even when multiple buildings use
the same floor plan.

The [resident tables](../src/engine/residents.inc) contain 72 outdoor
and 43 indoor character records. Each has a walker kind, a position,
a visibility flag and a starting frame. Use `map_resident_list` or
`room_resident_list` to find the ordered group of characters. Room lists
are indexed by building ID. The cartridge reads the final 11 outdoor
event pairs from the following routine. Their values are preserved in
the engine, with only the preceding 61 pairs emitted as event data.

To preview a single building without a ROM, pass `--building 8` followed
by a new PPM path to `dbz-overworld`. The tool loads the return map's
sprite set first, then applies the interior set. It draws the first
frame with all story flags clear and the player omitted. Scripted
entrances and later changes can produce a different scene.

The resulting `FieldObjects` supplies positions, bounds and interactions
to `tick_field`. Pass it to `draw_field_objects` with the loaded actor
assets, current view and animation tick. The renderer appends scenery
and animated characters to a single sprite list in ROM drawing order.
This covers their initial placement. Subsequent scripts can move actors
and change their animation.

The CPU test compares all 48 field maps and 160 buildings with each
of the first 32 flags set individually, all flags clear and all flags
set. It checks 7,072 populations and compares the sprite lists for two
animation phases with all flags clear and all flags set, giving 832
frame comparisons. The portable route test walks four pixels down and
28 right from the opening position, faces up, uses the action button,
enters building 0, draws the interior with its three occupants, selects
dialogue and calls the ordinary return routine directly.

## Story events

The story program links field interactions to dialogue, movement, battles
and scene changes. It is separate from the 368 dialogue scripts. The
83 event entries in `src/story_assets.c` index the commands in
`src/engine/story_commands.inc`. Several entries share a starting
point. Branches refer to command indices. The cartridge builder in
`cartridge/story.c` computes instruction lengths before writing branch
destinations, the event directory at $06:D109 and 16 movement paths.

The field player follows event 74 when the player accepts the trap in
the Earth cave. The search chooses the damage once. Four sparks animate
for 128 ticks, then script 300 displays the amount. Event 70 applies
that same amount and calls script 294 for each fallen hero. The ROM
checks for defeat when it opens that message ($03:C955). If everyone
survives, the event ends without checking battle loss conditions. The
ROM comparison checks the final outcome across 6,144 combinations of
location, enemy group and party state. The player restarts on defeat. Flag 6 prevents a second hit on a repeat search.

Six Namek chest placements use event 71. Map 10 has objects 195, 198
and 201. Maps 12 and 26 share object 204, and map 15 has object 208.
Script 61 passes the selected slot and a single damage roll to the event.
The burst plays field cue 14 every eight ticks for 128 ticks. The mix
approximates the original slide and noise. The chest disappears before
script 295 reports the damage. Event 70 then applies that roll (10–50 HP)
to the party. The tests load each map beside its chest and check the
animation, sound count and damage, including a fallen companion, defeat
and returning to a spent trap.

The stream contains 1,389 commands, including 177 dialogue calls.
Every command has a named operation. The tests reject any generic `STORY_SCENE`
request in Rev 1. A host still has to play each cue and handle audio,
timing and transitions. The explicit phase clear in event 17 decodes as a no-op
because the original dispatcher at $03:ACD7 clears the phase on every
completed command. Unrecognized instructions in a new program still
stop at `STORY_UNKNOWN`.

The cartridge assembles the dispatcher and its 51 table entries at
$03:AC0B–B587. The table has repeated entries for unused commands and
event initialization. The C engine uses named operations. For example,
the cartridge uses the same write command for several different story
changes. The C program distinguishes them when it loads the script.

### Running an event

Load `StoryAssets` and keep it alive while using the borrowed
`story_program`. A new story can instead supply its own array of
`StoryCommand` and an array of entry indices. See `test_story` in
`tests/test_rules.c` for a ROM-independent example.

1. Pass the event number to `begin_story`. Keep the same 32 story
   flag bytes used for field object placement.
2. Call `step_story` for one command. It handles flag tests and changes,
   jumps, two independent return slots, event transfers and text inserts.
   An unsupported command leaves the cursor in place. Check `ended`
   after each successful step.
3. Run host cues before advancing. A dialogue cue's `value` selects
   the script. The first insert supplies the offer for card awards.
   Pass facing, frame and removal cues to `apply_story_actor`. Pass
   recruitment, training, removal, restoration and party order cues to
   `apply_story_party`, along with the game's party count. This count
   can differ from occupied slots. Removing growth path 12 leaves it
   unchanged.
4. Start a pending battle with `begin_story_encounter`. The regular
   command supplies a group and variant. The training command uses the
   existing selection, which the host must supply for a dynamic opponent.
   The cursor pauses until `resolve_story_battle` receives a result.
   Victory takes the target branch. Other results fall through. A failed
   Run leaves the battle active. The host handles game over.

Use `begin_side_event` with an initialized cursor when a field action
interrupts the current script. Events 27, 72, 75 and 79 can end with
`STORY_END_SIDE_EVENT`. This restores the saved event and command index,
clears the battle restrictions and ends playback. It does not immediately
execute the saved command. Only one interrupted event is stored.

Event 75 starts a battle using the current opponent group. Set the group
on the side event cursor before entering combat. `STORY_SIDE_BATTLE`
keeps the opening suppressed and changes the escape rule to guaranteed.
Call `prepare_side_battle` with the alternate portrait setting to choose
variant 0 or 4. The host plays music 132 and starts the transition to
state 2. After either battle result, call `resolve_story_battle` and
`apply_story_view` to resume the event and clear travel mode.

### Movement timers

A path segment loads its duration on one update, then decrements it on
each subsequent update. The player stops when the counter reaches zero.
An actor takes that last step. For new paths, use durations from 1 to
241 for actors. Longer byte values end an actor segment without moving.
The player can use 256 ticks, encoded as zero. The ROM test exercises
all 256 initial timer values in each direction for both types of movement,
in addition to following the shipped paths.

### Battle roster changes

In event 17, supply the incoming team and count in `StoryRoster`.
Call `swap_story_roster` with saved powers when flag 5 is set, otherwise
pass NULL for powers. The routine restores base forms and saves every
occupied fighter by growth path. It copies living teammates in order
to the departing side. A living Goku takes the incoming side alone.
The two parties retain separate counts. The ROM test compares the
rosters, saved heroes and return positions for 512 input combinations.

Event 52 calls `prepare_solo_battle` before starting group 87. It saves
the active party without replacing the marching order, then creates
the fixed-stat fighter on path 8 using experience row 36. Start the
fight with `begin_story_encounter`. Once the host transition finishes,
`finish_solo_battle` resumes playback, positions the player at (640, 1144)
and sets field stage 3.

Event 64 switches to group 86. Pass the previously stored ally order
to `prepare_reinforcements` and the prior opponent to
`begin_reinforced_encounter`. The leader goes first. The game records
the returning fighters' base powers, resets the opponent to type 56 and
carries over both current and maximum HP. The original saves five enemy
records at $7E:2B00. The reunion code at $03:C7D1 initializes Frieza
again and reads only two words from that buffer, at offsets 3 and 10.
Ki and maximum Ki come from the new opponent. The opening deal counts
as round one. Use `apply_appearance` to
restore the player graphics override. The host still controls transition
timing. The route tests enter both command menus and supply the battle
results. They do not replay these fights from reset.

Event 56 calls `regroup_piccolo` after the ordinary battle return.
Pass the saved companion order without Piccolo. The party heals, puts
Piccolo first and updates the active leader's power using the eight
rows at $03:C5BA. The saved record retains its earlier power. Custom
levels outside 33–40 are rejected because the next bytes are executable
code. The comparison covers all eight rows with zero to seven companions.

### Who must survive a battle

At $05:9FA8 the cartridge checks for defeat before counting the
surviving enemies. The field player selects a rule when it starts a
battle. A building uses its outside map. The low five bits select one
of 32 entries, so outdoor maps 32 through 47 reuse the first 16.
The engine checks the same roster identities for combat and field
damage. A costume change preserves the fighter’s identity.

| Map or fight | What ends the fight in defeat |
| --- | --- |
| 0 and 2 | Goku or Piccolo falls. Goku can sacrifice himself if Raditz is already down. |
| 5 and 16 | Goku or Gohan falls |
| 8–13, 15, 17, 26 and 27 | Gohan falls |
| 20 and 21 | Goku falls |
| 22 | Gohan or Piccolo falls |
| 23 | Piccolo falls |
| 24 | Gohan falls with Goku absent or down |
| 25 | Both Goku and Gohan are down |
| Group 38 | Gohan falls or either opponent with identity 35 or 36 is lost |
| Other entries | No living hero has a committed command, including commands already spent |

A complete party wipe also ends combat. Group 38 takes precedence over
the map. The CPU comparison runs 128 combinations for each of 48 map
IDs and 160 buildings, checking the battle result byte at $15FA. A
separate player test gives Piccolo one HP and follows the same knockout
in the trainer’s room, Earth cave, eastern Namek and final area.

### Damage on the field

Events 70 and 71 use `field_loss_rule` with an outdoor map or indoor
building and the current battle group. Group 38 has a separate check
for enemy identities 35 and 36. On maps with the ready-hero rule, a
living fighter must also have a committed action. Pass the current round
to `begin_field_damage` along with the damage amount. A null round
means no committed actions.

Damage below the six-HP survival threshold knocks out ordinary heroes.
Path 11 keeps at least six HP and path 12 is exempt. When
`tick_field_damage` returns true, open message 294 with the current
name insert and check `gameOver` for the defeat transition. Supply
the dialogue busy state on subsequent ticks. After all messages the
engine saves fallen members and closes their gaps in the party.
The same C function, `remove_fallen_heroes`, runs on the return from
ordinary battles. It preserves preexisting empty slots and the order of
survivors. The battle test compares all 19,683 arrangements of empty,
surviving and fallen party slots against $03:EF29, including the saved
records by growth path. Piccolo sparring uses a temporary battle roster
and skips this cleanup.
The ROM test exercises 32 outdoor maps and 160 buildings across 32
combinations of party state, opponents and actions per location.

### Story conditions

Keep the same `DialogueState` and 32 flag bytes across visits. Pass
`STORY_RECORD_MAP`, `STORY_CHECK_MEMBER`, `STORY_COUNT_WIN`,
`STORY_TRADE_PAIR`, `STORY_REMOVE_DRAGON_BALLS` and `STORY_CHECK_CARD`
to `apply_story_condition` before the next branch. Supply the current
roster and inventory through the borrowed pointers. For the Dragon Ball
removal scene set `battleRound` to the saved round counter.

Events 33 through 39 retain three map IDs and clear a duplicate after
updating the flags. Visiting maps 36, 38 and 41 in any order within
three visits sets flags 0 and 158. Event 65 consumes one copy each of
cards 16 and 17 when both are present. A missing card leaves the other
in place. The party checks distinguish an occupied slot from a living hero.

For events 67 and 76, start each series with zero `trainingWins`. Call
`prepare_timed_training` for the setup cue. It selects group 26, variant
1 and the dialogue inserts. The host receives the music and a round
limit of 10, 6 or 3 depending on wins. The route tests supply a loss
and three victories for each event. The CPU tests compare the setup
and win conditions separately. The timed fights still need a full replay.

The CPU comparisons check every entry and command fetch, both outcomes
of the 93 flag branches and 36 battle branches, dialogue calls, delays,
text inserts, jumps, calls and returns. They check scene 18 at $03:BA71,
the battle transition request and the Run decision at $01:AD04 in
isolation. A full timed story replay still needs the intervening scene
and animation work.

The room-entry routine at $03:F7A4 checks building 4 for flag 3 and
building 9 for flag 0. The CPU test compares all 160 buildings and 16
combinations of the low flags. The standalone Earth player runs the
first event on entering building 4. Building 9 belongs to a later map.

In the Mr. Popo rescue, event 0 calls dialogue 24, sets flag 3 and
requests scene 18. That scene blocks escape and suppresses the opening
based on relative power. The route test checks that Run weakens the
hand without taking a random sample or ending group 8's battle. A
separate injected non-win result exercises the script's flag cleanup.
A level-five party wins the fight, keeps flag 3 and receives card 26
through dialogue 25. The standalone field test enters from the map,
steps through four dialogue pages, two delays, a sprite fade and the
15-pixel step back. It wins the battle with Auto, checks the reward
both with space and with a full bag, then re-enters to check that
only Popo remains. The battle transition still cuts directly to the
command panel.

On map 2, contact with the walker at (640, 292) starts event 3.
The standalone field test walks south from the northern entrance.
Script 103 leads into formation 14, the 80 HP impostor. After victory
the player sees three sprite fades and script 104. The replacement
walker inherits the same position and identity. Flag 10 prevents
the encounter after the player walks out and returns. This route
also exercises the card menu while a story command awaits battle.
The Gohan story card remains locked.

On map 5, the tests start events 5, 7 and 8 with the player next to
each speaker. The last pair turns together. The scripts remove four
walkers, set flags 16–19 and recruit paths 3, 5, 4 and 6 at level 8.
Reloading the map checks that the four original walkers stay hidden.
The standalone route also uses scripts 108–111 to start events 6–9
by speaking to each fighter. Krillin joins alone. Yamcha brings
card 4. Talking to either Tien or Chiaotzu gives cards 7 and 22 and
recruits both. The test positions the player near each speaker, walks
up, confirms the dialogue, reloads the walkers and checks that the
remaining conversations still work. It opens the bag, starts group
18 with fixed random seeds, selects Chiaotzu, backs out and uses Auto
to defeat a Saibaman. This is a battle fixture, independent of the
map’s random encounter timing.

Scene 56 trains the first occupied slot matching the selected growth
path. The original loop at $03:851B adds the script amount plus one
level, limited by the path's cap. Scene 90 saves occupied slots before
removing the first living match and closing the gap. Saving slot order
alone records living heroes without overwriting the saved stats.

### Battle introductions

Call `select_battle_intro` with the story cursor and the current heroes.
Pass a null cursor for an ordinary encounter. The result describes the
window, script and whether the introduction holds, advances, restarts
at step one or skips ahead. The original dispatch table at $03:DAB0
has 80 entries. Events 80–82 have no entries and are rejected here.

The comparison runs 11,520 cases at $01:ABDD. It checks the selected
script, progression, window request, animation and first name insert.
Event 54 looks for a living hero on path 7. Event 63 checks occupied
slots for path 11 even when the hero has fallen. The event 17 route
runs 128 initial flag combinations with victories supplied at the battle
boundary. It reaches stages 1, 2, 3, 4, 5, 8 and 10. Separate tests cover
the timed interludes and changes to flags during combat.

### Gravity training

Keep a `GravityLog` and the same 32 flag bytes across visits to event
69. After script 293 confirms the multiplier, pass it to `select_gravity`
before starting the training battle. Settings 10× through 100× select
groups 91 through 100. Call `record_gravity_win` only on the win cue.
The script sets the goal at five wins for the first phase and ten for
the second. It tracks the total in flag byte 16 and wins by multiplier
in the log. On the reward cue, `award_gravity_training` uses the ten
experience values at $03:CDB1, updates the leader and supplies the two
digits of the resulting level.

CPU tests check the tally and reward for 12 win distributions at each
of 47 starting levels. The event route exercises one loss and ten wins,
one per setting, for 6,320 experience. It supplies battle results and
the phase change between wins five and six. Separate tests compare
the health gate in events 67 and 76 at 1,031 maximum HP values. The
tests check the cutoff and one HP above it, including the wrap at
2,560 maximum HP. The timed bouts use 10, 6 and 3 rounds. The cartridge
build takes those limits directly from `training_round_limits` at
$03:CC5C. Event 69’s remaining count is checked from zero to ten wins.

### Event 22 chase

The map 9 village triggers on foot at 808 ≤ x < 960 and 256 ≤ y < 400
while flag 7 is clear. The tests compare 1,536 combinations of flags
and boundary positions with $03:F3A1, including the later event 25
and 26 requests and the repeating signal outside the ship area. The
player dispatches all three events. The signal has no audio yet.

The player recruits Dende and moves Cargo behind him if there is
space. A Rev 1 check with all nine slots occupied showed Dende in
slot zero, Cargo still last and the party counter at nine. The field
test covers this case and the shorter party. Scripts 99 and 100
show Frieza between his guards, followed by 346 and 347 at the ship.
The village and the Ginyu Force group pose share a 201-tile sheet.
The village map reflects tiles on the guards. Frieza’s pod uses two
sprite groups and moves vertically every eight ticks. The first
portrait pauses that motion for two updates. The test
`village_equivalence` compares 134 frames of scene 10 from fade-in
through the first prompt, including accelerated text and a full hover
cycle. Later dialogue timing, the blast, the flight and the exact ship
backdrop remain incomplete.

The story calls routine 88 after message 347. For `STORY_CHASE`,
`dodoria_chase` supplies the sprite layouts, attack patterns, motion
offsets and panel. Start with `begin_chase` and supply held directions
to `tick_chase` for 3,543 frames. The player enters from the right on
frame 64 and takes control on frame 384. From frame 448 the opponent
tracks the player's height every fourth frame and charges one shot at
a time. The shot moves before the player does. The opponent retreats
on frame 3,400. The final 16 frames use the exit animation clock.

The attack selector at $00:C1EA indexes beyond the 20 nominal entries
in the last two bands. The asset loader preserves the eight following
bytes as data. The portable loop emits sprite pieces, two scrolling
offsets, a tile panel, brightness and sound requests.
The player draws two layers from five map sections, with the near
shore moving three pixels and the sky two pixels each frame. Both
use four-color tiles. The field test compares RGB hashes on updates
129, 229, 329 and 429 against Rev 1 at 256 by 240. The cartridge
builder compresses the same tiles and maps. Sound is still pending.

Call `finish_chase` once on return. With no hits, flag 19 selects
message 348. Otherwise message 349 follows and each living hero loses
at least one HP per hit, with six HP as the lower bound. The exemption
check at $03:CF26 uses total damage as an offset from the first hero's
path field. The default lookup resolves known roster fields and treats
unmodeled bytes as zero. A host can provide `ChaseExemption` to account
for other data. Both outcomes set flag 153 and return to (2688, 2680).
The cue's detail requests music 132 and its value requests transition 128.

Seven runs compare 24,801 updates against the original loop starting
at $00:C120. The test supplies the frame counter and controller input
and compares sprite lists, panel tiles, scroll, brightness, sound cues,
hits and the random stream. A further 4,096 cases check the party and
map return at $03:CED8. The field test walks through the village boundary,
plays the entire chase and checks both dialogue branches, the card
reward, HP and landing position with the first random seed set to
zero. No input gives 23 hits. Holding right while alternating up and
down every 180 frames, starting 111 frames into the first up interval,
avoids all hits for this seed.

### Story effects and healing

In event 18, `tick_diagonal_pass` sends scenery sprite 22 across the
screen twice. Each pass takes 67 movement ticks after its sound cue.
The two passes start 32 pixels apart on both axes. The sprite disappears
on the last movement tick and the player faces right one tick after
the second pass. The tests compare both positions and the sprite list
at two camera locations against $03:BA7C and $03:B625.

Each pass starts field sound 16. The second pass restarts the sound
68 frames after the first. Both voices slide down in pitch with different
vibrato rates. The second voice rests for the final two ticks. The C
mixer combines their pan levels into mono and approximates vibrato at
75 ticks per second. The tests check both triggers, duration and audible
output. They do not establish sample accuracy.

Event 27 starts on contact with surface $40 indoors. Script 212
asks whether to use the machine. Declining turns the player south.
Accepting follows path 5 and lowers the platform from Y 48 to 88.
After 65 ticks the room fades out. The machine heals living party
members when the fade finishes, waits another 65 ticks, then returns
the platform to Y 48 and the player to (128, 168) for the fade-in.

`advance_machine` runs the ordinary speed-one fade clock. The CPU test
compares brightness, sound requests, positions and each hero’s HP and Ki
with $00:83CC and $03:BDFF. A second run supplies variable fade waits
to `tick_healing_scene` and checks a low-byte wrap. Field tests load
the outdoor doorway for each of the 31 placed machines, enter, decline,
accept and walk back outside. Map 16 omits building record 116.

The medical machine and gravity reward use field sound 17. The portable
mixer uses the two original voices with approximate tremolo. Script 341
waits 97 ticks before stopping the motor and showing Goku’s last line.
The cave switches loop the noise pattern from sound 18 until scripts
224 and 225 stop it and resume the dialogue. The effect mix is approximate.
The route tests preserve the random streams across the extra pages and
motor delay to replay fixed battle commands. In play the streams advance
throughout the sequence.

Event 51 uses `load_story_enemy` to prepare the standing art for enemy
type 5 outside combat. It reuses the battle graphics decoder and shape
table. Tests compare the tiles, colors and sprite pieces to $03:C232.

### Scripted movement

Event 63 computes its path from the current position. Pass the
`STORY_WALK_TO_POINT` destination to `approach_path` and call
`tick_approach` until the player stops. Each axis takes whole steps
of four pixels, first toward X 2176 and then toward Y 2688. Any
remainder stays in the final position. The player faces up and leaves
travel mode. Tests compare both directions against $03:C727, including
a horizontal leg longer than 255 ticks.

The 16 paths at $06:DFAE each contain up to five segments. For
`STORY_WALK` or `STORY_WALK_WITH_SCROLL`, use `value` as the path number.
Initialize `StoryWalk.motion` with the current position and facing.
Set `follow` for the scrolling cue. A camera lock changes the next
scrolling walk into a fixed-camera walk when the cursor emits the cue.
Call `tick_story_walk` until `motion.done`. Supply the camera and map for
scrolling walks. The camera follows the position before the player moves
and can catch up on the last update when the player stops. The return
state includes the current pose and any row or column refresh.

For `STORY_MOVE_ACTOR`, `value` selects the actor and `detail` the path.
A scene actor takes one more step than a player. The CPU comparisons
cover all 16 paths for both kinds of movement, including the camera,
tile refresh choice and player poses for scrolling walks.

Scenes 9 and 10 use the flight animation directly. Start with
`begin_story_flight` and call `tick_story_flight` each frame while
`animating` is true. Scripted takeoff finishes in moving flight. The
tests run event 53 from a fixed position through takeoff, a 192-pixel
upward flight on path 12 and landing. Individual command comparisons
check the animation against the original routines with both frame
parities at the start.

### Field changes and sprite sets

Pass view commands to `apply_story_view` with the dialogue state.
The save and restore commands share the arrival and camera positions
used by dialogue. Both map changes in event 52 specify the camera's
upper left corner. The arrival point is 128 pixels right and 120 pixels
down. Loading the new map remains a host operation.

Event 42 uses `begin_room_ascent` followed by `tick_room_ascent`.
Only the sprite rises. When the tick returns true, start the transition
into room 50 and wait for it to finish. In event 46, call
`lock_story_arrival` when the transition signals readiness. The camera
sits 128 pixels above and left of the arrival point on map 16.

Event 72 starts a transition to state 5 indoors or 0 outside. Call
`restore_field_map` after it finishes. Maps 8, 12, 15, 19, 26 and 34
use the saved map with a fixed landing point. Other maps in the range
32–47 return to the previous map. The ROM test checks all 48 maps with
two saved destinations, both camera reset settings and both indoor states.
Event 77 uses `choose_story_room`. On the left it saves the room number
and ends the event with a transition into building 127. On the right it
moves the player down two pixels and clears flag 23 before testing it.
The field player starts this event on surface 45 in room 63. The left
door leads to the medical machine in room 55. The right door displays
script 342 (door out of order). Rev 1 blocks normal entry to type 10
buildings at $03:96EF. The route test checks that restriction at building
133 on map 24, then loads the interior directly to exercise both doors.

Event 23 refreshes characters inside a building. Event 18 refreshes
outdoor characters and reloads the eight sprite palettes. Call
`refresh_walkers` with a building ID indoors or -1 outside. Scenery
changes survive the refresh. Use `load_field_palettes` for event 18
to preserve sprite tiles. Event 48 calls `check_story_survivors` first.
A living second enemy clears flag 29. Otherwise a living third enemy
clears flag 28. Refresh outdoor characters only if the check returns true.

In events 2 and 15, `STORY_SHOW_ENEMIES` makes the enemy display visible
through `apply_story_view`. The host must also upload 2,048 bytes of
prepared enemy graphics. The ROM test checks the queued transfer.

For `STORY_CENTER_RETURN_VIEW`, call `center_return_view` with the
player position. This computes a new camera position even if the player
has moved away from the screen center. `capture_story_view` preserves
the current camera instead. Both use 16-bit coordinates. For the
`STORY_STAGE_PAIR` cue in event 52, call both `apply_story_view` and
`apply_cast_command`. The first sets the return position and travel
mode. The second places the two characters in slots zero and one.

For a scene transition, `value` selects the next state. A nonzero
`detail` supplies the transition effect for phase three. The host
still performs the transition.

Events 43 and 44 select building 63. Pass both building cues to
`apply_story_view`, even when the exit cue ends the event. Entry sets
the indoor flag. Exit requests the return transition and sets contact
kind 3. The indoor flag stays set until the host changes rooms.

Use `apply_appearance` for changes to the player and field graphics.
`select_field_appearance` chooses the active sets using the map, building,
current event and player override. Event 72 uses ordinary travel rules.
`load_field_sprites` applies the player set followed by the field set,
preserving untouched tiles. Each [transfer](../src/engine/field_sets.inc)
selects a sheet, destination tile, first source tile and tile count.
The last five transfers use part of a larger sheet. Edit the 38 source
sheets in [field_tiles.inc](../src/engine/field_tiles.inc). The field
supplies the first four palettes and the player supplies the last four
from [field_colors.inc](../src/engine/field_colors.inc). All 24 sets
are available without a ROM.

Tests compare 3,328 selections across 48 maps and 160 buildings. They
also run the original graphics transfers and palette copies for all 24
sets and compare the resulting 16 KiB of sprite tiles and 128 colors.
The Earth building preview uses this loader and keeps its original
image checksum.

### Scene characters and fades

Event 46 starts with `begin_fly_in`, which consumes the first copy of
support card 19 if present. On each `tick_fly_in`, pass the field frame
so the two flashing actors use the original visibility cadence. Both
use the primary sprite tiles. The leader moves left, pauses and drops
into place. Later in the same event, `begin_group_descent` places five
actors above map 16. The center actor reaches the arrival point after
96 updates. Start transition 8 when `waiting` becomes true. Pass the
readiness signal to `tick_group_descent` to remove the actors and end
the event.

Event 52 uses `begin_scatter` to save the camera position. For the first
64 updates `tick_scatter` shifts the view by one pixel and requests
sound 18 every fourth field frame. It restores the original position,
requests a sound reset and sends four sprites diagonally outward over
16 updates. The last update removes only those four actors.

On Earth, the map handler at $03:F212 checks whether Mr. Popo has
been rescued (flag 3) and the approach has not occurred (flag 11).
`raditz_approaches` then checks the first available fighter on each
growth path. Goku at level 5 or Piccolo at level 4 is sufficient.
The CPU test covers 4,096 combinations of levels, flags, slot order
and availability. For an absent fighter it uses zero in the byte
immediately after the roster that the cartridge consults on a miss.
The field player checks this condition on foot on Earth. Direct
contact starts event 1. Event 2 starts with the warning in script
167 and uses a different introduction to the same group 5 battle.

Event 2 prepares a pair of screen actors with `load_opening_pair`.
Call `load_screen_tiles` on each of the first two updates and
`tick_screen_separation` on all 94 updates. Slots 1 and 2 become
visible together and cross the screen at one pixel per update for
80 updates, then four pixels per update for 12. The host resumes
phase 2. After the fade and enemy display, `STORY_REJOIN_OPENING`
selects the same command as a victory in event 1. Apply the return
view, face up, reset the menu and return to field phase 2.

The standalone player uses script 96 for direct contact and 168 for
the alternate arrival. It uses the battle sky as a provisional backdrop
and applies the fade masks to the standing enemy. Event 1 explicitly
blocks escape. The player also blocks escape on the alternate route
pending a timed comparison of its battle setup. The field tests give
each hero 2,400 XP, check both introductions, win through Auto or
manual commands, then follow the shared sprite fade and removal.

### Raditz round dialogue

Manual card selection in event 1 calls `raditz_round_dialogue` before
the first attack. With Raditz free, rounds zero and one use scripts 97
and 98. After Goku grabs him, script 166 requires a living Piccolo with
move index 4 (Special Beam Cannon). Auto bypasses this command path.
The last card finishes sliding before the first page opens. The
conversation ends with the story battle action and the next confirmation
starts combat with the selected cards.

The graphics test compares the selector against $03:DCB2 in 1,620
cases. The field test renders all 13 pages across the three scripts
and checks that the encounter stays unchanged through the last page.
It restores the random streams after reading to replay the same attacks.

### From Raditz to Gohan

Story command 41 at $03:B45D requests a scene. In event 1 it starts
scene 1. The ROM trace began at the scene request using an Earth
field save and repeated confirm input. The scene player first runs
narration 0, then alternates the following scenes and narrations.

| Scene | Dialogue scripts or battle messages | Following narration script |
| --- | --- | --- |
| Before scene 1 | — | 112 |
| Piccolo takes Gohan | 71, 72, 73 | 113 |
| Vegeta and Nappa in space | 87 | 114 |
| Gohan in the wilderness | 74, 75 | 115 |
| Kami and Mr. Popo | Bank 1 messages 158 through 161 | 116 |

The cartridge reads five tables at $04:D937. The CPU comparison
checks all 32 entries for script, mode, scene, map and event, including
values that keep the old destination. The C player uses entries 0
through 7, 9 and 10. All four scenes above now animate in the C player.

With a local Rev 1 image, `raditz_chapters_equivalence` compares all
12,218 frames from the opening fade of narration 112 through the
knockout and party update in the sparring battle. It runs the five narration cards
and four scenes in one session, pressing confirm every 110 frames
from frame 1300 until the cave loads. The scene clock continues through fades and
pauses during loading. Its phase affects the stars, the spacing between
the pods and the timing of the dialogue prompts. The pod scene reads
the controller on the current frame. The field scenes use the input
latched on the preceding frame.

Scene 1 follows the Raditz battle. Piccolo walks over to Gohan,
lifts him and flies east. Gohan moves with Piccolo while the others
stay on the ground. The shadow height changes with the terrain under
the flight path. The scene shares its portrait timing and takeoff code
with scene 3. With confirm every 110 frames, `aftermath_scene_equivalence`
compares 1,235 frames with Rev 1, from the fade into the battlefield
through the blackout before narration 113.

Scene 3 runs from the fade into the wilderness clearing to the blackout
before narration 115. Gohan shifts his stance every sixteen updates.
The portrait transfer pauses that clock for one frame. The same clock
controls the dialogue prompt, Piccolo's cape and his flashing aura.
Between scripts 74 and 75, Piccolo rises above the clearing, hovers,
then flies east at four pixels per frame. His shadow follows him.

`wilderness_scene_equivalence` compares every pixel with Rev 1 in two
runs. The first accelerates the opening line and takes 905 frames.
The second lets the line print at normal speed and moves the remaining
confirmations three frames later. Its 908 frames include a stance
change coinciding with a portrait transfer. Both runs include the
148 frames between the two dialogue windows.

Scene 4 plays between narration 115 and the return to Gohan in the
training cave. Tien and Yamcha rise together, Chiaotzu and Krillin
cross from the right, then the two pairs descend. The fighters reuse
battle combinations, pose offsets and contact points. The scene sets
the flight paths and the timing of pose and dialogue tile transfers.
A confirmed line clears while the fighters finish their pass.

With a local Rev 1 image, `lookout_scene_equivalence` compares all 588
frames from the first view of Earth's sky through the blackout before
narration 116. It checks the four passes, sparks, portraits, text and
prompts at the reference input cadence of one confirm every 110 frames.
Entering from narration 115 in the continuous comparison takes 590
frames. The last pair of fighters pauses twice for pose transfers.
Other reading speeds have not been checked frame by frame.

In scene 2 the two pods drift together and apart over 64 frames.
The near stars move one pixel every two frames and the distant stars
move one every four. Each page change holds the motion for one frame.
Scene 2 and the capsule launch share a 32 by 24 tile chart at
$13:E7BD. The cartridge compares whole tile words at $04:9D01 and
$04:9D2C. Cells with flip flags therefore fall outside both ranges.
The far layer repeats the first 16 rows. The near layer includes
the star in row 17 (counting from zero) and pads the bottom with
transparent tiles. The cartridge builder preserves the flagged cells
and compresses the chart to its original 365 bytes.

The `pod_scene_equivalence` test requests scene 2 on a loaded field
in Rev 1. It compares every pixel for 2,665 consecutive frames from
the first black frame of the fade through the pods’ departure.
The pods enter eight frames apart. The dialogue box opens at frame
170 and the portrait appears at 180. At default message speed the
first prompt appears at 204. Each page uses the field text printer
and waits for the next eight-frame cursor update. After the last
confirmation the text clears first. The portrait stays up for eight
more frames. Both pods then fly off to the left at eight pixels per
frame and the stars fade out. The test checks that the C engine
resumes narration 114 after the fade.

Both Raditz routes check that pressing confirm during the approach
leaves the pods in flight. Once printing begins, an early confirm in
the portable player reveals the current page and the next press
advances. The separate pod comparison covers normal reading at
default speed, without the shortcut.

Chapter entry 4 (narration 116) selects map 3. The cave starts at
brightness zero on frame 6456. Gohan and Piccolo start their animation
clock on the first visible frame. The test holds Right from frame 6470
through 6505. Gohan stays at (128, 56) through frame 6488, walks to
(144, 56) and stops at the wall. After watching Piccolo's idle
animation, the test walks Gohan back to (128, 52) and chooses Talk.

In the field menu, Piccolo keeps moving as the cave dims. The party
portrait stays above the conversation. Script 169 uses three pages,
including a continuation of the first message. After Gohan accepts,
the window breaks into blocks while the portrait stays sharp inside
the opening. The arena loader pauses event 4 and the random streams.
The comparison copies the two random states from the ROM once on
frame 7256 because the earlier scenes still consume different numbers
of draws. It checks both streams through frame 7374, including the
attack, defense and suit of Piccolo's card dealt on frame 7368.
The card and first attacker are computed in C.

The sky appears on frame 7377. After the alert and battle messages,
the test chooses Fight, Manual, Gohan, the first card and Piccolo.
The remaining cards slide left. The cave loads over 42 frames without
the outdoor sky flash. The lower window appears on frame 8225 and
the cave on frame 8236. The test checks the attacking side and panel
actor on frame 8279. It uses default text speed and scripted button
presses. Separate route tests exercise fast reading and the direct
interaction shortcut without copying random states.

Frames 8368 through 8678 show action 7, a rising kick. This grade 3
hit uses the same approach and exchange as the outdoor attack. In
the cave, Gohan hits the ceiling and bounces twice while Piccolo
holds the kick. The background shakes by two pixels and the shadow
follows one frame later. The result window opens on frame 8578.
The test compares every pixel through the end of this shot and checks
that Piccolo deals 8 damage, leaving Gohan with 42 HP.

No additional button press is needed for Gohan's turn. On frame 8679
the cave disappears and his portrait stays for one more frame. The
empty result window remains during the 11-frame transfer. Gohan's
announcement starts on frame 8690. His rising kick runs from frame
8833 through 9139. The first four exchanges each take one fewer
frame than Piccolo's. The damage message reports 12. Both players
keep Piccolo at 77 HP until the follow-up ends.

The random streams advance while waiting for input. The C player
batches those draws on confirmation, counting eight-frame cursor
cycles and the remaining frames separately. The test checks both
streams after each confirmation and window transfer on the manual
route. Timing estimates for other input speeds and card selections
still need independent verification.

The Rev 1 trace below records the two random streams at action setup
($05:B7AC), accuracy ($05:B5E3) and the follow-up check ($05:BB37).
These values describe this input sequence only.

| Fighter | Setup | Accuracy | Follow-up |
| --- | --- | --- | --- |
| Piccolo | 8226 · 933E 32E2 | 8361 · 0BAF 9F4B | 8676 · 062C A80E |
| Gohan | 8678 · EE73 71F0 | 8826 · 8FCA 08B3 | 9139 · 9E48 CC46 |

C computes the accuracy and follow-up rolls in advance so that
skipping playback preserves the outcome. For the grade 3 rising kick,
Piccolo takes 6,521 first-stream draws from setup to accuracy and
18,513 from accuracy to the follow-up check. Gohan takes 7,727 and
18,138 respectively. The check uses the existing combat rules.

The ROM enters $05:8BA4 on frame 9139. A 16-frame transfer precedes
the close-up and a 22-frame transfer precedes the rush. Gohan deals
28 more damage. Both versions apply the combined 40 damage on frame
9543, bringing Piccolo to 37 HP. The test checks both HP slots every
frame from 8225 through 13460. Separate C runs skip the close-up,
counterattack and energy wave and check the resulting HP and random states.

The two returns to the command screen start on frames 9545 and
11366. Piccolo draws 28 frames later while the screen is blank.
The player's replacement card uses the display clock after the
arena reload. It slides into the last slot as the hand reappears.
The test compares Piccolo's card at each draw and all five player
cards when the menu opens on frames 9638 and 11459.

For round two, confirm Fight, Manual, Gohan, the first card and
Piccolo at 100-frame intervals starting on frame 9700. Gohan opens
with a rising kick for 14 damage. Piccolo misses a side kick and
Gohan counters for 15 more. On frame 11364 Piccolo has 8 HP left
and Gohan still has 42. The counter shakes the cave in the opposite
direction to the opening kick. The shadow follows one frame later.

For round three, confirm every 100 frames from 11600 through 12100.
The first card has suit 5, so the fifth press picks Gohan's first
technique and the sixth selects Piccolo. The cave starts moving the
remaining cards ten frames after the target window closes. Gohan
acts first. At $05:B7AC on frame 12215 the random streams are
15CC B528. The accuracy check at $05:B5E3 on frame 12353 reads
EE1C 498B. The attack scores 3 with damage grade 4.

The energy wave uses the round projectile ($13), a mirrored aura
($1E) and the same explosion tiles as Kamehameha. The test checks
the charge, release, flight and impact sound commands. The 131
damage reduces Piccolo's combat HP at $1443 to zero by frame 12985.
The party records still show 8 HP for Piccolo and 15 Ki for Gohan
while the knockout prompt blinks. Confirm on frame 13450. Ten
frames later the party records show 0 HP and 11 Ki respectively.
The comparison ends here, before the return to the field.

The test checks both random streams at the menu confirmations and
deal checkpoints after the single synchronization at frame 7256.
The polling counts and the positions of the two outer smoke puffs
come from this route. Other input timings and attack sequences
remain unverified.

Both routes test Gohan's level, the initial
position (128, 56), the saved Piccolo's recovery, walking and opening
the bag. Talk to Piccolo with 14 or more HP to start event 4 through
script 169. After a loss, script 299 refuses another fight until
Gohan recovers. Searching the spring opens script 95. It restores HP
and Ki on confirmation and plays the 96-frame healing flash.

Both routes run the rematch loop through victory, including the Piccolo
card and scripts 170 and 171. Narration 5 opens script 117 and scene
20 shows Goku on Snake Way with script 88. The road scrolls two
pixels per frame and the clouds scroll one. The renderer and the
cartridge builder share the tile patterns at $04:E754 and $04:E774.
The road uses four repeated rows. The clouds use a 96-cell block with
mirrored tiles. The window clips the layers, Goku and his halo.

Goku enters at three pixels per frame. The counter at $04:D4AD
suppresses horizontal motion for the first 32 ticks of each 256-tick
cycle. This moves his resting position four pixels left per cycle.
After the final page he flies left at four pixels per frame. The fade
depends on when he crosses the left edge, so waiting to advance the
dialogue shortens the exit.

Narration 6 uses script 118. The prompt clock carries over from
Snake Way. Pressing A while the text prints accelerates the remaining
glyphs. A partial final batch appears with the blinking arrow.
After dismissal the text clears and the empty window fades to black.

The 148-frame approach uses the same planet tiles, layout and
palette as battle impacts. The camera stays at a fixed angle as the
inverse scale drops from 1024 to 28 in five stages. The opening,
battle dives and planet approach all use the three speed-line
layouts in `src/engine/streaks.h`. The game updates the quadrants
independently, giving six combinations over twelve frames.
The cartridge builder expands the same parts into twelve mirrored
sprite lists and two sets of pointers.

The `snake_way_equivalence` test requests scene 20 on a loaded field
and compares every pixel for 1,253 consecutive frames, then 4,241
with a 3,000-frame longer pause and accelerated narration. The second
exit takes 12 fewer frames. Both traces run from the Snake Way fade-in
through 65 frames of map 7, including the mosaic reveal and Goku’s
halo. The test checks the party leader and starting position. Both
Raditz routes also exercise the portable player's early skip shortcut.
The transition clears the first 16 bytes of story flags per $03:EF1A.

### King Kai’s planet

On map 7, the speaker at (128, 80) starts event 67. The integration
test walks from (112, 128) to (128, 96), faces north and speaks to
him. Scripts 286 and 287 use separate first and repeat greetings.
The HP check precedes each match. Script 339 refuses a tired Goku.
Building 21 uses script 40 across the counter to restore HP and Ki.

Script 301 displays Goku’s name and the round limit. The
`gravity_lesson_equivalence` test starts both comparisons as the
first greeting ends. The first replay checks 1,309 frames from the
field fade through Goku’s stance on the hill, the two instruction
pages and the first card selection. The remaining cards move left
one tile every three frames before the screen blanks for the attack.
Branches at the card cursor check another 442 frames covering
the other four choices. Each card to the left of the chosen slot
takes two frames to scan. Each card to its right takes thirteen to
slide, so choosing one slot farther right saves eleven frames.
The quit replay checks 1,686 frames, including accelerated text,
the quit prompt and the return to the field.
Quitting before choosing a card leaves HP and wins unchanged.

Group 26 uses one card per round with no technique or target menu.
Gravity draws a fresh card every round. The player keeps unused cards
until the hand empties. On a five-round trace, the enemy deal at
frame 8708 preceded the full refill at frame 8756 by 10,832 wait
iterations. The field test checks all five cards at that refill.

The comparison copies both random streams once when script 301
starts (frame 2345). From there the C player advances them through
the fade, the enemy deal under forced blank, both instruction pages
and the command and card menus. It checks the streams at each
transition, including just before the first card press (frame 3549).

The C player accounts for each page’s printing and reading time when
the player confirms it. Redrawing the cursor every eighth frame
leaves less time for the random loop. A second replay waits 40 more
frames on the first page and compares 1,330 frames from that branch
through the next command menu. At the first confirmation the delay
adds 10,627 complete waits. It changes both streams while leaving
gravity’s already dealt card in place.

The loop at $00:80CE takes 1,024 master clocks per iteration, excluding
interrupts and refresh. Three 326-clock calls update the first stream
once and the second twice. Testing the frame flag takes another 46
clocks. The stores start at clocks 228, 554 and 880. When vblank
begins during a store, the instruction finishes before the CPU stops.
The C player carries the elapsed part of the wait from one menu frame
to the next. Choosing a card completes the interrupted wait as part
of the slide, so a draw already visible in the menu only counts once.

The polling costs are estimates for the observed text speed and input
timings. Of 82 card selection frames checked across the two replays,
78 match both streams exactly. Three frames in the first replay and
one in the delayed replay differ by one draw on one stream. The tests
require exact agreement at each eight-frame cursor update and just
before both card presses (frames 3549 and 3589).

The C player estimates the waits from card selection to initiative,
then samples accuracy after targeting. Even with only one opponent,
gravity draws for strategy and target. The replay checks both strikes
and the next deal without another alignment. Goku deals nine damage
and takes five. Both streams, both HP totals, the four remaining
cards and gravity’s new 2/2 card match at the deal under forced
blank (frame 4304).

The battle setup routine at $05:B045 puts the hero at x = 64 and
the opponent at x = 192. Gravity training changes the hero’s starting
position. At 70% HP or higher Goku starts in pose 23 at x = 128.
Below that threshold he starts in pose 5 at x = 48. Both gravity
renderers use `place_battle_fighter` in `src/engine/melee.c` for
these positions. Great Apes wait below the screen at y = 256.

The CPU comparison runs six setups for each of the 105 roster entries.
It checks both sides, including the substituted hero in action $44,
the sprite sheet and both copies of each fighter palette. Gohan uses
his alternate colours for action $5C or pose 30. Gravity has no
fighter palette, so the test checks only that its two buffers agree.

The palette routine restores the saved colours during the first
four frames of an eight-frame cycle. On frame four it adds a red,
yellow or white highlight, then holds the result for three frames.
Black outlines use a separate colour. The CPU test checks all 32,768
RGB555 inputs for each highlight and stops a flash during the hold
to verify immediate restoration.

Battle shadows use the fighter’s identity and distance above the
ground. Most fighters start with a 56-pixel shadow. Smaller fighters
start at 48 pixels. First-form Frieza uses the smaller shadow even
though some other records with his base identity use the larger one.
Every eight pixels of height removes one size until the shadow
disappears. The CPU comparison checks all 105 fighters from five
pixels below ground to 32 above it. The cartridge builder packs the
eight layouts in `ground_effects` into the pointer table and sprite
lists at $10:81ED.

At $05:AF00 the game reads bit one of the first random stream to
choose Goku’s animation. The original timing selects $72, a vertical
jump lasting 296 frames. The delayed replay selects $70, a higher
diagonal jump lasting 286 frames. Both use the same 5/5 card, deal
nine damage and take five. The return strike takes 363 frames,
including the blank screen while the hill loads. Bubbles pauses
during sprite transfers and hops twice near the edge of the lawn.
The two tile blocks on sheet 28 share fourteen body tiles. Each has a
different pair of tail tiles. Bubbles uses sprite entry 105, just
past the enemy roster, with the palette at $0D:81A0.

The tests compare every pixel for 746 frames after the first card
slide and 736 after the delayed slide. Both include 87 frames of
the returning command menu. They check the accuracy sample at each
strike and both streams at the next deal. They also skip both
strikes with Z and check that HP, cards and both random streams
agree with uninterrupted playback.

The same two replays branch just before initiative with gravity set
to 34, 25 or 18 HP out of 50 in both games. The six branches check
2,182 frames of Goku’s four travelling jumps. Each starts at x = 48.
A sprite transfer pauses the other actor, so Bubbles changing feet
can delay a jump by one frame. The spin on re-entry alternates poses
three and four and reverses both axes every four motion updates.

| Gravity HP | Action | Motion | Frames |
| --- | --- | --- | ---: |
| 34 or 25 | $74 | Climb in seven strides and drop | 398 |
| 34 or 25 | $76 | Leap forward and land | 296 |
| 18 | $78 | Run offscreen and spin down from above | 371 |
| 18 | $7A | Jump across the lawn, double back and launch again | 423 |

The portable renderer calls `actor_travel` for battle movement during
gravity training. A speed of 32 means two pixels per update before
scaling. At the usual scale of 24 sixteenths, this moves the fighter
three pixels. The last step keeps the full displacement even when
the target lies between steps. The spin counter advances separately
after each script update and wraps from 255 to 128. Zero stops it.

The ROM comparison checks 16 commands from both sides, with six
scales and 256 combinations of speed, distance and elapsed time per
scale. These 49,152 cases include synthetic extremes to check the
signed multiplication used for timing. For example, an elapsed count
of 128 acts as a negative multiplier. The unsigned distance comparison
then ends the move for a positive speed. Another 512 cases check all
spin counter values, both flip flags and the pose. These checks cover
individual commands. The full training scripts also run through the
ROM dispatcher for both sides and all four grades.

Gravity chooses its reply using the HP remaining after Goku hits.
The same nine damage leaves 25 HP on the first route and 16 on
the second. At 25 HP, the two recordings select the climb. Goku
lands on his feet if gravity misses or tumbles upside down if it
hits. At 16 HP the same openings lead to a run and a spinning fall.

| Remaining HP | Goku’s opening | Gravity’s reply | Goku HP lost | Reply frames |
| ---: | --- | --- | ---: | ---: |
| 25 | $74 | $75 miss | 0 | 448 |
| 25 | $76 | $75 hit | 5 | 462 |
| 16 | $74 | $79 miss | 0 | 421 |
| 16 | $76 | $79 hit | 5 | 443 |
| 9 | $78 | $79 hit | 5 | 442 |
| 9 | $7A | $7B hit | 5 | 507 |

These six replies add 2,723 frames, including 37 frames of blank
screen per reply while the hill loads. The tests compare the first
frame back at the menu, both accuracy samples, damage, HP and both
random streams. Skipping both animations must produce the same
streams and the cartridge’s next opposing card. Auto-play skips
the card slide and retains its previous timing estimates.

A separate CPU test compares $05:899C across 4,096 cases covering
both attackers, both attack ranks from one through eight, all sixteen
accuracy samples and the two states of the bonus after a miss.
In another Rev 1 trace, a level-eight Goku with 3,150 BP used a 5/5
card of his own school
against a 3/1 card. Gravity fell from 50 HP to 41. The return strike missed. At
$05:899C the first miss set a shared bonus that survived the card
deal. A later 8/4 card dealt 13 damage against a 1/3 card. The
strike test checks both hits and the miss. The fight ended
with Goku at level nine. A separate trace with HP reduced to one
showed six HP after defeat. Event 67 preserves the win count on a
loss or timeout. The portable game uses the standard strike and
initiative rules. The animated exchange covers Goku acting first
with a grade-three hit, followed by gravity’s grade-two $71 hit or
one of the six replies above. Other outcomes, reversed initiative
and finishing blows still use the short result display. Menu polling and animation waits vary
with input timing.
The estimates above do not reproduce every random stream history.
The story tests replay a winning hand, random seeds and a 24-frame
wait for the three-round challenge. They check the win on the third
round. Sparring and Namek also use fixed hands and seeds so earlier
retries cannot change those scenarios.

After three gravity wins, scripts 288 and 289 lead to group 27. A
victory sets flag 3. Talk again for script 290, which changes Goku
to fighter 57. A trace starting with the four local flags set followed
scripts 119, 86, 121, 68 and 122 before returning to map 5. The C
player follows this route and starts event 78 with script 344.
The alternate return via map 20 is still pending. Both Raditz routes test the gravity rounds, house
visits, sparring, form change and return to Gohan and Piccolo.

### Vegeta and Nappa arrive on Earth

Script 68 starts with the two pods dropping over the plains. The
foreground hides them as they hit the ground. After the flash,
Vegeta and Nappa rise from their pods and hover during five pages
of dialogue. The player and cartridge builder share the chapter
cast, scenery positions and four replacement ground colors.

The close-up splits the screen between two views of the same flight
plane. As the fighters approach, the boundary moves up until Vegeta
fills the frame. The cartridge and player use the same initial
camera settings for both views. In `advance_approach`, Nappa’s scale
decreases by eight per frame and Vegeta’s by seven. When Nappa’s
scale reaches 160, the upper view snaps to 48 scanlines. One frame
after it reaches 96, only the first scanline remains. Vegeta keeps
moving until his scale drops below 48. The corresponding cartridge
routine starts at $04:AF8C in `cartridge/saiyan_arrival.s`.

During narration 122 the ground moves twice as fast as the sky.
The fighters enter at four pixels per frame, drift apart and back
together while the player reads, then leave at eight pixels per
frame. The field fades in with Piccolo on screen and event 78
queued for the next conversation.

The `saiyan_arrival_equivalence` test requests scene 6 on a loaded
field and advances the five dialogue pages at 80-frame intervals.
It compares every pixel from the first fade through the return to
field control. The two replays use different reading pauses during
narration 122 and different King Kai training times. The delayed
return covers 1,918 frames and the early return covers 3,180 frames.

### The wish scenes

Script 86 shows Shenron above the island during Goku’s revival. On
Namek, scripts 172–174 show Porunga. The player builds both scenes
from tile strips, separate scenery and body maps, and eight sprite
poses. Shenron sways and the island flashes every other frame.
Porunga moves his jaw while the light below him changes color.
The renderer and cartridge builder share the three horn and crown
placements in `porungaHorns`. The builder computes the pose pointers
from the lengths of the packed sprites. The renderer draws the parts
in reverse order to preserve sprite priority. The light alternates
between white and Porunga’s palette entry 13 every four ticks.
The blue channel jumps to white and fades by four levels per tick.

The opening call uses the battle sky on Earth and the village sky on
Namek. On confirmation the sky fades, leaving the ground visible.
The light column rises over a repeating 256-pixel background. Each
frame it closes one sixteenth of the remaining distance, retaining
fractional pixels. The streaks stop for four rapid flashes. Porunga’s
horns rise into place before the dragon fades in. The cartridge sets
the sprite blue channel immediately and raises red and green one step
per frame. The landing on Namek uses the same `scene_color` function.
The graphics ROM test compares each channel at all 32 starting and
target intensities and all 31 nonzero step sizes against $04:95A3.
Background colors use a separate fade.

The `dragon_scene_equivalence` test requests scenes 8 and 18 in Rev 1.
It synchronizes the C animation clock at the first fade frame, then
compares every RGB pixel of the 256 × 240 display through the opening
call, summoning, first reply and idle cycle. With normal dialogue it
checks 719 frames on Earth and 725 on Namek. Pressing A during the call
shortens these runs to 659 and 685 frames. The test covers 2,788 frames
in total. Later wishes and the return to the field are outside these
pixel comparisons.

### Goku’s return to Earth

Map 7 resets the training counter. Gravity rounds and duels advance
it, including repeated attempts. The map 5 setup at $03:EBC9 sets
flag 33 for a counter below 16. Starting at 16, 18, 20, 25, 36 and
46 it instead selects flags 0 through 5 respectively. The CPU test
compares all 256 values and the event request against the cartridge.
The cartridge target assembles these 88 bytes from arrival.s.

The standalone test sets the counter to 15 or 16 after training to
exercise both paths. With flag 33, event 78 switches to event 10.
Scripts 142–145 show Goku, replace Gohan’s portrait and restore the
saved leader to the first free slot before field control resumes.
The field clock starts with the fade. Piccolo and Gohan exchange
three pages about the approaching Saiyans while the water moves.
Each portrait transfer pauses that clock for one frame. The delayed
branch leaves Gohan and Piccolo together until event 17.

On the early branch, script 142 announces Goku’s approach. He banks
toward the camera for 86 frames using the same zoom curve as a battle
follow-up. The Earth background fades in behind an empty dialogue box.
His shadow appears one frame before his standing pose. Gohan’s portrait
gives way to Goku’s, then Piccolo and Goku exchange the last two lines.
The test checks the party and field leader after control returns.
The pixel comparisons use normal text speed and fixed button timings.
They do not establish timing for every possible input or the random
draws during the cinematic.

The invasion can close the recruitment window before contact. At
$03:F300 the game checks for an available Piccolo at level 9 or higher.
If Piccolo is unavailable, Gohan must be at least level 10. A level 8
Piccolo therefore keeps recruitment open even with a level 10 Gohan.
The game records which allies were recruited, removes all four original
recruitment spots and turns the remaining fighters toward the invaders.

On re-entry, `apply_entry_poses` restores those facing directions while
flag 29 is set. On map 16 an active event other than 46 or 72 holds
walker kind 54 in pose 2 until flag 14 removes that walker. In building
50, flag 2 holds the first resident in pose 2. Flight card event 72
bypasses these changes. The terrain test compares the pose records and
both animation phases against $03:D2F2 for 34 flag patterns and five
event states at each of the three destinations.

The terrain test checks 8,192 combinations of party levels, availability
and ally flags through each of $03:F247 and $02:D428. It compares story
flags, walker positions, identities and poses. The accelerated field
route saves and reloads before the first free field tick. It also
branches to a level 8 Piccolo for the recruitment conversations and
restores the trained fighter before the fixed battle rolls.

In the standalone player, contact with Nappa or Vegeta starts event 73.
In a Rev 1 run from the west, contact occurred at (1289, 1120). With
all recruits present the game switched to event 17, script 146 and
group 18. With none recruited, it instead loaded Krillin, Yamcha,
Tien and Chiaotzu for group 20 with script 297. Keep the temporary
slots intact through defeat so the recall can restore the field team.
Script 345 introduces the main battle in that case.

| Training count | When Goku joins |
| --- | --- |
| 0–15 | On the field before recruitment |
| 16–17 | After the lone Saibaman |
| 18–19 | At counter 3 against the five Saibamen or after an earlier win |
| 20–24 | After the five Saibamen |
| 25–35 | Warning at counter 3 against Nappa, arrival at 7 or after an earlier win |
| 36–45 | After Nappa |
| 46–255 | At counter 3 against Vegeta or after an earlier win |

The graphics test checks 224 combinations of stage, counter and flags
against $03:DD83, including the variant that skips Piccolo’s reply.
Field tests advance the counter in ongoing fights to check that Goku
joins before the next card selection and allies retain their HP and Ki.
When he interrupts the team fight with Vegeta, the solo battle starts
without awarding a victory. The renderer combines portrait loading and
dialogue into one step per conversation.

The field tests set each arrival flag in turn. Two runs use Auto through
Vegeta and reach Namek. Separate runs exercise defeat and restart.
The three latest returns use injected victories to check progression,
as do the solo fights in the two tests without recruits. Event 17 plays
path 2 between takeoff and landing. Interludes use short waits while
the original battle animations and camera changes remain pending.

After the solo win, scene 7 runs scripts 77–79 before narration 124,
scene 9, narration 125 and scene 5. Vegeta walks to his pod on alternate frames.
Script 78 resumes after the walk and removes one Tail card if present.
The pod rises slowly, pauses and accelerates before the cut to King Kai.
The display clock pauses for nine frames before narration 124. Its
phase carries through the five messages into the island scene.
The test `vegeta_retreat_equivalence` compares 8,432 frames across three
input schedules. One run continues for 4,617 frames from Vegeta’s call
through the return to the field on Namek. The two runs with a Tail start the
walk on opposite frames and continue through narration 124.

The Namekian ship takes off from the island in scene 9. After the
countdown, the next line waits for the ship to reach cruising speed.
The countdown can end on either an odd or even frame. That determines
the direction of the first shake and whether the distant stars start
with a four-pixel horizontal offset.
Scene 5 holds the first page of script 140 on screen during descent,
then prints the second page after touchdown. These scenes share the
sky movement and star layers with Goku’s later trip. The Namekian ship
has its own 42-piece hull, six-piece shadow and separate anchors for
launch and landing.

The test `first_voyage_equivalence` compares 2,650 frames with one
input schedule and 3,060 with another. Both start at the island and
continue through event 18. The first walks 16 pixels east after control
returns. The second shifts the launch time and speeds up the narration
and the first conversation on Namek.

The map load resets the animation counter ($4F). The encounter counter
($51) carries over from the flight. Both pause during portrait transfers.
The C player keeps the difference between the counters and resumes
encounter checks when control returns. The tests check inventory on
each frame, then compare party size, encounter pressure, countdown and
counter phase. The field image follows its input by two frames.

The game restores the departing survivors on map 9 and runs event 18. Two Rev 1 runs changed the marching order before
scene 7. With paths 1, 2, 3, 5, 4, 6 the membership byte was $3E and
the game played scripts 184 and 187. Putting path 6 third and path 3
last gave $76 and scripts 185 and 303. Both parties had six heroes.
Only the first five slots contribute to dialogue selection. After
two diagonal passes, script 94 supplies a missing Dragon Radar. The
card enters the inventory nine frames after the player dismisses the
message, while the empty window is still visible.
The CPU test runs $03:EC63 with 512 party layouts, each with and
without the Radar. It checks the restored heroes, marching order,
count, dialogue flags, facing and event request. The cartridge target
assembles this routine and the party and inventory helpers in arrival.s.

### Cargo and the two-star Dragon Ball

On map 9, building 40 opens into room layout 12. The original game
uses Search by the jars. In the portable player Z performs the
contextual search. A reference run facing up at (120, 99) started
event 19 and scripts 188 and 189. The guest occupies a slot after the
regular party without increasing the regular member count. Flag 3
prevents a second copy. Flag 5 changes the pair’s conversation.

At (2432, 600) facing up, the original first meeting without Cargo
played script 191 and started event 20, group 38. The field test
escapes, finds Cargo, then returns to the injured pair. Event 21
offers the recovery card menu. The test checks refusal, rejection
of an unsuitable card, acceptance of a Ki card and the Dragon Ball
reward. In the other order script 207 leads directly to event 21
and script 208. Both routes check the nine occupied slots, Cargo’s
position behind the new recruits and the pair’s absence on reload.

The ROM test `namek_rescue_equivalence` loads a save at (2432, 588)
and compares 5,017 frames from the field menu through the return to
Namek. Direct interaction with Z uses the shorter dialogue path.

| Route | Frames | What the player sees |
| --- | ---: | --- |
| Give a Ki card | 2,269 | King Kai is rejected twice. The brothers stand up, join and hand over the two-star Dragon Ball. Reopening the menu shows all nine portraits. |
| Decline | 729 | Cargo responds, the window closes and the field brightens. The refusal flag is set. |
| Empty bag | 2,019 | Rev 1 reads slot zero even with a count of zero. A cleared slot shows Kami. Accepting it leaves the bag empty until the reward. |

On the first route the seven portraits stay in place while the
dialogue runs. The card list disappears when the recruitment message
opens. The game writes the Dragon Ball to the bag on frame 3330 and
inserts Tsumuri and Maima ahead of Cargo on frame 3333. The test checks
the inventory count, party order and growth paths against cartridge
RAM during this handoff. Continue includes Cargo in $01BB while
`story_party_count` counts regular fighters only. The new portraits
appear the next time the menu opens. The ninth portrait sits on the
right to leave room for the command list.

The [cartridge routines](../cartridge/namek.s) preserve the guest record
in WRAM while loading both recruits from the fighter catalog. The
[portable party code](../src/engine/party.c) moves the guest directly
into the third slot and uses the same fixed stats.

### Cui and the six-star Dragon Ball

Cui is at (592, 1336) on map 9 until flag 30 hides him. Event 23
plays battle intro 202 with group 36 and allows guaranteed escape.
Victory sets flags 29 and 30. Rescuing Dende before the fight sets
only the latter of these flags. On map 10, touch the ball from the
south at (1408, 400). Event 24 gives card 38 through script 203,
sets flags 0 and 30 and removes the ball. Returning to map 9 with
flag 29 clear triggers event 25. Cui appears at (588, 2212),
speaks through script 206 and blocks escape from group 36.

The east tunnel starts a rock at (1408, 1024) when X reaches 1280
or more and Y falls below 1280. The rock advances 1½ pixels per
frame. The collision box uses scenery kind 28. Damage subtracts
one quarter of current HP rounded down, with six HP remaining at
minimum. Empty slots and the guest path are exempt. Crossing north
of Y 1160 clears the hazard once the rock passes. The CPU test
compares 14,560 updates across seven lanes and four paths, including
edge contacts, retry, retreat, HP changes and the fractional step.

The field test places the player near the surface encounter and
entrance. It then walks the cave from door to door with random
encounters suppressed. Three routes cover a surface victory, escape
and a visit after Dende’s rescue. They use level 35 combat fixtures.
One avoids all damage by waiting at (1380, 1208) and using the
second recess at (1380, 1167). The others exercise impact and retry.
The animation uses the field clock. Exact timing across menus and
random battles has not been compared with the console.

### Return to the ship

On foot on map 9, flags 0, 3, 7 and 27 unlock the rectangle
312 ≤ X < 360 and 872 ≤ Y < 920. Event 26 sets flag 24, removes
object 22 at the end of a 128-tick burst and checks for Yamcha.
His availability selects script 210 or 304. Group 37 blocks escape.
After victory, scripts 211 and 350 bracket the visitor’s descent.
Path 4 takes the player offscreen. Scene 21 closes the ship’s hatch,
opens narration 126 and shakes the launch pad. The shadow falls away
as the landing gear retracts. The sky tile base switches one frame
before the star map loads. The two star layers slow independently,
then turn and move horizontally at a 2:1 speed ratio. The intermediate
battle animation is omitted.

The `capsule_launch_equivalence` test compares all pixels through
blackout for two readings. Dismissing the text during ascent takes
741 frames. Leaving it open until cruising speed takes 918 frames,
including a one-frame pause when the prompt and star map update
together. The test enters scene 21 directly. The route test below
covers entering the launch and handing control to the briefing.
The portable renderer and cartridge builder share the ship layouts
and 37 pose selections. The cartridge target assembles the original
launch routines separately in `cartridge/launch.s`.

Map 20 restores Goku alone, then places him in building 159 on map
62 at (76, 112), facing down. Event 80 gives his briefing. The CPU
test compares arrival at $03:EE2A for 13 starting levels and 70
return combinations. The field test visits the ship after the cave
with and without the earlier village events, then checks both Yamcha
branches through the briefing. It places the party by the ship and
uses the same boosted combat levels as the cave test.

### Capsule gravity room

The ladder connects buildings 159 and 158 through maps 21 and 20.
The first arrival upstairs is at (80, 128). Approaching the central
machine from below at (128, 139) starts event 69. Script 293 offers
ten multipliers. Each selects a separate enemy in groups 91–100.
Returning from a session places Goku at (128, 142), facing down.
The first five wins take Goku from level 14 to 24. The fifth sends
control to Piccolo on map 1 at (112, 128).

The CPU test runs $05:8E3F through $05:8E54 for ten starting levels
and compares the whole hero record. The cartridge sets experience to
the threshold two levels ahead, restores the old level and applies
the growth rows. A separate trace with reduced HP and power ended
in game over. The field test starts all ten groups, checks defeat,
quits at 100× and wins five sessions at 10×. The reference trace
for the switch to Piccolo started with four wins and reduced enemy HP.
The player uses the gravity room backdrop, direct card selection and
abbreviated transitions. The second visit after Zarbon continues the
same win counter toward ten.

On both visits, face the recovery robot at (128, 72) on the lower deck.
Script 291 places the cursor on the first answer. Down selects the
second answer. Either the second answer or Cancel continues to line
151 without spending credits or changing HP and Ki. Accepting restores
HP and Ki for available heroes and locks movement until the two fades
and the 64-tick hold finish. Event 68 then shows script 292.

The field test places Goku at (128, 88) and checks all three responses
on both visits. The graphics test runs $01:D433 and $00:83CC together,
comparing every brightness step and the tick that requests event 68.
This checks the fade timing separately from the text and sprite layout.

### Piccolo’s training and the return to Namek

Map 1 starts Piccolo’s training clock at zero ($03:EAE7). Each
gravity round counts once. The duel with Nappa and Raditz counts once
on entry, including an attempt that ends in escape. The battle test
calls $03:D4BF for events 67 and 76 with all 256 counter values and
groups 26, 27, 82 and 91. The dispatcher increments the clock only
for Goku’s group 27 and Piccolo’s group 82. The gravity round increments
happen separately. The field route checks Piccolo’s clock through
the gravity lessons, escape and rematch.

Speaker 108 on map 1 triggers event 76. Piccolo follows the same
10, 6 and 3 round limits as Goku, with his own dialogue and art.
Script 339 refuses a session at low HP. Building 22 provides recovery.
Group 82 contains Nappa and Raditz. Escape allows another attempt.
A reference trace forced the post-gravity flag and lowered Piccolo’s
HP and power during the fight. Defeat returned him with six HP.
After victory, talking to King Kai triggers script 338, trains
Piccolo and the absent allies, then starts narration 129.

The C player shows script 205 with Vegeta and Zarbon on the temporary
battle background. It skips their flight and animated fight. After
narration 130, event 28 brings the party in from below the camera
and lands at (2696, 2688) on map 11. The CPU test checks all 512
combinations of nine saved paths at $03:ECEF, including guest placement,
party count, name slots and story flags. Krillin selects script 305
or 308. Tsumuri and Maima select 216, 306, 307 or no farewell. The
field test checks all eight combinations from the last talk with
King Kai through script 215. It restores the saved Piccolo to level
eight before the switch, undoing the earlier Earth combat fixture.
Map 1 starts him at level 14 with 230 HP as in the reference trace.

### The tablet and the two springs

On map 11, touching the four-star ball starts event 29. The Rev 1
trace enters script 217 at (1164, 1924) and awards support card 36.
Searching the pot on the right in room 59 starts event 30. Script 218
uses the credit insert and two digits from the event. Flag 22 prevents
another payout.

The seven switch rooms on map 13 dispatch events 33 through 39.
The dialogue choice starts the event only on acceptance. The switch
routine at $03:BEB8 rebuilds flags 35 through 41 from a three-entry
history before removing duplicates. Rooms 36, 38 and 41 together set
bit 6 of flag byte 19, selecting layout 27 when the party returns.
Reading the tablet sets flag 4.

On map 12, event 31 heals the party and sets flag 16. Subsequent
visits use script 95. Event 32 tests flag 4 at the other spring.
Script 221 leaves the rocks in place. With the passphrase, the event
sets bit 7 of flag byte 19 and reloads layout 26 in place before
script 223. Map 12 still supplies the exits. The field test positions
the party at outdoor landmarks and the pot, then walks the cave
corridors with random encounters suppressed. It checks refusal,
incorrect and repeated switches, both spring responses and arrival
on map 15.

### Aprico and the two Nails

On map 15, contact with walker 28 starts event 40. Group 108 contains
Aprico alone. Victory sets flag 30 and hides the walker. The chamber
at (384, 428) loads map 34 with two copies of Nail. At $03:F583,
the cartridge checks flag 3 and the low byte of the player's Y
coordinate. The field test crosses from Y 200 to 199, matching the
first trigger position in the Rev 1 trace. Script 229 precedes the
recruitment of path 8 at level 36. The real Nail has 375 HP and the
impostor in group 109 has 250 HP. Both fights block escape.

After script 230 the field reloads the room's residents using flag 3.
The test returns to map 15, checks that Aprico is gone, reenters the
chamber and walks past the trigger again. The route continues through
the east exit and map 19 to (600, 472) on Namek.

### The Grand Elder

Event 44 handles entry to house 63. Flag 3 selects Nail’s greeting.
The Rev 1 trace enters the lower room at (128, 168), starts event 42
at Y 119 and arrives upstairs in room 50 at (128, 120). The sprite
rises one pixel per tick while the player’s collision point stays
on the lift. Walking down from the audience triggers event 43 at
Y 124 and restores the lower room.

Event 45 awards card 33 through script 232. The palette routine at
$03:D144 saves 64 colors, alternates white and the saved colors every
four frames for 112 frames, then restores them. Dende and the guest
leave before the training command. Its operand is 2 and the loop
advances through the target level inclusively. The Rev 1 trace shows
Gohan going from level 5 to 8 and changing from type 9 to 66. The
field test starts at level 9 and reaches 12. Nail keeps his fixed stats.

The test runs the direct route with and without Krillin (234 and 309)
and the cave route with him present (script 234). It checks that
a second lift ride gives no extra levels, card or duplicate Nail.
Back on map 11 the routine at $03:F488 requests event 81 when flag 2
is set and flag 27 is clear. Script 354 reuses the two-name farewell
with the second name empty. Nail leaves and flag 27 prevents a repeat.

### Vegeta, Zarbon and the return to Goku’s ship

The outdoor entry routine at $03:FB07 checks map 11, flag 2, an
idle script and Y at least 980. The field test starts outside the
tunnel by the Elder’s house and walks maps 19, 15 and 12. Emerging
at (856, 984) starts event 46. The approach lasts 117 updates and
removes one Vegeta support card if present. The party gains Vegeta
at level 25 before the battle introduction in script 236.

Group 56 has Zarbon at 232 HP. The first victory awards experience
and passes the surviving party and replenished hand into group 57
with transformed Zarbon at 320 HP. Both fights block escape. The ROM
trace used boosted party power and reduced enemy power to reach the
later scenes. It confirms the two groups, dialogue order and travel
positions. It does not validate damage or battle duration.

At $05:9010 the game checks for three fighters after victory. Zarbon
gets battle message 314, first-form Frieza gets 248 and third-form
Frieza gets 257. The enemy then runs action $2A. Its attacker script
starts at $1E:9D03 and the other actor starts on the final stop byte.
The first and third Frieza sheets branch to separate sequences. The
first form alternates each new pose with the previous drawing four
times and holds it for 30 ticks. The ROM test checks all 36 pose holds.

The field player shows Zarbon’s two pages from battle text bank 1.
Confirm each page with Z or skip the scene with X. The animation
holds pose 23 for 60 ticks, triggers effect 5 twice, and changes sheets
five times at five-tick intervals. The last form stays for 60 ticks.
These 145 script ticks occupy 160 displayed frames. The player
switches from green diamonds to radial rays on frame 62 (counting
from zero). The displayed fighter changes on frames 70, 77, 84,
91 and 100. The last switch includes an extra sheet reload.

The field test compares all 160 battle images using the RGB digest
method below. For the controlled replay described under Frieza’s
first transformation, use fighter 30, sheet 15 and Zarbon’s palette
instead. Capture frames 4498–4657 inclusive. Dialogue pages appear
immediately in the player and are outside the frame comparison.
Playing and skipping the change lead to the same encounter and
random streams. The player also handles Frieza’s form changes in
events 58 and 63.

The field test checks script 238 at (2676, 2672) after the flight
to Bulma. Five actors descend on map 16 for 96 ticks and disappear
on the next tick. Narration 120 and briefing 352 lead into the
second half of gravity training. Event 69 keeps the gravity log
from the first voyage, awards the total after ten wins and shows
Goku’s new level in script 341. At 10× throughout, the test reaches
level 34 with 55,015 XP, including the 700 XP bonus. Map 16 restores
the saved party with Vegeta in slot six.

### Ginyu Force arrival

After the tenth gravity win, $03:ED9C restores Gohan’s party, removes
one copy of each Dragon Ball and schedules Goku using his saved level.
Levels below 34 select flag 16, levels 34 and 35 select flag 17, and
levels 36 and above select flag 18. The ROM comparison checks all 64
optional party combinations at each of levels 33 through 36.

Narration 132 leads into scene 15 and event 47. The field test plays
both branches from the same post-training state by changing the arrival
flag. It checks the dialogue order, the Dragon Balls at (900, 1968),
the extra landing scene and party slot on early arrival, and the two
enemies in group 77. The 32-tick pause between freezing and resuming
the walkers spans 34 field updates including script dispatch.

Scripts 197–201 introduce Guldo, Recoome, Burter, Jeice and Ginyu.
Each flies into view, pauses for 64 ticks at scale 224, then flies
past the camera. The camera applies rotation and scale one frame
after the pivot. Recoome and Burter straighten as they converge.
Ginyu spins as he leaves. The cartridge builder and C player share the
starting positions and seven zoom steps in `src/story_assets.c`.

The renderer uses the battle flight drawings. It loads 16 tiles at
a time in the order given by `src/engine/flight_rows.inc`. During
the first two visible frames of a new drawing, some tile slots
still hold parts of an earlier fighter. The cartridge builder uses
the same layout to recover the compressed sheets.

Script 105 reveals the team after the last glyph. The background
holds Jeice and Burter while 105 sprite tiles form Guldo, Recoome and
Captain Ginyu. The first 256 radial battle tiles reflect around the
center of the window. The highlight travels across three palette
entries, leaving the first two colors unchanged until their first turn.
The test `ginyu_force_equivalence` compares every pixel of 1,100
frames from Guldo’s entrance through the group blackout. It also
checks the displayed matrices, pivots and scroll offsets against
Rev 1 during all five flights. The earlier field dialogue in
script 150 is outside this comparison.

### Landing on Namek

In scene 16 the star fields slow down before the ship descends.
The ground scrolls into view as the legs extend. The shadow follows
the ground through the bounce. Script 159 can be dismissed while
the hatch is still opening. The fade waits for both the hatch and
the reader.

Script 160 draws the landing site from map 16 with the camera at
(256, 512). During Goku’s two pages of dialogue the portrait transfer
pauses the water animation for one frame. Goku rises, hovers and flies
west. His shadow follows the ground and drops eight pixels over water.
When the scene ends the engine restores the active map and party sprites.

The test `capsule_landing_equivalence` starts in space and follows
both scripts through the fade after Goku leaves. It compares 1,122
frames with an early confirmation and 1,292 with a late confirmation.
The second run also speeds up the first page of script 160.

### Jeice and Burter

Walking north into the pair starts event 48. Event 49 catches the
party outside the landing area, lands them if flying, moves the pair
to either side and adds script 239 before entering the same battle.
Flag 17 calls Goku before group 78. At $05:87B8 the lone remaining
fighter flees on his action. Event command 761 checks remaining HP
to decide which fighter will be waiting at the ship.

Move 41 is shared by Jeice and Burter. After choosing a target,
$05:865D checks for both fighters in the active enemy roster. If
one is missing, the attacker advances the technique cycle, keeps
the original card and target, and pays for the replacement move.
The CPU comparison covers 512 cases with the pair together or one
fighter alongside Ginyu. It checks the selected move, accuracy
parameter, strength and next cycle position with the acting fighter’s
move list loaded for the Ki check.

The field test follows all three approaches from the same checkpoint.
The direct approach leaves Burter alive. Walking out defeats both and
flying out leaves Jeice alive with these inputs. The outcome depends
on battle order and damage. The ROM test exercises $03:F4AE at 16
boundary points under 128 combinations of flags, flight, animation and event state.
It includes the ship trigger for event 50 and the flag check for event 52.

### Captain Ginyu and the healing chamber

The trigger near the ship starts event 50. Flag 18 brings Goku in
before script 240. Group 81 pits Goku alone against Captain Ginyu.
The captain survives lethal damage with 1 HP. At $05:9EC1 the original
forces Body Change in that state. The portable battle performs the
exchange on the captain’s action. It uses a single result screen in
place of the attack animation.

The rematch opens with script 363 if Ginyu took Goku’s body (groups
79 and 80). If Goku fell before the exchange, the waiting party sees
script 364 instead (groups 104 and 105). The field test displays both
introductions. It preserves the recorded combat rolls across script 363
so the same battle inputs can be replayed regardless of reading time.

In a rematch, Body Change automatically consumes the first battle
Frog (card 24) in the bag. Ginyu leaves the fight and his target
keeps their body and HP. The story Frog (card 32) has no effect.
The forced duel bypasses the bag. At $05:A30B the bag check precedes
both the score and grade tests, so even a miss uses the Frog.

The CPU test covers 320 combinations of bag contents, duel state,
score and grade. The field test supplies the bag and a Ki card to
exercise the captain’s move selection in all four rematches. The
normal acquisition route for card 24 is unconfirmed.

Without the battle Frog, a rematch exchange requires a nonzero
hit score and a damage grade of at least two. The fight continues
with the ally in Ginyu’s body at 10 HP. At $05:9D97 the original
checks which participant fell. If the ally fell, they return to
their own body at zero HP. Ginyu recovers his identity and school
but keeps the borrowed stats. If Ginyu fell, $1D:8BFC swaps the
live records back and the ally returns at 6 HP. Ki spent in a
borrowed body stays with that body.

The rematch test compares 64 exchanges and knockouts with the
original CPU across seven ally slots and both forms of Ginyu.
A second attempt against a different ally also restores the first
body before checking the bag. The field test covers a hit and a
miss through enemy move selection.

At $05:93D4 the text routine uses the original names for the two
affected slots, even on a blow that ends the exchange. Other slots
keep their current names. The attack panel uses these names for
text and timing while drawing the current bodies’ portraits. Bank 1
lines 58, 4 and 331 show the exchange, dodge and Frog results.
The portable player shows the completed line in the result window.
The original transformation animation remains to be recovered.

At $1D:8C33 the reward uses the formation saved at the beginning
of battle. A Frog interception credits 6,000 experience for Ginyu
in Goku’s body or 7,000 for his ordinary form. The CPU test runs
the reward routine with a different current body in the same slot.

The ROM test runs $05:D28D with 64 pairs of fighter records. The two
bodies exchange type, level, power, HP and Ki including their limits.
The hero in Ginyu’s body gets 10 HP. Ratings, experience and the
field save stay separate. The test runs $03:FD64 for seven positions
of Goku in the party, four survivor masks and both exchange states.
Group 79 pairs Ginyu in Goku’s body with Jeice, group 80 with Burter.
If both fell, the original still chooses Jeice. The equivalents without
an exchange are groups 104 and 105. A second trace with Goku weakened
to 1 HP and 1 power confirmed that losing the duel goes to group 104
when Jeice is selected.

The field test jumps to the ship coordinates after each of the three
previous battle outcomes. It runs the duel and rematch, checks the
one-star Dragon Ball and follows scripts 163–165 through the chamber.
Scene 17 opens outside the ship. After the conversation, the carrier
walks 39 pixels north with Goku drawn separately. The camera stays at
(1856, 768) until the fade. In the corridor the carrier waits 32 ticks,
then walks 16 pixels up, 24 left, 64 up and 32 left. The four stops
and the final height of the chamber lid come from the same table used
to rebuild $04:CD91. After the fade and 37-tick room transfer, the lid
descends 24 pixels at one pixel every two ticks.

Script 164 opens the window, transfers the portrait and prints the text.
Advancing a page tints the portrait two frames before the face changes.
The display clock stops for 53 ticks during the transfer back outside.
Script 165 resumes that clock, prints three pages and ends with a fade
at half the boarding speed.

The recovery_corridor_equivalence test starts on the first exterior
frame and compares every pixel through the final blackout. It covers
frames 1287–2776 and 1287–2676 with different confirmation timings in
the chamber and back outside. Both runs use the same boarding timing
and start with a display clock of 175. The separate Rev 1 battle
trace used reduced enemy HP, boosted ally power in the second fight
and a forced approach to the ship to isolate the story sequence.

### The last six Dragon Balls and Porunga

Events 51–53 continue from the recovery chamber. Group 88 uses
Frieza’s appearance. Normally the disguise fades away in the cave.
With flag 25 set, the game keeps the battle backdrop and fades out
Frieza. After a 16-tick pause, command 43 at $03:C232 loads Copy Man’s
art. He fades in and remains visible for a 64-tick pause. Back in the
cave, the walker rises six pixels per update for 96 updates.
Krillin explains the disguise in script 310 if available.
Script 242 repeats six times, inserting the star count and awarding
cards 34 through 39. Leaving the cave with all seven starts event 52.

At the ship, `stage_nail_cast` scans the first six party slots and
places up to five companions in order. Occupied slots count even if
the fighter has fallen. Krillin’s presence sets flag 3, which affects
the lines before and after the duel. The graphics test runs $03:F884
with every combination of absent, fallen and living companions in
forward and reverse order. It compares the actor records, directions,
positions, scene stages and flags for 486 layouts. The test skips the
graphics upload and display wait.

Nail fights group 87 alone. The round counter starts at one and
advances when the next hand is due. The story removes the seven
cards after the duel. A count of six or higher selects script 174,
which offers card 15 or 20. The party resumes its saved order on map
22. Event 53 follows path 12 to the landing.

The field test walks both directions through the cave with random
encounters suppressed. It sets the counter at defeat to cover round
five and both round-six choices. The Rev 1 comparison used forced
approach positions, reduced enemy HP and a forced six-round counter
to check the inventory after each menu choice. One field test sets flag 25
at the start of event 52 and checks the arrival of actor 7 and script
361. A separate test sets flag 25 at the cave fight and checks both
15-frame fades against the sprite masks, the rising walker and the
six awards. The flag is injected for this branch. The test does not
establish how to reach it in ordinary play. Scene 18 uses the
[animated Porunga sequence](#the-wish-scenes). Cast positions and
battle scenery later in the route are still simplified.

### Frieza’s first form and Piccolo’s return

At the landing, $03:EE74 records fallen fighters on paths 3 through
7. The ROM test compares the restored party, flags and companion list
for all 32 combinations with both values of flag 152. Event 54 starts
by contacting Frieza near (896, 548). The battle introduction uses
script 252 with a living Vegeta and 367 otherwise. On map 22 the loss
of Gohan or Piccolo ends combat even if Dende is still present.

After group 83 falls the original switches to group 84, shows script
134 and changes control to Piccolo before the next fight. Event 56
restores the party’s original power, resets Gohan’s form and shows
script 257. Piccolo starts at (2240, 1256) with the companions recorded
at the landing. Their HP and Ki are restored. Piccolo’s field power
comes from the eight level entries starting at level 33.

The comparison trace placed the party south of Frieza, reduced his HP
and used a party boosted in an earlier fight. The field test flies from the landing,
avoids the ridge, lands and walks up to Frieza with random encounters
suppressed. It checks a loss with Gohan at 1 HP and then boosts allied
power for a victory against the normal 500 HP opponent. Difficulty
with ordinary stats remains unverified. The battle animation and transition to group 84 are simplified.

### Nail and the second Frieza fight

Events 55 and 57 are alternatives. Talking to Nail at (632, 1120)
starts event 55. Piccolo and Nail flicker for 64 updates. The normal
training rule adds six levels below the cap for a scripted gain of
five. The Rev 1 trace went from level 35 and 180,000 power to level
41 and 500,000. The field test enters at level 37 and reaches 43 with
1,001,000 power. Script 256 cuts back to Gohan’s group, excluding the
fighters who were travelling with Piccolo. Going directly to the
battle at (584, 632) starts event 57 and puts Piccolo in front.

Both branches run event 58, group 83 followed by group 84. Script
271 introduces the second form. After victory script 259 precedes
the fade, then script 314 plays with Piccolo in the party or 260
without him. Event 59 starts on map 24. The test compares party
restoration at $03:EEE2 across 256 subsets of the eight possible
members. Both flight routes use ordinary movement with encounters
suppressed. The C battle tests boost allied power and the Rev 1 trace
used forced approach positions and reduced enemy HP. The direct
route was traced through battle entry. The full ROM replay used
the fusion route. Battle effects, random draw timing and animation
timing remain incomplete.

#### Frieza’s first transformation

On victory over group 83 the player prepares group 84 and holds the
deal while Frieza speaks (battle bank 1, message 248). Press Z for
each of the two pages or X to skip the scene. The field test plays
both Piccolo routes, checks that skipping during the aura stops its
sound, and compares the encounter and random state after playback
and a skip. Both paths lead to script 271.

The animation test uses a controlled Rev 1 replay to isolate action
$2A. Use tests/disable.inputs without the Down press at frame 4062
and release all controls after the press at 4393. Set $14D3 to 53
(decimal) before frame 4457. At $05:CA90 when
$B7 is $22, set $B7 to $2A and $14C2 to 1 (enemy side). Set $1441
and $1460 to fighter 53 and $1474 to sheet 24 (decimal). Load that
fighter’s 16 colors into CGRAM starting at entry 160 and into the
palette copies at $0340 and $1721.

The diamond background appears at frame 4505. Frieza shakes at
4568–4607. Pose 28 uses the first 20 tiles for the body and stores
the seven armor fragments separately. The fragments fly apart at
4619–4628. The aura starts at 4747 and the four growth stages begin
at 4779, 4866, 4946 and 5030. After six blank frames, the second
form appears against radial rays at 5121.

For each frame from 4505 through 5180 inclusive, check_form_change
hashes the top 256 × 168 RGB pixels in row order. It compares the
SHA-256 of the concatenated lowercase hex digests against the replay.
This checks all 676 battle images. It excludes the lower dialogue
panel, text timing and audio waveforms.

#### Frieza’s final transformation

The branch at $1E:9DE5 opens with four close-ups. A two-frame
transfer pauses the scrolling diamonds before each switch. Frieza
then disappears briefly while the aura loads. It alternates between
sizes three and four before one last close-up and the white flash.

After the fourth interception on Namek, winning group 85 in event
63 opens battle message 257. Press Z to advance each page or X to
skip the transformation. The game selects the introduction while
Dende is still present. If he was in the party, script 281 follows
the reveal and Dende sits out the fight. Both paths start group 110
on round one. The route test checks that playback and skipping leave
the same encounter and random streams. It also skips during the aura
and during the explosion to check sound cancellation.

The script jumps to the shared full blast at $1E:840C. Two pulses
alternate orb sizes and then extend rays across the screen. The
explosion grows and shrinks twice. A two-pixel vertical shake briefly
exposes the last row of the previous diamond map, now drawn with
explosion tiles. The smoke layer at $1E:84F4 leads back to $1E:9E78
for action $2A. Frieza holds the new pose for 60 frames.

To reproduce the animation test, repeat the action $2A replay above
with fighter 55 in all three fighter locations and sheet 26 instead
of 24. Use fighter 55’s palette. The charge test compares frames
4503–4801. The story test compares frames 4503–5179 inclusive using
the same 256 × 168 RGB digest method. The two drifting smoke puffs
use the positions from this replay. Their variation with other random
seeds is unverified. The tests check cue timing and the duration of
the two-voice blast, excluding exact audio samples and dialogue timing.

### Namekian survivors and Frieza’s transformation

Script 262 starts event 60. The survivors offer cards 6 and 29 once
if Piccolo is absent. With Piccolo present, the script trains him,
flashes the palette and removes the survivors from the field. The
second answer in script 267 keeps Dende. The first removes him and
either grants more training or selects the level-48 form. That form
requires the earlier Nail flag and both survivors. The field test
forces the Nail flag for this branch. The ROM trace inserted Piccolo
into the party to verify the special choice. Reaching that combination
through ordinary play remains unverified.

Event 62 runs groups 75, 70 and 72. Script 276 shows Frieza in group
84 and requests a transformation before the command menu opens. The
actual fight is group 89. In scene 26, script 154 pauses after the first
message while Frieza grows horns, expands his shoulders and changes
the shape of his head. The engine combines a tiled torso with 21 sprite
groups. The horns conceal the tail even where the torso covers the
horns. The feet and background flashes keep cycling during dialogue.

The test `frieza_transformation_equivalence` enters scene 26 directly
and compares all 857 frames from fade-in through blackout with Rev 1
for each of two input timings.
It presses confirm during the animation as well as at the prompts.
The cartridge builder uses the same tile strips, layouts, palettes,
pose sequence and sound cues. The frame comparison checks picture
and timing only.

Script 278 resumes field exploration. The test flies both legs, suppresses
random battles and boosts party power for each wave. The ROM trace
used forced positions and lowered enemy stats to isolate the sequence.

### Goku’s recovery and return

The first deal after Frieza transforms counts as round one. When the
next deal would advance the counter to four, event 63 interrupts the
fight for script 135. The third form is exempt. The encounter counter
also tracks changes outside the normal deal, such as calling Vegeta.

`recover_goku` saves each fighter from the live battle by growth path
and records survivors in field order. The player controls Goku alone
after the chamber scene. The portable player applies his training and
healing together at the switch. On the flight back, the save file keeps
Frieza’s wounds and the order of the returning companions.

Scene 25 uses the same chamber, lid and room graphics as the earlier
boarding scene. Script 135 fades out before the 38-frame map transfer.
Script 102 displays three pages with the chamber portrait tint. The
lid rises one pixel every other frame, including one pixel past its
original position. Goku waits 64 ticks, then rises three pixels per
frame. His shadow stays on the floor. The takeoff pose appears behind
the chamber for one frame before Goku moves in front of it.

The recovery_wakeup_equivalence test enters scene 25 directly and
compares every pixel from the first narration frame through the
blackout. The two input schedules cover frames 1243–2010 and
1243–2046. They exercise both lid timing phases and both ways the
old line can clear during a portrait transfer. This test stops before
the outdoor map loads.

The battle test runs $03:DD83 for two groups, six counter values and
256 survivor masks. It checks the interruption and the saved teams
before training. The field test keeps both sides alive, sets Frieza to
1,500 HP, saves and reloads outside the chamber and flies to the island.
It checks the reunion dialogue, the wounded opponent and every
returning party slot before boosting allied power to finish the fight.

### Super Saiyan Goku

In the final Frieza battle (group 86), losing a companion can trigger
Goku’s Super Saiyan transformation. The game checks the attacker at
$05:8772. Goku must be at least level 47 and have a fallen companion
on the list below. The transformation uses his turn, including any
repeat attack, and replaces his chosen move. The check at $03:8683
also requires fewer survivors than at battle entry. It applies the
absolute stats from growth row 48 and preserves experience.

Goku names up to two companions per page. The game uses the order
Gohan, Piccolo, Vegeta, Krillin, Tien, Yamcha and Chiaotzu, regardless
of who fell first. Alternate forms share their base fighter’s place.
The second name is a space when only one remains. The branch at
$1E:BC43 repeats line 286 until the list is empty. The portable player
shows the original Japanese lines 285–289 with portraits. Z advances
a page and X skips the speech. The player applies the new stats at the
start of the sequence.

The opening pose at (128, 112) and the final Super Saiyan pose at
(128, 95) each hold for 30 frames before the first glyph. These
positions use the cartridge’s sprite coordinates. The camera centers
Goku before line 287. Lines 286–288 begin printing as the page opens.
Z can advance during the hold or while text is printing. Tests run
the original positioning, pose timer and message wait routines and
check the first visible glyph in the portable player.

On line 288, the camera cuts to Goku’s face. After a 30-frame hold,
$1E:BC70 alternates Super Saiyan pose 39 and normal pose 37 six times
at eight frames each, then holds pose 39 for twenty frames. The
portrait switches with the pose. The final image stays up until the
player advances to line 289 and pose 33. The cartridge builder uses
the same thirteen entries as the player. The CPU test checks each
hold against $05:D531 and the field test checks each displayed
portrait without consuming battle randomness.

At the first gold frame, $1E:BC6E starts battle effect 11. It loops
through the final page. The player stops it on dismissal or an X skip.
Skipping before the first flash bypasses the effect. The CPU test
runs both sound commands through $05:DCDE and checks that the stop
argument $FF becomes $8B. The mixer repeats two seconds of rendered
noise while waiting for input.

The portable player uses the Namek battle landscape and the existing
Kamehameha speed lines. Background scrolling, palette effects, the
exact noise waveform and timing between pages still need comparison
with a full capture.

The CPU tests check all 105 fighter records, all 127 nonempty lists
of fallen companions and 128 combinations of transformation conditions.
The field tests cover a queued Kaioken, an odd number of names, and
the resulting ending cast with and without Vegeta in the party.

### Battery saves

The 8 KiB battery has three slots at 0x100, 0x600 and 0xB00. Backups
start 0x1000 bytes later. Each slot contains 0x3F0 bytes of roster and
story data, 0xFE bytes of progress, and the low 16 bits of the sum of
the preceding little-endian words. The game copies the roster from
$7E:2800 and progress from $00:0100. It writes the living heroes’ paths
in marching order at $00:0190 and stores their 32-byte records by path.

The C storage functions preserve padding and unrelated slots. The startup
check skips any slot without the eight-byte primary marker. A failed sum
triggers a backup check. If both sums fail, Rev 1 clears 0x4E0 bytes
from each copy and reports the lost slot. Call read_save to inspect a
slot without modifying it. Use recover_saves only on a working copy.

The differential test writes and loads all three slots and compares
the entire battery after 125 combinations of missing markers, valid
records and damaged copies. It separately checks the resumption of
Goku’s solo flight on map 24.

### Standalone field saves

`field_save.c` writes the original slot layout with a versioned extension
after the thirteen hero records. The extension preserves the pre-event
team, timers, random streams, flight, walker positions and the currently
displayed sprite sets. Story commands can change the next sprite selection
before its tiles appear on screen. The player rebuilds textures, maps and
borrowed pointers from C tables when loading. It validates the record
and renders a trial frame before replacing the live game.

Saving requires free exploration outside buildings. Loading can interrupt
play. Browser saves use the local storage key `dbz.field.battery.v1`.
The SDL player uses a separate file and replaces it after a successful
write. Both hosts use the same 8192-byte portable format. Emulator battery
interchange remains unverified and the loader requires the extension.

Field tests save and resume on Earth and Namek, including the Ginyu Force
and Frieza routes. The tests compare the displayed frame and serialized
data before and after each reload, then continue playing. The browser test
also checks a failed load, restores from backup and verifies a flight frame.

### Endings and staff credits

Events 63 and 64 can both reach the epilogue. At victory, the party
determines which characters fly past during the credits. The selector
test compares all 256 party masks with both Goku forms against the
routine at $00:96A9. Super Saiyan Goku and a surviving Vegeta trigger
the alternate route at the end of the roll. Vegeta leaves the party,
then the player fights his Super Saiyan form in group 111. Escape is
blocked. Victory starts the flight home from Namek.

The field test runs through the challenge with weakened enemies, checks
that Vegeta cannot fight on both sides and verifies the restart. It also
checks 13 frames against a reference recording with the full cast enabled.
The ship uses separate poses for flight, landing gear and the parked
craft.

The display fades in over the credits and between shots on the flight
home. The ROM test compares each fade with $00:BAF9 relative to the
corresponding cut. Some fully lit holds differ in length. Vegeta alternates
between normal and white every two frames from tick 10,304 until his
gold palette takes over at 10,400. The mosaic hides the fighters before
the duel. Tests compare palette selection and mosaic size with $00:B243
and $00:BB72. Pixel placement during the mosaic and individual caption
palette fades still need verification.

The ship and the game-over sequence share sixteen stars. The engine
initializes them in reverse slot order, drawing Y before X. Each star
draws another Y only when it crosses the right edge. The game-over
timer speeds them up after 256 updates. The ship uses just the low byte
of the timer for all 768 updates, so the stars keep their initial speed.

The graphics test compares every position and the random seed with
$00:B42D and $00:A898 for four starting seeds. The portable player uses
the first battle random stream at the start of the flight. The test
does not establish that a complete playthrough reaches the same seed.
The 768 updates end at the existing island transition on frame 1,638
of the portable homecoming sequence.

The player scrolls the scenery and draws the cast from indexed art.
The cartridge builder encodes the five Japanese passages and compresses
the fifteen staff pages from the same text used by the player. The field
test checks selected frames against Rev 1. After 80 black frames the
final sign fades up one brightness level every five frames. The field
test checks the rendered pixels at all 16 levels. Pressing Z after the
fade starts a new game.

### Screen actors

Field events start with a shared sprite palette slot. At $00:86C8 the
game indexes maps first and buildings second. Each byte at $02:8584
contains two slot numbers, with even locations in the low nibble.
The C engine keeps separate map and building lists. A script can change
the slot while the event runs. Clearing actors preserves that choice.

The graphics test compares all 208 locations and feeds the same six
sprite parts to the C renderer and the five cartridge entry points at
$00:849C, $85B9, $85CF, $85E9 and $85EF. It checks clipping, reflection,
tile attributes and the last available sprite slot.

Single screen actors use step 0 of `load_screen_tiles`. In event 15
`replace_screen_leader` overwrites slot 0 in one update. The test
compares both 256-byte transfers against the original queue, including
which half of the decompressed image each actor uses. The rest of the
tile buffer stays intact.

Events 26, 71 and 74 use `begin_burst` and 128 calls to `tick_burst`.
The outer pair of sparks uses the field clock. The inner pair starts
at frame zero. Pass the current player kind and story variant each
tick. Variant 72 mutes sound 14 independently of the burst type.
All three clear scenery slot 22 on the last frame. Only event 71 also
removes the selected object. The ROM comparison checks sprite output,
sound requests, attributes and object removal on every tick.

In event 51 the first walker rises six pixels per update for 96 updates.
Event 55 flickers the second walker and player for 64 updates. Call
`tick_walker_effect` until the final update releases the event.
For the six successive messages in event 51, `begin_story_lines`
prepares the first pair of text inserts. After each window closes,
`next_story_line` advances both inserts if another line remains.
Event 52 uses the same interface for one message with a guest sprite.

Keep a zero-initialized `StoryCast` while playing the event. World
characters occupy seven slots. Pass placement, movement and clearing
commands to `apply_cast_command`. Placement takes the first free slot.
For movement, call `tick_cast` with the selected path until `walking`
clears. The original drawing routine at $03:B588 stops at the first
vacancy, even if a later slot is occupied.

The four scenery slots at $03:B625 follow the same rule. Set
`SceneScenery.primaryTiles` for the first sprite sheet. Bit 6 in the
cartridge record has opposite meanings for scenery and walkers. The
C renderer uses the same field name for both. The graphics ROM test
compares sprite output for all 31 scenery poses on both sheets, including
wrapped camera positions and anchors at 254 and 255 pixels.

Event 17 uses `place_above_player` to put an actor 40 pixels above the
player. Event 47 sends the freeze, resume and clear cues to both
`apply_story_actor` and `apply_cast_command`. Freeze holds the first
six field walkers and places a separate scene actor at (900, 1968).
The host subtracts `backgroundShade` from each color channel of the
second background layer. Resume removes the shade and restarts field
animation while the scene actor keeps pose 3. Clear removes that actor
and field walkers of kinds 32 and 54. The route test compares rendered
tiles in slots five and six on both animation phases, then supplies a
victory for the subsequent fight.

Events 49 and 50 position two walkers eight pixels to either side of
the player and 24 pixels above. Pass the flanking cue and player query
to `apply_story_actor`. Call `save_story_walkers` at the later save cue.
The event cursor retains both positions.

For the white flash in event 60, pass the current 64 colors to
`begin_palette_flash` and call `tick_palette_flash` while active. The
game requests 28 palette uploads over 112 frames. One more tick restores
the original buffer without an upload. The CPU test checks every color
and upload request. The route test exercises the two training amounts,
the story flag that depends on the larger award, and walker removal.
It supplies the party and prior visit flags at the start of the event.

Screen characters use a separate set of eight slots. Pass the show cue
to `show_screen_actor` with the loaded actor assets. The cue names a
palette, pose and screen position. The assets must remain alive. Pass
hide and shared palette commands to `apply_cast_command`. Call
`draw_story_cast` to append both sets of sprites to an actor frame.
Tests compare positions, attributes, tiles, sizes and palette changes
against the original drawing routines. Screen placement tests include
an existing character and shared palette selection.

For an actor art cue, `load_story_art` reads the compressed block
identified by the table at $02:83C4 and interleaves its tile planes.
For a screen effect, pass the current 2,048-byte screen block instead.
Keep the source intact. Each call to `tick_story_art` writes one frame
to a separate buffer using the masks at $05:C273. The host copies the
result to the byte offset in `destination`. The CPU comparison checks
the destination, length and every output byte on all 15 frames of
31 actor art commands and four screen effects.

Battle and story fades share `sprite_fade`. A battle can use one
additional mask before the 15 story frames. Recoome and Burter skip
the entrance fade. A pending pose upload advances the countdown
without masking the buffer. The CPU comparison covers both fade
directions, all 16 timer values, four opponent sheets and both
upload states.

The event 25 route starts with two heroes trained to level 35 and
a fixed camera. It places a character, fades in the graphics, runs
dialogue 206 and fights group 36. Victory fades the graphics out,
clears the character and sets flag 29. The test supplies random samples
and skips the presentation delay. It checks event logic and sprite
output separately from full-screen playback.

## Field dialogue

Call `load_dialogue_book` once. It expands the branches in
[replies.inc](../src/engine/replies.inc) for 103 speakers and 51 searchable
objects. The final speaker pointer is preserved for cartridge builds.
To change a first-visit gift, find the speaker's rule via `speaker_index`.
For example, speaker 0 uses `FirstVisit(0, 19, 21)`. This sets flag 0
and runs script 19 on the first visit, then runs script 21 on later visits.

[Scripts](../src/engine/scripts.inc) use bank selectors, message numbers
and named actions. `script_step` works without a ROM. Scripts 108–111
share an event command that uses the caller's script number. A sequential
read then reaches script 112, matching the original table layout.
The cartridge builder writes branch targets and script pointers from
the same definitions.

Each reply names the flags that must be set or clear, flags to set
on selection and a script number. The engine can use a custom
`DialogueBook` without ROM addresses or an interpreter.

`talk_to_character` models the Talk command at $03:9AE8. It uses the
first character in reach, extending the search by 16 pixels across
a counter (surface $44). Pass the low four bytes of the same flag
array used for character placement and a `TalkContext` containing
the present party paths, leader HP and a pointer to the current bag. Talking
with nobody in reach selects script 49. Speaker IDs 0–102 use the
reply table. IDs 103 and 108 request events directly. Other IDs
outside the verified table return false.

The field tests start at each outdoor doorway, enter with Z and walk
to the speaker. They supply the cards directly and carry the inventory
and story flags between visits. They skip travel between buildings.

* Building 30 starts Yajirobe’s request (178). In building 15, Oolong
  records seeing Launch (type 9) in flag 13. The first request (37)
  sets flag 12. Script 39 consumes one Launch and gives the protected
  frog (32). The other Launch (27) does not qualify. Back in building
  30, script 180 trades the frog for Yajirobe (18). Script 181 gives
  no second reward.
* In building 62 the resident starts event 65 with no ordinary reply.
  After script 284, an incomplete pair leads to 283. With both scouters,
  scripts 358 and 359 give the ordinary Frog (24) and Piccolo (29).
  The two removals make room even in a full bag. Flag 21 hides the
  resident when the event refreshes the room.

The result includes script selection, two optional text substitutions,
an event number and requests for additional scene effects. The names
`showQuantity` and `requestService` are provisional. They represent
the setup at $03:9CFD and $03:9D26. The CPU tests compare their output
values. The engine leaves the associated UI and scene transitions to
the host. Automatic events from walking into characters are handled
separately by `find_walker_contact`.

For a selected script, initialize a `DialogueCursor` with the script
number and zero the other fields. Each call to `next_dialogue_cue`
returns a message, an action or the end of the script. A text cue
points to a UTF-8 string in the engine. The reader follows
the sequential path. It does not execute actions, interpret choices,
render glyphs or manage the timing of the text box.

For playback, use `advance_dialogue` with the same cursor. Supply the
party, inventory and story flags through `DialogueState`. Set `offer`
from the first named insert, `scene` from the current story scene and
`reward` from the pending payout. The player runs immediate actions
until it reaches text, an effect for the host or the end. A text cue
can then be passed to `dialogue_message`. Check `cursor.ended` after
processing each result. Some actions end a conversation early.

The C player recognizes all 103 action occurrences across 368 field
scripts. A route test starts each script twice, choosing the first
option on one run and the second on the other. Each run reaches a
stop or a handoff to the host. These tests supply party and story
state directly. They establish script coverage. A full story replay
is still needed to verify when each script runs and how scenes join.
Unknown action numbers return `ACTION_UNHANDLED`.

On `ACTION_CHOICE`, pause playback and pass newly pressed button bits
to `answer_dialogue` once per frame. Use the same mask as `input_tick`
after removing held buttons. The current selection is the zero-based
`cursor.choice.row`. Both readers refuse to consume another message
while the prompt is open. A redirect resets the cursor to the first
cue of the destination script. The host can then resume playback.

Binary prompts move before checking A. B takes the second option only
for training and the healing offer. In the gravity selector A wins
over movement, up wraps from 10× to 100× and down wraps back to 10×.
Moving changes the training scene. The host displays `state.gravity`
and handles the transition into training.

| Action | Effect |
| --- | --- |
| 0, 1 | Request battle introduction or text window refresh and continue |
| 2 | Redirect to script 11 on retreat or 12 on a rare opening unless suppressed |
| 3 | Restore living heroes' base powers and report enemy retreat |
| 4 | Accept and set the optional story flag in `acceptanceFlag`, or decline and close |
| 5 | Change the searched object to its open appearance and continue |
| 6 | Request training or continue to the refusal message |
| 7 | Redirect to script 66 if the balance covers the doubled eight-bit stake |
| 8, 10 | Request a balance display or refresh after a trade |
| 9 | Select the shop inventory or the player's cards, or leave with B |
| 11 | Redirect to script 28 or 27 |
| 12 | Append a card and close, or pause for a discard when full |
| 13, 14 | Refill HP and Ki for living heroes, request a fade or flash and then resume |
| 15 | Request the battle transition and close |
| 16, 17, 19, 23, 24, 30, 38 | End the conversation and request a field event |
| 18 | Request that the host hide the three companion sprites and close |
| 20 | Add the pending payout using 16-bit addition and cap the result at 999 |
| 21, 22 | Remove the first Launch (9) or quest frog (32) if present and continue |
| 25 | Check rescue cards, save the inventory on success or set flag 32 |
| 26 | Close the window and resume the current event |
| 27 | Resume or cancel the medical machine event |
| 28 | Trigger the event for the current map minus two, or close |
| 29 | Resume after either answer |
| 31 | Set story flag 3 on the second answer |
| 32 | Request Frieza's transformation in scene 89 |
| 33, 34 | Resume the field, restoring saved arrival and camera coordinates for 33 |
| 36 | Change the leader to type $39, whose school is zero |
| 37 | Heal and request event 68 after the fade, or continue |
| 39 | Consume the selected card, set story flag 14 and continue |
| 40, 41 | Request event 71 after opening the object, or event 74 without opening it |
| 42 | Continue battle training or take the current prize |
| 43, 49 | Leave battle training after taking the prize or winning ten matches |
| 44 | Redirect to script 334 if training is unavailable |
| 45, 46 | Select gravity and initialize the display to 10× respectively |
| 47, 48 | Request a timed sound pair or a single sound |
| 50 | Remove the first card of type 20 and save the party by growth path |
| 51 | Request that the host clear flight mode and continue |

The CPU tests check 3,584 binary prompt cases, all ten gravity rows
against 16 button combinations, and 768 stake comparisons. The route
tests cover both answers in scripts 53 and 31, both training access
paths in script 29, and the gravity prompt in script 293. The
`trainingAccess` field preserves the service marker cleared by the
decline or failure paths. Its wider role outside these scripts remains
unverified.

For script 0, pass the encounter's `opening` and any suppression flag.
On retreat, script 11 uses the pre-battle `basePowers` indexed by growth
path. The host verifier calls the same C opening rule during replays.

In script 194 pass a spare inventory in `rescueCards` and point
`rescueFlags` at byte four of the field story flags. Accepting with a
card of type 0–4, 8, 14 or 15 copies the whole inventory. Declining
or lacking a suitable card sets flag 32. The original loop examines
the first slot even at count zero. Keep unused slots zero-initialized.

Script 78 takes a `fieldParty` and the story's `partyCount`. A count
of one preserves the previous roster order. For other counts,
`snapshot_party` records living heroes in slot order. It saves fallen
heroes as well and leaves the current party in place.

For `ACTION_SOUND`, send the first command, wait `delay` script updates
and send `nextSound` if nonzero. Script 341 requests $11 followed by $91
after 97 updates. Scripts 224 and 225 request $92. Continue reading
after the sound. For `ACTION_TRANSFORM`, the host uses effect 26.

Action 17 starts events 6 through 9 for scripts 108 through 111.
The decoder also handles action 38, which is present in the dispatch
table but absent from those 368 scripts. The host owns visual timing,
event execution and the replacement menu. For `ACTION_REPLACE_CARD`,
call `discard_support_card` on a valid zero-based slot and retry playback
at the unchanged cursor. The pending card is appended once.

The first-house test walks up to the first occupant and asks twice.
The first talk sets flag 0 and selects script 19, which requests
messages 2, 4 and 3 from bank selector 2, then message 3 from selector
3 and action 12. The test lays out six pages, inserts the support
card name from token $4019 and gives the player card 25. The second
talk selects script 21.

The CPU tests exercise 13,440 Talk cases with different flags, hero
and item states, facing directions and counter positions. They also
scan all 368 field scripts against $01:D37A and $01:CF3A, checking
the bytes at 685 message pointers, 103 action requests and the end markers.

### Battle training

On the opening Earth map, fly northwest from Kame House to the mountains
near the northern coast. The white dome with two antennae at (660, 356)
is building 8. Talk to the trainer inside and accept the offer to train.

The standalone player connects this building to both training routes.
Walk straight up from the doorway to the counter. The player stops
at y=115 and the trainer stands at y=87. The talk probe extends one
extra tile here. The session count is initialized once on Earth and
survives room changes.

Both choices start a side event. Event 75 handles battle training and
event 79 handles Ki training. Path 15 moves the player south 63 pixels
to y=178 before either activity starts. A second fight keeps the player
on the training floor. The battle uses the terrain of the region outside
the building and skips the opening roll. Fleeing before committing a
card always succeeds. The first match and the Ki exercise use fade $84.
After the menu closes, the player pauses for three frames before path 15
starts. The player disappears at the door. The room and portrait strip
break into blocks while the trainer keeps animating. Both routes reach
black on the fifteenth fade frame.

| Destination | Hold at door | Black frames | Frames from menu close to first landscape |
| --- | ---: | ---: | ---: |
| First match | 6 | 137 | 229 |
| Ki exercise | 3 | 146 | 235 |

The first match samples the opponents during loading at $02:D8A5.
The random streams stay fixed from entry frame 38 through 150, with
the player disappearing on frame 1 and the group selected on frame 66.
The arena fades in before the announcer names the party leader. Confirm
to reveal the enemies and open Fight, Run and Menu.

Run replaces the hand with bank 7 message 4. Confirm while printing
to speed it up, then confirm again to leave. The trainer collects
the additional fee on the eleventh frame of dismissal. The arena
breaks into blocks while the enemies and shadows remain sharp. On
return the player starts at the room entrance facing down. The first
step can register before the player sprite reappears. The escape
uses no additional session. Both routes restore the parent event and
clear travel mode on exit.

In the Ki exercise Z, X, A and R map to the
four face buttons. The host accepts one press per frame at 60 Hz.
The counter uses the Japanese dialogue and the field portraits. The
session count stays between the portraits while the trainer explains
the two options. Script 64 asks who will train. Confirm to see a
three-by-three grid with a marker in each slot. Cancel from the grid
to return to the choice of training. The exercise uses the Japanese
instructions and result messages. The opening shot shows the cliff.
If the fighter lacks Ki the trainer gives a warning here and the scene
fades out. Otherwise, confirming the explanation starts a 42-frame
pan back to the trainee. Four pages of instructions follow. These
pages, the warning and the results use the battle text printer and
its flashing arrow. The release message advances automatically.

The ROM test for building 8 follows a fallen Piccolo through result $81, state 13 and the reset
branch at $00:9535. The separate sparring event 4 returns to the field.
The field test skips the GAME OVER scene, continues from the title through
slot selection, checks the saved credit balance and confirms Piccolo is
alive again.

The game-over scene at $00:A568 is in `cartridge/title.s` and
`src/field_opening.c`. Before clearing the encounter, the player selects
Vegeta on Earth, first-form Frieza in the gravity room, or the variant
from $02:D9D9 on Namek. Six variants share the battle poses and the
close-up drawings. Sixteen stars move horizontally during the approach.
The background scales around (128,120) while five stars travel inward.
The close-up then becomes a stationary sprite layer behind the expanding
letters. The final scale holds at 258 while the stars continue to move.

With DBZ_TEST_ROM configured, `game_over_equivalence` replays
`tests/victory.inputs` with both heroes reduced to one HP and the enemy
strengthened on frame 3860. The cartridge runs its normal loss handler.
The test saves emulator state 60 frames into state 13. It replays from
there for each of the six villains, changing only the selector at $82.
Comparison starts 120 frames after state 13, with the portable renderer
seeded at $2A27 just before the first star draw. It compares all 256 by
240 RGB pixels on 831 consecutive frames per variant. The graphics
upload blanks the last frame of the approach at scanline 78, 91 or 82
depending on the fighter. The preceding battle fade and audio are
outside this comparison. Separate field tests cover variant selection.

The field route test places the player outside the door, walks to the
counter and fixes the random streams before the conversation. It
covers cancellation, insufficient funds, two consecutive wins with
a payout, escape, exhausted sessions, low Ki and a 50-press exercise
with Piccolo. It checks the roster after the exercise.

The first option in script 63 is バトルしゅぎょう (battle training).
The second is きあいしゅぎょう (Ki training). Script 65 explains
the credit requirement, the ban on support cards, permission to use
special moves and the extra charge for fleeing. Building 8 on map 0
has a trainer who starts script 29. Accepting leads to the service
menu. Pass button presses to `choose_training`. A confirms after the
cursor moves, B cancels with script 330. The Ki option opens script 64.
`choose_trainee` wraps across a three-by-three grid and accepts living
heroes on paths 0 through 7. It returns the slot for event 79.

At the `STORY_KI_EXERCISE` cue, pass the chosen slot to
`begin_ki_training`. The cue supplies the transition state and music. Event 79 records living
heroes in slot order and saves each occupied slot by growth path,
including fallen heroes. Only the trainee remains, in slot zero.
After the exercise, `finish_ki_training` saves the updated trainee
and restores the previously living heroes without gaps.

The ROM test compares both transitions against $03:CE92 and $03:A6CB
for every slot, eligible path and combination of living teammates.
It changes Ki between calls to verify persistence. That test value
is independent of the reward rules.

#### Ki exercise

Initialize a zeroed `KiExercise` with `start_ki_exercise` after switching
to the solo party. Starting below half the maximum Ki (rounded down)
returns `KI_TOO_LOW` and leaves the session available. For a running
exercise, pass newly pressed buttons to `tick_ki_exercise` for 300 frames.
Any combination of A, B, X and Y counts once per frame. The original
eight-bit counter wraps at 256. Crossing a threshold signals a visual
change on the next tick. The displayed aura persists across a counter
wrap. The final score still uses the wrapped value.

The cartridge builder emits the 120-byte script at $1E:BEB8 and
uses the same `ki_gain` and `ki_cost_percent` tables as the field player.
The score selects a percentage of the old maximum, rounded down.
The maximum increases only after the cost is paid.

| Presses | Maximum Ki gained | Cost |
| --- | ---: | ---: |
| 0–8 | 0 | 10% |
| 9–20 | 1 | 20% |
| 21–34 | 2 | 30% |
| 35–48 | 3 | 40% |
| 49–255 | 5 | 50% |

The CPU test enters the actor dispatcher at $05:CA90. It checks
all 16 button combinations over the full charge and all 256 scores
against 28 starting maxima. The test bypasses window drawing and
decimal formatting to compare the numbers sent to the messages.
It also switches the acting side for both the Ki exercise and the
Super Saiyan sequence to verify which actor finishes immediately.

`draw_ki_charge` places the solo fighter on the battle backdrop and
mirrors four half-layouts using 187 two-bit tiles. The palette cycles
and fighter flashes depend on when the player finished the instructions.
There are 13 frames between clearing the last message and tick zero.
Loading a larger aura holds the image for one extra display frame.
The timer and input count pause for that frame, so the strongest
burst takes 304 display frames for 300 scored ticks.

After the last input, the release message stays up for 60 frames after
printing. The camera moves six pixels per frame for 44 frames. The sky
travels at half speed and the boulders follow the cliff one frame later.
The eleven boulders and ten chips use the existing battle impact art.
The wrapped score selects the velocity multiplier from 0, ½, 1, 1½ and 2.
Odd negative components round down. The slowest burst repeats four
frames. Fragments keep moving while the result box is open.

A tap during printing accelerates the remaining glyphs. A later tap
clears the finished message. The first cost glyph appears 17 frames
after the reward clears, or 18 frames after a miss. After the cost
clears, the scene holds for nine frames and fades out over 15 frames.

The ROM test `ki_training_equivalence` loads a save outside the Earth
trainer. It compares every pixel in 8,405 frames across five runs.
Each comparison starts when the indoor command menu begins opening.
It includes the room dimming, both portraits, the blinking arrow and
the 11 frames that keep the menu visible after Talk is selected.
The comparison continues through dialogue, the walk to the door,
the fade and loading. The battle route selects Run, accelerates
the message, checks the fee and session count
against RAM and walks back to the counter. Each Ki route includes the first
200 frames after the final fade to black, covering the room reload.

| Route | Frames |
| --- | ---: |
| First battle, escape and walk back to the trainer | 1,739 |
| Goku keeps tapping through the results | 1,812 |
| Piccolo delays the final instruction and waits for the result arrows | 1,924 |
| Goku misses with zero presses | 1,925 |
| Goku has insufficient Ki | 1,005 |

The test aligns the last walking pose before opening the command
window and times counter inputs to visible page and cursor changes. For the first
battle it copies both random streams from the running cartridge once
at the start of the arena load, then checks the hold and the opponent
group against the cartridge. The comparison leaves the earlier input
latency and random stream history unverified.

Event 79 restores the original party and reloads the building at
(128, 168) facing down. The walk to the training floor ended at
(128, 178). The room reappears 152 frames after the first black
frame. The green field backdrop and the trainer's animation resume
during the mosaic. Holding Up moves the player on frame 183.

The field test also checks a playfield snapshot at each of the five
scores 0, 9, 21, 35 and 49. Other fighters, Namek and the trainer
menu remain outside the pixel comparison.

Call `resolve_ki_exercise` once after the last frame. Each completed attempt
uses one session. The game deducts the percentage of the old maximum
from current Ki, rounded down, then raises the maximum.

| Count | Current Ki cost | Maximum Ki gain |
| --- | --- | --- |
| 0–8 | 10% | 0 |
| 9–20 | 20% | 1 |
| 21–34 | 30% | 2 |
| 35–48 | 40% | 3 |
| 49–255 | 50% | 5 |

The ROM tests execute the script branches at $1E:BECE and $1E:BF15,
the counter at $05:CC25, the deduction at $05:D168 and the award at
$05:9327. The miss branch skips the gain message and rejoins the cost
path at $1E:BF25. The tests cover all 16 face-button combinations and
all 256 scores at 28 maximum Ki values. A separate C route checks the
trainee's stats after restoring the party.

#### Battle fees and opponents

Use `training_sessions` when initializing a story map. The 32 entries
at $03:F04F give the available sessions. The battle option sets the fee via `training_fee`
using the highest level among living party members. The fee starts at
10 credits and increases by 10 at levels 11, 21, 31 and 41. Script 65
checks that the balance covers twice the fee and redirects to 66 if
it does. On confirmation, `enter_battle_training` spends one session
and one fee. `flee_battle_training` charges the additional fee. These
functions model the credit changes, leaving the host to report the
battle outcome. The extra deduction at $01:988C is tested in isolation.
The trainer permits escape but retains the region’s normal defeat rule.

Pass each win to `win_training_match`. Script 331 offers another match
or pays the fee plus half the fee for each win. Win ten triggers
script 332 and automatic payout. The credit balance caps at 999.
`training_digits` formats the entry fee for insert $F8 and the required
balance or prize for $F7.

`training_group` samples the first random stream before the scene change.
The routine at $02:D8A5 compares twelve building IDs and falls back to
a thirteenth row for other buildings. Each row at $02:D915 has eight
formation IDs. Repeated entries preserve the original probabilities.
The selection leaves both streams unchanged. The ROM test compares
all 256 building IDs and all 256 low bytes of the sample.

Use `begin_group_encounter` with the later enemy initialization seeds
to prepare a group without a field opening roll. The route tests plan
the first round for all 104 entries. They also run consecutive fights
against group 0 at building 8, refill cards and check the payout at
each stopping point from one to ten wins. These tests use fixed samples
and the standard battle rules. Timing, opening flags, and post-battle
party changes still need a full training replay for verification.

### Offering a card in event 21

On the branch following message 194, pause the event at
`STORY_OFFER_CARD`. Encode the 40 Japanese card names with
`encode_card_names`, start a zeroed `CardOffer` and call
`draw_card_offer` with the current support inventory. Pass new button
presses and the field frame to `tick_card_offer`. The cursor navigates
six cards per page using the shop rules. A takes priority over movement.
B leaves the menu open. The original accepts types 0–4, 8, 14 and 15,
regardless of resale restrictions. A rejection requests sound 2 and
keeps the inventory intact. Acceptance requests sound 3, removes one
card and lets the event continue toward message 196 and recruitment.

The ROM test compares the complete text layer, including the marks above
voiced kana, page arrows and blinking cursor. It tests each card type on
its own and navigates inventories of 17 and 24 cards. Events 11, 13 and
17 also use `draw_story_frame` to prepare the lower dialogue window.
The host presents these tile maps.

### Dende’s healing command

In manual battles, select level 3 Dende and choose a party member to
restore HP and Ki. He can heal himself. This costs no support card or
battle card. Restoring a fallen fighter’s HP leaves them out of the
action. Both battle interfaces allow cancelling before healing starts.

The prompt at $01:99A7 selects script 9 or 10. The check at $01:A0D1
allows one heal per round. At round end $05:9768 calls $00:91BD, which
clears the used flag at $0C38 before the next deal.

At fewer than 6 HP, Goku, Gohan and Vegeta can receive their next
level’s stat gains from the recovery routine at $01:E01B. This requires
another level in the growth table and no active boost. Dende’s command
clears the pending scene at $01:A162, so level and experience stay put.
The ROM tests compare recovery frame by frame and check availability
again after the round resets. They do not verify exact menu animation
timing.

### Battle roster pages

The command summary ($01:ABF2) shows the first three party slots with
HP, Ki and BP. Manual selection ($01:AD30) displays slots 1–3, 4–6 or
7–9 according to the current fighter. An empty slot leaves its row
blank. The arrows appear at the top and bottom of the name window.
The cursor can move to the next fighter while the previous portrait
is still visible during a card slide.

The C renderer shares the name, HP and Ki row with the recovery menu
($01:AA4E). It uses the fighter’s growth path for the name. The ROM
comparison checks 864 tile maps across party sizes and pages, including
zero values, gaps, committed commands, charge, power and status icons.
A field test cycles through all nine fighters, wraps both ways and
selects the final fighter.

### Inventory pages

The bag holds up to 24 cards in three pages of eight. The window
height follows the item count. An unused slot ends the names on
that page, even if the count includes later cards. The game draws
each page over the preceding one. A short last page leaves some
earlier rows visible below the frame, outside the cursor range.

`draw_inventory_list` in `engine/support.c` follows $01:A691. The
graphics test enters the original window dispatcher at $01:A4EB
and compares the complete text tile map for 776 cases covering
every bag size, reachable page and possible single gap.

### Support card permissions

On field entry, $00:8CEE calls $01:C535 to rebuild the permissions
of every occupied card slot. The portable player does this on Continue,
on changing maps and on opening Cards. A battle-only card becomes
locked while exploring. The card order and Porunga's spent wishes stay
intact. The portable save writer stores field permissions even for newly
acquired cards so saving immediately after Continue gives the same bytes.

The graphics test compares the complete inventory against $01:C535 for
all 40 card types in both menu contexts and groups 4, 5 and 6. The full
capsule replays also start with battle permissions in the save file
and check the field permissions before opening the menu.

Battle entry at $00:8F85 restores battle permissions. Opening the bag
or spending a card applies the restrictions from $01:A456 to every
remaining copy. Grandpa is locked until the next round, Yajirobe while
his attack is pending and Vegeta while the guest occupies a party slot.
Tail and Moon checks for a living member on Gohan's growth path. The
separate transformation checks his costume and whether he has already
transformed. Returning to the field restores field permissions.

The ROM test runs all 16 combinations of these four conditions with
three copies each of eight cards. It compares all 24 slots after both
the permission reset and the battle restrictions have run.

The story Gohan card is protected and available in
battle only for group 5. Using it consumes the card and queues one
guest attack before ordinary initiative. Goku can commit to the hold
without spending a hand card or Ki. Auto commits him on the player's
behalf. This shortcut and Goku's initial initiative with an empty card
remain provisional. The field player uses brief English messages for
these actions and omits the animation and original menu delays.

The group 5 damage adjustment at $05:B9D3 applies to normal attacks,
follow-ups and counters against Raditz. Before the hold it strips all
but the low bit of the impact grade, preventing HP loss. During the
hold, attacks connect and grades of 2 or more become 3. Raditz's
struggle costs Goku 4–11 HP. A damaging hit that leaves Raditz alive
costs Goku half the damage rounded down, with a minimum of 1 HP.
Special Beam Cannon sets the hit score and grade to 3 and the low
damage word to $FFFF. Defeating Raditz during the hold takes Goku
down too. This is the exception to Earth's usual defeat condition.

The CPU tests exercise the guest dispatch, grab, grade adjustment,
struggle, shared damage and beam routines separately. Field tests
exercise both approaches to the fight, including the loss of Goku
during the hold. Full turn timing has yet to be compared to a replay.

### Field recovery cards

The field inventory uses the Japanese card names and six-slot grid.
Press C to open it. The English descriptions, key bindings and choice
of eligible targets are presentation decisions for the standalone player.
The menu pauses movement. X backs out before use. On confirmation,
the field loop applies one recovery tick per update, removes exactly
one card when recovery ends and closes the gap in the bag.

| Card ID | Field effect | Rev 1 routine |
| --- | --- | --- |
| 0 | Restore all HP | $01:DC60 |
| 1 | Restore up to 50 HP | $01:DE10 |
| 2 | Restore up to 25 HP | $01:DE46 |
| 3 | Restore all Ki | $01:DE7C |
| 4 | Restore up to 10 Ki | $01:DECD |
| 8 | Restore all HP and Ki | $01:E01B |

`plan_recovery` rejects targets with nothing to restore. `tick_recovery`
adds up to 11 HP and 4 Ki in parallel, bounded by the planned totals.
The ROM test enters the dispatcher at $01:DC12 in field mode for
six cards and 17 deficits per stat. It compares acceptance, every HP
and Ki update and the completion frame across 1,734 cases. The harness
skips the sound trigger and stops before the post-recovery delay.

### Battle recovery cards

At the first hero prompt in a normal battle, C opens the inventory.
The menu uses the current encounter roster. It refreshes command Ki,
rating and base power after recovery. The new values return to the
field through the normal party update. Training disables support cards.

At 1–5 HP, card 0 or 8 can trigger growth for paths 0, 1 and 7.
`begin_battle_recovery` follows $01:DC9D, including the boost checks
and cap branch. It updates power, maximum stats and rating from the
next growth row. After recovery, $01:DDB0 copies the low byte of
maximum Ki, even at the cap. The level scene at $05:C8C5 then sets
experience to the next threshold and increments the level if eligible.
`finish_battle_recovery` applies those last two steps.

The ROM test covers six cards, four paths and 32 combinations of HP,
level, maximum Ki and boost flags. It compares recovery ticks, card
removal, attack hand bytes and growth in 768 cases. It skips the delay
and tests the stat update separately from the scene graphics.
The standalone route also tests a 5 HP Goku recovering to 88 HP at
level 2 and returning to the field after victory. The host currently
resumes command selection without spending a turn. Full menu timing
and integration with later transformations still need verification.

### Porunga

The [reward from Nail’s duel](#the-last-six-dragon-balls-and-porunga)
opens a three-choice menu in battle. Choose with the arrows and Z.
X backs out of targeting or leaves the menu. The bag skips spent
choices. Each copy remembers its own wishes through inventory changes,
battle exits and portable saves. The third wish consumes that copy.

The field inventory badge at $01:CACB starts at 150 points and loses
50 per spent wish. The shop still uses the full catalog price for the
sale at $03:A790. The C renderer derives the badge from the selected
copy's wish flags. The graphics test compares all eight tiles against
Rev 1 for every card in every slot, including all eight wish masks.
The hundreds column uses its own glyph for 1. Digits 0, 6 and 8 reuse
flipped tiles in their bottom halves.

* The hand wish changes each of the five cards on its 96th update
  and moves on one update later. Each becomes an 8/8 Ki card.
* The level wish requires a living, eligible fighter below the level
  cap without a temporary power boost. Level, experience, rating and
  battle power update immediately. Maximum HP and Ki rise by up to
  11 and 4 per update. Current HP and Ki stay unchanged.
* The enemy wish waits 32 updates per slot and subtracts 8 HP at a
  time until it reaches half the starting HP, rounded down with a
  minimum of 1. The portable engine prevents unsigned wraparound.
  At 1 HP the original subtraction at $01:E5D4 produces 65,529 and
  the counter can loop indefinitely. The cartridge retains that behavior.

The Rev 1 comparison runs 36 cases per choice through the effect
routines at $01:E2A5 and $01:E5A2. It checks the counters, card
values, spent flag and remaining value. A separate case checks the
first step of the 1 HP loop. The comparison skips panel transfers
and the final hand display delay. The player uses a text menu and
previews the changes with cards, portraits and HP counters.

### Shenron

Card 14 uses the same HP and Ki counters as full recovery. It visits
each party member in turn, even when both stats are full. The player
confirms the entire party once and the card leaves the inventory after
the final fighter recovers.

In battle, $01:E21A checks Goku, Gohan and Vegeta in that order. At
1–5 HP the fighter enters the level queue. The stat update at $01:DCEA
still targets the first recovery slot. In a Rev 1 test with Goku first
and only Gohan at low HP, Gohan received the level and experience
while Goku gained 84 BP and his maximum HP rose from 80 to 88. With
both at low HP, Goku gained 168 BP. A power card suppresses that
fighter’s contribution to the stat gain but leaves the level queued.

The first fighter’s Ki goal is captured before the stat increase.
In the two-fighter test Goku finished at 12 of 16 Ki. The ordinary
post-recovery Ki update at $01:DDB0 applies to the final recipient.

Once recovery finishes, each call to `tick_shenron` processes one
queued fighter in selection order. A fighter at the cap still takes
a turn in the queue. Gohan can reach level 48, Goku and Vegeta 47.
The player compresses each award into a single tick and consumes the
card after the queue empties.

The CPU test runs 1,024 combinations of field and battle use, four
party orders, low HP, depleted Ki, capped levels and power boosts.
It compares counter updates, card removal, the order of recipients,
levels after each award, experience and stat changes.
It skips the fixed portrait delays. The portable player visits living
fighters and skips empty, withdrawn and fallen slots. These exceptional
rosters and exact animation timing still need cartridge verification.

### Battle power cards

King Kai and Grand Elder are battle-only cards. At $01:DF13 the
cartridge adds one quarter or one half of current BP, dropping any
fraction. When the result reaches $980000 (9,961,472) the routine
sets it to 9,999,999. Both cards set the same restriction on another
boost and on growth during recovery. The menu skips boosted fighters
when searching for a target. The original displays a refusal message.

$01:E735 chooses one of nine increments from the **target** BP.
The counter advances by that amount each update until it reaches the
target. The portable engine saves the original power separately so it
can remove the bonus before awarding experience or returning to the
field after escape.

The CPU comparison runs 110 cases across both cards, checking each
increment, the final amount and a second card on the same fighter.
It skips the sound request and stops before the refusal text. The
field test covers cancellation, separate targets, healing at 5 HP,
victory and escape. Interactions with later transformations and the
original menu timing still need verification.

### Launch’s card

At $01:E074 the ordinary Launch card (9) marks one fighter for group
targeting. A second copy cannot affect the same fighter that round.
The inventory skips that fighter and lets the player choose another
eligible ally. This leaves the separate story version (27) unchanged.

The manual command menu uses the same group confirmation as a matching
school card. Auto preserves the group flag when committing the card at
$03:8322. The next round clears both the target and the duplicate-use
restriction at $00:9222. The C engine keeps this state in the command
menu and resets it when opening the next round.

The CPU comparison covers all nine slots with 16 combinations of low
status bits. It checks activation, the menu tile, duplicate rejection,
automatic assignment and cleanup. The portable battle test follows
manual and Auto attacks through both targets and checks single-target
selection the following round. The standalone inventory test checks
cancellation and applying separate copies to Goku and Piccolo. The
original refusal message and menu redraw timing remain unverified.

### Tail and Moon

Item 20 checks for a living party member on Gohan’s growth path at
$01:A456. Confirming at $01:EB54 queues the transformation. At $05:850F
the battle finds Gohan by identity, copies his record and takes the staged
card out of the bag. The portable bag consumes one copy on confirmation
and disables further copies during the fight. It skips the temporary
inventory reinsertion at $1D:8B46.

Action $5A changes fighter 9 to 16 or 66 to 77. The multiplication at
$05:A612 keeps the low 24 bits of ten times current BP. The transformation
leaves Gohan’s committed card and initiative intact. The engine saves
his pre-transformation power for escape and victory, unwinding any earlier
power card before permanent experience gains. The ROM comparison checks
the lock, actor selection, form change, BP and reverse form lookup across
nine slots, both costumes and five powers. Tests of the portable game
also cover cancellation, duplicate cards, victory and escape.

Tail and Moon plays the transformation before the BP panel. X skips
the animation without changing the turn order or the random streams.
The Rev 1 reference uses action $5A in the scene dispatcher with Gohan
on the left and the other fighter hidden. The field test checks every
pixel of the 263 frames from the centered camera through the last
expression. The earlier setup and subsequent fade are outside this
comparison. A second capture forced fighter 66 before the change
to fighter 77. Both costumes produced identical frames. Battle
sound 27 alternates two noise
presets for 138 updates. Tests check the cue timing, sustained output
and cutoff on skip. The waveform has not been compared to the console.

Large sprites use separate placement and movement commands at
$05:CC92–CF07. In `ape_art.inc`, the four-color body tiles cover
the bottom edge of the sixteen-color face sprites. The head sheets
share tiles 0–71 and 80–87. The remaining tiles change the expression
and silhouette. The C player draws Gohan’s rise and three expressions.

### Great Ape punch

Action $6D pairs the attacker at $1E:8F32 with the defender at
$1E:8F7D. The first shot holds the body for 30 frames and pans it
out of view. The second loads the arm independently. The attacker
signals twice during the extension. On a miss the defender jumps
on the first signal and follows the projectile dodge at $1E:8266.
On contact the defender waits for the second signal and either
blocks, slides back or shakes after the camera follows the hit.
The field player uses the form and power from the start of the turn
because a winning blow can restore Gohan before playback starts.

The field test compares the upper 256×168 pixels of 1,449 frames
in eight controlled Rev 1 replays. At $05:C98F the replay replaces
action $1B with $6D. At $05:CA90 it selects Gohan (16) against
Vegeta (15) or Vegeta (17) against Gohan (9), sets the hit and grade
and keeps the defender hidden during the opening shot. Starting at
frame 901, the left and right attacks run for 155 and 153 frames at
grade 1, 178 and 174 at grade 2, 195 and 192 at grade 3, and 209 and
193 on a miss. These checks exclude the fade, audio and the lower panel
inherited from the interrupted battle. The Tail and Moon test also
plays through a finishing punch without forcing an action.

### Two Great Apes

Action $6F starts with the two bodies on independent layers. At
$1E:9069 the attacker waits for the defender to load, then rushes
across the screen as the defender backs away. The attacker jumps
to $1E:8F57 to switch to the fist. The defender at $1E:90AA
reappears in front of it. Gohan and Vegeta both use the full face
sheet for the duck and recoil poses. On a heavy hit the camera
centers on the defender before the body drops 32 pixels.

The same replay setup with action $6F and fighters 16 and 17
checks 1,924 frames starting at frame 913. The action window
excludes the status panel and fade as in the $6D comparison.
Left-side attacks last 206 frames on a miss, 207 for a block,
258 for a recovery and 289 for a heavy hit. The right-side
versions each take one extra frame. The field test also substitutes
Great Ape Vegeta as the opponent after Tail and Moon, checks the
action chosen by the turn resolver and skips the animation.

### Rushing a Great Ape

Action $6E shares its attacker at $1E:8CBE with $12. A normal-sized
fighter crosses the screen twice, moving nine pixels per step. The
first pass leaves a stationary trail on a left-side attack. During
the second pass the defender approaches from the edge. On a miss,
the Great Ape ducks and rises from the bottom of the screen. A
block leaves the attacker hovering with a surprise mark. Stronger
hits use the duel recoil with a lower starting position.

The action-window comparison starts at frame 891, after the previous
fighter clears. Eight controlled captures cover 1,593 frames with
Gohan (9) attacking Vegeta (17) and Vegeta (15) attacking Gohan (16).
Blocks last 149 or 150 frames, recoveries 190 or 192, heavy hits
213 or 215, and misses 241 or 243. The field test changes only the
opponent’s type before Auto, then checks the action, rush sound cue
and skip. The audio waveform has not been compared.

### Copy Man

Technique $40 selects action $5F. Copy Man appears alone against a
diamond pattern. The aura starts before he fades out. The new
fighter's palette takes over at frame 236 (counting from zero).
The sprite loads in strips, so the time to the last 100 frames
of radial lines depends on the fighter.

| Frames | Copied fighter |
| ---: | --- |
| 372 | Gohan, Krillin, Chiaotzu, Vegeta, Great Ape Gohan |
| 386 | Goku, Piccolo, Tien, Yamcha, Nail, Super Saiyan Goku |
| 388 | Ginyu |

The result message reads both names after the change. Copying Goku
therefore produces “Goku transformed into Goku.” The result stays
on screen until confirmation. Skipping the animation leaves the
same enemy in the same slot.

The reference runs force action $5F in the opening fight and vary
the party record read by $05:D330. The test compares all 240 rows
for Goku, then all 240 rows starting at frame 236 for the other
11 forms, for a total of 1,968 frames. These runs test animation data for
these forms independently of whether they can meet Copy Man in
the story. The field test queues the move in encounter group 23.

### Guldo and Burter

Guldo’s technique 33 (action $40) starts at $1E:8C7C. Burter’s
technique 40 ($47) starts at $1E:8C9B. Both hold pose 23 before
the 86-frame close-up. Guldo uses horizontal lines and Burter uses
vertical columns. At $1E:8CCE they join the second part of action
$12, which also plays as a follow-up through `draw_follow_rush`.
The defender waits for the attacker’s signal at $1E:8D26.

The field player selects these techniques for single-target enemy
attacks against normal-sized fighters. The first pass crosses the
screen at nine pixels per step. On the second pass a block stops
the camera, a dodge switches to vertical scrolling and a hit cuts
to the defender flying back into view. Only Burter leaves a blue
trail. He pauses for one frame as the target jumps.

The map 11 comparison substitutes the attacker before graphics
load and forces each action against Gohan. It starts on the first
unobstructed windup frame (883 or 886) and covers 2,736 frames.

| Outcome | Guldo | Burter |
| --- | ---: | ---: |
| Block | 323 | 336 |
| Recovery | 331 | 344 |
| Heavy hit | 349 | 362 |
| Dodge | 339 | 352 |

The comparison includes all 240 rows during the close-up and its
blackouts. Elsewhere it checks the upper 168 rows because the
interrupted battle owns the status panel. A separate test queues
each enemy turn with cards and checks the rush cue and skip.
Great Ape defenders and audio waveforms remain unverified here.

### Great Ape movement

The C motion functions in `melee.c` treat $8100 as a request to enter
from the edge of the next move. At normal tempo 24, speed 64 moves
six pixels per update. At tempo 21 the step is 5¼ pixels. The layer
moves five pixels each time, but the distance check retains the
quarter pixel. The battle test compares each step of action $20’s
advance and recoil against the original dispatcher for Gohan and
Vegeta on both sides at four tempos. It also checks the swaying
exit in $6B, the partial descent in $22 and immediate removal in $21.

### Vegeta’s card

Item 19 adds the temporary version of Vegeta (fighter 74) in the first
empty slot. Fallen and withdrawn fighters keep their slots. Vegeta joins
at level 17 with 250 HP, 58 Ki, 24,000 BP, defense 30 and rating 5.
He uses school 3 and the techniques for fighter 74. His commands are
available immediately. Calling him preserves earlier support effects
and locks the other Vegeta cards for the battle.

Auto can draw a separate card for him if the party has already used
all five. Ordinary victory experience skips fighter 74. The guest
leaves on the return to the field, without replacing the permanent
Vegeta record. The portable player goes directly back to commands
and omits the original arrival sequence.

The comparison enters $01:EA9E for all 512 combinations of occupied
slots, including knocked-out fighters. With any vacancy the party
slot, fighter data and count match. With all nine occupied, Rev 1
overwrites the last fighter. On Namek (map 9, flag 3 set), eight
regular fighters can travel with Cargo in slot nine. Vegeta takes
Cargo’s place for the fight. The next enemy deal ($01:F802) marks
the substitution and the field return ($06:E942) initializes Cargo
again at 51 HP and 6 Ki through the recruitment routine ($03:BB46).
The C engine restores Cargo on victory, flight or escape. It still
declines the card if a full party would lose a regular fighter.

A field test calls Vegeta after Launch, checks
the duplicate restriction, selects him manually, switches to Auto
and plays through victory and return.

### Yajirobe’s card

Item 18 selects one enemy with the same cursor as Grandpa Gohan.
X cancels before confirmation. The card sets one pending target at
$01:EA70. While that attack is pending, $01:A456 locks other copies.
A further copy is available on the next round.
The portable bag consumes the item on confirmation. The cartridge
temporarily appends it again while the assist waits to act.

At $1D:8B46 the helper draws from fighter 83’s rank and suit tables.
At $1D:8B7C he interrupts when his attack rank equals or exceeds the
next actor’s. Defense and rating do not break this tie. If nobody
is left to act, the helper still gets his turn. The temporary record
at $1D:8BDC gives him 750 BP. If his target has fallen, $05:AD9D
scans forward in slot order and wraps around. The original actor
remains eligible for initiative. The assist never takes a party slot.

The CPU comparison covers five starting targets and 128 random seeds
each. It checks the card, both random streams, higher ranks, ties,
target replacement and temporary fighter data. The portable player
uses the shared hit and damage routines and shows the portrait, card
and result. Yajirobe’s action $6B animation and exact impact timing
remain unverified. The field test covers cancellation, consumption,
Auto and resuming ordinary turns.

The bag test removes each possible slot from inventories of one to
24 cards. It compares all 300 results with $01:C639, including the
spent wish flags that move with each Porunga card.

### Piccolo’s card

Item 29 lets the player inspect an enemy’s card before committing.
The target list skips empty positions in screen order. Pressing Z
starts a 48-update delay. The effect then sets attack, defense and
suit to 1 and shows the new card for another 48 updates. The player
can spend another copy in the same round.

The cartridge applies the change at $01:EDC6. It calls the enemy
command routine at $03:8F5F from $05:80BD after card selection. The
portable engine prepares moves when the command menu opens. It saves
each enemy’s starting position in its technique pattern so a changed
card can replace the pending move without advancing that pattern.
The new suit causes a basic attack with automatic targeting if the
enemy’s school is 1. Initiative uses the updated card too.

The comparison runs $01:ED2E and $03:8F5F for all 31 nonempty
formations and five starting columns. It checks the selected slot,
card values and resulting command. The portable player uses English
prompts and a compact preview. The field test covers cancellation,
field restrictions and using two copies before committing a turn.

### Grandpa Gohan’s card

Card 7 (じいちゃん) adds one missed action to an enemy. The cartridge
looks up a column at $01:9DBC using the order 3, 1, 0, 2, 4. The
portable menu skips empty positions and leaves the fighter selection
unchanged when the player cancels. The outer two fighters occupy
background tiles. The other three use sprite coordinates.

$01:DFE3 increments the seven-bit duration without replacing the
technique that set it. At 127 the timer wraps to zero, with the
disable flag still set until the round ends. The CPU comparison
checks all five columns with an inactive timer and every active
duration, 645 cases in total. At $01:A456 the menu locks every other
copy after use. The next round clears this restriction at $00:8FB6.
The encounter test adds a turn to an existing technique effect and
checks that the target resumes acting in the third round. The field
test covers field restrictions, cancellation and selection across
gaps in a three-enemy formation.

The portable prompt adds an English counter for queued skips. The
original prompt timing remains approximate.

### Dragon Radar

Item 23 opens a reusable field display. The player pauses movement and
encounters while the dial is open. Press Z to cycle the four ranges or
X to close the bag. The English controls at the bottom are a host addition.

The engine selects a list of Dragon Ball locations for the map. Carried
balls move to the center. Maps 16 and 17 have their own story-dependent
locations. In most interiors the center is the outdoor entrance, stored
at progress offsets $DE–E1. Older portable saves use the current position
until the party enters another interior. Map 10 uses the current position
even underground. Room layouts 51 and 52 populate a separate list which
the original projection routine skips.

At the closest setting one radar pixel covers 16 world pixels. The
other ranges use 32, 64 and 128. The game complements negative offsets
before dividing, then clips the points using a radius table. A signal
can blink for eight frames and disappear for eight. The center cross
has priority over signals. The two button poses use different tile
orders where the button and stem overlap.

The ROM tests compare 15,872 scans and composite the cartridge’s
sprite records for all 16 combinations of zoom, flash and button pose.
The portable version draws the dial immediately and uses a two-frame
button press. It mixes the two voices of field effect 10 to mono and
plays field effect 12 on zoom. Sound tests check duration and audible
output. Exact audio, controller timing and map transitions outside the
tested routes remain unverified.

### Flight card

Item 22 starts event 72 at $01:EBA1. The bag closes and the party
waits 32 ticks. Flag 32 skips takeoff when already flying. Path 13
carries the party up six pixels at a time with the camera fixed. After
the delay the player reloads the destination, lands, clears the flag
and ends the side event. The player runs the original command list.
The map reload is immediate and the script’s sound and transition
timing still need verification.

The outdoor checkpoint and the current cave entry are separate. The
exit handler keeps the original entry map across the linked Namek
caves. Approaching map 15 via map 12 sends the party to (1664, 1504)
on map 12. Entering via map 19 instead sends them to (128, 480) on
map 19. Room exits retain the outdoor point. Portable saves store the
two positions and cameras at progress offsets $C0–CF, the preceding
map at $E5 and the saved map at $F0. Saves without the $BF marker use
their current location as the starting checkpoint.

The CPU tests run the handler on the ground and in flight for each
of 24 inventory positions. Field tests cover both Namek entrances,
the Earth cave, an indoor departure, airborne use, battle restrictions,
older saves and reloads before and after travel.

### Scouters

Items 16 and 17 share a handler. $01:AB69 sets the model and initializes
the active counter to $80. Field use at $01:E67C increments it once
and consumes the card. $02:D314 increments before each battle and
clears the active flag at 4 for A or 7 for B. This leaves two or five
scans respectively. Portable saves use the original progress offsets
$AE and $AF. A fresh card replaces any previous device.

An active Scouter bypasses the opening roll at $01:F879. Odd enemy
counts start at slot zero and even counts at slot one. Empty slots
are skipped. After a 48-frame pause, $01:E694 uses the same BP steps
as King Kai. Reaching the target exactly leaves the counter running
for another tick. $01:F410 checks the clamped reading. Power above
22,000 for A or 300,000 for B breaks the Scouter and freezes the
display one point below the limit. Skipping resolves all remaining
readings, including any overload, without advancing combat randomness.

The CPU comparison checks activation, expiry, the pause and every
counter tick at 18 target powers for both models. The overlay uses
the original six digits, sight, arrow and four meter phases. The CPU
test compares the full tile map for seven readings at five centers
and four phases. It also checks both scroll tables for 83 fighters.
The two background slots use centers estimated from the fighter shape.
The sky uses the fixed color subtraction from $01:F455.

During counting, the frame clock cues effect 37 every eight frames.
An overload plays effect 43 and holds the frozen reading for 48 frames.
Effect 30 accompanies the 96-frame flash. The portable player keeps
its English controls visible and waits for confirmation on the final
reading. It uses the field clock for meter animation and holds the
first phase at completion. Exact video and audio synchronization still
needs a full capture. The player bypasses scans during training,
sparring and special battle intros. Story exceptions still need full
route comparisons.

### Battle submenu

The fourth command (メニュー) pushes script $15 at $01:983B.
Its three choices dispatch scripts 8, 9 and 10 through $01:9870.
The Japanese opening menu is available on standard Earth flight
encounters with up to three allies. Encounters that start with compact
commands still use those controls.

* のうりょく opens the party grid. Z selects a fighter, X backs up
  one page and Z on the detail page returns to the submenu.
* ならびかえ builds an ordered list without modifying the roster.
  $01:9547 stages one 32-byte fighter record. $01:93E8 appends the
  last fighter automatically. At confirmation, X undoes that pair
  while いいえ restarts the list. はい commits the complete order at
  $01:9430. The C player also moves the corresponding field records,
  charge owner, status effects, power changes and command data.
* スピード opens at the current setting. Left and Right select 1–5.
  $01:96AD saves the zero-based choice to $01D0. The portable save
  uses progress byte $D1 to distinguish an explicit fastest setting
  from an older blank pair. Older saves default to 3 as at reset.
  The ordinary printer selects three, two or one glyph per update,
  then one every two or four updates. Inserts have their own limits.
  The portable player applies this setting to victory, experience,
  card and level announcements. Other dialogue and attack sequences
  still use their existing timings.

The CPU tests compare six whole tile maps for the command labels,
including the version without Run. They check all three script choices,
all five initial and saved speeds, and 45 party orders across one to
nine fighters. The order comparison stops before the original name
redraw and guest cleanup. Frame timing of the submenu transitions
and the complete audio sequence remain unverified.

### Field commands

M opens the field menu. $01:8908 selects among Talk, Search, Fly,
Cards and Menu on foot outdoors. Flying uses Land, Cards and Menu.
At $00:982C, buildings, interior maps and King Kai's maps select
window 71 and block 74 for Talk, Search, Cards and Menu. The F shortcut
uses the same takeoff rule. Tests run the cartridge's window selector
with every map code both inside and outside a building. The Earth cave
replay starts dimming at scanline 71. The four-row layout and animation
were also checked at the Earth trainer.
The first dimming pass there starts on scanline 56. The trainer
continues moving behind the window. Cards and settings both return
to the selected row when cancelled.
Talk and Search use separate character and scenery queries.
The Z shortcut still checks both and handles building entry.

On the Continue route, the map clock runs at half speed for 18 ticks
as the menu opens. The background darkens by 12 levels per five-bit
channel. The window appears at tick 21, the two party portraits at
tick 22 and the cursor at tick 28. The water palette stays fixed
during the selection and altitude change. The portraits disappear
one frame after the command window. F bypasses the menu directly.

The outdoor shade effect uses scanlines measured on the Kame House
route. The renderer does not simulate CPU timing
within a frame. Cancelling four frames later in a separate trace
cleared the shade at scanline 53 instead of 40.

$01:8F4B dispatches the five settings. The first choice displays the
current hand without drawing from the deck. $01:904B draws five backs
and $01:907C turns one card over every 17 ticks. The CPU comparison
checks all 103 maps from the initial backs through the final pause.
The last card turns at tick 85. The original accepts confirmation
or cancellation after tick 102.

The `field_hand_equivalence` test checks 1,118 displayed frames on
Namek. The backs reach the screen one frame after selection, then
each flip follows at 17-frame intervals. An early press during the
reveal leaves the sequence running. Afterward, confirm closes the
menu and Back restores the settings list. Both routes preserve the
five cards and their order.

After an unsuccessful escape, $01:C492 reduces attack and defense
by one on each of the five cards, with a floor of one. $01:98DF
keeps Run locked if every rank is now one. Otherwise it clears the
lock and preserves the other battle flags. The graphics ROM test
compares `weaken_hand` with these routines for all 1,024 combinations
of ranks above or at the floor after the penalty. It checks four menu
modes per hand, including the choice of replacement window group.

The field Stats command fades the current menu out, clears the map
and fades the party grid in over black. Vacant positions leave black
holes for portraits. Selecting a member replaces the text one frame
before the portrait sprites. The technique cursor moves the Ki cost
and arrow together. Back restores the selected member. Confirm on a
fighter page returns directly to the map.

The `field_stats_equivalence` test compares 3,156 frames across four
Namek routes. These cover Piccolo’s technique costs, backing out of
Goku’s page, trying a vacant position, and wrapping both axes of a
full grid to select Cargo. The test checks the roster after each route.
A full grid takes one extra frame to load. The last shade change on
the return to the field is calibrated to scanline 74. Delaying confirm
by 20 frames in a separate trace moved it to scanline 70 for a single
frame. The renderer does not model the CPU timing behind that shift.

[Menu names](../cartridge/names.c) at $02:AB66 share 44 pointers
between the party names, credit label, status headings and prompts.
Three entries point to the same credit label. The graphics test runs
the original name writer at $01:BC09 for every pointer and compares
all tiles with `write_card_name`, including kana marks one row above.
It also checks both directions of the hand cursor at $01:BD84 in
the field and for each remaining hand size in battle.

The field and battle menus share the same grid and order editor.
Field reordering moves the active records in the persistent party.
The battle version also carries temporary effects, planned moves
and targets along with each fighter. The tests compare 45 permutations
against the cartridge routines.

The [party order routines](../cartridge/hand.s) at $01:939B–96AC
copy all nine records to WRAM at $7E:3800. Back restores a name by
growth path. The C player keeps a list of selected slots and leaves
the active records unchanged until you accept. When you undo a single
pick the cursor stays on the same fighter. Back at confirmation first
restores the automatically selected fighter, then your previous pick.

The `field_order_equivalence` test compares 3,325 frames on Namek.
Three routes start with nine members including Cargo. They accept a
new order, reject it and back out, or undo two steps and choose again.
A fourth swaps Goku and Piccolo in a two-member party. Each route
compares the final fighter IDs and growth paths with Rev 1. The old
portraits stay behind the lists until the window closes. Reopening the
menu shows the new portraits. The first and last shade scanlines use
measurements from these saves and can vary on other maps or timings.

The message speed window opens two frames after selection. Its cursor
appears seven frames later. Left and Right wrap across the five speeds.
Confirm applies the choice and closes the command menu. Back restores
the settings list and leaves the old speed in effect. Save slots store
the zero-based index, so the fastest choice is zero.

The `field_speed_equivalence` test compares 5,214 frames on Namek.
Each of the five speeds runs from opening the field menu through the
first page of Cargo’s plea. The two fastest settings start the portrait
one frame earlier. A sixth route moves the cursor and cancels all
three menus. Each route checks the selected speed against Rev 1 and
reloads it from a separate portable save slot. The closing shade
positions were measured on this map with two party members.

The Save command shows the original confirmation and slot labels.
The host handles storage and reports the outcome. Linux uses the same
battery file as F5. Browser builds select the corresponding slot and
ask before overwriting an occupied slot. Only a successful write opens
the $01:A674 completion message. Press Z to dismiss it. Cancelling
or failing a write returns to the selected slot for another attempt.

The `field_save_equivalence` test compares 3,945 frames with Rev 1
on Namek. Three routes write the first, second and third slots, including
wrapping upward from the first to the third. Two more routes back out
of the slot list or answer No. Both menus take two frames to open.
The slot list leaves the right edge of the question visible. Back takes
six frames to uncover the question and four to restore Settings.
The slot cursor locks before the completion notice appears.

For each successful write the test compares all 254 bytes of progress
and all 13 roster entries (416 bytes) with the cartridge. It checks
the other slots, corrupts the primary on copies of both batteries and
checks backup recovery. The portable player still needs its own file.
After the hero records it stores extra state for exact movement,
animations and scripted encounters. These tests use a two-member
party and a portable save as the initial Continue slot. Other maps
and rapid input during window changes can have different timing.

The reserve party order at $7E:2AA0 is separate from the battery order
at $0190. The graphics test exercises all 512 combinations of surviving
fighters against $03:E514 and $03:E539. It also checks that $03:E490
copies a full 32-byte record to the sparring opponent slot at $7E:2B00.

The load preview renderer follows $01:B35D, $01:B434 and $01:B453.
It checks the first three party records and packs available fighters
into consecutive rows. The CPU comparison checks every tile for each
of the eight fighter combinations, an empty slot and a damaged slot
in all three positions. The slot badges reuse their left corners by
flipping tiles horizontally and vertically.

Press M at the title to read the three portable slots. The title timer
pauses while the list is open. The player validates each record using
the same restore and rendering checks as F9. Where a primary checksum
fails, a valid backup supplies both the preview and the loaded party.
Each selection uses a snapshot so a concurrent browser save cannot
change the party between preview and confirmation.

$03:E80C draws the list and the party grid. $03:E8BA selects a record
and $03:E90F confirms the choice. Continue reveals the list with a
mosaic fade. The cursor appears at tick 56. The M shortcut opens the
list immediately. After the player chooses a valid slot the list fades
out, the party grid begins fading in at tick 58, and the 65-tick wait
starts at tick 89. The prompt appears at tick 154. The displayed arrow
updates every eight ticks at $01:D206. Empty portrait cells expose
the black background. After confirmation the prompt fades out
and the screen stays black for 79 frames before the map fades in.
Continue faces the player down and stops aerial movement. In the
cartridge record at offset $BC, bit 0 selects flight, bit 7 draws
the airborne player, bit 5 indicates a stop and bit 6 selects boost.
Direct quick-load preserves the saved motion and animation phase.

After Continue, the 32-frame cycle that drives the water, poses, shadow
and aura continues from the map fade when movement starts. It runs
independently of the encounter clock. The scrolling background uses
two adjacent 32 by 32 tile maps. As the camera moves, the field code
updates one row or column at a time. A strip can briefly show old tiles
along the bottom edge before the next transfer. Rendering directly from
the world map would replace them too early. Quick-load refills the window
from the saved camera position. Scripted camera jumps and map changes
end this scrolling mode.

### Menu windows

The field and battle screens share 80 window records at $02:E0F2.
Each stores a size and a byte offset into the 32-column text layer.
$01:BE70 reads a group from $02:E322 and copies its window IDs to a
16-byte stack slot. $01:B72B computes variable heights from the party
size or visible card count, then calls $01:B55A to draw borders and
fill the interior. The C renderer draws the groups in the same order.
The comparison runs all 49 groups, including all nine party sizes for
both variable party layouts and all 24 inventory counts on their last
page. Each of the 88 cases compares a complete 32-by-32 tile map.

$02:E232 gives each window a cursor count and starting tile.
$01:B90F advances two rows for a vertical choice or two columns
for message speed. Variable lists use their live row counts. The
tests compare both arrow frames in 310 cases across the table.

### Party and fighter status

Script 8 selects page $0F through $02:E39A. The page dispatcher at
$01:A4EB calls $01:A77B to draw the dividers and headings. $01:90D4
fills in level, HP, Ki and BP. The three rows and three columns wrap
independently at $01:BD44. The cursor can visit an empty slot, but
only an occupied one opens a fighter page. $01:92B6 substitutes a
zeroed display and a flipped four-tile marker for a fallen fighter.

$01:A808 adds speed, total experience and the amount still needed
to level up. Both experience values use seven digits. The next
threshold comes from the following growth row. At the level cap
and for fixed-stat recruits the remaining amount is zero.
$01:A976 adds the name by party identity. $01:A9D0 draws the school
symbol and portrait, and lists the current form’s techniques.
$03:86F3 maps a zero move to たたかえません (cannot fight).
The Ki display uses the selected move’s base cost.

The two icons beside the level indicate a disabled turn ($01:C06C)
and a power card ($01:C07B). During Body Change, $01:B179 borrows
technique list $65 for the names and $01:B191 restores the fighter
type. This hides the Body Change technique itself. Ki lookup still
uses the current body. The ally keeps the original school and name.

$01:C75B selects a portrait palette by growth path. A marked fighter
or the ally in Ginyu’s body uses palette 5, loaded for that fighter.
The other two palettes are shared. Each portrait spans two strips of
tiles in VRAM. The first holds rows one and three, the second rows
two and four. The portable player draws the decoded pixels directly.

The portable field shortcut opens group 8 directly. It uses the current
field party and leaves the map visible through transparent tiles.
The lower five tile rows start at $2400 on the field and $3D40 in
battle. Group 12 opens the four fighter windows. Confirming on that
page closes the field display or returns to battle settings. Back
returns to the same party slot. The grid returns to the settings list
when opened from the menu, or to the map when opened with A.

The CPU comparison checks 36 directional moves and 2,356 complete
status tile maps with their frames. Field and battle each cover nine
party sizes and 1,163 growth level and technique selections. Twelve
additional battle cases cover Body Change. Tests also compare all 16
tile entries of each occupied portrait and three palettes with Ginyu
as the special case. Portrait transfer timing and the backgrounds
behind vacant cells still need full scene comparisons.

### Enemy status

At $01:97A1 the game tests a new press of bit $40 in $47. It plays
effect 2 and pushes script $1A, which selects page $2A at $02:E3C4.
$01:97F4 watches the held bit in $43 and pops the page on release.
The portable player maps this to holding F at the main battle prompt.
The English control strip is specific to the portable player.

An occupied center with ID 53–56, 78, 99, 100 or 104 (Frieza) blocks
the page and plays effect 38. This cue has two voices lasting 23 ticks.
The CPU test checks the sound request for all 105 IDs with and without
the occupied flag. The sound test checks duration and audible output
after the first three ticks.

$01:AF27 lists occupied enemy slots in screen order (3, 1, 0, 2, 4).
An empty slot leaves a gap. Nonzero BP is visible with either model
or no device. Without a Scouter, $01:AFE4 scales HP to a 32-pixel
gauge and leaves Ki blank. The last charge still gives exact HP and
Ki until the battle ends. An overload cancels both readings and card
visibility, including when the player skips the scan.

$01:F83D draws each revealed card using the same face routine as the
player hand at $01:C1D0. Model A checks for zero at $0C40. Drawing
a replacement hand or calling Vegeta at $01:EABB ends that reveal.
Model B ignores the counter. The CPU test compares all 1,024 tile
words after $01:AF27 for 315 cases across the three device states,
varying formation gaps, names, card values and the round counter.

$01:AE52 uses the same HP rules on the target list. Names start in
column 16 and HP in column 24. $01:AEC0 redraws the selected hand
card at column 10, row 23. Item targeting skips this redraw when
$073B has its high bit set. The CPU test runs the same 315 cases in
both modes, comparing the entire tile map including the card face.

### Bubbles

Bubbles (item 21) blocks five successful random encounter rolls. A
failed roll, a pause in movement or a scripted fight costs no charges.
Using another copy restarts the effect. Portable saves preserve the
remaining rolls, including the special expiry roll.

The card handler at $01:EB73 sets $01BE to $80. The encounter selector
at $02:D289 checks this byte before checking for a story interruption.
The counter at $02:D33C returns carry set at $81 through $85. At $86 it
clears the byte and returns carry clear. That sixth roll goes straight
to an ordinary fight even if Frieza would have interrupted. The next
roll goes through the usual checks.

The CPU comparison covers map IDs 0 through 24, including both Namek
interruption paths. The field test forces six successful rolls on Earth
with a save and reload after the third.

### Support cards that change the hand

Use the same inventory on the field or before committing a battle
command. The field hand carries into the next encounter. In combat,
the item acts on the active hand. The host skips ineligible targets
and consumes one item when the effect completes.

| Item | Effect | Update of change | Total updates |
| --- | --- | --- | --- |
| 10 | Set attack to 8 | 128 | 224 |
| 11 | Set defense to 8 | 96 | 192 |
| 12 | Set suit to technique (5) | 96 | 192 |
| 13 | Replace all five cards | 96 | 256 |
| 25 | Swap attack and defense on all five cards | 96, 224, 352, 480, 608 | 640 |
| 28 | Change one card to 8/8 wild in battle | 96 | 192 |

Turtle ($01:EC51) leaves the suits and card order alone. Goku
($01:ECED) rejects only a card already at 8/8 with suit 7. The wild
symbol uses layout $43 at $02:DFBF, separate from the seven normal
suits. Unlike a normal draw, a saved hand can contain this suit.

The timing starts on the first update after confirmation. The redraw
hides one card every 16 updates starting at update 16 and reveals each
128 updates later. The host draws a temporary red back for hidden cards.

The ROM test enters $01:DBDC for 80 trials per effect. It checks
rejection when the selected value is already set. On accepted uses it
compares all five cards, their hidden flags, both random streams and
the completion state after every update. The standalone host supplies
its own input timing and phase, so a live redraw can differ from one
in the original game. The route tests supply all six items directly
and check cancellation, consumption, targeting and field restrictions.

### Support-card shops

The field checks surface $44 to reach one tile farther across a counter
($03:9BB1). The speaker’s script opens the service. Script 27 looks up
stock by building, and script 29 starts training. In building 9, script
31 ends on advice about cards. The portable menu adds English labels
for the two branches of action 11. Heal Party opens script 28 and
Card Shop opens script 27.

The room tests load interiors directly, buy the first item at each of
34 merchants, start a match at 18 trainers and check nine healers.
They position the player near the counter on layout 54. These checks
do not establish that every doorway is reachable in normal play.

Scripts 28, 40 and 44 refill HP and Ki and fade the room out and back
with a 64-frame hold. Scripts 95 and 219 use a 96-frame color sequence
instead. X skips the effect and resumes the script. The ROM tests check
fade waits and color selection across all 256 starting frame values
for the flashes. They do not compare every composited pixel.
Some route tests preserve the random streams across recovery to replay
fixed battle commands. In play the streams keep advancing.

On Earth, building 7 uses speaker 14. The field test starts outside at (708, 1116), enters,
walks to the counter and opens script 27. It browses both pages, cancels
a purchase, buys the second card for six credits and sells it back.
Separate checks cover rejected sales, insufficient credits and a full bag.

The card names, portraits, dialogue scripts, font and cursor artwork
come from the C engine.
The six-slot grid reuses the card offer window. The English price
confirmation, credit display and timing of follow-up prompts are
provisional. The balance and inventory change on confirmation.

Call `load_card_shop` with the building number to load the merchant's
stock and all 40 prices. The engine uses 34 buildings and
17 shared lists in `src/engine/support.c`. The cartridge builder writes
that same catalog at $03:982F. Custom shops can
supply a `CardShop` directly.

Script 27 shows the balance and asks whether to buy or sell.
`answer_dialogue` returns `ACTION_BUY` or `ACTION_SELL` and ends that
cursor. B continues to the merchant's farewell. Selling with no cards
redirects to script 366. At 999 credits the prompt stays open when the
player chooses to sell. Use `move_shop_cursor` with the stock count
for purchases or inventory count for sales. It returns an absolute
slot across pages of three rows with two columns each.

Pass the selected slot to `buy_card` or `sell_card`. The result gives
the next script number unless it is `TRADE_INVALID`. Purchases check
capacity before funds. Successful purchases copy the complete stock
entry. For script 81, use `shop_price_digits` to fill the three bytes
of insert $F8. Sales reject protected cards and cap the balance at
999. The C function closes the inventory gap immediately. The original
finishes that step during the following prompt.

The field player uses script 80 for the stock list and 69 for sales.
The balance appears below the merchant at the lower left. The selected
card appears under the grid with its point value. A commits the trade
immediately. The grid cursor stays in place while the receipt prints,
even when selling the last card in a row. The second choice on the
repeat prompt ends the conversation.

`shop_equivalence` resumes a save outside building 7 in the Rev 1 ROM
and compares all 5,999 frames of ten routes against the C player.
Each starts when the indoor command menu opens. The test aligns C
input with the update that consumes the button on the cartridge.

| Route | Frames | Result |
|---|---:|---|
| Buy the second card | 714 | 40 credits drop to 34, then the stock list reopens |
| Sell the second of two cards | 535 | 40 credits rise to 46, then the first card is selected |
| Offer the Dragon Radar | 535 | The merchant refuses it and the cursor returns to it |
| Try to buy with a full bag | 615 | The merchant returns to the greeting |
| Try to buy with no credits | 615 | The merchant returns to the greeting |

The following routes continue through dismissal of the merchant window
and the return to the room. The tests check the balance, bag and party
portraits after the conversation ends.

| Route | Frames | Result |
|---|---:|---|
| Cancel at the greeting | 381 | Farewell, with no trade |
| Cancel the list and then the greeting | 681 | The greeting returns before the farewell |
| Cancel after buying the first card | 821 | The bag keeps the card and the balance stays at 30 |
| Sell with an empty bag | 401 | The merchant explains that there are no cards to sell |
| Sell the last card and leave | 701 | The bag empties, the balance rises to 50 and the greeting returns |

The exit tests also compare the move, confirm and cancel cues with the
sound commands sent to APU port 1. They allow for the delay between a
sound command and the corresponding screen update. They do not compare
audio samples.

The second-card purchase lets the greeting print normally. The other nine
accelerate it with A. The cursor blinks every eight frames. When the
player changes cards, the badge changes immediately, the new portrait
tiles appear two frames later and their palette follows one frame
after that. The test checks the full screen throughout those changes
and verifies that refusals preserve both credits and inventory.

Portable tests also exercise all five message speeds with and without
acceleration. A press while the list is printing must leave the bag
and the balance alone. A separate sale test starts with seven cards.
After selling the only entry on page two, the next selection is the
sixth card on page one, matching the decrement at $03:A7F5.
The ROM comparisons do not cover every speed, other rooms or exact
sound timing.

The CPU tests check 330 listings, 1,320 purchase attempts, 160 sale
attempts, 128 buy/sell prompts and 4,800 cursor movements. A portable
route visits building 7, buys card 1, lays out the receipt, and sells
the last card to recover the initial 30 credits.

### Searching the field

`search_scenery` implements the object path of $03:9FD7. Pass the
player's position and facing, the current scenery array, the dialogue
book and the random byte used for quantity selection. Objects 160–210
use a fixed search area extending from −12 through +11 on each axis
around the facing probe. Earlier occupied slots take priority.
The script can update the object in place, so keep that array loaded
through playback. Use the same story flags when reloading the map.

The returned script starts a normal dialogue cursor. The search fills
in the named card, amount, optional acceptance flag and selected slot
on `DialogueState`. For a conversation with a person, copy the
`acceptanceFlag` from `TalkResult` instead. Object 171 selects the
first card without attribute bit 2. The original checks slot zero
even with an empty inventory. With cleared slots this offers card
zero, and confirming sets the flag while the count stays zero.

On a miss, call `search_terrain` with the surface from `check_ground`
and the building number, or `NO_DIALOGUE` outdoors. The special cases
include map 12 and buildings 40 and 59. A result can request a field
event or supply a script such as the default empty search, script 6.

The tests compare 6,528 object searches with $03:9FD7 and 20,736
surface and room cases with the routines following the ground probe.
Two portable routes search object 186 on map 2 and object 194 on map
10. They collect card 22 and 40 credits respectively, reload the
maps with the updated flags and verify that a second search returns
script 6.

### Japanese text and support cards

The standalone preview reads a script number and an optional hexadecimal
token for the first named insert. For the first conversation in building
0, run this after the engine-only build.

```sh
build-engine/dbz-dialogue --script 19 first-house.ppm 4019
build-engine/dbz-dialogue --script 63 training-menu.ppm
```

Neither preview needs a ROM. The optional token `4019` selects support
card 25 in hexadecimal. [The name tables](../src/engine/names.inc) also support fighter names
(starting at $8000), move and training names ($2000) and three short
labels ($1000). The optional legacy ROM argument only validates the
input file. Both forms render using the C tables. The first PPM stacks six pages in reading order. Each page keeps the original
horizontal positions, with a tile of padding above and below. The preview
uses palette 1 at $08:DD4C and fills gaps with its paper color. It uses
two dots for unspecified dynamic values. It omits the window,
timing, menu branches and action execution. Choose a new output filename
each time.

The eight directories in [messages.inc](../src/engine/messages.inc)
map 942 slots to 791 distinct texts. To change the training menu, edit
message 670. A space skips one tile and `\n` starts the next row.
`{face:14}` selects a portrait. In paired dialogue use `{left:14}` or
`{right:14}`. Use `{page}` between pages, `{prompt}` for a choice,
`{shout}` for the triple exclamation glyph and `{insert:0}` through
`{insert:5}` for substitutions. The encoder appends the final terminator.
Message 26 shares the end of message 25. Both use `NAPPA_CHALLENGE`.
The fixed Rev 1 build checks the total size of each bank. The host
preview allows length changes within the 256-byte buffer and screen limits.

For a text cue, pass a `MessageBuffer` to `dialogue_message` and keep
it alive through the final page. The call resolves the starting column,
row and portrait format. `layout_text` starts at a caller-owned byte
offset and returns one page, stopping at a page break, a prompt or the
end of the message. Pass the updated offset back after a page break.
It preserves gaps and places kana marks one tile above the base glyph.
Portrait IDs and sides are returned separately. Tokens $F6–$FB consume
the caller's six optional strings. `dialogue_insert` resolves the named
strings for $F9–$FB in a caller-owned `NameBuffer`. Keep a separate
buffer for each active substitution. Codes $E0–$E7 do not occur as commands in the
tested field messages and are unsupported.

`load_text_font` expands the 384 two-plane tiles at $08:8000.
`draw_text_row` produces 256 palette indices for one row of pixels.
The CPU test uses the original decompressor and tile interleaver,
then runs the text positioning, glyph and insertion routines for
685 message references across 971 pages. It compares tile words,
prompt positions and pixels. The test uses sample numbers and card
25 for dynamic strings. It isolates the text layer from portrait
frame drawing.

For pages with a portrait, call `place_portrait` with the message format,
map and alternate story flag. The preview uses the default appearance.
Map 48 can substitute speaker $93 for $74. The paired format places a
single face on the requested side. `load_portrait` returns a 32×32 image
and 16 colors without accessing the ROM. In `portrait_pixels.inc` a dot
marks transparent index zero and digits 1 through F select colors.
`portrait_tiles` emits sixteen 8×8 tiles in row-major order.
`encode_portrait_pair` converts two faces to the strip order and
separate bit planes expected by the cartridge compressor. Each compressed block holds
two faces, with the top and bottom tile rows of each 16×16 quadrant
stored in separate strips. The graphics test compares all 152 entries
with the original palette loader, pose and queued graphics at $01:C987.
The preview draws only faces requested on the current page.

Action 12 at $01:D6D5 calls $01:C671 to append a support card.
`give_support_card` uses the C attributes matching $01:C584 with the special
case for card 26 in scene 5. A full inventory returns `SUPPORT_FULL`
without changing any card. The caller still handles the replacement
menu. The CPU tests compare all 40 card types at sizes 0–24 in two
scenes, including all occupied and vacant slots. They also compare
950 removal cases, 1,000 payouts and both healing effects across all
512 combinations of living party slots. The engine route tests play
through scripts 39 and 180 with full inventories, exercise the retry
path in script 19 and resume dialogue after healing in script 28.

## Contacts and event selection

The portable interaction rules in `src/engine/interaction.c` operate on
positions, facing, object bounds and event availability. Both searches
move the probe four units down, left or right, or eight units up. The
negative edge of each hit box is inclusive and the positive edge exclusive.
The earliest overlapping slot wins, including a slot whose action is blocked.

- `find_contact` scans the 32 world objects. Two object kinds can change maps
  without pressing the action button. Other outcomes include a blocked
  attempt, selecting the object's ID and starting event 44 on map 11.
- `find_walker_contact` scans the 16 animated characters. The Rev 1 adapter
  reads 61 event pairs beginning at $03:F0E9. For character IDs 61–71
  the original lookup continues into the bytes of the following routine.
  The adapter reproduces those eleven reads from the supplied image.
  The first byte can disable the entry,
  allow it unconditionally or suppress it when a flag has already been set.
  An already active event can also prevent a new one from starting.

The tests compare the carry returned to the caller and ten state bytes
covering the target, map, event, scene and command. They run 16,384 object
queries and 4,096 character queries against the original ROM, plus all
72 character IDs with flags clear and set. The separate
timing tests compare 256 scans through the selected action boundary.
Names such as map and event describe observed uses. The tests do not prove
that a selected script runs to completion.

During desktop verification the host evaluates portable rules beside the
timed game and checks the results when each routine returns. The timed
host still relies on original code for some dispatch and event handlers.
The engine-only library can run the same queries with caller-provided
objects, poses and event rules without loading a ROM.

## Compressed graphics

`unpack_graphics` reads a 16-bit length followed by groups of eight tokens.
A set flag selects a literal. A clear flag selects a 12-bit distance and a
length of three through eighteen bytes. The decoder copies overlapping
matches forward. It rejects truncated streams, invalid distances and writes
past the declared size. `interleave_tiles` arranges each pair of eight-byte
planes into rows. The timed host uses that same row mapping.

`graphics_equivalence` takes the 33 distinct block addresses seen during
the flight replay. For each block it runs the original decompressor and
tile routine with both available destination paths ($C559/$C68C and
$C5ED/$C707). It compares the decoded bytes before and after interleaving.
The source list contains only addresses. No extracted assets are required.

## Replay workload

The wait rule draws once from the first stream and twice from the second
before sampling the frame signal. `advance_wait` implements one uninterrupted
iteration. The timed host uses the same sequence with interrupt boundaries
between instructions. All 256 signal values are tested against the ROM.

| Flight replay build | Interpreted CPU instructions |
| --- | ---: |
| Before the wait and world changes | 8,821,603 |
| With the wait loop | 3,210,442 |
| With wait and world changes | 2,509,794 |
| With animated characters and interaction scans | 2,113,258 |

These counts describe one replay. The timed host still executes the original
program structure, and the portable renderer runs as an independent check.
The counts cannot estimate how much readable source remains to recover.

## Random streams

`next_random` advances one caller-owned 16-bit state. The tests compare both
streams ($00:82A3 and $00:82B5) over all 65,536 seeds per stream.
`seed_effect` consumes two values from each stream for an empty slot.
The ROM test compares the six output bytes and both final seeds for 256
seed pairs at $1D:8807. The effect name and coordinate labels are inferred
from the field layout. The exact visual purpose of this slot is unconfirmed.

## Reproduce

Set `DBZ_ROM` to the local image, then run from the repository root.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
  -DDBZ_TEST_ROM="$DBZ_ROM" -DDBZ_EXTENDED_TESTS=ON
cmake --build build --parallel 4
ctest --test-dir build --output-on-failure
mkdir -p artifacts/actors
build/dbz-port --headless --verify --rom "$DBZ_ROM" --frames 5700 \
  --inputs tests/flight-event.inputs --dump-dir artifacts/actors --capture-every 5700
```

The report is in `artifacts/actors/report.json`. The portable build can
also run without an image using the engine-only instructions in the README.
Neither build emits a SNES ROM.

## Overworld terrain

The standalone `dbz-overworld` executable renders all 48 field and 16 room
backgrounds without reading a ROM. The engine builds all 48 outdoor
layouts and 16 rooms from the same map data as the cartridge builder.
Use `--map 2 cave.ppm` for the cave. The field maps share 432 tiles and
select ten base color schemes in `outdoor_colors.inc`. Scheme zero
uses a fixed water animation frame in the standalone viewer. The
field player cycles Earth palette 4 during free flight and the
return from an animated victory. The four eight-frame phases select the base
palette, $0C:D1C0, $0C:D1E0 and $0C:D1C0 again. Cartridge packing
preserves both animation palettes along with the original base colors.

To edit a map, follow its entry in `src/engine/layouts.inc` to a grid
of page IDs. In `map_pages.inc`, `page_sources` resolves shared IDs.
Each number in a page selects one cell in `landscapes.inc`. The four
parts of a cell are ordered top left, top right, bottom left, bottom
right. Each part specifies a tile, palette, flip and surface rule.
Edit pixels in `earth_tiles.inc` or `room_tiles.inc` and RGB values in
`terrain_colors.inc`. The room loader clears color zero in each active
palette while preserving the source colors for cartridge packing.

Earth uses a 9 × 11 layout of reusable 256-pixel pages. Each page contains 16 × 16 cells. A
cell selects four tiles from an atlas. The renderer reads a typed map and
432 unpacked tile patterns, applies horizontal and vertical flips and draws
RGB scanlines. Its four active palettes use the phase seen on frame 5,700
of the flight replay. By default the output is static terrain. Use
`--buildings` to overlay the nine starting buildings using their field
positions, sprite parts and two palettes. Moving sprites, other layers,
palette animation, color blending and brightness changes are outside its scope.

`tests/test_terrain_rom.c` checks all 101,376 tile positions against the
original routine at $06:F089. The raw RGB hash in that test was obtained by
placing each returned tile in the BG2 tilemap and reading its 64 pixels
through LakeSnes `ppu_getPixelForBgLayer` with VRAM and CGRAM from that
frame. Use the tile's own priority bit, expand each five-bit color component
to eight bits by repeating its high three bits, and hash the complete raster
in row order without a PPM header. All 6,488,064 pixels were opaque.

The same test exercises 3,072 camera positions, 512 column transfers and
1,024 row updates through the original routines. The 34-tile row may need
three transfers when the first tile lands on the last column of a screen.
The column buffer wraps vertically. At map edges the portable sampler
returns blank outside the map. The original checks for negative coordinates
and the first page past the edge, so arbitrary distant coordinates are
outside the comparison.

Desktop verification checks the initial camera at $06:F19D, the order and
positions of 35 initial column uploads and the final vertical scroll at
$06:F1EB. It compares row and column tile buffers and transfer descriptors
before return. The flight replay covers 2 camera setups, 70 columns, 178
rows and 10,834 individual tile lookups with no skips. The playable host
still uses the timed routines for these updates.

## Field movement and travel

`update_field` in `src/engine/movement.c` runs the walking and flight logic
between $00:976E and $00:978C. The caller supplies held direction on foot
and a newly pressed direction in flight. Use `FACE_NONE` for a neutral
input or an unset flight course. Flying retains the last course until
stopped. The caller also supplies the player's speed and nearby objects.

The update turns the player first. Horizontal movement tests one point
eight pixels ahead. Vertical movement tests the right foot first and
then the left foot unless blocked. Walker interaction takes precedence
over other objects. A successful movement can trigger at most one row
or column upload. The camera can move up to four pixels per axis even
when the player stands still. The returned contact and terrain flags tell
the caller which scene or event to start.

The Rev 1 adapter pairs the field atlas at $09:EFB0 with collision
rules at $06:E035 and the room atlas at $08:FA00 with rules at
$06:E575. The verifier rejects descriptors that do not match a known layout and atlas.
The host continues to run the original control flow. Desktop
verification predicts the player and camera at field entry, then compares
them before sprite drawing. The 5,700-frame replay checks 833 complete
field updates with zero terrain skips. It loads two exit lists and tests
833 potential exits without changing maps.

The portable [travel tables](../src/engine/travel_data.inc) supply 32 story
starts, 30 exit lists and 23 encounter region lists. Maps sharing a
region list can still select different pressure values and enemies.
Zone zero disables encounters. Other zones select one of 25 rows of
eight enemy groups. Some unused pointers are just past the final row.

The standalone route checks exits on foot after movement. The tests
place the player on each approach and walk into map 2 and back using
directional input. They reposition the player beside the chests to
check the three rewards and revisit them after reloading the map.
The search at (692, 720) runs event 74. Ground encounters in the cave
use the cave backdrop.

The menu route for the Oolong capsule starts with Continue on map 2
at (344, 620). Walk north four pixels and select Search. Script 56 sets
the story bit on selection. The object changes from kind 15 to 16 nine
frames later, and the displayed sprite catches up two frames after that.
Text starts on frame 19. Confirming the message adds the card eight
frames later. Searching the open capsule runs script 6 and starts text
on frame 10 without granting another card.

The title replay compares 1,258 consecutive frames twice, with and
without extra confirms during printing. It checks pixels, the story
flag byte, object kind, inventory count and the card type and attributes.
The first shaded scanline is based on observations beside the closed
and open capsule. Other positions may have different timing.

At capacity the award stays pending while bank 3 messages 42–44
show the warning, ask whether to use or discard a card and, if declined,
name the card left behind. The capsule stays open either way. Accepting
opens the same list used by Cards. Cancel returns from a submenu to the
list. The player has to free a slot before leaving it. The portable player
declines automatically if every card in a custom save is protected.

Three more comparisons cover declining (1,258 frames), discarding
the first of 24 cards (1,258) and using it to heal Goku from 3 to 80 HP
(1,359). All check every slot, including the field-use flags. The ROM
updates the list on frame 1781 for discard or 1838 for healing. The
portable simulation applies the change one frame later, in sync with
the display. C tests also cover protected-card refusal and returning
from the radar without losing the pending award. Direct interaction
outside the command menu retains the simplified replacement prompt.

Exit tables are selected before the story-dependent map variant. The
five opening shapes and the first-match rule are in `src/engine/world.c`.
The travel result includes the arrival point, previous map and saved
map. Scene loading and event execution remain host responsibilities.

`tests/test_terrain_rom.c` compares the following cases against the
unmodified Rev 1 routines.

- 4,096 combined field updates, including terrain and object contact
- 4,096 facing and movement cases, including simultaneous directions
- 4,608 collision cases across nine surface types, four directions,
  every pixel in a tile and both walking and flight
- 11,264 camera updates, including edge clamps and diagonal movement
- 48 map entries with eight story flag combinations each, plus 10,368
  exit checks that include 2,261 transitions

### Field and building arrivals

`load_arrival` loads an exit list and terrain, then starts a fresh
walking state with the camera centered and clipped to the map.
For a normal exit pass the map and coordinates returned by `take_exit`.
For a story change use `story_arrival`. Run `enter_story_map` only
when the story calls for a party change. Ordinary travel keeps the party.

The 64 layout pointers at $06:F2DE cover 48 field maps and 16 room
layouts. The 160 records at $02:E629 store building kinds and positions.
`building_arrival` uses the kind table at $02:E3FB to select a room
and applies the placement rules from $02:D97D. Buildings 50, 158 and
159 have special positions. The event branch for building 158 assumes
the upper byte of the incoming Y coordinate is zero, as it only writes
the low byte. `building_return` reads the parent map at $06:F98D and
places the player 16 pixels below the building. The event $48 relocation
at $00:92C7 is separate from this ordinary return.

Five raw points fall outside their specified layouts. They are the
story starts for maps 15 and 18 and returns from buildings 9 through 11.
The decoding functions expose the original values. `start_field` rejects
out-of-bounds points. No field or interior object list includes buildings
9–11. Scripted access and the two unusual story starts remain unresolved.

Indoor surfaces $40, $42, $43 and $45 block walking and request events
$1B, $2B, $45 and $4D respectively. Surfaces $41 and $44 only block.
`tick_field` exposes the request as a `CONTACT_EVENT`. Script execution,
saving a suspended event, room art and palette selection remain outside
this path.

The CPU test checks 32 story starts, 1,280 room entries, 160 ordinary
returns and all 16,384 room tiles, including 30 event tiles. The C route
test loads all 72 exit destinations with eight story flag combinations,
travels from map 0 to map 2 and back, and enters and leaves building 0.

## Flight and encounters

`src/engine/flight.c` owns the takeoff and landing sequences, speed
changes, and ordinary overworld encounter decisions. The caller supplies
a field state and terrain, with a list of nearby actors. The playable
host still runs the timing-sensitive code while desktop verification
compares the new routines against it.

- Call `select_flight` on a menu choice. Landing requires an open surface
  and enough space around the player. Stationary objects have a fixed
  landing radius of 12 pixels. Walkers use their individual bounds.
- Call `tick_flight` on animation frames. The sprite rises or descends
  separately from the player position. The last tick changes speed,
  clears the previous course and resumes walking or hovering.
- Call `tick_field` on movement frames. It checks the ground and nearby
  actors, moves the player, updates the camera, applies speed controls
  and checks for an encounter. Supply the zone for the current camera
  page or NULL to disable encounters. On encounter entry the scene
  controller calls `pause_flight`.

At boosted speed, $01:8136 draws an aura on odd animation ticks.
The player and aura share a vertical bob. A stopped player gets a round
aura, while moving players leave a trail behind them. The C renderer
and cartridge builder share `flight_aura` for the pose and flip flags.
The graphics test compares the resulting sprite entries with Rev 1
for all four directions across 16 ticks of motion and hovering.

The region adapter decodes the 48 map entries at $02:D4A4. The first
matching rectangle wins. Encounter pressure starts from the region's
rate and changes with flight speed. On even frames when moving, the
clock counts down to a test against the low four bits of the frame
counter. A miss increases pressure. On a hit the low three bits index
one of eight encounter groups in the zone table at $02:D6EA. Scripted
encounter overrides, battle execution and menu rendering remain outside
this API.

During fast flight, $02:D262 reads the low three bits of the first random
stream without advancing it. Four entries produce no pursuit, three add
one fight and one adds two. A pending pursuit prevents another roll.
Each return to the region sets pressure to 15. The countdown is zero
while another fight is pending and 91 after the final return. Bubbles
can skip a fight without consuming a return. The field save stores the
remaining returns in the high nibble of its Flight version byte.

### First flight from Kame House

In `tests/follow-up.inputs`, takeoff starts at frame 3042. The
first northward movement reaches y=2686 on frame 3194. The ROM
reads field counter $51 at 217 on this step, so the first encounter
check waits until the next step. That check raises pressure from
two to three. After 122 steps the clock reaches its next check on
frame 3315 and selects group zero. Starting one tick later gives
the clock an even first sample and moves the fight two pixels south.

The C test checks the player, camera and encounter pressure at every
update from takeoff to battle. The field picture follows the movement
update by one frame. The test compares every pixel on frames 3102
through 3315, from hovering to the last northward scroll before
battle. For a westward comparison, replace the north input with
`3114 180 040` and compare frame 3163 before and after a save.
The takeoff menu is outside the picture comparison.

The next 619 frames cover the alert and enemy reveal. The timed replay
continues through both heroes' commands, Goku's kick, the ocean dive
and the follow-up through the return to flight. It compares 2,670
consecutive RGB pictures from 3102 through 5771. The Earth flight entrance runs only for standard
openings on map zero. Other openings retain the compact commands.

| Frame | Action or change |
|---|---|
| 3316 | Final scroll, with the player and camera at their encounter positions |
| 3317–3331 | Terrain mosaic grows while the terrain and sprites fade |
| 3497–3511 | Sky and empty message window fade in together |
| 3537 | Message 88 starts printing |
| 3880 | Confirm the alert |
| 3892 | Show Kaiwareman in his formation slot |
| 3900 | Message 89 starts printing |
| 3912 | Confirm the enemy announcement |
| 3935 | Show party stats, commands and the live hand |
| 3944, 3976 | Choose Fight, then Manual |
| 4008, 4040, 4072 | Choose Goku, play his matching card and confirm the group attack |
| 4083–4147 | Remove the played card and slide the hand left |
| 4168, 4200, 4236 | Choose Piccolo, his card and the center target |
| 4340–4481 | Show the attack announcement with a press at 4396 |
| 4482–4693 | Goku attacks Kaiwareman |
| 4694–4726 | Blank screen while loading the dive |
| 4727–4823 | Spin toward the ocean |
| 4824–4854 | Blank screen while loading the coast |
| 4855–5047 | Splash and 37 damage, leaving 8 HP |
| 5048–5171 | Load Goku’s close-up, show it for 86 frames, then load the rush |
| 5172–5399 | Follow-up rush for 89 damage and knockout |
| 5400–5551 | Victory and seven experience points per hero, then fade |
| 5552–5771 | Return to the same spot over the ocean and hover |

The ROM repeatedly advances the first random stream once and the
second twice in the frame wait at $00:80CE. The 32 frames before
loading the encounter consumed 8,485 iterations on both flights.
The loader then left the streams unchanged until enemy setup at
$01:F719 on frame 3489. The field player advances this interval
before rolling power and dealing cards. Skipping the entrance
therefore keeps the same deal. Other flight paths may vary.

To isolate that interval, the replay starts with the two random
states sampled at takeoff and accounts for the interrupted wait.
It supplies the effective wait counts for ascent, hover and movement
in `sample_flight_clock`. The regular flight deals attack 1, defense 2
and suit 4. Delaying north by one frame deals attack 1, defense 1
and suit 3. Both checks include the two stream states after setup.

For the attack comparison the test advances the equivalent of 224,713
waits between the opening roll and action selection. Both streams
then match the original values at $05:AF84. The C combat rules choose
the action and calculate damage. The interactive player still estimates
movement and menu waits, so repeating these inputs can give other
cards or attacks.

For a heavy airborne kick over the Earth sea, the player estimates
44,483 first-stream draws from action selection to the follow-up
check. This matches $76E5 on frame 5047 of the delayed route. The
earlier confirmation in `victory.inputs` takes one fewer draw.
For the coastal follow-up knockout the first stream advances once
more and both streams run for another 31,100 waits. That reproduces
$508E and $9D33 at the card drop on frame 5461. These intervals
are estimates for other inputs. The player resolves the rolls before
showing the action. Skipping the animation preserves hero stats and
support cards. The replacement hand also depends on the return frame.

For a second comparison, keep the same flight inputs and replace
all later presses with `3560 2 100`. The test checks 420 frames
through 3735 while the second arrow continues to blink. Neither
wait changes the C player's resolved formation or random streams.
X skips the entrance. A direct battle command or a confirmation
before the alert starts skips ahead and applies that command.
The Japanese technique window uses the selected hero’s move list,
skips hidden entries and shows the Ki cost used to accept the command.
The chosen card appears on the left until targeting ends. Restoring
the hand adds four frames before the remaining cards slide into place.

The `technique.inputs` comparison takes the same flight and branches
when the player taps right on frames 4018 and 4030. Release confirm
after frame 5032 to remain in flight. The test checks 2,424 consecutive
frames from 3102 through 5525.

| Frame | Action or change |
|---|---|
| 4020, 4032 | Cursor moves to the second and third cards |
| 4045 | Four techniques appear with the first move costing 002 Ki |
| 4088 | Show the selected move above enemy targeting |
| 4115 | Restore the hand and remove the third card |
| 4158 | Piccolo can select his card |
| 4336 | Goku announces Shōgekiha |
| 4468–4495 | Clear the battlefield while keeping the attack message |
| 4496–4587 | Vertical speed lines behind Goku as he extends his palm |
| 4588–4670 | Red rays cycle behind Goku |
| 4671–4776 | Kaiwareman enters from the right, takes two hits and recoils |
| 4777–4852 | The enemy disappears and the knockout message appears |
| 4853–5068 | Victory, experience, Bulma card and fade |
| 5069–5228 | Load the map at zero brightness |
| 5229–5525 | The coast fades in and Goku hovers over the water |

Goku spends two Ki and defeats Kaiwareman for 69 damage. Each hero
earns seven experience points. The casting animation uses poses 23
and 24 from Goku’s sprite sheet. The impact uses the target’s own
idle, recoil and knockback poses. Vertical lines scroll ten pixels
per step. The camera stops after 58 horizontal steps and keeps the
last background behind the victory messages.

The two cursor moves consume two waits. To reproduce the command
timing the test supplies another 222,507 waits and one first-stream
draw before technique setup. The ROM trace gives these checkpoints.

| Frame | Routine | First stream | Second stream |
| ---: | --- | --- | --- |
| 4336 | $05:B7AC technique setup | $21A3 | $63F9 |
| 4342 | $05:AF84 action selection | $B5D7 | $91F6 |
| 4453 | $05:B5E3 accuracy | $3A67 | $0E81 |
| 4913 | $05:B131 reward after a direct knockout | $4682 | $F578 |

The player estimates 5,132 waits between setup and accuracy, then
23,579 waits and one extra second-stream draw before rewards.
Skipping the animation still awards exactly one Bulma card on this route.

The screen stays dark for one more frame after this knockout than
after the basic follow-up. The player associates this difference with
the Shōgekiha ending. Other timings may vary.

Two further comparisons use `disable.inputs` from frame 4039 through
4166. Down at 4050 highlights the four-Ki move. A second press at
4062 selects Taiyōken for six Ki. Both the arrow and the Ki count
update two frames after the input. The highlighted technique appears
above the target list before the remaining cards slide left.

A separate animation check reduces the first hit to 19 at $05:B9BD
and supplies zero for the follow-up roll at $05:BB37. This leaves
Kaiwareman alive for Goku’s 110-damage rush. The 566 frames from
4671 through 5236 include the damage window, 16 black frames, the
86-frame close-up, loading the rush, two passes and the knockout.
After Shōgekiha the rush opens in violet and the first dim phase
starts at tick 19. The comparison supplies the combat results for
this variation.

Two further replays let the combat rules decide whether to follow up.
At frame 3500 set Kaiwareman’s current and maximum HP ($0E03 and
$0E0A) to 99. At $05:B7AC on frame 4336 advance only the first stream.
Both attacks deal 69 at grade three, leaving 30 HP. The follow-up
check at $05:BB37 on frame 4879 comes 22,542 effective waits and
two second-stream draws after accuracy.

| Extra draws | Accuracy sample | Follow-up sample | Result | Compared frames |
| ---: | --- | --- | --- | --- |
| 24 | $07AF | $4D61 | No rush | 4468–4894 |
| 7 | $0C16 | $D620 | 110-damage rush | 4468–5900 |

The low five bits of the follow-up roll are one and zero respectively.
On the rush route, replay `tests/technique.inputs` through frame 5416
and release the buttons. The reward roll on frame 5297 follows 31,332
waits and one draw from each stream. $989D and $C3C8 give no card.
The 1,433 frames include the two victory pages, fade and return to
flight. The player uses
the measured delays for airborne Shōgekiha over the Earth sea. Other
enemies, message lengths and button timings can change these delays.

#### Passing the attack to Piccolo

The 24-draw variation continues without a new command. Piccolo
takes the next turn against Kaiwareman at 30 HP. Message 93 says
Piccolo continues the attack. The clouds retain the final scroll
of Shōgekiha’s speed lines, 58 steps of 16 pixels. The near layer
moves twice as far. After wrapping on the 512-pixel map the clouds
start at x = 160 and the islands at x = 64.

For the faster replay, use `tests/technique.inputs` through frame
5576. The engine selects action 3, the downward strike. Its 34 damage
at grade three ends the battle. These samples come from the ROM.

| Frame | Event | First stream | Second stream |
| ---: | --- | --- | --- |
| 4900 | $05:AF84 selects the action | $162D | $CB4B |
| 5022 | $05:B5E3 checks accuracy | $F1A8 | $C845 |
| 5457 | $05:B131 awards Bulma | $77A2 | $8A99 |

The three intervals from Goku’s follow-up check are 1,540, 5,731
and 23,918 effective waits. The player resolves the card before
playback so skipping either attack preserves the result. The test
checks both heroes and the inventory after skipping.

For the slower replay, release all buttons after frame 4808. The
unaccelerated announcement adds 14 frames. The sea shakes at
different points during the splash. The game waits at the knockout
prompt, where the arrow alternates every eight frames. Both replays
compare every frame from 4895 through 6000. Only the faster one
continues through the reward and back to flight. The measured
random timing is specific to that faster route.

#### Defensive reactions

Three more Shōgekiha replays start at frame 4468. Each includes
the same 203-frame cast, then follows Kaiwareman until the first
frame of the next turn (excluded). All frame numbers are one-based.

| Outcome | Reaction | Result window | Last frame | Frames compared |
| --- | --- | ---: | ---: | ---: |
| Miss | Fly up, return through vertical lines | 4811 | 4924 | 457 |
| Grade 0 | Shake against red rays | 4781 | 4899 | 432 |
| Grade 1 | Take two flashes and return to idle | 4757 | 4872 | 405 |

For these captures, replay `tests/technique.inputs` through frame
4392 and release all buttons. At frame 4453, set the low byte at
`$10` to zero at `$05:89A0` for the miss, or write the selected grade
to `$14CD` at `$05:B9BD` for either guard. Set `$2F` to 255 at
`$05:BB37` to suppress a follow-up. The C test changes the displayed
outcome on a copy of the cast and verifies that playback leaves the
encounter and random streams untouched. These 1,294 frames verify
the reactions against one opponent. They do not measure how often
each outcome occurs.

Other encounters can use the compact English command menu.

Free flight uses a shared eight-tick clock for pose changes and
water highlights. Earth and Kai share a blue palette. Namek uses green
highlights. Each cycle moves from the base palette to two successive
highlights, then back through the first highlight. The graphics test
compares all 16 colors with $06:EBC1 for 256 ticks on each of the 48
maps. The field test saves and reloads during the second highlight
while hovering over a cave entrance on Namek.

The shadow flickers on alternate frames
while travelling and stays visible while hovering. At $01:842E the
game samples the upper left cell of each 32-pixel square. The same
surface selects the battle backdrop and places the shadow eight pixels
lower over water or four pixels higher over rock. The flight card
suppresses the travel shadow during event 72. Takeoff and landing
draw a separate sprite at ground level.

The terrain comparison samples all 143,552 squares across the 48
outdoor layouts and checks the surface, water flag and shadow height.
It also compares sprite entries for 96 combinations of terrain, facing,
movement, animation tick and flight card use. Portable saves retain the
post-battle hover phase in a previously unused byte. Zero still
selects ordinary field rendering.

### Starting a new game

Use `new_game_party` with the loaded battle rules and player deck.
The five-card deal starts with both random streams and the phase at
zero, as at reset ($01:C236). The roster comes from $03:EA95. It
creates two level-one heroes on paths 0 and 2 with powers 416 and 408,
HP 80 and 77, and 12 Ki each. The caller can use `create_hero` for
individual recruits or a different opening roster.

The recruitment routine at $03:B203 clears previous power and Ki before
applying a single level row at $00:89B8. This makes a higher-level
recruit's starting power and Ki equal to that row's gains. Advancing
an existing hero through those levels adds the gains cumulatively.
Path 7 starts at a minimum of level 17. Paths 8 through 10 take their
experience from the shared first table and replace their other stats
from the corresponding character records at $00:8A69. The type list
at $00:8AE5 holds twelve entries. The thirteenth growth pointer has
no recruitment type and cannot create a hero.

The CPU test compares 4,725 recruitment cases across nine reused slots,
including the fixed-stat paths. Each recorded field route also requires
two `hero_creation_checks` and one `new_party_checks` comparison
covering the complete starting roster and all five cards.

`load_overworld` uses layout zero. The cartridge builder writes the
layout pointers at $06:F2DE. `start_overworld` uses `story_arrival` with map zero.
The builder writes those points at $06:FCDF. The gameplay camera is centered 128 pixels horizontally and
120 vertically, then clipped at the last page by $00:92FB. At the
opening location (2160, 2688) this gives (2032, 2560). The game restores
these coordinates at $00:8CBD after the separate tile upload camera
has finished loading the map.

### Story parties

Keep one `StoryBattleState` across related battles. Call
`save_party_power` before temporary boosts. It records living heroes
by growth path so changes to slot order are safe. Fallen heroes and
empty slots leave the saved values alone. Give `apply_story_battle_state`
the return-leader cue to fill the first free slot and save that hero's
power. A full party remains unchanged. The restore-power cue and the
enemy retreat dialogue action share `restore_party_power`.

Event 4 takes its first opponent from the saved hero on growth path 2.
Pass the select and save cues to `apply_story_battle_state`. Supply the
current first enemy for the save cue. At the opening of each attempt,
`load_story_opponent` applies the saved stats to the first enemy while
retaining the formation's card and position. Damage persists between
attempts independently of the saved party. Pass the revive and form
reset cues to `apply_story_party`. A defeated leader returns with six HP.
Transient battle commands are outside the field roster.

The ROM comparisons exercise all 512 slot occupancy patterns, including
full parties, rotating slot order and fallen heroes. The two-visit route
test supplies the damage, loss and victory to check the rematch branch
and the level award independently of combat timing. The host still
has to run the fights and their presentation.

#### Training and transformations

Event 45 trains the remaining party after the guest removals. Pass
`STORY_TRAIN_PARTY` to `apply_story_party`. It changes the forms of
growth paths 0 through 6 and applies the game's extra level increment.
A gain of two advances three levels below the cap. The original form
table has seven entries. The cartridge build writes `elder_forms` at
$03:CFFC and `reserve_forms` at $03:D249 from the same tables that
the C player uses. The C routine rejects unsupported party mixes
that would read beyond it.

Event 60 can use `STORY_FUSE_PICCOLO` to select the level 48 row on
path 2. Piccolo's ordinary growth cap stays at 47. The special row
provides absolute power, HP and Ki and leaves experience intact.
`refresh_hero_rating` recognizes this row on return from battle.
The route test checks all eight combinations of the prior visit,
training amount and transformation flags with Piccolo present.

For event 76, keep the saved party and `StoryBattleState` and call
`train_story_reserves` on the reserve training cue. The route starts
after the victory flag and checks both withdrawn and available heroes.
The ROM comparison covers all 16 reserve subsets at 47 mentor levels.
The loop at $03:D237 compares X while advancing Y and can scan beyond
the party. A leftover opponent record bounds the test fixture. The
portable loop stops at the roster boundary. The comparison covers
party stats, saved order and power, excluding unrelated memory touched
by the extra scan.

#### Temporary teams

Use `hero_available` for checks that require a living participant.
An occupied slot can hold a fallen hero or a hero whom an event has
withdrawn with HP remaining. Withdrawn heroes keep their stats and
cannot receive combat orders or victory experience.

| Event | C behavior |
| --- | --- |
| 19 | `STORY_ADD_GUEST` fills the first free slot with the path 12 guest. The party count stays unchanged. `place_story_guest` uses the player's facing for the scene position. |
| 21 | `STORY_RECRUIT_PAIR` inserts paths 9 and 10 ahead of the guest. Both start with fixed stats and zero experience. |
| 50 | `STORY_SOLO_LEADER` saves the living order, leaves Goku alone and keeps the other living members in `StoryBattleState.reserves`. |
| 55 | `STORY_GATHER_ALLIES` records Piccolo's current power and selects available allies who were outside the previous lineup. |
| 57 | `STORY_LEAD_WITH_PICCOLO` swaps Piccolo into the lead and adds available allies in the same priority order as event 55. |
| 73 | `STORY_SELECT_FIGHTERS` chooses from growth paths 3, 5, 4 and 6. `STORY_RECALL_PARTY` withdraws the temporary team and restores the previous order. |

Pass the guest, paired recruitment, selection and recall cues to `apply_story_party`. The
other three use `apply_story_battle_state` with the current count.
The paired recruitment needs three consecutive slots for the recruits
and displaced character. If a custom roster would place the displaced
character past the end, the function fails without changing the party.
The comparison against the ROM covers the active slots, reserve stats,
marching order and count. The event 73 route starts with a two-member
party and four level-nine candidates. It tries both flag layouts and
all 16 subsets, runs 30 automatic battles with fixed random inputs and
checks both cases that skip the battle. It stops at entry to event 17.

Flag 29 chooses which recruitment flags count toward completion.
Flag 35 independently chooses which fighters to omit from the temporary
team. The ROM test exercises both sets of four recruitment bits, both
selectors and the previous value of completion flag 24. It compares
2,048 combinations, calling the roster routine directly even when the
event would otherwise skip it.

#### Map rosters

Use `recruit_hero` for a new member and `enter_story_map` for the roster
portion of a story transition. The script command at $03:B1E3 searches
for the first empty slot. A defeated hero still occupies a slot. With
all nine slots occupied, the command replaces the leader. The script
also increments its count in that case. The portable function returns
the slot and keeps the array bounded to nine.

The dispatch at $03:EA1E saves occupied heroes by growth path in the
same records used for casualties after battle. It remembers the order
of living heroes separately, except on map 22, which needs the prior
order. The map number is the index at $03:EA55, given here in decimal.

| Maps | Party on entry |
| --- | --- |
| 0, 2 | New level-one heroes on paths 0 and 2 |
| 1, 7 | Heal and train path 2 or path 0 respectively |
| 3 | Create path 1 at level 5 and heal saved path 2 |
| 5 | Create paths 3–6 at level 9 in reserve, heal paths 1 and 2, train path 2 |
| 8, 9 | Restore previous order after removing path 0 |
| 11–15 | Select living heroes in order 1, 3, 4, 5, 6, 11, 12. Path 12 occupies a slot without increasing the count |
| 16, 17 | Restore paths 1, 3, 4, 5, 6, 7 to fixed slots, including casualties |
| 18–20 | Restore path 0 and train unless the caller supplies the flag from $0180 |
| 22, 24 | Restore the remembered order |
| Other entries through 31 | Leave the active roster empty |

After the new roster is assembled, `initialize_chapter` clears the
first 16 flag bytes and reloads training sessions from $03:F04F. The
Ginyu Force and Porunga maps each allow 12 sessions. Map 24 allows
15. Returning from a building preserves the remaining allowance.

The training timer resets when Gohan begins training on map 3, when
Goku arrives on King Kai’s planet on map 7 and when Piccolo takes
over on map 1. On map 5 it determines when Goku reaches Earth.
On map 1 the game also checks Krillin, Tien, Yamcha and Chiaotzu in
the saved roster and sets a flag for each unavailable fighter.

`train_to_level` accepts the desired final level. Map 5 brings Piccolo to
level 8. Below the cap a hero already at or above the target still gains
one level. At the cap the command leaves current HP and Ki alone.
Training and `award_experience` share the power, Ki, HP and rating
updates. Training sets experience to the final row’s threshold, while
battle rewards preserve any experience beyond that threshold.

For script commands, $03:851B adds the current level, the one-byte
operand and one. It wraps that result to one byte before applying the
level cap. For example, a level-one fighter given 254 wraps to a target
of zero and finishes at level two. The CPU test checks all 256 operands
at the first legal level, one below the cap and the cap for each of the
nine paths that can level up. Those 6,912 comparisons include power
and Ki overflow and a partially depleted starting HP and Ki pool.

The CPU test runs 512 recruitment layouts and 48 rosters for each of
32 map entries. It compares occupied slots, hero stats, saved records,
remembered order, map party count, all 32 story flag bytes, training
time and remaining sessions. The portable route test calls
maps 3, 5, 11 and 16 in sequence and enters battle with six heroes.
These checks cover roster changes only. They omit dialogue, travel,
plot flags and temporary status bytes. The C model uses HP to determine
survival and assumes ordinary occupied or defeated records. It does
not distinguish a forced presence flag on a zero-HP hero.

### Flight replay

`test_flight_path` consumes button presses from `tests/flight-event.inputs`
and carries the player and camera through 833 field updates in C. The
fixture supplies scene resume frames and clock values for the opening,
menus and battle. The starting position, scenery and characters come
from map zero with the story flags clear. It reads the two downward menu
presses and confirmation, then runs the 59-tick takeoff. A single up
press starts flight. The fourth encounter check while moving selects
group 3 at frame 3,540. The C engine rolls the enemy retreat during
formation setup and returns the unchanged hand to the field. The replay
supplies the end of the dialogue and resumes the encounter clock.

The 361 movement steps and 178 row updates reproduce the original
trajectory. The reference digest covers player X, player Y, camera X
and camera Y as little-endian words on each entry to $00:976E.
Desktop verification checks 59 animation ticks, 543 control updates,
833 encounter clock updates, 16 region lookups, one group selection
and one flight pause on the full 5,700-frame route.

The interpreter tests also exercise 4,096 landing decisions, 16,128
animation ticks, 1,024 control combinations, 16,384 timer cases, 12,288
camera page lookups and 416 group selections. These tests compare game
state at routine boundaries. They do not cover every possible storyline
or verify a rebuilt cartridge.

## Battle setup

[roster.c](../src/engine/roster.c) defines the 105 fighter records,
power variation and 112 formations. The names in [roster.h](../src/engine/roster.h)
are working transliterations of the Japanese display names. Record 82
has no readable display name but maps to Raditz for targeting. The
formation arrays retain empty slots because the position affects
layout and random draws.

[profiles.c](../src/engine/profiles.c) defines enemy card frequencies,
targeting choices, shared identities, school bonus exceptions, boost
factors, battle positions and training opponents. The five rank sets
give the number of rolls out of 32 for each rank. For example, Nappa
uses the low set for attack and the high set for defense. The nine
size classes specify three pixel positions and two tile positions each.
The cartridge builder converts the tile coordinates to byte offsets.

The normal encounter path in `src/engine/battle.c` takes a formation,
an enemy catalog and two random streams. Call `prepare_enemy_party` with
a zeroed party for the first encounter and reuse it for later encounters.
Empty slots keep their previous type IDs and still receive cards. Clearing
them between battles can change subsequent random draws. Scripted battles
can defer dealing, so the individual steps are also callable separately.

- $01:F692 selects a layout based on the number of enemies and whether
  the second slot is occupied. The 112 formations start at $02:BF0B.
- $01:F719 reads 14-byte records at $02:B214. Byte 9 supplies defense. The role
  of the rating at byte 10 is still provisional. The final three bytes are unused
  by this step. For battle power, the game subtracts the two low packed
  decimal digits as a binary number, then adds or subtracts a variation
  from $01:F7F2. A base of 441 can produce 441 − 65 − 50 = 326.
- $01:F802 calls $05:94A1 for each card. Each of the 105 types has a
  profile at $0D:829E that selects attack and defense weights at $1D:8CD0
  and a suit rule. Suits use $1D:8D70 even when a later rule overrides them.
- $01:F871 can select a rare opening directly from the first seed.
  Otherwise it can compare the two teams' mean powers and roll against
  a threshold of 10, 20, 30 or 40 out of 101. The original compares the
  low 16 bits first. At $01:D4D5 the game selects the opening dialogue.
  In ordinary battles a successful power roll selects script $0B
  (the enemy flees). A rare roll selects $0C (the enemy is off guard).
  The latter still leads to commands. The special script flag $20
  suppresses both messages.

The standalone field test uses the group selected at frame 3,540. It
supplies the observed seeds 0FA8 and 8C5F at battle entry on frame 3,713.
The single type 4 enemy and all five cards leave seeds $984A and $9305.
The opening advances the first stream to $F983, giving a draw of 3.
The enemy flees. The field party keeps its cards, HP, Ki and experience.
The replay still supplies dialogue timing.

`battle_setup_equivalence` runs the cartridge routines in the reference
CPU. It compares 224 formations and hands, 434 stat initializations,
860,160 individual draws covering every type and relevant seed combination,
and 8,192 cases each for opening selection, dialogue dispatch and
player escape. Desktop verification also checks these results
at routine boundaries while the timed game code remains in control.

### Player escape

The player's escape choice uses a separate roll. At $01:AD04 the game
checks for a blocked escape and then a guaranteed escape. Otherwise
$03:80BA allows escape without a draw against an off-guard enemy. For
a normal attempt, `roll_escape` compares the team's average power to
one, two and four times the enemy average using the same low-word-first
comparison as the opening. The four success thresholds are 25, 40, 50
and 77 out of 101. The first random stream discards draws above 100.

The CPU test compares the selected script ($0D on success, $0E on
failure) and both random streams at $01:AD2B. For a full hand, call
`battle_escape` before committing any heroes. The main options wrap
in the order Fight, Cards, Run, Menu. Use `cycle_battle_option` for
up and down presses and pass the encounter's `escapeLocked` flag.

Failure leaves the party in `ENTER_COMMANDS`. At $01:C492 the game
reduces the attack and defense of each card by one, with a floor of
one. Suits and card positions stay unchanged. At $01:98DF, if all ten
ranks now equal one, the options menu drops Run until the next round.
Otherwise the cursor stays on Run. The CPU tests exercise 2,048 rank
combinations across these two routines. Success sets `PARTY_ESCAPED`.
Call `return_to_field` to retain the current hand without a reward.

The `ja_escape` scene uses `tests/escape.inputs` from reset. The portable
route supplies the menu ready frames and random samples for each
attempt. With mean party power 412 and enemy power 338, draws of 78,
40 and 50 fail against a threshold of 40. The fourth draw, 13, succeeds.
Neither side attacks. The final cards in attack, defense, suit order
are (2,2,1), (1,1,3), (5,1,5), (4,4,6) and (5,5,0).

### Enemy placement and drawing

`position_enemies` uses the size class at $01:FCA7 and the placement
table at $01:FC2D. The five rows are indexed by enemy slot. Their units
differ because the game draws the party on two layers.

- The first three slots have pixel centers. `compose_enemy` walks an
  array of tile numbers in row order, discards transparent cells and
  centers the rest around the middle tile. Even dimensions round down
  after division by two. Each original 256-byte sprite list has space
  for a header, 63 four-byte pieces and a terminator.
- The last two slots have tile origins. The C layout stores column
  and row on a 32 × 32 tilemap. `paint_enemy` chooses
  a tile bank and palette for each slot and preserves the previous
  contents of transparent cells.

Both paths share the shape pointers at $02:A597. Of the 105 type records,
92 have a nonzero pointer. The remaining records have no shape here and
the drawing calls reject them. The placement test exercises every type
in every slot at $01:F611. The drawing test runs $01:F4B6 through $01:F525
for all 92 shapes and the 46 formations that use the background slots.
It compares the sprite commands and the entire 1,024-word background.
The first flight encounter places a 14-piece sprite at (128, 152) before
applying the pose anchor.
The replay checks that the empty background slots leave the tilemap intact.

### Standing enemy graphics

The formation sheet at $08:EB84 contains nine tiles. The final three
are the outer edge, inner edge and solid center of a shadow. Standing
enemies and landing animations share the two edge patterns in
[landing_art.inc](../src/engine/landing_art.inc). Wider shadows repeat
the center, and the right edge mirrors the left. The ROM test checks
all 576 pixels of the sheet and renders the front shadows against
the tile rows written by $01:FBBC.

The cartridge writer preserves every color page in banks 08 and 09,
including the empty rows in each page. The portrait directory selects
78 palettes. Another 41 color rows are preserved in
[portrait_colors.inc](../cartridge/portrait_colors.inc). Their use in
the game remains unconfirmed. The portable player follows the directory.

`load_enemy_art` now needs only a fighter ID. The portable viewer uses
[editable pixel rows](../src/engine/fighter_tiles.inc) and
[standing poses, tile maps and palettes](../src/engine/sprites.c).
Each row uses a period for transparency, digits 1–9 and letters A–F
for palette indices, and a space between tiles. Each block has eight
rows. The shape uses zero-based tile numbers in the concatenated
blocks. A GAP leaves the destination untouched. Colors are five-bit
red, green and blue values.

In Rev 1, $1E:CB06 selects a palette and graphics sheet. The table at
$15:8060 points to pose lists. Entry 23 selects a sequence of compressed
tile blocks in one bank. The graphics test compares all decoded pixels
and palette entries to $05:BE54 and $01:FA86 for 91 types across five
slots. Of those, 86 have layouts fully covered by the standing tiles.
Records 16, 17, 76, 77 and 79 reference tiles 32–39 and 48–55 outside
that sequence. A test fills all five destination slots with a known
byte before running $05:BE54 and $01:FA86. For every one of the 91
loaded types, the bytes after its standing tiles retain that value.
These routines preserve earlier contents at those extra indices.
The source of those earlier contents remains unresolved.
Yajirobe has a shape but no usable standing sequence. The other 13
records have no standing shape.

`draw_enemy_party` composites the tilemap and sprite lists over a supplied
256 × 224 image. For sprites, $01:FA1A subtracts the anchor at $01:FD79
after reducing its vertical component by two. The first visible row is
one scanline below sprite Y. The formation tool defaults to a plain background.
Animation, scenery and the complete battle screen still use the timed host.

For the first flight encounter, the regression test uses the difference
between frames 4,750 and 4,850 of `tests/flight-event.inputs`. Take every
second row and column of the 512 × 480 captures starting at (0, 0).
Within rows 90 through 174, keep the 478 changed pixels from the second
frame. Encode the 256 × 224 image as little-endian BGR555 with FFFF in
all other pixels. The test hashes the same image drawn in C. This checks
colors, transparency and final placement for group 3. Other formations
have component checks and rendering tests, with final layering still
to be checked against additional captures.

### Special scene appearance

At $00:965A, the scene saves the first enemy's type and selects type 0
when $01E2 is zero or type 1 otherwise. It calls the drawing routine at
$01:F4B2 and restores the original type. The branch at $00:9158 uses
this path when the high bit of $01D6 is set. The group number alone
does not determine which scene runs.

`make_enemy_lineup` builds a display copy of the party. The standalone
formation viewer accepts `--pose=0` or `--pose=1` to exercise these choices.
The ordinary pose works for 100 groups. Groups 26 and 90 through 100 have
no standard shape and both special poses can be drawn for each of them.
Tests exercise the save, substitution and restore instructions for all
112 groups and 256 flag values, skipping the nested drawing call in this
test. The drawing tests exercise both choices independently. Which story
events actually use each choice remains to be traced.

## Player cards and moves

`draw_player_card` models $01:C257. Attack uses the first random stream
and defense uses the second, both indexing the weights at $01:C28E.
The suit uses another draw from the first stream and the phase at
$0051. Subtract the draw from the phase and subtract one more unless
the random generator's final addition wrapped. Keep the low three bits
and repeat just the suit draw on seven.

`refill_hand` deals up to five cards. The initial hand uses phase zero
and two zero seeds. `play_card` removes a selected card and shifts the
rest left. These functions cover the ordinary packed hand. The host
still handles cursor positions, animation flags and special redraws.

The tests exercise every first-stream seed at each of eight phases.
They also compare dealing, discarding and refilling for every position
in hands of one through five cards. Desktop verification checks all five
opening draws and the two replacement draws on the victory route.

[techniques.c](../src/engine/techniques.c) defines 103 move lists.
The 105 pointers at $02:B7D2 select those lists. Records 60 and 61
share a list, as do 82 and 83. Cycle selection stays independent of
list ownership. The 17 cycles at $03:8FD7 end at $FF. The engine
restarts a completed cycle and uses a basic attack for an empty cycle. The Ki table has 72 entries.
A placeholder move ID of $FF indexes beyond this table, so the engine
preserves the observed cost of 22 for those entries.

Each list starts with a count and the move IDs, followed by one
parameter and a two-byte strength value per move. The
parameter and strength routines at $03:8808 and $03:881D are checked for
all 390 entries. The latter reads only the first strength byte. Move
zero is first in every list. The second strength byte and the meaning
of the parameter still need investigation.

## Commands and turn order

`start_commands` selects the first available hero without a command.
`confirm_command` advances from the hero to a card in the packed hand.
For ordinary attacks it records the chosen card and target, removes
the card and moves to the next hero. Callers can set the cursor at
each step. The desktop host still handles cursor movement, cancellation
and animation.

- $01:9C33 offers automatic targeting on a matching school, suit 7
  or a forced automatic command. Suit 5 takes precedence. It opens
  the technique menu if eligible and otherwise goes to manual targeting.
  `technique_index` follows $03:876C. It skips the basic attack and
  entries marked $FF, mapping a visible row back to the full list.
  $01:9ECB checks the cost including the optional ten Ki surcharge
  on growth path zero. A rejected choice leaves the card in hand.
  The selection tests cover all 195 visible technique rows at 43 Ki
  amounts and 16 flag combinations, for 134,160 confirmations.
  This step checks affordability. Ki spending occurs separately.
- $03:87D6 requires positive Ki and an affordable technique. The cost
  table at $03:884B is indexed by move ID. The scan tests the first
  technique even in a two-entry list. For longer lists it stops before
  the final entry. Tests compare all 390 costs and 26,985 eligibility
  decisions with Rev 1.
- $01:9CD1 and $01:9DBC map screen columns to enemy slots 3, 1, 0,
  2, 4. The manual cursor starts on the first occupied column. At
  attack time $05:ADC7 searches in slot order from the selected enemy,
  wrapping past the last slot. Automatic targeting starts at slot 0.
  Tests compare 1,240 menu choices and 186 target searches across
  every nonempty enemy layout. Special targeting scripts remain separate.
- $05:B20E scans heroes then enemies in slot order. Higher attack
  rank wins, followed by defense rank and rating. An exact tie
  consumes one draw from the first random stream. A set bit 6
  replaces the current leader. A committed hero enables the enemy
  scan even after that hero acts. The ROM test compares the selected
  side, slot and both random streams for 32,768 cases. Desktop
  verification repeats these checks at each turn decision.

### Automatic hero commands

Call `battle_auto` at a fresh hero prompt to assign the entire round.
The automatic branch of $03:812D picks the strongest remaining hero
first. Equal power favors the earlier slot. Card rank ties favor the
last matching card. The comparison takes place before each discard,
so the next hero sees the reduced hand.

- Try the strongest suit-five card first. The technique cycle uses
  the same affordability and retry rules as the enemy cycle. Each
  hero keeps a separate position across rounds. When no technique is
  affordable, a hand containing only suit-five cards uses the best
  attack rank. A mixed hand falls through to basic card selection.
- Prefer a card matching the hero's school. If its attack is below
  five, the first card with at least five attack takes priority.
  Without a school match, use the highest attack unless it is below
  four and the best defense reaches four.
- After the shared cards run out, $03:8243 can deal a separate card
  to the path-seven guest of type $4A. Supply the deck, streams and
  draw phase for this case. Paths 11 and 12 return their cards in
  slot order after all assignments.

`test_auto_commands` compares 22,000 generated parties of one to
nine heroes against the ROM, starting with five cards. It checks each
committed card, move index, targeting flag, cycle position, the remaining
hand and both random streams. The test includes guest draws and returned
cards. In 2,000 of those parties the path-zero hero carries a
charged card into the round. Manual commands and automatic commands share the subsequent
move planning and initiative steps.

### Enemy commands and move variants

`plan_enemy_command` follows $03:8F5F. A matching school on an
ordinary card enables automatic targeting. For suit 5, a fighter with
an affordable technique follows the pattern selected by $03:903D.
The pattern pointers at $03:8FB5 lead to six-byte lists of move
indices. A terminator restarts the pattern. An unaffordable choice
advances the cursor, with a basic attack after 17 unsuccessful tries.
The ROM comparison checks 36,120 rounds including inactive slots.
Desktop verification checks the move, pattern position and targeting
flags of all five enemies on the victory route.

`resolve_move` follows $03:88B7. The ID in a visible row can describe
a family of techniques. IDs $39 and $3A have three tiers, starting
at ranks 1, 4 and 7. The other families from $38 through $3E have
two tiers, starting at ranks 1 and 6. Higher tiers read the parameter
and strength from the following hidden rows. Move $35 has a separate
counter-based upgrade. Tests compare 7,200 combinations of move,
attack rank and counter state against the original routines.

### Fighter tactics

After the initial choice, $03:89F2 can replace a technique. The
`choose_override` function in `src/engine/tactics.c` dispatches by
fighter type. It reads the party, attack rank and available Ki. Keep
`TacticalMemory` across calls within a battle. Some fighters use up
their opportunity even if the attempted replacement fails.

- Type 47 checks half HP once per slot. Type 51 reuses the previous
  mask supplied by the caller. Types 74, 75 and 80 test Ki and HP
  thresholds in order, using only the low bytes for HP.
- Types 60 and 64 check recovery below 60 Ki. They use the same
  five slot masks as Panira. In slots six through nine the cartridge
  reads the next four bytes of code as masks ($A9, $38, $4C, $E8).
  Any overlap with an earlier use blocks the attempt. The C engine
  stores all nine values explicitly so this behavior is independent
  of the code layout.
- Type 56 checks the party before drawing from five moves. A draw
  outside the range consumes another value from the first random
  stream. Most other choices reuse the current random value.
- Types 57 and 58 compare power against all five enemy records.
  Type 58 also tracks a charging move. Continuing requires ten
  extra Ki and uses the low byte of available Ki.

`finish_move` uses the executed ID and the parameter and strength
from the chosen family. An existing variant can preserve its family
when the AI selects a different ID.

The Rev 1 family search at $03:8838 starts at the first move and
continues until it finds a matching byte. A missing family can match
bytes in the following tables. The search position advances past 255,
but the row number wraps at 256. The parameter and strength readers
at $03:8808 and $03:881D also wrap their offsets at 256. For a list of
length `n` and zero-based row `r` they read offsets `1 + n + r` and
`1 + 2 * (n + r)` from the list's count byte.

`load_battle_assets` builds `MoveExtras` without reading a ROM.
[The compatibility adapter](../src/rev1_battle.c) uses the cartridge
writer's technique, formation and growth tables. It searches backwards
once, retaining the closest match after each fighter's count byte.
For the two non-technique queries $9B and $D9 whose first matches
can lie beyond these tables, it preserves the observed positions in
bank $02. The engine itself receives ordinary parameter pairs. The extra
two tiers cover a rejected override advancing the row beyond the
last move. The engine checks normal entries first. Custom lists can
leave `extras` null and reject missing families or supply their own
parameter pairs. These extra rows never appear in technique menus.

Desktop verification reports `tactics_checks` at the override routine.
The existing victory routes do not take that branch. Direct tests
compare 1,024 deterministic combinations for each of 105 types
against the ROM, including the returned ID, state, next mask and
random streams. Another 9,216 checks cover recovery at 59 and 60 Ki
for both forms, all nine slots and all 256 prior recovery masks.
The family search test compares all 26,880 type and family pairs plus
210 extra tiers. Another 14,400 cases run the hero and enemy routines
with full enemy HP and 0, 3 or 80 Ki. They check the final ID,
parameter, strength and group flag, including basic-only lists and
the enemy path for transformed types $39 and $3A. The host still
handles combat dispatch, special effects and animation scripts.

### Choosing moves for the whole round

At $05:80C1 the game calls $03:90A6 for heroes, followed by $03:9105
for enemies. `prepare_round_moves` processes committed fighters in that
order, from the lowest slot upwards. Every actor chooses before the first
initiative comparison. The decisions persist even when a faster fighter
changes the HP or Ki that informed a choice.

Suit 5 permits an override for enemies. Heroes also require automatic
control (`autoHeroes`). Enemy types $39 and $3A select move zero and
reuse the previous family lookup. Some other choices share state too.

- A failed Ki check can keep the original ID after the attack rank
  has already advanced the strength and accuracy rows.
- Rakuto (type 51) uses the last comparison or family lookup as
  his mask. Even when a fighter keeps the original move, Tien and
  Chiaotzu leave the HP divisor 10, and types 60 and 64 leave their
  slot mask. Supply `previousMask` when the first choice depends on
  an earlier scene. A tiered family can carry into the next selection.
- Moves $12, $1C, $23 and $27 set a group flag in the planned orders.
  The engine also reports requests to transform. Further targeting
  decisions happen when the attack starts.

The ROM comparison in `test_round_orders` covers four synthetic
lineups of two heroes and five enemies across 1,024 cases each.
In all 4,096 rounds the selected IDs, accuracy parameters, strengths,
group flags, shared family, special-use mask and random streams agree.
In 616 rounds the reference lookup requests a family absent from
the fighter's list. The test runs the original search to completion
and compares these rounds using the same checks as the others.
These synthetic cases do not establish how often that can occur in play.

Desktop verification records `round_move_checks`. It predicts the
orders at $05:80C1 from the live roster and committed cards, then
checks the resulting moves and random streams at $05:80C9.

## Ki after an attack

`spend_ki` models the payment at $05:9CAF through $05:9D4A. The
adapter identifies the attacking side and reads the move ID from the
party record. The cost comes from the 72-byte table at $03:884B.
The game subtracts it from the active fighter's Ki and clamps the
result to zero. Some follow-up paths bypass payment.

The roster keeps the selected command while the active fighter
can use a replacement attack. For example, when Ginyu cannot find a
stronger target for Body Change he fires an energy wave. The game
charges zero Ki for the selected Body Change. The replacement wave
would normally cost four. The CPU and encounter tests compare the
two move IDs and remaining Ki at all eight attack ranks.

Goku’s base identity determines eligibility for the Kaioken surcharge.
The previous turn's mode determines whether this attack costs ten
extra Ki. The newly selected mode takes effect for the next payment.
Move $3C skips both the payment and mode update for Goku. Running
out of Ki while paying the surcharge restores type $39 and the saved
power and clears the active and pending modes.

The ROM tests cover 165,888 cases across three attacker configurations,
72 move IDs, 64 flag combinations and 12 starting amounts. The test
also checks the updated party record and preserved move ID. Desktop
verification compares Ki, type, power and mode changes. The report
tracks how often this check ran and the total Ki actually spent.

### Power boost and held charge

Move $33 changes the path-zero fighter from type $39 to $3A. At
$05:AB60 the game saves the fighter's power. It indexes the table at
$1D:8E7B by level and attack rank. Levels through 11 use the first
row. The boost adds half the product of saved power and the table
factor, rounding down and keeping the low 24 bits. The effect at
$05:A87B sets the new type and enables the surcharge for subsequent
turns. The initial move costs 10 Ki.

Use `battle_rules(&assets)` to supply the decoded tables. If a party
already starts in form $3A, set `Encounter.basePower` after
`begin_encounter` to the unboosted value. The engine cannot infer it
from current power alone. When the transformation occurs during a
battle the engine saves it automatically.

Move $35 takes the selected card out of the hand once. On later
rounds the hero keeps that card, including its original attack and
defense ranks. Choose the hero to reach `CHOOSE_CHARGE` and pass the
following cursor positions to `battle_confirm`.

| Position | Result |
|---|---|
| 0 | Select a target for release. Confirm the enemy column next. |
| 1 | Commit another charge without selecting a new card. |

Both options require at least 30 Ki at $01:A036. With less Ki,
`battle_confirm` returns false. Call `cancel_charge` to accept the
cancellation prompt and return to hero selection. Automatic selection
reserves the held card before assigning the shared hand.

At $05:88A9 move $35 selects action $59 while building charge and
$54 when releasing it. At $05:A896 action $59 increases the charge
count without a normal hit. Releasing clears the count. Five stored
charges promote the next use to move $36, action $55. The Rev 1
strength entries are 30 and 50. Each use costs 20 Ki plus the
10 Ki surcharge while transformed. Exhaustion during payment restores
the saved power and form $39.

The ROM tests compare 6,144 power calculations and their on-screen
factor digits, 558 menu choices and 24 charge effects. Each power
case applies a second rank to check that the boost uses the saved
base power. The tests skip sounds and animation scripts. The engine-only tests combine these rules in three synthetic
battles using the Rev 1 tables. The tests start at 450 power, transform
to 1,125 power, and cover low-Ki cancellation, early release with
exhaustion and release after five charges. These scenarios have no
corresponding full-game input replay yet. They use ordinary hit
resolution on release and disable reactions.

### Technique effects on HP, Ki, power and defense

The loop derives the action for a technique from its move ID at
$05:88A9. For a basic attack the host supplies the animation action.
The following effects run before the ordinary reaction checks.

| Move | Rev 1 behavior |
|---|---|
| $0C | An enemy reduces the hero's defense to half plus a quarter, rounding each part down. The first strike uses the old value. Slots 0 and 8 share the usage flag at $05:A7AC. |
| $21 | Halve defense for the technique strike only. |
| $25 | Draw from the first stream until a present enemy slot is found. Raise its defense by 20, capped at 255 ($05:A34A). |
| $2C | Once per enemy slot, add half the attacker's power, or one quarter for type $2F, capped at 24 bits ($05:A700). |
| $2D | On a hit of grade two or higher, drain Ki in place of HP. The low three bits of `TurnInput.effect` select the divisor ($05:A7E5). |
| $2F | On a hit of grade two or higher, transfer one quarter of current HP, rounded down. The attacker's HP can exceed its maximum and wraps at 16 bits ($05:A332 and $05:A6BA). |
| $40 | Copy the available ally with the most current HP, excluding Cargo and Dende. Later slots win ties. Replace type and both HP values, subtract a quarter of the model's power rounded down and clear Ki. No damage is dealt ($05:D330 and $05:A581). |

For $2D, the write that starts division occurs before the game loads
the target's maximum Ki. The reference SNES core uses the previous
dividend, the defense product from the damage calculation. The ROM
test executes both routines in sequence for 2,048 cases. Interrupts
and intervening animation code are outside this comparison.

The direct tests also cover 220 HP transfers, 7,936 defense boost
selections, 1,024 repeated power boosts and all 256 defense values
in nine hero slots. Five synthetic battles use the Rev 1 move tables
with reactions disabled. The type 48 case supplies the Ki drain move
index directly. These effects have no full-scene replay yet.

### Lost turns

The five disabling moves replace the initial HP hit. A separate
follow-up can still damage the target. The engine uses the sample in
`TurnInput.effect` to compute the duration and reports it in
`TurnResult.disableTurns`. A failed attempt leaves an existing effect
alone. A second application of the same kind extends the timer up to
127 turns. A different kind replaces it ($05:A90D).

| Move | Duration in skipped actions |
|---|---|
| $04, $1F | One if the low two bits are zero. Two if they equal one and the attacker's effective power is at least the target's. Otherwise zero. |
| $1A | Same success test, always one on success. |
| $22 | Two if the low two bits are zero, otherwise one. Each target has its own sample. |
| $31 | Zero on a miss. On a hit, one for an even sample or two for an odd sample. |

At $05:85BB a disabled fighter loses the selected action before the
group sequence or Ki payment starts. The result has `skipped` set.
The fighter remains disabled for accuracy and counter checks until
$05:9768 clears exhausted timers at the round boundary. The kind is
stored separately. The defense calculation for techniques checks the
last kind for $22 and $31 even when the timer has just expired.

Direct ROM tests compare 20,480 applications and 258 timer transitions
across both sides. Encounter tests check a canceled group strike,
recovery in the next round and the first opponent's response to all
four samples for move $04.

## Accuracy and additional attacks

`hit_score` models $05:B5E3. It reads the current random value without
advancing either stream. In an ordinary exchange, the game awards
one point for each of these comparisons.

- The attack rank reaches the target's attack rank reduced by the
  consecutive attack count, floored at zero and increased by one.
  Both rank eights count as ten stars.
- The attacker's effective power matches or exceeds the target's.
- The move parameter minus the target's rating reaches the low four
  bits of the random value. This subtraction wraps at eight bits.
  A parameter of 255 awards two points instead.

A total below two becomes zero. Forced hits return one directly.
A separate flag replaces the first two comparisons with one point.
The desktop adapter checks the result before the game calculates
damage or runs action-specific overrides.

`check_follow_up` at $05:BA8B considers the action, level difference,
attacker rating and attack rank. The ordinary check uses five random
bits, with a four-bit roll for actions $2F and $43. A separate retry
path repeats just the move-parameter test after a miss. A retry
does not set the extra-attack flag.

`can_counter` at $05:BBF1 rules out counters after a successful hit
with grade two or better. Eligible counters compare the low two
random bits against one or two depending on effective power.
A successful counter swaps the attacking side and uses the defense
card. Direct ROM tests compare all three decisions and their flag
changes over 32,768 generated exchanges.

## Enemy retreat

Before the first target of an ordinary enemy turn, $05:85D3 checks
whether the attacker should run. A disabled fighter skips the turn
before this check. The scripted departure in group 78 has its own
exit. In an ordinary escape, message 94 appears and the enemy leaves
with its HP intact. No Ki is spent and the escape earns no experience.
If the last enemy leaves, the party wins and receives any experience
already earned from defeated enemies.

At $05:BC5B bit 6 of the first random stream chooses one of the
acting fighter’s two rules from $0D:83D9. The check takes no new draw.
The round counter starts at zero and advances on replacement hands
and when Vegeta is summoned. The other rules can test an earlier
escape, the lead enemy’s Ki, HP or power, and the first eligible hero.
The lead slot stays the same even if another enemy acts.

Two inputs depend on leftover machine state. The HP rules write to
the multiplier and compare HP with the previous division quotient
in the reference emulator. The power rules use the hero’s low 16
bits and read the high byte from $1909. A replay can supply both
values through `TurnInput.retreat`. The field player defaults both to
zero, so encounters using these rules may diverge from the cartridge.

At $05:8CDD the first available Vegeta can stop an escape unless he
is in Great Ape form or bit 7 of a later sample is set. He uses his
chosen card and strength with the double damage calculation. The
runner remains in battle if it survives. The field player uses its
follow-up sample for this decision and displays the outcome as text.
It does not reproduce the full escape animation or its timing yet.

The CPU tests compare 105 profiles across 256 rolls and five battle
states. They also compare 1,024 interception cases across Goku and
three forms of Vegeta, including damage and grade on a strike.

### Strength after a miss

At $05:899C a miss sets the strength bonus to one before damage
is calculated. The missed attack does no HP damage. A follow-up or
counterattack in the same exchange inherits the bonus, adding two
points to its basic strength. A new ordinary action replaces the
bonus at $05:8657. Gravity training bypasses that reset.

The ordinary strike test compares 4,096 exchanges across both sides,
all eight attack and defense ranks, and all 16 accuracy samples.
It runs $05:899C and then $05:8BFA with the same fighter records,
skipping only the counter message on that branch. It checks the
initial hit score, damage and grade, then the counter decision and
any resulting damage and grade.

## Damage and hit resolution

The portable rules in `src/engine/combat.c` take combatants, two cards,
attack modifiers and encounter rules. The host supplies them from the
two active records at $1400 and $1440 during verification.

1. `record_target` ($05:B760) starts at one. Repeating the same side
   and slot increments the count even if a different fighter attacks.
2. `calculate_damage` ($05:B801 and $05:B7FC) raises eligible fighters'
   power by one quarter for a matching school or suit 7. The encoded
   rank 8 counts as ten stars. Multiply the strike strength
   by the attack rank plus four. The defense factor uses five
   plus the remaining defense stars after subtracting the attack count,
   multiplied by defense and divided by ten. Integer divisions truncate.
3. Add the attacker's effective power to its scaled attack, then subtract
   the target's effective power. Divide this value by the target's scaled
   defense after dividing that defense by eight (sixteen for $05:B7FC).
   The cartridge uses a 40-bit dividend and caps the result at 24 bits.
   The reported grade is the value at $05:B9BD before scene overrides.
4. `classify_impact` follows $05:A446. A zero hit score, grade zero,
   grade one or zero damage prevents HP loss. The first two cases
   select distinct responses even when the damage calculation returned
   a positive amount. Tests compare 125 combinations against the ROM.
5. `apply_hit` follows $05:A46B. A protected target ignores the damage
   and still undergoes a threshold check. Group $51 can leave the enemy
   alive at one HP. Four types can end a fight with positive HP. The
   caller handles defeat animations, roster changes and rewards.

The technique bonus at $05:B7AC applies to resolved move IDs $03,
$07, $0F and $37. Each point adds two to attack strength. The low
four bits of the first random stream select one point for 0–2,
two for 3–8, three for 9–12 and four for 13–15. The same flag that
excludes a target from school bonuses limits this bonus to one.
A held Raditz otherwise gives four. The portable engine samples
the first stream after target selection. Exact animation timing for
that sample still needs verification.

The CPU comparison covers all 69 move IDs, 105 target records, both
hold states and all 16 rolls. Separate tests compare the product,
quotient and remainder for 196 input pairs, including a zero divisor.
The text test compares 4,098 values from zero through $FFFFFF.
The original converter counts millions in binary but displays its
two nibbles as separate glyphs, even for values above 9,999,999.

The reference CPU tests cover 10,752 target changes and repeats across
all 14 slots, 16,384 damage cases and 4,160 HP changes. The victory replay
checks both calculations and both HP changes. The escape replay expects
zero of each. The accuracy, follow-up and counter decisions are
verified separately from the damage formula.

### Gohan’s fear and hidden power

At the start of a round, $05:AC26 finds the first available hero
with Gohan’s base identity. He needs a committed card. Either of
these conditions can trigger a reaction.

- A present enemy has at least ten times Gohan’s battle power.
- A living party member, including Gohan, has fewer than 20 HP and
  less than one tenth of maximum HP. For example, 10 of 100 HP is
  safe while 10 of 101 HP triggers the check.

The game waits for Gohan’s own action before showing the message.
Below level 11 he loses that action to fear (bank 1, line $EE).
At level 11 or higher he unleashes his hidden power (line $EF) and
continues the attack. The bonus doubles his attack strength after
technique bonuses, including on follow-ups and counters. The final
damage still depends on the defender. Either reaction prevents a
second announcement in the same battle. Starting a new encounter
clears the effect. The separate Gohan card in the Raditz fight
does not use this rule.

The CPU test checks 2,100 combinations including alternate forms,
missing cards, power overflow and both HP thresholds. The encounter
test follows each outcome through a second round. The portable
battle panel reports the reaction in English. The original message
animation is still pending.

### Vegeta’s opening decision

After Gohan’s check, $05:ACDE looks for the first available Vegeta.
Only form $50 with a committed card takes this branch. The low three
bits of the frame counter select the outcome.

| Frame modulo 8 | Decision |
|---|---|
| 0, 3, 6 | Refuse if another living hero has a card. Otherwise use an ally as a shield. |
| 1, 2, 5, 7 | Strike before normal initiative if the opportunity is still available. |
| 4 | Spend the opportunity and keep normal initiative. |

Refusal and shield checks can recur in later rounds. For a shield,
bits 5 and 6 of the first random stream choose the starting slot
without advancing the stream. The search wraps past slot eight and
skips Vegeta, unavailable heroes and paths 11 or higher. Vegeta
drops his command. The shield inherits his card as an already spent
turn and becomes a valid enemy target. With no eligible shield the
portable engine keeps the ordinary turn after one complete scan.
The cartridge scan has no exit for this case.

The CPU test compares 2,016 cases across the nine slots, eight
frame phases, four search origins and seven party or command states.
The turn tests check target selection and priority against a faster
enemy. The field player samples its own clock and shows English
summaries for lines $E8 through $EA. Exact timing of the Japanese
announcements still needs verification.

### Repeat actions and fresh cards

A follow-up continues the same attack. A repeat action competes for
initiative with a fresh card. At $05:9F07 the game adds the cost of
the completed action to a round total for that fighter. Seven points
exhaust the command. Below seven, the fighter draws a replacement
from their own profile, chooses a new move and returns to the queue.
This also applies to heroes under manual control. The draw leaves the
player's hand and all other fighters' orders alone.

The packed table at $0D:8269 selects one row per form. The low two
bits of the first random stream select a column without a new draw.

| Example | 0 | 1 | 2 | 3 |
|---|---:|---:|---:|---:|
| Goku | 7 | 7 | 7 | 7 |
| Raditz | 7 | 4 | 7 | 4 |
| Enemy Vegeta (form 15) | 4 | 4 | 4 | 4 |
| Burter | 7 | 4 | 3 | 3 |
| Enemy Vegeta (form 80) | 7 | 7 | 4 | 4 |

Allied Vegeta spends four unless the opening choice was $81, which
costs seven. This makes frame phases 1 and 7 single-action first
strikes, while 2 and 5 can give him another action. Gohan spends
three during the round his power activates. The strength bonus
outlasts this reduced cost. Disabled fighters spend the full seven.

The CPU comparison checks 53,760 combinations of fighter, side,
status, random sample and prior cost through the command update.
A separate encounter test follows five actions through initiative
and verifies both totals reset next round.

For a replacement technique card, the game advances the fighter’s
move cycle and checks available Ki. The manual setting still applies.
The hero keeps the selected cycle entry in manual mode. In Auto,
$03:89B3 can replace it with a tactical choice. Both modes choose
a fresh target for a single-target repeat using target code seven.

The CPU test runs $05:A056 and $05:A0C6 through the return from
move planning. It checks 105 forms in manual hero, automatic hero
and enemy mode with 128 samples each. All 40,320 cases compare the
replacement card, cycle position, resolved move, parameter, strength,
target mode and both random streams. These comparisons start at the
draw itself. The field player's animation clock can still produce
different starting samples during live play.

### Single-target AI

The encounter chooses targets for enemies and for heroes in automatic
mode. Manual commands keep the player's selection for the initial
action. Yajirobe (type $53) targets the first present enemy under
Auto without drawing a strategy. Target code seven on a replacement
card takes precedence over this exception, even in manual mode.
This is a command-level test. His normal action cost exhausts his
card in one turn.

At $05:B2B9, bit 6 of a draw from the first random stream chooses
one of two strategies per type from $0D:8370. The C profile names both rules and
the builder packs them into the low and high nibbles. Targets use the same eligibility
criteria as group attacks.

- Random selection uses the low byte of a second draw modulo the
  number of eligible opponents. Front-weighted selection uses five
  bits instead. With five opponents the weights are 10, 8, 6, 4, 4.
  The cartridge builder converts the C weights to cumulative cutoffs
  of 10, 18, 24, 28 and 32. With six to nine committed heroes the
  table lookup runs past the last row. The first threshold always
  exceeds the roll, so the first eligible hero gets all 32 outcomes.
- Power comparisons use all 24 bits. The HP comparison reads a word
  starting at the level field, so only the low byte of HP counts and
  level breaks ties. Equal comparisons keep the earlier slot.
- Some enemies seek identity zero or the alternate form of identity
  nine. A failed identity check falls back to a random choice.
- Move $2E can seek the strongest hero above the enemy's own power.
  Without one, the move ID changes based on the card before the random
  choice. Attack rank nine takes the first eligible hero directly.

The ROM tests exercise $05:AE3D and $05:ADC7 with all 105 types,
both strategy choices and every nonempty eligibility mask. They compare
the target, final move ID and both random streams in 126,840 cases,
including replacement cards in both manual and automatic mode.
A further 288 checks count the outcomes of all 32 front-weighted
rolls at each party size, including spent cards behind empty slots.
Special move effects require separate verification.

### Group attacks

At $05:B19D the game checks the resolved move again. Move $22 joins
the group moves even if the player just selected an individual target.
Enemy type $27 also does this with move $1A. A card already marked for
automatic targeting keeps that choice.

- $05:ADC7 and $05:AE3D find the first eligible opponent. All present
  enemies qualify. Heroes need a committed card, even after acting.
- $05:AA2A counts opponents. A single opponent takes an ordinary attack.
  With multiple targets, $05:BD3B advances in ascending slot order
  without wrapping. Initiative stays with the attacker.
- $05:9C81 checks for remaining opponents before the Ki payment at
  $05:9CAF. Each target receives a separate hit check.

The ROM tests compare 576 move and flag combinations and all 542
nonempty target layouts. The portable tests use synthetic commands,
including move $22 against formation 17. All five enemies keep their
HP and skip their next action. This setup has no full animation replay yet.

### Battle loop

`src/engine/encounter.c` owns the combat state for single-target and group
damage actions, disabling techniques, power boosts and held charges.
The caller supplies the starting hand and animation-dependent samples.
The desktop game still uses the timed battle code. The standalone `engine_routes` test uses the C engine and
compiled assets. It needs no cartridge image.

1. Call `begin_encounter` with a prepared party, hero slots and a dealt
   hand. It copies the roster and cards. Keep the catalog, move list for
   each type, Ki costs, growth paths and boost table alive throughout the encounter.
2. In `ENTER_COMMANDS`, inspect `menu.step` and pass a cursor position
   to `battle_confirm`. Only a committed command consumes a card.
   For automatic selection, call `battle_auto` before any confirmations.
3. In `TAKING_TURNS`, optionally call `prepare_round_moves` to inspect
   the orders. Otherwise the first turn prepares them. Repeated previews
   reuse the choices. Call `play_turn` with the random streams and
   a `TurnInput`. The engine chooses the actor, resolves a target, applies
   the attack and any reaction, and charges Ki on the final target.
   While `result.moreTargets` is true, call again with fresh samples.
   A failed call leaves the encounter, streams and result untouched.
4. On `NEED_CARDS`, call `deal_next_round` with the deck, random streams,
   presentation delay and phase. For scripted hands, use `begin_round`
   with the chosen cards. Enemy move cycle positions carry over. On `VICTORY`
   the heroes already have their experience and level gains. On `DEFEAT`
   no rewards are distributed.
5. After a victory or either side escaping, call `return_to_field` with a persistent
   `FieldParty` initialized to zero for a new game. Pass it to
   `begin_field_encounter` for the next group. The completed battle enters
   `NO_BATTLE`, preventing a second refill.

The caller must keep other special effects and
battle animations outside this loop. The engine supports the path-zero
transformation through move $33. When Auto requests Kaioken before the Ki check
and cannot pay, the portable loop applies the form change and executes
the original move. The field test exercises this fallback against Vegeta.
The exact damage timing on this path still needs a cartridge comparison.
See `tests/test_encounter.c`
for synthetic battles and `tests/test_routes.c` for recorded inputs.
The latter supplies scene delays, encounter seeds and reaction samples
from the reference runs. On the flight route, `ENEMY_FLED` ends the
encounter before any command or experience award.

### Dealing a second round

At $00:9083 the game calls $01:F802 to draw all five enemy cards,
including vacant slots. After the scene delay, $01:C2AE fills empty
player slots in order. In the portable engine `waits` counts complete
iterations of `advance_wait` between the deals. Use zero for an immediate
transition. The phase is the value at the player refill. A failed deal
leaves the cards and random streams unchanged. At $05:80E5 the game
resets the consecutive attack count for the new round.

The ROM tests compare both hands and both random streams for 5,040
combinations of enemy types, retained hand sizes and phases. The tests
also cover rejection draws and delays of zero through eight iterations.

The two-round route uses `tests/disable.inputs`. Move $04 costs six Ki
and disables the enemy for two turns. The next hero deals 34 damage,
leaving 11 HP. The enemy loses one turn and remains disabled in round
two. At the end of round one, seeds $FB9C and $61D1 produce the five
enemy cards. After 11,574 recorded wait iterations the player draws
two more cards at phase $29. The test checks every card, confirms the
next commands and verifies the second hero's 34 damage and the award
of seven experience points. The timing values are replay fixtures.
The field player reproduces [the first cast](#taiyōken). The full
two-round test still supplies the timing between attacks.

### Two-hit victory in portable C

The second field test uses `tests/victory.inputs` and stops flight at the
first encounter. It passes the selected group directly to
`begin_field_encounter`, using observed battle-entry seeds 5869 and 7FCD.
The party has a single type 3 enemy with 45 HP, 338 power and defense 20.
Its card comes from the enemy draw routine. The heroes' starting stats
come from the first level of growth paths 0 and 2. The test deals the
player hand from the opening seeds. Starting at frame 3,978 it processes
A presses from the input file, allowing 72 frames between a confirmed
command and the next hero menu. The first hero confirms automatic
targeting. The second selects the center column. Both resolve to slot
zero. Initiative puts the two heroes ahead of the enemy. The engine
uses each hero's basic move and calculates both damage amounts.

| Strike | Effective power | Attack factor | Defense factor | Damage | HP left |
|---|---:|---:|---:|---:|---:|
| First | 520 | 36 | 12 | 37 | 8 |
| Second | 408 | 32 | 10 | 31 | 0 |

The battle loop records the defeat and distributes seven experience points
to each hero. It executes no CPU instructions from the cartridge during
this sequence. The test still uses scene timing fixtures and excludes
cursor movement, combat animation and the battle-to-field transition.

### Follow-up victory

`tests/follow-up.inputs` delays the target confirmation at frame 4,232
and all later A presses by four frames. The same opening attack leaves
eight HP. The first hero now follows up before the next turn, using
the basic attack strength, the second consecutive attack against the
same target and the doubled damage calculation. The portable
`follow_up_damage` function produces the same 89 damage as the ROM.

The portable tests check all 16 possible accuracy samples for every
initial strike on these routes. Each scores three. Animation timing
still determines the later random samples. The standalone combat
test uses the observed follow-up samples $11 and $E5 for the ordinary
and delayed routes respectively, and $F9 for the ordinary counter
check. The first stream at the four decisions below explains the
different follow-up outcomes. Goku needs a roll below six out of
32. The low five bits give 17 on the earlier route and 5 on the
delayed route.

| Decision | victory.inputs frame | First stream | follow-up.inputs frame | First stream |
|---|---:|---:|---:|---:|
| Action selection | 4342 | $EF23 | 4346 | $19CE |
| Accuracy | 4471 | $268C | 4475 | $873A |
| Dive spin | 4689 | $E6A6 | 4693 | $0A25 |
| Follow-up | 5043 | $4211 | 5047 | $76E5 |

The first stream takes 17,283 steps from action selection to the
spin on both routes. From action selection to the follow-up it takes
44,482 steps on the earlier route and 44,483 on the delayed route.
These counts describe the two captures. Other actions and message
speeds can take different amounts of time.

The desktop replays derive these samples during execution.

### One-hit technique victory

`tests/technique.inputs` adds two right presses on frames 4,018 and
4,030. The first hero selects the third card (8 attack, 4 defense,
suit 5), the first visible technique and the center enemy. After
confirmation the fixture allows 50 frames for the next hero menu.
The second hero selects an ordinary attack but the fight ends before
that turn. Move 1 has strength 6. The C calculation yields 69 damage
against the same 45 HP enemy, and payment reduces the hero's Ki from
12 to 10. Both heroes earn seven experience points.

The portable test derives all three victories from the card draws and
input files. It still uses recorded menu delays and battle-entry
seeds. The separate desktop replay runs the timed sequence from reset.

## Experience and growth

The portable engine and cartridge builder share the level definitions
in [growth.c](../src/engine/growth.c). The cartridge stores 48 rows
each for Goku through Vegeta and three for Dende. Vegeta's first 16
rows are zero. Goku, Piccolo and Vegeta stop gaining levels at 47,
although all three have a populated row 48. Scene 102 reads Piccolo's
last row directly. Nail, Tsumuri and Maima take fixed stats from the
enemy catalog. They share Goku's table pointer with the story guest,
who has no recruitment identity.

- `begin_rewards` at $05:9701 snapshots occupied enemy IDs and clears the
  battle total. Each `count_defeat` at $1D:8C33 adds the last three bytes
  of the corresponding 14-byte enemy record, wrapping at 24 bits. Use
  the recorded roster even if the current slot has since changed.
- $05:8FAE checks each of nine hero slots. Living heroes other than type
  $4A receive the full award. $03:841E then checks for level gains.
  The 13 paths use caps at $03:850E and pointers at $02:C13B. Each
  11-byte entry gives power gained, required total experience, maximum
  HP, Ki gained and a rating. Path 7 has a minimum lookup level of 17.
- `award_experience` can process multiple levels in one call. Power and
  maximum Ki accumulate, maximum HP and rating are replaced, and HP and
  Ki refill. The threshold comparison uses the sign of a 24-bit
  difference, which matters for large or wrapped experience totals.

The reference CPU tests cover 525 reward rosters, 1,050 additions and
5,616 hero updates across the paths and levels.

The card routine at $05:B131 reads the bottom four bits of the first
random stream without advancing it. Each group has two entries at
$1D:934E. A miss subtracts the weight from the sample. A hit sets
the sample to 15, so a guaranteed second reward can still succeed.
Group 54 supplies Bulma on a miss and group 104 adds a third card.
The CPU test compares all three output slots for every group and
sample, covering 1,792 cases.

At $05:8F47 a normal win ($15FA = $80) checks the inventory count
at $01B2 before each reward. With 24 cards it jumps directly to the
level checks. Scripted gifts can still offer a replacement afterward.
For each accepted battle drop, $1D:8AA2 appends its ID ten frames
before the first glyph of the card message. The animated victory
tracks pending cards so a skip collects each remaining drop once.

To exercise all three slots, substitute group 104 at $05:B131 after
the Kaiwareman follow-up. The ROM adds full HP, maximum attack and
maximum defense at offsets 124, 188 and 252 from frame 5657. Compare
343 frames with an empty bag, 279 starting with 22 cards and 215
starting with 23. A full bag with the original group matches the
151-frame no-drop sequence.

Standard story battles and field victories without animated reward
pages collect on return. The route tests check the cave impostor,
Popo rescue, Nappa and Vegeta, Ginyu rematch and the technique card
between the one-star ball and the remaining six. Temporary party
battles and training use separate exits. Exact random timing and
reward presentation outside the beam sequence remain incomplete.

## Return to the field

The ordinary exit at $06:E85C restores ratings from the current level
after rewards. Type $54 gets rating 1. Form $3A becomes $39 and the
exit keeps the power value present at that point. The first guest of
type $4A leaves an empty slot. At $03:EF29 the game saves each fallen
hero by growth path and shifts later slots forward for each casualty.
An existing gap stays in the sequence. In C, a fallen hero has an
occupied record (`active`) with zero HP. Battle orders, temporary
defense changes and turn timers stay outside the field party.

During the two-round replay, three cards remain after the final attack.
The last deal starts with seeds $91F6 and $7343 at phase $E6. It adds
cards (8,1,1) and (4,5,3), leaving the streams at $63F2 and $41F1.
The host supplies these starting samples while the reward animation
still runs on the timed game.

The ROM test exercises 511 nonempty survival masks across nine slots.
The desktop verifier checks the roster, newly saved casualties, hand
and both random streams at $06:E8ED. The four victory recordings each
require one `party_return_checks` comparison. Scripted guest arrivals
before this routine and the special scene that bypasses party
compaction remain outside the portable exit.

### Starting another encounter

Use `new_game_party` to initialize the roster and hand once at reset.
Initialize `Encounter` to zero. After
`tick_field` reports `ENCOUNTER_DUE`, pass the selected group index,
formation table and its length to `begin_field_encounter`. Supply the
random streams at formation setup. The function prepares enemies, deals
their cards and rolls the opening. Inspect `battle.phase` for
`ENTER_COMMANDS` or `ENEMY_FLED`. It leaves the streams and encounter unchanged
if either operation fails. Scripted parties can still use
`begin_encounter` directly.

Empty enemy slots retain type IDs between battles. The next hand uses
those profiles even in vacant positions. The field party keeps these IDs
alongside the heroes and player hand. Turn timers, move selections and
accumulated rewards reset for the new fight.

The two-round replay resumes with the original position and camera.
The host supplies the end of the reward sequence at input frame 6,987
and counter 6. The field loop pauses flight, looks up the region again,
and restores encounter pressure from the region and flight speed. Flight
resumes on a right press, then X boosts the speed to four pixels per tick.
A second encounter triggers on input frame 7,239. Input takes effect on
the following emulated frame.

The standalone test compares two SHA-256 digests from all 822 entries
to $00:976E. The first covers four little-endian position words per tick
(player X/Y and camera X/Y). The second covers five bytes per tick
(frame counter, pressure, countdown, zone and horizontal speed).
The second formation starts at $01:F692 with observed seeds $54CC
and $4B25. The test checks the resulting five enemy cards, final streams,
hero HP, Ki and experience, and the five carried player cards. It stops
before choosing the next command. Scene delays and the formation seeds
are still supplied by the fixture.
