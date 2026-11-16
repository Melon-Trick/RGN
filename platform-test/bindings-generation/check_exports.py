"""Check the ELF dynamic symbol table against the probe's linker allowlist."""
import argparse
from pathlib import Path
import re
import subprocess


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("nm")
    parser.add_argument("library", type=Path)
    parser.add_argument("allowlist", type=Path)
    args = parser.parse_args()

    admitted = set(re.findall(r"^    (\w+);$", args.allowlist.read_text(), re.MULTILINE))
    result = subprocess.run([args.nm, "-D", "--defined-only", "--format=posix", args.library],
                            check=True, capture_output=True, text=True, timeout=30)
    exported = {line.split()[0] for line in result.stdout.splitlines() if line}
    if not admitted or exported != admitted:
        raise SystemExit(f"Missing exports: {sorted(admitted - exported)}\n"
                         f"Unexpected exports: {sorted(exported - admitted)}")
    print(f"{args.library.name}: {len(exported)} declared C exports")


if __name__ == "__main__":
    main()
