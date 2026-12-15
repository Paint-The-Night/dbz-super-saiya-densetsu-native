#!/usr/bin/env python3
"""Report independent research inventories without inferring source coverage."""
from __future__ import annotations

import argparse
import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PROBE = ROOT / "research/recompiler-probe.json"
MANIFEST = ROOT / ".local/probes/dbz-recomp-reproduction/generated/program_manifest.json"
README = ROOT / "README.md"

# These are the fixed, reviewed regions listed in docs/progress.md. Keeping the
# inventory here makes the counts auditable without parsing generated C.
NATIVE_SITES = 13437
NATIVE_BYTES = 30275
NATIVE_ENTRIES = 452


def discovered_instruction_variants() -> tuple[int, str]:
    if MANIFEST.exists():
        data = json.loads(MANIFEST.read_text())
        return sum(node.get("instruction_count", 0) for node in data["nodes"].values()), "local manifest"
    data = json.loads(PROBE.read_text())
    # Derived once from the pinned manifest and retained in the checked-in probe
    # record so public clones can reproduce the count without .local/.
    return data["discovered_instruction_variants"], "pinned probe record"


def readme_progress_block(denominator: int) -> str:
    return (
        "<!-- inventory:start -->\n"
        f"Reviewed low-level C inventory: **{NATIVE_SITES:,} instruction sites**.\n"
        f"Static analysis: **{denominator:,} instruction variants**.\n\n"
        "These counts come from different inventories. Their overlap is unknown.\n"
        "Neither measures portable C completion. Run `python3 tools/progress.py`\n"
        "for details or use `--update-readme` to refresh this block.\n"
        "<!-- inventory:end -->"
    )


def sync_readme(denominator: int, *, update: bool) -> bool:
    text = README.read_text()
    block = readme_progress_block(denominator)
    pattern = re.compile(r"<!-- inventory:start -->.*?<!-- inventory:end -->", re.DOTALL)
    match = pattern.search(text)
    if match is None:
        raise ValueError("README progress block not found")
    current = match.group(0)
    if current == block:
        return True
    if update:
        README.write_text(text[:match.start()] + block + text[match.end():])
    return False


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--json", action="store_true", help="emit machine-readable JSON")
    modes = parser.add_mutually_exclusive_group()
    modes.add_argument("--check-readme", action="store_true", help="fail if README progress is stale")
    modes.add_argument("--update-readme", action="store_true", help="update the README progress block")
    args = parser.parse_args()
    denominator, source = discovered_instruction_variants()
    if args.check_readme or args.update_readme:
        try:
            current = sync_readme(denominator, update=args.update_readme)
        except (OSError, ValueError) as exc:
            print(f"README progress check failed: {exc}")
            return 1
        if args.check_readme:
            print("README progress is up to date." if current else "README progress is stale.")
            return 0 if current else 1
        print("README progress updated." if not current else "README progress already up to date.")
        return 0
    result = {
        "portable_completion_percent": None,
        "inventory": {
            "native_rom_bytes": NATIVE_BYTES,
            "native_instruction_sites": NATIVE_SITES,
            "native_entry_regions": NATIVE_ENTRIES,
        },
        "static_worklist": {
            "discovered_function_variants": 388,
            "distinct_entry_addresses": 375,
            "instruction_variants": denominator,
            "source": source,
        },
        "caveat": "The static worklist is incomplete; this is not whole-game completion.",
    }
    if args.json:
        print(json.dumps(result, indent=2, sort_keys=True))
    else:
        print(f"Reviewed low-level C sites: {NATIVE_SITES}")
        print(f"Static instruction variants: {denominator} ({source})")
        print(f"Native regions: {NATIVE_ENTRIES}; original ROM bytes covered: {NATIVE_BYTES}")
        print("The overlap and portable C completion are unknown.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
