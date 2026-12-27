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

# SVD fixups: copy a sibling's fields into a blob, drop fields, split a field.
fix_toml = Path(tempfile.mkdtemp()) / 'fixups.toml'
fix_toml.write_text("""
[[fixup]]
op = "copy"
why = "t"
kinds = ["adc"]
registers = 'smpr1'
[[fixup]]
op = "drop"
why = "t"
kinds = ["adc"]
peripherals = 'adc2'
registers = 'cr1'
fields = 'dualmod'
[[fixup]]
op = "split"
why = "t"
kinds = ["gpio"]
mcus = ["stm32l412"]
registers = 'brr'
fields = 'value'
name = "br{}"
count = 4
[[fixup]]
op = "add"
why = "t"
kinds = ["gpio"]
registers = 'brr'
name = "extra"
lsb = 30
count = 2
access = "read-only"
""")
P = svd2groov.Peripheral
adc1 = P('ADC1', 0, registers=[R('SMPR1', 0xc, 'read-write', [F('SMP10', 2, 0), F('SMP11', 5, 3)]),
                                R('CR1', 4, 'read-write', [F('DUALMOD', 19, 16), F('SCAN', 8, 8)])])
adc2 = P('ADC2', 0, registers=[R('SMPR1', 0xc, 'read-write', [F('SMPx_x', 31, 0)]),
                                R('CR1', 4, 'read-write', [F('DUALMOD', 19, 16), F('SCAN', 8, 8)])])
gpio = P('GPIOA', 0, registers=[R('BRR', 0x28, 'write-only', [F('VALUE', 31, 0)])])
svd2groov.apply_fixups(svd2groov.load_fixups(fix_toml), 'stm32l412',
                       [(adc1, 'adc'), (adc2, 'adc'), (gpio, 'gpio')])
assert [f.name for f in adc2.registers[0].fields] == ['SMP10', 'SMP11']
assert adc2.registers[0].fields[0] is not adc1.registers[0].fields[0]  # a copy
assert [f.name for f in adc2.registers[1].fields] == ['SCAN']
assert [f.name for f in adc1.registers[1].fields] == ['DUALMOD', 'SCAN']  # only adc2
assert [(f.name, f.msb) for f in gpio.registers[0].fields] == [
    ('br0', 0), ('br1', 1), ('br2', 2), ('br3', 3), ('extra', 31)]
# add with an offset: a register the SVD lacks, once.
fix_toml.write_text('[[fixup]]\nop = "add"\nwhy = "x"\nkinds = ["rtc"]\n'
                    'registers = "WUTR"\noffset = 0x14\nname = "WUT"\nlsb = 0\ncount = 16\n')
lacks = svd2groov.Peripheral('RTC', 0x4000_2800)
svd2groov.apply_fixups(svd2groov.load_fixups(fix_toml), 'stm32f0x2', [(lacks, 'rtc')])
assert [(r.name, r.offset, [(f.name, f.msb, f.lsb) for f in r.fields])
        for r in lacks.registers] == [('WUTR', 0x14, [('WUT', 15, 0)])]

fix_toml.write_text('[[fixup]]\nop = "copy"\nkinds = ["adc"]\nregisters = "x"\n')
try:
    svd2groov.load_fixups(fix_toml)
except ValueError:
    pass
else:
    raise AssertionError('fixup without why was accepted')
assert len(svd2groov.load_fixups()) > 0  # the real fixups parse
assert [i.value for i in svd2groov.missing_irqs('stm32f0x2')] == [10, 11]
assert svd2groov.missing_irqs('stm32f0x1') == []
with tempfile.TemporaryDirectory() as d:
    svd2groov.emit_irq_vector(svd2groov.MCUData('stm32f0x2', '', [
        P('DMA1', 0, interrupts=[svd2groov.Interrupt('DMA1_CH1', 9),
                                 svd2groov.Interrupt('MINE', 11)])], {}, 0), Path(d))
    table = (Path(d) / 'f0/stm32f0x2/irq_vector.cpp').read_text()
    assert '&DMA1_CH2_3_IRQHandler), // 10: DMA1_CH2_3' in table
    assert '// 11: MINE' in table and 'CH4_5_6_7' not in table  # the SVD's stays

# Family header: two lines, one table. USART1 moves and gains a field on the
# second line, CAN1 only exists there.
def line_svd(name: str, usart_base: int, extra_field: bool, can: bool) -> str:
    reg = ('<register><name>CR</name><addressOffset>0</addressOffset><size>32</size>'
           '<access>read-write</access><fields>'
           '<field><name>EN</name><bitOffset>0</bitOffset><bitWidth>1</bitWidth></field>'
           + ('<field><name>TE</name><bitOffset>3</bitOffset><bitWidth>1</bitWidth></field>'
              if extra_field else '') + '</fields></register>')
    periph = '<peripheral><name>{}</name><baseAddress>{:#x}</baseAddress><registers>{}</registers></peripheral>'
    return (f'<device><name>{name}</name><cpu><name>CM3</name></cpu><peripherals>'
            + periph.format('GPIOA', 0x4001_0800, reg)
            + periph.format('USART1', usart_base, reg)
            + (periph.format('CAN1', 0x4000_6400, reg) if can else '')
            + '</peripherals></device>')


with tempfile.TemporaryDirectory() as d:
    reg_r, grp_r, datas = svd2groov.RegisterRegistry(), svd2groov.GroupRegistry(), []
    for name, base, extra, can in [('STM32F103', 0x4001_3800, True, True),
                                   ('STM32F101', 0x4001_3c00, False, False)]:
        path = Path(d) / f'{name}.svd'
        path.write_text(line_svd(name, base, extra, can))
        datas.append(svd2groov.collect_mcu(str(path), reg_r, grp_r, [], core_dir))
    header = svd2groov.generate_family('f1', datas, grp_r, core_dir)
rows = {l.split('"')[1]: l for l in header.splitlines() if l.startswith('  {"')}
assert '// lines: stm32f101 stm32f103' in header, header
assert rows['can1'].endswith('{  -1,    0}},'), rows['can1']
# Versions number in collection order: F103's USART1 came first, as usart_v0.
assert rows['usart1'].endswith('{   1,    0}},'), rows['usart1']
assert "at<family::line>({0x4001'3c00u, 0x4001'3800u})" in header
assert 'auto gpioa = member_t<family::members, family::line, 1, "gpioa", 0x4001\'0800' in header
assert 'inline constexpr auto scb = cores::cm3::scb;' in header
assert 'inline constexpr auto exticr = first_present<"exticr">();' in header
assert 'inline constexpr detail::absent<"bkp"> bkp{};' in header

print('svd2groov: ok')
