# Generator self-check, stdlib only: python3 tests/svd2groov_test.py
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / 'scripts'))
import svd2groov  # noqa: E402

# C derives from B, which derives from A, and each appears before its source.
SVD = '''<device><peripherals>
<peripheral derivedFrom="B"><name>C</name><baseAddress>0x3000</baseAddress></peripheral>
<peripheral derivedFrom="{b_source}"><name>B</name><baseAddress>0x2000</baseAddress></peripheral>
<peripheral><name>A</name><baseAddress>0x1000</baseAddress><registers><register>
<name>CR</name><addressOffset>0</addressOffset><size>32</size><access>read-write</access>
<fields><field><name>EN</name><bitOffset>0</bitOffset><bitWidth>1</bitWidth></field></fields>
</register></registers></peripheral>
</peripherals></device>'''


def parse(b_source: str) -> list:
    with tempfile.NamedTemporaryFile('w', suffix='.svd', delete=False) as f:
        f.write(SVD.format(b_source=b_source))
    try:
        return svd2groov.parse_svd(f.name)
    finally:
        Path(f.name).unlink()


ps = {p.name: p for p in parse('A')}
assert {n: len(p.registers) for n, p in ps.items()} == {'A': 1, 'B': 1, 'C': 1}, ps
assert list(ps) == ['A', 'C', 'B'], list(ps)

for bad in ('C', 'MISSING'):
    try:
        parse(bad)
    except SystemExit:
        pass
    else:
        raise AssertionError(f'derivedFrom="{bad}" was not rejected')

print('svd2groov: ok')
