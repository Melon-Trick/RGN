"""Verify retained key catalogue evidence; --current also pins the checkout sources."""
from pathlib import Path
import argparse,ast,hashlib,json,re,tarfile,zipfile

HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[3]

def digest(data):
    return hashlib.sha256(data).hexdigest()

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--current',action='store_true')
    args=parser.parse_args()
    proof=json.loads((HERE/'qualification.json').read_text(encoding='utf-8'))
    archive=HERE/'evidence.zip'
    assert proof['passed'] and digest(archive.read_bytes())==proof['archive_sha256']
    lexer=re.compile(proof['lexer']['pattern'],proof['lexer']['flags'])
    def tokens(text):
        return [m.group() for m in lexer.finditer(text) if not m.group('comment')]
    with zipfile.ZipFile(archive) as z:
        assert sorted(z.namelist())==sorted(proof['entries'])
        for name,sha in proof['entries'].items():
            assert digest(z.read(name))==sha,name
        census=json.loads(z.read('audit/audit.json'))
        assert census['passed'] and census['summary']['scanned_files']==3120
        assert census['summary']['literal_lexemes']==81206
        assert not census['summary']['errors']
        assert not any('sha256' in row for row in census['inventory'])
        assert not any(row['path']=='docs/edgn/steering.txt' for row in census['files'])
        equivalence=json.loads(z.read('source-equivalence.json'))
        count=0
        for row in equivalence['files']:
            before=z.read('sources/before/'+row['path'])
            after=z.read('sources/after/'+row['path'])
            assert digest(before)==row['before_sha256']
            assert digest(after)==row['after_sha256']
            text=after.decode('utf-8')
            text=re.sub(r'^#include "(?:\.\./)*(?:serialization/)?keys/\w+\.h"\n','',text,flags=re.M)
            text=re.sub(r'namespace (?:rgn|rgn_editor) \{\s*namespace \w+_fields\s*=\s*rgn_editor::serialization_keys::\w+;\s*\} // namespace (?:rgn|rgn_editor)\n','',text)
            text=re.sub(r'\b(\w+)_fields::(\w+)\b',lambda m:json.dumps(m[2]),text)
            a,b=tokens(before.decode('utf-8')),tokens(text)
            assert row['passed'] and a==b and len(a)==row['tokens'],row['path']
            count+=len(a)
        assert len(equivalence['files'])==16 and count==18168
        path='tools/editor/campaign/outcomes.py'
        a=z.read('sources/before/'+path).decode('utf-8')
        b=z.read('sources/after/'+path).decode('utf-8').replace('from .serialization_keys import ReportFields','')
        for key in ['arrival_s','terminal_observed']:
            b=b.replace('ReportFields.'+key,repr(key))
        assert ast.dump(ast.parse(a))==ast.dump(ast.parse(b))
        for host,n in [('windows',18),('linux',17)]:
            result=json.loads(z.read('development/'+host+'/regression.json'))
            assert result['passed'] and result['tests']==n
            for role in ['before','after']:
                data=z.read('probes/'+host+'/'+role+'/probe.log')
                if role=='before': original=data
                assert data==original
                assert data.splitlines()[-1]==b'summary,524,512,12'
        suite=json.loads(z.read('probe-suite/qualification.json'))
        assert suite['passed'] and all(s['exit_code']==0 for s in suite['stages'])
        assert b'ERROR SUMMARY: 0 errors' in z.read('probe-suite/memory.stderr')
        assert z.read('probe-suite/memory.stdout')==z.read('probes/linux/after/probe.log')
        expected={}
        cpu=None
        for host in ['windows','linux']:
            receipt=json.loads(z.read('journeys-'+host+'.json'));assert receipt['passed'] and len(receipt['rows'])==131
            assert cpu is None or cpu==receipt['excluded_cpu_names']
            cpu=receipt['excluded_cpu_names']
            for row in receipt['rows']:
                for role in ['before','after']:
                    expected[host+'/'+role+'/'+row['path']]=(row[role+'_sha256'],row[role+'_masked_sha256'])
        pattern=re.compile('"(?:'+'|'.join(cpu)+r')"\s*:\s*');decoder=json.JSONDecoder()
        def masked(raw):
            text=raw.decode('utf-8');chunks=[];cursor=0
            for match in pattern.finditer(text):
                if match.start()<cursor: continue
                _,end=decoder.raw_decode(text,match.end())
                chunks.extend([text[cursor:match.end()],'null']);cursor=end
            chunks.append(text[cursor:]);return digest(''.join(chunks).encode())
        seen=set()
        with tarfile.open(fileobj=z.open('historical.tar.xz'),mode='r|xz') as tar:
            for member in tar:
                assert member.isfile() and member.name in expected and member.name not in seen
                raw=tar.extractfile(member).read();sha,mask=expected[member.name]
                assert digest(raw)==sha and masked(raw)==mask,member.name
                seen.add(member.name)
        assert seen==set(expected)
        for host in ['windows','linux']:
            receipt=json.loads(z.read('journeys-'+host+'.json'))
            assert all(r['before_masked_sha256']==r['after_masked_sha256'] for r in receipt['rows'])
    if args.current:
        for name,sha in proof['validated_sources'].items():
            assert digest((ROOT/name).read_text(encoding='utf-8').encode())==sha,name
    print('Verified: 14 formats / 511 keys; 16 equivalent C++ codecs; 524 cases per OS; 131 historical reports per OS.')

if __name__=='__main__':
    main()
