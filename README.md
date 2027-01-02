# Super Saiya Densetsu in portable C

The goal is to reconstruct the Japanese Rev 1 game as readable, editable C.
The [standalone Earth route](#play-the-standalone-earth-route) runs from
source alone. It includes the title, opening story, field exploration, conversations, caves, shops,
training and card battles. Full story progression is still in development.

The repository includes reconstructed game data, graphics and Japanese
text. The [cartridge rebuild](#cartridge-rebuild) now produces the exact
1 MiB Rev 1 image from source alone. No ROM file is included. The full-game
reference host and differential tests use a local Rev 1 image. The reference host checks
its SHA-256 and supports [Japanese and English](docs/i18n.md).

## Full-game reference host

`dbz-port` is a working hybrid prototype. A pinned SNES hardware core interprets
the unrecovered game code while verified C replacements run at fixed original
addresses. The replacements preserve CPU flags, bus accesses, timing, and
interrupt sampling, so they can run safely beside the interpreter.

The hybrid host includes these C replacements.

- reset setup and forced-blank control
- both random-number streams
- automatic controller polling and newly pressed-button detection
- background scroll writes
- sprite, palette, and queued VRAM uploads
- unused-sprite hiding and palette-shadow clearing.

The native host provides an SDL2 window, keyboard input, audio, battery saves,
deterministic input replays, frame captures, checkpoints, and per-frame
differential verification against a second interpreter instance.

Verified routes reach the Kame House overworld, takeoff, flight, encounter
dialogue, and battle commands and animations. Reconstruction now also includes
scene and actor updates and substantial battle routines. Full-game progression
and elimination of the remaining interpreter fallback are still unfinished.

### Play the standalone Earth route

`dbz-field` runs the reconstructed C field loop with SDL2 for input and
display. It needs neither a ROM nor an emulator. Install the SDL2
development package, then build with
CMake 3.20 or later.

```sh
cmake -S . -B build-field -DDBZ_ENGINE_ONLY=ON -DDBZ_FIELD_PLAYER=ON
cmake --build build-field --target dbz-field
build-field/dbz-field
```

| Key | Action |
| --- | --- |
| Arrows | Walk, steer or change battle selection |
| Z, Space or Enter | Enter, talk, advance text, confirm or step through combat |
| M | Browse saves at the title or toggle the field command menu during play |
| C | Open or close the support-card inventory |
| F | Take off or land on clear ground, or hold at the main battle menu to inspect enemies |
| Shift | Speed up during flight |
| X or Backspace | Stop flying, leave a room or undo a pending hero selection |
| A | Open or close Stats on the field, or assign the whole round automatically before choosing a hero in battle |
| R | Attempt to escape before choosing a hero |
| 1, 2, 3 | Select a Linux save slot (default 1) |
| F5 | Save outdoors, replacing the selected Linux slot |
| F9 | Load the selected Linux slot and discard unsaved progress |
| Esc | Quit the Linux player |

Save during outdoor exploration, including flight. Finish a conversation,
battle, cutscene or takeoff first. In the browser, select a slot and use
Save or Load. On Linux, the window title reports the result. Linux stores
the three slots in `Paint-The-Night/dbz-field/field-v1.sav` under the SDL
preferences directory (normally `~/.local/share`). These are standalone
player saves. Keep them separate from emulator battery files.

Press **M** on the map or tap **Menu**. Use the arrows to move, Z to
confirm and X to go back. On foot, the choices are Talk, Search, Fly,
Cards and Menu. Buildings, caves and King Kai's maps omit Fly.
In flight, the choices are Land, Cards and Menu.

Choose Cards (カード) with a nonempty inventory. Up and Down scroll through
up to 24 cards in pages of eight. Press Z for Use (つかう) or Discard
(すてる). Confirm with はい to remove the card. The Dragon Radar and other
protected cards display a warning instead. Discarding the last card returns
to Talk on foot or Land in flight. On a short final page, names below
the lower border remain visible from the previous page. Only rows inside the
border can be selected. X returns to Cards in the walking or flying menu.
C still opens the quick-use screen.

For a healing card, choose Use, then press Up or Down to select a fighter.
The panel on the right shows the selected fighter’s level, HP, Ki and battle
power. X returns to Use. If the card would have no effect, dismiss the
warning with Z or X to pick again. Successful recovery spends one card and
returns to the map.

For an attack, defense or technique card, choose Use and move Left or
Right across your five cards. Z confirms and X returns to Use. You can
select a card that already has the upgrade. The game warns you and lets
you pick again without spending the item. Turtle swaps attack and defense
on all five cards in order. Redraw replaces the entire hand.

Select the last row (メニュー) to reach these commands.

| Command | Action |
| --- | --- |
| バトルカード | Reveal your five battle cards without playing them. |
| のうりょく | Inspect the party. Press Z on a fighter and use Up and Down to see technique costs. |
| ならびかえ | Use Up, Down and Z to fill the new order. The last fighter moves automatically. Choose はい to apply or いいえ to start over. |
| スピード | Use Left and Right to choose 1 (fastest) through 5 (slowest). Z applies it and X cancels. |
| セーブ | Outdoors, choose はい, select a slot and press Z. Linux replaces that slot. The browser asks before replacing an existing save. Press Z to dismiss the saved message. |

In the order list, X restores the last name you selected and keeps
the cursor in place. At the confirmation question, X returns both
the last fighter and your preceding pick to the list. Reopen the
menu with M after confirming to see the new party order.

A still opens Stats directly from the map. Press it again to resume.

Press Z to skip the cloud flight. At the title, wait for PUSH START!!
and press Z. With a save present, use Left or Right to choose **GAME START**
or **CONTINUE** and press Z. With no saves, the opening begins directly.
Z advances the three opening pages. X during the opening skips to the
island beside Kame House. Leave the title idle for about 8.5 seconds
to see the Japanese recap of Goku’s earlier adventures. Z during the recap
returns to the title.

Choose CONTINUE or press M at the title to browse the three saved parties.
Once the cursor appears, use Up and Down to choose a slot and Z to
inspect the full party. Wait for the prompt, choose はい and press Z
to load, or X to go back. Empty and damaged slots cannot be selected.
Continue fades back to the map with the party facing down. If you saved
in flight, you start hovering. Direct quick-load keeps your saved motion.

Walk a few pixels down and
then right to the door. Face up and press Z. Speak to the three
occupants to collect two support cards and 40 credits. The route
remembers gifts when you return, including after loading a save.

Press F outdoors and fly north for a random encounter. On a standard
Earth flight encounter, the map fades to black for about three seconds.
Press Z at the blinking arrow to reveal the enemy and again to reach
the commands. X skips the entrance. For parties of up to three, the
opening Japanese menu lists Fight, Cards, Run and Menu. Fight offers
Manual and Auto. Menu opens three options.

| Menu option | Controls |
| --- | --- |
| のうりょく (Stats) | Use the arrows to select a fighter in the party grid. Z opens stats and techniques. Up and Down reveal each move’s Ki cost. X returns to the grid. |
| ならびかえ (Reorder) | Pick fighters with Z in the order you want. The last fighter fills the remaining slot. Choose はい to apply or いいえ to start again. X undoes a choice. |
| スピード (Message Speed) | Choose 1 (fastest) through 5 (slowest) with Left and Right. Z saves the setting and X cancels. It currently affects victory and reward messages. |

In Manual, choose a hero and a card. A matching school card opens the group attack
message. Otherwise, select a target or technique. Confirm with Z to play
the card and slide the remaining cards into place. On a technique
card, use Up and Down to browse the Japanese move list. The number
at the bottom shows the Ki cost. Goku’s opening moves are Shōgekiha
(2 Ki), rapid-fire energy waves (4 Ki), Taiyōken (6 Ki) and Kamehameha
(8 Ki). Taiyōken can blind the enemy for two turns. Enemies can dodge
or deflect either of Goku’s first two techniques. A hit can also deal
zero damage. Watch the enemy recover after two flashes from Shōgekiha
or emerge from the rapid-fire explosion unharmed.

Super Saiyan Goku’s Kamehameha has a longer impact against certain
fighters, including Frieza’s third and final forms. The camera cuts
to the defender as the energy ball grows behind them. On a dodge,
the defender leaps above the blast and reappears against vertical
speed lines. On a deflection, they hold their ground through the flash.

If Shōgekiha hits and the enemy survives without a follow-up rush,
the next turn starts automatically. On the coast, Piccolo can finish
the fight by knocking the enemy into the sea. His portrait stays
beside the victory messages while the spray hangs in the air.

**These attacks contain rapid flashes.** Press X during the introduction
to skip the animation. Press Z to advance through the turns and return
to the field. On Earth and Namek, a heavy
strike can knock a fighter straight down or send them sideways into
a cliff. After a lighter downward strike, the defender can recover in
midair, bounce on land or disappear in a splash. If the defender
blocks the downward strike, both fighters pull back. After a blocked
combination they drift apart in the air or hop backward on land.
When a flying kick is blocked, only the defender slides back.
On a miss, the defender
can dodge upward and reappear above the clouds. From the ground,
the camera follows the climb past the horizon, including outside
King Kai’s house.

All 16 basic attacks have animations for misses, blocks at grades
zero and one, and hits at grades two through four. A fighter with
at least twice the defender’s effective power can rush forward and
punch instead. This move works both in flight and on the ground.
A basic attack against multiple opponents uses a kick for every
target. The camera carries its position into the next shot, including
when an opponent guards or dodges. Neither side gets a counter or
follow-up during that attack.
When a defender blocks a charge, the attacker stops short and a surprise mark appears.
A blocked launch leaves both fighters high above the clouds.
On a light hit, the defender slows down and turns upright. A harder flying kick
leaves the defender shaking over the ground or high above the sea
while the damage appears below. The fighters
can also trade blows as they climb from the ground into the clouds.
In the descending combination their shadows grow as they near the
ground. Longer attacks can send a fighter
chasing an opponent across the landscape or rushing back for a second
hit in a flashing gold, blue or violet aura. In a body charge the attacker
backs away to build speed, then rams the defender. If a chase, charge or
double strike misses, the attacker races past as the defender
escapes upward. When these attacks
end in midair, the camera stays with the defender as the damage
appears. A downward strike
can lead to a second blow just above the ground. After a lighter
blow, the defender stops in view. A heavy one sends them into a cliff. A rising kick sends the defender above the clouds. In
one variation, you see the damage there. In another, the fight continues. The attacker vanishes, reappears beside
the target and knocks them back down. This combination also plays on
King Kai’s planet. The camera follows the falling fighter toward the
ground. After a miss or a block the defender can counterattack.
Both portraits stay in view as the Japanese announcement appears.
The return strike can cause damage, meet a block or be canceled
with ki. On a knockout the defeated fighter flashes and disappears,
leaving their portrait by the message box. On a follow-up, the attacker can fly past the camera and
rush back through red, blue, violet or green speed lines. Goku gets
a close-up first. Kaiwareman goes straight into the rush. The message
box shows the damage if the defender survives. A defeated fighter
flashes and disappears as the knockout message appears.

Guldo and Burter also have their own rush techniques against
normal-sized fighters. After a close-up they fly by, then come back
for a second pass. Watch for the blue trail behind Burter. A block
stops the attacker short. On a dodge the camera turns upward to
follow the defender.

Copy Man takes the form of the available fighter with the most HP.
He copies their current and maximum HP and keeps three quarters of
their battle power, rounded up. His Ki drops to zero.

These sequences contain bright flashes. X skips the animations and Z advances
the turn. During a group kick, follow-up rush or counterattack, tap Z
to speed up a message as it prints. Rushes and counters let you speed up
the announcement and damage separately. A second tap during the same message advances
the turn. Victory preserves experience, remaining HP and Ki, and the
refilled hand. Field battles and standard story fights can also award
support cards. Skipping the messages keeps the rewards. Leave room
in the 24-card inventory because excess battle drops are lost.
After an animated victory, the screen stays black for
about 2.7 seconds before the map fades in. X skips the wait. Release
and press a direction again to resume flight.
Keep Goku and Piccolo alive on the opening map and in the Earth cave.
If either falls, the battle ends even if the other can still fight.
After a loss, watch Vegeta or Frieza fly past the stars and zoom into
view. Press Z to skip the animation or leave the GAME OVER screen.
At the title, choose Continue if you have a save.

Two openings northwest of the shop lead into the same cave. Land and
walk up from (856, 880) or down from (800, 784). To return, reverse
direction through the passage. For the Oolong (Redraw) card, stand at
(344, 616) facing up. Press M, wait for the cursor, press Down to
select Search, then Z. Tap Z to speed up the text and press it again
at the arrow to collect the card. Search again to see the empty capsule
message. Pressing Z directly on the map skips the menu animation.

If all 24 slots are full, press Z after the warning. Choose いいえ (No)
to leave the reward behind. The capsule stays open. Choose はい (Yes)
to make room. Select a card with Up or Down and press Z. Choose つかう
(Use) or すてる (Discard). Confirming a discard or consuming a card
adds the reward in the last slot. The Dragon Radar is protected.

The direct Z shortcut still uses a shorter replacement prompt.

At (692, 736), face up and search. Accepting triggers a one-time trap
that deals 10 to 50 damage to each starting hero. Declining leaves it armed.

For the cave encounter, enter from (800, 784) and keep walking down.
Approaching the figure starts the conversation automatically. Win the
fight to see the transformation and clear the passage for future visits.
This encounter leaves the Gohan card in your bag.

To rescue Mr. Popo, approach the house at (1420, 868) from below.
Face up and press Z at (1420, 884). Four enemies guard the room and
you cannot escape the fight. Win and finish the conversation to get
the Gohan story card.

To challenge Raditz directly, approach (632, 620) on foot on Earth.
If you have rescued Mr. Popo and Goku is level 5 or higher or Piccolo
is level 4 or higher, Raditz can instead come to you on the ground.
Confirm each dialogue page to reach the battle. Before picking a hero,
press C, select the Gohan card and press Z. Press Z to commit Goku to
the hold, then choose Piccolo's attack. Press Z through the conversation
before the attack. Gohan charges in once. Wait
until Goku has grabbed Raditz before spending a technique card on
Piccolo's second technique, Special Beam Cannon. If Goku falls while
Raditz is still alive, you lose. After winning, confirm each page to follow Piccolo
and Gohan, Vegeta and Nappa, and Kami and Mr. Popo. During the
lookout scene, Tien, Yamcha, Chiaotzu and Krillin spar overhead.
Press Z after each line appears. The fighters finish their pass
before the next line begins. Control passes to
level-five Gohan in the training cave. Walk up to Piccolo, press M,
then select はなす (Talk) with Z. Press Z to advance the conversation
and battle announcements. Pressing Z directly on the map still works
as a shortcut. You need at least 14 HP to challenge him. If you lose,
walk south until you reach the green spring. Face it and press Z
to heal, then head north for a rematch. Piccolo keeps his damage
between attempts. Winning earns his card. Confirm the dialogue to
follow Goku along Snake Way. Let the narration finish, then press
Z once to watch the approach to King Kai’s planet. An extra press
skips the transition.

Walk right 16 pixels and up 32 to speak to King Kai. After his
instructions, press Z on とっくん (train), select a card and press Z
to attack gravity. Press Z during a jump or return strike to skip
that animation. To quit, choose やめる and confirm はい (yes).
You keep the unused cards each round and get five new cards when
you run out. Reduce gravity’s 50 HP to zero within 10 rounds, then
6, then 3. Each time you need to recover, walk to the house on
the right and talk across the counter. Return to King Kai for each
attempt. After three wins, spar with him and speak to him again to
learn Kaioken and the Spirit Bomb. The current route continues through
Shenron’s wish and the Saiyans’ arrival. Goku can rejoin immediately
if you finish training in fewer than 16 counts. Each gravity round
and each sparring match costs one count. Longer training delays his return until the battles below.

Back on Earth, land and press Z facing the other fighters. You can
recruit them in any order. These coordinates are in map pixels.

| Fighter | Position | Location |
| --- | --- | --- |
| Krillin | (680, 616) | South of the starting point (648, 288) |
| Yamcha | (920, 884) | Southeast of Krillin |
| Tien and Chiaotzu | (1240, 1784) and (1224, 1784) | Farther south. Talk to either one. |

All four join at level 8. Press C to check the party. In battle,
choose who acts with the five cards in your hand. Auto assigns
cards to the strongest available fighters.

Head north from Tien toward Nappa (1312, 1120) and Vegeta (1324, 1144).
Land to the west and walk right toward Nappa. If you missed any of the
four recruits, they face Nappa separately before control returns to
your team. Fight one Saibaman, then five, then Nappa. Keep Gohan
alive throughout the invasion. Once Goku joins, losing him also ends
the game. With especially long training, your team faces Vegeta too.
Depending on training time, Goku can catch up during the five-Saibamen
fight or the battle with Nappa. Confirm the dialogue to continue with
your current HP and Ki. If your team is still fighting Vegeta when Goku
arrives, he takes over for the solo battle.

Confirm the story pages to reach Namek. Your surviving
companions land at (384, 880). After the pods fly past, you receive
the Dragon Radar if you need one.

For a free recovery near the landing site, enter the medical machine
room from (452, 772). Walk straight up until the prompt opens.
Press Z on the upper line to restore HP and Ki for living party members.
The lower line turns you back toward the exit without healing.

On Namek, enter the damaged house from (644, 1732), southeast of the
ship. Walk around the left side of the table. Face the left jar at
the back of the room and press Z to find Cargo. Fly northeast and land
south of the two Namekians. Face up at (2432, 600) and talk to them.
Tsumuri and Maima join ahead of Cargo and give you the two-star
Dragon Ball.

If you meet the pair before finding Cargo, they challenge you to
a battle. You can escape with R. Find Cargo, return to the pair and
press M, then Z on はなす (Talk). Advance Cargo’s plea with Z and
choose はい (Yes). The card list opens above the question. Use the
arrows and Z to give a recovery card such as Yamcha’s Ki card.
An unsuitable card stays in your bag and leaves the list open.
Choosing いいえ (No) closes this opportunity. After a successful
rescue, finish the dialogue to receive the two-star Dragon Ball.
Press M again to see Tsumuri and Maima ahead of Cargo in the party.

To rescue Dende, land in the northwestern village near (832, 336)
or walk north from (832, 400). With all nine party slots occupied,
Rev 1 replaces the first member with Dende. The player preserves this
behavior. Advance the dialogue with Z. When the countdown appears,
use the arrows to dodge Dodoria’s shots. You can fly diagonally.
A perfect escape earns the Grand Elder card. The party lands at
(2688, 2680) in the southeast.

The six-star Dragon Ball is in the southwestern cave. Walk north from
(560, 2212) to enter. Take the western passages south, cross the long
southern corridor and go north past the rolling boulder. Follow the
right wall around the rockfall. Touch the ball at (1408, 384), then
continue north to leave. If you already defeated Cui on the surface
near (592, 1336), you can leave safely. Otherwise he ambushes you
outside. Escape is available only in the first encounter.

Three chests in the six-star cave are traps. Watch out at (384, 640),
(384, 896) and (640, 1136). Each explosion can cost the party up to
50 HP. The chest stays gone when you return.

After finding Cargo, meeting Tsumuri and Maima, rescuing Dende and
getting the six-star ball, return to your ship on Namek. Land near
(336, 916) to face Dodoria. You cannot flee this fight. Victory
switches the story to Goku.

On either visit, Goku can recover HP and Ki for free on the lower deck.
Stand just below the center console, face up and press Z. Choose the
first answer to recover or the second to decline. X also declines.

After the briefing, walk up the ladder and release Up as soon as you
change decks. Walk down, then right to stand below the central machine.
Walk up into its base. Advance the dialogue with Z, choose 10× to 100×
with Up or Down, then confirm. Pick a battle card and press Z to play it.
Unlike King Kai’s timed exercises, this training has no round limit.
R quits at card selection without using a session. Losing all HP ends
the game. Each victory adds two levels. After five victories, control
switches to Piccolo at King Kai’s.

As Piccolo, talk to King Kai just above the starting point. Win the
three gravity exercises in 10, 6 and 3 rounds respectively. Recover
at the house to the right when needed. Talk to King Kai again to
fight Nappa and Raditz together. After winning, speak to him once
more to finish training. Advance the Vegeta and Zarbon scene with Z.
Control returns to Gohan on Namek at (2696, 2688). Walk up from
(1164, 1928) to collect the four-star Dragon Ball. Inside the house
at (820, 1908), search the right-hand pot for 58 credits.

Enter the southern cave from (304, 2725). Find the doors at
(672, 1132), (648, 428) and (568, 220). Inside each room, face the
north wall, press Z and choose the upper answer. The last three
switches must be those three in any order. Walk east through the new
passage and search the tablet from (1664, 324) to learn the passphrase.

Return outside and enter the northern cave from (856, 981). Face up
and press Z at the eastern spring (1920, 931) to recover HP and Ki.
Do the same at the western spring (384, 931) to give the passphrase.
Walk west through the opening to the next cave. Head south to face
Aprico at (512, 768). Enter the chamber at (384, 428) and walk north.
Nail joins your party to fight his double. After the battle, return
through the south door. Follow the long corridor south around the
central wall, then northeast to (1512, 896). Walk south through the
last tunnel to return to Namek near the Grand Elder’s house.

**Flashing light warning.** The Grand Elder’s power increase flashes
the room between white and its normal colors for nearly two seconds.

Face up at (896, 544) and press Z. Walk straight up to take the lift.
Press Z to advance the conversation. The Elder gives Gohan the
one-star Dragon Ball and raises the party’s levels. If you skipped
the cave encounter, Nail joins here. Walk down to return to the lower
floor and leave the house. Nail says goodbye outside.

Enter the tunnel at (600, 469) and head north. In the western cave,
go around the south wall and north past Aprico’s former post. Leave
at (640, 16). Walk east through the spring cave and take the south
exit at (1664, 1513). Vegeta joins the party to face Zarbon. Win
both battles and advance the dialogue with Z.

After the flight to Bulma and the five arrivals on Namek, control
returns to Goku. Use the ladder and repeat the gravity exercises.
The win counter resumes at five. At ten wins Goku earns a bonus
based on the gravity selected for each win. Control returns to
Gohan’s party on Namek at (896, 2048). Press Z to advance the dialogue.
The five Ginyu Force members introduce themselves automatically.
Press Z again at the group pose. Goku arrives in time to fight Recoome and Guldo
if he finished training below level 34. Otherwise Gohan’s party fights
without him. Walk north to face Jeice and Burter, or leave the area
and they will catch up with you. Goku joins this fight if he reached
level 34 or 35.

Head northeast toward the ship at (1984, 864). If Goku finished
training at level 36 or higher, he lands here. Goku faces Captain
Ginyu alone. After Body Change press Z to take control of the others
for the rematch. If Goku falls first, the party fights Ginyu in his
original body. Press Z through the dialogue for that outcome before
choosing cards. Win to recover the one-star Dragon Ball. Advance
the healing chamber dialogue with Z to return to (1976, 856).

Go northwest to the cave entrance at (1840, 672). Inside, head west
at the first fork, east at y=512, then south along the right wall.
Follow the lower passage west to (352, 1536) and walk north to face
the impostor. Collect the other six Dragon Balls and leave by the
north exit at (384, 16).

The [dragon summoning scenes](docs/portable.md#the-wish-scenes) on Earth
and Namek include rapid flashes. Press Z during the opening call to
speed up the text, then press again to summon the dragon.

During Nail’s duel with Frieza, reaching round six unlocks a third
wish. Use Up or Down to choose the Porunga card (top) or the Tail
card (bottom) and press Z. Losing the duel still advances the story.
After landing at (1136, 2480), fly slightly east to x=1152, then
north to y=1200. Turn west to x=896 and continue north to y=580.
Land and walk north toward Frieza. Keep Gohan alive through the fight and
advance the dialogue with Z to take control of Piccolo on eastern
Namek at (2240, 1256).

Fly north to y=1152. Choose one of two routes from there.

- To fuse with Nail, go west to x=632. Land, walk north to (632, 1136)
  and press Z facing Nail. Gohan’s party resumes the fight.
- To join the fight directly, go west to x=896, north to y=660 and
  west to x=584. Land and walk north. Piccolo leads the combined party.

Both routes fight Frieza’s first and second forms in sequence. Advance
with Z after the battle. You regain control at (896, 2008).

Fly north to y=1280 and east to x=1532. Follow the narrow gap north
to y=1274, east to x=1540 and north to y=1184. Fly east to x=1656,
land, and walk north to talk to the two Namekians. Without Piccolo,
you receive the Grand Elder and Piccolo cards. With Piccolo, answer
Yes to fuse with Dende or No to keep him in the party.

To reach the guards from the Namekians, fly south to y=1278, west
to x=1546, south to y=1388, then west to x=1530. Head south to
y=1528 and east to x=1636. Turn north and land at y=1440. Walk north
to start the three guard waves and fight Frieza’s third form.

Keep traveling on Namek. After three to five ordinary encounters,
Frieza interrupts the next one. Defeat him three more times. On the
fourth interruption, advance the dialogue with Z. The party moves
automatically toward (2176, 2688). Fight the third form and then the
fourth form. Dende leaves the party between battles if he is still
with you. An early victory goes straight to the epilogue.

If Frieza survives three rounds in his fourth form,
the game switches to Goku in the healing chamber. Advance the
dialogue with Z. Goku emerges alone at (1968, 864). Fly south to
y=1278, west to x=1546, south to y=1388 and west to x=1530. Fly
south to y=1528, east to x=1660, south to y=2560, then east to
x=2048. Entering the island region reunites Goku with the surviving
fighters. Damage already dealt to Frieza carries over. Goku’s solo
flight is free of random encounters.

In the reunited party’s fight with Frieza, Goku can turn Super Saiyan
at level 47 if another fighter falls while Goku is still standing.
He reaches level 48 with 800 HP, 189 Ki and 4,999,999 battle power.

After victory, the epilogue and 15 staff pages play automatically.
If Goku is Super Saiyan and Vegeta survives, keep watching after the
credits. Vegeta leaves the party and challenges the remaining fighters.
Defeat him to see the Capsule ship return to Kame House. Both endings
let you press Z at the end title to start over.

**Flashing light warning.** Some scripted recoveries, including healing
during Gohan’s sparring, flash the background rapidly for 96 frames.
Press X to skip a healing effect. The party keeps the recovered HP and Ki.

The card shop is west of Kame House. Enter from (708, 1116), walk
straight up to the counter and press Z. The upper choice buys cards
and the lower choice sells them. Use the arrows to browse, including
Down past the third row to see the next page. Check the price below
the card portrait before pressing Z. **Z immediately buys or sells
the highlighted card once the cursor appears.** While the merchant is
speaking, Z speeds up the text. X backs out of the list. The question
after a trade asks whether you want to keep shopping. The shop shares your
credits and inventory with the rest of the route.

Press C on the field or before choosing the first hero in a normal
battle to see your cards and party stats. Training forbids card use.
Select a recovery card with the arrows and press Z. Choose a living
hero who needs recovery and press Z again. X cancels before use.
Six single-target cards restore HP, Ki or both.
In combat, try a full HP recovery card when Goku has 1–5 HP. He can
gain a level. Press X after recovery to return to battle commands.

Shenron (シェンロン) restores HP and Ki for the party in order, both
in battle and on the field. Select it and press Z again to confirm.
X cancels before healing starts. The card is spent even when everyone
is healthy. See [Shenron’s recovery rules](docs/portable.md#shenron)
for the original game’s unusual handling of low HP and level gains.

Porunga (ポルンガ) grants three [battle wishes](docs/portable.md#porunga).
Use the arrows and Z to turn all five cards into 8/8 Ki cards, raise
one fighter's level or halve enemy HP. Each wish works once per copy.
Press X to leave the remaining wishes for another battle. In the field
inventory each copy shows 50 points per wish left, starting at 150.
The shop still pays 150 credits for a partially used copy.

King Kai raises one fighter’s battle power by 25% and Grand Elder
raises it by 50%. Choose a living fighter with the arrows and press Z.
Each fighter can receive one of these boosts per battle. While boosted,
a fighter can still heal but misses the low-HP level bonus.

Launch (ランチ) lets one fighter attack the entire enemy group for the
current round. Press C before choosing a fighter, select Launch, then
choose the fighter and press Z. You can use another copy on a different
fighter. The effect also applies when you choose Auto.

You can also trade a regular Launch card during the Saiyan invasion.
Talk to Yajirobe at (891, 1387) on map 5, then visit Oolong at
(1172, 564). Talk to Oolong again after he asks for Launch. Bring
the frog he gives you back to Yajirobe for his support card.

On Namek, enter at (1668, 1908) on map 11 and walk around the left
side of the table. After the first conversation, return with both
Scouter A and Scouter B to receive Frog and Piccolo. This Frog card
automatically intercepts Ginyu’s Body Change. The one from Oolong is a quest item.

Tail and Moon (シッポとつき) turns Gohan into a Great Ape for the battle.
With Gohan conscious, open the bag before assigning commands. Select the
card with Z, then press Z again to confirm or X to cancel. Once you give
orders, Gohan transforms before ordinary turns and fights with ten times
his battle power. Press X during the transformation to skip to the
BP display. Gohan still gets to play his card. When he punches a
normal-sized opponent, the camera cuts from his face to his fist.
The defender can block, recoil or jump over the punch. Great Ape
Vegeta uses the same attack from the other side. When both fighters
are Great Apes, the camera shows them facing each other before the
attacker rushes across the screen. A normal-sized fighter attacking
a Great Ape makes two flying passes. A block brings the fighter
to a stop with a yellow surprise mark.

Vegeta (ベジータ) joins your team for one battle at level 17 with
24,000 BP. Use the card before assigning commands, then choose him
like any other fighter or press A for Auto. He leaves after battle.

Yajirobe (ヤジロベー) makes one extra attack. Choose an enemy before
committing a fighter. Yajirobe draws his own card and interrupts when
his attack rank ties or beats the next fighter’s. The interrupted
fighter keeps their turn. You can call Yajirobe once per round.

Piccolo (ピッコロ) changes one enemy’s card to 1 attack and 1 defense.
Open the bag before choosing a fighter, select Piccolo and use the
arrows to preview each enemy’s card. Press Z to use it or X to cancel.

Grandpa Gohan (じいちゃん) makes one enemy miss an action. Press Z to
open the target list, then use the arrows to select a fighter. Z uses
the card and X cancels. You can use one copy per round.
This is separate from the Gohan card used against Raditz.

Dragon Radar (ドラゴンレーダ) shows nearby Dragon Balls. Press C on the
field, select the radar and press Z. Each additional press of Z doubles
the range until it cycles from 8× back to 1×. Press X to close it. The
radar stays in your bag. In most caves it measures from the entrance.

Flight (ぶくうじゅつ) returns you to a stored entry point. Open the bag
with C and press Z on Flight. In the linked Namek caves you land at the
entrance you used. The card works while airborne and costs one copy.
For ordinary takeoff and landing use F.

Scouter A and B (スカウター) measure enemy battle power. Press C on
the field and select one with Z. Equipping a new Scouter replaces the
old one. A lasts two fights and breaks above 22,000 BP. B lasts five
and breaks above 300,000 BP. Press Z to finish scanning and Z again
for commands, or X to skip. An overload still breaks the device if
you skip. Saving preserves the remaining uses.

Hold F at the main battle menu to inspect the enemy party. Release
it to return. Frieza blocks this view when he occupies the center.
Without a Scouter you see an HP gauge and battle power. A working
Scouter shows exact HP and Ki, even on its last use. A reveals the
opening enemy cards. B also reveals replacement cards. When you
choose an attack or item target, both models show exact HP in place
of the gauge.

Bubbles (バブルス) skips the next five random fights. Use it on the
field and press Z to dismiss the message. Another copy resets the
count. Scripted fights can still start.

Six more support cards modify your hand. They can set attack to 8,
set defense to 8, change a card to the technique suit or redraw the
whole hand. Turtle (ウミガメ) swaps attack and defense on all five cards.
Goku (ゴクウ) changes one card to an 8/8 wild card in battle. The Earth
shop sells the defense, redraw and Turtle cards on its second page.
Select the item with Z, use the arrows to choose an
eligible card, then press Z again to confirm. X cancels before use.

For training, fly northwest to the white dome near the northern coast
at (660, 356). Land, enter and walk straight up to the counter.
Press M to open the indoor menu. It lists はなす (Talk), しらべる (Search),
カード (Cards) and メニュー (Menu). Select Talk with Z, or press Z at
the counter to speak directly. The number between the two portraits
shows the sessions left.
Choose はい (yes), then バトルしゅぎょう (battle training) or
きあいしゅぎょう (Ki training). Use Up or Down to choose and Z to confirm.
Battle training requires 20 credits at starting levels. You pay 10 to enter
and another 10 if you flee. After the walk to the doorway and the
arena fade, press Z at the announcement to reveal your opponents.
The three commands are Fight, Run and Menu. Escape is guaranteed
before you commit a card. Press Z after the escape message to return
to the doorway. Losing a required fighter here still means game over.
After winning you can take the prize or fight again.
For Ki training, press Z at the question to open the fighter list.
Use the arrows to select Goku (ゴクウ) or Piccolo (ピッコロ), then press Z.
After the walk from the counter, press Z to advance the explanation
at the cliff and the four instruction pages. With too little Ki, the
trainer sends you back without taking a session. When the final
message clears, tap Z, X, A or R for five seconds.
The aura grows at 9, 21, 35 and 49 presses. When time runs out,
the camera pans to the rocks. A miss leaves them intact. Higher
scores send them flying faster. Press Z while the result is printing
to speed it up. Press Z again after the text finishes to see the Ki
cost, then confirm to return to the room.

The opening leads to Kame House on Earth. Field text is Japanese.
The English command panel and turn timing are provisional. Other support
card effects, most battle animations, some music cues, most effects and some story events are still missing. Locations beyond Kame House can require
unconnected scenes or services.
See [field player checks](docs/portable.md#standalone-field-player).

### Offline browser player

The same field loop can run in a single HTML file with keyboard and
touch controls. Build with Zig 0.13 on your PATH, Python 3 and CMake.
Open `build-field-web/dbz-field.html` locally. Use Pause or Esc to pause.
Select Enable sound or use a game control to start audio. Mute keeps the
music in sync with play. The browser stores three slots in local storage. Keep the same browser
profile and file location. Moving the HTML file, clearing site data or
using private browsing can make the saves unavailable. The player reports
a storage error if the browser blocks saving. Restart leaves saves intact.

```sh
cmake -S . -B build-field-web -DDBZ_ENGINE_ONLY=ON -DDBZ_FIELD_WEB=ON
cmake --build build-field-web --target dbz-field-web
```

To compare the embedded WebAssembly renderer against the native frame
checks and play through a battle, run
`node tests/field_web.mjs build-field-web/dbz-field.html`. Check stereo playback
and pause controls with `node tests/field_audio_web.mjs build-field-web/dbz-field.html`.

### Portable engine

Build and test the C11 library independently of the ROM, LakeSnes, SDL and Python.

```sh
cmake -S . -B build-engine -DDBZ_ENGINE_ONLY=ON
cmake --build build-engine
ctest --test-dir build-engine --output-on-failure
```

The [field loader](docs/portable.md#field-and-building-arrivals) reads
48 field layouts and 16 indoor layouts, places heroes at entrances,
and checks movement against the corresponding collision tables.
[Object loading](docs/portable.md#loading-buildings-and-characters)
uses story flags to place scenery and characters. The portable tests
walk to the first house, draw the occupants and select
[first and repeat dialogue](docs/portable.md#field-dialogue).
The first conversation awards a support card. The C script player recognizes
all 103 action requests across the 368 field scripts. Tests run each script
in isolation with both prompt preferences. The host still supplies story
state and runs the requested scenes. The [Search command](docs/portable.md#searching-the-field)
finds hidden cards and credits and tracks which rewards were taken.
The [shop rules](docs/portable.md#support-card-shops) cover all 34
merchants, their stock, and buying and selling support cards.
[Battle training](docs/portable.md#battle-training) includes entry fees,
opponent selection by building, the choice to continue and payouts after
one to ten wins. Ki Training covers
character selection, the [300-frame exercise](docs/portable.md#ki-exercise),
Ki costs and rewards, and roster restoration.
To preview the
[Japanese text and portraits](docs/portable.md#japanese-text-and-support-cards),
run either command without a ROM. The first shows the conversation
at Kame House with the Turtle card name inserted. The second shows
the training menu. Edit [the Japanese messages](src/engine/messages.inc)
and rebuild to preview changes.

```sh
build-engine/dbz-dialogue --script 19 first-house.ppm 4019
build-engine/dbz-dialogue --script 63 training-menu.ppm
```

The [story event player](docs/portable.md#story-events) uses the 83
event entries and checks branches, movement and battle outcomes. The
Mr. Popo rescue test runs from conversation through combat to the reward.
Three Earth recruitment events now run through dialogue, party changes
and a map reload. [Scene characters and fades](docs/portable.md#scene-characters-and-fades)
include world movement and screen positions. The tests compare 35 transitions
frame by frame. [Scripted movement](docs/portable.md#scripted-movement)
handles camera scrolling, takeoff and landing. The Earth map preview
uses the same sprite graphics loader as story events.
All 83 story entries now use [1,389 commands](src/engine/story_commands.inc)
defined in C. The standalone player handles a subset of these events.
The [event 22 chase](docs/portable.md#event-22-chase) has frame comparisons
and two playable outcomes in the engine tests. The standalone engine
still needs a game loop that connects these commands to the display,
sound and transitions before it can play the whole story. [Battle introductions and gravity training](docs/portable.md#battle-introductions)
have separate checks against the original routines.

The [story party code](docs/portable.md#story-parties) recruits heroes,
saves and restores their stats, and selects the roster for each of the
32 story map entries. A separate test carries a party through four
roster changes and into battle without running the story scripts.

All six recorded field routes run without a ROM.
Each replay [starts a new game](docs/portable.md#starting-a-new-game)
with the original roster, opening hand, map location and camera.
The [battle loop](src/engine/encounter.h) runs four of these routes
through victory. After the two-round fight the replay
[returns to the field](docs/portable.md#return-to-the-field), flies east
and takes the same heroes and cards into a second encounter.
On the fifth route the engine rolls an enemy retreat and resumes flight
without awarding experience. On the sixth the player tries to escape
four times and keeps the weakened hand after returning to the field.
These tests run without an emulator
and use [recorded timing and random samples](docs/portable.md#battle-loop).

```sh
cmake -S . -B build-engine -DDBZ_ENGINE_ONLY=ON
cmake --build build-engine
ctest --test-dir build-engine -R engine_routes --output-on-failure
```

The same test also runs three synthetic battles through the
[power boost and held charge](docs/portable.md#power-boost-and-held-charge).
They exercise the Ki cost across turns, cancellation and restoration
of the original power when Ki runs out.

The standalone renderer draws 48 field backgrounds and 16 interiors
without a ROM. Use `--map` with IDs 0 through 47. Earth is map 0 and
the cave is map 2. Room numbers 0 through 15 select layouts,
so several buildings may share a room. Use `--building` with an ID from
0 to 159 to include the initial occupants and furniture. The preview
leaves the player out and clears all story flags. The outdoor overlay
uses the nine starting buildings. Choose new PPM files for output.

```sh
build-engine/dbz-overworld map.ppm
build-engine/dbz-overworld --map 2 cave.ppm
build-engine/dbz-overworld --room 7 room.ppm
build-engine/dbz-overworld --building 8 trainer.ppm
build-engine/dbz-overworld earth.ppm --buildings
```

The formation viewer builds and runs without a ROM or emulator.

```sh
build-engine/dbz-formation 17 formation.ppm
build-engine/dbz-formation 17 battle.ppm --battle
build-engine/dbz-formation 17 ground.ppm --ground --battle
build-engine/dbz-formation 17 namek.ppm --scene=namek --battle
build-engine/dbz-formation 26 special.ppm --pose=0
build-engine/dbz-formation 0 goku-kick.ppm --action=12
build-engine/dbz-formation --landscape 7 earth-plains.ppm
build-engine/dbz-formation --landscape 7 earth-sky.ppm --flying
```

The default view draws standing enemies on a solid background.
Use `--scene=` with `earth`, `earth-sky`, `namek`, `namek-sky`, `kai`, `cave`
or `gravity`. The `--ground` shortcut selects Earth. Ground scenes include
standing shadows. Add `--battle` for the opening hand. Without a scene
argument, `--battle` uses the Earth sky. The cave preview uses the palette
for map 0. The field player chooses the palette from the current map.

Group 3 is the first flight encounter and group 17 uses all five slots. Groups 26
and 90 through 100 lack standard standing graphics. Use the special scene
option `--pose=0` or `--pose=1` to supply the first slot's appearance.
The same group can look different depending on the scene. To change
the art, edit [palette-indexed tiles](src/engine/fighter_tiles.inc)
and [fighter layouts and colors](src/engine/sprites.c), then rebuild
the viewer. The cartridge verification target requires unmodified data.

With `--action=N`, the first argument is a fighter ID and N is the slot
on that fighter’s animation sheet. For example, slot 12 shows Goku kicking.
Slot 37 shows the face used for Kamehameha and the Super Saiyan
transformation. The viewer reads sequential and explicit tile positions.
To preview successive uploads, use a comma-separated list such as
`--action=5,12`. The viewer draws the last slot, retaining any tiles
left over from earlier uploads. It rejects missing tiles. Use the order
from the animation you are studying, since unrelated uploads can leave
incorrect pixels behind even when every tile is present.
See [the sheet index](src/engine/fighter_sheets.inc), [tile blocks](src/engine/action_tiles.inc)
and [relative positions](src/engine/pose_offsets.inc).

The sample tool exports the two sound banks without a ROM. Choose
bank A or B and a slot from 0 through 13. Each command creates a new
mono WAV file at 32 kHz.

```sh
build-engine/dbz-samples A 0 instrument.wav
build-engine/dbz-samples B 5 short-sample.wav
```

One-shot sounds play once. Loops sustain for one second at unity pitch.
To audition a complete arrangement, use `music`, the bank, the track
number and a time limit in seconds (1–600). Bank A contains tracks
1–14 and bank B contains 1–8. Output is stereo at 32 kHz. Songs
without loops stop when they finish.

```sh
build-engine/dbz-samples music A 1 20 field.wav
build-engine/dbz-samples music B 1 20 battle.wav
```

The [music player](src/engine/music_audio.c) reads the same
[bank A](src/engine/music_a.inc) and [bank B](src/engine/music_b.inc)
scores that rebuild the cartridge. Slides, vibrato and envelopes are
approximate. The player omits echo and pitch envelopes. The browser and Linux
players use these arrangements during the opening, travel, encounters
and victory. See [music selection](docs/portable.md#music-selection)
for timing and remaining gaps.

The [effect sequencer](src/engine/effects.c)
provides timed notes and controls for 61 sound effects across both banks.
The Linux and browser players render cursor movement and confirmation
from these scores. Press Z at the title to hear the confirmation sound.
Battle menus use the second instrument bank. On Namek, the rescue card
picker plays a separate phrase when it accepts a card. Goku’s Shōgekiha
plays a noise loop as he raises his palm and a three-voice impact on a
damaging hit. Kamehameha plays a rising orb sound, a descending beam
and a fading explosion on a damaging hit. The rapid-fire attack plays
four casts and follows the projectiles through hits, deflections and
dodges. Taiyōken starts its alternating tones one frame before the rays.
Basic punches, kicks and several combos now play impact and dodge
sounds. A guarded downward strike stops after the fifth contact.
Chases, charges and double strikes follow the contact sounds through
the camera cuts. A charge can keep rushing under a dodge or block.
On a cliff hit the dive and the landing each have their own crash.
Effects play in the center of the stereo mix. Outside the rush, new
effects can interrupt earlier ones. Many actions still lack sound cues.
See the [effect renderer](src/engine/effect_audio.c),
[waveforms](src/engine/waveforms.inc), [sample player](src/engine/samples.c)
and [cartridge audio layout](cartridge/README.md#instrument-banks).

The portrait tool also runs without a ROM. Use a speaker ID from 0 to
151 or supply your own 32×32 tiles and palette. Choose new output paths.

```sh
build-engine/dbz-portraits show 0 goku.ppm
build-engine/dbz-portraits flight 4 raditz.ppm
build-engine/dbz-portraits preview assets/androids/android-18.4bpp assets/androids/android-18.pal android18.ppm
build-engine/dbz-portraits pack assets/androids/android-18.4bpp assets/androids/android-17.4bpp pair.lz
```

The flight preview accepts [IDs 0–44](src/engine/flyers.h), in declaration
order. It renders the [24 drawings](src/engine/flyer_art.inc) using
[45 color schemes](src/engine/flyers.c). The opening uses ID 4 for Raditz.
Battle follow-ups use the same drawings for fighters with close-ups.
The [landing scenes](src/engine/landing.c) use six landscapes on Earth
and Namek plus the lawn outside King Kai’s house. Fighters on either
side can hit the ground, splash into water or break through a cliff
depending on the landscape and attack.
The 91 supported fighter records share 28 falling poses and
28 sideways poses. Edit the [fighter tiles](src/engine/fighter_tiles.inc)
and their positions for [falls](src/engine/landing_art.inc) or
[cliff hits](src/engine/cliff_art.inc). The cliff artwork also defines
the pieces that break away and how far they travel each frame.

Edit [drawings](src/engine/portrait_pixels.inc) and [speaker assignments
and colors](src/engine/portraits.c) to change the originals. Several
speakers share artwork or palettes. The [Android pair](assets/androids)
remains separate from the original roster.

The portable library contains [input and menu handling](src/engine/input.h),
[terrain rendering and camera movement](src/engine/terrain.h),
[movement and collisions](src/engine/movement.h), [flight and encounters](src/engine/flight.h),
[enemy parties, cards, battle openings and drawing](src/engine/battle.h),
[manual and automatic battle commands, techniques, initiative, damage and hit resolution](src/engine/combat.h),
[fighter tactics and move overrides](src/engine/tactics.h),
[experience and level gains](src/engine/progression.h), [map exits](src/engine/world.h),
[actor animation and world drawing](src/engine/actors.h),
[object and character interaction](src/engine/interaction.h), [graphics decompression and
tile layout](src/engine/graphics.h) and [random streams and effect setup](src/engine/random.h).
The desktop and browser hosts share keyboard mapping and button updates.
The browser also uses timed presses and menu decisions. Desktop `--verify`
compares terrain, sprites, interactions, battle setup, planned moves, turn order, accuracy,
follow-ups, counters, damage, HP, Ki and experience with the running game. The original timed
code still drives gameplay. See [portable C verification](docs/portable.md)
for the exact comparisons and their limits.
The reference host still requires the ROM. A separate [cartridge
rebuild](#cartridge-rebuild) checks the original machine code and data.

Keep portable rules in `src/engine` with explicit state and named inputs. Keep
SDL events, CPU registers, address mappings and timing in the host or reference
implementation. Test each rule independently, then compare integrated replays
against the reference before retiring the old path. A matching replay establishes
behaviour on that route only.

### Cartridge rebuild

The cartridge target produces the complete Japanese Rev 1 game from source.
It uses 65816 and SPC700 assembly for the original processors and C packers
for the data. The [portable C engine](docs/portable.md) runs separately.
Full cartridge coverage does not establish full gameplay coverage in C.

Install a C11 compiler, CMake 3.20+, Python 3.8+ and cc65 (ca65 and ld65).
With no ROM configured, run these commands from the project root.

```sh
cmake -S . -B build-cart -DDBZ_ENGINE_ONLY=ON -DDBZ_CARTRIDGE=ON
cmake --build build-cart --target cartridge test-compress
ctest --test-dir build-cart -R "cartridge_rebuild|graphics_compression" --output-on-failure
```

The output is `build-cart/cartridge/rev1.sfc`. The builder rejects gaps
and overlaps, computes the SNES checksum and checks the complete image
against SHA-256 `962aa7a09765a97164af67098877a8fe5b7f1ea9db738561eb466b7600fd241c`.
It writes the file only after verification.

To compare each byte to your own dump as well, pass
`-DDBZ_TEST_ROM="/path/to/rev1.sfc"` at configure time. The comparison
accepts a 512-byte copier header. See the [cartridge source map](cartridge/README.md)
for the file ranges and build details.

### Research inventory

<!-- inventory:start -->
Reviewed low-level C inventory: **13,593 instruction sites**.
Static analysis: **13,237 instruction variants**.

These counts come from different inventories. Their overlap is unknown.
Neither measures portable C completion. Run `python3 tools/progress.py`
for details or use `--update-readme` to refresh this block.
<!-- inventory:end -->

See [the progress record](docs/progress.md) for measured coverage and evidence,
[the prototype guide](docs/prototype.md) for commands and controls, and [the
RAM map](docs/ram-map.md) for recovered buffers and graphics queues.

## Build

Requirements:

- CMake 3.20 or newer;
- Ninja or another CMake generator;
- a C11 compiler;
- SDL2 development files;
- Python 3 for the checkpoint integration test.

On macOS with Homebrew:

```sh
brew install cmake ninja sdl2
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build --parallel 4
ctest --test-dir build --output-on-failure
```

To enable the ROM-dependent differential tests, configure with your local ROM:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo \
  -DDBZ_TEST_ROM="$DBZ_ROM" -DDBZ_EXTENDED_TESTS=ON
```

Without a local test ROM, CTest runs the portable engine tests and
the progress checks. The differential tests run when a test ROM is available.

Run `ctest --test-dir build -R '^title_equivalence$' --output-on-failure`
to compare the C player with the cartridge from Continue through field
commands. The paging route compares every pixel for 1,159 consecutive
frames, including selection at both ends of a ten-card inventory, scrolling
onto a short second page and backing out to the map. Five other routes
compare every frame while discarding a card, discarding the last card,
choosing No, trying to discard the Dragon Radar and trying to use King
Kai’s battle-only card on the map. Five recovery routes each compare
1,159 frames. They cover restoring HP, restoring Ki, restoring both,
cancelling the fighter selection and dismissing the full-health warning.
Eight hand routes cover the three upgrades, cancellation, the maximum-rank
warning, Turtle and two Redraw timings. The Turtle test compares 1,659
frames through the return to the map. Each Redraw test synchronizes the
two random seeds once at the start of the animation. The C player then
draws all five cards independently. Tests compare attack, defense and
suit while the cards are still hidden, every frame of the reveal and
the final hand on the map. Earlier menu timing can still change the
starting seeds in an uninterrupted game.

The test suite compares the translated routines with the actual original ROM
instructions across exhaustive and randomized cases. It also verifies that a
run split across a checkpoint produces the same machine state, video, and PCM
audio as an uninterrupted run.

## Run it

Set `DBZ_ROM` to the path of your local ROM, then run a deterministic replay:

```sh
export DBZ_ROM="/path/to/Dragon Ball Z - Super Saiya Densetsu (Japan) (Rev 1).sfc"
mkdir -p artifacts/replay
build/dbz-port --rom "$DBZ_ROM" \
  --headless --verify --frames 5700 \
  --inputs tests/flight-event.inputs \
  --dump-dir artifacts/replay
```

The [battle replays](docs/battle-route.md) compare ordinary attacks, a follow-up
and a technique that costs two Ki. The fourth fight uses a disabling
technique and ends in round two after the enemy loses its turn. All four
victories award seven experience points. The escape test follows three
failed attempts and a successful fourth attempt. With extended tests
enabled, run these scenes from reset.

```sh
ctest --test-dir build -R '(victory|technique|follow_up|disable|escape)_equivalence' --output-on-failure
```

For caller diagnosis, `DBZ_DISABLE_NATIVE_AT=BB:AAAA` forces one native entry
point back through the reference interpreter while leaving other replacements
enabled. This is useful for isolating nested native-call context issues.

To capture caller context for an unresolved routine, set `DBZ_ENTRY_TRACE`
to its address (for example `03:99A6`). The native runner writes matching
pre-instruction CPU register and cycle snapshots to `entry-snapshots.csv`; this local
file is ignored by Git and never contains the ROM.
Set `DBZ_TRACE_REFERENCE=1` alongside it to label snapshots from the reference
interpreter as well as the native run.
The first matching entry in each mode also writes a complete local emulator
state to `entry-snapshot-native.state` and `entry-snapshot-reference.state`.
Those raw snapshots can be replayed directly for a short, exact-state probe:

```sh
build/dbz-port --rom "$DBZ_ROM" --headless --verify --frames 1 \
  --load-state entry-snapshot-reference.state
```

`--load-state` is intended for local differential diagnosis. It requires a
raw state produced by this build and loads the same bytes into both the native
and reference instances; it does not include ROM data or create a portable
save format.

For an interactive window, omit `--headless --frames`:

```sh
build/dbz-port --rom "$DBZ_ROM"
```

Keyboard controls are arrows, `Z`/`X` for B/A, `A`/`S` for Y/X, Enter for
Start, Right Shift for Select, and `D`/`C` for L/R. `P` pauses, Tab enables
turbo, and Escape exits. The game text is Japanese; no translation patch is
applied.

The host remembers the last absolute ROM path for windowed launches. Battery
saves go to the SDL preferences directory on macOS unless `--save-dir` is
specified. Headless runs do not touch personal saves unless explicitly given a
save directory.

## Checkpoints

Every successful dump writes `final.dbzstate`. Resume it with:

```sh
build/dbz-port --rom "$DBZ_ROM" \
  --headless --verify --frames 600 \
  --load-checkpoint artifacts/replay/final.dbzstate \
  --dump-dir artifacts/continued
```

The checkpoint is bound to the ROM hash and includes a checksum, machine state,
audio phase, and DSP output history. Raw diagnostic `final.state` files are not
accepted as checkpoints; use `--load-state` only for the exact-state probes
described above.

## Native macOS bundle

On macOS, the packaging script creates `dist/DBZ Native Port.app`, bundles SDL2,
includes the relevant license notices, and verifies the ad-hoc signature:

```sh
python3 tools/package_mac.py
open "dist/DBZ Native Port.app"
```

The bundle is a local developer build, not notarized. Its minimum macOS version
is derived from the executable and the SDL library used for that build. The
current local Apple Silicon package reports macOS 26.0; build SDL yourself for
an older deployment target.

## Project shape

`src/native.c` contains the game-specific replacements and `src/native_video.inc`
contains the graphics-transfer routines. `src/main.c` is the portable SDL host.
`third_party/lakesnes/` contains the pinned MIT-licensed hardware core and local
sanitizer fixes, with provenance recorded alongside it. `research/` documents
the ROM, recompiler experiments, and reverse-engineering decisions. The earlier
SNESRecomp output remains a feasibility experiment and is not linked into the
active executable.

The repository intentionally keeps original-address semantics visible rather
than hiding the work behind a large generated code dump. Each new replacement
must pass differential tests before it is included in a replay.

## Roadmap

1. Recover the animation timing that drives battle draws and reactions.
2. Recover the remaining NMI, initialization, menu, map, and battle routines.
3. Extend replay coverage through progression, saving, endings, and every major
   gameplay subsystem.
4. Compare the host against an independent emulator for hardware fidelity.
5. Validate builds on additional platforms and toolchains.

This is an ongoing reverse-engineering project, not a completed decompilation.
The current executable demonstrates the workflow and the correctness gates;
it does not yet replace the full original game logic.

## Legal and attribution

The game ROM and its artwork, music, text, and other copyrighted material remain
the property of their respective rights holders. This repository contains only
original research, reconstruction code, test tooling, and third-party code whose
licenses are included with that code. Do not submit ROMs, extracted assets, or
save files in issues or pull requests.

The hardware core is [LakeSnes](https://github.com/elzo-d/LakeSnes), pinned and
credited in [`third_party/lakesnes/PROVENANCE.md`](third_party/lakesnes/PROVENANCE.md).
Its MIT license is included in the repository. The recompiler experiment is
kept separate from the executable and retains its upstream licensing terms.
