#!/usr/bin/env bash
# Builds tests/c/driver.c against a C Sonic checkout and runs it on the inputs the Rust
# test matrix generates.
#   check-c-golden.sh <fork checkout>               output must equal tests/sonic_golden.tsv
#   check-c-golden.sh --upstream <upstream checkout> divergence from the goldens must stay
#                                                    within scripts/check_upstream.py's bounds
# With `cargo test` passing, the first mode proves the Rust port equals the fork.
set -euo pipefail

mode=golden
if [ "${1:-}" = "--upstream" ]; then
  mode=upstream
  shift
fi
sonic_dir="${1:?usage: scripts/check-c-golden.sh [--upstream] <sonic-checkout>}"
sonic_dir="$(cd "$sonic_dir" && pwd)"
cd "$(git rev-parse --show-toplevel)"

for f in sonic.c sonic.h; do
  if [ ! -f "$sonic_dir/$f" ]; then
    echo "::error::$sonic_dir/$f not found" >&2
    exit 1
  fi
done

work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT

LIBSONIC_DUMP="$work/inputs.bin" cargo test --locked --test sonic_parity dump_inputs -- --ignored
cc -O2 -Wall -ffp-contract=off -o "$work/driver" tests/c/driver.c "$sonic_dir/sonic.c" -I "$sonic_dir" -lm
driver_args=("$work/inputs.bin")
if [ "$mode" = upstream ]; then
  driver_args+=(--clamp)
fi
"$work/driver" "${driver_args[@]}" >"$work/c.tsv"

if [ "$mode" = upstream ]; then
  python3 -I scripts/check_upstream.py tests/sonic_golden.tsv "$work/c.tsv"
  exit $?
fi

if diff -u tests/sonic_golden.tsv "$work/c.tsv" >"$work/diff.txt"; then
  echo "C Sonic and sonic_golden.tsv agree on $(wc -l <"$work/c.tsv") cases"
else
  head -n 40 "$work/diff.txt"
  echo "::error::C Sonic output differs from tests/sonic_golden.tsv" >&2
  exit 1
fi
