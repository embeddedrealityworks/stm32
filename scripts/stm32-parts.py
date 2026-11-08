#!/usr/bin/env python3
"""Build scripts/stm32-parts.csv from embassy-rs/stm32-data-generated.

Usage: stm32-parts.py <stm32-data-generated>/data/chips > scripts/stm32-parts.csv

Data: https://github.com/embassy-rs/stm32-data-generated (MIT OR Apache-2.0).
Per part: main core, and the contiguous internal flash and RAM that the linker
script uses. RAM starts at AXI SRAM (0x2400_0000) when the part has it, as on
H7, otherwise at the first region from 0x2000_0000.
"""

import json
import sys
from pathlib import Path

CORES = {'cm0': 'cortex-m0', 'cm0p': 'cortex-m0plus', 'cm3': 'cortex-m3',
         'cm4': 'cortex-m4', 'cm7': 'cortex-m7', 'cm33': 'cortex-m33',
         'cm55': 'cortex-m55'}


def contiguous(regions: list[dict], start: int) -> int:
    """Bytes of back-to-back regions starting exactly at `start`."""
    end = start
    for r in sorted(regions, key=lambda r: r['address']):
        if r['address'] == end:
            end += r['size']
    return end - start


def row(chip: dict) -> str:
    mem = chip['memory'][0]  # first layout: single-bank where flash banking is optional
    flash = [m for m in mem if m['kind'] == 'flash' and m['name'].startswith('BANK')]
    ram = [m for m in mem if m['kind'] == 'ram']
    flash_origin = min((m['address'] for m in flash), default=0)
    axi = [m['address'] for m in ram if m['address'] == 0x2400_0000]
    low = sorted(m['address'] for m in ram if 0x2000_0000 <= m['address'] < 0x2400_0000)
    ram_origin = (axi or low or [0])[0]
    return ','.join([chip['name'], CORES[chip['cores'][0]['name']],
                     f'0x{flash_origin:08x}', str(contiguous(flash, flash_origin) // 1024),
                     f'0x{ram_origin:08x}', str(contiguous(ram, ram_origin) // 1024)])


def main() -> None:
    print('part,core,flash_origin,flash_kb,ram_origin,ram_kb')
    for f in sorted(Path(sys.argv[1]).glob('*.json')):
        print(row(json.loads(f.read_text())))


if __name__ == '__main__':
    main()
