#!/usr/bin/env bash
set -eu
root=/mnt/c/Users/riege/Documents/perso/MelonTrick/BeyondTheStars
report=/tmp/rgn-grid-support-20261010
mkdir -p "$report"
clang++-22 --version > "$report/compiler.log"
for source in planning/search/search_context planning/search/navigation_a_star planning/search/navigation_theta_star planning/search/navigation_lazy_theta_star planning/search/dijkstra navigation/providers/volume_routing_edges; do
    object=$(basename "$source")
    clang++-22 -std=c++20 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer \
      -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror \
      -I"$root/native/include" -I"$root/native/internal" \
      -c "$root/native/src/$source.cpp" -o "$report/$object.o" >> "$report/build.log" 2>&1
done
clang++-22 -std=c++20 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer \
    -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror \
    -I"$root/native/include" -I"$root/native/internal" \
    "$root/native/tests/grid_neighbour_support_tests.cpp" "$report"/*.o \
    "$root/build/Linux/editor-headless/native/librgn_native.a" -pthread -ldl \
    -o "$report/grid-support" >> "$report/build.log" 2>&1
ASAN_OPTIONS=detect_leaks=1 "$report/grid-support" > "$report/run.log" 2>&1
mkdir -p "$root/build/cbs-volume-diagnostics-20261009/sanitizers"
cp "$report/compiler.log" "$report/build.log" "$report/run.log" \
    "$root/build/cbs-volume-diagnostics-20261009/sanitizers/"
cat "$report/run.log"
