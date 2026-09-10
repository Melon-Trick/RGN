#!/usr/bin/env python3
"""Run PMD CPD against explicit production/test manifests, retaining positive findings."""

import argparse
import hashlib
import json
import subprocess
import xml.etree.ElementTree as ET
from pathlib import Path

from audit_method_duplication import ROOT, source_files, scope


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--pmd-home", type=Path, required=True)
    parser.add_argument("--java", default="java")
    parser.add_argument("--minimum-tokens", type=int, default=100)
    parser.add_argument("--output", type=Path, default=ROOT / "build/duplication-audit/cpd")
    args = parser.parse_args()
    if args.minimum_tokens < 1:
        parser.error("--minimum-tokens must be positive")
    if not (args.pmd_home / "lib").is_dir():
        parser.error("--pmd-home must contain the extracted PMD lib directory")
    args.output.mkdir(parents=True, exist_ok=True)
    files = source_files()
    fingerprints = [{"file": p, "sha256": hashlib.sha256((ROOT / p).read_bytes()).hexdigest()}
                    for p in files]
    summary = []
    for language in ("cpp", "java"):
        for kind in ("production", "verification", "support"):
            selected = [p for p in files if (p.endswith(".java") == (language == "java"))
                        and scope(p) == kind]
            manifest = args.output / f"{language}-{kind}.txt"
            manifest.write_text("\n".join(str(ROOT / p) for p in selected) + "\n", encoding="utf-8")
            for mode in ("exact", "normalized"):
                name = f"{language}-{kind}-{mode}"
                report = args.output / f"{name}.xml"
                command = [args.java, "-Xmx512m", "-cp", str(args.pmd_home.resolve() / "lib/*"),
                           "net.sourceforge.pmd.cli.PmdCli", "cpd", "--language", language,
                           "--minimum-tokens", str(args.minimum_tokens), "--file-list", str(manifest.resolve()),
                           "--format", "xml", "--report-file", str(report.resolve()),
                           "--relativize-paths-with", str(ROOT)]
                if mode == "normalized":
                    command += ["--ignore-identifiers", "--ignore-literals"]
                with (args.output / f"{name}.log").open("w", encoding="utf-8") as log:
                    result = subprocess.run(command, cwd=ROOT, stdout=log, stderr=subprocess.STDOUT)
                if result.returncode not in (0, 4):
                    raise RuntimeError(f"{name}: CPD failed with exit {result.returncode}; inspect its log")
                document = ET.parse(report).getroot()
                # PMD uses an XML namespace. Never count a missing node as a clone.
                clones = document.findall("{*}duplication")
                errors = document.findall("{*}error")
                if errors:
                    raise RuntimeError(f"{name}: CPD reported lexical errors")
                scanned = document.findall("{*}file")
                if len(scanned) != len(selected):
                    raise RuntimeError(f"{name}: CPD covered {len(scanned)}/{len(selected)} files")
                entry = {"language": language, "scope": kind, "mode": mode,
                         "pmd_version": document.attrib["pmdVersion"],
                         "files": len(selected), "minimum_tokens": args.minimum_tokens,
                         "zero_token_files": sum(int(f.attrib["totalNumberOfTokens"]) == 0 for f in scanned),
                         "groups": len(clones), "exit_code": result.returncode,
                         "report_sha256": hashlib.sha256(report.read_bytes()).hexdigest()}
                summary.append(entry)
                print(json.dumps(entry), flush=True)
    for entry in fingerprints:
        if hashlib.sha256((ROOT / entry['file']).read_bytes()).hexdigest() != entry['sha256']:
            raise RuntimeError(f"source changed during CPD scan: {entry['file']}")
    (args.output / "sources.json").write_text(json.dumps(fingerprints, indent=2) + "\n", encoding="utf-8")
    (args.output / "summary.json").write_text(json.dumps(summary, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
