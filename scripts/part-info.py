#!/usr/bin/env python3
"""STM32 part number -> key=value lines on stdout.

Usage: part-info.py <part> [instance,instance,...]

meson.build reads the lines into the `part` dict; include/stm32/meson.build turns
them, with the clock properties, into <stm32/config.hpp>. Core, FPU and memory
are not looked up here: they come from the cross file.
"""

import argparse
import re
import sys
from pathlib import Path


ROOT = Path(__file__).resolve().parent.parent
HEADER_ROOT = ROOT / "include" / "stm32"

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


# Clock setup needs these even when stm32_peripherals leaves them out.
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
        sys.exit(f"Error: cannot parse STM32 part number {name!r} (stm32_mcu)")
    family = m.group(1).lower()
    info["mcu_family"] = family
    info["mcu_line"] = f"{family}{m.group(2).lower()}"

    # Header for this part: include/stm32/<mcu_family>/<stm32_mcu>.hpp
    stem = find_mcu_header(family, name)
    if stem is None:
        sys.exit(f"Error: no header under include/stm32/{family}/ for {name}")
    info["stm32_mcu"] = stem

    # config::instances in <stm32/config.hpp>; the aggregate instantiates only these
    used, unknown = used_instances(HEADER_ROOT / family / f"{stem}.hpp", wanted)
    if unknown:
        sys.exit(f"Error: {stem}.hpp has no instance {', '.join(unknown)} (stm32_peripherals)")
    info["instances"] = ",".join(used)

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
