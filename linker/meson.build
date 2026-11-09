ld_config = configuration_data()
ld_config.set('flash_origin', ioc['flash_origin'])
ld_config.set('flash_kb', ioc['flash_kb'])
ld_config.set('ram_origin', ioc['ram_origin'])
ld_config.set('ram_kb', ioc['ram_kb'])
ld_config.set('stack_size', ioc['stack_size'])

ld_script = configure_file(
    input: 'stm32.ld.in',
    output: 'stm32.ld',
    configuration: ld_config,
)
