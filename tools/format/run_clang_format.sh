#!/usr/bin/env bash
set -euo pipefail

repository_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
check=false
executable=""

while (($#)); do
    case "$1" in
        --check)
            check=true
            shift
            ;;
        --executable)
            executable="${2:?--executable requires a path}"
            shift 2
            ;;
        *)
            echo "Unknown argument: $1" >&2
            exit 2
            ;;
    esac
done

if [[ -z "${executable}" ]]; then
    for candidate in clang-format-22 clang-format; do
        if command -v "${candidate}" >/dev/null 2>&1; then
            executable="$(command -v "${candidate}")"
            break
        fi
    done
fi

if [[ -z "${executable}" || ! -x "${executable}" ]]; then
    echo "clang-format 22 is required." >&2
    exit 1
fi

version="$(${executable} --version)"
if [[ ! "${version}" =~ version[[:space:]]+([0-9]+) ]] || \
    ((BASH_REMATCH[1] != 22)); then
    echo "clang-format 22 is required for reproducible output; found: ${version}" >&2
    exit 1
fi

mapfile -t sources < <(
    git -c 'safe.directory=*' -C "${repository_root}" \
        ls-files --cached --others --exclude-standard -- \
            '*.c' '*.cc' '*.cpp' '*.h' '*.hpp' |
        awk '
            /^(modules\/rgn-engine\/|test\/lab\/|test\/benchmarks\/|modules\/rgn-studio\/(src|include|tests)\/|tools\/scene\/)/ &&
            (!/^modules\/rgn-engine\/.*\/navigation\/(avoidance\/reciprocal|ground\/(build|query))\// ||
             /\/navigation\/ground\/build\/ground_builder_contours[^/]*\.(cpp|h)$/) &&
            !/^test\/benchmarks\/reports\// &&
            !/^modules\/rgn-engine\/include\/rgn\/(configuration_defaults|navigation\/configuration\/navigation_defaults)\.h$/
        ' |
        sed "s#^#${repository_root}/#" |
        while IFS= read -r source; do
            [[ -f "${source}" ]] && printf '%s\n' "${source}"
        done
)

if ((${#sources[@]} == 0)); then
    echo "No first-party C or C++ source files were found." >&2
    exit 1
fi

if ${check}; then
    echo "Checking ${#sources[@]} files with ${version}"
    "${executable}" --dry-run --Werror --style=file --fallback-style=none -- \
        "${sources[@]}"
else
    echo "Formatting ${#sources[@]} files with ${version}"
    "${executable}" -i --style=file --fallback-style=none -- "${sources[@]}"
fi

echo "clang-format completed successfully."
