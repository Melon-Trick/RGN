"""Compare the native coordination replay through the installed Java and test Rust bindings."""
import argparse
import os
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from probe_parity import compare


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for path in ("java", "jar", "classes", "jni", "rust"):
        parser.add_argument("--" + path, type=Path, required=True)
    args = parser.parse_args()
    classpath = os.pathsep.join(str(path.resolve()) for path in (args.jar, args.classes))
    compare([args.java, "-Xcheck:jni", "--enable-native-access=ALL-UNNAMED",
             "-cp", classpath, "rgn.JniCoordinationReplayContract", args.jni.resolve(), "parity"],
            args.rust, "coordination-replay-parity ")


if __name__ == "__main__":
    main()
