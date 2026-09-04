#!/usr/bin/env bash
set -euo pipefail

readonly script_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
readonly lock_file="${script_dir}/analysis-tools.lock"
readonly cache_root="${script_dir}/.cache"
readonly source_root="${cache_root}/sources"

install_system=false
fetch_sources=true

usage() {
    echo "Usage: $0 [--fetch-only] [--install-system]"
}

while (($# > 0)); do
    case "$1" in
        --fetch-only)
            install_system=false
            ;;
        --install-system)
            install_system=true
            ;;
        --help|-h)
            usage
            exit 0
            ;;
        *)
            usage >&2
            exit 2
            ;;
    esac
    shift
done

if [[ "${install_system}" == true ]]; then
    sudo apt-get update
    sudo apt-get install --yes \
        build-essential cmake ninja-build git curl pkg-config \
        linux-tools-generic valgrind heaptrack hotspot \
        doxygen graphviz
fi

if [[ "${fetch_sources}" == true ]]; then
    mkdir -p "${source_root}"
    while IFS='|' read -r name repository ref revision; do
        [[ -n "${name}" && "${name}" != \#* ]] || continue
        destination="${source_root}/${name}"
        if [[ -e "${destination}" && ! -d "${destination}/.git" ]]; then
            echo "Refusing to replace non-Git path: ${destination}" >&2
            exit 1
        fi
        if [[ ! -d "${destination}/.git" ]]; then
            git clone --filter=blob:none --no-checkout "${repository}" "${destination}"
        fi
        git -C "${destination}" fetch --depth 1 origin "${ref}"
        git -C "${destination}" checkout --detach --force "${revision}"
        resolved="$(git -C "${destination}" rev-parse HEAD)"
        if [[ "${resolved}" != "${revision}" ]]; then
            echo "Revision mismatch for ${name}: expected ${revision}, got ${resolved}" >&2
            exit 1
        fi
        echo "${name}: ${resolved}"
    done < "${lock_file}"
fi

cat <<'EOF'
Analysis toolkit is ready under tools/profiling/.cache/sources.
System packages are only installed when --install-system is explicitly supplied.
EOF
