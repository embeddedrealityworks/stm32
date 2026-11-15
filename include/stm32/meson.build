conf = configuration_data()
conf.set('MCU', part['stm32_mcu'])
conf.set('FAMILY', part['mcu_family'])

configure_file(
    input: 'mcu.hpp.in',
    output: 'mcu.hpp',
    configuration: conf,
)

# <stm32/config.hpp>: every part-info.py value as an inline constexpr. Decimal and hex numbers become unsigned literals, everything else a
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

# <stm32/clock.hpp>: the clock options as a clock::tree type.
oscillators = {
    'hsi': 'clock::hsi<@0@>'.format(get_option('hsi_div')),
    'hse': 'clock::hse<@0@u, @1@>'.format(
        get_option('hse_hz'),
        get_option('hse_mode') == 'bypass' ? 'true' : 'false',
    ),
    'msi': 'clock::msi<@0@u>'.format(get_option('msi_hz')),
    'hsi48': 'clock::hsi48',
}
sysclk = get_option('sysclk_source')
if sysclk == 'reset'
    sysclk_type = 'clock::reset'
elif sysclk == 'pll'
    pll_args = [oscillators[get_option('pll_source')]]
    foreach k : ['m', 'n', 'p', 'q', 'r']
        if get_option('pll_' + k) != 0
            pll_args += 'clock::@0@<@1@>'.format(k, get_option('pll_' + k))
        endif
    endforeach
    sysclk_type = 'clock::pll<' + ', '.join(pll_args) + '>'
else
    sysclk_type = oscillators[sysclk]
endif
tree_args = ['clock::@0@<"@1@">'.format(part['mcu_family'], part['mcu_line']), sysclk_type]
foreach k : ['ahb', 'apb1', 'apb2', 'apb3']
    if get_option(k + '_div') != 0
        tree_args += 'clock::@0@<@1@>'.format(k, get_option(k + '_div'))
    endif
endforeach

supply_values = {'default': 0, 'ldo': 1, 'direct-smps': 2}
if get_option('supply') != 'default'
    tree_args += 'clock::supply<@0@>'.format(supply_values[get_option('supply')])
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
    },
)
