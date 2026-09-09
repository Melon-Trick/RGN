#!/usr/bin/env bash
set -euo pipefail

tool_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
repo_dir="$(cd -- "$tool_dir/../.." && pwd)"
case "$(uname -m)" in
    aarch64|arm64) platform=linux-arm64 ;;
    x86_64|amd64) platform=linux-amd64 ;;
    *) echo 'Unsupported architecture; use a Linux ARM64 or x86-64 host.' >&2; exit 1 ;;
esac
binary="${BTS_CBM_BINARY:-$tool_dir/bin/$platform/codebase-memory-mcp}"
if [[ ! -x "$binary" ]]; then
    echo "Run python3 $tool_dir/setup.py first, or set BTS_CBM_BINARY to your local build." >&2
    exit 1
fi
# CBM requires private Linux ancestry; /mnt/c usually exposes permissive modes.
export CBM_CACHE_DIR="${CBM_CACHE_DIR:-${XDG_CACHE_HOME:-$HOME/.cache}/beyond-the-stars-codebase-memory}"
export CBM_ALLOWED_ROOT="$repo_dir"
export CBM_WORKERS="${CBM_WORKERS:-4}"
cd -- "$repo_dir"
exec "$binary" "$@"
