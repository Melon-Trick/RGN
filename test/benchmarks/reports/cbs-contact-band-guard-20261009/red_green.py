from pathlib import Path
import argparse
import json
import shlex
import subprocess

root=Path.cwd();folder=root/'build/cbs-contact-band-guard-20261009'
parser=argparse.ArgumentParser();parser.add_argument('mode',choices=('red','green'));mode=parser.parse_args().mode
build=root/'build/Windows/editor'
entry=next(c for c in json.loads((build/'compile_commands.json').read_text()) if c['file'].endswith('cbs_contact_band_tests.cpp'))
args=[s.strip('"') for s in shlex.split(entry['command'],posix=False)]
if mode=='red':args.insert(2,'-I'+str(folder/'reference'))
args[args.index('-o')+1]=str(folder/(mode+'.exe'))
args.remove('-c')
with (folder/(mode+'-compile.log')).open('w') as log:subprocess.run(args,cwd=build,stdout=log,stderr=subprocess.STDOUT,check=True)
run=subprocess.run([str(folder/(mode+'.exe'))],capture_output=True)
(folder/(mode+'-run.log')).write_bytes(run.stdout+run.stderr)
assert run.returncode==(1 if mode=='red' else 0),(mode,run.returncode)
print(mode,run.returncode,run.stdout.decode().splitlines()[-1:] or run.stderr.decode().splitlines())
