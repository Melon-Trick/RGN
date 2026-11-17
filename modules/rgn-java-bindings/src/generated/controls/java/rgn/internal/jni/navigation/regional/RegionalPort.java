// Generated from C++ input; do not edit.
package rgn.internal.jni.navigation.regional;
import java.util.Objects;
import java.util.Optional;
import rgn.movement.MovementModel;
import rgn.support.Revision;
public record RegionalPort(long departure, long arrival, MovementModel model, double duration,
                           Optional<Revision> expectedModel) {
    public RegionalPort {
        Objects.requireNonNull(model);
        Objects.requireNonNull(expectedModel);
    }
}
