# ioc-parse.py self-check, stdlib only: python3 tests/ioc_parse_test.py
import importlib.util
import tempfile
from pathlib import Path

spec = importlib.util.spec_from_file_location(
    'ioc_parse', Path(__file__).resolve().parent.parent / 'scripts' / 'ioc-parse.py')
ioc_parse = importlib.util.module_from_spec(spec)
spec.loader.exec_module(ioc_parse)

HEADERS = {  # type header -> instances it defines
    'adc': ['adc'], 'can': ['can1', 'can2'], 'usart': ['usart1', 'usart3', 'uart4'],
    'gpio': ['gpioa', 'gpiob'], 'gpioh': ['gpioh'], 'rcc': ['rcc'], 'flash': ['flash'],
    'spi': ['spi1'], 'tim': ['tim2'], 'otg': [],
}

with tempfile.TemporaryDirectory() as d:
    for t, names in HEADERS.items():
        Path(d, f'{t}.hpp').write_text(
            ''.join(f'inline constexpr auto {n} = x::{t}_t<"{n}">{{}};\n' for n in names))
    used, unmatched = ioc_parse.used_types(
        Path(d), ['usart3', 'can', 'adc1', 'otg', 'i2s2', 'nope'])

# exact, numbered, unnumbered, type name; RCC/FLASH always (PWR absent: no error);
# every GPIO port's header; nothing else (spi, tim)
assert used == ['adc', 'can', 'flash', 'gpio', 'gpioh', 'otg', 'rcc', 'usart'], used
assert unmatched == ['i2s2', 'nope'], unmatched
print('ioc-parse: ok')
