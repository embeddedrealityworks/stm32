#!/usr/bin/env python3
"""STM32 part number -> key=value lines on stdout.

Usage: part-info.py <part> [instance,instance,...]

meson.build reads the lines into the `part` dict; include/stm32/meson.build turns
them, with the clock options, into <stm32/config.hpp>.
"""

import argparse
import csv
import re
import sys
from pathlib import Path


ROOT = Path(__file__).resolve().parent.parent
HEADER_ROOT = ROOT / "include" / "stm32"
SVD_ROOT = ROOT / "svd"
# Per-part core, flash and RAM; regenerate with scripts/stm32-parts.py
PARTS_CSV = ROOT / "scripts" / "stm32-parts.csv"

# Core header used by the generated MCU header -> -mcpu
HEADER_CORES = {"cm0": "cortex-m0", "cm0p": "cortex-m0plus", "cm3": "cortex-m3",
                "cm4": "cortex-m4", "cm7": "cortex-m7", "cm33": "cortex-m33",
                "cm55": "cortex-m55"}


def find_mcu_header(family: str, part: str) -> str | None:
    """Header stem for a part: stm32f030f4px → stm32f0x0, stm32h745zitx → stm32h745_cm7.

    SVD names cover a whole line, so 'x' in a stem is a wildcard and a stem may
    be shorter than the part. The most specific match wins.
    shortcut: dual-core parts pick the main core, add an option if a build needs
    the secondary one (use <stm32/<family>/<stem>_cm4.hpp> directly until then).
    """
    part = part.lower()
    best: tuple[int, int, str] | None = None
    for path in (HEADER_ROOT / family).glob("stm32*.hpp"):
        stem, _, core = path.stem.partition("_cm")
        if all(s == "x" or s == p for s, p in zip(stem, part)) and len(stem) <= len(part):
            specific = sum(c != "x" for c in stem)
            rank = {"7": 3, "4": 2, "0p": 1}.get(core, 0)
            best = max(best or (0, 0, ""), (specific, rank, path.stem))
    return best[2] if best else None


def find_part(name: str) -> dict[str, str] | None:
    """Row of stm32-parts.csv whose part number is the longest prefix of `name`."""
    name = name.upper()
    with PARTS_CSV.open() as f:
        rows = [r for r in csv.DictReader(f) if name.startswith(r["part"])]
    return max(rows, key=lambda r: len(r["part"]), default=None)


def fpu_for(core: str, line: str, stem: str) -> str:
    """-mfpu for the part, 'none', or 'auto' where -mcpu implies it (cortex-m55)."""
    if core in ("cortex-m0", "cortex-m0plus", "cortex-m3"):
        return "none"
    svd = next(p for p in SVD_ROOT.glob("*.svd") if p.stem.lower() == stem)
    m = re.search(r"<fpuPresent>\s*(\w+)", svd.read_text())
    if m and m.group(1).lower() in ("false", "0"):
        return "none"  # WL5x, WLE5
    if core == "cortex-m7":  # the SVDs have no fpuDP
        return "fpv5-d16" if line.startswith(("h7", "f76", "f77")) else "fpv5-sp-d16"
    return {"cortex-m4": "fpv4-sp-d16", "cortex-m33": "fpv5-sp-d16"}.get(core, "auto")


# Clock setup needs these even when the peripherals option leaves them out.
ALWAYS_USED = ("rcc", "flash", "pwr", "flash_ctrl", "pwrc")  # WB0x, WL3x: the last two


def used_instances(aggregate: Path, wanted: list[str]) -> tuple[list[str], list[str]]:
    """Instances to instantiate, and the wanted names the part does not have.

    GPIO ports and ALWAYS_USED always count, and a used instance brings its
    secure alias (_s).
    """
    names = set(re.findall(r"^inline constexpr auto (\w+) =", aggregate.read_text(), re.M))
    used = {n for n in names if re.fullmatch(r"gpio[a-z]", n)}
    used |= set(ALWAYS_USED) & names
    used |= set(wanted) & names
    used |= {f"{n}_s" for n in used} & names
    return sorted(used), sorted(set(wanted) - names)


def part_info(name: str, wanted: list[str]) -> dict[str, str]:
    name = name.upper()
    info: dict[str, str] = {"mcu_name": name}

    # e.g. STM32F103C8Tx, STM32G0B1RETx, STM32WLE5JCIx, STM32WBA55CGUx
    m = re.match(r"STM32(WBA|WB|WL|GB|[A-Z]\d)([0-9A-Z]{2})([A-Z])([A-Z0-9])([A-Z])", name)
    if not m:
        sys.exit(f"Error: cannot parse STM32 part number {name!r} (option mcu)")
    family = m.group(1).lower()
    info["mcu_family"] = family
    info["mcu_line"] = f"{family}{m.group(2).lower()}"

    # Header for this part: include/stm32/<mcu_family>/<stm32_mcu>.hpp
    stem = find_mcu_header(family, name)
    if stem is None:
        sys.exit(f"Error: no header under include/stm32/{family}/ for {name}")
    info["stm32_mcu"] = stem

    part = find_part(name)
    if part is None:
        sys.exit(f"Error: {name} is not in {PARTS_CSV.name}")
    if part["flash_kb"] == "0" or part["ram_kb"] == "0":
        sys.exit(f"Error: {name} has no internal flash or RAM to link into")

    header = (HEADER_ROOT / family / f"{stem}.hpp").read_text()
    m = re.search(r"core/(cm\w+)\.hpp", header)
    header_core = HEADER_CORES[m.group(1)] if m else part["core"]
    if header_core != part["core"]:
        sys.exit(f"Error: {name} is a {part['core']}, but {stem}.hpp is for {header_core}")

    # config::instances in <stm32/config.hpp>; the aggregate instantiates only these
    used, unknown = used_instances(HEADER_ROOT / family / f"{stem}.hpp", wanted)
    if unknown:
        sys.exit(f"Error: {stem}.hpp has no instance {', '.join(unknown)} (option peripherals)")
    info["instances"] = ",".join(used)

    info["mcu_core"] = part["core"]
    info["mcu_fpu"] = fpu_for(part["core"], info["mcu_line"], stem)
    for k in ("flash_origin", "flash_kb", "ram_origin", "ram_kb"):
        info[k] = part[k]
    return info


def main() -> None:
    ap = argparse.ArgumentParser(description="STM32 part lookup")
    ap.add_argument("part")
    ap.add_argument("instances", nargs="?", default="")
    args = ap.parse_args()
    wanted = [n.strip().lower() for n in args.instances.split(",") if n.strip()]
    print("".join(f"{k}={v}\n" for k, v in part_info(args.part, wanted).items()), end="")


if __name__ == "__main__":
    main()
