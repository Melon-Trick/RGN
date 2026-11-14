"""Targeted real-header drift and publication checks for static search bindings."""
import argparse
from pathlib import Path
import search
from common import ROOT, Frontend, owned, verify
from test_changes_generation import refused, publisher


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--wsl', action='store_true')
    parser.add_argument('--clang-java-home', required=True)
    args = parser.parse_args()
    frontend = Frontend('clang++-22', args.clang_java_home, args.wsl)
    directory = owned(ROOT / 'build/gradle/products/rgn-java-bindings/generated/search-tests')
    if directory.exists():
        raise RuntimeError('Unfinished search test directory; inspect before retry')
    directory.mkdir(parents=True)
    header = directory / 'factory.h'
    roles = directory / 'registry.h'
    original = search.HEADER
    baseline = (ROOT / 'modules/rgn-java-bindings/src/main/cpp' / original).read_text()
    baseline = baseline.replace('#include "registry.h"', '#include "' + frontend.root +
        '/modules/rgn-java-bindings/src/main/cpp/jni/navigation/search/registry.h"')
    try:
        search.HEADER = frontend.root + '/' + header.relative_to(ROOT).as_posix()
        header.write_text(baseline)
        model = search.Projection(frontend)
        assert 'interface State' in model.state() and 'MethodIds' in model.methods()
        assert 'ConsumerTarget' in model.callbacks()
        assert 'record Selection(' in model.records((search.SELECTION,))
        codec = model.codec()
        assert 'readRegistryRole' in codec and 'RegistryPeer::repair' in codec
        selected = codec[codec.index('struct Codec<' + search.SELECTION + '>'):]
        selected = selected[:selected.index('};')]
        assert ' copy(' not in selected
        refused(lambda: model.copy_expression(search.SELECTION, 'search',
            'std::shared_ptr<const rgn::SearchRegistry>'), 'input-only')
        roles_baseline = (ROOT / 'modules/rgn-java-bindings/src/main/cpp/jni/navigation/search/registry.h').read_text()
        roles_include = '#include "' + frontend.root + '/modules/rgn-java-bindings/src/main/cpp/jni/navigation/search/registry.h"'
        local_include = '#include "' + frontend.root + '/' + roles.relative_to(ROOT).as_posix() + '"'
        header.write_text(baseline.replace(roles_include, local_include))
        marker_role = 'struct RegistrySelection {'
        assert roles_baseline.count(marker_role) == 1
        roles.write_text(roles_baseline.replace(marker_role,
            marker_role + '\n    std::uint64_t ignoredRole;', 1))
        refused(lambda: search.Projection(frontend), 'Registry selection ownership policy changed')
        roles.write_text(roles_baseline.replace(marker_role,
            marker_role + '\n    void* unsafeBorrow;', 1))
        refused(lambda: search.Projection(frontend), 'Unclassified binding value')
        header.write_text(baseline)
        print('C++ registry roles generated, input-only and unclassified captures refused: passed')
        print('Native SearchFactory/SearchQuery roles and external Java compatibility: passed')
        marker = '    std::size_t pathSize;'
        assert baseline.count(marker) == 1
        header.write_text(baseline.replace(marker, marker + '\n    std::uint64_t auditTag;', 1))
        expanded = search.Projection(frontend)
        records = expanded.records((search.CPP + 'AlgorithmSnapshot',))
        assert 'auditTag' in records and 'value.auditTag' in expanded.codec()
        print('Added C++ callback field follows its record and codec: passed')
        owner = '    std::shared_ptr<RegistryState> state;'
        assert baseline.count(owner) == 1
        header.write_text(baseline.replace(owner, owner + '\n    std::uint64_t unpublished;', 1))
        refused(lambda: search.Projection(frontend), 'Registry build publication policy changed')
        header.write_text(baseline.replace(marker, marker + '\n    void* unsupportedBorrow;', 1))
        refused(lambda: search.Projection(frontend), 'Unclassified binding value')
        header.write_text(baseline.replace('enum class OperationStatus {',
            'enum class OperationStatus {\n    unknownStatus,', 1))
        refused(lambda: search.Projection(frontend), 'Unclassified external enum mapping')
        header.write_text(baseline.replace('    int maximumLiveQueries;',
            '    double maximumLiveQueries;', 1))
        refused(lambda: search.Projection(frontend), 'External record compatibility changed')
        print('Unknown borrow, enum and incompatible external record rejected: passed')
        publisher(directory)
        generated = (search.OUTPUT / 'java/rgn/internal/jni/navigation/search/FactoryJni.java').read_text()
        search.validate_exports(generated)
        refused(lambda: search.validate_exports(generated + '\n native long unsafe();'),
                'Unclassified native export/overload policy')
        refused(lambda: search.validate_exports(generated + '\n native long evaluate();'),
                'Unclassified native export/overload policy')
        verify(search.OUTPUT, search.inputs() if search.HEADER == original else original_inputs(original))
    finally:
        search.HEADER = original
        # Exact test-owned subtree, bounded by publisher's inventory limits.
        for path in sorted(directory.rglob('*'), key=lambda p: len(p.parts), reverse=True):
            owned(path)
            if path.is_symlink():
                raise RuntimeError('Unexpected test symlink')
            if path.is_file():
                path.unlink()
            elif path.is_dir():
                path.rmdir()
        directory.rmdir()


def original_inputs(header):
    selected = search.HEADER
    try:
        search.HEADER = header
        return search.inputs()
    finally:
        search.HEADER = selected


if __name__ == '__main__':
    main()
