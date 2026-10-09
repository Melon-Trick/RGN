#!/usr/bin/env bash
set -eu
root=/mnt/c/Users/riege/Documents/perso/MelonTrick/BeyondTheStars
report=/tmp/rgn-cbs-generalization-20261009
mkdir -p "$report"
clang++-22 --version > "$report/compiler.log"
clang++-22 -std=c++20 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer \
    -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror \
    -I"$root/native/tests" -I"$root/native/include" -I"$root/native/internal" \
    "$root/build/cbs-generalization-20261009/cache_probe.cpp" \
    -o "$report/cache-probe" > "$report/build.log" 2>&1
ASAN_OPTIONS=detect_leaks=1 "$report/cache-probe" > "$report/run.log" 2>&1
mkdir -p "$root/build/cbs-generalization-20261009/sanitizers"
cp "$report/compiler.log" "$report/build.log" "$report/run.log" \
    "$root/build/cbs-generalization-20261009/sanitizers/"
cat "$report/run.log"
