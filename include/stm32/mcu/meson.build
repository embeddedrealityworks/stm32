# <stm32/mcu/<type>.hpp> for each peripheral type of the part, and <stm32/mcu/core.hpp>:
# include only what a file uses instead of everything in <stm32/mcu.hpp>.
foreach t : ioc['mcu_types'].split(',')
  configure_file(
    input: 'periph.hpp.in',
    output: t + '.hpp',
    configuration: {'HEADER': ioc['mcu_family'] / ioc['stm32_mcu'] / t + '.hpp'},
    )
endforeach

if ioc['mcu_core_header'] != ''
  configure_file(
    input: 'periph.hpp.in',
    output: 'core.hpp',
    configuration: {'HEADER': 'core' / ioc['mcu_core_header'] + '.hpp'},
    )
endif
