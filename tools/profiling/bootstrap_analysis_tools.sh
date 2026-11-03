#!/usr/bin/env bash
set -euo pipefail

readonly script_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
readonly lock_file="${script_dir}/analysis-tools.lock"
readonly cache_root="${script_dir}/.cache"
readonly source_root="${cache_root}/sources"

install_system=false
all_tools=false
list_tools=false
selected_tools=()

usage() {
    echo "Usage: $0 [--fetch-only] [--install-system] [--tool NAME ... | --all] [--list]"
    echo "Default: fetch only FlameGraph for explicit development captures."
}

while (($# > 0)); do
    case "$1" in
        --fetch-only)
            install_system=false
            ;;
        --install-system)
            install_system=true
            ;;
        --tool)
            [[ $# -ge 2 ]] || { usage >&2; exit 2; }
            selected_tools+=("$2")
            shift
            ;;
        --all)
            all_tools=true
            ;;
        --list)
            list_tools=true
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

if [[ "${list_tools}" == true ]]; then
    while IFS='|' read -r name repository ref revision; do
        [[ -n "${name}" && "${name}" != \#* ]] || continue
        echo "${name}"
    done < "${lock_file}"
    exit 0
fi
if [[ "${all_tools}" == true && ${#selected_tools[@]} -gt 0 ]]; then
    echo "Choose --all or --tool, not both." >&2
    exit 2
fi
if [[ "${all_tools}" == false && ${#selected_tools[@]} -eq 0 ]]; then
    selected_tools=(FlameGraph)
fi
# Validate the complete selection before any installation, directory creation or network call.
for requested in "${selected_tools[@]}"; do
    found=false
    while IFS='|' read -r name repository ref revision; do
        [[ "${name}" == "${requested}" && "${name}" != \#* ]] && found=true
    done < "${lock_file}"
    if [[ "${found}" != true ]]; then
        echo "Unknown analysis tool: ${requested}. Use --list." >&2
        exit 2
    fi
done

if [[ "${install_system}" == true ]]; then
    sudo apt-get update
    sudo apt-get install --yes \
        build-essential cmake ninja-build git curl pkg-config \
        linux-tools-generic valgrind heaptrack hotspot \
        doxygen graphviz
fi

if [[ "${all_tools}" == true || ${#selected_tools[@]} -gt 0 ]]; then
    mkdir -p "${source_root}"
    while IFS='|' read -r name repository ref revision; do
        [[ -n "${name}" && "${name}" != \#* ]] || continue
        selected="${all_tools}"
        for requested in "${selected_tools[@]}"; do
            [[ "${requested}" == "${name}" ]] && selected=true
        done
        [[ "${selected}" == true ]] || continue
        # The checkout may have Windows line endings when this runner is invoked through WSL.
        revision="${revision%$'\r'}"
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
Selected analysis sources are ready under tools/profiling/.cache/sources.
System packages are only installed when --install-system is explicitly supplied.
EOF
