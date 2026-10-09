"""Extract the executable Ground code and check whether the changed kernel is linked."""
import hashlib
import json
import subprocess
from pathlib import Path

ROOT=Path(__file__).resolve().parents[2]
OUT=Path(__file__).resolve().parent/'historical-benchmarks'
result={}
for role in ('reference','candidate'):
    executable=OUT/f'ground-streaming-{role}.exe'
    section=OUT/f'ground-streaming-{role}.text'
    subprocess.run(['objcopy','--dump-section',f'.text={section}',str(executable)],check=True)
    symbols=subprocess.check_output(['nm','-C',str(executable)],text=True)
    result[role]={'text_sha256':hashlib.sha256(section.read_bytes()).hexdigest(),
        'text_bytes':section.stat().st_size,'modified_kernel_symbols_present':any(
            name in symbols for name in ('diagonalTransitionAllowed','GridNeighbourSupport','runGridSearch'))}
result['identical_text']=result['reference']['text_sha256']==result['candidate']['text_sha256']
(OUT/'ground-streaming-attribution.json').write_text(json.dumps(result,indent=2),encoding='utf-8')
print(json.dumps(result))
