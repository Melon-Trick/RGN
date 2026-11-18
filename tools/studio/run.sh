#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$root"
./gradlew :rgn-studio:buildProduct --console=plain
exec "$root/build/gradle/products/rgn-studio/native/Linux/rgn.studio" "$@"
