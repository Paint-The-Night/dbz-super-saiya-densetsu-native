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
573 occupied calls, with zero skips. The host still interpreted 8,821,603
CPU instructions on this route. These figures describe this replay only.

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
