#!/usr/bin/env bash
set -euo pipefail

repository_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
cd "${repository_root}"

npx --yes jscpd@4.0.5 \
  native/include \
  native/internal \
  native/src \
  modules/rgn-java/src/main/java \
  tools/editor/src tools/editor/include tools/editor/tests tools/scene
