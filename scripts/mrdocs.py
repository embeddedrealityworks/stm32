#!/usr/bin/env python3
"""Generate the API reference with MrDocs: mrdocs.py <builddir> <outdir>.

Reads the command of docs/reference.cpp from <builddir>/compile_commands.json
and drops the target flags. MrDocs' clang parses for the host with its bundled
libc++, because it can't read ATfE's multilib.yaml and its libc++ has no thread
API for arm-none-eabi. The headers don't depend on the target.
"""

import json
import os
import shlex
import subprocess
import sys
import tempfile

TARGET_FLAGS = ('--sysroot', '--target', '-mcpu', '-mfpu', '-mfloat-abi', '-mthumb', '-flto')


def main(builddir, outdir):
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    with open(os.path.join(builddir, 'compile_commands.json')) as f:
        entries = [e for e in json.load(f) if e['file'].endswith('docs/reference.cpp')]
    if not entries:
        sys.exit(f'mrdocs.py: no docs/reference.cpp in {builddir}/compile_commands.json')
    entry = entries[0]
    args = [a for a in shlex.split(entry['command']) if not a.startswith(TARGET_FLAGS)]
    args[0] = 'clang++'
    # Relative -I paths make MrDocs spell headers from the build dir (<include/stm32/...>).
    args = ['-I' + os.path.normpath(os.path.join(entry['directory'], a[2:])) if a.startswith('-I') else a
            for a in args]
    with tempfile.TemporaryDirectory() as tmp:
        with open(os.path.join(tmp, 'compile_commands.json'), 'w') as f:
            json.dump([dict(entry, command=shlex.join(args))], f)
        return subprocess.call([
            'mrdocs',
            '--config=' + os.path.join(root, 'docs', 'mrdocs.yml'),
            '--compilation-database=' + os.path.join(tmp, 'compile_commands.json'),
            '--output=' + os.path.abspath(outdir),
            # config.hpp, mcu.hpp and clock.hpp are generated into the build dir.
            '--input=' + os.path.join(root, 'include', 'stm32'),
            '--input=' + os.path.join(os.path.abspath(builddir), 'include', 'stm32'),
        ])


if __name__ == '__main__':
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    sys.exit(main(*sys.argv[1:]))
