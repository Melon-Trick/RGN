package fr.vriege.rgn.build.publication;

import java.io.IOException;
import java.nio.file.Path;
import java.util.List;

/**
 * Synchronous verification-publication transaction, exclusive until close.
 *
 * <p>The caller supplies an exclusively generated output root, distinct from any user Maven
 * repository. One candidate and one validated result bound retention independently of invocation
 * count. A new explicit prepare supersedes the preceding candidate, including a failed attempt;
 * archive that attempt first when its diagnostics are still needed. Commit validates current
 * source artifacts before replacing the result. Validation failures retain the candidate and
 * last result. Move failures observe the actual paths before rollback; visibility is UNKNOWN
 * when observation is unavailable. A retirement failure reports that the new result is visible;
 * the next prepare completes that retirement. Interrupted renames recover the previous result.
 * Methods are serialized and non-reentrant; close releases authority without deleting evidence.
 */
public interface PublicationRepository extends AutoCloseable {
    record Artifact(String classifier, String extension, Path source) {}

    enum Reason {
        OWNERSHIP,
        BUSY,
        INVALID_PUBLICATION,
        IO_FAILURE,
        ORDERING
    }

    enum Visibility {
        UNPUBLISHED,
        PUBLISHED,
        UNKNOWN
    }

    final class Failure extends IOException {
        private static final long serialVersionUID = 1L;
        private final Reason reason;
        private final Visibility visibility;

        public Failure(Reason reason, String message, Throwable cause) {
            this(reason, Visibility.UNPUBLISHED, message, cause);
        }

        public Failure(Reason reason, Visibility visibility, String message, Throwable cause) {
            super(message, cause);
            this.reason = reason;
            this.visibility = visibility;
        }

        public Reason reason() {
            return reason;
        }
        /** Whether this attempt's validated candidate became the visible result before failure. */
        public boolean published() {
            return visibility == Visibility.PUBLISHED;
        }

        public Visibility visibility() {
            return visibility;
        }
    }

    void prepare(List<Artifact> artifacts) throws IOException;

    void commit() throws IOException;

    @Override
    void close() throws IOException;
}
