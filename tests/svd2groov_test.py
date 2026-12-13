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

# Variant names: hex, widened only once a name has more than 16 variants.
assert svd2groov.versioned('adc', 15, 16) == 'adc_vf'
assert svd2groov.versioned('adc', 0, 17) == 'adc_v00'
assert svd2groov.versioned('tim', 194, 195) == 'tim_vc2'
assert svd2groov.versioned('tim', 256, 257) == 'tim_v100'

# Access overlay: prefix, reserved, writable_only, families, later rule wins.
F = svd2groov.Field
overlay_toml = Path(tempfile.mkdtemp()) / 'overlay.toml'
overlay_toml.write_text("""
[[rule]]
kinds = ["usart"]
registers = 'sr'
writable_only = true
access = "rc_w0"
[[rule]]
kinds = ["usart"]
registers = 'sr'
fields = 'cts'
families = ["f4"]
access = "rs"
""")
rules = svd2groov.load_overlay(overlay_toml)


def overlaid(name: str, family: str) -> dict:
    reg = svd2groov.Register(name, 0, 'read-write', [
        F('TC', 6, 6), F('TXE', 7, 7, 'read-only'), F('CTS', 9, 9),
        F('RESERVED0', 31, 10, 'read-only')])
    svd2groov.apply_overlay(rules, 'usart', family, reg)
    return {f.name: f.access for f in reg.fields}


assert overlaid('USART1_SR', 'f1') == {
    'TC': 'rc_w0', 'TXE': 'read-only', 'CTS': 'rc_w0', 'RESERVED0': 'read-only'}
assert overlaid('SR', 'f4')['CTS'] == 'rs'
assert overlaid('ISR', 'f1')['TC'] is None  # full match: isr is not sr
assert svd2groov.map_access('rc_w0') == 'rc_w0'
assert len(svd2groov.load_overlay()) > 0  # the real overlay parses

# Overlay types: only enums from common/fieldtypes.hpp, of the field's width.
assert svd2groov.FIELD_ENUMS['gpio_mode'] == 'std::uint8_t'
bad = Path(tempfile.mkdtemp()) / 'bad.toml'
bad.write_text('[[rule]]\nkinds = ["gpio"]\nregisters = "moder"\ntype = "nope"\n')
try:
    svd2groov.load_overlay(bad)
except ValueError:
    pass
else:
    raise AssertionError('unknown overlay type was accepted')
bad.write_text('[[rule]]\nkinds = ["gpio"]\nregisters = "moder"\ntype = "gpio_otype"\n')
reg = svd2groov.Register('MODER', 0, 'read-write', [F('MODE0', 1, 0)])
try:
    svd2groov.apply_overlay(svd2groov.load_overlay(bad), 'gpio', 'f4', reg)
except ValueError:
    pass
else:
    raise AssertionError('1-bit enum on a 2-bit field was accepted')
bad.write_text('[[rule]]\nkinds = ["gpio"]\nregisters = "moder"\ntype = "gpio_mode"\n')
svd2groov.apply_overlay(svd2groov.load_overlay(bad), 'gpio', 'f4', reg)
assert reg.fields[0].cpp_type == 'common::gpio_mode'

# readAction "clear" makes the field rc_r whatever its access says.
fields = svd2groov.parse_fields(svd2groov.ET.fromstring('''<register><fields>
<field><name>CNT</name><bitOffset>0</bitOffset><bitWidth>8</bitWidth>
<access>read-write</access><readAction>clear</readAction></field>
<field><name>EN</name><bitOffset>8</bitOffset><bitWidth>1</bitWidth></field>
</fields></register>'''))
assert [f.access for f in fields] == ['rc_r', None], fields

# A field-less register gets one value field with the register's access.
reg = svd2groov.parse_register(svd2groov.ET.fromstring(
    '<register><name>DR</name><addressOffset>4</addressOffset>'
    '<size>16</size><access>write-only</access></register>'))
assert [(f.name, f.msb, f.lsb, f.access) for f in reg.fields] == [
    ('VALUE', 15, 0, None)], reg.fields

# 1-bit types: the suffix decides; only reserved fields are bool.
cb = svd2groov.classify_bittype
assert cb('PLLRDYIE', 'CIR') == 'common::bit_enable'
assert cb('HSERDYF', 'CIR', 'ro') == 'common::bit_flag'
assert cb('HSERDY', 'CR', 'ro') == 'common::bit_ready'
assert cb('LSIRDYC', 'CIR', 'w1c') == 'common::bit_flag'
assert cb('PE', 'CR1') == 'common::bit_enable'
assert cb('PE', 'SR', 'ro') == 'common::bit_flag'
assert cb('TXFE', 'USART_ISR') == 'common::bit_flag'
assert cb('CKMODE', 'CFGR') == 'common::bit_value'
assert cb('LSBFIRST', 'CR1') == 'common::bit_value'
assert cb('GPIOARST', 'AHB1RSTR') == 'common::bit_reset'
assert cb('LCK5', 'LCKR') == 'common::bit_locked'
assert cb('UNLOCK', 'CR') == 'common::bit_value'
assert cb('BSYENDF', 'SR', 'ro') == 'common::bit_flag'
assert cb('RESERVED3', 'CR') == 'bool'
assert cb('HSEON', 'CR') == 'common::bit_enable'
assert cb('UE', 'CR1') == 'common::bit_enable'
assert cb('MOE', 'BDTR') == 'common::bit_enable'
assert cb('CC1NE', 'CCER') == 'common::bit_enable'
assert cb('CLKDETR_DISABLE', 'CR') == 'common::bit_nenable'
assert cb('REUSE_CORRECTION', 'CR') == 'common::bit_value'
assert cb('WAKE', 'CR1') == 'common::bit_value'

# Core headers: the instances collect_mcu skips, and the NVIC size it checks
# every SVD's IRQs against.
core_dir = Path(__file__).resolve().parent.parent / 'include' / 'stm32' / 'core'
names, irqs = svd2groov.core_info(core_dir, 'cm3')
assert {'nvic', 'scb', 'systick', 'mpu'} <= names and irqs == 96, (names, irqs)
assert svd2groov.core_info(core_dir, 'cm0')[1] == 32
assert svd2groov.core_info(core_dir, '') == (set(), 0)

# Register prefixes: instance, source, type or another instance of the type
# go; a name that would then repeat (HASH HR0 and HASH_HR0) keeps it.
R = svd2groov.Register


def stripped(name: str, regs: list[str], ptype: str, derived: str | None = None) -> list[str]:
    p = svd2groov.Peripheral(name, 0, registers=[R(r, 0, 'read-write') for r in regs],
                             derived_from=derived)
    svd2groov.strip_register_prefixes(p, ptype)
    return [r.name for r in p.registers]


assert stripped('GPIOB', ['GPIOB_MODER', 'GPIOB_IDR'], 'gpio') == ['MODER', 'IDR']
assert stripped('GPIOB', ['GPIOA_MODER'], 'gpio', derived='GPIOA') == ['MODER']
assert stripped('SEC_RCC', ['RCC_CR', 'CFGR'], 'rcc') == ['CR', 'CFGR']
assert stripped('TIM15', ['TIM5_CR1'], 'tim') == ['CR1']
assert stripped('LPUART1', ['LPUART_ISR'], 'usart') == ['ISR']
assert stripped('HASH', ['HR0', 'HASH_HR0', 'HASH_CR'], 'hash') == ['HR0', 'HASH_HR0', 'CR']
assert stripped('RCC', ['C1_AHB1ENR'], 'rcc') == ['C1_AHB1ENR']

# One template per printed body: a field access equal to the register's is
# not printed, so it is not part of the key either.
assert svd2groov.compute_signature(R('CR', 0, 'read-write', [F('EN', 0, 0, 'read-write')])) == \
    svd2groov.compute_signature(R('CR', 0, 'read-write', [F('EN', 0, 0)]))
assert svd2groov.compute_signature(R('CR', 0, 'read-write', [F('EN', 0, 0, 'read-only')])) != \
    svd2groov.compute_signature(R('CR', 0, 'read-write', [F('EN', 0, 0)]))

print('svd2groov: ok')
