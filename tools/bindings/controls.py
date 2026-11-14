"""Derive fixed binding controls and copied phase values from actual C++ declarations."""
import argparse
import re
from pathlib import Path
from common import ROOT, Frontend, digest, owned, publish, verify
from cpp_values import ValueGraph
from jni_values import copy_record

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
PROJECTIONS = ((HEADER, NAME, TARGET, 'ground_controls.h'),
               (VOLUME_HEADER, VOLUME_NAME, VOLUME_TARGET, 'volume_controls.h'),
               (MODEL_HEADER, MODEL_NAME, MODEL_TARGET, 'model_controls.h'),
               (CATALOGUE_HEADER, CATALOGUE_NAME, CATALOGUE_TARGET, 'catalogue_controls.h'),
               (PROFILE_HEADER, PROFILE_NAME, PROFILE_TARGET, 'profile_controls.h'),
               (STATISTICS_HEADER, STATISTICS_NAME, STATISTICS_TARGET, 'profile_statistics.h'),
               (CHOICE_HEADER, CHOICE_NAME, CHOICE_TARGET, 'choice_controls.h'))

def inputs():
    paths = [Path(__file__).resolve(), *[ROOT / 'tools/bindings' / name for name in
        ('common.py', 'cpp_values.py', 'jni_values.py')],
        ROOT / 'modules/rgn-java-bindings/src/main/cpp' / HEADER,
        ROOT / 'modules/rgn-java-bindings/src/main/cpp' / VOLUME_HEADER,
        ROOT / 'modules/rgn-java-bindings/src/main/cpp' / MODEL_HEADER,
        ROOT / 'modules/rgn-java-bindings/src/main/cpp' / CATALOGUE_HEADER,
        ROOT / 'modules/rgn-java-bindings/src/main/cpp' / PROFILE_HEADER,
        ROOT / 'modules/rgn-java-bindings/src/main/cpp' / STATISTICS_HEADER,
        ROOT / 'modules/rgn-java-bindings/src/main/cpp' / CHOICE_HEADER,
        ROOT / 'modules/rgn-kernel/include/rgn/navigation/configuration.h',
        ROOT / 'modules/rgn-kernel/include/rgn/navigation/profile.h',
        ROOT / 'modules/rgn-java-bindings/src/main/java/rgn/navigation/profile/ProfileComposition.java',
        ROOT / '.clang-format', ROOT / '.clang-format-version']
    return {path.relative_to(ROOT).as_posix(): digest(path) for path in paths}

def emit(frontend, header=HEADER, name=NAME, target=TARGET, external_sources=None):
    declarations = {name: header}
    if name == STATISTICS_NAME:
        declarations.update({n: h for n, (h, _) in EXTERNALS.items()})
    graph = ValueGraph(frontend, declarations, SCALARS).load()
    targets = {name: target, **{n: t for n, (_, t) in EXTERNALS.items()}}
    for kind, members in graph.nodes.values():
        if kind != 'record': raise RuntimeError('Unclassified copied value kind')
        for _, field_type in members:
            if field_type.startswith('std::optional<') and field_type[14:-1] not in EXTERNALS:
                raise RuntimeError('Unclassified optional value projection: ' + field_type)
    def java_type(value):
        if value in SCALARS: return 'long'
        if value.startswith('std::optional<'):
            return 'Optional<' + java_type(value[14:-1]) + '>'
        return targets[value].rsplit('/', 1)[-1].replace('$', '.')
    def descriptor(value):
        if value in SCALARS: return 'J'
        if value.startswith('std::optional<'): return 'Ljava/util/Optional;'
        return 'L' + targets[value] + ';'
    # Public compatibility forms use the same compiler-discovered fields. This
    # reads only simple Java record declarations; it is never a C++ parser or a
    # fallback for an unclassified mapping. Unknown shapes fail during tooling.
    for external, (_, java_target) in EXTERNALS.items():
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
    banner = 'values' if name == STATISTICS_NAME else 'controls'
    java = ('// Generated from C++ ' + banner + '; do not edit.\npackage ' +
        target.rsplit('/', 1)[0].replace('/', '.') + ';\n')
    # Keep existing scalar-only outputs stable; add imports only when used.
    optional = any(t.startswith('std::optional<') for _, t in fields)
    if optional:
        java += 'import java.util.Optional;\nimport java.util.Objects;\nimport rgn.navigation.profile.ProfileComposition;\n'
    java += ('public record ' + target.rsplit('/', 1)[1] + '(' +
        ','.join(java_type(t) + ' ' + field for field, t in fields) + '){')
    if optional:
        java += 'public ' + target.rsplit('/', 1)[1] + '{' + ''.join(
            'Objects.requireNonNull(' + f + ');' for f, t in fields if t not in SCALARS) + '}'
    java += '}\n'
    cpp = ('// Generated from C++ ' + banner + '; do not edit.\n#pragma once\n' +
        '#include "jni/support/generated_values.h"\n#include "' + header + '"\n' +
        'namespace rgn_java::jni::generated {\n')
    for record, (kind, members) in graph.nodes.items():
        if kind != 'record': raise RuntimeError('Unclassified copied value kind')
        cpp += ('template<>struct Codec<' + record + '>{\n' +
            copy_record(record, targets[record], members, descriptor,
                lambda f,t: 'countValue(value.' + f + ')' if t in SCALARS else 'copyValue(env,value.' + f + ')') + '};\n')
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
        publish(OUTPUT, parent, inputs(), {'clang':frontend.version, 'format':'22.1.8'})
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
