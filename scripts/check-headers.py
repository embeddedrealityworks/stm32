#!/usr/bin/env python3
"""Compile every generated MCU header and its irq_vector.cpp with -fsyntax-only.

Usage: check-headers.py <meson build dir> [--family f1 ...] [-j N] [--budget-gb G]

Flags come from the build's compile command for tests/smoke.cpp, so they match
the project; only the core flags are replaced per MCU, and STM32_ALL_PERIPHERALS
enables every instance. Each TU mirrors
<stm32/mcu.hpp>. Fails if any TU fails or peaks above the memory budget.
"""

import argparse
import importlib.util
import json
import os
import re
import shlex
import subprocess
import sys
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
_spec = importlib.util.spec_from_file_location('part_info', ROOT / 'scripts' / 'part-info.py')
part_info = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(part_info)


def base_command(build: Path) -> tuple[list[str], str]:
    entry = next(e for e in json.loads((build / 'compile_commands.json').read_text())
                 if e['file'].endswith('tests/smoke.cpp'))
    args, out, skip = shlex.split(entry['command']), [], False
    for a in args:
        if skip:
            skip = False
        elif a in ('-o', '-c', '-MQ', '-MF'):
            skip = True
        elif a == '-MD' or a.startswith(('-mcpu=', '-mfpu=', '-mfloat-abi=')):
            pass
        else:
            out.append(a)
    return out, entry['directory']


def core_flags(family: str, stem: str) -> list[str]:
    header = (part_info.HEADER_ROOT / family / f'{stem}.hpp').read_text()
    core = part_info.HEADER_CORES[re.search(r'core/(cm\w+)\.hpp', header).group(1)]
    fpu = part_info.fpu_for(core, stem.removeprefix('stm32'), stem)
    if fpu == 'none':
        return [f'-mcpu={core}', '-mfloat-abi=soft']
    if fpu == 'auto':
        return [f'-mcpu={core}', '-mfloat-abi=hard']
    return [f'-mcpu={core}', f'-mfpu={fpu}', '-mfloat-abi=hard']


def run(cmd: list[str], cwd: str, stdin: str | None) -> tuple[int, float, float, str]:
    """Return code, seconds, peak RSS in GB, output."""
    start = time.monotonic()
    p = subprocess.Popen(cmd, cwd=cwd, stdin=subprocess.PIPE if stdin else subprocess.DEVNULL,
                         stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    if stdin:
        p.stdin.write(stdin)
        p.stdin.close()
    out = p.stdout.read()
    # Reap it ourselves: wait4 gives this child's own peak RSS (KB on Linux).
    _, status, usage = os.wait4(p.pid, 0)
    p.returncode = os.waitstatus_to_exitcode(status)
    return p.returncode, time.monotonic() - start, usage.ru_maxrss / 2**20, out


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument('build', type=Path, help='configured meson build directory')
    ap.add_argument('--family', nargs='*', help='only these families (default: all)')
    ap.add_argument('-j', type=int, default=1, help='parallel compiles (mind the memory)')
    ap.add_argument('--budget-gb', type=float, default=8.0,
                    help='fail a TU whose peak memory exceeds this')
    args = ap.parse_args()

    base, cwd = base_command(args.build)
    families = args.family or sorted(p.name for p in part_info.HEADER_ROOT.iterdir()
                                     if p.is_dir() and p.name not in ('common', 'core'))
    jobs = []
    for family in families:
        for header in sorted((part_info.HEADER_ROOT / family).glob('stm32*.hpp')):
            stem, flags = header.stem, core_flags(family, header.stem)
            tu = (f'#include <stm32/common/concurrency.hpp>\n'
                  f'#include <stm32/{family}/{stem}.hpp>\n')
            # Every instance, not only those the build's peripherals option enables.
            jobs.append((f'{family}/{stem}.hpp',
                         base + flags + ['-DSTM32_ALL_PERIPHERALS', '-fsyntax-only', '-x', 'c++', '-'], tu))
            irq = ROOT / 'src' / family / stem / 'irq_vector.cpp'
            jobs.append((f'{family}/{stem}/irq_vector.cpp', base + flags + ['-fsyntax-only', str(irq)], None))

    failed = 0
    with ThreadPoolExecutor(args.j) as pool:
        for (name, _, _), (rc, secs, rss, out) in zip(
                jobs, pool.map(lambda j: run(j[1], cwd, j[2]), jobs)):
            over = rss > args.budget_gb
            status = 'FAIL' if rc else 'OVER' if over else 'ok'
            print(f'{status:4} {name:45} {secs:7.1f} s {rss:5.2f} GB', flush=True)
            if rc or over:
                failed += 1
                print(out, end='', flush=True)
                if rc < 0:
                    print(f'killed by signal {-rc} (out of memory?)', flush=True)
    print(f'{len(jobs) - failed} of {len(jobs)} passed (budget {args.budget_gb} GB per TU)')
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main())
