#!/usr/bin/env bash
# Runs clang-tidy on every project TU of a meson build (target and host), with
# ATfE's include paths given directly: clang-tidy cannot read the target TUs'
# --sysroot multilib.yaml when its version differs from ATfE's.
#   scripts/clang-tidy.sh <builddir> <atfe dir> [clang-tidy args...]
# Exits 1 when clang-tidy fails on any TU.
set -euo pipefail
build=$1 tc=$2
shift 2
tidy=${CLANG_TIDY:-clang-tidy}

mapfile -t sys < <(echo | "$tc/bin/clang++" --target=arm-none-eabi \
  --sysroot="$tc/lib/clang-runtimes" -mcpu=cortex-m4 -mfloat-abi=soft -xc++ -E -v - 2>&1 |
  sed -n '/search starts here/,/End of search list/p' | grep '^ ' |
  sed 's/^ */--extra-arg=-isystem/')
# meson gives the files relative to the build directory.
mapfile -t files < <(python3 -c "import json, os, sys
print('\n'.join(sorted({os.path.normpath(os.path.join(e['directory'], e['file']))
                        for e in json.load(open(sys.argv[1]))
                        if '/subprojects/' not in e['file']})))" "$build/compile_commands.json")
[ ${#files[@]} -gt 0 ] || { echo "clang-tidy.sh: no files in $build" >&2; exit 1; }

status=0
for f in "${files[@]}"; do
  extra=()
  case "$f" in
    */tests/host/*) ;; # native TU
    *) extra=(--extra-arg=--sysroot=/nonexistent --extra-arg=-nostdinc "${sys[@]}") ;;
  esac
  "$tidy" -p "$build" --quiet "${extra[@]}" "$@" "$f" || status=1
done
exit $status
