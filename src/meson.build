stm32_src = files(
    'startup.cpp',
    ioc['mcu_family'] / ioc['stm32_mcu'] / 'irq_vector.cpp',
)

# Clock tree from the .ioc, one file per family.
stm32_src += files(ioc['mcu_family'] / 'clockconfig.cpp')
