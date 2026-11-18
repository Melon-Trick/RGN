"""Generate typed raw query values and endpoint signatures from the actual C++ projection."""
import argparse
from pathlib import Path
import search
import incremental
from common import ROOT,Frontend,digest,verify
from cpp_values import ValueGraph
from cpp_callables import surface
from jni_values import generate_bundle,enum_name
CPP='rgn_java::jni::navigation::raw::'
HEADER='jni/navigation/search/raw/query.h'
OUTPUT=ROOT/'modules/rgn-java-bindings/src/generated/raw'
PACKAGE=search.PACKAGE
PREFIX=search.PREFIX
TARGETS={
 **{name:incremental.TARGETS[name] for name in ('rgn::SourceRevision','rgn::SearchState','rgn::SearchAction',
 'rgn::SearchStatus','rgn::SearchSourceStatus','rgn::SearchPathStep','rgn::SearchPresence','rgn::SearchBound',
 'rgn::SearchArc','rgn::SearchAdjacency','rgn::IncrementalSearchRequest','rgn::IncrementalSearchLimits',
 'rgn::SearchStatistics',incremental.BASE+'OperationStatus')},
 **{name:search.TARGETS[name] for name in ('rgn::SearchEvaluation','rgn::SearchTransition','rgn::SearchLimits')},
 'rgn::SearchReport':PREFIX+'/RawValues$Search',
 'rgn::IncrementalSearchReport':PREFIX+'/RawValues$Incremental',
 **{CPP+name:PREFIX+'/RawValues$'+name for name in ('Limits','Controls','Metrics','StaticReport','IncrementalReport','Operation')}
}
EXPORTS=frozenset(('controls','ownerCallActive','openStatic','openIncremental','staticQuery','incrementalQuery','copyStatic','copyIncremental','mutate','failure','destroy','offerTransition','offerArc'))


def inputs():
 paths=[Path(__file__).resolve(),*[ROOT/'tools/bindings'/n for n in ('search.py','search_contract.py','incremental.py','common.py','cpp_values.py','cpp_callables.py','jni_values.py','jni_arguments.i','raw.i')],
 ROOT/'modules/rgn-java-bindings/src/main/cpp'/HEADER,
 ROOT/'modules/rgn-java-bindings/src/main/cpp/jni/navigation/search/factory.h',
 ROOT/'modules/rgn-java-bindings/src/main/cpp/jni/navigation/search/incremental/factory.h',
 ROOT/'modules/rgn-java-bindings/src/main/cpp/jni/support/generated_values.h',ROOT/'.clang-format',ROOT/'.clang-format-version']
 paths += [ROOT/'modules/rgn-kernel/include/rgn'/n for n in ('planning/search.h','planning/search_graph.h','planning/search_registry.h','planning/incremental_search.h','support/source_revision.h')]
 paths += [ROOT/'modules/rgn-java-bindings/src/main/java/rgn'/n for n in ('support/Status.java','support/Revision.java','navigation/search/SearchSpace.java','navigation/search/SearchQuery.java','navigation/search/IncrementalQuery.java','navigation/search/RevisableSearchGraph.java')]
 return {p.relative_to(ROOT).as_posix():digest(p) for p in paths}


class Projection(search.Projection):
 targets=TARGETS;cpp=CPP;header=HEADER
 short_owners=('RawValues',)
 callback_class='RawCallbacks'
 has_lifecycle=False
 generated_records={'rgn::SearchReport','rgn::IncrementalSearchReport',*[CPP+n for n in ('Limits','Controls','Metrics','StaticReport','IncrementalReport','Operation')]}
 input_values={'rgn::SearchLimits','rgn::IncrementalSearchRequest','rgn::IncrementalSearchLimits','rgn::SearchTransition','rgn::SearchArc',CPP+'Limits',CPP+'Operation'}
 scoped_values=set()
 def method_entries(self):
  space='Lrgn/navigation/search/SearchSpace;';graph='Lrgn/navigation/search/RevisableSearchGraph;'
  return {
   'spaceRevision':'('+space+')'+self.descriptor('rgn::SourceRevision'),
   'graphRevision':'('+graph+')'+self.descriptor('rgn::SourceRevision'),
   'spaceExhaustion':'('+space+')'+self.descriptor('rgn::SearchSourceStatus'),
   'graphExhaustion':'('+graph+')'+self.descriptor('rgn::SearchSourceStatus'),
   'evaluate':'('+space+'JJ)'+self.descriptor('rgn::SearchEvaluation'),
   'expand':'('+space+'JJ)'+self.descriptor('rgn::SearchSourceStatus'),
   'presence':'('+graph+'JJ)'+self.descriptor('rgn::SearchPresence'),
   'estimate':'('+graph+'JJJ)'+self.descriptor('rgn::SearchBound'),
   'arcs':'('+graph+'J'+self.descriptor('rgn::SearchAdjacency')+'J)'+self.descriptor('rgn::SearchSourceStatus')}
 def callbacks(self):
  # Operation roles come from the checked native source surfaces. Borrow policy
  # adds the token/context; result representations reuse the selected C++ types.
  result=['// Generated from the checked native source roles; do not edit.\npackage '+PACKAGE+';\n',
   'import java.lang.foreign.MemorySegment;\nimport java.util.Objects;\n',
   'import rgn.internal.jni.support.NativeCallback;\nimport rgn.internal.jni.support.NativeQueryContext;\n',
   'import rgn.navigation.search.SearchSpace;\nimport rgn.navigation.search.RevisableSearchGraph;\nimport rgn.support.Revision;\n',
   'final class RawCallbacks extends NativeCallback{private RawCallbacks(){}',
   'private record Context(NativeQueryContext value) implements SearchSpace.Context{',
   'public long remainingWork(){return value.remainingWork();}public boolean consume(long credits){return value.consume(credits);}',
   'public MemorySegment allocate(long bytes,long alignment){return value.allocate(bytes,alignment);}}']
  for prefix,owner in (('space','SearchSpace'),('graph','RevisableSearchGraph')):
   for role,method,native in (('Revision','revision','rgn::SourceRevision'),('Exhaustion','exhaustionStatus','rgn::SearchSourceStatus')):
    host='exhaustion' if method=='exhaustionStatus' else method
    result.append('static '+self.java_type(native)+' '+prefix+role+'('+owner+' source){return Objects.requireNonNull(source.'+host+'());}')
  roles=(
   ('evaluate','SearchSpace','rgn::SearchEvaluation','long state','state,new Context(context)'),
   ('expand','SearchSpace','rgn::SearchSourceStatus','long state','state,value->RawNative.offerTransition(context.token(),Objects.requireNonNull(value)),new Context(context)'),
   ('presence','RevisableSearchGraph','rgn::SearchPresence','long state','state,new Context(context)'),
   ('estimate','RevisableSearchGraph','rgn::SearchBound','long from,long to','from,to,new Context(context)'),
   ('arcs','RevisableSearchGraph','rgn::SearchSourceStatus','long state,RevisableSearchGraph.Adjacency direction','state,direction,value->RawNative.offerArc(context.token(),Objects.requireNonNull(value)),new Context(context)'))
  for name,owner,native,parameters,arguments in roles:
   result.append('static '+self.java_type(native)+' '+name+'('+owner+' source,'+parameters+',long token){try(var context=NativeQueryContext.open(token)){return source.'+name+'('+arguments+');}}')
  return ''.join(result)+'}\n'
 def maps(self):
  result=super().maps()
  for name in ('rgn::SearchTransition','rgn::SearchArc'):
   result+='%typemap(in) '+name+' {auto converted=rgn_java::jni::invokeValue<std::optional<'+name+'>>(*jenv,[&]{return std::optional<'+name+'>{'+CPP+'values::readValue<'+name+'>(*jenv,$input)};});if(jenv->ExceptionCheck() || !converted){'+CPP+'failedConversion(static_cast<std::uint64_t>(jarg1));return $null;}$1=std::move(*converted); }\n'
  return result
 def __init__(self,frontend):
  self.graph=ValueGraph(frontend,{name:HEADER for name in TARGETS},(*search.SCALARS,'jobject')).load()
  expected={
   # Partial navigation opts in through MovementSearchSpace. Java raw query
   # sources keep the native false default for skipping incomplete expansions.
   'rgn::SearchSpace':{'revision':'SourceRevision () const noexcept','exhaustionStatus':'SearchSourceStatus () const noexcept','skipIncompleteExpansions':'bool () const noexcept','evaluate':'SearchEvaluation (SearchState, WorkContext &)','expand':'SearchSourceStatus (SearchState, SearchTransitionSink &, WorkContext &)'},
   'rgn::RevisableSearchGraph':{'revision':'SourceRevision () const noexcept','exhaustionStatus':'SearchSourceStatus () const noexcept','presence':'SearchPresence (SearchState, WorkContext &) const','estimate':'SearchBound (SearchState, SearchState, WorkContext &) const','arcs':'SearchSourceStatus (SearchState, SearchAdjacency, SearchArcSink &, WorkContext &) const'}
  }
  for name,methods in expected.items():
   value=surface(frontend,name,'rgn/planning/search_graph.h')
   if value.fields or value.static_fields or value.bases or not value.destructor or not value.destructor.declared_virtual or len([m for m in value.methods if not m.deleted])!=len(methods) or any(value.method(n).type!=t or value.method(n).static or value.method(n).access!='public' for n,t in methods.items()):
    raise RuntimeError('Unclassified host search source role')
  for name,(kind,fields) in self.graph.nodes.items():
   if kind=='record' and any(t=='jobject' and (name not in (CPP+'StaticReport',CPP+'IncrementalReport') or f!='failure') for f,t in fields):
    raise RuntimeError('Unclassified JVM reference field')
  if self.graph.nodes[CPP+'Operation']!=('enum',['read','advance','cancel']):raise RuntimeError('Unclassified raw query operation')
  for name in ('rgn::SearchState','rgn::SearchAction'):
   if self.graph.nodes[name]!=('record',[('value','std::uint64_t')]):raise RuntimeError('ID representation changed')
  if self.graph.nodes['rgn::SourceRevision']!=('record',[('identity','std::uint64_t'),('revision','std::uint64_t')]):raise RuntimeError('Revision identity policy changed')
  self.validate_external_values()
 def java_type(self,name):
  return 'Optional<Throwable>' if name=='jobject' else super().java_type(name)
 def descriptor(self,name):
  return 'Ljava/util/Optional;' if name=='jobject' else super().descriptor(name)
 def copy_expression(self,name,field,typ):
  return 'optional(env,value.'+field+')' if typ=='jobject' else super().copy_expression(name,field,typ)
 def read_expression(self,name,field,typ):
  return 'optionalValue(env,input.object("'+field+'","Ljava/util/Optional;"))' if typ=='jobject' else super().read_expression(name,field,typ)


def main():
 parser=argparse.ArgumentParser(description=__doc__)
 parser.add_argument('--verify',action='store_true');parser.add_argument('--swig',type=Path)
 parser.add_argument('--clang',default='clang++-22');parser.add_argument('--clang-java-home');parser.add_argument('--wsl',action='store_true')
 args=parser.parse_args()
 if args.verify:verify(OUTPUT,inputs());print('Generated JNI raw queries: inputs/outputs verified');return
 if not args.swig or not args.clang_java_home:parser.error('Explicit local SWIG and frontend JDK required')
 frontend=Frontend(args.clang,args.clang_java_home,args.wsl)
 def emit():
  m=Projection(frontend)
  names=('rgn::SearchReport','rgn::IncrementalSearchReport',*[CPP+n for n in ('Limits','Controls','Metrics','StaticReport','IncrementalReport')])
  body=m.records(names)+'public enum Operation{'+','.join(enum_name(v) for v in m.graph.nodes[CPP+'Operation'][1])+'}'
  return {'raw_values.h':m.codec(),'raw_methods.h':m.methods(),'raw_maps.i':m.maps(),'RawCallbacks.java':m.callbacks(),'RawValues.java':'// Generated from C++ declarations; do not edit.\npackage '+PACKAGE+';\nimport java.util.Objects;\nimport java.util.Optional;\nimport rgn.support.Status;\nimport rgn.support.Revision;\nimport rgn.navigation.search.SearchQuery;\npublic final class RawValues{private RawValues(){}'+body+'}'}
 def validate(stage):search.validate_exports((stage/'RawJni.java').read_text(encoding='utf-8'),EXPORTS)
 generate_bundle(frontend,args.swig,OUTPUT,inputs,'raw','tools/bindings/raw.i',PACKAGE,emit,{'raw_wrap.cpp','RawNative.java','RawJni.java'},validate)
 print('Generated actual raw query boundary from C++ contracts')


if __name__=='__main__':main()
