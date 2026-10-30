#!/usr/bin/env python3
"""Reject stale audit inputs and duplication candidates without an explicit review.

This checks reviewed occurrences, not a clone percentage. It never creates or
updates approvals. Review IDs include each occurrence's source fragment, so adding
an occurrence or changing its implementation requires a new decision.
"""

import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[2]


def source_files():
    # Only a complete parser inventory needs the optional Tree-sitter toolchain.
    # Review identity/validation is a separate pure contract used by its tests.
    from audit_method_duplication import source_files as inventory
    return inventory()


def identity_path(path):
    """Keep the serialized approval identity when its source owner relocates.

    This is an identity namespace, never a filesystem fallback. The current
    physical path still owns file reads, source inventories and diagnostics.
    Fragment hashes and the complete occurrence multiset remain in the ID;
    changed bodies/additions/removals therefore still require review.
    """
    roots = {"modules/rgn-java/": "bindings/java/", "modules/rgn-engine/": "native/",
             "modules/rgn-studio/": "tools/editor/"}
    for physical, identity in roots.items():
        if path.startswith(physical):
            return identity + path[len(physical):]
    return path


def sha(data):
    return hashlib.sha256(data).hexdigest()


def read(path):
    return json.loads(path.read_text(encoding='utf-8'))


def relative(path):
    value = path.replace('\\', '/')
    for prefix in ('native/', 'bindings/', 'modules/', 'platforms/', 'test/', 'tools/'):
        if value.startswith(prefix):
            return value
        marker = '/' + prefix
        if marker in value:
            return value[value.index(marker) + 1:]
    raise ValueError(f'unknown source root: {path}')


def verify_sources(inventory):
    actual = source_files()
    if sorted(f['file'] for f in inventory) != actual:
        raise ValueError('source manifest differs from current tracked/unignored source files')
    for entry in inventory:
        if sha((ROOT / entry['file']).read_bytes()) != entry['sha256']:
            raise ValueError(f"stale audit source: {entry['file']}")


def candidate(detector, scope, language, size, occurrences):
    details = []
    for occurrence in occurrences:
        path = relative(occurrence['file'])
        lines = (ROOT / path).read_text(encoding='utf-8').splitlines()
        start, end = int(occurrence['line']), int(occurrence['end_line'])
        if not 1 <= start <= end <= len(lines):
            raise ValueError(f'invalid source range: {path}:{start}-{end}')
        # Keep names/literals/operators/comments. Only line endings are normalized.
        fragment = '\n'.join(lines[start - 1:end])
        details.append(dict(file=path, line=start, end_line=end,
                            source_sha256=sha(fragment.encode())))
    identity = dict(detector=detector, scope=scope, language=language, size=size,
                    occurrences=sorted((identity_path(o['file']), o['source_sha256']) for o in details))
    return dict(id=sha(json.dumps(identity, sort_keys=True).encode()),
                detector=detector, scope=scope, language=language, size=size,
                occurrences=details)


def collect(directory):
    methods = read(directory / 'methods/report.json')
    if methods['versions'] != {'tree-sitter': '0.25.2', 'tree-sitter-cpp': '0.23.4', 'tree-sitter-java': '0.23.5'}:
        raise ValueError('Tree-sitter versions changed; review the detection policy separately')
    verify_sources(methods['files'])
    compiler = read(directory / 'compiler.json')
    selected = {e['file'] for e in methods['parse_errors']}
    if (compiler['failed'] or compiler['passed'] != len(selected)
            or {e['file'] for e in compiler['files']} != selected):
        raise ValueError('incomplete compiler coverage of Tree-sitter errors')
    for entry in compiler['files']:
        if entry['errors'] or sha((ROOT / entry['file']).read_bytes()) != entry['sha256']:
            raise ValueError(f"failed/stale compiler coverage: {entry['file']}")
    result = []
    for detector, groups in (('tree-sitter', methods), ('libclang', compiler['groups'])):
        for mode in ('exact', 'normalized'):
            for group in groups[mode]:
                result.append(candidate(detector + '/' + mode, group['scope'],
                                        group.get('language', 'cpp'), group['size'], group['occurrences']))
    verify_sources(read(directory / 'cpd/sources.json'))
    summary = read(directory / 'cpd/summary.json')
    expected = {(language, scope, mode) for language in ('cpp', 'java')
                for scope in ('production', 'verification', 'support')
                for mode in ('exact', 'normalized')}
    if len(summary) != 12 or {(e['language'], e['scope'], e['mode']) for e in summary} != expected:
        raise ValueError('CPD requires all twelve passes')
    for entry in summary:
        name = f"{entry['language']}-{entry['scope']}-{entry['mode']}"
        path = directory / 'cpd' / (name + '.xml')
        if entry['minimum_tokens'] != 100 or entry['pmd_version'] != '7.27.0':
            raise ValueError('CPD version/threshold changed; review the detection policy separately')
        if sha(path.read_bytes()) != entry['report_sha256']:
            raise ValueError(f'CPD report hash mismatch: {name}')
        document = ET.parse(path).getroot()
        clones = document.findall('{*}duplication')
        if document.findall('{*}error') or len(clones) != entry['groups']:
            raise ValueError(f'CPD failed/inconsistent: {name}')
        for group in clones:
            occurrences = [dict(file=o.attrib['path'], line=o.attrib['line'],
                                end_line=o.attrib['endline']) for o in group.findall('{*}file')]
            result.append(candidate('cpd/' + entry['mode'], entry['scope'], entry['language'],
                                    'partial', occurrences))
    # Some compiler/template or CPD groups cover the same complete lines.
    return list({c['id']: c for c in result}.values())


def verify_reviews(candidates, review):
    entries = review['candidates']
    ids = [e['id'] for e in entries]
    if len(ids) != len(set(ids)):
        raise ValueError('duplicate review IDs')
    actual, approved = {c['id'] for c in candidates}, set(ids)
    missing, obsolete = actual - approved, approved - actual
    if missing or obsolete:
        raise ValueError(f'{len(missing)} unreviewed and {len(obsolete)} obsolete candidates: '
                         + ', '.join(sorted(missing | obsolete)[:12]))
    for entry in entries:
        reason = review['decisions'].get(entry['decision'], '')
        if len(reason.strip()) < 40:
            raise ValueError(f"missing review rationale: {entry['id']}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--audit', type=Path, required=True)
    parser.add_argument('--review', type=Path, default=ROOT / 'tools/lint/duplication-review.json')
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    candidates = collect(args.audit)
    verify_reviews(candidates, read(args.review))
    report = dict(passed=True, candidates=len(candidates),
                  detectors=dict(Counter(c['detector'] for c in candidates)),
                  review_sha256=sha(args.review.read_bytes()),
                  claim='All candidates in this audit have an explicit retained-contract decision; not global zero duplication.')
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps(report, indent=2))


if __name__ == '__main__':
    main()
