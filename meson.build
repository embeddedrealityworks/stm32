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
# docs/usage.adoc.
mcu = meson.get_external_property('stm32_mcu', '')
if mcu == ''
    error('Set stm32_mcu in a cross file [properties], e.g. stm32_mcu = \'STM32F411RETx\'')
endif

python3 = import('python').find_installation('python3') # tests only
fs = import('fs')

# Part number -> family and line: STM32F411RETx -> f4, f411; STM32WBA55CGUx -> wba, wba55.
name = mcu.to_lower()
family = name.substring(5, 7)
flen = 2 # meson strings have no length()
foreach f, l : {'wba': 3, 'wb': 2, 'wl': 2, 'gb': 2}
    if flen == 2 and family == name.substring(5, 7) and name.startswith('stm32' + f)
        family = f
        flen = l
    endif
endforeach
line = name.substring(5, 7 + flen)

# Only this family's headers are reachable: families/<family>/include joins the
# include path (registers, peripherals, device headers and its clock tree).
family_dir = 'families' / family / 'include'
if not fs.is_dir(family_dir)
    error('No families/' + family + '/ for ' + mcu + ' (stm32_mcu)')
endif

# The family header <family_dir>/stm32/stm32<family>.hpp covers every line;
# its "// lines:" comment names them. A line's stem may have an 'x' covering
# lines that share registers (f030 -> f0x0, h735 -> h73x); dual-core parts take
# the main core. The header picks the line from config::stm32_mcu.
family_header = family_dir / 'stm32' / 'stm32' + family + '.hpp'
lines = []
foreach l : fs.read(family_header).split('\n')
    if l.startswith('// lines: ')
        lines = l.substring(10).split(' ')
    endif
endforeach
candidates = [
    line,
    line.substring(0, -2) + 'x' + line.substring(-1),
    line.substring(0, -1) + 'x',
    line.substring(0, -1),
    name.substring(5), # GBK1CBT6
]
stem = ''
foreach c : candidates
    foreach core : ['', '_cm7', '_cm4', '_cm0p']
        if stem == '' and 'stm32' + c + core in lines
            stem = 'stm32' + c + core
        endif
    endforeach
endforeach
if stem == ''
    error('No line of ' + family_header + ' for ' + mcu + ' (stm32_mcu)')
endif

part = {
    'mcu_name': mcu.to_upper(),
    'mcu_family': family,
    'mcu_line': line,
    'stm32_mcu': stem,
    # Instances that become real groups besides the always-on ones; expanded
    # (can -> can1, can2) and checked by the family header.
    'peripherals': ','.join(meson.get_external_property('stm32_peripherals', [])),
}

# conc/atomic.hpp includes this header at its end, so the Armv6-M atomic policy
# reaches every TU using atomics. Also on stm32_dep, for code outside this project.
atomic_cfg = ['-DATOMIC_CFG="stm32/common/atomic.hpp"']
add_project_arguments(atomic_cfg, language: 'cpp')

# GCC flags lambdas inside stdx's header-defined types (a GCC-only warning).
gcc_args = meson.get_compiler('cpp').get_id() == 'gcc' ? ['-Wno-subobject-linkage'] : []
add_project_arguments(gcc_args, language: 'cpp')

subdir('include/stm32')

inc = include_directories('include', family_dir)

stm32_dep = declare_dependency(
    include_directories: inc,
    dependencies: [groov_dep],
    compile_args: atomic_cfg + gcc_args,
    # meson applies these only when compiling; clang picks the runtime variant from them at link.
    link_args: (get_option('cpp_eh') == 'none' ? ['-fno-exceptions'] : []) + (
        get_option('cpp_rtti') ? [] : ['-fno-rtti']
    ),
)

if get_option('build-tests')
    subdir('tests')
endif
if not meson.is_subproject()
    subdir('docs')
endif
