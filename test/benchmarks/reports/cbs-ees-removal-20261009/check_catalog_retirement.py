from pathlib import Path
import json
root=Path.cwd();folder=root/'build/cbs-ees-removal-20261009'
before=json.loads((root/'build/cbs-contact-band-guard-20261009/final-cbs/20261009-194804-b16bb5ff/catalog.log').read_text())
after=json.loads((folder/'final-cbs/20261009-202946-95137094/catalog.log').read_text())
old={t['name']:t for t in before['tests']};new={t['name']:t for t in after['tests']}
retired={'rgn.cbs-ees','rgn.cbs-minimal-composition.ees','rgn.editor-cbs-ees',*(f'rgn.editor-cbs-ees-arrival-{v}' for v in ('standard','order','transform'))}
renamed={f'rgn.editor-cbs-ees-maps-{d}':f'rgn.editor-cbs-bounded-maps-{d}' for d in ('ground','volume')}
assert old.keys()-new.keys()==retired|renamed.keys()
assert new.keys()-old.keys()==set(renamed.values())
for a,b in renamed.items():
    previous=old[a];current=new[b]
    assert previous['command'][-4:]==current['command'][-4:] or ('estimated_arrival' in previous['command'] and 'bounded_arrival' in current['command'])
    for property_name in ('TIMEOUT','RUN_SERIAL','LABELS'):
        value=lambda t:next(p['value'] for p in t['properties'] if p['name']==property_name)
        assert value(previous)==value(current)
unchanged=[]
commands=[]
unresolved=[]
for name in old.keys()&new.keys():
    previous=old[name];current=new[name]
    if 'command' in previous and 'command' in current:
        assert previous['command']==current['command'],name
        commands.append(name)
    else:
        unresolved.append(name)
    assert previous['properties']==current['properties'],name
    unchanged.append(name)
(folder/'catalog-retirement.json').write_text(json.dumps({'passed':True,'old_count':len(old),'new_count':len(new),'retired':sorted(retired),'renamed':renamed,'remaining_properties_identical':len(unchanged),'available_commands_identical':len(commands),'unresolved_commands':sorted(unresolved),'removed_empty_directories':0},indent=2)+'\n')
print(len(unchanged),'properties unchanged;',len(commands),'available commands unchanged;',len(retired),'exclusive tests removed;',len(renamed),'maps retained')
