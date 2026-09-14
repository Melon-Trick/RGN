#!/usr/bin/env bash
set -euo pipefail

# Run from any directory; scene and capture paths keep the caller's meaning.
repository_root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)"
case "$(uname -s)" in
    Linux) host_system=Linux ;;
    Darwin) host_system=Darwin ;;
    *) echo 'Use run.ps1 on Windows.' >&2; exit 2 ;;
esac
build_directory="${BTS_EDITOR_BUILD_DIR:-${repository_root}/build/${host_system}/editor}"
if [[ "${build_directory}" != /* ]]; then
    build_directory="${PWD}/${build_directory}"
fi
if [[ "${1:-}" == --skip-build ]]; then
    shift
else
    (
        cd -- "${repository_root}"
        if [[ ! -f "${build_directory}/CMakeCache.txt" ]]; then
            cmake --preset editor -B "${build_directory}"
        fi
        cmake --build "${build_directory}" --config Release \
            --target beyond-the-stars.editor --parallel "${BTS_EDITOR_JOBS:-4}"
    )
fi
editor="${build_directory}/tools/editor/beyond-the-stars.editor"
if [[ -x "${build_directory}/tools/editor/Release/beyond-the-stars.editor" ]]; then
    editor="${build_directory}/tools/editor/Release/beyond-the-stars.editor"
fi
if [[ ! -x "${editor}" ]]; then
    echo "Editor executable not found: ${editor}. Run without --skip-build." >&2
    exit 1
fi
exec "${editor}" "$@"
