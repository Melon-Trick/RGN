#!/usr/bin/env bash
set -euo pipefail

repository_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
build_directory="${1:-${repository_root}/build/lab}"
output_directory="${2:-${repository_root}/test/benchmarks/results}"
native_build_directory="${3:-${repository_root}/build/benchmarks}"
executable="${build_directory}/test/benchmarks/beyond-the-stars.avoidance-benchmarks"

mkdir -p "${output_directory}"
"${executable}" \
  --catalog "${repository_root}/test/benchmarks/catalogs/avoidance_smoke.json" \
  --output "${output_directory}/avoidance_smoke.json"
"${executable}" \
  --catalog "${repository_root}/test/benchmarks/catalogs/avoidance_stress.json" \
  --output "${output_directory}/avoidance_stress.json"

cmake -S "${repository_root}" -B "${native_build_directory}" \
  -DCMAKE_BUILD_TYPE=Release \
  -DBEYONDTHESTARS_NATIVE_BUILD_BENCHMARKS=ON \
  -DBEYONDTHESTARS_NATIVE_BUILD_TESTS=OFF \
  -DBEYONDTHESTARS_NATIVE_BUILD_TOOLS=OFF \
  -DBEYONDTHESTARS_NATIVE_INSTALL=OFF
cmake --build "${native_build_directory}" --parallel

native_output="${output_directory}/native"
mkdir -p "${native_output}"
benchmarks=(
  clearance
  registry-pipeline
  navigation-pipeline
  kinematic-pathfinding
  runtime-scalability
  world-state
  snapshot-cow
  production-runtime
  volume-query
  surface-navigation
  multi-domain
  trajectory
  advanced-runtime
)
for benchmark in "${benchmarks[@]}"; do
  "${native_build_directory}/native/benchmarks/beyond-the-stars.${benchmark}-benchmark" \
    > "${native_output}/${benchmark}.txt"
done
