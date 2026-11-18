// Generated from C++ declarations; do not edit.
package rgn.internal.jni.navigation.search;
import java.util.Objects;
import rgn.support.Revision;
import rgn.support.Status;
import rgn.navigation.search.SearchQuery;
import rgn.navigation.search.IncrementalQuery;
public final class IncrementalValues {
    private IncrementalValues() {}
    public record
        NativeSearch(Revision revision, SearchQuery.Phase status, long pathSize, double cost,
                     SearchQuery.Statistics statistics, boolean incompleteCoverage) {
        public NativeSearch {
            Objects.requireNonNull(revision);
            Objects.requireNonNull(status);
            Objects.requireNonNull(statistics);
        }
    }
    public record Report(NativeSearch search, Revision graph, long episode, long totalWork,
                         long peakScratchBytes, long pendingChangedStates) {
        public Report {
            Objects.requireNonNull(search);
            Objects.requireNonNull(graph);
        }
    }
    public record DelegateReport(Status status, long id, Report report, long grantWork) {
        public DelegateReport {
            Objects.requireNonNull(status);
            Objects.requireNonNull(report);
        }
    }
    public record
        DelegateMutation(Status status, IncrementalQuery.Disposition disposition,
                         SearchQuery.Phase problem, long work, Report current, long grantWork) {
        public DelegateMutation {
            Objects.requireNonNull(status);
            Objects.requireNonNull(disposition);
            Objects.requireNonNull(problem);
            Objects.requireNonNull(current);
        }
    }
}