import json
import shlex
import subprocess
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
OUT=Path(__file__).resolve().parent
BUILD=ROOT/'build/Windows/editor'
entries=json.loads((BUILD/'compile_commands.json').read_text(encoding='utf-8'))
entry=next(row for row in entries if row['file'].endswith('/planning/search/search_context.cpp'))
text=(ROOT/'native/src/planning/search/search_context.cpp').read_text(encoding='utf-8')
needle='std::optional<GridNeighbourSupport> support) {\n'
assert text.count(needle)==1
source=OUT/'uncached-support.cpp'
source.write_text(text.replace(needle,needle+'    support.reset();\n'),encoding='utf-8')
args=shlex.split(entry['command']);compiler=args[0]
obj=source.with_suffix('.obj')
args[args.index('-c')+1]=str(source);args[args.index('-o')+1]=str(obj)
subprocess.run(args,cwd=BUILD,check=True)
ninja=(BUILD/'build.ninja').read_text(encoding='utf-8').split('build tools/editor/rgn.editor-report.exe:',1)[1]
libs=next(line.split(' = ',1)[1] for line in ninja.splitlines() if line.startswith('  LINK_LIBRARIES = ')).split()
exe=OUT/'uncached-support.exe'
test=BUILD/'native/tests/CMakeFiles/rgn.grid-neighbour-support.dir/grid_neighbour_support_tests.cpp.obj'
subprocess.run([compiler,'-O3','-DNDEBUG',str(test),str(obj),'-o',str(exe),*libs],cwd=BUILD,check=True)
result=subprocess.run([str(exe)],capture_output=True,text=True,encoding='utf-8',timeout=60)
(OUT/'mutation.log').write_text(result.stdout+result.stderr,encoding='utf-8')
assert result.returncode==1 and 'expansion support must not repeat clearance queries' in result.stderr,result
(OUT/'mutation.json').write_text(json.dumps({'passed':True,'kind':'private fault injection restores redundant geometric queries; not a new behavior defect','exit_code':result.returncode,'build_command':args},indent=2),encoding='utf-8')
print(result.stdout+result.stderr)
