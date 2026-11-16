"""Generate the real JNI incremental factory boundary with shared value rendering."""
import argparse
from pathlib import Path
import search
from common import ROOT, Frontend, digest, verify
from cpp_values import ValueGraph
from cpp_callables import function, surface
from jni_values import enum_name, generate_bundle, phase_refusal

CPP='rgn_java::jni::navigation::incremental::'
BASE='rgn_java::jni::navigation::factory::'
HEADER='jni/navigation/search/incremental/factory.h'
OUTPUT=ROOT/'modules/rgn-java-bindings/src/generated/incremental'
PACKAGE=search.PACKAGE
PREFIX=search.PREFIX
TARGETS={
    **{name:search.TARGETS[name] for name in ('rgn::SourceRevision','rgn::SearchState','rgn::SearchAction',
        'rgn::SearchStatus','rgn::SearchSourceStatus','rgn::SearchPathStep',BASE+'AlgorithmSnapshot',BASE+'OperationStatus',BASE+'RegistryReport')},
    **{'rgn::'+native:'rgn/navigation/search/'+java for native,java in (
        ('IncrementalSearchRequest','IncrementalQuery$Request'),('IncrementalSearchLimits','IncrementalQuery$Limits'),
        ('IncrementalUpdateStatus','IncrementalQuery$Disposition'),('SearchPresence','RevisableSearchGraph$Presence'),
        ('SearchBound','RevisableSearchGraph$Bound'),('SearchArc','RevisableSearchGraph$Arc'),('SearchAdjacency','RevisableSearchGraph$Adjacency'),
        ('SearchStatistics','SearchQuery$Statistics'))},
    'rgn::SearchReport':PREFIX+'/IncrementalValues$NativeSearch',
    'rgn::IncrementalSearchReport':PREFIX+'/IncrementalValues$Report',
    **{CPP+native:'rgn/navigation/search/IncrementalAlgorithm$'+java for native,java in (
        ('Capabilities','Capabilities'),('AlgorithmInput','Input'),('AlgorithmSnapshot','Snapshot'),
        ('AlgorithmChange','Change'),('AlgorithmMutation','Mutation'),('Operation','Operation'))},
    CPP+'DelegateReport':PREFIX+'/IncrementalValues$DelegateReport',
    CPP+'DelegateMutation':PREFIX+'/IncrementalValues$DelegateMutation'
}
EXPORTS=frozenset(('add','presence','estimate','arcs','exhaustion','workspace','failure','reject','changedState',
    'remainingSteps','offer','delegate','readDelegate','advanceDelegate','cancelDelegate','mutateDelegate','releaseDelegate','copyDelegate'))


def inputs():
    paths=[Path(__file__).resolve(),*[ROOT/'tools/bindings'/name for name in (
        'search.py','search_contract.py','common.py','cpp_values.py','cpp_callables.py','jni_values.py','jni_arguments.i',
        'incremental.i','incremental_algorithm.java.in')],ROOT/'modules/rgn-java-bindings/src/main/cpp'/HEADER,
        ROOT/'modules/rgn-java-bindings/src/main/cpp/jni/navigation/search/factory.h',
        ROOT/'modules/rgn-java-bindings/src/main/cpp/jni/support/generated_values.h',
        ROOT/'.clang-format',ROOT/'.clang-format-version']
    paths += [ROOT/'modules/rgn-kernel/include/rgn'/name for name in ('planning/search.h','planning/search_graph.h',
        'planning/incremental_search.h','support/source_revision.h')]
    paths += [ROOT/'modules/rgn-java-bindings/src/main/java/rgn'/name for name in ('support/Revision.java',
        'support/Status.java','navigation/search/SearchQuery.java','navigation/search/SearchSpace.java',
        'navigation/search/IncrementalQuery.java','navigation/search/RevisableSearchGraph.java')]
    paths += [ROOT/'modules/rgn-java-bindings/src/generated/search/java'/name for name in (
        'rgn/navigation/search/SearchAlgorithm.java',PREFIX+'/FactoryValues.java')]
    return {path.relative_to(ROOT).as_posix():digest(path) for path in paths}


class Projection(search.Projection):
    targets=TARGETS
    cpp=CPP
    header=HEADER
    short_owners=('IncrementalAlgorithm','IncrementalValues')
    callback_class='IncrementalCallbacks'
    has_lifecycle=False
    generated_records={'rgn::SearchReport','rgn::IncrementalSearchReport',*[CPP+name for name in (
        'Capabilities','AlgorithmInput','AlgorithmSnapshot','AlgorithmChange','AlgorithmMutation','Operation',
        'DelegateReport','DelegateMutation')]}
    external_sources={owner:ROOT/'modules/rgn-java-bindings/src/generated/search/java'/(owner+'.java')
        for owner in ('rgn/navigation/search/SearchAlgorithm',PREFIX+'/FactoryValues')}
    input_values={'rgn::IncrementalSearchLimits','rgn::SearchPathStep','rgn::SearchAdjacency',CPP+'Capabilities'}
    scoped_values={'rgn::SearchPresence','rgn::SearchBound','rgn::SearchSourceStatus',BASE+'OperationStatus',CPP+'DelegateReport',CPP+'DelegateMutation'}

    def __init__(self,frontend):
        self.graph=ValueGraph(frontend,{name:HEADER for name in TARGETS},search.SCALARS).load()
        factory=function(frontend,'rgn::IncrementalSearchFactory','rgn/planning/incremental_search.h')
        if factory.result!='std::unique_ptr<IncrementalSearchSession>' or factory.parameters!=(
                'std::shared_ptr<const RevisableSearchGraph>','IncrementalSearchRequest','IncrementalSearchLimits',
                'WorkBudget &','std::pmr::memory_resource &'):
            raise RuntimeError('Unclassified incremental factory role')
        owner=surface(frontend,'rgn::IncrementalSearchSession','rgn/planning/incremental_search.h')
        expected={'report':'IncrementalSearchReport () const noexcept','advance':'IncrementalSearchReport (std::uint64_t)',
            'update':'IncrementalSearchUpdate (std::shared_ptr<const RevisableSearchGraph>, const SearchChangeSet &, IncrementalSearchRequest, WorkBudget &)',
            'reanchor':'IncrementalSearchUpdate (IncrementalSearchRequest, WorkBudget &)',
            'refresh':'IncrementalSearchUpdate (IncrementalSearchRequest, WorkBudget &)',
            'cancel':'void () noexcept','copyPath':'SearchCopyStatus (std::span<SearchPathStep>) noexcept'}
        if owner.bases or owner.fields or owner.static_fields or not owner.destructor or not owner.destructor.declared_virtual:
            raise RuntimeError('Unclassified incremental owner shape')
        methods=[item for item in owner.methods if not item.deleted]
        if len(methods)!=len(expected) or {item.name for item in methods}!=set(expected):
            raise RuntimeError('Unclassified incremental operation')
        self.operations={name:owner.method(name) for name in expected}
        if any(item.static or item.access!='public' or item.type!=expected[name] for name,item in self.operations.items()):
            raise RuntimeError('Unclassified incremental signature policy')
        for name in ('rgn::SearchState','rgn::SearchAction'):
            if self.graph.nodes[name]!=('record',[('value','std::uint64_t')]):raise RuntimeError('ID representation changed')
        if self.graph.nodes['rgn::SourceRevision']!=('record',[('identity','std::uint64_t'),('revision','std::uint64_t')]):
            raise RuntimeError('External Revision identity policy changed')
        if self.graph.nodes[CPP+'Operation']!=('enum',['update','reanchor','refresh']):
            raise RuntimeError('Unclassified incremental mutation role')
        if self.graph.nodes[CPP+'Capabilities']!=('record',[('movingStart','bool'),('refresh','bool')]):
            raise RuntimeError('Unclassified capability policy')
        self.validate_external_values()

    def state(self):
        maximum=self.operations['advance'].parameters[0].name
        return ('interface State extends AutoCloseable {Snapshot report(); Snapshot advance(Context context,long '+maximum+');'
            'Mutation mutate(Context context,Change change); Status copy(Context context,SearchAlgorithm.PathSink sink);'
            'Status cancel(); @Override void close();}')

    def method_entries(self):
        lease='L'+PREFIX+'/IncrementalLifecycle$Lease;'
        snapshot=self.descriptor(CPP+'AlgorithmSnapshot')
        return {'create':'(Lrgn/navigation/search/IncrementalAlgorithm;'+self.descriptor(CPP+'AlgorithmInput')+'JL'+PREFIX+'/FactoryLifecycle;)'+lease,
            'initial':'('+lease+')'+snapshot,'advance':'('+lease+'JJ)'+snapshot,
            'cancel':'('+lease+')Lrgn/support/Status;','copy':'('+lease+'JJ)Lrgn/support/Status;',
            'mutate':'('+lease+'J'+self.descriptor(CPP+'AlgorithmChange')+')'+self.descriptor(CPP+'AlgorithmMutation'),
            'consumer':'(L'+PREFIX+'/IncrementalContext$ConsumerTarget;Lrgn/navigation/search/RevisableSearchGraph$Arc;J)Z',
            'sink':'(Lrgn/navigation/search/SearchAlgorithm$PathSink;Lrgn/navigation/search/SearchQuery$Step;)Z'}

    def failed(self,name,revision):
        kind,fields=self.graph.nodes[name]
        if kind!='record':raise RuntimeError('Expected fallback record')
        values=[]
        for field,typ in fields:
            if typ=='rgn::SourceRevision':value=revision
            elif typ=='rgn::SearchStatus':value='phase'
            elif typ=='bool':value='false'
            elif typ in search.SCALARS:value='0'
            elif self.graph.nodes.get(typ,('',))[0]=='record':value=self.failed(typ,revision)
            else:raise RuntimeError('Unclassified fallback representation: '+typ)
            values.append(value)
        return 'new '+self.targets[name].split('/')[-1].replace('$','.')+'('+','.join(values)+')'

    def callbacks(self):
        # Typed native roles select the bridge operations; DTO fields are emitted
        # only from Clang, including the refused-state fallback constructors.
        failed=self.failed(CPP+'AlgorithmSnapshot','input.request().revision()')
        switch=phase_refusal()
        return ('// Generated incremental callback roles; do not edit.\npackage '+PACKAGE+';\n'
            'import java.util.Objects;\nimport rgn.internal.jni.support.NativeCallback;\n'
            'import rgn.navigation.search.IncrementalAlgorithm;\nimport rgn.navigation.search.IncrementalQuery;\n'
            'import rgn.navigation.search.RevisableSearchGraph;\nimport rgn.navigation.search.SearchAlgorithm;\n'
            'import rgn.navigation.search.SearchQuery;\nimport rgn.support.Status;\n'
            'final class IncrementalCallbacks extends NativeCallback {private IncrementalCallbacks(){}\n'+switch+
            'private static IncrementalAlgorithm.Snapshot failed(IncrementalAlgorithm.Input input,Status code){var phase=refusal(code);return '+failed+';}\n'
            'static IncrementalLifecycle.Lease create(IncrementalAlgorithm algorithm,IncrementalAlgorithm.Input input,long token,FactoryLifecycle life){'
            'try{return IncrementalLifecycle.create(life,algorithm,input,token);}catch(SearchQuery.SearchException error){return IncrementalLifecycle.refused(life,input,failed(input,error.status()));}}\n'
            'static IncrementalAlgorithm.Snapshot initial(IncrementalLifecycle.Lease lease){return lease.initial;}\n'
            'static IncrementalAlgorithm.Snapshot advance(IncrementalLifecycle.Lease lease,long token,long maximum){'
            'try(var context=new IncrementalContext(lease,token)){return Objects.requireNonNull(lease.state.advance(context,maximum));}'
            'catch(SearchQuery.SearchException error){return failed(lease.input,error.status());}}\n'
            'static IncrementalAlgorithm.Mutation mutate(IncrementalLifecycle.Lease lease,long token,IncrementalAlgorithm.Change change){'
            'try(var context=new IncrementalContext(lease,token)){var result=Objects.requireNonNull(lease.state.mutate(context,change));'
            'if(result.disposition()==IncrementalQuery.Disposition.ACCEPTED)lease.input=new IncrementalAlgorithm.Input(change.graph(),change.request(),lease.input.limits());return result;}'
            'catch(SearchQuery.SearchException error){return new IncrementalAlgorithm.Mutation(IncrementalQuery.Disposition.REFUSED,refusal(error.status()),failed(lease.input,error.status()));}}\n'
            'static Status cancel(IncrementalLifecycle.Lease lease){try{return Objects.requireNonNull(lease.state.cancel());}catch(SearchQuery.SearchException error){return error.status();}}\n'
            'static Status copy(IncrementalLifecycle.Lease lease,long token,long expected){try(var context=new IncrementalContext(lease,token))'
            '{return Objects.requireNonNull(lease.state.copy(context,new FactoryContext.Output(context,expected)));}catch(SearchQuery.SearchException error){return error.status();}}\n'
            'static boolean consumer(IncrementalContext.ConsumerTarget target,RevisableSearchGraph.Arc arc,long token){'
            'try(var context=new FactoryContext(target.lease(),token,IncrementalContext.ACCESS)){return target.consumer().offer(arc,context);}'
            'catch(SearchQuery.SearchException error){if(IncrementalNative.failure(token)==Status.READY)throw error;return false;}}\n'
            'static boolean sink(SearchAlgorithm.PathSink output,SearchQuery.Step step){return output.offer(step);}\n}\n')


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--verify',action='store_true');parser.add_argument('--swig',type=Path)
    parser.add_argument('--clang',default='clang++-22');parser.add_argument('--clang-java-home');parser.add_argument('--wsl',action='store_true')
    args=parser.parse_args()
    if args.verify:verify(OUTPUT,inputs());print('Generated JNI incremental: inputs/outputs verified');return
    if not args.swig or not args.clang_java_home:parser.error('Explicit local SWIG and frontend JDK required')
    frontend=Frontend(args.clang,args.clang_java_home,args.wsl)
    def emit():
        model=Projection(frontend)
        names=tuple(CPP+name for name in ('Capabilities','AlgorithmInput','AlgorithmSnapshot','AlgorithmChange','AlgorithmMutation'))
        records=model.records(names)+'public enum Operation{'+','.join(enum_name(value) for value in model.graph.nodes[CPP+'Operation'][1])+'}'
        template=(ROOT/'tools/bindings/incremental_algorithm.java.in').read_text(encoding='utf-8')
        template=template.replace('@VALUES@',records).replace('@STATE@',model.state())
        values=model.records(('rgn::SearchReport','rgn::IncrementalSearchReport',CPP+'DelegateReport',CPP+'DelegateMutation'))
        return {'incremental_values.h':model.codec(),'incremental_methods.h':model.methods(),'incremental_maps.i':model.maps(),
            'IncrementalAlgorithm.java':template,'IncrementalCallbacks.java':model.callbacks(),
            'IncrementalValues.java':'// Generated from C++ declarations; do not edit.\npackage '+PACKAGE+';\n'
                'import java.util.Objects;\nimport rgn.support.Revision;\nimport rgn.support.Status;\n'
                'import rgn.navigation.search.SearchQuery;\nimport rgn.navigation.search.IncrementalQuery;\n'
                'public final class IncrementalValues{private IncrementalValues(){}'+values+'}'}
    def validate(stage):
        search.validate_exports((stage/'IncrementalJni.java').read_text(encoding='utf-8'),EXPORTS)
    generate_bundle(frontend,args.swig,OUTPUT,inputs,'incremental','tools/bindings/incremental.i',PACKAGE,
        emit,{'incremental_wrap.cpp','IncrementalNative.java','IncrementalJni.java'},validate)
    print('Generated actual incremental factory boundary from C++ contracts')


if __name__=='__main__':main()
