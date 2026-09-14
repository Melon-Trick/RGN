#!/usr/bin/env python3
"""Inventory identical function bodies; normalized bodies are review candidates only.

Install requirements-duplication.txt first. No minimum size hides short bodies:
the report separates empty, short (<30 tokens), and substantial bodies. This is
syntax analysis, not a proof of semantic duplication or its absence.
"""

from __future__ import annotations

import argparse
import hashlib
import importlib.metadata
import json
import subprocess
from collections import Counter, defaultdict
from pathlib import Path

from tree_sitter import Language, Parser
import tree_sitter_cpp
import tree_sitter_java


ROOT = Path(__file__).resolve().parents[2]
ROOTS = ("native/include/", "native/internal/", "native/src/", "native/tests/",
         "native/benchmarks/", "bindings/java/src/", "platforms/minecraft/common/",
         "platforms/minecraft/fabric-26.1/src/", "native/tools/", "test/lab/",
         "test/benchmarks/", "tools/rerun/src/", "platforms/minecraft/buildSrc/src/",
         "tools/editor/src/", "tools/editor/include/", "tools/editor/tests/", "tools/scene/",
         "platforms/minecraft/tools/editor/")
CPP = {".c", ".cc", ".cpp", ".cxx", ".h", ".hpp"}
FUNCTIONS = {"function_definition", "method_declaration", "constructor_declaration",
             "compact_constructor_declaration"}


def source_files() -> list[str]:
    listed = subprocess.run(
        ["git", "ls-files", "--cached", "--others", "--exclude-standard", "-z"],
        cwd=ROOT, capture_output=True, check=True,
    ).stdout.decode("utf-8").split("\0")
    return sorted({p for p in listed if p.startswith(ROOTS)
                   and Path(p).suffix in CPP | {".java"} and (ROOT / p).is_file()})


def scope(path: str) -> str:
    if path.startswith(("native/tools/", "test/lab/", "test/benchmarks/", "tools/rerun/src/",
                        "platforms/minecraft/buildSrc/src/", "tools/editor/", "tools/scene/",
                        "platforms/minecraft/tools/editor/")):
        return "support"
    if path.startswith(("native/tests/", "native/benchmarks/")) or any(
        f"/src/{part}/" in path for part in ("test", "nativeIntegrationTest", "testFixtures")
    ):
        return "verification"
    return "production"


def nodes(root):
    stack = [root]
    while stack:
        node = stack.pop()
        yield node
        stack.extend(reversed(node.children))


def body_tokens(body, source: bytes, normalized: bool) -> list[str]:
    result = []
    stack = [body]
    while stack:
        node = stack.pop()
        if "comment" in node.type:
            continue
        if normalized and ("identifier" in node.type or "literal" in node.type):
            result.append("$identifier" if "identifier" in node.type else "$literal")
        elif node.children:
            stack.extend(reversed(node.children))
        else:
            result.append(source[node.start_byte:node.end_byte].decode("utf-8"))
    return result


def analyze(files: list[str]) -> dict:
    parsers = {"cpp": Parser(Language(tree_sitter_cpp.language())),
               "java": Parser(Language(tree_sitter_java.language()))}
    groups = {mode: defaultdict(list) for mode in ("exact", "normalized")}
    inventory, errors = [], []
    for path in files:
        language = "java" if path.endswith(".java") else "cpp"
        source = (ROOT / path).read_bytes()
        tree = parsers[language].parse(source)
        file_errors = [{"line": n.start_point.row + 1, "end_line": n.end_point.row + 1,
                        "kind": n.type} for n in nodes(tree.root_node)
                       if n.type == "ERROR" or n.is_missing]
        if file_errors or tree.root_node.has_error:
            errors.append({"file": path, "errors": file_errors})
        count = 0
        for node in nodes(tree.root_node):
            if node.type not in FUNCTIONS:
                continue
            body = node.child_by_field_name("body")
            if body is None:
                continue
            count += 1
            name = node.child_by_field_name("name") or node.child_by_field_name("declarator")
            exact = body_tokens(body, source, False)
            entry = {"file": path, "line": node.start_point.row + 1,
                     "end_line": node.end_point.row + 1,
                     "name": source[name.start_byte:name.end_byte].decode("utf-8") if name else "<unnamed>",
                     "tokens": len(exact), "body_parse_error": body.has_error}
            size = "empty" if len(exact) <= 2 else "short" if len(exact) < 30 else "substantial"
            for mode in groups:
                tokens = exact if mode == "exact" else body_tokens(body, source, True)
                digest = hashlib.sha256(json.dumps(tokens, ensure_ascii=False).encode()).hexdigest()
                groups[mode][(scope(path), language, size, digest)].append(entry)
        inventory.append({"file": path, "language": language, "scope": scope(path),
                          "methods": count, "parse_error": tree.root_node.has_error,
                          "sha256": hashlib.sha256(source).hexdigest()})
    report = {"schema": 1, "versions": {p: importlib.metadata.version(p) for p in
              ("tree-sitter", "tree-sitter-cpp", "tree-sitter-java")},
              "limitations": ["Bodies exclude signatures, comments and whitespace; matching bodies can implement distinct contracts.",
                              "Normalized identifiers/literals are lossy candidates, not semantic equivalence.",
                              "Preprocessor branches and macros are not compiler-expanded; parse errors are reported, not silently accepted.",
                              "C and C++ use the C++ grammar; only listed source roots/extensions are covered."],
              "files": inventory, "parse_errors": errors}
    for mode, grouped in groups.items():
        report[mode] = [{"scope": key[0], "language": key[1], "size": key[2],
                         "hash": key[3], "occurrences": entries}
                        for key, entries in sorted(grouped.items()) if len(entries) > 1]
    report["summary"] = {"files": len(files), "methods": sum(f["methods"] for f in inventory),
                         "files_with_parse_errors": len(errors),
                         "groups": {mode: dict(Counter(f'{g["scope"]}/{g["language"]}/{g["size"]}'
                                                        for g in report[mode])) for mode in groups}}
    return report


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=ROOT / "build/duplication-audit/methods")
    args = parser.parse_args()
    files = source_files()
    report = analyze(files)
    args.output.mkdir(parents=True, exist_ok=True)
    (args.output / "report.json").write_text(json.dumps(report, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    for language in ("cpp", "java"):
        for kind in ("production", "verification", "support"):
            paths = [str((ROOT / f["file"]).resolve()) for f in report["files"]
                     if f["language"] == language and f["scope"] == kind]
            (args.output / f"{language}-{kind}.txt").write_text("\n".join(paths) + "\n", encoding="utf-8")
    print(json.dumps(report["summary"], indent=2))


if __name__ == "__main__":
    main()
