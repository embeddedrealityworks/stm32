conf = configuration_data()
conf.set('MCU', ioc['stm32_mcu'])
conf.set('FAMILY', ioc['mcu_family'])

configure_file(
    input: 'mcu.hpp.in',
    output: 'mcu.hpp',
    configuration: conf,
)

# <stm32/config.hpp>: every ioc-parse.py value as an inline constexpr. Decimal and
# hex numbers become unsigned literals, everything else a std::string_view.
config_lines = []
foreach key, value : ioc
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
if ioc['unmatched_ips'] != ''
    message(
        'No instance for .ioc peripherals @0@; they are not instantiated'.format(
            ioc['unmatched_ips'],
        ),
    )
endif
