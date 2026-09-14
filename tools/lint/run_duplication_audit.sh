#!/usr/bin/env bash
set -euo pipefail

repository_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
cd "${repository_root}"

npx --yes jscpd@4.0.5 \
  native/include \
  native/internal \
  native/src \
  bindings/java/src/main/java \
  platforms/minecraft/common \
  platforms/minecraft/fabric-26.1 \
  tools/editor/src tools/editor/include tools/editor/tests tools/scene \
  platforms/minecraft/tools/editor
