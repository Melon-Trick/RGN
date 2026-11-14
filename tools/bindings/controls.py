"""Derive fixed binding projection controls from their actual C++ value declarations."""
import argparse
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
PROJECTIONS = ((HEADER, NAME, TARGET, 'ground_controls.h'),
               (VOLUME_HEADER, VOLUME_NAME, VOLUME_TARGET, 'volume_controls.h'),
               (MODEL_HEADER, MODEL_NAME, MODEL_TARGET, 'model_controls.h'),
               (CATALOGUE_HEADER, CATALOGUE_NAME, CATALOGUE_TARGET, 'catalogue_controls.h'),
               (PROFILE_HEADER, PROFILE_NAME, PROFILE_TARGET, 'profile_controls.h'))

def inputs():
    paths = [Path(__file__).resolve(), *[ROOT / 'tools/bindings' / name for name in
        ('common.py', 'cpp_values.py', 'jni_values.py')],
        ROOT / 'modules/rgn-java-bindings/src/main/cpp' / HEADER,
        ROOT / 'modules/rgn-java-bindings/src/main/cpp' / VOLUME_HEADER,
        ROOT / 'modules/rgn-java-bindings/src/main/cpp' / MODEL_HEADER,
        ROOT / 'modules/rgn-java-bindings/src/main/cpp' / CATALOGUE_HEADER,
        ROOT / 'modules/rgn-java-bindings/src/main/cpp' / PROFILE_HEADER,
        ROOT / '.clang-format', ROOT / '.clang-format-version']
    return {path.relative_to(ROOT).as_posix(): digest(path) for path in paths}

def emit(frontend, header=HEADER, name=NAME, target=TARGET):
    graph = ValueGraph(frontend, {name: header}, ('std::size_t',)).load()
    kind, fields = graph.nodes[name]
    if kind != 'record' or any(t != 'std::size_t' for _, t in fields):
        raise RuntimeError('Unclassified controls control value')
    # The C++ declaration is the only field list. A new scalar follows the
    # record/constructor/codec; owner-bearing or other unclassified types fail.
    java = ('// Generated from C++ controls; do not edit.\npackage ' +
        target.rsplit('/', 1)[0].replace('/', '.') + ';\npublic record ' + target.rsplit('/', 1)[1] + '(' +
        ','.join('long ' + field for field, _ in fields) + '){}\n')
    cpp = ('// Generated from C++ controls; do not edit.\n#pragma once\n' +
        '#include "jni/support/generated_values.h"\n#include "' + header + '"\n' +
        'namespace rgn_java::jni::generated {\ntemplate<>struct Codec<' + name + '>{\n' +
        copy_record(name, target, fields, lambda t: 'J',
                    lambda f,t: 'countValue(value.' + f + ')') + '};\n}\n')
    return java, cpp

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
