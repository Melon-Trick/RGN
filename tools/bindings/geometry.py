"""Derive fixed geometry projection controls from their actual C++ value declarations."""
import argparse
from pathlib import Path
from common import ROOT, Frontend, digest, owned, publish, verify
from cpp_values import ValueGraph
from jni_values import copy_record

OUTPUT = ROOT / 'modules/rgn-java-bindings/src/generated/geometry'
HEADER = 'jni/geometry/ground/controls.h'
NAME = 'rgn_java::jni::ground::Controls'
TARGET = 'rgn/internal/jni/geometry/ground/GroundControls'

def inputs():
    paths = [Path(__file__).resolve(), *[ROOT / 'tools/bindings' / name for name in
        ('common.py', 'cpp_values.py', 'jni_values.py')],
        ROOT / 'modules/rgn-java-bindings/src/main/cpp' / HEADER,
        ROOT / '.clang-format', ROOT / '.clang-format-version']
    return {path.relative_to(ROOT).as_posix(): digest(path) for path in paths}

def emit(frontend, header=HEADER):
    graph = ValueGraph(frontend, {NAME: header}, ('std::size_t',)).load()
    kind, fields = graph.nodes[NAME]
    if kind != 'record' or any(t != 'std::size_t' for _, t in fields):
        raise RuntimeError('Unclassified geometry control value')
    # The C++ declaration is the only field list. A new scalar follows the
    # record/constructor/codec; owner-bearing or other unclassified types fail.
    java = ('// Generated from C++ controls; do not edit.\npackage ' +
        TARGET.rsplit('/', 1)[0].replace('/', '.') + ';\npublic record GroundControls(' +
        ','.join('long ' + field for field, _ in fields) + '){}\n')
    cpp = ('// Generated from C++ controls; do not edit.\n#pragma once\n' +
        '#include "jni/support/generated_values.h"\n#include "' + HEADER + '"\n' +
        'namespace rgn_java::jni::generated {\ntemplate<>struct Codec<' + NAME + '>{\n' +
        copy_record(NAME, TARGET, fields, lambda t: 'J',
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
        print('Generated geometry controls: inputs/outputs verified')
        return
    frontend = Frontend('clang++-22', args.clang_java_home, args.wsl)
    parent = owned(ROOT / 'build/gradle/products/rgn-java-bindings/generated/geometry-stage')
    if parent.exists():
        raise RuntimeError('Unfinished geometry stage; inspect before retry')
    parent.mkdir(parents=True)
    try:
        java, cpp = emit(frontend)
        for name, text, cxx in ((TARGET+'.java', java, False),
                                ('cpp/geometry_controls.h', cpp, True)):
            relative = ('java/' + name) if not cxx else name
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
    print('Generated geometry controls from C++ declaration')

if __name__ == '__main__':
    main()
