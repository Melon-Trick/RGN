#!/usr/bin/env bash
set -euo pipefail

repository_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
cd "${repository_root}"

npx --yes jscpd@4.0.5 \
  modules/rgn-engine/include \
  modules/rgn-engine/internal \
  modules/rgn-engine/src \
  modules/rgn-java/src/main/java \
  modules/rgn-studio/src modules/rgn-studio/include modules/rgn-studio/tests tools/scene
