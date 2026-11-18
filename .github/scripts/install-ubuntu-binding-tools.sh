#!/usr/bin/env bash
set -euo pipefail

keyring=/usr/share/keyrings/rgn-llvm.asc
curl --fail --silent --show-error https://apt.llvm.org/llvm-snapshot.gpg.key > "$keyring"
printf 'deb [signed-by=%s] https://apt.llvm.org/noble/ llvm-toolchain-noble-22 main\n' "$keyring" \
    > /etc/apt/sources.list.d/rgn-llvm.list
apt-get update
apt-get install --yes --no-install-recommends ninja-build clang-22 "$@"
clang++-22 --version
