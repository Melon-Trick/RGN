// Generated from C++ input; do not edit.
package rgn.internal.jni.navigation.steering;
import java.util.Optional;
import java.util.Objects;
import rgn.support.Revision;
import rgn.navigation.configuration.NavigationSections;
import rgn.internal.jni.motion.steering.NativeChoice;
public record SteeringConfiguration(Revision revision, NavigationSections.Checks checks,
                                    NavigationSections.Execution execution,
                                    NavigationSections.SteeringSettings steering,
                                    Optional<NativeChoice> choice,
                                    Optional<NavigationSections.Avoidance> avoidance) {
    public SteeringConfiguration {
        Objects.requireNonNull(revision);
        Objects.requireNonNull(checks);
        Objects.requireNonNull(execution);
        Objects.requireNonNull(steering);
        Objects.requireNonNull(choice);
        Objects.requireNonNull(avoidance);
    }
}
