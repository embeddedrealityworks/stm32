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
mapfile -t files < <(python3 -c "import json, sys
print('\n'.join(sorted({e['file'] for e in json.load(open(sys.argv[1]))
                        if '/subprojects/' not in e['file']})))" "$build/compile_commands.json")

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
