"""Binding controls: real C++ drift, classified scalars and bounded publication."""
import argparse
from common import ROOT, Frontend, owned, verify
import controls
from test_changes_generation import refused, publisher

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--wsl',action='store_true')
    parser.add_argument('--clang-java-home',required=True)
    args=parser.parse_args()
    f=Frontend('clang++-22',args.clang_java_home,args.wsl)
    directory=owned(ROOT/'build/gradle/products/rgn-java-bindings/generated/controls-tests')
    if directory.exists():raise RuntimeError('Unfinished controls tests')
    directory.mkdir(parents=True)
    path=directory/'controls.h'
    native=f.root+'/'+path.relative_to(ROOT).as_posix()
    try:
        for header,name,target,_ in controls.PROJECTIONS:
            baseline=controls.source_header(header).read_text()
            java,cpp=controls.emit(f,header,name,target)
            assert 'record '+target.rsplit('/',1)[1]+'(' in java
            if name not in controls.REGIONAL_INPUTS: assert (('readPeer<steering::ChoicePeer>' if name == controls.LOCAL_NAME else ('std::bit_cast<jlong>(value.from.value)' if name == controls.PORTS_NAME else ('static_cast<jboolean>(value.ground)' if name == controls.METADATA_NAME else ('countValue(value.peerBytes)' if name != controls.STATISTICS_NAME else 'countValue(value.handleBytes)')))) in cpp)
            marker='struct ' + name.rsplit('::',1)[-1] + ' {'
            path.write_text(baseline.replace(marker,marker+'\n    std::size_t extraBytes;',1))
            java,cpp=controls.emit(f,native,name,target)
            assert 'long extraBytes' in java and ('input.wide("extraBytes")' if name == controls.LOCAL_NAME or name in controls.REGIONAL_INPUTS else 'value.extraBytes') in cpp
            path.write_text(baseline.replace(marker,marker+'\n    void* unsafeOwner;',1))
            refused(lambda:controls.emit(f,native,name,target),'Unclassified binding value')
        # Optional scalar boxing is not part of this closed projection policy;
        # reject it before publishing invalid Optional<long>/missing codecs.
        baseline=(ROOT/'modules/rgn-java-bindings/src/main/cpp'/controls.STATISTICS_HEADER).read_text()
        path.write_text(baseline.replace('struct Statistics {','struct Statistics {\n    std::optional<std::size_t> unclassified;',1))
        refused(lambda:controls.emit(f,native,controls.STATISTICS_NAME,controls.STATISTICS_TARGET),'Unclassified optional value projection')
        public=ROOT/'modules/rgn-java-bindings/src/main/java/rgn/navigation/profile/ProfileComposition.java'
        java_source=directory/'ProfileComposition.java'
        java_source.write_text(public.read_text().replace('long keyBytes, long passes, long weights,', 'double keyBytes, long passes, long weights,',1))
        refused(lambda:controls.emit(f,controls.STATISTICS_HEADER,controls.STATISTICS_NAME,controls.STATISTICS_TARGET,
            {'rgn/navigation/profile/ProfileComposition':java_source}), 'External record compatibility changed')
        for header,name,target,owner,before,after in (
            (controls.METADATA_HEADER,controls.METADATA_NAME,controls.METADATA_TARGET,
             'rgn/navigation/profile/NavigationProfile','RepairChoice(NavigationRequest.Origin origin, Revision revision)',
             'RepairChoice(Revision origin, Revision revision)'),
            (controls.PORTS_HEADER,controls.PORTS_NAME,controls.PORTS_TARGET,
             'rgn/navigation/mixed/MixedSession','Crossing(long from, long target)',
             'Crossing(double from, long target)')):
            public=ROOT/'modules/rgn-java-bindings/src/main/java'/(owner+'.java')
            source=public.read_text()
            assert before in source
            java_source=directory/(owner.rsplit('/',1)[1]+'.java')
            java_source.write_text(source.replace(before,after,1))
            refused(lambda:controls.emit(f,header,name,target,{owner:java_source}),
                    'External record compatibility changed')
        print('Binding values:', len(controls.PROJECTIONS), 'C++ records/codecs follow fields; public drift and unknown owners refused')
        publisher(directory)
        verify(controls.OUTPUT,controls.inputs())
    finally:
        for p in sorted(directory.rglob('*'),key=lambda p:len(p.parts),reverse=True):
            owned(p)
            if p.is_symlink():raise RuntimeError('Unexpected test symlink')
            if p.is_file():p.unlink()
            else:p.rmdir()
        directory.rmdir()
if __name__=='__main__':main()
