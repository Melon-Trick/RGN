"""Generate the actual JNI static-factory value/callback boundary from C++ contracts."""
import argparse
from pathlib import Path
import re
from common import ROOT, Frontend, digest, verify
from cpp_values import ValueGraph
from cpp_callables import function, surface
from jni_values import copy_record, read_record, enum_name, generate_bundle, phase_refusal

CPP = "rgn_java::jni::navigation::factory::"
HEADER = "jni/navigation/search/factory.h"
PACKAGE = "rgn.internal.jni.navigation.search"
PREFIX = PACKAGE.replace('.', '/')
OUTPUT = ROOT / 'modules/rgn-java-bindings/src/generated/search'
SELECTION = 'rgn_java::jni::navigation::RegistrySelection'
REGISTRY_ROLES = {
    'std::shared_ptr<const rgn::SearchRegistry>': 'search',
    'std::shared_ptr<const rgn::IncrementalSearchRegistry>': 'repair',
}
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
    CPP + 'RegistryControls': PREFIX + '/FactoryValues$Controls',
    CPP + 'RegistryBuild': PREFIX + '/NativeRegistries$Build',
    CPP + 'DelegateBuild': PREFIX + '/FactoryValues$DelegateBuild'
}
TARGETS[SELECTION] = PREFIX + '/FactoryValues$Selection'
LEAVES = ('std::size_t', 'std::uint64_t', 'double', 'bool', 'int',
          'std::shared_ptr<RegistryState>', 'std::shared_ptr<' + CPP + 'RegistryState>', *REGISTRY_ROLES)
COUNTS = ('std::size_t', 'std::uint64_t')
SCALARS = (*COUNTS, 'double', 'bool', 'int')
ACTION = 'std::optional<rgn::SearchAction>'
# Export-role selection only; signatures still come from the C++ declarations.
EXPORTS = frozenset(('controls', 'create', 'add', 'inspect', 'evaluate', 'expand', 'exhaustion',
                     'workspace', 'failure', 'reject', 'offer', 'delegate', 'readDelegate',
                     'advanceDelegate', 'cancelDelegate', 'copyDelegate'))


def validate_exports(text, exports=EXPORTS):
    names = re.findall(r'\bnative\s+[\w.$<>\[\]]+\s+(\w+)\s*\(', text)
    if len(names) != len(exports) or set(names) != exports:
        raise RuntimeError('Unclassified native export/overload policy')


def inputs():
    paths = [Path(__file__).resolve(), *[ROOT / 'tools/bindings' / name for name in (
        'common.py', 'cpp_values.py', 'cpp_callables.py', 'jni_values.py', 'jni_arguments.i', 'search.i', 'search_algorithm.java.in')],
        ROOT / 'modules/rgn-java-bindings/src/main/cpp' / HEADER,
        ROOT / 'modules/rgn-java-bindings/src/main/cpp/jni/navigation/search/registry.h',
        ROOT / 'modules/rgn-java-bindings/src/main/cpp/jni/support/generated_values.h',
        ROOT / '.clang-format', ROOT / '.clang-format-version']
    paths += [ROOT / 'modules/rgn-kernel/include/rgn' / name for name in (
        'planning/search.h', 'planning/search_registry.h', 'support/source_revision.h')]
    paths += [ROOT / 'modules/rgn-java-bindings/src/main/java/rgn' / name for name in (
        'support/Revision.java', 'support/Status.java', 'navigation/search/SearchQuery.java',
        'navigation/search/SearchRegistry.java', 'navigation/search/SearchSpace.java')]
    paths += [ROOT / 'modules/rgn-java-bindings/src/main/java/rgn/internal/jni/navigation/search/NativeRegistries.java']
    return {path.relative_to(ROOT).as_posix(): digest(path) for path in paths}


class Projection:
    # JVM rendering policies shared by static/incremental projections. Native
    # role selection stays with the concrete family, not a universal AST/IDL.
    targets = TARGETS
    cpp = CPP
    prefix = PREFIX
    package = PACKAGE
    header = HEADER
    short_owners = ('SearchAlgorithm', 'FactoryValues')
    generated_records = None
    external_sources = {}
    callback_class = 'FactoryCallbacks'
    has_lifecycle = True
    input_values = {'rgn::SearchLimits', 'rgn::SearchPathStep', CPP+'RegistryLimits', CPP+'DelegationLimits'}
    scoped_values = {'rgn::SearchEvaluation', 'rgn::SearchSourceStatus', CPP+'OperationStatus', CPP+'AlgorithmSnapshot', CPP+'DelegateBuild'}
    def __init__(self, frontend):
        self.graph = ValueGraph(frontend, {name: HEADER for name in self.targets}, LEAVES).load()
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
        if SELECTION in self.graph.nodes and self.graph.nodes[SELECTION] != ('record', [
            ('search', 'std::shared_ptr<const rgn::SearchRegistry>'),
            ('repair', 'std::shared_ptr<const rgn::IncrementalSearchRegistry>')]):
            raise RuntimeError('Registry selection ownership policy changed')
        # The shared native owner has a specific publication policy; unlike
        # ordinary generated values, an added owner field must not be dropped.
        build = self.graph.nodes[CPP+'RegistryBuild'] if CPP+'RegistryBuild' in self.graph.nodes else None
        if build is not None:
            shape = [(field, value.replace(CPP+'RegistryState', 'RegistryState')) for field, value in build[1]]
            if build[0] != 'record' or shape != [
                ('status', CPP+'OperationStatus'), ('handleBytes', 'std::size_t'),
                ('registryControlBytes', 'std::size_t'), ('state', 'std::shared_ptr<RegistryState>'),
                ('work', 'std::uint64_t'), ('wireBytes', 'std::size_t')]:
                raise RuntimeError('Registry build publication policy changed')

    def validate_external_values(self):
        # External Java values are compatibility inputs, not a second native
        # schema. Compare their simple declarations with the actual Clang model;
        # never emit a codec that only fails at a future GetMethodID/field lookup.
        # Unknown Java declaration forms are refused rather than parsed as C++.
        generated = self.generated_records or {self.cpp + name for name in ('AlgorithmInput', 'AlgorithmSnapshot',
                                             'RegistryReport', 'RegistryControls', 'RegistryBuild', 'DelegateBuild')}
        generated = set(generated) | {SELECTION}
        for name, (kind, fields) in self.graph.nodes.items():
            target = self.targets[name]
            if name in generated or target == 'J':
                continue
            owner, _, nested = target.partition('$')
            path = self.external_sources.get(owner, ROOT / 'modules/rgn-java-bindings/src/main/java' / (owner + '.java'))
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
        if name in REGISTRY_ROLES: return 'Ljava/util/Optional;'
        if name in COUNTS or self.targets.get(name) == 'J': return 'J'
        if name in ('double', 'bool', 'int'): return {'double':'D', 'bool':'Z', 'int':'I'}[name]
        if name == ACTION: return 'Ljava/util/OptionalLong;'
        return 'L' + self.targets[name] + ';'

    def java_type(self, name):
        if name in REGISTRY_ROLES: return 'Optional<NativeRegistries>'
        if name in COUNTS or self.targets.get(name) == 'J': return 'long'
        if name in ('double', 'bool', 'int'): return {'double':'double', 'bool':'boolean', 'int':'int'}[name]
        if name == ACTION: return 'OptionalLong'
        target = self.targets[name].split('/')[-1].replace('$', '.')
        for owner in self.short_owners:
            target = target.removeprefix(owner + '.')
        return target

    def records(self, names):
        result = []
        for name in names:
            kind, fields = self.graph.nodes[name]
            if kind != 'record': raise RuntimeError('Expected generated record')
            short = self.targets[name].split('$')[-1]
            result.append('public record ' + short + '(' + ','.join(self.java_type(t) + ' ' + f for f,t in fields) + '){public ' + short + '{')
            for field, field_type in fields:
                if field_type not in SCALARS and self.targets.get(field_type) != 'J':
                    result.append('Objects.requireNonNull(' + field + ');')
            result.append('}}\n')
        return ''.join(result)

    def read_expression(self, name, field, field_type):
        if field_type in REGISTRY_ROLES:
            return 'readRegistryRole(env,input.object("'+field+'","Ljava/util/Optional;"),&RegistryPeer::'+REGISTRY_ROLES[field_type]+')'
        if field_type in COUNTS:
            if name == 'rgn::SourceRevision' or (name == self.cpp+'AlgorithmInput' and field == 'initial'):
                return 'std::bit_cast<std::uint64_t>(input.wide("' + field + '"))'
            return 'countValue<' + field_type + '>(input.wide("' + field + '"))'
        if self.targets.get(field_type) == 'J':
            return field_type + '{std::bit_cast<std::uint64_t>(input.wide("' + field + '"))}'
        if field_type in ('double', 'bool', 'int'):
            return 'input.' + {'double':'number', 'bool':'flag', 'int':'integer'}[field_type] + '("' + field + '")'
        value = 'input.object("' + field + '","' + self.descriptor(field_type) + '")'
        if field_type == ACTION: return 'readAction(env,' + value + ')'
        return 'readValue<' + field_type + '>(env,' + value + ')'

    def copy_expression(self, name, field, field_type):
        if field_type in REGISTRY_ROLES:
            raise RuntimeError('Registry owner captures are input-only')
        member = 'value.' + field
        if field_type in COUNTS:
            return 'std::bit_cast<jlong>(' + member + ')' if name == 'rgn::SourceRevision' or (name == self.cpp+'AlgorithmInput' and field == 'initial') else 'countValue(' + member + ')'
        if self.targets.get(field_type) == 'J': return 'std::bit_cast<jlong>(' + member + '.value)'
        if field_type == 'bool': return 'static_cast<jboolean>(' + member + '?JNI_TRUE:JNI_FALSE)'
        if field_type in ('int', 'double'): return member
        if field_type == ACTION: return 'copyAction(env,' + member + ')'
        return 'copyValue(env,' + member + ')'

    def codec(self):
        output = ['// Generated from C++ contracts. Do not edit.\n#pragma once\n#include "jni/support/generated_values.h"\n#include "' + self.header + '"\nnamespace ' + self.cpp[:-2] + '::values {\nusing rgn_java::jni::generated::countValue;\ntemplate<class T>struct Codec;\ntemplate<class T>T readValue(JNIEnv& env,jobject value){return Codec<T>::read(env,value);}\ntemplate<class T>jobject copyValue(JNIEnv& env,const T& value){return Codec<T>::copy(env,value);}\n',
            'inline std::optional<rgn::SearchAction> readAction(JNIEnv& env,jobject value){auto type=checked(env,env.FindClass("java/util/OptionalLong"));requireInstance(env,value,type);auto present=checked(env,env.GetMethodID(type,"isPresent","()Z"));auto get=checked(env,env.GetMethodID(type,"getAsLong","()J"));auto has=env.CallBooleanMethod(value,present);pending(env);if(!has)return {};auto bits=env.CallLongMethod(value,get);pending(env);return rgn::SearchAction{std::bit_cast<std::uint64_t>(bits)};}\n',
            'inline jobject copyAction(JNIEnv& env,const std::optional<rgn::SearchAction>& value){auto type=checked(env,env.FindClass("java/util/OptionalLong"));auto method=checked(env,env.GetStaticMethodID(type,value?"of":"empty",value?"(J)Ljava/util/OptionalLong;":"()Ljava/util/OptionalLong;"));return checked(env,value?env.CallStaticObjectMethod(type,method,std::bit_cast<jlong>(value->value)):env.CallStaticObjectMethod(type,method));}\n']
        if SELECTION in self.graph.nodes:
            output.append('template<class Registry>std::shared_ptr<const Registry> readRegistryRole(JNIEnv& env,jobject input,std::shared_ptr<const Registry> RegistryPeer::*member){auto object=optionalValue(env,input);if(!object)return {};auto value=readPeer<RegistryPeer>(env,object,"'+PREFIX+'/NativeRegistries").*member;if(!value)throw std::invalid_argument("Missing selected registry role");return value;}\n')
        for name, (kind, fields) in self.graph.nodes.items():
            if self.targets[name] == 'J': continue
            target = self.targets[name]
            output.append('template<>struct Codec<' + name + '>{\n')
            if kind == 'enum':
                output.append('static ' + name + ' read(JNIEnv& env,jobject value){' + ''.join(
                    'if(enumMatches(env,value,"' + target + '","' + enum_name(v) + '","L' + target + ';"))return ' + name + '::' + v + ';' for v in fields) + 'throw std::invalid_argument("Unknown callback enum");}\n')
                output.append('static jobject copy(JNIEnv& env,' + name + ' value){switch(value){' + ''.join(
                    'case ' + name + '::' + v + ':return enumValue(env,"' + target + '","' + enum_name(v) + '","L' + target + ';");' for v in fields) + '}throw std::invalid_argument("Unknown native enum");}\n};\n')
                continue
            if name == self.cpp+'RegistryBuild':
                output.append('static jobject copy(JNIEnv& env,const ' + name + '& value){LocalFrame frame(env,64);checked(env,frame.valid());auto code=copyValue(env,value.status);auto finish=[&](jobject peer){return construct(env,"' + target + '","(Lrgn/support/Status;JJJJLjava/util/Optional;)V",code,countValue(value.handleBytes),countValue(value.registryControlBytes),countValue(value.work),countValue(value.wireBytes),optional(env,peer));};if(!value.state)return frame.pop(finish(nullptr));return frame.pop(publishPeer(env,makeRegistryPeer(value.state),[&](jlong handle){return finish(construct(env,"' + self.prefix + '/NativeRegistries","(JL' + self.prefix + '/FactoryLifecycle;)V",handle,lifecycle(value.state)));}));}\n};\n')
                continue
            output.append(read_record(name, target, fields, lambda f,t: self.read_expression(name,f,t)))
            if name == SELECTION:
                output.append('};\n')
                continue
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
        inputs = self.input_values
        for name in self.graph.nodes:
            if self.targets[name] == 'J': continue
            java = self.targets[name].split('/')[-1].replace('$','.')
            for kind, value in (('jni','jobject'),('jtype',java),('jstype',java)):
                output.append('%typemap(' + kind + ') ' + name + ' "' + value + '";\n')
            output.append('%typemap(javain) ' + name + ' "Objects.requireNonNull($javainput)";\n')
            output.append('%typemap(javaout) ' + name + ' {return $jnicall;}\n')
            if name == SELECTION:
                continue
            if name in inputs:
                output.append('%typemap(in) ' + name + ' {auto converted=rgn_java::jni::invokeValue<std::optional<' + name + '>>(*jenv,[&]{return std::optional<' + name + '>{' + self.cpp+'values::readValue<' + name + '>(*jenv,$input)};});if(jenv->ExceptionCheck() || !converted)return $null;$1=std::move(*converted);}\n')
            output.append('%typemap(out) ' + name + ' {$result=rgn_java::jni::invokeValue<jobject>(*jenv,[&]{return ' + self.cpp+'values::copyValue(*jenv,$1);});}\n')
            if name in self.scoped_values:
                output.append('%typemap(out) ' + name + ' {$result=' + self.cpp+'values::copyScoped(*jenv,static_cast<std::uint64_t>(jarg1),$1);}\n')
        return ''.join(output)

    def method_entries(self):
        algorithm = 'Lrgn/navigation/search/SearchAlgorithm;'
        input_type = self.descriptor(self.cpp+'AlgorithmInput')
        snapshot_type = self.descriptor(self.cpp+'AlgorithmSnapshot')
        lease = 'L'+self.prefix+'/FactoryLifecycle$Lease;'
        lifecycle = 'L'+self.prefix+'/FactoryLifecycle;'
        status = 'Lrgn/support/Status;'
        entries = {
            'create': '('+algorithm+input_type+'J'+lifecycle+')'+lease,
            'initial': '('+lease+')'+snapshot_type,
            'advance': '('+lease+'JJ)'+snapshot_type,
            'cancel': '('+lease+')'+status,
            'copy': '('+lease+'JJ)'+status,
            'consumer': '(L'+self.prefix+'/FactoryContext$ConsumerTarget;'
                        'Lrgn/navigation/search/SearchSpace$Transition;J)Z',
            'sink': '(Lrgn/navigation/search/SearchAlgorithm$PathSink;Lrgn/navigation/search/SearchQuery$Step;)Z'
        }
        return entries

    def methods(self):
        entries = self.method_entries()
        result = ['// Generated callback descriptors; do not edit.\n#pragma once\n#include "jni/support/callback_dispatch.h"\nnamespace '+self.cpp[:-2]+'::values {\n',
                  'inline constexpr char callbackClass[]="'+self.prefix+'/'+self.callback_class+'";\nstruct MethodIds {\n']
        result.append('MethodIds(JNIEnv& env,const CallbackDispatch& dispatch){'+''.join(
            name+'=dispatch.method(env,"'+name+'","'+signature+'");' for name,signature in entries.items())+'}\n')
        result.extend('jmethodID '+name+'{};\n' for name in entries)
        result.append('};\n')
        if self.has_lifecycle:
            result.append('inline jmethodID retirementMethod(JNIEnv& env,jobject value){auto type=checked(env,env.GetObjectClass(value));auto result=checked(env,env.GetMethodID(type,"retire","(L'+self.prefix+'/FactoryLifecycle$Storage;)Z"));env.DeleteLocalRef(type);return result;}\n')
        result.append('}\n')
        return ''.join(result)

    def callbacks(self):
        maximum = self.operations['advance'].parameters[0].name
        snapshot_fields = self.graph.nodes[self.cpp+'AlgorithmSnapshot'][1]
        refusal = ','.join('input.revision()' if field == 'revision' else 'phase' if field == 'phase' else '0'
                           for field,_ in snapshot_fields)
        return '''// Generated from the native query roles; do not edit.
package '''+self.package+''';
import java.util.Objects;
import rgn.internal.jni.support.NativeCallback;
import rgn.navigation.search.SearchAlgorithm;
import rgn.navigation.search.SearchQuery;
import rgn.navigation.search.SearchSpace;
import rgn.support.Status;
final class FactoryCallbacks extends NativeCallback {
    private FactoryCallbacks() {}
'''+phase_refusal()+'''    private static SearchAlgorithm.Snapshot failed(SearchAlgorithm.Input input,Status code) {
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
    def emit():
        model=Projection(frontend)
        template=(ROOT/'tools/bindings/search_algorithm.java.in').read_text(encoding='utf-8')
        template=template.replace('@VALUES@',model.records((CPP+'AlgorithmInput',CPP+'AlgorithmSnapshot'))).replace('@STATE@',model.state())
        return {
            'factory_values.h': model.codec(), 'factory_methods.h': model.methods(),
            'factory_maps.i': model.maps(), 'SearchAlgorithm.java': template,
            'FactoryValues.java': '// Generated from C++ projections; do not edit.\npackage '+PACKAGE+';\n'
                'import java.util.Objects;\nimport java.util.Optional;\nimport rgn.support.Status;\nimport rgn.navigation.search.SearchAlgorithm.Snapshot;\n'
                'public final class FactoryValues {private FactoryValues(){}\n'
                +model.records((CPP+'RegistryReport',CPP+'RegistryControls',CPP+'DelegateBuild',SELECTION))+'}\n',
            'FactoryCallbacks.java': model.callbacks()
        }
    generate_bundle(frontend,args.swig,OUTPUT,inputs,'search','tools/bindings/search.i',PACKAGE,emit,
                    {'factory_wrap.cpp','FactoryNative.java','FactoryJni.java'},
                    lambda stage: validate_exports((stage/'FactoryJni.java').read_text(encoding='utf-8')))
    print('Generated actual static search binding from C++ contracts')


if __name__=='__main__':main()
