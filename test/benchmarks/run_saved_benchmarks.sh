#!/usr/bin/env bash
set -euo pipefail

repository_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
build_directory="${1:-${repository_root}/build/lab}"
output_directory="${2:-${repository_root}/test/benchmarks/results}"
native_build_directory="${3:-${repository_root}/build/benchmarks}"
executable="${build_directory}/test/benchmarks/beyond-the-stars.avoidance-benchmarks"

mkdir -p "${output_directory}"
for catalog in "${repository_root}/test/benchmarks/catalogs/"*.json; do
  suite="$(basename "${catalog}" .json)"
  "${executable}" \
    --catalog "${catalog}" \
    --output "${output_directory}/${suite}.json"
done

cmake -S "${repository_root}" -B "${native_build_directory}" \
  -DCMAKE_BUILD_TYPE=Release \
  -DBEYONDTHESTARS_NATIVE_BUILD_BENCHMARKS=ON \
  -DBEYONDTHESTARS_NATIVE_BUILD_TESTS=OFF \
  -DBEYONDTHESTARS_NATIVE_BUILD_TOOLS=OFF \
  -DBEYONDTHESTARS_NATIVE_INSTALL=OFF
cmake --build "${native_build_directory}" --parallel

native_output="${output_directory}/native"
mkdir -p "${native_output}"
while IFS= read -r source; do
  benchmark="${source%_benchmark.cpp}"
  benchmark="${benchmark//_/-}"
  "${native_build_directory}/native/benchmarks/beyond-the-stars.${benchmark}-benchmark" \
    > "${native_output}/${benchmark}.txt"
done < <(
  find "${repository_root}/native/benchmarks" -maxdepth 1 -type f \
    -name '*_benchmark.cpp' -printf '%f\n' | sort
)
