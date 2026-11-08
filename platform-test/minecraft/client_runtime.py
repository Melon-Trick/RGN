# Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
"""Verify and assemble a read-only view of the pinned Linux client runtime."""
from dataclasses import dataclass
import hashlib
import json
from pathlib import Path, PurePosixPath
import re
import shutil
from urllib.parse import quote, urlsplit
from urllib.request import HTTPRedirectHandler, build_opener

from run import CLIENT_BUILD, CLIENT_BYTES, CLIENT_NAME, CLIENT_SHA256, FABRIC_LOADER, fabric_artifact


@dataclass(frozen=True)
class Artifact:
    url: str
    size: int
    checksum: str


MOJANG = Artifact(
    "https://piston-meta.mojang.com/v1/packages/4e49d699db7dba839226d0ed1fcf36c465c2edbe/26.1.2.json",
    42491, "ae0a4ad2843d0cb77a673ab6b16ff4d15f7f976fe7513af1d6a86545194cae73")
FABRIC = Artifact(
    "https://meta.fabricmc.net/v2/versions/loader/26.1.2/0.20.1/profile/json",
    2782, "ad4364b38f89199bd70c372251f97e8a6dcdbcf4924f0e93c757dad26cc089e1")
HOSTS = {"piston-meta.mojang.com", "libraries.minecraft.net", "resources.download.minecraft.net",
         "meta.fabricmc.net", "maven.fabricmc.net"}
MAXIMUM_BLOB_BYTES = 32 * 1024 * 1024
CLIENT_MAIN = "net.fabricmc.loader.impl.launch.knot.KnotClient"


def allowed_url(url):
    parsed = urlsplit(url)
    return parsed.scheme == "https" and parsed.netloc in HOSTS


class ArtifactRedirect(HTTPRedirectHandler):
    def redirect_request(self, req, fp, code, msg, headers, newurl):
        if not allowed_url(newurl):
            raise RuntimeError("Unexpected client artifact redirect")
        return super().redirect_request(req, fp, code, msg, headers, newurl)


OPENER = build_opener(ArtifactRedirect())


def matches(path, size, checksum):
    if not path.is_file() or path.stat().st_size != size:
        return False
    with path.open("rb") as stream:
        algorithm = "sha1" if len(checksum) == 40 else "sha256"
        return hashlib.file_digest(stream, algorithm).hexdigest() == checksum


class BlobCache:
    def __init__(self, directory, limit, fetch):
        if directory.resolve() != directory:
            raise RuntimeError("Client cache must stay in its owned directory")
        directory.mkdir(exist_ok=True)
        self.directory = directory
        self.limit = limit
        self.fetch = fetch
        self.used = 0
        for item in directory.iterdir():
            if item.resolve() != item or not item.is_file() or not self.valid_checksum(item.name):
                raise RuntimeError(f"Unexpected client cache entry: {item}")
            self.used += item.stat().st_size
        if self.used > limit:
            raise RuntimeError("Client cache exceeds the configured byte limit")

    @staticmethod
    def valid_checksum(checksum):
        return re.fullmatch(r"(?:[0-9a-f]{40}|[0-9a-f]{64})", checksum) is not None

    def obtain(self, artifact, candidates=()):
        if (not 0 <= artifact.size <= MAXIMUM_BLOB_BYTES
                or not self.valid_checksum(artifact.checksum) or not allowed_url(artifact.url)):
            raise RuntimeError("Invalid pinned client artifact")
        for candidate in candidates:
            if matches(candidate, artifact.size, artifact.checksum):
                return candidate.resolve(strict=True)
        cached = self.directory / artifact.checksum
        if cached.exists():
            if matches(cached, artifact.size, artifact.checksum):
                return cached
            raise RuntimeError(f"Corrupt client cache entry: {cached}")
        if not self.fetch:
            raise RuntimeError(f"Missing verified client artifact: {artifact.url} (use --fetch)")
        if (artifact.size > self.limit - self.used
                or shutil.disk_usage(self.directory).free < artifact.size):
            raise RuntimeError("Insufficient configured cache capacity for the client artifact")
        with OPENER.open(artifact.url, timeout=20) as response:
            if not allowed_url(response.geturl()):
                raise RuntimeError("Unexpected client artifact redirect")
            data = response.read(artifact.size + 1)
        algorithm = "sha1" if len(artifact.checksum) == 40 else "sha256"
        if len(data) != artifact.size or hashlib.new(algorithm, data).hexdigest() != artifact.checksum:
            raise RuntimeError(f"Invalid download: {artifact.url}")
        with cached.open("xb") as output:
            try:
                output.write(data)
                output.flush()
            except OSError:
                output.close()
                cached.unlink()
                raise
        self.used += len(data)
        return cached


def relative_path(value):
    path = PurePosixPath(value)
    if path.is_absolute() or not path.parts or ".." in path.parts or "\\" in value or ":" in value:
        raise RuntimeError(f"Invalid library path: {value}")
    return Path(*path.parts)


def linux_library(library):
    rules = library.get("rules")
    if rules is None:
        return True
    allowed = False
    for rule in rules:
        host = rule.get("os", {})
        if (rule.get("features") or host.get("name", "linux") != "linux"
                or host.get("arch", "x86_64") not in ("x86_64", "amd64")):
            continue
        if host.get("version"):
            raise RuntimeError("Linux version-specific library rule requires review")
        allowed = rule["action"] == "allow"
    return allowed


def linked(root, path, source):
    target = root / path
    target.parent.mkdir(parents=True, exist_ok=True)
    target.symlink_to(source)
    return target


def client_runtime(scratch, cache, library_roots, asset_roots):
    manifest = json.loads(cache.obtain(MOJANG).read_bytes())
    fabric = json.loads(cache.obtain(FABRIC).read_bytes())
    if (manifest["id"] != "26.1.2" or fabric["inheritsFrom"] != manifest["id"]
            or fabric["mainClass"] != CLIENT_MAIN):
        raise RuntimeError("Unexpected pinned client launch contract")
    client = CLIENT_BUILD / CLIENT_NAME
    if client.resolve() != client or not matches(client, CLIENT_BYTES, CLIENT_SHA256):
        raise RuntimeError("Verified Mojang client required")
    libraries = [client]
    view = scratch / "libraries"
    for library in manifest["libraries"]:
        if not linux_library(library):
            continue
        item = library["downloads"]["artifact"]
        path = relative_path(item["path"])
        artifact = Artifact(item["url"], item["size"], item["sha1"])
        source = cache.obtain(artifact, (root / path for root in library_roots))
        libraries.append(linked(view, path, source))
    for library in fabric["libraries"]:
        group, name, version = library["name"].split(":")
        if name == "fabric-loader":
            libraries.append(fabric_artifact(FABRIC_LOADER))
            continue
        path = relative_path(f"{group.replace('.', '/')}/{name}/{version}/{name}-{version}.jar")
        artifact = Artifact(library["url"] + quote(path.as_posix()), library["size"], library["sha256"])
        source = cache.obtain(artifact, (root / path for root in library_roots))
        libraries.append(linked(view, path, source))

    assets = scratch / "assets"
    index = manifest["assetIndex"]
    index_path = Path("indexes") / (index["id"] + ".json")
    index_file = cache.obtain(Artifact(index["url"], index["size"], index["sha1"]),
                              (root / index_path for root in asset_roots))
    linked(assets, index_path, index_file)
    unique = {item["hash"]: item["size"] for item in json.loads(index_file.read_bytes())["objects"].values()}
    # A unique resource is hashed once and linked once. For N index entries
    # and B bytes of selected artifacts: O(N+B) work, O(N) metadata and at most
    # one bounded download buffer. Existing objects remain in their own caches.
    for checksum, size in unique.items():
        leaf = f"{checksum[:2]}/{checksum}"
        path = Path("objects") / relative_path(leaf)
        artifact = Artifact("https://resources.download.minecraft.net/" + leaf, size, checksum)
        source = cache.obtain(artifact, (root / path for root in asset_roots))
        linked(assets, path, source)
    return libraries, assets, index["id"]
