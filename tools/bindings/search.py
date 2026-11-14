"""Generate the actual JNI static-factory value/callback boundary from C++ contracts."""
import argparse
from pathlib import Path
import re
import subprocess
from common import ROOT, Frontend, digest, owned, publish, verify
from cpp_values import ValueGraph
from cpp_callables import function, surface
from jni_values import copy_record, read_record, enum_name

CPP = "rgn_java::jni::navigation::factory::"
HEADER = "jni/navigation/search/factory.h"
PACKAGE = "rgn.internal.jni.navigation.search"
PREFIX = PACKAGE.replace('.', '/')
OUTPUT = ROOT / 'modules/rgn-java-bindings/src/generated/search'
TARGETS = {
    'rgn::SourceRevision': 'rgn/support/Revision',
    'rgn::SearchState': 'J', 'rgn::SearchAction': 'J',
    'rgn::SearchLimits': 'rgn/navigation/search/SearchQuery$Limits',
    'rgn::SearchStatus': 'rgn/navigation/search/SearchQuery$Phase',
    'rgn::SearchSourceStatus': 'rgn/navigation/search/SearchSpace$Availability',
    'rgn::SearchEvaluation': 'rgn/navigation/search/SearchSpace$Evaluation',
    'rgn::SearchTransition': 'rgn/navigation/search/SearchSpace$Transition',
    'rgn::SearchPathStep': 'rgn/navigation/search/SearchQuery$Step',
    **{CPP + native: 'rgn/navigation/search/' + java for native, java in (
        ('AlgorithmInput', 'SearchAlgorithm$Input'), ('AlgorithmSnapshot', 'SearchAlgorithm$Snapshot'),
        ('RegistryLimits', 'SearchRegistry$Limits'), ('DelegationLimits', 'SearchRegistry$DelegationLimits'))},
    CPP + 'OperationStatus': 'rgn/support/Status',
    CPP + 'RegistryReport': PREFIX + '/FactoryValues$Report',
    CPP + 'RegistryBuild': PREFIX + '/NativeRegistries$Build',
    CPP + 'DelegateBuild': PREFIX + '/FactoryValues$DelegateBuild'
}
LEAVES = ('std::size_t', 'std::uint64_t', 'double', 'bool', 'int',
          'std::shared_ptr<RegistryState>', 'std::shared_ptr<' + CPP + 'RegistryState>')
COUNTS = ('std::size_t', 'std::uint64_t')
SCALARS = (*COUNTS, 'double', 'bool', 'int')
ACTION = 'std::optional<rgn::SearchAction>'
# Export-role selection only; signatures still come from the C++ declarations.
EXPORTS = frozenset(('create', 'add', 'inspect', 'evaluate', 'expand', 'exhaustion',
                     'workspace', 'failure', 'offer', 'delegate', 'readDelegate',
                     'advanceDelegate', 'cancelDelegate', 'copyDelegate'))


def validate_exports(text):
    names = re.findall(r'\bnative\s+[\w.$<>\[\]]+\s+(\w+)\s*\(', text)
    if len(names) != len(EXPORTS) or set(names) != EXPORTS:
        raise RuntimeError('Unclassified native export/overload policy')


def inputs():
    paths = [Path(__file__).resolve(), *[ROOT / 'tools/bindings' / name for name in (
        'common.py', 'cpp_values.py', 'cpp_callables.py', 'jni_values.py', 'search.i', 'search_algorithm.java.in')],
        ROOT / 'modules/rgn-java-bindings/src/main/cpp' / HEADER,
        ROOT / 'modules/rgn-java-bindings/src/main/cpp/jni/support/generated_values.h',
        ROOT / '.clang-format', ROOT / '.clang-format-version']
    paths += [ROOT / 'modules/rgn-kernel/include/rgn' / name for name in (
        'planning/search.h', 'planning/search_registry.h', 'support/source_revision.h')]
    paths += [ROOT / 'modules/rgn-java-bindings/src/main/java/rgn' / name for name in (
        'support/Revision.java', 'support/Status.java', 'navigation/search/SearchQuery.java',
        'navigation/search/SearchRegistry.java', 'navigation/search/SearchSpace.java')]
    return {path.relative_to(ROOT).as_posix(): digest(path) for path in paths}


class Projection:
    def __init__(self, frontend):
        self.graph = ValueGraph(frontend, {name: HEADER for name in TARGETS}, LEAVES).load()
        query = surface(frontend, 'rgn::SearchQuery', 'rgn/planning/search.h')
        factory = function(frontend, 'rgn::SearchFactory', 'rgn/planning/search_registry.h')
        if factory.result != 'std::unique_ptr<SearchQuery>' or factory.parameters != (
                'SearchSpace &', 'SearchState', 'WorkBudget &', 'SearchLimits', 'std::pmr::memory_resource &'):
            raise RuntimeError('Unclassified native factory role')
        operations = [item for item in query.methods if not item.deleted]
        if {item.name for item in operations} != {'report', 'advance', 'cancel', 'copyPath'} or len(operations) != 4:
            raise RuntimeError('Unclassified query operation')
        self.operations = {item.name: query.method(item.name) for item in operations}
        if (not query.destructor or not query.destructor.declared_virtual
                or query.bases or query.fields or query.static_fields
                or any(item.static or item.access != 'public' for item in operations)
                or self.operations['advance'].type != 'SearchReport (std::uint64_t)'
                or self.operations['report'].type != 'SearchReport () const noexcept'
                or self.operations['cancel'].type != 'void () noexcept'
                or self.operations['copyPath'].type != 'SearchCopyStatus (std::span<SearchPathStep>) noexcept'):
            raise RuntimeError('Unclassified query signature/exception policy')
        for name in ('rgn::SearchState', 'rgn::SearchAction'):
            if self.graph.nodes[name] != ('record', [('value', 'std::uint64_t')]):
                raise RuntimeError('ID representation changed')
        if self.graph.nodes['rgn::SourceRevision'] != ('record', [
                ('identity', 'std::uint64_t'), ('revision', 'std::uint64_t')]):
            raise RuntimeError('External Revision identity policy changed')
        self.validate_external_values()

    def validate_external_values(self):
        # External Java values are compatibility inputs, not a second native
        # schema. Compare their simple declarations with the actual Clang model;
        # never emit a codec that only fails at a future GetMethodID/field lookup.
        # Unknown Java declaration forms are refused rather than parsed as C++.
        generated = {CPP + name for name in ('AlgorithmInput', 'AlgorithmSnapshot',
                                             'RegistryReport', 'RegistryBuild', 'DelegateBuild')}
        for name, (kind, fields) in self.graph.nodes.items():
            target = TARGETS[name]
            if name in generated or target == 'J':
                continue
            owner, _, nested = target.partition('$')
            path = ROOT / 'modules/rgn-java-bindings/src/main/java' / (owner + '.java')
            text = path.read_text(encoding='utf-8')
            short = nested or owner.split('/')[-1]
            if kind == 'enum':
                declaration = re.search(r'\benum\s+' + re.escape(short) + r'\s*\{([^{};]*)', text)
                if not declaration or any(not re.search(r'\b' + re.escape(enum_name(value)) + r'\b',
                                                        declaration.group(1)) for value in fields):
                    raise RuntimeError('Unclassified external enum mapping: ' + name)
            else:
                declaration = re.search(r'\brecord\s+' + re.escape(short) + r'\s*\(([^()]*)\)', text)
                expected = ','.join(self.java_type(t) + ' ' + field for field, t in fields)
                normalize = lambda value: re.sub(r'\s+', '', value).replace(
                    owner.split('/')[-1] + '.', '')
                if not declaration or normalize(declaration.group(1)) != normalize(expected):
                    raise RuntimeError('External record compatibility changed: ' + name)

    def descriptor(self, name):
        if name in COUNTS or TARGETS.get(name) == 'J': return 'J'
        if name in ('double', 'bool', 'int'): return {'double':'D', 'bool':'Z', 'int':'I'}[name]
        if name == ACTION: return 'Ljava/util/OptionalLong;'
        return 'L' + TARGETS[name] + ';'

    def java_type(self, name):
        if name in COUNTS or TARGETS.get(name) == 'J': return 'long'
        if name in ('double', 'bool', 'int'): return {'double':'double', 'bool':'boolean', 'int':'int'}[name]
        if name == ACTION: return 'OptionalLong'
        target = TARGETS[name].split('/')[-1].replace('$', '.')
        return target.removeprefix('SearchAlgorithm.').removeprefix('FactoryValues.')

    def records(self, names):
        result = []
        for name in names:
            kind, fields = self.graph.nodes[name]
            if kind != 'record': raise RuntimeError('Expected generated record')
            short = TARGETS[name].split('$')[-1]
            result.append('public record ' + short + '(' + ','.join(self.java_type(t) + ' ' + f for f,t in fields) + '){public ' + short + '{')
            for field, field_type in fields:
                if field_type not in SCALARS and TARGETS.get(field_type) != 'J':
                    result.append('Objects.requireNonNull(' + field + ');')
            result.append('}}\n')
        return ''.join(result)

    def read_expression(self, name, field, field_type):
        if field_type in COUNTS:
            if name == 'rgn::SourceRevision' or (name == CPP+'AlgorithmInput' and field == 'initial'):
                return 'std::bit_cast<std::uint64_t>(input.wide("' + field + '"))'
            return 'countValue<' + field_type + '>(input.wide("' + field + '"))'
        if TARGETS.get(field_type) == 'J':
            return field_type + '{std::bit_cast<std::uint64_t>(input.wide("' + field + '"))}'
        if field_type in ('double', 'bool', 'int'):
            return 'input.' + {'double':'number', 'bool':'flag', 'int':'integer'}[field_type] + '("' + field + '")'
        value = 'input.object("' + field + '","' + self.descriptor(field_type) + '")'
        if field_type == ACTION: return 'readAction(env,' + value + ')'
        return 'readValue<' + field_type + '>(env,' + value + ')'

    def copy_expression(self, name, field, field_type):
        member = 'value.' + field
        if field_type in COUNTS:
            return 'std::bit_cast<jlong>(' + member + ')' if name == 'rgn::SourceRevision' or (name == CPP+'AlgorithmInput' and field == 'initial') else 'countValue(' + member + ')'
        if TARGETS.get(field_type) == 'J': return 'std::bit_cast<jlong>(' + member + '.value)'
        if field_type == 'bool': return 'static_cast<jboolean>(' + member + '?JNI_TRUE:JNI_FALSE)'
        if field_type in ('int', 'double'): return member
        if field_type == ACTION: return 'copyAction(env,' + member + ')'
        return 'copyValue(env,' + member + ')'

    def codec(self):
        output = ['// Generated from C++ contracts. Do not edit.\n#pragma once\n#include "jni/support/generated_values.h"\n#include "jni/navigation/search/factory.h"\nnamespace ' + CPP[:-2] + '::values {\nusing rgn_java::jni::generated::countValue;\ntemplate<class T>struct Codec;\ntemplate<class T>T readValue(JNIEnv& env,jobject value){return Codec<T>::read(env,value);}\ntemplate<class T>jobject copyValue(JNIEnv& env,const T& value){return Codec<T>::copy(env,value);}\n',
            'inline std::optional<rgn::SearchAction> readAction(JNIEnv& env,jobject value){auto type=checked(env,env.FindClass("java/util/OptionalLong"));requireInstance(env,value,type);auto present=checked(env,env.GetMethodID(type,"isPresent","()Z"));auto get=checked(env,env.GetMethodID(type,"getAsLong","()J"));auto has=env.CallBooleanMethod(value,present);pending(env);if(!has)return {};auto bits=env.CallLongMethod(value,get);pending(env);return rgn::SearchAction{std::bit_cast<std::uint64_t>(bits)};}\n',
            'inline jobject copyAction(JNIEnv& env,const std::optional<rgn::SearchAction>& value){auto type=checked(env,env.FindClass("java/util/OptionalLong"));auto method=checked(env,env.GetStaticMethodID(type,value?"of":"empty",value?"(J)Ljava/util/OptionalLong;":"()Ljava/util/OptionalLong;"));return checked(env,value?env.CallStaticObjectMethod(type,method,std::bit_cast<jlong>(value->value)):env.CallStaticObjectMethod(type,method));}\n']
        for name, (kind, fields) in self.graph.nodes.items():
            if TARGETS[name] == 'J': continue
            target = TARGETS[name]
            output.append('template<>struct Codec<' + name + '>{\n')
            if kind == 'enum':
                output.append('static ' + name + ' read(JNIEnv& env,jobject value){' + ''.join(
                    'if(enumMatches(env,value,"' + target + '","' + enum_name(v) + '","L' + target + ';"))return ' + name + '::' + v + ';' for v in fields) + 'throw std::invalid_argument("Unknown callback enum");}\n')
                output.append('static jobject copy(JNIEnv& env,' + name + ' value){switch(value){' + ''.join(
                    'case ' + name + '::' + v + ':return enumValue(env,"' + target + '","' + enum_name(v) + '","L' + target + ';");' for v in fields) + '}throw std::invalid_argument("Unknown native enum");}\n};\n')
                continue
            if name == CPP+'RegistryBuild':
                output.append('static jobject copy(JNIEnv& env,const ' + name + '& value){LocalFrame frame(env,64);checked(env,frame.valid());auto code=copyValue(env,value.status);auto finish=[&](jobject peer){return construct(env,"' + target + '","(Lrgn/support/Status;JJLjava/util/Optional;)V",code,countValue(value.handleBytes),countValue(value.registryControlBytes),optional(env,peer));};if(!value.state)return frame.pop(finish(nullptr));return frame.pop(publishPeer(env,makeRegistryPeer(value.state),[&](jlong handle){return finish(construct(env,"' + PREFIX + '/NativeRegistries","(JL' + PREFIX + '/FactoryLifecycle;)V",handle,lifecycle(value.state)));}));}\n};\n')
                continue
            output.append(read_record(name, target, fields, lambda f,t: self.read_expression(name,f,t)))
            output.append(copy_record(name, target, fields, self.descriptor, lambda f,t: self.copy_expression(name,f,t)))
            output.append('};\n')
        output.append('template<class T>jobject copyScoped(JNIEnv& env,std::uint64_t token,const T& value) noexcept{LocalFrame frame(env,64);auto result=frame.valid()?invokeValue<jobject>(env,[&]{return copyValue(env,value);}):nullptr;if(env.ExceptionCheck()){failedConversion(token);if(auto* call=Call::current()){call->capture(frame);call->rethrow();}return nullptr;}return frame.pop(result);}\n}\n')
        return ''.join(output)

    def state(self):
        maximum = self.operations['advance'].parameters[0].name
        return ('interface State extends AutoCloseable { Snapshot report(); Snapshot advance(Context context,long ' + maximum + ');'
                'Status copy(Context context,PathSink output); Status cancel(); @Override void close(); }')

    def maps(self):
        output = []
        inputs = {'rgn::SearchLimits', 'rgn::SearchPathStep', CPP+'RegistryLimits', CPP+'DelegationLimits'}
        for name in self.graph.nodes:
            if TARGETS[name] == 'J': continue
            java = TARGETS[name].split('/')[-1].replace('$','.')
            for kind, value in (('jni','jobject'),('jtype',java),('jstype',java)):
                output.append('%typemap(' + kind + ') ' + name + ' "' + value + '";\n')
            output.append('%typemap(javain) ' + name + ' "Objects.requireNonNull($javainput)";\n')
            output.append('%typemap(javaout) ' + name + ' {return $jnicall;}\n')
            if name in inputs:
                output.append('%typemap(in) ' + name + ' {auto converted=rgn_java::jni::invokeValue<std::optional<' + name + '>>(*jenv,[&]{return std::optional<' + name + '>{' + CPP+'values::readValue<' + name + '>(*jenv,$input)};});if(jenv->ExceptionCheck() || !converted)return $null;$1=std::move(*converted);}\n')
            output.append('%typemap(out) ' + name + ' {$result=rgn_java::jni::invokeValue<jobject>(*jenv,[&]{return ' + CPP+'values::copyValue(*jenv,$1);});}\n')
            if name in ('rgn::SearchEvaluation','rgn::SearchSourceStatus',CPP+'OperationStatus',CPP+'AlgorithmSnapshot',CPP+'DelegateBuild'):
                output.append('%typemap(out) ' + name + ' {$result=' + CPP+'values::copyScoped(*jenv,static_cast<std::uint64_t>(jarg1),$1);}\n')
        return ''.join(output)

    def methods(self):
        algorithm = 'Lrgn/navigation/search/SearchAlgorithm;'
        input_type = self.descriptor(CPP+'AlgorithmInput')
        snapshot_type = self.descriptor(CPP+'AlgorithmSnapshot')
        lease = 'L'+PREFIX+'/FactoryLifecycle$Lease;'
        lifecycle = 'L'+PREFIX+'/FactoryLifecycle;'
        status = 'Lrgn/support/Status;'
        entries = {
            'create': '('+algorithm+input_type+'J'+lifecycle+')'+lease,
            'initial': '('+lease+')'+snapshot_type,
            'advance': '('+lease+'JJ)'+snapshot_type,
            'cancel': '('+lease+')'+status,
            'copy': '('+lease+'JJ)'+status,
            'consumer': '(L'+PREFIX+'/FactoryContext$ConsumerTarget;'
                        'Lrgn/navigation/search/SearchSpace$Transition;J)Z',
            'sink': '(Lrgn/navigation/search/SearchAlgorithm$PathSink;Lrgn/navigation/search/SearchQuery$Step;)Z'
        }
        result = ['// Generated callback descriptors; do not edit.\n#pragma once\n#include "jni/support/callback_dispatch.h"\nnamespace '+CPP[:-2]+'::values {\n',
                  'inline constexpr char callbackClass[]="'+PREFIX+'/FactoryCallbacks";\nstruct MethodIds {\n']
        result.append('MethodIds(JNIEnv& env,const CallbackDispatch& dispatch){'+''.join(
            name+'=dispatch.method(env,"'+name+'","'+signature+'");' for name,signature in entries.items())+'}\n')
        result.extend('jmethodID '+name+'{};\n' for name in entries)
        result.append('};\ninline jmethodID retirementMethod(JNIEnv& env,jobject value){auto type=checked(env,env.GetObjectClass(value));auto result=checked(env,env.GetMethodID(type,"retire","(L'+PREFIX+'/FactoryLifecycle$Storage;)Z"));env.DeleteLocalRef(type);return result;}\n}\n')
        return ''.join(result)

    def callbacks(self):
        maximum = self.operations['advance'].parameters[0].name
        snapshot_fields = self.graph.nodes[CPP+'AlgorithmSnapshot'][1]
        refusal = ','.join('input.revision()' if field == 'revision' else 'phase' if field == 'phase' else '0'
                           for field,_ in snapshot_fields)
        return '''// Generated from the native query roles; do not edit.
package '''+PACKAGE+''';
import java.util.Objects;
import rgn.internal.jni.support.NativeCallback;
import rgn.navigation.search.SearchAlgorithm;
import rgn.navigation.search.SearchQuery;
import rgn.navigation.search.SearchSpace;
import rgn.support.Status;
final class FactoryCallbacks extends NativeCallback {
    private FactoryCallbacks() {}
    private static SearchQuery.Phase refusal(Status code) {
        return switch(code) {
        case WORK_LIMIT -> SearchQuery.Phase.WORK_LIMIT;
        case MEMORY_LIMIT -> SearchQuery.Phase.MEMORY_LIMIT;
        case ALLOCATION_FAILURE -> SearchQuery.Phase.ALLOCATION_FAILURE;
        case CALLBACK_FAILURE -> SearchQuery.Phase.CALLBACK_FAILURE;
        case MISSING_DATA -> SearchQuery.Phase.MISSING_DATA;
        case STALE -> SearchQuery.Phase.STALE;
        case UNSUPPORTED -> SearchQuery.Phase.UNSUPPORTED;
        case NUMERIC_RANGE -> SearchQuery.Phase.NUMERIC_RANGE;
        case CANCELLED -> SearchQuery.Phase.CANCELLED;
        default -> SearchQuery.Phase.INVALID_SOURCE;
        };
    }
    private static SearchAlgorithm.Snapshot failed(SearchAlgorithm.Input input,Status code) {
        var phase=refusal(code);
        return new SearchAlgorithm.Snapshot('''+refusal+''');
    }
    static FactoryLifecycle.Lease create(SearchAlgorithm algorithm,SearchAlgorithm.Input input,long token,FactoryLifecycle life) {
        try { return life.create(algorithm,input,token); }
        catch(SearchQuery.SearchException error) {return life.refused(input,failed(input,error.status()));}
    }
    static SearchAlgorithm.Snapshot initial(FactoryLifecycle.Lease lease) {return lease.initial;}
    static SearchAlgorithm.Snapshot advance(FactoryLifecycle.Lease lease,long token,long '''+maximum+''') {
        try(var context=new FactoryContext.SearchView(lease,token)) {
            return Objects.requireNonNull(lease.state.advance(context,'''+maximum+'''));
        } catch(SearchQuery.SearchException error) {
            return failed(lease.input,error.status());
        }
    }
    static Status cancel(FactoryLifecycle.Lease lease) {
        try{return Objects.requireNonNull(lease.state.cancel());}
        catch(SearchQuery.SearchException error){return error.status();}
    }
    static Status copy(FactoryLifecycle.Lease lease,long token,long expected) {
        try(var context=new FactoryContext.SearchView(lease,token)) {
            return Objects.requireNonNull(lease.state.copy(context,new FactoryContext.Output(context,expected)));
        } catch(SearchQuery.SearchException error){return error.status();}
    }
    static boolean consumer(FactoryContext.ConsumerTarget target,SearchSpace.Transition transition,long token) {
        try(var context=new FactoryContext(target.lease(),token)) {return target.consumer().offer(transition,context);}
        catch(SearchQuery.SearchException error) {
            if(FactoryNative.failure(token)==Status.READY)throw error;
            return false;
        }
    }
    static boolean sink(SearchAlgorithm.PathSink output,SearchQuery.Step step){return output.offer(step);}
}
'''


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--verify',action='store_true')
    parser.add_argument('--swig',type=Path)
    parser.add_argument('--clang',default='clang++-22')
    parser.add_argument('--clang-java-home')
    parser.add_argument('--wsl',action='store_true')
    args = parser.parse_args()
    if args.verify:
        verify(OUTPUT,inputs()); print('Generated JNI search: inputs/outputs verified'); return
    if not args.swig or not args.clang_java_home: parser.error('Explicit local SWIG and frontend JDK required')
    frontend=Frontend(args.clang,args.clang_java_home,args.wsl)
    version=subprocess.check_output([str(args.swig.resolve()),'-version'],text=True,timeout=15)
    if 'SWIG Version 4.5.1' not in version: raise RuntimeError('SWIG4.5.1 required')
    stage=owned(ROOT/'build/gradle/products/rgn-java-bindings/generated/search-stage')
    if stage.exists(): raise RuntimeError('Unfinished search stage; inspect before retry')
    stage.mkdir(parents=True)
    try:
        model=Projection(frontend)
        (stage/'factory_values.h').write_text(model.codec(),encoding='utf-8')
        (stage/'factory_methods.h').write_text(model.methods(),encoding='utf-8')
        (stage/'factory_maps.i').write_text(model.maps(),encoding='utf-8')
        template=(ROOT/'tools/bindings/search_algorithm.java.in').read_text(encoding='utf-8')
        template=template.replace('@VALUES@',model.records((CPP+'AlgorithmInput',CPP+'AlgorithmSnapshot'))).replace('@STATE@',model.state())
        (stage/'SearchAlgorithm.java').write_text(template,encoding='utf-8')
        (stage/'FactoryValues.java').write_text('// Generated from C++ projections; do not edit.\npackage '+PACKAGE+';\n'
            'import java.util.Objects;\nimport rgn.support.Status;\nimport rgn.navigation.search.SearchAlgorithm.Snapshot;\n'
            'public final class FactoryValues {private FactoryValues(){}\n'
            +model.records((CPP+'RegistryReport',CPP+'DelegateBuild'))+'}\n',encoding='utf-8')
        (stage/'FactoryCallbacks.java').write_text(model.callbacks(),encoding='utf-8')
        subprocess.run([str(args.swig.resolve()),'-c++','-java','-Werror','-package',PACKAGE,
            '-I'+str(ROOT/'modules/rgn-java-bindings/src/main/cpp'),'-I'+str(stage),
            '-outdir',str(stage),'-o',str(stage/'factory_wrap.cpp'),'tools/bindings/search.i'],cwd=ROOT,check=True,timeout=60)
        expected={'factory_values.h','factory_methods.h','factory_maps.i','SearchAlgorithm.java',
                  'FactoryValues.java','FactoryCallbacks.java','FactoryNative.java','FactoryJni.java','factory_wrap.cpp'}
        actual = {path.name for path in stage.iterdir()}
        if actual != expected:
            raise RuntimeError('Unexpected factory output inventory: added=' + str(sorted(actual-expected))
                               + ', missing=' + str(sorted(expected-actual)))
        validate_exports((stage/'FactoryJni.java').read_text(encoding='utf-8'))
        for path in list(stage.iterdir()):
            if path.suffix=='.i':path.unlink();continue
            data=path.read_bytes().replace(b'\r\n',b'\n')
            if path.suffix=='.cpp':data=b'\n'.join(line.rstrip(b' \t') for line in data.splitlines()).rstrip()+b'\n'
            if path.suffix in ('.h','.java'):data=frontend.format(data,cpp=path.suffix=='.h')
            path.write_bytes(data)
            package='rgn/navigation/search' if path.name=='SearchAlgorithm.java' else PACKAGE.replace('.','/')
            folder=stage/('java/'+package if path.suffix=='.java' else 'cpp')
            folder.mkdir(parents=True,exist_ok=True)
            path.replace(folder/path.name)
        publish(OUTPUT,stage,inputs(),dict(swig='4.5.1',swig_sha256=digest(args.swig),clang=frontend.version))
        print('Generated actual static search binding from C++ contracts')
    finally:
        for path in sorted(stage.rglob('*'),key=lambda p:len(p.parts),reverse=True):
            if path.is_file() and not path.is_symlink():path.unlink()
            elif path.is_dir():path.rmdir()
        stage.rmdir()


if __name__=='__main__':main()
