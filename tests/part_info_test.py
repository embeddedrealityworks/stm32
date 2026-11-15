# part-info.py self-check, stdlib only: python3 tests/part_info_test.py
import importlib.util
import tempfile
from pathlib import Path

spec = importlib.util.spec_from_file_location(
    'part_info', Path(__file__).resolve().parent.parent / 'scripts' / 'part-info.py')
part_info = importlib.util.module_from_spec(spec)
spec.loader.exec_module(part_info)

INSTANCES = ['can1', 'usart1', 'usart3', 'usart3_s', 'gpioa', 'gpiob', 'rcc', 'flash', 'tim1', 'tim15']

with tempfile.TemporaryDirectory() as d:
    aggregate = Path(d, 'stm32x.hpp')
    aggregate.write_text(''.join(f'inline constexpr auto {n} = x<"{n}">{{}};\n' for n in INSTANCES))
    used, unknown = part_info.used_instances(aggregate, ['usart3', 'tim1', 'i2s2'])

# exact names (+ secure alias); tim1 not tim15; RCC/FLASH always (PWR absent: no error);
# GPIO ports always; nothing else (usart1, can1)
assert used == ['flash', 'gpioa', 'gpiob', 'rcc', 'tim1', 'usart3', 'usart3_s'], used
assert unknown == ['i2s2'], unknown

info = part_info.part_info('stm32f411retx', ['usart2'])
assert (info['stm32_mcu'], info['mcu_core'], info['mcu_fpu'], info['flash_kb']) == \
    ('stm32f411', 'cortex-m4', 'fpv4-sp-d16', '512'), info
assert 'usart2' in info['instances'].split(','), info
print('part-info: ok')
