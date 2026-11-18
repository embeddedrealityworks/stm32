project(
    'stm32',
    'cpp',
    version: '0.1.0',
    default_options: [
        'cpp_std=c++23',
        'buildtype=minsize',
        'debug=false',
        'warning_level=3',
        'cpp_eh=none',
        'cpp_rtti=false',
        'strip=true',
        'optimization=s',
        'b_lto=true',
        'werror=true',
        'default_library=static',
    ],
    meson_version: '>=1.10',
)

# bail early if we're not cross compiling

if not meson.is_cross_build()
    error('This project is intended to be cross compiled for STM32 targets.')
endif

groov_sub = subproject('generic-register-operation-optimizer')
groov_dep = groov_sub.get_variable('groov_dep')

# Settings come from [properties] in a machine file, all named stm32_*; see
# docs/usage.adoc. scripts/ioc2cross.py writes one from a CubeMX .ioc.
mcu = meson.get_external_property('stm32_mcu', '')
if mcu == ''
    error('Set stm32_mcu in a cross file [properties], e.g. stm32_mcu = \'STM32F411RETx\'')
endif

python3 = import('python').find_installation('python3')

# Header, core, FPU, memory and instances for the part.
part = {}
part_kv = run_command(
    python3,
    files('scripts/part-info.py'),
    mcu,
    ','.join(meson.get_external_property('stm32_peripherals', [])),
    check: false,
)
if part_kv.returncode() != 0
    error(part_kv.stderr().strip())
endif
foreach line : part_kv.stdout().split('\n')
    if line == ''
        continue
    endif
    kv = line.split('=')
    part += {kv[0]: '='.join(kv.slice(1, kv.length()))}
endforeach

# CPU flags come from the part. They also go on stm32_dep, because a subproject
# may not use add_global_arguments.
mcu_args = ['-mcpu=' + part['mcu_core']]
if part['mcu_fpu'] == 'none'
    mcu_args += '-mfloat-abi=soft'
elif part['mcu_fpu'] == 'auto'
    mcu_args += '-mfloat-abi=hard'    # the FPU -mcpu implies
else
    mcu_args += ['-mfpu=' + part['mcu_fpu'], '-mfloat-abi=hard']
endif
add_project_arguments(mcu_args, language: 'cpp')

# conc/atomic.hpp includes this header at its end, so the Armv6-M atomic policy
# reaches every TU using atomics. Also on stm32_dep, for code outside this project.
atomic_cfg = ['-DATOMIC_CFG="stm32/common/atomic.hpp"']
add_project_arguments(atomic_cfg, language: 'cpp')

# GCC flags lambdas inside stdx's header-defined types (a GCC-only warning).
gcc_args = meson.get_compiler('cpp').get_id() == 'gcc' ? ['-Wno-subobject-linkage'] : []
add_project_arguments(gcc_args, language: 'cpp')
add_project_link_arguments(mcu_args, language: 'cpp')

subdir('include/stm32')
subdir('linker')
subdir('src')

inc = include_directories('include')

stm32_lib = library(
    'stm32_lib',
    stm32_src,
    include_directories: inc,
    dependencies: groov_dep,
)

stm32_dep = declare_dependency(
    include_directories: inc,
    dependencies: [groov_dep],
    link_with: stm32_lib,
    compile_args: mcu_args + atomic_cfg + gcc_args,
    link_args: ['-T', ld_script.full_path()] + mcu_args
    # meson applies these only when compiling; clang picks the runtime variant from them at link.
+ (get_option('cpp_eh') == 'none' ? ['-fno-exceptions'] : []) + (
        get_option('cpp_rtti') ? [] : ['-fno-rtti']
    ),
)

if get_option('build-tests')
    subdir('tests')
endif
if not meson.is_subproject()
    subdir('docs')
endif
