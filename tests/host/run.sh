#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Host tests of the runtime's portable parts (firmware/rt), built natively.
#   tests/host/run.sh
set -uo pipefail
root=$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)
out=$root/build/host-tests
mkdir -p "$out"
cc=${CC:-cc}
fail=0
"$cc" -std=gnu11 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined \
    -I"$root/tests/host/include" -I"$root/firmware/rt" \
    "$root/tests/host/ramfs_test.c" "$root/firmware/rt/ramfs.c" -o "$out/ramfs_test" &&
    "$out/ramfs_test" || fail=1
exit $fail
