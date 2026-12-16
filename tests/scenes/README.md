# Scene regression packs

Declarative replay scenes for systematic host-level regression. The runner is
`tools/run_scenes.py`; design notes live in [`docs/scene-regression.md`](../../docs/scene-regression.md).

## Layout

| Path | Role |
|------|------|
| `manifest.json` | Scene pack definitions (id, mode, frames, inputs, chain deps) |
| `goldens/en/` | OCR-free EN smoke goldens — **hashes / PC signatures only** (no BMP/ROM) |
| `../start-game.inputs` etc. | Shared replay scripts (not duplicated here) |

## Modes

| Mode | Host flags | Pass criteria |
|------|------------|---------------|
| `verify` | `--lang ja --verify` | `report.json` → `equivalence_passed == true` |
| `smoke_en` | `--lang en` (no `--verify`) | Final `video_hash` + signatures match golden; `contrast_ja` asserts EN≠JA after crawl |
| `chain` | `--load-checkpoint <prior>/final.dbzstate` + relative inputs | Same as `verify` (JA) after loading dependency |

## Quick start

```sh
export ROM="${DBZ_TEST_ROM:-${DBZ_ROM:-Backup/Dragon Ball Z - Super Saiya Densetsu (Japan) (Rev 1).sfc}}"
python3 tools/run_scenes.py --binary build/dbz-port --rom "$ROM"
python3 tools/run_scenes.py --binary build/dbz-port --rom "$ROM" --list
python3 tools/run_scenes.py --binary build/dbz-port --rom "$ROM" --only ja_opening,en_title_smoke,en_intro_smoke,en_battle_smoke
python3 tools/run_scenes.py --binary build/dbz-port --rom "$ROM" --only en_title_smoke --update-golden en_title_smoke
python3 tools/run_scenes.py --binary build/dbz-port --rom "$ROM" --extended   # include longer routes
```

Default CTest (`scene_regression`) runs non-`extended` scenes when a test ROM is configured.

With `DBZ_EXTENDED_TESTS=ON`, `flight_equivalence` also checks that the
5,700-frame replay reaches three drawing passes and both interaction scans without skipping comparisons.
`expected_counts` in the manifest pins these observed call counts.

The extended `victory_equivalence` test runs `ja_victory` from reset for
6,000 frames. It checks a single defeat, seven experience points and all
nine party slots. See [battle replays](../../docs/battle-route.md).
