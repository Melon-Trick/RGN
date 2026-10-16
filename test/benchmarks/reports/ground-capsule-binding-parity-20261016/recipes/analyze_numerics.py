from pathlib import Path
import json
import math
import re
import struct

OUT=Path(__file__).resolve().parent
def samples(role):
    rows={}
    current={}
    for line in (OUT/'numerics'/role/'observations.log').read_text().splitlines():
        if line.startswith('point '):
            _,frame,actor,*bits=line.split()
            current[(int(frame),int(actor))]=tuple(int(v) for v in bits)
        elif line.startswith('capsule-case '):
            case=int(line.split()[1]);rows[case]=current;current={}
    return rows
windows,linux=samples('windows'),samples('linux')
assert set(windows)==set(linux)=={12,13,14,15}
unpack=lambda bits:struct.unpack('<f',struct.pack('<I',bits))[0]
cases=[]
for case in sorted(windows):
    assert windows[case].keys()==linux[case].keys()
    first=None;maximum=0;differing=0;ulp=0
    for tick,actor in windows[case]:
        a,b=windows[case][tick,actor],linux[case][tick,actor]
        if a!=b:
            differing+=1
            distance=math.sqrt(sum((unpack(x)-unpack(y))**2 for x,y in zip(a,b)))
            maximum=max(maximum,distance)
            ulp=max(ulp,max(abs(x-y) for x,y in zip(a,b)))
            if first is None:first={'frame':tick,'actor':actor,'windows_bits':a,'linux_bits':b,
                                    'windows_position':[unpack(x) for x in a],
                                    'linux_position':[unpack(x) for x in b]}
    cases.append({'case':case,'samples':len(windows[case]),'differing_samples':differing,
                  'maximum_position_distance_metres':maximum,'maximum_same_sign_bit_distance':ulp,
                  'first_difference':first})
result={'purpose':'observe cross-platform numeric differences, without changing any quality tolerance',
        'cases':cases,'maximum_position_distance_metres':max(c['maximum_position_distance_metres'] for c in cases),
        'cause':'not attributed to a particular native arithmetic operation; exact bitwise cross-OS parity is not claimed'}
(OUT/'numeric-comparison.json').write_text(json.dumps(result,indent=2)+'\n')
print(json.dumps(result,indent=2))
