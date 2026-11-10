ut_sub = subproject('ut')
ut_dep = ut_sub.get_variable('boostut_dep')

# Compile-time tests: building them checks the write masks of the access
# types and of the overlay on real F103/F411 registers, and the word bus.
static_library(
    'access_test',
    'access.cpp',
    'access_f103.cpp',
    'access_f411.cpp',
    'bus.cpp',
    dependencies: stm32_dep,
)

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
