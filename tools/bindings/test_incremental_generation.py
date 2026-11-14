"""Real incremental header drift and shared JNI producer publication checks."""
import argparse
from pathlib import Path
import incremental
import search
from common import ROOT, Frontend, owned, verify
from test_changes_generation import refused, publisher


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--wsl',action='store_true');parser.add_argument('--clang-java-home',required=True)
    args=parser.parse_args()
    frontend=Frontend('clang++-22',args.clang_java_home,args.wsl)
    directory=owned(ROOT/'build/gradle/products/rgn-java-bindings/generated/incremental-tests')
    if directory.exists():raise RuntimeError('Unfinished producer test; inspect before retry')
    directory.mkdir(parents=True)
    original=incremental.HEADER
    baseline=(ROOT/'modules/rgn-java-bindings/src/main/cpp'/original).read_text(encoding='utf-8')
    baseline=baseline.replace('#include "../factory.h"','#include "'+frontend.root+'/modules/rgn-java-bindings/src/main/cpp/jni/navigation/search/factory.h"')
    header=directory/'factory.h'
    try:
        incremental.HEADER=frontend.root+'/'+header.relative_to(ROOT).as_posix()
        header.write_text(baseline,encoding='utf-8')
        model=incremental.Projection(frontend)
        assert set(model.operations)=={'report','advance','update','reanchor','refresh','cancel','copyPath'}
        assert 'IncrementalLifecycle$Lease' in model.methods() and 'Storage' not in model.methods()
        assert 'IncrementalAlgorithm.Mutation mutate' in model.callbacks()
        print('Real factory/session roles, typed state and external values: passed')
        marker='    std::uint64_t ownSteps, ownExpansions;'
        assert marker in baseline
        header.write_text(baseline.replace(marker,marker+'\n    std::uint64_t auditTag;',1),encoding='utf-8')
        model=incremental.Projection(frontend)
        assert 'auditTag' in model.records((incremental.CPP+'AlgorithmSnapshot',)) and 'value.auditTag' in model.codec()
        assert 'new IncrementalAlgorithm.Snapshot' in model.failed(incremental.CPP+'AlgorithmSnapshot','input.request().revision()')
        print('Added C++ snapshot field follows record, codec and refused-state construction: passed')
        header.write_text(baseline.replace(marker,marker+'\n    void* unsupportedBorrow;',1),encoding='utf-8')
        refused(lambda:incremental.Projection(frontend),'Unclassified binding value')
        marker='    update,'
        if marker not in baseline:marker='enum class Operation { update,'
        # Formatter may expand enum lines; locate the one actual operation entry.
        import re
        changed,count=re.subn(r'(enum class Operation\s*\{)',r'\1 unknownRole,',baseline,count=1)
        assert count==1
        header.write_text(changed,encoding='utf-8')
        refused(lambda:incremental.Projection(frontend),'Unclassified incremental mutation role')
        header.write_text(baseline.replace('bool movingStart, refresh;','int movingStart, refresh;',1),encoding='utf-8')
        refused(lambda:incremental.Projection(frontend),'Unclassified capability policy')
        print('Unknown borrow, mutation role and capability representation refused: passed')
        publisher(directory)
        text=(incremental.OUTPUT/'java/rgn/internal/jni/navigation/search/IncrementalJni.java').read_text(encoding='utf-8')
        search.validate_exports(text,incremental.EXPORTS)
        refused(lambda:search.validate_exports(text+'\n native long hidden();',incremental.EXPORTS),'Unclassified native export')
        incremental.HEADER=original
        verify(incremental.OUTPUT,incremental.inputs())
        print('Shared bounded publisher and actual output/role verification: passed')
    finally:
        incremental.HEADER=original
        for path in sorted(directory.rglob('*'),key=lambda item:len(item.parts),reverse=True):
            owned(path)
            if path.is_symlink():raise RuntimeError('Unexpected test symlink')
            if path.is_file():path.unlink()
            elif path.is_dir():path.rmdir()
        directory.rmdir()


if __name__=='__main__':main()
