#!/usr/bin/env python3
"""Check every generated MCU header against its SVD at compile time.

Usage: conformance.py <meson build dir> [--mcu stm32f103 ...] [-j N] [--budget-gb G]
                      [--batch ENTRIES] [--keep DIR]

For each SVD, reads every peripheral's registers and fields straight from the
XML (its own small reader, not svd2groov's parser) and writes a TU that
static_asserts that the compiled instances of the generated header hold exactly
those (address, register, field, msb, lsb) entries (tests/conformance.hpp).
Peripherals the core header defines (scb, nvic, ...) and the SVD aliases
svd2groov skips are left out; generated reserved fields are ignored. Flags come
from the build like scripts/check-headers.py, with STM32_ALL_PERIPHERALS.
"""

import argparse
import importlib.util
import re
import sys
import xml.etree.ElementTree as ET
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / 'scripts'))
import svd2groov  # noqa: E402  (naming and core-skip rules only, not the parser)

_spec = importlib.util.spec_from_file_location('check_headers', ROOT / 'scripts' / 'check-headers.py')
check_headers = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(check_headers)

HEADERS = ROOT / 'include' / 'stm32'


def svd_int(text: str) -> int:
    text = text.strip().lower()
    if text.startswith('0x'):
        return int(text, 16)
    if text.startswith('#'):
        return int(text[1:], 2)
    return int(text, 10)


def bits(f: ET.Element) -> tuple[int, int] | None:
    """(msb, lsb) from any of the three SVD forms."""
    if f.find('bitOffset') is not None:
        lsb = svd_int(f.findtext('bitOffset'))
        return lsb + svd_int(f.findtext('bitWidth')) - 1, lsb
    if (m := re.fullmatch(r'\[(\d+):(\d+)\]', (f.findtext('bitRange') or '').strip())):
        return int(m[1]), int(m[2])
    if f.find('lsb') is not None:
        return svd_int(f.findtext('msb')), svd_int(f.findtext('lsb'))
    return None


def svd_entries(svd: Path, skip: set[str]) -> dict[str, list[tuple]]:
    """Per peripheral: (address, register, field, msb, lsb); field '' is the register."""
    root = ET.parse(svd).getroot()
    elems = {p.findtext('name'): p for p in root.iter('peripheral')}

    def registers(p: ET.Element) -> list[ET.Element]:
        if p.get('derivedFrom'):  # no SVD adds registers to a derived one
            return registers(elems[p.get('derivedFrom')])
        return p.findall('registers/register')

    out = {}
    for name, p in elems.items():
        if name.lower() in skip:
            continue
        rows = out.setdefault(name.lower(), [])
        base = svd_int(p.findtext('baseAddress'))
        for r in registers(p):
            addr, reg = base + svd_int(r.findtext('addressOffset')), r.findtext('name').lower()
            rows.append((addr, reg, '', 0, 0))
            fields = [(f.findtext('name').lower(), bits(f)) for f in r.findall('fields/field')]
            if not fields:  # svd2groov's convention: one field over <size> bits
                fields = [('value', (svd_int(r.findtext('size') or '32') - 1, 0))]
            rows += [(addr, reg, n, *b) for n, b in fields
                     if b is not None and not n.startswith('reserved')]
    return out


def svd_key(instance: str) -> str:
    """The SVD peripheral an instance comes from: svd2groov splits a LUT off
    into <name>_lut at the same base, and appends _ to C++ keywords."""
    return instance.removesuffix('_lut').rstrip('_')


def batches(instances: list[str], per_periph: dict[str, list[tuple]],
            size: int) -> list[tuple[list[str], list[tuple]]]:
    """Instances in groups of about size SVD entries, each with its entries:
    one TU per MCU needs over 8 GB on the large parts."""
    groups: dict[str, list[str]] = {}
    for i in instances:
        groups.setdefault(svd_key(i), []).append(i)
    if (lost := sorted(per_periph.keys() - groups.keys())):
        raise SystemExit(f'SVD peripherals with no instance in the header: {lost}')
    out, cur, rows = [], [], []
    for key, insts in groups.items():
        cur += insts
        rows += per_periph.get(key, [])
        if len(rows) >= size:
            out.append((cur, sorted(rows)))
            cur, rows = [], []
    if cur and out and len(rows) < size // 2:  # a small rest joins the last TU
        out[-1] = (out[-1][0] + cur, sorted(out[-1][1] + rows))
    elif cur:
        out.append((cur, sorted(rows)))
    return out


def translation_unit(family: str, stem: str, instances: list[str],
                     entries: list[tuple]) -> str:
    rows = ',\n'.join(f'  {{{a:#x}u, "{r}", "{f}", {m}, {l}}}' for a, r, f, m, l in entries)
    args = ',\n  '.join(f'mcu::{i}' for i in instances)
    # Only this batch's instances become groups; the rest cost nothing.
    return (f'#define STM32_ENABLED_INSTANCES "{",".join(instances)}"\n'
            f'#include <stm32/common/concurrency.hpp>\n'
            f'#include <stm32/{family}/{stem}.hpp>\n'
            f'#include "conformance.hpp"\n'
            f'namespace mcu = erworks::stm32;\n'
            f'constexpr conformance::entry expected[] = {{\n{rows}}};\n'
            f'static_assert(conformance::check(expected,\n  {args}) == 0);\n')


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument('build', type=Path, help='configured meson build directory')
    ap.add_argument('--mcu', nargs='*', help='only these MCUs (default: every SVD)')
    ap.add_argument('-j', type=int, default=1, help='parallel compiles (mind the memory)')
    ap.add_argument('--budget-gb', type=float, default=8.0,
                    help='fail a TU whose peak memory exceeds this')
    ap.add_argument('--keep', type=Path, help='also write the TUs to this directory')
    ap.add_argument('--batch', type=int, default=3000,
                    help='SVD entries per TU (memory grows with it)')
    args = ap.parse_args()

    base, cwd = check_headers.base_command(args.build)
    # Sorting tens of thousands of entries at compile time needs more than the
    # default constexpr budget.
    base = [a for a in base if not a.startswith('-fdiagnostics-color')] + (
        ['-fconstexpr-ops-limit=4294967296'] if 'g++' in base[0]
        else ['-fconstexpr-steps=2147483647'])
    jobs = []
    for svd in sorted((ROOT / 'svd').glob('*.svd')):
        stem = svd2groov.mcu_name_from_svd(str(svd))
        if args.mcu and stem not in args.mcu:
            continue
        family = svd2groov.family_from_mcu(stem)
        cpu = re.search(r'core/(cm\w+)\.hpp', (HEADERS / family / f'{stem}.hpp').read_text())
        names, _ = svd2groov.core_info(HEADERS / 'core', cpu[1] if cpu else '')
        per_periph = svd_entries(svd, names | svd2groov.CORE_ALIASES)
        instances = re.findall(r'inline constexpr auto (\w+) = instance_t<',
                               (HEADERS / family / f'{stem}.hpp').read_text())
        cmd = base + check_headers.core_flags(family, stem) + [
            '-DSTM32_ALL_PERIPHERALS', f'-I{ROOT / "tests"}', '-fsyntax-only', '-x', 'c++', '-']
        parts = batches(instances, per_periph, args.batch)
        for n, (insts, entries) in enumerate(parts):
            name = stem if len(parts) == 1 else f'{stem}/{n + 1}of{len(parts)}'
            tu = translation_unit(family, stem, insts, entries)
            if args.keep:
                args.keep.mkdir(parents=True, exist_ok=True)
                (args.keep / f'{name.replace("/", "_")}.cpp').write_text(tu)
            jobs.append((name, cmd, tu, entries))

    failed = 0
    with ThreadPoolExecutor(args.j) as pool:
        for (stem, _, _, entries), (rc, secs, rss, out) in zip(
                jobs, pool.map(lambda j: check_headers.run(j[1], cwd, j[2]), jobs)):
            over = rss > args.budget_gb
            print(f'{"FAIL" if rc else "OVER" if over else "ok":4} {stem:30} {len(entries):7} '
                  f'entries {secs:7.1f} s {rss:5.2f} GB', flush=True)
            if rc or over:
                failed += 1
                # GCC: "(N == 0)", clang: "'N == 0'"; N - 1 indexes the sorted entries.
                if (m := re.search(r"\(?(\d+) == 0\)?", out)) and 0 < int(m[1]) <= len(entries):
                    a, r, f, ms, ls = entries[int(m[1]) - 1]
                    print(f'     first difference at SVD entry {a:#010x} {r}.{f or "(register)"} '
                          f'[{ms}:{ls}]', flush=True)
                elif m:
                    print('     the header has entries past the end of the SVD list', flush=True)
                else:
                    print(out[-3000:], end='', flush=True)
    print(f'{len(jobs) - failed} of {len(jobs)} TUs conform (budget {args.budget_gb} GB per TU)')
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main())
