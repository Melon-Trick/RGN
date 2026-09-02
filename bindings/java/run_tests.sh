#!/usr/bin/env bash
set -euo pipefail

binding_root="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
repository_root="$(cd "${binding_root}/../.." && pwd)"
output_root="${binding_root}/build/manual"
native_library="${BEYOND_THE_STARS_NATIVE_LIBRARY:-}"
abi_layout_tool="${BEYOND_THE_STARS_NATIVE_ABI_LAYOUT_TOOL:-}"
native_preset_root="${repository_root}/build/$(uname -s)/native-minimal/native"

native_library_name="libbeyond_the_stars_c.so"
if [[ "$(uname -s)" == "Darwin" ]]; then
    native_library_name="libbeyond_the_stars_c.dylib"
fi

if [[ -z "${native_library}" ]]; then
    for candidate in \
        "${native_preset_root}/${native_library_name}" \
        "${repository_root}/build/native-dev/native/${native_library_name}" \
        "${repository_root}/build/native-minimal/native/${native_library_name}"; do
        if [[ -f "${candidate}" ]]; then
            native_library="${candidate}"
            break
        fi
    done
fi

if [[ -z "${abi_layout_tool}" ]]; then
    for candidate in \
        "${native_preset_root}/tests/beyond-the-stars.java-abi-layout" \
        "${repository_root}/build/native-dev/native/tests/beyond-the-stars.java-abi-layout" \
        "${repository_root}/build/native-minimal/native/tests/beyond-the-stars.java-abi-layout"; do
        if [[ -f "${candidate}" ]]; then
            abi_layout_tool="${candidate}"
            break
        fi
    done
fi

if [[ -z "${native_library}" || -z "${abi_layout_tool}" ]]; then
    cmake --preset native-minimal
    cmake --build --preset native-minimal \
        --target beyond_the_stars_c beyond-the-stars.java-abi-layout --parallel
    native_library="${native_preset_root}/${native_library_name}"
    abi_layout_tool="${native_preset_root}/tests/beyond-the-stars.java-abi-layout"
fi

if [[ ! -f "${native_library}" ]]; then
    echo "BeyondTheStars native library was not found: ${native_library}" >&2
    exit 1
fi
if [[ ! -f "${abi_layout_tool}" ]]; then
    echo "BeyondTheStars native ABI layout tool was not found: ${abi_layout_tool}" >&2
    exit 1
fi

java_major="$(java -version 2>&1 | head -n 1 | sed -E 's/.*"([0-9]+).*/\1/')"
if (( java_major < 25 )); then
    echo "JDK 25 or newer is required; detected Java ${java_major}." >&2
    exit 1
fi

rm -rf -- "${output_root}"
mkdir -p "${output_root}/main" "${output_root}/test"
main_sources=()
while IFS= read -r source; do
    main_sources+=("${source}")
done < <(find "${binding_root}/src/main/java" -name '*.java' -type f | sort)
test_sources=()
while IFS= read -r source; do
    test_sources+=("${source}")
done < <(find "${binding_root}/src/test/java" -name '*.java' -type f | sort)
javac --release 25 -Xlint:all -Werror -d "${output_root}/main" "${main_sources[@]}"
javac --release 25 -Xlint:all -Werror -cp "${output_root}/main" \
    -d "${output_root}/test" "${test_sources[@]}"
java --enable-native-access=ALL-UNNAMED \
    -Dbeyondthestars.native.library="${native_library}" \
    -Dbeyondthestars.native.abi.layout.tool="${abi_layout_tool}" \
    -cp "${output_root}/main:${output_root}/test" \
    fr.vriege.beyondthestar.JavaBindingTestSuite
