ut_sub = subproject('ut')
ut_dep = ut_sub.get_variable('boostut_dep')

executable('smoke', 'smoke.cpp', dependencies: stm32_dep, name_suffix: 'elf')



test('svd2groov', python3, args: files('svd2groov_test.py'))
