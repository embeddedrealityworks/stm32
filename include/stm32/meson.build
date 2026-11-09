conf = configuration_data()
conf.set('MCU', ioc['stm32_mcu'])
conf.set('FAMILY', ioc['mcu_family'])

configure_file(
  input: 'mcu.hpp.in',
  output: 'mcu.hpp',
  configuration: conf,
  )
