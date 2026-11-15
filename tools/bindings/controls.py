"""Derive fixed binding controls and copied phase values from actual C++ declarations."""
import argparse
import re
from pathlib import Path
from common import ROOT, Frontend, digest, owned, publish, verify
from cpp_values import ValueGraph
from jni_values import copy_record, read_record

OUTPUT = ROOT / 'modules/rgn-java-bindings/src/generated/controls'
HEADER = 'jni/geometry/ground/controls.h'
NAME = 'rgn_java::jni::ground::Controls'
TARGET = 'rgn/internal/jni/geometry/ground/GroundControls'
VOLUME_HEADER = 'jni/geometry/volume/controls.h'
VOLUME_NAME = 'rgn_java::jni::volume::Controls'
VOLUME_TARGET = 'rgn/internal/jni/geometry/volume/VolumeControls'
MODEL_HEADER = 'jni/movement/controls.h'
MODEL_NAME = 'rgn_java::jni::movement::Controls'
MODEL_TARGET = 'rgn/internal/jni/movement/ModelControls'
CATALOGUE_HEADER = 'jni/movement/catalogue/controls.h'
CATALOGUE_NAME = 'rgn_java::jni::movement::catalogue::Controls'
CATALOGUE_TARGET = 'rgn/internal/jni/movement/catalogue/CatalogueControls'
PROFILE_HEADER = 'jni/navigation/profile/controls.h'
PROFILE_NAME = 'rgn_java::jni::profile::Controls'
PROFILE_TARGET = 'rgn/internal/jni/navigation/profile/ProfileControls'
STATISTICS_HEADER = 'jni/navigation/profile/profile.h'
STATISTICS_NAME = 'rgn_java::jni::profile::Statistics'
STATISTICS_TARGET = 'rgn/internal/jni/navigation/profile/ProfileStatistics'
METADATA_HEADER = 'jni/navigation/profile/metadata.h'
METADATA_NAME = 'rgn_java::jni::profile::Metadata'
METADATA_TARGET = 'rgn/internal/jni/navigation/profile/ProfileMetadata'
PORTS_HEADER = 'jni/navigation/session/ports.h'
PORTS_NAME = 'rgn_java::jni::navigation::MixedPorts'
PORTS_TARGET = 'rgn/internal/jni/navigation/session/SessionPorts'
PORTS_EXTERNALS = {
    'rgn_java::jni::navigation::MixedCrossing': (PORTS_HEADER, 'rgn/navigation/mixed/MixedSession$Crossing')}
METADATA_EXTERNALS = {
    'rgn::NavigationRepairProvenance': ('rgn/navigation/profile.h', 'rgn/navigation/profile/NavigationProfile$RepairChoice')}
# Reuse the backend's existing scalar-role codecs; these are leaf policies,
# never another list of fields or constructor signatures.
COPIED_LEAVES = {
    'rgn::ConfigurationOrigin': ('rgn/navigation/configuration/NavigationRequest$Origin', 'profile::origin'),
    'rgn::SourceRevision': ('rgn/support/Revision', 'movement::revision')}
# Existing public values retain their identities. No copied field inventory:
# each actual record is checked before emitting its native constructor calls.
EXTERNALS = {
    'rgn::NavigationCaptureStatistics': ('rgn/navigation/configuration.h', 'rgn/navigation/profile/ProfileComposition$CaptureStatistics'),
    'rgn::NavigationCompositionStatistics': ('rgn/navigation/profile.h', 'rgn/navigation/profile/ProfileComposition$StagingStatistics'),
    'rgn::NavigationProfileMemory': ('rgn/navigation/profile.h', 'rgn/navigation/profile/ProfileComposition$TableStatistics')}
SCALARS = ('std::size_t', 'std::uint64_t')
CHOICE_HEADER = 'jni/motion/steering/controls.h'
CHOICE_NAME = 'rgn_java::jni::steering::Controls'
CHOICE_TARGET = 'rgn/internal/jni/motion/steering/ChoiceControls'
REGISTRY_NAME = 'rgn_java::jni::steering::RegistryControls'
REGISTRY_TARGET = 'rgn/internal/jni/motion/steering/RegistryControls'
LOCAL_HEADER = 'rgn/navigation/steering_configuration.h'
LOCAL_NAME = 'rgn::SteeringConfiguration'
LOCAL_TARGET = 'rgn/internal/jni/navigation/steering/SteeringConfiguration'
REGIONAL_HEADER = 'rgn/planning/regional_movement.h'
REGIONAL_INPUTS = {name: 'rgn/internal/jni/navigation/regional/' + target for name, target in (
    ('rgn::RegionalMovementAnchor', 'RegionalAnchor'),
    ('rgn::RegionalMovementPort', 'RegionalPort'),
    ('rgn::RegionalMovementRequest', 'RegionalRequest'),
    ('rgn::RegionalRouteAnchor', 'RegionalRouteAnchor'),
    ('rgn::RegionalRouteLink', 'RegionalRouteLink'))}
REGIONAL_HEADERS = {name: ('rgn/planning/regional_route.h' if 'RegionalRoute' in name else REGIONAL_HEADER)
                    for name in REGIONAL_INPUTS}
REGIONAL_LEAVES = {
    'rgn::SearchSourceStatus': ('rgn/navigation/search/SearchSpace$Availability', 'navigation::readAvailability'),
    'rgn::SourceRevision': ('rgn/support/Revision', 'movement::readRevision'),
    'rgn::SearchState': ('long', None),
    'rgn::MovementBody': ('long', None),
    'std::shared_ptr<const MovementModel>': ('rgn/movement/MovementModel', None),
    **{name: (target, 'readValue<' + name + '>') for name, target in REGIONAL_INPUTS.items()}}

# Scalar/owner leaf policies, not a second record field inventory. Clang derives
# the complete root; each selected native leaf reuses its existing typed reader.
INPUT_LEAVES = {
    'rgn::SourceRevision': ('rgn/support/Revision', 'movement::readRevision'),
    'rgn::MovementChecks': ('rgn/navigation/configuration/NavigationSections$Checks', 'profile::readChecks'),
    'rgn::MovementExecutionSettings': ('rgn/navigation/configuration/NavigationSections$Execution', 'profile::readExecution'),
    'rgn::SteeringSettings': ('rgn/navigation/configuration/NavigationSections$SteeringSettings', 'profile::readSteeringSettings'),
    'rgn::SteeringChoice': ('rgn/internal/jni/motion/steering/NativeChoice', None),
    'rgn::AvoidancePhaseSettings': ('rgn/navigation/configuration/NavigationSections$Avoidance', 'profile::readAvoidance')}

PROJECTIONS = ((HEADER, NAME, TARGET, 'ground_controls.h'),
               ('jni/navigation/execution/permit_protection.h', 'rgn_java::jni::navigation::execution::PermitControls',
                'rgn/internal/jni/coordination/PermitControls', 'permit_controls.h'),
               ('jni/navigation/context/controls.h', 'rgn_java::jni::navigation::ContextControls',
                'rgn/internal/jni/navigation/context/ContextControls', 'context_controls.h'),
               ('jni/navigation/context/controls.h', 'rgn_java::jni::navigation::RequestControls',
                'rgn/internal/jni/navigation/context/RequestControls', 'request_controls.h'),
               (VOLUME_HEADER, VOLUME_NAME, VOLUME_TARGET, 'volume_controls.h'),
               (MODEL_HEADER, MODEL_NAME, MODEL_TARGET, 'model_controls.h'),
               (MODEL_HEADER, 'rgn_java::jni::movement::PreparedControls',
                'rgn/internal/jni/movement/PreparedControls', 'prepared_controls.h'),
               (MODEL_HEADER, 'rgn_java::jni::movement::SequenceControls',
                'rgn/internal/jni/movement/SequenceControls', 'sequence_controls.h'),
               (MODEL_HEADER, 'rgn_java::jni::movement::DeclaredControls',
                'rgn/internal/jni/movement/DeclaredControls', 'declared_controls.h'),
               (MODEL_HEADER, 'rgn_java::jni::movement::SampledSearchControls',
                'rgn/internal/jni/movement/SampledSearchControls', 'sampled_search_controls.h'),
               (CATALOGUE_HEADER, CATALOGUE_NAME, CATALOGUE_TARGET, 'catalogue_controls.h'),
               (PROFILE_HEADER, PROFILE_NAME, PROFILE_TARGET, 'profile_controls.h'),
               (STATISTICS_HEADER, STATISTICS_NAME, STATISTICS_TARGET, 'profile_statistics.h'),
               (METADATA_HEADER, METADATA_NAME, METADATA_TARGET, 'profile_metadata.h'),
               (PORTS_HEADER, PORTS_NAME, PORTS_TARGET, 'session_ports.h'),
               (CHOICE_HEADER, CHOICE_NAME, CHOICE_TARGET, 'choice_controls.h'),
               (CHOICE_HEADER, REGISTRY_NAME, REGISTRY_TARGET, 'registry_controls.h'),
               (LOCAL_HEADER, LOCAL_NAME, LOCAL_TARGET, 'steering_configuration.h'),
               *((REGIONAL_HEADERS[name], name, target, target.rsplit('/', 1)[1] + '.h')
                 for name, target in REGIONAL_INPUTS.items()))

def inputs():
    paths = [Path(__file__).resolve(), *[ROOT / 'tools/bindings' / name for name in
        ('common.py', 'cpp_values.py', 'jni_values.py')],
        ROOT / 'modules/rgn-java-bindings/src/main/cpp' / HEADER,
        ROOT / 'modules/rgn-java-bindings/src/main/cpp' / VOLUME_HEADER,
        ROOT / 'modules/rgn-java-bindings/src/main/cpp' / MODEL_HEADER,
        ROOT / 'modules/rgn-java-bindings/src/main/cpp/jni/navigation/context/context.h',
        ROOT / 'modules/rgn-java-bindings/src/main/cpp/jni/navigation/context/controls.h',
        ROOT / 'modules/rgn-java-bindings/src/main/cpp/jni/movement/world.h',
        ROOT / 'modules/rgn-java-bindings/src/main/cpp' / CATALOGUE_HEADER,
        ROOT / 'modules/rgn-java-bindings/src/main/cpp' / PROFILE_HEADER,
        ROOT / 'modules/rgn-java-bindings/src/main/cpp' / STATISTICS_HEADER,
        ROOT / 'modules/rgn-java-bindings/src/main/cpp' / METADATA_HEADER,
        ROOT / 'modules/rgn-java-bindings/src/main/cpp' / PORTS_HEADER,
        ROOT / 'modules/rgn-java-bindings/src/main/cpp' / CHOICE_HEADER,
        ROOT / 'modules/rgn-kernel/include/rgn/navigation/steering_configuration.h',
        ROOT / 'modules/rgn-kernel/include' / REGIONAL_HEADER,
        ROOT / 'modules/rgn-kernel/include/rgn/planning/regional_route.h',
        ROOT / 'modules/rgn-java-bindings/src/main/cpp/jni/movement/model.h',
        ROOT / 'modules/rgn-java-bindings/src/main/cpp/jni/navigation/profile/values.h',
        ROOT / 'modules/rgn-java-bindings/src/main/cpp/jni/motion/steering/choice.h',
        ROOT / 'modules/rgn-kernel/include/rgn/navigation/configuration.h',
        ROOT / 'modules/rgn-kernel/include/rgn/navigation/profile.h',
        ROOT / 'modules/rgn-java-bindings/src/main/java/rgn/navigation/profile/ProfileComposition.java',
        ROOT / 'modules/rgn-java-bindings/src/main/java/rgn/navigation/profile/NavigationProfile.java',
        ROOT / 'modules/rgn-java-bindings/src/main/java/rgn/navigation/mixed/MixedSession.java',
        ROOT / '.clang-format', ROOT / '.clang-format-version']
    return {path.relative_to(ROOT).as_posix(): digest(path) for path in paths}

def source_header(header):
    return (ROOT / 'modules/rgn-kernel/include' / header if header.startswith('rgn/')
        else ROOT / 'modules/rgn-java-bindings/src/main/cpp' / header)


def emit_input(frontend, header, name, target):
    regional = name in REGIONAL_INPUTS
    leaves = {key: value for key, value in (REGIONAL_LEAVES if regional else INPUT_LEAVES).items()
              if key != name}
    scalars = (*SCALARS, 'double') if regional else SCALARS
    declarations = {name: header, **{leaf: header for leaf in leaves}}
    graph = ValueGraph(frontend, declarations, (*scalars, *leaves)).load()
    kind, fields = graph.nodes[name]
    if kind != 'record': raise RuntimeError('Unclassified input projection')
    def java_type(t):
        if t in SCALARS: return 'long'
        if t.startswith('std::optional<'): return 'Optional<' + java_type(t[14:-1]) + '>'
        if t == 'double': return 'double'
        return leaves[t][0].rsplit('/',1)[-1].replace('$','.')
    def descriptor(t):
        if t in SCALARS: return 'J'
        if t.startswith('std::optional<'): return 'Ljava/util/Optional;'
        if t == 'double': return 'D'
        if leaves[t][0] == 'long': return 'J'
        return 'L' + leaves[t][0] + ';'
    def leaf(t, value):
        if t == 'rgn::SteeringChoice':
            return 'readPeer<steering::ChoicePeer>(env,' + value + ',"rgn/internal/jni/motion/steering/NativeChoice").value'
        if t == 'std::shared_ptr<const MovementModel>':
            return 'readPeer<movement::ModelPeer>(env,' + value + ',"rgn/internal/jni/movement/NativeModel").model'
        return leaves[t][1] + '(env,' + value + ')'
    def read(f, t):
        if t in SCALARS: return 'countValue<' + t + '>(input.wide("' + f + '"))'
        if t == 'double': return 'input.number("' + f + '")'
        if leaves.get(t, ('',))[0] == 'long':
            return t + '{std::bit_cast<std::uint64_t>(input.wide("' + f + '"))}'
        value = 'input.object("' + f + '","' + descriptor(t) + '")'
        if t.startswith('std::optional<'):
            inner = t[14:-1]
            if inner not in leaves: raise RuntimeError('Unclassified optional input projection')
            return '[&]()->std::optional<' + inner + '>{auto selected=optionalValue(env,' + value + ');return selected?std::optional<' + inner + '>{' + leaf(inner,'selected') + '}:std::nullopt;}()'
        return leaf(t, value)
    short = target.rsplit('/',1)[-1]
    imports = ('import java.util.Optional;\nimport java.util.Objects;\nimport rgn.support.Revision;\n'
               + 'import rgn.navigation.configuration.NavigationSections;\nimport rgn.internal.jni.motion.steering.NativeChoice;\n')
    if regional:
        targets = {leaves[t[14:-1] if t.startswith('std::optional<') else t][0]
                   for _, t in fields if t not in scalars}
        imports = 'import java.util.Objects;\n'
        if any(t.startswith('std::optional<') for _, t in fields): imports += 'import java.util.Optional;\n'
        imports += ''.join('import ' + value.split('$', 1)[0].replace('/', '.') + ';\n'
                           for value in sorted(targets) if '/' in value
                           and value.rsplit('/', 1)[0] != target.rsplit('/', 1)[0])
    java = ('// Generated from C++ input; do not edit.\npackage ' + target.rsplit('/',1)[0].replace('/','.') + ';\n'
        + imports + 'public record ' + short + '(' + ','.join(java_type(t) + ' ' + f for f,t in fields) + '){public ' + short + '{'
        + ''.join('if('+f+'<0)throw new IllegalArgumentException("Negative input count");' if t in SCALARS else ('' if t == 'double' or leaves.get(t, ('',))[0] == 'long' else 'Objects.requireNonNull('+f+');') for f,t in fields) + '}}\n')
    dependencies = ''
    if regional:
        dependencies = '#include <bit>\n#include "jni/movement/model.h"\n#include "jni/navigation/values.h"\n'
        dependencies += ''.join('#include "' + target.rsplit('/', 1)[1] + '.h"\n'
                                for key, target in REGIONAL_INPUTS.items() if key != name
                                and any(key in t for _, t in fields))
    cpp = ('// Generated from C++ input; do not edit.\n#pragma once\n#include "jni/support/generated_values.h"\n'
        + '#include "jni/navigation/profile/values.h"\n#include "jni/motion/steering/choice.h"\n#include "jni/movement/values.h"\n#include <' + header + '>\n'
        + dependencies + 'namespace rgn_java::jni::generated {template<>struct Codec<' + name + '>{'
        + read_record(name,target,fields,read) + '};}\n')
    return java, cpp


def emit(frontend, header=HEADER, name=NAME, target=TARGET, external_sources=None):
    if name == LOCAL_NAME or name in REGIONAL_INPUTS:
        return emit_input(frontend, header, name, target)
    metadata = name == METADATA_NAME
    ports = name == PORTS_NAME
    externals = PORTS_EXTERNALS if ports else METADATA_EXTERNALS if metadata else EXTERNALS
    leaves = ({'rgn::SourceRevision': COPIED_LEAVES['rgn::SourceRevision'],
               'rgn::SearchState': ('long', None)} if ports else COPIED_LEAVES if metadata else {})
    scalars = (*SCALARS, 'bool') if metadata else SCALARS
    declarations = {name: header, **{leaf: header for leaf in leaves}}
    if name == STATISTICS_NAME or metadata or ports:
        declarations.update({n: h for n, (h, _) in externals.items()})
    graph = ValueGraph(frontend, declarations, (*scalars, *leaves)).load()
    targets = {name: target, **{n: t for n, (_, t) in externals.items()},
               **{n: t for n, (t, _) in leaves.items()}}
    for kind, members in graph.nodes.values():
        if kind != 'record': raise RuntimeError('Unclassified copied value kind')
        for _, field_type in members:
            if field_type.startswith('std::optional<') and field_type[14:-1] not in externals:
                raise RuntimeError('Unclassified optional value projection: ' + field_type)
    def java_type(value):
        if value == 'bool': return 'boolean'
        if value in scalars: return 'long'
        if value.startswith('std::optional<'):
            return 'Optional<' + java_type(value[14:-1]) + '>'
        return targets[value].rsplit('/', 1)[-1].replace('$', '.')
    def descriptor(value):
        if value == 'bool': return 'Z'
        if value in scalars: return 'J'
        if value in leaves and leaves[value][0] == 'long': return 'J'
        if value.startswith('std::optional<'): return 'Ljava/util/Optional;'
        return 'L' + targets[value] + ';'
    # Public compatibility forms use the same compiler-discovered fields. This
    # reads only simple Java record declarations; it is never a C++ parser or a
    # fallback for an unclassified mapping. Unknown shapes fail during tooling.
    for external, (_, java_target) in externals.items():
        if external not in graph.nodes: continue
        owner, short = java_target.split('$')
        source = (external_sources or {}).get(owner, ROOT / 'modules/rgn-java-bindings/src/main/java' / (owner + '.java'))
        text = source.read_text(encoding='utf-8')
        match = re.search(r'\brecord\s+' + re.escape(short) + r'\s*\(([^()]*)\)', text)
        kind, fields = graph.nodes[external]
        expected = ','.join(java_type(t) + ' ' + field for field, t in fields)
        compact = lambda value: re.sub(r'\s+', '', value)
        if kind != 'record' or not match or compact(match.group(1)) != compact(expected):
            raise RuntimeError('External record compatibility changed: ' + external)
    kind, fields = graph.nodes[name]
    if kind != 'record': raise RuntimeError('Unclassified controls control value')
    banner = 'values' if name == STATISTICS_NAME or metadata or ports else 'controls'
    java = ('// Generated from C++ ' + banner + '; do not edit.\npackage ' +
        target.rsplit('/', 1)[0].replace('/', '.') + ';\n')
    # Keep existing scalar-only outputs stable; add imports only when used.
    optional = any(t.startswith('std::optional<') for _, t in fields)
    if optional: java += 'import java.util.Optional;\n'
    references = {t[14:-1] if t.startswith('std::optional<') else t for _, t in fields if t not in scalars}
    if references:
        java += 'import java.util.Objects;\n'
        java += ''.join('import ' + owner.replace('/', '.') + ';\n' for owner in sorted({
            targets[t].split('$')[0] for t in references if '/' in targets[t]}))
    java += ('public record ' + target.rsplit('/', 1)[1] + '(' +
        ','.join(java_type(t) + ' ' + field for field, t in fields) + '){')
    if references:
        java += 'public ' + target.rsplit('/', 1)[1] + '{' + ''.join(
            'Objects.requireNonNull(' + f + ');' for f, t in fields if t not in scalars) + '}'
    java += '}\n'
    cpp = ('// Generated from C++ ' + banner + '; do not edit.\n#pragma once\n' +
        '#include "jni/support/generated_values.h"\n#include "' + header + '"\n' +
        ('#include "jni/navigation/profile/values.h"\n#include "jni/movement/values.h"\n' if metadata else '') +
        ('#include "jni/movement/values.h"\n#include <bit>\n' if ports else '') +
        'namespace rgn_java::jni::generated {\n')
    def expression(field, value):
        selected = 'value.' + field
        if value == 'bool': return 'static_cast<jboolean>(' + selected + ')'
        if value in scalars: return 'countValue(' + selected + ')'
        if value == 'rgn::SearchState': return 'std::bit_cast<jlong>(' + selected + '.value)'
        if value in leaves: return leaves[value][1] + '(env,' + selected + ')'
        return 'copyValue(env,' + selected + ')'
    for record, (kind, members) in graph.nodes.items():
        if kind != 'record': raise RuntimeError('Unclassified copied value kind')
        cpp += ('template<>struct Codec<' + record + '>{\n' +
            copy_record(record, targets[record], members, descriptor,
                expression) + '};\n')
    return java, cpp + '}\n'


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--verify', action='store_true')
    parser.add_argument('--wsl', action='store_true')
    parser.add_argument('--clang-java-home', required=False)
    args = parser.parse_args()
    if args.verify:
        verify(OUTPUT, inputs())
        print('Generated binding controls: inputs/outputs verified')
        return
    frontend = Frontend('clang++-22', args.clang_java_home, args.wsl)
    parent = owned(ROOT / 'build/gradle/products/rgn-java-bindings/generated/controls-stage')
    if parent.exists():
        raise RuntimeError('Unfinished controls stage; inspect before retry')
    parent.mkdir(parents=True)
    try:
        for header, name, target, output in PROJECTIONS:
            java, cpp = emit(frontend, header, name, target)
            for relative, text, cxx in (('java/'+target+'.java', java, False),
                                       ('cpp/'+output, cpp, True)):
                path = owned(parent / relative)
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(frontend.format(text.encode(), cpp=cxx))
        # One Java record and codec per explicitly selected projection. The
        # common publisher keeps its byte bounds; no unlimited output inventory.
        publish(OUTPUT, parent, inputs(), {'clang':frontend.version, 'format':'22.1.8'},
                maximum_files=2 * len(PROJECTIONS))
    finally:
        # Only the owned bounded stage, not another product/build tree.
        for path in sorted(parent.rglob('*'), key=lambda p: len(p.parts), reverse=True):
            owned(path)
            if path.is_symlink(): raise RuntimeError('Unexpected stage symlink')
            if path.is_file(): path.unlink()
            else: path.rmdir()
        parent.rmdir()
    print('Generated binding controls from C++ declaration')

if __name__ == '__main__':
    main()
