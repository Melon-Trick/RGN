from pathlib import Path
import hashlib
import json
import subprocess

root = Path.cwd()
out = root / 'build/cbs-refinement-ablation-20261009/phase-ledger'
out.mkdir(exist_ok=True)
helper = out.parent / 'phase_profile.h'
source = out / 'ledger.cpp'
source.write_text(r'''#include "phase_profile.h"
#include <stdexcept>
using namespace rgn::coordination_detail::phase_profile;
struct Node { std::size_t serial; double cost, lowerBound; };
int main() {
    for (std::size_t scale : {1U, 2U, 7U}) for (bool refuse : {false, true}) {
        std::size_t expanded{};
        Session session(expanded);
        const auto spend=[&](std::size_t n){ for(std::size_t i=0;i<n*scale;++i){++expanded;charge();} };
        spend(1);
        {Scope phase(setup);spend(2);{Scope inner(bound);spend(3);}spend(4);}
        {ExpansionScope e;e.node(Node{5,8,9});selected(3,1,11);
         {Scope phase(split);spend(5);}child();child();
         {Scope phase(bound);spend(6);{Scope inner(assessment);spend(7);}spend(8);}e.complete();}
        {ExpansionScope e;e.node(Node{6,10,12});spend(9);e.complete();} // completed, zero child
        try {ExpansionScope e;e.node(Node{7,13,14});{Scope phase(split);spend(10);}
             if(refuse) { throw std::runtime_error("refusal"); }
             e.complete();}
        catch(const std::runtime_error&){}
        {Scope phase(retention);spend(11);}
        const std::array<std::size_t,phases> expected{10*scale,6*scale,17*scale,7*scale,15*scale,11*scale};
        const auto& e=ledger.expansions;
        if(ledger.work!=expected||ledger.phase!=other||ledger.total()!=66*scale||e.size()!=3
           ||e[0].children!=2||e[0].count!=3||e[0].family!=1||e[0].cost!=8||e[0].floor!=9||e[0].estimate!=11
           ||e[0].work!=26*scale||!e[0].complete||e[1].children||!e[1].complete||e[1].work!=9*scale
           ||e[2].children||e[2].complete==refuse||e[2].work!=10*scale)
            throw std::runtime_error("exclusive/nested/refusal/child accounting");
    }
}
''')
args = ['C:/Program Files/JetBrains/CLion 2025.3/bin/mingw/bin/g++.exe', '-std=c++20',
        '-O2', '-Wall', '-Wextra', '-Werror', '-I' + str(helper.parent), str(source), '-o', str(out / 'ledger.exe')]
with (out / 'compile.log').open('w') as log:
    subprocess.run(args, stdout=log, stderr=subprocess.STDOUT, check=True)
run = subprocess.run([str(out / 'ledger.exe')], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, check=True)
(out / 'run.log').write_bytes(run.stdout)
rows = [json.loads(line.removeprefix('RGN_CBS_PHASE_PROFILE')) for line in run.stdout.decode().splitlines()
        if line.startswith('RGN_CBS_PHASE_PROFILE')]
assert len(rows) == 6 and b'MISMATCH' not in run.stdout
(out / 'receipt.json').write_text(json.dumps({'cases':6, 'passed':True,
    'helper_sha256':hashlib.sha256(helper.read_bytes()).hexdigest()}, indent=2)+'\n')
print('6 independent phase ledger cases passed')
