# Battle replays

## Victory and experience

To exercise an entire fight from reset, run the 6,000-frame victory scene.

```sh
python3 tools/run_scenes.py --binary build/dbz-port --rom "$DBZ_ROM" --only ja_victory
```

`tests/victory.inputs` flies north starting on frame 3,193 and presses
A every 32 frames from frame 3,880. Both fighters attack. The scene
checks seven player card draws, one round of enemy commands, two turn
choices, two damage calculations, both HP
changes, one enemy defeat, a total of seven experience points and all
nine party slots before returning to the field. At frame 5,650 the
reward is visible in the dialogue. To reproduce the screenshot, run

```sh
mkdir -p artifacts/victory
build/dbz-port --headless --verify --rom "$DBZ_ROM" --frames 6000 \
  --inputs tests/victory.inputs --capture-every 5650 --dump-dir artifacts/victory
```

## Follow-up victory

```sh
python3 tools/run_scenes.py --binary build/dbz-port --rom "$DBZ_ROM" --only ja_follow_up
```

The card and target selections are identical to the ordinary victory.
Starting with the second target confirmation, each remaining A press
arrives four frames later. The first hero attacks twice for 37 and
89 damage, ending the fight before the second hero acts.

## Technique victory

Run the same encounter with the first hero using the third card.

```sh
python3 tools/run_scenes.py --binary build/dbz-port --rom "$DBZ_ROM" --only ja_technique
```

Two right presses in `tests/technique.inputs` open a different attack
sequence. The technique deals 69 damage on frame 4,452. The first
hero pays two Ki on frame 4,849. The replay checks one hit, one
defeat, the Ki deduction and the same seven-point experience award.

## Disabling an enemy

Run 7,500 frames from reset through victory and the next encounter.

```sh
python3 tools/run_scenes.py --binary build/dbz-port --rom "$DBZ_ROM" --only ja_disable
```

In `tests/disable.inputs`, two down presses choose the third technique
(move $04). The second target confirmation arrives on frame 4,233.
Moving that confirmation and the remaining presses one frame earlier
makes the technique miss. The successful route spends six Ki, applies
one status effect and leaves the enemy with 11 HP. It loses its action.

The player keeps three cards and draws two more. Starting at frame
6,025, the recorded confirmations finish assigning the two remaining
commands. The second hero acts first and deals 34 damage. The battle
ends with seven experience points for each hero and a return to the field.

The desktop verifier predicts the effect from the fighters and random
sample before the attack, then checks the effect kind, remaining turns,
hit score and grade after the animation. The report records one
`status_checks` comparison and one observed `lost_turns` event.
The timed game still controls animation and round transitions.

The replay turns east on frame 7,000 and boosts on frame 7,010. At the
eastern map margin the party stops advancing but the encounter clock
continues. A second group appears on the update for input frame 7,239.
The new enemy has 45 HP and 238 power. The report should show 822
field updates, two formations, three enemy hands and one party return.
The second fight starts with zero accumulated rewards. The report's
`last_defeat_total` retains the seven points from the first fight.

## Player escape

Run the 4,800-frame route from reset.

```sh
python3 tools/run_scenes.py --binary build/dbz-port --rom "$DBZ_ROM" --only ja_escape
```

In `tests/escape.inputs`, two down presses select Run. The attempts
on frames 4,122, 4,197 and 4,293 weaken all five cards. The attempt on
frame 4,389 succeeds. The report requires four `escape_checks`, three
`escape_penalty_checks`, one return to the field and 729 field updates.
It also checks for zero initiative, hit and experience calculations.
The [portable escape test](portable.md#player-escape) checks all five
cards after the party returns.

## Enemy retreat

The 5,700-frame `ja_flight_event` scene starts north 13 frames earlier
and the enemy flees. The standalone test follows the formation and card
draws through the retreat roll and field return. The desktop report
requires one enemy retreat, one party return and zero commands or hits.
The game
still executes the original timed combat code. The engine predicts
battle setup, damage, HP, Ki and rewards at routine boundaries. The
[portable victory test](portable.md#two-hit-victory-in-portable-c) checks
all four victories without emulating combat.

## Opening checkpoint route

The opening checkpoint can be driven into the first encounter and battle
interface without distributing a ROM. Starting from
`artifacts/checkpoint-v1-opening/final.dbzstate`, use this deterministic input
route (starting frame, duration in frames, hexadecimal button mask):

```text
1 2 020
20 2 020
40 2 100
180 820 010
1001 2 100
1061 2 100
1121 2 100
1181 2 100
1241 2 100
1301 2 100
1361 2 100
1421 2 100
1481 2 100
1541 2 100
1601 2 100
1661 2 100
1721 2 100
1781 2 100
```

This selects **Fly**, holds Up through the map segment, advances the
encounter dialogue and exercises the battle interface.
The 1,800-frame replay was checked against the reference interpreter with
state, video, and audio hashes matching on every frame. The route is therefore
an integration target for native battle-logic reconstruction.

To reproduce this check from reset, without an existing checkpoint:

```sh
python3 tests/test_battle.py build/dbz-port "$DBZ_ROM"
```

The test creates the frame-3000 opening checkpoint using `tests/start-game.inputs`,
then resumes for 1,800 frames using `research/scout/battle-route.inputs`.
Both stages compare every frame against the reference. Temporary checkpoints
and traces are removed when the test finishes. It also checks that the actor-slot
update at `$00:98D5` was reached; this does not establish full-game coverage.

Configure with `-DDBZ_EXTENDED_TESTS=ON` to include `battle_equivalence` in CTest.
