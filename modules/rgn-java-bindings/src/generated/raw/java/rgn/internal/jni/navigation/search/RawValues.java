// Generated from C++ declarations; do not edit.
package rgn.internal.jni.navigation.search;
import java.util.Objects;
import java.util.Optional;
import rgn.support.Status;
import rgn.support.Revision;
import rgn.navigation.search.SearchQuery;
public final class RawValues {
    private RawValues() {}
    public record Search(Revision revision, SearchQuery.Phase status, long pathSize, double cost,
                         SearchQuery.Statistics statistics, boolean incompleteCoverage) {
        public Search {
            Objects.requireNonNull(revision);
            Objects.requireNonNull(status);
            Objects.requireNonNull(statistics);
        }
    }
    public record Incremental(Search search, Revision graph, long episode, long totalWork,
                              long peakScratchBytes, long pendingChangedStates) {
        public Incremental {
            Objects.requireNonNull(search);
            Objects.requireNonNull(graph);
        }
    }
    public record
        Limits(long work, long maximumKeyBytes, long maximumOutputBytes, long maximumCallbackBytes,
               long maximumWireBytes, long maximumControlBytes, int maximumPathSteps) {
        public Limits {}
    }
    public record
        Controls(long peerBytes, long staticSourceBytes, long graphBytes, long grantBytes) {
        public Controls {}
    }
    public record Metrics(long grantWork, long outputPeakBytes, long controlBytes, long wireBytes) {
        public Metrics {}
    }
    public record
        StaticReport(Status status, Search search, Metrics metrics, Optional<Throwable> failure) {
        public StaticReport {
            Objects.requireNonNull(status);
            Objects.requireNonNull(search);
            Objects.requireNonNull(metrics);
            Objects.requireNonNull(failure);
        }
    }
    public record IncrementalReport(Status status, Incremental search, Metrics metrics,
                                    Optional<Throwable> failure) {
        public IncrementalReport {
            Objects.requireNonNull(status);
            Objects.requireNonNull(search);
            Objects.requireNonNull(metrics);
            Objects.requireNonNull(failure);
        }
    }
    public enum Operation { READ, ADVANCE, CANCEL }
}