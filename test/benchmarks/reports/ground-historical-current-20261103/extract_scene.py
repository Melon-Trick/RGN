"""Extract one verified diagnostic input, without restoring a build or SDK."""
import argparse
import hashlib
import json
from pathlib import Path
import tarfile

HERE = Path(__file__).resolve().parent


def main():
    manifest = json.loads((HERE / "manifest.json").read_text(encoding="utf-8"))
    candidates = {entry["name"].split("/")[2]: entry for entry in manifest["entries"]
                  if entry["name"].startswith("capture/population/")
                  and entry["name"].endswith("/linux/scene.json")}
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("case", choices=sorted(candidates))
    parser.add_argument("output", type=Path, help="New scene file; existing files are refused")
    args = parser.parse_args()
    entry = candidates[args.case]
    with tarfile.open(HERE / "evidence.tar.xz", mode="r|xz") as archive:
        for member in archive:
            if member.name != entry["name"]:
                continue
            assert member.isfile() and member.size == entry["bytes"]
            raw = archive.extractfile(member).read()
            assert hashlib.sha256(raw).hexdigest() == entry["sha256"]
            with args.output.open("xb") as stream:
                stream.write(raw)
            print(entry["sha256"], args.output)
            return
    raise ValueError("Verified scene missing from evidence")


if __name__ == "__main__":
    main()
