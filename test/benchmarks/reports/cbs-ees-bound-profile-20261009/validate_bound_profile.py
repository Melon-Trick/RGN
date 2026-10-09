from pathlib import Path
import hashlib
import json
import subprocess

root = Path.cwd()
out = root / 'build/cbs-refinement-ablation-20261009/bound-ledger'
out.mkdir(exist_ok=True)
source = out / 'ledger.cpp'
helper = root / 'build/cbs-refinement-ablation-20261009/bound_profile.h'
source.write_text(r'''#include "bound_profile.h"
#include <array>
#include <stdexcept>
using namespace rgn::coordination_detail::bound_profile;
int main() {
    for (std::size_t scale : {1U, 2U, 7U})
        for (bool reversed : {false, true}) {
            std::size_t expanded{};
            std::array<int, 4> storage{};
            std::array<void*, 4> p{};
            for (std::size_t i=0;i<4;++i) p[i]=&storage[reversed?3-i:i];
            Session session(expanded);
            const auto spend=[&](std::size_t n){ for(std::size_t i=0;i<n*scale;++i){++expanded;charge();} };
            beginDomain();
            {BoundScope scope(p[0]);spend(3);scope.complete();}admitted(p[0]);enqueued(p[0]);popped(p[0]);
            {BoundScope scope(p[1]);spend(5);scope.complete();}admitted(p[1]);enqueued(p[1]);
            {BoundScope scope(p[2]);spend(2);scope.complete();}
            try {BoundScope scope(p[3]);spend(4);throw std::runtime_error("before completion");}
            catch(const std::runtime_error&){}
            {BoundScope scope(p[3]);spend(1);scope.complete();}admitted(p[3]);enqueued(p[3]);popped(p[3]);
            beginDomain();
            {BoundScope scope(p[0]);spend(6);scope.complete();}admitted(p[0]);enqueued(p[0]);
            {BoundScope scope(p[2]);spend(5);scope.complete();}admitted(p[2]); // charged admission, failed evaluation before enqueue
            if (ledger.records.size()!=7 || ledger.identities.size()!=6 || ledger.domain!=2
                || ledger.total!=26*scale || expanded!=ledger.total
                || !ledger.records[0].popped || ledger.records[5].popped
                || ledger.records[3].complete || ledger.records[3].charges!=4*scale
                || !ledger.records[4].popped || ledger.records[6].enqueued)
                throw std::runtime_error("lost refusal, reuse, domain or lifecycle event");
        }
}
''')
args = ['C:/Program Files/JetBrains/CLion 2025.3/bin/mingw/bin/g++.exe', '-std=c++20',
        '-O2', '-Wall', '-Wextra', '-Werror', '-I' + str(helper.parent), str(source), '-o', str(out / 'ledger.exe')]
with (out / 'compile.log').open('w') as log:
    subprocess.run(args, stdout=log, stderr=subprocess.STDOUT, check=True)
run = subprocess.run([str(out / 'ledger.exe')], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, check=True)
(out / 'run.log').write_bytes(run.stdout)
profiles = [json.loads(line.removeprefix('RGN_CBS_BOUND_PROFILE'))
            for line in run.stdout.decode().splitlines() if line.startswith('RGN_CBS_BOUND_PROFILE')]
assert len(profiles) == 6
assert b'MISMATCH' not in run.stdout
for row, scale in zip(profiles, (1,1,2,2,7,7), strict=True):
    assert row == {'total_charges': 26*scale, 'domains': 2, 'bound_calls': 7, 'bound_charges': 26*scale,
        'admitted_calls': 4, 'admitted_charges': 15*scale, 'popped_calls': 2, 'popped_charges': 4*scale,
        'queued_calls': 2, 'queued_charges': 11*scale, 'duplicate_calls': 1, 'duplicate_charges': 2*scale,
        'incomplete_calls': 2, 'incomplete_charges': 9*scale,
        'enqueue_refused_calls': 1, 'enqueue_refused_charges': 5*scale}
(out / 'receipt.json').write_text(json.dumps({'passed': True, 'cases': 6, 'profiles': profiles,
    'helper_sha256': hashlib.sha256(helper.read_bytes()).hexdigest(), 'compile': args,
    'axes': ['scale', 'address order', 'rejected address reuse', 'domain reuse',
             'duplicate', 'bound exception', 'admitted but not enqueued', 'disjoint charged ledger']}, indent=2) + '\n')
print('Six independent ledger cases passed, including failed enqueue after canonical admission')
