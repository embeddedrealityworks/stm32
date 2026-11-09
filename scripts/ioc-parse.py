#!/usr/bin/env python3
"""Parse STM32CubeMX .ioc file → build configuration.

Usage: ioc-parse.py [--format ini|kv|hpp] <input.ioc> [output]
  ini  Meson [properties] machine file (default)
  kv   key=value lines, read by meson.build into a dict / configuration_data
  hpp  C++ header with inline constexpr values
  output  optional output path; writes to stdout if omitted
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

# IOC RCC key → output property name
# CubeMX quirks: oscillator inputs use _VALUE (all-caps), derived freqs
# use _Value (mixed case), PLL source is PLLSourceVirtual not PLLSource.
CLOCK_KEYS = {
    # Oscillator inputs
    "RCC.HSE_VALUE":          "hse_hz",
    "RCC.HSI_VALUE":          "hsi_hz",
    "RCC.LSE_VALUE":          "lse_hz",
    "RCC.LSI_VALUE":          "lsi_hz",
    "RCC.MSI_VALUE":          "msi_hz",
    # Clock mux selections
    "RCC.PLLSourceVirtual":   "pll_source",
    "RCC.SYSCLKSource":       "sysclk_source",
    "RCC.I2SSource":          "i2s_source",
    "RCC.RTCClockSelection":  "rtc_source",
    "RCC.MCO1Source":         "mco1_source",
    "RCC.MCO2Source":         "mco2_source",
    # F1 PLL
    "RCC.PLLMUL":             "pll_mul",
    "RCC.HSEDivPLL":          "hse_prediv",
    # F2/F4/F7/H7/G4/L4/U5 PLL
    "RCC.PLLM":               "pll_m",
    "RCC.PLLN":               "pll_n",
    "RCC.PLLP":               "pll_p",
    "RCC.PLLQ":               "pll_q",
    "RCC.PLLR":               "pll_r",
    # Bus prescalers
    "RCC.AHBCLKDivider":      "ahb_div",
    "RCC.APB1CLKDivider":     "apb1_div",
    "RCC.APB2CLKDivider":     "apb2_div",
    "RCC.APB3CLKDivider":     "apb3_div",
    # Peripheral prescalers
    "RCC.ADCPresc":           "adc_presc",
    "RCC.USBPrescaler":       "usb_presc",
    "RCC.MCO1Div":            "mco1_div",
    "RCC.MCO2Div":            "mco2_div",
    # Derived frequencies
    "RCC.SYSCLKFreq_VALUE":   "sysclk_hz",
    "RCC.HCLKFreq_Value":     "hclk_hz",
    "RCC.AHBFreq_Value":      "ahb_hz",
    "RCC.APB1Freq_Value":     "pclk1_hz",
    "RCC.APB2Freq_Value":     "pclk2_hz",
    "RCC.APB1TimFreq_Value":  "apb1_timer_hz",
    "RCC.APB2TimFreq_Value":  "apb2_timer_hz",
    "RCC.FCLKCortexFreq_Value":"fclk_hz",
    "RCC.CortexFreq_Value":   "cortex_hz",
    "RCC.PLLCLKFreq_Value":   "pll_hz",
    "RCC.VCOOutputFreq_Value":"vco_hz",
    "RCC.VCOInputFreq_Value": "vco_in_hz",
    "RCC.USBFreq_Value":      "usb_hz",
    "RCC.SDIOFreq_Value":     "sdio_hz",
    "RCC.RTCFreq_Value":      "rtc_hz",
    "RCC.ADCFreqValue":       "adc_hz",
    "RCC.48MHZClocksFreq_Value": "clk48_hz",
    "RCC.MCO2PinFreq_Value":  "mco2_hz",
}

_RCC_SKIP = {"FamilyName", "IPParameters"}
_FREQ_RE  = re.compile(r"(?:Freq_Value|_VALUE|FreqValue|ClocksFreq_Value)$")


def _rcc_fallback_name(param: str) -> str:
    """CamelCase RCC param → snake_case identifier."""
    name = _FREQ_RE.sub("_hz", param)
    name = re.sub(r"([A-Z]+)([A-Z][a-z])", r"\1_\2", name)
    name = re.sub(r"([a-z\d])([A-Z])", r"\1_\2", name)
    name = name.lower()
    name = re.sub(r"[^a-z0-9_]", "_", name)
    name = re.sub(r"_+", "_", name).strip("_")
    return ("rcc_" + name) if name and name[0].isdigit() else name


def parse_ioc(path: Path) -> dict[str, str]:
    data = {}
    for line in path.read_text().splitlines():
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        if "=" in line:
            k, _, v = line.partition("=")
            data[k.strip()] = v.strip()
    return data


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


# Clock and pin setup from the .ioc needs these even when no Mcu.IP<n> names them.
ALWAYS_USED = ("rcc", "flash", "pwr")


def used_types(type_dir: Path, ips: list[str]) -> tuple[list[str], list[str]]:
    """Type headers for the .ioc peripherals, and the names that match none.

    An IP name matches an instance (USART3 -> usart3), an instance with a number
    (CAN -> can1, can2), the instance without its number (ADC1 -> adc on G0), or a
    type (GPIO -> gpio.hpp). GPIO ports always count.
    """
    instances = {name: h.stem for h in type_dir.glob("*.hpp")
                 for name in re.findall(r"^inline constexpr auto (\w+) =", h.read_text(), re.M)}
    types = {t for name, t in instances.items() if re.fullmatch(r"gpio[a-z]", name)}
    unmatched = []
    for ip in [*ALWAYS_USED, *ips]:
        numbered = [t for name, t in instances.items() if re.fullmatch(rf"{ip}\d+", name)]
        unnumbered = ip.rstrip("0123456789")
        if ip in instances:
            types.add(instances[ip])
        elif numbered:
            types.update(numbered)
        elif unnumbered in instances:
            types.add(instances[unnumbered])
        elif (type_dir / f"{ip}.hpp").exists():
            types.add(ip)
        elif ip not in ALWAYS_USED:
            unmatched.append(ip)
    return sorted(types), unmatched


def extract_mcu_info(raw: dict[str, str]) -> dict[str, str]:
    name = raw.get("Mcu.UserName", raw.get("Mcu.Name", ""))
    info: dict[str, str] = {"mcu_name": name}

    # e.g. STM32F103C8Tx, STM32G0B1RETx, STM32WLE5JCIx, STM32WBA55CGUx
    m = re.match(r"STM32(WBA|WB|WL|GB|[A-Z]\d)([0-9A-Z]{2})([A-Z])([A-Z0-9])([A-Z])", name)
    if not m:
        sys.exit(f"Error: cannot parse STM32 part number {name!r} (Mcu.UserName)")
    family = m.group(1).lower()
    info["mcu_family"] = family
    info["mcu_line"] = f"{family}{m.group(2).lower()}"

    if "Mcu.Package" in raw:
        info["mcu_package"] = raw["Mcu.Package"]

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
    # Per-type headers, forwarded as <stm32/mcu/<type>.hpp> by include/stm32/mcu/meson.build
    info["mcu_types"] = ",".join(sorted(
        h.stem for h in (HEADER_ROOT / family / stem).glob("*.hpp") if h.stem != "addresses"))
    info["mcu_core_header"] = m.group(1) if m else ""
    # <stm32/mcu.hpp> includes only these; see include/stm32/meson.build
    used, unmatched = used_types(HEADER_ROOT / family / stem, extract_peripherals(raw))
    info["mcu_used_types"] = ",".join(used)
    info["mcu_unmatched_ips"] = ",".join(unmatched)
    if header_core != part["core"]:
        sys.exit(f"Error: {name} is a {part['core']}, but {stem}.hpp is for {header_core}")

    info["mcu_core"] = part["core"]
    info["mcu_fpu"] = fpu_for(part["core"], info["mcu_line"], stem)
    for k in ("flash_origin", "flash_kb", "ram_origin", "ram_kb"):
        info[k] = part[k]
    return info


def extract_memory(info: dict[str, str], raw: dict[str, str]) -> dict[str, str]:
    mem = {k: info[k] for k in ("flash_origin", "flash_kb", "ram_origin", "ram_kb") if k in info}
    return {
        **mem,
        "heap_size":    raw.get("ProjectManager.HeapSize",  "0x200"),
        "stack_size":   raw.get("ProjectManager.StackSize", "0x400"),
    }


def extract_clocks(raw: dict[str, str]) -> dict[str, str]:
    clocks: dict[str, str] = {}

    for ioc_key, out_key in CLOCK_KEYS.items():
        if ioc_key in raw:
            clocks[out_key] = raw[ioc_key]

    already = {k[4:] for k in CLOCK_KEYS if k.startswith("RCC.")}
    for param in raw.get("RCC.IPParameters", "").split(","):
        param = param.strip()
        if not param or param in _RCC_SKIP or param in already:
            continue
        rcc_key = f"RCC.{param}"
        if rcc_key in raw:
            name = _rcc_fallback_name(param)
            if name and name not in clocks:
                clocks[name] = raw[rcc_key]

    return clocks


def extract_peripherals(raw: dict[str, str]) -> list[str]:
    result = []
    for i in range(int(raw.get("Mcu.IPNb", 0))):
        ip = raw.get(f"Mcu.IP{i}", "")
        if ip and ip not in ("NVIC", "SYS", "RCC"):
            result.append(ip.lower())
    return sorted(set(result))


def _prop(key: str, value: str) -> str:
    """Format one [properties] line; integers unquoted, strings quoted."""
    try:
        int(value)
        return f"{key} = {value}"
    except ValueError:
        return f"{key} = '{value}'"


def extract_all(raw: dict[str, str]) -> dict[str, str]:
    mcu_info = extract_mcu_info(raw)
    return {**mcu_info, **extract_memory(mcu_info, raw),
            **dict(sorted(extract_clocks(raw).items())),
            "peripherals": ",".join(extract_peripherals(raw))}


def format_kv(raw: dict[str, str]) -> str:
    return "".join(f"{k}={v}\n" for k, v in extract_all(raw).items())


def _cpp_value(value: str) -> str:
    try:
        int(value, 0)
        return f"{value}u"  # keep hex as written
    except ValueError:
        return f'std::string_view{{"{value}"}}'


def format_hpp(raw: dict[str, str]) -> str:
    lines = ["// File autogenerated from .ioc by ioc-parse.py - do not edit",
             "#pragma once", "#include <string_view>", "",
             "namespace erworks::stm32::config {"]
    lines += [f"inline constexpr auto {k} = {_cpp_value(v)};"
              for k, v in extract_all(raw).items()]
    lines += ["} // namespace erworks::stm32::config", ""]
    return "\n".join(lines)


def format_machine(raw: dict[str, str]) -> str:
    mcu_info    = extract_mcu_info(raw)
    memory      = extract_memory(mcu_info, raw)
    clocks      = extract_clocks(raw)
    peripherals = extract_peripherals(raw)

    lines = ["[properties]"]

    lines.append("")
    lines.append("# MCU identity")
    for k in ["mcu_name", "mcu_family", "mcu_line", "stm32_mcu",
              "mcu_core", "mcu_fpu", "mcu_package"]:
        if k in mcu_info:
            lines.append(_prop(k, mcu_info[k]))

    lines.append("")
    lines.append("# Memory layout")
    for k in ["flash_origin", "flash_kb", "ram_origin", "ram_kb",
              "heap_size", "stack_size"]:
        if k in memory:
            lines.append(_prop(k, memory[k]))

    if clocks:
        lines.append("")
        lines.append("# Clock tree")
        for k, v in sorted(clocks.items()):
            lines.append(_prop(k, v))

    if peripherals:
        lines.append("")
        lines.append("# Enabled peripherals")
        lines.append(f"peripherals = '{','.join(peripherals)}'")

    lines.append("")
    return "\n".join(lines)


FORMATS = {"ini": format_machine, "kv": format_kv, "hpp": format_hpp}


def main() -> None:
    ap = argparse.ArgumentParser(description="STM32CubeMX .ioc parser")
    ap.add_argument("--format", choices=FORMATS, default="ini")
    ap.add_argument("ioc", type=Path)
    ap.add_argument("output", type=Path, nargs="?")
    args = ap.parse_args()

    if not args.ioc.exists():
        print(f"Error: {args.ioc} not found", file=sys.stderr)
        sys.exit(1)

    output = FORMATS[args.format](parse_ioc(args.ioc))

    if args.output:
        args.output.write_text(output)
    else:
        print(output, end="")


if __name__ == "__main__":
    main()
