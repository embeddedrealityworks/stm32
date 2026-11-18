#!/usr/bin/env python3
"""STM32CubeMX .ioc -> meson machine file with the stm32_* properties.

Usage: ioc2cross.py <input.ioc> [output.ini]   (stdout without output)
       meson setup build --cross-file toolchain.txt --cross-file board.ini

meson.build reads every setting with meson.get_external_property('stm32_<name>').
Settings the .ioc leaves out (CubeMX omits reset values) are left out too, so
meson.build takes the family default.
shortcut: fractional PLL settings (PLLFRACN, F105 MUL6_5) and the PLL2/PLL3/SAI
PLLs are not carried over; add keys to CLOCK_KEYS when a build needs them.
"""

import argparse
import importlib.util
import re
import sys
from pathlib import Path

_spec = importlib.util.spec_from_file_location("part_info", Path(__file__).with_name("part-info.py"))
part_info = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(part_info)

# property -> RCC keys, first present wins (names differ between families)
CLOCK_KEYS = {
    "pll_m": ("PLLM", "DIVM1", "PLLM1", "HSEDivPLL", "PREDIV"),
    "pll_n": ("PLLN", "DIVN1", "PLL1N", "PLLMUL"),
    "pll_p": ("PLLP", "DIVP1", "PLL1P"),
    "pll_q": ("PLLQ", "DIVQ1", "PLL1Q"),
    "pll_r": ("PLLR", "DIVR1", "PLL1R", "PLLDIV"),
    "ahb_div": ("AHBCLKDivider", "HPRE"),
    "apb1_div": ("APB1CLKDivider", "D2PPRE1", "PPRE1"),
    "apb2_div": ("APB2CLKDivider", "D2PPRE2", "PPRE2"),
    "apb3_div": ("APB3CLKDivider", "D1PPRE", "PPRE3"),
    "hsi_div": ("HSIDiv",),
    "hse_hz": ("HSE_VALUE",),
    "msi_hz": ("MSI_VALUE",),
}
SOURCES = ("hsi48", "hsi", "hse", "msi")  # hsi48 before hsi: RCC_SYSCLKSOURCE_HSI48
SUPPLY = {"PWR_LDO_SUPPLY": "ldo", "PWR_DIRECT_SMPS_SUPPLY": "direct-smps"}

# Tried when the .ioc name itself matches nothing: older SVDs say ethernet_*, H7
# calls its HS controller otg1_hs and its FS one otg2_hs, L496 OTG host is usb_host.
IP_ALIASES = {"eth": "ethernet", "usb_otg_hs": "otg1_hs", "usb_otg_fs": "otg2_hs",
              "usb_host": "otg_fs"}


def parse_ioc(path: Path) -> dict[str, str]:
    lines = (l.strip() for l in path.read_text().splitlines())
    return dict(l.split("=", 1) for l in lines if "=" in l and not l.startswith("#"))


def instances(aggregate: Path, ips: list[str]) -> tuple[list[str], list[str]]:
    """Instance names for the .ioc IPs, and the IPs that match none.

    An IP matches an instance (USART3 -> usart3), instances with a number
    (CAN -> can1, can2), sub-blocks (ADC1 -> adc1_2, USB_OTG_FS -> otg_fs_*) or
    the instance without its number (ADC1 -> adc on G0).
    """
    names = set(re.findall(r"^inline constexpr auto (\w+) =", aggregate.read_text(), re.M))
    used, unmatched = set(), []
    for ip in ips:
        found: set[str] = set()
        for base in (re.sub(r"^usb_(?=otg)|_n?s$", "", ip), IP_ALIASES.get(ip)):
            if found or not base:
                break
            number = "" if base[-1].isdigit() else r"\d*"  # tim1 must not take tim15
            found = {n for n in names if re.fullmatch(rf"{base}{number}(_\w+)?", n)}
            if base not in names and (unnumbered := base.rstrip("0123456789")) in names:
                found.add(unnumbered)
        used |= found
        if not found:
            unmatched.append(ip)
    return sorted(used - {f"{n}_s" for n in names}), unmatched  # part-info adds _s


def number(value: str) -> int:
    """Trailing integer of a CubeMX value: RCC_PLLP_DIV4 -> 4, RCC_PLL_MUL9 -> 9, 336."""
    m = re.search(r"(\d+)$", value)
    if not m:
        sys.exit(f"Error: no number in {value!r}")
    return int(m.group(1))


def source(value: str) -> str:
    """RCC_SYSCLKSOURCE_PLLCLK -> pll, RCC_PLL1_SOURCE_HSE -> hse, ..._HSI_DIV2 -> hsi."""
    tail = value.rsplit("SOURCE_", 1)[-1].lower()
    return "pll" if tail.startswith("pll") else next((s for s in SOURCES if tail.startswith(s)), "")


def secure_value(value: str) -> str:
    """TrustZone .ioc files give one value per context (M33S-0x400,M33NS-0x400);
    a single-image build runs secure."""
    return dict(p.split("-", 1) for p in value.split(",") if "-" in p).get("M33S", value)


def properties(raw: dict[str, str]) -> dict[str, object]:
    mcu = raw.get("Mcu.UserName") or raw.get("Mcu.Name", "")
    info = part_info.part_info(mcu, [])  # exits on a part without a header
    ips = sorted({raw[f"Mcu.IP{i}"].lower() for i in range(int(raw.get("Mcu.IPNb", 0)))}
                 - {"nvic", "sys", "rcc", "gpio"})
    aggregate = part_info.HEADER_ROOT / info["mcu_family"] / f"{info['stm32_mcu']}.hpp"
    used, unmatched = instances(aggregate, ips)
    if unmatched:
        print(f"ioc2cross: no instance for {', '.join(unmatched)}, left out", file=sys.stderr)

    props: dict[str, object] = {"mcu": mcu, "peripherals": used}
    sysclk = raw.get("RCC.SYSCLKSource") or raw.get("RCC.SYSCLKSourceVirtual")
    props["sysclk_source"] = source(sysclk) if sysclk else "reset"
    if not props["sysclk_source"]:
        sys.exit(f"Error: unknown SYSCLK source {sysclk!r}")
    if pll := raw.get("RCC.PLLSourceVirtual") or raw.get("RCC.PLLSource"):
        props["pll_source"] = source(pll) or sys.exit(f"Error: unknown PLL source {pll!r}")
    for prop, keys in CLOCK_KEYS.items():
        if value := next((raw[f"RCC.{k}"] for k in keys if f"RCC.{k}" in raw), None):
            props[prop] = number(value)
    hse = {v for k, v in raw.items() if k.endswith(".Mode") and v.startswith("HSE-")}
    if hse:
        props["hse_mode"] = "bypass" if any("Clock-Source" in v for v in hse) else "crystal"
    if supply := raw.get("RCC.SupplySource"):
        props["supply"] = SUPPLY.get(supply) or sys.exit(f"Error: unknown supply {supply!r}")
    if stack := raw.get("ProjectManager.StackSize"):
        props["stack_size"] = int(secure_value(stack), 0)
    return props


def to_meson(value: object) -> str:
    if isinstance(value, list):
        return "[" + ", ".join(map(to_meson, value)) + "]"
    return repr(value) if isinstance(value, str) else str(value)


def main() -> None:
    ap = argparse.ArgumentParser(description="STM32CubeMX .ioc to meson cross file")
    ap.add_argument("ioc", type=Path)
    ap.add_argument("output", type=Path, nargs="?")
    args = ap.parse_args()
    if not args.ioc.exists():
        sys.exit(f"Error: {args.ioc} not found")
    text = f"# Generated by ioc2cross.py from {args.ioc.name}\n[properties]\n" + "".join(
        f"stm32_{k} = {to_meson(v)}\n" for k, v in properties(parse_ioc(args.ioc)).items())
    if args.output:
        args.output.write_text(text)
    else:
        print(text, end="")


if __name__ == "__main__":
    main()
