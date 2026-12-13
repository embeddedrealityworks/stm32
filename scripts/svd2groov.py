#!/usr/bin/env python3
"""
SVD to GROOV C++ header generator.

Parses STM32 SVD files and generates GROOV-compatible C++ headers with
bittype classification. Registers and peripherals are shared by the MCUs of
one family: families/<family>/include/stm32/{registers,peripherals}/<type>.hpp
are rebuilt from exactly the SVDs given for that family, so pass all of a
family's SVDs (svd/*.svd regenerates every family; families not given are left
alone).
"""

import argparse
import re
import shutil
import tomllib
import xml.etree.ElementTree as ET
from collections import defaultdict
from dataclasses import dataclass, field
from pathlib import Path

# ---------------------------------------------------------------------------
# Data model
# ---------------------------------------------------------------------------


@dataclass
class Field:
    name: str
    msb: int
    lsb: int
    access: str | None = None  # None means inherit from register
    cpp_type: str = ""         # Resolved C++ type (set after classification)


@dataclass
class Register:
    name: str
    offset: int
    access: str
    fields: list[Field] = field(default_factory=list)
    signature: str = ""


@dataclass
class Interrupt:
    name: str
    value: int


@dataclass
class Peripheral:
    name: str
    base_address: int
    group_name: str = ""
    registers: list[Register] = field(default_factory=list)
    interrupts: list[Interrupt] = field(default_factory=list)
    derived_from: str | None = None


@dataclass
class RegisterTemplate:
    periph_type: str        # Normalized peripheral type (e.g. "tim")
    reg_name: str           # Register name (e.g. "cr1")
    version: int            # Per (periph_type, reg_name) version number
    access: str             # Register-level access
    fields: list[Field]     # All fields (including reserved)
    used_by: list[str] = field(default_factory=list)  # "mcu::PERIPH" labels
    signature: str = ""


def versioned(stem: str, index: int, count: int) -> str:
    """stem_vN, N in hex with as many digits as the largest N needs (tim_v00..tim_vcc)."""
    return f'{stem}_v{index:0{len(f"{count - 1:x}")}x}'


@dataclass
class RegisterRegistry:
    """Register templates shared by all MCUs, deduplicated per peripheral type."""
    sig_to_template: dict[str, RegisterTemplate] = field(default_factory=dict)
    version_counters: dict[tuple[str, str], int] = field(
        default_factory=lambda: defaultdict(int))

    def get_or_create(self, ptype: str, reg_name: str, sig: str,
                       reg: 'Register', label: str) -> None:
        if sig not in self.sig_to_template:
            ver = self.version_counters[(ptype, reg_name)]
            self.version_counters[(ptype, reg_name)] += 1
            all_fields = [
                Field(f.name, f.msb, f.lsb, f.access, f.cpp_type)
                for f in reg.fields
            ]
            for rf in generate_reserved_fields(reg.fields):
                rf.cpp_type = bit_width_to_type(rf.msb - rf.lsb + 1, rf.name)
                all_fields.append(rf)
            all_fields.sort(key=lambda f: f.msb, reverse=True)
            self.sig_to_template[sig] = RegisterTemplate(
                periph_type=ptype, reg_name=reg_name, version=ver,
                access=reg.access, fields=all_fields, used_by=[label],
                signature=sig)
        else:
            used = self.sig_to_template[sig].used_by
            if label not in used:
                used.append(label)

    def stem(self, t: RegisterTemplate) -> str:
        return versioned(f'{t.periph_type}_{t.reg_name}', t.version,
                         self.version_counters[(t.periph_type, t.reg_name)])


GroupKey = tuple[str, tuple[tuple[str, str, int], ...]]  # (type, ((sig, reg, offset), ...))


@dataclass
class GroupRegistry:
    """Peripheral groups shared by all MCUs: the same registers, names and offsets."""
    ids: dict[GroupKey, int] = field(default_factory=dict)
    counts: dict[str, int] = field(default_factory=lambda: defaultdict(int))

    def get_or_create(self, key: GroupKey) -> GroupKey:
        if key not in self.ids:
            self.ids[key] = self.counts[key[0]]
            self.counts[key[0]] += 1
        return key

    def name(self, key: GroupKey) -> str:
        return versioned(key[0], self.ids[key], self.counts[key[0]])


_SVD_CPU_MAP: dict[str, str] = {
    'CM0': 'cm0', 'CM0+': 'cm0p', 'CM3': 'cm3', 'CM4': 'cm4', 'CM7': 'cm7',
    'CM23': 'cm0p', 'CM33': 'cm33', 'CM35P': 'cm33', 'CM55': 'cm55',
    'CM85': 'cm55',
}

# SVDs whose <cpu><name> is wrong (CM0 on M0+ parts), by MCU-name prefix.
# Checked against stm32-data-generated; used ahead of <cpu><name>.
_CPU_FIX: dict[str, str] = {
    'stm32c0': 'cm0p', 'stm32g0': 'cm0p',
    'stm32wb55_cm0p': 'cm0p', 'stm32wl5x_cm0p': 'cm0p',
}


def cpu_fix(mcu: str) -> str:
    return next((cpu for prefix, cpu in _CPU_FIX.items() if mcu.startswith(prefix)), '')


@dataclass
class MCUData:
    """Per-MCU processing results (no I/O)."""
    mcu: str
    cpu_variant: str
    peripherals: list[Peripheral]
    groups: dict[str, GroupKey]  # peripheral name -> its shared group
    total_regs: int


# ---------------------------------------------------------------------------
# SVD parsing
# ---------------------------------------------------------------------------


def parse_int(value: str | None) -> int:
    if value is None:
        return 0
    value = value.strip()
    if value.startswith(('0x', '0X')):
        return int(value, 16)
    return int(value)


# Aliases from include/stm32/common/access.hpp the overlay can assign.
OVERLAY_ACCESS = {'rw', 'ro', 'wo', 'rs', 'rc_w1', 'rc_w0', 'rc_r', 'w1s', 'w1c',
                  't'}


def map_access(svd_access: str | None) -> str:
    if svd_access in OVERLAY_ACCESS:
        return svd_access
    return {
        'read-write': 'rw', 'read-only': 'ro', 'write-only': 'wo',
        'writeOnce': 'wo', 'read-writeOnce': 'rw',
    }.get(svd_access, 'rw')


def parse_fields(register_elem: ET.Element) -> list[Field]:
    fields = []
    fields_elem = register_elem.find('fields')
    if fields_elem is None:
        return fields

    for field_elem in fields_elem.findall('field'):
        name_elem = field_elem.find('name')
        if name_elem is None or name_elem.text is None:
            continue
        name = name_elem.text

        bit_offset_elem = field_elem.find('bitOffset')
        bit_width_elem = field_elem.find('bitWidth')

        if bit_offset_elem is not None and bit_width_elem is not None:
            lsb = parse_int(bit_offset_elem.text)
            msb = lsb + parse_int(bit_width_elem.text) - 1
        else:
            bit_range_elem = field_elem.find('bitRange')
            if bit_range_elem is not None and bit_range_elem.text:
                match = re.match(r'\[(\d+):(\d+)\]', bit_range_elem.text)
                if not match:
                    continue
                msb, lsb = int(match.group(1)), int(match.group(2))
            else:
                lsb_elem = field_elem.find('lsb')
                msb_elem = field_elem.find('msb')
                if lsb_elem is None or msb_elem is None:
                    continue
                lsb, msb = parse_int(lsb_elem.text), parse_int(msb_elem.text)

        access_elem = field_elem.find('access')
        access = access_elem.text if access_elem is not None else None
        # Cleared by reading; the SVDs mark these read-write.
        if field_elem.findtext('readAction') == 'clear':
            access = 'rc_r'
        fields.append(Field(name=name, msb=msb, lsb=lsb, access=access))

    return fields


def parse_register(register_elem: ET.Element) -> Register:
    name = register_elem.find('name').text
    offset = parse_int(register_elem.find('addressOffset').text)
    access_elem = register_elem.find('access')
    access = access_elem.text if access_elem is not None else 'read-write'
    fields = parse_fields(register_elem)
    if not fields:  # field-less register: one field over its <size> bits
        size = parse_int(register_elem.findtext('size')) or 32
        fields = [Field('VALUE', size - 1, 0)]
    return Register(name=name, offset=offset, access=access, fields=fields)


def parse_interrupts(node: ET.Element) -> list[Interrupt]:
    """A peripheral's <interrupt> elements are direct children."""
    irqs = []
    for irq_elem in node.findall('interrupt'):
        name_elem = irq_elem.find('name')
        val_elem = irq_elem.find('value')
        if name_elem is None or val_elem is None:
            continue
        irqs.append(Interrupt(name=name_elem.text, value=parse_int(val_elem.text)))
    return irqs


def parse_peripheral(peripheral_elem: ET.Element,
                      all_peripherals: dict[str, Peripheral]) -> Peripheral:
    name = peripheral_elem.find('name').text
    base_address = parse_int(peripheral_elem.find('baseAddress').text)
    derived_from = peripheral_elem.get('derivedFrom')

    group_elem = peripheral_elem.find('groupName')
    group_name = group_elem.text if group_elem is not None else ""

    source = all_peripherals.get(derived_from) if derived_from else None
    registers = []
    if source is not None:
        for reg in source.registers:
            registers.append(Register(
                name=reg.name, offset=reg.offset, access=reg.access,
                fields=[Field(f.name, f.msb, f.lsb, f.access) for f in reg.fields]))
        if not group_name:
            group_name = source.group_name
    else:
        registers_elem = peripheral_elem.find('registers')
        if registers_elem is not None:
            for register_elem in registers_elem.findall('register'):
                registers.append(parse_register(register_elem))

    # Interrupts differ per instance even when derived (e.g. USART2 from
    # USART1), so only fall back to the source's when this one has none.
    interrupts = parse_interrupts(peripheral_elem)
    if not interrupts and source is not None:
        interrupts = source.interrupts

    return Peripheral(name=name, base_address=base_address, group_name=group_name,
                       registers=registers, interrupts=interrupts,
                       derived_from=derived_from)


def parse_svd(filename: str) -> list[Peripheral]:
    root = ET.parse(filename).getroot()

    peripherals: dict[str, Peripheral] = {}
    peripherals_elem = root.find('peripherals')
    if peripherals_elem is None:
        return []

    elems = {e.find('name').text: e for e in peripherals_elem.findall('peripheral')}

    # Sources first, recursively, so a chain of derivedFrom works in any document order.
    def resolve(name: str, chain: tuple[str, ...] = ()) -> None:
        if name in peripherals:
            return
        if name in chain:
            raise SystemExit(f'{filename}: derivedFrom cycle {" -> ".join(chain + (name,))}')
        source = elems[name].get('derivedFrom')
        if source is not None:
            if source not in elems:
                raise SystemExit(f'{filename}: {name} derives from unknown {source}')
            resolve(source, chain + (name,))
        peripherals[name] = parse_peripheral(elems[name], peripherals)

    for name in elems:
        resolve(name)
    # Keep the old order (plain peripherals, then derived) so generated output is stable.
    peripherals = {n: peripherals[n] for n in sorted(
        elems, key=lambda n: elems[n].get('derivedFrom') is not None)}

    for p in list(peripherals.values()):
        lut = split_lut(p)
        if lut:
            peripherals[lut.name] = lut

    # Names become namespaces and instances; escape after derivedFrom lookups.
    for p in peripherals.values():
        p.name = escape_keyword(p.name)
        p.group_name = escape_keyword(p.group_name)

    return list(peripherals.values())


CPP_KEYWORDS = set('''
    alignas alignof and and_eq asm auto bitand bitor bool break case catch char
    char8_t char16_t char32_t class compl concept const consteval constexpr
    constinit const_cast continue co_await co_return co_yield decltype default
    delete do double dynamic_cast else enum explicit export extern false float for
    friend goto if inline int long mutable namespace new noexcept not not_eq
    nullptr operator or or_eq private protected public register reinterpret_cast
    requires return short signed sizeof static static_assert static_cast struct
    switch template this thread_local throw true try typedef typeid typename union
    unsigned using virtual void volatile wchar_t while xor xor_eq'''.split())


GROUP_REG_LIMIT = 2048  # clang's default fold-expression depth (-fbracket-depth)
_LUT_RE = re.compile(r'LUT\d+[LH]$')


def split_lut(p: Peripheral) -> Peripheral | None:
    """Move LUT registers of an over-limit peripheral (GFXMMU) to `<name>_LUT`."""
    if len(p.registers) <= GROUP_REG_LIMIT:
        return None
    lut = [r for r in p.registers if _LUT_RE.search(r.name)]
    rest = [r for r in p.registers if not _LUT_RE.search(r.name)]
    if not lut or max(len(lut), len(rest)) > GROUP_REG_LIMIT:
        raise SystemExit(f'{p.name}: {len(p.registers)} registers exceed {GROUP_REG_LIMIT}')
    p.registers = rest
    return Peripheral(name=f'{p.name}_LUT', base_address=p.base_address,
                      group_name=f'{p.group_name or p.name}_LUT', registers=lut,
                      derived_from=p.derived_from and f'{p.derived_from}_LUT')


def escape_keyword(name: str) -> str:
    return f'{name}_' if name.lower() in CPP_KEYWORDS else name


def mcu_name_from_svd(svd_path: str) -> str:
    root = ET.parse(svd_path).getroot()
    name_elem = root.find('name')
    if name_elem is not None and name_elem.text:
        return name_elem.text.strip().lower()
    return Path(svd_path).stem.lower()


# Longest/most-specific prefix first: 'wba' before 'wb'.
FAMILY_PREFIXES = [
    'wba', 'wb', 'wl', 'c0', 'f0', 'f1', 'f2', 'f3', 'f4', 'f7',
    'g0', 'g4', 'gb', 'h5', 'h7', 'l0', 'l1', 'l4', 'l5', 'n6', 'u0', 'u3', 'u5',
]


def family_from_mcu(mcu: str) -> str:
    stem = mcu.removeprefix('stm32')
    for fam in FAMILY_PREFIXES:
        if stem.startswith(fam):
            return fam
    return mcu  # no known family (e.g. rebrand parts) -> own bucket


# ---------------------------------------------------------------------------
# Bittype classification
# ---------------------------------------------------------------------------


# Status registers (not CSR, which mixes control and status bits).
STATUS_REG = re.compile(r'(?:\w+_)?(?:i?sr\d*|ir|esr|gintsts|\w*int\d*|\w+fbsr|'
                        r'\w+isr\d*|\w*gpsr)', re.I)
FLAG_ACCESS = {'rc_w0', 'rc_w1', 'rc_r', 'w1c', 'w1s'}
# Enables whose names end in no enable suffix (USART UE/TE/RE, TIM BKE, RTC).
ENABLE_NAMES = {'UE', 'TE', 'RE', 'PCE', 'CTSE', 'RTSE', 'BKE', 'BK2E', 'ALRAE',
                'ALRBE', 'WUTE', 'TSE', 'ECE', 'I2SE'}


def classify_bittype(field_name: str, reg_name: str = '',
                     access: str = 'rw') -> str:
    """Type of a 1-bit field from its name, its register and its access.

    The suffix decides (PLLRDYIE is an enable, HSERDYF a flag). Flags (flag
    access, status registers, read-only) are bit_flag, anything unclear is
    bit_value; only reserved fields are bool. docs/bittype-report.txt lists
    the result.
    """
    name = field_name.upper()
    prefix = 'common::'
    flag = f'{prefix}bit_flag'
    value = f'{prefix}bit_value'

    if name.startswith('RESERVED'):
        return 'bool'
    if access in FLAG_ACCESS:
        return flag
    # Words that end in an enable or reset suffix: CKMODE, LSBFIRST, CHSIDE.
    if re.search(r'(MODE|TYPE|CODE|SIDE|FIRST|BURST)$', name):
        return value
    if name.endswith('DISABLE'):
        return f'{prefix}bit_nenable'
    if name.endswith(('EN', 'IE', 'ENABLE')):
        return f'{prefix}bit_enable'
    if 'UNLOCK' in name:
        return value
    if re.search(r'(^LOCK|LOCKS?\d*|LCK\d*)$', name) or name.startswith('LOCK'):
        return f'{prefix}bit_locked'
    if re.search(r'RDY(_?\d+|_MST|_SLV|W\d+)?$', name):
        return f'{prefix}bit_ready'
    if re.search(r'BSY\d*$', name):
        return f'{prefix}bit_nready'
    if name.endswith('RST') and access != 'ro':
        return f'{prefix}bit_reset'
    if name.endswith('DIS'):
        return f'{prefix}bit_nenable'
    # DE/PE/FE/<digit>E are enables in control registers; in status registers
    # and read-only fields they are flags (USART SR.PE, TXFE).
    if access == 'ro' or STATUS_REG.fullmatch(reg_name):
        return flag
    if name.endswith(('DE', 'PE', 'FE', 'OE')) or name in ENABLE_NAMES:
        return f'{prefix}bit_enable'
    # HSEON, PLLON, CSSON; not REUSE_CORRECTION, START_CON, BACK2LOCKON.
    if name.endswith('ON') and not name.endswith(('TION', '_CON', 'LOCKON')):
        return f'{prefix}bit_enable'
    if re.fullmatch(r'CC\d+NE|OC\d+CE', name):  # timer output/clear enables
        return f'{prefix}bit_enable'
    if len(name) >= 2 and name[-1] == 'E' and name[-2].isdigit():
        return f'{prefix}bit_enable'
    return value


def bit_width_to_type(width: int, field_name: str = "", reg_name: str = '',
                      access: str = 'rw') -> str:
    if width == 1:
        return classify_bittype(field_name, reg_name, access)
    if width <= 8:
        return 'std::uint8_t'
    if width <= 16:
        return 'std::uint16_t'
    return 'std::uint32_t'


# ---------------------------------------------------------------------------
# Access overlay (scripts/access-overlay.toml)
# ---------------------------------------------------------------------------

OVERLAY_PATH = Path(__file__).with_name('access-overlay.toml')


@dataclass
class OverlayRule:
    kinds: set[str]
    registers: re.Pattern
    fields: re.Pattern
    access: str | None
    writable_only: bool = False
    families: set[str] | None = None
    type: str | None = None  # an enum from common/fieldtypes.hpp


FIELDTYPES_PATH = (Path(__file__).resolve().parent.parent / 'include' / 'stm32'
                   / 'common' / 'fieldtypes.hpp')


def field_enums(path: Path = FIELDTYPES_PATH) -> dict[str, str]:
    """Enum name -> underlying type, from common/fieldtypes.hpp."""
    return dict(re.findall(r'enum class (\w+) : ([\w:]+)', path.read_text()))


FIELD_ENUMS = field_enums()


def load_overlay(path: Path = OVERLAY_PATH) -> list[OverlayRule]:
    enums = FIELD_ENUMS
    rules = []
    for r in tomllib.loads(path.read_text())['rule']:
        if 'access' not in r and 'type' not in r:
            raise ValueError(f'{path}: rule needs access or type: {r}')
        if 'access' in r and r['access'] not in OVERLAY_ACCESS:
            raise ValueError(f'{path}: unknown access {r["access"]!r}')
        if 'type' in r and r['type'] not in enums:
            raise ValueError(f'{path}: {r["type"]!r} is not an enum in '
                             f'{FIELDTYPES_PATH.name}')
        rules.append(OverlayRule(
            kinds=set(r['kinds']),
            # peripheral prefixes ("gpioa_", "otg_hs_") may precede the name
            registers=re.compile(rf'(?:[a-z0-9]+_)*(?:{r["registers"]})'),
            fields=re.compile(r.get('fields', '.*')),
            access=r.get('access'),
            writable_only=r.get('writable_only', False),
            families=set(r['families']) if 'families' in r else None,
            type=r.get('type')))
    return rules


def apply_overlay(rules: list[OverlayRule], kind: str, family: str,
                  reg: 'Register') -> None:
    """Set field access and type from the matching rules; a later rule wins."""
    name = reg.name.lower()
    for rule in rules:
        if (kind not in rule.kinds or not rule.registers.fullmatch(name)
                or (rule.families is not None and family not in rule.families)):
            continue
        for f in reg.fields:
            fname = f.name.lower()
            if fname.startswith('reserved') or not rule.fields.fullmatch(fname):
                continue
            if rule.writable_only and map_access(f.access or reg.access) == 'ro':
                continue
            if rule.access:
                f.access = rule.access
            if rule.type:
                width = f.msb - f.lsb + 1
                if (width == 1) != (FIELD_ENUMS[rule.type] == 'bool') or width > 8:
                    raise ValueError(f'{rule.type} does not fit {reg.name}.'
                                     f'{f.name} ({width} bits)')
                f.cpp_type = f'common::{rule.type}'


# ---------------------------------------------------------------------------
# Reserved fields
# ---------------------------------------------------------------------------


def generate_reserved_fields(defined_fields: list[Field],
                              register_width: int = 32) -> list[Field]:
    defined_bits = set()
    for f in defined_fields:
        defined_bits.update(range(f.lsb, f.msb + 1))

    reserved_fields = []
    idx = 0
    in_gap = False
    gap_start = 0

    for bit in range(register_width):
        if bit not in defined_bits:
            if not in_gap:
                in_gap, gap_start = True, bit
        elif in_gap:
            reserved_fields.append(Field(f'RESERVED{idx}', bit - 1, gap_start,
                                          access='read-only'))
            idx += 1
            in_gap = False

    if in_gap:
        reserved_fields.append(Field(f'RESERVED{idx}', register_width - 1,
                                      gap_start, access='read-only'))
    return reserved_fields


# ---------------------------------------------------------------------------
# Signature computation & deduplication
# ---------------------------------------------------------------------------


def resolve_field_types(reg: Register) -> None:
    for f in reg.fields:
        if f.cpp_type:  # set by the overlay
            continue
        f.cpp_type = bit_width_to_type(f.msb - f.lsb + 1, f.name, reg.name,
                                       map_access(f.access or reg.access))


def compute_signature(reg: Register) -> str:
    """In-process dedup key only, so a plain joined string stands in for a hash."""
    parts = [map_access(reg.access)]
    all_fields = reg.fields + generate_reserved_fields(reg.fields)
    for f in sorted(all_fields, key=lambda x: x.lsb):
        width = f.msb - f.lsb + 1
        cpp_type = f.cpp_type or bit_width_to_type(width, f.name)
        # As field_line prints it: an access equal to the register's is left out.
        field_access = map_access(f.access) if f.access else ""
        if field_access == map_access(reg.access):
            field_access = ""
        parts.append(f"{f.name}:{f.msb}:{f.lsb}:{field_access}:{cpp_type}")
    return "|".join(parts)


# ---------------------------------------------------------------------------
# Peripheral type normalization
# ---------------------------------------------------------------------------

_PERIPH_STRIP_RE = re.compile(r'^(.*?)[0-9]+[A-Z]?$')

# One file per peripheral kind: SVDs spell the same block differently.
_PERIPH_TYPE_MAP = {
    'adavancetim': 'tim', 'gptim': 'tim', 'timx': 'tim', 'tims': 'tim',
    'adc_common': 'adc', 'adcc': 'adc', 'dbg': 'dbgmcu', 'dsihost': 'dsi',
    'ethernet': 'eth', 'flash_ctrl': 'flash', 'hardware_semaphore': 'hsem',
    'hdmi_cec': 'cec', 'octospii_o_manager': 'octospim', 'sec_gtzc': 'gtzc',
    'spdif_rx': 'spdifrx', 'usb_fs': 'usb', 'vref': 'vrefbuf',
    'otg_fs': 'otg', 'otg_hs': 'otg', 'usb_otg': 'otg', 'usb_otg_fs': 'otg',
    'usb_otg_hs': 'otg',
}
_PERIPH_TYPE_PREFIXES = ('dlyb', 'gtzc', 'syscfg')


def normalize_periph_type(peripheral: Peripheral) -> str:
    """File stem for a peripheral: tim1, timx, tim12_s and adavancetim are all 'tim'."""
    if peripheral.group_name:
        name = peripheral.group_name.lower()
    else:
        m = _PERIPH_STRIP_RE.match(peripheral.name)
        name = (m.group(1) if m and m.group(1) else peripheral.name).lower()
    name = re.sub(r'(_s|_reg_block)$', '', name)
    name = re.sub(r'^(gpio)[a-z]$', r'\1', re.sub(r'\d+$', '', name)) or name
    name = next((p for p in _PERIPH_TYPE_PREFIXES if name.startswith(p)), name)
    return _PERIPH_TYPE_MAP.get(name, name)


def plain_name(name: str) -> str:
    """An instance name without its security alias: SEC_GPIOA, GPIOA_S -> gpioa."""
    return re.sub(r'(_s|_ns)$', '', re.sub(r'^sec_', '', name.lower()))


def strip_register_prefixes(p: Peripheral, ptype: str) -> None:
    """GPIOA_MODER -> MODER: drop the instance, source, group or type name some SVDs
    put in front, so instances share groups. A name that would then repeat keeps it."""
    names = {plain_name(n) for n in (p.name, p.derived_from, p.group_name, ptype) if n}
    names.add(re.sub(r'\d+$', '', plain_name(p.name)))  # lpuart_isr on lpuart1
    alts = '|'.join(re.escape(n) for n in sorted(names - {''}, key=len, reverse=True))
    # Or any instance of the type: tim5_cr1 on tim15, usart1_isr on uart12.
    prefix = re.compile(rf'(?:{alts}|{re.escape(ptype)}\d+[a-z]?)_(.+)', re.I)
    stripped = [(m.group(1) if (m := prefix.fullmatch(r.name)) else r.name) for r in p.registers]
    lower = [n.lower() for n in stripped]
    for reg, new in zip(p.registers, stripped):
        if lower.count(new.lower()) == 1:
            reg.name = new


# ---------------------------------------------------------------------------
# Code generation helpers
# ---------------------------------------------------------------------------


def format_address(addr: int) -> str:
    hex_str = f'{addr:08x}'
    return f"0x{hex_str[:4]}'{hex_str[4:]}"


def format_offset(offset: int) -> str:
    return '0x0' if offset == 0 else f'0x{offset:x}'


def field_line(f: Field, register_access: str, is_last: bool) -> str:
    width = f.msb - f.lsb + 1
    cpp_type = f.cpp_type or bit_width_to_type(width, f.name)

    access_str = ''
    if f.access:
        ga = map_access(f.access)
        if ga != map_access(register_access):
            access_str = f', common::access::{ga}'

    comma = '' if is_last else ','
    return (f'{" " * 15}groov::field<"{f.name.lower()}", {cpp_type}, '
            f'{f.msb}, {f.lsb}{access_str}>{comma}')


# ---------------------------------------------------------------------------
# Per-MCU processing (parse only, no I/O)
# ---------------------------------------------------------------------------


# SVD copies of core blocks under another name; the core header has them
# (stk is systick, nvic_stir is scb.stir).
CORE_ALIASES = {'stk', 'nvic_stir'}


def core_info(core_dir: Path, cpu: str) -> tuple[set[str], int]:
    """Instances the core header defines, and how many IRQs its NVIC has."""
    if not cpu:
        return set(), 0
    names = set(re.findall(r'constexpr auto\s+(\w+)', (core_dir / f'{cpu}.hpp').read_text()))
    irqs = re.search(r'NVIC_IRQS = (\d+)', (core_dir / cpu / 'nvic.hpp').read_text())
    return names, int(irqs.group(1))


def collect_mcu(svd_path: str, registry: RegisterRegistry, groups: GroupRegistry,
                overlay: list[OverlayRule], core_dir: Path,
                verbose: bool = False) -> MCUData:
    mcu = mcu_name_from_svd(svd_path)
    if verbose:
        print(f"Processing {mcu} from {svd_path}")

    root = ET.parse(svd_path).getroot()
    cpu_el = root.find('./cpu/name')
    cpu_variant = cpu_fix(mcu) or _SVD_CPU_MAP.get(
        cpu_el.text.strip() if cpu_el is not None and cpu_el.text else '', '')

    peripherals = parse_svd(svd_path)
    core_names, nvic_irqs = core_info(core_dir, cpu_variant)
    last_irq = max((i.value for i in collect_interrupts(peripherals)), default=-1)
    if cpu_variant and last_irq >= nvic_irqs:
        raise SystemExit(f'{mcu}: IRQ {last_irq} does not fit core/{cpu_variant}/nvic.hpp '
                         f'(NVIC_IRQS = {nvic_irqs})')

    periph_groups: dict[str, GroupKey] = {}
    total_regs = 0
    for p in peripherals:
        # The core header defines it (scb, nvic, ...): no SVD copy.
        if p.name.lower() in core_names | CORE_ALIASES:
            continue
        ptype = normalize_periph_type(p)
        strip_register_prefixes(p, ptype)
        members = []
        for reg in p.registers:
            apply_overlay(overlay, ptype, family_from_mcu(mcu), reg)
            resolve_field_types(reg)
            reg.signature = compute_signature(reg)
            # Templates live in their type's header, so don't dedup across types:
            # registers/cryp.hpp must not depend on registers/hash.hpp.
            sig = f'{ptype}|{reg.signature}'
            registry.get_or_create(ptype, reg.name.lower(), sig, reg, f'{mcu}::{p.name}')
            members.append((sig, reg.name.lower(), reg.offset))
        total_regs += len(p.registers)
        periph_groups[p.name] = groups.get_or_create((ptype, tuple(members)))

    if verbose:
        print(f"  {len(peripherals)} peripherals, {total_regs} registers")

    return MCUData(mcu=mcu, cpu_variant=cpu_variant, peripherals=peripherals,
                   groups=periph_groups, total_regs=total_regs)


# ---------------------------------------------------------------------------
# Code generation: shared registers/<type>.hpp and peripherals/<type>.hpp
# ---------------------------------------------------------------------------


def generate_registers_file(templates: list[RegisterTemplate], registry: RegisterRegistry) -> str:
    lines = [
        '/* File autogenerated with svd2groov */',
        '#pragma once',
        '#include <groov/groov.hpp>',
        '#include <stm32/common/access.hpp>',
        '#include <stm32/common/bittypes.hpp>',
        '#include <stm32/common/fieldtypes.hpp>',
        'namespace erworks::stm32::registers {',
    ]
    for tmpl in templates:
        lines.append('')
        lines.append(f'// {tmpl.reg_name.upper()}: {", ".join(tmpl.used_by[:3])}'
                     f'{f" and {len(tmpl.used_by) - 3} more" if len(tmpl.used_by) > 3 else ""}')
        lines.append('template <stdx::ct_string name,')
        lines.append(f'{" " * 10}std::uint32_t   baseaddress,')
        lines.append(f'{" " * 10}std::uint32_t   offset>')
        lines.append(f'using {registry.stem(tmpl)}_tt =')
        lines.append('  groov::reg<name,')
        lines.append(f'{" " * 13}std::uint32_t,')
        lines.append(f'{" " * 13}static_cast<std::uintptr_t>(baseaddress + offset),')
        lines.append(f'{" " * 13}common::access::{map_access(tmpl.access)},')
        for i, f in enumerate(tmpl.fields):
            is_last = i == len(tmpl.fields) - 1
            lines.append(field_line(f, tmpl.access, is_last) + ('>;' if is_last else ''))
    lines += ['', '} // namespace erworks::stm32::registers', '']
    return '\n'.join(lines)


def generate_peripherals_file(ptype: str, keys: list[GroupKey], registry: RegisterRegistry,
                              groups: GroupRegistry) -> str:
    lines = [
        '/* File autogenerated with svd2groov */',
        '#pragma once',
        f'#include "../registers/{ptype}.hpp"',
        'namespace erworks::stm32::peripherals {',
    ]
    for key in keys:
        lines.append('')
        lines.append('template <stdx::ct_string name, std::uint32_t baseaddress>')
        lines.append(f'using {groups.name(key)}_t =')
        lines.append('  groov::group<name,')
        lines.append(f'{" " * 15}groov::mmio_bus<>{"," if key[1] else ">;"}')
        for i, (sig, reg, offset) in enumerate(key[1]):
            end = '>;' if i == len(key[1]) - 1 else ','
            lines.append(f'{" " * 15}registers::{registry.stem(registry.sig_to_template[sig])}_tt'
                         f'<"{reg}", baseaddress, {format_offset(offset)}>{end}')
    lines += ['', '} // namespace erworks::stm32::peripherals', '']
    return '\n'.join(lines)


def emit_shared_files(registry: RegisterRegistry, groups: GroupRegistry,
                      output_base: Path) -> None:
    templates: dict[str, list[RegisterTemplate]] = defaultdict(list)
    for tmpl in registry.sig_to_template.values():
        templates[tmpl.periph_type].append(tmpl)
    keys: dict[str, list[GroupKey]] = defaultdict(list)
    for key in groups.ids:  # insertion order is version order
        keys[key[0]].append(key)

    for sub in ('registers', 'peripherals'):
        # Fully regenerated, nothing hand-written: wipe stale types.
        shutil.rmtree(output_base / sub, ignore_errors=True)
        (output_base / sub).mkdir(parents=True)
    for ptype, tmpls in templates.items():
        tmpls.sort(key=lambda t: (t.reg_name, t.version))
        (output_base / 'registers' / f'{ptype}.hpp').write_text(
            generate_registers_file(tmpls, registry))
        (output_base / 'peripherals' / f'{ptype}.hpp').write_text(
            generate_peripherals_file(ptype, keys[ptype], registry, groups))


# ---------------------------------------------------------------------------


def generate_addresses_header(mcu: str, peripherals: list[Peripheral]) -> str:
    lines = [
        '/* File autogenerated with svd2groov */',
        '#pragma once',
        '',
        '#include <cstdint>',
        '',
        f'namespace erworks::stm32::{mcu} {{',
    ]

    for p in sorted(peripherals, key=lambda p: p.name.lower()):
        p_lower, p_upper = p.name.lower(), p.name.upper()
        lines.append(
            f'namespace {p_lower} {{ inline constexpr std::uint32_t {p_upper}_BASE = '
            f'{format_address(p.base_address)}; }} // namespace {p_lower}')

    lines.append('')
    lines.append(f'}} // namespace erworks::stm32::{mcu}')
    lines.append('')
    return '\n'.join(lines)


# ---------------------------------------------------------------------------
# Code generation: MCU aggregate
# ---------------------------------------------------------------------------


def generate_aggregate(
    mcu: str, cpu_variant: str, peripherals: list[Peripheral],
    periph_groups: dict[str, GroupKey], groups: GroupRegistry,
) -> str:
    lines = [f'/* File autogenerated with svd2groov for {mcu} */', '#pragma once', '']

    for ptype in sorted({key[0] for key in periph_groups.values()}):
        lines.append(f'#include <stm32/peripherals/{ptype}.hpp>')
    lines.append('')
    lines.append('#include <stm32/common/instances.hpp>')
    if cpu_variant:
        lines.append(f'#include <stm32/core/{cpu_variant}.hpp>')
    lines.append('')
    lines.append(f'namespace erworks::stm32::{mcu} {{')
    for p in sorted(peripherals, key=lambda p: p.name.lower()):
        p_lower, p_upper = p.name.lower(), p.name.upper()
        lines.append(
            f'namespace {p_lower} {{ inline constexpr std::uint32_t {p_upper}_BASE = '
            f'{format_address(p.base_address)}; }} // namespace {p_lower}')
    lines.append(f'}} // namespace erworks::stm32::{mcu}')
    lines.append('')
    lines.append('namespace erworks::stm32 {')

    for p in sorted(peripherals, key=lambda p: p.name.lower()):
        p_lower, p_upper = p.name.lower(), p.name.upper()

        # Defined by the core header (collect_mcu skipped it).
        if p.name not in periph_groups:
            continue

        # Guarded: a disabled instance never instantiates its group (common/instances.hpp).
        lines.append('')
        lines.append(f'inline constexpr auto {p_lower} = instance_t<config::enabled("{p_lower}"), '
                     f'"{p_lower}", {mcu}::{p_lower}::{p_upper}_BASE, '
                     f'peripherals::{groups.name(periph_groups[p.name])}_t>{{}};')

    lines.append('')
    lines.append('} // namespace erworks::stm32')
    lines.append('')
    return '\n'.join(lines)


# ---------------------------------------------------------------------------
# MCU file emission
# ---------------------------------------------------------------------------


# Device-wide interrupt list: peripherals can share an IRQ line (e.g. an EXTI
# range spans multiple EXTIx entries), so dedupe by vector position, keeping
# the name first seen in document order.
def collect_interrupts(peripherals: list[Peripheral]) -> list[Interrupt]:
    by_value: dict[int, str] = {}
    for p in peripherals:
        for irq in p.interrupts:
            by_value.setdefault(irq.value, irq.name)
    return [Interrupt(name, value) for value, name in sorted(by_value.items())]


# Generates the .isr_vector.device table consumed by src/startup.cpp's linker
# script (KEEP(*(.isr_vector.device)), directly after the core vector table).
# Each handler forwards to _default() rather than aliasing it, since
# GCC/Clang's alias attribute requires the target to be defined in the same
# translation unit, and _default() lives in startup.cpp.
def generate_irq_vector_file(mcu: str, irqs: list[Interrupt]) -> str:
    if not irqs:
        return ''

    max_value = max(irq.value for irq in irqs)
    by_value = {irq.value: irq.name for irq in irqs}

    lines = [
        f'/* File autogenerated with svd2groov for {mcu} */',
        '#include <cstdint>',
        '',
        '// NOLINTBEGIN(*-identifier-naming)',
        'extern "C" void _default();',
        '',
    ]

    for value in sorted(by_value):
        name = by_value[value]
        lines.append(f'extern "C" __attribute__((weak)) void {name}_IRQHandler() '
                      '{ _default(); }')

    lines.append('')
    lines.append('extern "C" const volatile std::uintptr_t device_vector_table[]')
    lines.append('  __attribute__((section(".isr_vector.device"), used)) = {')

    for v in range(max_value + 1):
        comma = '' if v == max_value else ','
        if v in by_value:
            lines.append(f'    reinterpret_cast<std::uintptr_t>(&{by_value[v]}_IRQHandler)'
                          f'{comma} // {v}: {by_value[v]}')
        else:
            lines.append(f'    0{comma} // {v}: Reserved')

    lines.append('};')
    lines.append('// NOLINTEND(*-identifier-naming)')
    lines.append('')
    return '\n'.join(lines)


def emit_mcu_files(mcu_data: MCUData, groups: GroupRegistry, output_base: Path,
                   src_base: Path) -> None:
    mcu = mcu_data.mcu
    family_dir = output_base / family_from_mcu(mcu)
    family_dir.mkdir(parents=True, exist_ok=True)

    irq_path = src_base / family_from_mcu(mcu) / mcu / 'irq_vector.cpp'
    irq_vector = generate_irq_vector_file(mcu, collect_interrupts(mcu_data.peripherals))
    if irq_vector:
        irq_path.parent.mkdir(parents=True, exist_ok=True)
        irq_path.write_text(irq_vector)
    else:
        irq_path.unlink(missing_ok=True)

    (family_dir / f'{mcu}.hpp').write_text(generate_aggregate(
        mcu, mcu_data.cpu_variant, mcu_data.peripherals, mcu_data.groups, groups))


# ---------------------------------------------------------------------------
# Main
# ---------------------------------------------------------------------------


def list_peripherals(svd_path: str) -> None:
    for name in sorted(p.name.lower() for p in parse_svd(svd_path)):
        print(name)


def list_interrupts(svd_path: str) -> None:
    for irq in collect_interrupts(parse_svd(svd_path)):
        print(f'{irq.value} {irq.name}')


def main() -> int:
    parser = argparse.ArgumentParser(
        description='Generate GROOV C++ headers from STM32 SVD files')
    parser.add_argument('svd_files', nargs='+', help='Input SVD file(s)')
    parser.add_argument('-o', '--output', help='Repository root: families/<family>/include/stm32/ '
                                               'is written, include/stm32/core/ read')
    parser.add_argument('--src-output', help='Output base directory for the irq_vector .cpp files (stm32hal/src/)')
    parser.add_argument('--verbose', action='store_true', help='Print per-file progress')
    parser.add_argument('--stats', action='store_true',
                         help='Print deduplication statistics at end')
    parser.add_argument('--list-peripherals', action='store_true',
                         help='Print peripheral names (one per line) and exit')
    parser.add_argument('--list-interrupts', action='store_true',
                         help='Print "<value> <name>" for each interrupt, '
                              'sorted by value, and exit')
    args = parser.parse_args()

    if args.list_peripherals:
        for svd_path in args.svd_files:
            list_peripherals(svd_path)
        return 0

    if args.list_interrupts:
        for svd_path in args.svd_files:
            list_interrupts(svd_path)
        return 0

    if not args.output or not args.src_output:
        parser.error("the following arguments are required: -o/--output, --src-output")
    root = Path(args.output)
    src_base = Path(args.src_output)
    core_dir = root / 'include' / 'stm32' / 'core'

    # Sorted: version numbers follow first use, so the order must not depend on the shell.
    by_family: dict[str, list[str]] = defaultdict(list)
    for svd_path in sorted(args.svd_files):
        by_family[family_from_mcu(mcu_name_from_svd(svd_path))].append(svd_path)
    overlay = load_overlay()
    stats = [0, 0, 0, 0, 0, 0]  # MCUs, registers, templates, groups in, groups out, types
    for family, svds in sorted(by_family.items()):
        registry, groups = RegisterRegistry(), GroupRegistry()
        all_mcu_data = [collect_mcu(svd_path, registry, groups, overlay, core_dir,
                                    verbose=args.verbose) for svd_path in svds]
        output_base = root / 'families' / family / 'include' / 'stm32'
        emit_shared_files(registry, groups, output_base)
        for mcu_data in all_mcu_data:
            emit_mcu_files(mcu_data, groups, output_base, src_base)
        for i, n in enumerate((len(all_mcu_data), sum(d.total_regs for d in all_mcu_data),
                               len(registry.sig_to_template),
                               sum(len(d.groups) for d in all_mcu_data), len(groups.ids),
                               len(groups.counts))):
            stats[i] += n

    if args.stats:
        print("\n--- Statistics (summed over families) ---")
        print(f"Families:            {len(by_family)}")
        print(f"MCUs processed:      {stats[0]}")
        print(f"Registers:           {stats[1]} -> {stats[2]} shared")
        print(f"Peripherals:         {stats[3]} -> {stats[4]} shared")
        print(f"Peripheral types:    {stats[5]}")

    return 0


if __name__ == '__main__':
    raise SystemExit(main())
