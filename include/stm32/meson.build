includes = []
foreach t : ioc['mcu_used_types'].split(',')
  includes += '#include <stm32/@0@/@1@/@2@.hpp>'.format(ioc['mcu_family'], ioc['stm32_mcu'], t)
endforeach
if ioc['mcu_core_header'] != ''
  includes += '#include <stm32/core/@0@.hpp>'.format(ioc['mcu_core_header'])
endif
if ioc['mcu_unmatched_ips'] != ''
  message('No header for .ioc peripherals @0@; include them yourself if needed'.format(ioc['mcu_unmatched_ips']))
endif

conf = configuration_data()
conf.set('MCU', ioc['stm32_mcu'])
conf.set('FAMILY', ioc['mcu_family'])
conf.set('INCLUDES', '\n'.join(includes))

configure_file(
  input: 'mcu.hpp.in',
  output: 'mcu.hpp',
  configuration: conf,
  )

subdir('mcu')
