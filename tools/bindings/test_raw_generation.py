"""Real C++ header drift and owned publication checks for raw JNI queries."""
import argparse
from pathlib import Path
import raw
import search
from common import ROOT,Frontend,owned,verify
from test_changes_generation import refused,publisher


def main():
 parser=argparse.ArgumentParser(description=__doc__)
 parser.add_argument('--wsl',action='store_true');parser.add_argument('--clang-java-home',required=True)
 args=parser.parse_args();frontend=Frontend('clang++-22',args.clang_java_home,args.wsl)
 directory=owned(ROOT/'build/gradle/products/rgn-java-bindings/generated/raw-tests')
 if directory.exists():raise RuntimeError('Unfinished raw producer stage; inspect before retry')
 directory.mkdir(parents=True)
 original=raw.HEADER
 baseline=(ROOT/'modules/rgn-java-bindings/src/main/cpp'/original).read_text(encoding='utf-8')
 parent=frontend.root+'/modules/rgn-java-bindings/src/main/cpp/jni/navigation/search/'
 for relative in ('factory.h','changes.h','incremental/factory.h'):
  baseline=baseline.replace('#include "../'+relative+'"','#include "'+parent+relative+'"')
 header=directory/'query.h'
 try:
  raw.HEADER=frontend.root+'/'+header.relative_to(ROOT).as_posix()
  header.write_text(baseline,encoding='utf-8',newline='\n')
  model=raw.Projection(frontend)
  assert 'RawValues$StaticReport' in model.codec() and 'optional(env,value.failure)' in model.codec()
  assert 'failedConversion(static_cast<std::uint64_t>(jarg1))' in model.maps()
  assert 'RawCallbacks' in model.methods() and 'graphRevision' in model.methods() and 'RawNative.offerArc' in model.callbacks()
  print('Real host/source contracts, structured values and contained conversion policies: passed')
  marker='    std::size_t outputPeakBytes, controlBytes, wireBytes;'
  assert marker in baseline
  header.write_text(baseline.replace(marker,marker+'\n    std::uint64_t auditTag;',1),encoding='utf-8',newline='\n')
  changed=raw.Projection(frontend)
  assert 'auditTag' in changed.records((raw.CPP+'Metrics',)) and 'value.auditTag' in changed.codec()
  print('Added C++ metrics field follows record and codec: passed')
  header.write_text(baseline.replace(marker,marker+'\n    void* unsafe;',1),encoding='utf-8',newline='\n')
  refused(lambda:raw.Projection(frontend),'Unclassified binding value')
  header.write_text(baseline.replace(marker,marker+'\n    jobject unsafe;',1),encoding='utf-8',newline='\n')
  refused(lambda:raw.Projection(frontend),'Unclassified JVM reference field')
  import re
  changed,count=re.subn(r'(enum class Operation\s*\{)',r'\1 unknownRole,',baseline,count=1);assert count==1
  header.write_text(changed,encoding='utf-8',newline='\n')
  refused(lambda:raw.Projection(frontend),'Unclassified raw query operation')
  print('Unknown borrow/reference/operation refused: passed')
  publisher(directory)
  exports=(raw.OUTPUT/'java/rgn/internal/jni/navigation/search/RawJni.java').read_text(encoding='utf-8')
  search.validate_exports(exports,raw.EXPORTS)
  refused(lambda:search.validate_exports(exports+'\n native long hidden();',raw.EXPORTS),'Unclassified native export')
  raw.HEADER=original;verify(raw.OUTPUT,raw.inputs())
  print('Real generated inventory and shared bounded publisher: passed')
 finally:
  raw.HEADER=original
  for p in sorted(directory.rglob('*'),key=lambda p:len(p.parts),reverse=True):
   owned(p)
   if p.is_symlink():raise RuntimeError('Unexpected producer test symlink')
   if p.is_file():p.unlink()
   elif p.is_dir():p.rmdir()
  directory.rmdir()


if __name__=='__main__':main()
