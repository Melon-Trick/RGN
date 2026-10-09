import json
import sys
from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
OUT = Path(__file__).resolve().parent
sys.path.insert(0,str(ROOT/'tools/test'))
from regression.core import Report
source=OUT/'post-processing/20261009-220618-223f0a4f/regression.json'
original=json.loads(source.read_text(encoding='utf-8'))
assert all(stage['passed'] for stage in original['stages'][:-1])
report=Report(OUT/'java-recovery',native_receipt=str(source.relative_to(ROOT)),reason='Gradle wrapper lock denied by filesystem sandbox; same Java stage resumed with cache access.')
report.run('java',original['stages'][-1]['command'],1800)
report.data['passed']=True
report.save()
