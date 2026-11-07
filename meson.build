project('stm32',
  'cpp',
  version: '0.1.0',
  default_options: [
    'cpp_std=c++23',
    ],
  meson_version: '>=1.10')

# bail early if we're not cross compiling

if not meson.is_cross_build()
  error('This project is intended to be cross compiled for STM32 targets.')
endif

fs = import('fs')

groov_sub = subproject('generic-register-operation-optimizer')
groov_dep = groov_sub.get_variable('groov_dep')

ioc_file = get_option('ioc')
if not fs.is_absolute(ioc_file)
  error('The path to the .ioc file must be absolute. :' + ioc_file)
endif
if not fs.is_file(ioc_file)
  error('The .ioc file does not exist. :' + ioc_file)
endif

python3 = import('python').find_installation('python3')

ioc_parse = files('scripts/ioc_parse.py')
fs.read(ioc_file)

ioc = {}
ioc_kv = run_command(python3, ioc_parse, '--format', 'kv', ioc_file, check: true)
foreach line : ioc_kv.stdout().split('\n')
  if line == ''
    continue
  endif
  kv = line.split('=')
  ioc += {kv[0]: '='.joint(kv.slice(1, kv.length()))}
endforeach

ioc_conf = configuration_data(ioc)

subdir('include/stm32')
subdir('linker')
subdir('src')

inc = include_directories('include')

stm32_lib = static_library(
  'stm32_lib',
  stm32_src,
  )

stm32_dep = declare_dependency(
  include_directories: inc,
  dependencies: [groov_dep],
  link_with: stm32_lib,
  link_args: ['-T', ld_script.full_path()],
  )

if get_option('build-tests')
  subdir('tests')
endif
if not meson.is_subproject()
  subdir('docs')
endif
