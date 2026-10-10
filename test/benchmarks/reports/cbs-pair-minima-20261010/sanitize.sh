set -eu
root=/mnt/c/Users/riege/Documents/perso/MelonTrick/BeyondTheStars
trial="$root/build/cbs-pair-minima-20261010"
destination=/tmp/rgn-cbs-pair-minima-20261010
mkdir -p "$destination"
clang++-22 --version > "$destination/compiler.txt"
clang++-22 -std=c++20 -O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror -I"$trial/include" -I"$root/native/internal" -I"$root/native/include" "$trial/observer_tests.cpp" -o "$destination/observer" > "$destination/observer-build.log" 2>&1
ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 "$destination/observer" > "$destination/observer-run.log" 2>&1
clang++-22 -std=c++20 -O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror -I"$trial/stronger-floor/include" -I"$root/native/internal" -I"$root/native/include" "$trial/stronger_floor_tests.cpp" -o "$destination/floor" > "$destination/floor-build.log" 2>&1
ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 "$destination/floor" > "$destination/floor-run.log" 2>&1
mkdir -p "$trial/sanitizers"
cp "$destination"/*.log "$destination/compiler.txt" "$trial/sanitizers/"
printf 'Targeted observer and private floor ASan/UBSan passed\n'
