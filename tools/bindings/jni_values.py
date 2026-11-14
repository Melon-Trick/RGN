"""JNI record emission over compiler-discovered fields and explicit conversion policies."""
import re


def enum_name(name):
    return re.sub(r"(?<!^)(?=[A-Z])", "_", name).upper()


def copy_record(name, target, fields, descriptor, expression):
    output = ['static jobject copy(JNIEnv& env,const ' + name + '& value){LocalFrame frame(env,64);checked(env,frame.valid());\n']
    arguments = []
    for index, (field, field_type) in enumerate(fields):
        local = 'field' + str(index)
        output.append('auto ' + local + '=' + expression(field, field_type) + ';\n')
        arguments.append(local)
    signature = '(' + ''.join(descriptor(field_type) for _, field_type in fields) + ')V'
    output.append('return frame.pop(construct(env,"' + target + '","' + signature + '",'
                  + ','.join(arguments) + '));}\n')
    return ''.join(output)


def read_record(name, target, fields, expression):
    return ('static ' + name + ' read(JNIEnv& env,jobject value){LocalFrame frame(env,64);checked(env,frame.valid());'
            'auto type=checked(env,env.FindClass("' + target + '"));requireInstance(env,value,type);Record input(env,value);\nreturn {'
            + ','.join(expression(field, field_type) for field, field_type in fields) + '};}\n')


def generate_bundle(frontend, swig, output, inputs, label, interface, package,
                    emit, swig_outputs, validate):
    """Shared bounded JNI staging/formatting/publication, not a second type schema."""
    import subprocess
    from common import ROOT, digest, owned, publish
    version = subprocess.check_output([str(swig.resolve()), '-version'], text=True, timeout=15)
    if 'SWIG Version 4.5.1' not in version:
        raise RuntimeError('SWIG4.5.1 required')
    stage = owned(ROOT / 'build/gradle/products/rgn-java-bindings/generated' / (label + '-stage'))
    if stage.exists():
        raise RuntimeError('Unfinished binding stage; inspect before retry')
    stage.mkdir(parents=True)
    try:
        sources = emit()
        for name, text in sources.items():
            if '/' in name or '\\' in name or name in ('.', '..'):
                raise RuntimeError('Invalid generated source basename')
            (stage / name).write_text(text, encoding='utf-8', newline='\n')
        wrapper = next(name for name in swig_outputs if name.endswith('.cpp'))
        subprocess.run([str(swig.resolve()), '-c++', '-java', '-Werror', '-package', package,
            '-I' + str(ROOT / 'modules/rgn-java-bindings/src/main/cpp'), '-I' + str(ROOT/'tools/bindings'), '-I' + str(stage),
            '-outdir', str(stage), '-o', str(stage / wrapper), interface], cwd=ROOT, check=True, timeout=60)
        expected = set(sources) | set(swig_outputs)
        actual = {path.name for path in stage.iterdir()}
        if actual != expected:
            raise RuntimeError('Unclassified generated inventory: ' + str(sorted(actual ^ expected)))
        validate(stage)
        for path in list(stage.iterdir()):
            if path.suffix == '.i':
                path.unlink()
                continue
            data = path.read_bytes().replace(b'\r\n', b'\n')
            if path.suffix == '.cpp':
                data = b'\n'.join(line.rstrip(b' \t') for line in data.splitlines()).rstrip() + b'\n'
            if path.suffix in ('.h', '.java'):
                data = frontend.format(data, cpp=path.suffix == '.h')
            path.write_bytes(data)
            folder = stage / 'cpp'
            if path.suffix == '.java':
                match = re.search(rb'(?m)^package\s+([\w.]+);', data)
                if not match:
                    raise RuntimeError('Missing generated Java package')
                parts = match.group(1).decode('ascii').split('.')
                if not all(part.isidentifier() for part in parts):
                    raise RuntimeError('Invalid generated package')
                folder = stage / 'java' / '/'.join(parts)
            folder.mkdir(parents=True, exist_ok=True)
            path.replace(folder / path.name)
        publish(output, stage, inputs(), dict(swig='4.5.1', swig_sha256=digest(swig), clang=frontend.version))
    finally:
        for path in sorted(stage.rglob('*'), key=lambda item: len(item.parts), reverse=True):
            owned(path)
            if path.is_symlink():
                raise RuntimeError('Unexpected generation symlink; inspect stage')
            if path.is_file():
                path.unlink()
            elif path.is_dir():
                path.rmdir()
        stage.rmdir()


def phase_refusal():
    """Shared named status translation for both typed query callback families."""
    return '    private static SearchQuery.Phase refusal(Status code) {\n        return switch(code) {\n        case WORK_LIMIT -> SearchQuery.Phase.WORK_LIMIT;\n        case MEMORY_LIMIT -> SearchQuery.Phase.MEMORY_LIMIT;\n        case ALLOCATION_FAILURE -> SearchQuery.Phase.ALLOCATION_FAILURE;\n        case CALLBACK_FAILURE -> SearchQuery.Phase.CALLBACK_FAILURE;\n        case MISSING_DATA -> SearchQuery.Phase.MISSING_DATA;\n        case STALE -> SearchQuery.Phase.STALE;\n        case UNSUPPORTED -> SearchQuery.Phase.UNSUPPORTED;\n        case NUMERIC_RANGE -> SearchQuery.Phase.NUMERIC_RANGE;\n        case CANCELLED -> SearchQuery.Phase.CANCELLED;\n        default -> SearchQuery.Phase.INVALID_SOURCE;\n        };\n    }\n'
