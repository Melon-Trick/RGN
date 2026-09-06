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
manifest="${native_build_directory}/native/benchmarks/benchmark-manifest-Release.txt"
if [[ ! -f "${manifest}" ]]; then
  echo "Native benchmark manifest is missing: ${manifest}" >&2
  exit 1
fi
while IFS='|' read -r benchmark benchmark_executable; do
  [[ -n "${benchmark}" ]] || continue
  if [[ ! -x "${benchmark_executable}" ]]; then
    echo "Native benchmark executable is missing: ${benchmark_executable}" >&2
    exit 1
  fi
  result="${native_output}/${benchmark}.txt"
  baseline="${repository_root}/test/benchmarks/baselines/native/${benchmark}.txt"
  if [[ ! -f "${baseline}" ]]; then
    echo "Reviewed native benchmark baseline is missing: ${baseline}" >&2
    exit 1
  fi
  # Keep persisted runs and CTest on the same correctness/performance contract, including inequalities.
  cmake \
    "-DBTS_BENCHMARK_EXECUTABLE=${benchmark_executable}" \
    "-DBTS_BENCHMARK_BASELINE=${baseline}" \
    "-DBTS_BENCHMARK_OUTPUT_FILE=${result}" \
    -P "${repository_root}/native/benchmarks/run_benchmark_contract.cmake"
done < "${manifest}"
