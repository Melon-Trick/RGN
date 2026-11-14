// Generated from C++ projections; do not edit.
package rgn.internal.jni.navigation.search;
import java.util.Objects;
import java.util.Optional;
import rgn.support.Status;
import rgn.navigation.search.SearchAlgorithm.Snapshot;
public final class FactoryValues {
    private FactoryValues() {}
    public record
        Report(Status status, long strategies, long keyBytes, long work, long controlBytes,
               long liveQueries, long retirementFailures, long wireBytes, boolean captured) {
        public Report { Objects.requireNonNull(status); }
    }
    public record
        Controls(long peerBytes, long registryBytes, long createWireBytes, long reportWireBytes) {
        public Controls {}
    }
    public record DelegateBuild(Status status, long id, Snapshot snapshot) {
        public DelegateBuild {
            Objects.requireNonNull(status);
            Objects.requireNonNull(snapshot);
        }
    }
    public record Selection(Optional<NativeRegistries> search, Optional<NativeRegistries> repair) {
        public Selection {
            Objects.requireNonNull(search);
            Objects.requireNonNull(repair);
        }
    }
}
