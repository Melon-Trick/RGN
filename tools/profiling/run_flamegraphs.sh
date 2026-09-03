#!/usr/bin/env bash
set -euo pipefail

readonly script_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
readonly repository_root="$(cd -- "${script_dir}/../.." && pwd)"
readonly profile_build="${repository_root}/build/native-profile"
readonly flamegraph_revision="d9fcc272b6a08c3e3e5b7919040f0ab5f8952d65"
readonly flamegraph_checkout="${repository_root}/build/profiling/tools/FlameGraph"

readonly -a benchmarks=(
    clearance
    registry-pipeline
    navigation-pipeline
    kinematic-pathfinding
    runtime-scalability
    world-state
    snapshot-cow
    production-runtime
    volume-query
    ground-navigation
    ground-streaming
    avoidance
    surface-navigation
    multi-domain
    trajectory
    advanced-runtime
)

selection="all"
repetitions=3
skip_build=false

usage() {
    echo "Usage: $0 [--benchmark NAME|all] [--repetitions N] [--skip-build] [--list]"
}

contains_benchmark() {
    local candidate="$1"
    local benchmark
    for benchmark in "${benchmarks[@]}"; do
        if [[ "${benchmark}" == "${candidate}" ]]; then
            return 0
        fi
    done
    return 1
}

resolve_perf() {
    if command -v perf >/dev/null 2>&1 && perf version >/dev/null 2>&1; then
        command -v perf
        return
    fi

    local candidate
    candidate="$(find -L /usr/lib/linux-tools -path '*/perf' -type f 2>/dev/null |
        sort -V | tail -n 1)"
    if [[ -n "${candidate}" && -x "${candidate}" ]]; then
        echo "${candidate}"
        return
    fi

    echo "perf is required. On Ubuntu/WSL: sudo apt-get install linux-tools-generic" >&2
    return 1
}

while (($# > 0)); do
    case "$1" in
        --benchmark)
            [[ $# -ge 2 ]] || { usage >&2; exit 2; }
            selection="$2"
            shift 2
            ;;
        --repetitions)
            [[ $# -ge 2 ]] || { usage >&2; exit 2; }
            repetitions="$2"
            shift 2
            ;;
        --skip-build)
            skip_build=true
            shift
            ;;
        --list)
            printf '%s\n' "${benchmarks[@]}"
            exit 0
            ;;
        --help|-h)
            usage
            exit 0
            ;;
        *)
            echo "Unknown argument: $1" >&2
            usage >&2
            exit 2
            ;;
    esac
done

if ! [[ "${repetitions}" =~ ^[1-9][0-9]*$ ]]; then
    echo "--repetitions must be a positive integer" >&2
    exit 2
fi
if [[ "${selection}" != "all" ]] && ! contains_benchmark "${selection}"; then
    echo "Unknown benchmark: ${selection}" >&2
    printf 'Available: %s\n' "${benchmarks[*]}" >&2
    exit 2
fi

perf_executable="$(resolve_perf)" || exit 1
readonly perf_executable
command -v cmake >/dev/null 2>&1 || { echo "cmake is required" >&2; exit 1; }
command -v git >/dev/null 2>&1 || { echo "git is required" >&2; exit 1; }
command -v perl >/dev/null 2>&1 || { echo "perl is required" >&2; exit 1; }

if [[ "${skip_build}" == false ]]; then
    cmake --preset native-profile
    cmake --build --preset native-profile --parallel "$(nproc)"
fi

if [[ ! -d "${flamegraph_checkout}/.git" ]]; then
    mkdir -p "$(dirname -- "${flamegraph_checkout}")"
    git clone --filter=blob:none https://github.com/brendangregg/FlameGraph.git \
        "${flamegraph_checkout}"
fi
current_flamegraph_revision="$(git -C "${flamegraph_checkout}" rev-parse HEAD 2>/dev/null || true)"
if [[ "${current_flamegraph_revision}" != "${flamegraph_revision}" ]]; then
    git -C "${flamegraph_checkout}" fetch --quiet origin "${flamegraph_revision}"
    git -C "${flamegraph_checkout}" checkout --quiet --detach "${flamegraph_revision}"
fi

readonly timestamp="$(date -u +%Y%m%dT%H%M%SZ)"
readonly source_revision="$(git -C "${repository_root}" rev-parse --short=12 HEAD 2>/dev/null || echo uncommitted)"
readonly run_directory="${repository_root}/build/profiling/runs/${timestamp}-${source_revision}"
mkdir -p "${run_directory}"

{
    echo "timestamp_utc=${timestamp}"
    echo "source_revision=${source_revision}"
    echo "flamegraph_revision=${flamegraph_revision}"
    echo "perf=$(${perf_executable} version)"
    echo "kernel=$(uname -srmo)"
    echo "compiler=$(c++ --version | head -n 1)"
    echo "repetitions=${repetitions}"
} > "${run_directory}/metadata.txt"

if [[ "${selection}" == "all" ]]; then
    selected_benchmarks=("${benchmarks[@]}")
else
    selected_benchmarks=("${selection}")
fi

for benchmark in "${selected_benchmarks[@]}"; do
    target="beyond-the-stars.${benchmark}-benchmark"
    executable="${profile_build}/native/benchmarks/${target}"
    output_directory="${run_directory}/${benchmark}"
    mkdir -p "${output_directory}"
    if [[ ! -x "${executable}" ]]; then
        echo "Missing benchmark executable: ${executable}" >&2
        exit 1
    fi

    echo "Profiling ${benchmark} (${repetitions} repetitions)..."
    "${perf_executable}" record \
        --event cycles:u \
        --freq 997 \
        --call-graph fp \
        --output "${output_directory}/perf.data" \
        -- bash -c '
            executable="$1"
            repetitions="$2"
            output="$3"
            for ((iteration = 1; iteration <= repetitions; ++iteration)); do
                "${executable}"
            done > "${output}" 2>&1
        ' _ "${executable}" "${repetitions}" "${output_directory}/benchmark.txt"

    "${perf_executable}" script \
        --input "${output_directory}/perf.data" \
        > "${output_directory}/stacks.perf"
    perl "${flamegraph_checkout}/stackcollapse-perf.pl" --all \
        "${output_directory}/stacks.perf" \
        > "${output_directory}/stacks.folded"
    if [[ ! -s "${output_directory}/stacks.folded" ]]; then
        echo "perf captured no usable stack for ${benchmark}" >&2
        exit 1
    fi
    perl "${flamegraph_checkout}/flamegraph.pl" \
        --title "BeyondTheStars - ${benchmark}" \
        --subtitle "${source_revision}, ${repetitions} repetitions, 997 Hz cycles:u" \
        --countname samples \
        --colors hot \
        --hash \
        "${output_directory}/stacks.folded" \
        > "${output_directory}/flamegraph.svg"
    "${perf_executable}" report \
        --stdio \
        --no-children \
        --percent-limit 0.5 \
        --input "${output_directory}/perf.data" \
        > "${output_directory}/hotspots.txt"
done

echo "Flamegraphs written to: ${run_directory}"
