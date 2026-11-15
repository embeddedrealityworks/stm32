#!/bin/sh
# Builds and runs the host test (tests/host) for each clock sample in
# tests/data/clock/*.ini, or the ones named: scripts/clock-matrix.sh f4 l4
# Usage: scripts/clock-matrix.sh [-c cross-file] [name...]
set -eu
root=$(cd "$(dirname "$0")/.." && pwd)
cross="$root/tests/data/toolchain.txt"
if [ "${1:-}" = "-c" ]; then cross=$2; shift 2; fi
out=${CLOCK_MATRIX_DIR:-"$root/build-clock"}
mkdir -p "$out"
names=${*:-$(cd "$root/tests/data/clock" && ls *.ini | sed 's/\.ini$//')}
failed=""
for name in $names; do
  dir="$out/$name"
  if meson setup --wipe "$dir" --cross-file "$cross" \
       --cross-file "$root/tests/data/clock/$name.ini" >"$out/$name.log" 2>&1 ||
     meson setup "$dir" --cross-file "$cross" \
       --cross-file "$root/tests/data/clock/$name.ini" >"$out/$name.log" 2>&1; then
    if meson compile -C "$dir" -j "${CLOCK_MATRIX_JOBS:-1}" host_test >>"$out/$name.log" 2>&1 &&
       timeout 30 "$dir/tests/host_test" >>"$out/$name.log" 2>&1; then
      echo "ok   $name: $(grep '^sysclk' "$out/$name.log")"
      continue
    fi
  fi
  echo "FAIL $name (see $out/$name.log)"
  failed="$failed $name"
done
[ -z "$failed" ] || { echo "failed:$failed"; exit 1; }
