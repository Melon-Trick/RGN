"""Replay the production AWK selector without invoking a formatter."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess


def digest(text):
    return hashlib.sha256(text.encode()).hexdigest()


def select(script, paths):
    program = re.search(r"\n        awk '(.*?)\n        '\s*\|", script, re.S).group(1)
    return sorted(subprocess.check_output(['awk', program], input=('\n'.join(paths) + '\n').encode()).decode().splitlines())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--record', action='store_true')
    args = parser.parse_args()
    report = Path(__file__).resolve().parent
    root = report.parents[3]
    if args.record:
        before = subprocess.check_output(['git', 'show', 'HEAD:tools/format/run_clang_format.sh'], cwd=root).decode()
        after = (root / 'tools/format/run_clang_format.sh').read_text(encoding='utf-8')
        reference = subprocess.check_output(['git', 'show', 'HEAD:tools/format/run_clang_format.ps1'], cwd=root).decode()
        paths = [name for name in subprocess.check_output(['git', 'ls-tree', '-r', '--name-only', 'HEAD'], cwd=root).decode().splitlines()
                 if Path(name).suffix in {'.c', '.cc', '.cpp', '.h', '.hpp'}]
        patterns = {name: re.search(r'\$' + name + r" = '([^\n]+)'", reference).group(1)
                    for name in ('ownedRoots', 'externalSources', 'migratedSources', 'generatedSources')}
        expected = sorted(name for name in paths if re.search(patterns['ownedRoots'], name)
                          and (not re.search(patterns['externalSources'], name) or re.search(patterns['migratedSources'], name))
                          and not re.search(patterns['generatedSources'], name) and not name.startswith('test/benchmarks/reports/'))
        data = {'base': subprocess.check_output(['git', 'rev-parse', 'HEAD'], cwd=root).decode().strip(),
                'before': before, 'after': after, 'paths': paths, 'expected': expected}
        (report / 'evidence.json').write_text(json.dumps(data, indent=2), encoding='utf-8')
    else:
        data = json.loads((report / 'evidence.json').read_text(encoding='utf-8'))
    assert data['after'] == data['before'].replace('native\\/', 'modules\\/rgn-engine\\/')
    before = select(data['before'], data['paths'])
    after = select(data['after'], data['paths'])
    assert after == data['expected'] and len(after) == 2094
    missing = sorted(set(after) - set(before))
    assert missing and all(name.startswith('modules/rgn-engine/') for name in missing)
    assert not set(before) - set(after)
    print(f'AWK selector: {len(before)} -> {len(after)}; {len(missing)} Engine inputs restored; PowerShell parity; no formatting invoked')
    (report / 'result.json').write_text(json.dumps({'before': len(before), 'after': len(after), 'restored_engine_inputs': len(missing),
        'source_after_sha256_lf': digest(data['after']), 'powershell_selection_equal': True, 'formatter_invoked': False}, indent=2), encoding='utf-8')


if __name__ == '__main__':
    main()
