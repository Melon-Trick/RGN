// Generated from C++ values; do not edit.
package rgn.internal.jni.navigation.profile;
import java.util.Optional;
import java.util.Objects;
import rgn.navigation.profile.NavigationProfile;
public record ProfileMetadata(boolean ground, boolean volume,
                              Optional<NavigationProfile.RepairChoice> repair) {
    public ProfileMetadata { Objects.requireNonNull(repair); }
}
