ut_sub = subproject('ut')
ut_dep = ut_sub.get_variable('boostut_dep')

# Compile-time test: building it checks the access types' write masks.
static_library('access_test', 'access.cpp', dependencies: stm32_dep)

executable('smoke', 'smoke.cpp', dependencies: stm32_dep, name_suffix: 'elf')

# shortcut: blinky knows the F1 and F4 RCC/GPIO only, add families as boards need them.
if ioc['mcu_family'] in ['f1', 'f4']
exe = executable('blinky', 'blinky.cpp', dependencies: stm32_dep, name_suffix: 'elf')
objcopy = find_program('objcopy', required: true)
bin = custom_target('blinky.bin',
    input: exe,
    output: 'blinky.bin',
    command: [objcopy, '-O', 'binary', '@INPUT@', '@OUTPUT@'],
    build_by_default: true,
    )
endif



test('svd2groov', python3, args: files('svd2groov_test.py'))
test('ioc-parse', python3, args: files('ioc_parse_test.py'))
