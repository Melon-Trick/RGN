# Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
"""Opt-in checked destruction of a real native physical execution; no SDK copy."""
import argparse
import os
from pathlib import Path
import platform
import run as common


def drift():
    import execution_codegen
    directory = common.owned(common.PRODUCT / "execution-drift")
    include = directory / "include"
    include.mkdir(parents=True, exist_ok=True)
    baseline = (common.SOURCE / "cpp/execution_probe.h").read_text(encoding="utf-8")
    changed = baseline.replace("rgn::ExecutionReport report()", "void* unsupportedForProbe();\n    rgn::ExecutionReport report()", 1)
    if changed == baseline:
        raise RuntimeError("Execution drift injection no longer matches the header")
    (include / "execution_probe.h").write_text(changed, encoding="utf-8")
    try:
        execution_codegen.emit(directory, include)
    except RuntimeError as error:
        if "Unclassified execution owner operation" not in str(error):
            raise
    else:
        raise RuntimeError("Unclassified authority operation was silently exported")
    print("Execution generation: unclassified authority operation refused")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--swig", type=Path)
    parser.add_argument("--java-home", type=Path, default=os.environ.get("JAVA_HOME"))
    args = parser.parse_args()
    if platform.system() not in ("Windows", "Linux") or not args.java_home:
        parser.error("Windows/Linux and JAVA_HOME required")
    families = (("execution", "generated-execution"), ("profile", "generated-profiles"),
                ("callback", "generated-callbacks"), ("budget", "generated"))
    for family, directory in families:
        if args.swig:
            common.generate(args.swig.resolve(), common.PRODUCT / directory,
                            alias="WorkBudget" if family == "budget" else None, family=family)
        common.verify(common.PRODUCT / directory, family=family)
    if args.swig:
        drift()
    common.consume_values(Path(args.java_home), common.PRODUCT / "generated-execution", "execution",
                          "ExecutionContract", ("generation", "engagements", "ownership", "resources", "settlement"),
                          ["-DRGN_STUDIO_SOURCE=" + str(common.ROOT / "modules/rgn-studio/src")])


if __name__ == "__main__":
    main()
