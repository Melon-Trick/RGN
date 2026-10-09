from pathlib import Path
import hashlib
import json
import subprocess

root=Path.cwd()
out=root/'build/cbs-refinement-ablation-20261009/effect-ledger'
out.mkdir(exist_ok=True)
source=out/'effects.cpp'
source.write_text(r'''#include <rgn/motion/control/cbs/relative_conflicts/boolean_storage.h>
#include <rgn/motion/control/cbs/phase_profile.h>
#include <array>
#include <optional>
#include <stdexcept>
using namespace rgn::coordination_detail;
using namespace rgn::coordination_detail::phase_profile;
using Option=rgn::motion_detail::ReservationDepartureOption;
void require(bool ok){if(!ok)throw std::runtime_error("effect attribution");}
int main() {
 for (std::size_t scale:{1U,2U,7U}) {
  // Nested services and phase scopes, including exception restoration.
  std::size_t expanded{};Session session(expanded);
  const auto spend=[&](std::size_t n){for(std::size_t i=0;i<n*scale;++i){++expanded;charge();}};
  spend(1);
  {Scope p(bound);ServiceScope s(relativeMiss);spend(2);
   {ServiceScope nested(enrichment);spend(3);event(enrichBits,5);}
   try{Scope nested(assessment);ServiceScope q(contactMiss);spend(4);throw 1;}catch(int){}
   spend(5);}
  require(ledger.service==residual&&ledger.phase==other);
  require(ledger.serviceWork[other][residual]==scale);
  require(ledger.serviceWork[bound][relativeMiss]==7*scale);
  require(ledger.serviceWork[bound][enrichment]==3*scale);
  require(ledger.serviceWork[assessment][contactMiss]==4*scale);
  require(ledger.eventCounts[bound][enrichBits]==5&&ledger.total()==15*scale);
 }
 for (std::size_t scale:{1U,2U,7U}) {
  // Observe actual cache miss, positive enrichment, cached bit and eviction.
  std::size_t expanded{},calls{},enriched{};Session session(expanded);Scope p(bound);
  const auto spend=[&]{for(std::size_t i=0;i<scale;++i){++expanded;charge();}};
  ReservationRelativeConflictStorage<> cache(1,1000000,std::pmr::get_default_resource());
  const auto oracle=[&](auto,Option,auto,Option){++calls;spend();return std::optional<double>{0};};
  const auto enrich=[&](auto,auto,auto,auto,const auto&,auto,auto){++enriched;spend();return std::uint64_t{2};};
  require(cache.conflict(0,{0,0},1,{0,0},oracle,spend,enrich));
  require(cache.conflict(0,{0,1},1,{0,0},oracle,spend,enrich));
  require(cache.conflict(0,{1,0},1,{0,0},oracle,spend,enrich));
  require(calls==2&&enriched==2&&expanded==5*scale);
  require(ledger.eventCounts[bound][relativeHits]==1&&ledger.eventCounts[bound][relativeMisses]==2);
  require(ledger.eventCounts[bound][relativeEvictions]==1&&ledger.eventCounts[bound][enrichBits]==2);
  require(ledger.serviceWork[bound][relativeHit]==scale);
  require(ledger.serviceWork[bound][relativeMiss]==2*scale);
  require(ledger.serviceWork[bound][enrichment]==2*scale);
 }
 for(bool routes:{false,true}) {
  // Partition classification reads masks; it never queries geometry or costs.
  struct Node {struct {std::array<unsigned,3> routes;} constraints;std::size_t serial;double cost,lowerBound;};
  std::size_t expanded{};Session session(expanded);ExpansionScope e;
  const Node node{{{routes?3U:1U,1U,7U}},3,10,11};e.node(node);partition(node,0,1);e.complete();
  const auto& p=ledger.expansions.back();
  require(p.kind==(routes?1U:2U)&&p.fixedRoutes==(routes?1U:2U));
  require(p.routeChoices==(routes?6U:5U)&&p.firstChoices==(routes?2U:1U)&&p.secondChoices==1);
  require(expanded==0&&ledger.total()==0);
 }
}
''')
include=root/'build/cbs-refinement-ablation-20261009/effect-profile-ready-probe/include'
args=['C:/Program Files/JetBrains/CLion 2025.3/bin/mingw/bin/g++.exe','-std=c++20','-O2','-Wall','-Wextra','-Werror',
      '-I'+str(include),'-I'+str(root/'native/internal'),'-I'+str(root/'native/include'),str(source),'-o',str(out/'effects.exe')]
with (out/'compile.log').open('w') as log:subprocess.run(args,stdout=log,stderr=subprocess.STDOUT,check=True)
run=subprocess.run([str(out/'effects.exe')],capture_output=True,check=True)
(out/'run.log').write_bytes(run.stdout+run.stderr)
rows=[json.loads(line.removeprefix('RGN_CBS_PHASE_PROFILE')) for line in run.stderr.decode().splitlines()]
assert len(rows)==8
for row in rows:assert [sum(values) for values in row['service_work']]==row['work']
(out/'receipt.json').write_text(json.dumps({'passed':True,'cases':8,'categories':3,
    'helper_sha256':hashlib.sha256((include/'rgn/motion/control/cbs/phase_profile.h').read_bytes()).hexdigest()},indent=2)+'\n')
print('8 independent observer cases passed')
