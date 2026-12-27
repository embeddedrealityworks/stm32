conf = configuration_data()
conf.set('FAMILY', part['mcu_family'])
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
    'pll2_m': 0,    # PLL2, PLL3 (see docs/usage.adoc): on when their n is set, from pll_source
    'pll2_n': 0,
    'pll2_p': 0,
    'pll2_q': 0,
    'pll2_r': 0,
    'pll3_m': 0,
    'pll3_n': 0,
    'pll3_p': 0,
    'pll3_q': 0,
    'pll3_r': 0,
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

foreach x : ['pll2', 'pll3']
    if clk[x + '_n'] != 0
        x_args = [oscillators[clk['pll_source']]]
        foreach k : ['m', 'n', 'p', 'q', 'r']
            if clk[x + '_' + k] != 0
                x_args += 'clock::@0@<@1@>'.format(k, clk[x + '_' + k])
            endif
        endforeach
        tree_args += 'clock::@0@<@1@>'.format(x, ', '.join(x_args))
    endif
endforeach

# Kernel clocks, 'peripheral=source': see <stm32/clock/kernel.hpp>.
foreach k : meson.get_external_property('stm32_kernel_clocks', [])
    pair = k.split('=')
    if pair.length() != 2
        error('stm32_kernel_clocks takes \'peripheral=source\', not \'' + k + '\'')
    endif
    tree_args += 'clock::kernel<"@0@", clock::source::@1@>'.format(pair[0].strip(), pair[1].strip())
endforeach

supply_values = {'default': 0, 'ldo': 1, 'direct-smps': 2}
if clk['supply'] != 'default'
    tree_args += 'clock::supply<@0@>'.format(supply_values[clk['supply']])
endif

configure_file(
    input: 'clock.hpp.in',
    output: 'clock.hpp',
    configuration: {
        'FAMILY': part['mcu_family'],
        'TREE': 'clock::tree<' + ', '.join(tree_args) + '>',
        'SYSCLK_CHECK': clk['sysclk_hz'] == 0 ? '' : (
            'static_assert(clocks::sysclk_hz == @0@u, "clock: SYSCLK differs from stm32_sysclk_hz (a clock setting missing from the board file?)");'.format(
                clk['sysclk_hz'],
            )
        ),
    },
)
