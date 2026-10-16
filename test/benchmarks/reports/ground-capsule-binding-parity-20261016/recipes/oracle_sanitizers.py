from pathlib import Path
import json
import shutil
import subprocess
import tempfile

ROOT=Path('/mnt/c/Users/riege/Documents/perso/MelonTrick/BeyondTheStars')
OUT=ROOT/'build/ground-capsule-parity-20261016'
LIVE=Path(tempfile.mkdtemp(prefix='rgn-capsule-oracle-sanitizers-'))
source=LIVE/'oracle.c'
source.write_text(r'''
#include "reserved_capsule_cases.h"
int main(int argc, char** argv) {
    if (argc!=2) return 1;
    if (!capsule_oracle_contract(.25F) || !capsule_oracle_contract(1) || !capsule_oracle_contract(4)) return 2;
    char bad_float[][16]={"nan,","inf,","1e500,","1x,","-,"};
    char bad_integer[][32]={"-1,","999999999999999999999999,","1.2,","x,"};
    for (size_t i=0;i<sizeof(bad_float)/sizeof(bad_float[0]);++i) {
        char* cursor=bad_float[i]; float value=0;
        if(capsule_float(&cursor,',',&value)) return 3;
    }
    for (size_t i=0;i<sizeof(bad_integer)/sizeof(bad_integer[0]);++i) {
        char* cursor=bad_integer[i]; long value=0;
        if(capsule_integer(&cursor,',',&value)) return 4;
    }
    FILE* file=fopen(argv[1],"r"); if(!file) return 5;
    ReservedCapsuleCase fixture={0}; size_t count=0;
    while(read_capsule_case(file,&fixture)==9) {
        if (fixture.id!=(long)count || fixture.height<.6F) return 6;
        ++count;
    }
    const int valid=count==48 && feof(file);
    fclose(file);
    return valid ? 0 : 7;
}
''')
rows=[]
try:
    for compiler in ('gcc','clang-22'):
        binary=LIVE/compiler
        build=[compiler,'-std=c11','-O1','-g','-fsanitize=address,undefined','-fno-omit-frame-pointer',
               '-I'+str(ROOT/'native/tests'),str(source),'-lm','-o',str(binary)]
        for label,args in [('compile-'+compiler,build),('run-'+compiler,[str(binary),str(ROOT/'bindings/java/src/test/resources/reserved-capsules.csv')])]:
            result=subprocess.run(args,capture_output=True,timeout=120)
            (LIVE/(label+'.log')).write_bytes(result.stdout+result.stderr)
            rows.append({'label':label,'command':args,'exit':result.returncode})
            assert result.returncode==0,(label,result.stderr.decode(errors='replace')[-1500:])
            print(label,'passed',flush=True)
finally:
    (LIVE/'commands.json').write_text(json.dumps(rows,indent=2)+'\n')
    shutil.copytree(LIVE,OUT/'oracle-sanitizers',dirs_exist_ok=True,ignore=shutil.ignore_patterns('gcc','clang-22'))
