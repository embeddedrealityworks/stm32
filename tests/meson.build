ut_sub = subproject('ut')
ut_dep = ut_sub.get_variable('boostut_dep')

# Compile-time tests: building them checks the write masks of the access
# types and of the overlay on real F103/F411 registers, and the word bus.
# access_f103/f411 need their family's headers, so each builds for its family
# only (CI builds both boards).
static_library(
    'access_test',
    'access.cpp',
    'bus.cpp',
    {'f1': ['access_f103.cpp'], 'f4': ['access_f411.cpp']}.get(part['mcu_family'], []),
    dependencies: stm32_dep,
)

# Every core header, whatever the configured part's core.
foreach core : ['cm0', 'cm0p', 'cm3', 'cm4', 'cm7', 'cm33', 'cm55']
    static_library(
        'core_test_' + core,
        'core.cpp',
        cpp_args: ['-DCORE_HEADER=<stm32/core/' + core + '.hpp>', '-DCORE_NAME=' + core, '-DCORE_' + core],
        dependencies: stm32_dep,
    )
endforeach

# Compile checks only: linking needs a linker script, which stm32hal provides.
static_library('smoke', 'smoke.cpp', dependencies: stm32_dep)
# The family header's line and instance selection (common/instances.hpp).
static_library('family', 'family.cpp', dependencies: stm32_dep)

# shortcut: blinky knows the F1 and F4 RCC/GPIO only, add families as boards need them.
if part['mcu_family'] in ['f1', 'f4']
    static_library('blinky', 'blinky.cpp', dependencies: stm32_dep)
    static_library('blinky_irq', 'blinky_irq.cpp', dependencies: stm32_dep)
endif

# Host unit tests: the native compiler, mock peripherals instead of the bus
# (host/mock_bus.hpp, force-included so it comes before every groov header),
# and the clock tree's apply().
if add_languages('cpp', native: true, required: get_option('host-tests'))
    host_test = executable(
        'host_test',
        'host/host_test.cpp',
        include_directories: inc,
        dependencies: [groov_dep, ut_dep],
        cpp_args: [
            '-include', meson.current_source_dir() / 'host' / 'mock_bus.hpp',
            # The deps are set up for the target: conc's freestanding switch
            # would hide its <mutex> policy, and stdx picks its clang flag by
            # the cross compiler.
            '-USIMULATE_FREESTANDING',
            '-Wno-missing-braces',
            # Meson's debug libstdc++ checks make groov's always-formatted
            # STATIC_ASSERT messages (30k+ chars on F4 RCC) hit clang's
            # constexpr step limit.
            '-U_GLIBCXX_ASSERTIONS',
        ] + meson.get_compiler('cpp', native: true).get_supported_arguments(
            # GCC: groov::test's bus map (stdx::type_map) has a lambda base,
            # flagged when instantiated in a header (mock_bus.hpp).
            '-Wno-subobject-linkage',
        ),
        override_options: ['b_lto=false', 'cpp_std=c++23'],
        native: true,
    )
    test('host', host_test)
endif

test('svd2groov', python3, args: files('svd2groov_test.py'))
