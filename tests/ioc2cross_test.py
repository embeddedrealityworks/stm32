# ioc2cross.py self-check, stdlib only: python3 tests/ioc2cross_test.py
import importlib.util
from pathlib import Path

spec = importlib.util.spec_from_file_location(
    'ioc2cross', Path(__file__).resolve().parent.parent / 'scripts' / 'ioc2cross.py')
ioc2cross = importlib.util.module_from_spec(spec)
spec.loader.exec_module(ioc2cross)

# NUCLEO-F411RE as CubeMX writes it: HSI PLL, P/APB1 as enum names, HSE bypass from ST-LINK
raw = {
    'Mcu.UserName': 'STM32F411RETx', 'Mcu.IPNb': '4',
    'Mcu.IP0': 'NVIC', 'Mcu.IP1': 'RCC', 'Mcu.IP2': 'SYS', 'Mcu.IP3': 'USART2',
    'RCC.SYSCLKSource': 'RCC_SYSCLKSOURCE_PLLCLK', 'RCC.PLLSourceVirtual': 'RCC_PLLSOURCE_HSI',
    'RCC.PLLN': '336', 'RCC.PLLP': 'RCC_PLLP_DIV4', 'RCC.APB1CLKDivider': 'RCC_HCLK_DIV2',
    'RCC.HSE_VALUE': '8000000', 'PH0 - OSC_IN.Mode': 'HSE-External-Clock-Source',
    'ProjectManager.StackSize': 'M33S-0x800,M33NS-0x400',
}
assert ioc2cross.properties(raw) == {
    'mcu': 'STM32F411RETx', 'peripherals': ['usart2'], 'sysclk_source': 'pll',
    'pll_source': 'hsi', 'pll_n': 336, 'pll_p': 4, 'apb1_div': 2, 'hse_hz': 8000000,
    'hse_mode': 'bypass', 'stack_size': 2048,
}, ioc2cross.properties(raw)

assert ioc2cross.source('RCC_PLL1_SOURCE_HSE') == 'hse'
assert ioc2cross.source('RCC_PLLSOURCE_HSI_DIV2') == 'hsi'
assert ioc2cross.source('RCC_SYSCLKSOURCE_HSI48') == 'hsi48'
assert ioc2cross.number('RCC_PLL_MUL9') == 9
assert ioc2cross.to_meson(['a', 1]) == "['a', 1]"
print('ioc2cross: ok')
