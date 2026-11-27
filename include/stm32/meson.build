conf = configuration_data()
conf.set('MCU', part['stm32_mcu'])
conf.set('FAMILY', part['mcu_family'])
# The debug unit's instance (dbg or dbgmcu by part) as mcu::debug; left out on
# parts with neither.
debug_decl = ''
foreach n : part['instances'].split(',')
    if n in ['dbg', 'dbgmcu']
        debug_decl = 'inline constexpr auto debug = ' + n + ';'
    endif
endforeach
conf.set('DEBUG_DECL', debug_decl)
# The ADC common block (F2/F4 prescaler, F3 clock mode) as mcu::adc_common:
# c_adc on some F4s, adc1_2 (ADC1 and ADC2's) on F3; a disabled instance on
# parts without one (F1), so code can name it.
adc_common_decl = 'inline constexpr detail::disabled<"adc_common"> adc_common{};'
foreach n : part['instances'].split(',')
    if n == 'adc_common'
        adc_common_decl = ''
    elif n in ['c_adc', 'adc1_2']
        adc_common_decl = 'inline constexpr auto adc_common = @0@;'.format(n)
    endif
endforeach
conf.set('ADC_COMMON_DECL', adc_common_decl)

configure_file(
    input: 'mcu.hpp.in',
    output: 'mcu.hpp',
    configuration: conf,
)

# <stm32/config.hpp>: every part value as an inline constexpr. Decimal and hex numbers become unsigned literals, everything else a
# std::string_view.
config_lines = []
foreach key, value : part
    low = value.to_lower()
    decimal = value != '' and value.strip('0123456789') == '' and (
        value == '0'
        or not value.startswith(
        '0',
            )
    )
    hex = low.startswith('0x') and low != '0x' and low.substring(2).strip(
        '0123456789abcdef',
    ) == ''
    if decimal or hex
        config_lines += 'inline constexpr auto @0@ = @1@u;'.format(key, value)
    else
        config_lines += 'inline constexpr auto @0@ = std::string_view{"@1@"};'.format(
            key,
            value,
        )
    endif
endforeach

configure_file(
    input: 'config.hpp.in',
    output: 'config.hpp',
    configuration: {'CONFIG': '\n'.join(config_lines)},
)

# <stm32/clock.hpp>: the stm32_* clock properties as a clock::tree type. A PLL
# or divider left at 0 takes the family default.
clk = {}
foreach k, default : {
    'sysclk_source': 'reset',    # reset, hsi, hse, pll, msi, hsi48
    'pll_source': 'hsi',    # hsi, hse, msi, hsi48
    'hse_hz': 0,
    'hse_mode': 'crystal',    # crystal, bypass
    'msi_hz': 0,
    'hsi_div': 0,
    'pll_m': 0,
    'pll_n': 0,
    'pll_p': 0,
    'pll_q': 0,
    'pll_r': 0,
    'ahb_div': 0,
    'apb1_div': 0,
    'apb2_div': 0,
    'apb3_div': 0,
    'supply': 'default',    # default, ldo, direct-smps
    'sysclk_hz': 0,    # expected SYSCLK (CubeMX's), checked when set
}
    clk += {k: meson.get_external_property('stm32_' + k, default)}
endforeach
if clk['hse_mode'] not in ['crystal', 'bypass']
    error('stm32_hse_mode must be crystal or bypass')
endif
oscillators = {
    'hsi': 'clock::hsi<@0@>'.format(clk['hsi_div']),
    'hse': 'clock::hse<@0@u, @1@>'.format(
        clk['hse_hz'],
        clk['hse_mode'] == 'bypass' ? 'true' : 'false',
    ),
    'msi': 'clock::msi<@0@u>'.format(clk['msi_hz']),
    'hsi48': 'clock::hsi48',
}
sysclk = clk['sysclk_source']
if sysclk == 'reset'
    sysclk_type = 'clock::reset'
elif sysclk == 'pll'
    pll_args = [oscillators[clk['pll_source']]]
    foreach k : ['m', 'n', 'p', 'q', 'r']
        if clk['pll_' + k] != 0
            pll_args += 'clock::@0@<@1@>'.format(k, clk['pll_' + k])
        endif
    endforeach
    sysclk_type = 'clock::pll<' + ', '.join(pll_args) + '>'
else
    sysclk_type = oscillators[sysclk]
endif
tree_args = ['clock::@0@<"@1@">'.format(part['mcu_family'], part['mcu_line']), sysclk_type]
foreach k : ['ahb', 'apb1', 'apb2', 'apb3']
    if clk[k + '_div'] != 0
        tree_args += 'clock::@0@<@1@>'.format(k, clk[k + '_div'])
    endif
endforeach

supply_values = {'default': 0, 'ldo': 1, 'direct-smps': 2}
if clk['supply'] != 'default'
    tree_args += 'clock::supply<@0@>'.format(supply_values[clk['supply']])
endif

instances = part['instances'].split(',')
clock_groups = {}
foreach role, names : {'FLASH': ['flash', 'flash_ctrl'], 'PWR': ['pwr', 'pwrc']}
    clock_groups += {role: 'erworks::stm32::clock::none{}'}
    foreach name : names
        if name in instances and clock_groups[role].contains('none')
            clock_groups += {role: 'mcu::' + name}
        endif
    endforeach
endforeach
configure_file(
    input: 'clock.hpp.in',
    output: 'clock.hpp',
    configuration: {
        'FLASH': clock_groups['FLASH'],
        'PWR': clock_groups['PWR'],
        'FAMILY': part['mcu_family'],
        'TREE': 'clock::tree<' + ', '.join(tree_args) + '>',
        'SYSCLK_CHECK': clk['sysclk_hz'] == 0 ? '' : (
            'static_assert(clocks::sysclk_hz == @0@u, "clock: SYSCLK differs from stm32_sysclk_hz (a clock setting missing from the board file?)");'.format(
                clk['sysclk_hz'],
            )
        ),
    },
)
