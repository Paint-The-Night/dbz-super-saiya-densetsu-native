# Portable C verification

The engine can draw an actor frame using only typed input data. A pose
describes the tiles and their offsets. An actor supplies its pose, position
and palette. The caller owns the output frame, which can already contain
sprites from earlier drawing passes. Vacant slots do nothing.

## Actor drawing

`draw_actors` visits eight slots in order and appends visible sprites. Shared
palette mode makes later actors replace the same palette. This remains true
even if the sprite list is full. Negative X coordinates are valid. The original
stores the sign separately in the sprite high table.

The Rev 1 adapter in `src/actor_assets.c` decodes 16 poses and 152 palette
pointers from a validated image. The three palette bases at $02:A284,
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
573 occupied calls, and 2,452 world actor comparisons. Both skip counts
were zero. The manifest for `flight_equivalence` checks these counts.

## World rendering

`draw_world` handles 32 six-byte world records after the adapter decodes
them into positions and poses. The pose lookup uses 31 entries beginning
at $02:802E. Index 31 points outside the observed pose list, so it is
reported as unsupported. The largest supported pose has 60 parts.

The standard pass discards origins outside the interval 0 through 254 on
either axis relative to the camera. When bit 7 of $01E7 is set, the second
pass instead clips individual parts against a caller-supplied bottom edge.
Coordinates wrap at 65,536. The portable tests compare 2,048 generated world
scenes against the original interpreter. A further 128 cases compare the
timed adapter with the CPU state and ordered bus accesses after every step.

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
| With both changes | 2,509,794 |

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
