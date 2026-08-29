#!/usr/bin/env sh
set -eu

script_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
destination_dir="$script_dir/bin"
destination="$destination_dir/rerun"
temporary="$destination.download"
expected="f0d6922daf01b2bc2a55234379907a033ac12603679cc772052624519738b74c"
url="https://github.com/rerun-io/rerun/releases/download/0.31.1/rerun-cli-0.31.1-x86_64-unknown-linux-gnu"

mkdir -p "$destination_dir"
curl --fail --location "$url" --output "$temporary"
printf '%s  %s\n' "$expected" "$temporary" | sha256sum --check --status
mv "$temporary" "$destination"
chmod +x "$destination"
"$destination" analytics disable
printf 'Rerun 0.31.1 installed at %s\n' "$destination"
