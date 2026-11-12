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

# Every core header, whatever the configured part's core.
foreach core : ['cm0', 'cm0p', 'cm3', 'cm4', 'cm7', 'cm33', 'cm55']
    static_library(
        'core_test_' + core,
        'core.cpp',
        cpp_args: ['-DCORE_HEADER=<stm32/core/' + core + '.hpp>', '-DCORE_' + core],
        dependencies: stm32_dep,
    )
endforeach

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
exe_irq = executable('blinky_irq', 'blinky_irq.cpp', dependencies: stm32_dep, name_suffix: 'elf')
custom_target('blinky_irq.bin',
    input: exe_irq,
    output: 'blinky_irq.bin',
    command: [objcopy, '-O', 'binary', '@INPUT@', '@OUTPUT@'],
    build_by_default: true,
    )
endif



test('svd2groov', python3, args: files('svd2groov_test.py'))
test('ioc-parse', python3, args: files('ioc_parse_test.py'))
