"""Verify actual native/transport receipts and complete observed journeys."""
from pathlib import Path
import argparse,csv,hashlib,io,itertools,json,math,re,zipfile,xml.etree.ElementTree as ET

def transcript(z,label,name):
 xml=ET.fromstring(z.read(label+'/tests.xml'))
 return next(case.find('system-out').text or '' for case in xml.findall('testcase') if case.get('name')==name)
def suite(z,label,count):
 report=json.loads(z.read(label+'/regression.json'));assert report['passed'] and len(report['selected_tests'])==count
 xml=ET.fromstring(z.read(label+'/tests.xml'));assert len(xml.findall('testcase'))==count and not xml.findall('.//failure')
 return xml

def receipts(text,port,expected):
 actual={}
 for name,scale,reverse,status in re.findall(r'composition_'+port+r' (\S+) scale=(\S+) reverse=(\S+) status=(\d+)',text):
  key=(name,float(scale),reverse in ['1','true']);value=int(status)
  assert key not in actual or actual[key]==value
  actual[key]=value
 assert actual==expected,(port,len(actual),set(expected)-set(actual))

def trace(data, terminal):
 groups={}
 for row in csv.DictReader(io.StringIO(data.decode())):
  key=(float(row['scale']),int(row['turn']),int(row['reverse']),int(row['count']))
  frame=int(row['frame']);agent=int(row['agent'])
  values=groups.setdefault(key,{}).setdefault(frame,{})
  assert agent not in values;values[agent]=row
 assert len(groups)==24 and set(groups)==set(terminal)
 arrivals=0;minimum=float('inf')
 for key,frames in groups.items():
  assert sorted(frames)==list(range(len(frames))) and len(frames)>1
  assert len(frames)==terminal[key]+2
  count=key[-1];arrivals+=count
  for members in frames.values():assert set(members)==set(range(count))
  for index in range(len(frames)-1):
   before,after=frames[index],frames[index+1]
   for first,second in itertools.combinations(range(count),2):
    origin=[float(before[first][axis])-float(before[second][axis]) for axis in ['x','y','z']]
    end=[float(after[first][axis])-float(after[second][axis]) for axis in ['x','y','z']]
    direction=[b-a for a,b in zip(origin,end)];squared=sum(v*v for v in direction)
    fraction=max(0.,min(1.,-sum(a*b for a,b in zip(origin,direction))/squared)) if squared else 0.
    gap=math.sqrt(sum((a+fraction*b)**2 for a,b in zip(origin,direction)))-float(before[first]['radius'])-float(before[second]['radius'])
    assert gap>0,(key,index,first,second,gap);minimum=min(minimum,gap)
 assert arrivals==84
 return minimum

def main():
 parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--current',action='store_true');args=parser.parse_args()
 folder=Path(__file__).resolve().parent;proof=json.loads((folder/'qualification.json').read_text());archive=folder/'evidence.zip'
 assert proof['passed'] and hashlib.sha256(archive.read_bytes()).hexdigest()==proof['archive_sha256']
 with zipfile.ZipFile(archive) as z:
  assert set(z.namelist())=={row['path'] for row in proof['files']}
  for row in proof['files']:assert hashlib.sha256(z.read(row['path'])).hexdigest()==row['sha256'],row['path']
  resource=z.read('sources/bindings/java/src/test/resources/composition-capabilities.csv');assert b'\r' not in resource
  rows=list(csv.reader(line for line in resource.decode().splitlines() if not line.startswith('#')));assert len(rows)==8
  native={(row[0],scale,reverse):int(row[5]) for row in rows for scale in [.5,1.,2.] for reverse in [False,True]}
  host={(row[0],scale,reverse):int(row[6]) for row in rows for scale in [.5,1.,2.] for reverse in [False,True]}
  for platform in ['windows','linux']:
   suite(z,platform,13);suite(z,'capsules/'+platform,2)
   for port,test in [('cpp','rgn.stationary-cohort-owner'),('c','rgn.c-api-stationary-cohort'),('studio','rgn.editor-cohort-publication')]:receipts(transcript(z,platform,test),port,host if port=='studio' else native)
   java=z.read(platform+'/java.log').decode();assert 'RGN Java binding test suite passed' in java and 'verifyPublication' in java;receipts(java,'java',native)
   journey=transcript(z,platform,'rgn.reservation-arrival-engine')
   admitted=re.findall(r'composition scale=(\S+) turn=(\d+) reverse=(\d+) count=(\d+) admission=(\d+) routes=(\d+) conflicts=(\d+)',journey)
   assert len(admitted)==24 and all(int(row[4])==0 and int(row[5])==int(row[3]) for row in admitted)
   assert sum(int(row[3]) for row in admitted)==84 and all(int(row[6])>0 for row in admitted if int(row[3])==6)
   assert len(re.findall(r'composition .* frames=\d+',journey))==24
   refused=re.findall(r'composition_refusal .* status=(\d+)',journey);assert len(refused)==24 and set(refused)=={'4'}
   assert len(re.findall(r'perturb reverse=',journey))==8
   terminal={(float(a),int(b),int(c),int(d)):int(e) for a,b,c,d,e in re.findall(r'composition scale=(\S+) turn=(\d+) reverse=(\d+) count=(\d+) frames=(\d+)',journey)}
   gap=trace(z.read('trace/'+platform+'.csv'),terminal);print(platform,'84 new arrivals, 24 explicit refusals, minimum observed swept gap',gap)
  xml=ET.fromstring(z.read('historical/windows/tests.xml'));assert len(xml.findall('testcase'))==51 and not xml.findall('.//failure')
  assert not json.loads(z.read('historical/windows/regression.json'))['passed']
  suite(z,'historical/linux',31)
  for label,indices in [('review/common',{1,2,3}),('review/engine',{0})]:
   review=json.loads(z.read(label+'/qualification.json'))
   stages=[s for s in review['stages'] if int(s['name'].split('-')[1]) in indices]
   assert len(stages)==3*len(indices) and all(s['exit_code']==0 for s in stages)
  if args.current:
   for source in proof['sources']:assert (folder.parents[3]/source).read_bytes().replace(b'\r\n',b'\n')==z.read('sources/'+source).replace(b'\r\n',b'\n'),source
 print('Verified: native51 Windows/31 Linux historical, final13 and capsule2 per OS, 48 capability variations per port/OS, Java/FFM/publication, 24 complete simple/dense journeys and 24 refusals, perturbations, 12 clean current Clang stages. Qualification is bounded to existing contracts.')
if __name__=='__main__':main()
