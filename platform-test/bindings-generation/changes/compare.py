"""Compare the Java and Rust executions of the same native change-set fixture."""
import argparse
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT.parent))
from probe_parity import compare


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--java", type=Path, required=True)
    parser.add_argument("--jar", type=Path, required=True)
    parser.add_argument("--jni", type=Path, required=True)
    parser.add_argument("--rust", type=Path, required=True)
    parser.add_argument("--c-library", type=Path, required=True)
    args = parser.parse_args()
    fixture = ROOT.parent / "java/rgn/generated/probe/SearchChangeParity.java"
    compare([args.java, "-Xcheck:jni", "--enable-native-access=ALL-UNNAMED",
             "-cp", args.jar, fixture, args.jni.resolve()], args.rust, "changes-parity ",
            args.c_library.resolve(strict=True).parent)


if __name__ == "__main__":
    main()
