# ioc-parse.py self-check, stdlib only: python3 tests/ioc_parse_test.py
import importlib.util
import tempfile
from pathlib import Path

spec = importlib.util.spec_from_file_location(
    'ioc_parse', Path(__file__).resolve().parent.parent / 'scripts' / 'ioc-parse.py')
ioc_parse = importlib.util.module_from_spec(spec)
spec.loader.exec_module(ioc_parse)

INSTANCES = ['adc', 'can1', 'can2', 'usart1', 'usart3', 'usart3_s', 'gpioa', 'gpiob',
             'rcc', 'flash', 'spi1', 'tim2']

with tempfile.TemporaryDirectory() as d:
    aggregate = Path(d, 'stm32x.hpp')
    aggregate.write_text(''.join(f'inline constexpr auto {n} = x<"{n}">{{}};\n' for n in INSTANCES))
    used, unmatched = ioc_parse.used_instances(aggregate, ['usart3', 'can', 'adc1', 'i2s2'])

# exact (+ secure alias), numbered, unnumbered; RCC/FLASH always (PWR absent: no
# error); GPIO ports always; nothing else (usart1, spi1, tim2)
assert used == ['adc', 'can1', 'can2', 'flash', 'gpioa', 'gpiob', 'rcc',
                'usart3', 'usart3_s'], used
assert unmatched == ['i2s2'], unmatched
print('ioc-parse: ok')
