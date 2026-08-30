#!/usr/bin/env bash
set -euo pipefail

binding_root="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
repository_root="$(cd "${binding_root}/../.." && pwd)"
output_root="${binding_root}/build/manual"
native_library="${BEYOND_THE_STARS_NATIVE_LIBRARY:-}"

if [[ -z "${native_library}" ]]; then
    for candidate in \
        "${repository_root}/build/native-dev/native/libbeyond_the_stars_c.so" \
        "${repository_root}/build/native-minimal/native/libbeyond_the_stars_c.so"; do
        if [[ -f "${candidate}" ]]; then
            native_library="${candidate}"
            break
        fi
    done
fi

if [[ -z "${native_library}" ]]; then
    cmake --preset native-minimal
    cmake --build --preset native-minimal --target beyond_the_stars_c --parallel
    native_library="${repository_root}/build/native-minimal/native/libbeyond_the_stars_c.so"
fi

if [[ ! -f "${native_library}" ]]; then
    echo "BeyondTheStars native library was not found: ${native_library}" >&2
    exit 1
fi

java_major="$(java -version 2>&1 | head -n 1 | sed -E 's/.*"([0-9]+).*/\1/')"
if (( java_major < 22 )); then
    echo "JDK 22 or newer is required; detected Java ${java_major}." >&2
    exit 1
fi

rm -rf -- "${output_root}"
mkdir -p "${output_root}/main" "${output_root}/test"
mapfile -t main_sources < <(find "${binding_root}/src/main/java" -name '*.java' -type f | sort)
mapfile -t test_sources < <(find "${binding_root}/src/test/java" -name '*.java' -type f | sort)
javac --release 22 -Xlint:all -Werror -d "${output_root}/main" "${main_sources[@]}"
javac --release 22 -Xlint:all -Werror -cp "${output_root}/main" \
    -d "${output_root}/test" "${test_sources[@]}"
java --enable-native-access=ALL-UNNAMED \
    -Dbeyondthestars.native.library="${native_library}" \
    -cp "${output_root}/main:${output_root}/test" \
    fr.vriege.beyondthestar.JavaBindingSmokeTest
