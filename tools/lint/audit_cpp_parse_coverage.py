#!/usr/bin/env python3
"""Compile the C/C++ files flagged by Tree-sitter and inventory their actual bodies.

This supplements, never edits or silences, the raw parser report. The host's active
preprocessor configuration is recorded; raw CPD remains responsible for all source
branches. Requires matching clang Python bindings and libclang (18.1.8 here).
"""

import argparse
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor
import hashlib
import json
from pathlib import Path
import shlex

from clang import cindex

from audit_method_duplication import ROOT, scope


def digest(value):
    return hashlib.sha256(value).hexdigest()


def include_arguments(commands):
    roots = set()
    for command in commands:
        tokens = iter(command.get('arguments') or shlex.split(command['command']))
        for token in tokens:
            for flag in ('-isystem', '-iquote', '-I'):
                if token == flag:
                    roots.add((flag, next(tokens)))
                    break
                if token.startswith(flag):
                    roots.add((flag, token[len(flag):]))
                    break
    return [argument for pair in sorted(roots) for argument in pair]


def inspect(path, includes):
    source = ROOT / path
    language = ['-std=c17', '-x', 'c'] if source.suffix == '.c' else ['-std=c++20', '-x', 'c++']
    args = includes + language + ['-Wno-everything']
    tu = cindex.Index.create().parse(str(source), args=args)
    diagnostics = [str(d) for d in tu.diagnostics]
    errors = [str(d) for d in tu.diagnostics if d.severity >= cindex.Diagnostic.Error]
    bodies = {}

    def visit(node):
        if node.location.file and Path(node.location.file.name) != source:
            return
        # Stable CXCursorKind C API IDs. Some clang 18 expression kinds are missing
        # from its Python enum; they must still be traversed, never dropped on ValueError.
        if node._kind_id in (8, 21, 24, 25, 30) and node.is_definition():
            for child in node.get_children():
                if child._kind_id != 202:  # CXCursor_CompoundStmt
                    continue
                tokens = [t for t in child.get_tokens() if t.kind != cindex.TokenKind.COMMENT]
                exact = [t.spelling for t in tokens]
                normalized = ['$identifier' if t.kind == cindex.TokenKind.IDENTIFIER else
                              '$literal' if t.kind == cindex.TokenKind.LITERAL else t.spelling
                              for t in tokens]
                key = (child.extent.start.offset, child.extent.end.offset)
                bodies[key] = dict(name=node.spelling, line=node.extent.start.line,
                                   end_line=node.extent.end.line, tokens=len(tokens),
                                   exact=digest(json.dumps(exact).encode()),
                                   normalized=digest(json.dumps(normalized).encode()))
        for child in node.get_children():
            visit(child)

    visit(tu.cursor)
    return dict(file=path, sha256=digest(source.read_bytes()), arguments=args,
                diagnostics=diagnostics, errors=errors, bodies=list(bodies.values()))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--methods-report', type=Path, required=True)
    parser.add_argument('--compile-commands', type=Path, required=True)
    parser.add_argument('--library', required=True)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--workers', type=int, default=4)
    args = parser.parse_args()
    cindex.Config.set_library_file(args.library)
    methods = json.loads(args.methods_report.read_text())
    commands = json.loads(args.compile_commands.read_text())
    # Aggregate project include roots for independent header compilation. This is
    # syntax/body coverage, not dependency-boundary validation (the build owns that).
    includes = include_arguments(commands)
    selected = sorted(p['file'] for p in methods['parse_errors'])
    fingerprints = {f['file']: f['sha256'] for f in methods['files']}
    for path in selected:
        if digest((ROOT / path).read_bytes()) != fingerprints[path]:
            raise RuntimeError(f'stale method inventory: {path}')
    with ThreadPoolExecutor(max_workers=args.workers) as pool:
        files = list(pool.map(lambda p: inspect(p, includes), selected))
    groups = {}
    for mode in ('exact', 'normalized'):
        by_hash = defaultdict(list)
        for entry in files:
            for body in entry['bodies']:
                size = 'empty' if body['tokens'] <= 2 else 'short' if body['tokens'] < 30 else 'substantial'
                by_hash[(scope(entry['file']), size, body[mode])].append(
                    {**body, 'file': entry['file']})
        groups[mode] = [dict(scope=key[0], size=key[1], hash=key[2], occurrences=items)
                        for key, items in sorted(by_hash.items()) if len(items) > 1]
    report = dict(schema=1, library=args.library, compile_commands_sha256=digest(args.compile_commands.read_bytes()),
                  configuration='host C17/C++20, standalone files, project include roots, default host macros',
                  files=files, groups=groups, passed=sum(not f['errors'] for f in files),
                  failed=sum(bool(f['errors']) for f in files),
                  limitations=['Not a linker or dependency ownership check',
                               'Only active host preprocessor branches; raw CPD includes inactive source branches',
                               'Compiler token grouping supplements the full raw-source inventory; lexer hashes are not interchangeable'])
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(report, indent=2) + '\n')
    print(f"Compiler coverage: {report['passed']}/{len(files)}, {report['failed']} errors")
    raise SystemExit(bool(report['failed']))


if __name__ == '__main__':
    main()
