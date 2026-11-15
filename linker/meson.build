# Each setting from its option, or from the part when the option is 0 or ''.
ld_config = configuration_data()
foreach key : ['flash_origin', 'flash_kb', 'ram_origin', 'ram_kb']
    value = '@0@'.format(get_option(key))
    ld_config.set(key, value in ['', '0'] ? part[key] : value)
endforeach
ld_config.set('stack_size', get_option('stack_size'))

ld_script = configure_file(
    input: 'stm32.ld.in',
    output: 'stm32.ld',
    configuration: ld_config,
)
