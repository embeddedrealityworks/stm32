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

# Header <family_dir>/stm32/<family>/<stem>.hpp. A stem names a line, an 'x' covering
# lines that share registers (f030 -> f0x0, h735 -> h73x); dual-core parts take
# the main core.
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
        if stem == '' and fs.is_file(family_dir / 'stm32' / family / 'stm32' + c + core + '.hpp')
            stem = 'stm32' + c + core
        endif
    endforeach
endforeach
if stem == ''
    error('No header under ' + family_dir / 'stm32' / family + '/ for ' + mcu + ' (stm32_mcu)')
endif

# Instances the aggregate instantiates (config::instances): GPIO ports, the
# clock groups, the debug unit (dbg or dbgmcu, for SWO) and the ADC common
# block (adc_common or c_adc: F2/F4 ADC prescaler; adc1_2: F3 ADC clock) always, the
# stm32_peripherals names, and their secure aliases (_s).
# A name the part lacks takes what it stands for: can -> can1, can2 (numberless),
# otg_fs -> otg_fs_device, otg_fs_global... (split).
names = []
foreach l : fs.read(family_dir / 'stm32' / family / stem + '.hpp').split('\n')
    if l.startswith('inline constexpr auto ')
        names += l.split(' ')[3]
    endif
endforeach
used = []
foreach n : names
    if (n.startswith('gpio') and n.substring(4) != '' and n.substring(5) == '') or n in ['rcc', 'flash', 'pwr', 'flash_ctrl', 'pwrc', 'dbg', 'dbgmcu', 'adc_common', 'c_adc', 'adc1_2', 'adc12_common', 'adc123_common', 'adcc', 'adc12']
        used += n
    endif
endforeach
foreach w : meson.get_external_property('stm32_peripherals', [])
    found = w in names ? [w] : []
    if found.length() == 0
        foreach n : names
            rest = '-'
            if n.startswith(w)
                pieces = n.split(w)
                rest = w.join(pieces.slice(1, pieces.length()))
            endif
            # tim1 must not take tim15
            rest = w.strip('0123456789') == w ? rest.strip('0123456789') : rest
            if rest == '' or (rest.startswith('_') and rest not in ['_s', '_ns'])
                found += n
            endif
        endforeach
    endif
    if found.length() == 0
        error(stem + '.hpp has no instance ' + w + ' (stm32_peripherals)')
    endif
    used += found
endforeach
foreach n : used
    if n + '_s' in names
        used += n + '_s'
    endif
endforeach

part = {
    'mcu_name': mcu.to_upper(),
    'mcu_family': family,
    'mcu_line': line,
    'stm32_mcu': stem,
    'instances': ','.join(used),
    'names': ','.join(names), # every instance the part has, enabled or not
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
