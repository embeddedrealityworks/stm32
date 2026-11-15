# ioc-parse.py self-check, stdlib only: python3 tests/ioc_parse_test.py
import importlib.util
import tempfile
from pathlib import Path

spec = importlib.util.spec_from_file_location(
    'ioc_parse', Path(__file__).resolve().parent.parent / 'scripts' / 'ioc-parse.py')
ioc_parse = importlib.util.module_from_spec(spec)
spec.loader.exec_module(ioc_parse)

INSTANCES = ['adc', 'can1', 'can2', 'usart1', 'usart3', 'usart3_s', 'gpioa', 'gpiob',
             'rcc', 'flash', 'spi1', 'tim1', 'tim15', 'tim2', 'otg_fs_global', 'otg_fs_host',
             'ethernet_mac', 'gtzc1_tzsc', 'gtzc2_tzic', 'usb_fs', 'adc1_2', 'otg1_hs_global']

with tempfile.TemporaryDirectory() as d:
    aggregate = Path(d, 'stm32x.hpp')
    aggregate.write_text(''.join(f'inline constexpr auto {n} = x<"{n}">{{}};\n' for n in INSTANCES))
    used, unmatched = ioc_parse.used_instances(aggregate, ['usart3', 'can', 'adc1', 'i2s2', 'tim1',
                                                                    'usb_otg_fs', 'eth', 'gtzc_s', 'usb', 'usb_otg_hs'])

# exact (+ secure alias), numbered, unnumbered, sub-blocks (adc1_2, usb_fs, otg_fs_*,
# ethernet_* via alias, otg1_hs via alias, gtzc*_*); tim1 not tim15; RCC/FLASH always (PWR absent: no error);
# GPIO ports always; nothing else (usart1, spi1, tim2)
assert used == ['adc', 'adc1_2', 'can1', 'can2', 'ethernet_mac', 'flash', 'gpioa', 'gpiob',
                'gtzc1_tzsc', 'gtzc2_tzic', 'otg1_hs_global', 'otg_fs_global', 'otg_fs_host', 'rcc', 'tim1',
                'usart3', 'usart3_s', 'usb_fs'], used
assert unmatched == ['i2s2'], unmatched
print('ioc-parse: ok')
