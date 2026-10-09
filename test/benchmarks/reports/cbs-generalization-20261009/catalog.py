import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
OUT = Path(__file__).resolve().parent
before_file = ROOT / 'build/cbs-ees-removal-20261009/cbs-scale/20261009-204502-d3bf3395/catalog.log'
after_file = next((OUT / 'cbs-scale').glob('*/catalog.log'))
before = json.loads(before_file.read_text(encoding='utf-8'))
after = json.loads(after_file.read_text(encoding='utf-8'))
left = {row['name']: row for row in before['tests']}
right = {row['name']: row for row in after['tests']}
assert len(left) == 393 and len(right) == 400
assert left.keys() <= right.keys()
available = 0
for name, old in left.items():
    new = right[name]
    assert old.get('properties') == new.get('properties'), name
    assert old.get('command') == new.get('command'), name
    available += bool(old.get('command'))
added = sorted(right.keys() - left.keys())
assert len(added) == 7 and all(name.startswith('rgn.editor-cbs-generalization-') for name in added)
(OUT / 'catalog-preservation.json').write_text(json.dumps({
    'passed': True, 'retained_tests': 393, 'identical_properties': 393,
    'available_commands_exact': available, 'unresolved_commands_not_qualified': 393 - available,
    'added': added, 'current_catalog': 400, 'current_global_pass_claimed': False}, indent=2), encoding='utf-8')
print((OUT / 'catalog-preservation.json').read_text(encoding='utf-8'))
