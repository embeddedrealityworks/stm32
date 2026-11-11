#!/usr/bin/env python3
"""Report of the 1-bit field types in the generated headers.

Reads include/stm32/registers/*.hpp (final types, access after the overlay) and
writes docs/bittype-report.txt: counts, the suspect entries by rule, then every
typed 1-bit field. Rerun after regenerating the headers:

    python3 scripts/bittype_report.py
"""
import re
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
REGISTERS = ROOT / 'include' / 'stm32' / 'registers'
REPORT = ROOT / 'docs' / 'bittype-report.txt'
CORE = ROOT / 'include' / 'stm32' / 'core'

REG_RE = re.compile(
    r'// (\w+): [^\n]*\ntemplate[^;]*?using \w+_tt =\s*groov::reg<name,[^;]*?'
    r'common::access::(\w+),(.*?)>;', re.S)
FIELD_RE = re.compile(
    r'groov::field<"(\w+)",\s*common::(bit_\w+),\s*\d+,\s*\d+'
    r'(?:,\s*common::access::(\w+))?>')

BOOL_RE = re.compile(r'groov::field<"(\w+)",\s*bool,')
FLAG_ACCESS = {'rc_w0', 'rc_w1', 'rc_r', 'w1c', 'w1s'}
KEYWORD = {'bit_ready': r'rdy(_?\d+|_mst|_slv|w\d+)?', 'bit_nready': r'bsy\d*',
           'bit_locked': r'(lock|lck)s?\d*', 'bit_reset': 'rst'}
# Status registers; CSR is left out, it mixes control and status bits.
STATUS_REG = re.compile(r'(?:\w+_)?(?:i?sr\d*|ir|esr|gintsts|\w*int\d*|\w+fbsr|'
                        r'\w+isr\d*|\w*gpsr)')
# Words ending in an enable suffix (DE, PE, FE, RST) that are not one.
FALSE_SUFFIX = re.compile(r'.*(mode|type|code|side|first|burst)$')


def suspects(t: str, access: str, reg: str, field: str) -> list[str]:
    why = []
    if access in FLAG_ACCESS and t != 'bit_flag':
        why.append('flag access')
    kw = KEYWORD.get(t)
    # lock bits may lead with the keyword too (LOCKSAU, LOCKNSVTOR)
    lead = t == 'bit_locked' and field.startswith('lock')
    if kw and not lead and not re.fullmatch(rf'.*{kw}', field):
        why.append('keyword not at the end (suffix decides: IE enable, F/C flag)')
    if t in ('bit_enable', 'bit_nenable', 'bit_reset') and access == 'ro' \
            and not field.endswith(('en', 'ie', 'dis', 'enable', 'disable')):
        why.append('read-only')
    if t == 'bit_enable' and STATUS_REG.fullmatch(reg) and not field.endswith(
            ('ie', 'en', 'enable')):
        why.append('status register')
    if FALSE_SUFFIX.fullmatch(field) and t in ('bit_enable', 'bit_reset'):
        why.append('word, not a suffix')
    if t == 'bit_locked' and 'unlock' in field:
        why.append('inverted (unlock)')
    return why


def main() -> int:
    rows = set()  # (type, field, kind, register, access)
    for path in sorted(REGISTERS.glob('*.hpp')):
        kind = path.stem
        for m in REG_RE.finditer(path.read_text()):
            reg, reg_access, body = m.groups()
            for f in FIELD_RE.finditer(body):
                rows.add((f.group(2), f.group(1), kind, reg.lower(),
                          f.group(3) or reg_access))
    if not rows:
        sys.exit(f'no typed 1-bit fields found in {REGISTERS}')

    by_rule = defaultdict(set)
    # Only reserved 1-bit fields may be bool, here and in the core headers.
    for path in sorted(REGISTERS.glob('*.hpp')) + sorted(CORE.glob('*/*.hpp')):
        for f in BOOL_RE.finditer(path.read_text()):
            if not f.group(1).startswith('reserved'):
                by_rule['bool, not reserved'].add(
                    ('bool', f.group(1), path.stem, path.parent.name, '-'))
    for t, field, kind, reg, access in rows:
        for why in suspects(t, access, reg, field):
            by_rule[why].add((t, field, kind, reg, access))

    # EN/IE/DIS named fields marked read-only: the type is right, the SVD
    # access is wrong (I3C IER) or the field mirrors a setting (option bytes).
    ro_named = sorted(r for r in rows if r[4] == 'ro' and r[0] in (
        'bit_enable', 'bit_nenable') and r[1].endswith(('en', 'ie', 'dis', 'enable', 'disable')))
    counts = defaultdict(int)
    for r in rows:
        counts[r[0]] += 1
    out = ['1-bit field types in include/stm32/registers (generated; do not edit).',
           'Regenerate with: python3 scripts/bittype_report.py', '',
           'One line per type, field, kind, register and access; MCUs sharing a',
           'register template count once.', '',
           'Suspect rules (a suspect is not always wrong):',
           '  flag access    typed field with flag access (rc_w0/rc_w1/rc_r/w1c/w1s)',
           '  keyword...     RDY/BSY/LOCK/RST in the middle; the suffix decides',
           '                 (PLLRDYIE is an enable, HSERDYF/LSIRDYC are flags)',
           '  read-only      enable or reset type on a read-only field not named',
           '                 ...EN/IE/DIS (those are listed after the suspects)',
           '  status reg...  enable type in a status register (FE, PE, TXFE are flags)',
           '  word, not...   MODE/TYPE/CODE/SIDE/FIRST/BURST end in an enable suffix',
           '  inverted       UNLOCK typed as bit_locked',
           '  bool, not...   only reserved 1-bit fields may be bool (registers and',
           '                 core headers)',
           '', '== Counts']
    out += [f'{t:12} {n}' for t, n in sorted(counts.items())]
    out += [f'{"total":12} {len(rows)}', '',
            f'== Suspects ({len(set().union(set(), *by_rule.values()))} entries)']
    for rule in sorted(by_rule):
        out += ['', f'--- {rule} ({len(by_rule[rule])})']
        out += [f'{t:12} {kind}.{reg}.{field} [{access}]'
                for t, field, kind, reg, access in sorted(by_rule[rule])]
    out += ['', f'== Read-only enables ({len(ro_named)}): type right; the SVD access',
            'is wrong or the field mirrors a setting (option bytes, ETH HWF)']
    out += [f'{t:12} {kind}.{reg}.{field}' for t, field, kind, reg, _ in ro_named]
    out += ['', '== All but bit_flag and bit_value, by type and field name']
    names = defaultdict(set)
    for t, field, kind, reg, access in rows:
        if t in ('bit_flag', 'bit_value'):
            continue
        names[(t, field)].add(f'{kind}.{reg}')
    out += [f'{t:12} {field}: {" ".join(sorted(regs))}'
            for (t, field), regs in sorted(names.items())]
    REPORT.write_text('\n'.join(out) + '\n')
    print(f'{REPORT.relative_to(ROOT)}: {len(rows)} fields, '
          f'{len(set().union(set(), *by_rule.values()))} suspects, '
          f'{len(ro_named)} read-only enables')
    return 0


if __name__ == '__main__':
    sys.exit(main())
