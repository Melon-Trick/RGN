// Generated from C++ values; do not edit.
package rgn.internal.jni.navigation.profile;
import java.util.Optional;
import java.util.Objects;
import rgn.navigation.profile.ProfileComposition;
public record ProfileStatistics(long work, long conversionPeakBytes, long handleBytes,
                                Optional<ProfileComposition.CaptureStatistics> capture,
                                Optional<ProfileComposition.StagingStatistics> staging,
                                Optional<ProfileComposition.TableStatistics> tables) {
    public ProfileStatistics {
        Objects.requireNonNull(capture);
        Objects.requireNonNull(staging);
        Objects.requireNonNull(tables);
    }
}
