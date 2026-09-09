#!/usr/bin/env python3
"""Materialize the pinned editable clone and verified Linux release locally."""

import argparse
import hashlib
import json
from pathlib import Path
import platform
import shutil
import subprocess
import tarfile
import urllib.request


ROOT = Path(__file__).resolve().parent


def git(*args):
    return subprocess.check_output(
        ["git", "-c", f"safe.directory={ROOT / 'source'}", *map(str, args)], text=True
    ).strip()


def main():
    pin = json.loads((ROOT / "upstream.json").read_text(encoding="utf-8"))
    machine = platform.machine().lower()
    default = {"arm64": "linux-arm64", "aarch64": "linux-arm64",
               "amd64": "linux-amd64", "x86_64": "linux-amd64"}.get(machine)
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--platform", choices=pin["archives"], default=default)
    args = parser.parse_args()
    if args.platform is None:
        parser.error("Select a supported Linux platform explicitly.")

    source = ROOT / "source"
    if not source.exists():
        git("clone", "--depth", "1", "--origin", "upstream", "--branch", pin["tag"],
            "--config", "core.autocrlf=false", pin["repository"], source)
        if git("-C", source, "rev-parse", "HEAD") != pin["commit"]:
            raise RuntimeError("Upstream tag does not match the reviewed commit.")
        git("-C", source, "switch", "-c", pin["local_branch"])
    else:
        if not (source / ".git").is_dir():
            raise RuntimeError("Existing source/ is not the expected standalone Git clone.")
        if git("-C", source, "remote", "get-url", "upstream") != pin["repository"]:
            raise RuntimeError("Existing clone has a different upstream; leave it untouched.")
        # Keep the developer's branch, commits and uncommitted patches on reruns.
        git("-C", source, "merge-base", "--is-ancestor", pin["commit"], "HEAD")

    name = f"codebase-memory-mcp-{args.platform}.tar.gz"
    cache = ROOT / ".cache"
    cache.mkdir(exist_ok=True)
    archive = cache / name
    if not archive.exists():
        url = f"https://github.com/DeusData/codebase-memory-mcp/releases/download/{pin['tag']}/{name}"
        with urllib.request.urlopen(url, timeout=120) as response, archive.open("wb") as output:
            shutil.copyfileobj(response, output)
    digest = hashlib.sha256(archive.read_bytes()).hexdigest()
    if digest != pin["archives"][args.platform]:
        raise RuntimeError(f"Checksum mismatch: {archive}; no executable was installed.")

    destination = ROOT / "bin" / args.platform
    destination.mkdir(parents=True, exist_ok=True)
    # Extract only reviewed regular files, never archive paths or links.
    with tarfile.open(archive, "r:gz") as package:
        for filename in ("codebase-memory-mcp", "LICENSE", "THIRD_PARTY_NOTICES.md"):
            member = package.getmember(filename)
            if not member.isfile():
                raise RuntimeError(f"Unexpected archive entry: {filename}")
            with package.extractfile(member) as content:
                data = content.read()
            target = destination / filename
            if target.exists():
                if target.read_bytes() != data:
                    raise RuntimeError(f"Different existing file left untouched: {target}")
            else:
                target.write_bytes(data)
    (destination / "codebase-memory-mcp").chmod(0o755)
    print(f"Local fork: {source}")
    print(f"Verified {pin['tag']} executable: {destination / 'codebase-memory-mcp'}")


if __name__ == "__main__":
    main()
